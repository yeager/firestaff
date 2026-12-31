#include "nexus_v1_play_program.h"

enum { ARGS = 0x00201560, STORE = 0x00201554, COUNT = 0x00201558, CODE = 0x00201660, FAULT = 0x0020155c };
#include "nexus_v1_play_program.inc"

static u32 p_20086e(s32 p1);
static void p_200ac4(void);
static u32 p_200dbc(void);
static u32 p_200ddc(u32 p1);
static s32 p_201174(s32 p1, s32 p2);

static u32 p_200054(u32 p1)
{
    s32 i4;
    u32 b1, pu10, pu11, pu2, u5;
    pu10 = 0x2014d4u;
    i4 = r32s(p1);
    if (i4 == 0) {
        vars_init(0x20, 0x2014d4u);
        u5 = p_200dbc();
        set_var(0x4001, u5);
        pu10 = 0x201560u;
        ASK(NODE, 0x10u);
        ASK(NODE, 1);
        pu2 = 0x201568u;
        pu11 = 0x201564u;
        w32(0x20156cu, 1);
        w32(ARGS + 0u, 0xbu);
        w32(ARGS + 4u, 0x15u);
        w32(ARGS + 8u, 1);
        w32(ARGS + 16u, 1);
        w32(ARGS + 20u, NX_NONE);
        w32(ARGS + 24u, NX_NONE);
        w32(ARGS + 28u, 0);
        ASK0(CREATURE);
        ASK(CREATURE, 0x2fu, 0x10u, 1, 1, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x2fu, 0x22u, 1, 1, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x27u, 0x20u, 1, 1, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x2du, 0x28u, 1, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0xau, 0x1bu, 0x10u, 2, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0xfu, 0x19u, 0x10u, 2, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x38u, 0x13u, 0x10u, 2, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x31u, 0x30u, 0x10u, 2, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0xeu, 0x2du, 0x10u, 2, 1, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0xdu, 0x36u, 0x10u, 2, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x14u, 0x19u, 1, 1, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x1au, 0x17u, 1, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x24u, 0x38u, 1, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x14u, 0x17u, 0x10u, 2, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x21u, 9, 0x10u, 2, 4, NX_NONE, NX_NONE, 0);
        ASK(QUEUE, 0, 0xf1200u, 0x2050000u);
    } else if (i4 == 1) {
        vars_init(0x20, 0x2014d4u);
        pu11 = r32s(p1 + 4u);
        i4 = 3;
        while (pu2 = 0x201560u, b1 = i4 != 0, i4 = i4 + -1, b1) {
            u5 = r32(pu11);
            pu11 = pu11 + 4;
            w32(pu10, u5);
            pu10 = pu10 + 4;
        }
        w32(ARGS + 0u, 0x10u);
        ASK_AT(NODE, pu2);
        w32(pu2, 1);
        ASK_AT(NODE, pu2);
        i4 = var(0x200);
        if (i4 != 0) {
            u5 = var(0x4002);
            p_200ddc(u5);
            if (i4 == 1) { p_20086e(1); }
            if (i4 == 2) { p_200ac4(); }
        }
    } else if (i4 == 2) {
        w32(p1 + 4u, (s32)0x2014d4u);
        w32(p1 + 8u, 3);
        i4 = var(0x200u);
        if (i4 != 0) {
            u5 = p_200dbc();
            set_var(0x4002, u5);
        }
    }
    return 0;
}

static u32 p_20041a(s32 p1)
{
    u32 u3;
    u3 = ((u32)((r8u(p1 + 9) & 8) == 0) << 0x10) | 0x10000000;
    ASK(QUEUE, 0, 0x629u, u3);
    return 0;
}

static u32 p_20044e(void)
{
    u32 a = ASK(IS_DOWN, 1, 0x1bu, 0x29u, NX_NONE), b = ASK(IS_DOWN, 1, 0x25u, 0x29u, NX_NONE);
    ASK(QUEUE, 0, 0x820u, a & b ? 0x29010000u : 0x29000000u);
    return 0;
}

