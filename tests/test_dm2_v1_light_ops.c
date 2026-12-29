/* Test DM2 V1 light operations (c_light.cpp). */

#include "dm2_v1_light_ops_pc34_compat.h"
#include "dm2_v1_light_source_identity.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_skproject_core.h"
#include "dm2_v1_save_post_load_global_effects_pc34_compat.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int16_t g_light;
static int16_t g_queued_val;
static uint32_t g_queued_tick;
static int g_recalc;

static uint8_t g_map_tile_byte;
static int16_t g_light_level;
static int16_t g_dbspec_key;
static int16_t g_light_charges[16];
static int16_t g_hero_items[4][2];
static int16_t g_leader_item = 1;
static int g_high_handle_queried;

static uint8_t mock_map_tile(void *ctx, int16_t map, int offset)
{
    (void)ctx; (void)map; assert(offset == 0x0d); return g_map_tile_byte;
}
static int16_t mock_leader_item(void *ctx) { (void)ctx; return g_leader_item; }
static int16_t mock_hero_count(void *ctx) { (void)ctx; return 0; }
static int16_t mock_one_hero(void *ctx) { (void)ctx; return 1; }
static int16_t mock_hero_item(void *ctx, int hero, int hand)
{
    (void)ctx; return g_hero_items[hero][hand];
}
static uint16_t mock_dbspec(void *ctx, int16_t item, int key)
{
    (void)ctx; g_dbspec_key = (int16_t)key;
    if ((uint16_t)item == 0x9807u) g_high_handle_queried = 1;
    return 0x10;
}
static int16_t mock_charge(void *ctx, int16_t item, int mode)
{
    (void)ctx; (void)mode;
    return g_light_charges[(uint16_t)item == 0x9807u ? 0 : item];
}
static int16_t mock_gdat(void *ctx, int a, int b, int c, int d)
{
    (void)ctx; (void)a; (void)b; (void)c; (void)d; return 0;
}
static void mock_set_level(void *ctx, int16_t level)
{
    (void)ctx; g_light_level = level;
}

static void test_recalc_light_level_source_branches(void)
{
    static const int16_t table_light[16] = {
        0, 5, 12, 24, 33, 40, 46, 51, 59, 68, 76, 82, 89, 94, 97, 100
    };
    static const int16_t table_weather[6] = { 99, 75, 50, 25, 1, 0 };
    DM2_V1_RecalcLightLevelCallbacks cb;
    memset(&cb, 0, sizeof(cb));
    cb.get_map_tile_byte = mock_map_tile;
    cb.get_leader_item = mock_leader_item;
    cb.get_heros_in_party = mock_hero_count;
    cb.get_hero_item = mock_hero_item;
    cb.query_gdat_dbspec_word = mock_dbspec;
    cb.add_item_charge = mock_charge;
    cb.query_gdat_entry_data_index = mock_gdat;
    cb.table1d6702 = table_light;
    cb.table1d6702_size = 16;
    cb.table1d6712 = table_weather;
    cb.table1d6712_size = 6;
    cb.set_light_level = mock_set_level;
    memset(g_light_charges, 0, sizeof(g_light_charges));
    g_light_charges[1] = 5;
    g_dbspec_key = -1;
    g_map_tile_byte = 0x40;
    cb.v1e0978 = 0;
    dm2_v1_recalc_light_level_pc34(&cb, NULL);
    assert(g_light_level == 3);
    assert(g_dbspec_key == 0);

    g_map_tile_byte = 0;
    cb.v1e0978 = 2;
    dm2_v1_recalc_light_level_pc34(&cb, NULL);
    assert(g_light_level == 1);

    g_map_tile_byte = 0x40;
    dm2_v1_recalc_light_level_pc34(&cb, NULL);
    assert(g_light_level == 3);

    /* SKProject sklight.cpp:190-194 writes the comparison into RG1Blo, so
     * only a modifier above 0x0c subtracts one. */
    cb.v1e0978 = 0x0d;
    dm2_v1_recalc_light_level_pc34(&cb, NULL);
    assert(g_light_level == 2);
    printf("  PASS: recalc_light_level follows source tile branches\n");
}

static void test_recalc_light_level_original_tables(void)
{
    const char *home = getenv("HOME");
    char path[1024];
    unsigned char source_bytes[49];
    int16_t charges_table[16];
    int16_t light_table[6];
    FILE *source;
    DM2_V1_RecalcLightLevelCallbacks cb;
    if (!home || snprintf(path, sizeof(path),
            "%s/.firestaff/data/dm2/fmtowns_iso/SKULL.EXP", home) >=
            (int)sizeof(path)) return;
    source = fopen(path, "rb");
    if (!source) {
        puts("SKIP: original FM Towns SKULL.EXP is unavailable");
        return;
    }
    /* Retail SKULL.EXP 0x3c44/0x3c60 provides the light tables consumed
     * by sklight.cpp:114-177; controlled item state isolates the one-pass
     * charge ordering and unsigned record-handle admission. */
    assert(fseek(source, 0x3c44, SEEK_SET) == 0);
    assert(fread(source_bytes, 1u, sizeof(source_bytes), source) ==
           sizeof(source_bytes));
    fclose(source);
    for (int i = 0; i < 16; ++i) {
        charges_table[i] = source_bytes[i];
        assert(dm2_v1_light_table[i] == charges_table[i]);
    }
    for (int i = 0; i < 5; ++i) light_table[i] = source_bytes[28 + i];
    light_table[5] = source_bytes[35];
    memset(&cb, 0, sizeof(cb));
    cb.get_map_tile_byte = mock_map_tile;
    cb.get_leader_item = mock_leader_item;
    cb.get_heros_in_party = mock_one_hero;
    cb.get_hero_item = mock_hero_item;
    cb.query_gdat_dbspec_word = mock_dbspec;
    cb.add_item_charge = mock_charge;
    cb.query_gdat_entry_data_index = mock_gdat;
    cb.table1d6702 = charges_table;
    cb.table1d6702_size = 16;
    cb.table1d6712 = light_table;
    cb.table1d6712_size = 6;
    cb.set_light_level = mock_set_level;
    g_leader_item = (int16_t)0x9807u;
    g_high_handle_queried = 0;
    g_map_tile_byte = 0x40;
    memset(g_light_charges, 0, sizeof(g_light_charges));
    g_hero_items[0][0] = 2;
    g_hero_items[0][1] = 3;
    g_light_charges[3] = 1;
    dm2_v1_recalc_light_level_pc34(&cb, NULL);
    assert(g_high_handle_queried);
    assert(g_light_level == 5);
    g_leader_item = 1;
    puts("PASS: original FM Towns light tables retain source charge order");
}

static void mock_queue(void *ctx, int16_t val, uint32_t tick)
{
    (void)ctx;
    g_queued_val = val;
    g_queued_tick = tick;
}

static void mock_recalc(void *ctx) { (void)ctx; g_recalc = 1; }

static void test_proceed_light_darkness(void)
{
    g_light = 500;
    g_recalc = 0;
    DM2_V1_ProceedLightCallbacks cb = {
        &g_light, dm2_v1_light_table, 16, 1000, mock_queue, mock_recalc
    };
    dm2_v1_proceed_light(0x06, 64, &cb, NULL);
    assert(g_recalc == 1);
    /* c_light.cpp:641-646 halves step 8 and decrements to 3 even for
     * darkness; the timer uses +3 and the delta is -2 * table[3]. */
    assert(g_queued_val == 3 && g_queued_tick == 1016u);
    assert(g_light == 452);
    printf("  PASS: proceed_light_darkness_source_step\n");
}

static void test_proceed_light_bright(void)
{
    g_light = 100;
    g_recalc = 0;
    DM2_V1_ProceedLightCallbacks cb = {
        &g_light, dm2_v1_light_table, 16, 200, mock_queue, mock_recalc
    };
    dm2_v1_proceed_light(0x27, 64, &cb, NULL);
    assert(g_recalc == 1);
    /* step 8 halves/decrements to 3; table[3] adds 24 and the timer
     * value is -3, due at game tick 10200. */
    assert(g_queued_val == -3 && g_queued_tick == 10200u);
    assert(g_light == 124);
    printf("  PASS: proceed_light_bright_source_step\n");
}

static void test_proceed_light_torch(void)
{
    g_light = 100;
    g_recalc = 0;
    DM2_V1_ProceedLightCallbacks cb = {
        &g_light, dm2_v1_light_table, 16, 500, mock_queue, mock_recalc
    };
    dm2_v1_proceed_light(0x26, 80, &cb, NULL);
    assert(g_recalc == 1);
    /* step 10 becomes 10/4 + 1 = 3; source skip00710 bypasses the
     * half-step/decrement used by darkness and bright light. */
    assert(g_queued_val == -3 && g_queued_tick == 3396u);
    assert(g_light == 124);
    printf("  PASS: proceed_light_torch_source_step\n");
}

static void test_proceed_light_invalid(void)
{
    g_light = 100;
    g_recalc = 0;
    DM2_V1_ProceedLightCallbacks cb = {
        &g_light, dm2_v1_light_table, 16, 0, mock_queue, mock_recalc
    };
    dm2_v1_proceed_light(0x05, 50, &cb, NULL);
    assert(g_recalc == 0);
    assert(g_light == 100);
    printf("  PASS: proceed_light_invalid\n");
}

/* ---- check_recompute_light tests ---- */

static int g_dirty_flag;
static int g_recomputed;

static int mock_is_dirty(void *ctx) { (void)ctx; return g_dirty_flag; }
static void mock_recompute(void *ctx) { (void)ctx; g_recomputed = 1; }
static void mock_clear_dirty(void *ctx) { (void)ctx; g_dirty_flag = 0; }

typedef struct {
    int calls;
    int resolve;
    uint8_t radius, flags;
    int16_t map, x, y;
} Mode7VisitProbe;

static int mock_mode7_add_background(void *ctx, uint8_t radius,
                                     int16_t map, int16_t x, int16_t y,
                                     uint8_t flags)
{
    Mode7VisitProbe *probe = (Mode7VisitProbe *)ctx;
    probe->calls++;
    probe->radius = radius;
    probe->map = map;
    probe->x = x;
    probe->y = y;
    probe->flags = flags;
    return probe->resolve;
}

