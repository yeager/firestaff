/* Authentic DOS save: lethal poison must defeat an equipped party leader. */
#include "dm2_v1_boot.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_proceed_timers_pc34_compat.h"
#include "dm2_v1_runtime.h"
#include "m11_game_view.h"
#include "dm1_v1_mouse_routes_pc34_compat.h"
#include "render_sdl_m11.h"
#include "dm2_v1_asset_loader.h"
#include "dm2_v1_gdat_door_overlay_m11_command.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The last view stays four seconds before the menu. */
static M11_GameInputResult after_last_view(M11_GameViewState *view)
{
    if (M11_GameView_AdvanceIdleTick(view) != M11_GAME_INPUT_REDRAW ||
        view->dm2DosFatalMenuActive || !view->dm2DosFatalUntilMs)
        return M11_GAME_INPUT_IGNORED;
    view->dm2DosFatalUntilMs = 1u;
    SDL_Delay(2u); /* SDL's clock starts at 0 with the first question. */
    return M11_GameView_AdvanceIdleTick(view);
}

/* Compare the fatal page with its mounted picture and font. */
static int fatal_menu_raster_check(M11_GameViewState *view,
                                   DM2_V1_BootProfile *profile)
{
    const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(profile);
    DM2_V1_QueryGdatSummaryImageReceipt summary;
    DM2_V1_GdatRaw4BlitPlacement placement;
    DM2_V1_InterfaceRect text_rect[4], viewport;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    const uint8_t *font = NULL;
    uint32_t hash = 0;
    uint8_t *pixels = NULL, *frame = NULL;
    int w = 0, h = 0, checked = 0, glyphs = 0, ok = 0;
    const char *labels[3] = {"V1.0", "RESTART GAME", "QUIT GAME"};
    DM2_V1_BootExpandedRectReceipt title;
    const uint16_t ids[3] = {0x1c2u, 0x1cfu, 0x1ceu};
    DM2_V1_InterfacePalette palette;
    if (!loader || !dm2_v1_boot_interface_font_table(profile, &font, &hash) ||
        !dm2_v1_boot_interface_palette(profile, &palette)) goto done;
    if (!dm2_v1_query_gdat_summary_image_receipt(loader, 0x1a, 0x10, 0, &summary) ||
        !summary.accepted) {
        /* The DOS corpus uses the source's flat no-picture menu path. */
        memset(&summary, 0, sizeof(summary));
    } else {
        pixels = dm2_v1_asset_load_image_field(
            loader, 0x1a, 0x10, 0, &w, &h, &format);
        if (!pixels || !dm2_v1_gdat_door_overlay_query_raw4_blit_placement(
                loader, 4, w, h, &placement)) goto done;
    }
    for (int i = 0; i < 3; ++i)
        if (!dm2_v1_boot_query_blit_rect_for_dimensions(profile, ids[i],
                (int)strlen(labels[i]) * 6 - 1, 5, &text_rect[i])) {
            fprintf(stderr, "fatal text rect unavailable %d\n", i);
            goto done;
        } else ++text_rect[i].h; /* The tail of the Q is a sixth row. */
    /* "THE END" lies in the space above the buttons. */
    if (!dm2_v1_boot_query_expanded_rect_receipt(profile, 0x1d7u, &title) ||
        !title.valid) goto done;
    text_rect[3].x = title.rect.x;
    text_rect[3].y = title.rect.y;
    text_rect[3].w = title.rect.w;
    text_rect[3].h = title.rect.h;
    if (!dm2_v1_boot_query_blit_rect_for_dimensions(profile, 5u, 224, 136,
                                                     &viewport) ||
        viewport.x < 0 || viewport.y < 0 ||
        viewport.x + 224 > M11_FB_WIDTH ||
        viewport.y + 136 > M11_FB_HEIGHT) goto done;
    frame = calloc(M11_FB_BYTES, 1u);
    if (!frame) goto done;
    M11_GameView_Draw(view, frame, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!pixels) {
        int origin = viewport.y * M11_FB_WIDTH + viewport.x;
        if (frame[0] != 0u || frame[origin] != palette.palette16[1] ||
            frame[origin + 10 * M11_FB_WIDTH + 10] != palette.palette16[5]) {
            fprintf(stderr, "fatal flat mismatch %u/%u %u/%u\n",
                frame[origin], palette.palette16[1],
                frame[origin + 10 * M11_FB_WIDTH + 10],
                palette.palette16[5]);
            goto done;
        }
        /* Two choice boxes, rectangles 0x1c8 and 0x1c9, in the border's
         * colour (SKULLWIN c_0aaf.cpp:174-198), and an unbroken border. */
        if (frame[origin + 105 * M11_FB_WIDTH + 17] != palette.palette16[1] ||
            frame[origin + 68 * M11_FB_WIDTH + 17] != palette.palette16[1] ||
            frame[origin + 95 * M11_FB_WIDTH + 17] != palette.palette16[5] ||
            frame[origin + 133 * M11_FB_WIDTH + 112] != palette.palette16[1]) {
            fprintf(stderr, "fatal choice boxes missing\n");
            goto done;
        }
        checked = 101;
    }
    for (int y = 0; pixels && y < placement.destination.h; ++y)
        for (int x = 0; x < placement.destination.w; ++x) {
            int dx = viewport.x + placement.destination.x + x;
            int dy = viewport.y + placement.destination.y + y;
            int in_text = 0;
            uint8_t index = pixels[(placement.source_y + y) * w +
                                   placement.source_x + x];
            for (int i = 0; i < 4; ++i)
                if (dx - viewport.x >= text_rect[i].x &&
                    dy - viewport.y >= text_rect[i].y &&
                    dx - viewport.x < text_rect[i].x + text_rect[i].w &&
                    dy - viewport.y < text_rect[i].y + text_rect[i].h) in_text = 1;
            if (in_text || dx < 0 || dy < 0 ||
                dx >= M11_FB_WIDTH || dy >= M11_FB_HEIGHT) continue;
            if (index >= 16u || frame[dy * M11_FB_WIDTH + dx] !=
                    summary.palette16[index]) {
                fprintf(stderr, "fatal background mismatch at %d,%d expected=%u actual=%u\n",
                        dx, dy, index < 16u ? summary.palette16[index] : 255u,
                        frame[dy * M11_FB_WIDTH + dx]);
                goto done;
            }
            ++checked;
        }
    for (int i = 0; i < 3; ++i)
        for (size_t c = 0; labels[i][c]; ++c)
            for (int row = 0; row < 5; ++row)
                for (int col = 0; col < 5; ++col) {
                    int x = viewport.x + text_rect[i].x + (int)c * 6 + col;
                    int y = viewport.y + text_rect[i].y + text_rect[i].h - 6 + row;
                    if (!(font[row * 128 + (unsigned char)labels[i][c]] &
                          (0x10u >> col)) || x < 0 || y < 0 ||
                        x >= M11_FB_WIDTH || y >= M11_FB_HEIGHT) continue;
                    if (frame[y * M11_FB_WIDTH + x] !=
                        palette.palette16[i == 0 ? 12 : 11]) goto done;
                    ++glyphs;
                }
    ok = checked > 100 && glyphs > 20;
    if (!ok) fprintf(stderr, "fatal raster checked=%d glyphs=%d\n", checked, glyphs);
done:
    dm2_v1_asset_free_pixels(pixels);
    free(frame);
    return ok;
}

