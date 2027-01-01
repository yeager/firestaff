#include "nexus_v1_play_program.h"

enum { ARGS = 0x00202738, STORE = 0x0020272c, COUNT = 0x00202730, CODE = 0x00202838, FAULT = 0x00202734 };
#include "nexus_v1_play_program.inc"

static u32 p_200dae(s32 p1);
static u32 p_200e84(void);
static void p_200f0a(void);
static void p_201140(void);
static u32 p_2011ee(void);
static void p_201278(void);
static u32 p_201468(void);
static u32 p_20155c(s32 p1);
static u32 p_201d12(s32 p1);
static u32 p_201eb0(void);

static u32 p_200054(u32 p1)
{
    s32 i3;
    u32 b1, pu10, pu9, u8;
    pu10 = 0x2026acu;
    i3 = r32s(p1);
    if (i3 == 0) {
        vars_init(0x20, 0x2026acu);
        pu10 = 0x20273cu;
        pu9 = 0x202740u;
        i3 = ASK(FIND, 3, 0x25u, 0xeu);
        w8(i3 + 4, r8u(i3 + 4) | 8);
        ASK(PLATE, 0x28u);
        ASK(NODE, 2);
        ASK(NODE, 0x12u);
        ASK(NODE, 0xau);
        ASK(NODE, 0x20u);
        ASK(CREATURE, 5, 0x11u, 2, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x13u, 0x14u, 2, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x2bu, 0x10u, 0xau, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0xcu, 0x20u, 0xau, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0xeu, 0xdu, 0x12u, 2, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x2cu, 3, 0x12u, 2, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x21u, 6, 0x12u, 2, 1, 0xacu, NX_NONE, 0);
        ASK(CREATURE, 0x20u, 0x19u, 0x12u, 2, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x23u, 0x31u, 2, 1, 1, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x37u, 6, 0x12u, 2, 3, NX_NONE, NX_NONE, 0);
    } else if (i3 == 1) {
        vars_init(0x20, 0x2026acu);
        pu9 = r32s(p1 + 4u);
        i3 = 6;
        while (b1 = i3 != 0, i3 = i3 + -1, b1) {
            u8 = r32(pu9);
            pu9 = pu9 + 4;
            w32(pu10, u8);
            pu10 = pu10 + 4;
        }
        p_201140();
        i3 = var(0);
        if (i3 == 0) {
            i3 = ASK(FIND, 3, 0x25u, 0xeu);
            w8(i3 + 4, r8u(i3 + 4) | 8);
        } else { p_200dae(0); }
        i3 = var(0x202u);
        if (i3 == 1) {
            p_201278();
            p_20155c(1);
        }
        i3 = var(0x202u);
        if (i3 == 2) {
            set_var(0x202u, 0);
            u8 = 0xa081bu;
            ASK(QUEUE, 0, 0xa081bu, 0x11010000u);
        }
        i3 = var(0x203u);
        if (i3 == 1) {
            i3 = var(0x201);
            if ((((i3 == 2) && (i3 = var(0x101), i3 == 2)) && (i3 = var(1), i3 == 2)) && (i3 = var(0x302), u8 = 0xf0825, i3 == 2)) {
                ASK(QUEUE, 0, u8, 0x14010000u);
                set_var(0x203u, 2);
            } else {
                w32(0x20283cu, 1);
                set_var(0x203u, 0);
                i3 = 0x101cu;
                ASK(QUEUE, 0, 0x101cu, 0);
            }
        }
        i3 = var(0x303);
        if (i3 == 0) {
            ASK(NODE, 2);
            ASK(NODE, 0x12u);
            ASK(NODE, 0xau);
            ASK(NODE, 0x20u);
        }
        i3 = var(0x303);
        if (i3 == 1) {
            ASK(NODE, 0x20u);
            ASK(NODE, 0x1cu);
            set_var(0x303, 2);
        }
        i3 = var(0x102);
        u8 = 0x51025u;
        if ((0 < i3) && (i3 < 10)) {
            ASK(QUEUE, 0, 0x51025u, 0);
        }
        if (8 < i3) {
            i3 = ASK(FIND, 3, 0x26u, 0x2cu);
            w8(i3 + 4, r8u(i3 + 4) | 8);
            i3 = ASK(FIND, 3, 0x26u, 0x2du);
            w8(i3 + 4, r8u(i3 + 4) | 8);
        }
        ASK(PLATE, 0x28u);
        i3 = var(0x301);
        u8 = 0x1102au;
        if (i3 == 1) {
            ASK(QUEUE, 0, 0x1102au, 0);
        }
    } else if (i3 == 2) {
        w32(p1 + 4u, (s32)0x2026acu);
        w32(p1 + 8u, 6);
    }
    return 0;
}

