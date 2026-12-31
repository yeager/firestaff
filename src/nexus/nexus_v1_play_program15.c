#include "nexus_v1_play_program.h"

enum { ARGS = 0x00202950, STORE = 0x00202944, COUNT = 0x00202948, CODE = 0x00202a50, FAULT = 0x0020294c };
#include "nexus_v1_play_program.inc"

static void p_200e1e(void);
static u32 p_201200(s32 p1, s32 p2, u32 strength);
static void p_2012dc(void);
static void p_201552(s32 p1);
static void p_201926(s32 p1);
static void p_201ad0(void);
static void p_201d50(s32 p1, s32 p2);

static u32 p_200054(u32 p1)
{
    s32 i3;
    u32 b1, pu7, pu8, u4;
    pu8 = 0x202738u;
    i3 = r32s(p1);
    if (i3 == 0) {
        vars_init(0x20, 0x202738u);
        p_2012dc();
        i3 = ASK(FIND, 3, 0x10u, 0x2bu);
        w8(i3 + 4, r8u(i3 + 4) | 8);
        ASK(QUEUE, 0, 0xa1016u, 0);
        ASK(NODE, 8);
        ASK(NODE, 0x1du);
        pu8 = 0x20295cu;
        pu7 = 0x202960u;
        ASK(CREATURE, 0xeu, 0x21u, 8, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x19u, 0x1bu, 8, 1, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x2du, 0x1du, 8, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x29u, 8, 0x1du, 2, 1, NX_NONE, NX_NONE, 0x18u);
        u4 = ASK(LOOP, 0xd20041u, 0x29u, 0x13u, 0x7fu);
        set_var(0x204, u4);
        u4 = ASK(LOOP, 0xdc0041u, 0x29u, 0xfu, 0x7fu);
        set_var(0x104, u4);
        u4 = ASK(LOOP, 0xe60041u, 0x25u, 0xfu, 0x7fu);
        set_var(4, u4);
        u4 = ASK(LOOP, 0xf00041u, 0x2du, 0xfu, 0x7fu);
        set_var(0x305, u4);
    } else if (i3 == 1) {
        vars_init(0x20, 0x202738u);
        pu7 = r32s(p1 + 4u);
        i3 = 6;
        while (b1 = i3 != 0, i3 = i3 + -1, b1) {
            u4 = r32(pu7);
            pu7 = pu7 + 4;
            w32(pu8, u4);
            pu8 = pu8 + 4;
        }
        i3 = var(0x302);
        if (i3 != 0) { p_200e1e(); }
        i3 = var(0x304);
        if (i3 == 0) {
            i3 = ASK(FIND, 3, 0x10u, 0x2bu);
            w8(i3 + 4, r8u(i3 + 4) | 8);
        } else { p_201ad0(); }
        set_var(3, 0);
        i3 = var(2);
        if (i3 == 0) {
            u4 = ASK(LOOP, 0xd20041u, 0x29u, 0x13u, 0x7fu);
            set_var(0x204, u4);
        } else { p_201926(0); }
        i3 = var(0x303);
        if (i3 == 0) {
            u4 = ASK(LOOP, 0xdc0041u, 0x29u, 0xfu, 0x7fu);
            set_var(0x104, u4);
        } else { p_201926(1); }
        i3 = var(0x203);
        if (i3 == 0) {
            u4 = ASK(LOOP, 0xe60041u, 0x25u, 0xfu, 0x7fu);
            set_var(4, u4);
        } else { p_201926(2); }
        i3 = var(0x103);
        if (i3 == 0) {
            u4 = ASK(LOOP, 0xf00041u, 0x2du, 0xfu, 0x7fu);
            set_var(0x305, u4);
        } else { p_201926(3); }
        u4 = 0x21022u;
        ASK(QUEUE, 0, 0x21022u, 0);
        ASK(NODE, 8);
        ASK(NODE, 0x1du);
    } else if (i3 == 2) {
        w32(p1 + 4u, (s32)0x202738u);
        w32(p1 + 8u, 6);
    }
    return 0;
}

static u32 p_2003e4(void)
{
    s32 i3;
    i3 = var(0x300);
    if (i3 != 0) { return 0xff02; }
    ASK(QUEUE, 0, 0xf1019u, 0);
    set_var(0x300, 1);
    return 0;
}

static u32 p_200420(s32 p1)
{
    s32 i3;
    u32 u4, u5;
    i3 = var(0x200);
    if ((i3 == 0) && (r8u(p1 + 4) != 0xbf)) {
        i3 = 0x513u;
        ASK(QUEUE, 0, 0x513u, 0xffff7f00u);
        u4 = ASK(IS_DOWN, 1, 0x14u, 7, NX_NONE);
        u5 = ASK(IS_DOWN, 1, 0x14u, 5, NX_NONE);
        if ((u4 & u5) == 0) {
            i3 = 0x814u;
            ASK(QUEUE, 0, 0x814u, 0x6000000u);
        }
        set_var(0x200, 1);
        i3 = 0x1200u;
        ASK(QUEUE, 0, 0x1200u, 0x3050000u);
    }
    return 0;
}

