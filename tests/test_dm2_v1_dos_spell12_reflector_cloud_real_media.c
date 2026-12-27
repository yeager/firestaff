/* Authentic DOS SKSAVE1 Spell Reflector cloud cast. */
#include "m11_game_view.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_spell.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_game.h"
#include "dm2_v1_record_pool_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int cast_cloud(int hero, DM2_V1_RuntimeSpellCastReceipt *receipt)
{
    const uint8_t runes[] = {DM2_RUNE_YA, DM2_RUNE_ZO,
                             DM2_RUNE_BRO, DM2_RUNE_ROS};
    int hand = dm2_v1_runtime_activate_action_hand(hero, 0) ? 0 :
        (dm2_v1_runtime_activate_action_hand(hero, 1) ? 1 : -1);
    if (hand < 0) return 0;
    if (!dm2_v1_runtime_set_spell_runes(hero, runes, 4) ||
        !dm2_v1_runtime_cast_spell_player(hero, hand, receipt)) return 0;
    return
        receipt->valid && receipt->applied && receipt->cast.cast_success &&
        receipt->cast.spell_index == 12 &&
        receipt->cast.timer_kind == DM2_V1_SPELL_TIMER_CLOUD &&
        receipt->timer_enqueued &&
        receipt->timer_ticket != 0u && receipt->mana_after < receipt->mana_before;
}

static int live_cloud_at_party_tile(const M11_GameViewState *view)
{
    const DM2_V1_BootProfile *profile;
    const DM2_V1_GameState *game;
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    int16_t handle;
    if (!view || !(profile = (const DM2_V1_BootProfile *)view->dm2BootProfile) ||
        !(game = (const DM2_V1_GameState *)profile->dm2_state) ||
        !dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &loader) || !dungeon || !pools || !loader)
        return 0;
    handle = (int16_t)dm2_v1_dungeon_get_first_thing(dungeon,
        game->current_level, dm2_v1_runtime_get_party_x(),
        dm2_v1_runtime_get_party_y());
    for (int count = 0; count < 256 && handle != (int16_t)0xfffe &&
         handle != (int16_t)0xffff; ++count) {
        int16_t next;
        const uint8_t *record = dm2_v1_record_pool_address(pools, handle);
        if (!record || !dm2_v1_record_pool_next_link(pools, handle, &next))
            return 0;
        if (dm2_v1_record_handle_pool(handle) == 15 &&
            record[2] == 0x8eu && record[3] == 0x0eu)
            return 1;
        handle = next;
    }
    return 0;
}

/* Exercise overdue source scheduling with a separate in-memory cloud fixture.
 * The retail cast supplies the allocated DB15 record and tile chain. */
static int check_overdue_cloud(const M11_GameViewState *view)
{
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    DM2_V1_SourceTimer timers[DM2_V1_SOURCE_TIMER_MAX], probe;
    uint16_t indices[DM2_V1_SOURCE_TIMER_MAX];
    DM2_V1_ProceedTimersReceipt receipt;
    size_t count;
    uint8_t *record;
    if (!view || !dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &loader) || !dungeon || !pools || !loader)
        return 0;
    count = dm2_v1_runtime_copy_source_timers(timers, indices,
                                              DM2_V1_SOURCE_TIMER_MAX);
    for (size_t i = 0; i < count; ++i) {
        const uint8_t *candidate;
        if (timers[i].type != DM2_V1_TIMER_PROCESS_CLOUD ||
            dm2_v1_record_handle_pool(timers[i].value_b) != 15)
            continue;
        candidate = dm2_v1_record_pool_address(pools, timers[i].value_b);
        if (!candidate || candidate[2] != 0x8e || candidate[3] != 0x0e)
            continue;
        record = (uint8_t *)(uintptr_t)candidate;
        /* Source subtype 0x28 decays by 0x28 on each dispatch. */
        record[2] = 0x28;
        record[3] = 0x60;
        probe = timers[i];
        probe.ticks_and_map = (probe.ticks_and_map & ~DM2_V1_SOURCE_TIMER_TICK_MASK) |
            (((uint32_t)dm2_v1_runtime_get_tick_count() - 2u) &
             DM2_V1_SOURCE_TIMER_TICK_MASK);
        if (dm2_v1_runtime_allocate_source_timer(&probe, NULL) !=
            DM2_V1_SOURCE_TIMER_OK) return 0;
        dm2_v1_runtime_tick();
        return dm2_v1_runtime_last_proceed_timers_receipt(&receipt) &&
            receipt.type_dispatched_tally[DM2_V1_TIMER_PROCESS_CLOUD] == 3 &&
            receipt.type_rejected_tally[DM2_V1_TIMER_PROCESS_CLOUD] == 0;
    }
    return 0;
}

