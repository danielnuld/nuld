#include "ra.h"
#include "settings.h"
#include "config.h"
#include "games.h"

// ---- achievements (phase 16, step 1): the selected PS2 game's RetroAchievements hash, cached in
// mass0:/nuld/ra/<serial>.txt with the ISO size, then the client on the home server asked about it; the loader
// thread does it after the covers, one game at a time, the latest selection first ----
volatile int ra_native, ra_sync_want; // stay 0 without the addon
volatile int ra_want = -1, ra_sema = -1, ra_down, ra_busy, ra_launching; // ra_down: 1 no network, 2 no client, 3 not signed in (toast once)
volatile char ra_state[MAXC];                      // 0 not asked, 1 working, then RA_SET.. (achievements.h)
short ra_count[MAXC];
// the Logros panel (○): one game's list at a time, loaded by the worker. st: 1 loading, 2 ready, -1 failed
ra_ach ra_list[RA_LIST_MAX];
volatile int ra_list_n, ra_list_for = -1, ra_list_st, ra_list_want = -1;
int ach_row = -1; // the panel's cursor, -1 = closed
// ponytail: HD Loader partitions and the disc drive have no ISO file to hash; a reader over them if wanted
// nor a server's game: its unlocks would have no file to go to
int ra_game_ok(int i)
{
	int t = src[(int)cv[i].src].type;
	return ra_on && ra_native && cv[i].kind == K_PS2 && t != SRC_HDL && t != SRC_UDPFS;
}

void ra_log(const char *fmt, ...) // the console has no printf: launcher.txt, for the gate
{
	char line[160];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(line, sizeof(line), fmt, ap);
	va_end(ap);
	printf("%s\n", line);
	FILE *fp = fopen(LOG_TXT, "a");
	if (fp) fprintf(fp, "nuld %s\n", line), fclose(fp);
}

int ra_hash_of(int i, char hash[33])
{
	char path[300];
	unsigned exe = 0;
	long long have = -1;
	*hash = 0;
	if (on_catalog(i)) { // phase 17: the catalog brought the hash; nothing is read over udpfs
		if (strlen(cv[i].hash) != 32) return RA_FAIL;
		return snprintf(hash, 33, "%s", cv[i].hash), 0;
	}
	snprintf(path, sizeof(path), "%s/%s", src[(int)cv[i].src].root, cv[i].path);
	int fd = fileXioOpen(path, FIO_O_RDONLY);
	if (fd < 0) { ra_log("ra: %s: cannot open %s (%d)", cv[i].serial, path, fd); return RA_FAIL; }
	long long size = fileXioLseek64(fd, 0, FIO_SEEK_END);
	snprintf(path, sizeof(path), "%s/%s.txt", RA_DIR, cv[i].serial);
	FILE *f = fopen(path, "r");
	if (f) {
		if (fscanf(f, "%32s %lld %u", hash, &have, &exe) != 3) have = -1;
		fclose(f);
	}
	if (have != size) { // first time, or another ISO under the same serial
		clock_t c0 = clock();
		static zso z;
		void *ctx;
		iso_read_fn rd = img_reader(&fd, &z, &ctx);
		int ok = ra_hash(rd, ctx, hash, &exe);
		ra_log("ra: %s hashed in %d ms: %s", cv[i].serial, (int)((clock() - c0) * 1000 / CLOCKS_PER_SEC), ok ? hash : "failed");
		if (!ok) { fileXioClose(fd); return RA_FAIL; }
		mkdir(RA_DIR, 0777);
		if ((f = fopen(path, "w"))) fprintf(f, "%s %lld %u\n", hash, size, exe), fclose(f);
	}
	fileXioClose(fd);
	snprintf(cv[i].hash, sizeof(cv[i].hash), "%s", hash);
	return 0;
}

int ra_game(int i)
{
	char hash[33];
	return ra_hash_of(i, hash) ? RA_FAIL : ra_native_game(i, hash);
}

void ra_load_list(int i) // worker
{
	int n = ra_native_list(i, ra_list, RA_LIST_MAX);
	ra_list_n = n > 0 ? n : 0;
	ra_log("ra: %s list: %d achievements", cv[i].serial, n);
	ra_list_st = n > 0 ? 2 : -1;
}
