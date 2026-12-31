#include "nexus_v1_play_program.h"

enum { ARGS = 0x002022c0, STORE = 0x002022b4, COUNT = 0x002022b8, CODE = 0x002023c0, FAULT = 0x002022bc };
#include "nexus_v1_play_program.inc"

static void p_200c2e(void);
static void p_200ff4(s32 p1, s32 p2, u32 p3);
static void p_201176(void);
static u32 p_20131c(void);
static u32 p_201404(void);
static void p_20167a(void);
static void p_20177e(void);
static void p_2017f0(void);
static void p_201966(void);

static u32 p_200054(u32 p1)
{
    s32 i5;
    u32 b1, pu11, pu9, u10;
    pu9 = 0x20215cu;
    i5 = r32s(p1);
    if (i5 == 0) {
        vars_init(0x20, 0x20215cu);
        p_200c2e();
        p_20167a();
        p_201176();
        pu9 = 0x2022c0u;
        ASK(PLATE, 7);
        ASK(NODE, 1);
        ASK(NODE, 2);
        ASK(NODE, 4);
        ASK(NODE, 0x1eu);
        pu11 = 0x2022c8u;
        w32(0x2022d0u, 2);
        w32(ARGS + 0u, 0x3cu);
        w32(ARGS + 4u, 6);
        w32(ARGS + 8u, 4);
        w32(ARGS + 12u, 2);
        w32(ARGS + 20u, NX_NONE);
        w32(ARGS + 24u, NX_NONE);
        w32(ARGS + 28u, 0);
        ASK0(CREATURE);
        ASK(CREATURE, 0x33u, 1, 4, 2, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x37u, 0x15u, 4, 2, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 7, 0x26u, 4, 2, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 7, 0x2au, 4, 2, 1, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 3, 0xbu, 1, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x18u, 0x32u, 1, 1, 1, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x25u, 0x20u, 1, 1, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x13u, 0x1au, 2, 1, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x24u, 0x1eu, 2, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x21u, 0xeu, 2, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x31u, 0x1cu, 1, 1, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x35u, 0x26u, 1, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x21u, 0x14u, 1, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0xcu, 0x2cu, 2, 1, 2, NX_NONE, NX_NONE, 0);
        p_201966();
        u10 = 6;
        w32(ARGS + 0u, 0);
        w32(ARGS + 4u, 0x1200u);
        w32(ARGS + 8u, 0x4050000u);
    } else {
        if (i5 != 1) {
            if (i5 != 2) { return 0; }
            w32(p1 + 4u, (s32)0x20215cu);
            w32(p1 + 8u, 4);
            return 0;
        }
        vars_init(0x20, 0x20215cu);
        pu11 = r32s(p1 + 4u);
        i5 = 4;
        while (b1 = i5 != 0, i5 = i5 + -1, b1) {
            u10 = r32(pu11);
            pu11 = pu11 + 4;
            w32(pu9, u10);
            pu9 = pu9 + 4;
        }
        p_200c2e();
        p_20167a();
        i5 = var(0x302);
        if (i5 == 0) {
            pu9 = 0x2022c8u;
            w32(0x2022c4u, 0x51025);
            w32(ARGS + 0u, 0);
            w32(ARGS + 8u, 0);
            ASK0(QUEUE);
        }
        p_201176();
        pu9 = 0x2022c0u;
        ASK(PLATE, 7);
        ASK(NODE, 1);
        ASK(NODE, 2);
        ASK(NODE, 4);
        u10 = 4;
        w32(ARGS + 0u, 0x1eu);
    }
    ASK_AT(u10, 0x20215cu);
    return 0;
}

static u32 p_200418(void)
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

static u32 p_2004c8(void)
{
    s32 i1;
    i1 = var(0x101);
    if (i1 != 0) { return 0; }
    p_20177e();
    set_var(0x101, 1);
    return 0;
}

static u32 p_2004f2(s32 p1)
{
    u32 u3;
    u3 = ((u32)((r8u(p1 + 9) & 8) == 0) << 0x10) | 0x17000000;
    ASK(QUEUE, 0, 0x627u, u3);
    return 0;
}

static u32 p_200526(s32 p1)
{
    u32 u3;
    u3 = ((u32)(!PRESSED(p1)) << 0x10) | 0x22000000;
    ASK(QUEUE, 0, 0x626u, u3);
    return 0;
}

static u32 p_20055a(void)
{
    ASK(TELEPORT, 0x2eu, 0x39u, 0, 0, 0, 0);
    return 0;
}

