// An EE exception (an address the hardware refuses, a bad instruction) freezes a console without a word.
// Here the thread that hit it is parked and the render thread shows and logs where it was.
#include <stdio.h>
#include <kernel.h>
#include "launcher.h"
#include "ra.h"
#include "diag.h"
#ifdef DIAG
unsigned crash_regs[32]; // 20 bad instructions tried again, 21 where the last was, 22 the word in memory, 23 in the data cache | 0 Cause | 1<<31.. (never 0), 1 EPC, 2 BadVAddr, 3 Status, 4 ra, 5 sp, 6-9 a0-a3, 10 v0, 11 v1, 12-19 t4.. as saved below
extern void crash_vec(void);
__asm__(
"	.text\n	.p2align 4\n	.set push\n	.set noreorder\n	.set noat\n	.globl crash_vec\ncrash_vec:\n"
"	lui $26, %hi(crash_regs)\n	addiu $26, $26, %lo(crash_regs)\n	mfc0 $27, $13\n	andi $27, $27, 0x7C\n	xori $27, $27, 40\n	bnez $27, 2f\n	nop\n" // not a bad instruction
"	lw $27, 80($26)\n	sltiu $27, $27, 8\n	beqz $27, 2f\n	nop\n	lw $27, 80($26)\n	addiu $27, $27, 1\n	sw $27, 80($26)\n"
"	mfc0 $27, $14\n	sw $27, 84($26)\n	lw $27, 0($27)\n	sw $27, 92($26)\n" // the word as data, and past the data cache
"	mfc0 $27, $14\n	lui $26, 0x2000\n	or $27, $27, $26\n	lw $27, 0($27)\n	lui $26, %hi(crash_regs)\n	addiu $26, $26, %lo(crash_regs)\n	sw $27, 88($26)\n"
"	mfc0 $27, $14\n	sync.l\n	sync.p\n	cache 0x0B, 0($27)\n	sync.p\n	cache 0x0B, 4($27)\n	sync.p\n	eret\n	nop\n" // out of the instruction cache, and again
"2:	lw $27, 0($26)\n	bnez $27, 1f\n	nop\n" // the first one only
"	mfc0 $27, $14\n	sw $27, 4($26)\n	mfc0 $27, $8\n	sw $27, 8($26)\n	mfc0 $27, $12\n	sw $27, 12($26)\n"
"	sw $31, 16($26)\n	sw $29, 20($26)\n	sw $4, 24($26)\n	sw $5, 28($26)\n	sw $6, 32($26)\n	sw $7, 36($26)\n"
"	sw $2, 40($26)\n	sw $3, 44($26)\n	sw $16, 48($26)\n	sw $17, 52($26)\n	sw $18, 56($26)\n	sw $19, 60($26)\n"
"	mfc0 $27, $13\n	ori $27, $27, 1\n	sw $27, 0($26)\n"
"1:	lui $26, %hi(crash_here)\n	addiu $26, $26, %lo(crash_here)\n	mtc0 $26, $14\n	sync.p\n	eret\n	nop\n	.set pop\n");

static int text(char *b, int n)
{
	unsigned *r = crash_regs;
	return snprintf(b, n, "CRASH %u at %08x addr %08x ra %08x", r[0] >> 2 & 31, r[1], r[2], r[4]);
}
static void show(unsigned bg, unsigned ms) // no interrupts here: the whole screen in one colour
{
	unsigned a, b;
	*(vu64 *)0x12000000 = 1 | 1 << 2 | 1 << 5 | 1 << 7;
	*(vu64 *)0x120000E0 = bg;
	__asm__ volatile("mfc0 %0, $9" : "=r"(a));
	do __asm__ volatile("mfc0 %0, $9" : "=r"(b)); while (b - a < ms * 294912);
}
extern char _ftext[], _etext[];
#define PAGES 1024
static unsigned page_sum[PAGES]; // of the code, 4 KB each: what changed since boot
static unsigned sum(int i)
{
	unsigned t = 0, *w = (unsigned *)(((unsigned)_ftext & ~4095) + i * 4096), *e = w + 1024;
	if (e > (unsigned *)_etext) e = (unsigned *)_etext;
	for (w = w < (unsigned *)_ftext ? (unsigned *)_ftext : w; w < e; w++) t = (t << 1 | t >> 31) ^ *w;
	return t;
}
static int pages(void) { int n = ((unsigned)_etext - ((unsigned)_ftext & ~4095) + 4095) / 4096; return n < PAGES ? n : PAGES; }
static int render_tid;
__attribute__((used)) void crash_here(void) // where the thread goes on
{
	unsigned sp = crash_regs[5];
	if (sp < 0x100000 || sp >= 0x2000000) // inside an interrupt: green, then EPC from bit 31 down, white 1 / blue 0
		for (;;) {
			show(0x00FF00, 3000);
			for (int i = 31; i >= 0; i--) show(crash_regs[1] >> i & 1 ? 0xFFFFFF : 0xFF0000, 600), show(0, 300);
		}
	if (GetThreadId() == render_tid) { char b[96]; text(b, sizeof(b)); ra_log("%s (render)", b); }
	for (;;) SleepThread();
}
void crash_init(void) // the render thread
{
	render_tid = GetThreadId();
	for (int i = 1; i < 14; i++) if (i != 8 && i != 9) SetVCommonHandler(i, crash_vec); // not syscall, break
	SetVTLBRefillHandler(2, crash_vec), SetVTLBRefillHandler(3, crash_vec);
	FlushCache(0), FlushCache(2);
	for (int i = 0; i < pages(); i++) page_sum[i] = sum(i);
}
static void changed(void)
{
	int k = 0;
	for (int i = 0; i < pages() && k < 12; i++) if (sum(i) != page_sum[i]) k++, ra_log("code changed in page %08x", ((unsigned)_ftext & ~4095) + i * 4096);
	if (!k) ra_log("the code in memory is unchanged");
}
const char *crash_msg(void) // NULL: none. The render loop, each frame
{
	static char b[96];
	static unsigned seen;
	if (crash_regs[20] != seen) {
		seen = crash_regs[20];
		ra_log("bad instruction %u at %08x: memory %08x, data cache %08x", seen, crash_regs[21], crash_regs[22], crash_regs[23]);
	}
	static int reading;
	reading = diag_step == DG_READ ? reading + 1 : 0;
	if (reading == 1500) { // 25 s: whom does it wait for, and is the code still what it was?
		ra_log("still reading an answer, retried %u", crash_regs[20]);
		ee_thread_status_t t;
		for (int i = 1; i < 40; i++)
			if (ReferThreadStatus(i, &t) > 0) ra_log("thread %d: %x prio %x wait %x on %x, stack %08x", i, t.status, t.current_priority, t.waitType, t.waitId, (unsigned)t.stack);
		changed();
	}
	if (!crash_regs[0]) return NULL;
	if (!*b) {
		text(b, sizeof(b)), ra_log("%s", b);
		for (int i = 0; i < 16; i += 4) ra_log("crash %d: %08x %08x %08x %08x", i, crash_regs[i], crash_regs[i + 1], crash_regs[i + 2], crash_regs[i + 3]);
		unsigned *l = (unsigned *)((crash_regs[1] & 0x1FFFFC0) | 0x20000000);
		for (int i = 0; i < 16; i += 4) ra_log("line %08x: %08x %08x %08x %08x", (unsigned)(l + i), l[i], l[i + 1], l[i + 2], l[i + 3]);
		changed();
	}
	return b;
}
#endif
