#include "nexus_v1_play_program.h"

enum { ARGS = 0x00202984, STORE = 0x00202978, COUNT = 0x0020297c, CODE = 0x00202a84, FAULT = 0x00202980 };
#include "nexus_v1_play_program.inc"

static void p_2019bc(void);
static u32 p_201b90(s32 p1);
static void p_201f5c(void);
static void p_202088(void);

static u32 p_200054(u32 p1)
{
    s32 i4;
    u32 b1, pu10, pu11, pu2, u9;
    pu10 = 0x2028f8u;
    i4 = r32s(p1);
    if (i4 == 0) {
        vars_init(0x20, 0x2028f8u);
        pu2 = 0x20298cu;
        pu11 = 0x202988u;
        pu10 = 0x202984u;
        i4 = ASK(FIND, 3, 0x15u, 0xfu);
        set_var(0x4001, (s32)(int16_t)(((s32)(int16_t)(r16u(i4 + 2) & 0x3ff) << 0x16) >> 0x16));
        set_var(0, 0xff);
        ASK(QUEUE, 0, 0x3c1032u, 0);
        p_201f5c();
        ASK(NODE, 0);
        ASK(NODE, 1);
        ASK(NODE, 0xfu);
        ASK(CREATURE, 0xfu, 0x26u, 1, 1, 1, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x33u, 0x29u, 1, 1, 1, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 9, 0xau, 1, 1, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x14u, 0x22u, 0, 4, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x22u, 0x20u, 0, 4, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x23u, 0x28u, 0, 4, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x25u, 8, 0, 4, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x3cu, 0x20u, 0, 4, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 6, 0x1du, 0xfu, 2, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x1du, 0x19u, 0xfu, 2, 1, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x1eu, 0x11u, 0xfu, 2, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0xdu, 4, 1, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x3cu, 0x18u, 1, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x30u, 0x20u, 0xfu, 4, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x2bu, 0x1eu, 0, 4, 2, NX_NONE, NX_NONE, 0);
    } else if (i4 == 1) {
        vars_init(0x20, 0x2028f8u);
        pu11 = r32s(p1 + 4u);
        i4 = 4;
        while (pu2 = 0x202984u, b1 = i4 != 0, i4 = i4 + -1, b1) {
            u9 = r32(pu11);
            pu11 = pu11 + 4;
            w32(pu10, u9);
            pu10 = pu10 + 4;
        }
        w32(ARGS + 0u, 0);
        ASK_AT(NODE, pu2);
        w32(pu2, 1);
        ASK_AT(NODE, pu2);
        w32(pu2, 0xf);
        ASK_AT(NODE, pu2);
        p_201f5c();
        p_202088();
    } else if (i4 == 2) {
        w32(p1 + 4u, (s32)0x2028f8u);
        w32(p1 + 8u, 4);
    }
    return 0;
}

static u32 p_200418(void)
{
    return ASK(IS_DOWN, 0, 0x10u, 0x1au) ? ASK(QUEUE, 0, 0x610u, 0x1a000000u) : 0;
}

static u32 p_200456(s32 p1)
{
    if ((r8u(p1 + 9) & 8) == 0) { return 1; }
    set_var(0x100, 1);
    ASK(QUEUE, 0, 0x822u, 0xd010000u);
    return 0;
}

static u32 p_20048c(void)
{
    s32 i2;
    i2 = ASK(IS_DOWN, 0, 0x1au, 0xfu);
    if (i2 != 0) {
        i2 = 0x61au;
        ASK(QUEUE, 0, 0x61au, 0xf000000u);
    }
    return 0;
}

static u32 p_2004c8(s32 p1)
{
    u32 u3;
    u3 = ((u32)((r8u(p1 + 9) & 8) == 0) << 0x10) | 0xb000000;
    ASK(QUEUE, 0, 0x613u, u3);
    return 0;
}

static u32 p_2004fc(s32 p1)
{
    u32 b1, u3;
    b1 = r8u(p1 + 9);
    u3 = ((u32)((b1 & 8) == 0) << 0x10) | 0xf000000;
    ASK(QUEUE, 0, 0x62fu, u3);
    ASK(QUEUE, 0, 0x631u, u3);
    return 0;
}

