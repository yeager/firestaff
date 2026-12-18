#include "nexus_v1_saturn_position.h"
#include "nexus_v1_sh2_trig.h"

#include <limits.h>
#include <string.h>

static int32_t motion_long(const uint8_t *p)
{
    uint32_t value = ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
                     ((uint32_t)p[2] << 8) | p[3];
    return value <= INT32_MAX ? (int32_t)value :
        (int32_t)((int64_t)value - INT64_C(4294967296));
}

static void motion_store(uint8_t *p, int32_t value)
{
    uint32_t word = (uint32_t)value;
    p[0] = (uint8_t)(word >> 24);
    p[1] = (uint8_t)(word >> 16);
    p[2] = (uint8_t)(word >> 8);
    p[3] = (uint8_t)word;
}

static int32_t motion_signed(uint32_t value)
{
    return value <= INT32_MAX ? (int32_t)value :
        (int32_t)((int64_t)value - INT64_C(4294967296));
}

int nexus_v1_saturn_travel_step(int32_t remaining, int32_t rate,
    int32_t ticks, Nexus_V1_SaturnTravelStep *output)
{
    Nexus_V1_SaturnTravelStep step;
    if (!output) return 0;
    step.scale = motion_signed((uint32_t)rate * (uint32_t)ticks);
    step.complete = remaining <= step.scale;
    if (step.complete) step.scale = remaining;
    step.remaining = motion_signed((uint32_t)remaining - (uint32_t)step.scale);
    *output = step;
    return 1;
}

static int move_placement(const uint8_t *record, size_t size,
    uint8_t map_width, uint8_t map_height, const uint8_t *dm, size_t dm_size,
    uint16_t angle, int32_t scale, uint8_t *output, size_t capacity,
    int (*move)(const uint8_t *, size_t, uint16_t, int32_t, int32_t *))
{
    uint8_t candidate[16];
    int32_t offsets[3];
    if (!record || size < sizeof(candidate) || !output || capacity < sizeof(candidate))
        return -1;
    memcpy(candidate, record, sizeof(candidate));
    offsets[0] = motion_long(candidate + 8);
    offsets[1] = 0;
    offsets[2] = motion_long(candidate + 12);
    if (!move(dm, dm_size, angle, scale, offsets)) return -1;
    motion_store(candidate + 8, offsets[0]);
    motion_store(candidate + 12, offsets[2]);
    return nexus_v1_saturn_normalize_placement(candidate, sizeof(candidate),
        map_width, map_height, output, capacity);
}

int nexus_v1_saturn_move_placement(const uint8_t *record, size_t size,
    uint8_t map_width, uint8_t map_height, const uint8_t *dm, size_t dm_size,
    uint16_t angle, int32_t scale, uint8_t *output, size_t capacity)
{
    return move_placement(record, size, map_width, map_height, dm, dm_size,
        angle, scale, output, capacity, nexus_v1_sh2_move_horizontal);
}

int nexus_v1_saturn_move_scaled_placement(const uint8_t *record, size_t size,
    uint8_t map_width, uint8_t map_height, const uint8_t *dm, size_t dm_size,
    uint16_t angle, int32_t scale, uint8_t *output, size_t capacity)
{
    return move_placement(record, size, map_width, map_height, dm, dm_size,
        angle, scale, output, capacity, nexus_v1_sh2_move_scaled_horizontal);
}

int nexus_v1_saturn_collision_probe_placement(const uint8_t *record, size_t size,
    uint8_t map_width, uint8_t map_height, const uint8_t *dm, size_t dm_size,
    uint16_t angle, int32_t scale, unsigned index, uint8_t *output, size_t capacity)
{
    uint16_t probe_angle;
    int32_t probe_scale;
    if (!nexus_v1_saturn_collision_probe_parameters(angle, scale, index,
            &probe_angle, &probe_scale)) return -1;
    return nexus_v1_saturn_move_scaled_placement(record, size, map_width,
        map_height, dm, dm_size, probe_angle, probe_scale, output, capacity);
}

int nexus_v1_saturn_travel_placement(const uint8_t *record, size_t size,
    uint8_t map_width, uint8_t map_height, const uint8_t *dm, size_t dm_size,
    uint16_t angle, int32_t remaining, int32_t rate, int32_t ticks,
    uint8_t *output, size_t capacity, Nexus_V1_SaturnTravelStep *travel)
{
    Nexus_V1_SaturnTravelStep step;
    int status;
    if (!travel || !nexus_v1_saturn_travel_step(remaining, rate, ticks, &step))
        return -1;
    status = nexus_v1_saturn_move_scaled_placement(record, size, map_width,
        map_height, dm, dm_size, angle, step.scale, output, capacity);
    if (status < 0) return -1;
    *travel = step;
    return status;
}
