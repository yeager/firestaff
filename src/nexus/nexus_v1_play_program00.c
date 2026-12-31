/* SLEV00.BIN: the forest of the title. */

#include "nexus_v1_play_program.h"

enum { ARGS = 0x002007f8, STORE = 0x002007ec, COUNT = 0x002007f0, CODE = 0x00000000, FAULT = 0x002007f4 };
#include "nexus_v1_play_program.inc"


/* 00200054: the level begins. */
static u32 p_200054(u32 p)
{
    if (begin(p, 0x20, 0x0020076cu, 1) == 0) ASK(QUEUE, 0, 0x1200u, 0x7070000u);
    return 0;
}

static u32 p_2000c2(void)
{
    ASK(QUEUE, 0, 0xe05u, 0xa01a0000u);
    ASK(QUEUE, 0, 0xf1002u, 0);
    return 0;
}

static u32 p_200134(void)
{
    ASK(QUEUE, 0, 0x820u, 0x1b010000u);
    ASK(QUEUE, 0, 0xc81003u, 0);
    return 0;
}

static u32 p_20017e(void)
{
    ASK(LEAVE, 1, 0x1du, 0x2fu, 0x80u, 0);
    return 0;
}

static const Routine k_routines[] = {
    {0x00200054, (Any)p_200054, 1}, {0x002000c2, (Any)p_2000c2, 0}, {0x00200134, (Any)p_200134, 0}, {0x0020017e, (Any)p_20017e, 0},
};
const NxProgram nx_program_00 = {0x002007f4, 0x002008fc, 26, k_routines, sizeof k_routines / sizeof k_routines[0]};
