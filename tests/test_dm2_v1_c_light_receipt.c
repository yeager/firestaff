#include "dm2_v1_gdat_scene_m11_command.h"
#include "dm2_v1_gdat_door_overlay_m11_command.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_asset_loader.h"
#include "firestaff_zip_extract.h"
#include "dm2_v1_viewport_renderer.h"
#include "dm2_v1_boot.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int checks;
static int passed;

#define CHECK(label, condition) do { \
    ++checks; \
    if (condition) ++passed; \
    else printf("FAIL: %s\n", label); \
} while (0)

static int query_animation(const char *label,
                           const DM2_V1_AssetLoader *loader,
                           uint8_t index, uint32_t tick, uint32_t delay,
                           DM2_V1_QueryOrnateAnimFrameReceipt *out)
{
    int accepted;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    accepted = dm2_v1_query_ornate_anim_frame_receipt(
        loader, DM2_GDAT_CATEGORY_FLOOR_GFX, index, tick, delay, out);
    CHECK(label, accepted);
    return accepted;
}

static void test_class2_db4plus_chain_receipt(void)
{
    DM2_V1_DungeonData dungeon;
    DM2_V1_AssetLoader loader;
    DM2_V1_CLightStoneRoomReceipt room;
    DM2_V1_GdatEntry animation_entries[3];
    DM2_V1_QueryOrnateAnimFrameReceipt expected_animation;
    uint8_t animation_data[1] = {0u};
    uint8_t raw[160] = {0};

    memset(&dungeon, 0, sizeof(dungeon));
    memset(&loader, 0, sizeof(loader));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 1;
    dungeon.level_heights[0] = 1;
    dungeon.square_bytes = 1;
    dungeon.raw_map_data_base = 0;
    dungeon.column_index_base = 1;
    dungeon.square_first_thing_base = 3;
    dungeon.square_first_thing_count = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = (int)sizeof(raw);
    dungeon.record_graph_complete = 1;
    dungeon.thing_data_bases[0] = 8;
    dungeon.thing_type_counts[0] = 1;
    dungeon.thing_data_bases[1] = 40;
    dungeon.thing_type_counts[1] = 1;
    dungeon.thing_data_bases[2] = 48;
    dungeon.thing_type_counts[2] = 2;
    dungeon.thing_data_bases[3] = 96;
    dungeon.thing_type_counts[3] = 1;
    dungeon.thing_data_bases[4] = 16;
    dungeon.thing_type_counts[4] = 2;
    loader.loaded = 1;
    raw[0] = 0x58u; /* class 2, bit 0x08, and a square Thing list */
    raw[1] = 0u; raw[2] = 0u; /* first column entry = SFT ordinal zero */
    raw[3] = (uint8_t)((4u << 10) | 1u);
    raw[4] = (uint8_t)(((4u << 10) | 1u) >> 8);
    raw[32] = 0xfeu; raw[33] = 0xffu; /* DB4 index 1 ends the list. */

    CHECK("class-2 bit-08 DB4+ root is retained past the ornament loop",
          dm2_v1_dungeon_c_light_stone_room_receipt(
              &dungeon, &loader, 0, 0, 0, 0u, &room) &&
              room.valid && room.raw_tile == 0x58u &&
              room.source_tile_type == 2u &&
              room.first_record_link == (uint16_t)((4u << 10) | 1u) &&
              room.ceiling_ornament_word == 0x00ffu);

    raw[3] = 0u; raw[4] = 0u; /* DB0 prefix, then the same DB4 root. */
    raw[8] = 1u; raw[9] = 0x10u;
    CHECK("class-2 DB0 prefix skips to the retained DB4 summary root",
          dm2_v1_dungeon_c_light_stone_room_receipt(
              &dungeon, &loader, 0, 0, 0, 0u, &room) &&
              room.source_tile_type == 2u &&
              room.first_record_link == (uint16_t)((4u << 10) | 1u));

    raw[3] = 0u; raw[4] = 4u; /* DB1 index 0. */
    raw[40] = 1u; raw[41] = 0x10u;
    CHECK("class-2 DB1 prefix skips to the retained DB4 summary root",
          dm2_v1_dungeon_c_light_stone_room_receipt(
              &dungeon, &loader, 0, 0, 0, 0u, &room) &&
              room.source_tile_type == 2u &&
              room.first_record_link == (uint16_t)((4u << 10) | 1u));

    raw[3] = 0xffu;
    raw[4] = 0xffu;
    CHECK("class-2 null Thing-list root is treated as empty",
          dm2_v1_dungeon_c_light_stone_room_receipt(
              &dungeon, &loader, 0, 0, 0, 0u, &room) &&
              room.first_record_link == DM2_THING_NULL_MARKER);

    raw[3] = (uint8_t)((2u << 10) | 1u);
    raw[4] = (uint8_t)(((2u << 10) | 1u) >> 8);
    raw[52] = 1u; raw[53] = 0x10u; /* DB2 w0 links to DB4 index 1. */
    raw[54] = 0x92u; raw[55] = 0u; /* C02, ext usage 0, ornament 0x12. */
    CHECK("class-2 DB2 ext-0 keeps its static ornament and DB4 summary root",
          dm2_v1_dungeon_c_light_stone_room_receipt(
              &dungeon, &loader, 0, 0, 0, 0u, &room) &&
              room.first_record_link == (uint16_t)((4u << 10) | 1u) &&
              room.ceiling_ornament_index == 0x12u &&
              room.ceiling_ornament_word == 0x0012u &&
              room.ceiling_animation_frame == 0u);

    animation_entries[0] = (DM2_V1_GdatEntry){
        DM2_GDAT_CATEGORY_FLOOR_GFX, 0x12u,
        DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0x0du, 0u, 0u, 0x8003u};
    animation_entries[1] = (DM2_V1_GdatEntry){
        DM2_GDAT_CATEGORY_FLOOR_GFX, 0x13u,
        DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0x0du, 0u, 0u, 0x8003u};
    animation_entries[2] = (DM2_V1_GdatEntry){
        DM2_GDAT_CATEGORY_FLOOR_GFX, 0x20u,
        DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0x0du, 0u, 0u, 0x8003u};
    loader.data = animation_data;
    loader.data_size = sizeof(animation_data);
    loader.category_count = DM2_GDAT_CATEGORY_LIMIT + 1;
    loader.entries = animation_entries;
    loader.entry_count = 3u;
    raw[54] = 0x92u; raw[55] = 0x10u; /* C02 ext usage 2, ornament 0x12. */
    if (!query_animation("class-2 DB2 ext-2 animation query succeeds",
                         &loader, 0x12u, 7u, 0u, &expected_animation))
        return;
    CHECK("class-2 DB2 ext-2 keeps tick-selected ornament animation",
          dm2_v1_dungeon_c_light_stone_room_receipt(
              &dungeon, &loader, 0, 0, 0, 7u, &room) &&
              room.first_record_link == (uint16_t)((4u << 10) | 1u) &&
              room.ceiling_ornament_index == 0x12u &&
              room.ceiling_animation_frame == expected_animation.frame &&
              room.ceiling_ornament_word == (uint16_t)(0x12u |
                  (uint16_t)((uint32_t)expected_animation.frame * 10u << 8)) &&
              room.ornament_source_hash == expected_animation.receipt_hash);

    raw[55] = 0x78u; /* ext usage 15 selects source frame one. */
    CHECK("class-2 DB2 ext-15 selects the source static frame one",
          dm2_v1_dungeon_c_light_stone_room_receipt(
              &dungeon, &loader, 0, 0, 0, 7u, &room) &&
              room.ceiling_ornament_index == 0x12u &&
              room.ceiling_animation_frame == 1u &&
              room.ceiling_ornament_word == 0x0a12u);

    raw[55] = 0x88u; /* ext usage 17 selects tile bit 0x08 as the frame. */
    CHECK("class-2 DB2 ext-17 follows the source tile-state frame bit",
          dm2_v1_dungeon_c_light_stone_room_receipt(
              &dungeon, &loader, 0, 0, 0, 7u, &room) &&
              room.ceiling_ornament_index == 0x12u &&
              room.ceiling_animation_frame == 1u &&
              room.ceiling_ornament_word == 0x0a12u);

    raw[54] = 0x92u; raw[55] = 0x28u; /* ext usage 5, low flag clear. */
    CHECK("class-2 DB2 ext-5 static branch keeps frame zero",
          dm2_v1_dungeon_c_light_stone_room_receipt(
              &dungeon, &loader, 0, 0, 0, 7u, &room) &&
              room.ceiling_ornament_index == 0x12u &&
              room.ceiling_animation_frame == 0u &&
              room.ceiling_ornament_word == 0x0012u);

    raw[54] = 0x93u; /* Same ext usage, low flag admits animation. */
    if (!query_animation("class-2 DB2 ext-5 animation query succeeds",
                         &loader, 0x12u, 7u, 0u, &expected_animation))
        return;
    CHECK("class-2 DB2 ext-5 flag selects the animated source frame",
          dm2_v1_dungeon_c_light_stone_room_receipt(
              &dungeon, &loader, 0, 0, 0, 7u, &room) &&
              room.ceiling_animation_frame == expected_animation.frame &&
              room.ornament_source_hash == expected_animation.receipt_hash);

    raw[55] = 0x18u; /* Source no-op ext usage leaves the summary ornament empty. */
    CHECK("class-2 DB2 no-op ext usage preserves the root without ornament",
          dm2_v1_dungeon_c_light_stone_room_receipt(
              &dungeon, &loader, 0, 0, 0, 7u, &room) &&
              room.first_record_link == (uint16_t)((4u << 10) | 1u) &&
              room.ceiling_ornament_index == 0xffu &&
              room.ceiling_ornament_word == 0x00ffu);

    raw[54] = 0u; raw[55] = 1u; /* one map-local floor graphic. */
    raw[80] = 0x58u; /* class-2 map tile at its authenticated map base. */
    raw[81] = 0x20u; /* floor decoration ordinal 1 resolves to 0x20. */
    dungeon.raw_map_data_base = 80;
    dungeon.thing_data_bases[3] = 96;
    raw[3] = 0u; raw[4] = 0x0cu; /* DB3 actuator root. */
    raw[96] = 1u; raw[97] = 0x10u; /* DB3 w0 links to DB4 index 1. */
    raw[98] = 0x30u; raw[99] = 0u; /* subtype 0x30 clears a non-light field. */
    raw[100] = 0u; raw[101] = 0x10u; /* floor-decoration ordinal 1. */
    CHECK("class-2 DB3 actuator resolves its map-local floor ornament",
          dm2_v1_dungeon_c_light_stone_room_receipt(
              &dungeon, &loader, 0, 0, 0, 7u, &room) &&
              room.first_record_link == (uint16_t)((4u << 10) | 1u) &&
              room.ceiling_ornament_index == 0x20u &&
              room.ceiling_ornament_word == 0x0020u);

    raw[98] = 0x2cu; raw[99] = 1u; /* subtype 0x2c, delay value 2. */
    if (!query_animation("class-2 DB3 subtype-2c animation query succeeds",
                         &loader, 0x20u, 7u, 2u, &expected_animation))
        return;
    CHECK("class-2 DB3 subtype-2c queries the tick and source delay",
          dm2_v1_dungeon_c_light_stone_room_receipt(
              &dungeon, &loader, 0, 0, 0, 7u, &room) &&
              room.ceiling_animation_frame == expected_animation.frame &&
              room.ornament_source_hash == expected_animation.receipt_hash);

    raw[100] = 1u; /* Actuator flag selects a static frame for subtype 0x2c. */
    CHECK("class-2 DB3 subtype-2c flag keeps the static frame",
          dm2_v1_dungeon_c_light_stone_room_receipt(
              &dungeon, &loader, 0, 0, 0, 7u, &room) &&
              room.ceiling_animation_frame == 0u &&
              room.ceiling_ornament_word == 0x0020u);

    raw[100] = 0u;
    raw[101] = 0x20u; /* Ordinal 2 is outside this map's floor list. */
    CHECK("class-2 DB3 actuator rejects an out-of-range map-list ordinal",
          !dm2_v1_dungeon_c_light_stone_room_receipt(
              &dungeon, &loader, 0, 0, 0, 7u, &room));

    raw[101] = 0x10u;
    raw[98] = 0xa7u; raw[99] = 0u; /* subtype 0x27, source direction 0. */
    raw[100] = 0u;
    CHECK("class-2 DB3 subtype-27 skips when the source view direction is unavailable",
          !dm2_v1_dungeon_c_light_stone_room_receipt(
              &dungeon, &loader, 0, 0, 0, 7u, &room));
    CHECK("class-2 DB3 subtype-27 keeps frame zero when matched and inactive",
          dm2_v1_dungeon_c_light_stone_room_receipt_for_direction(
              &dungeon, &loader, 0, 0, 0, 7u, 0, &room) &&
              room.ceiling_ornament_index == 0x20u &&
              room.ceiling_animation_frame == 0u);
    raw[100] = 1u;
    if (!query_animation("class-2 DB3 subtype-27 animation query succeeds",
                         &loader, 0x20u, 7u, 0u, &expected_animation))
        return;
    CHECK("class-2 DB3 subtype-27 animates when matched and active",
          dm2_v1_dungeon_c_light_stone_room_receipt_for_direction(
              &dungeon, &loader, 0, 0, 0, 7u, 0, &room) &&
              room.ceiling_animation_frame == expected_animation.frame &&
              room.ornament_source_hash == expected_animation.receipt_hash);
    CHECK("class-2 DB3 subtype-27 leaves mismatched direction unornamented",
          dm2_v1_dungeon_c_light_stone_room_receipt_for_direction(
              &dungeon, &loader, 0, 0, 0, 7u, 1, &room) &&
              room.ceiling_ornament_index == 0xffu &&
              room.ceiling_ornament_word == 0x00ffu);

    /* Mac/Amiga Dungeon records store DB3 words big-endian. Preserve the
     * logical active bit and direction while resolving the same floor list. */
    dungeon.words_big_endian = 1;
    raw[54] = 1u; raw[55] = 0u; /* one map-local floor graphic, big-endian. */
    raw[3] = 0x0cu; raw[4] = 0u; /* first Thing handle 0x0c00. */
    raw[32] = 0xffu; raw[33] = 0xfeu; /* DB4 end marker, big-endian. */
    raw[96] = 0x10u; raw[97] = 1u; /* DB3 w0 -> DB4 handle 0x1001. */
    raw[98] = 0u; raw[99] = 0xa7u; /* subtype 0x27, direction 0. */
    raw[100] = 0x10u; raw[101] = 1u; /* ordinal 1 and active bit set. */
    CHECK("class-2 DB3 subtype-27 uses big-endian active and direction fields",
          dm2_v1_dungeon_c_light_stone_room_receipt_for_direction(
              &dungeon, &loader, 0, 0, 0, 7u, 0, &room) &&
              room.ceiling_ornament_index == 0x20u &&
              room.ceiling_animation_frame == expected_animation.frame &&
              room.ornament_source_hash == expected_animation.receipt_hash);
    raw[98] = 0u; raw[99] = 0x2cu; /* continuous animator, zero delay. */
    raw[100] = 0x10u; raw[101] = 0u; /* inactive; source queries animation. */
    CHECK("class-2 DB3 subtype-2c reads big-endian inactive state",
          dm2_v1_dungeon_c_light_stone_room_receipt_for_direction(
              &dungeon, &loader, 0, 0, 0, 7u, 0, &room) &&
              room.ceiling_animation_frame == expected_animation.frame &&
              room.ornament_source_hash == expected_animation.receipt_hash);
    raw[101] = 1u; /* Active state suppresses subtype-2c animation. */
    CHECK("class-2 DB3 subtype-2c reads big-endian active state",
          dm2_v1_dungeon_c_light_stone_room_receipt_for_direction(
              &dungeon, &loader, 0, 0, 0, 7u, 0, &room) &&
              room.ceiling_animation_frame == 0u &&
              room.ceiling_ornament_word == 0x0020u);
}

