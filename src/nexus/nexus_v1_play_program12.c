#include "nexus_v1_play_program.h"

enum { ARGS = 0x00202004, STORE = 0x00201ff8, COUNT = 0x00201ffc, CODE = 0x00202104, FAULT = 0x00202000 };
#include "nexus_v1_play_program.inc"

static void p_200b38(void);
static u32 p_200c38(u32 p1);
static void p_201178(void);
static void p_2012c4(void);
static void p_201538(void);
static u32 p_20163c(void);

static u32 p_200054(u32 p1)
{
    s32 i3;
    u32 b1, pu6, pu8, u7;
    pu6 = 0x201eb8u;
    i3 = r32s(p1);
    if (i3 == 0) {
        vars_init(0x20, 0x201eb8u);
        p_200b38();
        p_201178();
        p_201538();
        ASK(QUEUE, 0, 0x3c1018u, 0);
        ASK(NODE, 0xdu);
        ASK(NODE, 6);
        ASK(NODE, 8);
        pu6 = 0x202010u;
        pu8 = 0x202014u;
        ASK(CREATURE, 0x31u, 0x2du, 0xdu, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x24u, 0x31u, 0xdu, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x36u, 0x30u, 0xdu, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0xbu, 0x1bu, 6, 2, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x37u, 0x1bu, 6, 2, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 2, 0x2fu, 6, 2, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x2bu, 0x14u, 6, 2, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x27u, 0x38u, 8, 4, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x1au, 0x22u, 8, 4, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 9, 0x37u, 8, 4, 3, 0xb2u, 0, 0);
        ASK(CREATURE, 0x38u, 0x3du, 8, 4, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 1, 0x26u, 0xdu, 2, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x12u, 0x22u, 0xdu, 1, 3, NX_NONE, NX_NONE, 0);
        u7 = 0x11u;
        w32(ARGS + 0u, 0xbu);
        w32(ARGS + 4u, 0x29u);
        w32(ARGS + 8u, 8);
        w32(ARGS + 12u, 4);
        w32(ARGS + 16u, 1);
        w32(ARGS + 20u, NX_NONE);
        w32(ARGS + 24u, NX_NONE);
        w32(ARGS + 28u, 0);
    } else {
        if (i3 != 1) {
            if (i3 != 2) { return 0; }
            w32(p1 + 4u, (s32)0x201eb8u);
            w32(p1 + 8u, 6);
            return 0;
        }
        vars_init(0x20, 0x201eb8u);
        pu8 = r32s(p1 + 4u);
        i3 = 6;
        while (b1 = i3 != 0, i3 = i3 + -1, b1) {
            u7 = r32(pu8);
            pu8 = pu8 + 4;
            w32(pu6, u7);
            pu6 = pu6 + 4;
        }
        p_200b38();
        p_201178();
        p_201538();
        i3 = var(0x201);
        u7 = 0x11015u;
        if (i3 == 1) {
            ASK(QUEUE, 0, 0x11015u, 0);
        }
        i3 = var(0x202);
        if (i3 != 0) {
            i3 = ASK(FIND, 3, 0x21u, 0x2eu);
            w16(i3 + 2, r16u(i3 + 2) & -0x400);
            i3 = ASK(FIND, 3, 0x21u, 0x36u);
            w16(i3 + 2, r16u(i3 + 2) & -0x400);
        }
        ASK(NODE, 0xdu);
        ASK(NODE, 6);
        u7 = 4;
        w32(ARGS + 0u, 8);
    }
    ASK0(u7);
    return 0;
}

static u32 p_200460(void)
{
    s32 i3;
    u32 pi4, pu5;
    pu5 = 0x202004u + 8u;
    pi4 = 0x202004u + 4u;
    w32(pi4, 0x81cu);
    w32(pu5, 0x9020000u);
    ASK(QUEUE, 0);
    w32(pi4, 0x81d);
    w32(pu5, 0xa020000u);
    ASK(QUEUE, 0);
    w32(pi4, 0x81c);
    w32(pu5, 0xb020000u);
    ASK(QUEUE, 0);
    i3 = var(0x300);
    if (i3 == 0) {
        ASK(CREATURE, 0x1cu, 7, 0xdu, 1, 4, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x1cu, 0xdu, 0xdu, 1, 4, NX_NONE, NX_NONE, 0);
        set_var(0x300, 1);
    }
    return 0;
}

