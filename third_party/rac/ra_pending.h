/*
  ra_pending.h - unlocks that survive a power off: a 1,024 byte file next to the games, made by the launcher, written
  inside the game (ee_core -> an IOP module -> fhi_write) and read by the launcher on its next start, which sends them.
  The launcher never touches sector 0 while a game runs, the game never writes sector 1. Little endian.
*/
#ifndef RA_PENDING_H
#define RA_PENDING_H

#include <stdint.h>

#define RA_PENDING_MAGIC  0x51504152 // "RAPQ"
#define RA_SESSION_MAGIC  0x53504152 // "RAPS"
#define RA_PENDING_MAX    62

struct ra_pending { // sector 0: the game's. All zero = nothing unlocked
    uint32_t magic, session, game_id; // session, game_id: copied from sector 1; they must match to be sent
    uint32_t count;                   // entries used; an entry never changes once written
    struct {
        uint32_t id;      // achievement
        uint32_t seconds; // since the game started: unlock time = ra_session.start + seconds
    } e[RA_PENDING_MAX];
};

struct ra_session { // sector 1: the launcher's, written before each launch, after it has kept what sector 0 held
    uint32_t magic, session, game_id; // session: different on each launch, never 0
    uint32_t start;                   // Unix time (UTC) at launch, 0 = the clock is not set
    char hash[33];                    // the game's RetroAchievements hash, NUL terminated
    uint8_t pad[512 - 49];
};

_Static_assert(sizeof(struct ra_pending) == 512 && sizeof(struct ra_session) == 512, "one sector each");

#endif
