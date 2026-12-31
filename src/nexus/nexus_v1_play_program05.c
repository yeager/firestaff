#include "nexus_v1_play_program.h"

enum { ARGS = 0x0020168c, STORE = 0x00201680, COUNT = 0x00201684, CODE = 0x0020178c, FAULT = 0x00201688 };
#include "nexus_v1_play_program.inc"

static void p_200d2c(void);
static u32 p_200e64(void);

static u32 p_200054(u32 p1)
{
    s32 i6;
    u32 b1, pu10, pu11, pu8, u9;
    pu11 = 0x201600u;
    i6 = r32s(p1);
    if (i6 == 0) {
        vars_init(0x20, 0x201600u);
        p_200d2c();
        pu10 = 0x20168cu;
        ASK(NODE, 0x10u);
        ASK(NODE, 0x11u);
        ASK(NODE, 0xcu);
        pu8 = 0x201694u;
        pu11 = 0x201690u;
        w32(0x20169cu, 2);
        w32(0x2016a0u, -1);
        w32(0x2016a4u, 0xffffffff);
        w32(ARGS + 0u, 0x19u);
        w32(ARGS + 4u, 0x3bu);
        w32(ARGS + 8u, 0x10u);
        w32(ARGS + 12u, 1);
        w32(ARGS + 28u, 0);
        ASK0(CREATURE);
        ASK(CREATURE, 0x31u, 0x27u, 0x10u, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x23u, 9, 0x10u, 1, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x2cu, 0x13u, 0x11u, 2, 1, 0xacu, 0, 0);
        ASK(CREATURE, 0x30u, 0x1du, 0x11u, 2, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x2fu, 9, 0x11u, 2, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x19u, 0x11u, 0xcu, 4, 1, 0xacu, 0, 0);
        ASK(CREATURE, 0x14u, 0x1du, 0xcu, 4, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x12u, 4, 0xcu, 4, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x1cu, 0x15u, 0x10u, 1, 3, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 0x29u, 0x31u, 0x11u, 2, 2, NX_NONE, NX_NONE, 0);
        ASK(CREATURE, 4, 0xeu, 0xcu, 4, 2, NX_NONE, NX_NONE, 0);
        u9 = 0x11u;
        w32(ARGS + 0u, 0xcu);
        w32(ARGS + 4u, 0x23u);
        w32(ARGS + 8u, 0xcu);
        w32(ARGS + 12u, 4);
        w32(ARGS + 16u, 2);
        w32(ARGS + 20u, NX_NONE);
        w32(ARGS + 24u, NX_NONE);
        w32(ARGS + 28u, 0);
    } else {
        if (i6 != 1) {
            if (i6 != 2) { return 0; }
            w32(p1 + 4u, (s32)0x201600u);
            w32(p1 + 8u, 5);
            return 0;
        }
        vars_init(0x20, 0x201600u);
        pu8 = r32s(p1 + 4u);
        i6 = 5;
        while (pu10 = 0x20168cu, b1 = i6 != 0, i6 = i6 + -1, b1) {
            u9 = r32(pu8);
            pu8 = pu8 + 4;
            w32(pu11, u9);
            pu11 = pu11 + 4;
        }
        w32(ARGS + 0u, 0x10u);
        ASK_AT(NODE, pu10);
        w32(pu10, 0x11);
        ASK_AT(NODE, pu10);
        w32(pu10, 0xc);
        u9 = 4;
    }
    ASK_AT(u9, pu10);
    return 0;
}

static u32 p_20036c(void)
{
    s32 i2, i3;
    u32 pu1;
    i2 = var(0x202);
    if ((i2 == 0) && (i2 = var(2), pu1 = 0x20168cu, i2 < 2)) {
        w32(pu1 + 4u, 0x30);
        w32(pu1 + 8u, 0x12);
        i3 = ASK(FIND, 7);
        if (i3 == 0) {
            w32(pu1, 0x30);
            w32(pu1 + 4u, 0x12);
            w32(pu1 + 8u, 0x10);
            w32(pu1 + 12u, 1);
            w32(pu1 + 16u, 1);
            w32(pu1 + 20u, 0xffffffff);
            w32(pu1 + 24u, 0xffffffff);
            w32(pu1 + 28u, 0x23);
            ASK0(CREATURE);
            set_var(0x202, 1);
            set_var(2, i2 + 1);
        }
    }
    return 0;
}

