#include "nexus_v1_play_program.h"

enum { ARGS = 0x00201708, STORE = 0x002016fc, COUNT = 0x00201700, CODE = 0x00201808, FAULT = 0x00201704 };
#include "nexus_v1_play_program.inc"

static u32 p_200b88(void);
static u32 p_200c40(void);
static u32 p_200dc4(void);

static u32 p_200054(u32 p1)
{
    s32 i3;
    u32 b1, pi5, pu8, pu9, u4;
    pu9 = 0x20167cu;
    i3 = r32s(p1);
    if (i3 == 0) {
        vars_init(0x20, 0x20167cu);
        ASK(PLATE, 0x1eu);
        i3 = ASK(FIND, 2, 0xbu, 0x2eu);
        set_var(0x4002, r32(i3 + 8));
        i3 = ASK(FIND, 2, 0x2fu, 0x1au);
        set_var(0x4003, r32(i3 + 8));
        ASK(NODE, 0xeu);
        ASK(NODE, 5);
        ASK(NODE, 0);
        pu9 = 0x201714u;
        pu8 = 0x201718u;
        ASK(CREATURE, 0x17u, 0xeu, 0xeu, 1, 0, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x1au, 5, 0xeu, 1, 0, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0xau, 5, 0xeu, 1, 4, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x36u, 0x28u, 0xeu, 1, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x2au, 0x35u, 0xeu, 1, 4, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x13u, 0x37u, 0xeu, 1, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 7, 0x27u, 0xeu, 1, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x27u, 0x1au, 5, 2, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0xeu, 9, 0, 1, 4, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x1bu, 0x21u, 0, 4, 4, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 3, 0x2bu, 0, 1, 4, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x16u, 3, 0xeu, 1, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x27u, 0x12u, 0, 4, 2, NX_NONE, NX_NONE, 0);
        u4 = 0x11u;
        w32(ARGS + 0u, 0x35u);
        w32(ARGS + 4u, 0x16u);
        w32(ARGS + 8u, 0);
        w32(ARGS + 12u, 4);
        w32(ARGS + 16u, 2);
        w32(ARGS + 20u, NX_NONE);
        w32(ARGS + 24u, NX_NONE);
        w32(ARGS + 28u, 0);
    } else {
        if (i3 != 1) {
            if (i3 != 2) { return 0; }
            w32(p1 + 4u, (s32)0x20167cu);
            w32(p1 + 8u, 5);
            return 0;
        }
        vars_init(0x20, 0x20167cu);
        pu8 = r32s(p1 + 4u);
        i3 = 5;
        while (b1 = i3 != 0, i3 = i3 + -1, b1) {
            u4 = r32(pu8);
            pu8 = pu8 + 4;
            w32(pu9, u4);
            pu9 = pu9 + 4;
        }
        ASK(PLATE, 0x1eu);
        pu8 = 0x20170cu;
        pu9 = 0x201710u;
        i3 = ASK(FIND, 2, 0xbu, 0x2eu);
        u4 = var(0x4002);
        w32(i3 + 8, u4);
        i3 = ASK(FIND, 2, 0x2fu, 0x1au);
        u4 = var(0x4003);
        w32(i3 + 8, u4);
        pi5 = ASK(FIND, 0xbu, 0, 0);
        u4 = 0x5081fu;
        if (r32s(pi5) != 0) {
            ASK(QUEUE, 0, 0x5081fu, 0x34010000u);
        }
        ASK(NODE, 0xeu);
        ASK(NODE, 5);
        u4 = 4;
        w32(ARGS + 0u, 0);
    }
    ASK0(u4);
    return 0;
}

static u32 p_200452(void)
{
    ASK(TELEPORT, 0x31u, 9, NX_NONE, NX_NONE, 0, 0);
    return 0xff02;
}

static u32 p_20047a(void)
{
    ASK(TELEPORT, 0x28u, 0xdu, NX_NONE, NX_NONE, 0, 0);
    return 0xff02;
}

static u32 p_2004a2(void)
{
    ASK(TELEPORT, 0x26u, 5, NX_NONE, NX_NONE, 0, 0);
    return 0xff02;
}

static u32 p_2004ca(void)
{
    ASK(TELEPORT, 0x2eu, 2, NX_NONE, NX_NONE, 0, 0);
    return 0xff02;
}

static u32 p_200510(void)
{
    s32 i3;
    ASK(QUEUE, 0, 0x807u, 0x9010000u);
    i3 = var(0x100);
    if (i3 != 0) { return 0; }
    i3 = ASK(FIND, 6, 0xau, 9, 0x12u, 0);
    w8(i3 + 0xc, 0);
    return set_var(0x100, 1);
}

