#include "m11_game_view.h"
#include "dm2_v1_actuator_event_pc34_compat.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_game.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    M11_GameViewState view;
    M11_GameLaunchSpec spec = {0};
    DM2_V1_StartupMenuPointerLayout menu;
    DM2_V1_BootProfile *profile;
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    DM2_V1_RecordPoolSet *mutable_pools;
    DM2_V1_SourceTimer timer;
    DM2_V1_ProceedTimersReceipt receipt;
    DM2_V1_RuntimeSourceHeroStateReceipt hero_before, hero_after;
    DM2_V1_RuntimeFrameOwnershipReceipt frame_owner = {0};
    DM2_V1_RuntimeFrameOwnershipReceipt direct_frame = {0};
    uint8_t *record;
    uint8_t record_before[8];
    uint8_t frame[320 * 200];
    int source_x = -1, source_y = -1, target_x = -1, target_y = -1;
    int started = 0, stage = 0;

    if (!archive || !*archive) return 77;
    spec.gameId = "dm2";
    spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II";
    spec.dataDir = archive;
    spec.launcherOptionsBound = 1;
    spec.presentationWidth = 320;
    spec.presentationHeight = 200;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec)) goto fail;
    started = 1;
    stage = 1;
    M11_GameView_SetBootProbeMode(&view, 1);
    for (int i = 0; i < 220 && !view.dm2DosMveIntroComplete; ++i)
        M11_GameView_Draw(&view, frame, 320, 200);
    M11_GameView_Draw(&view, frame, 320, 200);
    profile = (DM2_V1_BootProfile *)view.dm2BootProfile;
    stage = 2;
    if (!profile || !dm2_v1_boot_startup_menu_pointer_layout(profile, &menu) ||
        M11_GameView_HandlePointerButton(&view,
            menu.new_game.x + menu.new_game.w / 2,
            menu.new_game.y + menu.new_game.h / 2,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        !dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &loader) || !dungeon || !pools || !loader)
        goto fail;
    mutable_pools = (DM2_V1_RecordPoolSet *)pools;
    stage = 3;
    /* The original map-22 floor at (3,3) has one DB3 owner. */
    record = dm2_v1_record_pool_address_mut(mutable_pools, (int16_t)0x0d09);
    if (!record || dm2_v1_dungeon_get_square_type(dungeon, 22, 3, 3) != 1 ||
        dm2_v1_dungeon_get_first_thing(dungeon, 22, 3, 3) != 0x0d09)
        goto fail;
    for (int y = 0; y < dungeon->level_heights[22]; ++y)
        for (int x = 0; x < dungeon->level_widths[22]; ++x)
            if (dm2_v1_dungeon_get_square_type(dungeon, 22, x, y) == 1) {
                if (source_x < 0) { source_x = x; source_y = y; }
                else if (target_x < 0 && (x != source_x || y != source_y)) {
                    target_x = x; target_y = y;
                }
            }
    if (source_x < 0 || target_x < 0 || target_x > 31 || target_y > 31)
        goto fail;
    stage = 4;
    memcpy(record_before, record, sizeof(record_before));
    /* Only the session's DB3 copy changes; the archive stays untouched. */
    record[2] = (uint8_t)((record[2] & 0x80u) |
                          DM2_ACTU_CREATURE_GENERATOR);
    record[4] = 0x24u; /* W6 target, absolute facing. */
    record[5] = 0x08u; /* Facing 1 from W4 bits 11-12. */
    {
        uint16_t w6 = (uint16_t)((target_x << 6) | (target_y << 11));
        record[6] = (uint8_t)w6;
        record[7] = (uint8_t)(w6 >> 8);
    }
    view.dm2State.startup_menu_active = 0;
    view.dm2State.level_loaded = 1;
    dm2_v1_runtime_set_position(22, source_x, source_y, 0);
    if (!dm2_v1_runtime_get_source_hero_state(0, &hero_before)) goto fail;
    memset(&timer, 0, sizeof(timer));
    timer.ticks_and_map = (22u << 24) |
        (((uint32_t)dm2_v1_runtime_get_tick_count() + 1u) &
         DM2_V1_SOURCE_TIMER_TICK_MASK);
    timer.type = 0x04u;
    timer.value_a = (int16_t)(3u | (3u << 8));
    if (dm2_v1_runtime_enqueue_source_timer(&timer, 0u) !=
        DM2_V1_SOURCE_TIMER_OK) goto fail;
    stage = 5;
    dm2_v1_runtime_tick();
    memset(&receipt, 0, sizeof(receipt));
    if (!dm2_v1_runtime_last_proceed_timers_receipt(&receipt)) goto fail;
    if (
        receipt.type_dispatched_tally[0x04] < 1 ||
        receipt.type_rejected_tally[0x04] != 0 ||
        dm2_v1_runtime_get_party_x() != target_x ||
        dm2_v1_runtime_get_party_y() != target_y ||
        dm2_v1_runtime_get_party_dir() != 1 ||
        !profile->dm2_state ||
        ((DM2_V1_GameState *)profile->dm2_state)->current_level != 22)
        goto fail;
    if (!dm2_v1_runtime_get_source_hero_state(0, &hero_after) ||
        hero_after.party_position != ((hero_before.party_position + 1) & 3) ||
        hero_after.absolute_direction !=
            ((hero_before.absolute_direction + 1) & 3)) goto fail;
    dm2_v1_runtime_set_position(22, target_x, target_y, 1);
    M11_GameView_Draw(&view, frame, 320, 200);
    (void)dm2_v1_runtime_last_frame_ownership(&direct_frame);
    if (!direct_frame.runtime_frame_owned ||
        !direct_frame.gdat_provider_bound ||
        direct_frame.generation == 0u) goto fail;
    if (dungeon->level_widths[22] >= 32 || dungeon->level_heights[22] >= 32)
        goto fail;
    record[6] = 0xc0u;
    record[7] = 0xffu; /* W6=(31,31), beyond this original map. */
    timer.ticks_and_map = (22u << 24) |
        (((uint32_t)dm2_v1_runtime_get_tick_count() + 1u) &
         DM2_V1_SOURCE_TIMER_TICK_MASK);
    if (dm2_v1_runtime_enqueue_source_timer(&timer, 0u) !=
        DM2_V1_SOURCE_TIMER_OK) goto fail;
    dm2_v1_runtime_tick();
    if (!dm2_v1_runtime_last_proceed_timers_receipt(&receipt) ||
        receipt.type_rejected_tally[0x04] < 1 ||
        dm2_v1_runtime_get_party_x() != target_x ||
        dm2_v1_runtime_get_party_y() != target_y ||
        dm2_v1_runtime_get_party_dir() != 1 ||
        !dm2_v1_runtime_get_source_hero_state(0, &hero_after) ||
        hero_after.party_position != ((hero_before.party_position + 1) & 3) ||
        hero_after.absolute_direction !=
            ((hero_before.absolute_direction + 1) & 3)) goto fail;
    /* The timer's map is the target map for R_3BF83. Keep the same original
     * single-DB3 owner, but move the party to a different source map. */
    {
        int cross_x = -1, cross_y = -1;
        DM2_V1_RuntimeSourceHeroStateReceipt cross_before;
        for (int y = 0; y < dungeon->level_heights[9] && cross_x < 0; ++y)
            for (int x = 0; x < dungeon->level_widths[9]; ++x)
                if (dm2_v1_dungeon_get_square_type(dungeon, 9, x, y) == 1) {
                    cross_x = x;
                    cross_y = y;
                    break;
                }
        if (cross_x < 0) goto fail;
        dm2_v1_runtime_set_position(9, cross_x, cross_y, 0);
        if (!dm2_v1_runtime_get_source_hero_state(0, &cross_before))
            goto fail;
        stage = 6;
        timer.ticks_and_map = (22u << 24) |
            (((uint32_t)dm2_v1_runtime_get_tick_count() + 1u) &
             DM2_V1_SOURCE_TIMER_TICK_MASK);
        if (dm2_v1_runtime_enqueue_source_timer(&timer, 0u) !=
            DM2_V1_SOURCE_TIMER_OK) goto fail;
        dm2_v1_runtime_tick();
        if (!dm2_v1_runtime_last_proceed_timers_receipt(&receipt) ||
            receipt.type_rejected_tally[0x04] < 1 ||
            ((DM2_V1_GameState *)profile->dm2_state)->current_level != 9 ||
            dm2_v1_runtime_get_party_x() != cross_x ||
            dm2_v1_runtime_get_party_y() != cross_y ||
            dm2_v1_runtime_get_party_dir() != 0 ||
            !dm2_v1_runtime_get_source_hero_state(0, &hero_after) ||
            hero_after.party_position != cross_before.party_position ||
            hero_after.absolute_direction != cross_before.absolute_direction)
            goto fail;
        /* Rejection restores a cloned pool, invalidating the old DB3
         * pointer. Resolve the live record again before changing W6. */
        if (!dm2_v1_runtime_live_missile_selector_context(
                &dungeon, &pools, &loader) || !pools) goto fail;
        record = dm2_v1_record_pool_address_mut(
            (DM2_V1_RecordPoolSet *)pools, (int16_t)0x0d09);
        if (!record) goto fail;
        {
            uint16_t w6 = (uint16_t)((target_x << 6) | (target_y << 11));
            record[6] = (uint8_t)w6;
            record[7] = (uint8_t)(w6 >> 8);
        }
        stage = 7;
        timer.ticks_and_map = (22u << 24) |
            (((uint32_t)dm2_v1_runtime_get_tick_count() + 1u) &
             DM2_V1_SOURCE_TIMER_TICK_MASK);
        if (dm2_v1_runtime_enqueue_source_timer(&timer, 0u) !=
            DM2_V1_SOURCE_TIMER_OK) goto fail;
        dm2_v1_runtime_tick();
        if (!dm2_v1_runtime_last_proceed_timers_receipt(&receipt) ||
            receipt.type_dispatched_tally[0x04] < 1 ||
            receipt.type_rejected_tally[0x04] != 0 ||
            ((DM2_V1_GameState *)profile->dm2_state)->current_level != 22 ||
            dm2_v1_runtime_get_party_x() != target_x ||
            dm2_v1_runtime_get_party_y() != target_y ||
            dm2_v1_runtime_get_party_dir() != 1 ||
            !dm2_v1_runtime_get_source_hero_state(0, &hero_after) ||
            hero_after.party_position != ((cross_before.party_position + 1) & 3) ||
            hero_after.absolute_direction !=
                ((cross_before.absolute_direction + 1) & 3)) goto fail;
        M11_GameView_Draw(&view, frame, 320, 200);
        (void)dm2_v1_runtime_last_frame_ownership(&frame_owner);
        if (!frame_owner.runtime_frame_owned ||
            !frame_owner.gdat_provider_bound ||
            frame_owner.generation == 0u ||
            frame_owner.valid != direct_frame.valid ||
            frame_owner.full_gdat_frame_valid !=
                direct_frame.full_gdat_frame_valid) goto fail;
    }
    memcpy(record, record_before, sizeof(record_before));
    M11_GameView_Shutdown(&view);
    puts("PASS: source-shaped DOS floor 0x2e moves party on map 22");
    return 0;
fail:
    if (started) M11_GameView_Shutdown(&view);
    fprintf(stderr, "FAIL: DOS floor 0x2e party move fixture stage %d\n", stage);
    return 1;
}