static u32 p_2005c6(s32 p1)
{
    s32 i2;
    i2 = ASK(IS_DOWN, 0, 0xcu, 0x25u);
    if ((i2 == 0) && (PRESSED(p1))) {
        i2 = 0x60cu;
        ASK(QUEUE, 0, 0x60cu, 0x25010000u);
        ASK(QUEUE, 0, 0x3c060cu, 0x25000000u);
    }
    return 0;
}

static u32 p_200664(s32 p1)
{
    s32 i2;
    i2 = ASK(IS_DOWN, 0, 3, 0x25u);
    if ((i2 == 0) && (PRESSED(p1))) {
        i2 = 0x603u;
        ASK(QUEUE, 0, 0x603u, 0x25010000u);
        ASK(QUEUE, 0, 0x3c0603u, 0x25000000u);
    }
    return 0;
}

static u32 p_2006d8(s32 p1)
{
    s32 i2;
    i2 = ASK(IS_DOWN, 0, 9, 0x2bu);
    if ((i2 == 0) && (PRESSED(p1))) {
        i2 = 0x609u;
        ASK(QUEUE, 0, 0x609u, 0x2b010000u);
        ASK(QUEUE, 0, 0x3c0609u, 0x2b000000u);
    }
    return 0;
}

static u32 p_200770(s32 p1)
{
    s32 i2;
    i2 = ASK(IS_DOWN, 0, 9, 0x22u);
    if ((i2 == 0) && (PRESSED(p1))) {
        i2 = 0x609u;
        ASK(QUEUE, 0, 0x609u, 0x22010000u);
        ASK(QUEUE, 0, 0x3c0609u, 0x22000000u);
    }
    return 0;
}

static u32 p_2007e4(s32 p1)
{
    s32 i2;
    i2 = ASK(IS_DOWN, 0, 3, 0x28u);
    if ((i2 == 0) && (PRESSED(p1))) {
        i2 = 0x603u;
        ASK(QUEUE, 0, 0x603u, 0x28010000u);
        ASK(QUEUE, 0, 0x3c0603u, 0x28000000u);
    }
    return 0;
}

static u32 p_20087c(s32 p1)
{
    s32 i2;
    i2 = ASK(IS_DOWN, 0, 6, 0x2bu);
    if ((i2 == 0) && (PRESSED(p1))) {
        i2 = 0x606u;
        ASK(QUEUE, 0, 0x606u, 0x2b010000u);
        ASK(QUEUE, 0, 0x3c0606u, 0x2b000000u);
    }
    return 0;
}

static u32 p_2008f0(s32 p1)
{
    s32 i2;
    i2 = ASK(IS_DOWN, 0, 6, 0x22u);
    if ((i2 == 0) && (PRESSED(p1))) {
        i2 = 0x606u;
        ASK(QUEUE, 0, 0x606u, 0x22010000u);
        ASK(QUEUE, 0, 0x3c0606u, 0x22000000u);
    }
    return 0;
}

static u32 p_200964(void)
{
    s32 i2, i3;
    u32 u4;
    i2 = var(0x300);
    u4 = 0xff02u;
    if (i2 < 2) {
        i3 = ASK0(HAND);
        if (i3 == 0xb9) {
            set_var(0x300, i2 + 1);
            ASK(SET_HAND, NX_NONE, 0);
            if (1 < i2 + 1) {
                i2 = 0x816u;
                ASK(QUEUE, 0, 0x816u, 0x16010000u);
            }
        }
        u4 = 0;
    }
    return u4;
}

static u32 p_2009fa(s32 p1)
{
    u32 u4, u5, u6;
    u6 = var(0x4001);
    if (!PRESSED(p1)) {
        w16(0x202bfau, 0);
        w16(0x202bf8u, 0xffff);
        w16(0x202beeu, u6);
        w16(0x202becu, 1);
    } else {
        w16(0x202beeu, 0);
        w16(0x202becu, 0xffff);
        w16(0x202bfau, u6);
        w16(0x202bf8u, 1);
    }
    w8(0x202be5u, 0);
    w8(0x202bf1u, 0x3e);
    u4 = ASK_AT(ANIMATE, 0x202be4u);
    ASK(QUEUE, 0, (u4 & 0xffu) | 0x10900u);
    u5 = ASK_AT(ANIMATE, 0x202bf0u);
    ASK(QUEUE, 0, (u5 & 0xff) | 0x10900);
    ASK(QUEUE, 1, 0x202a88u);
    return 0;
}