static u32 p_20040a(void)
{
    s32 i2, i3;
    u32 pu1;
    i2 = var(0x102);
    if ((i2 == 0) && (i2 = var(0x303), pu1 = 0x20168cu, i2 < 3)) {
        w32(pu1 + 4u, 0xd);
        w32(pu1 + 8u, 0xc);
        i3 = ASK(FIND, 7);
        if (i3 == 0) {
            w32(pu1, 0xd);
            w32(pu1 + 4u, 0xc);
            w32(pu1 + 8u, 0x10);
            w32(pu1 + 12u, 1);
            w32(pu1 + 16u, 1);
            w32(pu1 + 20u, 0xffffffff);
            w32(pu1 + 24u, 0xffffffff);
            w32(pu1 + 28u, 0x24);
            ASK0(CREATURE);
            set_var(0x102, 1);
            set_var(0x303, i2 + 1);
        }
    }
    return 1;
}

static u32 p_200498(void)
{
    s32 i2, i3;
    u32 pu1;
    i2 = var(0x102);
    if ((i2 == 0) && (i2 = var(0x303), pu1 = 0x20168cu, i2 < 2)) {
        w32(pu1 + 4u, 0xd);
        w32(pu1 + 8u, 0xc);
        i3 = ASK(FIND, 7);
        if (i3 == 0) {
            w32(pu1, 0xd);
            w32(pu1 + 4u, 0xc);
            w32(pu1 + 8u, 0x10);
            w32(pu1 + 12u, 1);
            w32(pu1 + 16u, 1);
            w32(pu1 + 20u, 0xffffffff);
            w32(pu1 + 24u, 0xffffffff);
            w32(pu1 + 28u, 0x24);
            ASK0(CREATURE);
            set_var(0x102, 1);
            set_var(0x303, i2 + 1);
        }
    }
    return 0;
}

static u32 p_20053e(void)
{
    s32 i2;
    i2 = var(0x301);
    if (i2 == 0) {
        i2 = 0x603u;
        ASK(QUEUE, 0, 0x603u, 0x9000000u);
        ASK(QUEUE, 0, 0x604u, 0xa000000u);
        set_var(0x301, 1);
    }
    return 0;
}

static u32 p_2005a2(void)
{
    s32 i2;
    i2 = var(0x201);
    if (i2 == 0) {
        i2 = 0x602u;
        ASK(QUEUE, 0, 0x602u, 0x9000000u);
        ASK(QUEUE, 0, 0x602u, 0xa000000u);
        set_var(0x201, 1);
    }
    return 0;
}

static u32 p_200606(void)
{
    s32 i2;
    i2 = var(0x101);
    if (i2 != 0) { return 0; }
    ASK(QUEUE, 0, 0x602u, 0xb000000u);
    set_var(0x101, 1);
    return 0;
}

static u32 p_20066a(void)
{
    s32 i3;
    i3 = var(0x100);
    if (i3 == 0) {
        set_var(0x100, 1);
        ASK(QUEUE, 0, 0xc8101fu, 0);
    }
    return SHUT;
}

static u32 p_20069c(void)
{
    u32 ps2;
    ps2 = ASK(FIND, 1, 0, 0);
    if ((r16s(ps2) == 0x15) && (r16s(ps2 + 2u) == 0x2a)) {
        ASK(TELEPORT, 0x14u, 0x38u, NX_NONE, 0, 0, 0);
    }
    set_var(0x100, 0);
    return 0;
}

static u32 p_2006f0(void)
{
    s32 i3;
    i3 = var(0);
    if (i3 == 0) {
        set_var(0, 1);
        ASK(QUEUE, 0, 0xc81020u, 0);
    }
    return SHUT;
}