static u32 p_200572(void)
{
    s32 i3;
    i3 = var(0x101);
    if (i3 != 0) { return 0; }
    set_var(0x101, 1);
    i3 = var(1);
    if (i3 != 0) {
        set_var(0x201, 1);
        ASK(QUEUE, 0, 0x10525u, 0xffff7f00u);
    }
    return 0;
}

static u32 p_2005be(void)
{
    s32 i3;
    i3 = var(1);
    if (i3 != 0) { return 0; }
    set_var(1, 1);
    i3 = var(0x101);
    if (i3 != 0) {
        set_var(0x201,  1);
        ASK(QUEUE, 0, 0x10525u, 0xffff7f00u);
    }
    return 0;
}

static u32 p_20060a(void)
{
    s32 i1;
    i1 = var(0x201);
    if (i1 != 0) {
        p_200dc4();
        return 0;
    }
    return 0xff02;
}

static u32 p_200650(s32 p1)
{
    s32 i2;
    u32 u3;
    i2 = var(0x200);
    u3 = 0xff02u;
    if (i2 == 0) {
        if (r8s(p1 + 4) != 0x1f) {
            set_var(0x200, 1);
            i2 = 0x1200u;
            ASK(QUEUE, 0, 0x1200u, 0x5050000u);
            u3 = 0x26010000u;
            ASK(QUEUE, 0, 0x824u, 0x26010000u);
            ASK(QUEUE, 0, 0xa101fu, 0);
        }
        u3 = 0;
    }
    return u3;
}

static u32 p_2006d2(void)
{
    s32 i1;
    i1 = var(0x200);
    if (i1 == 0) { return 0xff02; }
    set_var(0x200, 2);
    return 0;
}

static u32 p_2006f8(s32 p1)
{
    s32 i2;
    if (!PRESSED(p1)) { return SHUT; }
    i2 = ASK0(HAND);
    if (i2 == 0xba) {
        ASK(SET_HAND, NX_NONE, 0);
        p_200b88();
        return 0;
    }
    return SHUT;
}

static u32 p_200742(s32 p1)
{
    s32 i2;
    if (!PRESSED(p1)) { return SHUT; }
    i2 = ASK0(HAND);
    if (i2 == 0xbc) {
        ASK(SET_HAND, NX_NONE, 0);
        p_200b88();
        return 0;
    }
    return SHUT;
}

static u32 p_2007ba(s32 p1)
{
    s32 i2;
    if (!PRESSED(p1)) { return SHUT; }
    i2 = ASK0(HAND);
    if (i2 == 0xbb) {
        ASK(SET_HAND, NX_NONE, 0);
        p_200b88();
        return 0;
    }
    return SHUT;
}

static u32 p_200804(void)
{
    s32 i1;
    i1 = var(0);
    if (i1 != 0) {
        p_200c40();
        return 0;
    }
    return 0xff02;
}

static u32 p_200822(void)
{
    s32 i3;
    u32 u4;
    i3 = var(0x300);
    u4 = 0xff02u;
    if (i3 == 0) {
        ASK(QUEUE, 0, 0x812u, 0x2c000000u);
        ASK(QUEUE, 0, 0x81cu, 0x2d000000u);
        ASK(QUEUE, 0, 0x1200u, 0x5050000u);
        i3 = 0xabu;
        ASK(CREATURE, 0x1au, 0x2du, 5, 2, 1, 0xabu, 0, 0);
        set_var(0x300, 1);
        u4 = 0;
    }
    return u4;
}

static u32 p_2008d8(u32 p1) { return say(p1, 0x4cu); }
static u32 p_2008fe(u32 p1) { return say(p1, 0x4du); }
static u32 p_200924(u32 p1) { return say(p1, 0x51u); }

static u32 p_20094a(void)
{
    ASK(LEAVE, 0xau, 0x15u, 0x23u, 0x40u, 0);
    return SHUT;
}

static u32 p_200972(void)
{
    ASK(LEAVE, 0xcu, 0x38u, 0xeu, 0x80u, 0);
    return SHUT;
}

static u32 p_2009c0(void)
{
    ASK(LEAVE, 0xcu, 0x18u, 0x2du, 0x80u, 0);
    return SHUT;
}

static u32 p_2009e8(u32 p1) { return say(p1, 0x4eu); }
static u32 p_200a0e(u32 p1) { return say(p1, 0x4fu); }
static u32 p_200a34(u32 p1) { return say(p1, 0x50u); }

static u32 p_200a5a(s32 p1)
{
    s32 i2;
    u32 u3;
    u3 = SHUT;
    if ((PRESSED(p1)) && (i2 = ASK0(HAND), u3 = SHUT, i2 == 0xab)) {
        ASK(SET_HAND, NX_NONE, 0);
        ASK(QUEUE, 0, 0x812u, 0x2c010000u);
        ASK(QUEUE, 0, 0x81cu, 0x2d010000u);
        u3 = 0;
    }
    return u3;
}

