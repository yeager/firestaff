#include "nexus_v1_play_program.h"

enum { ARGS = 0x00201cb4, STORE = 0x00201ca8, COUNT = 0x00201cac, CODE = 0x00201db4, FAULT = 0x00201cb0 };
#include "nexus_v1_play_program.inc"

static u32 p_200cb0(void);
static void p_200ddc(void);
static void p_200e66(void);
static void p_200fbc(void);
static void p_20113c(void);
static u32 p_20143c(u32 p1);
static void p_2014b0(void);

static u32 p_200054(u32 p1)
{
    s32 i5;
    u32 b1, pu10, pu11, pu2, u9;
    pu10 = 0x201c28u;
    i5 = r32s(p1);
    if (i5 == 0) {
        vars_init(0x20, 0x201c28u);
        u9 = 0x1e1200u;
        pu11 = 0x201cb8u;
        pu10 = 0x201cb4u;
        pu2 = 0x201cbcu;
        w32(0x201cbcu, 0x2050000);
        ASK(QUEUE, 0, 0x1e1200u);
        ASK(NODE, 1);
        ASK(NODE, 5);
        ASK(NODE, 0xdu);
        w32(0x201cc4u, 3);
        w32(ARGS + 0u, 2);
        w32(ARGS + 4u, 0x1au);
        w32(ARGS + 8u, 1);
        w32(ARGS + 12u, 1);
        w32(ARGS + 20u, NX_NONE);
        w32(ARGS + 24u, NX_NONE);
        w32(ARGS + 28u, 0);
        ASK0(CREATURE);
        ASK(CREATURE, 0x2du, 0x34u, 1, 1, 1, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x29u, 0x34u, 1, 1, 1, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x3bu, 0x27u, 1, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x2bu, 0x11u, 5, 2, 1, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x1fu, 0x2bu, 5, 2, 1, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x2au, 0x30u, 0xdu, 4, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x32u, 0x15u, 0xdu, 4, 1, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x32u, 0x22u, 0xdu, 4, 1, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x21u, 0x18u, 0xdu, 4, 1, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x10u, 0x2bu, 0xdu, 4, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x18u, 0x37u, 1, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x36u, 4, 1, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 9, 0x1fu, 1, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x10u, 0xbu, 0xdu, 4, 2, NX_NONE, NX_NONE, 0);
    } else if (i5 == 1) {
        vars_init(0x20, 0x201c28u);
        pu11 = r32s(p1 + 4u);
        i5 = 4;
        while (pu2 = 0x201cb4u, b1 = i5 != 0, i5 = i5 + -1, b1) {
            u9 = r32(pu11);
            pu11 = pu11 + 4;
            w32(pu10, u9);
            pu10 = pu10 + 4;
        }
        w32(ARGS + 0u, 1);
        ASK_AT(NODE, pu2);
        w32(pu2, 5);
        ASK_AT(NODE, pu2);
        w32(pu2, 0xd);
        ASK_AT(NODE, pu2);
        set_var(0x301, 0);
        p_20113c();
    } else if (i5 == 2) {
        w32(p1 + 4u, (s32)0x201c28u);
        w32(p1 + 8u, 4);
    }
    return 0;
}

static u32 p_2003b6(void)
{
    p_200cb0();
    return 0;
}

static u32 p_2003c2(void)
{
    p_200cb0();
    return 0;
}

static u32 p_2003ce(void)
{
    p_200cb0();
    return 0;
}

static u32 p_2003da(void)
{
    p_200cb0();
    return 0;
}

static u32 p_2003e6(void)
{
    p_200ddc();
    return 0;
}

static u32 p_2003f2(void)
{
    p_200ddc();
    return 0;
}

static u32 p_2003fe(void)
{
    s32 i2;
    i2 = var(0x200);
    if (i2 != 0) { return 0xff02; }
    ASK(QUEUE, 0, 0x607u, 0x15010000u);
    set_var(0x200, 1);
    return 0;
}

static u32 p_20043a(void)
{
    ASK(QUEUE, 0, 0x608u, 0x15010000u);
    return 0;
}

