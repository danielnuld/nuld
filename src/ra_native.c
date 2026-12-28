// RetroAchievements without a PC, the launcher's side (route C): the login, the set to a blob ee_core evaluates in the
// game, and the unlocks the game left in a file to the server. rapi.c has the formats, net_ca.c the check of who
// answers. Threads: the loader's worker does the network's part, one thing at a time; the icon thread only a login
// (its password comes from the web config) when achievements were off at boot and there is no worker; the render
// thread launches, with the worker stopped.
#include "ra.h"
#include "rapi.h"
#include "settings.h"
#include "config.h"
#include "games.h"
#include "saves.h"
#include "wizard.h"
#include "third_party/rac/racc.h"

#define SMALL_JSON (128 << 10)

volatile int ra_native, ra_sync_want;
static volatile int login_st; // 0, 1 asked (render thread -> worker), 2 done (back): user, token to config.ini
static char login_pw[130], login_user[RA_USER], login_token[RA_USER];
static volatile int login_drop; // another user was typed meanwhile
static volatile int left;     // this user's unlocks in the queue
static char msg[96];          // what went wrong last, in the server's words; "" = nothing
static int http;              // the last answer's status
static char fresh[MAXC];      // the set was downloaded since boot

static const char *file(const char *name, const char *ext) // under nuld/ra
{
	static char p[2][72];
	static int k;
	snprintf(p[k ^= 1], sizeof(p[0]), "%s/%s%s", RA_DIR, name, ext);
	return p[k];
}
#define QUEUE file("queue", ".bin")

static int me(char user[RA_USER], char token[RA_USER]) // 1 if somebody is signed in
{
	snprintf(user, RA_USER, "%s", set_get(&cfg, "logros", "usuario"));
	snprintf(token, RA_USER, "%s", set_get(&cfg, "logros", "token"));
	return *user && *token;
}

void ra_status(char *out, int n) // one line, for the panel and the web config
{
	char u[RA_USER], t[RA_USER];
	if (login_st) snprintf(out, n, "%s", _("Signing in..."));
	else if (*msg) snprintf(out, n, "%s", msg);
	else if (!me(u, t)) snprintf(out, n, "%s", _("Not signed in"));
	else if (left) snprintf(out, n, _("Signed in, %d to send"), left);
	else snprintf(out, n, "%s", _("Signed in"));
}

// one request, the answer in buf: 1 done, 0 refused, -1 no answer (msg says why). The form is wiped: it holds a
// password or a token
static int call(char *form, char *buf, int max, char **js, int *len, char code[32])
{
	char agent[24], err[80];
	int body = 0, r = -1;
	snprintf(agent, sizeof(agent), "NULD/%s", NULD_VERSION + 1);
	*code = 0, *len = 0;
	http = https_req(RA_HOST, "/dorequest.php", agent, form, buf, max - 1, &body, len);
	memset(form, 0, strlen(form));
	if (http < 0) snprintf(msg, sizeof(msg), "RetroAchievements: %s", net_err(http));
	else {
		*js = buf + body, (*js)[*len] = 0;
		r = ra_award_answer(*js, *len, err, sizeof(err), code, 32);
		if (r > 0) *msg = 0;
		else if (*err) snprintf(msg, sizeof(msg), "%s", err);
		else snprintf(msg, sizeof(msg), "RetroAchievements: HTTP %d", http);
	}
	if (r <= 0) ra_log("ra: %s [%s] (HTTP %d %s)", msg, code, http, http < 0 ? net_why : "");
	return r;
}

// ---- login ----
int ra_login_ask(const char *pw) // render thread (the web config): 1 if it is on its way, or there is nothing to do
{
	if (!*pw) return 1; // the page never has it: empty = no change
	if (login_st || strlen(pw) >= sizeof(login_pw) - 1) return 0;
	if (!*set_get(&cfg, "logros", "usuario")) return snprintf(msg, sizeof(msg), "%s", _("Enter the user first")), 0;
	snprintf(login_pw, sizeof(login_pw), "%s", pw);
	login_drop = 0, login_st = 1, SignalSema(ra_sema >= 0 ? ra_sema : icon_sema);
	return 1;
}

