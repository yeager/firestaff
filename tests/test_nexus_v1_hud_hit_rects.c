#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#include "asset_find_by_hash.h"
#include "nexus_v1_hud_hit_rects.h"
#include "nexus_v1_iso_reader.h"

static int verify_mouse_action_scan(const uint8_t *data, size_t size)
{
    /* Retail DM.BIN 0x3850c, in source order. */
    static const int bounds[8][4] = {
        {257,104,273,120}, {288,104,304,120}, {272,72,288,88},
        {272,91,288,107}, {273,115,289,131}, {272,136,288,152},
        {248,80,264,96}, {252,136,268,152}
    };
    const uint8_t *table;
    Nexus_V1_SaturnMouseHit hit;
    Nexus_V1_SaturnInventoryMouseTable bound, previous;
    int x, y;
    if (size < NEXUS_V1_MOUSE_ACTION_TABLE_OFFSET + 9 * NEXUS_V1_MOUSE_ACTION_RECORD_BYTES)
        return 0;
    table = data + NEXUS_V1_MOUSE_ACTION_TABLE_OFFSET;
    memset(&bound, 0x5a, sizeof(bound));
    previous = bound;
    if (nexus_v1_saturn_inventory_mouse_table(data, NEXUS_V1_MOUSE_ACTION_TABLE_OFFSET, &bound) ||
        memcmp(&bound, &previous, sizeof(bound)) ||
        !nexus_v1_saturn_inventory_mouse_table(data, size, &bound) || !bound.bound ||
        memcmp(bound.records, table, sizeof(bound.records))) return 0;
    table = bound.records;
    for (y = -1; y <= 224; ++y) for (x = -1; x <= 320; ++x) {
        size_t expected = 0;
        int result;
        while (expected < 8 && (x < bounds[expected][0] || x > bounds[expected][2] ||
               y < bounds[expected][1] || y > bounds[expected][3])) ++expected;
        memset(&hit, 0x5a, sizeof(hit));
        result = nexus_v1_saturn_mouse_hit_scan(table, 9 * NEXUS_V1_MOUSE_ACTION_RECORD_BYTES,
                                                x, y, &hit);
        if (result != (expected < 8) ||
            (result && (hit.index != expected || hit.event != 44 || hit.argument != (int)expected)))
            return 0;
    }
    memset(&hit, 0x5a, sizeof(hit));
    {
        Nexus_V1_SaturnMouseHit original = hit;
        if (nexus_v1_saturn_mouse_hit_scan(table, 8 * NEXUS_V1_MOUSE_ACTION_RECORD_BYTES,
                                          -1, -1, &hit) != -1 ||
            memcmp(&hit, &original, sizeof(hit)) ||
            nexus_v1_saturn_mouse_hit_scan(table, 9 * NEXUS_V1_MOUSE_ACTION_RECORD_BYTES,
                                          -1, -1, &hit) != 0 ||
            memcmp(&hit, &original, sizeof(hit))) return 0;
    }
    return 1;
}