static u32 p_20050e(void)
{
    s32 i2;
    u32 u3;
    i2 = var(0x100);
    u3 = 0xff02u;
    if (i2 == 0) {
        i2 = 0x822u;
        ASK(QUEUE, 0, 0x822u, 0x1f010000u);
        ASK(QUEUE, 0, 0x1e101au, 0);
        set_var(0x100, 1);
        u3 = 0;
    }
    return u3;
}

static u32 p_2005a8(u32 p1)
{
    u32 u2;
    w8(p1, r8u(p1) + 1);
    if (r8u(p1) < 0xf) {
        ASK(QUEUE, 0, 0x511u, 0xffff6400u);
        u2 = 0x1eu;
    } else {
        ASK(QUEUE, 0, 0x822u, 0x1f000000u);
        set_var(0x100, 0);
        u2 = 0;
    }
    return u2;
}

static u32 p_200600(void)
{
    s32 i2;
    u32 u3;
    i2 = var(0);
    u3 = 0xff02u;
    if (i2 == 0) {
        i2 = 0x822u;
        ASK(QUEUE, 0, 0x822u, 0x1d010000u);
        ASK(QUEUE, 0, 0x12c101bu, 0);
        set_var(0, 1);
        u3 = 0;
    }
    return u3;
}

static u32 p_2006e8(void)
{
    s32 i2;
    u32 u3;
    i2 = var(0x301);
    u3 = 0xff02u;
    if (i2 == 0) {
        i2 = 0x822u;
        ASK(QUEUE, 0, 0x822u, 0x21010000u);
        ASK(QUEUE, 0, 0x1e101cu, 0);
        set_var(0x301, 1);
        u3 = 0;
    }
    return u3;
}

static u32 p_20074c(u32 p1)
{
    u32 u2;
    w8(p1, r8u(p1) + 1);
    if (r8u(p1) < 0x15) {
        ASK(QUEUE, 0, 0x511u, 0xffff6400u);
        u2 = 0x1eu;
    } else {
        ASK(QUEUE, 0, 0x822u, 0x21000000u);
        set_var(0x301, 0);
        u2 = 0;
    }
    return u2;
}

static u32 p_2007a4(void)
{
    s32 i2;
    i2 = var(0x201);
    if (i2 == 0) {
        ASK(QUEUE, 0, 0x830u, 0x21000000u);
        ASK(QUEUE, 0, 0x82fu, 0x25000000u);
        set_var(0x201, 1);
    }
    return 0;
}

static u32 p_200838(void)
{
    s32 i2;
    i2 = var(0x101);
    if (i2 == 0) {
        ASK(QUEUE, 0, 0x832u, 0x1a010000u);
        ASK(QUEUE, 0, 0x833u, 0x1a010000u);
        set_var(0x101, 1);
    }
    return 0;
}

static u32 p_200896(void)
{
    ASK(TELEPORT, 0x26u, 0x3au, 0x8000u, 0, 0, 0);
    return 0;
}

static u32 p_2008c0(void)
{
    s32 i2;
    i2 = var(1);
    if (i2 != 0) { return 0; }
    ASK(CREATURE, 0x2du, 0x1eu, 8, 1, 1, NX_NONE, NX_NONE, 0);
    set_var(1, 1);
    return 0;
}

static u32 p_20090c(void)
{
    s32 i1;
    i1 = var(0x304);
    if (i1 != 0) { return SHUT; }
    p_201ad0();
    set_var(0x304, 1);
    return 0;
}

static u32 p_200938(void)
{
    s32 i2;
    u32 u3;
    i2 = var(2);
    u3 = SHUT;
    if (i2 == 0) {
        i2 = ASK(ITEM_THERE, 0x29u, 0x13u, 0xbfu);
        u3 = SHUT;
        if (i2 != 0) {
            i2 = 0xbfu;
            ASK(CHANGE_ITEM, 0x29u, 0x13u, 0xbfu, 0x36u, 0);
            p_201552(0);
            set_var(2, 1);
            u3 = var(0x204);
            ASK(LOOP_STOP, u3);
            u3 = SHUT;
        }
    }
    return u3;
}

static u32 p_2009d8(void)
{
    s32 i2;
    u32 u3;
    i2 = var(0x303);
    if (i2 == 0) {
        i2 = ASK(ITEM_THERE, 0x29u, 0xfu, 0xbfu);
        if (i2 != 0) {
            ASK(CHANGE_ITEM, 0x29u, 0xfu, 0xbfu, 0x36u, 0);
            p_201552(1);
            set_var(0x303, 1);
            u3 = var(0x104);
            ASK(LOOP_STOP, u3);
        }
    }
    return SHUT;
}

static u32 p_200a52(void)
{
    s32 i2;
    u32 u3;
    i2 = var(0x203);
    u3 = SHUT;
    if (i2 == 0) {
        i2 = ASK(ITEM_THERE, 0x25u, 0xfu, 0xbfu);
        u3 = SHUT;
        if (i2 != 0) {
            i2 = 0xbfu;
            ASK(CHANGE_ITEM, 0x25u, 0xfu, 0xbfu, 0x36u, 0);
            p_201552(2);
            set_var(0x203, 1);
            u3 = var(4);
            ASK(LOOP_STOP, u3);
            u3 = SHUT;
        }
    }
    return u3;
}