static void test_mode7_action23_visit_order(void)
{
    Mode7VisitProbe probe;
    memset(&probe, 0, sizeof(probe));
    probe.resolve = 1;
    assert(dm2_v1_mode7_action23_visit_tile(
        0x8000u, 5u, 38, 6, 6, mock_mode7_add_background, &probe) == 0);
    assert(probe.calls == 0);
    assert(dm2_v1_mode7_action23_visit_tile(
        0x8010u, 5u, 38, 6, 6, mock_mode7_add_background, &probe) == 1);
    assert(probe.calls == 1 && probe.radius == 5u && probe.map == 38 &&
           probe.x == 6 && probe.y == 6 && probe.flags == 4u);
    probe.resolve = 0;
    assert(dm2_v1_mode7_action23_visit_tile(
        0x0010u, 5u, 3, 1, 2, mock_mode7_add_background, &probe) == -1);
    assert(probe.calls == 2 && probe.map == 3 && probe.x == 1 &&
           probe.y == 2);
    assert(dm2_v1_mode7_action23_visit_tile(
        0x0010u, 0u, 3, 1, 2, mock_mode7_add_background, &probe) == -1);
    assert(dm2_v1_mode7_action23_visit_tile(
        0x0010u, 9u, 3, 1, 2, mock_mode7_add_background, &probe) == -1);
    assert(dm2_v1_mode7_action23_visit_tile(
        0x0010u, 5u, 3, 1, 2, NULL, &probe) == -1);
    assert(probe.calls == 2);
}

static void test_mode7_go_there_tile_admission(void)
{
    assert(dm2_v1_mode7_go_there_tile_admission(0x00u, -1) == -1);
    assert(dm2_v1_mode7_go_there_tile_admission(0x10u, -1) == -1);
    assert(dm2_v1_mode7_go_there_empty_class0_admission(
        0x00u, -1, 0) == 1);
    assert(dm2_v1_mode7_go_there_empty_class0_admission(
        0x10u, -1, 1) == 0);
    assert(dm2_v1_mode7_go_there_empty_class0_admission(
        0x10u, 0x0855, 0) == -1);
    assert(dm2_v1_mode7_go_there_tile_admission(0x10u, 0) == -1);
    assert(dm2_v1_mode7_go_there_tile_admission(0x40u, -1) == -1);
    assert(dm2_v1_mode7_go_there_tile_admission(0x60u, -1) == 0);
    assert(dm2_v1_mode7_go_there_tile_admission(0x80u, -1) == 0);
    assert(dm2_v1_mode7_go_there_tile_admission(0xb4u, -1) == 0);
    assert(dm2_v1_mode7_go_there_tile_admission(0xb0u, -1) == -1);
    assert(dm2_v1_mode7_go_there_tile_admission(0xc0u, -1) == 0);
    assert(dm2_v1_mode7_go_there_tile_admission(0xc4u, -1) == -1);
    assert(dm2_v1_mode7_go_there_tile_admission(0xc5u, -1) == -1);
    assert(dm2_v1_mode7_go_there_tile_admission(0xe0u, -1) == 0);
    assert(dm2_v1_mode7_go_there_class1_raw30_admission(
        0x30u, 1, 0) == 1);
    assert(dm2_v1_mode7_go_there_class1_raw30_admission(
        0x30u, 1, 1) == 0);
    assert(dm2_v1_mode7_go_there_class1_raw30_admission(
        0x30u, 0, 0) == -1);
    assert(dm2_v1_mode7_go_there_class1_raw30_admission(
        0x31u, 1, 0) == -1);
    assert(dm2_v1_mode7_go_there_class1_no_record_admission(
        0x20u, -1, 0) == 1);
    assert(dm2_v1_mode7_go_there_class1_no_record_admission(
        0x2fu, -1, 1) == 0);
    assert(dm2_v1_mode7_go_there_class1_no_record_admission(
        0x20u, 0x0da2, 0) == -1);
    assert(dm2_v1_mode7_go_there_class1_no_record_admission(
        0x30u, -1, 0) == -1);
    assert(dm2_v1_mode7_go_there_class1_no_record_admission(
        0x10u, -1, 0) == -1);
    assert(dm2_v1_mode7_go_there_class0_record_admission(
        0x10u, 0x0855, 1, 0) == 1);
    assert(dm2_v1_mode7_go_there_class0_record_admission(
        0x10u, 0x0855, 1, 1) == 0);
    assert(dm2_v1_mode7_go_there_class0_record_admission(
        0x10u, 0x0855, 0, 0) == -1);
    assert(dm2_v1_mode7_go_there_class0_record_admission(
        0x10u, -1, 1, 0) == -1);
}

static void test_mode7_tile_accumulator(void)
{
    int16_t base = 0;
    int16_t dark = 0;
    /* Original FM Towns map 38 (6,6) and admitted map 3 type-zero floor
     * receipts resolve to zero F8 light in the dungeon-loader media test. */
    assert(dm2_v1_mode7_light_accumulate_tile(
        0u, 0, 0, 0, &base, &dark));
    assert(base == 0 && dark == 0);
    assert(dm2_v1_mode7_light_accumulate_tile(
        3u, 50, 70, 80, &base, &dark));
    assert(base == 55 && dark == 25); /* 50-45 + 80-30, and 70-45. */
    assert(dm2_v1_mode7_light_accumulate_tile(
        8u, 1, 1, 1, &base, &dark));
    assert(base == 60 && dark == 27); /* floors 2 and 3. */
    assert(dm2_v1_mode7_light_accumulate_tile(
        9u, 1, 1, 100, &base, &dark));
    assert(base == 62 && dark == 29); /* weather falls away beyond 8. */
    base = 32767;
    dark = 32767;
    assert(dm2_v1_mode7_light_accumulate_tile(
        0u, 1, 1, 0, &base, &dark));
    assert(base == -32767 && dark == -32767); /* source i16 wrap. */
    assert(!dm2_v1_mode7_light_accumulate_tile(
        0u, 1, 1, 0, NULL, &dark));
    assert(!dm2_v1_mode7_light_accumulate_tile(
        0u, 1, 1, 0, &base, NULL));
}

static uint8_t *read_mode7_media(const char *path, size_t *out_size)
{
    FILE *file = fopen(path, "rb");
    long size;
    uint8_t *bytes;
    if (!file) return NULL;
    if (fseek(file, 0, SEEK_END) != 0 || (size = ftell(file)) <= 0 ||
        fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }
    bytes = malloc((size_t)size);
    if (!bytes || fread(bytes, 1u, (size_t)size, file) != (size_t)size) {
        free(bytes);
        fclose(file);
        return NULL;
    }
    fclose(file);
    *out_size = (size_t)size;
    return bytes;
}

static int read_mode7_dungeon_tile(void *ctx, int map, int x, int y,
                                   uint8_t *out_tile)
{
    int raw = dm2_v1_dungeon_get_tile_raw(
        (const DM2_V1_DungeonData *)ctx, map, x, y);
    if (!out_tile || raw < 0 || raw > 255) return 0;
    *out_tile = (uint8_t)raw;
    return 1;
}

