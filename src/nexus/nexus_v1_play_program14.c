#include "nexus_v1_play_program.h"

enum { ARGS = 0x00200c88, STORE = 0x00200c7c, COUNT = 0x00200c80, CODE = 0x00200d88, FAULT = 0x00200c84 };
#include "nexus_v1_play_program.inc"


static u32 p_200054(u32 p1)
{
    s32 i3;
    u32 b1, pu6, pu8, u7;
    pu8 = 0x200bfcu;
    i3 = r32s(p1);
    if (i3 == 0) {
        vars_init(0x20, 0x200bfcu);
        i3 = 0xa100au;
        ASK(QUEUE, 0, 0xa100au, 0);
        ASK(QUEUE, 0, 0x1e1009u, 0);
        ASK(PLATE, 8);
        ASK(NODE, 0xbu);
        ASK(NODE, 0x14u);
        ASK(NODE, 0x15u);
        pu8 = 0x200c94u;
        pu6 = 0x200c98u;
        ASK(CREATURE, 0x1fu, 9, 0xbu, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 5, 0x28u, 0xbu, 1, 1, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x12u, 0x11u, 0xbu, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x19u, 0x11u, 0x14u, 2, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x2cu, 0x16u, 0x14u, 2, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x1fu, 0xbu, 0x15u, 4, 1, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x27u, 0x15u, 0x15u, 4, 1, NX_NONE, NX_NONE, 0);
        ASK(LOOP, 0x3c0042u, 0x11u, 0x2au, 0x7fu);
        ASK(LOOP, 0x3c0042u, 0x1du, 0x2au, 0x7fu);
        u7 = 6;
        w32(ARGS + 0u, 0);
        w32(ARGS + 4u, 0x1200u);
        w32(ARGS + 8u, 0x9050000u);
    } else {
        if (i3 != 1) {
            if (i3 != 2) { return 0; }
            w32(p1 + 4u, (s32)0x200bfcu);
            w32(p1 + 8u, 4);
            return 0;
        }
        vars_init(0x20, 0x200bfcu);
        pu6 = r32s(p1 + 4u);
        i3 = 4;
        while (b1 = i3 != 0, i3 = i3 + -1, b1) {
            u7 = r32(pu6);
            pu6 = pu6 + 4;
            w32(pu8, u7);
            pu8 = pu8 + 4;
        }
        ASK(PLATE, 8);
        ASK(LOOP, 0x3c0042u, 0x11u, 0x2au, 0x7fu);
        ASK(LOOP, 0x3c0042u, 0x1du, 0x2au, 0x7fu);
        ASK(NODE, 0xbu);
        ASK(NODE, 0x14u);
        u7 = 4;
        w32(ARGS + 0u, 0x15u);
    }
    ASK0(u7);
    return 0;
}

static u32 p_200328(void)
{
    s32 i2;
    i2 = var(0x300);
    if (i2 != 0) { return SHUT; }
    ASK(QUEUE, 0, 0x816u, 0xd010000u);
    set_var(0x300, 1);
    return 0;
}

static u32 p_200364(void)
{
    s32 i1;
    i1 = var(0x200);
    if (i1 != 0) { return SHUT; }
    set_var(0x200, 1);
    return 0;
}

static u32 p_20038a(void)
{
    ASK(LEAVE, 0xdu, 0x15u, 4, 0, 0);
    return SHUT;
}

static u32 p_2003dc(void)
{
    ASK(LEAVE, 0xfu, 9, 0xfu, 0x80u, 0);
    return SHUT;
}

static u32 p_200402(u32 p1) { return say(p1, 0x46u); }

static u32 p_200428(void)
{
    s32 i2;
    i2 = var(0);
    if (i2 != 0) { return SHUT; }
    set_var(0, 1);
    ASK(LEAVE, 0xeu, 0x19u, 0x21u, 0xc0u, 2);
    return 0;
}

static u32 p_20046a(void)
{
    s32 i3;
    i3 = var(0x300);
    if (i3 == 0) {
        ASK(MESSAGE, 0x44u);
        set_var(0x300, 1);
        ASK(QUEUE, 0, 0x14100bu, 0);
    }
    return SHUT;
}

static u32 p_2004b6(void) { return SHUT; }

static u32 p_2004dc(void)
{
    s32 i3;
    u32 ps2, u4;
    ps2 = ASK(FIND, 1, 0, 0);
    i3 = ASK(FIND, 3, (s32)r16s(ps2), (s32)r16s(ps2 + 2u));
    if ((r8u(i3 + 4) & 1) == 0) {
        u4 = 2;
        w32(ARGS + 0u, 1);
        w32(ARGS + 4u, 0);
    } else {
        ASK(REDRAW, 1, 1);
        u4 = 6;
        w32(ARGS + 0u, 0);
        w32(ARGS + 4u, 0x90520u);
        w32(ARGS + 8u, 0xffff7000u);
    }
    ASK0(u4);
    return 0x78;
}

static u32 p_20056e(void)
{
    s32 i2;
    i2 = ASK(FIND, 8, 0, 0);
    if (i2 != 0) { return 0x14; }
    ASK(MESSAGE, 0x45u);
    return 0;
}

static u32 p_2005a8(void)
{
    s32 i3;
    u32 pu6, u4;
    i3 = var(0x200);
    if (i3 == 0) {
        i3 = var(0x100);
        pu6 = (i3 * 8 + 0x200dc0u);
        w32(0x200df8u, r16u(pu6));
        w16(0x200dfau, r16u(pu6 + 2u));
        u4 = r32(pu6 + 4);
        ASK(MISSILE, 0x15u, 0x200df8u, 0x8000u, 0x7f5au);
        if (r16u(pu6 + 8u) == -1) { i3 = 0; } else { i3 = i3 + 1; }
        set_var(0x100, i3);
    } else { u4 = 0; }
    return u4;
}

static const Routine k_routines[] = {
    {0x00200054, (Any)p_200054, 1}, {0x00200328, (Any)p_200328, 0}, {0x00200364, (Any)p_200364, 0}, {0x0020038a, (Any)p_20038a, 0},
    {0x002003dc, (Any)p_2003dc, 0}, {0x00200402, (Any)p_200402, 1}, {0x00200428, (Any)p_200428, 0}, {0x0020046a, (Any)p_20046a, 0},
    {0x002004b6, (Any)p_2004b6, 0}, {0x002004dc, (Any)p_2004dc, 0}, {0x0020056e, (Any)p_20056e, 0}, {0x002005a8, (Any)p_2005a8, 0},
};
/* The original table has 15 entries; the last two are not routines. */
const NxProgram nx_program_14 = {0x00200c84, 0x00200d8c, 13, k_routines, sizeof k_routines / sizeof k_routines[0]};