static u32 p_200aea(void)
{
    s32 i2;
    u32 u3;
    i2 = var(0x103);
    if (i2 == 0) {
        i2 = ASK(ITEM_THERE, 0x2du, 0xfu, 0xbfu);
        if (i2 != 0) {
            i2 = 0xbfu;
            ASK(CHANGE_ITEM, 0x2du, 0xfu, 0xbfu, 0x36u, 0);
            p_201552(3);
            set_var(0x103, 1);
            u3 = var(0x305);
            ASK(LOOP_STOP, u3);
        }
    }
    return SHUT;
}

static u32 p_200b64(void)
{
    ASK(LEAVE, 0xeu, 0xdu, 0x1du, 0xc0u, 0);
    return SHUT;
}

static u32 p_200bac(void)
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

static u32 p_200c26(u32 p1)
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

static u32 p_200c98(s32 p1)
{
    s32 i2;
    u32 u3;
    u3 = SHUT;
    if ((PRESSED(p1)) && (i2 = ASK0(HAND), u3 = SHUT, i2 == 0xbb)) {
        ASK(SET_HAND, NX_NONE, 0);
        i2 = ASK(IS_DOWN, 1, 0x14u, 7, NX_NONE);
        if (i2 != 0) {
            i2 = 0x814u;
            ASK(QUEUE, 0, 0x814u, 0x6010000u);
        }
        u3 = 0;
    }
    return u3;
}

static u32 p_200d3a(s32 p1)
{
    s32 i2;
    u32 u3;
    u3 = SHUT;
    if ((PRESSED(p1)) && (i2 = ASK0(HAND), u3 = SHUT, i2 == 0xbc)) {
        ASK(SET_HAND, NX_NONE, 0);
        i2 = ASK(IS_DOWN, 1, 0x14u, 5, NX_NONE);
        if (i2 != 0) {
            i2 = 0x814u;
            ASK(QUEUE, 0, 0x814u, 0x6010000u);
        }
        u3 = 0;
    }
    return u3;
}

static u32 p_200dbc(void)
{
    s32 i1;
    i1 = var(0x302);
    if (i1 != 0) { set_var(0x302, 0); }
    return SHUT;
}

static u32 p_200dfc(void)
{
    s32 i1;
    i1 = var(0x302);
    if (i1 == 0) {
        set_var(0x302, 1);
        p_200e1e();
    }
    return SHUT;
}

static void p_200e1e(void)
{
    s32 i3, i6;
    u32 pi5, pu4, pu7, pu8, u2;
    pu4 = 0x202950u + 4u;
    i6 = 0;
    pi5 = 0x202950u + 8u;
    pu7 = 0x202ae8u;
    pu8 = 0x2027b8u;
    do {
        w8(pu8, 4);
        w8(pu8 + 1u, 0x1d);
        w16(pu8 + 2, 0);
        w32(pu8 + 8, 0);
        w32(pu8 + 0xc, 0);
        w16(pu8 + 0x1e, 3);
        w16(pu8 + 0x20, r16u(pu7 + 12u));
        w16(pu8 + 4, r16u(pu7));
        w16(pu8 + 6, r16u(pu7 + 2u));
        w16(pu8 + 0x18, 0);
        w16(pu8 + 0x1c, (int16_t)i6);
        w32(pu8 + 0x24, 0xffffffff);
        u2 = ASK_AT(ANIMATE, pu8);
        w32(pu4, (u2 & 0xff) | 0x900);
        ASK(QUEUE, 0);
        w8(pu8 + 40u, 4);
        w8(pu8 + 41u, 0x1d);
        w16(pu8 + 0x2a, 0);
        w32(pu8 + 0x30, 0);
        w32(pu8 + 0x34, 0);
        w16(pu8 + 0x46, 3);
        w16(pu8 + 0x48, r16u(pu7 + 12u));
        w16(pu8 + 0x2c, r16u(pu7 + 4u));
        w16(pu8 + 0x2e, r16u(pu7 + 6u));
        w16(pu8 + 0x40, 1);
        w16(pu8 + 0x44, (int16_t)i6);
        w32(pu8 + 0x4c, 0xffffffff);
        u2 = ASK_AT(ANIMATE, pu8 + 0x28);
        w32(pu4, (u2 & 0xff) | 0x900);
        ASK(QUEUE, 0);
        pu8 = pu8 + 0x50;
        w32(pu4, (s32)(int16_t)r16u(pu7 + 8u));
        w32(pi5, (s32)(int16_t)r16u(pu7 + 10u));
        i3 = ASK(FIND, 3);
        i6 = i6 + 1;
        w8(i3 + 4, r8u(i3 + 4) | 8);
        pu7 = pu7 + 0x10u;
    } while (i6 < 3);
    set_var(0x302, 1);
}

