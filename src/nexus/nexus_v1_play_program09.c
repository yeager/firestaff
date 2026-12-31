#include "nexus_v1_play_program.h"

enum { ARGS = 0x00201014, STORE = 0x00201008, COUNT = 0x0020100c, CODE = 0x00201114, FAULT = 0x00201010 };
#include "nexus_v1_play_program.inc"

static u32 p_20057a(void);
static void p_200794(void);
static void p_2008d8(void);

static u32 p_200054(u32 p1)
{
    s32 i3;
    u32 b1, pu4, pu5, pu7, u6;
    pu7 = 0x200f88u;
    i3 = r32s(p1);
    if (i3 == 0) {
        vars_init(0x20, 0x200f88u);
        p_2008d8();
        pu7 = 0x201018u;
        pu5 = 0x20101cu;
        pu4 = ASK(FIND, 2, 0x24u, 9);
        w8(pu4, 1);
        w16(pu4 + 0x14, 0x4000);
        ASK(NODE, 0x1bu);
        ASK(NODE, 0x19u);
        p_200794();
        ASK(CREATURE, 0x1du, 0x33u, 0x1bu, 1, 1, NX_NONE, NX_NONE, 8);
        u6 = 0x11u;
        w32(ARGS + 0u, 0x1au);
        w32(ARGS + 4u, 0x2cu);
        w32(ARGS + 8u, 0x1bu);
        w32(ARGS + 12u, 1);
        w32(ARGS + 16u, 1);
        w32(ARGS + 20u, NX_NONE);
        w32(ARGS + 24u, NX_NONE);
        w32(ARGS + 28u, 8);
    } else {
        if (i3 != 1) {
            if (i3 != 2) { return 0; }
            w32(p1 + 4u, (s32)0x200f88u);
            w32(p1 + 8u, 2);
            return 0;
        }
        vars_init(0x20, 0x200f88u);
        pu5 = r32s(p1 + 4u);
        i3 = 2;
        while (b1 = i3 != 0, i3 = i3 + -1, b1) {
            u6 = r32(pu5);
            pu5 = pu5 + 4;
            w32(pu7, u6);
            pu7 = pu7 + 4;
        }
        p_2008d8();
        pu4 = ASK(FIND, 2, 0x24u, 9);
        w8(pu4, 1);
        w16(pu4 + 0x14, 0x4000);
        i3 = var(0x300);
        if (i3 != 0) {
            pu5 = 0x201018u;
            pu7 = 0x20101cu;
            pu4 = ASK(FIND, 2, 0x24u, 9);
            w8(pu4, 2);
            w16(pu4 + 0x14, 0);
            i3 = ASK(FIND, 3, 0x24u, 9);
            w8(i3 + 4, r8u(i3 + 4) & 0xfe);
            i3 = ASK(FIND, 3, 0x24u, 8);
            w8(i3 + 4, r8u(i3 + 4) & 0xfe);
            i3 = ASK(FIND, 3, 0x24u, 0xau);
            w8(i3 + 4, r8u(i3 + 4) | 8);
        }
        i3 = var(0x200);
        u6 = 0x51009u;
        if (i3 == 0) {
            ASK(QUEUE, 0, 0x51009u, 0);
        } else { set_var(0x200, 3); }
        ASK(NODE, 0x1bu);
        u6 = 4;
        w32(ARGS + 0u, 0x19u);
    }
    ASK0(u6);
    return 0;
}

static u32 p_20025e(void)
{
    s32 i3;
    u32 u6;
    i3 = var(0x300);
    if (i3 != 0) { return 0; }
    i3 = p_20057a();
    if (i3 != 0) {
        ASK(QUEUE, 0, 0x540u, 0xffff7f00u);
        i3 = 0x20115cu;
        w8(0x20115cu + 1, 10);
        w16(0x20115cu + 0x16, 0xffa0);
        w16(0x20115cu + 0x14, 0);
        u6 = ASK_AT(ANIMATE, 0x20115cu);
        ASK(QUEUE, 0, (u6 & 0xff) | 0x10900);
        return set_var(0x300, 1);
    }
    return 0;
}

static u32 p_200298(void)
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

static u32 p_200316(u32 p1) { return say(p1, 0x3bu); }