static u32 p_200458(void)
{
    s32 i2;
    i2 = var(0x100);
    if (i2 == 0) {
        i2 = 0x807u;
        ASK(QUEUE, 0, 0x807u, 0x14010000u);
        ASK(QUEUE, 0, 0x607u, 0x15000000u);
        set_var(0x100, 1);
    }
    return 0;
}

static u32 p_2004e0(void)
{
    p_200e66();
    return 0;
}

static u32 p_2004ec(void)
{
    p_200e66();
    return 0;
}

static u32 p_2004f8(void)
{
    p_200e66();
    return 0;
}

static u32 p_200504(void)
{
    s32 i2;
    i2 = var(0);
    if (i2 != 0) { return 0xff02; }
    ASK(QUEUE, 0, 0x78102du, 0);
    set_var(0, 1);
    return 0;
}

static u32 p_20053e(void)
{
    ASK(QUEUE, 0, 0x831u, 0x36000000u);
    set_var(0, 0);
    return 0;
}

static u32 p_200568(void)
{
    ASK(QUEUE, 0, 0x831u, 0x36020000u);
    ASK(QUEUE, 0, 0x82du, 0x35010000u);
    return 0;
}

static u32 p_2005ec(void)
{
    ASK(QUEUE, 0, 0x831u, 0x36020000u);
    ASK(QUEUE, 0, 0x829u, 0x35010000u);
    return 0;
}

static u32 p_200638(u32 p1) { return say(p1, 0x26u); }
static u32 p_20065e(u32 p1) { return say(p1, 0x27u); }
static u32 p_200684(u32 p1) { return say(p1, 0x28u); }

static u32 p_2006aa(s32 p1)
{
    s32 i2;
    i2 = var(2);
    if (i2 == 2) { return 0; }
    if (r8s(p1 + 4) == 0x16) { set_var(2, 0); } else {
        set_var(2, 1);
        set_var(0x303, 0x1e);
        ASK(QUEUE, 0, 0xa1031u, 0);
    }
    return 0;
}

static u32 p_20072c(void)
{
    s32 i3;
    u32 u4, u7;
    i3 = var(2);
    if (i3 == 0) { u4 = 0; } else {
        i3 = var(0x303);
        u4 = 0x10511u;
        u7 = i3 - 1;
        if ((u7 & 1) != 0) {
            ASK(QUEUE, 0, 0x10511u, 0xffff6400u);
        }
        set_var(0x303,  u7);
        u4 = 0xb010000u;
        if (u7 == 0) {
            i3 = 0x62fu;
            ASK(QUEUE, 0, 0x62fu, 0xb010000u);
            ASK(QUEUE, 0, 0x630u, 0xb010000u);
            ASK(QUEUE, 0, 0x141032u, 0);
            set_var(2, 2);
            u4 = 0;
        } else { u4 = 10; }
    }
    return u4;
}

static u32 p_2007d2(void)
{
    ASK(QUEUE, 0, 0x62fu, 0xb000000u);
    ASK(QUEUE, 0, 0x630u, 0xb000000u);
    return 0;
}

static u32 p_20081e(u32 p1) { return say(p1, 0x29u); }
static u32 p_200844(u32 p1) { return say(p1, 0x2au); }
static u32 p_200898(u32 p1) { return say(p1, 0x2bu); }
static u32 p_2008be(u32 p1) { return say(p1, 0x2cu); }
static u32 p_2008e4(u32 p1) { return say(p1, 0x2eu); }
static u32 p_20090a(u32 p1) { return say(p1, 0x2du); }
static u32 p_200930(u32 p1) { return say(p1, 0x2fu); }
static u32 p_200956(u32 p1) { return say(p1, 0x30u); }
static u32 p_20097c(u32 p1) { return say(p1, 0x31u); }
static u32 p_2009a2(u32 p1) { return say(p1, 0x32u); }

static u32 p_2009d4(void)
{
    w16(0x201db8u, 0x24);
    w16(0x201dbau, 0x1b);
    ASK(MISSILE, 0x180u, (s32)0x201db8u, 0x8000u, 0xb007f5au);
    return 0;
}