static int read_file(const char *path, uint8_t **out_data, size_t *out_size)
{
    FILE *f;
    long size;
    uint8_t *data;

    if (out_data) *out_data = NULL;
    if (out_size) *out_size = 0u;
    if (!path || !out_data || !out_size) return 0;
    f = fopen(path, "rb");
    if (!f) return 0;
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return 0;
    }
    size = ftell(f);
    if (size <= 0) {
        fclose(f);
        return 0;
    }
    rewind(f);
    data = (uint8_t *)malloc((size_t)size);
    if (!data) {
        fclose(f);
        return 0;
    }
    if (fread(data, 1u, (size_t)size, f) != (size_t)size) {
        free(data);
        fclose(f);
        return 0;
    }
    fclose(f);
    *out_data = data;
    *out_size = (size_t)size;
    return 1;
}

static int candidate_path(char *out, size_t out_size, const char *suffix)
{
    const char *data = getenv("FIRESTAFF_DATA");
    const char *home = getenv("HOME");

    if (!out || out_size == 0u || !suffix) return 0;
    if (data && data[0]) {
        snprintf(out, out_size, "%s/%s", data, suffix);
        return 1;
    }
    if (home && home[0]) {
        snprintf(out, out_size, "%s/.firestaff/data/%s", home, suffix);
        return 1;
    }
    return 0;
}