static u32 p_200af0(s32 p1)
{
    u32 u4, u5;
    u5 = var(0x4001);
    if (!PRESSED(p1)) {
        w16(0x202c12u, 0);
        w16(0x202c10u, 0xffff);
        w16(0x202c06u, u5);
        w16(0x202c04u, 1);
    } else {
        w16(0x202c06u, 0);
        w16(0x202c04u, 0xffff);
        w16(0x202c12u, u5);
        w16(0x202c10u, 1);
    }
    w8(0x202bfdu, 0);
    w8(0x202c09u, 0x3e);
    u4 = ASK_AT(ANIMATE, 0x202bfcu);
    ASK(QUEUE, 0, (u4 & 0xff) | 0x10900);
    u4 = ASK_AT(ANIMATE, 0x202c08u);
    ASK(QUEUE, 0, (u4 & 0xff) | 0x10900);
    ASK(QUEUE, 1, 0x202a88u);
    return 0;
}

static u32 p_200ba0(s32 p1)
{
    u32 u4, u5;
    u5 = var(0x4001);
    if (!PRESSED(p1)) {
        w16(0x202c2au, 0);
        w16(0x202c28u, 0xffff);
        w16(0x202c1eu, u5);
        w16(0x202c1cu, 1);
    } else {
        w16(0x202c1eu, 0);
        w16(0x202c1cu, 0xffff);
        w16(0x202c2au, u5);
        w16(0x202c28u, 1);
    }
    w8(0x202c15u, 0);
    w8(0x202c21u, 0x3e);
    u4 = ASK_AT(ANIMATE, 0x202c14u);
    ASK(QUEUE, 0, (u4 & 0xff) | 0x10900);
    u4 = ASK_AT(ANIMATE, 0x202c20u);
    ASK(QUEUE, 0, (u4 & 0xff) | 0x10900);
    ASK(QUEUE, 1, 0x202a88u);
    return 0;
}

static u32 p_200c98(s32 p1)
{
    u32 u4, u5;
    u5 = var(0x4001);
    if (!PRESSED(p1)) {
        w16(0x202c42u, 0);
        w16(0x202c40u, 0xffff);
        w16(0x202c36u, u5);
        w16(0x202c34u, 1);
    } else {
        w16(0x202c36u, 0);
        w16(0x202c34u, 0xffff);
        w16(0x202c42u, u5);
        w16(0x202c40u, 1);
    }
    w8(0x202c2du, 0);
    w8(0x202c39u, 0x3e);
    u4 = ASK_AT(ANIMATE, 0x202c2cu);
    ASK(QUEUE, 0, (u4 & 0xff) | 0x10900);
    u4 = ASK_AT(ANIMATE, 0x202c38u);
    ASK(QUEUE, 0, (u4 & 0xff) | 0x10900);
    ASK(QUEUE, 1, 0x202a88u);
    return 0;
}

static u32 p_200da0(s32 p1)
{
    u32 u4, u5;
    u5 = var(0x4001);
    if (!PRESSED(p1)) {
        w16(0x202c5au, 0);
        w16(0x202c58u, 0xffff);
        w16(0x202c4eu, u5);
        w16(0x202c4cu, 1);
    } else {
        w16(0x202c4eu, 0);
        w16(0x202c4cu, 0xffff);
        w16(0x202c5au, u5);
        w16(0x202c58u, 1);
    }
    w8(0x202c45u, 0);
    w8(0x202c51u, 0x3e);
    u4 = ASK_AT(ANIMATE, 0x202c44u);
    ASK(QUEUE, 0, (u4 & 0xff) | 0x10900);
    u4 = ASK_AT(ANIMATE, 0x202c50u);
    ASK(QUEUE, 0, (u4 & 0xff) | 0x10900);
    ASK(QUEUE, 1, 0x202a88u);
    return 0;
}

