#include "nexus_v1_play_program.h"

enum { ARGS = 0x0020177c, STORE = 0x00201770, COUNT = 0x00201774, CODE = 0x0020187c, FAULT = 0x00201778 };
#include "nexus_v1_play_program.inc"

static void p_2006aa(void);
static u32 p_200748(void);
static void p_200854(void);
static void p_200918(void);
static void p_2009d0(void);
static void p_200db0(s32 p1, s32 p2, u32 p3);
static void p_200f2c(void);



static u32 p_200054(u32 p1)
{
    s32 i3;
    u32 b1, pu10, pu9, u8;
    pu9 = 0x20163cu;
    i3 = r32s(p1);
    if (i3 == 0) {
        vars_init(0x20, 0x20163cu);
        p_200918();
        p_200f2c();
        ASK(NODE, 0);
        ASK(NODE, 3);
        ASK(NODE, 0x17u);
        pu9 = 0x201780u;
        pu10 = 0x201784u;
        ASK(CREATURE, 0x22u, 0x24u, 3, 1, 1, NX_NONE, NX_NONE, 0xdu);
        ASK(CREATURE, 0x24u, 0xau, 3, 1, 1, 0xafu, 0, 0);
        ASK(CREATURE, 0x11u, 0x13u, 0, 1, 6, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x35u, 0x12u, 0x17u, 2, 1, NX_NONE, NX_NONE, 0);
    } else if (i3 == 1) {
        vars_init(0x20, 0x20163cu);
        pu10 = r32s(p1 + 4u);
        i3 = 3;
        while (b1 = i3 != 0, i3 = i3 + -1, b1) {
            u8 = r32(pu10);
            pu10 = pu10 + 4;
            w32(pu9, u8);
            pu9 = pu9 + 4;
        }
        ASK(NODE, 0);
        ASK(NODE, 3);
        ASK(NODE, 0x17u);
        p_2006aa();
        p_200854();
        p_200f2c();
        i3 = var(0x302);
        if (i3 == 1) { p_2009d0(); }
    } else if (i3 == 2) {
        w32(p1 + 4u, (s32)0x20163cu);
        w32(p1 + 8u, 3);
    }
    return 0;
}

static u32 p_200218(void)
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

static u32 p_200292(s32 p1)
{
    s32 i1;
    i1 = var(0x100);
    if (i1 != 0) { return SHUT; }
    w8(p1 + 6, r8s(p1 + 6) + (int8_t)0xc0);
    set_var(1, (s32)r8s(p1 + 6));
    p_200748();
    return 0;
}

static u32 p_2002d2(s32 p1)
{
    s32 i1;
    i1 = var(0x100);
    if (i1 != 0) { return SHUT; }
    w8(p1 + 6, r8s(p1 + 6) + (int8_t)0xc0);
    set_var(0x101, (s32)r8s(p1 + 6));
    p_200748();
    return 0;
}

static u32 p_200312(s32 p1)
{
    s32 i1;
    i1 = var(0x100);
    if (i1 != 0) { return SHUT; }
    w8(p1 + 6, r8s(p1 + 6) + (int8_t)0xc0);
    set_var(0x201, (s32)r8s(p1 + 6));
    p_200748();
    return 0;
}

static u32 p_20037a(s32 p1)
{
    s32 i1;
    i1 = var(0x100);
    if (i1 != 0) { return SHUT; }
    w8(p1 + 6, r8s(p1 + 6) + (int8_t)0xc0);
    set_var(0x301, (s32)r8s(p1 + 6));
    p_200748();
    return 0;
}

static u32 p_2003ba(void)
{
    s32 i3;
    u32 pi6, pu1, pu5, u2, u4;
    i3 = var(0x302);
    u4 = 0xff02u;
    if (((i3 == 0) && (i3 = var(0), u4 = 0xff02, i3 != 0)) && (i3 = var(0x100), u2 = 0x92affff, pu1 = 0x20177cu, u4 = 0xff02, i3 == 0)) {
        i3 = 0x701u;
        pi6 = pu1 + 4;
        pu5 = pu1 + 8;
        w32(pi6, 0x701u);
        w32(pu5, u2);
        w32(ARGS + 0u, 0);
        ASK_AT(QUEUE, pu1);
        w32(pu1, 0);
        w32(pi6, 0x808);
        w32(pu5, 0x28000000);
        ASK_AT(QUEUE, pu1);
        w32(pu1, 0);
        w32(pi6, 0x80d);
        w32(pu5, 0x28000000);
        ASK_AT(QUEUE, pu1);
        set_var(0x302, 1);
        w32(pu1, 0);
        w32(pi6, 0x1200);
        w32(pu5, 0x5050000);
        ASK_AT(QUEUE, pu1);
        p_2009d0();
        u4 = 0;
    }
    return u4;
}

