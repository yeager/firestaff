/* Exercise the private raster replay helper with an authenticated GDAT image
 * and a controlled DB14 event. This does not prove a natural creature pass. */
#include "../src/dm2/dm2_v1_viewport_renderer.c"
#include "dm2_v1_dbitem_alloc_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ROOT");
    DM2_V1_BootStartupLaunch launch;
    const DM2_V1_DungeonData *dungeon;
    const DM2_V1_RecordPoolSet *pools;
    const DM2_V1_AssetLoader *loader;
    DM2_V1_G1DirectMissileReceipt missile;
    DM2_V1_IndoorLiveMissilePlan plan;
    DM2_V1_IndoorLiveMissilePicstPlan picst;
    DM2_V1_ViewportState viewport;
    uint8_t frame[DM2_GFX_BACKBUFFER_W * DM2_GFX_BACKBUFFER_H];
    uint8_t original[sizeof(frame)];
    int16_t handle;
    uint8_t *record;
    int partial = 0, ok = 0;
    FILE *media;
#define REQUIRE(c, msg) do { if (!(c)) { fprintf(stderr, "FAIL: %s\n", msg); goto cleanup; } } while (0)
    if (!archive || !(media = fopen(archive, "rb"))) return 77;
    fclose(media);
    memset(&launch, 0, sizeof(launch));
    memset(&plan, 0, sizeof(plan));
    memset(&picst, 0, sizeof(picst));
    plan.events[0].display_index = -1;
    REQUIRE(dm2_v1_boot_startup_launch_alloc(archive, &launch) && launch.profile,
            "DOS launch");
    REQUIRE(dm2_v1_boot_prepare_new_game_world(launch.profile) &&
            dm2_v1_boot_commit_new_game_session(launch.profile),
            "DOS New Game");
    REQUIRE(dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools, &loader),
            "live source owners");
    handle = dm2_v1_record_pool_alloc_new_record((DM2_V1_RecordPoolSet *)pools, 14);
    REQUIRE(handle != DM2_V1_RECORD_HANDLE_NULL, "DB14 allocation");
    record = (uint8_t *)dm2_v1_record_pool_address(pools, handle);
    REQUIRE(record && pools->pools[14].record_size == 8, "DB14 record");
    /* DOS is little endian. Bind a source spell object with an actual image. */
    record[0] = 0xfe; record[1] = 0xff;
    record[4] = 128; record[5] = 128;
    for (int spell = 0; spell < 128; ++spell) {
        record[2] = (uint8_t)(0x80 + spell);
        record[3] = 0xff;
        if (dm2_v1_runtime_live_missile_selector_receipt(
                handle, &missile, &plan.events[0].selector))
            break;
    }
    REQUIRE(plan.events[0].selector.valid, "source spell selector");
    plan.valid = 1;
    plan.event_count = 1;
    plan.events[0].source_cell = 0;
    plan.events[0].source_pass = 20;
    plan.events[0].live.source.object_id = (uint16_t)handle;
    plan.events[0].live.timer_valid = 1;
    plan.events[0].live.timer.direction = 0;
    plan.events[0].live.source.energy_remaining = 128;
    memset(frame, 0x5a, sizeof(frame));
    dm2_v1_viewport_init(&viewport, frame, DM2_GFX_BACKBUFFER_W);
    dm2_v1_viewport_set_asset_loader(&viewport, loader);
    viewport.asset_profile = launch.profile;
    dm2_v1_viewport_set_party(&viewport, 0, 4, 4);
    dm2_v1_viewport_set_render_dungeon_backbuffer_only(&viewport, 1);
    /* Find an unclipped source position with a real TEMP_PICST. */
    for (int pos = 0; pos <= 22; ++pos) {
        plan.events[0].live.source.view_position_5x5 = (uint8_t)pos;
        if (dm2_v1_viewport_plan_indoor_live_missile_picst(
                &viewport, &plan.events[0], &picst)) {
            plan.events[0].display_index =
                dm2_v1_viewport_static_object_display_index(0, pos);
            if (plan.events[0].display_index >= 0 &&
                plan.events[0].display_index <= 7) break;
        }
    }
    REQUIRE(plan.events[0].display_index >= 0 &&
            plan.events[0].display_index <= 7 && picst.valid, "PICST geometry");
    dm2_v1_render_live_missile_event(&viewport, &plan.events[0], NULL, NULL, NULL, &partial);
    REQUIRE(!partial && viewport.asset_indoor_live_missile_picst_drawn_count == 1,
            "current raster");
    memcpy(original, frame, sizeof(frame));
    {
        size_t changed = 0;
        for (size_t i = 0; i < sizeof(frame); ++i)
            changed += frame[i] != 0x5au;
        REQUIRE(changed > 0, "nonempty raster");
    }
    memset(frame, 0x5a, sizeof(frame));
    int slot = plan.events[0].display_index;
    dm2_v1_render_creature_missile_replay(&viewport, &plan, 20, slot, NULL, NULL, NULL, &partial);
    REQUIRE(viewport.asset_indoor_live_missile_picst_drawn_count == 1,
            "current slot is excluded");
    dm2_v1_render_creature_missile_replay(&viewport, &plan, 20, slot + 1, NULL, NULL, NULL, &partial);
    REQUIRE(!partial && viewport.asset_indoor_live_missile_picst_drawn_count == 2 &&
            memcmp(frame, original, sizeof(frame)) == 0, "one-slot replay raster");
    memset(frame, 0x5a, sizeof(frame));
    dm2_v1_render_creature_missile_replay(&viewport, &plan, 20, slot + 7, NULL, NULL, NULL, &partial);
    REQUIRE(!partial && viewport.asset_indoor_live_missile_picst_drawn_count == 3 &&
            memcmp(frame, original, sizeof(frame)) == 0, "seven-slot replay raster");
    dm2_v1_render_creature_missile_replay(&viewport, &plan, 20, slot + 8, NULL, NULL, NULL, &partial);
    dm2_v1_render_creature_missile_replay(&viewport, &plan, 19, slot + 1, NULL, NULL, NULL, &partial);
    REQUIRE(viewport.asset_indoor_live_missile_picst_drawn_count == 3,
            "outside lookback or pass");
    puts("PASS: authentic GDAT missile replay raster and seven-slot boundaries");
    ok = 1;
cleanup:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok ? 0 : 1;
#undef REQUIRE
}