static u32 p_200e50(s32 p1)
{
    u32 u4, u5;
    u5 = var(0x4001);
    if (!PRESSED(p1)) {
        w16(0x202c72u, 0);
        w16(0x202c70u, 0xffff);
        w16(0x202c66u, u5);
        w16(0x202c64u, 1);
    } else {
        w16(0x202c66u, 0);
        w16(0x202c64u, 0xffff);
        w16(0x202c72u, u5);
        w16(0x202c70u, 1);
    }
    w8(0x202c5du, 0);
    w8(0x202c69u, 0x3e);
    u4 = ASK_AT(ANIMATE, 0x202c5cu);
    ASK(QUEUE, 0, (u4 & 0xff) | 0x10900);
    u4 = ASK_AT(ANIMATE, 0x202c68u);
    ASK(QUEUE, 0, (u4 & 0xff) | 0x10900);
    ASK(QUEUE, 1, 0x202a88u);
    return 0;
}

static u32 p_200f48(s32 p1)
{
    u32 pu6, u4, u5;
    u5 = var(0x4001);
    pu6 = 0x202c7cu;
    if (!PRESSED(p1)) {
        w16(0x202c8au, 0);
        w16(0x202c88u, 0xffff);
        w16(0x202c96u, 0);
        w16(0x202c94u, 0xffff);
        w16(0x202c7eu, u5);
        pu6 = 0x202c7cu;
    } else {
        w16(0x202c7eu, 0);
        w16(0x202c7cu, 0xffff);
        w16(0x202c8au, u5);
        w16(0x202c88u, 1);
        pu6 = 0x202c94u;
        w16(0x202c96u, u5);
    }
    w16(pu6, 1);
    w8(0x202c75u, 0);
    w8(0x202c81u, 0);
    w8(0x202c8du, 0x3e);
    u4 = ASK_AT(ANIMATE, 0x202c74u);
    ASK(QUEUE, 0, (u4 & 0xffu) | 0x10900);
    u4 = ASK_AT(ANIMATE, 0x202c80u);
    ASK(QUEUE, 0, (u4 & 0xffu) | 0x10900u);
    u4 = ASK_AT(ANIMATE, 0x202c8cu);
    ASK(QUEUE, 0, (u4 & 0xffu) | 0x10900u);
    ASK(QUEUE, 1, 0x202a88u);
    return 0;
}

static u32 p_201076(s32 p1)
{
    u32 u3, u4;
    u4 = var(0x4001);
    if (!PRESSED(p1)) {
        w16(0x202caeu, 0);
        w16(0x202cacu, 0xffff);
        w16(0x202ca2u, u4);
        w16(0x202ca0u, 1);
    } else {
        w16(0x202ca2u, 0);
        w16(0x202ca0u, 0xffff);
        w16(0x202caeu, u4);
        w16(0x202cacu, 1);
    }
    w8(0x202c99u, 0);
    w8(0x202ca5u, 0x3e);
    u3 = ASK_AT(ANIMATE, 0x202c98u);
    ASK(QUEUE, 0, (u3 & 0xff) | 0x10900);
    u3 = ASK_AT(ANIMATE, 0x202ca4u);
    ASK(QUEUE, 0, (u3 & 0xff) | 0x10900);
    ASK(QUEUE, 1, 0x202a88u);
    return 0;
}

static u32 p_201180(s32 p1)
{
    u32 u4, u5;
    u5 = var(0x4001);
    if (!PRESSED(p1)) {
        w16(0x202cc6u, 0);
        w16(0x202cc4u, 0xffff);
        w16(0x202cbau, u5);
        w16(0x202cb8u, 1);
    } else {
        w16(0x202cbau, 0);
        w16(0x202cb8u, 0xffff);
        w16(0x202cc6u, u5);
        w16(0x202cc4u, 1);
    }
    w8(0x202cb1u, 0);
    w8(0x202cbdu, 0x3e);
    u4 = ASK_AT(ANIMATE, 0x202cb0u);
    ASK(QUEUE, 0, (u4 & 0xff) | 0x10900);
    u4 = ASK_AT(ANIMATE, 0x202cbcu);
    ASK(QUEUE, 0, (u4 & 0xff) | 0x10900);
    ASK(QUEUE, 1, 0x202a88u);
    return 0;
}

static u32 p_201288(s32 p1)
{
    s32 i2;
    i2 = ASK(IS_DOWN, 0, 0x1au, 0xeu);
    if ((i2 == 0) && (PRESSED(p1))) {
        i2 = 0x61au;
        ASK(QUEUE, 0, 0x61au, 0xe010000u);
        ASK(QUEUE, 0, 0x12c061au, 0xe000000u);
    }
    return 0;
}