static u32 p_20033c(void)
{
    ASK(LEAVE, 8, 4, 0x2eu, 0x40u, 0);
    return SHUT;
}

static u32 p_200364(void)
{
    ASK(LEAVE, 0xau, 0x1du, 0x20u, 0x40u, 0);
    return SHUT;
}

static u32 p_2003a4(s32 p1)
{
    s32 i5, i6;
    u32 b1, b2, u7;
    b1 = r8u(p1 + 2);
    u7 = 0x34u;
    b2 = r8u(p1 + 3);
    i5 = r32(0x201158u);
    i6 = 0x33u;
    if (i5 == 0) { u7 = 0x33; } else if (i5 != 1) {
        if (i5 != 2) {
            if (i5 == 3) { u7 = 0x35; } else if (i5 != 4) {
                if (i5 != 5) {
                    if (i5 == 6) { u7 = 0x33; } else if (i5 != 7) goto L2003fe;
                    i6 = 0x30u;
                    goto L2003fe;
                }
                u7 = 0x33u;
            }
            i6 = 0x2fu;
            goto L2003fe;
        }
        u7 = 0x35u;
    }
    i6 = 0x2eu;
L2003fe:;
    i5 = r32(0x201158u);
    w32(0x201158u, i5 + 1);
    if (7 < i5 + 1) { w32(0x201158u, 0); }
    u7 = u7 | 0x10a00;
    return ASK(QUEUE, 0, u7, (i6 << 0x18) | ((u32)b1 << 0x10) | ((u32)b2 << 8));
}

static u32 p_2004c4(s32 p1)
{
    s32 i3, s1;
    u32 pu5;
    pu5 = r32(p1 + 0xc);
    if (7 < r32s(p1 + 8)) { w32(p1 + 8, 7); }
    w16(pu5 + 0x14, r16s(pu5 + 0x14) + r16s(p1 + 0x16) * (int16_t)r32(p1 + 8));
    s1 = r16s(pu5 + 0x14);
    if (s1 < 1) {
        w8(pu5, 2);
        w16(pu5 + 0x14, 0);
        i3 = ASK(FIND, 3, 0x24u, 9);
        w8(i3 + 4, r8u(i3 + 4) & 0xfe);
        i3 = ASK(FIND, 3, 0x24u, 8);
        w8(i3 + 4, r8u(i3 + 4) & 0xfe);
        i3 = ASK(FIND, 3, 0x24u, 0xau);
        w8(i3 + 4, r8u(i3 + 4) | 8);
        ASK(QUEUE, 0, 0x541u, 0xffff7f00u);
    }
    return s1 < 1;
}

static u32 p_20057a(void)
{
    s32 i2, i3;
    u32 pu5, u4;
    pu5 = 0x201014u + 4u;
    w32(pu5, 0x25);
    w32(ARGS + 0u, 1);
    w32(ARGS + 8u, 0xbu);
    w32(ARGS + 12u, 0xfu);
    i2 = ASK0(IS_DOWN);
    w32(pu5, 0x25);
    w32(ARGS + 0u, 1);
    w32(ARGS + 8u, 0xbu);
    w32(ARGS + 12u, 2);
    i3 = ASK0(IS_DOWN);
    if (i2 == i3) { u4 = 0; } else {
        i2 = ASK(IS_DOWN, 1, 0x25u, 0xbu, 0x11u);
        i3 = ASK(IS_DOWN, 1, 0x25u, 0xbu, 6);
        if (i2 == i3) { u4 = 0; } else {
            i2 = ASK(IS_DOWN, 1, 0x25u, 0xbu, 0xdu);
            i3 = ASK(IS_DOWN, 1, 0x25u, 0xbu, 4);
            if (i2 == i3) { u4 = 0; } else {
                i2 = ASK(IS_DOWN, 1, 0x25u, 0xbu, 3);
                i3 = ASK(IS_DOWN, 1, 0x25u, 0xbu, 0xcu);
                if (i2 == i3) { u4 = 0; } else {
                    i2 = ASK(IS_DOWN, 1, 0x25u, 0xbu, 0x10u);
                    i3 = ASK(IS_DOWN, 1, 0x25u, 0xbu, 7);
                    if (i2 == i3) { u4 = 0; } else { u4 = 1; }
                }
            }
        }
    }
    return u4;
}

