#include "nexus_v1_saturn_position.h"
#include "nexus_v1_dungeon.h"
#include "nexus_v1_movement.h"

#include <limits.h>
#include <stddef.h>
#include <string.h>

static int16_t saturn_signed_byte(uint8_t value)
{
    return value < 128U ? (int16_t)value : (int16_t)((int)value - 256);
}

int nexus_v1_saturn_point_in_bounds(int16_t x, int16_t z,
    const Nexus_V1_SaturnCellBounds *bounds)
{
    if (!bounds) return -1;
    return x >= bounds->x1 && x <= bounds->x2 &&
           z >= bounds->z1 && z <= bounds->z2;
}

static int32_t saturn_word_difference(int16_t a, int16_t b)
{
    uint16_t word = (uint16_t)((uint16_t)a - (uint16_t)b);
    return word < 0x8000U ? (int32_t)word : (int32_t)word - 65536;
}

static int32_t saturn_cross_product(Nexus_V1_SaturnPoint a,
    Nexus_V1_SaturnPoint b, Nexus_V1_SaturnPoint c)
{
    int32_t bx = saturn_word_difference(b.x, a.x);
    int32_t bz = saturn_word_difference(b.z, a.z);
    int32_t cx = saturn_word_difference(c.x, a.x);
    int32_t cz = saturn_word_difference(c.z, a.z);
    return bx * cz - bz * cx;
}

static int saturn_projection_overlaps(int16_t a, int16_t b, int16_t c, int16_t d)
{
    if (a > b) { int16_t t = a; a = b; b = t; }
    if (c > d) { int16_t t = c; c = d; d = t; }
    return a <= d && c <= b;
}

int nexus_v1_saturn_segments_cross(const Nexus_V1_SaturnPoint first[2],
    const Nexus_V1_SaturnPoint second[2])
{
    int32_t c, d;
    if (!first || !second) return -1;
    if (!saturn_projection_overlaps(first[0].x, first[1].x, second[0].x, second[1].x) ||
        !saturn_projection_overlaps(first[0].z, first[1].z, second[0].z, second[1].z))
        return 0;
    c = saturn_cross_product(first[0], first[1], second[0]);
    d = saturn_cross_product(first[0], first[1], second[1]);
    return (c < 0 && d > 0) || (c > 0 && d < 0);
}

int32_t nexus_v1_saturn_bounds_entry(const Nexus_V1_SaturnPoint path[2],
    const Nexus_V1_SaturnCellBounds *bounds)
{
    Nexus_V1_SaturnPoint corners[4], edge[2];
    static const int32_t angles[4] = {0xc000, 0x8000, 0x4000, 0};
    unsigned i;
    if (!path || !bounds ||
        nexus_v1_saturn_point_in_bounds(path[1].x, path[1].z, bounds) != 1)
        return -1;
    corners[0].x = bounds->x1; corners[0].z = bounds->z1;
    corners[1].x = bounds->x2; corners[1].z = bounds->z1;
    corners[2].x = bounds->x2; corners[2].z = bounds->z2;
    corners[3].x = bounds->x1; corners[3].z = bounds->z2;
    for (i = 0; i < 4; ++i) {
        edge[0] = corners[i];
        edge[1] = corners[(i + 1U) % 4U];
        if (nexus_v1_saturn_segments_cross(path, edge) == 1) return angles[i];
    }
    return -1;
}

int nexus_v1_saturn_cell_bounds(const uint8_t *cell, size_t cell_size,
    const uint8_t *table, size_t table_size, Nexus_V1_SaturnCellBounds *bounds)
{
    Nexus_V1_SaturnCellBounds result;
    unsigned ref;
    const uint8_t *record;
    if (!cell || cell_size < 8 || !bounds) return -1;
    /* SH-2 0x0601b1d6..0x0601b1ee skips cells with byte 4 bit 3
     * set, or a zero low-12-bit reference. */
    if (cell[4] & 8U) return 1;
    ref = ((unsigned)cell[6] & 15U) << 8 | cell[7];
    if (!ref) return 1;
    if (ref == 0xfffU) {
        /* 0x0601b200..0x0601b210 stores the full-cell bounds. */
        result.x1 = result.z1 = -40;
        result.x2 = result.z2 = 40;
    } else {
        /* 0x0601b212..0x0601b232 reads four signed bytes at ref * 4. */
        if (!table || ref >= table_size / 4U) return -1;
        record = table + ref * 4U;
        result.x1 = saturn_signed_byte(record[0]);
        result.z1 = saturn_signed_byte(record[1]);
        result.x2 = saturn_signed_byte(record[2]);
        result.z2 = saturn_signed_byte(record[3]);
    }
    *bounds = result;
    return 0;
}

