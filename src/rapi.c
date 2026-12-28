// RetroAchievements without a PC (rapi.h). The requests and the signature follow rcheevos' src/api (MIT), the limits
// and the error codes RAWeb's app/Connect/Actions (what answers dorequest.php).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdarg.h>
#include "rapi.h"
#include "achievements.h"

#ifdef SELFTEST
static int cut_at, cut_n; // the self-test pulls the plug at the cut_at-th step
#define STEP(r) if (++cut_n == cut_at) return r
#else
#define STEP(r) (void)0
#endif

// ---- requests ----
static int form(char *b, int n, ...) // name, value, ..., NULL: URL-encoded; a NULL value is left out
{
	va_list ap;
	int k = 0;
	va_start(ap, n);
	for (const char *name, *v; (name = va_arg(ap, const char *));) {
		if (!(v = va_arg(ap, const char *))) continue;
		k += snprintf(b + k, n - k, "%s%s=", k ? "&" : "", name);
		for (; k < n - 4 && *v; v++) {
			unsigned char c = *v;
			if ((c >= '0' && c <= '9') || ((c | 32) >= 'a' && (c | 32) <= 'z') || strchr("-_.~", c)) b[k++] = c;
			else if (c == ' ') b[k++] = '+';
			else k += sprintf(b + k, "%%%02x", c);
		}
		if (k >= n - 4) { va_end(ap); return -1; }
	}
	va_end(ap);
	return b[k] = 0, k;
}
static const char *dec(char s[12], unsigned v) { return snprintf(s, 12, "%u", v), s; }

int rq_login(char *b, int n, const char *user, const char *pass, const char *token)
{
	return form(b, n, "r", "login2", "u", user, "p", pass, "t", pass ? NULL : token, NULL);
}
int rq_set(char *b, int n, const char *user, const char *token, const char *hash)
{
	return form(b, n, "r", "achievementsets", "u", user, "t", token, "m", hash, "v", "2", NULL);
}
int rq_unlocks(char *b, int n, const char *user, const char *token, unsigned game)
{
	char g[12];
	return form(b, n, "r", "unlocks", "u", user, "t", token, "g", dec(g, game), "h", "0", NULL);
}
int rq_session(char *b, int n, const char *user, const char *token, unsigned game, const char *hash)
{
	char g[12]; // l: the rcheevos the triggers are read with (third_party/rcheevos)
	return form(b, n, "r", "startsession", "u", user, "t", token, "g", dec(g, game), "h", "0", "m", hash, "l", "12.5", NULL);
}
int rq_award(char *b, int n, const char *user, const char *token, unsigned id, const char *hash, unsigned ago)
{
	char a[12], o[12], s[RA_USER + 40], v[33];
	dec(a, id), dec(o, ago);
	if (snprintf(s, sizeof(s), "%s%s0%s%s", a, user, ago ? a : "", ago ? o : "") >= (int)sizeof(s)) return -1;
	ra_md5(s, v);
	return form(b, n, "r", "awardachievement", "u", user, "t", token, "a", a, "h", "0", "m", hash, "o", ago ? o : NULL, "v", v, NULL);
}

unsigned ra_ago(unsigned now, unsigned when)
{
	return !now || !when || now <= when ? 0 : now - when < RA_AGO_MAX ? now - when : RA_AGO_MAX;
}

// ---- answers: a value is where it starts, inside js ----
static const char *ws(const char *p, const char *e)
{
	while (p < e && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) p++;
	return p;
}

static const char *skip(const char *p, const char *e) // past the value at p, NULL if it is broken or cut
{
	int depth = 0;
	do {
		if ((p = ws(p, e)) >= e) return NULL;
		if (*p == '"') {
			for (p++; p < e && *p != '"'; p++) p += *p == '\\';
			if (p++ >= e) return NULL;
		} else if (*p == '{' || *p == '[') depth++, p++;
		else if (*p == '}' || *p == ']' || *p == ',' || *p == ':') {
			if (!depth) return NULL;
			depth -= *p == '}' || *p == ']', p++;
		} else {
			const char *q = p;
			while (p < e && *p > ' ' && !strchr("{}[],:\"", *p)) p++;
			if (p == q) return NULL;
		}
	} while (depth);
	return p;
}

