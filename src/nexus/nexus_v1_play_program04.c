#include "nexus_v1_play_program.h"

enum { ARGS = 0x0020186c, STORE = 0x00201860, COUNT = 0x00201864, CODE = 0x0020196c, FAULT = 0x00201868 };
#include "nexus_v1_play_program.inc"

static u32 p_200d8c(u32 p1);
static void p_200e4e(s32 p1);
static u32 p_200ee4(s32 p1);
static u32 p_201044(s32 p1, s32 p2);
static void p_201114(s32 p1);
static void p_20117c(s32 p1, u32 p2);
static u32 p_201184(s32 p1);
static u32 p_20118e(s32 p1, s32 p2);

static u32 p_200054(u32 p1)
{
    s32 i13, i7, i8;
    u32 b1, pu11, pu12, pu2, u10;
    pu11 = 0x2017e0u;
    i7 = r32s(p1);
    if (i7 == 0) {
        vars_init(0x20, 0x2017e0u);
        set_var(0x302, 0xff);
        p_200d8c(0);
        p_200d8c(1);
        p_200d8c(2);
        p_200d8c(3);
        p_200d8c(4);
        p_200d8c(5);
        p_200d8c(6);
        p_200d8c(7);
        pu11 = 0x20186cu;
        ASK(NODE, 0x16u);
        ASK(NODE, 0x10u);
        ASK(NODE, 0);
        ASK(NODE, 0x1fu);
        pu2 = 0x201874u;
        pu12 = 0x201870u;
        w32(0x201880u, -1);
        w32(0x201884u, 0xffffffff);
        w32(ARGS + 0u, 0xfu);
        w32(ARGS + 4u, 7);
        w32(ARGS + 8u, 0x16u);
        w32(ARGS + 12u, 1);
        w32(ARGS + 16u, 2);
        w32(ARGS + 28u, 0);
        ASK0(CREATURE);
        ASK(CREATURE, 0x1fu, 0x34u, 0x16u, 1, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x2eu, 0x1cu, 0, 4, 1, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x2eu, 0x26u, 0, 4, 1, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x13u, 0x1fu, 0x10u, 2, 4, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x30u, 0x35u, 0x10u, 2, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x2cu, 0x14u, 0x10u, 2, 0, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x25u, 0x1cu, 0, 4, 1, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0xcu, 0x2cu, 0, 4, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x35u, 8, 0, 4, 1, NX_NONE, NX_NONE, 6);
        ASK(CREATURE, 0x33u, 0x2au, 0x1fu, 8, 1, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 3, 5, 0x16u, 1, 1, 0xb9u, 0, 0);
        ASK(CREATURE, 0x36u, 0x13u, 0x16u, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x3du, 0xeu, 0x16u, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x2eu, 0x11u, 0x10u, 2, 0, NX_NONE, NX_NONE, 0);
    } else if (i7 == 1) {
        vars_init(0x20, 0x2017e0u);
        pu12 = r32s(p1 + 4u);
        i7 = 4;
        while (pu2 = 0x20186cu, b1 = i7 != 0, i7 = i7 + -1, b1) {
            u10 = r32(pu12);
            pu12 = pu12 + 4;
            w32(pu11, u10);
            pu11 = pu11 + 4;
        }
        w32(ARGS + 0u, 0x16u);
        ASK_AT(NODE, pu2);
        w32(pu2, 0x10);
        ASK_AT(NODE, pu2);
        w32(pu2, 0);
        ASK_AT(NODE, pu2);
        w32(pu2, 0x1f);
        ASK_AT(NODE, pu2);
        i7 = 0;
        do {
            i8 = p_201184(i7);
            if (i8 == 1) { p_200d8c(i7); } else {
                p_20117c(i7, 5);
                p_201114(i7);
            }
            i13 = i7 + 1;
            i8 = p_201184(i13);
            if (i8 == 1) { p_200d8c(i13); } else {
                p_20117c(i13, 5);
                p_201114(i13);
            }
            i13 = i7 + 2;
            i8 = p_201184(i13);
            if (i8 == 1) { p_200d8c(i13); } else {
                p_20117c(i13, 5);
                p_201114(i13);
            }
            i13 = i7 + 3;
            i8 = p_201184(i13);
            if (i8 == 1) { p_200d8c(i13); } else {
                p_20117c(i13, 5);
                p_201114(i13);
            }
            i7 = i7 + 4;
        } while (i7 < 8);
    } else if (i7 == 2) {
        w32(p1 + 4u, (s32)0x2017e0u);
        w32(p1 + 8u, 4);
    }
    return 0;
}