int main(int argc, char **argv)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    char save_path[1024];
    M11_GameViewState view;
    M11_GameLaunchSpec spec;
    DM2_V1_RuntimeSpellCastReceipt receipt;
    int casting_hero = -1;

    if (!archive || !archive[0]) {
        puts("SKIP: FIRESTAFF_DM2_DOS_ARCHIVE is not set");
        return 77;
    }
    if (snprintf(save_path, sizeof(save_path), "%s::data/sksave1.dat", archive) >=
        (int)sizeof(save_path)) return 1;
    memset(&view, 0, sizeof(view));
    memset(&spec, 0, sizeof(spec));
    spec.title = "Dungeon Master II PC-DOS SKSave";
    spec.gameId = "dm2";
    spec.dataDir = archive;
    spec.savePath = save_path;
    spec.sourceId = "dos-sksave-real";
    spec.presentationWidth = 320;
    spec.presentationHeight = 200;
    spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.launcherOptionsBound = 1;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec) || !view.dm2BootProfile ||
        !view.dm2State.level_loaded) {
        fputs("FAIL: authentic DOS SKSAVE1 did not load\n", stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    memset(&receipt, 0, sizeof(receipt));
    if (argc == 2 && strcmp(argv[1], "--overdue-cloud") == 0)
        for (int tick = 0; tick < 5; ++tick) dm2_v1_runtime_tick();
    for (int hero = 0; hero < DM2_MAX_HEROES; ++hero) {
        DM2_V1_RuntimeSourceHeroStateReceipt state;
        if (dm2_v1_runtime_get_source_hero_state((uint8_t)hero, &state) &&
            state.cur_hp > 0 && cast_cloud(hero, &receipt)) {
            casting_hero = hero;
            break;
        }
    }
    if (casting_hero < 0) goto failed;
    if (!live_cloud_at_party_tile(&view)) {
        fprintf(stderr, "FAIL: admitted Spell Reflector left no live DB15 cloud at party tile (hero=%d)\n",
                casting_hero);
        goto failed;
    }
    if (argc == 2 && strcmp(argv[1], "--overdue-cloud") == 0) {
        int ok = check_overdue_cloud(&view);
        M11_GameView_Shutdown(&view);
        puts(ok ? "PASS: overdue cloud catch-up" : "FAIL: overdue cloud catch-up");
        return ok ? 0 : 1;
    }
    {
        int strength = receipt.cast.cast_power;
        int ticks;
        if (strength < 2) strength = 2;
        if (strength > 255) strength = 255;
        ticks = strength / 2;
        for (int tick = 1; tick < ticks; ++tick) {
            dm2_v1_runtime_tick();
            if (!live_cloud_at_party_tile(&view)) {
                fputs("FAIL: Spell Reflector cloud expired before its source timer\n", stderr);
                goto failed;
            }
        }
        dm2_v1_runtime_tick();
        {
            DM2_V1_ProceedTimersReceipt timers;
            if (!dm2_v1_runtime_last_proceed_timers_receipt(&timers) ||
                timers.type_dispatched_tally[DM2_V1_TIMER_PROCESS_CLOUD] != 1 ||
                timers.type_rejected_tally[DM2_V1_TIMER_PROCESS_CLOUD] != 0) {
                fputs("FAIL: Spell Reflector expiry timer was not dispatched\n", stderr);
                goto failed;
            }
        }
        if (live_cloud_at_party_tile(&view)) {
            fputs("FAIL: Spell Reflector cloud survived its source expiry timer\n", stderr);
            goto failed;
        }
    }
    /* SKWINDOS/dm2bye.cpp:628-629 requests sound before appending the
     * cloud; a missing sound entry does not cancel the cloud. */
    printf("PASS: DOS Spell Reflector DB15 cloud and source expiry timer for retail hero %d\n",
           casting_hero);
    M11_GameView_Shutdown(&view);
    return 0;
failed:
    fputs("FAIL: DOS Spell Reflector cloud transaction was not admitted\n", stderr);
    M11_GameView_Shutdown(&view);
    return 1;
}