/* Three walls that throw a fireball (7), lightning (8) and others in turn. */
static void p_2005a4(s32 p1)
{
    u32 b1 = r8u(p1 + 2), b2 = r8u(p1 + 3), n = r32(0x20247cu), kind = 7, wall = 6;
    if (n < 12u) { kind = 5u + (n & 3u); wall = 3u + (n >> 2); }
    w32(0x20247cu, n + 1u);
    if ((s32)(n + 1u) > 11) w32(0x20247cu, 0);
    if (r8u(p1 + 0xc) & 1) ASK(TELEPORT, kind, wall, NX_NONE, 0, 0, 0);
    else ASK(QUEUE, 0, 0x10a00u | kind, wall << 24 | b1 << 16 | b2 << 8);
}

static u32 p_200698(s32 p1)
{
    u32 u3;
    u3 = ((u32)((r8u(p1 + 9) & 8) == 0) << 0x10) | 0x13000000;
    ASK(QUEUE, 0, 0x62fu, u3);
    return 0;
}

static u32 p_2006cc(void)
{
    s32 i2;
    i2 = var(0x200);
    if (i2 != 0) { return 0; }
    ASK(QUEUE, 0, 0x830u, 0x27010000u);
    set_var(0x200, 1);
    return 0;
}

static u32 p_200728(void)
{
    ASK(LEAVE, 9, 0x25u, 3, 0, 0);
    return SHUT;
}

static u32 p_20074e(void)
{
    u32 pi4, pi6;
    pi4 = 0x2022c0u + 12u;
    pi6 = 0x2022c0u + 4u;
    w32(0x2023c4u, 0x1a);
    w16(0x2023c6u, 0x2e);
    w32(pi6, (s32)0x2023c4u);
    w32(pi4, 0xa007f5a);
    w32(ARGS + 0u, 0x180u);
    w32(ARGS + 8u, 0);
    ASK0(MISSILE);
    w16(0x2023c4u, 0x1a);
    w16(0x2023c6u, 0x32);
    w32(pi6, (s32)0x2023c4u);
    w32(pi4, 0xa007f5a);
    w32(ARGS + 0u, 0x180u);
    w32(ARGS + 8u, 0x8000u);
    ASK0(MISSILE);
    w32(pi6, 0x81c);
    w32(ARGS + 0u, 0);
    w32(ARGS + 8u, 0x2f010000u);
    ASK0(QUEUE);
    return 0;
}

static u32 p_2007d4(s32 p1)
{
    u32 u3;
    u3 = ((u32)((r8u(p1 + 9) & 8) == 0) << 0x10) | 0x11000000;
    ASK(QUEUE, 0, 0x633u, u3);
    return 0;
}

static u32 p_200808(s32 p1)
{
    u32 u3;
    u3 = ((u32)((r8u(p1 + 9) & 8) == 0) << 0x10) | 0x11000000;
    ASK(QUEUE, 0, 0x631u, u3);
    return 0;
}

static u32 p_20083c(void)
{
    s32 i1;
    i1 = var(1);
    if (i1 != 0) { return 0; }
    p_2017f0();
    set_var(1, 1);
    return 0;
}

static u32 p_200894(void)
{
    if (var(0x300)) return 0;
    ASK(QUEUE, 0, 0x81eu, 0x5010000u);
    w16(0x2023c4u, 0x19);
    w16(0x2023c6u, 6);
    ASK(MISSILE, 0x180u, 0x2023c4u, 0x4000u, 0xa007f5au);
    set_var(0x300, 1);
    return 0;
}

static u32 p_200910(void)
{
    s32 i1;
    i1 = var(0x100);
    if (i1 != 0) { return 0; }
    p_20131c();
    set_var(0x100, 1);
    return 0;
}

static u32 p_200938(void)
{
    s32 i1;
    i1 = var(0);
    if (i1 != 0) { return 0; }
    p_201404();
    set_var(0, 1);
    return 0;
}

static u32 p_20095e(u32 p1)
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

static u32 p_200a00(void)
{
    s32 i2;
    i2 = var(0x300);
    if (i2 != 0) {
        i2 = 0xe03u;
        ASK(QUEUE, 0, 0xe03u, 0xc0000000u);
    }
    return 0;
}

static u32 p_200a2a(void)
{
    s32 i2;
    i2 = var(0x200);
    if (i2 != 0) {
        i2 = 0xe03u;
        ASK(QUEUE, 0, 0xe03u, 0x80000000u);
    }
    return 0;
}

