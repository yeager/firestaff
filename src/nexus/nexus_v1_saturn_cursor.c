#include "nexus_v1_saturn_cursor.h"

#include <limits.h>

static uint16_t read_word(const uint8_t *p) {
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static int32_t signed_word(uint32_t word) {
    return word <= INT32_MAX ? (int32_t)word : -1 - (int32_t)(UINT32_MAX - word);
}

static int32_t read_long(const uint8_t *p) {
    uint32_t word = ((uint32_t)read_word(p) << 16) | read_word(p + 2);
    return signed_word(word);
}

/* SH-2 DMULS.L followed by XTRCT selects bits 16 through 47. */
static uint32_t fixed_product(int32_t a, int32_t b) {
    int64_t product = (int64_t)a * b;
    return (uint32_t)((uint64_t)product >> 16);
}

int nexus_v1_saturn_cursor_bind(Nexus_V1_SaturnCursorTable *table,
                                const uint8_t *dm_bin, size_t size) {
    static const struct { size_t offset; uint16_t word; } code[] = {
        {0x24f9c, 0xd326}, {0x24fa8, 0x4b0b}, {0x24faa, 0x6442},
        {0x24fb0, 0x2e32}, {0x24fb6, 0x4b0b}, {0x24fb8, 0x5441},
        {0x24fbe, 0x1e31}, {0x24fc0, 0xbf58}
    };
    Nexus_V1_SaturnCursorTable result = {{{0}}, 0};
    size_t i;
    if (!table) return 0;
    *table = result;
    if (!dm_bin || size < 0x387fc ||
        read_long(dm_bin + 0x25038) != 0x0604877c) return 0;
    for (i = 0; i < sizeof(code) / sizeof(code[0]); ++i)
        if (read_word(dm_bin + code[i].offset) != code[i].word) return 0;
    for (i = 0; i < 16; ++i) {
        result.direction[i][0] = read_long(dm_bin + 0x3877c + i * 8);
        result.direction[i][1] = read_long(dm_bin + 0x38780 + i * 8);
    }
    result.bound = 1;
    *table = result;
    return 1;
}

int nexus_v1_saturn_cursor_step(const Nexus_V1_SaturnCursorTable *table,
                                unsigned direction, int32_t scalar,
                                const Nexus_V1_SaturnCursorBounds *bounds,
                                Nexus_V1_SaturnCursor *cursor, int *x_clamped) {
    int32_t x, y;
    int clipped = 0;
    if (!table || !table->bound || direction >= 16 || !bounds || !cursor ||
        bounds->min_x > bounds->max_x || bounds->min_y > bounds->max_y)
        return 0;
    x = signed_word((uint32_t)cursor->x +
                    fixed_product(table->direction[direction][0], scalar));
    y = signed_word((uint32_t)cursor->y +
                    fixed_product(table->direction[direction][1], scalar));
    if (x < bounds->min_x) { x = bounds->min_x; clipped = 1; }
    if (x > bounds->max_x) { x = bounds->max_x; clipped = 1; }
    if (y < bounds->min_y) y = bounds->min_y;
    if (y > bounds->max_y) y = bounds->max_y;
    cursor->x = x;
    cursor->y = y;
    if (x_clamped) *x_clamped = clipped;
    return 1;
}
