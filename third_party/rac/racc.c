/*
  racc.c - the achievement compiler (racc.h), over rcheevos' src/runtime parser (MIT).
*/
#include <stdlib.h>
#include <string.h>
#include "racc.h"
#include "rc_trigger.h"
#include "rc_condset.h"
#include "rc_condition.h"
#include "rc_operand.h"
#include "rc_memref.h"
#include "rc_modified_memref.h"
#include "rc_typed_value.h"
#include "rc_operator.h"

typedef struct { // a growing array
    uint8_t *p;
    uint32_t n, cap, item;
} vec;
static vec mem, cond, set, ach, ref;

#ifdef RACC_TEST // ractest.c: why one was left out, and rcheevos' memref behind each of ours
#define RACC_WHY 1000
static uint32_t racc_why_n[RACC_WHY];
static int racc_why_last;
static const rc_memref_t *map_rc[65536];
static rc_trigger_t *trig_rc[65536]; // the parses, kept
static int why(int line) { racc_why_last = line; if (line < RACC_WHY) racc_why_n[line]++; return -1; }
#define NO why(__LINE__)
#else
#define NO (-1)
#endif

static void *push(vec *v) // one more item, zeroed; NULL without memory
{
    if (v->n == v->cap) {
        uint32_t cap = v->cap ? v->cap * 2 : 256;
        uint8_t *p = realloc(v->p, cap * v->item);
        if (p == NULL)
            return NULL;
        v->p = p, v->cap = cap;
    }
    return memset(v->p + v->item * v->n++, 0, v->item);
}

static int operand(const rc_operand_t *o, uint8_t *code, uint32_t *v, int *is_float);

static int add_mem(const rac_mem *e, const rc_memref_t *from) // an equal entry is reused
{
    // ponytail: linear, ~1,000 memrefs in the largest set seen; a hash if compiling on the EE is ever felt
    for (uint32_t i = 0; i < mem.n; i++)
        if (!memcmp(mem.p + i * sizeof(*e), e, sizeof(*e)))
            return i;
    rac_mem *m = mem.n < 65535 ? push(&mem) : NULL;
    if (m == NULL)
        return NO;
    *m = *e;
#ifdef RACC_TEST
    map_rc[mem.n - 1] = from;
#else
    (void)from;
#endif
    return mem.n - 1;
}

static int bytes_of(uint8_t size)
{
    switch (size) {
        case RC_MEMSIZE_8_BITS: case RC_MEMSIZE_LOW: case RC_MEMSIZE_HIGH: case RC_MEMSIZE_BITCOUNT: return 1;
        case RC_MEMSIZE_16_BITS: case RC_MEMSIZE_16_BITS_BE: return 2;
        case RC_MEMSIZE_24_BITS: case RC_MEMSIZE_24_BITS_BE: return 3;
        case RC_MEMSIZE_32_BITS: case RC_MEMSIZE_32_BITS_BE: case RC_MEMSIZE_FLOAT: return 4;
        default: return size >= RC_MEMSIZE_BIT_0 && size <= RC_MEMSIZE_BIT_7;
    }
}

static int memref_index(const rc_memref_t *m) // a memref per (address, read size), or a derived one; -1 = not supported
{
    rac_mem e = {0};
    int bytes = bytes_of(m->value.size), f1, f2;
    if (!bytes)
        return NO;
    if (m->value.memref_type == RC_MEMREF_TYPE_MEMREF) {
        if (m->address >= 0x2000000)
            return NO;
        e.op = RAC_M_READ, e.a = m->address | (uint32_t)bytes << 28;
        return add_mem(&e, m);
    }
    if (m->value.memref_type != RC_MEMREF_TYPE_MODIFIED_MEMREF)
        return NO;
    const rc_modified_memref_t *mm = (const rc_modified_memref_t *)m; // its parts first: they come before it
    switch (mm->modifier_type) {
        case RC_OPERATOR_ADD_ACCUMULATOR: case RC_OPERATOR_ADD: e.op = RAC_M_ADD; break; // 32-bit wrap either way
        case RC_OPERATOR_SUB_ACCUMULATOR: case RC_OPERATOR_SUB: e.op = RAC_M_SUB; break;
        case RC_OPERATOR_SUB_PARENT: e.op = RAC_M_SUB_PARENT; break;
        case RC_OPERATOR_AND: e.op = RAC_M_AND; break;
        case RC_OPERATOR_XOR: e.op = RAC_M_XOR; break;
        case RC_OPERATOR_MULT: e.op = RAC_M_MULT; break;
        case RC_OPERATOR_DIV: e.op = RAC_M_DIV; break;
        case RC_OPERATOR_MOD: e.op = RAC_M_MOD; break;
        case RC_OPERATOR_INDIRECT_READ: e.op = RAC_M_INDIRECT | bytes << 4;
            if (bytes == 1 && m->value.size != RC_MEMSIZE_8_BITS)
                e.mask = rc_memref_mask(m->value.size);
            break;
        default: return NO;
    }
    if (m->value.type != RC_VALUE_TYPE_UNSIGNED && mm->modifier_type != RC_OPERATOR_INDIRECT_READ)
        return NO; // float arithmetic
    if (operand(&mm->parent, &e.o1, &e.a, &f1) || operand(&mm->modifier, &e.o2, &e.b, &f2) || f1 || f2)
        return NO;
    return add_mem(&e, m);
}