static u32 p_200504(void)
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

static u32 p_20057e(s32 p1)
{
    s32 i1;
    if (PRESSED(p1)) { return SHUT; }
    i1 = var(0x203);
    if (i1 == 2) {
        ASK(MESSAGE, 0x5cu);
    } else {
        ASK(MESSAGE, 0x36u);
    }
    return 1;
}

static u32 p_2005c0(u32 p1) { return say(p1, 0x35u); }
static u32 p_2005e6(u32 p1) { return say(p1, 0x34u); }

static u32 p_20062c(void)
{
    s32 i2;
    u32 u3;
    i2 = var(0x300);
    u3 = 0xff02u;
    if (i2 == 0) {
        i2 = 0x1200u;
        ASK(QUEUE, 0, 0x1200u, 0x5050000u);
        ASK(QUEUE, 0, 0xa101eu, 0);
        set_var(0x300, 1);
        u3 = 0;
    }
    return u3;
}

static u32 p_200690(void)
{
    s32 i2;
    i2 = var(0);
    if (i2 != 0) { return 0; }
    set_var(0, 1);
    ASK(QUEUE, 0, 0x830u, 0x18010000u);
    p_200e84();
    return 0;
}

static u32 p_2006cc(void)
{
    ASK(QUEUE, 0, 0x81eu, 0x8010000u);
    return ASK(QUEUE, 0, 0x824u, 0x8010000u);
}

static u32 p_200712(void)
{
    s32 i1;
    i1 = var(0x301);
    if (i1 != 0) { return SHUT; }
    p_200f0a();
    set_var(0x301, 1);
    return 0;
}

static u32 p_200770(void)
{
    s32 i4;
    u32 b1, b2;
    b2 = 0;
    b1 = 0;
    i4 = ASK(FIND, 7, 0x2du, 0x27u);
    if ((i4 != 0) && (r8s(i4 + 1) == 0x01)) { b1 = 1; }
    i4 = ASK(FIND, 7, 0x2du, 0x1cu);
    if ((i4 != 0) && (r8s(i4 + 1) == 0x01)) { b2 = 1; }
    if ((b2 & b1)) {
        i4 = 0x831u;
        ASK(QUEUE, 0, 0x831u, 0x24010000u);
    }
    return 0;
}

static u32 p_2007ea(void)
{
    s32 i2;
    i2 = var(0x102);
    if (i2 != 0) { return 0; }
    i2 = var(2);
    if (i2 < 2) {
        ASK(CREATURE, 0x2eu, 0x23u, 0x12u, 2, 1, NX_NONE, NX_NONE, 0x24u);
        set_var(2, i2 + 1);
    }
    return 0;
}

static u32 p_200848(void)
{
    s32 i1;
    i1 = var(2);
    if (i1 != 0) { i1 = i1 + -1; }
    set_var(2, i1);
    return 0;
}

static u32 p_200866(u32 p1) { return say(p1, 0x37u); }

static u32 p_2008a8(s32 p1)
{
    s32 i1;
    u32 u2;
    i1 = var(0x201u);
    if (i1 != 2) {
        if (r8u(p1 + 4) == 0x8e) { set_var(0x201u, 1); } else {
            if (r8u(p1 + 4) == 0xff) { u2 = 0; } else { u2 = 3; }
            set_var(0x201u, u2);
        }
    }
    return 0;
}

static u32 p_2008fc(s32 p1)
{
    s32 i1;
    u32 u2;
    i1 = var(0x101u);
    if (i1 != 2) {
        if (r8u(p1 + 4) == 0x8f) { set_var(0x101u, 1); } else {
            if (r8u(p1 + 4) == 0xff) { u2 = 0; } else { u2 = 3; }
            set_var(0x101u, u2);
        }
    }
    return 0;
}

static u32 p_200950(s32 p1)
{
    s32 i1;
    u32 u2;
    i1 = var(1);
    if (i1 == 2) { return 0; }
    if (r8u(p1 + 4) == 0x93) { set_var(1, 1); } else {
        if (r8u(p1 + 4) == 0xff) { u2 = 0; } else { u2 = 3; }
        set_var(1,  u2);
    }
    return 0;
}

static u32 p_2009b8(s32 p1)
{
    s32 i1;
    u32 u2;
    i1 = var(0x302u);
    if (i1 != 2) {
        if (r8u(p1 + 4) == 0x91) { set_var(0x302u, 1); } else {
            if (r8u(p1 + 4) == 0xff) { u2 = 0; } else { u2 = 3; }
            set_var(0x302u, u2);
        }
    }
    return 0;
}