static u32 p_200a00(void)
{
    w16(0x201db8u, 0x23);
    w16(0x201dbau, 0x1b);
    ASK(MISSILE, 0x180u, (s32)0x201db8u, 0x8000u, 0xb007f5au);
    return 0;
}

static u32 p_200a2c(void)
{
    s32 i1;
    i1 = var(0x301);
    if (i1 != 0) { return 0; }
    p_200fbc();
    return 0;
}

static u32 p_200a4c(s32 p1)
{
    s32 i2;
    u32 u3;
    i2 = var(0x203);
    u3 = SHUT;
    if (i2 == 0) {
        if (!PRESSED(p1)) {
            i2 = ASK0(HAND);
            u3 = SHUT;
            if (i2 == 0xb9) {
                ASK(SET_HAND, NX_NONE, 0);
                ASK(QUEUE, 0, 0x802u, 0x1d010000u);
                set_var(0x203, 1);
                u3 = 0;
            }
        } else { u3 = 0; }
    }
    return u3;
}

static u32 p_200b00(u32 p1)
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

static u32 p_200b72(void)
{
    p_2014b0();
    return 0;
}

static u32 p_200b7e(void)
{
    p_2014b0();
    return 0;
}

static u32 p_200b8a(u32 p1) { return say(p1, 0x25u); }

static u32 p_200bb0(void)
{
    ASK(LEAVE, 6, 0x33u, 8, 0, 0);
    return SHUT;
}

static u32 p_200bd6(void)
{
    ASK(LEAVE, 8, 0x15u, 0x28u, 0xc0u, 0);
    return SHUT;
}

static u32 p_200c14(void)
{
    ASK(QUEUE, 0, 0x603u, 0x37000000u);
    ASK(QUEUE, 0, 0x604u, 0x37000000u);
    ASK(QUEUE, 0, 0x701u, 0x3390000u);
    ASK(QUEUE, 0, 0x701u, 0x3390001u);
    ASK(QUEUE, 0, 0x701u, 0x439ffffu);
    return 0xff02;
}

static u32 p_200cb0(void)
{
    s32 i4;
    u32 u3;
    u3 = var(0x300);
    if (u3 != 0) { return u3; }
    i4 = ASK(FIND, 5, 5, 0x2cu, NX_NONE, 0x20u);
    if ((u32)r8u(i4 + 4) != 0xbe) { return (u32)r8u(i4 + 4); }
    i4 = ASK(FIND, 5, 5, 0x29u, NX_NONE, 0x20u);
    if ((u32)r8u(i4 + 4) != 0xbd) { return (u32)r8u(i4 + 4); }
    i4 = ASK(FIND, 5, 0xbu, 0x29u, NX_NONE, 0x20u);
    if (r8u(i4 + 4) == 0x3d) {
        i4 = ASK(FIND, 5, 0xbu, 0x2cu, NX_NONE, 0x20u);
        if ((u32)r8u(i4 + 4) != 0xba) { return (u32)r8u(i4 + 4); }
        i4 = 0x808u;
        ASK(QUEUE, 0, 0x808u, 0x27010000u);
        ASK(QUEUE, 0, 0x10525u, 0xffff7f00u);
        ASK(LAY, 0x201ea4u, 0xb0u, 0);
        return set_var(0x300, 1);
    }
    return (u32)r8u(i4 + 4);
}

static void p_200ddc(void)
{
    s32 i3, i4;
    u32 u5;
    i3 = ASK(IS_DOWN, 1, 2, 0x24u, NX_NONE);
    i4 = ASK(IS_DOWN, 1, 2, 0x26u, NX_NONE);
    u5 = 0x28000000u;
    if ((i3 == 0) || (i4 == 0)) {
        w32(ARGS + 0u, 0);
        w32(ARGS + 4u, 0x802u);
    } else {
        u5 = 0x28010000u;
        w32(ARGS + 0u, 0);
        w32(ARGS + 4u, 0x802u);
    }
    w32(ARGS + 8u, u5);
    ASK0(QUEUE);
}