static int32_t position_axis(int16_t grid, int32_t offset)
{
    /* SH-2 0x0601abd4..0x0601ac02 multiplies the signed grid
     * word by 0x14000 and the offset by 0x400 in 16.16. */
    int64_t scaled = offset / 64;
    int64_t sum;
    uint32_t word;
    if (offset < 0 && offset % 64 != 0) --scaled;
    sum = (int64_t)grid * 0x14000 + scaled + 0xa000;
    word = (uint32_t)sum;
    if (word > INT32_MAX) return (int32_t)((int64_t)word - INT64_C(4294967296));
    return (int32_t)word;
}

int nexus_v1_saturn_position(int16_t grid_x, int16_t grid_z,
                              int32_t offset_x, int32_t offset_z,
                              int32_t output_xz[2])
{
    if (!output_xz) return 0;
    output_xz[0] = position_axis(grid_x, offset_x);
    output_xz[1] = position_axis(grid_z, offset_z);
    return 1;
}

static int32_t placement_long(const uint8_t *p)
{
    uint32_t value = ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
                     ((uint32_t)p[2] << 8) | p[3];
    return value <= INT32_MAX ? (int32_t)value :
        (int32_t)((int64_t)value - INT64_C(4294967296));
}

static int16_t placement_word(const uint8_t *p)
{
    unsigned value = ((unsigned)p[0] << 8) | p[1];
    return (int16_t)(value < 0x8000u ? (int)value : (int)value - 65536);
}

static int16_t saturn_wrap_word(int32_t value)
{
    uint16_t word = (uint16_t)value;
    return word < 0x8000U ? (int16_t)word : (int16_t)((int32_t)word - 65536);
}

int nexus_v1_saturn_collision_cell_rejected(const uint8_t *cell, size_t cell_size,
    const uint8_t *destination, size_t destination_size,
    const uint8_t *origin, size_t origin_size)
{
    if (!cell || cell_size < 8 || !destination || destination_size < 16 ||
        !origin || origin_size < 16) return -1;
    /* The low bit of cell byte 1 selects the same-grid early return.
     * With that bit clear the source instead tests origin bytes 4 and 5. */
    if (cell[1] & 1U)
        return memcmp(destination, origin, 4) == 0 && origin[5] != 0;
    return origin[4] != 0 && origin[5] == 0;
}

int32_t nexus_v1_saturn_cell_motion_collision(const uint8_t *previous,
    size_t previous_size, const uint8_t *proposed, size_t proposed_size,
    const Nexus_V1_SaturnCellBounds *bounds)
{
    Nexus_V1_SaturnPoint path[2];
    if (!previous || previous_size < 16 || !proposed || proposed_size < 16 || !bounds)
        return -1;
    path[1].x = placement_word(previous + 8);
    path[1].z = placement_word(previous + 12);
    /* A low byte of 0x80 in the final bound selects the circle path. */
    if (((uint16_t)bounds->z2 & 0xffU) == 0x80U) {
        int64_t dx = (int32_t)path[1].x - bounds->x1;
        int64_t dz = (int32_t)path[1].z - bounds->z1;
        uint32_t sum = (uint32_t)(dx * dx + dz * dz);
        int32_t distance = sum <= INT32_MAX ? (int32_t)sum :
            (int32_t)((int64_t)sum - INT64_C(4294967296));
        int32_t radius = bounds->x2;
        return distance <= radius * radius ? 1 : -1;
    }
    path[0].x = saturn_wrap_word(placement_word(proposed + 8) +
        ((int32_t)placement_word(proposed) - placement_word(previous)) * 80);
    path[0].z = saturn_wrap_word(placement_word(proposed + 12) +
        ((int32_t)placement_word(proposed + 2) - placement_word(previous + 2)) * 80);
    return nexus_v1_saturn_bounds_entry(path, bounds);
}

