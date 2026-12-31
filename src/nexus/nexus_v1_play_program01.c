/* SLEV01.BIN: the first level, with the mirrors of the champions. */

#include "nexus_v1_play_program.h"

enum { ARGS = 0x0020116c, STORE = 0x00201160, COUNT = 0x00201164, CODE = 0x0020126c, FAULT = 0x00201168 };
#include "nexus_v1_play_program.inc"

static u32 mirror(u32 picture, u32 x, u32 y, u32 item, u32 thing);
static void p_200822(s32 p1);

/* 00200054: the level begins. */
static u32 p_200054(u32 p)
{
    u32 kind = begin(p, 0x20, 0x002010e0u, 3);
    if (kind < 2u) ASK(NODE, 0xf);
    if (kind == 0) {
        CREATE(0x09, 0x18, 0xf, 1, 1, NX_NONE, NX_NONE, 0);
        CREATE(0x07, 0x1a, 0xf, 1, 1, NX_NONE, NX_NONE, 0);
        CREATE(0x26, 0x19, 0xf, 1, 1, NX_NONE, NX_NONE, 0);
        CREATE(0x24, 0x1b, 0xf, 1, 1, NX_NONE, NX_NONE, 0);
    }
    return 0;
}

static u32 p_20019c(u32 p1) { return say(p1, 3); }
static u32 p_2001c2(u32 p1) { return say(p1, 5); }
static u32 p_2001e8(u32 p1) { return say(p1, 4); }

static u32 p_20020e(void)
{
    s32 i3;
    i3 = ASK(FIND, 4, 0, 0);
    if (i3 != 0) {
        ASK(QUEUE, 0, 0x822u, 0x1a020000u);
    }
    return 0;
}

static u32 p_20026c(void)
{
    s32 i2;
    i2 = var(0x301);
    if (i2 == 0) {
        set_var(0x301, 1);
        ASK(QUEUE, 0, 0x1200u, 0x9060000u);
        ASK(QUEUE, 0, 0xf01u);
        i2 = ASK(FIND, 0xau, 0, 0);
        if (r16s(i2 + 0x10) != 0x8000) {
            w16(i2 + 8, -0x8000 - r16s(i2 + 0x10));
            w16(i2 + 10, r16s(i2 + 8) >> 6);
            if (r16s(i2 + 10) == 0) { w16(i2 + 10, r16u(i2 + 8)); }
            w8(i2 + 3, r8u(i2 + 3) | 2);
        }
        ASK(QUEUE, 0, 0xe04u, 0x18280000u);
        p_200822(0);
        ASK(QUEUE, 0, 0xf04ffu, 0xfe000000u);
        ASK(QUEUE, 0, 0x1e04ffu, 0xfe000000u);
        ASK(QUEUE, 0, 0x2d04ffu, 0xfe000000u);
        ASK(QUEUE, 0, 0x3c04ffu, 0xfe000000u);
        return 0;
    }
    return 0xff02u;
}