static u32 p_200a0c(void)
{
    p_2011ee();
    return 0;
}

static u32 p_200a18(void)
{
    p_2011ee();
    return 0;
}

static u32 p_200a24(void)
{
    p_2011ee();
    return 0;
}

static u32 p_200a30(u32 p1)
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

static u32 p_200ac0(void)
{
    s32 i2;
    i2 = var(0x103);
    if ((i2 == 0) || (i2 == 3)) {
        i2 = ASK0(HAND);
        if (i2 == 0x35) {
            ASK(MESSAGE, 0x33u);
            set_var(0x103, 1);
            i2 = 0x525u;
            ASK(QUEUE, 0, 0x525u, 0xffff7f00u);
            ASK(QUEUE, 0, 0x141027u, 0);
        }
    }
    return SHUT;
}

static u32 p_200b42(void)
{
    s32 i2;
    u32 u3;
    i2 = ASK(FIND, 8, 0, 0);
    if (i2 == 0) {
        i2 = var(0x103u);
        if (i2 == 1) {
            ASK(MESSAGE, 0x5au);
            set_var(0x103u, 2);
            u3 = 0x14u;
        } else {
            set_var(0x103u, 3);
            ASK(MESSAGE, 0x5bu);
            u3 = 0;
        }
    } else { u3 = 0x14; }
    return u3;
}

static u32 p_200baa(void)
{
    ASK(LEAVE, 7, 0xau, 8, 0x80u, 0);
    return SHUT;
}

static u32 p_200bd2(void)
{
    ASK(LEAVE, 9, 0x19u, 0x3bu, 0x80u, 0);
    return SHUT;
}

static u32 p_200c20(void)
{
    s32 i2;
    i2 = var(0x100);
    if (i2 != 0) { return 0xff02; }
    ASK(QUEUE, 0, 0x824u, 0x8000000u);
    set_var(0x100, 1);
    i2 = var(0x303);
    if (i2 != 0) {
        ASK(LAY, 0x2028f8u, 0xacu, 0);
    }
    return 0xff02;
}

static u32 p_200c7e(void)
{
    s32 i2;
    i2 = var(0x200);
    if (i2 != 0) { return 0xff02; }
    ASK(QUEUE, 0, 0x81eu, 0x8000000u);
    set_var(0x200, 1);
    return 0xff02;
}

/* Five spells in turn, along one row and back; the answer is the time to the next. */
static u32 p_200cba(u32 p1)
{
    u32 at = 0x20290cu, step = r8u(p1), wait = 0x32u;
    s32 from = 0;
    if (var(0x300) == 2u) return 0;
    if (step > 4u) {
        /* never reached in the game */
        from = 0x290c;
        wait = 0x270000u;
    } else {
        w16(at, 0x23u + step);
        w16(at + 2u, step & 1u ? 0x10u : 0xcu);
        w32(at + 12u, step & 1u ? 0xffd90000u : 0x270000u);
        if (step & 1u) from = -0x8000;
        w8(p1, step == 4u ? 0 : step + 1u);
        if (step == 4u) wait = 0x2bcu;
    }
    ASK(MISSILE, 0xf80u, at, from, 0xa007f5au);
    return wait;
}

static u32 p_200dae(s32 p1)
{
    s32 i3;
    u32 u2;
    if (p1 != 0) {
        u2 = var(0x205);
        ASK(LOOP_STOP, u2);
        u2 = 0x30541u;
        ASK(QUEUE, 0, 0x30541u, 0x240e7f00u);
    }
    i3 = ASK(FIND, 3, 0x24u, 0xeu);
    w8(i3 + 4, r8u(i3 + 4) | 8);
    i3 = ASK(FIND, 2, 0x24u, 0xeu);
    w32(i3 + 4, 0x14000);
    set_var(0x300, 2);
    return ASK(QUEUE, 0, 0x625u, 0xe010000u);
}

static u32 p_200e84(void)
{
    s32 i5;
    u32 u6;
    i5 = ASK(FIND, 3, 0x25u, 0xeu);
    w8(i5 + 4, r8u(i5 + 4) & 0xf7);
    w16(0x202922u, 0x280u);
    u6 = ASK_AT(ANIMATE, 0x202920u);
    ASK(QUEUE, 0, (u6 & 0xffu) | 0x10900);
    u6 = ASK(LOOP, 0x280043u, 0x25u, 0xeu, 0x7fu);
    return set_var(0x205, u6);
}