static u32 p_2004f4(void)
{
    s32 i2, i3;
    i3 = NX_NONE;
    i2 = ASK0(HAND);
    if (i2 == 0xb7) {
        ASK(QUEUE, 0, 0x81du, 0x31010000u);
        ASK(SET_HAND, NX_NONE, 0);
        i3 = 1;
    }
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

static u32 p_2005c8(void)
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

static u32 p_200642(s32 p1)
{
    u32 u3;
    u3 = ((u32)(!PRESSED(p1)) << 0x10) | 0x1d000000;
    ASK(QUEUE, 0, 0x60fu, u3);
    return 0;
}

static u32 p_200676(s32 p1)
{
    u32 u3;
    u3 = ((u32)((r8u(p1 + 9) & 8) == 0) << 0x10) | 0x1d000000;
    ASK(QUEUE, 0, 0x61bu, u3);
    return 0;
}

static u32 p_2006aa(void)
{
    ASK(QUEUE, 0, 0xc00u, 0x2d360000u);
    return 0xff02;
}

static u32 p_2006ca(s32 p1)
{
    u32 b1;
    b1 = r8u(p1 + 9);
    ASK(QUEUE, 0, ((b1 & 8) != 0) | 0x700u, 0x261cffffu);
    return 0;
}

static u32 p_200720(void)
{
    ASK(LEAVE, 3, 0xfu, 0x2du, 0x40u, 0);
    return SHUT;
}

static u32 p_200748(void)
{
    ASK(LEAVE, 1, 0x24u, 0xcu, 0xc0u, 0);
    return SHUT;
}

static u32 p_200770(void)
{
    ASK(QUEUE, 0, 0xc00u, 0x2d360001u);
    return 0xff02;
}

static u32 p_200790(u32 p1) { return say(p1, 6); }
static u32 p_2007b6(u32 p1) { return say(p1, 7); }
static u32 p_2007dc(u32 p1) { return say(p1, 8); }
static u32 p_200802(u32 p1) { return say(p1, 9); }
static u32 p_200848(u32 p1) { return say(p1, 0xau); }

static u32 p_20086e(s32 p1)
{
    s32 i3, i4, s9;
    u32 u5, u6, u7, u8;
    i3 = var(0x4001);
    i3 = 0xfffdcccd + i3;
    i4 = p_200dbc();
    i3 = (i4 - i3) >> 6;
    i3 = (s32)(i3 + (u32)(i3 < 0)) >> 1;
    if (i3 == 0) { u5 = set_var(0x200, 0); } else {
        w16(0x2016d0u + 2, (int16_t)i3);
        w16(0x2016d0u + 10, 0xfffe);
        w8(0x2016d0u + 1, 6);
        u5 = 0xa0823u;
        if (p1 == 0) {
            ASK(QUEUE, 0, 0xa0823u, 0x22000000u);
            ASK(QUEUE, 0, 0x140820u, 0x26000000u);
        }
        u6 = ASK_AT(ANIMATE, 0x2016d0u);
        ASK(QUEUE, 0, (0xffu & u6) | 0x900u);
        u5 = ASK(LOOP, 0x280040u, NX_NONE, NX_NONE, 0x7fu);
        ASK(QUEUE, 0, 0xa0529u, 0xffff6e00u);
        set_var(0x300, u6);
        set_var(0x200, 1);
        u5 = set_var(0x100, u5);
        if (p1 == 0) {
            i3 = ASK(FIND, 0, 0, 0);
            u7 = ASK(DIRECTION, 0x20u, 0x26u, 0, 0xffd80000u);
            u8 = ASK(DIRECTION, 0x23u, 0x22u, 0xffd80000u, 0);
            s9 = p_201174(u7, (s32)r16s(i3 + 0xe));
            w8(0x2016e4u + 0xe, (int8_t)(s9 >> 0xb));
            w8(0x2016e4u + 0xf, (int8_t)(s9 >> 3));
            w8(0x2016e4u + 0xc, 0x48);
            w8(0x2016e4u + 0x16, (int8_t)((u32)u7 >> 8));
            w8(0x2016e4u + 0x17, (int8_t)u7);
            w8(0x2016e4u + 0x1e, (int8_t)((uint16_t)u8 >> 8));
            w8(0x2016e4u + 0x1f, (int8_t)u8);
            w8(0x2016e4u + 0x26, (int8_t)((uint16_t)r16u(i3 + 0xe) >> 8));
            w8(0x2016e4u + 0x27, (int8_t)r16u(i3 + 0xe));
            u5 = ASK(QUEUE, 1, 0x2016e4u);
        }
    }
    return u5;
}

/* Turns the wall from where it stands to where it should be. */
static void p_200ac4(void)
{
    s32 now = var(0x4001), way = now - (s32)p_200dbc();
    u32 run, sound;
    way = (way >> 6) / 4;
    if (!way) { set_var(0x200, 0); return; }
    w16(0x2016d0u + 2u, way);
    w16(0x2016d0u + 10u, 4);
    w8(0x2016d0u + 1u, 7);
    run = ASK_AT(ANIMATE, 0x2016d0u);
    ASK(QUEUE, 0, (run & 0xffu) | 0x900u);
    sound = ASK(LOOP, 0x280040u, NX_NONE, NX_NONE, 0x7fu);
    ASK(QUEUE, 0, 0xa0529u, 0xffff6e00u);
    set_var(0x300, run);
    set_var(0x200, 2);
    set_var(0x100, sound);
}

static u32 p_200b8e(s32 p1)
{
    s32 i4;
    u32 b7, u2, u3, u5, u6;
    u2 = ASK(ITEM_THERE, 0x20u, 0x23u, 0x35u);
    u3 = ASK(ITEM_THERE, 0x20u, 0x23u, 0x2cu);
    u2 = (u2 | u3) ^ 1;
    if (u2 == 0) { b7 = r8u(p1 + 9) | 8; } else { b7 = r8u(p1 + 9) & 0xf7; }
    w8(p1 + 9, b7);
    i4 = var(0x200u);
    u5 = var(0x300);
    u6 = var(0x100);
    if (u2 == 0) {
        if (i4 == 2) { return 0; }
        if (i4 == 1) {
            ASK(LOOP_STOP, u6);
            i4 = ASK(ANIMATE_STOP, u5);
            if (i4 < 1) { set_var(0x200u, 0); }
        }
        p_200ac4();
        i4 = 0x1202u;
        w32(ARGS + 0u, 0);
        w32(ARGS + 4u, 0x1202u);
        w32(ARGS + 8u, 0);
    } else {
        if (i4 == 1) { return 0; }
        if (i4 == 2) {
            ASK(LOOP_STOP, u6);
            i4 = ASK(ANIMATE_STOP, u5);
            if (i4 < 1) { set_var(0x200u, 0); }
        }
        p_20086e(0);
        i4 = 0x1200u;
        w32(ARGS + 0u, 0);
        w32(ARGS + 4u, 0x1200u);
        w32(ARGS + 8u, 0x5050000u);
    }
    ASK0(QUEUE);
    return 0;
}

static u32 p_200ce2(void)
{
    u32 u3;
    u3 = var(0x100);
    ASK(LOOP_STOP, u3);
    ASK(QUEUE, 1, 0x20172cu);
    return 0;
}

static u32 p_200d16(void)
{
    ASK(PARTY_STATE, 0);
    return 0;
}

static u32 p_200d50(void)
{
    u32 u2;
    u2 = var(0x100);
    ASK(LOOP_STOP, u2);
    ASK(QUEUE, 0, 0x823u, 0x22010000u);
    ASK(QUEUE, 0, 0x1e0820u, 0x26010000u);
    set_var(0x200, 0);
    return 0;
}

static u32 p_200dbc(void)
{
    s32 i2;
    i2 = ASK(FIND, 2, 0x20u, 0x23u);
    return r32(i2 + 8);
}

static u32 p_200ddc(u32 p1)
{
    s32 i2;
    i2 = ASK(FIND, 2, 0x20u, 0x23u);
    w32(i2 + 8, p1);
    return i2;
}

static u32 p_200e06(void)
{
    s32 i2;
    i2 = var(0);
    if (i2 != 0) { return 0xff02; }
    set_var(0, 1);
    ASK(QUEUE, 0, 0x1200u, 0x2050000u);
    return 0xff02;
}

/* The shortest turn from p2 to p1. */
static s32 p_201174(s32 p1, s32 p2)
{
    s32 turn = (int16_t)(p1 - p2), way = 1;
    if (turn < 0) { turn = (int16_t)-turn; way = -1; }
    if (turn > 0x4000) turn = (int16_t)(-0x8000 - turn);
    return way * turn;
}

static const Routine k_routines[] = {
    {0x00200054, (Any)p_200054, 1}, {0x0020041a, (Any)p_20041a, 1}, {0x0020044e, (Any)p_20044e, 0}, {0x002004f4, (Any)p_2004f4, 0},
    {0x002005c8, (Any)p_2005c8, 0}, {0x00200642, (Any)p_200642, 1}, {0x00200676, (Any)p_200676, 1}, {0x002006aa, (Any)p_2006aa, 0},
    {0x002006ca, (Any)p_2006ca, 1}, {0x00200720, (Any)p_200720, 0}, {0x00200748, (Any)p_200748, 0}, {0x00200770, (Any)p_200770, 0},
    {0x00200790, (Any)p_200790, 1}, {0x002007b6, (Any)p_2007b6, 1}, {0x002007dc, (Any)p_2007dc, 1}, {0x00200802, (Any)p_200802, 1},
    {0x00200848, (Any)p_200848, 1}, {0x0020086e, (Any)p_20086e, 1}, {0x00200ac4, (Any)p_200ac4, 0}, {0x00200b8e, (Any)p_200b8e, 1},
    {0x00200ce2, (Any)p_200ce2, 0}, {0x00200d16, (Any)p_200d16, 0}, {0x00200d50, (Any)p_200d50, 0}, {0x00200dbc, (Any)p_200dbc, 0},
    {0x00200ddc, (Any)p_200ddc, 1}, {0x00200e06, (Any)p_200e06, 0}, {0x00201174, (Any)p_201174, 2},
};
const NxProgram nx_program_02 = {0x0020155c, 0x00201668, 26, k_routines, sizeof k_routines / sizeof k_routines[0]};
