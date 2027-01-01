#ifndef NEXUS_V1_PLAY_INTERNAL_H
#define NEXUS_V1_PLAY_INTERNAL_H

/*
 * Shared helpers for the native Dungeon Master Nexus rules.
 *
 * Addresses are Saturn addresses. A comment such as "0608ED00" names the
 * DM.BIN routine whose observable effect on memory the function reproduces.
 * tools and tests compare both on the same captured memory.
 */

#include "nexus_v1_play_mem.h"

typedef uint32_t u32;
typedef int32_t s32;
typedef int64_t s64;
typedef uint64_t u64;

#define r8u nx_ru8
#define r8s nx_r8
#define r16u nx_ru16
#define r16s nx_r16
#define r32 nx_ru32
#define r32s nx_r32
#define w8 nx_w8
#define w16 nx_w16
#define w32 nx_w32

static inline u32 add32(u32 a, u32 v) { v += nx_ru32(a); nx_w32(a, v); return v; }
static inline u32 add16(u32 a, u32 v) { v += nx_ru16(a); nx_w16(a, v); return v; }
static inline u32 add8(u32 a, u32 v) { v += nx_ru8(a); nx_w8(a, v); return v; }

/* 16.16 product and quotient (060873B0, 060873C4). */
static inline s32 fxmul(s32 a, s32 b) { return (s32)(((s64)a * b) >> 16); }
s32 nx_div64(s64 num, s32 den);          /* saturating like the DIVU */
static inline s32 fxdiv(s32 a, s32 b) { return nx_div64((s64)((u64)(s64)a << 16), b); }
static inline s32 sdiv(s32 a, s32 b) { return b ? (s32)((s64)a / b) : 0; }
static inline s32 smod(s32 a, s32 b) { return b ? (s32)((s64)a % b) : 0; }

s32 nx_cos(u32 angle);                   /* 06087424 */
s32 nx_sin(u32 angle);                   /* 06087450 */
s32 nx_atan2(s32 y, s32 x);              /* 0608845E */
s32 nx_sqrt(s32 v);                      /* 06088FD8 */

/* Bit field at a memory address, counted from the top bit (06041928, 060418C0). */
static inline u32 nx_bits(u32 a, u32 start, u32 width)
{ return (r32(a) << start) >> (32u - width); }
static inline void nx_set_bits(u32 a, u32 start, u32 width, u32 v)
{
    u32 shift = 32u - start - width, mask = ((1u << width) - 1u) << shift;
    w32(a, (r32(a) & ~mask) | ((v << shift) & mask));
}

static inline s32 half16(s32 v) { return (int16_t)(v / 2); }
static inline s32 nx_abs(s32 v) { return v < 0 ? -v : v; }
/* Low 16 bits as the signed word the original keeps in a register. */
static inline s32 sx(u32 v) { return (int16_t)v; }

/* The original stops with file and line; count it and carry on. */
static inline void nx_failed(void) { g_nx->bad_count++; }

enum { NX_NONE = 0xffffffffu, NX_LEVEL = 0x0606457cu, NX_REDRAW = 0x06064578u };

/* Level header fields. */
static inline u32 level(u32 off) { return r32(NX_LEVEL) + off; }
static inline u32 level_width(void) { return r8u(level(2)); }
static inline u32 level_height(void) { return r8u(level(3)); }
/* Signed ten-bit cell height in 1/1024 squares. */
static inline s32 cell_height(u32 cell)
{ return (s32)((r16u(cell + 2u) & 0x3ffu) << 22) >> 11; }

/* Entry point of the loaded level program (SLEVxx.BIN at 00200000). */
u32 nx_level_event(u32 index, u32 arg);

#include "nexus_v1_play_protos.h"

/* The mouse in menus and lists, which the original does not have. Its own
 * event numbers end at 3C. */
enum { NX_EVENT_PICK = 0x7e };
void nx_menu_pick(s32 x, s32 y);
s32 nx_name_pick(s32 col, s32 row);

#endif
