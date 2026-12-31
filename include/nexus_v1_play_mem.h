#ifndef NEXUS_V1_PLAY_MEM_H
#define NEXUS_V1_PLAY_MEM_H

/*
 * Memory model shared by the native Dungeon Master Nexus game rules.
 *
 * The retail game keeps its whole state in Saturn work RAM. The native rules
 * keep the same layout (big-endian, same addresses), so that level data loaded
 * from the player's own disc can be used unchanged and every native routine can
 * be compared with the retail one on identical memory. Comments cite the
 * DM.BIN address of the retail routine that a native one implements.
 */

#include <stdint.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Nexus_V1_PlayMemory {
    uint8_t hi[0x100000];    /* 0x06000000 high work RAM */
    uint8_t lo[0x100000];    /* 0x00200000 low work RAM */
    uint8_t vdp1[0x80000];   /* 0x05c00000 sprite memory */
    uint8_t vdp2[0x80000];   /* 0x05e00000 background memory */
    uint8_t cram[0x1000];    /* 0x05f00000 colour memory */
    uint8_t vdp2_regs[0x200];/* 0x05f80000 */
    uint8_t vdp1_regs[0x20]; /* 0x05d00000 */
    uint8_t cart[0x20];
    uint8_t sink[16];        /* unmapped accesses */
    uint32_t bad_access;     /* last unmapped address, 0 when none */
    uint32_t bad_count;
    uint32_t missing_routine; /* last routine without a native version */
    uint32_t missing_count;
    uint32_t stack;          /* scratch area for by-reference locals */
} Nexus_V1_PlayMemory;

extern Nexus_V1_PlayMemory *g_nx;

/* Address translation; cache-through mirrors map to the same bytes. */
uint8_t *nx_slow(uint32_t a, int write);

static inline uint8_t *nx_p(uint32_t a)
{
    uint32_t b = a & 0x1fffffffu;
    if ((b >> 20) == 0x060u) return g_nx->hi + (b & 0xfffffu);
    if ((b >> 20) == 0x002u) return g_nx->lo + (b & 0xfffffu);
    return nx_slow(a, 0);
}

static inline uint8_t nx_ru8(uint32_t a) { return *nx_p(a); }
static inline int8_t nx_r8(uint32_t a) { return (int8_t)*nx_p(a); }
static inline uint16_t nx_ru16(uint32_t a)
{ const uint8_t *p = nx_p(a); return (uint16_t)((p[0] << 8) | p[1]); }
static inline int16_t nx_r16(uint32_t a) { return (int16_t)nx_ru16(a); }
static inline uint32_t nx_ru32(uint32_t a)
{ const uint8_t *p = nx_p(a);
  return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3]; }
static inline int32_t nx_r32(uint32_t a) { return (int32_t)nx_ru32(a); }
static inline void nx_w8(uint32_t a, uint32_t v) { *nx_p(a) = (uint8_t)v; }
static inline void nx_w16(uint32_t a, uint32_t v)
{ uint8_t *p = nx_p(a); p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }
#ifndef NEXUS_V1_PLAY_REFERENCE
static inline void nx_w32(uint32_t a, uint32_t v)
{ uint8_t *p = nx_p(a); p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16);
  p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v; }
#else
void nx_w32(uint32_t a, uint32_t v);
#endif

static inline void nx_copy(uint32_t dst, uint32_t src, uint32_t n)
{ while (n--) { nx_w8(dst++, nx_ru8(src++)); } }
static inline void nx_fill(uint32_t dst, uint32_t v, uint32_t n)
{ while (n--) nx_w8(dst++, v); }

/* Scratch for locals whose address the retail code passes around. */
static inline uint32_t nx_push(uint32_t n)
{ g_nx->stack -= (n + 3u) & ~3u; return g_nx->stack; }
static inline void nx_pop(uint32_t n) { g_nx->stack += (n + 3u) & ~3u; }

/* Calls through retail function pointers (event tables, level handlers). */
uint32_t nx_call(uint32_t address, uint32_t a, uint32_t b, uint32_t c, uint32_t d);
uint32_t nx_calln(uint32_t address, int count, const uint32_t *args);
/* Returns 0 when no native version of the routine exists. */
int nexus_v1_play_dispatch(uint32_t address, int count, const uint32_t *args, uint32_t *result);
int nexus_v1_play_has_routine(uint32_t address);

#ifdef __cplusplus
}
#endif
#endif