static u32 p_20048c(void)
{
    ASK(QUEUE, 0, 0x80bu, 0x5010000u);
    ASK(QUEUE, 0, 0x807u, 0x7010000u);
    return 0;
}

static u32 p_2004d8(u32 p1) { return say(p1, 0x60u); }

static u32 p_2004fe(s32 p1)
{
    if (r8u(p1 + 4) == 0xb0) { set_var(0, 0); } else { set_var(0,  1); }
    return 0;
}

static u32 p_200524(void)
{
    ASK(LEAVE, 5, 0x3eu, 0x2du, 0x80u, 0);
    return SHUT;
}

static u32 p_20054c(void)
{
    ASK(LEAVE, 5, 0x1cu, 0x32u, 0x80u, 0);
    return SHUT;
}

static u32 p_200574(void)
{
    ASK(LEAVE, 7, 8, 0x2du, 0x80u, 0);
    return SHUT;
}

static u32 p_20059c(void)
{
    set_var(0x300, 1);
    set_var(0x200, 0);
    ASK(QUEUE, 0, 0xf100eu, 0);
    return 0;
}

static u32 p_2005f0(void)
{
    s32 i2, i4;
    u32 ps7, u3;
    i2 = var(0x200);
    ps7 = (i2 * 4 + 0x2018d4u);
    if (r16s(ps7) == -1) { u3 = 0; } else {
        i4 = ASK(FIND, 3, (s32)r16s(ps7), (s32)r16s(ps7 + 2u));
        w8(i4 + 4, r8u(i4 + 4) & 0x7f);
        w8(i4 + 4, r8u(i4 + 4) & 0xbf);
        w8(i4 + 4, r8u(i4 + 4) & 0xcf);
        w32(i4 + 4, r32(i4 + 4) & 0xff000fff);
        set_var(0x200u, i2 + 1);
        ASK(REDRAW, 0, 0);
        ASK(QUEUE, 0, 0x524u, ((s32)r16s(ps7) << 0x18) | ((s32)r16s(ps7 + 2u) << 0x10) | 0x7f00);
        u3 = 0xfu;
    }
    return u3;
}

static void p_2006aa(void)
{
    s32 i2;
    u32 pi3, pi4, ps5;
    i2 = var(0x300);
    if (i2 != 0) {
        pi3 = 0x20177cu + 4u;
        pi4 = 0x20177cu + 8u;
        for (ps5 = 0x2018d4u; r16s(ps5) != -1; ps5 = ps5 + 4) {
            w32(pi3, (s32)r16s(ps5));
            w32(pi4, (s32)r16s(ps5 + 2u));
            i2 = ASK(FIND, 3);
            w8(i2 + 4, r8u(i2 + 4) & 0x7f);
            w8(i2 + 4, r8u(i2 + 4) & 0xbf);
            w8(i2 + 4, r8u(i2 + 4) & 0xcf);
            w32(i2 + 4, r32(i2 + 4) & 0xff000fff);
        }
    }
}

static u32 p_200748(void)
{
    s32 i12, i3;
    u32 pb13, pu10, pu6, pu7, pu8;
    i12 = 0;
    pu7 = 0x20177cu + 4u;
    pu6 = 0x20177cu + 8u;
    pu10 = 0x20177cu + 12u;
    pu8 = 0x20177cu + 16u;
    pb13 = 0x201994u;
    do {
        w32(pu7, 0xb);
        w32(pu6, 0x25);
        w32(pu10, (u32)r8u(pb13));
        w32(pu8, 0x22);
        i3 = ASK(FIND, 5);
        if ((s32)r8s(i3 + 6) != (s32)(int8_t)r8u(pb13 + 1u)) { return (s32)(int8_t)r8u(pb13 + 1u); }
        i12 = i12 + 1;
        pb13 = pb13 + 4;
    } while (i12 < 4);
    pu6 = 0x201784u;
    ASK(QUEUE, 0, 0x525u, 0xffff7f00u);
    ASK(QUEUE, 0, 0xf0808u, 0x28010000u);
    i12 = 0xf080du;
    ASK(QUEUE, 0, 0xf080du, 0x28010000u);
    set_var(0x100, 1);
    return set_var(0x302, 2);
}