static u32 p_2012fc(s32 p1)
{
    s32 i2;
    i2 = ASK(IS_DOWN, 0, 0x19u, 0xdu);
    if ((PRESSED(p1)) && (i2 != 0)) {
        i2 = 0x619u;
        ASK(QUEUE, 0, 0x619u, 0xd000000u);
        ASK(QUEUE, 0, 0x12c0619u, 0xd010000u);
    }
    return 0;
}

static u32 p_201370(s32 p1)
{
    u32 u3;
    u3 = ((u32)(!PRESSED(p1)) << 0x10) | 0xd000000;
    ASK(QUEUE, 0, 0x619u, u3);
    return 0;
}

static u32 p_2013a4(u32 p1) { return say(p1, 0xbu); }
static u32 p_2013f4(u32 p1) { return say(p1, 0xcu); }
static u32 p_20141a(u32 p1) { return say(p1, 0xfu); }
static u32 p_201440(u32 p1) { return say(p1, 0x10u); }
static u32 p_201466(u32 p1) { return say(p1, 0x12u); }
static u32 p_20148c(u32 p1) { return say(p1, 0x14u); }
static u32 p_2014b2(u32 p1) { return say(p1, 0xdu); }
static u32 p_2014d8(u32 p1) { return say(p1, 0xeu); }
static u32 p_2014fe(u32 p1) { return say(p1, 0x11u); }
static u32 p_201524(u32 p1) { return say(p1, 0x17u); }
static u32 p_20154a(u32 p1) { return say(p1, 0x15u); }

static u32 p_20157c(void)
{
    s32 i2, i3;
    u32 u4;
    i2 = var(0x100);
    if (i2 == 0) {
        i3 = var(0);
        i2 = 0x1400822u;
        if (i3 != 0xff) {
            ASK(CANCEL, i3, 0x1400822u, 0xd000000u);
        }
        i2 = 0x822u;
        ASK(QUEUE, 0, 0x822u, 0xd010000u);
        u4 = ASK(QUEUE, 0, 0x1400822u, 0xd000000u);
        set_var(0, u4);
    }
    return 0;
}

static u32 p_201604(u32 p1) { return say(p1, 0x13u); }

static u32 p_20162a(s32 p1)
{
    if ((r8u(p1 + 9) & 8) == 0) { return SHUT; }
    ASK(QUEUE, 0, 0x701u, 0x2109ffffu);
    return 0xff02;
}

static u32 p_20165a(void)
{
    s32 i1;
    i1 = var(0x202);
    if (i1 == 0) { return 0xff02; }
    p_2019bc();
    return 0;
}

static u32 p_20167c(void)
{
    s32 i1;
    i1 = var(0x200);
    if (i1 == 0) { return 0xff02; }
    p_201b90(0);
    return 0xff02;
}

static u32 p_2016d4(void)
{
    ASK(QUEUE, 0, 0xe03u, 0xc0000000u);
    return 0;
}

static u32 p_2016f2(void)
{
    ASK(QUEUE, 0, 0xe03u, 0x40000000u);
    return 0;
}

static u32 p_201714(void)
{
    s32 i2;
    i2 = var(0x103);
    if (i2 != 0) { return 0; }
    ASK(CREATURE, 0x2fu, 0x38u, 1, 1, 2, NX_NONE, NX_NONE, 0);
    set_var(0x103, 1);
    return 0;
}

static u32 p_201762(void)
{
    ASK(LEAVE, 2, 0x12u, 0x37u, 0, 0);
    return SHUT;
}

static u32 p_201788(void)
{
    ASK(LEAVE, 4, 5, 0x29u, 0x80u, 0);
    return SHUT;
}

static u32 p_2017b0(void)
{
    s32 i2, i3;
    i2 = var(0x200);
    i3 = SHUT;
    if ((i2 == 0) && (i2 = ASK0(HAND), i3 = SHUT, i2 == 0xba)) {
        ASK(SET_HAND, NX_NONE, 0);
        set_var(0x200, 1);
        ASK(FILM, 0xeu, 0);
        ASK(FILM, 0xfu, 0);
        ASK(FILM, 0x10u, 0);
        ASK(FILM, 0x11u, 0);
        i3 = 0x2802u;
    }
    return i3;
}