/* A new body in the middle of cell x, y. */
static u32 new_body(u32 x, u32 y)
{
    u32 at = nx_push(20u), it;
    nx_clear(at, 20u);
    w16(at, x);
    w16(at + 2u, y);
    it = ASK(BODY, at);
    nx_pop(20u);
    w16(it + 6u, 0xffffu);
    w16(it + 8u, 0);
    w16(it + 12u, 0);
    w32(it + 0x24u, 0);
    return it;
}

static void p_200f0a(void)
{
    u32 it;
    ASK(QUEUE, 0, 0x40540u, 0x42e7f00u);
    it = new_body(4, 0x2eu);
    w8(it + 2u, 0x20u);
    w8(it + 5u, 0x53u);
    w16(it + 10u, 0);
    w16(it + 14u, 0x14u);
    w16(it + 16u, 0x4000u);
    w32(it + 0x20u, 0xa666u);
    w32(it + 0x14u, 0);
    w32(it + 0x18u, 0x28u);
    ASK(QUEUE, 1, 0x202934u);
}

static void p_200f9e(s32 p1)
{
    s32 c1, i4;
    u32 u5;
    u5 = 0x10529u;
    c1 = r8s(p1 + 4);
    if (c1 == 0) {
        i4 = r32s(p1 + 0x14) + (s32)r16s(p1 + 0x12);
        w32(p1 + 0x14, i4);
        if (i4 < 0x55) {
            w16(p1 + 0xc, r16s(p1 + 0xc) + r16s(p1 + 0x12) * -0xc0);
            i4 = r16s(p1 + 0x12) * 0x266u;
        } else {
            i4 = r32s(p1 + 0x18) + (s32)r16s(p1 + 0x12);
            w32(p1 + 0x18, i4);
            if (0x21 < i4) {
                w32(p1 + 0x18, 0);
                i4 = 0x540u;
                ASK(QUEUE, 0, 0x540u, r16u(p1 + 0x28) << 24 | r16u(p1 + 0x2a) << 16 | 0x7f00u);
            }
            w16(p1 + 0xc, r16s(p1 + 0xc) - (int16_t)((s32)r16s(p1 + 0x12) << 9));
            i4 = r16s(p1 + 0x12) * 0xc00;
        }
        w32(p1 + 0x24, i4);
    } else {
        if (c1 == 0x01) {
            w8(p1 + 2, 0);
            ASK(QUEUE, 0, 0x10529u, 0xffff7f00u);
            u5 = 0x1cu;
            w32(ARGS + 0u, 0);
        } else {
            if (c1 != 0x02) goto L20110a;
            w8(p1 + 2, 0);
            i4 = ASK(FIND, 3, 0x1cu, 0x2eu);
            w16(i4 + 6, (r16u(i4 + 6) & -0x1000) | 0xfff);
            i4 = ASK(FIND, 2, 0x1du, 0x2eu);
            w8(i4 + 1, 0x53);
            w32(i4 + 8, 0xa000u);
            w32(i4 + 4, 0xfffec000u);
            set_var(0x301, 2);
            u5 = 6;
            w32(ARGS + 0u, 0);
            w32(ARGS + 4u, 0x10529u);
            w32(ARGS + 8u, 0xffff7f00u);
        }
        ASK0(u5);
    }
L20110a:;
    w8(p1 + 4, 0);
}

static void p_201140(void)
{
    s32 i4;
    i4 = var(0x301);
    if (i4 == 2) {
        i4 = ASK(FIND, 3, 0x1cu, 0x2eu);
        w16(i4 + 6, (r16u(i4 + 6) & -0x1000) | 0xfff);
        i4 = ASK(FIND, 2, 0x1du, 0x2eu);
        w8(i4 + 1, 0x53);
        w32(i4 + 8, 0xa000u);
        w32(i4 + 4, 0xfffec000u);
    }
}

static u32 p_2011b2(u32 p1, s32 p2)
{
    u32 pb1;
    p1 &= 0xffu; /* 002011CC: EXTU.B, item kinds above 0x7f are in the lists too */
    pb1 = 0x20297cu;
    if ((p2 != 0) && (pb1 = 0x2029c4u, p2 == 1)) { pb1 = 0x202983u; }
    for (;;) {
        if (r8u(pb1) == 0xff) { return 0; }
        if (p1 == r8u(pb1)) break;
        pb1 = pb1 + 1;
    }
    return 1;
}

static u32 p_2011ee(void)
{
    s32 i1, i2;
    i1 = var(0x202u);
    i2 = p_201468();
    if (i2 == 0) {
        if (i1 == 1) {
            set_var(0x202u, 2);
            i2 = p_20155c(0);
            return i2;
        }
    } else if (i1 == 1) { i1 = 0; } else if (i1 == 0) {
        p_201278();
        set_var(0x202u, 1);
        i2 = p_20155c(1);
        return i2;
    }
    return i1;
}