static void test_light_identity_original_media(
    DM2_V1_DungeonData *dungeon, DM2_V1_RecordPoolSet *pools,
    DM2_V1_AssetLoader *graphics)
{
    DM2_V1_CLightMapDescriptorReceipt map;
    DM2_V1_GameState game;
    DM2_V1_Party party;
    DM2_V1_WeatherState weather;
    DM2_V1_UpdateWeatherState weather_chain;
    DM2_V1_LightSourceIdentityInputs in;
    DM2_V1_LightSourceIdentity base, changed;
    uint8_t savegames1[128] = {0};
    uint32_t inventory[4u * 30u] = {0};
    int tile_offset, link_offset;
    memset(&map, 0, sizeof(map));
    memset(&game, 0, sizeof(game));
    memset(&party, 0, sizeof(party));
    memset(&weather, 0, sizeof(weather));
    memset(&weather_chain, 0, sizeof(weather_chain));
    memset(&in, 0, sizeof(in));
    assert(dm2_v1_dungeon_c_light_map_descriptor_receipt(
        dungeon, 3, &map) && map.valid);
    game.current_level = 3;
    game.party_x = 13;
    game.party_y = 10;
    party.heros_in_party = 1;
    in.map = &map;
    in.dungeon = dungeon;
    in.records = pools;
    in.gdat = graphics;
    in.game = &game;
    in.party = &party;
    in.weather = &weather;
    in.weather_chain = &weather_chain;
    in.weather_light_valid = 1;
    in.savegames1 = savegames1;
    in.savegames1_size = sizeof(savegames1);
    in.champion_inventory_objects = inventory;
    in.champion_inventory_count = sizeof(inventory) / sizeof(inventory[0]);
    assert(dm2_v1_light_source_identity(&in, &base) && base.valid);
    {
        DM2_V1_SksaveMapOwner saved = {0};
        uint8_t tiles[2] = {0x20u, 0x00u};
        uint16_t columns[1] = {0u}, links[1] = {0xffffu};
        saved.valid = 1;
        saved.map_tiles = tiles; saved.map_tiles_size = sizeof(tiles);
        saved.column_indices = columns; saved.column_index_count = 1;
        saved.ground_stack_links = links; saved.ground_stack_count = 1;
        in.saved_map = &saved;
        assert(dm2_v1_light_source_identity(&in, &changed) && changed.dungeon != base.dungeon);
        base = changed;
        tiles[0] ^= 1u;
        assert(dm2_v1_light_source_identity(&in, &changed) && changed.combined != base.combined);
        tiles[0] ^= 1u; columns[0] ^= 1u;
        assert(dm2_v1_light_source_identity(&in, &changed) && changed.combined != base.combined);
        columns[0] ^= 1u; links[0] ^= 1u;
        assert(dm2_v1_light_source_identity(&in, &changed) && changed.combined != base.combined);
        saved.valid = 0;
        assert(!dm2_v1_light_source_identity(&in, &changed));
        in.saved_map = NULL;
        assert(dm2_v1_light_source_identity(&in, &base));
    }
    assert(dm2_v1_light_source_identity_fold(UINT64_C(0x100000000)) !=
           dm2_v1_light_source_identity_fold(0u));
    assert(dm2_v1_light_source_identity_fold(1u) !=
           dm2_v1_light_source_identity_fold(0u));

    in.graphics_style ^= 1;
    assert(dm2_v1_light_source_identity(&in, &changed) &&
           changed.map != base.map);
    in.graphics_style ^= 1;
    map.descriptor_hash ^= 1u;
    assert(dm2_v1_light_source_identity(&in, &changed) &&
           changed.map != base.map && changed.combined != base.combined &&
           dm2_v1_light_source_identity_fold(changed.map) !=
               dm2_v1_light_source_identity_fold(base.map));
    map.descriptor_hash ^= 1u;
    tile_offset = dungeon->raw_map_data_base + dungeon->level_offsets[3] +
        13 * dungeon->level_heights[3] + 10;
    link_offset = dungeon->square_first_thing_base;
    assert(tile_offset >= 0 && tile_offset < dungeon->raw_size &&
           link_offset >= 0 && link_offset < dungeon->raw_size);
    dungeon->raw_data[tile_offset] ^= 1u;
    assert(dm2_v1_light_source_identity(&in, &changed) &&
           changed.dungeon != base.dungeon &&
           dm2_v1_light_source_identity_fold(changed.dungeon) !=
               dm2_v1_light_source_identity_fold(base.dungeon));
    dungeon->raw_data[tile_offset] ^= 1u;
    dungeon->raw_data[link_offset] ^= 1u;
    assert(dm2_v1_light_source_identity(&in, &changed) &&
           changed.dungeon != base.dungeon);
    dungeon->raw_data[link_offset] ^= 1u;
    assert(pools->pools[4].record_count > 0 && pools->pools[4].bytes);
    pools->pools[4].bytes[0] ^= 1u;
    assert(dm2_v1_light_source_identity(&in, &changed) &&
           changed.records != base.records &&
           dm2_v1_light_source_identity_fold(changed.records) !=
               dm2_v1_light_source_identity_fold(base.records));
    pools->pools[4].bytes[0] ^= 1u;
    graphics->entries[0].cls1 ^= 1u;
    assert(dm2_v1_light_source_identity(&in, &changed) &&
           changed.gdat != base.gdat &&
           dm2_v1_light_source_identity_fold(changed.gdat) !=
               dm2_v1_light_source_identity_fold(base.gdat));
    graphics->entries[0].cls1 ^= 1u;
    if (graphics->raw_data_count) {
        graphics->raw_offsets[0] ^= 1u;
        assert(dm2_v1_light_source_identity(&in, &changed) &&
               changed.gdat != base.gdat);
        graphics->raw_offsets[0] ^= 1u;
    }
    ((uint8_t *)graphics->data)[0] ^= 1u;
    assert(dm2_v1_light_source_identity(&in, &changed) &&
           changed.gdat != base.gdat);
    ((uint8_t *)graphics->data)[0] ^= 1u;
    ((uint8_t *)&party.hero[0])[0] ^= 1u;
    assert(dm2_v1_light_source_identity(&in, &changed) &&
           changed.party_light != base.party_light &&
           dm2_v1_light_source_identity_fold(changed.party_light) !=
               dm2_v1_light_source_identity_fold(base.party_light));
    ((uint8_t *)&party.hero[0])[0] ^= 1u;
    game.party_x ^= 1;
    assert(dm2_v1_light_source_identity(&in, &changed) &&
           changed.party_light != base.party_light);
    game.party_x ^= 1;
    inventory[0] ^= 1u;
    assert(dm2_v1_light_source_identity(&in, &changed) &&
           changed.party_light != base.party_light);
    inventory[0] ^= 1u;
    savegames1[0] ^= 1u;
    assert(dm2_v1_light_source_identity(&in, &changed) &&
           changed.party_light != base.party_light);
    savegames1[0] ^= 1u;
    in.leader_hand_object ^= 1u;
    assert(dm2_v1_light_source_identity(&in, &changed) &&
           changed.party_light != base.party_light);
    in.leader_hand_object ^= 1u;
    in.source_light_level ^= 1;
    assert(dm2_v1_light_source_identity(&in, &changed) &&
           changed.party_light != base.party_light);
    in.source_light_level ^= 1;
    weather.weather_seed ^= 1u;
    assert(dm2_v1_light_source_identity(&in, &changed) &&
           changed.weather != base.weather &&
           dm2_v1_light_source_identity_fold(changed.weather) !=
               dm2_v1_light_source_identity_fold(base.weather));
    weather.weather_seed ^= 1u;
    weather_chain.intensity ^= 1;
    assert(dm2_v1_light_source_identity(&in, &changed) &&
           changed.weather != base.weather);
    weather_chain.intensity ^= 1;
    in.gdat_scene_rain ^= 1u;
    assert(dm2_v1_light_source_identity(&in, &changed) &&
           changed.weather != base.weather);
    in.gdat_scene_rain ^= 1u;
    in.gdat_scene_highest_light_level ^= 1u;
    assert(dm2_v1_light_source_identity(&in, &changed) &&
           changed.weather != base.weather);
    in.gdat_scene_highest_light_level ^= 1u;
    in.gdat = NULL;
    assert(!dm2_v1_light_source_identity(&in, &changed) && !changed.valid);
    in.gdat = graphics;
    in.records = NULL;
    assert(!dm2_v1_light_source_identity(&in, &changed) && !changed.valid);
    in.records = pools;
    in.party = NULL;
    assert(!dm2_v1_light_source_identity(&in, &changed) && !changed.valid);
    in.party = &party;
    in.weather = NULL;
    assert(!dm2_v1_light_source_identity(&in, &changed) && !changed.valid);
    in.weather = &weather;
    in.weather_chain = NULL;
    assert(!dm2_v1_light_source_identity(&in, &changed) && !changed.valid);
    in.weather_chain = &weather_chain;
    in.weather_light_valid = 0;
    assert(!dm2_v1_light_source_identity(&in, &changed) && !changed.valid);
    in.weather_light_valid = 1;
    in.savegames1 = NULL;
    assert(!dm2_v1_light_source_identity(&in, &changed) && !changed.valid);
    printf("  PASS: original FM Towns mutable light source identities\n");
}

