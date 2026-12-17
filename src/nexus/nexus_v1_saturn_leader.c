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

int nexus_v1_saturn_leader_cycle(uint8_t *context, size_t context_size,
    uint8_t *roster, size_t roster_size, uint8_t *redraw, size_t redraw_size,
    int previous)
{
    unsigned count, current, next, examined;
    uint32_t index;
    uint8_t *old_flags, *new_flags;
    if (!context || context_size < NEXUS_SATURN_LEADER_CONTEXT_BYTES ||
        !roster || !redraw || redraw_size < 4U) return -1;
    count = ((unsigned)context[0] << 8) | context[1];
    index = leader_read_long(context + 12);
    if (!count || count > 4U || index >= count ||
        roster_size < count * NEXUS_SATURN_CHAMPION_STRIDE) return -1;
    current = (unsigned)index;
    next = current;
    /* The retail loop tests the first longword of each champion record. */
    for (examined = 0; examined < count; ++examined) {
        next = previous ? (next + count - 1U) % count : (next + 1U) % count;
        if (leader_read_long(roster + next * NEXUS_SATURN_CHAMPION_STRIDE))
            break;
    }
    if (examined == count) return -1;
    old_flags = roster + current * NEXUS_SATURN_CHAMPION_STRIDE + 0x54U;
    leader_write_long(old_flags, leader_read_long(old_flags) | UINT32_C(0x04008000));
    if (next == current) return 0;
    new_flags = roster + next * NEXUS_SATURN_CHAMPION_STRIDE + 0x54U;
    leader_write_long(new_flags, leader_read_long(new_flags) | UINT32_C(0x04008080));
    leader_write_long(context + 12, next);
    leader_write_long(redraw, leader_read_long(redraw) | UINT32_C(0x50));
    return 1;
}