static void p_201278(void)
{
    u32 n, at = 0x2029dcu, it;
    for (n = 0; n < 6u; n++, at += 6u) {
        it = new_body(r16u(at), r16u(at + 2u));
        w8(it + 2u, 0x21u);
        w8(it + 5u, 0x54u);
        w16(it + 10u, r16u(at + 4u));
        w16(it + 14u, 0x24u);
        w16(it + 16u, r16u(at + 4u));
        w32(it + 0x20u, 0xe000u);
        w8(it + 0x18u, n);
        w16(it + 0x1au, 0x28u);
    }
    ASK(QUEUE, 0, 0x81bu, 0x11000000u);
}

static u32 p_201468(void)
{
    s32 i3;
    u32 u4, u5;
    u5 = 0;
    i3 = ASK(FIND, 5, 0x1au, 0x15u, NX_NONE, 0x20u);
    if (r8u(i3 + 4) == 0xff) { u5 = 1; } else {
        i3 = p_2011b2((s32)r8s(i3 + 4), 0);
        if (i3 == 0) { u5 = 1; }
    }
    i3 = ASK(FIND, 5, 0x1bu, 0x15u, NX_NONE, 0x20u);
    if (r8u(i3 + 4) == 0xffu) { u5 = u5 + 1; } else {
        i3 = p_2011b2((s32)r8s(i3 + 4), 1);
        if (i3 == 0) { u5 = u5 + 1; }
    }
    if (u5 < 2) {
        i3 = ASK(FIND, 5, 0x1cu, 0x15u, NX_NONE, 0x20u);
        if (r8u(i3 + 4) == 0xffu) { u5 = u5 + 1; } else {
            i3 = p_2011b2((s32)r8s(i3 + 4), 2);
            if (i3 == 0) { u5 = u5 + 1; }
        }
        if (u5 < 2) { u4 = 0; } else { u4 = 1; }
    } else { u4 = 1; }
    return u4;
}

static u32 p_20155c(s32 p1)
{
    s32 i2, i6;
    u32 b3, pi4, pi5, ps7;
    i6 = 6;
    pi4 = 0x202738u + 4u;
    pi5 = 0x202738u + 8u;
    ps7 = 0x2029dcu;
    do {
        w32(pi4, (s32)r16s(ps7));
        w32(pi5, (s32)r16s(ps7 + 2u));
        i2 = ASK(FIND, 3);
        if (p1 == 0) { b3 = r8u(i2 + 4) & 0xf7; } else { b3 = r8u(i2 + 4) | 8; }
        i6 = i6 + -1;
        w8(i2 + 4, b3);
        ps7 = ps7 + 6;
    } while (i6 != 0);
    return p1 ? (u32)(s32)(int8_t)b3 : b3;
}

static void p_2015c2(s32 p1)
{
    s32 c1, i5, i8;
    u32 u7;
    i8 = 0x202u;
    i5 = var(0x202u);
    if (!r8u(p1 + 0x18)) {
        w16(p1 + 0x1a, r16s(p1 + 0x1a) + r16s(p1 + 0x12));
        if (r16s(p1 + 0x1a) > 0x31) {
            w16(p1 + 0x1a, 0);
            ASK(QUEUE, 0, 0x543u, 0xffff7f00u);
        }
    }
    u7 = 0xffff7f00u;
    c1 = r8s(p1 + 4);
    if (c1 == 0) {
        if (i5 == 3) { w32(p1 + 0x24, 0); } else {
            i8 = r16s(p1 + 0x12) * 0x100;
            if (i5 != 1) { i8 = r16s(p1 + 0x12) * -0x100; }
            w32(p1 + 0x24, i8);
        }
        goto L2016dc;
    }
    if (c1 == 0x01) {
        w8(p1 + 2, 0);
        ASK(QUEUE, 0, 0x10529u, u7);
        set_var(i8, 3);
        u7 = 0x1cu;
        w32(ARGS + 0u, 0);
    } else {
        if (c1 != 0x02) goto L2016dc;
        if (i5 == 1) {
            nx_failed();
        }
        if (0x1e < r16u(p1 + 0xe)) {
            w16(p1 + 0xe, 2);
            goto L2016dc;
        }
        w8(p1 + 2, 0);
        set_var(i8, 0);
        i5 = 0x81bu;
        u7 = 6;
        w32(ARGS + 0u, 0);
        w32(ARGS + 4u, 0x81bu);
        w32(ARGS + 8u, 0x11010000u);
    }
    ASK0(u7);
L2016dc:;
    w8(p1 + 4, 0);
}