static void test_mode7_flags4_original_media(void)
{
    const char *home = getenv("HOME");
    char dungeon_path[1024], graphics_path[1024];
    uint8_t *dungeon_bytes, *graphics_bytes;
    size_t dungeon_size = 0u, graphics_size = 0u;
    DM2_V1_DungeonData dungeon;
    DM2_V1_AssetLoader graphics;
    DM2_V1_CLightFlags4FloorReceipt floor;
    DM2_V1_CLightStoneRoomReceipt room;
    DM2_V1_RecordPoolSet pools;
    DM2_V1_CLightStoneRoomReceipt class1_room;
    DM2_V1_Mode7Flags3Evidence class1_prepass;
    DM2_V1_Mode7TileCache cache;
    DM2_V1_Mode7Action23Node node;
    int16_t tile_light, weather_light, room_darkness;
    int16_t accumulated = 0, darkness = 0;
    if (!home) return;
    assert(snprintf(dungeon_path, sizeof(dungeon_path),
        "%s/.firestaff/data/dm2/fmtowns_iso/DATA/DUNGEON.DAT", home) <
        (int)sizeof(dungeon_path));
    assert(snprintf(graphics_path, sizeof(graphics_path),
        "%s/.firestaff/data/dm2/fmtowns_iso/DATA/GRAPHICS.DAT", home) <
        (int)sizeof(graphics_path));
    dungeon_bytes = read_mode7_media(dungeon_path, &dungeon_size);
    graphics_bytes = read_mode7_media(graphics_path, &graphics_size);
    if (!dungeon_bytes || !graphics_bytes) {
        free(dungeon_bytes);
        free(graphics_bytes);
        printf("  SKIP: FM Towns original media unavailable\n");
        return;
    }
    memset(&dungeon, 0, sizeof(dungeon));
    memset(&graphics, 0, sizeof(graphics));
    assert(dm2_v1_dungeon_load(&dungeon, dungeon_bytes,
                               (int)dungeon_size) == 0);
    assert(dm2_v1_asset_loader_init(&graphics, graphics_bytes,
                                    graphics_size) == 0);
    {
        uint16_t radius = 0xffffu;
        assert(!dm2_v1_query_gdat_entry_data_index(
            &graphics, 8, 0, 11, 0x6d, &radius));
        assert(radius == 0u);
    }
    memset(&pools, 0, sizeof(pools));
    assert(dm2_v1_record_pool_set_init_from_dungeon(&pools, &dungeon));
    {
        static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
        unsigned matched = 0u, redirected = 0u;
        for (int map = 0; map < dungeon.level_count; ++map)
        for (int x = 0; x < dungeon.level_widths[map]; ++x)
        for (int y = 0; y < dungeon.level_heights[map]; ++y) {
            int raw = dm2_v1_dungeon_get_tile_raw(&dungeon, map, x, y);
            int first = dm2_v1_dungeon_get_first_thing(&dungeon, map, x, y);
            if ((raw >> 5) != 3 && (raw >> 5) != 4) continue;
            for (int dir = 0; dir < 4; ++dir) {
                DM2_V1_CLightStoneRoomReceipt mounted, pooled;
                int ar = -1, af = -1;
                int redirect = (raw >> 5) == 4 && ((raw >> 3) & 1) != (dir & 1);
                if (!dm2_v1_dungeon_c_light_class34_receipt(
                        &dungeon, map, x, y, dir, &mounted)) continue;
                if (redirect) {
                    int side = (dir + 1) & 3;
                    ar = dm2_v1_dungeon_get_tile_raw(
                        &dungeon, map, x + dx[side], y + dy[side]);
                    af = dm2_v1_dungeon_get_first_thing(
                        &dungeon, map, x + dx[side], y + dy[side]);
                }
                assert(dm2_v1_c_light_class34_pool_receipt(
                    &dungeon, &pools, map, x, y, raw, first, dir, ar, af, &pooled));
                assert(memcmp(&mounted, &pooled, sizeof(pooled)) == 0);
                if (redirect) {
                    assert(!dm2_v1_c_light_class34_pool_receipt(
                        &dungeon, &pools, map, x, y, raw, first, dir, -1, -1, &pooled));
                    ++redirected;
                }
                ++matched;
            }
        }
        assert(matched && redirected);
    }
    test_light_identity_original_media(&dungeon, &pools, &graphics);
    {
        DM2_V1_FirstCreatureReceipt door;
        assert(dm2_v1_dungeon_get_tile_raw(&dungeon, 3, 7, 4) == 0x94);
        assert(dm2_v1_dungeon_get_first_thing(&dungeon, 3, 7, 4) == 0x0011);
        assert(dm2_v1_record_pool_first_creature_receipt(
            &pools, 0x0011, &door));
        assert(door.valid && door.scanned_records == 1u &&
               door.creature_link == (int16_t)0xfffe);
        assert(dm2_v1_mode8_class4_single_db0_admission(
            0x94u, &door, 0x36e7u, 0) == 1);
        assert(dm2_v1_mode8_class4_single_db0_admission(
            0x94u, &door, 0x36e7u, 1) == 0);
        assert(dm2_v1_mode8_class4_single_db0_admission(
            0x94u, &door, 0x227u, 0) == -1);
    }
    {
        DM2_V1_FirstCreatureReceipt creature;
        int first = dm2_v1_dungeon_get_first_thing(&dungeon, 3, 13, 4);
        assert(dm2_v1_dungeon_get_tile_raw(&dungeon, 3, 13, 4) == 0x30);
        assert(first == 0x0c13);
        assert(dm2_v1_record_pool_first_creature_receipt(
            &pools, (int16_t)first, &creature));
        assert(creature.valid && creature.first_link == 0x0c13 &&
               creature.creature_link == 0x104c &&
               creature.scanned_records == 9u &&
               creature.prefix_db3_only);
        assert(dm2_v1_mode8_class1_creature_admission(
            0x30u, &creature, 0x36e7u, 0) == 1);
        assert(dm2_v1_mode8_class1_creature_admission(
            0x30u, &creature, 0x36e7u, 1) == 0);
        assert(dm2_v1_mode8_class1_creature_admission(
            0x30u, &creature, 0x227u, 0) == -1);
        assert(dm2_v1_mode7_class1_creature_admission(
            0x30u, &creature, 7u, 0u, 0) == 0);
        assert(dm2_v1_mode7_class1_creature_admission(
            0x30u, &creature, 6u, 1u, 0) == 0);
        assert(dm2_v1_mode7_class1_creature_admission(
            0x30u, &creature, 7u, 1u, 0) == 1);
        assert(dm2_v1_mode7_class1_creature_admission(
            0x30u, &creature, 7u, 1u, 1) == 0);
        creature.prefix_db3_only = 0u;
        assert(dm2_v1_mode8_class1_creature_admission(
            0x30u, &creature, 0x36e7u, 0) == -1);
        assert(!dm2_v1_record_pool_first_creature_receipt(
            &pools, (int16_t)0xffff, &creature));
        {
            static const int cells[2][3] = {{6, 4, 0x1059},
                                             {6, 2, 0x1058}};
            unsigned cell;
            for (cell = 0u; cell < 2u; ++cell) {
                assert(dm2_v1_dungeon_get_tile_raw(
                    &dungeon, 3, cells[cell][0], cells[cell][1]) == 0x30);
                assert(dm2_v1_dungeon_get_first_thing(
                    &dungeon, 3, cells[cell][0], cells[cell][1]) ==
                    cells[cell][2]);
                assert(dm2_v1_record_pool_first_creature_receipt(
                    &pools, (int16_t)cells[cell][2], &creature));
                assert(creature.valid && creature.prefix_db3_only &&
                       creature.scanned_records == 1u &&
                       creature.creature_link == (int16_t)cells[cell][2]);
                assert(dm2_v1_mode8_class1_creature_admission(
                    0x30u, &creature, 0x36e7u, 0) == 1);
            }
        }
    }
    assert(dm2_v1_dungeon_get_tile_raw(&dungeon, 3, 12, 7) == 0x20);
    assert(dm2_v1_dungeon_get_first_thing(&dungeon, 3, 12, 7) == -1);
    assert(dm2_v1_mode7_go_there_tile_admission(0x20u, -1) == -1);
    assert(dm2_v1_mode7_go_there_class1_no_record_admission(
        0x20u, -1, 0) == 1);
    for (int y = 8; y <= 9; ++y) {
        int first = dm2_v1_dungeon_get_first_thing(&dungeon, 3, 13, y);
        int16_t link = first == -1 ? (int16_t)0xfffe : (int16_t)first;
        unsigned length = 0u;
        assert(dm2_v1_dungeon_get_tile_raw(&dungeon, 3, 13, y) == 0x30);
        if (y == 8) assert(first == 0x0da2);
        assert(dm2_v1_mode7_go_there_tile_admission(0x30u, first) == -1);
        while (link != (int16_t)0xfffe) {
            int16_t next;
            assert(link != (int16_t)0xffff && ++length <= 256u);
            assert((((uint16_t)link >> 10) & 0x0fu) != 4u);
            assert(dm2_v1_record_pool_next_link(&pools, link, &next));
            link = next;
        }
        assert(dm2_v1_mode7_go_there_class1_raw30_admission(
            0x30u, 1, 0) == 1);
    }
    {
        int first = dm2_v1_dungeon_get_first_thing(&dungeon, 3, 14, 8);
        int16_t link = (int16_t)first;
        unsigned length = 0u;
        assert(dm2_v1_dungeon_get_tile_raw(&dungeon, 3, 14, 8) == 0x10);
        assert(first == 0x0855);
        assert(dm2_v1_mode7_go_there_tile_admission(0x10u, first) == -1);
        while (link != (int16_t)0xfffe) {
            int16_t next;
            assert(link != (int16_t)0xffff && ++length <= 256u);
            assert((((uint16_t)link >> 10) & 0x0fu) != 4u);
            assert(dm2_v1_record_pool_next_link(&pools, link, &next));
            link = next;
        }
        assert(dm2_v1_mode7_go_there_class0_record_admission(
            0x10u, first, 1, 0) == 1);
    }
    {
        static const int coordinates[3][2] = {{12, 9}, {12, 8}, {14, 10}};
        static const int expected_links[3] = {0x4945, 0x4946, 0xcc4b};
        unsigned cell;
        for (cell = 0u; cell < 3u; ++cell) {
            int first = dm2_v1_dungeon_get_first_thing(&dungeon, 3,
                coordinates[cell][0], coordinates[cell][1]);
            int16_t link = (int16_t)first;
            unsigned length = 0u;
            assert(dm2_v1_dungeon_get_tile_raw(&dungeon, 3,
                coordinates[cell][0], coordinates[cell][1]) == 0x10);
            assert(first == expected_links[cell]);
            while (link != (int16_t)0xfffe) {
                int16_t next;
                assert(link != (int16_t)0xffff && ++length <= 256u);
                assert((((uint16_t)link >> 10) & 0x0fu) != 4u);
                assert(dm2_v1_record_pool_next_link(&pools, link, &next));
                link = next;
            }
            assert(dm2_v1_mode7_go_there_class0_record_admission(
                0x10u, first, 1, 0) == 1);
        }
    }
    memset(&cache, 0, sizeof(cache));
    assert(dm2_v1_mode7_tile_cache_start(
        &cache, 3, 2, 8, read_mode7_dungeon_tile, &dungeon));
    assert(cache.tile == 0x00u &&
           !dm2_v1_mode7_tile_cache_action23_gate(&cache));
    memset(&node, 0, sizeof(node));
    node.cached_tile = cache.tile;
    node.source_flags = 3u;
    assert(dm2_v1_mode7_on_node(&node, &accumulated, &darkness) == 0);
    assert(dm2_v1_dungeon_get_tile_raw(&dungeon, 38, 6, 5) == 0xb0);
    {
        DM2_V1_SkprojectD283Receipt d283;
        memset(&d283, 0, sizeof(d283));
        assert(dm2_v1_skproject_d283_dungeon(
            &dungeon, &pools, 3, 13, 11, &d283) == 0x0443);
        assert(d283.valid && d283.found &&
               d283.record_word2 == 0x60c6u &&
               ((d283.record_word2 >> 14) & 3u) == 1u);
        assert(dm2_v1_mode7_go_there_class5_b8_admission(
            0xb8u, d283.record_word2) == 0);
        assert(dm2_v1_mode7_go_there_class5_b8_admission(
            0xb8u, 0u) == -1);
    }
    {
        DM2_V1_SkprojectTeleporterDetail detail;
        DM2_V1_SkprojectGetTeleporterDetailReceipt receipt;
        memset(&detail, 0, sizeof(detail));
        memset(&receipt, 0, sizeof(receipt));
        assert(dm2_v1_skproject_get_teleporter_detail_dungeon(
            &dungeon, &pools, 3, 13, 10, &detail, &receipt));
        assert(receipt.valid && detail.b_04 == 38u);
        assert(dm2_v1_mode7_go_there_class5_b0_admission(0xb0u, 1) == 0);
        assert(dm2_v1_mode7_go_there_class5_b0_admission(0xb0u, 0) == -1);
    }
    assert(dm2_v1_mode7_go_there_tile_admission(0xb0u,
        dm2_v1_dungeon_get_first_thing(&dungeon, 38, 6, 5)) == -1);
    {
        DM2_V1_SkprojectTeleporterDetail detail;
        DM2_V1_SkprojectGetTeleporterDetailReceipt receipt;
        int found;
        memset(&detail, 0, sizeof(detail));
        memset(&receipt, 0, sizeof(receipt));
        found = dm2_v1_skproject_get_teleporter_detail_dungeon(
            &dungeon, &pools, 3, 7, 6, &detail, &receipt);
        assert(dm2_v1_dungeon_get_tile_raw(&dungeon, 3, 7, 6) == 0xb4);
        assert(dm2_v1_dungeon_get_first_thing(&dungeon, 3, 7, 6) == 0x04ab);
        assert(!found && receipt.blocked_missing_origin && !receipt.valid);
    }
    assert(dm2_v1_dungeon_c_light_class5_sensor_creature_receipt(
        &dungeon, &graphics, 3, 13, 10, &room));
    {
        DM2_V1_CLightStoneRoomReceipt pooled;
        uint8_t *record = dm2_v1_record_pool_address_mut(
            &pools, (int16_t)room.first_record_link);
        uint8_t saved[2];
        assert(record);
        assert(dm2_v1_c_light_class5_pool_receipt(
            &dungeon, &pools, &graphics, 3, 13, 10,
            room.raw_tile, room.first_record_link, &pooled));
        assert(memcmp(&room, &pooled, sizeof(room)) == 0);
        memcpy(saved, record, sizeof(saved));
        record[0] = record[1] = 0xffu;
        assert(!dm2_v1_c_light_class5_pool_receipt(
            &dungeon, &pools, &graphics, 3, 13, 10,
            room.raw_tile, room.first_record_link, &pooled));
        memcpy(record, saved, sizeof(saved));
    }
    assert(dm2_v1_dungeon_c_light_class1_floor_actuator_receipt(
        &dungeon, &graphics, 3, 13, 9, &class1_room));
    assert(class1_room.raw_tile == 0x30u &&
           class1_room.first_record_link == 0x0e53u &&
           class1_room.ceiling_ornament_word == 35u);
    {
        DM2_V1_CLightStoneRoomReceipt pooled;
        uint8_t *record = dm2_v1_record_pool_address_mut(&pools, 0x0e53);
        uint8_t saved[2];
        assert(record);
        assert(dm2_v1_c_light_class1_flags3_pool_receipt(
            &dungeon, &pools, &graphics, 3, 13, 9, 0x30, 0x0e53, 0u, &pooled));
        assert(memcmp(&class1_room, &pooled, sizeof(pooled)) == 0);
        memcpy(saved, record, sizeof(saved));
        record[0] = record[1] = 0xffu;
        assert(!dm2_v1_c_light_class1_flags3_pool_receipt(
            &dungeon, &pools, &graphics, 3, 13, 9, 0x30, 0x0e53, 0u, &pooled));
        memcpy(record, saved, sizeof(saved));
    }
    {
        unsigned matched = 0u;
        for (int map = 0; map < dungeon.level_count; ++map)
        for (int x = 0; x < dungeon.level_widths[map]; ++x)
        for (int y = 0; y < dungeon.level_heights[map]; ++y) {
            DM2_V1_CLightStoneRoomReceipt mounted, pooled;
            int raw = dm2_v1_dungeon_get_tile_raw(&dungeon, map, x, y);
            int first = dm2_v1_dungeon_get_first_thing(&dungeon, map, x, y);
            if (raw != 0x30 || first < 0 || ((first >> 10) & 15) != 2 ||
                !dm2_v1_dungeon_c_light_class1_text_decoration_receipt(
                    &dungeon, &graphics, map, x, y, 0u, &mounted)) continue;
            assert(dm2_v1_c_light_class1_flags3_pool_receipt(
                &dungeon, &pools, &graphics, map, x, y, raw, first, 0u, &pooled));
            assert(memcmp(&mounted, &pooled, sizeof(pooled)) == 0);
            ++matched;
        }
        assert(matched > 0u);
    }
    {
        DM2_V1_CLightStoneRoomReceipt pooled;
        uint8_t *record = dm2_v1_record_pool_address_mut(&pools, 0x0e53);
        uint8_t saved[2];
        assert(record);
        assert(dm2_v1_c_light_class1_flags4_pool_receipt(
            &pools, 3, 13, 9, 0x30, 0x0e53, &pooled));
        {
            DM2_V1_CLightStoneRoomReceipt mounted;
            assert(dm2_v1_dungeon_c_light_class1_flags4_receipt(
                &dungeon, 3, 13, 9, &mounted));
            assert(memcmp(&mounted, &pooled, sizeof(pooled)) == 0);
        }
        memcpy(saved, record, sizeof(saved));
        record[0] = record[1] = 0xffu;
        assert(!dm2_v1_c_light_class1_flags4_pool_receipt(
            &pools, 3, 13, 9, 0x30, 0x0e53, &pooled));
        memcpy(record, saved, sizeof(saved));
    }
    assert(dm2_v1_dungeon_c_light_class1_floor_actuator_receipt(
        &dungeon, &graphics, 3, 13, 7, &class1_room));
    assert(class1_room.first_record_link == 0x0e57u &&
           class1_room.ceiling_ornament_word == 35u);
    assert(dm2_v1_dungeon_c_light_flags4_record_floor_receipt(
        &dungeon, &graphics, 3, 15, 8, 0u, &floor));
    assert(floor.first_record_link == 0x0c5fu &&
           floor.floor_ornament_word == 35u &&
           floor.floor_light_word == 0u);
    {
        DM2_V1_CLightFlags4FloorReceipt pooled;
        uint8_t *record = dm2_v1_record_pool_address_mut(&pools, 0x0c5f);
        unsigned high = pools.source_words_big_endian ? 4u : 5u;
        uint8_t saved, link_bytes[2];
        assert(record && pools.pools[3].record_size >= 6);
        assert(dm2_v1_c_light_flags4_pool_floor_receipt(
            &dungeon, &pools, &graphics, 3, 15, 8, floor.raw_tile,
            floor.first_record_link, 0u, &pooled));
        assert(memcmp(&floor, &pooled, sizeof(floor)) == 0);
        saved = record[high];
        memcpy(link_bytes, record, sizeof(link_bytes));
        record[0] = pools.source_words_big_endian ? 0xffu : 0xfeu;
        record[1] = pools.source_words_big_endian ? 0xfeu : 0xffu;
        record[high] &= 0x0fu;
        assert(dm2_v1_c_light_flags4_pool_floor_receipt(
            &dungeon, &pools, &graphics, 3, 15, 8, floor.raw_tile,
            floor.first_record_link, 0u, &pooled));
        assert((pooled.floor_ornament_word & 0xffu) == 0xffu);
        record[high] = saved;
        memcpy(record, link_bytes, sizeof(link_bytes));
    }
    {
        DM2_V1_CLightStoneRoomReceipt summary;
        static const int cells[2][3] = {{15, 10, 0x0c34},
                                         {14, 7, 0x0939}};
        unsigned cell;
        for (cell = 0u; cell < 2u; ++cell) {
            assert(dm2_v1_dungeon_c_light_class1_flags4_receipt(
                &dungeon, 3, cells[cell][0], cells[cell][1], &summary));
            assert(summary.source_tile_type == 1u &&
                   summary.raw_tile == 0x30u &&
                   summary.first_record_link == (uint16_t)cells[cell][2]);
            node.cached_tile = 0x30u;
            node.source_flags = 4u;
            node.effective_flags = 2u;
            node.stone_room = &summary;
            assert(dm2_v1_mode7_on_node(&node, &accumulated, &darkness) == 1);
            assert(accumulated == 0 && darkness == 0);
        }
        node.stone_room = NULL;
        node.effective_flags = 0u;
        node.source_flags = 3u;
    }
    {
        int16_t link = 0x0e57;
        unsigned length = 0u;
        while (link != (int16_t)0xfffe) {
            int16_t next;
            assert(++length <= 256u);
            assert((((uint16_t)link >> 10) & 0x0fu) != 4u);
            assert(dm2_v1_record_pool_next_link(&pools, link, &next));
            link = next;
        }
        assert(dm2_v1_mode7_go_there_class1_raw30_admission(
            0x30u, 1, 0) == 1);
    }
    memset(&class1_prepass, 0, sizeof(class1_prepass));
    class1_prepass.valid = 1u;
    class1_prepass.ceiling_gdat_known = 1u;
    node.cached_tile = 0x30u;
    node.source_flags = 3u;
    node.stone_room = &class1_room;
    node.source_tile_type = class1_room.source_tile_type;
    node.prepass = &class1_prepass;
    assert(dm2_v1_mode7_on_node(&node, &accumulated, &darkness) == 1);
    assert(accumulated == 0 && darkness == 0);
    node.source_flags = 4u;
    node.effective_flags = 2u;
    node.prepass = NULL;
    assert(dm2_v1_mode7_on_node(&node, &accumulated, &darkness) == 1);
    assert(accumulated == 0 && darkness == 0);
    node.effective_flags = 0u;
    node.source_flags = 3u;
    node.stone_room = NULL;
    assert(dm2_v1_dungeon_c_light_class1_floor_actuator_receipt(
        &dungeon, &graphics, 3, 13, 8, &class1_room));
    assert(class1_room.raw_tile == 0x30u &&
           class1_room.first_record_link == 0x0da2u &&
           class1_room.ceiling_ornament_word == 35u);
    node.cached_tile = 0x30u;
    node.source_flags = 4u;
    node.effective_flags = 2u;
    node.stone_room = &class1_room;
    assert(dm2_v1_mode7_on_node(&node, &accumulated, &darkness) == 1);
    assert(accumulated == 0 && darkness == 0);
    node.stone_room = NULL;
    node.effective_flags = 0u;
    node.source_flags = 3u;
    node.source_tile_type = room.source_tile_type;
    assert(room.raw_tile == 0xb0u && room.source_tile_type == 1u &&
           room.first_record_link == 0x0441u &&
           room.ceiling_ornament_word == 0x00ffu);
    {
        uint16_t f8 = 0xffffu;
        assert(!dm2_v1_query_gdat_entry_data_index(
            &graphics, 15, 70, 11, 0xf8, &f8));
        assert(f8 == 0u);
    }
    assert(!dm2_v1_dungeon_c_light_class5_sensor_creature_receipt(
        &dungeon, &graphics, 38, 6, 5, &room));
    assert(dm2_v1_mode7_tile_cache_node(
        &cache, 0x02u, 38, 6, 5, read_mode7_dungeon_tile, &dungeon));
    assert(cache.tile == 0x00u &&
           !dm2_v1_mode7_tile_cache_action23_gate(&cache));
    assert(dm2_v1_mode7_tile_cache_node(
        &cache, 0x0au, 38, 6, 5, read_mode7_dungeon_tile, &dungeon));
    assert(cache.tile == 0xb0u &&
           dm2_v1_mode7_tile_cache_action23_gate(&cache));
    node.cached_tile = cache.tile;
    assert(dm2_v1_mode7_on_node(&node, &accumulated, &darkness) == -1);
    node.source_flags = 4u;
    node.effective_flags = 2u;
    assert(dm2_v1_mode7_on_node(&node, &accumulated, &darkness) == -1);
    assert(dm2_v1_dungeon_c_light_stone_room_receipt(
        &dungeon, &graphics, 38, 6, 5, 0u, &room));
    assert(room.raw_tile == 0xb0u &&
           ((room.first_record_link >> 10) & 0x0fu) == 1u);
    assert(dm2_v1_mode7_flags4_class5_terms(
        &room, &tile_light, &room_darkness, &weather_light));
    assert(tile_light == 0 && room_darkness == 0 && weather_light == 0);
    node.stone_room = &room;
    assert(dm2_v1_mode7_on_node(&node, &accumulated, &darkness) == 1);
    assert(accumulated == 0 && darkness == 0);
    assert(dm2_v1_mode7_tile_cache_start(
        &cache, 38, 6, 6, read_mode7_dungeon_tile, &dungeon));
    assert(cache.tile == 0x40u &&
           !dm2_v1_mode7_tile_cache_action23_gate(&cache));
    assert(dm2_v1_dungeon_c_light_stone_room_receipt(
        &dungeon, &graphics, 38, 6, 6, 0u, &room));
    assert(room.raw_tile == 0x40u && room.source_tile_type == 1u &&
           room.ceiling_ornament_word == 0x0a28u);
    assert(dm2_v1_mode7_flags4_class2_terms(
        &room, &tile_light, &room_darkness, &weather_light));
    assert(tile_light == 0 && room_darkness == 0 && weather_light == 0);
    node.cached_tile = 0xb0u;
    node.effective_flags = 2u;
    node.source_flags = 4u;
    node.distance = 1u;
    node.stone_room = &room;
    assert(dm2_v1_mode7_on_node(&node, &accumulated, &darkness) == 1);
    assert(accumulated == 0 && darkness == 0);
    assert(dm2_v1_dungeon_c_light_stone_room_receipt(
        &dungeon, &graphics, 38, 5, 6, 0u, &room));
    assert(room.raw_tile == 0x48u && room.source_tile_type == 2u);
    {
        DM2_V1_CLightStoneRoomReceipt pooled;
        unsigned matched = 0u, mutated = 0u;
        for (int map = 0; map < dungeon.level_count; ++map)
        for (int x = 0; x < dungeon.level_widths[map]; ++x)
        for (int y = 0; y < dungeon.level_heights[map]; ++y) {
            DM2_V1_CLightStoneRoomReceipt mounted;
            int raw = dm2_v1_dungeon_get_tile_raw(&dungeon, map, x, y);
            int first = dm2_v1_dungeon_get_first_thing(&dungeon, map, x, y);
            if ((raw >> 5) != 2 || !(raw & 8) || first < 0 ||
                !dm2_v1_dungeon_c_light_stone_room_receipt_for_direction(
                    &dungeon, &graphics, map, x, y, 0u, 0, &mounted)) continue;
            assert(dm2_v1_c_light_stone_room_pool_receipt(
                &dungeon, &pools, &graphics, map, x, y, raw, first, 0u, 0, &pooled));
            assert(memcmp(&mounted, &pooled, sizeof(pooled)) == 0);
            if (!mutated && ((first >> 10) & 0x0f) <= 3) {
                uint8_t *record = dm2_v1_record_pool_address_mut(&pools, (int16_t)first);
                uint8_t saved[2];
                assert(record);
                memcpy(saved, record, sizeof(saved));
                record[pools.source_words_big_endian ? 0 : 1] = (uint8_t)(first >> 8);
                record[pools.source_words_big_endian ? 1 : 0] = (uint8_t)first;
                assert(!dm2_v1_c_light_stone_room_pool_receipt(
                    &dungeon, &pools, &graphics, map, x, y, raw, first, 0u, 0, &pooled));
                memcpy(record, saved, sizeof(saved));
                mutated = 1u;
            }
            ++matched;
        }
        assert(matched > 0u && mutated);
    }
    assert(dm2_v1_mode7_flags4_class2_terms(
        &room, &tile_light, &room_darkness, &weather_light));
    assert(tile_light == 0 && room_darkness == 0 && weather_light == 0);
    assert(dm2_v1_dungeon_c_light_flags4_record_floor_receipt(
        &dungeon, &graphics, 3, 12, 0, 0u, &floor));
    assert(floor.floor_ornament_word == 0x0a56u &&
           floor.floor_light_word == 0u);
    assert(dm2_v1_mode7_flags4_floor_terms(
        &floor, 0u, 0u, &tile_light, &weather_light));
    assert(tile_light == 0 && weather_light == 0);
    assert(dm2_v1_dungeon_get_tile_raw(&dungeon, 3, 7, 5) == 0x10);
    assert(dm2_v1_mode7_go_there_tile_admission(0x10u,
        dm2_v1_dungeon_get_first_thing(&dungeon, 3, 7, 5)) == -1);
    assert(dm2_v1_mode7_tile_cache_start(
        &cache, 3, 7, 5, read_mode7_dungeon_tile, &dungeon));
    node.cached_tile = cache.tile;
    node.stone_room = NULL;
    node.floor = &floor;
    node.distance = 3u;
    assert(dm2_v1_mode7_on_node(&node, &accumulated, &darkness) == 1);
    assert(accumulated == 0 && darkness == 0);
    assert(dm2_v1_mode7_light_accumulate_tile(
        0u, tile_light, 0, weather_light, &accumulated, &darkness));
    assert(accumulated == 0 && darkness == 0);
    for (int map = 3; map <= 38; map += 35) {
        int found = 0;
        for (int x = 0; x < dungeon.level_widths[map] && !found; ++x) {
            for (int y = 0; y < dungeon.level_heights[map]; ++y) {
                int raw = dm2_v1_dungeon_get_tile_raw(&dungeon, map, x, y);
                if (raw < 0 || ((unsigned)raw >> 5) != 0u ||
                    dm2_v1_dungeon_get_first_thing(&dungeon, map, x, y) != -1)
                    continue;
                assert(dm2_v1_dungeon_c_light_flags4_no_record_floor_receipt(
                    &dungeon, map, x, y, &floor));
                {
                    DM2_V1_CLightFlags4FloorReceipt direct;
                    assert(dm2_v1_c_light_flags4_no_record_floor_receipt(
                        map, x, y, raw, -1, &direct));
                    assert(memcmp(&floor, &direct, sizeof(floor)) == 0);
                    assert(!dm2_v1_c_light_flags4_no_record_floor_receipt(
                        map, x, y, 0x20, -1, &direct));
                    assert(!dm2_v1_c_light_flags4_no_record_floor_receipt(
                        map, x, y, raw, 1, &direct));
                }
                assert(dm2_v1_mode7_go_there_tile_admission(
                    (uint8_t)raw, -1) == -1);
                assert(dm2_v1_mode7_go_there_empty_class0_admission(
                    (uint8_t)raw, -1, 0) == 1);
                assert(dm2_v1_mode7_flags4_floor_terms(
                    &floor, 5u, 5u, &tile_light, &weather_light));
                assert(tile_light == 0 && weather_light == 0);
                found = 1;
                break;
            }
        }
        assert(found);
    }
    {
        unsigned seen_class6 = 0u;
        unsigned seen_class6_bit4 = 0u;
        for (int map = 0; map < dungeon.level_count; ++map) {
            for (int x = 0; x < dungeon.level_widths[map]; ++x) {
                for (int y = 0; y < dungeon.level_heights[map]; ++y) {
                    int raw = dm2_v1_dungeon_get_tile_raw(&dungeon, map, x, y);
                    if (raw < 0 || ((unsigned)raw >> 5) != 6u) continue;
                    ++seen_class6;
                    if ((raw & 0x04) != 0) {
                        ++seen_class6_bit4;
                        assert(dm2_v1_mode7_go_there_tile_admission(
                            (uint8_t)raw, -1) == -1);
                    } else {
                        assert(dm2_v1_mode7_go_there_tile_admission(
                            (uint8_t)raw, -1) == 0);
                    }
                }
            }
        }
        assert(seen_class6 != 0u && seen_class6_bit4 != 0u);
    }
    dm2_v1_record_pool_set_free(&pools);
    dm2_v1_asset_loader_free(&graphics);
    dm2_v1_dungeon_free(&dungeon);
    free(graphics_bytes);
    free(dungeon_bytes);
    printf("  PASS: FM Towns maps 3/38 flags-4 source terms\n");
}