static u32 p_200f24(s32 p1)
{
    s32 i3, i7, s1;
    u32 u4;
    i7 = r32s(p1 + 0xc);
    i3 = var(0x302);
    if (i3 == 0) {
        if (r32s(p1 + 0x24) != -1) { w32(i7 + 4, r32(p1 + 0x24)); }
        return 1;
    }
    if (7 < r32s(p1 + 8)) { w32(p1 + 8, 7); }
    i3 = 0x202ae8u;
    s1 = r16s(p1 + 0x1e);
    if (s1 == 0) {
        i3 = r16s(p1 + 0x1c) * 0x10 + 0x202ae8u;
        w32(i7 + 4, r32s(i7 + 4) + r32s(p1 + 8) * r32s(p1 + 0x10));
        if (r16s(p1 + 0x18) != 0) {
            if (r32s(p1 + 0x14) < r32s(i7 + 4)) { return 0; }
            w32(i7 + 4, r32(p1 + 0x14));
            w16(p1 + 0x1e, 1);
            w16(p1 + 0x20, r16u(i3 + 0xe));
            return 0;
        }
        if (r32s(p1 + 0x14) <= r32s(i7 + 4)) {
            w32(i7 + 4, r32(p1 + 0x14));
            w16(p1 + 0x1e, 1);
            w16(p1 + 0x20, r16u(i3 + 0xe));
            ASK(QUEUE, 0, 0x540u, ((s32)r16s(i3 + 8) << 0x18) | ((s32)r16s(i3 + 10) << 0x10) | 0x7f00u);
            i7 = ASK(FIND, 3, (s32)r16s(i3 + 8), (s32)r16s(i3 + 10));
            w8(i7 + 4, r8u(i7 + 4) & 0xf7);
        }
        if (r16s(p1 + 0x22) != 0) { return 0; }
        u4 = p_201200((s32)r16s(i3 + 8), (s32)r16s(i3 + 10), 1);
        w16(p1 + 0x22, u4);
        return 0;
    }
    if (s1 == 1) {
        w16(p1 + 0x20, r16s(p1 + 0x20) - (int16_t)r32(p1 + 8));
        if (0 < r16s(p1 + 0x20)) { return 0; }
        w16(p1 + 0x1e, 2);
        if (r16s(p1 + 0x18) == 0) {
            w32(p1 + 0x10, -0x28f);
            w32(p1 + 0x14, r32(p1 + 0x24));
            s1 = r16s(p1 + 0x1c);
            i3 = s1 * 0x10 + i3;
            ASK(QUEUE, 0, 0x515u, ((s32)r16s(i3 + 8) << 0x18) | ((s32)r16s(i3 + 10) << 0x10) | 0x7f00u);
            i3 = ASK(FIND, 3, (s32)r16s(i3 + 8), (s32)r16s(i3 + 10));
            w8(i3 + 4, r8u(i3 + 4) | 8);
            w16(p1 + 0x22, 0);
            return 0;
        }
        w32(p1 + 0x10, 0x28f);
        i3 = r32s(p1 + 0x24);
    } else {
        if (s1 == 2) {
            s1 = r16s(p1 + 0x1c);
            w32(i7 + 4, r32s(i7 + 4) + r32s(p1 + 8) * r32s(p1 + 0x10));
            i3 = s1 * 0x10 + i3;
            if (r16s(p1 + 0x18) != 0) {
                if (r32s(i7 + 4) < r32s(p1 + 0x14)) { return 0; }
                w32(i7 + 4, r32(p1 + 0x14));
                w16(p1 + 0x1e, 3);
                w16(p1 + 0x20, r16u(i3 + 0xc));
                return 0;
            }
            if (r32s(i7 + 4) <= r32s(p1 + 0x14)) {
                w32(i7 + 4, r32(p1 + 0x14));
                w16(p1 + 0x1e, 3);
                w16(p1 + 0x20, r16u(i3 + 0xc));
                w32(ARGS + 8u, ((s32)r16s(i3 + 8) << 0x18) | ((s32)r16s(i3 + 10) << 0x10) | 0x7500u);
                ;
                ASK(QUEUE, 0, 0x52eu);
                return 0;
            }
            if (r16s(p1 + 0x22) != 0) { return 0; }
            u4 = p_201200((s32)r16s(i3 + 8), (s32)r16s(i3 + 10), 0);
            w16(p1 + 0x22, u4);
            return 0;
        }
        if (s1 != 3) { return 0; }
        w16(p1 + 0x20, r16s(p1 + 0x20) - (int16_t)r32(p1 + 8));
        if (0 < r16s(p1 + 0x20)) { return 0; }
        w16(p1 + 0x1e, 0);
        if (r32s(p1 + 0x24) == -1) { w32(p1 + 0x24, r32(i7 + 4)); }
        if (r16s(p1 + 0x18) == 0) {
            w32(p1 + 0x10, 0x7ae);
            w32(p1 + 0x14, r32s(p1 + 0x24) + 0x851e);
            w16(p1 + 0x22, 0);
            return 0;
        }
        w32(p1 + 0x10, -0x7ae);
        i3 = r32s(p1 + 0x24) + 0xffff7ae2;
    }
    w32(p1 + 0x14, i3);
    return 0;
}