static void p_200e66(void)
{
    s32 i3, i4, i5;
    u32 pu7, u6;
    pu7 = 0x201cb4u + 4u;
    w32(pu7, 3);
    w32(ARGS + 0u, 1);
    w32(ARGS + 8u, 0x39u);
    w32(ARGS + 12u, 0);
    i3 = ASK0(IS_DOWN);
    w32(pu7, 3);
    w32(ARGS + 0u, 1);
    w32(ARGS + 8u, 0x39u);
    w32(ARGS + 12u, 1);
    i4 = ASK0(IS_DOWN);
    w32(pu7, 4);
    w32(ARGS + 0u, 1);
    w32(ARGS + 8u, 0x39u);
    w32(ARGS + 12u, NX_NONE);
    i5 = ASK0(IS_DOWN);
    u6 = 0x32000000u;
    if (((i3 == 1) && (i4 == 0)) && (i5 == 1)) {
        u6 = 0x32010000u;
        w32(ARGS + 0u, 0);
        w32(ARGS + 4u, 0x813u);
    } else {
        w32(ARGS + 0u, 0);
        w32(ARGS + 4u, 0x813u);
    }
    w32(ARGS + 8u, u6);
    ASK0(QUEUE);
    if ((((i3 == 0) && (i4 == 0)) && (i5 == 1)) || ((i3 == 1 && (i4 == 1)) && (i5 == 0))) {
        ASK(QUEUE, 0, 0x603u, 0x37010000u);
        w32(ARGS + 0u, 0);
        w32(ARGS + 4u, 0x604u);
        w32(ARGS + 8u, 0x37010000u);
    } else {
        ASK(QUEUE, 0, 0x603u, 0x37000000u);
        w32(ARGS + 0u, 0);
        w32(ARGS + 4u, 0x604u);
        w32(ARGS + 8u, 0x37000000u);
    }
    ASK0(QUEUE);
}

static void p_200fbc(void)
{
    s32 i5, i6, s12;
    u32 b2, u1, u7, u8;
    i5 = ASK(FIND, 3, 0x21u, 0x19u);
    u1 = r16u(i5 + 2);
    s12 = (int16_t)(((s32)(int16_t)(u1 & 0x3ffu) << 0x16) >> 0x16);
    i5 = ASK(FIND, 3, 0x22u, 0x1au);
    u1 = r16u(i5 + 2);
    i6 = ASK(FIND, 3, 0x21u, 0x1au);
    i5 = 0x201eb8u;
    b2 = (int16_t)(((s32)(int16_t)(r16u(i6 + 2) & 0x3ff) << 0x16) >> 0x16) != s12;
    if (b2) {
        w16(0x201eb8u + 10, s12);
        w16(0x201eb8u + 8, 0xffff);
    } else {
        w16(0x201eb8u + 10, (int16_t)(((s32)(int16_t)(u1 & 0x3ffu) << 0x16) >> 0x16));
        w16(0x201eb8u + 8, 1);
    }
    set_var(0x201, !b2);
    set_var(0x301, 1);
    u7 = ASK_AT(ANIMATE, 0x201eb8u);
    ASK(QUEUE, 0, (u7 & 0xff) | 0x900u);
    u8 = ASK(LOOP, 0x370040u, NX_NONE, NX_NONE, 0x7fu);
    set_var(0x101, u8);
}

static u32 p_2010f8(void)
{
    u32 u1;
    set_var(0x301, 0);
    u1 = var(0x101);
    return ASK(LOOP_STOP, u1);
}

static void p_20113c(void)
{
    u32 from, to;
    if (!var(0x201)) return;
    from = ASK(FIND, 3, 0x22u, 0x1au);
    from = r16u(from + 2u);
    to = ASK(FIND, 3, 0x21u, 0x1au);
    w16(to + 2u, (r16u(to + 2u) & 0xfc00u) | (from & 0x3ffu));
}