int main(void)
{
    const char *root = getenv("FIRESTAFF_NEXUS_DATA_DIR");
    const char *cue_path = getenv("FIRESTAFF_NEXUS_CUE");
    char path[1024];
    FILE *file = NULL;
    long size = 0;
    uint8_t *data = NULL;
    int source_is_cue = 0;
    Nexus_HitRect rects[NEXUS_HIT_RECT_COUNT];
    size_t count = 0U;

    if ((!root || !root[0]) && (!cue_path || !cue_path[0])) {
        puts("SKIP: FIRESTAFF_NEXUS_DATA_DIR is not mounted");
        return 77;
    }
    if (cue_path && cue_path[0]) {
        FILE *cue_file = fopen(cue_path, "rb");
        if (cue_file) fclose(cue_file);
        else cue_path = NULL;
    }
    if (cue_path && cue_path[0]) {
        Nexus_ISOReader iso;
        const Nexus_ISOFile *dm_bin;
        memset(&iso, 0, sizeof(iso));
        if (nexus_iso_open_cue(&iso, cue_path) <= 0 ||
            !nexus_iso_is_nexus(&iso) ||
            !(dm_bin = nexus_iso_find(&iso, "DM.BIN")) ||
            dm_bin->size == 0U || dm_bin->size > (size_t)LONG_MAX) {
            nexus_iso_close(&iso);
            puts("SKIP: real Nexus CUE/DM.BIN is unavailable");
            return 77;
        }
        data = (uint8_t *)malloc(dm_bin->size);
        if (!data || nexus_iso_read_file(&iso, dm_bin, data,
                                         (int)dm_bin->size) !=
                         (int)dm_bin->size) {
            free(data);
            nexus_iso_close(&iso);
            puts("SKIP: real Nexus CUE DM.BIN could not be read");
            return 77;
        }
        size = (long)dm_bin->size;
        nexus_iso_close(&iso);
        source_is_cue = 1;
    } else {
        if (!root || !root[0] || snprintf(path, sizeof(path), "%s/DM.BIN", root) >=
                (int)sizeof(path) || !(file = fopen(path, "rb")) ||
            fseek(file, 0, SEEK_END) != 0 || (size = ftell(file)) <= 0 ||
            fseek(file, 0, SEEK_SET) != 0) {
            if (file) fclose(file);
            puts("SKIP: real DM.BIN is unavailable");
            return 77;
        }
        data = (uint8_t *)malloc((size_t)size);
        if (!data || fread(data, 1, (size_t)size, file) != (size_t)size) {
            free(data);
            fclose(file);
            puts("SKIP: real DM.BIN could not be read");
            return 77;
        }
        fclose(file);
        if (!asset_file_matches_md5(path,
                                    "e88d60859f65f08fa622e1992b02280f")) {
            free(data);
            fprintf(stderr,
                    "FAIL: DM.BIN is not the authenticated retail source\n");
            return 1;
        }
    }
    if (!verify_mouse_action_scan(data, (size_t)size)) {
        free(data);
        fprintf(stderr, "FAIL: retail mouse action scanner mismatch\n");
        return 1;
    }
    if (nexus_v1_hud_hit_rects_parse_dm_bin(
            data, (size_t)size, rects, NEXUS_HIT_RECT_COUNT, &count) != 0 ||
        count != NEXUS_HIT_RECT_COUNT ||
        rects[NEXUS_HIT_VIEWPORT].x1 != 144 ||
        rects[NEXUS_HIT_VIEWPORT].y1 != 72 ||
        rects[NEXUS_HIT_VIEWPORT].x2 != 240 ||
        rects[NEXUS_HIT_VIEWPORT].y2 != 200 ||
        rects[NEXUS_HIT_COMPASS].x1 != 14 ||
        rects[NEXUS_HIT_COMPASS].y1 != 6 ||
        rects[NEXUS_HIT_COMPASS].x2 != 74 ||
        rects[NEXUS_HIT_COMPASS].y2 != 45 ||
        rects[NEXUS_HIT_MOVEMENT_PAD].x1 != 27 ||
        rects[NEXUS_HIT_MOVEMENT_PAD].y2 != 207) {
        free(data);
        fprintf(stderr, "FAIL: real DM.BIN HUD hit rectangles mismatch\n");
        return 1;
    }
    data[NEXUS_HIT_RECT_DM_BIN_OFFSET + 4U] = 0x01U;
    data[NEXUS_HIT_RECT_DM_BIN_OFFSET + 5U] = 0x41U;
    if (nexus_v1_hud_hit_rects_parse_dm_bin(
            data, (size_t)size, rects, NEXUS_HIT_RECT_COUNT, &count) == 0) {
        free(data);
        fprintf(stderr, "FAIL: out-of-screen HUD rectangle was accepted\n");
        return 1;
    }
    {
        unsigned char expected[sizeof(rects)];
        size_t offset = NEXUS_HIT_RECT_DM_BIN_OFFSET +
            (NEXUS_HIT_RECT_COUNT - 1U) * NEXUS_HIT_RECT_ENTRY_BYTES;
        uint8_t saved[2] = {data[offset], data[offset + 1U]};
        memset(rects, 0x5a, sizeof(rects));
        memset(expected, 0x5a, sizeof(expected));
        data[offset] = data[offset + 1U] = 0xffU;
        if (nexus_v1_hud_hit_rects_parse_dm_bin(data, (size_t)size, rects,
                NEXUS_HIT_RECT_COUNT, &count) == 0 || count != 0U ||
            memcmp(rects, expected, sizeof(rects)) != 0) {
            free(data);
            fprintf(stderr, "FAIL: invalid HUD rectangles changed output\n");
            return 1;
        }
        data[offset] = saved[0];
        data[offset + 1U] = saved[1];
    }
    /* A signed negative origin is also outside the Saturn display envelope;
     * it must not pass merely because the far corner is in range. */
    data[NEXUS_HIT_RECT_DM_BIN_OFFSET + 4U] = 0x00U;
    data[NEXUS_HIT_RECT_DM_BIN_OFFSET + 5U] = 0x0aU;
    data[NEXUS_HIT_RECT_DM_BIN_OFFSET + 0U] = 0xffU;
    data[NEXUS_HIT_RECT_DM_BIN_OFFSET + 1U] = 0xffU;
    if (nexus_v1_hud_hit_rects_parse_dm_bin(
            data, (size_t)size, rects, NEXUS_HIT_RECT_COUNT, &count) == 0) {
        free(data);
        fprintf(stderr, "FAIL: negative-origin HUD rectangle was accepted\n");
        return 1;
    }
    /* A zero-width region is not a usable Saturn hit rectangle and must not
     * enter the authenticated HUD geometry receipt. */
    data[NEXUS_HIT_RECT_DM_BIN_OFFSET + 0U] = 0x00U;
    data[NEXUS_HIT_RECT_DM_BIN_OFFSET + 1U] = 0x0eU;
    data[NEXUS_HIT_RECT_DM_BIN_OFFSET + 4U] = 0x00U;
    data[NEXUS_HIT_RECT_DM_BIN_OFFSET + 5U] = 0x0eU;
    if (nexus_v1_hud_hit_rects_parse_dm_bin(
            data, (size_t)size, rects, NEXUS_HIT_RECT_COUNT, &count) == 0) {
        free(data);
        fprintf(stderr, "FAIL: zero-width HUD rectangle was accepted\n");
        return 1;
    }
    free(data);
    puts(source_is_cue
             ? "PASS: real CUE/BIN DM.BIN HUD hit rectangles parsed in memory (40 entries)"
             : "PASS: real DM.BIN HUD hit rectangles parsed (40 entries)");
    return 0;
}