static u32 p_201200(s32 p1, s32 p2, u32 strength)
{
    u32 ps2, u3;
    ps2 = ASK(FIND, 1, 0, 0);
    if ((r16s(ps2) == p1) && (r16s(ps2 + 2u) == p2)) {
        u3 = strength < 32u ? 20u << strength : 0;
        ASK(PARTY, u3, 0x80u, 1);
        ASK(QUEUE, 0, 0x10503u, ((s32)r16s(ps2) << 0x18) | ((s32)r16s(ps2 + 2u) << 0x10) | 0x7f00);
        if (r32s(ps2 + 0xcu) < 0) {
            p2 = p2 + -1;
            w32(ARGS + 0u, 0);
            w32(ARGS + 4u, 0xe04u);
        } else {
            p2 = p2 + 1;
            w32(ARGS + 0u, 0);
            w32(ARGS + 4u, 0xe04u);
        }
        w32(ARGS + 8u, (p2 << 0x10) | (p1 << 0x18));
        ASK0(QUEUE);
        u3 = 1;
    } else { u3 = 0; }
    return u3;
}

static void p_2012dc(void)
{
    ASK(QUEUE, 0, (s32)(int16_t)(r16u(0x202b18u) | 0x600), (s32)(int16_t)r16u(0x202b1au) << 0x18);
    ASK(QUEUE, 0, (s32)(int16_t)(r16u(0x202b1cu) | 0x600u), (s32)(int16_t)r16u(0x202b1eu) << 0x18);
    ASK(QUEUE, 0, (s32)(int16_t)(r16u(0x202b20u) | 0x600u), (s32)(int16_t)r16u(0x202b22u) << 0x18);
    ASK(QUEUE, 0, (s32)(int16_t)(r16u(0x202b24u) | 0x600u), (s32)(int16_t)r16u(0x202b26u) << 0x18);
    set_var(0x202, 4);
    set_var(0x102, 0);
    ASK(QUEUE, 0, 0x1e101eu, 0);
}

static u32 p_2013a8(void)
{
    s32 i3, i4;
    u32 pu5;
    i3 = var(0x202);
    pu5 = (i3 * 4 + 0x202b18u);
    ASK(QUEUE, 0, (s32)(int16_t)(r16u(pu5) | 0x600u), (s32)(int16_t)r16u(pu5 + 2u) << 0x18);
    ASK(QUEUE, 0, 0x52eu, ((s32)(int16_t)r16u(pu5) << 0x18) | ((s32)(int16_t)r16u(pu5 + 2u) << 0x10) | 0x7800);
    i3 = i3 + 1;
    if (r16u(pu5 + 4u) == 0xffff) { i3 = 0; }
    set_var(0x202, i3);
    i4 = var(0x102);
    i3 = 0x202b18u;
    pu5 = (i4 * 4 + 0x202b18u);
    ASK(QUEUE, 0, (s32)(int16_t)(r16u(pu5) | 0x600u), ((s32)(int16_t)r16u(pu5 + 2u) << 0x18) | 0x10000);
    i4 = i4 + 1;
    if (r16u(pu5 + 4u) == 0xffff) { i4 = 0; }
    set_var(0x102, i4);
    return 0x1e;
}

static u32 p_201482(u32 p1)
{
    s32 i3;
    u32 ps4, pu5;
    i3 = var(0x300);
    if (i3 == 2) { i3 = 0; } else {
        ps4 = ASK(FIND, 1, 0, 0);
        if ((((r16s(ps4) < 0x12) || (0x24 < r16s(ps4))) || (r16s(ps4 + 2u) < 0x14)) || (0x19 < r16s(ps4 + 2u))) { i3 = 0xb4; } else {
            if (r8u(p1) == 3) { w8(p1, 0); } else { w8(p1, r8u(p1) + 1); }
            pu5 = ((u32)r8u(p1) * 0x10 + 0x202b54u);
            w32(0x202b94u, r16u(pu5));
            w16(0x202b96u, r16u(pu5 + 2u));
            w32(0x202b9cu, r32(pu5 + 4));
            w32(0x202ba0u, r32(pu5 + 8));
            ASK(MISSILE, 0x180u, (s32)0x202b94u, (s32)(int16_t)r16u(pu5 + 12u), 0xa007f5au);
            i3 = (s32)(int16_t)r16u(pu5 + 14u);
        }
    }
    return i3;
}

/* The blocks of one group sink out of the way, or all are already gone. */
static void p_201552(s32 p1)
{
    u32 n, at, block = 0x2028a8u, it, x, y, run;
    if (var(3)) { ASK(QUEUE, 0, 0x1e1020u, (u32)p1 << 24); return; }
    at = r32(0x202bf8u + (u32)p1 * 4u);
    for (n = 0; n < 5u; n++, at += 4u, block += 24u) {
        x = r16u(at);
        y = r16u(at + 2u);
        it = ASK(FIND, 3, r16s(at), r16s(at + 2u));
        w8(it + 4u, (r8u(it + 4u) & 0xcfu) | 0x10u);
        w8(block, 4);
        w8(block + 1u, 0x1fu);
        w16(block + 2u, 0);
        w16(block + 4u, x);
        w16(block + 6u, y);
        w32(block + 12u, 0);
        w32(block + 16u, 0xfffffdf4u);
        w32(block + 20u, 0x10000u);
        run = ASK_AT(ANIMATE, block);
        ASK(QUEUE, 0, (run & 0xffu) | 0x900u);
    }
    ASK(QUEUE, 0, 0x542u, 0xffff7f00u);
    set_var(3, 5);
    ASK(REDRAW, 0, 0);
}