static u32 p_20047e(void)
{
    s32 i1;
    i1 = p_201184(0);
    if (i1 != 1) { return SHUT; }
    p_20117c(0, 2);
    return 0;
}

static u32 p_20049e(void)
{
    s32 i1;
    i1 = p_201184(1);
    if (i1 != 1) { return SHUT; }
    p_20117c(1, 2);
    return 0;
}

static u32 p_2004be(void)
{
    s32 i1;
    i1 = p_201184(2);
    if (i1 != 1) { return SHUT; }
    p_20117c(2, 2); /* CHECK 20117c wants 2 */
    return 0;
}

static u32 p_2004e8(s32 p1)
{
    s32 i4, i9;
    u32 u6, u7, u8;
    u7 = 0x201382u;
    u8 = (u32)r8u(p1 + 2);
    u6 = (u32)r8u(p1 + 3);
    i9 = 0;
    i4 = var(0x202);
    if (i4 == 0) {
        i4 = ASK(CHANGE_ITEM, u8, u6, 0xb9u, 0x12u, 0);
        if (i4 != 0) {
            set_var(0x202, 1);
            i9 = 1;
        }
    }
    i4 = var(0x102);
    if (i4 == 0) {
        i4 = ASK(CHANGE_ITEM, u8, u6, 0xb8u, 0x4cu, 0);
        if (i4 != 0) {
            set_var(0x102, 1);
            i9 = i9 + 1;
        }
    }
    i4 = var(2);
    if (i4 == 0) {
        i4 = ASK(CHANGE_ITEM, u8, u6, 0xb7u, 0xf2u, 0);
        if (i4 != 0) {
            set_var(2, 1);
            i9 = i9 + 1;
        }
    }
    if (i9 != 0) {
        u7 = 0x28u;
        i4 = 0x3au;
        ASK(QUEUE, 0, 0xa0525u, 0x283a7f00u);
        goto L200630;
    }
    i4 = r32(0x2019e0u);
    if (i4 == 0) {
        u7 = 0x29u;
        i4 = 0x3au;
    } else {
        if (i4 == 1) { u7 = 0x29; } else {
            if (i4 != 2) {
                i4 = 0;
                goto L200600;
            }
            u7 = 0x28u;
        }
        i4 = 0x3bu;
    }
L200600:;
    ASK(QUEUE, 0, 0xa0518u, (u7 << 0x18) | (i4 << 0x10) | 0x7f00u);
    i9 = r32(0x2019e0u);
    w32(0x2019e0u, i9 + 1);
    if (2 < i9 + 1) { w32(0x2019e0u, 0); }
L200630:;
    u7 = u7 | 0x10a00;
    ASK(QUEUE, 0, u7, (i4 << 0x18) | (u8 << 0x10) | (u6 << 8));
    return 0x4203;
}

static u32 p_200660(void)
{
    s32 i2;
    u32 u3;
    u3 = SHUT;
    /* The original also tests a byte of its own return address here, which always passes. */
    if ((i2 = ASK0(HAND), u3 = SHUT, i2 == 0xb0)) {
        i2 = 0x637u;
        ASK(QUEUE, 0, 0x637u, 0x31010000u);
        ASK(SET_HAND, NX_NONE, 0);
        u3 = 0;
    }
    return u3;
}

static u32 p_2006c8(void)
{
    u32 pi5, pu4;
    pi5 = 0x20186cu + 4u;
    pu4 = 0x20186cu + 8u;
    w32(pi5, 0x835u);
    w32(pu4, 0x7010000u);
    ASK(QUEUE, 0);
    w32(pi5, 0x1e0833);
    w32(pu4, 0x7010000u);
    ASK(QUEUE, 0);
    w32(pi5, 0x701);
    w32(pu4, 0x3707ffffu);
    ASK(QUEUE, 0);
    w32(pi5, 1);
    w32(pu4, 0x16);
    w32(ARGS + 0u, 0x35u);
    w32(ARGS + 12u, 1);
    w32(ARGS + 16u, 2);
    w32(ARGS + 20u, NX_NONE);
    w32(ARGS + 24u, NX_NONE);
    w32(ARGS + 28u, 0);
    ASK0(CREATURE);
    return 0;
}