static void p_200854(void)
{
    s32 i2, i9;
    u32 pb10, pu4, pu5, pu6, pu7, pu8, u3;
    i9 = 0;
    pu7 = 0x20177cu + 4u;
    pu5 = 0x20177cu + 8u;
    pu4 = 0x20177cu + 12u;
    pu8 = 0x20177cu + 16u;
    pb10 = 0x201994u;
    do {
        w32(pu7, 0xb);
        w32(pu5, 0x25);
        w32(pu4, (u32)r8u(pb10));
        w32(pu8, 0x22);
        i2 = ASK(FIND, 5);
        pu6 = (i2 + 6);
        u3 = var((s32)r16s(pb10 + 2));
        w8(pu6, u3);
        w32(pu7, 0xb);
        w32(pu5, 0x25);
        w32(pu4, (u32)r8u(pb10 + 4u));
        w32(pu8, 0x22);
        i2 = ASK(FIND, 5);
        u3 = var((s32)r16s(pb10 + 6));
        i9 = i9 + 2;
        w8(i2 + 6, u3);
        pb10 = pb10 + 8;
    } while (i9 < 4);
}

static void p_200918(void)
{
    s32 i2, i7;
    u32 pb8, pu3, pu4, pu5, pu6;
    i7 = 0;
    pu5 = 0x20177cu + 4u;
    pu4 = 0x20177cu + 8u;
    pu3 = 0x20177cu + 12u;
    pu6 = 0x20177cu + 16u;
    pb8 = 0x201994u;
    do {
        w32(pu5, 0xb);
        w32(pu4, 0x25);
        w32(pu3, (u32)r8u(pb8));
        w32(pu6, 0x22);
        i2 = ASK(FIND, 5);
        set_var((s32)r16s(pb8 + 2), (s32)r8s(i2 + 6));
        w32(pu5, 0xb);
        w32(pu4, 0x25);
        w32(pu3, (u32)r8u(pb8 + 4u));
        w32(pu6, 0x22);
        i2 = ASK(FIND, 5);
        set_var((s32)r16s(pb8 + 6), (s32)r8s(i2 + 6));
        i7 = i7 + 2;
        pb8 = pb8 + 8;
    } while (i7 < 4);
}

