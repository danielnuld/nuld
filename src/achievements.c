// RetroAchievements (phase 16, step 1): the executable's name as rcheevos takes it, the watch list check and the
// client's /game answer: the pure part; the hash on MD5 and the network are achievements_io.c.
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include "achievements.h"
#include "third_party/neutrino-igr/raagent/ra_snap.h" // ra_watch.h too

void ra_exe_name(const char *boot2, char *out, int n)
{
	if (!strncmp(boot2, "cdrom0:", 7)) boot2 += 7;
	while (*boot2 == '\\') boot2++;
	int m = 0;
	while (boot2[m] && !isspace((unsigned char)boot2[m]) && boot2[m] != ';') m++;
	snprintf(out, n, "%.*s", m, boot2);
}

// the list arrives over the network and the fork reads it inside the game: header, every entry 1, 2 or 4 bytes adding
// up to the header's total, and the optional chain tail exactly as long as it says (ra_watch.h)
int ra_wl_check(const unsigned char *b, int n)
{
	struct ra_watch_file h;
	if (n < (int)sizeof(h)) return 0;
	memcpy(&h, b, sizeof(h));
	if (h.magic != RA_WATCH_MAGIC || h.version != RA_WATCH_VERSION || h.count == 0 || h.count > RA_WATCH_MAX ||
	    n < (int)(sizeof(h) + 4 * h.count) || h.bytes > RA_SNAP_MAX_BYTES) return 0;
	unsigned sum = 0, e;
	for (unsigned i = 0; i < h.count; i++) {
		memcpy(&e, b + sizeof(h) + 4 * i, 4);
		unsigned s = RA_WATCH_SIZE(e);
		if (s != 1 && s != 2 && s != 4) return 0;
		sum += s;
	}
	int at = sizeof(h) + 4 * h.count;
	if (sum != h.bytes) return 0;
	if (n == at) return h.count;
	struct ra_node_file t;
	if (n < at + (int)sizeof(t)) return 0;
	memcpy(&t, b + at, sizeof(t));
	return t.magic == RA_NODE_MAGIC && t.count <= RA_NODE_MAX &&
	       n == at + (int)(sizeof(t) + t.count * sizeof(struct ra_node)) ? (int)h.count : 0;
}

// JSON string at p (after the opening quote) into out as UTF-8: \" \\ \/ \n \t \uXXXX (BMP); returns past the closing
// quote. Only what the client's /game answer holds: no surrogate pairs (shown as '?')
const char *ra_json_str(const char *p, const char *end, char *out, int n)
{
	int k = 0;
	for (; p < end && *p != '"'; p++) {
		unsigned c = (unsigned char)*p;
		int raw = c >= 0x80; // UTF-8 already: as it is (encoded again it would outgrow its place)
		if (c == '\\' && p + 1 < end) {
			c = (unsigned char)*++p;
			if (c == 'n' || c == 't') c = ' ';
			else if (c == 'u' && p + 4 < end) {
				char hex[5] = {p[1], p[2], p[3], p[4], 0};
				c = strtoul(hex, NULL, 16), p += 4;
				if (c >= 0xD800 && c < 0xE000) c = '?';
			}
		}
		char u[3];
		int m = c < 0x80 || raw ? (u[0] = c, 1) : c < 0x800 ? (u[0] = 0xC0 | c >> 6, u[1] = 0x80 | (c & 63), 2)
		                                             : (u[0] = '?', 1);
		if (k + m < n) memcpy(out + k, u, m), k += m;
	}
	out[k] = 0;
	return p < end ? p + 1 : end;
}

void ra_notice_text(const char *title, char out[RA_TITLE])
{
	int m = 0;
	for (const unsigned char *s = (const unsigned char *)title; *s && m < RA_TITLE - 1; s++) {
		unsigned c = *s;
		if (c == 0xC3 && s[1]) { // Latin-1 letters in UTF-8: the base letter
			unsigned d = *++s | 0x20;
			c = d >= 0xA0 && d <= 0xA5 ? 'A' : d >= 0xA8 && d <= 0xAB ? 'E' : d >= 0xAC && d <= 0xAF ? 'I'
			  : d >= 0xB2 && d <= 0xB6 ? 'O' : d >= 0xB9 && d <= 0xBC ? 'U' : d == 0xB1 ? 'N' : '?';
		} else if (c >= 0x80) {
			while ((s[1] & 0xC0) == 0x80) s++; // the rest of the sequence
			c = '?';
		}
		if (c >= 'a' && c <= 'z') c -= 32;
		out[m++] = c > 0x5F ? '?' : c;
	}
	memset(out + m, 0, RA_TITLE - m);
}