static u32 p_200374(u32 p1) { return mirror(0, 0x13, 0x1f, 0x30, p1); }
static u32 p_2003d4(u32 p1) { return mirror(1, 0x10, 0x20, NX_NONE, p1); }
static u32 p_2003f0(u32 p1) { return mirror(2, 0x16, 0x1a, NX_NONE, p1); }
static u32 p_20040c(u32 p1) { return mirror(3, 0x13, 0x1b, NX_NONE, p1); }
static u32 p_200428(u32 p1) { return mirror(4, 0x16, 0x20, NX_NONE, p1); }
static u32 p_200444(u32 p1) { return mirror(5, 0xf, 0x13, 0x30, p1); }
static u32 p_200460(u32 p1) { return mirror(6, 0xd, 0x13, 0x25, p1); }
static u32 p_20047c(u32 p1) { return mirror(7, 0x19, 0x15, 0x20, p1); }
static u32 p_200498(u32 p1) { return mirror(8, 0x10, 7, 0x30, p1); }
static u32 p_2004b4(u32 p1) { return mirror(9, 0x10, 9, 0x25, p1); }
static u32 p_2004d0(u32 p1) { return mirror(10, 0x1a, 0x14, 0x34, p1); }
static u32 p_2004ec(u32 p1) { return mirror(0xb, 0x10, 0x1a, NX_NONE, p1); }
static u32 p_200508(u32 p1) { return mirror(0xc, 0x1a, 0x16, 0x26, p1); }
static u32 p_200524(u32 p1) { return mirror(0xd, 0x1b, 0x15, 0x2d, p1); }
static u32 p_200540(u32 p1) { return mirror(0xe, 0x16, 0x11, NX_NONE, p1); }
static u32 p_20055c(u32 p1) { return mirror(0xf, 0x16, 0xb, NX_NONE, p1); }
static u32 p_200578(u32 p1) { return mirror(0x10, 0x17, 0xe, 0x30, p1); }
static u32 p_200594(u32 p1) { return mirror(0x11, 0x15, 0xe, 0x25, p1); }
static u32 p_2005b0(u32 p1) { return mirror(0x12, 0xb, 0x23, NX_NONE, p1); }
static u32 p_2005cc(u32 p1) { return mirror(0x13, 0x20, 0x20, NX_NONE, p1); }
static u32 p_2005e8(void)
{
    ASK(LEAVE, 2, 7, 0x12u, 0x80u, 0);
    return SHUT;
}

static u32 p_20061c(u32 p1)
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

static u32 p_20068e(void)
{
    s32 i2;
    i2 = ASK(FIND, 4, 0, 0);
    if (i2 != 0) {
        ASK(QUEUE, 0, 0x81eu, 0x10010000u);
    }
    return 0;
}

static u32 p_2006ce(void)
{
    s32 i2;
    u32 u3;
    i2 = ASK(FIND, 4, 0, 0);
    u3 = 0x19020000u;
    if (i2 != 0) {
        u3 = ASK(QUEUE, 0, 0x80bu, 0x19020000u);
        return u3;
    }
    return 0;
}

/* 00200730: the picture is over; the champion was taken: open the mirror's
 * cell and leave what the champion carried. */
static u32 p_200730(u32 taken)
{
    u32 x, y, item;
    if (!taken) return 0;
    ASK(QUEUE, 0, 0x51c, 0xffff7800u);
    x = var(0x200); y = var(0x100); item = var(0);
    if (item == 0xffu) item = NX_NONE;
    set_var(0x300, 0);
    return ASK(QUEUE, 0, 0x701, x << 24 | y << 16 | (item & 0xffffu));
}

/* 002007B2: a mirror with a champion, when there is room for one more. */
static u32 mirror(u32 picture, u32 x, u32 y, u32 item, u32 thing)
{
    if (PRESSED(thing) && !var(0x300) && (s32)ASK(FIND, 4, 0, 0) < 4) {
        ASK(PICTURE, picture, 0x00200730u);
        set_var(0x200, x); set_var(0x100, y); set_var(0, item);
    }
    return 1;
}

static void p_200822(s32 p1)
{
    u32 u3, u4;
    w16(0x201324u + 2, 0x1b3);
    if (p1 == 0) {
        w16(0x201324u + 0xc, 8);
        u4 = 0x1eu;
    } else {
        w16(0x201324u + 0xc, 0xfff8);
        u4 = 0x1fu;
    }
    w8(0x201324u + 1, u4);
    u3 = ASK_AT(ANIMATE, 0x201324u);
    ASK(QUEUE, 0, (u3 & 0xffu) | 0x10900);
}

static u32 p_200894(void)
{
    ASK(QUEUE, 0, 0x3c1020u, 0);
    return 0;
}

static u32 p_2008b4(void)
{
    ASK(QUEUE, 0, 0xf00u);
    ASK(QUEUE, 0, 0xf04ffu, 0xff000000u);
    ASK(QUEUE, 0, 0x1e04ffu, 0xff000000u);
    ASK(QUEUE, 0, 0x2d04ffu, 0xff000000u);
    ASK(QUEUE, 0, 0x3c04ffu, 0xff000000u);
    return 0;
}

