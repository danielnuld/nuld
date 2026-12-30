// neutrino/neutrino.pak: the whole Neutrino folder in one file (tools/npak.py). The self-update of v1.5.2 and older
// takes 8 files at most, and Neutrino is about 80 that only work together. It comes with the update, already checked
// against the signed manifest, and the next boot unpacks it.
//   "NPAK", u32 count, then per file: char name[56] (relative to neutrino/), u32 size, the data
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "npak.h"

#define HEAD 60
static unsigned u32(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned)p[3] << 24; }

static int whole(const unsigned char *b, long n) // every entry inside the file, and no name out of the folder
{
	if (n < 8 || memcmp(b, "NPAK", 4) || !u32(b + 4)) return 0;
	long p = 8;
	for (unsigned k = u32(b + 4); k; k--) {
		if (n - p < HEAD || !b[p] || b[p + 55] || b[p] == '/' || strstr((const char *)b + p, "..") || strchr((const char *)b + p, ':')) return 0;
		unsigned size = u32(b + p + 56);
		p += HEAD;
		if (size > (unsigned long)(n - p)) return 0;
		p += size;
	}
	return p == n;
}

volatile int npak_left; // files to go, for the splash

static int same(const char *path, const unsigned char *d, unsigned size)
{
	unsigned char b[4096];
	unsigned at = 0, r = 0;
	FILE *f = fopen(path, "rb");
	if (!f) return 0;
	while ((r = fread(b, 1, sizeof(b), f)) > 0 && r <= size - at && !memcmp(b, d + at, r)) at += r;
	fclose(f);
	return !r && at == size;
}

int npak_unpack(const char *dir) // files written, 0: no pack, -1: it stays for the next boot
{
	char pak[96], path[160];
	snprintf(pak, sizeof(pak), "%s/neutrino.pak", dir);
	FILE *f = fopen(pak, "rb");
	if (!f) return 0;
	fseek(f, 0, SEEK_END);
	long n = ftell(f), p = 8;
	fseek(f, 0, SEEK_SET);
	unsigned char *b = n > 0 && n < (4 << 20) ? malloc(n) : NULL;
	int ok = b && fread(b, 1, n, f) == (size_t)n && whole(b, n), done = 0;
	fclose(f);
	for (unsigned k = ok ? u32(b + 4) : 0; k && ok; k--) {
		npak_left = k;
		unsigned size = u32(b + p + 56);
		snprintf(path, sizeof(path), "%s/%s", dir, (char *)b + p);
		p += HEAD;
		if (!same(path, b + p, size)) {
			char *s = strrchr(path, '/');
			*s = 0, mkdir(path, 0777), *s = '/';
			ok = (f = fopen(path, "wb")) && fwrite(b + p, 1, size, f) == size;
			if (f) ok &= fclose(f) == 0;
			done += ok; // in place: one cut short differs, so the next boot writes it again
		}
		p += size;
	}
	npak_left = 0;
	free(b);
	if (ok) remove(pak); // last: a power cut before this line only makes the next boot do it again
	return ok ? done : -1;
}

#ifdef SELFTEST
#include <assert.h>
static void put(const char *p, const void *d, int n) { FILE *f = fopen(p, "wb"); assert(f && fwrite(d, 1, n, f) == (size_t)n); fclose(f); }
int main(int argc, char **argv) // argv[1]: a folder with neutrino.pak from tools/npak.py, argv[2]: how many files it has
{
	assert(argc == 3);
	unsigned char b[8 + HEAD + 3] = "NPAK\1";
	memcpy(b + 8, "modules/a.irx", 14), b[8 + 56] = 3, memcpy(b + 8 + HEAD, "abc", 3);
	assert(whole(b, sizeof(b)) && !whole(b, sizeof(b) - 1) && !whole(b, 7)); // a cut one is refused
	memcpy(b + 8, "../launcher.elf", 16);
	assert(!whole(b, sizeof(b))); // no way out of the folder
	memcpy(b + 8, "modules/a.irx", 14), b[8 + 59] = 0xFF;
	assert(!whole(b, sizeof(b)));
	char p[200];
	snprintf(p, sizeof(p), "%s/neutrino.pak", argv[1]);
	assert(npak_unpack(argv[1]) == atoi(argv[2]) && !fopen(p, "rb") && !npak_unpack(argv[1]));
	put(p, "NPAK", 4);
	assert(npak_unpack(argv[1]) == -1 && fopen(p, "rb"));
	puts("npak selftest ok");
	return 0;
}
#endif
