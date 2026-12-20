#include "nexus_v1_memory_arenas.h"

static void arena_store(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

static int arena_range(uint32_t base, uint32_t bytes)
{
    return base >= 0x00200000U && base <= 0x002ffff8U && !(base & 7U) &&
        bytes >= 8U && (bytes >> 3) <= (0x00300000U - base) / 8U;
}

int nexus_v1_memory_arenas_initialize(uint8_t *low, size_t low_size,
    uint8_t *high, size_t high_size, uint32_t first_base, uint32_t first_bytes,
    uint32_t second_base, uint32_t second_bytes)
{
    uintptr_t l = (uintptr_t)low, h = (uintptr_t)high;
    uint32_t first_end, second_end;
    if (!low || !high || low_size != 0x100000U || high_size != 0x100000U ||
        (l <= h ? h - l < low_size : l - h < high_size) ||
        !arena_range(first_base, first_bytes) || !arena_range(second_base, second_bytes))
        return 0;
    first_end = first_base + (first_bytes & ~7U);
    second_end = second_base + (second_bytes & ~7U);
    if (first_base < second_end && second_base < first_end) return 0;
    /* 060281C2 stores each base and its size in units of eight.
     * 060281A4 clears the three allocator bookkeeping words. */
    arena_store(low + (first_base - 0x00200000U), first_base);
    arena_store(low + (first_base - 0x00200000U) + 4, first_bytes >> 3);
    arena_store(low + (second_base - 0x00200000U), second_base);
    arena_store(low + (second_base - 0x00200000U) + 4, second_bytes >> 3);
    arena_store(high + 0x798bc, first_base);
    arena_store(high + 0x798c0, second_base);
    for (size_t offset = 0x798c4; offset < 0x798d0; offset += 4)
        arena_store(high + offset, 0);
    return 1;
}