static const char *get(const char *o, const char *e, const char *key) // the value of the object's own key, NULL if none
{
	int kl = strlen(key);
	if (!o || (o = ws(o, e)) >= e || *o != '{') return NULL;
	do {
		const char *k = ws(o + 1, e), *ke = k < e && *k == '"' ? skip(k, e) : NULL, *v;
		if (!ke || (v = ws(ke, e)) >= e || *v != ':') return NULL;
		v = ws(v + 1, e);
		if (!(o = skip(v, e))) return NULL;
		if (ke - k - 2 == kl && !memcmp(k + 1, key, kl)) return v;
		o = ws(o, e);
	} while (o < e && *o == ',');
	return NULL;
}

static const char *item(const char **p, const char *e) // *p: the array, then after each item. NULL at its end
{
	if (!*p || *p >= e || (**p != '[' && **p != ',')) return NULL;
	const char *v = ws(*p + 1, e);
	*p = v < e ? skip(v, e) : NULL;
	if (*p) *p = ws(*p, e);
	return *p ? v : NULL;
}

static unsigned num(const char *v) { return v && *v >= '0' && *v <= '9' ? strtoul(v, NULL, 10) : 0; }
static void str(const char *v, const char *e, char *out, int n)
{
	*out = 0;
	if (v && *v == '"') ra_json_str(v + 1, e, out, n);
}

int ra_ok(const char *js, int n, char *err, int en, char *code, int cn)
{
	const char *e = js + n, *s = get(js, e, "Success");
	str(get(js, e, "Error"), e, err, en), str(get(js, e, "Code"), e, code, cn);
	return !skip(js, e) || (!s && !*err) ? -1 : s && !strncmp(s, "true", 4);
}

static int plain(const char *s) // fits config.ini: one word, not a comment
{
	if (!*s) return 0;
	for (; *s; s++)
		if (*s <= ' ' || *s > '~' || *s == ';' || *s == '#' || *s == '"') return 0;
	return 1;
}

int ra_login_answer(const char *js, int n, char user[RA_USER], char token[RA_USER])
{
	char u[RA_USER + 1], t[RA_USER + 1]; // one more: a longer one is refused, not cut
	str(get(js, js + n, "User"), js + n, u, sizeof(u)), str(get(js, js + n, "Token"), js + n, t, sizeof(t));
	if (!plain(u) || !plain(t) || strlen(u) >= RA_USER || strlen(t) >= RA_USER) return 0;
	return strcpy(user, u), strcpy(token, t), 1;
}

int ra_award_answer(const char *js, int n, char *err, int en, char *code, int cn)
{
	int r = ra_ok(js, n, err, en, code, cn);
	return r || strncmp(err, "User already has", 16) ? r : 1; // rcheevos looks for these words, and RAWeb keeps them
}

int ra_award_refused(int http, const char *code) // RAWeb's AwardAchievementsAction
{
	static const char *const gone[] = {"not_found", "invalid_state", "unsupported_system"};
	for (int i = 0; i < 3; i++) if (!strcmp(code, gone[i])) return 1;
	return http == 401 || http == 403 || http == 429 || http >= 500 ? -1 : 0;
}

int ra_unlocks_answer(const char *js, int n, unsigned *id, int max)
{
	static const char *const keys[] = {"UserUnlocks", "Unlocks", "HardcoreUnlocks"};
	const char *e = js + n, *v;
	int k = 0, any = 0;
	for (int i = 0; i < 3; i++) {
		const char *p = get(js, e, keys[i]);
		any |= p != NULL;
		while (k < max && (v = item(&p, e)))
			if ((id[k] = num(*v == '{' ? get(v, e, "ID") : v)) && id[k] < RA_WARNING) k++;
	}
	return any ? k : -1;
}

#define SETS 32
static int lists(const char *js, int n, unsigned *game, const char **a) // the "Achievements" arrays; -1 if it is no set
{
	const char *e = js + n, *sets = get(js, e, "Sets"), *pd = get(js, e, "PatchData"), *v;
	int k = 0;
	if (!skip(js, e)) return -1; // cut
	*game = num(pd ? get(pd, e, "ID") : get(js, e, "GameId"));
	if (pd && (a[0] = get(pd, e, "Achievements"))) k = 1;
	while (k < SETS && (v = item(&sets, e)))
		if ((a[k] = get(v, e, "Achievements"))) k++;
	return *game && (pd ? k == 1 : get(js, e, "Sets") != NULL) ? k : -1;
}