static u32 p_200748(void)
{
    u32 ps2;
    ps2 = ASK(FIND, 1, 0, 0);
    if ((r16s(ps2) == 0x14) && (r16s(ps2 + 2u) == 0x2e)) {
        ASK(TELEPORT, 0x13u, 0x3cu, NX_NONE, 0, 0, 0);
    }
    set_var(0, 0);
    return 0;
}

static u32 p_20079c(void)
{
    s32 i1;
    i1 = var(0x200);
    if (i1 != 0) { return 0; }
    set_var(0x200, 1);
    return 0;
}

static u32 p_2007c0(void)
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

static u32 p_20083a(s32 p1)
{
    s32 i2;
    if (PRESSED(p1)) { return SHUT; }
    ASK(MESSAGE, 0x1fu);
    i2 = var(0x203);
    if (i2 != 0) { return 1; }
    set_var(0x203, 1);
    ASK(QUEUE, 0, 0x1200u, 0x4050000u);
    return 1;
}

static u32 p_2008b6(u32 p1) { return say(p1, 0x20u); }
static u32 p_2008dc(u32 p1) { return say(p1, 0x5fu); }

static u32 p_200902(s32 p1)
{
    s32 i2;
    if (PRESSED(p1)) { return SHUT; }
    ASK(MESSAGE, 0x22u);
    i2 = var(0x103);
    if (i2 != 0) { return 1; }
    set_var(0x103, 1);
    ASK(QUEUE, 0, 0x1200u, 0x3050000u);
    return 1;
}

static u32 p_20095c(s32 p1)
{
    s32 i2;
    if (PRESSED(p1)) { return SHUT; }
    ASK(MESSAGE, 0x21u);
    i2 = var(3);
    if (i2 != 0) { return 1; }
    set_var(3, 1);
    ASK(QUEUE, 0, 0x1200u, 0x5050000u);
    return 1;
}

static u32 p_2009d8(void)
{
    s32 i3;
    i3 = var(1);
    if (i3 == 0) {
        set_var(1, 1);
        w32(0x201790u, 0xb);
        w16(0x201792u, 10);
        ASK(MISSILE, 0x180u, (s32)0x201790u, 0, 0xb007f5au);
        ASK(QUEUE, 0, 0xf1021u, 0);
        i3 = 0x5050000u;
        ASK(QUEUE, 0, 0x1200u, 0x5050000u);
    }
    return 0;
}

static u32 p_200a56(void)
{
    s32 i4;
    i4 = var(1);
    if (i4 == 1) {
        w32(0x201790u, 0xf);
        w16(0x201792u, 10);
        i4 = 2;
    } else if (i4 == 2) {
        w32(0x201790u, 10);
        w16(0x201792u, 0xc);
        i4 = 3;
    } else if (i4 == 3) {
        w32(0x201790u, 0x10);
        i4 = 4;
        w16(0x201792u, 0xc);
    }
    set_var(1, i4);
    ASK(MISSILE, 0x180u, 0x201790u, 0, 0xb007f5au);
    if (i4 != 4) { return 0xf; }
    return 0;
}

static u32 p_200af6(s32 p1)
{
    u32 b1, b2, ps5, u7;
    b1 = r8u(p1 + 2);
    b2 = r8u(p1 + 3);
    ps5 = ASK(FIND, 1, 0, 0);
    if (((s32)r16s(ps5) == (s32)(int16_t)(uint16_t)b1) && (r16s(ps5 + 2u) == (uint16_t)b2)) {
        u7 = 0x15u;
        w32(ARGS + 0u, 0x20u);
        w32(ARGS + 4u, 0x19u);
        w32(ARGS + 8u, NX_NONE);
        w32(ARGS + 12u, NX_NONE);
        w32(ARGS + 16u, 0);
        w32(ARGS + 20u, 0);
    } else {
        u7 = 6;
        w32(ARGS + 0u, 0);
        w32(ARGS + 4u, 0xa20u);
        w32(ARGS + 8u, ((s32)(int16_t)(uint16_t)b1 << 0x10) | ((s32)(int16_t)(uint16_t)b2 << 8) | 0x19000000u);
    }
    ASK0(u7);
    return SHUT;
}