static u32 p_2016f2(void)
{
    s32 i2;
    i2 = var(0x303);
    if (i2 == 0) {
        ASK(QUEUE, 0, 0x837u, 0x2d000000u);
        ASK(LEAVE, 8, 0x35u, 0x2du, 0xc0u, 1);
        set_var(0x303, 1);
    }
    return SHUT;
}

static u32 p_201764(void)
{
    s32 i3;
    u32 u4;
    i3 = var(0x102);
    u4 = SHUT;
    if (i3 == 0) {
        set_var(0x102, 1);
        ASK(CREATURE, 0x2au, 0x2cu, 0x1cu, 4, 1, NX_NONE, NX_NONE, 0);
        i3 = ASK(FIND, 7, 0x2au, 0x2cu);
        ASK(CREATURE_MOVE, (u32)r8u(i3 + 2), 0x22u, 1);
        ASK(QUEUE, 0, 0xf01u);
        ASK(QUEUE, 0, 0xe05u, 0xec2c0000u);
        u4 = SHUT;
    }
    return u4;
}

static u32 p_201b20(void)
{
    set_var(0x102, 7);
    return 0;
}

static u32 p_201b30(void)
{
    ASK(CREATURE_MOVE, 0, 0x22u, 0);
    return 0;
}

static u32 p_201b50(void)
{
    s32 i38;
    s32 i3;
    u32 ps8, u4;
    i3 = var(0x203);
    u4 = SHUT;
    if (i3 == 0) {
        i3 = var(0x305);
        if (i3 == 0) {
            ASK(QUEUE, 0, 0x1200u, 0x2050000u);
            set_var(0x305, 1);
        }
        set_var(0x203, 1);
        ps8 = 0x202a00u;
        for (i38 = 0; i38 < 4; i38 = i38 + 1) {
            i3 = var((s32)r16s(ps8 + 10u));
            if (i3 != 2) {
                ASK(CREATURE, (s32)r16s(ps8), (s32)r16s(ps8 + 2u), 0x20u, 1, 1, NX_NONE, NX_NONE, 0);
                i3 = ASK(FIND, 7, (s32)r16s(ps8), (s32)r16s(ps8 + 2u));
                w16(i3 + 0x10, r16s(ps8 + 8u));
                w32(i3 + 0x30, r32(ps8 + 4));
                w16(i3 + 0xe, 1);
                ASK(CREATURE_MOVE, (u32)r8u(i3 + 2), 0x26u, 1);
            }
            ps8 = ps8 + 0xcu;
        }
        u4 = SHUT;
        if (r32(0x20283cu) != 0) {
            w32(0x20283cu, 0);
            u4 = 0;
        }
    }
    return u4;
}

static u32 p_201c98(void)
{
    s32 i3;
    i3 = var(0x203);
    if (i3 != 1) { return SHUT; }
    return set_var(0x203, 0);
}

static u32 p_201ce4(s32 p1)
{
    s32 i2;
    i2 = p_201d12(r32(p1 + 0xc));
    if (i2 == -5) {
        w8(r32s(p1 + 0xc) + 3, r8u(r32s(p1 + 0xc) + 3) | 0x40);
        w32(r32s(p1 + 0xc) + 0x20, 0x8000u);
        p_201eb0();
    }
    return i2;
}

static u32 p_201d12(s32 p1)
{
    s32 i2, i5;
    u32 ps4, u3;
    i2 = var(0x203);
    if (i2 == 0) { u3 = 0xfffffffb; } else {
        u3 = 0;
        i2 = 0;
        ps4 = 0x202a00u;
        do {
            if ((r16s(p1 + 0x28) == r16s(ps4)) && (i5 = i2, r16s(p1 + 0x2a) == r16s(ps4 + 2u))) break;
            i2 = i2 + 1;
            ps4 = ps4 + 0xcu;
            i5 = 0;
        } while (i2 < 4);
        if (i5 == 0) {
            i2 = var(0x101);
            if (i2 == 1) {
                ASK(ALCOVE, 0x29u, 0x15u, 0xfu, NX_NONE, 0);
                set_var(0x101, 2);
            }
            u3 = (u32)(i2 == 1);
            if (i2 == 3) { u3 = 2; }
            if (i2 == 2) { u3 = 0xfffffffb; }
        } else if (i5 == 1) {
            i2 = var(0x302);
            if (i2 == 1) {
                ASK(ALCOVE, 0x29u, 0x15u, 0x13u, NX_NONE, 0);
                set_var(0x302, 2);
            }
            u3 = (u32)(i2 == 1);
            if (i2 == 3) { u3 = 2; }
            if (i2 == 2) { u3 = 0xfffffffb; }
        } else if (i5 == 2) {
            i2 = var(0x201);
            if (i2 == 1) {
                ASK(ALCOVE, 0x29u, 0x15u, 0xcu, NX_NONE, 0);
                set_var(0x201, 2);
            }
            u3 = (u32)(i2 == 1);
            if (i2 == 3) { u3 = 2; }
            if (i2 == 2) { u3 = 0xfffffffb; }
        } else if (i5 == 3) {
            i2 = var(1);
            if (i2 == 3) { u3 = 2; }
            if (i2 == 1) {
                ASK(ALCOVE, 0x29u, 0x15u, 0x10u, NX_NONE, 0);
                set_var(1, 2);
                u3 = 1;
            }
            if (i2 == 2) { u3 = 0xfffffffb; }
        }
    }
    return u3;
}