static void test_mode7_flags4_source_branches(void)
{
    DM2_V1_CLightFlags4FloorReceipt floor;
    DM2_V1_CLightStoneRoomReceipt room;
    DM2_V1_Mode7Action23Node node;
    int16_t tile = -1, weather = -1;
    int16_t darkness = -1;
    memset(&floor, 0, sizeof(floor));
    floor.valid = 1;
    floor.source_flags = 4u;
    floor.floor_ornament_word = 0x0a56u;
    floor.floor_light_word = 100u;
    assert(dm2_v1_mode7_flags4_floor_terms(&floor, 0u, 0u,
                                           &tile, &weather));
    assert(tile == 100 && weather == 0);
    floor.floor_light_word = 0x8064u;
    floor.floor_ornament_word = 0x0056u;
    assert(dm2_v1_mode7_flags4_floor_terms(&floor, 0u, 0u,
                                           &tile, &weather));
    assert(tile == 0 && weather == 0);
    floor.floor_ornament_word = 0x0a56u;
    assert(dm2_v1_mode7_flags4_floor_terms(&floor, 0u, 0u,
                                           &tile, &weather));
    assert(tile == 100 && weather == 0);
    floor.weather_light_word = 1u;
    assert(dm2_v1_mode7_flags4_floor_terms(&floor, 1u, 1u,
                                           &tile, &weather));
    assert(tile == 0 && weather == 50);
    assert(dm2_v1_mode7_flags4_floor_terms(&floor, 5u, 5u,
                                           &tile, &weather));
    assert(tile == 0 && weather == 0);
    floor.floor_ornament_word = 0x00ffu;
    assert(dm2_v1_mode7_flags4_floor_terms(&floor, 0u, 0u,
                                           &tile, &weather));
    assert(tile == 0 && weather == 0);
    floor.source_flags = 1u;
    assert(!dm2_v1_mode7_flags4_floor_terms(&floor, 0u, 0u,
                                            &tile, &weather));
    memset(&room, 0, sizeof(room));
    room.valid = 1;
    room.raw_tile = 0x40u;
    room.source_tile_type = 1u;
    room.first_record_link = DM2_THING_NULL_MARKER;
    assert(dm2_v1_mode7_flags4_class2_terms(
        &room, &tile, &darkness, &weather));
    assert(tile == 0 && darkness == 0 && weather == 0);
    room.first_record_link = 0u;
    assert(!dm2_v1_mode7_flags4_class2_terms(
        &room, &tile, &darkness, &weather));

    /* sklight.cpp:455-481 clears only vw_24 beyond distance eight. The
     * ordinary floor-light term remains in RG6 and uses table1d673d[5]. */
    memset(&node, 0, sizeof(node));
    floor.valid = 1;
    floor.source_flags = 4u;
    floor.raw_tile = 0x10u;
    floor.first_record_link = DM2_THING_NULL_MARKER;
    floor.floor_ornament_word = 0x0a56u;
    floor.floor_light_word = 100u;
    floor.weather_light_word = 0u;
    node.cached_tile = 0x10u;
    node.effective_flags = 2u;
    node.source_flags = 4u;
    node.distance = 9u;
    node.floor = &floor;
    {
        int16_t ambient = 0;
        int16_t ambient_darkness = 0;
        assert(dm2_v1_mode7_on_node(&node, &ambient,
                                    &ambient_darkness) == 1);
        assert(ambient == 10 && ambient_darkness == 0);
    }
    /* A weather-scaled floor term is vw_24, so this one does vanish past 8. */
    floor.weather_light_word = 1u;
    node.weather_index = 0u;
    node.weather_delta = 0u;
    {
        int16_t ambient = 0;
        int16_t ambient_darkness = 0;
        assert(dm2_v1_mode7_on_node(&node, &ambient,
                                    &ambient_darkness) == 1);
        assert(ambient == 0 && ambient_darkness == 0);
    }
}