static u32 p_200af4(s32 p1, u32 p2, u32 p3)
{
    s32 i6;
    u32 b1, b2, u7;
    (void)p2;
    b1 = r8u(p1 + 2);
    b2 = r8u(p1 + 3);
    i6 = r32(0x201894u);
    u7 = 0x33u;
    if (i6 == 0) {
        u7 = 0x28u;
        p3 = 0x36u;
    } else if (i6 == 1) {
        u7 = 0x2cu;
        p3 = 0x33u;
    } else if (i6 == 2) {
        u7 = 0x2eu;
        p3 = 0x2eu;
    } else if (i6 == 3) {
        u7 = 0x2au;
        p3 = 0x2au;
    } else if (i6 == 4) {
        u7 = 0x32u;
        p3 = 0x2fu;
    } else if (i6 == 5) {
        u7 = 0x30u;
        p3 = 0x33u;
    }
    i6 = r32(0x201894u);
    w32(0x201894u, i6 + 1);
    if (5 < i6 + 1) { w32(0x201894u, 0); }
    ASK(QUEUE, 0, p3 | 0x10a00u, (u7 << 0x18) | ((u32)b1 << 0x10) | ((u32)b2 << 8));
    return 0;
}

static u32 p_200b88(void)
{
    s32 i4;
    u32 u3;
    u3 = var(0);
    if (u3 != 0) { return u3; }
    i4 = ASK(IS_DOWN, 1, 0xau, 0x2cu, 7);
    if (i4 == 0) { return 0; }
    i4 = ASK(IS_DOWN, 1, 0xau, 0x2cu, 9);
    if (i4 == 0) { return 0; }
    i4 = ASK(IS_DOWN, 1, 0xau, 0x2cu, 0xbu);
    if (i4 != 0) {
        ASK(QUEUE, 0, 0x10525u, 0xffff7f00u);
        return set_var(0, 1);
    }
    return 0;
}

static u32 p_200c40(void)
{
    s32 i15, i4;
    u32 pu13, pu14, u1, u2, u7, u8;
    pu14 = 0x201708u + 4u;
    pu13 = 0x201708u + 8u;
    w32(pu14, 0xb);
    w32(pu13, 0x2f);
    i4 = ASK(FIND, 3);
    u1 = r16u(i4 + 2) & 0x3ff;
    w32(pu14, 10);
    w32(pu13, 0x2e);
    i4 = ASK(FIND, 3);
    u2 = r16u(i4 + 2) & 0x3ff;
    w32(pu14, 0xb);
    w32(pu13, 0x2e);
    i4 = ASK(FIND, 2);
    u8 = 0x8b2e00ecu;
    if (r32s(i4 + 8) < 0x1999) {
        i4 = 1;
        i15 = (((s32)(int16_t)u1 << 0x16) >> 0xb) - (((s32)(int16_t)u2 << 0x16) >> 0xb);
        u8 = 0xb2e00ecu;
        w32(ARGS + 0u, 0);
        w32(ARGS + 4u, 0xe05u);
    } else {
        i4 = NX_NONE;
        i15 = 0;
        w32(ARGS + 0u, 0);
        w32(ARGS + 4u, 0xe05u);
    }
    w32(ARGS + 8u, u8);
    ASK0(QUEUE);
    set_var(0x4002, i15);
    w8(0x201898u + 1, 0x20);
    w32(0x201898u + 0xc, i15);
    w32(0x201898u + 8, i4 * 0x28fu);
    w16(0x201898u + 2, 0);
    ASK(QUEUE, 0, 0xf01u);
    u7 = ASK_AT(ANIMATE, 0x201898u);
    ASK(QUEUE, 0, (u7 & 0xff) | 0x10900);
    u7 = ASK(LOOP, 0x1e0041u, NX_NONE, NX_NONE, 0x7fu);
    return set_var(0x304, u7);
}