static void p_20071e(void)
{
    s32 i2, i3;
    u32 b4;
    i2 = ASK(FIND, 9, 0x19u, 0x28u);
    i3 = ASK(FIND, 9, 0x18u, 0x28u);
    b4 = r8u(i3 + 3) & 0x7f;
    w8(i3 + 6, r8u(i2 + 3) & 0x7f);
    w8(i3 + 7, b4);
    w8(i2 + 6, (int8_t)0xff);
    w8(i2 + 7, b4);
}

static void p_200794(void)
{
    s32 i2;
    u32 pu3;
    pu3 = 0x201014u + 4u;
    w32(pu3, 0x15);
    w32(ARGS + 0u, 0x19u);
    w32(ARGS + 8u, 0x19u);
    w32(ARGS + 12u, 2);
    w32(ARGS + 16u, 1);
    w32(ARGS + 20u, 0xb2u);
    w32(ARGS + 24u, 0);
    w32(ARGS + 28u, 0);
    ASK0(CREATURE);
    w32(pu3, 0x19);
    w32(ARGS + 0u, 7);
    w32(ARGS + 8u, 0x15u);
    i2 = ASK0(FIND);
    w32(pu3, 0xb);
    w32(ARGS + 0u, (u32)r8u(i2 + 2));
    w32(ARGS + 8u, 1);
    ASK0(CREATURE_MOVE);
}

static u32 p_200804(void)
{
    u32 u3;
    u3 = var(0x200);
    if (u3 != 0) { return u3; }
    return set_var(0x200, 1);
}

static u32 p_200822(void)
{
    s32 i2;
    i2 = ASK(FIND, 7, 0x19u, 0x15u);
    ASK(CREATURE_MOVE, (u32)r8u(i2 + 2), 0xbu, 1);
    return 0;
}

static u32 p_200870(s32 p1)
{
    s32 i1;
    i1 = var(0x200u);
    if (i1 == 2) {
        set_var(0x200u, 3);
        return 0xfffffffe;
    }
    if ((r32s(p1 + 4) != 1) && (i1 != 1)) { return 5; }
    set_var(0x200u, 2);
    return 6;
}

static void p_2008d8(void)
{
    s32 i3;
    ASK(PLATE, 7);
    p_20071e();
    i3 = ASK(FIND, 3, 0x24u, 0xau);
    w8(i3 + 4, r8u(i3 + 4) & 0xbf);
    w32(i3 + 4, r32(i3 + 4) & 0xff000fffu);
}

static u32 p_200926(void)
{
    s32 i2;
    i2 = ASK0(HAND);
    if (i2 == 0x35) {
        i2 = 0x525u;
        ASK(QUEUE, 0, 0x525u, 0xffff7f00u);
        ASK(MESSAGE, 0x3cu);
        set_var(0x100, 1);
    }
    return SHUT;
}

static u32 p_200970(void)
{
    s32 i2;
    i2 = var(0);
    if (i2 != 0) { return 0xff02; }
    set_var(0, 1);
    ASK(QUEUE, 0, 0x1200u, 0x3050000u);
    return 0xff02;
}

/* No routine: the original leaves the address of the table. */
static u32 p_200312(void) { return 0x201118u; }

static const Routine k_routines[] = {
    {0x00200312, (Any)p_200312, 0},
    {0x00200054, (Any)p_200054, 1}, {0x0020025e, (Any)p_20025e, 0}, {0x00200298, (Any)p_200298, 0}, {0x00200316, (Any)p_200316, 1},
    {0x0020033c, (Any)p_20033c, 0}, {0x00200364, (Any)p_200364, 0}, {0x002003a4, (Any)p_2003a4, 1}, {0x002004c4, (Any)p_2004c4, 1},
    {0x0020057a, (Any)p_20057a, 0}, {0x0020071e, (Any)p_20071e, 0}, {0x00200794, (Any)p_200794, 0}, {0x00200804, (Any)p_200804, 0},
    {0x00200822, (Any)p_200822, 0}, {0x00200870, (Any)p_200870, 1}, {0x002008d8, (Any)p_2008d8, 0}, {0x00200926, (Any)p_200926, 0},
    {0x00200970, (Any)p_200970, 0},
};
const NxProgram nx_program_09 = {0x00201010, 0x00201118, 15, k_routines, sizeof k_routines / sizeof k_routines[0]};