static u32 p_201eb0(void)
{
    u32 pu1, u3;
    u3 = var(0x201);
    if ((((u3 == 2) && (u3 = var(0x101), u3 == 2)) && (u3 = var(0x302), u3 == 2)) && (u3 = var(1), pu1 = 0x202738u, u3 == 2)) {
        w32(pu1 + 4u, 0x825u);
        w32(pu1 + 8u, 0x14010000);
        ASK(QUEUE, 0);
        return set_var(0x203, 2);
    }
    return u3;
}

static u32 p_201f04(s32 p1)
{
    s32 i3;
    u32 u1;
    u1 = r8u(p1 + 3);
    set_var(3, r8u(p1 + 2));
    set_var(0x304, u1);
    i3 = var(0x204);
    if (i3 == 0) {
        ASK(QUEUE, 0, 0x3c1029u, 0);
        i3 = set_var(0x204, 1);
    }
    return i3;
}

static u32 p_201f50(void)
{
    s32 s4, s5;
    u32 ps2, u3;
    ps2 = ASK(FIND, 1, 0, 0);
    s4 = var(3);
    s5 = var(0x304);
    if ((r16s(ps2) == s4) && (r16s(ps2 + 2u) == s5)) {
        ASK(QUEUE, 0, 0x11ffu, 0xf050200u);
        ASK(QUEUE, 0, 0x523u, 0xffff7f00u);
        u3 = 0x50u;
    } else {
        set_var(0x204, 0);
        u3 = 0;
    }
    return u3;
}

static u32 p_202014(void)
{
    ASK(TELEPORT, 0x12u, 0x2eu, 0xc000u, NX_NONE, 0, 0);
    p_200f0a();
    return 0;
}

static u32 p_202046(void)
{
    s32 i2;
    i2 = var(0x104);
    if (i2 != 0) { return 0xff02; }
    set_var(0x104, 1);
    ASK(QUEUE, 0, 0x1200u, 0x2050000u);
    return 0xff02;
}

static u32 p_202082(void)
{
    s32 i2;
    i2 = var(4);
    if (i2 != 0) { return 0xff02; }
    set_var(4, 1);
    ASK(QUEUE, 0, 0x1200u, 0x3050000u);
    return 0xff02;
}

/* No routine: the original leaves the address of the table. */
static u32 p_200bfa(void) { return 0x00202840u; }

static void open_wall(u32 x, u32 y)
{
    u32 it = ASK(FIND, 3, x, y);
    w8(it + 4u, r8u(it + 4u) | 8u);
}