static u32 p_200550(void)
{
    ASK(QUEUE, 0, 0x815u, 0x16020000u);
    ASK(QUEUE, 0, 0x814u, 0x19020000u);
    return 0;
}

static u32 p_2005cc(void)
{
    ASK(QUEUE, 0, 0x613u, 0x35020000u);
    ASK(QUEUE, 0, 0x613u, 0x36020000u);
    ASK(QUEUE, 0, 0x613u, 0x37020000u);
    ASK(QUEUE, 0, 0x613u, 0x38020000u);
    return 0;
}

static u32 p_200634(void)
{
    s32 i2;
    i2 = var(0x101);
    if (i2 != 0) { return 0; }
    ASK(QUEUE, 0, 0x839u, 0x1a010000u);
    ASK(QUEUE, 1, 0x20218cu);
    return 0;
}

static u32 p_20068a(void)
{
    s32 i2;
    u32 ps3, u4;
    i2 = var(0x100u);
    u4 = SHUT;
    if (i2 != 2) {
        ps3 = ASK(FIND, 1, 0, 0);
        if ((r16s(ps3) == 0x33) && (r16s(ps3 + 2u) == 0x1f)) {
            i2 = var(0x100u);
            u4 = 0x3c1019u;
            if (i2 == 0) {
                ASK(QUEUE, 0, 0x3c1019u, 0);
                set_var(0x100u, 1);
                set_var(0x200, 1);
            }
        } else { set_var(0x200, 0); }
        u4 = 0;
    }
    return u4;
}

static u32 p_200744(void)
{
    s32 i2;
    u32 ps4, u3;
    i2 = var(0x200);
    if (i2 == 0) {
        set_var(0x100u, 0);
        u3 = 0;
    } else {
        ps4 = ASK(FIND, 1, 0, 0);
        if ((r16s(ps4) == 0x33) && (r16s(ps4 + 2u) == 0x1f)) {
            if (i2 + 1 < 0xb) {
                set_var(0x200, i2 + 1);
                i2 = 0x511u;
                ASK(QUEUE, 0, 0x511u, 0xffff6400u);
                u3 = 0x3cu;
            } else {
                i2 = 0x834u;
                ASK(QUEUE, 0, 0x834u, 0x1f010000u);
                set_var(0x100u, 2);
                u3 = 0;
            }
        } else {
            set_var(0x100u, 0);
            u3 = 0;
        }
    }
    return u3;
}

static u32 p_2007e4(void)
{
    s32 i1;
    i1 = var(0x202);
    if (i1 != 0) { return 0; }
    p_20163c();
    return 0;
}

static u32 p_20082c(void)
{
    s32 i2;
    u32 u3;
    i2 = ASK0(HAND);
    u3 = SHUT;
    if (i2 != -1) {
        ASK(SET_HAND, NX_NONE, 0);
        p_200c38(1);
        ASK(QUEUE, 0, 0x96101bu, 0);
        set_var(0x102, 0);
        u3 = 0;
    }
    return u3;
}

static u32 p_20088e(void)
{
    ASK(QUEUE, 0, 0x81fu, 0x1c000000u);
    ASK(QUEUE, 0, 0x823u, 0x1c000000u);
    ASK(QUEUE, 0, 0x81fu, 0x1e000000u);
    ASK(QUEUE, 0, 0x823u, 0x1e000000u);
    return 0;
}

static u32 p_2008f8(void)
{
    p_20088e();
    return 0;
}

static u32 p_200904(void)
{
    s32 i1;
    i1 = var(0x201);
    if (i1 != 0) { return SHUT; }
    p_2012c4();
    set_var(0x201, 1);
    return 0;
}

static u32 p_20092e(u32 p1) { return say(p1, 0x42u); }

static u32 p_200954(s32 p1)
{
    s32 i2;
    if (PRESSED(p1)) { return SHUT; }
    ASK(MESSAGE, 0x48u);
    i2 = var(5);
    if (i2 != 0) { return 1; }
    set_var(5, 1);
    ASK(QUEUE, 0, 0x1200u, 0x4050000u);
    return 1;
}