static u32 p_200a54(void)
{
    s32 i2;
    i2 = var(0x302);
    if (i2 == 0) {
        set_var(0x302, 1);
        ASK(QUEUE, 0, 0xf01u);
        i2 = ASK(FIND, 0xau, 0, 0);
        if (r16s(i2 + 0x10) != 0) {
            w16(i2 + 8, -r16s(i2 + 0x10));
            w16(i2 + 10, r16s(i2 + 8) >> 6);
            if (r16s(i2 + 10) == 0) { w16(i2 + 10, r16u(i2 + 8)); }
            w8(i2 + 3, r8u(i2 + 3) | 2);
        }
    }
    return SHUT;
}

static u32 p_200ae0(void)
{
    ASK(TELEPORT, 0x33u, 0x35u, NX_NONE, NX_NONE, 0, 0);
    return 0xff02;
}

static u32 p_200b34(void)
{
    ASK(TELEPORT, 0x33u, 0x34u, NX_NONE, NX_NONE, 0, 0);
    return 0xff02;
}

static u32 p_200b5c(void)
{
    ASK(LEAVE, 0xbu, 0x32u, 6, 0xc0u, 0);
    return SHUT;
}

static u32 p_200b84(u32 p1) { return say(p1, 0x3du); }
static u32 p_200baa(u32 p1) { return say(p1, 0x3eu); }
static u32 p_200bd0(u32 p1) { return say(p1, 0x3fu); }

static void p_200c2e(void)
{
    s32 i6, s7;
    u32 pu5, pu8, u3;
    pu8 = 0x202480u;
    for (i6 = 0; i6 < 2; i6 = i6 + 4) {
        pu5 = r32(pu8 + 8);
        w8(pu5, 4);
        w8(pu5 + 1u, 0x1e);
        w16(pu5 + 2, 0);
        w16(pu5 + 4, r16u(pu8));
        w16(pu5 + 6, r16u(pu8 + 2u));
        w32(pu5 + 8, 0);
        w32(pu5 + 0xc, 0);
        w16(pu5 + 0x10, 0);
        w32(pu5 + 0x18, 0x41);
        w32(pu5 + 0x1c, 0);
        w16(pu5 + 0x20, 0xffff);
        s7 = (int16_t)i6;
        w16(pu5 + 0x22, s7);
        w32(pu5 + 0x14, 0xb333u);
        w16(pu5 + 0x12, 0);
        u3 = ASK_AT(ANIMATE, pu5);
        ASK(QUEUE, 0, ((s32)(int16_t)r16u(pu8 + 4u) << 0x10) | (u3 & 0xff) | 0x900);
        pu5 = r32(pu8 + 0x18u);
        w8(pu5, 4);
        w8(pu5 + 1u, 0x1e);
        w16(pu5 + 2, 0);
        w16(pu5 + 4, r16u(pu8 + 16u));
        w16(pu5 + 6, r16u(pu8 + 18u));
        w32(pu5 + 8, 0);
        w32(pu5 + 0xc, 0);
        w16(pu5 + 0x10, 0);
        w32(pu5 + 0x18, 0x41);
        w32(pu5 + 0x1c, 0);
        w16(pu5 + 0x20, 0xffff);
        w16(pu5 + 0x22, s7 + 1);
        w32(pu5 + 0x14, 0xb333u);
        w16(pu5 + 0x12, 0);
        u3 = ASK_AT(ANIMATE, pu5);
        ASK(QUEUE, 0, ((s32)(int16_t)r16u(pu8 + 20u) << 0x10) | (u3 & 0xff) | 0x900);
        pu5 = r32(pu8 + 0x28u);
        w8(pu5, 4);
        w8(pu5 + 1u, 0x1e);
        w16(pu5 + 2, 0);
        w16(pu5 + 4, r16u(pu8 + 32u));
        w16(pu5 + 6, r16u(pu8 + 34u));
        w32(pu5 + 8, 0);
        w32(pu5 + 0xc, 0);
        w16(pu5 + 0x10, 0);
        w32(pu5 + 0x18, 0x41);
        w32(pu5 + 0x1c, 0);
        w16(pu5 + 0x20, 0xffff);
        w16(pu5 + 0x22, s7 + 2);
        w32(pu5 + 0x14, 0xb333u);
        w16(pu5 + 0x12, 0);
        u3 = ASK_AT(ANIMATE, pu5);
        ASK(QUEUE, 0, ((s32)(int16_t)r16u(pu8 + 36u) << 0x10) | (u3 & 0xff) | 0x900);
        pu5 = r32(pu8 + 0x38u);
        w8(pu5, 4);
        w8(pu5 + 1u, 0x1e);
        w16(pu5 + 2, 0);
        w16(pu5 + 4, r16u(pu8 + 48u));
        w16(pu5 + 6, r16u(pu8 + 50u));
        w32(pu5 + 8, 0);
        w32(pu5 + 0xc, 0);
        w16(pu5 + 0x10, 0);
        w32(pu5 + 0x18, 0x41);
        w32(pu5 + 0x1c, 0);
        w16(pu5 + 0x20, 0xffff);
        w16(pu5 + 0x22, s7 + 3);
        w32(pu5 + 0x14, 0xb333u);
        w16(pu5 + 0x12, 0);
        u3 = ASK_AT(ANIMATE, pu5);
        ASK(QUEUE, 0, ((s32)(int16_t)r16u(pu8 + 52u) << 0x10) | (u3 & 0xff) | 0x900);
        pu8 = pu8 + 0x40u;
    }
    for (; i6 < 6; i6 = i6 + 1) {
        pu5 = r32(pu8 + 8);
        w8(pu5, 4);
        w8(pu5 + 1u, 0x1e);
        w16(pu5 + 2, 0);
        w16(pu5 + 4, r16u(pu8));
        w16(pu5 + 6, r16u(pu8 + 2u));
        w32(pu5 + 8, 0);
        w32(pu5 + 0xc, 0);
        w16(pu5 + 0x10, 0);
        w32(pu5 + 0x18, 0x41);
        w32(pu5 + 0x1c, 0);
        w16(pu5 + 0x20, 0xffff);
        w16(pu5 + 0x22, (int16_t)i6);
        w32(pu5 + 0x14, 0xb333u);
        w16(pu5 + 0x12, 0);
        u3 = ASK_AT(ANIMATE, pu5);
        ASK(QUEUE, 0, ((s32)(int16_t)r16u(pu8 + 4u) << 0x10) | (u3 & 0xff) | 0x900);
        pu8 = pu8 + 0x10u;
    }
}