static u32 p_20182a(s32 p1)
{
    s32 i3;
    u32 u2;
    if (7 < r32s(p1 + 8)) { w32(p1 + 8, 7); }
    i3 = r32s(p1 + 8) * r32s(p1 + 0x10);
    w32(r32s(p1 + 0xc) + 8, r32s(r32s(p1 + 0xc) + 8) + i3);
    i3 = r32s(p1 + 0x14) + i3;
    w32(p1 + 0x14, i3);
    if (i3 < 1) {
        i3 = ASK(FIND, 3, (s32)r16s(p1 + 4), (s32)r16s(p1 + 6));
        w8(i3 + 4, r8u(i3 + 4) | 8);
        w8(i3 + 4, r8u(i3 + 4) & 0x7f);
        w8(i3 + 4, r8u(i3 + 4) & 0xbf);
        w8(i3 + 4, r8u(i3 + 4) & 0xcf);
        w32(i3 + 4, r32(i3 + 4) & 0xff000fff);
        i3 = var(3);
        set_var(3, i3 + -1);
        if (i3 + -1 == 0) {
            ASK(REDRAW, 0, 0);
        }
        u2 = 1;
    } else { u2 = 0; }
    return u2;
}

static u32 p_2018d0(u32 p1)
{
    s32 i1;
    i1 = var(3);
    if (i1 != 0) { return 0x1e; }
    p_201552(r8u(p1));
    return 0;
}

static void p_201926(s32 p1)
{
    s32 i2, i5;
    u32 pi3, pi4, ps6;
    pi4 = 0x202950u + 4u;
    pi3 = 0x202950u + 8u;
    ps6 = r32(p1 * 4 + 0x202bf8u);
    for (i5 = 0; i5 < 1; i5 = i5 + 4) {
        w32(pi4, (s32)r16s(ps6));
        w32(pi3, (s32)r16s(ps6 + 2u));
        i2 = ASK(FIND, 3);
        w8(i2 + 4, r8u(i2 + 4) | 8);
        w8(i2 + 4, r8u(i2 + 4) & 0x7f);
        w8(i2 + 4, r8u(i2 + 4) & 0xbf);
        w8(i2 + 4, r8u(i2 + 4) & 0xcf);
        w32(i2 + 4, r32(i2 + 4) & 0xff000fff);
        w32(pi4, (s32)r16s(ps6 + 4u));
        w32(pi3, (s32)r16s(ps6 + 6u));
        i2 = ASK(FIND, 3);
        w8(i2 + 4, r8u(i2 + 4) | 8);
        w8(i2 + 4, r8u(i2 + 4) & 0x7f);
        w8(i2 + 4, r8u(i2 + 4) & 0xbf);
        w8(i2 + 4, r8u(i2 + 4) & 0xcf);
        w32(i2 + 4, r32(i2 + 4) & 0xff000fff);
        w32(pi4, (s32)r16s(ps6 + 8u));
        w32(pi3, (s32)r16s(ps6 + 10u));
        i2 = ASK(FIND, 3);
        w8(i2 + 4, r8u(i2 + 4) | 8);
        w8(i2 + 4, r8u(i2 + 4) & 0x7f);
        w8(i2 + 4, r8u(i2 + 4) & 0xbf);
        w8(i2 + 4, r8u(i2 + 4) & 0xcf);
        w32(i2 + 4, r32(i2 + 4) & 0xff000fff);
        w32(pi4, (s32)r16s(ps6 + 12u));
        w32(pi3, (s32)r16s(ps6 + 14u));
        i2 = ASK(FIND, 3);
        w8(i2 + 4, r8u(i2 + 4) | 8);
        w8(i2 + 4, r8u(i2 + 4) & 0x7f);
        ps6 = ps6 + 0x10u;
        w8(i2 + 4, r8u(i2 + 4) & 0xbf);
        w8(i2 + 4, r8u(i2 + 4) & 0xcf);
        w32(i2 + 4, r32(i2 + 4) & 0xff000fff);
    }
    for (; i5 < 5; i5 = i5 + 1) {
        w32(pi4, (s32)r16s(ps6));
        w32(pi3, (s32)r16s(ps6 + 2u));
        i2 = ASK(FIND, 3);
        w8(i2 + 4, r8u(i2 + 4) | 8);
        w8(i2 + 4, r8u(i2 + 4) & 0x7f);
        w8(i2 + 4, r8u(i2 + 4) & 0xbf);
        w8(i2 + 4, r8u(i2 + 4) & 0xcf);
        w32(i2 + 4, r32(i2 + 4) & 0xff000fff);
        ps6 = ps6 + 4;
    }
}

static void p_201ad0(void)
{
    u32 pu6, u5;
    pu6 = r32(0x202c08u + 4);
    w8(pu6, 4);
    w8(pu6 + 1u, 0x21);
    w16(pu6 + 2, 0);
    w16(pu6 + 4, r16u(0x202c08u));
    w16(pu6 + 6, r16u(0x202c0au));
    w32(pu6 + 8, 0);
    w32(pu6 + 0xc, 0);
    w16(pu6 + 0x10, r16u(0x202c0cu));
    w32(pu6 + 0x18, 0x41);
    w32(pu6 + 0x1c, 0);
    w16(pu6 + 0x20, 0);
    w16(pu6 + 0x22, 0);
    w32(pu6 + 0x14, 0xb333u);
    w16(pu6 + 0x12, 0);
    u5 = ASK_AT(ANIMATE, pu6);
    ASK(QUEUE, 0, (u5 & 0xff) | 0x900);
}