int ra_set_parse(char *js, int n, unsigned *game, ra_def *out, int max)
{
	static const char *const keys[3] = {"Title", "Description", "MemAddr"};
	const char *a[SETS], *e = js + n, *v;
	int k = 0, m = lists(js, n, game, a);
	for (int i = 0; i < m; i++)
		while (k < max && (v = item(&a[i], e))) {
			ra_def *d = &out[k];
			char *s[3];
			d->id = num(get(v, e, "ID")), d->points = num(get(v, e, "Points"));
			if (!d->id || d->id >= RA_WARNING || num(get(v, e, "Flags")) != 3) continue; // 3: official
			for (int f = 0; f < 3; f++) s[f] = (char *)get(v, e, keys[f]);
			if (!s[0] || !s[1] || !s[2] || *s[0] != '"' || *s[1] != '"' || *s[2] != '"') continue;
			for (int f = 0; f < 3; f++) ra_json_str(s[f] + 1, e, s[f], n); // never longer than it was
			d->title = s[0], d->desc = s[1], d->mem = s[2];
			k++;
		}
	return m < 0 ? -1 : k;
}

int ra_set_save(const char *path, const char *js, int n)
{
	const char *a[SETS];
	unsigned game;
	char tmp[80];
	int m = lists(js, n, &game, a);
	snprintf(tmp, sizeof(tmp), "%s.tmp", path);
	FILE *f = m < 0 ? NULL : fopen(tmp, "wb");
	if (!f) return 0;
	fprintf(f, "{\"Success\":true,\"GameId\":%u,\"Sets\":[", game);
	for (int i = 0; i < m; i++) {
		const char *end = skip(a[i], js + n);
		fprintf(f, "%s{\"Achievements\":", i ? "," : ""), fwrite(a[i], 1, end - a[i], f), fputs("}", f);
	}
	int ok = fputs("]}", f) >= 0 && !ferror(f);
	if (!((fclose(f) == 0) & ok)) return remove(tmp), 0; // the drive is full: the old one stays
	STEP(0);
	remove(path); // FAT renames over nothing
	STEP(0);
	rename(tmp, path); // or it stays .tmp, on a driver that cannot: ra_set_load reads that too
	return 1;
}

int ra_set_load(const char *path, char **js, unsigned *game, ra_def **d)
{
	char p[80];
	int r = -1;
	*js = NULL, *d = malloc(RA_SET_MAX * sizeof(**d));
	for (int k = 0; *d && k < 2 && r < 0; k++) {
		snprintf(p, sizeof(p), k ? "%s.tmp" : "%s", path);
		FILE *f = fopen(p, "rb");
		if (!f) continue;
		fseek(f, 0, SEEK_END);
		long n = ftell(f);
		fseek(f, 0, SEEK_SET);
		free(*js), *js = n > 0 && n < RA_SET_JSON ? malloc(n + 1) : NULL;
		if (*js && fread(*js, n, 1, f) == 1) (*js)[n] = 0, r = ra_set_parse(*js, n, game, *d, RA_SET_MAX);
		fclose(f);
	}
	return r;
}

int ra_ids_save(const char *path, const char *user, const unsigned *id, int n)
{
	FILE *f = fopen(path, "w");
	if (!f) return 0;
	fprintf(f, "%s\n", user);
	for (int i = 0; i < n; i++) fprintf(f, "%u\n", id[i]);
	return fclose(f) == 0;
}

int ra_ids_load(const char *path, const char *user, unsigned *id, int max)
{
	char u[RA_USER + 1];
	int n = 0;
	FILE *f = fopen(path, "r");
	if (!f) return -1;
	if (fscanf(f, "%64s", u) != 1 || strcasecmp(u, user)) n = -1;
	else while (n < max && fscanf(f, "%u", &id[n]) == 1) n++;
	fclose(f);
	return n;
}

// ---- the files between a game and the server ----
#define QUEUE_MAGIC 0x31514152 // "RAQ1"

static int live(const ra_unlock *u)
{
	return u->magic == QUEUE_MAGIC && u->id && *u->user && memchr(u->user, 0, sizeof(u->user)) && memchr(u->hash, 0, sizeof(u->hash));
}
static int same(const ra_unlock *u, const char *user, unsigned id) { return live(u) && u->id == id && !strcasecmp(u->user, user); }