static u32 p_2009d4(s32 p1)
{
    s32 i2;
    if (PRESSED(p1)) { return SHUT; }
    ASK(MESSAGE, 0x49u);
    i2 = var(0x105);
    if (i2 != 0) { return 1; }
    set_var(0x105, 1);
    ASK(QUEUE, 0, 0x1200u, 0x4050000u);
    return 1;
}

static u32 p_200a2e(u32 p1) { return say(p1, 0x4au); }
static u32 p_200a54(u32 p1) { return say(p1, 0x4bu); }

static u32 p_200a7a(void)
{
    ASK(LEAVE, 0xbu, 0x29u, 0x3bu, 0xc0u, 0);
    return SHUT;
}

static u32 p_200ac0(void)
{
    ASK(LEAVE, 0xdu, 0x24u, 0x26u, 0x80u, 0);
    return SHUT;
}

static u32 p_200ae8(void)
{
    ASK(LEAVE, 0xbu, 0x17u, 0x37u, 0xc0u, 0);
    return SHUT;
}

static u32 p_200b10(void)
{
    ASK(LEAVE, 0xdu, 0x33u, 1, 0xc0u, 0);
    return SHUT;
}

static void p_200b38(void)
{
    s32 i4;
    u32 ps1, ps7;
    ps7 = 0x2021d4u;
    i4 = var(0);
    if (i4 == 0) {
        while (r16s(ps7) != -1) {
            i4 = ASK(FIND, 2, (s32)r16s(ps7), (s32)r16s(ps7 + 2u));
            ps1 = ps7 + 4;
            ps7 = ps7 + 8;
            if (r16s(ps1) == 0) { w32(i4 + 4, 0xffff6000); } else { w32(i4 + 4, 0xa000u); }
        }
    } else {
        i4 = ASK(FIND, 3, 0xcu, 0x38u);
        w8(i4 + 4, r8u(i4 + 4) | 8);
        i4 = ASK(FIND, 3, 0xcu, 0x39u);
        w8(i4 + 4, r8u(i4 + 4) | 8);
        i4 = ASK(FIND, 3, 0xcu, 0x3au);
        w8(i4 + 4, r8u(i4 + 4) | 8);
    }
    i4 = ASK(FIND, 3, 0x24u, 0xeu);
    w8(i4 + 4, r8u(i4 + 4) | 8);
}

/* Six pieces of a bridge that rise one after another, or sink again when p1 is set. */
static u32 p_200c38(u32 p1)
{
    u32 n, at = 0x2021d4u, it = 0x201f38u, run, up;
    s32 wait;
    for (n = 0; n < 6u; n++, at += 8u, it += 32u) {
        w8(it, 4);
        w8(it + 1u, 0x1au);
        w16(it + 2u, 0);
        w16(it + 4u, r16u(at));
        w16(it + 6u, r16u(at + 2u));
        w32(it + 8u, 0);
        w32(it + 12u, 0);
        w16(it + 26u, 0);
        w16(it + 28u, n);
        up = (r16u(at + 4u) != 0) != (p1 != 0);
        w32(it + 16u, up ? 0x147u : 0xfffffeb9u);
        w32(it + 20u, p1 ? 0 : up ? 0xa000u : 0xffff6000u);
        w16(it + 24u, up);
        run = ASK_AT(ANIMATE, it);
        wait = r16s(at + 6u);
        if (!p1) wait = wait > 0x78 ? 0 : 0x78 - wait;
        ASK(QUEUE, 0, (u32)wait << 16 | (run & 0xffu) | 0x900u);
    }
    return set_var(0, p1);
}

static void side(u32 y, u32 v)
{
    u32 it = ASK(FIND, 3, 12, y);
    w8(it + 4u, (r8u(it + 4u) & 0xf7u) | (v & 1u) << 3);
}