int nexus_v1_saturn_collision_probe_mask(const int32_t *results, size_t count)
{
    unsigned mask = 0;
    size_t i;
    if (!results || count != 5) return -1;
    /* SH-2 0601922c..0601923a sets one bit per result other than -1.
     * The bit setter at 06041da4 rotates the value by the probe index. */
    for (i = 0; i < count; ++i)
        if (results[i] != -1) mask |= 1U << i;
    return (int)mask;
}

int nexus_v1_saturn_collision_probe_parameters(uint16_t angle, int32_t scale,
    unsigned index, uint16_t *angle_out, int32_t *scale_out)
{
    uint32_t product;
    if (!angle_out || !scale_out || index >= 5 || scale < 0) return 0;
    /* 06019194..060191ea advances by 0x1555 from angle - 0x2aaa.
     * The first and last probes multiply the scale by 0x11999. */
    *angle_out = (uint16_t)((uint32_t)angle + index * 0x1555U - 0x2aaaU);
    if (index == 0 || index == 4) {
        product = (uint32_t)(((uint64_t)(uint32_t)scale * 0x11999U) >> 16);
        *scale_out = product <= INT32_MAX ? (int32_t)product :
            (int32_t)((int64_t)product - INT64_C(4294967296));
    } else {
        *scale_out = scale;
    }
    return 1;
}

int nexus_v1_saturn_collision_fixed_response(unsigned mask,
    const uint16_t *secondary, size_t count, uint32_t *response)
{
    /* 06019290..060192ae routes the special masks elsewhere.
     * 06019400..06019418 tests the three source scratch words. */
    if (!secondary || count < 3 || !response || !mask || mask > 31 ||
        mask == 1 || mask == 2 || mask == 3 || mask == 8 ||
        mask == 16 || mask == 24) return 0;
    *response = secondary[0] == 0xffffU && secondary[1] == 0xffffU &&
        secondary[2] == 0xffffU ? 2U : 0x22U;
    return 1;
}

static int32_t saturn_collision_axis_distance(int32_t first, int32_t second)
{
    int32_t difference = first - second;
    if (saturn_wrap_word((uint16_t)difference) < 0) difference = -difference;
    if (saturn_wrap_word((uint16_t)difference) > 0x4000) difference = 0x8000 - difference;
    return saturn_wrap_word((uint16_t)difference);
}

int nexus_v1_saturn_collision_last_probe_response(unsigned mask,
    uint16_t requested, uint16_t hit, uint16_t secondary, uint32_t *response)
{
    int32_t reference, edge, parallel, perpendicular;
    uint16_t selected;
    if (!response || mask != 0x10U || hit == 0xffffU) return 0;
    /* 060192b2..06019300 compares the source axis distances at
     * 06017bac and chooses the nearer of the hit and its perpendicular. */
    reference = saturn_wrap_word((uint16_t)(requested - 0x1555U));
    edge = saturn_wrap_word(hit);
    parallel = saturn_collision_axis_distance(reference, edge);
    perpendicular = saturn_collision_axis_distance(reference, edge + 0x4000);
    selected = (uint16_t)(perpendicular >= parallel ? edge : edge + 0x4000);
    *response = ((uint32_t)selected << 16) | (secondary == 0xffffU ? 0x1aU : 0x3aU);
    return 1;
}