static int put(FILE *f, int slot, const ra_unlock *u) // and closes f
{
	int ok = fseek(f, slot * (long)sizeof(*u), SEEK_SET) == 0 && fwrite(u, sizeof(*u), 1, f) == 1;
	return (fclose(f) == 0) & ok;
}

int ra_queue_add(const char *path, const ra_unlock *u)
{
	ra_unlock x;
	int n = 0, hole = -1;
	FILE *f = fopen(path, "r+b");
	if (!f && (f = fopen(path, "rb"))) return fclose(f), -1; // there but not writable: never made anew
	if (!f && !(f = fopen(path, "w+b"))) return -1;
	for (; fread(&x, sizeof(x), 1, f) == 1; n++) {
		if (same(&x, u->user, u->id)) return fclose(f), 0;
		if (hole < 0 && !live(&x)) hole = n;
	}
	if (ferror(f) || (hole < 0 && n >= RA_QUEUE_MAX)) return fclose(f), -1;
	x = *u, x.magic = QUEUE_MAGIC;
	return put(f, hole < 0 ? n : hole, &x) ? 1 : -1;
}

int ra_queue_list(const char *path, const char *user, ra_unlock *out, int max)
{
	ra_unlock x;
	int n = 0;
	FILE *f = fopen(path, "rb");
	while (f && n < max && fread(&x, sizeof(x), 1, f) == 1)
		if (live(&x) && !strcasecmp(x.user, user)) {
			if (out) out[n] = x;
			n++;
		}
	if (f) fclose(f);
	return n;
}

int ra_queue_del(const char *path, const char *user, unsigned id)
{
	ra_unlock x;
	FILE *f = fopen(path, "r+b");
	if (!f) return 0;
	for (int n = 0; fread(&x, sizeof(x), 1, f) == 1; n++)
		if (same(&x, user, id)) return memset(&x, 0, sizeof(x)), put(f, n, &x);
	fclose(f);
	return 1;
}

int ra_collect(const char *pend, const char *queue)
{
	struct { struct ra_pending p; struct ra_session s; } b;
	FILE *f = fopen(pend, "rb");
	if (!f) return 0;
	fseek(f, 0, SEEK_END);
	long size = ftell(f);
	fseek(f, 0, SEEK_SET);
	int ok = size < (long)sizeof(b) || fread(&b, sizeof(b), 1, f) == 1;
	fclose(f);
	if (!ok) return -1;
	const char *user = (const char *)b.s.pad; // ra_pending_new put it there: the login may have changed since
	if (size < (long)sizeof(b) || b.p.magic != RA_PENDING_MAGIC || b.s.magic != RA_SESSION_MAGIC || !b.s.session ||
	    b.p.session != b.s.session || b.p.game_id != b.s.game_id || !b.p.count || b.p.count > RA_PENDING_MAX ||
	    !memchr(user, 0, RA_USER) || !*user || !memchr(b.s.hash, 0, sizeof(b.s.hash))) return 0;
	for (unsigned i = 0; i < b.p.count; i++) {
		ra_unlock u = {.id = b.p.e[i].id, .game = b.s.game_id, .when = b.s.start ? b.s.start + b.p.e[i].seconds : 0};
		if (!u.id || u.id >= RA_WARNING) continue;
		strcpy(u.user, user), strcpy(u.hash, b.s.hash);
		STEP(-1);
		// added, closed, and seen there by another open: only then may the game's copy go
		if (ra_queue_add(queue, &u) < 0 || ra_queue_add(queue, &u) != 0) return -1;
	}
	STEP(-1);
	if (!(f = fopen(pend, "r+b"))) return -1;
	int n = b.p.count;
	memset(&b.p, 0, sizeof(b.p));
	ok = fwrite(&b.p, sizeof(b.p), 1, f) == 1;
	return (fclose(f) == 0) & ok ? n : -1;
}