static int load_dungeon(uint8_t **out_data, size_t *out_size,
                        char *path, size_t path_size)
{
    static const char *suffixes[] = {
        "dm2/mac-en/Dungeon Master II/DMFiles/Dungeon.dat",
        "dm2/DUNGEON.DAT",
        "dm2/dungeon.dat",
        "dm2/dos_extract/data/DUNGEON.DAT",
        "dm2/dos_extract/data/dungeon.dat",
        "dm2/data/DUNGEON.DAT",
        "dm2/data/dungeon.dat"
    };
    size_t i;

    for (i = 0u; i < sizeof(suffixes) / sizeof(suffixes[0]); ++i) {
        if (candidate_path(path, path_size, suffixes[i]) &&
            read_file(path, out_data, out_size)) {
            return 1;
        }
    }
    return 0;
}

static int read_dm2_archive_member(const char *suffix, uint8_t **out_data,
                                   size_t *out_size)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");

    if (!archive || !archive[0] || !suffix || !out_data || !out_size)
        return 0;
    *out_data = NULL;
    *out_size = 0u;
    return firestaff_zip_extract_by_suffix(archive, suffix, out_data,
                                           out_size) == 0 &&
           *out_data && *out_size != 0u;
}

static int class2_prefix_chain_reaches_db4(
    const DM2_V1_DungeonData *dungeon, int first)
{
    uint16_t link;
    unsigned length = 0u;

    if (!dungeon || first < 0 || first == (int)DM2_THING_END_MARKER ||
        first == (int)DM2_THING_NULL_MARKER)
        return 0;
    link = (uint16_t)first;
    while (link != DM2_THING_END_MARKER &&
           link != DM2_THING_NULL_MARKER && ++length <= 256u) {
        int type = -1;
        const uint8_t *record = dm2_v1_dungeon_get_thing_record(
            dungeon, link, &type, NULL, NULL);
        int next;

        if (!record || type < 0 || type > 15) return 0;
        if (type >= 4) return 1;
        next = dm2_v1_dungeon_get_next_thing(dungeon, link);
        if (next < 0 || next == (int)link) return 0;
        link = (uint16_t)next;
    }
    return 0;
}