static u32 p_200b76(u32 p1) { return say(p1, 0x23u); }
static u32 p_200b9c(u32 p1) { return say(p1, 0x24u); }

static u32 p_200bc2(void)
{
    p_200e64();
    return 0;
}

static u32 p_200bce(void)
{
    p_200e64();
    return 0;
}

static u32 p_200bda(void)
{
    p_200e64();
    return 0;
}

static u32 p_200c08(void)
{
    p_200e64();
    return 0;
}

static u32 p_200c14(void)
{
    s32 i2;
    i2 = var(0x302);
    if (i2 == 0) {
        i2 = ASK(FIND, 7, 0x3cu, 0x12u);
        if (i2 == 0) {
            ASK(CREATURE, 0x3cu, 0x12u, 0x10u, 1, 1, NX_NONE, NX_NONE, 0x22u);
            set_var(0x302, 1);
        }
    }
    return 0;
}

static u32 p_200c80(void)
{
    ASK(LEAVE, 4, 0x32u, 7, 0x40u, 0);
    return SHUT;
}

static u32 p_200ca8(void)
{
    ASK(LEAVE, 6, 7, 0xcu, 0x40u, 0);
    return SHUT;
}

static u32 p_200cd0(void)
{
    ASK(LEAVE, 6, 5, 0x27u, 0x40u, 0);
    return SHUT;
}

static void p_200d2c(void)
{
    ASK(QUEUE, 0, (s32)(int16_t)(r16u(0x20183cu) | 0x600u), ((s32)(int16_t)r16u(0x20183eu) << 0x18) | 0x10000);
    set_var(0x300, 0);
    ASK(QUEUE, 0, 0xd101eu, 0);
}

static u32 p_200d88(void)
{
    s32 i3, i4;
    u32 pu7, pu8, u5, u6;
    i3 = var(0x300);
    u6 = 0x30600u;
    pu7 = 0x20183cu + (i3 * 2) * 2;
    ASK(QUEUE, 0, (s32)(int16_t)r16u(pu7) | 0x30600u, (s32)(int16_t)r16u(pu7 + 2u) << 0x18);
    i4 = var(0x200);
    if (i4 == 0) {
        u6 = i3 + 1;
        pu8 = pu7 + 4;
        if (r16u(pu7 + 4u) == 0xffff) {
            u6 = 0;
            pu8 = 0x20183cu;
        }
        ASK(QUEUE, 0, (s32)(int16_t)(r16u(pu8) | 0x600u), ((s32)(int16_t)r16u(pu8 + 2u) << 0x18) | 0x10000);
        if ((u6 & 1) != 0) {
            i3 = 0x524u;
            ASK(QUEUE, 0, 0x524u, ((s32)(int16_t)r16u(pu8) << 0x18) | ((s32)(int16_t)r16u(pu8 + 2u) << 0x10) | 0x7f00);
        }
        set_var(0x300, u6);
        u5 = 0xdu;
    } else { u5 = 0; }
    return u5;
}

