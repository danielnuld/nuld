#pragma once
// RetroAchievements without a PC (route C): the requests as rcheevos' rapi makes them, the server's answers, and the
// files between a game and its unlocks being sent. No console and no network here: `make test` runs all of it.
// Every answer and every file is untrusted: lengths are checked, nothing is copied without a limit.
#include "third_party/rac/ra_pending.h"

#define RA_USER 64            // a user name or a token with its NUL (INI_VAL)
#define RA_WARNING 101000001u // ids from here on are the server's notices ("Unknown Emulator"), not achievements
#define RA_AGO_MAX (14 * 24 * 60 * 60) // the server cuts "o" there and then rejects its signature: cut before signing
#define RA_SET_MAX 1000
#define RA_SET_JSON (2 << 20) // the largest answer taken; the largest seen is 1.2 MB, most of it rich presence

// a request's body into b: its length, -1 if it does not fit
int rq_login(char *b, int n, const char *user, const char *pass, const char *token); // pass, or NULL and the token
int rq_set(char *b, int n, const char *user, const char *token, const char *hash);
int rq_unlocks(char *b, int n, const char *user, const char *token, unsigned game);
int rq_session(char *b, int n, const char *user, const char *token, unsigned game, const char *hash);
int rq_award(char *b, int n, const char *user, const char *token, unsigned id, const char *hash, unsigned ago);
unsigned ra_ago(unsigned now, unsigned when); // seconds since the unlock, 0 = not known (left out)

// answers: js[0..n), and js[n] = 0. ra_ok: 1 success; 0 refused, with the server's words in err and its code (""
// if none) in code; -1 not an answer
int ra_ok(const char *js, int n, char *err, int en, char *code, int cn);
int ra_login_answer(const char *js, int n, char user[RA_USER], char token[RA_USER]); // 1 if both are there and usable
int ra_award_answer(const char *js, int n, char *err, int en, char *code, int cn);   // as ra_ok; "already has it" is 1
// what to do with a refused unlock (its HTTP status and code): 1 drop it, it will never be taken (demoted, unknown);
// 0 keep it and go on with the next; -1 stop, it is the login, the client or the server and the rest would fail too
int ra_award_refused(int http, const char *code);
int ra_unlocks_answer(const char *js, int n, unsigned *id, int max); // unlocks or startsession: how many ids, -1 bad

typedef struct { unsigned id; int points; char *title, *desc, *mem; } ra_def;
// the official achievements of a set (achievementsets, patch, or ra_set_save's file): how many, -1 if it is no set.
// The strings stay in js, decoded in place: js is not JSON any more
int ra_set_parse(char *js, int n, unsigned *game, ra_def *out, int max);
int ra_set_save(const char *path, const char *js, int n); // the set without leaderboards and the rest; 1 if written; <path>.tmp until it is whole
int ra_set_load(const char *path, char **js, unsigned *game, ra_def **d); // that file: as ra_set_parse. free both, always
int ra_ids_save(const char *path, const char *user, const unsigned *id, int n); // who has what, for playing offline
int ra_ids_load(const char *path, const char *user, unsigned *id, int max);     // -1: no file, or another user's

// Unlocks waiting to be sent: 128-byte slots, each changed by one write inside one sector, so a power cut leaves
// the old slot or the new one. A user's achievement is in it once.
#define RA_QUEUE_MAX 256
typedef struct {
	unsigned magic, id, game, when; // when: Unix time, 0 = the clock was not set
	char user[RA_USER], hash[33], pad[15];
} ra_unlock;
_Static_assert(sizeof(ra_unlock) == 128, "four to a sector");
int ra_queue_add(const char *path, const ra_unlock *u);              // 1 added, 0 already there, -1 failed
int ra_queue_list(const char *path, const char *user, ra_unlock *out, int max); // this user's; out NULL: how many
int ra_queue_del(const char *path, const char *user, unsigned id);   // 1 if it is gone

// a pending file's unlocks to the queue, then its sector 0 cleared, in that order: how many (0: none, or no file), -1
// if one could not be kept (the file is then as it was and must not be written over)
int ra_collect(const char *pend, const char *queue);
// the pending file for a launch, 1,024 bytes; only after ra_collect gave no error. 1 if written
int ra_pending_new(const char *path, const char *user, unsigned game, const char *hash, unsigned start, unsigned session);

// The file for -rac=: the blob, then the titles of the in-game notices as the fork's loader wants them (EEC_RA_TITLE):
// per achievement in the blob {id, title and NUL, points in the 32nd byte}, then {how many, "RATL"}. 1 if written
#define RA_TITLE_SIZE 32
int ra_blob_save(const char *path, const void *blob, unsigned size, const ra_def *d, const unsigned char *taken, int n);