/* The visitor in the hall: what it does next, one step at a time. */
static u32 p_201842(u32 p1)
{
    enum { STEP = 0x102 };
    u32 it, who = p1 + 12u;
    if (r32(p1 + 4u) == 1u) return NX_NONE;
    switch (var(STEP)) {
    case 1: /* the party has come to the middle */
        it = ASK(FIND, 1, 0, 0);
        if (r16s(it) != 44 || r16s(it + 2u) != 44) return NX_NONE;
        it = r32(who);
        w16(it + 8u, 0x4000u);
        w16(it + 10u, 0x100u);
        w8(it + 3u, r8u(it + 3u) | 2u);
        set_var(STEP, 2);
        return NX_NONE;
    case 2: /* the original tests a bit of the address, which is never set */
        if (p1 & 2u) return NX_NONE;
        set_var(STEP, 3);
        return 5;
    case 3:
        ASK(MESSAGE, 56);
        set_var(STEP, 4);
        return 5;
    case 4: /* until the message is gone */
        if (ASK(FIND, 8, 0, 0)) return 5;
        set_var(STEP, 5);
        ASK(QUEUE, 0, 0xf00u);
        ASK(QUEUE, 0, 0x1200u, 0x3050000u);
        return (u32)-4;
    case 5:
        if (r32(p1 + 4u)) return NX_NONE;
        ASK(QUEUE, 0, 0xf01u);
        ASK(QUEUE, 0, 0xb40401u);
        ASK(TELEPORT, 42, 44, 0x4000u, NX_NONE, r32(who), 0xf0u);
        ASK(TELEPORT, 44, 44, 0xc000u, NX_NONE, 0, 0xf0u);
        set_var(STEP, 6);
        ASK(QUEUE, 0, 0x12c0408u);
        ASK(QUEUE, 0, 0x1681023u, 0);
        return (u32)-3;
    case 6: return 0;
    case 7:
        ASK(MESSAGE, 58);
        set_var(STEP, 8);
        return 0;
    case 8:
        if (ASK(FIND, 8, 0, 0)) return 0;
        it = r32(who);
        w8(it + 3u, 1);
        w32(it + 24u, 0x70000u);
        w32(it + 28u, 0x666u);
        w16(it + 18u, 0x8000u);
        set_var(STEP, 9);
        open_wall(38, 44);
        open_wall(38, 45);
        return 2;
    case 9:
        it = r32(who);
        if (r8u(it + 3u) & 1u) return 2;
        w8(it + 3u, r8u(it + 3u) | 64u);
        ASK(QUEUE, 0, 0xf00u);
        set_var(STEP, 10);
        return (u32)-5;
    default: return NX_NONE;
    }
}

static const Routine k_routines[] = {
    {0x00200bfa, (Any)p_200bfa, 0}, {0x00201842, (Any)p_201842, 1},
    {0x00200054, (Any)p_200054, 1}, {0x00200504, (Any)p_200504, 0}, {0x0020057e, (Any)p_20057e, 1}, {0x002005c0, (Any)p_2005c0, 1},
    {0x002005e6, (Any)p_2005e6, 1}, {0x0020062c, (Any)p_20062c, 0}, {0x00200690, (Any)p_200690, 0}, {0x002006cc, (Any)p_2006cc, 0},
    {0x00200712, (Any)p_200712, 0}, {0x00200770, (Any)p_200770, 0}, {0x002007ea, (Any)p_2007ea, 0}, {0x00200848, (Any)p_200848, 0},
    {0x00200866, (Any)p_200866, 1}, {0x002008a8, (Any)p_2008a8, 1}, {0x002008fc, (Any)p_2008fc, 1}, {0x00200950, (Any)p_200950, 1},
    {0x002009b8, (Any)p_2009b8, 1}, {0x00200a0c, (Any)p_200a0c, 0}, {0x00200a18, (Any)p_200a18, 0}, {0x00200a24, (Any)p_200a24, 0},
    {0x00200a30, (Any)p_200a30, 1}, {0x00200ac0, (Any)p_200ac0, 0}, {0x00200b42, (Any)p_200b42, 0}, {0x00200baa, (Any)p_200baa, 0},
    {0x00200bd2, (Any)p_200bd2, 0}, {0x00200c20, (Any)p_200c20, 0}, {0x00200c7e, (Any)p_200c7e, 0}, {0x00200cba, (Any)p_200cba, 1},
    {0x00200dae, (Any)p_200dae, 1}, {0x00200e84, (Any)p_200e84, 0}, {0x00200f0a, (Any)p_200f0a, 0}, {0x00200f9e, (Any)p_200f9e, 1},
    {0x00201140, (Any)p_201140, 0}, {0x002011b2, (Any)p_2011b2, 2}, {0x002011ee, (Any)p_2011ee, 0}, {0x00201278, (Any)p_201278, 0},
    {0x00201468, (Any)p_201468, 0}, {0x0020155c, (Any)p_20155c, 1}, {0x002015c2, (Any)p_2015c2, 1}, {0x002016f2, (Any)p_2016f2, 0},
    {0x00201764, (Any)p_201764, 0}, {0x00201b20, (Any)p_201b20, 0}, {0x00201b30, (Any)p_201b30, 0}, {0x00201b50, (Any)p_201b50, 0},
    {0x00201c98, (Any)p_201c98, 0}, {0x00201ce4, (Any)p_201ce4, 1}, {0x00201d12, (Any)p_201d12, 1}, {0x00201eb0, (Any)p_201eb0, 0},
    {0x00201f04, (Any)p_201f04, 1}, {0x00201f50, (Any)p_201f50, 0}, {0x00202014, (Any)p_202014, 0}, {0x00202046, (Any)p_202046, 0},
    {0x00202082, (Any)p_202082, 0},
};
const NxProgram nx_program_08 = {0x00202734, 0x00202840, 45, k_routines, sizeof k_routines / sizeof k_routines[0]};