void ra_login_job(void) // worker, or the icon thread without one
{
	if (login_st != 1) return;
	vmc_busy = 1; // as vmc_remote: a launch sees it, or this sees the launch
	char form[600], user[RA_USER], code[32], *js, *buf = malloc(SMALL_JSON);
	int len, r = -1;
	snprintf(user, sizeof(user), "%s", set_get(&cfg, "logros", "usuario"));
	if (buf && !ra_launching && net_ready() == 0 && rq_login(form, sizeof(form), user, login_pw, NULL) > 0)
		r = call(form, buf, SMALL_JSON, &js, &len, code);
	else snprintf(msg, sizeof(msg), "%s", _("Couldn't sign in"));
	memset(login_pw, 0, sizeof(login_pw)), memset(form, 0, sizeof(form)); // used once, kept nowhere
	if (r == 1 && !(r = ra_login_answer(js, len, login_user, login_token))) snprintf(msg, sizeof(msg), "%s", _("Couldn't sign in"));
	if (buf) memset(buf, 0, SMALL_JSON);
	__asm__ volatile("" ::: "memory"); // the token was in the answer: without this gcc drops a memset before a free
	free(buf);
	ra_log("ra: login: %s", r == 1 ? "ok" : "failed");
	login_st = r == 1 ? 2 : 0;
	vmc_busy = 0;
}

void ra_login_poll(void) // render thread: a login that came through goes to config.ini
{
	if (login_st != 2) return;
	ini *c[2] = {&cfg, &w_cfg}; // the panel's copy too, or its save would undo it
	if (login_drop) { memset(login_token, 0, sizeof(login_token)), login_st = 0; return; }
	for (int k = 0; k < 2; k++) ini_set(c[k], "logros", "usuario", login_user), ini_set(c[k], "logros", "token", login_token);
	memset(login_token, 0, sizeof(login_token));
	login_st = 0, cfg_write_req = 1, SignalSema(icon_sema);
	for (int i = 0; i < ncv; i++)
		if (ra_state[i] == RA_NOSERVER) ra_state[i] = 0; // asked again
	ra_sync_want = 1;
	if (ra_sema >= 0) SignalSema(ra_sema);
}

void ra_logout(void) // render thread: another user was typed; the queue keeps what is the old one's
{
	ini_set(&cfg, "logros", "token", ""), ini_set(&w_cfg, "logros", "token", "");
	*msg = 0, left = 0, login_drop = 1;
}

// ---- unlocks: a game's file -> the queue -> the server ----
static const char *pending(int s) // the game writes next to its ISO: on its own device
{
	static char p[32];
	snprintf(p, sizeof(p), "%s/%s", src[s].root, RA_PENDING_FILE);
	return p;
}

void ra_collect_all(void) // worker, once: every device there is
{
	mkdir(RA_DIR, 0777);
	for (int s = 0; s < nsrc; s++) {
		if (src[s].type == SRC_HDL || src[s].type == SRC_UDPFS) continue;
		int n = ra_collect(pending(s), QUEUE);
		if (n) ra_log("ra: %s: %d unlocks%s", pending(s), n, n < 0 ? " could not be kept: the file stays" : " to send");
	}
	char u[RA_USER], t[RA_USER];
	if (me(u, t)) left = ra_queue_list(QUEUE, u, NULL, RA_QUEUE_MAX);
}