static u32 p_200e64(void)
{
    s32 i2, i3, i4, i5;
    u32 pu7, u6;
    pu7 = 0x20168cu + 1;
    w32(pu7, 0x36);
    w32(ARGS + 0u, 1);
    w32(ARGS + 8u, 8);
    w32(ARGS + 12u, 4);
    i2 = ASK0(IS_DOWN);
    w32(pu7, 0x36);
    w32(ARGS + 0u, 1);
    w32(ARGS + 8u, 8);
    w32(ARGS + 12u, 5);
    i3 = ASK0(IS_DOWN);
    w32(pu7, 0x36);
    w32(ARGS + 0u, 1);
    w32(ARGS + 8u, 8);
    w32(ARGS + 12u, 6);
    i4 = ASK0(IS_DOWN);
    w32(pu7, 0x36);
    w32(ARGS + 0u, 1);
    w32(ARGS + 8u, 8);
    w32(ARGS + 12u, 7);
    i5 = ASK0(IS_DOWN);
    u6 = 0x3602ffffu;
    if ((((i2 == 1) && (i3 == 0)) && (i4 == 0)) && (i5 == 1)) {
        i2 = 0x701u;
        pu7 = 0x201694u;
        ASK(QUEUE, 0, 0x701u, 0x3602ffffu);
        ASK(QUEUE, 0, 0x700u, 0x3c08ffffu);
        ASK(QUEUE, 0, 0x525u, 0xffff7f00u);
        u6 = 1;
    } else if (((i2 == 0) && (i3 == 1)) && (i4 == 0 && (i5 == 1))) {
        pu7 = 0x201694u;
        ASK(QUEUE, 0, 0x700u, 0x3602ffffu);
        ASK(QUEUE, 0, 0x701u, 0x3c08ffffu);
        ASK(QUEUE, 0, 0x525u, 0xffff7f00u);
        u6 = 2;
    } else {
        ASK(QUEUE, 0, 0x700u, 0x3602ffffu);
        ASK(QUEUE, 0, 0x700u, 0x3c08ffffu);
        u6 = 0;
    }
    return u6;
}

static u32 p_200ff0(void)
{
    s32 i2;
    i2 = var(0x304);
    if (i2 != 0) { return 0xff02; }
    set_var(0x304, 1);
    ASK(QUEUE, 0, 0x1200u, 0x4050000u);
    return 0xff02;
}

static void p_200cf8(void) { set_var(0x302, 0); }
static void p_200d00(void) { set_var(0x202, 0); }
static void p_200d08(void) { set_var(0x102, 0); }

static const Routine k_routines[] = {
    {0x00200cf8, (Any)p_200cf8, 0}, {0x00200d00, (Any)p_200d00, 0}, {0x00200d08, (Any)p_200d08, 0},
    {0x00200054, (Any)p_200054, 1}, {0x0020036c, (Any)p_20036c, 0}, {0x0020040a, (Any)p_20040a, 0}, {0x00200498, (Any)p_200498, 0},
    {0x0020053e, (Any)p_20053e, 0}, {0x002005a2, (Any)p_2005a2, 0}, {0x00200606, (Any)p_200606, 0}, {0x0020066a, (Any)p_20066a, 0},
    {0x0020069c, (Any)p_20069c, 0}, {0x002006f0, (Any)p_2006f0, 0}, {0x00200748, (Any)p_200748, 0}, {0x0020079c, (Any)p_20079c, 0},
    {0x002007c0, (Any)p_2007c0, 0}, {0x0020083a, (Any)p_20083a, 1}, {0x002008b6, (Any)p_2008b6, 1}, {0x002008dc, (Any)p_2008dc, 1},
    {0x00200902, (Any)p_200902, 1}, {0x0020095c, (Any)p_20095c, 1}, {0x002009d8, (Any)p_2009d8, 0}, {0x00200a56, (Any)p_200a56, 0},
    {0x00200af6, (Any)p_200af6, 1}, {0x00200b76, (Any)p_200b76, 1}, {0x00200b9c, (Any)p_200b9c, 1}, {0x00200bc2, (Any)p_200bc2, 0},
    {0x00200bce, (Any)p_200bce, 0}, {0x00200bda, (Any)p_200bda, 0}, {0x00200c08, (Any)p_200c08, 0}, {0x00200c14, (Any)p_200c14, 0},
    {0x00200c80, (Any)p_200c80, 0}, {0x00200ca8, (Any)p_200ca8, 0}, {0x00200cd0, (Any)p_200cd0, 0}, {0x00200d2c, (Any)p_200d2c, 0},
    {0x00200d88, (Any)p_200d88, 0}, {0x00200e64, (Any)p_200e64, 0}, {0x00200ff0, (Any)p_200ff0, 0},
};
const NxProgram nx_program_05 = {0x00201688, 0x002017a4, 38, k_routines, sizeof k_routines / sizeof k_routines[0]};