static u32 p_20077c(void)
{
    ASK(QUEUE, 0, 0x141200u, 0x3050000u);
    ASK(TELEPORT, 0x28u, 0x27u, 0, 1, 0, 0);
    return 0;
}

static u32 p_2007d6(u32 p1) { return say(p1, 0x19u); }
static u32 p_2007fc(u32 p1) { return say(p1, 0x1au); }
static u32 p_200822(u32 p1) { return say(p1, 0x1bu); }
static u32 p_200848(u32 p1) { return say(p1, 0x1eu); }
static u32 p_20086e(u32 p1) { return say(p1, 0x1cu); }
static u32 p_200894(u32 p1) { return say(p1, 0x18u); }

static u32 p_2008d0(void)
{
    ASK(QUEUE, 0, 0x832u, 0x21020000u);
    ASK(QUEUE, 0, 0x82au, 0x21020000u);
    return 0;
}

static u32 p_20091c(void)
{
    s32 i3, i4;
    u32 ps5, u6;
    i3 = ASK(IS_DOWN, 1, 0x16u, 0x1fu, NX_NONE);
    u6 = 0xff02u;
    if (i3 == 0) {
        i4 = var(0x302u);
        i3 = 0x780817u;
        if (i4 != 0xff) {
            ASK(CANCEL, i4, 0x780817u, 0x1e000000u);
        }
        ps5 = ASK(FIND, 1, 0, 0);
        i3 = 0x780817u;
        if ((r16s(ps5) == 0x17) && (r16s(ps5 + 2u) == 0x19)) {
            ASK(QUEUE, 0, 0x817u, 0x1e010000u);
            i3 = 0xffu;
        } else {
            i3 = ASK(QUEUE, 0, 0x780817u, 0x1e000000u);
        }
        set_var(0x302u, i3);
        u6 = 0;
    }
    return u6;
}

static u32 p_2009c6(void)
{
    s32 i2;
    i2 = ASK(IS_DOWN, 1, 0x16u, 0x1fu, NX_NONE);
    if (i2 == 0) {
        ASK(TELEPORT, 0x17u, 0x1du, 0, 1, 0, 0);
    }
    return 0;
}

static u32 p_200a3c(s32 p1)
{
    s32 i2;
    if (!PRESSED(p1)) { return SHUT; }
    i2 = var(0x302);
    if (i2 != 0xff) {
        ASK(CANCEL, i2, 0x780817u, 0x1e000000u);
    }
    ASK(QUEUE, 0, 0x817u, 0x1e010000u);
    return 0;
}

static u32 p_200a90(void)
{
    s32 i3;
    u32 u4;
    i3 = var(0x303);
    u4 = 0xff02u;
    if (i3 == 0) {
        ASK(QUEUE, 0, 0x141200u, 0x5060000u);
        ASK(QUEUE, 0, 0x82au, 0x21000000u);
        set_var(0x303, 1);
        u4 = 0;
    }
    return u4;
}

static u32 p_200af6(void)
{
    ASK(LEAVE, 3, 0x2fu, 0x25u, 0x40u, 0);
    return SHUT;
}

static u32 p_200b1e(void)
{
    ASK(LEAVE, 5, 0x20u, 0x19u, 0x80u, 0);
    return SHUT;
}