void ra_sync(void) // worker, when nothing else is asked: is the token still good, then what is waiting to be sent
{
	char user[RA_USER], token[RA_USER], form[600], code[32], *js;
	ra_unlock *q = malloc(RA_QUEUE_MAX * sizeof(*q));
	char *buf = malloc(SMALL_JSON);
	int len, r, n = 0, sent = 0;
	ra_busy = 1;
	if (!q || !buf || ra_launching || !me(user, token)) goto out;
	n = left = ra_queue_list(QUEUE, user, q, RA_QUEUE_MAX);
	if ((r = net_ready()) < 0) { ra_log("ra: no network (%d), %d unlocks wait", r, n); goto out; }
	if (rq_login(form, sizeof(form), user, NULL, token) < 0 || call(form, buf, SMALL_JSON, &js, &len, code) != 1) goto out;
	for (int i = 0; i < n && !ra_abort; i++) {
		if (rq_award(form, sizeof(form), user, token, q[i].id, q[i].hash, ra_ago(utc_now(), q[i].when)) < 0) continue;
		r = call(form, buf, SMALL_JSON, &js, &len, code);
		int no = r == 1 ? 0 : r < 0 ? -1 : ra_award_refused(http, code);
		if (no < 0) break;
		if (r == 1 || no) sent += ra_queue_del(QUEUE, user, q[i].id) && r == 1, left--;
		if (no) ra_log("ra: unlock %u will never be taken: dropped", q[i].id);
	}
	ra_log("ra: %d of %d unlocks sent", sent, n);
out:
	free(q), free(buf);
	ra_busy = 0;
}

// ---- a game's set ----
static struct { char *js; ra_def *d; int n; unsigned game; } set; // worker, or the render thread once it stopped
static unsigned ids[RA_SET_MAX];

static void set_free(void) { free(set.js), free(set.d), memset(&set, 0, sizeof(set)); }

static int set_load(const char *hash) // the cached set: how many achievements, -1 none (or damaged)
{
	set_free();
	return set.n = ra_set_load(file(hash, ".set"), &set.js, &set.game, &set.d);
}

static int set_fetch(int i, const char *hash, const char *user, const char *token) // to the cache: 1, 0 no set, -1 failed
{
	char form[600], code[32], *js, *buf = malloc(RA_SET_JSON);
	int len, r = -1;
	if (buf && rq_set(form, sizeof(form), user, token, hash) > 0) {
		r = call(form, buf, RA_SET_JSON, &js, &len, code);
		if (r == 0) r = http == 404 || !strcmp(code, "not_found") ? (*msg = 0) : -1; // a game RetroAchievements does not have
		else if (r == 1) r = ra_set_save(file(hash, ".set"), js, len) ? (fresh[i] = 1) : -1;
	}
	free(buf);
	return r;
}

static int unlocked(const char *hash, const char *user, const char *token, int play) // into ids: this user's
{ // play: asked with startsession (the site then shows the game being played). No network: as the last time
	char form[600], code[32], *js, *buf;
	int len, n = -1;
	if (net_alive() && (buf = malloc(SMALL_JSON))) {
		if ((play ? rq_session(form, sizeof(form), user, token, set.game, hash) : rq_unlocks(form, sizeof(form), user, token, set.game)) > 0 &&
		    call(form, buf, SMALL_JSON, &js, &len, code) == 1 && (n = ra_unlocks_answer(js, len, ids, RA_SET_MAX)) >= 0)
			ra_ids_save(file(hash, ".got"), user, ids, n);
		free(buf);
	}
	if (n < 0) n = ra_ids_load(file(hash, ".got"), user, ids, RA_SET_MAX);
	if (n < 0) n = 0;
	ra_unlock *q = malloc(RA_QUEUE_MAX * sizeof(*q)); // and what waits to be sent
	int k = q ? ra_queue_list(QUEUE, user, q, RA_QUEUE_MAX) : 0;
	for (int i = 0; i < k && n < RA_SET_MAX; i++) ids[n++] = q[i].id;
	free(q);
	return n;
}
static int has(unsigned id, int n) { while (n-- > 0) if (ids[n] == id) return 1; return 0; }

int ra_native_game(int i, const char *hash) // worker: has it achievements? The cache answers without a network
{
	char user[RA_USER], token[RA_USER];
	int n, r;
	if (!me(user, token)) return ra_down = 3, RA_NOSERVER;
	if ((n = set_load(hash)) <= 0) {
		if ((r = net_ready()) < 0) return ra_down = 1, ra_log("ra: no network (%d)", r), RA_NOSERVER;
		r = set_fetch(i, hash, user, token);
		n = r > 0 ? set_load(hash) : r;
	}
	ra_log("ra: %s %s: game %u, %d achievements", cv[i].serial, hash, set.game, n);
	set_free();
	return ra_count[i] = n > 0 ? n : 0, n > 0 ? RA_SET : n == 0 ? RA_NOSET : RA_FAIL;
}