int nexus_v1_saturn_collision_angle_response(unsigned mask, uint16_t requested,
    const uint16_t *hits, const uint16_t *secondary, size_t count,
    uint16_t scratch, uint32_t *response)
{
    int32_t reference, a, b;
    uint16_t selected, flags;
    unsigned index;
    if (!hits || !secondary || count < 5 || !response) return 0;
    if (mask == 16)
        return nexus_v1_saturn_collision_last_probe_response(mask, requested,
            hits[4], secondary[4], response);
    if (mask == 1 || mask == 2 || mask == 8) {
        index = mask == 1 ? 0 : mask == 2 ? 1 : 3;
        if (hits[index] == 0xffffU) return 0;
        /* 060192b2..06019300 and 0601935e..060193a6 select
         * the nearer of the hit angle and its perpendicular. */
        reference = saturn_wrap_word((uint16_t)(requested +
            (mask == 8 ? -0x1555 : 0x1555)));
        a = saturn_wrap_word(hits[index]);
        if (mask == 8) flags = scratch == 0xffffU ? 0x1a : 0x3a;
        else flags = secondary[index] == 0xffffU ? 0x12 : 0x32;
        selected = (uint16_t)(saturn_collision_axis_distance(reference, a + 0x4000) >=
            saturn_collision_axis_distance(reference, a) ? a : a + 0x4000);
    } else if (mask == 3 || mask == 24) {
        index = mask == 3 ? 0 : 3;
        if (hits[index] == 0xffffU || hits[index + 1] == 0xffffU) return 0;
        a = saturn_wrap_word(hits[index]);
        b = saturn_wrap_word(hits[index + 1]);
        /* 06019310..0601935c and 060193ac..060193fc compare
         * the two source angles against the adjusted request. */
        if (mask == 3) {
            flags = secondary[0] == 0xffffU && secondary[1] == 0xffffU ? 0x12 : 0x32;
            reference = saturn_wrap_word((uint16_t)(requested + 0x1555U));
        } else {
            flags = secondary[3] == 0xffffU && secondary[4] == 0xffffU ? 0x1a : 0x3a;
            reference = saturn_wrap_word((uint16_t)(requested - 0x1555U));
        }
        selected = (uint16_t)(a == b ||
            saturn_collision_axis_distance(reference, a) <
            saturn_collision_axis_distance(reference, b) ? a : b);
    } else return 0;
    *response = ((uint32_t)selected << 16) | flags;
    return 1;
}

int nexus_v1_saturn_collision_response(const int32_t *results, size_t count,
    const uint16_t *secondary, uint16_t requested, uint16_t scratch,
    int normalization_status, uint32_t *response)
{
    uint16_t hits[5];
    int mask;
    size_t i;
    /* 0601925a..0601943e dispatches the hit mask and preserves the
     * initial placement status when no probe hits. */
    if (!results || count != 5 || !secondary || !response ||
        normalization_status < -1 || normalization_status > 1) return 0;
    for (i = 0; i < count; ++i) {
        if (results[i] < -1 || results[i] >= 0xffff) return 0;
        hits[i] = results[i] == -1 ? 0xffffU : (uint16_t)results[i];
    }
    mask = nexus_v1_saturn_collision_probe_mask(results, count);
    if (!mask) {
        *response = normalization_status < 0 ? 4U : (uint32_t)normalization_status;
        return 1;
    }
    if (mask == 1 || mask == 2 || mask == 3 || mask == 8 || mask == 16 || mask == 24)
        return nexus_v1_saturn_collision_angle_response((unsigned)mask, requested,
            hits, secondary, count, scratch, response);
    return nexus_v1_saturn_collision_fixed_response((unsigned)mask, secondary + 1,
        count - 1, response);
}

int nexus_v1_saturn_collision_retry_required(uint32_t response, uint8_t actor_mode)
{
    /* SH-2 06018d7c..06018d94 enters the angle retry only when
     * response bits 1 and 4 are set and actor byte 1 is zero. */
    return (response & 0x12U) == 0x12U && actor_mode == 0;
}

int nexus_v1_saturn_collision_retry_parameters(uint32_t response,
    uint8_t actor_mode, uint16_t heading, uint16_t heading_offset, int32_t scale,
    uint16_t *angle_out, int32_t *scale_out)
{
    uint16_t angle, difference;
    uint32_t product;
    if (!angle_out || !scale_out ||
        !nexus_v1_saturn_collision_retry_required(response, actor_mode)) return 0;
    /* SH-2 06018d94..06018dba chooses the closer of the two edge angles.
     * 06018dc0..06018dce multiplies the step by 0x0000d999 in 16.16. */
    angle = (uint16_t)(response >> 16);
    difference = (uint16_t)(angle - heading - heading_offset);
    if (difference > 0x4000U && difference < 0xc000U)
        angle = (uint16_t)(angle + 0x8000U);
    product = (uint32_t)((uint64_t)((int64_t)scale * INT64_C(0xd999)) >> 16);
    *angle_out = angle;
    *scale_out = product <= INT32_MAX ? (int32_t)product :
        (int32_t)((int64_t)product - INT64_C(4294967296));
    return 1;
}

