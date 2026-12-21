#include "nexus_v1_memory_arenas.h"

static void arena_store(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

static uint32_t arena_bank(uint32_t address)
{
    if (address >= 0x00200000U && address <= 0x002ffff8U) return 0x00200000U;
    if (address >= 0x06000000U && address <= 0x060ffff8U) return 0x06000000U;
    return 0;
}

static uint8_t *arena_pointer(uint8_t *low, uint8_t *high, uint32_t address)
{
    uint32_t bank = arena_bank(address);
    if (!bank || (address & 7U)) return NULL;
    return (bank == 0x00200000U ? low : high) + (address - bank);
}

static int arena_range(uint32_t base, uint32_t bytes)
{
    uint32_t bank = arena_bank(base);
    return bank && !(base & 7U) && bytes >= 8U &&
        (bytes >> 3) <= (bank + 0x100000U - base) / 8U;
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
    uint8_t *first = arena_pointer(low, high, first_base);
    uint8_t *second = arena_pointer(low, high, second_base);
    arena_store(first, first_base);
    arena_store(first + 4, first_bytes >> 3);
    arena_store(second, second_base);
    arena_store(second + 4, second_bytes >> 3);
    arena_store(high + 0x798bc, first_base);
    arena_store(high + 0x798c0, second_base);
    for (size_t offset = 0x798c4; offset < 0x798d0; offset += 4)
        arena_store(high + offset, 0);
    return 1;
}

static uint32_t arena_load(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
        ((uint32_t)p[2] << 8) | p[3];
}

static int arena_node(uint32_t address)
{
    return arena_bank(address) && !(address & 7U);
}

uint32_t nexus_v1_memory_arena_allocate(uint8_t *low, size_t low_size,
    uint8_t *high, size_t high_size, unsigned arena, uint32_t bytes)
{
    uintptr_t l = (uintptr_t)low, h = (uintptr_t)high;
    uint32_t head, link, node, need;
    size_t cursor;
    if (!low || !high || low_size != 0x100000U || high_size != 0x100000U ||
        (l <= h ? h - l < low_size : l - h < high_size) ||
        arena > 1 || !bytes || bytes > 0xfffffff8U) return 0;
    /* The delay slot at 06028208 includes the node's own eight bytes. */
    need = ((bytes + 7U) >> 3) + 1U;
    cursor = 0x798bcU + arena * 4U;
    head = arena_load(high + cursor);
    if (!arena_node(head)) return 0;
    link = head;
    uint32_t bank = arena_bank(head);
    node = arena_load(arena_pointer(low, high, link));
    /* The source walks a circular list and stops on returning to its head.
     * The bound also rejects malformed cycles that omit the head. */
    for (size_t count = 0; count < low_size / 8U; ++count) {
        uint32_t units, next;
        uint8_t *p;
        if (!arena_node(node) || arena_bank(node) != bank) return 0;
        p = arena_pointer(low, high, node);
        units = arena_load(p + 4);
        next = arena_load(p);
        if (!units || units > (bank + 0x100000U - node) / 8U || !arena_node(next) || arena_bank(next) != bank)
            return 0;
        if (units >= need) {
            uint32_t result;
            if (units == need) {
                arena_store(arena_pointer(low, high, link), next);
                result = node;
            } else {
                uint32_t remaining = units - need;
                result = node + remaining * 8U;
                arena_store(p + 4, remaining);
                arena_store(arena_pointer(low, high, result) + 4, need);
            }
            arena_store(high + cursor, link);
            return result + 8U;
        }
        if (node == head) return 0;
        link = node;
        node = next;
    }
    return 0;
}

int nexus_v1_memory_arena_free(uint8_t *low, size_t low_size,
    uint8_t *high, size_t high_size, unsigned arena, uint32_t address)
{
    uintptr_t l = (uintptr_t)low, h = (uintptr_t)high;
    uint32_t head, prev, node, units, end, insertion = 0;
    uint8_t *p;
    size_t cursor;
    if (!low || !high || low_size != 0x100000U || high_size != 0x100000U ||
        (l <= h ? h - l < low_size : l - h < high_size) ||
        arena > 1 || address < 8U || !arena_node(address - 8U)) return 0;
    node = address - 8U;
    uint32_t bank = arena_bank(node);
    p = arena_pointer(low, high, node);
    units = arena_load(p + 4);
    if (!units || units > (bank + 0x100000U - node) / 8U) return 0;
    end = node + units * 8U;
    cursor = 0x798bcU + arena * 4U;
    head = arena_load(high + cursor);
    if (!arena_node(head) || arena_bank(head) != bank) return 0;
    prev = head;
    /* Validate the complete circular list before changing any links. */
    for (size_t count = 0; count < low_size / 8U; ++count) {
        uint32_t next, size, free_end;
        uint8_t *q;
        if (!arena_node(prev)) return 0;
        q = arena_pointer(low, high, prev);
        next = arena_load(q);
        size = arena_load(q + 4);
        if (!arena_node(next) || arena_bank(next) != bank || !size ||
            size > (bank + 0x100000U - prev) / 8U)
            return 0;
        free_end = prev + size * 8U;
        if (node < free_end && prev < end) return 0;
        if ((prev < next && prev < node && node < next) ||
            (prev >= next && (node > prev || node < next))) insertion = prev;
        if (next == head) break;
        prev = next;
        if (count + 1 == low_size / 8U) return 0;
    }
    if (!insertion) return 0;
    prev = insertion;
    {
        uint8_t *previous = arena_pointer(low, high, prev);
        uint32_t next = arena_load(previous);
        if (end == next) {
            uint8_t *following = arena_pointer(low, high, next);
            units += arena_load(following + 4);
            arena_store(p + 4, units);
            arena_store(p, arena_load(following));
        } else {
            arena_store(p, next);
        }
        if (prev + arena_load(previous + 4) * 8U == node) {
            arena_store(previous + 4, arena_load(previous + 4) + units);
            arena_store(previous, arena_load(p));
        } else {
            arena_store(previous, node);
        }
    }
    arena_store(high + cursor, prev);
    return 1;
}
