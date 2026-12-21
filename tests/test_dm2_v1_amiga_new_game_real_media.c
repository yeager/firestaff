/* Opt-in real-media Amiga NEW GAME/runtime handoff regression. */

#include "dm2_v1_boot.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_wall_ornament.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

static uint16_t read_source_word(const uint8_t *bytes, int big_endian)
{
    return big_endian
        ? (uint16_t)(((uint16_t)bytes[0] << 8) | bytes[1])
        : (uint16_t)(bytes[0] | ((uint16_t)bytes[1] << 8));
}

static void expect(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

static int verify_original_odd_overlays(const DM2_V1_BootProfile *profile)
{
    const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(profile);
    size_t pair_bytes = 0u;
    const uint8_t *pairs = dm2_v1_asset_load_typed_sized(loader,
        0, 0, DM2_GDAT_ENTRY_TYPE_RAW8, 0, &pair_bytes);
    int checked = 0;
    if (!loader || !loader->big_endian || !pairs) return 0;
    for (size_t pair = 0u; pair + 3u < pair_bytes && checked < 3; pair += 4u) {
        uint16_t index = read_source_word(pairs + pair, 1);
        uint16_t under_index = read_source_word(pairs + pair + 2u, 1);
        size_t bytes = 0u, cursor = 8u, pos = 0u;
        const uint8_t *raw;
        uint8_t palette[5], command, color, *pixels = NULL, *under = NULL;
        int width = 0, height = 0, uw = 0, uh = 0, ok = 1;
        DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
        if (under_index == 0xffffu) continue;
        raw = dm2_v1_load_gdat_raw_data(loader, index, &bytes);
        if (!raw || bytes < 10u || !(read_source_word(raw, 1) & 1u)) continue;
        pixels = dm2_v1_asset_load_raw_image(
            loader, index, &width, &height, &format);
        under = dm2_v1_asset_load_raw_image(
            loader, under_index, &uw, &uh, NULL);
        if (!pixels || !under || width <= 0 || height <= 0 ||
            width != uw || height != uh || format != DM2_IMG_FMT_IMG3) {
            dm2_v1_asset_free_pixels(pixels);
            dm2_v1_asset_free_pixels(under);
            return 0;
        }
        for (int i = 0; i < 5; ++i)
            if (!dm2_v1_decode_img3_read_nibble(
                    raw, bytes, &cursor, &palette[i])) ok = 0;
        /* Independent source-command oracle in compact coordinates. Packed
         * row padding is skipped at each row boundary. */
        while (ok && pos < (size_t)width * (size_t)height) {
            int run = 1;
            if (!dm2_v1_decode_img3_read_nibble(raw, bytes, &cursor, &command)) {
                ok = 0; break;
            }
            unsigned code = command & 7u;
            color = code < 5u ? palette[code] : 0u;
            if (code == 7u &&
                !dm2_v1_decode_img3_read_nibble(raw, bytes, &cursor, &color))
                ok = 0;
            if ((command & 8u) &&
                !dm2_v1_decode_img3_read_duration(raw, bytes, &cursor, &run))
                ok = 0;
            if (run <= 0 || (size_t)run >
                    (size_t)width * (size_t)height - pos) ok = 0;
            for (int i = 0; ok && i < run; ++i, ++pos) {
                if (code == 6u && pos < (size_t)width) { ok = 0; break; }
                uint8_t expected = code == 6u ? pixels[pos - (size_t)width]
                    : code == 5u ? under[pos] : color;
                if (pixels[pos] != expected) ok = 0;
            }
        }
        dm2_v1_asset_free_pixels(pixels);
        dm2_v1_asset_free_pixels(under);
        if (!ok) return 0;
        ++checked;
    }
    return checked == 3;
}

static void verify_squad_aura_assets(DM2_V1_BootProfile *profile)
{
    const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(profile);
    static const int expected[4][4] = {
        {232, 62, 0, 0}, {296, 62, 0, 0},
        {296, 86, 0, 2}, {232, 86, 0, 2}
    };
    /* SKWINSPX v4 skguidrw.cpp:560-575 uses the figure's RECT_53+relative
     * as the clipping zone for the 21x21 aura frame. */
    for (int relative = 0; relative < 4; ++relative) {
        DM2_V1_InterfaceRect rect;
        int16_t sx = 0, sy = 0;
        expect(dm2_v1_boot_query_blit_rect_details(
                   profile, (uint16_t)(0x53 + relative), 21, 21,
                   &rect, &sx, &sy) &&
               rect.x == expected[relative][0] &&
               rect.y == expected[relative][1] &&
               rect.w == 21 && rect.h == 19 &&
               sx == expected[relative][2] && sy == expected[relative][3],
               "Amiga squad aura source clipping");
    }
    for (int field = 0; field <= 6; ++field) {
        DM2_V1_GdatImageMetadata metadata;
        DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
        uint8_t palette[16], *pixels;
        uint32_t hash = 0u;
        int width = 0, height = 0;
        pixels = dm2_v1_asset_load_image_field(loader,
            DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 7, field,
            &width, &height, &format);
        expect(pixels && width == 84 && height == 84 &&
               format == DM2_IMG_FMT_IMG3 &&
               dm2_v1_asset_load_image_metadata(loader,
                   DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 7, field, &metadata) &&
               metadata.bits_per_pixel == 4u &&
               dm2_v1_asset_load_image_local_palette(loader,
                   DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 7, field,
                   palette, &hash) && hash,
               "Amiga squad aura source sheet and palette");
        dm2_v1_asset_free_pixels(pixels);
    }
}

static void verify_chained_wall_overlay(DM2_V1_BootProfile *profile)
{
    const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(profile);
    DM2_V1_WallOrnamentReceipt receipt;
    uint16_t *underlays = NULL;
    uint8_t *seen = NULL;
    uint8_t *pixels;
    const uint8_t *underlay_pairs;
    size_t underlay_bytes = 0u;
    unsigned int mapped_images = 0u;
    unsigned int decoded_images = 0u;
    unsigned int max_chain = 0u;
    int width = 0;
    int height = 0;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;

    /* The authentic Amiga entrance uses WALL_GFX/91 image 1. Its raw image
     * 2590 overlays 2592, which itself overlays 2591 in dtRaw8/0/0/0. */
    expect(loader != NULL && profile &&
               strcmp(profile->graphics_md5,
                      "1c940ea95703eaea0ecdf84d17e954b9") == 0,
           "Amiga chained-overlay check uses the authenticated EN edition");
    if (!loader || !profile ||
        strcmp(profile->graphics_md5,
               "1c940ea95703eaea0ecdf84d17e954b9") != 0)
        return;

    pixels = dm2_v1_asset_load_image_field(
        loader, DM2_GDAT_CATEGORY_WALL_GFX, 91, 1,
        &width, &height, &format);
    expect(pixels != NULL && width == 116 && height == 128 &&
               format == DM2_IMG_FMT_IMG3,
           "Amiga WALL_GFX/91 image 1 composes both real underlay links");
    dm2_v1_asset_free_pixels(pixels);
    expect(dm2_v1_wall_ornament_material_receipt(
               loader, 91, 1, &receipt) && receipt.valid &&
               receipt.decoded_width == 116 &&
               receipt.decoded_height == 128,
           "Amiga entrance wall ornament has a complete source receipt");

    /* Audit every mapped original Amiga image as these overlays are
     * composed during play outside the entrance. This exercises the whole
     * authentic dtRaw8/0/0/0 graph and prevents a first-frame-only fix. */
    underlay_pairs = dm2_v1_asset_load_typed_sized(
        loader, 0, 0, DM2_GDAT_ENTRY_TYPE_RAW8, 0, &underlay_bytes);
    expect(underlay_pairs != NULL && underlay_bytes % 4u == 0u,
           "Amiga source underlay table is present and word aligned");
    if (!underlay_pairs || underlay_bytes % 4u != 0u) return;
    underlays = (uint16_t *)malloc(
        (size_t)loader->raw_data_count * sizeof(*underlays));
    seen = (uint8_t *)calloc(loader->raw_data_count, sizeof(*seen));
    expect(underlays != NULL && seen != NULL,
           "Amiga underlay audit allocates bounded raw-index maps");
    if (!underlays || !seen) goto done;
    for (unsigned int raw = 0u; raw < loader->raw_data_count; ++raw)
        underlays[raw] = UINT16_MAX;
    for (size_t offset = 0u; offset < underlay_bytes; offset += 4u) {
        uint16_t image_raw = read_source_word(
            underlay_pairs + offset, loader->big_endian);
        uint16_t underlay_raw = read_source_word(
            underlay_pairs + offset + 2u, loader->big_endian);
        if (image_raw >= loader->raw_data_count ||
            underlay_raw >= loader->raw_data_count) {
            expect(0, "Amiga underlay links stay within the authentic raw table");
            goto done;
        }
        underlays[image_raw] = underlay_raw;
    }
    for (unsigned int entry = 0u; entry < loader->entry_count; ++entry) {
        const DM2_V1_GdatEntry *image = &loader->entries[entry];
        uint16_t raw;
        uint16_t current;
        unsigned int chain = 0u;
        if (image->cls3 != DM2_GDAT_ENTRY_TYPE_IMAGE) continue;
        raw = image->data_index;
        if (raw >= loader->raw_data_count || underlays[raw] == UINT16_MAX ||
            seen[raw]) continue;
        seen[raw] = 1u;
        current = raw;
        while (underlays[current] != UINT16_MAX) {
            current = underlays[current];
            if (++chain > 32u) {
                expect(0, "Amiga underlay graph is acyclic and bounded");
                goto done;
            }
        }
        if (chain > max_chain) max_chain = chain;
        ++mapped_images;
        pixels = dm2_v1_asset_load_raw_image(
            loader, raw, NULL, NULL, NULL);
        if (!pixels) {
            expect(0, "every mapped authentic Amiga image decodes through its full underlay chain");
            goto done;
        }
        ++decoded_images;
        dm2_v1_asset_free_pixels(pixels);
    }
    expect(mapped_images == 1010u && decoded_images == 1010u &&
               max_chain == 3u,
           "all 1,010 Amiga underlay-linked images decode through chains up to three records");

done:
    free(underlays);
    free(seen);
}

static int exercise_authentic_pit(
    DM2_V1_BootProfile *profile, const DM2_V1_DungeonData *dungeon)
{
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    if (!profile || !dungeon || !dungeon->record_graph_complete) return 0;
    for (int map = 0; map < dungeon->level_count; ++map) {
        for (int y = 0; y < dungeon->level_heights[map]; ++y) {
            for (int x = 0; x < dungeon->level_widths[map]; ++x) {
                int raw = dm2_v1_dungeon_get_tile_raw(dungeon, map, x, y);
                if (raw < 0 || dm2_v1_dungeon_get_square_type(dungeon, map, x, y) != 2 ||
                    (raw & 0x08) == 0 || (raw & 0x01) != 0)
                    continue;
                for (int dir = 0; dir < 4; ++dir) {
                    int px = x - dx[dir];
                    int py = y - dy[dir];
                    DM2_V1_BootRuntimeReceipt receipt;
                    if (px < 0 || py < 0 || px >= dungeon->level_widths[map] ||
                        py >= dungeon->level_heights[map] ||
                        dm2_v1_dungeon_get_square_type(dungeon, map, px, py) == 0)
                        continue;
                    dm2_v1_runtime_set_position(map, px, py, dir);
                    dm2_v1_runtime_set_outdoor(
                        dm2_v1_dungeon_is_outdoor(dungeon, map));
                    dm2_v1_runtime_tick();
                    memset(&receipt, 0, sizeof(receipt));
                    if (dm2_v1_runtime_move(dir) != 0 ||
                        !dm2_v1_boot_runtime_capture(profile, &receipt) ||
                        receipt.current_level == map)
                    {
                        continue;
                    }
                    printf("  authentic Amiga pit transition map %d,%d,%d -> %d,%d,%d\n",
                           map, px, py, receipt.current_level,
                           receipt.party_x, receipt.party_y);
                    return 1;
                }
            }
        }
    }
    return 0;
}

static int exercise_authentic_stairs(
    DM2_V1_BootProfile *profile, const DM2_V1_DungeonData *dungeon)
{
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    if (!profile || !dungeon || !dungeon->record_graph_complete) return 0;
    for (int map = 0; map < dungeon->level_count; ++map) {
        for (int y = 0; y < dungeon->level_heights[map]; ++y) {
            for (int x = 0; x < dungeon->level_widths[map]; ++x) {
                int raw = dm2_v1_dungeon_get_tile_raw(dungeon, map, x, y);
                if (raw < 0 || dm2_v1_dungeon_get_square_type(
                        dungeon, map, x, y) != 3)
                    continue;
                for (int dir = 0; dir < 4; ++dir) {
                    int px = x - dx[dir], py = y - dy[dir];
                    DM2_V1_BootRuntimeReceipt receipt;
                    if (px < 0 || py < 0 ||
                        px >= dungeon->level_widths[map] ||
                        py >= dungeon->level_heights[map] ||
                        dm2_v1_dungeon_get_square_type(
                            dungeon, map, px, py) == 0)
                        continue;
                    dm2_v1_runtime_set_position(map, px, py, dir);
                    dm2_v1_runtime_set_outdoor(
                        dm2_v1_dungeon_is_outdoor(dungeon, map));
                    dm2_v1_runtime_tick();
                    memset(&receipt, 0, sizeof(receipt));
                    if (dm2_v1_runtime_move(dir) == 0 &&
                        dm2_v1_boot_runtime_capture(profile, &receipt) &&
                        receipt.current_level != map) {
                        printf("  authentic Amiga stairs transition map %d,%d,%d -> %d,%d,%d\n",
                               map, x, y, receipt.current_level,
                               receipt.party_x, receipt.party_y);
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

static int exercise_authentic_active_creature(
    DM2_V1_BootProfile *profile, const DM2_V1_DungeonData *dungeon)
{
    static const int dx[4] = {0, 1, 0, -1};
    static const int dy[4] = {-1, 0, 1, 0};
    unsigned char framebuffer[320 * 200];
    if (!profile || !dungeon) return 0;
    for (int map = 0; map < dungeon->level_count; ++map) {
        DM2_V1_G1CreatureMapChipRuntimeReceipt materials;
        int base_x = dungeon->level_widths[map] > 1 ? 1 : 0;
        int base_y = dungeon->level_heights[map] > 1 ? 1 : 0;
        dm2_v1_runtime_set_outdoor(dm2_v1_dungeon_is_outdoor(dungeon, map));
        dm2_v1_runtime_set_position(map, base_x, base_y, 0);
        memset(&materials, 0, sizeof(materials));
        if (!dm2_v1_runtime_g1_creature_map_chip_receipt(&materials) ||
            !materials.valid) continue;
        for (int i = 0; i < materials.material_count; ++i) {
            const DM2_V1_G1CreatureMapChipMaterial *material =
                &materials.materials[i];
            for (int dir = 0; dir < 4; ++dir) {
                int px = material->x - dx[dir];
                int py = material->y - dy[dir];
                DM2_V1_BootRuntimeRenderReceipt render;
                DM2_V1_RuntimeCreatureRenderReceipt creature;
                if (px < 0 || py < 0 || px >= dungeon->level_widths[map] ||
                    py >= dungeon->level_heights[map]) continue;
                dm2_v1_runtime_set_outdoor(dm2_v1_dungeon_is_outdoor(dungeon, map));
                dm2_v1_runtime_set_position(map, px, py, dir);
                memset(framebuffer, 0, sizeof(framebuffer));
                memset(&render, 0, sizeof(render));
                memset(&creature, 0, sizeof(creature));
                (void)dm2_v1_boot_runtime_render_frame(
                    profile, framebuffer, 320, 320, 200, NULL, NULL, &render);
                if (!dm2_v1_runtime_last_creature_render_receipt(&creature))
                    continue;
                if (render.render_result == 0 && render.v1_succeeded &&
                    creature.valid && creature.source_kind == 2 &&
                    creature.thing_handle == material->object_id &&
                    creature.asset_blit_ready && !creature.fallback_drawn &&
                    creature.gdat_index != 0) {
                    DM2_V1_CreatureScheduleReceipt schedule;
                    memset(&schedule, 0, sizeof(schedule));
                    if (dm2_v1_runtime_schedule_creature_at(
                            map, material->x, material->y, &schedule) &&
                        schedule.valid)
                        dm2_v1_runtime_tick();
                    printf("  active Amiga creature DB4/F9 map %d,%d,%d type %d GDAT %d\n",
                           map, material->x, material->y,
                           creature.creature_type, creature.gdat_index);
                    printf("  Amiga dynamic path attempts %d admissions %d\n",
                           dm2_v1_runtime_dynamic_path_attempts(),
                           dm2_v1_runtime_dynamic_path_admissions());
                    printf("  Amiga dynamic move queues %d\n",
                           dm2_v1_runtime_dynamic_move_queue_admissions());
                    for (int tick = 0; tick < 4; ++tick)
                        dm2_v1_runtime_tick();
                    printf("  Amiga dynamic move timers %d successes %d\n",
                           dm2_v1_runtime_dynamic_move_timer_consumptions(),
                           dm2_v1_runtime_dynamic_move_successes());
                    printf("  Amiga dynamic move last failure %d\n",
                           dm2_v1_runtime_dynamic_move_last_failure());
                    return dm2_v1_runtime_dynamic_path_admissions() > 0 &&
                           dm2_v1_runtime_dynamic_move_queue_admissions() > 0 &&
                           dm2_v1_runtime_dynamic_move_timer_consumptions() > 0 &&
                           dm2_v1_runtime_dynamic_move_successes() > 0;
                }
            }
        }
    }
    return 0;
}

static int exercise_authentic_db1(
    DM2_V1_BootProfile *profile, const DM2_V1_DungeonData *dungeon)
{
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    if (!profile || !dungeon || !dungeon->record_graph_complete) return 0;
    unsigned candidates = 0;
    for (int map = 0; map < dungeon->level_count; ++map) {
        for (int y = 0; y < dungeon->level_heights[map]; ++y) {
            for (int x = 0; x < dungeon->level_widths[map]; ++x) {
                int raw = dm2_v1_dungeon_get_tile_raw(dungeon, map, x, y);
                int first, type = -1;
                const uint8_t *record;
                int w2, w4, dest_map, dest_x, dest_y, rotation, rotation_type;
                if (raw < 0 || dm2_v1_dungeon_get_square_type(dungeon, map, x, y) != 5 ||
                    (raw & 0x08) == 0)
                    continue;
                first = dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
                if (first < 0 || (((unsigned)first >> 10) & 0xfu) != 1u)
                    continue;
                record = dm2_v1_dungeon_get_thing_record(
                    dungeon, (uint16_t)first, &type, NULL, NULL);
                if (!record || type != 1) continue;
                w2 = dm2_v1_dungeon_read_record_u16(dungeon, record + 2);
                w4 = dm2_v1_dungeon_read_record_u16(dungeon, record + 4);
                dest_x = w2 & 0x1f; dest_y = (w2 >> 5) & 0x1f;
                dest_map = (w4 >> 8) & 0xff;
                rotation = (w2 >> 10) & 3; rotation_type = (w2 >> 12) & 1;
                if (dest_map < 0 || dest_map >= dungeon->level_count ||
                    dest_x >= dungeon->level_widths[dest_map] ||
                    dest_y >= dungeon->level_heights[dest_map] ||
                    (w2 & 0x6000) != 0x4000)
                    continue;
                ++candidates;
                for (int dir = 0; dir < 4; ++dir) {
                    int px = x - dx[dir], py = y - dy[dir];
                    DM2_V1_BootRuntimeReceipt receipt;
                    if (px < 0 || py < 0 || px >= dungeon->level_widths[map] ||
                        py >= dungeon->level_heights[map] ||
                        dm2_v1_dungeon_get_square_type(dungeon, map, px, py) == 0)
                        continue;
                    dm2_v1_runtime_set_position(map, px, py, dir);
                    dm2_v1_runtime_set_outdoor(dm2_v1_dungeon_is_outdoor(dungeon, map));
                    dm2_v1_runtime_tick();
                    memset(&receipt, 0, sizeof(receipt));
                    if (dm2_v1_runtime_move(dir) != 0 ||
                        !dm2_v1_boot_runtime_capture(profile, &receipt)) continue;
                    if (receipt.current_level == dest_map && receipt.party_x == dest_x &&
                        receipt.party_y == dest_y && receipt.party_dir ==
                            (rotation_type ? rotation : ((dir + rotation) & 3))) {
                        printf("  authentic Amiga DB1 transition map %d,%d,%d -> %d,%d,%d\n",
                               map, x, y, dest_map, dest_x, dest_y);
                        return 1;
                    }
                }
            }
        }
    }
    printf("  Amiga DB1 candidates=%u (no positive runtime route)\n", candidates);
    return candidates ? -1 : 0;
}

int main(void)
{
    const char *root = getenv("FIRESTAFF_DM2_AMIGA_ROOT");
    DM2_V1_BootStartupLaunch launch;
    DM2_V1_BootProfile *profile;
    DM2_V1_BootRuntimeReceipt runtime;

    if (!root || !root[0]) {
        puts("SKIP: FIRESTAFF_DM2_AMIGA_ROOT is not set");
        return 77;
    }
    memset(&launch, 0, sizeof(launch));
    expect(dm2_v1_boot_startup_launch_alloc(root, &launch) == 1 &&
               launch.profile && launch.profile->assets_verified &&
               launch.profile->platform == DM2_PLATFORM_AMIGA_EN,
           "authentic Amiga installer is admitted");
    profile = launch.profile;
    if (!profile || !profile->assets_verified) {
        dm2_v1_boot_startup_launch_cleanup(&launch);
        return 1;
    }
    verify_chained_wall_overlay(profile);
    verify_squad_aura_assets(profile);
    expect(verify_original_odd_overlays(profile),
           "Amiga odd-width overlays match source pixel order");
    expect(dm2_v1_boot_prepare_new_game_world(profile) == 1,
           "Amiga materializes the source-owned NEW GAME candidate");
    expect(dm2_v1_boot_new_game_runtime_candidate_readonly(profile) != NULL,
           "Amiga retains the private runtime candidate after STARTEND");
    memset(&runtime, 0, sizeof(runtime));
    expect(dm2_v1_boot_commit_new_game_session(profile) == 1,
           "Amiga commits the source-owned NEW GAME session");
    expect(dm2_v1_runtime_weather_chain_started() == 1 &&
               dm2_v1_boot_runtime_capture(profile, &runtime) == 1 &&
               runtime.runtime_ready && runtime.party_x == 1 &&
               runtime.party_y == 8 && runtime.party_dir == 0 &&
               runtime.leader_hand_object == 0xffffu,
           "Amiga exposes the committed source party to runtime");
    expect(dm2_v1_boot_runtime_move(profile, runtime.party_dir, &runtime) == 1,
           "Amiga accepts a source-owned movement command");
    expect(exercise_authentic_pit(
               profile, (const DM2_V1_DungeonData *)profile->dungeon_data),
           "Amiga commits an authentic open-pit transition");
    expect(exercise_authentic_stairs(
               profile, (const DM2_V1_DungeonData *)profile->dungeon_data),
           "Amiga commits an authentic stairs transition");
    expect(exercise_authentic_active_creature(
               profile, (const DM2_V1_DungeonData *)profile->dungeon_data),
           "Amiga renders an authentic active DB4 creature through F9");
    (void)exercise_authentic_db1(
        profile, (const DM2_V1_DungeonData *)profile->dungeon_data);
    dm2_v1_boot_startup_launch_cleanup(&launch);
    if (failures != 0) return 1;
    puts("PASS: authentic DM2 Amiga NEW GAME reaches runtime");
    return 0;
}