static u32 p_200b80(s32 p1)
{
    s32 i5, i6, i7, s2, s4, s8;
    u32 u3;
    i5 = r32s(p1 + 0xc);
    s8 = r16s(i5 + 0x16);
    if (7 < r32s(p1 + 8)) { w32(p1 + 8, 7); }
    s4 = 0xffff8000u;
    s8 = (int16_t)(s8 + 0x4000);
    i6 = (s32)s8;
    s2 = (int16_t)(r16s(p1 + 0x16) * (int16_t)r32(p1 + 8));
    i7 = (s32)s2;
    if (i7 < 1) {
        if ((r16s(p1 + 0x10) <= i6) && (i7 + i6 < (s32)r16s(p1 + 0x10))) { p_200ee4(p1); }
        if ((r16s(p1 + 0x12) <= i6) && (i7 + i6 < (s32)r16s(p1 + 0x12))) { p_201044(p1, 0xffffffff); }
        if ((s32)r16s(p1 + 0x14) < i6 + i7) {
            s8 = (int16_t)(s8 + s2);
            if (s8 < 0x4000) { s4 = r16s(p1 + 0x16) + (int16_t)r32(p1 + 8) * 3; } else { s4 = r16s(p1 + 0x16) + (int16_t)r32(p1 + 8) * -3; }
            w16(p1 + 0x16, s4);
            if (-0x41 < r16s(p1 + 0x16)) { w16(p1 + 0x16, 0xffc0); }
            goto L200d2a;
        }
        s8 = r16s(p1 + 0x14);
        i6 = p_201184((s32)r16s(p1 + 0x1a));
        if (i6 == 3) {
            p_200e4e((s32)r16s(p1 + 0x1a));
            w16(i5 + 0x16, s8 - 0x4000u);
            return 1;
        }
        if (i6 == 2) {
            w16(p1 + 0x14, 0x4000u);
            p_20117c((s32)r16s(p1 + 0x1a), 3);
            u3 = 2;
        } else {
            w16(p1 + 0x14, s4 - r16s(p1 + 0x14));
            u3 = 0x40u;
        }
        w16(p1 + 0x16, u3);
    } else {
        if ((i6 <= r16s(p1 + 0x10)) && ((s32)r16s(p1 + 0x10) < i7 + i6)) { p_200ee4(p1); }
        if ((i6 <= r16s(p1 + 0x12)) && ((s32)r16s(p1 + 0x12) < i7 + i6)) { p_201044(p1, 1); }
        if (i6 + i7 < (s32)r16s(p1 + 0x14)) {
            s8 = (int16_t)(s8 + s2);
            if (s8 < 0x4000) { s4 = r16s(p1 + 0x16) + (int16_t)r32(p1 + 8) * 3; } else { s4 = r16s(p1 + 0x16) + (int16_t)r32(p1 + 8) * -3; }
            w16(p1 + 0x16, s4);
            if (r16s(p1 + 0x16) < 0x41) { w16(p1 + 0x16, 0x40); }
            goto L200d2a;
        }
        s8 = r16s(p1 + 0x14);
        i6 = p_201184((s32)r16s(p1 + 0x1a));
        if (i6 == 3) {
            p_200e4e((s32)r16s(p1 + 0x1a));
            w16(i5 + 0x16, s8 - 0x4000u);
            return 1;
        }
        if (i6 == 2) {
            w16(p1 + 0x14, 0x4000u);
            p_20117c((s32)r16s(p1 + 0x1a), 3);
            u3 = 0xfffeu;
        } else {
            w16(p1 + 0x14, s4 - r16s(p1 + 0x14));
            u3 = 0xffc0u;
        }
        w16(p1 + 0x16, u3);
    }
    w16(p1 + 0x10, s4 - r16s(p1 + 0x10));
    w16(p1 + 0x12, s4 - r16s(p1 + 0x12));
L200d2a:;
    w16(i5 + 0x16, s8 - 0x4000u);
    return 0;
}

static u32 p_200d48(s32 p1)
{
    s32 i3;
    u32 u2;
    u2 = p_20118e((s32)r16s(p1 + 4), (s32)r16s(p1 + 6));
    p_20117c(u2, 5);
    i3 = ASK(FIND, 3, (s32)r16s(p1 + 4), (s32)r16s(p1 + 6));
    w8(i3 + 4, r8u(i3 + 4) | 8);
    return (u32)r8s(i3 + 4);
}