static u32 p_2011c2(void)
{
    s32 i2;
    i2 = var(1);
    if (i2 != 0) {
        i2 = p_20143c(0x201ee0u);
        if (i2 == 0) { set_var(1, 0); }
        return 0xff02;
    }
    i2 = p_20143c(0x201ee0u);
    if (i2 != 0) {
        set_var(0x202, 0x30);
        ASK(QUEUE, 0, 0xa102fu, 0);
        set_var(1, 1);
    }
    return 0xff02;
}

static u32 p_20121c(void)
{
    s32 i3;
    u32 ps5, u4, u6;
    i3 = var(1);
    if (i3 == 0) { u4 = 0; } else {
        i3 = var(0x202);
        u6 = i3 - 1;
        set_var(0x202, u6);
        i3 = 0x10511u;
        if ((u6 & 1) != 0) {
            ASK(QUEUE, 0, 0x10511u, 0xffff6400u);
        }
        if (u6 == 0) {
            i3 = p_20143c(0x201ee0u);
            if (i3 != 0) {
                ps5 = ASK(FIND, 1, 0, 0);
                w8(ps5 + 4, 0);
                ASK(TELEPORT, (s32)r16s(ps5), (s32)r16s(ps5 + 2u), NX_NONE, 0, 0, 0);
                set_var(1, 0);
            }
            u4 = 0;
        } else { u4 = 10; }
    }
    return u4;
}

static u32 p_2012f8(void)
{
    s32 i2;
    i2 = var(0x302u);
    if (i2 == 0) {
        i2 = p_20143c(0x201ec4u);
        if (i2 != 0) {
            set_var(0x102, 0x30);
            ASK(QUEUE, 0, 0xa1030u, 0);
            set_var(0x302u, 1);
        }
    } else {
        i2 = p_20143c(0x201ec4u);
        if (i2 == 0) { set_var(0x302u, 0); }
    }
    return 0xff02;
}

static u32 p_201384(void)
{
    s32 i2, i4;
    u32 ps5, u3, u6;
    i2 = var(0x302);
    if (i2 == 0) { u3 = 0; } else {
        i4 = var(0x102);
        i2 = 0x10511u;
        u6 = i4 - 1;
        if ((u6 & 1) != 0) {
            ASK(QUEUE, 0, 0x10511u, 0xffff6400u);
        }
        set_var(0x102, u6);
        if (u6 == 0) {
            i2 = p_20143c(0x201ec4u);
            if (i2 != 0) {
                ps5 = ASK(FIND, 1, 0, 0);
                i2 = 0x302u;
                w8(ps5 + 4, 0);
                set_var(0x302u, 0);
                ASK(TELEPORT, (s32)r16s(ps5), (s32)r16s(ps5 + 2u), NX_NONE, 0, 0, 0);
            }
            u3 = 0;
        } else { u3 = 10; }
    }
    return u3;
}

static u32 p_20143c(u32 p1)
{
    u32 ps2;
    ps2 = ASK(FIND, 1, 0, 0);
    if (r8s(ps2 + 4) == 0) { return 0; }
    for (;;) {
        if (r16s(p1) == -1) { return 0; }
        if ((r16s(ps2) == r16s(p1)) && (r16s(ps2 + 2u) == r16s(p1 + 2u))) break;
        p1 = p1 + 4;
    }
    return 1;
}

static void p_2014b0(void)
{
    s32 i3, i4;
    u32 u5;
    i3 = ASK(IS_DOWN, 1, 0x10u, 0x14u, NX_NONE);
    i4 = ASK(IS_DOWN, 1, 0x10u, 0x18u, NX_NONE);
    u5 = 0x16000000u;
    if ((i3 == 0) || (i4 == 0)) {
        w32(ARGS + 0u, 0);
        w32(ARGS + 4u, 0x613u);
    } else {
        u5 = 0x16010000u;
        w32(ARGS + 0u, 0);
        w32(ARGS + 4u, 0x613u);
    }
    w32(ARGS + 8u, u5);
    ASK0(QUEUE);
}