static u32 p_201868(void)
{
    u32 u2;
    u2 = var(0x102);
    ASK(LOOP_STOP, u2);
    ASK(QUEUE, 0, 0x51cu, 0xffff7300u);
    ASK(QUEUE, 0, 0xf00u);
    return 0;
}

static u32 p_2018c2(void)
{
    u32 u2;
    u2 = var(0x102);
    ASK(LOOP_STOP, u2);
    ASK(QUEUE, 0, 0x51cu, 0xffff7300u);
    ASK(QUEUE, 0, 0x815u, 0x12010000u);
    ASK(QUEUE, 0, 0xf00u);
    return 0;
}

static u32 p_201932(void)
{
    ASK(QUEUE, 1, 0x202ac8u);
    return 0;
}

static u32 p_20197c(void)
{
    u32 u2;
    u2 = var(0x102);
    ASK(LOOP_STOP, u2);
    ASK(QUEUE, 0, 0x51cu, 0xffff7300u);
    p_201b90(1);
    return 0;
}

static void p_2019bc(void)
{
    s32 i4, i5, i9;
    u32 pu11, pu12, u1, u13, u2, u6, u8;
    pu12 = 0x202984u + 4u;
    pu11 = 0x202984u + 8u;
    w32(pu12, 0x15);
    w32(pu11, 0xf);
    i4 = ASK(FIND, 3);
    u1 = r16u(i4 + 2) & 0x3ff;
    w32(pu12, 0x15);
    w32(pu11, 0x11);
    i4 = ASK(FIND, 3);
    u2 = r16u(i4 + 2) & 0x3ff;
    w32(pu12, 0x15);
    w32(pu11, 0x10);
    i4 = ((s32)(int16_t)u2 << 0x16) >> 0xb;
    i5 = ASK(FIND, 2);
    i9 = r32s(i5 + 8) - i4;
    if (i9 < 0) { i9 = i4 - r32s(i5 + 8); }
    if (0x1999 <= i9) {
        i5 = NX_NONE;
        u13 = 0x3du;
    } else {
        i5 = 1;
        u13 = 0x3cu;
        i4 = ((s32)(int16_t)u1 << 0x16) >> 0xb;
    }
    set_var(0x203, 0x1999 > i9);
    i9 = 0x202cc8u;
    w8(0x202cc8u + 1, u13);
    w32(0x202cc8u + 0xc, i4);
    w32(0x202cc8u + 8, i5 * 0x28fu);
    w16(0x202cc8u + 2, 0);
    u6 = 0x15100014u;
    if (i5 == 1) {
        i4 = 0x815u;
        ASK(QUEUE, 0, 0x815u, 0x12000000u);
        w32(ARGS + 0u, 0);
        w32(ARGS + 4u, 0xe05u);
        w32(ARGS + 8u, 0x95100014u);
    } else {
        i4 = 0xe05u;
        w32(ARGS + 0u, 0);
        w32(ARGS + 4u, 0xe05u);
        w32(ARGS + 8u, 0x15100014u);
    }
    ASK0(QUEUE);
    ASK(QUEUE, 0, 0xf01u);
    u8 = ASK_AT(ANIMATE, 0x202cc8u);
    ASK(QUEUE, 0, (u8 & 0xff) | 0x10900);
    u6 = ASK(LOOP, 0x320041u, NX_NONE, NX_NONE, 0x7fu);
    set_var(0x102, u6);
}