static u32 p_201b2e(s32 p1)
{
    s32 i6, i7, i8, s1;
    i8 = r32s(p1 + 0xc);
    if (7 < r32s(p1 + 8)) { w32(p1 + 8, 7); }
    s1 = r16s(p1 + 0x20);
    if (s1 == -1) {
        i6 = (s32)r16s(p1 + 0x10);
        i7 = i6 + r32s(p1 + 8);
        w16(p1 + 0x10, r16s(p1 + 0x10) + (int16_t)r32s(p1 + 8));
        i6 = r32s(i8 + 8) - (i7 * i7 - i6 * i6) * r32s(p1 + 0x18);
        w32(i8 + 8, i6);
        if ((i6 <= r32s(p1 + 0x14)) && (r16s(p1 + 0x12) == 0)) {
            p_201d50((s32)r16s(0x202c08u), (s32)r16s(0x202c0au));
            i6 = ASK(FIND, 3, (s32)r16s(0x202c08u), (s32)r16s(0x202c0au));
            w8(i6 + 4, r8u(i6 + 4) & 0xf7);
            w16(p1 + 0x12, 1);
        }
        if (r32s(i8 + 8) <= r32s(p1 + 0x1c)) {
            i6 = 0x540u;
            w32(i8 + 8, r32(p1 + 0x1c));
            w32(p1 + 0x1c, 0x1c000);
            w16(p1 + 0x10, 0x32);
            w32(p1 + 0x14, 0x10000);
            w16(p1 + 0x12, 0);
            w16(p1 + 0x20, 0);
            w32(p1 + 0x18, r32(0x202c14u));
            ASK(QUEUE, 0, 0x540u, ((s32)r16s(0x202c08u) << 0x18) | ((s32)r16s(0x202c0au) << 0x10) | 0x7f00);
        }
    } else if (s1 == 0) {
        if (r32s(p1 + 0x1c) == 0) w16(p1 + 0x22, r16s(p1 + 0x22) + (int16_t)r32(p1 + 8));
        if (r32s(p1 + 0x1c) == 0 && 0x13 < r16s(p1 + 0x22)) {
            i8 = 0x511u;
            w16(p1 + 0x22, 0);
            ASK(QUEUE, 0, 0x511u, r16u(p1 + 4) << 24 | (r16u(p1 + 6) & 0xffu) << 16 | 0x6400u);
        }
        w16(p1 + 0x10, r16s(p1 + 0x10) - (int16_t)r32(p1 + 8));
        if (r16s(p1 + 0x10) < 1) {
            w16(p1 + 0x10, 0);
            if (r32s(p1 + 0x1c) == 0) { w16(p1 + 0x20, 0xffff); } else { w16(p1 + 0x20, 1); }
        }
    } else if (s1 == 1) {
        w16(p1 + 0x22, r16s(p1 + 0x22) + (int16_t)r32(p1 + 8));
        if (0x27 < r16s(p1 + 0x22)) {
            i6 = 0x515u;
            w16(p1 + 0x22, 0);
            ASK(QUEUE, 0, 0x515u, r16u(p1 + 4) << 24 | (r16u(p1 + 6) & 0xffu) << 16 | 0x6e00u);
        }
        i6 = r32s(i8 + 8) + r32s(p1 + 0x18) * r32s(p1 + 8);
        w32(i8 + 8, i6);
        if ((r32s(p1 + 0x14) <= i6) && (r16s(p1 + 0x12) == 0)) {
            i6 = ASK(FIND, 3, (s32)r16s(0x202c08u), (s32)r16s(0x202c0au));
            w8(i6 + 4, r8u(i6 + 4) | 8);
            w16(p1 + 0x12, 1);
        }
        if (r32s(p1 + 0x1c) <= r32s(i8 + 8)) {
            w32(i8 + 8, r32(p1 + 0x1c));
            w32(p1 + 0x1c, 0);
            w16(p1 + 0x10, r16s(0x202c0cu));
            w16(p1 + 0x20, 0);
            w32(p1 + 0x18, 0x41);
            w32(p1 + 0x14, 0xb333u);
            w16(p1 + 0x12, 0);
        }
    }
    return 0;
}

static void p_201d50(s32 p1, s32 p2)
{
    s32 i3, i4;
    u32 ps2;
    ps2 = ASK(FIND, 1, 0, 0);
    i3 = (s32)r16s(ps2) - (s32)p1;
    if ((i3 < 2) && (-2 < i3)) {
        i3 = (s32)r16s(ps2 + 2u) - (s32)p2;
        if ((i3 < 2) && (-2 < i3)) {
            i3 = (r16s(ps2) - p1) * 0x50 + r16s(ps2 + 8);
            i4 = (r16s(ps2 + 2u) - p2) * 0x50 + r16s(ps2 + 0xcu);
            if (i3 * i3 + i4 * i4 <= 0x1440) {
                i3 = 0x80u;
                ASK(PARTY, 0x28u, 0x80u, 1);
                ASK(QUEUE, 0, 0x10503u, ((s32)p1 << 0x18) | ((s32)p2 << 0x10) | 0x7f00);
                ASK(QUEUE, 0, 0xe04u, ((u32)(r16s(ps2) + 2) << 24) | ((s32)r16s(ps2 + 2u) << 0x10));
            }
        }
    }
}