static u32 p_200e56(s32 p1)
{
    s32 i4, i5, i6, s1;
    u32 ps7;
    i6 = r32s(p1 + 0xc);
    if (7 < r32s(p1 + 8)) { w32(p1 + 8, 7); }
    s1 = r16s(p1 + 0x20);
    ps7 = (r16s(p1 + 0x22) * 0x10 + 0x202480u);
    if (s1 == -1) {
        i4 = (s32)r16s(p1 + 0x10);
        i5 = i4 + r32s(p1 + 8);
        w16(p1 + 0x10, r16s(p1 + 0x10) + (int16_t)r32s(p1 + 8));
        i4 = r32s(i6 + 8) - (i5 * i5 - i4 * i4) * r32s(p1 + 0x18);
        w32(i6 + 8, i4);
        if ((i4 <= r32s(p1 + 0x14)) && (r16s(p1 + 0x12) == 0)) {
            p_200ff4((s32)r16s(ps7), (s32)r16s(ps7 + 2u), (s32)r16s(ps7 + 6u));
            i4 = ASK(FIND, 3, (s32)r16s(ps7), (s32)r16s(ps7 + 2u));
            w8(i4 + 4, r8u(i4 + 4) & 0xf7);
            w16(p1 + 0x12, 1);
        }
        if (r32s(i6 + 8) <= r32s(p1 + 0x1c)) {
            i4 = 0x543u;
            w32(i6 + 8, r32(p1 + 0x1c));
            w32(p1 + 0x1c, 0x30000u);
            w16(p1 + 0x10, 0x32);
            w32(p1 + 0x14, 0x10000u);
            w16(p1 + 0x12, 0);
            w16(p1 + 0x20, 0);
            w32(p1 + 0x18, r32(ps7 + 0xcu));
            ASK(QUEUE, 0, 0x543u, ((s32)r16s(ps7) << 0x18) | ((s32)r16s(ps7 + 2u) << 0x10) | 0x7f00);
        }
    } else if (s1 == 0) {
        w16(p1 + 0x10, r16s(p1 + 0x10) - (int16_t)r32(p1 + 8));
        if (r16s(p1 + 0x10) < 1) {
            w16(p1 + 0x10, 0);
            if (r32s(p1 + 0x1c) == 0) { w16(p1 + 0x20, 0xffff); } else { w16(p1 + 0x20, 1); }
        }
    } else if (s1 == 1) {
        i4 = r32s(i6 + 8) + r32s(p1 + 0x18) * r32s(p1 + 8);
        w32(i6 + 8, i4);
        if ((r32s(p1 + 0x14) <= i4) && (r16s(p1 + 0x12) == 0)) {
            i4 = ASK(FIND, 3, (s32)r16s(ps7), (s32)r16s(ps7 + 2u));
            w8(i4 + 4, r8u(i4 + 4) | 8);
            w16(p1 + 0x12, 1);
        }
        if (r32s(p1 + 0x1c) <= r32s(i6 + 8)) {
            w32(i6 + 8, r32(p1 + 0x1c));
            w32(p1 + 0x1c, 0);
            w16(p1 + 0x10, 0x1e);
            w16(p1 + 0x20, 0);
            w32(p1 + 0x18, 0x41);
            w32(p1 + 0x14, 0xb333u);
            w16(p1 + 0x12, 0);
        }
    }
    return 0;
}