static u32 p_20153a(void)
{
    s32 i2;
    i2 = var(0x103);
    if (i2 != 0) { return 0xff02; }
    set_var(0x103, 1);
    ASK(QUEUE, 0, 0x1200u, 0x3060000u);
    return 0xff02;
}

static u32 p_201576(void)
{
    s32 i2;
    i2 = var(3);
    if (i2 != 0) { return 0xff02; }
    set_var(3, 1);
    ASK(QUEUE, 0, 0x833u, 0x15010000u);
    ASK(QUEUE, 0, 0x1200u, 0x3050000u);
    return 0xff02;
}

static const Routine k_routines[] = {
    {0x00200054, (Any)p_200054, 1}, {0x002003b6, (Any)p_2003b6, 0}, {0x002003c2, (Any)p_2003c2, 0}, {0x002003ce, (Any)p_2003ce, 0},
    {0x002003da, (Any)p_2003da, 0}, {0x002003e6, (Any)p_2003e6, 0}, {0x002003f2, (Any)p_2003f2, 0}, {0x002003fe, (Any)p_2003fe, 0},
    {0x0020043a, (Any)p_20043a, 0}, {0x00200458, (Any)p_200458, 0}, {0x002004e0, (Any)p_2004e0, 0}, {0x002004ec, (Any)p_2004ec, 0},
    {0x002004f8, (Any)p_2004f8, 0}, {0x00200504, (Any)p_200504, 0}, {0x0020053e, (Any)p_20053e, 0}, {0x00200568, (Any)p_200568, 0},
    {0x002005ec, (Any)p_2005ec, 0}, {0x00200638, (Any)p_200638, 1}, {0x0020065e, (Any)p_20065e, 1}, {0x00200684, (Any)p_200684, 1},
    {0x002006aa, (Any)p_2006aa, 1}, {0x0020072c, (Any)p_20072c, 0}, {0x002007d2, (Any)p_2007d2, 0}, {0x0020081e, (Any)p_20081e, 1},
    {0x00200844, (Any)p_200844, 1}, {0x00200898, (Any)p_200898, 1}, {0x002008be, (Any)p_2008be, 1}, {0x002008e4, (Any)p_2008e4, 1},
    {0x0020090a, (Any)p_20090a, 1}, {0x00200930, (Any)p_200930, 1}, {0x00200956, (Any)p_200956, 1}, {0x0020097c, (Any)p_20097c, 1},
    {0x002009a2, (Any)p_2009a2, 1}, {0x002009d4, (Any)p_2009d4, 0}, {0x00200a00, (Any)p_200a00, 0}, {0x00200a2c, (Any)p_200a2c, 0},
    {0x00200a4c, (Any)p_200a4c, 1}, {0x00200b00, (Any)p_200b00, 1}, {0x00200b72, (Any)p_200b72, 0}, {0x00200b7e, (Any)p_200b7e, 0},
    {0x00200b8a, (Any)p_200b8a, 1}, {0x00200bb0, (Any)p_200bb0, 0}, {0x00200bd6, (Any)p_200bd6, 0}, {0x00200c14, (Any)p_200c14, 0},
    {0x00200cb0, (Any)p_200cb0, 0}, {0x00200ddc, (Any)p_200ddc, 0}, {0x00200e66, (Any)p_200e66, 0}, {0x00200fbc, (Any)p_200fbc, 0},
    {0x002010f8, (Any)p_2010f8, 0}, {0x0020113c, (Any)p_20113c, 0}, {0x002011c2, (Any)p_2011c2, 0}, {0x0020121c, (Any)p_20121c, 0},
    {0x002012f8, (Any)p_2012f8, 0}, {0x00201384, (Any)p_201384, 0}, {0x0020143c, (Any)p_20143c, 1}, {0x002014b0, (Any)p_2014b0, 0},
    {0x0020153a, (Any)p_20153a, 0}, {0x00201576, (Any)p_201576, 0},
};
const NxProgram nx_program_07 = {0x00201cb0, 0x00201dcc, 54, k_routines, sizeof k_routines / sizeof k_routines[0]};