static void test_mode7_flags3_prepass_evidence(void)
{
    DM2_V1_CLightStoneRoomReceipt room;
    DM2_V1_Mode7Flags3Evidence evidence;
    DM2_V1_Mode7Action23Node node;
    int16_t ambient = 0, darkness = 0, term = 0;
    assert(dm2_v1_mode7_record_darkness_term(14u, 0xff80u, 100u,
                                             &term) && term == 5);
    assert(dm2_v1_mode7_record_darkness_term(14u, 0u, 100u,
                                             &term) && term == 0);
    assert(dm2_v1_mode7_record_darkness_term(15u, 0x6402u, 0u,
                                             &term) && term == 50);
    assert(dm2_v1_mode7_record_darkness_term(15u, 0x6430u, 0u,
                                             &term) && term == 50);
    assert(dm2_v1_mode7_record_darkness_term(15u, 0x6400u, 0u,
                                             &term) && term == 50);
    assert(dm2_v1_mode7_record_darkness_term(15u, 0x6403u, 0u,
                                             &term) && term == 0);
    assert(!dm2_v1_mode7_record_darkness_term(4u, 0u, 0u, &term));
    memset(&room, 0, sizeof(room));
    memset(&evidence, 0, sizeof(evidence));
    memset(&node, 0, sizeof(node));
    room.valid = 1;
    room.raw_tile = 0x40u;
    room.source_tile_type = 1u;
    room.first_record_link = DM2_THING_NULL_MARKER;
    room.ceiling_ornament_word = 0x0a28u;
    node.cached_tile = 0x10u;
    node.source_flags = 3u;
    node.source_tile_type = 1u;
    node.distance = 1u;
    node.stone_room = &room;
    node.prepass = &evidence;
    assert(dm2_v1_mode7_on_node(&node, &ambient, &darkness) == -1);
    assert(ambient == 0 && darkness == 0);
    node.source_tile_type = 0u;
    node.stone_room = NULL;
    node.prepass = NULL;
    ambient = 7;
    darkness = 9;
    assert(dm2_v1_mode7_on_node(&node, &ambient, &darkness) == 1);
    assert(ambient == 7 && darkness == 9);
    node.source_tile_type = 1u;
    node.stone_room = &room;
    node.prepass = &evidence;
    ambient = 0;
    darkness = 0;
    evidence.valid = 1u;
    room.raw_tile = 0x60u;
    room.source_tile_type = 0x13u;
    room.first_record_link = DM2_THING_END_MARKER;
    evidence.record_chain_known = 1u;
    evidence.record_chain_known_no_darkness = 1u;
    evidence.creature_query_known = 1u;
    evidence.creature_present = 0u;
    evidence.ceiling_gdat_known = 1u;
    node.source_tile_type = 0x13u;
    ambient = 11;
    darkness = 17;
    /* c_light.cpp:310-435: accepted empty class-3 summaries have no
     * ground-record or creature term under the flags-3 prepass. */
    assert(dm2_v1_mode7_on_node(&node, &ambient, &darkness) == 1);
    assert(ambient == 11 && darkness == 17);
    evidence.record_darkness = 50;
    ambient = 0;
    darkness = 0;
    assert(dm2_v1_mode7_on_node(&node, &ambient, &darkness) == 1);
    assert(ambient == 0 && darkness == 40);
    evidence.record_darkness = 0;
    evidence.record_chain_known = 0u;
    assert(dm2_v1_mode7_on_node(&node, &ambient, &darkness) == -1);
    evidence.record_chain_known = 1u;
    evidence.creature_present = 1u;
    evidence.creature_f8_word = 80u;
    ambient = 0;
    darkness = 0;
    assert(dm2_v1_mode7_on_node(&node, &ambient, &darkness) == 1);
    assert(ambient == 70 && darkness == 0);
    evidence.creature_present = 0u;
    evidence.creature_f8_word = 0u;
    room.raw_tile = 0x40u;
    room.source_tile_type = 1u;
    room.first_record_link = DM2_THING_NULL_MARKER;
    node.source_tile_type = 1u;
    ambient = 0;
    darkness = 0;
    evidence.teleporter_detail_known = 1u;
    evidence.creature_query_known = 1u;
    evidence.ceiling_gdat_known = 1u;
    evidence.ceiling_gdat_light_word = 100u;
    /* sklight.cpp flags 3 also admits a summarized class-2 no-record tile. */
    assert(dm2_v1_mode7_on_node(&node, &ambient, &darkness) == 1);
    assert(ambient == 94 && darkness == 0);
    /* c_gui_vp.cpp:2644-2654 leaves a class-2 bit-08 DB4+ root at the
     * summary boundary; c_light.cpp then consumes its F8 and DBE/DBF tail. */
    room.raw_tile = 0x48u;
    room.source_tile_type = 2u;
    room.first_record_link = (uint16_t)((4u << 10) | 1u);
    room.ceiling_ornament_word = 0x00ffu;
    evidence.record_chain_known = 1u;
    evidence.record_darkness = 50;
    evidence.creature_present = 1u;
    evidence.creature_f8_word = 80u;
    node.source_tile_type = 2u;
    ambient = 0;
    darkness = 0;
    assert(dm2_v1_mode7_on_node(&node, &ambient, &darkness) == 1);
    assert(ambient == 70 && darkness == 40);
    node.source_flags = 4u;
    node.effective_flags = 2u;
    node.prepass = NULL;
    ambient = 17;
    darkness = 23;
    assert(dm2_v1_mode7_on_node(&node, &ambient, &darkness) == 1);
    assert(ambient == 17 && darkness == 23);
    node.source_flags = 3u;
    node.effective_flags = 0u;
    node.prepass = &evidence;
    /* DB0-DB3 prefixes need their source ornament-selection summary first. */
    room.first_record_link = (uint16_t)((2u << 10) | 1u);
    evidence.creature_present = 0u;
    evidence.creature_f8_word = 0u;
    ambient = 7;
    darkness = 9;
    assert(dm2_v1_mode7_on_node(&node, &ambient, &darkness) == -1);
    assert(ambient == 7 && darkness == 9);
    room.raw_tile = 0x40u;
    room.source_tile_type = 1u;
    room.first_record_link = DM2_THING_NULL_MARKER;
    node.source_tile_type = 1u;
    evidence.record_darkness = 0;
    ambient = 0;
    darkness = 0;
    room.raw_tile = 0x30u;
    room.first_record_link = DM2_THING_NULL_MARKER;
    room.ceiling_ornament_word = 0x0028u;
    evidence.record_chain_known = 1u;
    evidence.ceiling_weather_gdat_known = 1u;
    evidence.ceiling_weather_gdat_word = 0u;
    assert(dm2_v1_mode7_on_node(&node, &ambient, &darkness) == 1);
    assert(ambient == 94 && darkness == 0); /* 100 - table1d672b[1] (6). */
    evidence.ceiling_weather_gdat_word = 1u;
    node.weather_index = 1u;
    node.weather_delta = 1u;
    ambient = 0;
    assert(dm2_v1_mode7_on_node(&node, &ambient, &darkness) == 1);
    assert(ambient == 44 && darkness == 0); /* class-1 GDAT 99 weather term */
    evidence.ceiling_weather_gdat_word = 0u;
    evidence.ceiling_gdat_light_word = 0x8064u;
    ambient = 0;
    assert(dm2_v1_mode7_on_node(&node, &ambient, &darkness) == 1);
    assert(ambient == 0 && darkness == 0); /* F8 high-bit source gate */
    evidence.ceiling_gdat_light_word = 100u;
    node.weather_index = 0u;
    node.weather_delta = 0u;
    ambient = 0;
    evidence.ceiling_gdat_light_word = 0u;
    assert(dm2_v1_mode7_on_node(&node, &ambient, &darkness) == 1);
    assert(ambient == 0 && darkness == 0); /* source exits on zero ceiling F8 */
    evidence.ceiling_gdat_light_word = 100u;
    room.raw_tile = 0x40u;
    assert(dm2_v1_mode7_on_node(&node, &ambient, &darkness) == 1);
    assert(ambient == 94 && darkness == 0); /* 100 - ceiling falloff 6. */
    evidence.teleporter_present = 1u;
    node.weather_index = 1u;
    node.weather_delta = 1u;
    assert(dm2_v1_mode7_on_node(&node, &ambient, &darkness) == 1);
    assert(ambient == 138 && darkness == 0); /* prior 94 + (50 - 6). */
    evidence.creature_present = 1u;
    evidence.creature_f8_word = 0x8014u;
    assert(dm2_v1_mode7_on_node(&node, &ambient, &darkness) == 1);
    assert(ambient == 192 && darkness == 0); /* 20-10 + 50-6, separate falloffs. */
    evidence.creature_query_known = 0u;
    assert(dm2_v1_mode7_on_node(&node, &ambient, &darkness) == -1);
    assert(ambient == 192 && darkness == 0);
    room.raw_tile = 0xb0u;
    room.first_record_link = 0x0441u;
    room.ceiling_ornament_word = 0x00ffu;
    evidence.creature_query_known = 1u;
    evidence.creature_present = 0u;
    evidence.teleporter_present = 0u;
    evidence.record_chain_known = 0u;
    evidence.record_chain_known_no_darkness = 0u;
    assert(dm2_v1_mode7_on_node(&node, &ambient, &darkness) == -1);
    evidence.record_chain_known_no_darkness = 1u;
    assert(dm2_v1_mode7_on_node(&node, &ambient, &darkness) == 1);
    assert(ambient == 192 && darkness == 0);
    evidence.record_chain_known_no_darkness = 0u;
    evidence.record_chain_known = 1u;
    evidence.record_darkness = 100;
    node.distance = 1u;
    assert(dm2_v1_mode7_on_node(&node, &ambient, &darkness) == 1);
    assert(ambient == 192 && darkness == 90); /* c_light.cpp:470-481, loss 10. */
    evidence.record_chain_known = 0u;
    evidence.record_darkness = 0;
    assert(dm2_v1_mode7_on_node(&node, &ambient, &darkness) == -1);

    /* SKULLWIN/c_light.cpp:455-481 zeros vw_24 beyond distance 8 but still
     * attenuates creature F8 into RG6 with table1d673d[5] and a floor of 2. */
    room.raw_tile = 0x30u;
    room.first_record_link = DM2_THING_NULL_MARKER;
    evidence.ceiling_gdat_light_word = 100u;
    evidence.creature_query_known = 1u;
    evidence.creature_present = 1u;
    evidence.creature_f8_word = 20u;
    evidence.teleporter_present = 0u;
    evidence.record_chain_known = 1u;
    node.distance = 9u;
    ambient = 0;
    darkness = 0;
    assert(dm2_v1_mode7_on_node(&node, &ambient, &darkness) == 1);
    assert(ambient == 2 && darkness == 0);

    room.raw_tile = 0x80u;
    room.source_tile_type = 0x10u;
    room.first_record_link = 0x3c00u;
    node.source_flags = 4u;
    node.effective_flags = 2u;
    node.source_tile_type = 0x10u;
    node.distance = 1u;
    node.prepass = NULL;
    ambient = 23;
    darkness = 31;
    /* SKULLWIN/c_light.cpp::DM2_ADD_BACKGROUND_LIGHT_FROM_TILE:304-305,
     * 423-435 disables record and creature terms for class-4 flags 4. */
    assert(dm2_v1_mode7_on_node(&node, &ambient, &darkness) == 1);
    assert(ambient == 23 && darkness == 31);
}