static void test_real_class2_prefix_c_light_receipts(void)
{
    uint8_t *graphics = NULL;
    uint8_t *dungeon_bytes = NULL;
    size_t graphics_size = 0u;
    size_t dungeon_size = 0u;
    DM2_V1_AssetLoader loader;
    DM2_V1_DungeonData dungeon;
    int tiles_scanned = 0;
    int prefixes_seen = 0;
    int qualifying_chains = 0;
    int matching_receipts = 0;

    memset(&loader, 0, sizeof(loader));
    memset(&dungeon, 0, sizeof(dungeon));
    if (!getenv("FIRESTAFF_DM2_DOS_ARCHIVE") ||
        !getenv("FIRESTAFF_DM2_DOS_ARCHIVE")[0]) {
        puts("SKIP: FIRESTAFF_DM2_DOS_ARCHIVE is not set for class-2 real-media scan");
        return;
    }
    if (!read_dm2_archive_member("data/graphics.dat", &graphics,
                                 &graphics_size) ||
        !read_dm2_archive_member("data/dungeon.dat", &dungeon_bytes,
                                 &dungeon_size)) {
        free(graphics);
        free(dungeon_bytes);
        puts("SKIP: authentic DM2 DOS GRAPHICS.DAT/DUNGEON.DAT are unavailable");
        return;
    }
    CHECK("authentic DM2 DOS GRAPHICS.DAT loads for class-2 summary scan",
          dm2_v1_asset_loader_init(&loader, graphics, graphics_size) == 0);
    CHECK("authentic DM2 DOS DUNGEON.DAT loads for class-2 summary scan",
          dm2_v1_dungeon_load(&dungeon, dungeon_bytes,
                              (int)dungeon_size) == 0);
    if (!loader.loaded || !dungeon.raw_data || !dungeon.record_graph_complete) {
        dm2_v1_asset_loader_free(&loader);
        dm2_v1_dungeon_free(&dungeon);
        free(graphics);
        free(dungeon_bytes);
        return;
    }

    for (int level = 0; level < dungeon.level_count; ++level) {
        for (int y = 0; y < dungeon.level_heights[level]; ++y) {
            for (int x = 0; x < dungeon.level_widths[level]; ++x) {
                DM2_V1_CLightStoneRoomReceipt receipt;
                int raw = dm2_v1_dungeon_get_tile_raw(&dungeon, level, x, y);
                int first = dm2_v1_dungeon_get_first_thing(
                    &dungeon, level, x, y);
                unsigned type;

                ++tiles_scanned;
                if (raw < 0 || raw > 0xff || ((unsigned)raw >> 5) != 2u ||
                    (raw & 0x08) == 0 || first < 0 ||
                    first == (int)DM2_THING_END_MARKER ||
                    first == (int)DM2_THING_NULL_MARKER)
                    continue;
                type = ((unsigned)first >> 10) & 0x0fu;
                if (type > 2u) continue;
                ++prefixes_seen;
                if (!class2_prefix_chain_reaches_db4(&dungeon, first))
                    continue;
                ++qualifying_chains;
                if (dm2_v1_dungeon_c_light_stone_room_receipt(
                        &dungeon, &loader, level, x, y, 0u, &receipt) &&
                    receipt.valid && receipt.source_tile_type == 2u &&
                    receipt.first_record_link != DM2_THING_END_MARKER &&
                    receipt.first_record_link != DM2_THING_NULL_MARKER &&
                    (((receipt.first_record_link >> 10) & 0x0fu) >= 4u))
                    ++matching_receipts;
            }
        }
    }
    printf("INFO: authentic DM2 DOS class-2 scan tiles=%d prefixes=%d "
           "db4plus_chains=%d matching_receipts=%d\n",
           tiles_scanned, prefixes_seen, qualifying_chains, matching_receipts);
    CHECK("authentic DM2 maps were fully scanned for class-2 roots",
          tiles_scanned > 0);
    CHECK("authentic class-2 DB0-DB2 to DB4+ path has a media-backed receipt "
          "or no qualifying chain exists",
          qualifying_chains == 0 || matching_receipts > 0);

    dm2_v1_asset_loader_free(&loader);
    dm2_v1_dungeon_free(&dungeon);
    free(graphics);
    free(dungeon_bytes);
}

static void test_real_dungeon_c_light_receipts(
    const DM2_V1_GdatSceneLightM11Receipt *scene)
{
    uint8_t *data = NULL;
    size_t size = 0u;
    char path[1024];
    DM2_V1_DungeonData real_dungeon;
    int descriptors_seen = 0;
    int evaluated = 0;
    int dynamic_maps = 0;
    int fixed_maps = 0;
    int map_bound = 1;
    int dynamic_blocked = 1;

    if (!load_dungeon(&data, &size, path, sizeof(path))) {
        printf("SKIP: real DM2 DUNGEON.DAT not found for c_light scan\n");
        return;
    }
    CHECK("real DM2 DUNGEON.DAT loads for c_light descriptor scan",
          dm2_v1_dungeon_load(&real_dungeon, data, (int)size) == 0);
    if (real_dungeon.raw_data) {
        for (int level = 0; level < real_dungeon.level_count; ++level) {
            DM2_V1_CLightMapDescriptorReceipt map;
            DM2_V1_CLightSourceState real_source;
            DM2_V1_CLightM11Receipt real_receipt;
            uint32_t first_hash;

            memset(&map, 0, sizeof(map));
            if (!dm2_v1_dungeon_c_light_map_descriptor_receipt(
                    &real_dungeon, level, &map)) {
                continue;
            }
            ++descriptors_seen;
            memset(&real_source, 0, sizeof(real_source));
            real_source.dynamic_map = map.dynamic_light;
            if (map.dynamic_light) {
                /* A real DUNGEON.DAT descriptor proves only the dynamic
                 * branch selector. It does not contain v1e0974, party-hand
                 * charges, spell effects, rain globals, or v1e0978. Never
                 * manufacture those values in a real-data regression. */
                if (dm2_v1_c_light_m11_receipt_build_for_map(
                        scene, &map, &real_source, &real_receipt)) {
                    dynamic_blocked = 0;
                }
                ++dynamic_maps;
                continue;
            }
            real_source.valid = 1;
            real_source.source_state_hash = map.descriptor_hash;
            if (!dm2_v1_c_light_m11_receipt_build_for_map(
                    scene, &map, &real_source, &real_receipt)) {
                map_bound = 0;
                continue;
            }
            ++evaluated;
            ++fixed_maps;
            first_hash = real_receipt.receipt_hash;
            ++map.descriptor_hash;
            if (dm2_v1_c_light_m11_receipt_build_for_map(
                    scene, &map, &real_source, &real_receipt) &&
                real_receipt.receipt_hash == first_hash) {
                map_bound = 0;
            }
        }
    }
    CHECK("real DUNGEON.DAT exposes c_light map descriptors",
          descriptors_seen > 0);
    CHECK("real c_light receipts are bound to descriptor hashes", map_bound);
    CHECK("real DUNGEON.DAT exposes dynamic c_light branch", dynamic_maps > 0);
    CHECK("real dynamic c_light branch stays blocked without source state",
          dynamic_blocked);
    CHECK("real DUNGEON.DAT exposes fixed or bounded c_light branch",
          fixed_maps > 0 || (dynamic_maps > 0 && evaluated == 0));
    dm2_v1_dungeon_free(&real_dungeon);
    free(data);
}

