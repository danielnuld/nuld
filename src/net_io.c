// The network module's I/O hooks, apart from net.c's logic: the link wraps open/read (Makefile -Wl,--wrap);
// __wrap_open is variadic and __wrap_read reads COP0.Count with inline asm.
//
// wolfSSL seeds its RNG from /dev/urandom, which the PS2 lacks; this serves that one path. TLS carries a password
// (RetroAchievements), so the seed has to be one nobody can guess: the EE cycle (294 MHz) at which things from outside
// happened (net_noise): the mechacon answering, from its own crystal, a button, a request from the phone. SHA-256
// folds them, and what is left of every earlier seed, into the bytes handed out.
//
// The console's clock is read here too, from the mechacon, by the disc thread alone (clock_init) and once: it then
// runs on the EE's timer. The network's threads never wait for the drive: the first build that asked it from them, 64
// times a seed, hung the update check on a console and with it the achievements and the web config's answers.
#include <stdarg.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <libcdvd.h>
#include <timer.h>
#include <wolfssl/options.h>
#include <wolfssl/wolfcrypt/sha256.h>
#include "net.h"

static unsigned noise[64];
static volatile unsigned noise_n;
static volatile int clock_st; // 0 not read yet, 1 set, -1 not set
static unsigned clock_base;
static u64 clock_at;

void net_noise(void) // any thread; two at once lose nothing that matters
{
	unsigned c, k = noise_n++ & 63;
	__asm__ volatile("mfc0 %0, $9" : "=r"(c));
	noise[k] = (noise[k] << 7 | noise[k] >> 25) ^ c;
}

static unsigned clock_unix(const sceCdCLOCK *c) // 0 = not set
{
	if (c->stat & CdlRTCStatClockStopDetected) return 0; // the battery died
#define BCD(v) ((v) / 16 * 10 + (v) % 16)
	int y = 2000 + BCD(c->year), m = BCD(c->month & 0x1F), d = BCD(c->day);
	if (m < 1 || m > 12 || d < 1 || d > 31) return 0;
	y -= m <= 2; // days since 1970-01-01, the year starting in March
	unsigned days = 365 * y + y / 4 - y / 100 + y / 400 + (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1 - 719468;
	unsigned t = days * 86400 + BCD(c->hour) * 3600 + BCD(c->minute) * 60 + BCD(c->second) - 9 * 3600; // it runs on Japan's time
	return t < CLOCK_MIN ? 0 : t;
}

int clock_init(int *us) // the disc thread, after sceCdInit: how many of 16 reads were answered, and the time they took
{
	u64 t0 = GetTimerSystemTime();
	int n = 0;
	for (int k = 0; k < 16 && GetTimerSystemTime() - t0 < kBUSCLK; k++) { // 1 s at most
		sceCdCLOCK c = {0};
		int ok = sceCdReadClock(&c);
		net_noise();
		if (ok && !n++) clock_at = GetTimerSystemTime(), clock_base = clock_unix(&c);
	}
	*us = (int)((GetTimerSystemTime() - t0) / (kBUSCLK / 1000000));
	clock_st = clock_base ? 1 : -1;
	return n;
}

static void clock_wait(void) { for (int t = 0; !clock_st && t < 300; t++) usleep(10000); } // at boot; 3 s at most

unsigned utc_now(void)
{
	clock_wait();
	return clock_st > 0 ? clock_base + (unsigned)((GetTimerSystemTime() - clock_at) / kBUSCLK) : 0;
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
	static unsigned char pool[32]; // two threads at once: each still has its own cycle
	struct { unsigned char pool[32]; unsigned noise[64], at; } s;
	clock_wait();
	net_noise();
	memcpy(s.pool, pool, sizeof(pool)), memcpy(s.noise, noise, sizeof(noise));
	for (size_t at = 0;; at += 32) { // the last block is not handed out: it is the next call's pool
		unsigned char d[32];
		wc_Sha256 h;
		s.at = at < n ? at : ~0u;
		wc_InitSha256(&h), wc_Sha256Update(&h, (unsigned char *)&s, sizeof(s)), wc_Sha256Final(&h, d);
		if (at >= n) { memcpy(pool, d, 32); break; }
		memcpy((char *)buf + at, d, n - at < 32 ? n - at : 32);
	}
	return n;
}