static u32 p_200fd8(s32 p1)
{
    s32 i3;
    u32 u2;
    if (7 < r32s(p1 + 8)) { w32(p1 + 8, 7); }
    w16(p1 + 0x1a, r16s(p1 + 0x1a) + (int16_t)r32(p1 + 8));
    i3 = r32s(p1 + 0xc);
    w32(i3 + 4, r32s(i3 + 4) + r32s(p1 + 8) * r32s(p1 + 0x10));
    if (r16s(p1 + 0x18) == 0) {
        if (r32s(i3 + 4) < r32s(p1 + 0x14)) { w32(i3 + 4, r32(p1 + 0x14)); }
    } else if (r32s(p1 + 0x14) < r32s(i3 + 4)) { w32(i3 + 4, r32(p1 + 0x14)); }
    if (r32s(p1 + 0x14) == r32s(i3 + 4)) {
        if (r16s(p1 + 0x1c) == 0) {
            u32 v = var(0);
            side(56, v);
            side(57, v);
            side(58, v);
        }
        u2 = 1;
    } else {
        if (0x27 < r16s(p1 + 0x1a)) {
            w16(p1 + 0x1a, r16s(p1 + 0x1a) - 0x28);
            if (r16u(p1 + 0x1c) & 1)
                ASK(QUEUE, 0, 0x515u, r16u(p1 + 4) << 24 | (r16u(p1 + 6) & 0xffu) << 16 | 0x7f00u);
        }
        u2 = 0;
    }
    return u2;
}

static u32 p_20110a(void)
{
    s32 i3;
    i3 = var(0x102);
    if (0x1e < i3 + 1) {
        p_200c38(0);
        return 0;
    }
    ASK(QUEUE, 0, 0x10511u, 0xffff6400u);
    set_var(0x102, i3 + 1);
    return 0x1e;
}

/* A new body in the middle of cell x, y. */
static u32 new_body(u32 x, u32 y, u32 height)
{
    u32 at = nx_push(20u), it;
    nx_clear(at, 20u);
    w16(at, x);
    w16(at + 2u, y);
    w32(at + 12u, height);
    it = ASK(BODY, at);
    nx_pop(20u);
    w16(it + 6u, 0xffffu);
    w16(it + 8u, 0);
    w16(it + 10u, 0);
    w16(it + 12u, 0);
    w32(it + 0x14u, 0);
    w32(it + 0x24u, 0);
    return it;
}

static void p_201178(void)
{
    u32 it = new_body(12, 55, 0x280000u);
    w8(it + 2u, 0x1cu);
    w8(it + 5u, 0xffu);
    w16(it + 14u, 0x46u);
    w16(it + 16u, 0x4000u);
    w32(it + 0x20u, 0xccccu);
}

static void p_2011d6(s32 p1)
{
    s32 c1, i4;
    c1 = r8s(p1 + 4);
    if ((((c1 != 0) && (c1 != 0x01)) && (c1 != 0x02)) && (c1 == 0x03)) {
        ASK(QUEUE, 0, 0x525u, 0xffff7f00u);
        i4 = var(0x301);
        if (i4 == 0) {
            ASK(LAY, 0x20220cu, 0x6du, 0);
            set_var(0x301, 1);
        } else {
            i4 = 0x93u;
            ASK(LAY, 0x20220cu, 0x93u, 0);
        }
        i4 = 0x701u;
        ASK(QUEUE, 0, 0x701u, 0xc37ffffu);
        ASK(QUEUE, 0, 0x1e0700u, 0xc37ffffu);
    }
    w8(p1 + 4, 0);
}

static void p_2012c4(void)
{
    s32 i3;
    u32 u4, u5;
    i3 = ASK(FIND, 3, 0x3cu, 8);
    w16(i3 + 6, r16u(i3 + 6) & -0x1000);
    i3 = ASK(FIND, 2, 0x3du, 8);
    u5 = var(1);
    w8(i3 + 1, u5);
    u4 = var(0x4004u);
    w32(i3 + 4, u4);
    u4 = var(0x4003u);
    w32(i3 + 8, u4);
    ASK(QUEUE, 0, 0x40541u, 0x3c087f00u);
    i3 = new_body(0x3c, 8, 0);
    w8(i3 + 2, 0x1d);
    w8(i3 + 5, 0x6b);
    w16(i3 + 0xe, 0x14);
    w16(i3 + 0x10, -0x4000);
    w32(i3 + 0x20, 0xa666u);
    w32(i3 + 0x18, 0x28);
    ASK(QUEUE, 1, 0x202220u);
}