static u32 p_20092c(u32 p1)
{
    s32 c3, i2;
    c3 = r8s(p1);
    if (c3 == 0) {
        ASK(MESSAGE, 0);
        c3 = 1;
    } else {
        if (c3 == 0x01) {
            i2 = ASK(FIND, 8, 0, 0);
            if (i2 != 0) { return 10; }
            w8(p1, 0x02);
            return 0x3c;
        }
        if (c3 != 0x02) {
            if (c3 == 0x03) {
                i2 = ASK(FIND, 8, 0, 0);
                if (i2 != 0) { return 10; }
                w8(p1, 0x04);
                return 0x3c;
            }
            if (c3 != 0x04) { return 10; }
            p_200822(1);
            return 0;
        }
        ASK(MESSAGE, 1);
        c3 = 3;
    }
    w8(p1, c3);
    return 10;
}

static u32 p_2009ea(u32 p1) { return say(p1, 0x55u); }
static u32 p_200a10(u32 p1) { return say(p1, 0x54u); }
static u32 p_200a36(u32 p1) { return say(p1, 0x53u); }
static u32 p_200a5c(u32 p1) { return say(p1, 0x52u); }
static u32 p_200a82(u32 p1) { return say(p1, 0x59u); }
static u32 p_200aa8(u32 p1) { return say(p1, 0x58u); }
static u32 p_200ace(u32 p1) { return say(p1, 0x57u); }
static u32 p_200af4(u32 p1) { return say(p1, 0x56u); }

static u32 p_200b1a(void) { return SHUT; }

static const Routine k_routines[] = {
    {0x00200054, (Any)p_200054, 1}, {0x0020019c, (Any)p_20019c, 1}, {0x002001c2, (Any)p_2001c2, 1}, {0x002001e8, (Any)p_2001e8, 1},
    {0x0020020e, (Any)p_20020e, 0}, {0x0020026c, (Any)p_20026c, 0}, {0x00200374, (Any)p_200374, 1}, {0x002003d4, (Any)p_2003d4, 1},
    {0x002003f0, (Any)p_2003f0, 1}, {0x0020040c, (Any)p_20040c, 1}, {0x00200428, (Any)p_200428, 1}, {0x00200444, (Any)p_200444, 1},
    {0x00200460, (Any)p_200460, 1}, {0x0020047c, (Any)p_20047c, 1}, {0x00200498, (Any)p_200498, 1}, {0x002004b4, (Any)p_2004b4, 1},
    {0x002004d0, (Any)p_2004d0, 1}, {0x002004ec, (Any)p_2004ec, 1}, {0x00200508, (Any)p_200508, 1}, {0x00200524, (Any)p_200524, 1},
    {0x00200540, (Any)p_200540, 1}, {0x0020055c, (Any)p_20055c, 1}, {0x00200578, (Any)p_200578, 1}, {0x00200594, (Any)p_200594, 1},
    {0x002005b0, (Any)p_2005b0, 1}, {0x002005cc, (Any)p_2005cc, 1}, {0x002005e8, (Any)p_2005e8, 0}, {0x0020061c, (Any)p_20061c, 1},
    {0x0020068e, (Any)p_20068e, 0}, {0x002006ce, (Any)p_2006ce, 0}, {0x00200730, (Any)p_200730, 1},
    {0x00200894, (Any)p_200894, 0}, {0x002008b4, (Any)p_2008b4, 0}, {0x0020092c, (Any)p_20092c, 1},
    {0x002009ea, (Any)p_2009ea, 1}, {0x00200a10, (Any)p_200a10, 1}, {0x00200a36, (Any)p_200a36, 1}, {0x00200a5c, (Any)p_200a5c, 1},
    {0x00200a82, (Any)p_200a82, 1}, {0x00200aa8, (Any)p_200aa8, 1}, {0x00200ace, (Any)p_200ace, 1}, {0x00200af4, (Any)p_200af4, 1},
    {0x00200b1a, (Any)p_200b1a, 0},
};
const NxProgram nx_program_01 = {0x00201168, 0x00201270, 44, k_routines, sizeof k_routines / sizeof k_routines[0]};
