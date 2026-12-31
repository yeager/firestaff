#include "nexus_v1_play_program.h"

enum { ARGS = 0x00200d98, STORE = 0x00200d8c, COUNT = 0x00200d90, CODE = 0x00200e98, FAULT = 0x00200d94 };
#include "nexus_v1_play_program.inc"


static u32 p_200054(u32 p1)
{
    s32 i3;
    u32 b1, pu10, pu8, u9;
    pu10 = 0x200d0cu;
    i3 = r32s(p1);
    if (i3 == 0) {
        vars_init(0x20, 0x200d0cu);
        ASK(NODE, 0x1au);
        ASK(NODE, 0x11u);
        ASK(NODE, 0x13u);
        pu10 = 0x200d9cu;
        pu8 = 0x200da0u;
        ASK(CREATURE, 0x14u, 0x18u, 0x1au, 1, 1, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x2du, 0xcu, 0x11u, 2, 1, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x2cu, 0x20u, 0x11u, 2, 1, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x22u, 0x1du, 0x11u, 2, 1, NX_NONE, NX_NONE, 0);
        u9 = 6;
        w32(ARGS + 0u, 0);
        w32(ARGS + 4u, 0xa1008u);
        w32(ARGS + 8u, 0);
    } else {
        if (i3 != 1) {
            if (i3 != 2) { return 0; }
            w32(p1 + 4u, (s32)0x200d0cu);
            w32(p1 + 8u, 2);
            return 0;
        }
        vars_init(0x20, 0x200d0cu);
        pu8 = r32s(p1 + 4u);
        i3 = 2;
        while (b1 = i3 != 0, i3 = i3 + -1, b1) {
            u9 = r32(pu8);
            pu8 = pu8 + 4;
            w32(pu10, u9);
            pu10 = pu10 + 4;
        }
        ASK(NODE, 0x1au);
        ASK(NODE, 0x11u);
        u9 = 4;
        w32(ARGS + 0u, 0x13u);
    }
    ASK0(u9);
    return 0;
}

static u32 p_200200(void)
{
    if (var(0x300)) return SHUT;
    w32(ASK(FIND, 0xbu, 0, 0), 1);
    ASK(QUEUE, 0, 0xa1007u, 0);
    return 0;
}

static u32 p_200260(void)
{
    s32 i2;
    i2 = var(0x200);
    if (6 < i2 + 1) { return 0; }
    set_var(0x200, i2 + 1);
    ASK(QUEUE, 0, 0x517u, 0xffff6e00u);
    return 0x3c;
}

static u32 p_2002a0(u32 p1)
{
    u32 u1;
    if (r8u(p1 + 4) == 0x9c) {
        ASK(ALCOVE, NX_NONE, p1, NX_NONE, NX_NONE, 0);
        u1 = r16u(p1 + 6);
        ASK(QUEUE, 0, 0x51cu, 0xffff7f00u);
        ASK(FLASH, u1 & 3);
    }
    return 0;
}

static u32 p_20033c(void)
{
    s32 i2, i3;
    i3 = NX_NONE;
    i2 = ASK0(HAND);
    if (i2 == 10) {
        ASK(SET_HAND, 9, 1);
        i3 = 1;
    }
    if ((i2 == 0x9d) || (i2 == 0x9e)) {
        ASK(SET_HAND, 0x9eu, 3);
        i3 = 1;
    }
    if (i2 == -1) {
        i2 = 0xb00u;
        ASK(QUEUE, 0, 0xb00u);
    }
    i2 = 0xff02u;
    if (i3 != -1) { i2 = 0x1f02; }
    return i2;
}

static u32 p_2003b6(void)
{
    ASK(LEAVE, 0xcu, 0x1cu, 0x16u, 0, 0);
    return SHUT;
}

static u32 p_2003dc(void)
{
    ASK(LEAVE, 0xeu, 8, 6, 0x40u, 0);
    return SHUT;
}

static u32 p_200404(void)
{
    ASK(LEAVE, 0xcu, 0x2au, 2, 0x40u, 0);
    return SHUT;
}

/* A guard that stands off the middle of its square, facing across it. */
static void guard(u32 x, u32 y, u32 turn, u32 step)
{
    u32 it;
    ASK(CREATURE, x, y, 0x13u, 4, 1, NX_NONE, NX_NONE, 0);
    it = ASK(FIND, 7, x, y);
    if (!it) { nx_failed(); return; }
    w16(it + 0x10u, r16u(it + 0x10u) + turn);
    w32(it + 0x30u, step);
}

static u32 p_200444(void)
{
    guard(0x39u, 0x2du, 0xc000u, 0x280000u);
    guard(0x31u, 0x23u, 0xc000u, 0x280000u);
    guard(0x18u, 5, 0xc000u, 0x280000u);
    guard(0x12u, 5, 0x4000u, 0xffd80000u);
    return 0;
}

static u32 p_20065e(void)
{
    s32 i2;
    i2 = var(0x100);
    if (i2 != 0) { return 0xff02; }
    set_var(0x100, 1);
    ASK(QUEUE, 0, 0x1200u, 0x2050000u);
    return 0xff02;
}

static u32 p_20069a(void)
{
    s32 i2;
    i2 = var(0);
    if (i2 != 0) { return 0xff02; }
    set_var(0, 1);
    ASK(QUEUE, 0, 0x1200u, 0x3050000u);
    return 0xff02;
}

static u32 p_2006d4(void)
{
    s32 i2;
    i2 = var(0x301);
    if (i2 != 0) { return 0xff02; }
    set_var(0x301, 1);
    ASK(QUEUE, 0, 0x1200u, 0x4050000u);
    return 0xff02;
}

static const Routine k_routines[] = {
    {0x00200054, (Any)p_200054, 1}, {0x00200200, (Any)p_200200, 0}, {0x00200260, (Any)p_200260, 0}, {0x002002a0, (Any)p_2002a0, 1},
    {0x0020033c, (Any)p_20033c, 0}, {0x002003b6, (Any)p_2003b6, 0}, {0x002003dc, (Any)p_2003dc, 0}, {0x00200404, (Any)p_200404, 0},
    {0x00200444, (Any)p_200444, 0}, {0x0020065e, (Any)p_20065e, 0}, {0x0020069a, (Any)p_20069a, 0}, {0x002006d4, (Any)p_2006d4, 0},
};
const NxProgram nx_program_13 = {0x00200d94, 0x00200e9c, 13, k_routines, sizeof k_routines / sizeof k_routines[0]};