static void p_200ff4(s32 p1, s32 p2, u32 p3)
{
    s32 s30;
    s32 i3;
    u32 ps2, u4, u5;
    ps2 = ASK(FIND, 1, 0, 0);
    i3 = (s32)p1;
    if (r16s(ps2) != i3) { return; }
    if ((s32)r16s(ps2 + 2u) != (s32)p2) { return; }
    ASK(PARTY, 0x28u, 0x80u, 1);
    u4 = 0x7f00u;
    ASK(QUEUE, 0, 0x10503u, (i3 << 0x18) | ((s32)p2 << 0x10) | 0x7f00u);
    if (r32s(ps2 + 8) < 0) {
        u4 = 8;
        if (r32s(ps2 + 0xcu) < 0) {
            if (r32s(ps2 + 0xcu) < r32s(ps2 + 8)) {
                u4 = 4;
                u5 = 8;
            } else {
                u4 = 8;
                u5 = 4;
            }
            goto L2010fa;
        }
        if (-r32s(ps2 + 8) <= r32s(ps2 + 0xcu)) {
            u4 = 1;
            u5 = 8;
            goto L2010fa;
        }
    } else {
        u4 = 2;
        if (r32s(ps2 + 0xcu) < 0) {
            if (-r32s(ps2 + 0xcu) < r32s(ps2 + 8)) {
                u4 = 2;
                u5 = 4;
            } else {
                u4 = 4;
                u5 = 2;
            }
            goto L2010fa;
        }
        if (r32s(ps2 + 8) <= r32s(ps2 + 0xcu)) {
            u4 = 1;
            u5 = 2;
            goto L2010fa;
        }
    }
    u5 = 1;
L2010fa:;
    if (((p3 & u4) == 0) && (u4 = u5, (p3 & u5) == 0)) {
        for (u4 = 1; ((u32)p3 & u4 & 0xffff) == 0; u4 = u4 << 1) {
        }
    }
    u4 = u4 & 0xffff;
    s30 = p1;
    if (u4 == 1) { p2 = p2 + 1; } else if (u4 == 2) { s30 = p1 + 1; } else if (u4 == 4) { p2 = p2 + -1; } else { s30 = p1 + -1; }
    i3 = ASK(QUEUE, 0, 0xe04u, ((s32)s30 << 0x18) | ((s32)p2 << 0x10));
}

static void p_201176(void)
{
    s32 i2;
    i2 = var(0x100);
    if (i2 == 0) {
        i2 = ASK(FIND, 3, 9, 0x23u);
        w8(i2 + 4, r8u(i2 + 4) | 8);
        i2 = ASK(FIND, 3, 0xcu, 0x23u);
        w8(i2 + 4, r8u(i2 + 4) | 8);
    } else {
        i2 = ASK(FIND, 3, 0xau, 0x23u);
        w8(i2 + 4, r8u(i2 + 4) | 8);
        i2 = ASK(FIND, 3, 0xbu, 0x23u);
        w8(i2 + 4, r8u(i2 + 4) | 8);
        i2 = ASK(FIND, 2, 0xau, 0x23u);
        w32(i2 + 4, 0xfffec000);
        i2 = ASK(FIND, 2, 0xbu, 0x23u);
        w32(i2 + 4, 0x14000);
    }
    i2 = var(0);
    if (i2 == 0) {
        i2 = ASK(FIND, 3, 0xcu, 0x28u);
        w8(i2 + 4, r8u(i2 + 4) | 8);
        i2 = ASK(FIND, 3, 0xfu, 0x28u);
        w8(i2 + 4, r8u(i2 + 4) | 8);
    } else {
        i2 = ASK(FIND, 3, 0xdu, 0x28u);
        w8(i2 + 4, r8u(i2 + 4) | 8);
        i2 = ASK(FIND, 3, 0xeu, 0x28u);
        w8(i2 + 4, r8u(i2 + 4) | 8);
        i2 = ASK(FIND, 2, 0xdu, 0x28u);
        w32(i2 + 4, 0xfffec000);
        i2 = ASK(FIND, 2, 0xeu, 0x28u);
        w32(i2 + 4, 0x14000);
    }
}