static void test_mode7_class34_receipts(void)
{
    DM2_V1_DungeonData dungeon;
    DM2_V1_CLightStoneRoomReceipt room;
    uint8_t linked_tile[5] = {0x70u, 0u, 0u, 0u, 0x3cu};
    uint8_t adjacent_empty_tiles[9] = {0u};
    uint8_t adjacent_record_tiles[49] = {0u};
    uint8_t tile = 0x60u;
    memset(&dungeon, 0, sizeof(dungeon));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 1;
    dungeon.level_heights[0] = 1;
    dungeon.square_bytes = 1;
    dungeon.raw_data = &tile;
    dungeon.raw_size = 1;
    assert(dm2_v1_dungeon_c_light_class34_receipt(
        &dungeon, 0, 0, 0, 0, &room));
    assert(room.valid && room.raw_tile == 0x60u &&
           room.source_tile_type == 0x12u &&
           room.first_record_link == DM2_THING_END_MARKER);
    assert(dm2_v1_dungeon_c_light_class34_receipt(
        &dungeon, 0, 0, 0, 1, &room));
    assert(room.source_tile_type == 0x13u);
    dungeon.raw_data = linked_tile;
    dungeon.raw_size = sizeof(linked_tile);
    dungeon.column_index_base = 1;
    dungeon.square_first_thing_base = 3;
    dungeon.square_first_thing_count = 1;
    linked_tile[0] = 0x70u;
    assert(dm2_v1_dungeon_c_light_class34_receipt(
        &dungeon, 0, 0, 0, 0, &room));
    assert(room.source_tile_type == 0x12u &&
           room.first_record_link == 0x3c00u);
    dungeon.raw_data = &tile;
    dungeon.raw_size = 1;
    dungeon.column_index_base = 0;
    dungeon.square_first_thing_base = 0;
    dungeon.square_first_thing_count = 0;
    tile = 0x80u;
    assert(dm2_v1_dungeon_c_light_class34_receipt(
        &dungeon, 0, 0, 0, 0, &room));
    assert(room.source_tile_type == 0x10u);
    assert(dm2_v1_dungeon_c_light_class34_receipt(
        &dungeon, 0, 0, 0, 1, &room));
    assert(room.source_tile_type == 0x11u &&
           room.first_record_link == DM2_THING_END_MARKER);
    tile = 0x40u;
    assert(!dm2_v1_dungeon_c_light_class34_receipt(
        &dungeon, 0, 0, 0, 0, &room));
    assert(!dm2_v1_dungeon_c_light_class34_receipt(
        &dungeon, 0, 0, 0, 4, &room));

    /* c_gui_vp.cpp:2684-2707 advances direction once and queries that
     * adjacent record root for a class-4 side mismatch. Empty roots return
     * the end marker; a populated root still needs query_0cee_1a46 filters. */
    dungeon.level_widths[0] = 3;
    dungeon.level_heights[0] = 3;
    dungeon.raw_data = adjacent_empty_tiles;
    dungeon.raw_size = sizeof(adjacent_empty_tiles);
    dungeon.column_index_base = 0;
    dungeon.square_first_thing_base = 0;
    dungeon.square_first_thing_count = 0;
    for (int direction = 0; direction < 4; ++direction) {
        adjacent_empty_tiles[4] = (uint8_t)(0x80u |
            ((direction & 1) == 0 ? 0x08u : 0u));
        assert(dm2_v1_dungeon_c_light_class34_receipt(
            &dungeon, 0, 1, 1, direction, &room));
        assert(room.raw_tile == adjacent_empty_tiles[4] &&
               room.x == 1 && room.y == 1 && room.source_tile_type == 0x11u &&
               room.first_record_link == DM2_THING_END_MARKER);
    }

    /* c_querydb.cpp:3296-3337 returns roots with decoded record classes >3
     * immediately, before its class-0..3 orientation/type query filters. */
    adjacent_record_tiles[2] = 0u; /* column's first-square index */
    adjacent_record_tiles[3] = 0u;
    adjacent_record_tiles[8] = 0x3cu; /* big-endian record link 0x3c00 */
    adjacent_record_tiles[9] = 0u;
    adjacent_record_tiles[36] = 0x80u; /* center: class 4, side 0 */
    adjacent_record_tiles[37] = 0x10u; /* south neighbor: item root */
    dungeon.raw_data = adjacent_record_tiles;
    dungeon.raw_size = sizeof(adjacent_record_tiles);
    dungeon.raw_map_data_base = 32;
    dungeon.column_index_base = 0;
    dungeon.square_first_thing_base = 8;
    dungeon.square_first_thing_count = 1;
    dungeon.words_big_endian = 1;

    /* A flagged center whose first-thing table is truncated is not an empty
     * chain and must not be admitted as a valid source receipt. */
    adjacent_record_tiles[36] = 0x90u;
    dungeon.square_first_thing_base = 49;
    assert(!dm2_v1_dungeon_c_light_class34_receipt(
        &dungeon, 0, 1, 1, 0, &room));
    adjacent_record_tiles[36] = 0x80u;
    dungeon.square_first_thing_base = 8;

    assert(dm2_v1_dungeon_c_light_class34_receipt(
        &dungeon, 0, 1, 1, 1, &room));
    assert(room.source_tile_type == 0x11u &&
           room.first_record_link == 0x3c00u);

    /* The adjacent root flag is present, but its table offset is invalid. */
    dungeon.square_first_thing_base = 49;
    assert(!dm2_v1_dungeon_c_light_class34_receipt(
        &dungeon, 0, 1, 1, 1, &room));
    dungeon.square_first_thing_base = 8;

    adjacent_record_tiles[8] = 0xffu;
    adjacent_record_tiles[9] = 0xffu;
    assert(!dm2_v1_dungeon_c_light_class34_receipt(
        &dungeon, 0, 1, 1, 1, &room));

    /* c_querydb.cpp:3296-3337 walks class-0..3 records for side decoration,
     * but c_light.cpp consumes only the unchanged adjacent root and tile
     * summary. A complete bounded record graph therefore remains eligible
     * for the light route even though decoration rendering is separate. */
    adjacent_record_tiles[41] = 0xffu; /* GenericRecord w0 = end marker */
    adjacent_record_tiles[42] = 0xfeu;
    dungeon.record_graph_complete = 1;
    for (unsigned type = 0u; type <= 3u; ++type) {
        uint16_t root = (uint16_t)(type << 10);
        memset(dungeon.thing_type_counts, 0,
               sizeof(dungeon.thing_type_counts));
        dungeon.thing_data_bases[type] = 41;
        dungeon.thing_type_counts[type] = 1;
        adjacent_record_tiles[8] = (uint8_t)(root >> 8);
        adjacent_record_tiles[9] = (uint8_t)root;
        assert(dm2_v1_dungeon_c_light_class34_receipt(
            &dungeon, 0, 1, 1, 1, &room));
        assert(room.first_record_link == root);
    }

    /* An unresolved class-0..3 root cannot stand in for an empty list. */
    adjacent_record_tiles[8] = 0x0cu;
    adjacent_record_tiles[9] = 0u;
    dungeon.thing_type_counts[3] = 0;
    assert(!dm2_v1_dungeon_c_light_class34_receipt(
        &dungeon, 0, 1, 1, 1, &room));
}