static u32 p_200dc4(void)
{
    s32 i15, i4;
    u32 pu13, pu14, u1, u2, u7, u8;
    pu14 = 0x201708u + 4u;
    pu13 = 0x201708u + 8u;
    w32(pu14, 0x30);
    w32(pu13, 0x1a);
    i4 = ASK(FIND, 3);
    u1 = r16u(i4 + 2) & 0x3ff;
    w32(pu14, 0x2e);
    w32(pu13, 0x1a);
    i4 = ASK(FIND, 3);
    u2 = r16u(i4 + 2) & 0x3ff;
    w32(pu14, 0x2f);
    w32(pu13, 0x1a);
    i4 = ASK(FIND, 2);
    u7 = 0xef1aec00u;
    if (r32s(i4 + 8) < 0x1999) {
        i4 = 1;
        i15 = (((s32)(int16_t)u1 << 0x16) >> 0xb) - (((s32)(int16_t)u2 << 0x16) >> 0xb);
        u7 = 0x6f1aec00u;
        w32(ARGS + 0u, 0);
        w32(ARGS + 4u, 0xe05u);
    } else {
        i4 = NX_NONE;
        i15 = 0;
        w32(ARGS + 0u, 0);
        w32(ARGS + 4u, 0xe05u);
    }
    w32(ARGS + 8u, u7);
    ASK0(QUEUE);
    set_var(0x4003, i15);
    w8(0x2018a8u + 1u, 0x20);
    w32(0x2018a8u + 0xc, i15);
    w32(0x2018a8u + 8, i4 * 0x28fu);
    w16(0x2018a8u + 2, 0);
    ASK(QUEUE, 0, 0xf01u);
    u8 = ASK_AT(ANIMATE, 0x2018a8u);
    ASK(QUEUE, 0, (u8 & 0xff) | 0x10900);
    u8 = ASK(LOOP, 0x1e0041u, NX_NONE, NX_NONE, 0x7fu);
    return set_var(0x304, u8);
}

static u32 p_200f44(void)
{
    u32 u3;
    u3 = var(0x304);
    ASK(LOOP_STOP, u3);
    ASK(QUEUE, 0, 0xf00u);
    return 0;
}

static u32 p_200f78(void)
{
    s32 i4, i5, s1;
    u32 pu6;
    i4 = var(0x200);
    if (i4 != 2) {
        i4 = var(0x301);
        i5 = i4 + 1;
        pu6 = ((i4*0x14&0xffU)+0x2018b8u); /* RAW */
        if (8 < i5) { i5 = 0; }
        set_var(0x301, i5);
        w16(0x201980u, r16u(pu6));
        w16(0x201982u, r16u(pu6 + 2u));
        w32(0x201988u, r32(pu6 + 4));
        w32(0x20198cu, r32(pu6 + 8));
        s1 = 0xf80u;
        if (r16u(pu6 + 14u) != 0) { s1 = 0x1780; }
        ASK(MISSILE, (s32)s1, (s32)0x201980u, (s32)(int16_t)r16u(pu6 + 12u), 0xa007f5au);
        return r32(pu6 + 0x10u);
    }
    return 0;
}

static u32 p_200ffc(void)
{
    s32 i2;
    i2 = var(0x204);
    if (i2 != 0) { return 0xff02; }
    set_var(0x204, 1);
    ASK(QUEUE, 0, 0x1200u, 0x4050000u);
    return 0xff02;
}

static u32 p_201038(void)
{
    s32 i2;
    i2 = var(0x104);
    if (i2 != 0) { return 0xff02; }
    set_var(0x104, 1);
    ASK(QUEUE, 0, 0x1200u, 0x2050000u);
    return 0xff02;
}

static const Routine k_routines[] = {
    {0x00200054, (Any)p_200054, 1}, {0x00200452, (Any)p_200452, 0}, {0x0020047a, (Any)p_20047a, 0}, {0x002004a2, (Any)p_2004a2, 0},
    {0x002004ca, (Any)p_2004ca, 0}, {0x00200510, (Any)p_200510, 0}, {0x00200572, (Any)p_200572, 0}, {0x002005be, (Any)p_2005be, 0},
    {0x0020060a, (Any)p_20060a, 0}, {0x00200650, (Any)p_200650, 1}, {0x002006d2, (Any)p_2006d2, 0}, {0x002006f8, (Any)p_2006f8, 1},
    {0x00200742, (Any)p_200742, 1}, {0x002007ba, (Any)p_2007ba, 1}, {0x00200804, (Any)p_200804, 0}, {0x00200822, (Any)p_200822, 0},
    {0x002008d8, (Any)p_2008d8, 1}, {0x002008fe, (Any)p_2008fe, 1}, {0x00200924, (Any)p_200924, 1}, {0x0020094a, (Any)p_20094a, 0},
    {0x00200972, (Any)p_200972, 0}, {0x002009c0, (Any)p_2009c0, 0}, {0x002009e8, (Any)p_2009e8, 1}, {0x00200a0e, (Any)p_200a0e, 1},
    {0x00200a34, (Any)p_200a34, 1}, {0x00200a5a, (Any)p_200a5a, 1}, {0x00200af4, (Any)p_200af4, 3}, {0x00200b88, (Any)p_200b88, 0},
    {0x00200c40, (Any)p_200c40, 0}, {0x00200dc4, (Any)p_200dc4, 0}, {0x00200f44, (Any)p_200f44, 0}, {0x00200f78, (Any)p_200f78, 0},
    {0x00200ffc, (Any)p_200ffc, 0}, {0x00201038, (Any)p_201038, 0},
};
const NxProgram nx_program_11 = {0x00201704, 0x0020180c, 34, k_routines, sizeof k_routines / sizeof k_routines[0]};
