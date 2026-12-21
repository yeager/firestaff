/*
 * test_dm2_v1_dungeon_loader_mega_cd.c
 *
 * Validates DM2 dungeon loader against Mega CD (Sega CD) DUNGEON.DAT.
 * Mega CD uses 68k big-endian format with magic 0x3093.
 *
 * Mega CD JP: extracted directly from ~/.firestaff/data/dm2/megacd/disc/Track 1
 */

#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_megacd_media_test_utils.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The descriptor extent may end before the declared map block. Its padding
 * and trailer must not move the start of the source map data. */
static void test_declared_map_block(void) {
    enum { MAP_BYTES = 0x3093, MAP_BASE = 44 + 16 + 2 };
    static uint8_t fixture[MAP_BASE + MAP_BYTES + 3];
    DM2_V1_DungeonData dungeon;
    size_t size = MAP_BASE + MAP_BYTES + 2;
    memset(fixture, 0, sizeof(fixture));
    fixture[2] = 0x30;
    fixture[3] = 0x93;
    fixture[4] = 1;
    fixture[MAP_BASE] = 0x68;
    fixture[MAP_BASE + MAP_BYTES - 1] = 0xe0;
    assert(dm2_v1_dungeon_load(&dungeon, fixture, (int)size) == 0);
    assert(dungeon.raw_map_data_source_bound);
    assert(dungeon.raw_map_data_base == MAP_BASE);
    assert(dungeon.raw_map_data_byte_count == MAP_BYTES);
    assert(dm2_v1_dungeon_get_tile_raw(&dungeon, 0, 0, 0) == 0x68);
    dm2_v1_dungeon_free(&dungeon);
    assert(dm2_v1_dungeon_load(&dungeon, fixture, (int)size - 1) != 0);
    assert(dm2_v1_dungeon_load(&dungeon, fixture, (int)size + 1) != 0);
}

int main(void) {
    test_declared_map_block();
    const char *home;
    uint8_t *data;
    size_t data_size;
    DM2_V1_DungeonData dungeon;
    int result;

    printf("DM2 Mega CD big-endian dungeon loader tests:\n");

    home = getenv("HOME");
    if (!home) {
        printf("  SKIP: HOME not set\n");
        return 77;
    }

    data = dm2_test_megacd_read_file(home, "DUNGEON.DAT", &data_size);
    if (!data) {
        printf("  SKIP: cannot read Mega CD DUNGEON.DAT from the original "
               "disc or extracted-media fallback\n");
        return 77;
    }

    printf("  Mega CD DUNGEON.DAT: %zu bytes\n", data_size);
    assert(data_size == 37957);

    /* Magic: 0x30 0x93 at offset 2 (BE encoding of 0x3093) */
    assert(data[2] == 0x30 && data[3] == 0x93);
    printf("  PASS: magic 0x3093 (Mega CD 68k BE)\n");

    result = dm2_v1_dungeon_load(&dungeon, data, (int)data_size);
    assert(result == 0);
    printf("  PASS: dungeon loaded\n");

    /* The edition-specific File_header::nMaps field is at byte 4. */
    assert(dungeon.level_count == data[4]);
    printf("  PASS: %d maps match the source nMaps header\n",
           dungeon.level_count);

    /* Byte squares */
    assert(dungeon.square_bytes == 1);
    printf("  PASS: byte squares\n");

    /* Map 0 should be OUTDOOR */
    assert(dungeon.level_types[0] == DM2_LEVEL_OUTDOOR);
    printf("  PASS: map 0 is OUTDOOR\n");

    /* Print thing counts for reference */
    printf("  Thing counts:");
    for (int i = 0; i < 5; ++i)
        printf(" [%d]=%d", i, dungeon.thing_type_counts[i]);
    printf("\n");

    /* The original map block starts after the DB pools, not at the
     * largest descriptor's tail. These are source tile coordinates. */
    assert(dungeon.raw_map_data_source_bound);
    assert(dm2_v1_dungeon_get_tile_raw(&dungeon, 8, 12, 1) == 0x68);
    assert(dm2_v1_dungeon_get_tile_raw(&dungeon, 11, 14, 1) == 0x6c);
    assert(dm2_v1_dungeon_get_tile_raw(&dungeon, 23, 7, 4) == 0x68);
    assert(dm2_v1_dungeon_get_tile_raw(&dungeon, 36, 6, 1) == 0x6c);
    printf("  PASS: source-bounded map block and four original stairs\n");

    /* Map 0 dimensions */
    assert(dungeon.level_widths[0] > 0 && dungeon.level_widths[0] <= 64);
    assert(dungeon.level_heights[0] > 0 && dungeon.level_heights[0] <= 64);
    printf("  PASS: map 0 dimensions: %dx%d\n",
           dungeon.level_widths[0], dungeon.level_heights[0]);

    /* Square type access */
    {
        int sq = dm2_v1_dungeon_get_square_type(&dungeon, 0, 0, 0);
        assert(sq >= 0 && sq <= 7);
        printf("  PASS: square type at (0,0,0) = %d\n", sq);
    }

    free(data);
    printf("\nAll Mega CD dungeon loader tests passed.\n");
    return 0;
}