int ra_pending_new(const char *path, const char *user, unsigned game, const char *hash, unsigned start, unsigned session)
{
	struct { struct ra_pending p; struct ra_session s; } b;
	memset(&b, 0, sizeof(b));
	b.s.magic = RA_SESSION_MAGIC, b.s.session = session ? session : 1, b.s.game_id = game, b.s.start = start;
	snprintf(b.s.hash, sizeof(b.s.hash), "%s", hash), snprintf((char *)b.s.pad, RA_USER, "%s", user);
	FILE *f = fopen(path, "r+b"); // over itself when it is there: the file does not move
	if (!f) f = fopen(path, "wb");
	int ok = f && fwrite(&b, sizeof(b), 1, f) == 1;
	if (f) ok &= fclose(f) == 0;
	return ok;
}

int ra_blob_save(const char *path, const void *blob, unsigned size, const ra_def *d, const unsigned char *taken, int n)
{
	struct { unsigned id; char title[RA_TITLE]; } t;
	_Static_assert(sizeof(t) == RA_TITLE_SIZE, "EEC_RA_TITLE");
	unsigned tail[2] = {0, 0x4C544152}; // "RATL"
	FILE *f = fopen(path, "wb");
	if (!f) return 0;
	fwrite(blob, size, 1, f), fwrite("\0\0", 1, -size & 3, f); // the titles are read as words
	for (int i = 0; i < n; i++) {
		if (!taken[i]) continue;
		t.id = d[i].id, ra_notice_text(d[i].title, t.title);
		t.title[RA_TITLE - 2] = 0, t.title[RA_TITLE - 1] = d[i].points < 0 ? 0 : d[i].points > 255 ? 255 : d[i].points;
		fwrite(&t, sizeof(t), 1, f), tail[0]++;
	}
	int ok = fwrite(tail, 8, 1, f) == 1 && !ferror(f);
	return (fclose(f) == 0) & ok;
}

#ifdef SELFTEST // host check: make test (with achievements.c, achievements_io.c, iso.c and the compiler)
#include <assert.h>
#include <unistd.h>
#include <sys/stat.h>
#include "third_party/rac/racc.h"
#define RQ(want, ...) (assert((__VA_ARGS__) == (int)strlen(want)), assert(!strcmp(b, want)))
#define P "/tmp/nuld_test/ra_pend"
#define Q "/tmp/nuld_test/ra_queue"

static void game_unlocks(unsigned session, unsigned game, int n, unsigned first) // what the fork does in the game
{
	struct ra_pending p = {RA_PENDING_MAGIC, session, game, n};
	for (int i = 0; i < n; i++) p.e[i].id = first + i, p.e[i].seconds = 100 * i;
	FILE *f = fopen(P, "r+b");
	assert(f && fwrite(&p, sizeof(p), 1, f) == 1 && fclose(f) == 0);
}
static int sector0_clear(void)
{
	unsigned char s[1024];
	int z = 1;
	FILE *f = fopen(P, "rb");
	assert(f && fread(s, 1, 1024, f) == 1024 && fgetc(f) == EOF), fclose(f);
	for (int i = 0; i < 512; i++) z &= !s[i];
	return z;
}