static void cut(char *out, int n, const char *s) // whole UTF-8 characters
{
	int l = strlen(s);
	if (l >= n) for (l = n - 1; l && (s[l] & 0xC0) == 0x80;) l--;
	memcpy(out, s, l), out[l] = 0;
}

int ra_native_list(int i, ra_ach *out, int max) // worker: the panel's
{
	char user[RA_USER], token[RA_USER];
	if (!me(user, token)) return -1;
	if (!fresh[i] && net_alive()) set_fetch(i, cv[i].hash, user, token);
	int n = set_load(cv[i].hash), g = n > 0 ? unlocked(cv[i].hash, user, token, 0) : 0;
	if (n > max) n = max;
	for (int k = 0; k < n; k++) {
		memset(&out[k], 0, sizeof(out[k]));
		cut(out[k].title, sizeof(out[k].title), set.d[k].title), cut(out[k].desc, sizeof(out[k].desc), set.d[k].desc);
		out[k].id = set.d[k].id, out[k].points = set.d[k].points, out[k].earned = has(set.d[k].id, g);
	}
	set_free();
	return n;
}

// at launch (render thread, the worker stopped, the network still up if it was): the blob and the pending file;
// arg gets "-rac=<blob>". NULL if they are on; else why not, "" if the game has none
const char *ra_native_prepare(int i, char *arg, int an)
{
	char user[RA_USER], token[RA_USER], hash[33];
	const char *why = _("Not enough memory");
	int s = cv[i].src, n, g, k = 0, nok = 0, r = -1;
	uint32_t size = 0;
	unsigned c;
	racc_in *in = NULL;
	unsigned char *taken = NULL;
	void *blob = NULL;
	if (!me(user, token)) return _("Not signed in");
	if (ra_hash_of(i, hash)) return _("Couldn't read the game");
	mkdir(RA_DIR, 0777);
	if (ra_collect(pending(s), QUEUE) < 0) // the last game's unlocks are still in the file: not to be written over
		return ra_log("ra: %s could not be read or kept", pending(s)), _("Couldn't save the last game's unlocks");
	*msg = 0;
	if (!fresh[i] && net_alive()) r = set_fetch(i, hash, user, token);
	if ((n = set_load(hash)) <= 0) {
		why = n == 0 || r == 0 ? "" : *msg ? msg : _("Couldn't download them");
		goto out;
	}
	g = unlocked(hash, user, token, 1);
	if (!(in = malloc(n * sizeof(*in))) || !(taken = calloc(1, n))) goto out;
	for (int a = 0; a < n; a++)
		if (!has(set.d[a].id, g)) set.d[k] = set.d[a], in[k].id = set.d[a].id, in[k++].memaddr = set.d[a].mem;
	if (!k) { why = _("All of them unlocked already"); goto out; }
	if (!(blob = racc_compile(in, k, RA_BUDGET - k * RA_TITLE_SIZE - 8, &size, &nok, taken))) { if (!nok) why = _("None of them can be used here"); goto out; }
	__asm__ volatile("mfc0 %0, $9" : "=r"(c)); // COP0.Count: no two launches alike
	why = ra_blob_save(file("set", ".rac"), blob, size, set.d, taken, k) && ra_pending_new(pending(s), user, set.game, hash, utc_now(), c | 1) ? NULL : _("Couldn't write to the drive");
	snprintf(arg, an, "-rac=%s", file("set", ".rac"));
out:
	ra_log("ra: %s game %u: %d achievements, %d to earn, %d in %u bytes, pending %s: %s", cv[i].serial, set.game, n, k, nok, (unsigned)size,
	       pending(s), why ? "off" : "on");
	free(in), free(taken), free(blob), set_free();
	return why;
}