/* Independent _0b36_037e reference for opaque DRAW_DUNGEON_GRAPHIC.
 * SKWIN/SkWinCore.cpp:21830-21880 and :48016-48026 pass no color keys
 * for floor or ceiling. The table belongs to this original GDAT. */
static int source_scene_palette(const DM2_V1_AssetLoader *loader,
                                const DM2_V1_InterfaceActionTable *table,
                                int style, int field, unsigned light,
                                uint8_t palette[16])
{
    (void)loader;
    (void)style;
    (void)field;
    if (!table || !table->valid || table->tail_size < 512u || light > 64u)
        return 0;
    for (unsigned i = 0u; i < 16u; ++i) {
        unsigned color = palette[i];
        palette[i] = (uint8_t)color;
        if (!light) continue;
        size_t pair = (size_t)table->tail_offset + 2u * color;
        unsigned group = table->raw[pair];
        unsigned index = table->raw[pair + 1u];
        if (group >= table->group_count) return 0;
        const DM2_V1_InterfaceActionGroup *g = &table->groups[group];
        if (!g->length || index >= g->length) return 0;
        unsigned target = table->raw[g->primary_offset + index] *
                          (64u - light) / 64u;
        unsigned selected = 0u;
        for (; selected + 1u < g->length; ++selected) {
            unsigned left = table->raw[g->primary_offset + selected];
            unsigned right = table->raw[g->primary_offset + selected + 1u];
            if (left <= target && target <= right) {
                if (target - left > right - target) ++selected;
                break;
            }
        }
        palette[i] = table->raw[g->secondary_offset + selected];
    }
    return 1;
}

