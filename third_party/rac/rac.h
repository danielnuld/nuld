/*
  rac.h - RetroAchievements evaluated on the console (route C): a compiled set (tools/rac/racc.c, from
  rcheevos' own parser) run every frame by rac.c. The semantics are rcheevos' rc_test_trigger / rc_test_condset
  (rcheevos MIT) for the subset the compiler accepts: direct memory, delta and prior operands, every integer
  size, IEEE floats compared with floats or constants, = != < <= > >=, hit targets, every condition type (Measured,
  MeasuredIf and Trigger as plain conditions: only the unlock matters here) and alt groups. An achievement needing more is left out by the compiler.

  The blob is little-endian and 4-byte aligned; its state (memref values, hit counts, trigger states) is a second
  block, rac_state_size() bytes, zeroed before the first frame.
*/
#ifndef RAC_H
#define RAC_H

#include <stdint.h>

#define RAC_MAGIC 0x31434152 // "RAC1"

// an operand: kind in bits 0-1, size (RAC_S_*) in bits 2-7
enum { RAC_K_MEM, RAC_K_DELTA, RAC_K_PRIOR, RAC_K_CONST };
enum { RAC_S_8, RAC_S_16, RAC_S_24, RAC_S_32, RAC_S_BIT0, RAC_S_BIT7 = RAC_S_BIT0 + 7, RAC_S_LOW, RAC_S_HIGH,
       RAC_S_BITCOUNT, RAC_S_FLOAT, RAC_S_16BE, RAC_S_24BE, RAC_S_32BE };
// condition types (rcheevos' order of evaluation is kept by the compiler: pause, reset, hit target, measured, other)
enum { RAC_C_STANDARD, RAC_C_PAUSE_IF, RAC_C_RESET_IF, RAC_C_AND_NEXT, RAC_C_OR_NEXT, RAC_C_ADD_HITS, RAC_C_SUB_HITS,
       RAC_C_RESET_NEXT_IF };
enum { RAC_EQ, RAC_NE, RAC_LT, RAC_LE, RAC_GT, RAC_GE };
#define RAC_OP_FLOAT 0x80 // in rac_cond.op: both sides are the bits of an IEEE float

typedef struct {
    uint32_t magic, n_mem, n_cond, n_set, n_ach, n_ref;
    uint32_t off_mem, off_cond, off_set, off_ach, off_ref; // from the blob's start
} rac_hdr;

// a memref: read from memory, or derived from earlier memrefs as rcheevos' rc_modified_memref_t (AddSource,
// SubSource, AddAddress and their arithmetic), each with its value, prior and changed bit
enum { RAC_M_READ, RAC_M_ADD, RAC_M_SUB, RAC_M_SUB_PARENT, RAC_M_AND, RAC_M_XOR, RAC_M_MULT, RAC_M_INDIRECT, RAC_M_DIV,
       RAC_M_MOD };
typedef struct {
    uint32_t a, b;       // RAC_M_READ: a = address | bytes << 28; else the parent's and the modifier's index or constant
    uint8_t op, o1, o2;  // op: RAC_M_* | bytes << 4 (RAC_M_INDIRECT: the bytes read at parent + modifier)
    uint8_t mask;        // RAC_M_INDIRECT of a bit or a nibble: what is kept of the byte (0 = all)
} rac_mem;
#define RAC_PEEK_INDIRECT 0x80 // in rac_peek_fn's bytes: an address computed this frame (not in the memref table)

typedef struct {
    uint8_t type, op, o1, o2; // o: kind | size << 2
    uint32_t a, b;            // memref index or constant, per operand
    uint32_t hits;            // required hits, 0 = none
} rac_cond;

typedef struct {
    uint8_t n_pause, n_reset, n_hit, n_meas;
    uint16_t n_other, first; // first condition
} rac_set;

typedef struct {
    uint32_t id;
    uint16_t first_set;
    uint8_t n_set, has_core;   // has_core: set first_set is the core, the rest alts
    uint16_t first_ref, n_ref; // the memrefs it reads (uint16_t indexes at off_ref): unchanged, it may be skipped
} rac_ach;

// the state: memref values (8 bytes each), a byte per memref (bit 0 changed this frame, bit 1 the frame before;
// rounded to 4), hits (4 per condition), a byte per achievement (state, has_hits, stable)
static inline uint32_t rac_state_size(const rac_hdr *h)
{
    return 8 * h->n_mem + ((h->n_mem + 3) & ~3) + 4 * h->n_cond + h->n_ach;
}
// one frame: reads the memory through peek(addr, bytes) (little-endian), returns how many achievements unlocked
// this frame and puts up to max of their ids in out
typedef uint32_t (*rac_peek_fn)(uint32_t addr, uint32_t bytes);
int rac_frame(const rac_hdr *h, void *state, rac_peek_fn peek, uint32_t *out, int max);

#endif