static u32 p_201b90(s32 p1)
{
    s32 i15, i4, i5, i8;
    u32 u1, u11, u6;
    i4 = ASK(FIND, 1, 0, 0);
    i15 = r32s(i4 + 0x10);
    i4 = ASK(FIND, 3, 0x26u, 0x18u);
    u1 = r16u(i4 + 2) & 0x3ff;
    i5 = ASK(FIND, 3, 0x24u, 0x18u);
    i4 = 0x202cd8u;
    i5 = ((s32)(int16_t)(r16u(i5 + 2) & 0x3ff) << 0x16) >> 0xb;
    if (p1 == 0) {
        i8 = i15 - i5;
        if (i8 < 0) { i8 = i5 - i15; }
        if (i8 < 0x1999) { return 0; }
        u11 = 0x3fu;
        i15 = NX_NONE;
    } else {
        u11 = 0x3cu;
        i15 = 1;
        i5 = ((s32)(int16_t)u1 << 0x16) >> 0xb;
    }
    i8 = 0x28fu;
    w8(0x202cd8u + 1, u11);
    w32(0x202cd8u + 0xc, i5);
    w32(0x202cd8u + 8, i15 * 0x28fu);
    w16(0x202cd8u + 2, 0);
    u6 = ASK_AT(ANIMATE, 0x202cd8u);
    if (p1 == 0) {
        ASK(QUEUE, 0, 0xe05u, 0xe5180000u);
        ASK(QUEUE, 0, 0xf01u);
        w32(ARGS + 0u, 0);
        w32(ARGS + 4u, (0xffu & u6) | 0x10900);
    } else {
        ASK(QUEUE, 0, 0xe05u, 0xe4180000u);
        w32(ARGS + 0u, 0);
        w32(ARGS + 4u, (0xffu & u6) | 0x500900);
    }
    ASK0(QUEUE);
    u6 = ASK(LOOP, 0x320041u, NX_NONE, NX_NONE, 0x7fu);
    return set_var(0x102, u6);
}

static u32 p_201d4e(void)
{
    ASK(QUEUE, 0, 0x617u, 0x2a020000u);
    ASK(QUEUE, 0, 0x524u, 0x172a6400u);
    return 0x3c;
}

static u32 p_201d98(void)
{
    s32 i2;
    i2 = var(0x202);
    if (i2 == 0) {
        ASK(FILM, 0xau, 0);
        ASK(FILM, 0xbu, 0);
        ASK(FILM, 0xcu, 0);
        ASK(FILM, 0xdu, 0);
        set_var(0x202, 1);
        i2 = 0x2802u;
    } else { i2 = 0; }
    return i2;
}

static u32 p_201e02(u32 p1) { return say(p1, 0x64u); }
static u32 p_201e5c(u32 p1) { return say(p1, 0x47u); }

static u32 p_201e82(u32 p1)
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

static u32 p_201ef4(void)
{
    s32 i2;
    i2 = ASK0(HAND);
    if (i2 == 0x35) {
        i2 = 0x525u;
        ASK(QUEUE, 0, 0x525u, 0xffff7f00u);
        ASK(MESSAGE, 0x16u);
        set_var(0x302, 1);
    }
    return SHUT;
}

static void p_201f5c(void)
{
    s32 i3;
    u32 u1;
    i3 = var(0x202);
    if (i3 == 0) {
        ASK(FILM, 0xau, 1);
        ASK(FILM, 0xbu, 1);
        ASK(FILM, 0xcu, 1);
        ASK(FILM, 0xdu, 1);
    }
    i3 = var(0x200);
    if (i3 == 0) {
        ASK(FILM, 0xeu, 1);
        ASK(FILM, 0xfu, 1);
        ASK(FILM, 0x10u, 1);
        ASK(FILM, 0x11u, 1);
    }
    i3 = var(0x203);
    if (i3 != 0) {
        i3 = ASK(FIND, 3, 0x15u, 0xfu);
        u1 = r16u(i3 + 2) & 0x3ff;
        i3 = ASK(FIND, 2, 0x15u, 0x10u);
        w32(i3 + 8, ((s32)(int16_t)u1 << 0x16) >> 0xb);
    }
}

/* Nine groups: while a cell answers, one set of walls shows a new picture and the other none. */
static void p_202088(void)
{
    u32 now = var(0x4001) & 0x3ffu, group, set, n, it;
    for (group = 0x202ce8u; group < 0x202ce8u + 180u; group += 20u) {
        u32 answer = ASK(IS_DOWN, 1, 0x15u, 0xeu, r16s(group));
        for (set = 0; set < 2; set++) {
            u32 count = r8u(group + 2u + set), at = group + 4u + set * 8u;
            for (n = 0; n < count; n++, at += 4u) {
                it = ASK(FIND, 3, r16s(at), r16s(at + 2u));
                w16(it + 2u, (r16u(it + 2u) & 0xfc00u) | (set == (answer != 0) ? now : 0));
            }
        }
    }
}

static u32 p_202246(void)
{
    s32 i2;
    i2 = var(2);
    if (i2 != 0) { return 0xff02; }
    ASK(QUEUE, 0, 0x1200u, 0x4050000u);
    set_var(2, 1);
    return 0xff02;
}

