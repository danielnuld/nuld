/*
  racc.h - the achievement compiler: MemAddr triggers, as RetroAchievements serves them, into the form rac.c runs
  inside the game (rac.h). rcheevos' own parser reads them, so the order of evaluation is rcheevos'.
  Used by NULD's launcher and by tools/rac/ractest.c.
*/
#ifndef RACC_H
#define RACC_H

#include <stdint.h>
#include "rac.h"

typedef struct {
    uint32_t id;
    const char *memaddr;
} racc_in;

// the set as a malloc'd blob of *size bytes, NULL if no achievement compiled. An achievement that needs what rac.c
// lacks, or that would take blob + state over budget bytes, is left out: *n_ok are in, taken[i] (n bytes, or NULL)
// says which
void *racc_compile(const racc_in *in, int n, uint32_t budget, uint32_t *size, int *n_ok, uint8_t *taken);

#endif