static void test_real_pc_scene_opaque_light_palettes(DM2_V1_BootProfile *profile)
{
    const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(profile);
    DM2_V1_InterfaceActionTable table;
    int compared[2] = {0, 0};
    int changed_scene_key = 0;
    int ok = loader && dm2_v1_boot_interface_action_table(profile, &table);

    for (int style = 0; ok && style < 6; ++style) {
        for (unsigned light = 0u; ok && light <= 50u; light += 10u) {
            DM2_V1_GdatSceneM11CommandPlan plan;
            uint8_t expected[2][16];
            int local[2] = {0, 0};
            memset(&plan, 0, sizeof(plan));
            if (!dm2_v1_boot_gdat_scene_m11_command_plan(profile, style, &plan)) {
                ok = 0;
                break;
            }
            for (int i = 0; i < 2; ++i) {
                const DM2_V1_GdatSceneM11Command *c = &plan.commands[i];
                memcpy(expected[i], c->palette16, sizeof(expected[i]));
                local[i] = c->format == DM2_IMG_FMT_IMG3 ||
                           c->format == DM2_IMG_FMT_U4;
                if (local[i]) {
                    uint8_t old_key = plan.scene_colorkey < 16u
                        ? expected[i][plan.scene_colorkey] : 0u;
                    if (!source_scene_palette(loader, &table, style, c->field,
                                              light, expected[i])) ok = 0;
                    if (light && plan.scene_colorkey < 16u &&
                        expected[i][plan.scene_colorkey] != old_key)
                        ++changed_scene_key;
                    ++compared[i];
                }
            }
            if (!ok || !dm2_v1_boot_gdat_scene_m11_apply_light_palette(
                    profile, 0, (uint8_t)light, 0x55463443u, &plan)) ok = 0;
            for (int i = 0; ok && i < 2; ++i) {
                const DM2_V1_GdatSceneM11Command *c = &plan.commands[i];
                if (!local[i] &&
                    (c->format == DM2_IMG_FMT_IMG9 || c->format == DM2_IMG_FMT_U8)) {
                    /* Independent source _0b36_037e oracle for all physical
                     * indices, including indices above the local 16. */
                    for (unsigned color = 0u; color < 256u; ++color) {
                        unsigned result = color;
                        if (light) {
                            size_t pair = (size_t)table.tail_offset + result * 2u;
                            unsigned group = table.raw[pair];
                            unsigned index = table.raw[pair + 1u];
                            if (group >= table.group_count) { ok = 0; break; }
                            const DM2_V1_InterfaceActionGroup *g = &table.groups[group];
                            if (!g->length || index >= g->length) { ok = 0; break; }
                            unsigned target = table.raw[g->primary_offset + index] *
                                              (64u - light) / 64u;
                            unsigned n = 0u;
                            for (; n + 1u < g->length; ++n) {
                                unsigned left = table.raw[g->primary_offset + n];
                                unsigned right = table.raw[g->primary_offset + n + 1u];
                                if (left <= target && target <= right) {
                                    if (target - left > right - target) ++n;
                                    break;
                                }
                            }
                            result = table.raw[g->secondary_offset + n];
                        }
                        if (!c->lit_palette256_hash ||
                            c->lit_palette256[color] != result) ok = 0;
                    }
                }
                if (memcmp(expected[i], c->palette16, sizeof(expected[i])) ||
                    (local[i] && (c->palette_darkness != light ||
                     c->palette_light_receipt_hash != 0x55463443u ||
                     !c->palette_transform_hash)) ||
                    (!local[i] && !c->lit_palette256_hash &&
                     (c->palette_light_receipt_hash || c->palette_transform_hash))) ok = 0;
            }
            dm2_v1_gdat_scene_m11_command_plan_free(&plan);
        }
    }
    CHECK("PC opaque floor/ceiling palettes match source light at every level",
          ok && compared[0] > 0 && compared[1] > 0 && changed_scene_key > 0);
    if (ok) {
        int direct_ok = 1;
        static const unsigned distance_darkness[4] = {0u, 0u, 12u, 28u};
        static const unsigned moving_darkness[4] = {0u, 0u, 5u, 19u};
        for (unsigned moving = 0u; direct_ok && moving <= 1u; ++moving)
        for (unsigned route = 0u; direct_ok && route <= 20u; ++route)
        for (unsigned light = 0u; direct_ok && light <= 50u; light += 10u) {
            DM2_V1_GdatDoorOverlayM11CommandPlan doors = {0};
            doors.command_count = 1u;
            doors.commands[0].kind = route >= 17u ? DM2_V1_GDAT_DOOR_OVERLAY_DESTROYED_MASK
                : route >= 13u ? DM2_V1_GDAT_DOOR_OVERLAY_ORNATE
                : route >= 9u ? DM2_V1_GDAT_DOOR_BUTTON
                : route ? DM2_V1_GDAT_DOOR_PANEL : DM2_V1_GDAT_DOOR_FRAME;
            doors.commands[0].direct_scene_palette = route == 0u;
            doors.commands[0].direct_temp_palette = route != 0u;
            unsigned distance = route ? (route - 1u) % 4u : 0u;
            size_t conversion_size = 0u;
            const uint8_t *conversion;
            doors.commands[0].draw_distance = (uint8_t)distance;
            doors.commands[0].light_palette = (uint8_t)distance;
            doors.commands[0].movement_active = (uint8_t)moving;
            doors.commands[0].graphicsset_index = route >= 5u ? 5u : 1u;
            conversion = route ? dm2_v1_asset_load_typed_sized(loader,
                DM2_GDAT_CATEGORY_GRAPHICSSET, doors.commands[0].graphicsset_index,
                DM2_GDAT_ENTRY_TYPE_RAW7, (int)(distance + moving * 9u), &conversion_size) : NULL;
            if ((!moving && route >= 5u && distance && (!conversion || conversion_size != 256u)) ||
                (conversion && conversion_size != 256u)) direct_ok = 0;
            if (!dm2_v1_gdat_door_overlay_m11_command_plan_refresh_hash(&doors) ||
                !dm2_v1_boot_gdat_door_overlay_apply_light_palette(
                    profile, (uint8_t)light, 0x55463443u, &doors)) {
                direct_ok = 0;
                break;
            }
            for (unsigned color = 0u; color < 256u; ++color) {
                unsigned expected = conversion ? conversion[color] : color;
                unsigned distance_light = moving ? moving_darkness[distance] : distance_darkness[distance];
                unsigned darkness = route && !conversion
                    ? 64u - ((64u - distance_light) *
                             (64u - light) / 64u) : light;
                if (darkness) {
                    size_t pair = (size_t)table.tail_offset + expected * 2u;
                    unsigned group = table.raw[pair], index = table.raw[pair + 1u];
                    if (group >= table.group_count) { direct_ok = 0; break; }
                    const DM2_V1_InterfaceActionGroup *g = &table.groups[group];
                    if (!g->length || index >= g->length) { direct_ok = 0; break; }
                    unsigned target = table.raw[g->primary_offset + index] *
                                      (64u - darkness) / 64u;
                    unsigned n = 0u;
                    for (; n + 1u < g->length; ++n) {
                        unsigned left = table.raw[g->primary_offset + n];
                        unsigned right = table.raw[g->primary_offset + n + 1u];
                        if (left <= target && right >= target) {
                            if (target - left > right - target) ++n;
                            break;
                        }
                    }
                    expected = table.raw[g->secondary_offset + n];
                }
                if (doors.commands[0].lit_palette256[color] != expected)
                    direct_ok = 0;
            }
            if (!doors.commands[0].lit_palette256_hash ||
                doors.commands[0].palette_light_receipt_hash != 0x55463443u)
                direct_ok = 0;
        }
        CHECK("PC C8 door lighting uses all 256 source indices at each distance", direct_ok);
        int local_ok = 1;
        for (unsigned moving = 0u; local_ok && moving <= 1u; ++moving)
        for (unsigned distance = 0u; local_ok && distance < 4u; ++distance)
        for (unsigned style = 1u; local_ok && style <= 5u; style += 4u)
        for (unsigned kind = 0u; local_ok && kind < 7u; ++kind)
        for (unsigned light = 0u; local_ok && light <= 50u; light += 10u) {
            if (distance && kind >= 1u && kind <= 3u) continue;
            DM2_V1_GdatDoorOverlayM11CommandPlan doors = {0};
            uint8_t expected[16];
            size_t size = 0u;
            const uint8_t *conversion = dm2_v1_asset_load_typed_sized(loader,
                DM2_GDAT_CATEGORY_GRAPHICSSET, (int)style,
                DM2_GDAT_ENTRY_TYPE_RAW7, (int)(distance + moving * 9u), &size);
            unsigned distance_light = moving ? moving_darkness[distance] : distance_darkness[distance];
            unsigned darkness = conversion ? light :
                64u - ((64u - distance_light) * (64u - light) / 64u);
            if ((!moving && style == 5u && distance && (!conversion || size != 256u)) ||
                (conversion && size != 256u)) { local_ok = 0; break; }
            doors.command_count = 1u;
            doors.commands[0].kind = kind == 1u ? DM2_V1_GDAT_DOOR_SIDE_FRAME_LEFT
                : kind == 2u ? DM2_V1_GDAT_DOOR_SIDE_FRAME_RIGHT
                : kind == 3u ? DM2_V1_GDAT_DOOR_FRAME
                : kind == 4u ? DM2_V1_GDAT_DOOR_BUTTON
                : kind == 5u ? DM2_V1_GDAT_DOOR_OVERLAY_ORNATE
                : kind == 6u ? DM2_V1_GDAT_DOOR_OVERLAY_DESTROYED_MASK
                : DM2_V1_GDAT_DOOR_PANEL;
            if (kind == 3u) {
                doors.commands[0].rect_table_hash = 1u;
                doors.commands[0].rect_row_hash = 1u;
                conversion = NULL; /* DRAW_DUNGEON_GRAPHIC bypasses conversion. */
                darkness = light;
            }
            doors.commands[0].graphicsset_index = (uint8_t)style;
            doors.commands[0].draw_distance = (uint8_t)distance;
            doors.commands[0].light_palette = (uint8_t)distance;
            doors.commands[0].movement_active = (uint8_t)moving;
            for (unsigned p = 0u; p < 16u; ++p) {
                doors.commands[0].palette16[p] = (uint8_t)(p * 17u);
                expected[p] = conversion ? conversion[p * 17u] : (uint8_t)(p * 17u);
            }
            if (!source_scene_palette(loader, &table, (int)style, 0,
                                      darkness, expected) ||
                !dm2_v1_gdat_door_overlay_m11_command_plan_refresh_hash(&doors) ||
                !dm2_v1_boot_gdat_door_overlay_apply_light_palette(
                    profile, (uint8_t)light, 0x55463443u, &doors) ||
                memcmp(expected, doors.commands[0].palette16, sizeof(expected)))
                local_ok = 0;
        }
        CHECK("PC C4 door panels, jambs and top frames use source lighting", local_ok);
    }
}