int nexus_v1_saturn_placement_position(const uint8_t *record, size_t size,
                                      int32_t height, int32_t position[3])
{
    int32_t xz[2];
    if (!record || size < 16 || !position ||
        !nexus_v1_saturn_position(placement_word(record), placement_word(record + 2),
                                  placement_long(record + 8), placement_long(record + 12), xz))
        return 0;
    position[0] = xz[0];
    position[1] = height;
    position[2] = xz[1];
    return 1;
}

int nexus_v1_saturn_rebase_offset_high(const uint8_t *previous, size_t previous_size,
                                       const uint8_t *next, size_t next_size,
                                       int16_t offsets[2])
{
    int16_t result[2];
    unsigned axis;
    if (!previous || previous_size < 16 || !next || next_size < 4 || !offsets)
        return 0;
    for (axis = 0; axis < 2; ++axis) {
        int32_t old_grid = placement_word(previous + axis * 2u);
        int32_t new_grid = placement_word(next + axis * 2u);
        int32_t old_high = placement_word(previous + 8u + axis * 4u);
        /* SH-2 multiplies the grid difference by 5, then shifts by
         * four, before storing the sum as a word. */
        uint16_t word = (uint16_t)(old_high + (old_grid - new_grid) * 80);
        result[axis] = word < 0x8000u ? (int16_t)word :
            (int16_t)((int32_t)word - 65536);
    }
    offsets[0] = result[0];
    offsets[1] = result[1];
    return 1;
}

static void placement_put_word(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)(value >> 8);
    p[1] = (uint8_t)value;
}

static void placement_put_long(uint8_t *p, uint32_t value)
{
    placement_put_word(p, (uint16_t)(value >> 16));
    placement_put_word(p + 2, (uint16_t)value);
}

int nexus_v1_saturn_position_argument(const uint8_t *control, size_t control_size,
    int32_t vertical_literal, uint8_t *argument, size_t argument_size)
{
    uint8_t source[20];
    if (!control || control_size < sizeof(source) || !argument ||
        argument_size < sizeof(source)) return 0;
    memcpy(source, control, sizeof(source));
    memcpy(argument, source + 4, 4);
    argument[4] = source[8];
    memcpy(argument + 8, source + 12, 8);
    placement_put_long(argument + 16, (uint32_t)vertical_literal);
    return 1;
}

int nexus_v1_saturn_normalize_placement(const uint8_t *record, size_t size,
    uint8_t map_width, uint8_t map_height, uint8_t *output, size_t capacity)
{
    uint8_t result[16];
    const unsigned dimensions[2] = {map_width, map_height};
    unsigned axis;
    int changed = 0;
    if (!record || size < sizeof(result) || !output || capacity < sizeof(result) ||
        !map_width || !map_height) return -1;
    memcpy(result, record, sizeof(result));
    for (axis = 0; axis < 2; ++axis) {
        int32_t grid = placement_word(result + axis * 2u);
        int32_t offset = placement_long(result + 8u + axis * 4u);
        if (grid < 0 || (unsigned)grid >= dimensions[axis]) return -1;
        /* The lower endpoint is inclusive and the upper is exclusive. */
        if (offset < -0x280000) {
            if (!grid) return -1;
            --grid;
            offset += 0x500000;
            changed = 1;
        } else if (offset >= 0x280000) {
            if ((unsigned)grid + 1u >= dimensions[axis]) return -1;
            ++grid;
            offset -= 0x500000;
            changed = 1;
        }
        placement_put_word(result + axis * 2u, (uint16_t)grid);
        placement_put_long(result + 8u + axis * 4u, (uint32_t)offset);
    }
    memcpy(output, result, sizeof(result));
    return changed;
}