static const char *json_key(const char *p, const char *end, const char *key) // the value after "key": in [p, end)
{
	int kl = strlen(key);
	for (; p + kl + 3 <= end; p++)
		if (p[0] == '"' && !memcmp(p + 1, key, kl) && p[kl + 1] == '"' && p[kl + 2] == ':') return p + kl + 3;
	return NULL;
}

int ra_parse_game(const char *json, int n, ra_ach *out, int max)
{
	const char *end = json + n, *p = json_key(json, end, "achievements"), *q;
	int count = 0;
	while (p && *p != '[') p = json_key(p, end, "achievements"); // the list, not a subset's "achievements":30
	if (!p) return 0;
	for (p++; p < end && *p != ']' && count < max;) {
		if (*p != '{') { p++; continue; }
		const char *o = p; // the object's end: the first '}' outside a string (the objects are flat)
		for (int in = 0; p < end && (in || *p != '}'); p++)
			if (*p == '\\' && in) p++;
			else if (*p == '"') in = !in;
		ra_ach *a = &out[count++];
		memset(a, 0, sizeof(*a));
		if ((q = json_key(o, p, "title")) && *q == '"') ra_json_str(q + 1, p, a->title, sizeof(a->title));
		if ((q = json_key(o, p, "description")) && *q == '"') ra_json_str(q + 1, p, a->desc, sizeof(a->desc));
		if ((q = json_key(o, p, "points"))) a->points = atoi(q);
		if ((q = json_key(o, p, "id"))) a->id = atoi(q);
		a->earned = (q = json_key(o, p, "earned")) && q[0] == '"' && q[1] != '"';
		p++;
	}
	return count;
}