static int size_of(uint8_t size) // RAC_S_*, -1 = not supported (the other floats)
{
    switch (size) {
        case RC_MEMSIZE_8_BITS: return RAC_S_8;
        case RC_MEMSIZE_16_BITS: return RAC_S_16;
        case RC_MEMSIZE_24_BITS: return RAC_S_24;
        case RC_MEMSIZE_32_BITS: return RAC_S_32;
        case RC_MEMSIZE_LOW: return RAC_S_LOW;
        case RC_MEMSIZE_HIGH: return RAC_S_HIGH;
        case RC_MEMSIZE_BITCOUNT: return RAC_S_BITCOUNT;
        case RC_MEMSIZE_FLOAT: return RAC_S_FLOAT;
        case RC_MEMSIZE_16_BITS_BE: return RAC_S_16BE;
        case RC_MEMSIZE_24_BITS_BE: return RAC_S_24BE;
        case RC_MEMSIZE_32_BITS_BE: return RAC_S_32BE;
        default: return size >= RC_MEMSIZE_BIT_0 && size <= RC_MEMSIZE_BIT_7 ? RAC_S_BIT0 + size - RC_MEMSIZE_BIT_0 : -1;
    }
}

static uint32_t float_bits(float f)
{
    uint32_t u;
    memcpy(&u, &f, 4);
    return u;
}

static int operand(const rc_operand_t *o, uint8_t *code, uint32_t *v, int *is_float)
{
    int kind, size, i;
    *is_float = 0;
    switch (o->type) {
        case RC_OPERAND_CONST: *code = RAC_K_CONST, *v = o->value.num; return 0;
        case RC_OPERAND_FP: *code = RAC_K_CONST, *v = float_bits((float)o->value.dbl), *is_float = 1; return 0;
        case RC_OPERAND_ADDRESS: kind = RAC_K_MEM; break;
        case RC_OPERAND_DELTA: kind = RAC_K_DELTA; break;
        case RC_OPERAND_PRIOR: kind = RAC_K_PRIOR; break;
        default: return NO; // BCD, inverted, recall
    }
    if (o->memref_access_type != o->type || (size = size_of(o->size)) < 0)
        return NO;
    if ((i = memref_index(o->value.memref)) < 0)
        return NO;
    *is_float = size == RAC_S_FLOAT;
    // an integer size over a value that is already a float, or the reverse
    if (o->value.memref->value.type == RC_VALUE_TYPE_FLOAT && !*is_float)
        return NO;
    *code = kind | size << 2, *v = i;
    return 0;
}

static int condset(rc_condset_t *cs)
{
    rc_condition_t *c = rc_condset_get_conditions(cs);
    uint32_t n = cs->num_pause_conditions + cs->num_reset_conditions + cs->num_hittarget_conditions +
                 cs->num_measured_conditions + cs->num_other_conditions;
    if (cs->num_pause_conditions > 255 || cs->num_reset_conditions > 255 || cs->num_hittarget_conditions > 255 ||
        cs->num_measured_conditions > 255 || cond.n + n > 65535 || set.n >= 65535)
        return NO;
    rac_set *s = push(&set);
    if (s == NULL)
        return NO;
    s->n_pause = cs->num_pause_conditions, s->n_reset = cs->num_reset_conditions;
    s->n_hit = cs->num_hittarget_conditions, s->n_meas = cs->num_measured_conditions;
    s->n_other = cs->num_other_conditions, s->first = cond.n;
    for (uint32_t i = 0; i < n; i++, c++) {
        rac_cond d = {0};
        int f1, f2;
        switch (c->type) {
            case RC_CONDITION_STANDARD: case RC_CONDITION_MEASURED: case RC_CONDITION_MEASURED_IF:
            case RC_CONDITION_TRIGGER: d.type = RAC_C_STANDARD; break;
            case RC_CONDITION_PAUSE_IF: d.type = RAC_C_PAUSE_IF; break;
            case RC_CONDITION_RESET_IF: d.type = RAC_C_RESET_IF; break;
            case RC_CONDITION_AND_NEXT: d.type = RAC_C_AND_NEXT; break;
            case RC_CONDITION_OR_NEXT: d.type = RAC_C_OR_NEXT; break;
            case RC_CONDITION_ADD_HITS: d.type = RAC_C_ADD_HITS; break;
            case RC_CONDITION_SUB_HITS: d.type = RAC_C_SUB_HITS; break;
            case RC_CONDITION_RESET_NEXT_IF: d.type = RAC_C_RESET_NEXT_IF; break;
            default: return NO;
        }
        switch (c->oper) {
            case RC_OPERATOR_EQ: d.op = RAC_EQ; break;
            case RC_OPERATOR_NE: d.op = RAC_NE; break;
            case RC_OPERATOR_LT: d.op = RAC_LT; break;
            case RC_OPERATOR_LE: d.op = RAC_LE; break;
            case RC_OPERATOR_GT: d.op = RAC_GT; break;
            case RC_OPERATOR_GE: d.op = RAC_GE; break;
            default: return NO;
        }
        if (operand(&c->operand1, &d.o1, &d.a, &f1) || operand(&c->operand2, &d.o2, &d.b, &f2))
            return NO;
        if (f1 || f2) { // an integer constant becomes a float here; an integer from memory would need the FPU there
            if (!f1 && (d.o1 & 3) == RAC_K_CONST)
                d.a = float_bits((float)d.a), f1 = 1;
            if (!f2 && (d.o2 & 3) == RAC_K_CONST)
                d.b = float_bits((float)d.b), f2 = 1;
            if (!f1 || !f2)
                return NO;
            d.op |= RAC_OP_FLOAT;
        }
        d.hits = c->required_hits;
        rac_cond *e = push(&cond);
        if (e == NULL)
            return NO;
        *e = d;
    }
    return 0;
}