static void test_check_recompute_clean(void)
{
    g_dirty_flag = 0; g_recomputed = 0;
    DM2_V1_CheckRecomputeLightCallbacks cb = { mock_is_dirty, mock_recompute, mock_clear_dirty };
    int32_t r = dm2_v1_check_recompute_light(&cb, NULL);
    assert(r == 0);
    assert(g_recomputed == 0);
    printf("  PASS: check_recompute_clean\n");
}

static void test_check_recompute_dirty(void)
{
    g_dirty_flag = 1; g_recomputed = 0;
    DM2_V1_CheckRecomputeLightCallbacks cb = { mock_is_dirty, mock_recompute, mock_clear_dirty };
    int32_t r = dm2_v1_check_recompute_light(&cb, NULL);
    assert(r == 1);
    assert(g_recomputed == 1);
    assert(g_dirty_flag == 0);
    printf("  PASS: check_recompute_dirty\n");
}

int main(void)
{
    DM2_V1_Mode7LightPreparation mode7;
    printf("test_dm2_v1_light_ops:\n");
    memset(&mode7, 0x7f, sizeof(mode7));
    assert(dm2_v1_mode7_light_prepare(0u, &mode7));
    assert(!mode7.traversal_required && mode7.radius == 0u);
    assert(mode7.v1e0974 == 0 && mode7.v1e0978 == 0);
    assert(dm2_v1_mode7_light_prepare(3u, &mode7));
    assert(mode7.traversal_required && mode7.radius == 3u);
    assert(dm2_v1_mode7_light_prepare(0xffffu, &mode7));
    assert(mode7.traversal_required && mode7.radius == 8u);
    assert(!dm2_v1_mode7_light_prepare(1u, NULL));
    assert(!dm2_v1_mode7_action23_samples_tile(0x000fu));
    assert(dm2_v1_mode7_action23_samples_tile(0x0010u));
    assert(dm2_v1_mode7_action23_samples_tile(0x8010u));
    assert(!dm2_v1_mode7_action23_samples_tile(0x8000u));
    test_mode7_action23_visit_order();
    test_mode7_go_there_tile_admission();
    test_mode7_tile_accumulator();
    test_mode7_flags4_source_branches();
    test_mode7_flags3_prepass_evidence();
    test_mode7_class34_receipts();
    test_mode7_flags4_original_media();
    test_proceed_light_darkness();
    test_proceed_light_bright();
    test_proceed_light_torch();
    test_proceed_light_invalid();
    test_recalc_light_level_source_branches();
    test_recalc_light_level_original_tables();
    test_check_recompute_clean();
    test_check_recompute_dirty();
    printf("All light_ops tests passed.\n");
    return 0;
}