int main(void)
{
    static const uint8_t drop_order[30] = {
        5, 4, 9, 8, 7, 12, 6, 11, 3, 13, 14, 15, 16, 17, 18, 19,
        20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 10, 2, 0, 1
    };
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_SourceTimer timer;
    DM2_V1_RuntimeSourceHeroStateReceipt defeated, survivor, new_leader;
    DM2_V1_RuntimeDefeatReceipt receipt;
    const DM2_V1_DungeonData *dungeon;
    uint8_t expected_slots[30];
    uint16_t expected_records[30];
    int expected_count = 0;
    char save[1024];
    int source_party_map;
    int hero_position;
    int surviving_hero = -1;
    int leader_after;
    int stage = 0;
    int result = 1;

    if (!archive || !*archive) return 77;
    if (snprintf(save, sizeof(save), "%s::data/sksave2.bak", archive) >=
            (int)sizeof(save) ||
        !dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !launch.profile ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, save)) goto done;
    stage = 1;
    {
        DM2_V1_SourceMenuPlan plan;
        if (!dm2_v1_boot_source_menu_plan(launch.profile, 0x10u, &plan) ||
            plan.count != 2u || plan.code[0] != 0u || plan.code[1] != 1u)
            goto done;
        if (strcmp(plan.text[0], "RESTART GAME") ||
            strcmp(plan.text[1], "QUIT GAME")) goto done;
    }
    candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
        launch.profile->game_load_runtime_session_candidate;
    if (!candidate || candidate->party.heros_in_party < 2 ||
        candidate->party.hero[0].curHP <= 0 ||
        (uint16_t)candidate->party.hero[0].item[0] != 0x2000u)
        goto done;
    for (int i = 1; i < candidate->party.heros_in_party; ++i) {
        if (candidate->party.hero[i].curHP > 0) {
            surviving_hero = i;
            break;
        }
    }
    if (surviving_hero < 0) goto done;
    stage = 2;
    hero_position = candidate->party.hero[0].partypos;
    for (int step = 0; step < 30; ++step) {
        int slot = drop_order[step];
        uint16_t item = (uint16_t)candidate->party.hero[0].item[slot];
        if (item == 0xffffu) continue;
        expected_slots[expected_count] = (uint8_t)slot;
        expected_records[expected_count++] = (uint16_t)(
            (item & 0x3fffu) | ((hero_position & 3) << 14));
    }
    if (expected_count < 1) goto done;

    /* Only the private in-memory save candidate changes. The equipped
     * DB8 object and all other original-media records remain intact. */
    candidate->party.hero[0].curHP = 1;
    candidate->party.hero[0].poisoned = 1;
    candidate->party.hero[0].poison = 64;
    /* PROCESS_POISON excludes the one-based v1e0288 champion. Select a
     * different authenticated party member for this private fixture. */
    candidate->source_next_champion_number = (int16_t)(surviving_hero + 1);
    source_party_map = candidate->source_party_map;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile)) goto done;
    stage = 3;
    if (dm2_v1_runtime_get_source_leader_champion_index() != 0 &&
        !dm2_v1_runtime_select_leader_at_position(
            (hero_position - dm2_v1_runtime_get_party_dir()) & 3))
        goto done;
    if (dm2_v1_runtime_get_source_leader_champion_index() != 0 ||
        dm2_v1_runtime_get_champion_inventory_object(0u, 0u) != 0x2000u ||
        !dm2_v1_runtime_get_source_hero_state(0u, &defeated) ||
        defeated.cur_hp != 1)
        goto done;
    stage = 4;
    memset(&timer, 0, sizeof(timer));
    timer.ticks_and_map = (uint32_t)(dm2_v1_runtime_get_tick_count() + 1) |
        ((uint32_t)(uint8_t)source_party_map << 24);
    timer.type = DM2_V1_TIMER_POISON;
    timer.actor = 0u;
    timer.value_a = 64;
    if (dm2_v1_runtime_enqueue_source_timer(&timer, 9u) !=
        DM2_V1_SOURCE_TIMER_OK) goto done;
    stage = 5;
    dm2_v1_runtime_tick();
    if (!dm2_v1_runtime_get_source_hero_state(0u, &defeated) ||
        !dm2_v1_runtime_get_source_hero_state((uint8_t)surviving_hero, &survivor))
        goto done;
    stage = 6;
    leader_after = dm2_v1_runtime_get_source_leader_champion_index();
    if (defeated.cur_hp != 0 ||
        dm2_v1_runtime_get_champion_inventory_object(0u, 0u) != 0u ||
        leader_after <= 0 ||
        !dm2_v1_runtime_get_source_hero_state((uint8_t)leader_after, &new_leader) ||
        new_leader.cur_hp <= 0 ||
        survivor.cur_hp <= 0) {
        fprintf(stderr,
                "FAIL: lethal defeat left HP=%d item=0x%04x leader=%d survivor_HP=%d\n",
                defeated.cur_hp,
                (unsigned)dm2_v1_runtime_get_champion_inventory_object(0u, 0u),
                leader_after,
                survivor.cur_hp);
        goto done;
    }
    stage = 7;
    dungeon = (const DM2_V1_DungeonData *)launch.profile->dungeon_data;
    if (!dungeon ||
        !dm2_v1_runtime_last_defeat_receipt(&receipt) ||
        !receipt.valid || receipt.hero_index != 0u ||
        receipt.drop_count != expected_count ||
        receipt.map != source_party_map ||
        receipt.leader_before != 0 || receipt.leader_after != leader_after ||
        receipt.all_dead ||
        ((receipt.death_record >> 10) & 0x0fu) != 10u ||
        ((receipt.death_record >> 14) & 3u) != (unsigned)hero_position ||
        memcmp(receipt.drop_slots, expected_slots,
               (size_t)expected_count) != 0 ||
        memcmp(receipt.drop_records, expected_records,
               (size_t)expected_count * sizeof(expected_records[0])) != 0)
        goto done;
    for (int i = 0; i < expected_count; ++i) {
        const uint8_t *record = dm2_v1_dungeon_get_thing_record(
            dungeon, expected_records[i], NULL, NULL, NULL);
        uint16_t next = (uint16_t)(i + 1 < expected_count
            ? expected_records[i + 1] : receipt.death_record);
        if (!record || dm2_v1_dungeon_read_record_u16(dungeon, record) != next)
            goto done;
    }
    {
        const uint8_t *bones = dm2_v1_dungeon_get_thing_record(
            dungeon, receipt.death_record, NULL, NULL, NULL);
        if (!bones ||
            dm2_v1_dungeon_read_record_u16(dungeon, bones) != 0xfffeu ||
            (dm2_v1_dungeon_read_record_u16(dungeon, bones + 2) & 0xc080u) !=
                0x0080u)
            goto done;
    }
    dm2_v1_boot_startup_launch_cleanup(&launch);
    memset(&launch, 0, sizeof(launch));
    stage = 8;
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !launch.profile ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, save)) goto done;
    candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
        launch.profile->game_load_runtime_session_candidate;
    if (!candidate || candidate->party.heros_in_party < 2 ||
        (uint16_t)candidate->party.hero[0].item[0] != 0x2000u)
        goto done;
    candidate->party.hero[0].curHP = 1;
    candidate->party.hero[0].poisoned = 1;
    candidate->party.hero[0].poison = 64;
    candidate->source_next_champion_number = (int16_t)(surviving_hero + 1);
    {
        DM2_V1_RecordPool *pool = &candidate->record_pools.pools[10];
        int exhausted = 0;
        if (!pool->bytes || pool->record_size < 4) goto done;
        for (int i = 0; i < pool->record_count; ++i) {
            uint8_t *record = pool->bytes + (size_t)i * pool->record_size;
            if (record[0] != 0xffu || record[1] != 0xffu) continue;
            if (candidate->record_pools.source_words_big_endian) {
                record[0] = 0xffu; record[1] = 0xfeu;
            } else {
                record[0] = 0xfeu; record[1] = 0xffu;
            }
            ++exhausted;
        }
        if (exhausted < 1) goto done;
    }
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile)) goto done;
    stage = 9;
    if (dm2_v1_runtime_get_source_leader_champion_index() != 0 &&
        !dm2_v1_runtime_select_leader_at_position(
            (hero_position - dm2_v1_runtime_get_party_dir()) & 3))
        goto done;
    dungeon = (const DM2_V1_DungeonData *)launch.profile->dungeon_data;
    if (!dungeon || !dungeon->raw_data || dungeon->raw_size <= 0) goto done;
    {
        memset(&timer, 0, sizeof(timer));
        timer.ticks_and_map = (uint32_t)(dm2_v1_runtime_get_tick_count() + 1) |
            ((uint32_t)(uint8_t)source_party_map << 24);
        timer.type = DM2_V1_TIMER_POISON;
        timer.actor = 0u;
        timer.value_a = 64;
        if (dm2_v1_runtime_enqueue_source_timer(&timer, 9u) !=
            DM2_V1_SOURCE_TIMER_OK) goto done;
        dm2_v1_runtime_tick();
        if (!dm2_v1_runtime_get_source_hero_state(0u, &defeated) ||
            defeated.cur_hp != 0 ||
            dm2_v1_runtime_get_champion_inventory_object(0u, 0u) == 0x2000u ||
            dm2_v1_runtime_get_source_leader_champion_index() == 0 ||
            !dm2_v1_runtime_last_defeat_receipt(&receipt) ||
            /* With no free record the recycler gives one from another
             * level (c_record.cpp:544-1074), so the bones do appear. */
            (receipt.death_record & 0x3c00u) != 0x2800u) goto done;
    }
    dm2_v1_boot_startup_launch_cleanup(&launch);
    memset(&launch, 0, sizeof(launch));
    stage = 10;
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !launch.profile ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, save)) goto done;
    candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
        launch.profile->game_load_runtime_session_candidate;
    if (!candidate || candidate->party.heros_in_party < 2 ||
        (uint16_t)candidate->party.hero[0].item[0] != 0x2000u)
        goto done;
    candidate->party.hero[0].curHP = 1;
    candidate->party.hero[0].poisoned = 1;
    candidate->party.hero[0].poison = 64;
    candidate->source_next_champion_number = (int16_t)(surviving_hero + 1);
    for (int i = 1; i < candidate->party.heros_in_party; ++i)
        candidate->party.hero[i].curHP = 0;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile)) goto done;
    stage = 11;
    if (dm2_v1_runtime_get_source_leader_champion_index() != 0 &&
        !dm2_v1_runtime_select_leader_at_position(
            (hero_position - dm2_v1_runtime_get_party_dir()) & 3))
        goto done;
    memset(&timer, 0, sizeof(timer));
    timer.ticks_and_map = (uint32_t)(dm2_v1_runtime_get_tick_count() + 1) |
        ((uint32_t)(uint8_t)source_party_map << 24);
    timer.type = DM2_V1_TIMER_POISON;
    timer.actor = 0u;
    timer.value_a = 64;
    if (dm2_v1_runtime_enqueue_source_timer(&timer, 9u) !=
        DM2_V1_SOURCE_TIMER_OK) goto done;
    dm2_v1_runtime_tick();
    if (!dm2_v1_runtime_all_heroes_defeated() ||
        dm2_v1_runtime_get_source_leader_champion_index() != -1 ||
        !dm2_v1_runtime_last_defeat_receipt(&receipt) ||
        !receipt.all_dead || receipt.leader_after != -1 ||
        !dm2_v1_runtime_get_source_hero_state(0u, &defeated) ||
        defeated.cur_hp != 0) goto done;
    {
        int tick = dm2_v1_runtime_get_tick_count();
        M11_GameViewState view;
        DM2_V1_InterfaceRect viewport, quit;
        M11_GameView_Init(&view);
        view.sourceKind = M11_GAME_SOURCE_DM2_BOOT;
        view.dm2BootProfile = launch.profile;
        view.active = 1;
        view.dm2State.startup_menu_active = 0;
        snprintf(view.dm2State.startup_save_root,
                 sizeof(view.dm2State.startup_save_root), "%s", archive);
        if (M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP) !=
                M11_GAME_INPUT_IGNORED ||
            after_last_view(&view) != M11_GAME_INPUT_REDRAW || view.dm2DosFatalMenuActive != 1 ||
            !fatal_menu_raster_check(&view, launch.profile) ||
            M11_GameView_HandlePointerButton(&view, 0, 0,
                DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_IGNORED ||
            M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT) !=
                M11_GAME_INPUT_RETURN_TO_MENU || view.dm2DosFatalMenuActive ||
            after_last_view(&view) != M11_GAME_INPUT_REDRAW ||
            view.dm2DosFatalMenuActive != 1 ||
            M11_GameView_HandleInput(&view, M12_MENU_INPUT_DOWN) !=
                M11_GAME_INPUT_REDRAW || view.dialogSelectedChoice != 2 ||
            !dm2_v1_boot_query_blit_rect_for_dimensions(
                launch.profile, 5u, 224, 136, &viewport) ||
            !dm2_v1_boot_query_blit_rect_for_dimensions(
                launch.profile, 0x1ceu, 9 * 6, 5, &quit) ||
            M11_GameView_HandlePointerButton(&view,
                viewport.x + quit.x + quit.w / 2,
                viewport.y + quit.y + quit.h / 2, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
                M11_GAME_INPUT_RETURN_TO_MENU ||
            M11_GameView_HandleInput(&view, M12_MENU_INPUT_BACK) !=
                M11_GAME_INPUT_RETURN_TO_MENU) goto done;
        dm2_v1_runtime_tick();
        if (dm2_v1_runtime_get_tick_count() != tick) goto done;
        stage = 12;
        /* The fixture entered through the source slot 2 load. Restart
         * reuses that slot without showing the selector again. */
        view.dm2DosLastSaveSlotPlusOne = 3;
        if (after_last_view(&view) != M11_GAME_INPUT_REDRAW ||
            M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT) !=
                M11_GAME_INPUT_REDRAW || view.dm2DosFatalMenuActive != 0)
            goto done;
        /* The loaded game is on the screen again, not a black frame. */
        {
            static uint8_t page[320 * 200];
            DM2_V1_BootRuntimeRenderReceipt drawn;
            int lit = 0;
            if (!dm2_v1_boot_runtime_render_frame(launch.profile, page, 320,
                    320, 200, NULL, NULL, &drawn) || drawn.render_result != 0)
                goto done;
            for (int i = 0; i < 320 * 200; ++i) lit += page[i] != 0;
            if (lit < 10000) goto done;
        }
    }
    stage = 12;
    if (dm2_v1_runtime_all_heroes_defeated() ||
        !dm2_v1_runtime_get_source_hero_state(0u, &defeated) ||
        defeated.cur_hp <= 0) goto done;
    /* A wound accumulated by a private GAME_LOAD callback must survive
     * the owner transfer and be processed on the next live tick. */
    dm2_v1_boot_startup_launch_cleanup(&launch);
    memset(&launch, 0, sizeof(launch));
    stage = 13;
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !launch.profile ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, save)) goto done;
    candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
        launch.profile->game_load_runtime_session_candidate;
    if (!candidate || candidate->party.hero[0].curHP <= 2) goto done;
    {
        int hp = candidate->party.hero[0].curHP;
        int displayed = candidate->party.hero[0].damagesuffered;
        candidate->source_pending_hero_damage[0] = 2;
        if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
            !dm2_v1_runtime_get_source_hero_state(0u, &defeated) ||
            defeated.cur_hp != hp || defeated.damage_suffered != displayed)
            goto done;
        dm2_v1_runtime_tick();
        if (!dm2_v1_runtime_get_source_hero_state(0u, &defeated) ||
            defeated.cur_hp != hp - 2 || defeated.damage_suffered != 2)
            goto done;
    }
    dm2_v1_boot_startup_launch_cleanup(&launch);
    memset(&launch, 0, sizeof(launch));
    stage = 14;
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !launch.profile ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, save)) goto done;
    candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
        launch.profile->game_load_runtime_session_candidate;
    if (!candidate || candidate->party.heros_in_party < 2) goto done;
    {
        int displayed = candidate->party.hero[0].damagesuffered;
        candidate->party.hero[0].curHP = 0;
        candidate->source_pending_hero_damage[0] = 2;
        candidate->source_next_champion_number = (int16_t)(surviving_hero + 1);
        if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
            !dm2_v1_runtime_get_source_hero_state(0u, &defeated) ||
            defeated.cur_hp != 0 || defeated.pending_damage != 2)
            goto done;
        dm2_v1_runtime_tick();
        if (!dm2_v1_runtime_get_source_hero_state(0u, &defeated) ||
            defeated.cur_hp != 0 || defeated.pending_damage != 0 ||
            defeated.damage_suffered != displayed ||
            dm2_v1_runtime_all_heroes_defeated()) goto done;
    }
    puts("PASS: authentic DOS defeat drop, bones, leader, all-dead, and rollback");
    result = 0;
done:
    if (result != 0) fprintf(stderr, "FAIL: stage %d\n", stage);
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return result;
}