static int16_t signed_half(uint16_t word)
{
    return word < 0x8000u ? (int16_t)word : (int16_t)((int32_t)word - 65536);
}

int nexus_v1_saturn_turn_speed(int32_t *accumulator, int32_t increment,
                               int16_t *speed)
{
    uint32_t squared, next;
    int16_t high;
    if (!accumulator || !speed) return -1;
    /* 060873b4..060873c0 returns bits 16..47 of the signed product. */
    squared = (uint32_t)(((int64_t)*accumulator * *accumulator) >> 16);
    high = signed_half((uint16_t)(squared >> 16));
    if (high > 288) {
        *speed = 288;
        return 0;
    }
    next = (uint32_t)*accumulator + (uint32_t)increment;
    *accumulator = next <= INT32_MAX ? (int32_t)next :
        (int32_t)((int64_t)next - INT64_C(4294967296));
    *speed = high;
    return 1;
}

int nexus_v1_saturn_turn_begin(Nexus_V1_SaturnTurnState *state,
    int16_t speed, int16_t scale, unsigned direction_bit, int16_t *rate)
{
    int32_t signed_speed;
    int16_t product;
    if (!state || !rate || direction_bit > 1u) return 0;
    /* The source selects the sign before muls.w and stores the low word. */
    signed_speed = direction_bit ? -(int32_t)speed : (int32_t)speed;
    signed_speed = signed_half((uint16_t)signed_speed);
    product = signed_half((uint16_t)(signed_speed * scale));
    state->remaining = product;
    *rate = product;
    return 1;
}

int nexus_v1_saturn_turn_step(Nexus_V1_SaturnTurnState *state,
                              int16_t rate, int16_t ticks)
{
    int32_t step, remaining, step_magnitude, remaining_magnitude;
    if (!state) return 0;
    /* muls.w followed by exts.w keeps the low product word. */
    step = signed_half((uint16_t)((int32_t)rate * ticks));
    remaining = state->remaining;
    step_magnitude = step < 0 ? -step : step;
    remaining_magnitude = remaining < 0 ? -remaining : remaining;
    if (remaining_magnitude < step_magnitude) step = remaining;
    state->angle = (uint16_t)((uint32_t)state->angle + (uint32_t)step);
    state->remaining = signed_half((uint16_t)((uint32_t)remaining - (uint32_t)step));
    return 1;
}

int nexus_v1_saturn_quarter_turn(Nexus_V1_SaturnTurnState *turn,
                                 uint16_t heading, int right, int16_t *rate)
{
    uint16_t target;
    int16_t remaining;
    if (!turn || !rate || (right != 0 && right != 1)) return 0;
    /* SH-2 06019080..060190c0 masks the destination to a quadrant.
     * The left branch adds 0x3ffc before masking, the right subtracts one. */
    target = (uint16_t)((heading + (right ? -1 : 0x3ffc)) & 0xc000);
    remaining = signed_half((uint16_t)(target - heading));
    turn->angle = heading;
    turn->remaining = remaining;
    *rate = remaining < 0 ? -0x200 : remaining > 0 ? 0x200 : 0;
    return 1;
}

int nexus_v1_saturn_view_step(uint16_t *pitch, int selector)
{
    int32_t value, next;
    if (!pitch || selector < -1 || selector > 1) return -1;
    value = *pitch < 0x8000u ? (int32_t)*pitch : (int32_t)*pitch - 0x10000;
    if (value < -0x1000 || value > 0x1000) return -1;
    next = value;
    if (selector < 0) {
        next -= 0x80;
        if (next < -0x1000) next = -0x1000;
    } else if (selector > 0) {
        next += 0x80;
        if (next > 0x1000) next = 0x1000;
    } else if (value < 0) {
        next += 0x80;
        if (next > 0) next = 0;
    } else if (value > 0) {
        next -= 0x80;
        if (next < 0) next = 0;
    }
    *pitch = (uint16_t)next;
    return next != value;
}