static u32 p_20131c(void)
{
    s32 i5;
    u32 u6;
    i5 = ASK(FIND, 3, 9, 0x23u);
    w8(i5 + 4, r8u(i5 + 4) & 0xf7);
    w16(0x2024e2u, 0x140u);
    u6 = ASK_AT(ANIMATE, 0x2024e0u);
    ASK(QUEUE, 0, (u6 & 0xffu) | 0x10900);
    i5 = ASK(FIND, 3, 0xcu, 0x23u);
    w8(i5 + 4, r8u(i5 + 4) & 0xf7);
    w16(0x2024f6u, 0x140u);
    u6 = ASK_AT(ANIMATE, 0x2024f4u);
    ASK(QUEUE, 0, (u6 & 0xffu) | 0x10900);
    u6 = ASK(LOOP, 0x3c0017u, 0xau, 0x23u, 0x7fu);
    return set_var(0x301, u6);
}

static u32 p_201404(void)
{
    s32 i5;
    u32 u6;
    i5 = ASK(FIND, 3, 0xcu, 0x28u);
    w8(i5 + 4, r8u(i5 + 4) & 0xf7);
    w16(0x20250au, 0x140u);
    u6 = ASK_AT(ANIMATE, 0x202508u);
    ASK(QUEUE, 0, (u6 & 0xffu) | 0x10900);
    i5 = ASK(FIND, 3, 0xfu, 0x28u);
    w8(i5 + 4, r8u(i5 + 4) & 0xf7);
    w16(0x20251eu, 0x140u);
    u6 = ASK_AT(ANIMATE, 0x20251cu);
    ASK(QUEUE, 0, (u6 & 0xffu) | 0x10900);
    u6 = ASK(LOOP, 0x3c0017u, 0xdu, 0x28u, 0x7fu);
    return set_var(0x201, u6);
}

static u32 p_2014c0(void)
{
    s32 i2;
    u32 u3;
    i2 = ASK(FIND, 3, 0xau, 0x23u);
    w8(i2 + 4, r8u(i2 + 4) | 8);
    i2 = ASK(FIND, 2, 0xau, 0x23u);
    w32(i2 + 4, 0xfffec000);
    u3 = var(0x301);
    return ASK(LOOP_STOP, u3);
}

static u32 p_201528(void)
{
    s32 i2;
    i2 = ASK(FIND, 3, 0xbu, 0x23u);
    w8(i2 + 4, r8u(i2 + 4) | 8);
    i2 = ASK(FIND, 2, 0xbu, 0x23u);
    w32(i2 + 4, 0x14000);
    return i2;
}

static u32 p_2015b8(void)
{
    s32 i2;
    u32 pu4, u3;
    pu4 = 0x2022c0u + 4u;
    w32(pu4, 0xd);
    w32(ARGS + 0u, 3);
    w32(ARGS + 8u, 0x28u);
    i2 = ASK0(FIND);
    w8(i2 + 4, r8u(i2 + 4) | 8);
    w32(pu4, 0xd);
    w32(ARGS + 0u, 2);
    w32(ARGS + 8u, 0x28u);
    i2 = ASK0(FIND);
    w32(i2 + 4, 0xfffec000);
    u3 = var(0x201);
    return ASK(LOOP_STOP, u3);
}

static u32 p_201622(void)
{
    s32 i2;
    i2 = ASK(FIND, 3, 0xeu, 0x28u);
    w8(i2 + 4, r8u(i2 + 4) | 8);
    i2 = ASK(FIND, 2, 0xeu, 0x28u);
    w32(i2 + 4, 0x14000);
    return i2;
}

