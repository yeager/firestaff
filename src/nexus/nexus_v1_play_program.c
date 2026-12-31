/* Calls between the game and the program of the level. */

#include "nexus_v1_play_program.h"

/* Levels without a line here run without their program. */
#define LEVELS(X) X(00) X(01) X(02) X(03) X(04) X(05) X(06) X(07) X(08) X(09) X(10) X(11) X(12) X(13) X(14) X(15)
#define DECLARE(n) extern const NxProgram nx_program_##n;
LEVELS(DECLARE)
#define ADDRESS(n) [1##n - 100] = &nx_program_##n,
static const NxProgram *const k_programs[16] = { LEVELS(ADDRESS) };

/* 0602075C */
u32 nx_program_ask(u32 kind, u32 args) { return nx_call(r32(kind * 4u + 0x0604a588u), args, 0, 0, 0); }

static const NxProgram *program(void)
{
    u32 n = (r8u(0x00200006u) - '0') * 10u + (r8u(0x00200007u) - '0');
    return n < 16u ? k_programs[n] : 0;
}

static const Routine *routine(const NxProgram *p, u32 address)
{
    size_t i;
    if (p) for (i = 0; i < p->count; i++) if (p->routines[i].address == address) return &p->routines[i];
    return 0;
}

int nexus_v1_play_program_has(u32 address)
{ return address == 0x00200010u || (address > 0x00200010u && address < 0x00204000u && routine(program(), address)); }

/* Run a routine of the level's program: 00200010 is an event with its number
 * and the thing it happened to, the others are the ones it left behind. */
int nexus_v1_play_program_call(u32 address, const u32 *a, u32 *result)
{
    const NxProgram *p = program();
    const Routine *r;
    if (address == 0x00200010u && p) {
        w32(p->index_at, a[0]);
        *result = NX_NONE;
        if ((s32)a[0] >= p->events || (s32)a[0] < 0 || !r32(p->table + a[0] * 4u)) return 1;
        *result = nx_call(r32(p->table + a[0] * 4u), a[1], 0, 0, 0);
        return 1;
    }
    r = routine(p, address);
    if (!r) return 0;
    switch (r->count) {
    case 0: *result = ((u32 (*)(void))r->fn)(); break;
    case 1: *result = ((u32 (*)(u32))r->fn)(a[0]); break;
    case 2: *result = ((u32 (*)(u32, u32))r->fn)(a[0], a[1]); break;
    case 3: *result = ((u32 (*)(u32, u32, u32))r->fn)(a[0], a[1], a[2]); break;
    default: return 0;
    }
    return 1;
}