static u32 p_202280(void)
{
    s32 i2;
    i2 = var(0x303);
    if (i2 != 0) { return 0xff02; }
    ASK(QUEUE, 0, 0x1200u, 0x4050000u);
    set_var(0x303, 1);
    return 0xff02;
}

static u32 p_200582(u32 p1)
{
    ASK(QUEUE, 0, 0x80fu, r8u(p1 + 4u) == 0xffu ? 0x1c000000u : 0x1c010000u);
    return 0;
}

static u32 p_201710(void) { return 0; }

static const Routine k_routines[] = {
    {0x00200582, (Any)p_200582, 1}, {0x00201710, (Any)p_201710, 0},
    {0x00200054, (Any)p_200054, 1}, {0x00200418, (Any)p_200418, 0}, {0x00200456, (Any)p_200456, 1}, {0x0020048c, (Any)p_20048c, 0},
    {0x002004c8, (Any)p_2004c8, 1}, {0x002004fc, (Any)p_2004fc, 1}, {0x002005c6, (Any)p_2005c6, 1}, {0x00200664, (Any)p_200664, 1},
    {0x002006d8, (Any)p_2006d8, 1}, {0x00200770, (Any)p_200770, 1}, {0x002007e4, (Any)p_2007e4, 1}, {0x0020087c, (Any)p_20087c, 1},
    {0x002008f0, (Any)p_2008f0, 1}, {0x00200964, (Any)p_200964, 0}, {0x002009fa, (Any)p_2009fa, 1}, {0x00200af0, (Any)p_200af0, 1},
    {0x00200ba0, (Any)p_200ba0, 1}, {0x00200c98, (Any)p_200c98, 1}, {0x00200da0, (Any)p_200da0, 1}, {0x00200e50, (Any)p_200e50, 1},
    {0x00200f48, (Any)p_200f48, 1}, {0x00201076, (Any)p_201076, 1}, {0x00201180, (Any)p_201180, 1}, {0x00201288, (Any)p_201288, 1},
    {0x002012fc, (Any)p_2012fc, 1}, {0x00201370, (Any)p_201370, 1}, {0x002013a4, (Any)p_2013a4, 1}, {0x002013f4, (Any)p_2013f4, 1},
    {0x0020141a, (Any)p_20141a, 1}, {0x00201440, (Any)p_201440, 1}, {0x00201466, (Any)p_201466, 1}, {0x0020148c, (Any)p_20148c, 1},
    {0x002014b2, (Any)p_2014b2, 1}, {0x002014d8, (Any)p_2014d8, 1}, {0x002014fe, (Any)p_2014fe, 1}, {0x00201524, (Any)p_201524, 1},
    {0x0020154a, (Any)p_20154a, 1}, {0x0020157c, (Any)p_20157c, 0}, {0x00201604, (Any)p_201604, 1}, {0x0020162a, (Any)p_20162a, 1},
    {0x0020165a, (Any)p_20165a, 0}, {0x0020167c, (Any)p_20167c, 0}, {0x002016d4, (Any)p_2016d4, 0}, {0x002016f2, (Any)p_2016f2, 0},
    {0x00201714, (Any)p_201714, 0}, {0x00201762, (Any)p_201762, 0}, {0x00201788, (Any)p_201788, 0}, {0x002017b0, (Any)p_2017b0, 0},
    {0x00201868, (Any)p_201868, 0}, {0x002018c2, (Any)p_2018c2, 0}, {0x00201932, (Any)p_201932, 0}, {0x0020197c, (Any)p_20197c, 0},
    {0x002019bc, (Any)p_2019bc, 0}, {0x00201b90, (Any)p_201b90, 1}, {0x00201d4e, (Any)p_201d4e, 0}, {0x00201d98, (Any)p_201d98, 0},
    {0x00201e02, (Any)p_201e02, 1}, {0x00201e5c, (Any)p_201e5c, 1}, {0x00201e82, (Any)p_201e82, 1}, {0x00201ef4, (Any)p_201ef4, 0},
    {0x00201f5c, (Any)p_201f5c, 0}, {0x00202088, (Any)p_202088, 0}, {0x00202246, (Any)p_202246, 0}, {0x00202280, (Any)p_202280, 0},
};
const NxProgram nx_program_03 = {0x00202980, 0x00202ae0, 64, k_routines, sizeof k_routines / sizeof k_routines[0]};