static void p_2009d0(void)
{
    s32 i6, s7;
    u32 pu5, pu8, u3;
    pu8 = 0x2019a4u;
    for (i6 = 0; i6 < 1; i6 = i6 + 4) {
        pu5 = r32(pu8 + 8);
        w8(pu5, 4);
        w8(pu5 + 1u, 0x13);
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
        w8(pu5 + 1u, 0x13);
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
        w8(pu5 + 1u, 0x13);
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
        w8(pu5 + 1u, 0x13);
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
    for (; i6 < 5; i6 = i6 + 1) {
        pu5 = r32(pu8 + 8);
        w8(pu5, 4);
        w8(pu5 + 1u, 0x13);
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

static u32 p_200bf6(s32 p1)
{
    s32 i4, i5, i6, s1;
    u32 ps7;
    i6 = r32s(p1 + 0xc);
    if (7 < r32s(p1 + 8)) { w32(p1 + 8, 7); }
    s1 = r16s(p1 + 0x20);
    ps7 = (r16s(p1 + 0x22) * 0x10 + 0x2019a4u);
    if (s1 == -1) {
        i4 = (s32)r16s(p1 + 0x10);
        i5 = i4 + r32s(p1 + 8);
        w16(p1 + 0x10, r16s(p1 + 0x10) + (int16_t)r32s(p1 + 8));
        i4 = r32s(i6 + 8) - (i5 * i5 - i4 * i4) * r32s(p1 + 0x18);
        w32(i6 + 8, i4);
        if ((i4 <= r32s(p1 + 0x14)) && (r16s(p1 + 0x12) == 0)) {
            p_200db0((s32)r16s(ps7), (s32)r16s(ps7 + 2u), (s32)r16s(ps7 + 6u));
            i4 = ASK(FIND, 3, (s32)r16s(ps7), (s32)r16s(ps7 + 2u));
            w8(i4 + 4, r8u(i4 + 4) & 0xf7);
            w16(p1 + 0x12, 1);
        }
        if (r32s(i6 + 8) <= r32s(p1 + 0x1c)) {
            i4 = 0x529u;
            w32(i6 + 8, r32(p1 + 0x1c));
            w32(p1 + 0x1c, 0x30000u);
            w16(p1 + 0x10, 0x32);
            w32(p1 + 0x14, 0x10000u);
            w16(p1 + 0x12, 0);
            w16(p1 + 0x20, 0);
            w32(p1 + 0x18, r32(ps7 + 0xcu));
            ASK(QUEUE, 0, 0x529u, ((s32)r16s(ps7) << 0x18) | ((s32)r16s(ps7 + 2u) << 0x10) | 0x6e00);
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
            i4 = var(0x100);
            if (i4 != 0) { return 1; }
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

static void p_200db0(s32 p1, s32 p2, u32 p3)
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
            goto L200ea2;
        }
        if (-r32s(ps2 + 8) <= r32s(ps2 + 0xcu)) {
            u4 = 1;
            u5 = 8;
            goto L200ea2;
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
            goto L200ea2;
        }
        if (r32s(ps2 + 8) <= r32s(ps2 + 0xcu)) {
            u4 = 1;
            u5 = 2;
            goto L200ea2;
        }
    }
    u5 = 1;
L200ea2:;
    if (((p3 & u4) == 0) && (u4 = u5, (p3 & u5) == 0)) {
        for (u4 = 1; ((u32)p3 & u4 & 0xffff) == 0; u4 = u4 << 1) {
        }
    }
    u4 = u4 & 0xffff;
    s30 = p1;
    if (u4 == 1) { p2 = p2 + 1; } else if (u4 == 2) { s30 = p1 + 1; } else if (u4 == 4) { p2 = p2 + -1; } else { s30 = p1 + -1; }
    i3 = ASK(QUEUE, 0, 0xe04u, ((s32)s30 << 0x18) | ((s32)p2 << 0x10));
}

static void p_200f2c(void)
{
    s32 i2, i5;
    u32 pi3, pi4, ps6;
    i5 = 0;
    pi3 = 0x20177cu + 4u;
    pi4 = 0x20177cu + 8u;
    ps6 = 0x2019a4u;
    do {
        w32(pi3, (s32)r16s(ps6));
        w32(pi4, (s32)r16s(ps6 + 2u));
        i2 = ASK(FIND, 3);
        i5 = i5 + 1;
        w8(i2 + 4, r8u(i2 + 4) | 8);
        ps6 = ps6 + 0x10u;
    } while (i5 < 5);
}

static u32 p_200f84(u32 p1) { return say(p1, 0x61u); }
static u32 p_200faa(u32 p1) { return say(p1, 0x62u); }

static u32 p_200fd0(void)
{
    s32 i2;
    i2 = var(0x202);
    if (i2 != 0) { return 0xff02; }
    set_var(0x202, 1);
    ASK(QUEUE, 0, 0x1200u, 0x4050000u);
    return 0xff02;
}

static u32 p_20102a(void)
{
    s32 i2;
    i2 = var(0x102);
    if (i2 != 0) { return 0xff02; }
    set_var(0x102, 1);
    ASK(QUEUE, 0, 0x1200u, 0x3060000u);
    return 0xff02;
}

static const Routine k_routines[] = {
    {0x00200054, (Any)p_200054, 1}, {0x00200218, (Any)p_200218, 0}, {0x00200292, (Any)p_200292, 1},
    {0x002002d2, (Any)p_2002d2, 1}, {0x00200312, (Any)p_200312, 1}, {0x0020037a, (Any)p_20037a, 1}, {0x002003ba, (Any)p_2003ba, 0},
    {0x0020048c, (Any)p_20048c, 0}, {0x002004d8, (Any)p_2004d8, 1}, {0x002004fe, (Any)p_2004fe, 1}, {0x00200524, (Any)p_200524, 0},
    {0x0020054c, (Any)p_20054c, 0}, {0x00200574, (Any)p_200574, 0}, {0x0020059c, (Any)p_20059c, 0}, {0x002005f0, (Any)p_2005f0, 0},
    {0x002006aa, (Any)p_2006aa, 0}, {0x00200748, (Any)p_200748, 0}, {0x00200854, (Any)p_200854, 0}, {0x00200918, (Any)p_200918, 0},
    {0x002009d0, (Any)p_2009d0, 0}, {0x00200bf6, (Any)p_200bf6, 1}, {0x00200db0, (Any)p_200db0, 3}, {0x00200f2c, (Any)p_200f2c, 0},
    {0x00200f84, (Any)p_200f84, 1}, {0x00200faa, (Any)p_200faa, 1}, {0x00200fd0, (Any)p_200fd0, 0}, {0x0020102a, (Any)p_20102a, 0},
};
const NxProgram nx_program_06 = {0x00201778, 0x00201880, 21, k_routines, sizeof k_routines / sizeof k_routines[0]};