#if defined(SELFTEST) && !defined(NULD_HASH) // host check: `make test` (with achievements_io.c and iso.c), RA_CHECK=<iso> prints our hash of a real ISO
#include <assert.h>
#include <stdlib.h>
static int read_file(void *f, unsigned lba, void *buf, unsigned n)
{
	return fseeko(f, (off_t)lba * 2048, SEEK_SET) == 0 && fread(buf, 1, n, f) == n;
}
int main(int argc, char **argv)
{
	char s[64], h[33];
	ra_exe_name("cdrom0:\\SLUS_209.46;1", s, sizeof(s)), assert(!strcmp(s, "SLUS_209.46"));
	ra_exe_name("cdrom0:\\\\DATA\\MAIN.ELF;1", s, sizeof(s)), assert(!strcmp(s, "DATA\\MAIN.ELF"));
	ra_exe_name("cdrom:\\X.ELF", s, sizeof(s)), assert(!strcmp(s, "cdrom:\\X.ELF")); // rcheevos: only cdrom0: goes
	ra_exe_name("cdrom0:SLES_123.45 ;1", s, sizeof(s)), assert(!strcmp(s, "SLES_123.45"));
	// minimal ISO (as iso.c's selftest): SYSTEM.CNF at 20 boots SLUS_209.46 at 19, "\x7f" "ELF!" (5 bytes)
	static unsigned char iso[2048 * 21];
	unsigned char *pvd = iso + 16 * 2048, *root = iso + 18 * 2048, *rec;
	pvd[0] = 1; memcpy(pvd + 1, "CD001", 5);
	pvd[156 + 2] = 18; pvd[156 + 11] = 2048 >> 8;
	rec = root; rec[0] = 34; rec[32] = 1;
	rec = root + 34; rec[0] = 46; rec[2] = 20; rec[10] = 40; rec[32] = 12; memcpy(rec + 33, "SYSTEM.CNF;1", 12);
	rec = root + 80; rec[0] = 46; rec[2] = 19; rec[10] = 5; rec[32] = 13; memcpy(rec + 33, "SLUS_209.46;1", 13);
	memcpy(iso + 20 * 2048, "BOOT2 = cdrom0:\\SLUS_209.46;1\r\nVER = 1.00\r\n", 40);
	memcpy(iso + 19 * 2048, "\x7f" "ELF!", 5);
	FILE *f = tmpfile();
	fwrite(iso, 1, sizeof(iso), f);
	unsigned n;
	assert(ra_hash(read_file, f, h, &n) && n == 5);
	assert(!strcmp(h, "db0955160c64a064f346b8c098996b21")); // python: md5(b"SLUS_209.46\x7fELF!")
	fclose(f);
	// watch lists: header + entries (+ chain tail)
	unsigned wl[16] = {RA_WATCH_MAGIC, RA_WATCH_VERSION, 3, 7, RA_WATCH_PACK(0x100000, 4), RA_WATCH_PACK(0x200001, 1),
	                   RA_WATCH_PACK(0x300002, 2), RA_NODE_MAGIC, 1, RA_NODE_PACK(0, 0, 4), 0x10};
	assert(ra_wl_check((unsigned char *)wl, 28) == 3);           // entries only
	assert(ra_wl_check((unsigned char *)wl, 44) == 3);           // with one node
	assert(!ra_wl_check((unsigned char *)wl, 40) && !ra_wl_check((unsigned char *)wl, 27)); // cut short
	wl[3] = 8, assert(!ra_wl_check((unsigned char *)wl, 28)), wl[3] = 7; // total does not add up
	wl[5] = RA_WATCH_PACK(0x200001, 3), assert(!ra_wl_check((unsigned char *)wl, 28)); // size 3
	wl[5] = RA_WATCH_PACK(0x200001, 1), wl[0] = 0, assert(!ra_wl_check((unsigned char *)wl, 28)); // magic
	// the client's /game answer: escapes, an earned one, a "title" outside the list that must not be taken
	static const char js[] = "{\"id\":1,\"title\":\"Game\",\"achievements\":[{\"id\":7,\"title\":\"Caf\\u00e9 \\\"Bar\\\"\","
	                         "\"description\":\"a\\/b {x}\",\"earned\":\"2026-10-03 12:00:00\",\"points\":10},"
	                         "{\"id\":8,\"title\":\"Two\",\"description\":\"\",\"earned\":\"\",\"points\":25}],\"x\":1}";
	ra_ach ach[4];
	assert(ra_parse_game(js, sizeof(js) - 1, ach, 4) == 2);
	assert(!strcmp(ach[0].title, "Caf\xc3\xa9 \"Bar\"") && !strcmp(ach[0].desc, "a/b {x}") && ach[0].points == 10);
	assert(ach[0].earned && !ach[1].earned && ach[1].points == 25 && !strcmp(ach[1].title, "Two"));
	assert(ra_parse_game(js, sizeof(js) - 1, ach, 1) == 1);          // capped
	assert(!ra_parse_game("{\"achievements\":[]}", 19, ach, 4));     // empty set
	const char *sub = "{\"subsets\":[{\"achievements\":30}],\"achievements\":[{\"id\":346622,\"title\":\"Raven\"}]}";
	assert(ra_parse_game(sub, strlen(sub), ach, 4) == 1 && ach[0].id == 346622); // Tekken 5: a subset's count first
	const char *game = getenv("RA_GAME"); // a saved /game?id= answer (`make test RA_GAME=<file>`)
	if (game && *game) {
		static char gj[1 << 20];
		static ra_ach all[1000];
		assert((f = fopen(game, "rb")));
		int n = fread(gj, 1, sizeof(gj), f), k = ra_parse_game(gj, n, all, 1000), pts = 0;
		fclose(f);
		for (int i = 0; i < k; i++) pts += all[i].points;
		printf("ra_parse_game %s: %d achievements, %d points, first \"%s\" (%s)\n", game, k, pts, k ? all[0].title : "",
		       k ? all[0].desc : "");
		assert(k > 0);
	}
	const char *real = getenv("RA_WL"); // Black's list from the client (`make test RA_WL=<file>`)
	if (real && *real) {
		static unsigned char b[1 << 16];
		assert((f = fopen(real, "rb")));
		int n = fread(b, 1, sizeof(b), f);
		fclose(f);
		printf("ra_wl_check %s: %d entries in %d bytes\n", real, ra_wl_check(b, n), n);
		assert(ra_wl_check(b, n) > 0);
	}
	if (argc > 1) { // a real ISO: compare by hand with rcheevos' rc_hash_ps2 (docs/phase16-results.md)
		assert((f = fopen(argv[1], "rb")));
		assert(ra_hash(read_file, f, h, &n));
		printf("ra_hash %s: %s (executable %u bytes)\n", argv[1], h, n);
		fclose(f);
	}
	puts("achievements selftest ok");
	return 0;
}
#endif