static u32 p_200d8c(u32 p1)
{
    s32 i5, i6;
    u32 u4;
    i5 = p1 * 0x10 + 0x201b64u;
    i6 = r32s(i5 + 8);
    w16(i6 + 0x16, 0x100);
    w16(i6 + 0x10, -0x1800);
    w16(i6 + 0x12, -r16s(i6 + 0x10));
    w16(i6 + 0x14, 0x2800);
    w8(i6 + 1, 0x19);
    w16(i6 + 0x1a, (int16_t)p1);
    if ((p1 & 1) != 0) {
        w16(i6 + 0x16, -r16s(i6 + 0x16));
        w16(i6 + 0x10, -r16s(i6 + 0x10));
        w16(i6 + 0x12, -r16s(i6 + 0x12));
        w16(i6 + 0x14, -r16s(i6 + 0x14));
    }
    w16(i6 + 0x10, r16s(i6 + 0x10) + 0x4000);
    w16(i6 + 0x12, r16s(i6 + 0x12) + 0x4000u);
    w16(i6 + 0x14, r16s(i6 + 0x14) + 0x4000u);
    w16(i6 + 0x18, r16u(i5 + 6));
    i5 = ASK(FIND, 3, (s32)r16s(i6 + 4), (s32)r16s(i6 + 6));
    w8(i5 + 4, r8u(i5 + 4) | 8);
    u4 = ASK_AT(ANIMATE, i6);
    ASK(QUEUE, 0, (0xff & u4) | 0x10900u);
    p_20117c(p1, 1);
    return u4;
}

static void p_200e4e(s32 p1)
{
    s32 i4;
    u32 u3;
    i4 = r32s(p1 * 0x10 + 0x201b64u + 0xc);
    w16(i4 + 2, 0x100);
    w16(i4 + 10, 4);
    w8(i4 + 1, 0x1a);
    u3 = ASK_AT(ANIMATE, i4);
    ASK(QUEUE, 0, (u3 & 0xff) | 0x20900u);
    ASK(LOOP, 0x280041u, (s32)r16s(i4 + 4), (s32)r16s(i4 + 6), 0x67fu);
}

static u32 p_200ee4(s32 p1)
{
    s32 i3, s1;
    u32 pi7, ps4, pu6;
    pi7 = 0x20186cu + 4u;
    pu6 = 0x20186cu + 8u;
    w32(pi7, 0x50540u);
    w32(pu6, ((s32)r16s(p1 + 4) << 0x18) | ((s32)r16s(p1 + 6) << 0x10) | 0x7f00u);
    ASK(QUEUE, 0);
    w32(pi7, (s32)r16s(p1 + 4));
    w32(pu6, (s32)r16s(p1 + 6));
    i3 = ASK(FIND, 3);
    w8(i3 + 4, r8u(i3 + 4) & 0xf7);
    w32(pi7, 0);
    w32(pu6, 0);
    ps4 = ASK(FIND, 1);
    if ((r16s(ps4) == r16s(p1 + 4)) && (r16s(ps4 + 2u) == r16s(p1 + 6))) {
        ASK(PARTY, 0x28u, 0x80u, 1);
        ASK(QUEUE, 0, 0x10503u, ((s32)r16s(ps4) << 0x18) | ((s32)r16s(ps4 + 2u) << 0x10) | 0x7f00);
        i3 = 0xe04u;
        if (r16s(p1 + 0x18) == 0) {
            if (r32s(ps4 + 0xcu) < 0) {
                s1 = r16s(p1 + 4);
                i3 = r16s(p1 + 6) + -1;
                w32(ARGS + 0u, 0);
                w32(ARGS + 4u, 0xe04u);
            } else {
                s1 = r16s(p1 + 4);
                i3 = r16s(p1 + 6) + 1;
                w32(ARGS + 0u, 0);
                w32(ARGS + 4u, 0xe04u);
            }
            w32(ARGS + 8u, ((s32)s1 << 0x18) | (i3 << 0x10));
            ASK0(QUEUE);
        } else {
            if (r32s(ps4 + 8) < 0) {
                i3 = r16s(p1 + 4) + -1;
                w32(ARGS + 0u, 0);
                w32(ARGS + 4u, 0xe04u);
            } else {
                i3 = r16s(p1 + 4) + 1;
                w32(ARGS + 0u, 0);
                w32(ARGS + 4u, 0xe04u);
            }
            w32(ARGS + 8u, (i3 << 0x18) | ((s32)r16s(p1 + 6) << 0x10));
            ASK0(QUEUE);
        }
    }
    return ps4;
}