static int refs(rac_ach *a, uint32_t c0) // the memrefs the achievement's conditions read, each once
{
    a->first_ref = ref.n;
    for (uint32_t i = c0; i < cond.n; i++) {
        const rac_cond *c = (const rac_cond *)cond.p + i;
        for (int o = 0; o < 2; o++) {
            uint32_t idx = o ? c->b : c->a, k;
            if (((o ? c->o2 : c->o1) & 3) == RAC_K_CONST)
                continue;
            for (k = a->first_ref; k < ref.n && ((uint16_t *)ref.p)[k] != idx; k++)
                ;
            if (k < ref.n)
                continue;
            uint16_t *r = ref.n < 65535 ? push(&ref) : NULL;
            if (r == NULL)
                return NO;
            *r = idx, a->n_ref++;
        }
    }
    return 0;
}

static uint32_t blob_size(void)
{
    return sizeof(rac_hdr) + mem.n * mem.item + cond.n * cond.item + set.n * set.item + ach.n * ach.item +
           ((ref.n * ref.item + 3) & ~3u);
}

static int compile(const racc_in *in, uint32_t budget) // 0 = in, -1 = left out, nothing kept
{
    uint32_t m0 = mem.n, c0 = cond.n, s0 = set.n, a0 = ach.n, r0 = ref.n;
    int size = rc_trigger_size(in->memaddr), bad = 1, k = 0;
    char *buf = size > 0 ? malloc(size) : NULL;
    rc_trigger_t *t = buf ? rc_parse_trigger(buf, in->memaddr, NULL, 0) : NULL;
    rac_ach a = {0}, *p;
    if (t == NULL) {
        free(buf);
        return NO;
    }
    a.id = in->id, a.first_set = set.n, a.has_core = t->requirement != NULL;
    bad = t->requirement && condset(t->requirement);
    for (rc_condset_t *cs = t->alternative; cs && !bad; cs = cs->next, k++)
        bad = k >= 254 ? NO : condset(cs);
    a.n_set = set.n - s0;
    if (!bad)
        bad = refs(&a, c0) || (p = push(&ach)) == NULL;
    if (!bad) {
        *p = a;
        rac_hdr h = {.n_mem = mem.n, .n_cond = cond.n, .n_ach = ach.n};
        bad = blob_size() + rac_state_size(&h) > budget ? NO : 0;
    }
    if (bad)
        mem.n = m0, cond.n = c0, set.n = s0, ach.n = a0, ref.n = r0;
#ifdef RACC_TEST
    else {
        trig_rc[ach.n - 1] = t;
        return 0;
    }
#endif
    free(buf);
    return bad ? -1 : 0;
}

void *racc_compile(const racc_in *in, int n, uint32_t budget, uint32_t *size, int *n_ok, uint8_t *taken)
{
    vec *v[] = {&mem, &cond, &set, &ach, &ref};
    const uint32_t item[] = {sizeof(rac_mem), sizeof(rac_cond), sizeof(rac_set), sizeof(rac_ach), sizeof(uint16_t)};
    uint8_t *blob = NULL;
    for (int i = 0; i < 5; i++)
        memset(v[i], 0, sizeof(vec)), v[i]->item = item[i];
    *n_ok = 0;
    for (int i = 0; i < n; i++) {
        int ok = compile(&in[i], budget) == 0;
        *n_ok += ok;
        if (taken)
            taken[i] = ok;
    }
    if (*n_ok && (blob = calloc(1, *size = blob_size())) != NULL) {
        rac_hdr *h = (rac_hdr *)blob;
        uint32_t *off[] = {&h->off_mem, &h->off_cond, &h->off_set, &h->off_ach, &h->off_ref}, at = sizeof(*h);
        h->magic = RAC_MAGIC, h->n_mem = mem.n, h->n_cond = cond.n, h->n_set = set.n, h->n_ach = ach.n, h->n_ref = ref.n;
        for (int i = 0; i < 5; i++) {
            memcpy(blob + at, v[i]->p, v[i]->n * v[i]->item);
            *off[i] = at, at += v[i]->n * v[i]->item;
        }
    }
    for (int i = 0; i < 5; i++)
        free(v[i]->p);
    return blob;
}
