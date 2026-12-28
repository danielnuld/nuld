#pragma once
// achievements glue (phase 16): the loader thread's worker hashes and asks; the render thread shows and launches
#include "launcher.h"

#define RA_LIST_MAX 400
extern volatile int ra_want, ra_sema, ra_down, ra_busy, ra_launching; // want: render thread; sema: loader creates
extern volatile char ra_state[MAXC];                                    // worker
extern short ra_count[MAXC];
extern ra_ach ra_list[RA_LIST_MAX];
extern volatile int ra_list_n, ra_list_for, ra_list_st, ra_list_want;
extern int ach_row; // render thread
int ra_game_ok(int i);
void ra_log(const char *fmt, ...);
int ra_game(int i);
void ra_load_list(int i);
int ra_prepare(int i, char *arg, int n);
int ra_hash_of(int i, char hash[33]); // 0, or RA_FAIL; from the cache, or computed (seconds)

// [logros] modo = nativo: NULD itself talks to RetroAchievements, nothing on a PC. The code is an optional submodule,
// addons/retroachievements (RA_ADDON); without it ra_native stays 0 and none of this is reached
#define RA_PENDING_FILE "nuld_ra.bin" // on the root of the game's device (the addon's rac/ra_pending.h)
#define RA_BUDGET (160 * 1024) // the blob, its titles and its state, in the game's memory: what the fork's loader has room for
extern volatile int ra_native;    // load_config
extern volatile int ra_sync_want; // the worker is to send what waits
#ifdef RA_ADDON
void ra_status(char *out, int n);
int ra_login_ask(const char *pw); // render thread; 0 if refused
void ra_login_poll(void);         // render thread, every frame
void ra_login_job(void);          // worker; icon thread without one
void ra_logout(void);
void ra_collect_all(void); // worker
void ra_sync(void);
int ra_native_game(int i, const char *hash);
int ra_native_list(int i, ra_ach *out, int max);
const char *ra_native_prepare(int i, char *arg, int n);
#else
static inline void ra_status(char *out, int n) { if (n) *out = 0; }
static inline int ra_login_ask(const char *pw) { return 0; }
static inline void ra_login_poll(void) {}
static inline void ra_login_job(void) {}
static inline void ra_logout(void) {}
static inline void ra_collect_all(void) {}
static inline void ra_sync(void) {}
static inline int ra_native_game(int i, const char *hash) { return RA_FAIL; }
static inline int ra_native_list(int i, ra_ach *out, int max) { return -1; }
static inline const char *ra_native_prepare(int i, char *arg, int n) { return ""; }
#endif