static u32 p_201e8c(void)
{
    s32 i3;
    ASK(CREATURE, 0x18u, 2, 8, 1, 1, 0xbcu, 0, 0);
    i3 = ASK(FIND, 7, 0x18u, 2);
    if (i3 == 0) {
        nx_failed();
    }
    ASK(CREATURE_MOVE, (u32)r8u(i3 + 2), 0x17u, 1);
    ASK(CREATURE, 0x18u, 0xau, 8, 1, 1, 0xbbu, 0, 0);
    i3 = ASK(FIND, 7, 0x18u, 0xau);
    if (i3 == 0) {
        nx_failed();
    }
    ASK(CREATURE_MOVE, (u32)r8u(i3 + 2), 0x17u, 1);
    w16(i3 + 0x10, r16s(i3 + 0x10) + 0x8000);
    return 0;
}

static u32 p_201fa8(void)
{
    s32 i1;
    i1 = var(0x200);
    if (i1 != 0) { return 0xfffffffe; }
    return 10;
}

static u32 p_201fc4(void)
{
    s32 i3;
    i3 = var(0x200);
    if (i3 == 0) {
        i3 = ASK(FIND, 7, 0x18u, 2);
        if (i3 == 0) {
            nx_failed();
        }
        ASK(CREATURE_MOVE, (u32)r8u(i3 + 2), 0x17u, 1);
        i3 = ASK(FIND, 7, 0x18u, 0xau);
        if (i3 == 0) {
            nx_failed();
        }
        ASK(CREATURE_MOVE, (u32)r8u(i3 + 2), 0x17u, 1);
    }
    return 0;
}

static u32 p_2020be(void)
{
    ASK(LEAVE, 0, 0x20u, 0x27u, 0x80u, 3);
    return 0;
}

static u32 p_2020e4(void)
{
    s32 i2;
    i2 = var(0x205);
    if (i2 != 0) { return 0xff02; }
    set_var(0x205, 1);
    ASK(QUEUE, 0, 0x1200u, 0x3050000u);
    return 0xff02;
}

static u32 p_200662(u32 p1)
{
    w8(p1, r8u(p1) + 1u);
    if (r8u(p1) <= 10u) {
        ASK(QUEUE, 0, 0x511u, 0xffff6400u);
        return 0x1eu;
    }
    ASK(QUEUE, 0, 0x822u, 0x1d000000u);
    set_var(0, 0);
    return 0;
}

static const Routine k_routines[] = {
    {0x00200662, (Any)p_200662, 1},
    {0x00200054, (Any)p_200054, 1}, {0x002003e4, (Any)p_2003e4, 0}, {0x00200420, (Any)p_200420, 1}, {0x0020050e, (Any)p_20050e, 0},
    {0x002005a8, (Any)p_2005a8, 1}, {0x00200600, (Any)p_200600, 0}, {0x002006e8, (Any)p_2006e8, 0}, {0x0020074c, (Any)p_20074c, 1},
    {0x002007a4, (Any)p_2007a4, 0}, {0x00200838, (Any)p_200838, 0}, {0x00200896, (Any)p_200896, 0}, {0x002008c0, (Any)p_2008c0, 0},
    {0x0020090c, (Any)p_20090c, 0}, {0x00200938, (Any)p_200938, 0}, {0x002009d8, (Any)p_2009d8, 0}, {0x00200a52, (Any)p_200a52, 0},
    {0x00200aea, (Any)p_200aea, 0}, {0x00200b64, (Any)p_200b64, 0}, {0x00200bac, (Any)p_200bac, 0}, {0x00200c26, (Any)p_200c26, 1},
    {0x00200c98, (Any)p_200c98, 1}, {0x00200d3a, (Any)p_200d3a, 1}, {0x00200dbc, (Any)p_200dbc, 0}, {0x00200dfc, (Any)p_200dfc, 0},
    {0x00200e1e, (Any)p_200e1e, 0}, {0x00200f24, (Any)p_200f24, 1}, {0x00201200, (Any)p_201200, 2}, {0x002012dc, (Any)p_2012dc, 0},
    {0x002013a8, (Any)p_2013a8, 0}, {0x00201482, (Any)p_201482, 1}, {0x00201552, (Any)p_201552, 1}, {0x0020182a, (Any)p_20182a, 1},
    {0x002018d0, (Any)p_2018d0, 1}, {0x00201926, (Any)p_201926, 1}, {0x00201ad0, (Any)p_201ad0, 0}, {0x00201b2e, (Any)p_201b2e, 1},
    {0x00201d50, (Any)p_201d50, 2}, {0x00201e8c, (Any)p_201e8c, 0}, {0x00201fa8, (Any)p_201fa8, 0}, {0x00201fc4, (Any)p_201fc4, 0},
    {0x002020be, (Any)p_2020be, 0}, {0x002020e4, (Any)p_2020e4, 0},
};
const NxProgram nx_program_15 = {0x0020294c, 0x00202a54, 37, k_routines, sizeof k_routines / sizeof k_routines[0]};