static void p_20167a(void)
{
    s32 i3;
    i3 = var(0x101);
    if (i3 == 0) {
        i3 = ASK(FIND, 2, 0x23u, 0x27u);
        w16(i3 + 0x16, 0x4000u);
        i3 = ASK(FIND, 2, 0x26u, 0x27u);
        w16(i3 + 0x16, 0x4000u);
    } else {
        i3 = ASK(FIND, 3, 0x23u, 0x27u);
        w8(i3 + 4, r8u(i3 + 4) | 8);
    }
    i3 = var(1);
    if (i3 == 0) {
        i3 = ASK(FIND, 2, 0x29u, 0x10u);
        w16(i3 + 0x16, 0x4000u);
        i3 = ASK(FIND, 2, 0x2cu, 0x10u);
        w16(i3 + 0x16, 0x4000u);
    } else {
        i3 = ASK(FIND, 3, 0x2cu, 0x10u);
        w8(i3 + 4, r8u(i3 + 4) | 8);
    }
}

static void p_20177e(void)
{
    u32 u3, u4;
    u3 = ASK_AT(ANIMATE, 0x202530u);
    ASK(QUEUE, 0, (u3 & 0xffu) | 0x10900u);
    u4 = ASK_AT(ANIMATE, 0x202548u);
    ASK(QUEUE, 0, (u4 & 0xff) | 0x10900);
    set_var(0x101, 1);
    ASK(QUEUE, 0, 0x540u, 0x23277f00u);
}

static void p_2017f0(void)
{
    u32 u2, u3;
    u2 = ASK_AT(ANIMATE, 0x202560u);
    ASK(QUEUE, 0, (u2 & 0xffu) | 0x10900u);
    u3 = ASK_AT(ANIMATE, 0x202578u);
    ASK(QUEUE, 0, (u3 & 0xff) | 0x10900);
    set_var(1, 1);
    ASK(QUEUE, 0, 0x540u, 0x29107f00u);
}

static u32 p_201890(s32 p1)
{
    s32 i4;
    u32 u2;
    i4 = r32s(p1 + 0xc);
    if (7 < r32s(p1 + 8)) { w32(p1 + 8, 7); }
    w16(i4 + 0x16, r16s(i4 + 0x16) + r16s(p1 + 0x16) * (int16_t)r32(p1 + 8));
    if (r16s(i4 + 0x16) < 1) {
        w16(i4 + 0x16, 0);
        if (r16s(p1 + 0x10) == 1) {
            i4 = ASK(FIND, 3, 0x23u, 0x27u);
            w8(i4 + 4, r8u(i4 + 4) | 8);
            ASK(QUEUE, 0, 0x541u, 0x23277f00u);
        }
        if (r16s(p1 + 0x10) == 2) {
            i4 = ASK(FIND, 3, 0x2cu, 0x10u);
            w8(i4 + 4, r8u(i4 + 4) | 8);
            ASK(QUEUE, 0, 0x541u, 0x2c107f00u);
        }
        u2 = 1;
    } else { u2 = 0; }
    return u2;
}

static void p_201966(void)
{
    s32 i2;
    u32 pu4;
    pu4 = 0x2022c0u + 4u;
    w32(pu4, 0x3d);
    w32(ARGS + 0u, 0x3du);
    w32(ARGS + 8u, 0x1eu);
    w32(ARGS + 12u, 4);
    w32(ARGS + 16u, 1);
    w32(ARGS + 20u, 0xc0u);
    w32(ARGS + 24u, 0);
    w32(ARGS + 28u, 0);
    ASK0(CREATURE);
    w32(pu4, 0x3d);
    w32(ARGS + 0u, 7);
    w32(ARGS + 8u, 0x3du);
    i2 = ASK0(FIND);
    w32(pu4, 0x24);
    w32(ARGS + 0u, (u32)r8u(i2 + 2));
    w32(ARGS + 8u, 1);
    ASK0(CREATURE_MOVE);
    w32(pu4, 0x1200);
    w32(ARGS + 0u, 0);
    w32(ARGS + 8u, 0x7050000u);
    ASK0(QUEUE);
}

static u32 p_201a04(void)
{
    s32 i2;
    i2 = ASK(FIND, 7, 0x3du, 0x3du);
    ASK(CREATURE_MOVE, (u32)r8u(i2 + 2), 0x24u, 1);
    return 0;
}