static void p_2013ac(s32 p1)
{
    s32 c2, i6, s1, s3;
    u32 u7;
    u7 = 0x10529u;
    c2 = r8s(p1 + 4);
    if (c2 == 0) {
        i6 = r32s(p1 + 0x14) + (s32)r16s(p1 + 0x12);
        w32(p1 + 0x14, i6);
        s1 = 0x266u;
        if (i6 < 0x55) {
            w16(p1 + 0xc, r16s(p1 + 0xc) + r16s(p1 + 0x12) * 0xc0);
            s3 = r16s(p1 + 0x12);
        } else {
            i6 = r32s(p1 + 0x18) + (s32)r16s(p1 + 0x12);
            w32(p1 + 0x18, i6);
            if (0x21 < i6) {
                w32(p1 + 0x18, 0);
                i6 = 0x541u;
                ASK(QUEUE, 0, 0x541u, r16u(p1 + 0x28) << 24 | (r16u(p1 + 0x2a) & 0xffu) << 16 | 0x7f00u);
            }
            w16(p1 + 0xc, r16s(p1 + 0xc) + (int16_t)((s32)r16s(p1 + 0x12) << 9));
            s3 = r16s(p1 + 0x12);
            s1 = 0x933u;
        }
        w32(p1 + 0x24, (s32)s3 * (s32)s1);
    } else {
        if (c2 == 0x01) {
            w8(p1 + 2, 0);
            ASK(QUEUE, 0, 0x10529u, 0xffff7f00u);
            u7 = 0x1cu;
            w32(ARGS + 0u, 0);
        } else {
            if (c2 != 0x02) goto L2014fe;
            w8(p1 + 2, 0);
            i6 = ASK(FIND, 3, 0x29u, 8);
            w16(i6 + 6, (r16u(i6 + 6) & -0x1000) | 0xfff);
            i6 = ASK(FIND, 2, 0x28u, 8);
            w8(i6 + 1, 0x6b);
            w32(i6 + 8, 0xa000u);
            w32(i6 + 4, 0x14000u);
            set_var(0x201, 2);
            u7 = 6;
            w32(ARGS + 0u, 0);
            w32(ARGS + 4u, 0x10529u);
            w32(ARGS + 8u, 0xffff7f00u);
        }
        ASK0(u7);
    }
L2014fe:;
    w8(p1 + 4, 0);
}

static void p_201538(void)
{
    s32 i4;
    i4 = var(0x201);
    if (i4 == 2) {
        i4 = ASK(FIND, 3, 0x29u, 8);
        w16(i4 + 6, (r16u(i4 + 6) & -0x1000) | 0xfff);
        i4 = ASK(FIND, 2, 0x28u, 8);
        w8(i4 + 1, 0x6b);
        w32(i4 + 8, 0xa000u);
        w32(i4 + 4, 0x14000u);
    } else {
        i4 = ASK(FIND, 3, 0x3cu, 8);
        w16(i4 + 6, (r16u(i4 + 6) & -0x1000) | 0xfff);
        i4 = ASK(FIND, 2, 0x3du, 8);
        set_var(1, r8u(i4 + 1));
        set_var(0x4003, r32(i4 + 8));
        set_var(0x4004, r32(i4 + 4));
        w8(i4 + 1, 0x6b);
        w32(i4 + 8, 0xa000u);
        w32(i4 + 4, 0xfffec000u);
    }
}

static u32 p_20163c(void)
{
    u32 u2, u3;
    w16(0x202268u + 10, 0);
    w16(0x202268u + 8, 0xffff);
    u2 = ASK_AT(ANIMATE, 0x202268u);
    ASK(QUEUE, 0, (u2 & 0xffu) | 0x900u);
    w16(0x202274u + 10, 0);
    w16(0x202274u + 8, 0xffff);
    u2 = ASK_AT(ANIMATE, 0x202274u);
    ASK(QUEUE, 0, (u2 & 0xff) | 0x900);
    u3 = ASK(LOOP, 0x370040u, NX_NONE, NX_NONE, 0x7fu);
    set_var(0x302, u3);
    return set_var(0x202, 1);
}

static u32 p_2016d0(void)
{
    u32 u1;
    u1 = var(0x302);
    return ASK(LOOP_STOP, u1);
}