static void test_real_pc_u4_ceiling_light_palette(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    DM2_V1_BootStartupLaunch launch;
    DM2_V1_BootProfile *profile = NULL;
    const DM2_V1_DungeonData *dungeon;
    DM2_V1_GdatSceneM11CommandPlan plan;
    DM2_V1_GdatSceneLightM11Receipt scene;
    DM2_V1_CLightMapDescriptorReceipt map;
    int ok = 0;

    memset(&plan, 0, sizeof(plan));
    memset(&launch, 0, sizeof(launch));
    if (!archive || !archive[0] ||
        !dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !(profile = launch.profile)) {
        CHECK("PC start ceiling U4 palette inputs load", 0);
        goto done;
    }
    test_real_pc_scene_opaque_light_palettes(profile);
    dungeon = (const DM2_V1_DungeonData *)profile->dungeon_data;
    if (!dungeon || !dm2_v1_boot_gdat_scene_m11_command_plan(profile, 4, &plan) ||
        !dm2_v1_gdat_scene_light_m11_receipt(&plan, &scene) ||
        !dm2_v1_dungeon_c_light_map_descriptor_receipt(dungeon, 1, &map)) {
        CHECK("PC start ceiling U4 palette inputs load", 0);
        goto done;
    }
    CHECK("PC start map 1 uses style 4 U4 ceiling and IMG9 floor",
          dm2_v1_dungeon_get_map_graphics_style(dungeon, 1) == 4 &&
              dungeon->initial_party_pose_valid &&
              plan.commands[0].format == DM2_IMG_FMT_IMG9 &&
              plan.commands[1].format == DM2_IMG_FMT_U4 &&
              !plan.commands[1].physical_palette_indices &&
              map.dynamic_light == 1u);
    /* Map 1's descriptor selects dynamic light, so this media-only test
     * cannot claim a live c_light state. Exercise the palette translator with
     * an explicitly synthetic parameter/hash; runtime light admission has
     * separate source-state tests above. */
    {
        uint8_t before[16];
        memcpy(before, plan.commands[1].palette16, sizeof(before));
        ok = dm2_v1_boot_gdat_scene_m11_apply_light_palette(
                 profile, 0, 10u, 0x55463443u, &plan) &&
             plan.commands[1].palette_light_receipt_hash == 0x55463443u &&
             plan.commands[1].palette_transform_hash != 0u &&
             memcmp(before, plan.commands[1].palette16, sizeof(before)) != 0 &&
             plan.commands[0].palette_light_receipt_hash == 0x55463443u &&
             plan.commands[0].lit_palette256_hash != 0u;
    }
    CHECK("PC U4 ceiling palette transform fixture preserves IMG9 index identity",
          ok);

done:
    dm2_v1_gdat_scene_m11_command_plan_free(&plan);
    dm2_v1_boot_startup_launch_cleanup(&launch);
}

