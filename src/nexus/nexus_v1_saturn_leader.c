#include "nexus_v1_saturn_leader.h"

static uint32_t leader_read_long(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | p[3];
}

static void leader_write_long(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)(value >> 24);
    p[1] = (uint8_t)(value >> 16);
    p[2] = (uint8_t)(value >> 8);
    p[3] = (uint8_t)value;
}

int nexus_v1_saturn_leader_select(const uint32_t *health, size_t count,
                                  unsigned current, int previous)
{
    size_t examined;
    unsigned next = current;
    if (!health || !count || count > 4U || current >= count) return -1;
    for (examined = 0; examined < count; ++examined) {
        next = previous ? (next + (unsigned)count - 1U) % (unsigned)count :
                          (next + 1U) % (unsigned)count;
        if (health[next]) return (int)next;
    }
    return -1;
}

int nexus_v1_saturn_leader_cycle(uint8_t *context, size_t context_size,
    uint8_t *roster, size_t roster_size, uint8_t *redraw, size_t redraw_size,
    int previous)
{
    unsigned count, current, next, slot;
    uint32_t index, health[4];
    int selected;
    uint8_t *old_flags, *new_flags;
    if (!context || context_size < NEXUS_SATURN_LEADER_CONTEXT_BYTES ||
        !roster || !redraw || redraw_size < 4U) return -1;
    count = ((unsigned)context[0] << 8) | context[1];
    index = leader_read_long(context + 12);
    if (!count || count > 4U || index >= count ||
        roster_size < count * NEXUS_SATURN_CHAMPION_STRIDE) return -1;
    current = (unsigned)index;
    for (slot = 0; slot < count; ++slot)
        health[slot] = leader_read_long(roster + slot * NEXUS_SATURN_CHAMPION_STRIDE);
    selected = nexus_v1_saturn_leader_select(health, count, current, previous);
    if (selected < 0) return -1;
    next = (unsigned)selected;
    old_flags = roster + current * NEXUS_SATURN_CHAMPION_STRIDE + 0x54U;
    leader_write_long(old_flags, leader_read_long(old_flags) | UINT32_C(0x04008000));
    if (next == current) return 0;
    new_flags = roster + next * NEXUS_SATURN_CHAMPION_STRIDE + 0x54U;
    leader_write_long(new_flags, leader_read_long(new_flags) | UINT32_C(0x04008080));
    leader_write_long(context + 12, next);
    leader_write_long(redraw, leader_read_long(redraw) | UINT32_C(0x50));
    return 1;
}
