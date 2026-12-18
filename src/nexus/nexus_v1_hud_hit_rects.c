#include "nexus_v1_hud_hit_rects.h"
#include <string.h>

static uint16_t read_be16(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static int16_t signed_be16(const uint8_t *p)
{
    uint16_t word = read_be16(p);
    return word < 0x8000U ? (int16_t)word : (int16_t)((int32_t)word - 65536);
}

int nexus_v1_saturn_mouse_hit_scan(const uint8_t *records, size_t size,
    int32_t x, int32_t y, Nexus_V1_SaturnMouseHit *hit)
{
    size_t offset = 0, index = 0;
    if (!records || !hit) return -1;
    while (size - offset >= NEXUS_V1_MOUSE_ACTION_RECORD_BYTES) {
        const uint8_t *row = records + offset;
        int16_t event = signed_be16(row + 8);
        /* 0x06034f0c..0x06034f10 tests the signed event before
         * comparing the next row. The four CMP/GT operations accept edges. */
        if (event <= 0) return 0;
        if (x >= signed_be16(row) && x <= signed_be16(row + 4) &&
            y >= signed_be16(row + 2) && y <= signed_be16(row + 6)) {
            Nexus_V1_SaturnMouseHit result;
            result.index = index;
            result.event = event;
            result.argument = signed_be16(row + 10);
            *hit = result;
            return 1;
        }
        offset += NEXUS_V1_MOUSE_ACTION_RECORD_BYTES;
        ++index;
    }
    return -1;
}

int nexus_v1_saturn_inventory_mouse_table(const uint8_t *dm, size_t size,
    Nexus_V1_SaturnInventoryMouseTable *table)
{
    Nexus_V1_SaturnInventoryMouseTable result = {0};
    const uint8_t *records;
    size_t i;
    if (!dm || !table || size < NEXUS_V1_MOUSE_ACTION_TABLE_OFFSET ||
        size - NEXUS_V1_MOUSE_ACTION_TABLE_OFFSET < sizeof(result.records)) return 0;
    records = dm + NEXUS_V1_MOUSE_ACTION_TABLE_OFFSET;
    for (i = 0; i + 1U < NEXUS_V1_INVENTORY_MOUSE_ROWS; ++i) {
        const uint8_t *row = records + i * NEXUS_V1_MOUSE_ACTION_RECORD_BYTES;
        if (signed_be16(row) > signed_be16(row + 4) ||
            signed_be16(row + 2) > signed_be16(row + 6) ||
            signed_be16(row + 8) != 44 || signed_be16(row + 10) != (int)i)
            return 0;
    }
    if (signed_be16(records + i * NEXUS_V1_MOUSE_ACTION_RECORD_BYTES + 8) != -1)
        return 0;
    memcpy(result.records, records, sizeof(result.records));
    result.bound = 1;
    *table = result;
    return 1;
}

int nexus_v1_hud_hit_rects_parse_dm_bin(
    const uint8_t *data,
    size_t data_size,
    Nexus_HitRect *out,
    size_t out_capacity,
    size_t *out_count)
{
    size_t i;
    Nexus_HitRect parsed[NEXUS_HIT_RECT_COUNT];
    size_t required = (size_t)NEXUS_HIT_RECT_COUNT *
                      NEXUS_HIT_RECT_ENTRY_BYTES;

    if (out_count) *out_count = 0U;
    if (!data || !out || out_capacity < NEXUS_HIT_RECT_COUNT ||
        data_size < (size_t)NEXUS_HIT_RECT_DM_BIN_OFFSET + required) {
        return -1;
    }
    for (i = 0U; i < NEXUS_HIT_RECT_COUNT; ++i) {
        const uint8_t *entry = data + NEXUS_HIT_RECT_DM_BIN_OFFSET +
                               i * NEXUS_HIT_RECT_ENTRY_BYTES;
        int empty = 0;
        parsed[i].x1 = (int16_t)read_be16(entry + 0U);
        parsed[i].y1 = (int16_t)read_be16(entry + 2U);
        parsed[i].x2 = (int16_t)read_be16(entry + 4U);
        parsed[i].y2 = (int16_t)read_be16(entry + 6U);
        empty = parsed[i].x1 == 0 && parsed[i].y1 == 0 &&
                parsed[i].x2 == 0 && parsed[i].y2 == 0;
        /* DM.BIN's rectangles are Saturn screen coordinates, not host-space
         * placeholders. The retail display envelope is 320x224. Exact
         * zeroed entries are unused retail table slots; any other degenerate
         * rectangle is malformed and must not become a HUD region. */
        if ((!empty && (parsed[i].x2 <= parsed[i].x1 ||
                        parsed[i].y2 <= parsed[i].y1)) ||
            parsed[i].x1 < 0 || parsed[i].y1 < 0 ||
            parsed[i].x2 > 320 || parsed[i].y2 > 224) {
            if (out_count) *out_count = 0U;
            return -2;
        }
    }
    memcpy(out, parsed, sizeof(parsed));
    if (out_count) *out_count = NEXUS_HIT_RECT_COUNT;
    return 0;
}