int main(void)
{
    DM2_V1_GdatSceneLightM11Receipt scene;
    DM2_V1_CLightSourceState source;
    DM2_V1_CLightM11Receipt receipt;
    DM2_V1_ViewportState viewport;
    DM2_V1_DungeonData dungeon;
    DM2_V1_CLightMapDescriptorReceipt map_receipt;
    uint8_t framebuffer[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    uint8_t raw_dungeon[44u + 16u];

    memset(&scene, 0, sizeof(scene));
    memset(&source, 0, sizeof(source));
    scene.valid = 1;
    scene.graphicsset = 2u;
    scene.scene_control_hash = 0x53434e45u;
    source.valid = 1;
    source.source_state_hash = 0x434c4954u;

    source.dynamic_map = 0u;
    source.base_light = 5u; /* Must be ignored: non-dynamic base is one. */
    source.darkness_offset = 0u;
    CHECK("non-dynamic c_light starts at the source level one",
          dm2_v1_c_light_m11_receipt_build(&scene, &source, &receipt) &&
              receipt.valid && receipt.light_level == 1u &&
              receipt.graphicsset == scene.graphicsset &&
              receipt.receipt_hash != 0u);

    source.dynamic_map = 1u;
    source.base_light = 5u;
    source.darkness_offset = 2u;
    CHECK("dynamic c_light subtracts observed darkness from v1e0974",
          dm2_v1_c_light_m11_receipt_build(&scene, &source, &receipt) &&
              receipt.light_level == 3u && receipt.dynamic_map == 1u);

    source.darkness_offset = 12u;
    CHECK("c_light clamps a dark dynamic result to zero",
          dm2_v1_c_light_m11_receipt_build(&scene, &source, &receipt) &&
              receipt.light_level == 0u);

    source.darkness_offset = 2u;
    CHECK("authenticated c_light binds only its matching scene transaction",
          dm2_v1_c_light_m11_receipt_build(&scene, &source, &receipt));
    memset(&viewport, 0, sizeof(viewport));
    memset(framebuffer, 0, sizeof(framebuffer));
    dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
    dm2_v1_viewport_set_source_materials_required(&viewport, 1);
    dm2_v1_viewport_set_gdat_scene_control(
        &viewport, 1, scene.graphicsset, scene.scene_control_hash,
        0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    dm2_v1_viewport_set_c_light_receipt(&viewport, &receipt);
    CHECK("c_light reaches source-required dungeon-square metadata",
          viewport.gdat_c_light_receipt_ready &&
              viewport.gdat_c_light_level == 3u &&
              viewport.squares[DM2_SQ_D0C].light_level == 3u);
    dm2_v1_viewport_render(&viewport);
    CHECK("M11 frame consumes authenticated c_light metadata without pixels",
          viewport.gdat_c_light_consumed_count == 1 &&
              viewport.gdat_c_light_receipt_hash == receipt.receipt_hash);
    {
        uint8_t palette_darkness = 0u;
        CHECK("DISPLAY_VIEWPORT palette parameter is c_light times ten",
              dm2_v1_c_light_m11_palette_darkness(
                  &scene, &receipt, &palette_darkness) &&
                  palette_darkness == 30u);
    }
    {
        uint8_t floor_darkness = 0xffu;
        uint8_t ceiling_darkness = 0xffu;
        CHECK("_32cb_0804 keeps the c_light parameter for stationary floor/ceiling",
              dm2_v1_gdat_scene_m11_plane_palette_darkness(
                  DM2_GDAT_GFXSET_FLOOR, 30u, &floor_darkness) &&
                  dm2_v1_gdat_scene_m11_plane_palette_darkness(
                      DM2_GDAT_GFXSET_CEIL, 30u, &ceiling_darkness) &&
                  floor_darkness == 30u && ceiling_darkness == 30u);
        CHECK("plane lighting rejects non-plane fields and out-of-range input",
              !dm2_v1_gdat_scene_m11_plane_palette_darkness(
                  2u, 30u, &floor_darkness) && floor_darkness == 0u &&
                  !dm2_v1_gdat_scene_m11_plane_palette_darkness(
                      DM2_GDAT_GFXSET_FLOOR, 65u, &floor_darkness));
    }
    {
        uint8_t field = 0xffu;
        CHECK("moving _32cb_0804 selects dt07/9 and dt07/10 for scene planes",
              dm2_v1_gdat_scene_m11_plane_translation_field(
                  DM2_GDAT_GFXSET_FLOOR, 1, &field) && field == 9u &&
                  dm2_v1_gdat_scene_m11_plane_translation_field(
                      DM2_GDAT_GFXSET_CEIL, 1, &field) && field == 10u);
        CHECK("stationary _32cb_0804 retains dt07/0 and dt07/1",
              dm2_v1_gdat_scene_m11_plane_translation_field(
                  DM2_GDAT_GFXSET_FLOOR, 0, &field) && field == 0u &&
                  dm2_v1_gdat_scene_m11_plane_translation_field(
                      DM2_GDAT_GFXSET_CEIL, 0, &field) && field == 1u);
    }
    {
        uint8_t palette[] = { 0u, 1u, 42u, 255u };
        uint8_t translation[256];
        uint32_t translation_hash = 0u;

        for (unsigned i = 0u; i < sizeof(translation); ++i) {
            translation[i] = (uint8_t)(255u - i);
        }
        CHECK("TRANSLATE_PALETTE consumes the exact dt07 lookup bytes",
              dm2_v1_gdat_scene_m11_translate_palette(
                  palette, sizeof(palette), translation, sizeof(translation),
                  &translation_hash) && translation_hash != 0u &&
                  palette[0] == 255u && palette[1] == 254u &&
                  palette[2] == 213u && palette[3] == 0u);
        CHECK("TRANSLATE_PALETTE rejects a partial dt07 lookup",
              !dm2_v1_gdat_scene_m11_translate_palette(
                  palette, sizeof(palette), translation, 255u,
                  &translation_hash) && translation_hash == 0u);
    }
    ++scene.scene_control_hash;
    dm2_v1_viewport_set_gdat_scene_control(
        &viewport, 1, scene.graphicsset, scene.scene_control_hash,
        0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    dm2_v1_viewport_set_c_light_receipt(&viewport, &receipt);
    CHECK("mismatched scene transaction clears c_light instead of reusing it",
          !viewport.gdat_c_light_receipt_ready &&
              viewport.squares[DM2_SQ_D0C].light_level == 0u);
    {
        uint8_t palette_darkness = 0xffu;
        CHECK("mismatched scene cannot publish a palette parameter",
              !dm2_v1_c_light_m11_palette_darkness(
                  &scene, &receipt, &palette_darkness) &&
                  palette_darkness == 0u);
    }

    source.source_state_hash = 0u;
    CHECK("missing raw c_light state cannot borrow scene controls",
          !dm2_v1_c_light_m11_receipt_build(&scene, &source, &receipt) &&
              !receipt.valid);

    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw_dungeon, 0, sizeof(raw_dungeon));
    dungeon.level_count = 1;
    dungeon.raw_data = raw_dungeon;
    dungeon.raw_size = (int)sizeof(raw_dungeon);
    raw_dungeon[44u + 12u] = 0x00u;
    raw_dungeon[44u + 13u] = 0x30u;
    CHECK("c_light reads dynamic branch from raw map Difficulty",
          dm2_v1_dungeon_c_light_map_descriptor_receipt(
              &dungeon, 0, &map_receipt) && map_receipt.valid &&
              map_receipt.difficulty == 3u && map_receipt.dynamic_light &&
              map_receipt.descriptor_hash != 0u);
    raw_dungeon[44u + 13u] = 0x00u;
    CHECK("difficulty-zero map selects c_light fixed-light branch",
          dm2_v1_dungeon_c_light_map_descriptor_receipt(
              &dungeon, 0, &map_receipt) && !map_receipt.dynamic_light &&
              map_receipt.descriptor_hash != 0u);
    source.valid = 1;
    source.source_state_hash = 0x434c4954u;
    source.dynamic_map = 0u;
    source.base_light = 5u;
    source.darkness_offset = 0u;
    scene.scene_control_hash = 0x53434e45u;
    scene.valid = 1;
    CHECK("c_light state must match source map fixed-light branch",
          dm2_v1_c_light_m11_receipt_build_for_map(
              &scene, &map_receipt, &source, &receipt) &&
              receipt.light_level == 1u &&
              receipt.map_descriptor_hash == map_receipt.descriptor_hash);
    {
        uint32_t fixed_receipt_hash = receipt.receipt_hash;

        ++map_receipt.descriptor_hash;
        CHECK("c_light map-bound receipt hash changes with descriptor identity",
              dm2_v1_c_light_m11_receipt_build_for_map(
                  &scene, &map_receipt, &source, &receipt) &&
                  receipt.light_level == 1u &&
                  receipt.receipt_hash != fixed_receipt_hash);
    }
    source.dynamic_map = 1u;
    CHECK("c_light rejects state from a different map light branch",
          !dm2_v1_c_light_m11_receipt_build_for_map(
              &scene, &map_receipt, &source, &receipt) && !receipt.valid);

    test_class2_db4plus_chain_receipt();
    test_real_dungeon_c_light_receipts(&scene);
    test_real_class2_prefix_c_light_receipts();
    test_real_pc_u4_ceiling_light_palette();

    printf("DM2 c_light receipt: %d/%d passed\n", passed, checks);
    return passed == checks ? 0 : 1;
}