static u32 p_201a50(s32 p1)
{
    s32 i2;
    u32 u3;
    i2 = var(0x302u);
    if (r32s(p1 + 4) != 1) {
        if (i2 == 1) { u3 = 2; } else {
            if (i2 != 2) {
                if (i2 == 3) {
                    i2 = ASK(FIND, 8, 0, 0);
                    if (i2 == 0) {
                        set_var(0x302u, 4);
                        return 3;
                    }
                    return 0xffffffff;
                }
                if (i2 == 4) {
                    w8(r32s(p1 + 0xc) + 3, r8u(r32s(p1 + 0xc) + 3) | 0x40);
                    ASK(QUEUE, 0, 0xf00u);
                    return 0xfffffffb;
                }
                return 0xffffffff;
            }
            ASK(MESSAGE, 0x40u);
            u3 = 3;
        }
        set_var(0x302u, u3);
    }
    return 0xffffffff;
}

static u32 p_201af6(void)
{
    s32 i2;
    i2 = var(0x202);
    if (i2 != 0) { return 0xff02; }
    set_var(0x202, 1);
    ASK(QUEUE, 0, 0x1200u, 0x3050000u);
    return 0xff02;
}

static u32 p_201b4e(void)
{
    s32 i2;
    i2 = var(0x102);
    if (i2 != 0) { return 0xff02; }
    set_var(0x102, 1);
    ASK(QUEUE, 0, 0x1200u, 0x3050000u);
    return 0xff02;
}

/* A square that throws the spell of its column at itself. */
static u32 p_200bf6(u32 p1)
{
    u32 x = r8u(p1 + 2u), y = r8u(p1 + 3u);
    return ASK(QUEUE, 0, 0xa00u | (x + 20u), y << 24 | x << 16 | y << 8);
}

static const Routine k_routines[] = {
    {0x00200bf6, (Any)p_200bf6, 1},
    {0x00200054, (Any)p_200054, 1}, {0x00200418, (Any)p_200418, 0}, {0x002004c8, (Any)p_2004c8, 0}, {0x002004f2, (Any)p_2004f2, 1},
    {0x00200526, (Any)p_200526, 1}, {0x0020055a, (Any)p_20055a, 0}, {0x002005a4, (Any)p_2005a4, 1}, {0x00200698, (Any)p_200698, 1},
    {0x002006cc, (Any)p_2006cc, 0}, {0x00200728, (Any)p_200728, 0}, {0x0020074e, (Any)p_20074e, 0}, {0x002007d4, (Any)p_2007d4, 1},
    {0x00200808, (Any)p_200808, 1}, {0x0020083c, (Any)p_20083c, 0}, {0x00200894, (Any)p_200894, 0}, {0x00200910, (Any)p_200910, 0},
    {0x00200938, (Any)p_200938, 0}, {0x0020095e, (Any)p_20095e, 1}, {0x00200a00, (Any)p_200a00, 0}, {0x00200a2a, (Any)p_200a2a, 0},
    {0x00200a54, (Any)p_200a54, 0}, {0x00200ae0, (Any)p_200ae0, 0}, {0x00200b34, (Any)p_200b34, 0}, {0x00200b5c, (Any)p_200b5c, 0},
    {0x00200b84, (Any)p_200b84, 1}, {0x00200baa, (Any)p_200baa, 1}, {0x00200bd0, (Any)p_200bd0, 1}, {0x00200c2e, (Any)p_200c2e, 0},
    {0x00200e56, (Any)p_200e56, 1}, {0x00200ff4, (Any)p_200ff4, 3}, {0x00201176, (Any)p_201176, 0}, {0x0020131c, (Any)p_20131c, 0},
    {0x00201404, (Any)p_201404, 0}, {0x002014c0, (Any)p_2014c0, 0}, {0x00201528, (Any)p_201528, 0}, {0x002015b8, (Any)p_2015b8, 0},
    {0x00201622, (Any)p_201622, 0}, {0x0020167a, (Any)p_20167a, 0}, {0x0020177e, (Any)p_20177e, 0}, {0x002017f0, (Any)p_2017f0, 0},
    {0x00201890, (Any)p_201890, 1}, {0x00201966, (Any)p_201966, 0}, {0x00201a04, (Any)p_201a04, 0}, {0x00201a50, (Any)p_201a50, 1},
    {0x00201af6, (Any)p_201af6, 0}, {0x00201b4e, (Any)p_201b4e, 0},
};
const NxProgram nx_program_10 = {0x002022bc, 0x002023d8, 41, k_routines, sizeof k_routines / sizeof k_routines[0]};