int nexus_v1_saturn_turn_input(Nexus_V1_SaturnTurnMotion *motion,
    int selector, int32_t increment, int16_t scale, int16_t ticks)
{
    Nexus_V1_SaturnTurnMotion next;
    int16_t speed, rate;
    if (!motion || selector < -1 || selector > 1) return -1;
    next = *motion;
    if (selector == -1) {
        next.speed_accumulator = 0x0a0000;
        *motion = next;
        return 0;
    }
    if (nexus_v1_saturn_turn_speed(&next.speed_accumulator, increment, &speed) < 0 ||
        !nexus_v1_saturn_turn_begin(&next.turn, speed, scale, (unsigned)selector, &rate) ||
        !nexus_v1_saturn_turn_step(&next.turn, rate, ticks)) return -1;
    *motion = next;
    return 1;
}

/* 0601ac24 adds sin(angle) to X and cos(angle) to Z. The retail
 * North and East captures establish the signs of the grid axes. */
int nexus_v1_saturn_heading_direction(uint16_t heading, int *direction)
{
    int result;
    if (!direction) return 0;
    switch (heading) {
    case 0x8000: result = NEXUS_DIR_NORTH; break;
    case 0x4000: result = NEXUS_DIR_EAST; break;
    case 0x0000: result = NEXUS_DIR_SOUTH; break;
    case 0xc000: result = NEXUS_DIR_WEST; break;
    default: return 0;
    }
    *direction = result;
    return 1;
}

int nexus_v1_saturn_direction_heading(int direction, uint16_t *heading)
{
    static const uint16_t values[4] = {0x8000, 0x4000, 0x0000, 0xc000};
    if (!heading || direction < NEXUS_DIR_NORTH || direction > NEXUS_DIR_WEST)
        return 0;
    *heading = values[direction];
    return 1;
}

int nexus_v1_level_saturn_cell_bounds(const Nexus_V1_Level *level, int x, int y,
                                      Nexus_V1_SaturnCellBounds *bounds)
{
    uint8_t cell[8] = {0};
    unsigned ref;
    if (!level || !bounds || x < 0 || y < 0 || x >= level->width || y >= level->height ||
        x >= NEXUS_MAX_MAP_SIZE || y >= NEXUS_MAX_MAP_SIZE ||
        !level->saturn_cell_bounds_table_size ||
        level->saturn_cell_bounds_table_size > sizeof(level->saturn_cell_bounds_table))
        return -1;
    ref = level->collision_refs[y][x];
    if (ref > 0xfffU) return -1;
    cell[4] = level->saturn_cell_flags[y][x];
    cell[6] = (uint8_t)(ref >> 8);
    cell[7] = (uint8_t)ref;
    return nexus_v1_saturn_cell_bounds(cell, sizeof(cell), level->saturn_cell_bounds_table,
        level->saturn_cell_bounds_table_size, bounds);
}

int32_t nexus_v1_level_saturn_bounded_motion_collision(const Nexus_V1_Level *level,
    const uint8_t *previous, size_t previous_size,
    const uint8_t *proposed, size_t proposed_size)
{
    Nexus_V1_SaturnCellBounds bounds;
    uint8_t cell[NEXUS_DGN_STRUCTURE1B_CELL_BYTES];
    int x, z;
    if (!previous || previous_size < 16 || !proposed || proposed_size < 16)
        return -1;
    x = placement_word(proposed);
    z = placement_word(proposed + 2);
    /* The source can return before entering the bounded-cell branch. */
    if (!level || !level->saturn_source_cells_bound || x < 0 || z < 0 ||
        x >= level->width || z >= level->height || x >= NEXUS_MAX_MAP_SIZE ||
        z >= NEXUS_MAX_MAP_SIZE)
        return -1;
    memcpy(cell, level->saturn_source_cells[z][x], sizeof(cell));
    if (nexus_v1_saturn_collision_cell_rejected(cell, sizeof(cell),
            proposed, proposed_size, previous, previous_size) != 0)
        return -1;
    /* The bit-0 branch calls 0601b164, which returns null for type 1. */
    if (((cell[1] & 1U) && (cell[2] & 0xf0U) == 0x10U) ||
        nexus_v1_level_saturn_cell_bounds(level, x, z, &bounds) != 0)
        return -1;
    return nexus_v1_saturn_cell_motion_collision(proposed, proposed_size,
        previous, previous_size, &bounds);
}