static u32 p_2016ec(void)
{
    s32 i3;
    u32 pu4, pu5;
    i3 = var(2);
    pu4 = 0x202280u + (i3 * 2) * 2;
    ASK(QUEUE, 0, (s32)(int16_t)(r16u(pu4) | 0x600u), (s32)(int16_t)r16u(pu4 + 2u) << 0x18);
    i3 = i3 + 1;
    pu5 = pu4 + 4;
    if (r16u(pu4 + 4u) == 0xffff) {
        i3 = 0;
        pu5 = 0x202280u;
    }
    set_var(2, i3);
    ASK(QUEUE, 0, (s32)(int16_t)(r16u(pu5) | 0x600u), ((s32)(int16_t)r16u(pu5 + 2u) << 0x18) | 0x10000);
    ASK(QUEUE, 0, 0x542u, ((s32)(int16_t)r16u(pu5) << 0x18) | ((s32)(int16_t)r16u(pu5 + 2u) << 0x10) | 0x7f00);
    return 0x3c;
}

static u32 p_2017cc(void)
{
    ASK(TELEPORT, 0x32u, 8, 0xc000u, NX_NONE, 0, 0);
    p_2012c4();
    return 0;
}

static u32 p_2017fc(void)
{
    s32 i2;
    i2 = var(0x305);
    if (i2 != 0) { return 0xff02; }
    set_var(0x305, 1);
    ASK(QUEUE, 0, 0x1200u, 0x3050000u);
    return 0xff02;
}

static u32 p_201838(void)
{
    s32 i2;
    i2 = var(0x205);
    if (i2 != 0) { return 0xff02; }
    set_var(0x205, 1);
    ASK(QUEUE, 0, 0x1200u, 0x2050000u);
    return 0xff02;
}

static u32 p_200804(void) { return 0; }

static u32 p_2016e8(void) { return 0; }

static const Routine k_routines[] = {
    {0x00200804, (Any)p_200804, 0}, {0x002016e8, (Any)p_2016e8, 0},
    {0x00200054, (Any)p_200054, 1}, {0x00200460, (Any)p_200460, 0}, {0x00200550, (Any)p_200550, 0}, {0x002005cc, (Any)p_2005cc, 0},
    {0x00200634, (Any)p_200634, 0}, {0x0020068a, (Any)p_20068a, 0}, {0x00200744, (Any)p_200744, 0}, {0x002007e4, (Any)p_2007e4, 0},
    {0x0020082c, (Any)p_20082c, 0}, {0x0020088e, (Any)p_20088e, 0}, {0x002008f8, (Any)p_2008f8, 0}, {0x00200904, (Any)p_200904, 0},
    {0x0020092e, (Any)p_20092e, 1}, {0x00200954, (Any)p_200954, 1}, {0x002009d4, (Any)p_2009d4, 1}, {0x00200a2e, (Any)p_200a2e, 1},
    {0x00200a54, (Any)p_200a54, 1}, {0x00200a7a, (Any)p_200a7a, 0}, {0x00200ac0, (Any)p_200ac0, 0}, {0x00200ae8, (Any)p_200ae8, 0},
    {0x00200b10, (Any)p_200b10, 0}, {0x00200b38, (Any)p_200b38, 0}, {0x00200c38, (Any)p_200c38, 1}, {0x00200fd8, (Any)p_200fd8, 1},
    {0x0020110a, (Any)p_20110a, 0}, {0x00201178, (Any)p_201178, 0}, {0x002011d6, (Any)p_2011d6, 1}, {0x002012c4, (Any)p_2012c4, 0},
    {0x002013ac, (Any)p_2013ac, 1}, {0x00201538, (Any)p_201538, 0}, {0x0020163c, (Any)p_20163c, 0}, {0x002016d0, (Any)p_2016d0, 0},
    {0x002016ec, (Any)p_2016ec, 0}, {0x002017cc, (Any)p_2017cc, 0}, {0x002017fc, (Any)p_2017fc, 0}, {0x00201838, (Any)p_201838, 0},
};
const NxProgram nx_program_12 = {0x00202000, 0x00202108, 33, k_routines, sizeof k_routines / sizeof k_routines[0]};