static u32 p_201044(s32 p1, s32 p2)
{
    s32 i3, s4, s5;
    u32 ps2;
    ps2 = ASK(FIND, 1, 0, 0);
    if (r16s(p1 + 0x18) == 0) {
        s5 = r16s(p1 + 6);
        s4 = r16s(p1 + 4) - p2;
    } else {
        s4 = r16s(p1 + 4);
        s5 = r16s(p1 + 6) - p2;
    }
    if ((r16s(ps2) == s4) && (r16s(ps2 + 2u) == s5)) {
        ASK(PARTY, 0x28u, 0x80u, 1);
        ASK(QUEUE, 0, 0x10503u, ((s32)r16s(ps2) << 0x18) | ((s32)r16s(ps2 + 2u) << 0x10) | 0x7f00);
    }
    i3 = ASK(FIND, 3, (s32)r16s(p1 + 4), (s32)r16s(p1 + 6));
    w8(i3 + 4, r8u(i3 + 4) | 8);
    return i3;
}

static void p_201114(s32 p1)
{
    s32 i2;
    u32 ps3;
    ps3 = (p1 * 0x10 + 0x201b64u);
    i2 = ASK(FIND, 2, (s32)r16s(ps3), (s32)r16s(ps3 + 2u));
    w32(i2 + 8, r32s(i2 + 8) + 0x10000);
    i2 = ASK(FIND, 3, (s32)r16s(ps3), (s32)r16s(ps3 + 2u));
    w8(i2 + 4, r8u(i2 + 4) | 8);
}

static void p_20117c(s32 p1, u32 p2) { w8(p1 + 0x2017e0u, p2); }

static u32 p_201184(s32 p1) { return r8u(p1 + 0x2017e0u); }

static u32 p_20118e(s32 p1, s32 p2)
{
    s32 i2;
    u32 ps1;
    i2 = 0;
    ps1 = 0x201b64u;
    while ((r16s(ps1) != p1 || (r16s(ps1 + 2u) != p2))) {
        i2 = i2 + 1;
        ps1 = ps1 + 0x10u;
        if (7 < i2) { return 0; }
    }
    return i2;
}

static u32 p_2011d2(void)
{
    s32 i3;
    i3 = var(0x203);
    if (i3 != 0) { return 0xff02; }
    ASK(QUEUE, 0, 0x141200u, 0x2060000u);
    set_var(0x203, 1);
    return 0xff02;
}

static const Routine k_routines[] = {
    {0x00200054, (Any)p_200054, 1}, {0x0020047e, (Any)p_20047e, 0}, {0x0020049e, (Any)p_20049e, 0}, {0x002004be, (Any)p_2004be, 0},
    {0x002004e8, (Any)p_2004e8, 1}, {0x00200660, (Any)p_200660, 0}, {0x002006c8, (Any)p_2006c8, 0}, {0x0020077c, (Any)p_20077c, 0},
    {0x002007d6, (Any)p_2007d6, 1}, {0x002007fc, (Any)p_2007fc, 1}, {0x00200822, (Any)p_200822, 1}, {0x00200848, (Any)p_200848, 1},
    {0x0020086e, (Any)p_20086e, 1}, {0x00200894, (Any)p_200894, 1}, {0x002008d0, (Any)p_2008d0, 0}, {0x0020091c, (Any)p_20091c, 0},
    {0x002009c6, (Any)p_2009c6, 0}, {0x00200a3c, (Any)p_200a3c, 1}, {0x00200a90, (Any)p_200a90, 0}, {0x00200af6, (Any)p_200af6, 0},
    {0x00200b1e, (Any)p_200b1e, 0}, {0x00200b80, (Any)p_200b80, 1}, {0x00200d48, (Any)p_200d48, 1}, {0x00200d8c, (Any)p_200d8c, 1},
    {0x00200e4e, (Any)p_200e4e, 1}, {0x00200ee4, (Any)p_200ee4, 1}, {0x00201044, (Any)p_201044, 2}, {0x00201114, (Any)p_201114, 1},
    {0x0020117c, (Any)p_20117c, 2}, {0x00201184, (Any)p_201184, 1}, {0x0020118e, (Any)p_20118e, 2}, {0x002011d2, (Any)p_2011d2, 0},
};
/* The original table has 30 entries; the last one is not a routine. */
const NxProgram nx_program_04 = {0x00201868, 0x00201970, 29, k_routines, sizeof k_routines / sizeof k_routines[0]};
