// The network module's I/O hooks, apart from net.c's logic: the link wraps open/read (Makefile -Wl,--wrap);
// __wrap_open is variadic and __wrap_read reads COP0.Count with inline asm.
//
// wolfSSL seeds its RNG from /dev/urandom, which the PS2 lacks; this serves that one path. TLS carries a password
// (RetroAchievements), so the seed has to be one nobody can guess: how long the mechacon takes to answer 64 clock
// reads, in EE cycles. It runs from its own crystal and answers over the SIF through a busy IOP, so the low bits of
// each time are noise; SHA-256 folds them, and what is left of every earlier seed, into the bytes handed out.
// ponytail: the noise was never measured (2 good bits a read would do); measure it on a console before relying on
// TLS for more than this.
//
// The clock is read here too, straight from the mechacon: newlib's time() is a copy taken at start plus a timer.
#include <stdarg.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <libcdvd.h>
#include <wolfssl/options.h>
#include <wolfssl/wolfcrypt/sha256.h>
#include "net.h"

static int rd_clock(sceCdCLOCK *c) // another thread's S command may hold the drive: a few tries
{
	for (int t = 0; t < 50; t++, usleep(2000))
		if (sceCdReadClock(c)) return 1;
	return 0;
}

unsigned utc_now(void)
{
	sceCdCLOCK c;
	if (!rd_clock(&c) || c.stat & CdlRTCStatClockStopDetected) return 0; // the battery died
#define BCD(v) ((v) / 16 * 10 + (v) % 16)
	int y = 2000 + BCD(c.year), m = BCD(c.month & 0x1F), d = BCD(c.day);
	if (m < 1 || m > 12 || d < 1 || d > 31) return 0;
	y -= m <= 2; // days since 1970-01-01, the year starting in March
	unsigned days = 365 * y + y / 4 - y / 100 + y / 400 + (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1 - 719468;
	unsigned t = days * 86400 + BCD(c.hour) * 3600 + BCD(c.minute) * 60 + BCD(c.second) - 9 * 3600; // it runs on Japan's time
	return t < CLOCK_MIN ? 0 : t;
}

#define URANDOM_FD 4093
int __real_open(const char *path, int flags, ...);
int __real_read(int fd, void *buf, size_t n);
int __wrap_open(const char *path, int flags, ...)
{
	if (!strcmp(path, "/dev/urandom") || !strcmp(path, "/dev/random")) return URANDOM_FD;
	va_list ap;
	va_start(ap, flags);
	int mode = va_arg(ap, int);
	va_end(ap);
	return __real_open(path, flags, mode);
}
int __wrap_read(int fd, void *buf, size_t n)
{
	if (fd != URANDOM_FD) return __real_read(fd, buf, n);
	static unsigned char pool[32]; // two threads at once: each still has its own times
	struct { unsigned char pool[32]; unsigned t[65]; sceCdCLOCK c; } s;
	memset(&s, 0, sizeof(s));
	memcpy(s.pool, pool, sizeof(pool));
	for (int k = 0; k < 64; k++) {
		rd_clock(&s.c);
		__asm__ volatile("mfc0 %0, $9" : "=r"(s.t[k]));
	}
	for (size_t at = 0;; at += 32) { // the last block is not handed out: it is the next call's pool
		unsigned char d[32];
		wc_Sha256 h;
		s.t[64] = at < n ? at : ~0u;
		wc_InitSha256(&h), wc_Sha256Update(&h, (unsigned char *)&s, sizeof(s)), wc_Sha256Final(&h, d);
		if (at >= n) { memcpy(pool, d, 32); break; }
		memcpy((char *)buf + at, d, n - at < 32 ? n - at : 32);
	}
	return n;
}