int main(void)
{
	char b[600], err[64], code[32], u[RA_USER], t[RA_USER];
	// rcheevos' own test vectors (test/api/test_rc_api_user.c, test_rc_api_runtime.c)
	RQ("r=login2&u=Username&p=Pa%24%24w0rd%21", rq_login(b, sizeof(b), "Username", "Pa$$w0rd!", "x"));
	RQ("r=login2&u=Username&t=ABCDEFGHIJKLMNOP", rq_login(b, sizeof(b), "Username", NULL, "ABCDEFGHIJKLMNOP"));
	RQ("r=achievementsets&u=Username&t=API_TOKEN&m=ABCDEF0123456789&v=2", rq_set(b, sizeof(b), "Username", "API_TOKEN", "ABCDEF0123456789"));
	RQ("r=unlocks&u=Username&t=API_TOKEN&g=1234&h=0", rq_unlocks(b, sizeof(b), "Username", "API_TOKEN", 1234));
	RQ("r=startsession&u=Username&t=API_TOKEN&g=1234&h=0&m=ABCDEF0123456789&l=12.5", rq_session(b, sizeof(b), "Username", "API_TOKEN", 1234, "ABCDEF0123456789"));
	RQ("r=awardachievement&u=Username&t=API_TOKEN&a=1234&h=0&m=ABABCBCBDEDEFFFF&v=ed81d6ecf825f8cbe3ae1edace098892", rq_award(b, sizeof(b), "Username", "API_TOKEN", 1234, "ABABCBCBDEDEFFFF", 0));
	RQ("r=awardachievement&u=Username&t=API_TOKEN&a=1234&h=0&m=ABCDEF0123456789&o=17&v=3fc1d9e9a8b93fd2d9b2e58be18c7c7c", rq_award(b, sizeof(b), "Username", "API_TOKEN", 1234, "ABCDEF0123456789", 17));
	for (int n = 5; n < 60; n++) memset(b, 'x', sizeof(b)), assert(rq_login(b, n, "Username", "\x01\x02\x03\x04\x05\x06\x07\x08\x09 aaaaaaaaaaaaaaaaaa", NULL) < 0 && b[n] == 'x');
	assert(ra_ago(1000, 400) == 600 && !ra_ago(400, 1000) && !ra_ago(0, 5) && !ra_ago(5, 0) && ra_ago(2000000000, 1) == RA_AGO_MAX);

	// answers, whole and cut at every byte, and with every byte broken: no read past the end (make test: -fsanitize)
#define OK(s) ra_ok(s, strlen(s), err, sizeof(err), code, sizeof(code))
	assert(OK("{\"Success\":true}") == 1 && OK("{\"Success\": false, \"Status\":401,\"Code\":\"expired_token\",\"Error\":\"Log in \\\"again\\\".\"}") == 0);
	assert(!strcmp(err, "Log in \"again\".") && !strcmp(code, "expired_token"));
	assert(OK("<html>403</html>") == -1 && OK("") == -1 && OK("[]") == -1 && OK("{\"x\":{\"Success\":true}}") == -1 && OK("{\"Success\":true") == -1);
	assert(OK("{\"Error\":\"no\"}") == 0);
	const char *lg = "{\"Success\":true,\"User\":\"USER\",\"Token\":\"ApiTOKEN\",\"Score\":1234}";
	assert(ra_login_answer(lg, strlen(lg), u, t) && !strcmp(u, "USER") && !strcmp(t, "ApiTOKEN"));
	lg = "{\"Success\":true,\"User\":\"U\",\"Token\":\"a;b\"}", assert(!ra_login_answer(lg, strlen(lg), u, t));
	lg = "{\"User\":\"U\",\"Token\":\"0123456789012345678901234567890123456789012345678901234567890123\"}", assert(!ra_login_answer(lg, strlen(lg), u, t)); // 64
#define AW(s) ra_award_answer(s, strlen(s), err, sizeof(err), code, sizeof(code))
	assert(AW("{\"Success\":true,\"Score\":119102,\"AchievementID\":56481}") == 1);
	assert(AW("{\"Success\":false,\"Error\":\"User already has this achievement awarded.\",\"Score\":1}") == 1);
	assert(AW("{\"Success\":false,\"Error\":\"Achievement not found\"}") == 0 && AW("{\"Success\"") == -1);
	assert(AW("{\"Success\":false,\"Status\":409,\"Code\":\"invalid_state\",\"Error\":\"Unpromoted achievements cannot be unlocked.\"}") == 0 && ra_award_refused(409, code) == 1);
	assert(ra_award_refused(404, "not_found") == 1 && ra_award_refused(403, "unsupported_system") == 1 && !ra_award_refused(422, "invalid_parameter") && !ra_award_refused(200, ""));
	assert(ra_award_refused(401, "expired_token") < 0 && ra_award_refused(403, "unsupported_client") < 0 && ra_award_refused(403, "access_denied") < 0 && ra_award_refused(429, "") < 0 && ra_award_refused(503, "") < 0);
	unsigned id[8];
	const char *un = "{\"Success\":true,\"HardcoreUnlocks\":[{\"ID\":111,\"When\":1234567890}],\"Unlocks\":[{\"ID\":112,\"When\":1},{\"ID\":101000001,\"When\":1}],\"ServerNow\":2}";
	assert(ra_unlocks_answer(un, strlen(un), id, 8) == 2 && id[0] == 112 && id[1] == 111 && ra_unlocks_answer(un, strlen(un), id, 1) == 1);
	un = "{\"Success\":true,\"UserUnlocks\":[5,6 , 7],\"GameID\":2}", assert(ra_unlocks_answer(un, strlen(un), id, 8) == 3 && id[2] == 7);
	un = "{\"Success\":true}", assert(ra_unlocks_answer(un, strlen(un), id, 8) == -1);

	static const char set[] = "{\"Success\":true,\"GameId\":953,\"Title\":\"G \\\"Achievements\\\":[\",\"Sets\":[{\"Title\":\"a\",\"Achievements\":["
		"{\"ID\":101000001,\"MemAddr\":\"1=1.300.\",\"Title\":\"Warning: Unknown Emulator\",\"Description\":\"\",\"Points\":0,\"Flags\":3},"
		"{\"ID\":7,\"MemAddr\":\"0xH00100000=1_A:0xX00100010\\/2_0xH00100001>5\",\"Title\":\"Caf\\u00e9 }],{\",\"Description\":\"d\",\"Points\":10,\"Flags\":3,\"Type\":null},"
		"{\"ID\":8,\"MemAddr\":\"0xH1=1\",\"Title\":\"Unofficial\",\"Description\":\"\",\"Points\":5,\"Flags\":5}],\"Leaderboards\":[{\"ID\":1}]},"
		"{\"Achievements\":[{\"ID\":9,\"MemAddr\":\"nonsense\",\"Title\":\"Bonus\",\"Description\":\"\",\"Points\":1,\"Flags\":3}]}],\"RichPresencePatch\":\"\"}";
	char s[sizeof(set)];
	ra_def d[8];
	unsigned game;
	strcpy(s, set), assert(ra_set_parse(s, strlen(s), &game, d, 8) == 2 && game == 953);
	assert(d[0].id == 7 && d[0].points == 10 && !strcmp(d[0].title, "Caf\xC3\xA9 }],{") && strstr(d[0].mem, "0010/2_") && d[1].id == 9);
	racc_in in[2] = {{d[0].id, d[0].mem}, {d[1].id, d[1].mem}};
	unsigned size;
	int nok;
	unsigned char taken[2];
	void *blob = racc_compile(in, 2, 160 * 1024, &size, &nok, taken);
	assert(blob && nok == 1 && taken[0] && !taken[1] && *(unsigned *)blob == RAC_MAGIC);
	assert(ra_blob_save(P, blob, size, d, taken, 2)), free(blob);
	FILE *f = fopen(P, "rb");
	unsigned w[10];
	assert(f && !fseek(f, -40, SEEK_END) && ftell(f) == (long)((size + 3) & ~3) && fread(w, 1, sizeof(w), f) == 40), fclose(f);
	assert(w[0] == 7 && !strcmp((char *)&w[1], "CAFE ?],?") && ((unsigned char *)w)[31] == 10 && w[8] == 1 && w[9] == 0x4C544152);
	remove(P), assert(ra_set_save(P, set, strlen(set)) && (f = fopen(P, "rb"))); // the cached copy says the same
	int n = fread(s, 1, sizeof(s) - 1, f);
	s[n] = 0, fclose(f);
	assert(!strstr(s, "Leaderboards") && ra_set_parse(s, n, &game, d, 8) == 2 && game == 953 && d[1].id == 9);
	static const char patch[] = "{\"Success\":true,\"PatchData\":{\"ID\":3,\"Achievements\":[{\"ID\":7,\"MemAddr\":\"0xH1=1\",\"Title\":\"t\",\"Description\":\"\",\"Points\":1,\"Flags\":3}]}}";
	strcpy(s, patch), assert(ra_set_parse(s, strlen(s), &game, d, 8) == 1 && game == 3);
	char *js;
	ra_def *dd;
#define LOAD(want) assert(ra_set_load(P, &js, &game, &dd) == (want)), free(js), free(dd)
	for (cut_at = 1; cut_at <= 3; cut_at++) { // over a good one, the plug pulled: the old set or the new one, never none
		remove(P), cut_n = 1000, assert(ra_set_save(P, set, strlen(set))), cut_n = 0;
		assert(ra_set_save(P, patch, strlen(patch)) == (cut_at == 3));
		LOAD(cut_at == 1 ? 2 : 1), assert(game == (cut_at == 1 ? 953 : 3));
	}
	cut_at = 0, f = fopen(P ".tmp", "wb"), fputs("{\"Success\":tr", f), fclose(f), LOAD(1); // torn while written: the old one
	remove(P), LOAD(-1), remove(P ".tmp"), LOAD(-1);
	assert(mkdir(P ".tmp", 0777) == 0 && ra_set_save(P, set, strlen(set)) == 0), rmdir(P ".tmp"); // cannot be written
	for (int k = 0; k < (int)sizeof(set) - 1; k++) { // malloc'd to size: the sanitizer sees the first byte past it
		char *c = malloc(k + 1);
		memcpy(c, set, k), c[k] = 0;
		assert(ra_set_parse(c, k, &game, d, 8) == -1), free(c);
		for (int r = 0; r < 4; r++) {
			c = malloc(sizeof(set)), memcpy(c, set, sizeof(set)), c[k] = "\"\\{\0"[r];
			ra_unlocks_answer(c, sizeof(set) - 1, id, 8), ra_ok(c, sizeof(set) - 1, err, 8, code, 2);
			ra_set_parse(c, sizeof(set) - 1, &game, d, 8), free(c);
		}
	}
	unsigned got[3] = {5, 9, 7};
	assert(ra_ids_save(P, "Ana", got, 3) && ra_ids_load(P, "ana", id, 8) == 3 && id[1] == 9 && ra_ids_load(P, "Eva", id, 8) == -1);

	// a game's unlocks to the queue, the plug pulled at every step: after the next start each is there once
	for (cut_at = 1;; cut_at++) {
		remove(P), remove(Q), cut_n = 0;
		assert(ra_collect(P, Q) == 0 && ra_pending_new(P, "Ana", 953, "0123456789abcdef0123456789abcdef", 1000, 77) && sector0_clear());
		assert(ra_collect(P, Q) == 0); // nothing unlocked
		game_unlocks(77, 953, 3, 20);
		int r = ra_collect(P, Q), cut = r < 0;
		assert(sector0_clear() == !cut);
		cut_n = 1000; // the next start, without a cut
		if (cut) assert(ra_collect(P, Q) == 3);
		ra_unlock q[8];
		assert(sector0_clear() && ra_collect(P, Q) == 0 && ra_queue_list(Q, "ana", q, 8) == 3 && !ra_queue_list(Q, "Eva", q, 8));
		assert(q[2].id == 22 && q[2].when == 1200 && q[2].game == 953 && strlen(q[2].hash) == 32);
		if (!cut) break;
	}
	assert(cut_at == 5); // three unlocks and the clearing
	cut_at = 0;
	// not a session's: ignored, and another game's or a broken count too
	game_unlocks(78, 953, 1, 30), assert(ra_collect(P, Q) == 0);
	game_unlocks(77, 954, 1, 30), assert(ra_collect(P, Q) == 0);
	game_unlocks(77, 953, 62, 30), f = fopen(P, "r+b"), fseek(f, 12, SEEK_SET), fputc(63, f), fclose(f), assert(ra_collect(P, Q) == 0);
	// another user, the clock not set; a sent one's slot is used again; sending twice does no harm
	assert(ra_pending_new(P, "Eva", 1, "h", 0, 5)), game_unlocks(5, 1, 1, 20), assert(ra_collect(P, Q) == 1);
	ra_unlock q[8];
	assert(ra_queue_list(Q, "Eva", q, 8) == 1 && !q[0].when && ra_queue_list(Q, "Ana", NULL, 8) == 3);
	assert(ra_queue_del(Q, "Ana", 21) && ra_queue_del(Q, "Ana", 21) && ra_queue_list(Q, "Ana", q, 8) == 2 && ra_queue_list(Q, "Eva", NULL, 8) == 1);
	assert(ra_pending_new(P, "Ana", 1, "h", 0, 6)), game_unlocks(6, 1, 1, 40), assert(ra_collect(P, Q) == 1);
	assert((f = fopen(Q, "rb")) && !fseek(f, 0, SEEK_END) && ftell(f) == 4 * 128), fclose(f);
	// full: nothing is lost, the game's file stays
	ra_unlock fill = {.game = 1, .user = "Ana", .hash = "h"};
	for (int i = 0; i < RA_QUEUE_MAX; i++) fill.id = 1000 + i, ra_queue_add(Q, &fill);
	assert(ra_pending_new(P, "Ana", 1, "h", 0, 7)), game_unlocks(7, 1, 1, 50), assert(ra_collect(P, Q) == -1 && !sector0_clear());
	remove(P), remove(Q);
	puts("rapi selftest ok");
	return 0;
}
#endif
