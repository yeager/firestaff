/* Memory access and call dispatch for the native Nexus rules. */

#include "nexus_v1_play_internal.h"

#include <stddef.h>

Nexus_V1_PlayMemory *g_nx;

#ifndef NEXUS_V1_PLAY_REFERENCE
uint8_t *nx_slow(uint32_t a, int write)
{
    u32 b = a & 0x1fffffffu;
    Nexus_V1_PlayMemory *m = g_nx;

    (void)write;
    switch (b >> 19) {
    case 0x05c00000u >> 19: return m->vdp1 + (b & 0x7ffffu);
    case 0x05e00000u >> 19: return m->vdp2 + (b & 0x7ffffu);
    case 0x05f00000u >> 19: return m->cram + (b & 0xfffu);
    case 0x05f80000u >> 19: return m->vdp2_regs + (b & 0x1ffu);
    case 0x05d00000u >> 19: return m->vdp1_regs + (b & 0x1fu);
    default: break;
    }
    m->bad_access = a;
    m->bad_count++;
    return m->sink;
}
#endif

typedef struct {
    u32 address;
    void (*fn)(void);
    uint8_t result, count;
} Entry;

#define V 0
#define R 1
#define NX(a, r, f, n) {a, (void (*)(void))f, r, n},
static const Entry k_table[] = {
#include "nexus_v1_play_table.inc"
};
#undef NX
#undef V
#undef R

static const Entry *find(u32 address)
{
    size_t lo = 0, hi = sizeof k_table / sizeof k_table[0];
    while (lo < hi) {
        size_t mid = (lo + hi) / 2u;
        if (k_table[mid].address < address) lo = mid + 1u;
        else hi = mid;
    }
    if (lo < sizeof k_table / sizeof k_table[0] && k_table[lo].address == address)
        return &k_table[lo];
    return NULL;
}

int nexus_v1_play_program_has(u32 address);
int nexus_v1_play_has_routine(uint32_t address)
{ return find(address) != 0 || nexus_v1_play_program_has(address); }

int nexus_v1_play_program_call(u32 address, const u32 *args, u32 *result);

#define A(i) (args[i])
#define CASE(n, params, values) case n: \
    if (e->result) *result = ((u32 (*) params)e->fn) values; \
    else ((void (*) params)e->fn) values; \
    return 1;

int nexus_v1_play_dispatch(uint32_t address, int count, const uint32_t *given, uint32_t *result)
{
    const Entry *e = find(address);
    u32 args[10] = {0};
    int i;

    for (i = 0; i < count && i < 10; i++) args[i] = given[i];
    if (!e) return address >= 0x00200010u && address < 0x00204000u && nexus_v1_play_program_call(address, args, result);
    switch (e->count) {
    CASE(0, (void), ())
    CASE(1, (u32), (A(0)))
    CASE(2, (u32, u32), (A(0), A(1)))
    CASE(3, (u32, u32, u32), (A(0), A(1), A(2)))
    CASE(4, (u32, u32, u32, u32), (A(0), A(1), A(2), A(3)))
    CASE(5, (u32, u32, u32, u32, u32), (A(0), A(1), A(2), A(3), A(4)))
    CASE(6, (u32, u32, u32, u32, u32, u32), (A(0), A(1), A(2), A(3), A(4), A(5)))
    CASE(7, (u32, u32, u32, u32, u32, u32, u32), (A(0), A(1), A(2), A(3), A(4), A(5), A(6)))
    CASE(8, (u32, u32, u32, u32, u32, u32, u32, u32),
         (A(0), A(1), A(2), A(3), A(4), A(5), A(6), A(7)))
    CASE(9, (u32, u32, u32, u32, u32, u32, u32, u32, u32),
         (A(0), A(1), A(2), A(3), A(4), A(5), A(6), A(7), A(8)))
    default: return 0;
    }
}

#ifndef NEXUS_V1_PLAY_REFERENCE
uint32_t nx_calln(uint32_t address, int count, const uint32_t *args)
{
    u32 result = 0;
    if (!nexus_v1_play_dispatch(address, count, args, &result)) {
        g_nx->missing_routine = address;
        g_nx->missing_count++;
    }
    return result;
}
#endif

uint32_t nx_call(uint32_t address, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    u32 args[4];
    args[0] = a; args[1] = b; args[2] = c; args[3] = d;
    return nx_calln(address, 4, args);
}
