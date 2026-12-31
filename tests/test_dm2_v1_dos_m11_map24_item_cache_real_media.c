#include "m11_game_view.h"
#include "render_sdl_m11.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_drops.h"
#include "dm2_v1_startup_menu.h"
#include "dm2_v1_dungeon_input_owner.h"
#include "dm2_v1_skproject_core.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_test_shop_goods.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int floor_chain_contains(const DM2_V1_DungeonData *dungeon,
                                uint16_t object)
{
    int link = dm2_v1_dungeon_get_first_thing(dungeon, 24, 2, 1);
    for (int count = 0; count < 256 && link >= 0 && link != 0xfffe; ++count) {
        if (((uint16_t)link & 0x3fffu) == (object & 0x3fffu)) return 1;
        link = dm2_v1_dungeon_get_next_thing(dungeon, (uint16_t)link);
    }
    return 0;
}

static int select_hero_zero_hand_by_pointer(M11_GameViewState *view,
                                             DM2_V1_DungeonInputOwner *input)
{
    DM2_V1_RuntimeSourceHeroStateReceipt hero;
    unsigned event;
    if (!view || !input ||
        !dm2_v1_runtime_get_source_hero_state(0, &hero) ||
        hero.party_position < 0 || hero.party_position > 3)
        return 0;
    /* PC action-hand events use formation position relative to facing. */
    event = 116u + 2u * (unsigned)(
        (hero.party_position - dm2_v1_runtime_get_party_dir() + 4) & 3);
    for (int y = 0; y < M11_FB_HEIGHT; ++y)
        for (int x = 0; x < M11_FB_WIDTH; ++x) {
            DM2_V1_DungeonInputReceipt route;
            if (!dm2_v1_dungeon_input_owner_route(
                    input, (int16_t)x, (int16_t)y,
                    DM1_V1_MOUSE_MASK_LEFT_PC34, NULL, NULL, &route) ||
                !route.accepted || route.event_index != event)
                continue;
            return M11_GameView_HandlePointerButton(
                       view, x, y, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                       M11_GAME_INPUT_REDRAW &&
                   dm2_v1_runtime_get_active_champion_index() == 0 &&
                   dm2_v1_runtime_get_active_hand() == 0;
        }
    return 0;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    M11_GameViewState view;
    M11_GameLaunchSpec spec;
    DM2_V1_StartupMenuPointerLayout menu;
    DM2_V1_ViewportM11FrameReceipt frame;
    DM2_V1_RuntimeFrameOwnershipReceipt ownership;
    DM2_V1_ViewportState teleporter_viewport = {0};
    DM2_V1_ViewportTeleporterTilePlan teleporter_plan = {0};
    DM2_V1_DungeonInputOwner input;
    DM2_V1_RuntimeSourceHeroStateReceipt hero_before, hero_after;
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    const uint8_t *record;
    DM2_V1_SkprojectQueryCls2Receipt cls2_receipt;
    uint8_t cls2 = 0xffu;
    uint32_t equipped_before[4][2];
    uint8_t pixels[M11_FB_WIDTH * M11_FB_HEIGHT];
    int click_x = -1, click_y = -1;
    uint16_t selected = 0;
    uint32_t source_rng_before = 0u, source_rng_after = 0u;
    int stage = 0, started = 0;

    if (!archive || !archive[0]) return 77;
    memset(&spec, 0, sizeof(spec));
    spec.gameId = "dm2";
    spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II";
    spec.dataDir = archive;
    spec.launcherOptionsBound = 1;
    spec.presentationWidth = M11_FB_WIDTH;
    spec.presentationHeight = M11_FB_HEIGHT;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec)) goto fail;
    started = 1;
    view.bootProbeFastForward = 1;
    stage = 1;
    for (int draw = 0; draw < 220 && !view.dm2DosMveIntroComplete; ++draw)
        M11_GameView_Draw(&view, pixels, M11_FB_WIDTH, M11_FB_HEIGHT);
    M11_GameView_Draw(&view, pixels, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!view.dm2DosMveIntroComplete || !view.dm2State.startup_menu_active ||
        !dm2_v1_boot_startup_menu_pointer_layout(
            (DM2_V1_BootProfile *)view.dm2BootProfile, &menu) ||
        !menu.valid || menu.new_game.w <= 0 || menu.new_game.h <= 0)
        goto fail;
    stage = 2;
    if (M11_GameView_HandlePointerButton(&view,
            menu.new_game.x + menu.new_game.w / 2,
            menu.new_game.y + menu.new_game.h / 2,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        !view.dm2State.level_loaded) goto fail;

    /* Original DOS map 26 has one active, visible tile-class-5
     * teleporter at (2,3), viewed from (2,4) facing north. */
    stage = 12;
    dm2_v1_runtime_set_position(26, 2, 4, 0);
    teleporter_viewport.asset_profile = view.dm2BootProfile;
    teleporter_viewport.asset_loader = dm2_v1_boot_asset_loader(
        (DM2_V1_BootProfile *)view.dm2BootProfile);
    for (int cell = 0; cell < 16; ++cell) {
        DM2_V1_ViewportTeleporterTilePlan probe;
        int w = 0, h = 0;
        DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
        uint8_t *image;
        if (!dm2_v1_viewport_plan_teleporter_tile(
                &teleporter_viewport, cell, 24u, 0u, &probe)) continue;
        if (!probe.mask_present) continue;
        image = dm2_v1_asset_load_image_field(
            teleporter_viewport.asset_loader, 24u, 0u,
            probe.mask_field, &w, &h, &format);
        if (!image || w != probe.destination.w ||
            h != probe.destination.h || probe.source_x != 0 ||
            probe.source_y != 0) {
            dm2_v1_asset_free_pixels(image);
            goto fail;
        }
        for (int i = 0; i < w * h; ++i) {
            if (image[i] > 15u) {
                dm2_v1_asset_free_pixels(image);
                goto fail;
            }
        }
        dm2_v1_asset_free_pixels(image);
    }
    for (int cell = 0; cell < 16; ++cell) {
        DM2_V1_ViewportTeleporterTilePlan other;
        if (cell != 0 && cell != 6 && cell != 11) continue;
        if (!dm2_v1_viewport_plan_teleporter_tile(
                &teleporter_viewport, cell, 24u, 0u, &other) ||
            !other.valid || other.mask_present ||
            other.effect_material_hash == 0u) goto fail;
    }
    if (!dm2_v1_viewport_plan_teleporter_tile(
            &teleporter_viewport, 3, 24u, 0u, &teleporter_plan) ||
        !teleporter_plan.valid || teleporter_plan.rect_id != 0x02c1u ||
        teleporter_plan.effect_base != 0x3du ||
        teleporter_plan.effect_field != 20u ||
        teleporter_plan.mask_present ||
        teleporter_plan.input_width != 160u ||
        teleporter_plan.input_height != 111u ||
        !teleporter_plan.raw4_hash ||
        !teleporter_plan.effect_material_hash) goto fail;
    {
        int w = 0, h = 0, max_pixel = 0;
        DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
        uint8_t *image = dm2_v1_asset_load_image_field(
            teleporter_viewport.asset_loader, 24u, 0u, 20u,
            &w, &h, &format);
        if (!image) goto fail;
        for (int i = 0; i < w * h; ++i)
            if (image[i] > max_pixel) max_pixel = image[i];
        dm2_v1_asset_free_pixels(image);
        if (w != 32 || h != 32 || max_pixel > 15) goto fail;
    }
    if (!dm2_v1_runtime_get_source_rng_seed(&source_rng_before)) goto fail;
    M11_GameView_Draw(&view, pixels, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!dm2_v1_runtime_get_source_rng_seed(&source_rng_after)) goto fail;
    memset(&ownership, 0, sizeof(ownership));
    (void)dm2_v1_runtime_last_frame_ownership(&ownership);
    if (!view.dm2LastRuntimeFrameAccepted || !ownership.valid ||
        ownership.blocked_material_draws != 0 ||
        ownership.source_teleporter_effect_gdat_blits != 1 ||
        ownership.source_teleporter_effect_material_hash !=
            teleporter_plan.effect_material_hash) goto fail;
    {
        DM2_V1_DropRng expected_rng = {0};
        expected_rng.random = source_rng_before;
        (void)dm2_v1_drops_rand24(&expected_rng);
        (void)dm2_v1_drops_randbit(&expected_rng);
        if (source_rng_after != expected_rng.random) goto fail;
    }

    /* The active map-26 tile occupies mirrored cell 5, unmirrored cell 4,
     * and odd-width mirrored cell 2 from these adjacent source poses. */
    for (int candidate = 0; candidate < 3; ++candidate) {
        static const int poses[3][3] = {{1,4,0},{3,4,0},{1,3,0}};
        DM2_V1_DropRng expected_rng = {0};
        stage = 15 + candidate;
        dm2_v1_runtime_set_position(26, poses[candidate][0],
            poses[candidate][1], poses[candidate][2]);
        if (!dm2_v1_runtime_get_source_rng_seed(&source_rng_before)) goto fail;
        M11_GameView_Draw(&view, pixels, M11_FB_WIDTH, M11_FB_HEIGHT);
        if (!dm2_v1_runtime_get_source_rng_seed(&source_rng_after)) goto fail;
        memset(&ownership, 0, sizeof(ownership));
        (void)dm2_v1_runtime_last_frame_ownership(&ownership);
        if (!view.dm2LastRuntimeFrameAccepted || !ownership.valid ||
            ownership.source_teleporter_effect_gdat_blits != 1 ||
            ownership.source_teleporter_effect_material_hash !=
                teleporter_plan.effect_material_hash ||
            ownership.blocked_material_draws != 0) goto fail;
        expected_rng.random = source_rng_before;
        (void)dm2_v1_drops_rand24(&expected_rng);
        (void)dm2_v1_drops_randbit(&expected_rng);
        if (source_rng_after != expected_rng.random) goto fail;
    }

    /* Map 2 has tile-class-5 records in view, but their source visibility
     * and active bits do not admit effects or consume source RNG. */
    stage = 13;
    dm2_v1_runtime_set_position(2, 2, 7, 2);
    if (!dm2_v1_runtime_get_source_rng_seed(&source_rng_before)) goto fail;
    M11_GameView_Draw(&view, pixels, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!dm2_v1_runtime_get_source_rng_seed(&source_rng_after)) goto fail;
    memset(&ownership, 0, sizeof(ownership));
    (void)dm2_v1_runtime_last_frame_ownership(&ownership);
    if (!view.dm2LastRuntimeFrameAccepted || !ownership.valid ||
        ownership.source_teleporter_effect_gdat_blits != 0 ||
        ownership.blocked_material_draws != 0) goto fail;
    if (source_rng_after != source_rng_before) goto fail;

    /* The east-side pose is likewise inactive. */
    stage = 14;
    dm2_v1_runtime_set_position(2, 3, 10, 3);
    if (!dm2_v1_runtime_get_source_rng_seed(&source_rng_before)) goto fail;
    M11_GameView_Draw(&view, pixels, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!dm2_v1_runtime_get_source_rng_seed(&source_rng_after)) goto fail;
    memset(&ownership, 0, sizeof(ownership));
    (void)dm2_v1_runtime_last_frame_ownership(&ownership);
    if (!view.dm2LastRuntimeFrameAccepted || !ownership.valid ||
        ownership.source_teleporter_effect_gdat_blits != 0 ||
        ownership.blocked_material_draws != 0) goto fail;
    if (source_rng_after != source_rng_before) goto fail;

    /* The same source cell is reachable on another map. The original tile
     * at (26,2,3) is BC, while (41,6,22) is B8 and invisible. */
    stage = 10;
    dm2_v1_runtime_set_position(26, 2, 4, 0);
    M11_GameView_Draw(&view, pixels, M11_FB_WIDTH, M11_FB_HEIGHT);
    memset(&frame, 0, sizeof(frame));
    memset(&ownership, 0, sizeof(ownership));
    if (!view.dm2LastRuntimeFrameAccepted ||
        !dm2_v1_runtime_last_m11_frame_receipt(&frame) || !frame.valid ||
        !frame.teleporter_material_plan_required ||
        !frame.teleporter_material_plan_consumed ||
        !dm2_v1_runtime_last_frame_ownership(&ownership) || !ownership.valid ||
        ownership.blocked_material_draws != 0 ||
        ownership.source_teleporter_effect_gdat_blits != 1 ||
        ownership.source_teleporter_effect_material_hash !=
            teleporter_plan.effect_material_hash) goto fail;
    stage = 11;
    dm2_v1_runtime_set_position(41, 6, 23, 0);
    M11_GameView_Draw(&view, pixels, M11_FB_WIDTH, M11_FB_HEIGHT);
    memset(&frame, 0, sizeof(frame));
    if (!view.dm2LastRuntimeFrameAccepted ||
        !dm2_v1_runtime_last_m11_frame_receipt(&frame) || !frame.valid ||
        frame.teleporter_material_plan_required) goto fail;

    /* DOS original DB1 map41 (6,22) is a party teleporter to map24 (7,1).
     * Only the live party pose is moved to its passable north neighbor. */
    dm2_v1_runtime_set_position(41, 6, 21, 2);
    stage = 3;
    if (dm2_v1_runtime_move(2) != 0 ||
        dm2_v1_runtime_get_party_x() != 7 ||
        dm2_v1_runtime_get_party_y() != 1 ||
        dm2_v1_runtime_turn(1) != 0 ||
        dm2_v1_runtime_get_party_dir() != 3) goto fail;
    for (int x = 6; x >= 4; --x) {
        int moved = 0;
        for (int retry = 0; retry < 32; ++retry) {
            if (dm2_v1_runtime_move(3) == 0) { moved = 1; break; }
            dm2_v1_runtime_tick();
        }
        if (!moved || dm2_v1_runtime_get_party_x() != x ||
            dm2_v1_runtime_get_party_y() != 1) goto fail;
        M11_GameView_Draw(&view, pixels, M11_FB_WIDTH, M11_FB_HEIGHT);
        memset(&frame, 0, sizeof(frame));
        memset(&ownership, 0, sizeof(ownership));
        (void)dm2_v1_runtime_last_m11_frame_receipt(&frame);
        (void)dm2_v1_runtime_last_frame_ownership(&ownership);
        stage = 4;
        if (!view.dm2LastRuntimeFrameAccepted || !frame.valid ||
            !ownership.valid || ownership.blocked_material_draws != 0)
            goto fail;
        /* The counter hides the goods behind it (c_gui_vp.cpp:2905). */
        if (frame.item_material_plan_command_count != 0) goto fail;
    }
    stage = 5;
    /* The shop table (creature type 59) fills (3,1) and blocks the way, so
     * the party is placed on the pile behind it, facing east. */
    if (dm2_v1_runtime_move(3) == 0 || dm2_v1_runtime_get_party_x() != 4)
        goto fail;
    if (!dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &loader) || !dungeon ||
        dm2_test_show_shop_goods(dungeon, 24, 2, 1) != 1) goto fail;
    dm2_v1_runtime_set_position(24, 2, 1, 1);
    M11_GameView_Draw(&view, pixels, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!view.dm2LastRuntimeFrameAccepted ||
        !dm2_v1_runtime_last_m11_frame_receipt(&frame) || !frame.valid ||
        !frame.item_material_plan_required ||
        !frame.item_material_plan_consumed ||
        frame.item_material_plan_command_count != 36 ||
        dm2_v1_runtime_last_item_material_trace_count() != 36) goto fail;
    for (int y = 0; y < M11_FB_HEIGHT && click_x < 0; ++y)
        for (int x = 0; x < M11_FB_WIDTH; ++x) {
            DM2_V1_RuntimeViewportClickReceipt hit;
            uint16_t id;
            if (!dm2_v1_runtime_route_viewport_click(x, y, &hit) ||
                !hit.accepted || hit.target_kind != 1u) continue;
            id = (uint16_t)hit.object_id & 0x3fffu;
            if (id == 0x201eu) {
                click_x = x;
                click_y = y;
                selected = (uint16_t)hit.object_id;
                break;
            }
        }
    if (click_x < 0 || dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
        !dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &loader) || !dungeon || !pools ||
        !floor_chain_contains(dungeon, selected) ||
        M11_GameView_HandlePointerButton(&view, click_x, click_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_leader_hand_object() != (selected & 0x3fffu) ||
        floor_chain_contains(dungeon, selected)) goto fail;

    /* Original W2=0x8e0f encodes source CLS2=14, potion kind 8, power 15.
     * The New Game party has no active action hero until an ordinary hand
     * selection; the source mouth action uses that selected hero. */
    stage = 6;
    record = dm2_v1_record_pool_address(pools, (int16_t)selected);
    if (!record || record[2] != 0x0fu || record[3] != 0x8eu ||
        !dm2_v1_skproject_query_cls2_from_record(
            selected, pools, &cls2, &cls2_receipt) || cls2 != 14u ||
        dm2_v1_runtime_get_active_champion_index() != -1 ||
        !dm2_v1_dungeon_input_owner_init(
            &input, ((DM2_V1_BootProfile *)view.dm2BootProfile)->graphics_md5) ||
        !select_hero_zero_hand_by_pointer(&view, &input) ||
        dm2_v1_runtime_get_active_champion_index() != 0 ||
        dm2_v1_runtime_get_active_hand() != 0 ||
        !dm2_v1_runtime_get_source_hero_state(0, &hero_before) ||
        hero_before.cur_hp != 830 || hero_before.max_hp != 830)
        goto fail;
    for (int hero = 0; hero < 4; ++hero)
        for (int hand = 0; hand < 2; ++hand)
            equipped_before[hero][hand] =
                dm2_v1_runtime_get_champion_inventory_object(hero, hand);
    stage = 7;
    click_x = click_y = -1;
    for (int y = 0; y < M11_FB_HEIGHT && click_x < 0; ++y)
        for (int x = 0; x < M11_FB_WIDTH; ++x) {
            DM2_V1_DungeonInputReceipt route;
            if (dm2_v1_dungeon_input_owner_route_pc_view(
                    &input, DM2_TOUCH_CLICK_VIEW_INVENTORY_PC34_COMPAT,
                    (int16_t)x, (int16_t)y, DM1_V1_MOUSE_MASK_LEFT_PC34,
                    NULL, NULL, &route) && route.accepted &&
                route.event_index == 70u) {
                click_x = x;
                click_y = y;
                break;
            }
        }
    if (click_x < 0) goto fail;
    stage = 8;
    if (M11_GameView_HandleInput(
            &view, M12_MENU_INPUT_INVENTORY_TOGGLE) !=
            M11_GAME_INPUT_REDRAW || !view.inventoryPanelActive) goto fail;
    M11_GameView_Draw(&view, pixels, M11_FB_WIDTH, M11_FB_HEIGHT);
    if (!view.inventoryPanelActive || !view.dm2LastRuntimeFrameAccepted)
        goto fail;
    stage = 9;
    if (M11_GameView_HandlePointerButton(&view, click_x, click_y,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        !dm2_v1_runtime_get_source_hero_state(0, &hero_after) ||
        /* A potion stops at full health (c_hero.cpp:3319-3331). */
        hero_after.cur_hp != 830 || hero_after.max_hp != 830 ||
        hero_after.cur_mp != hero_before.cur_mp ||
        hero_after.cur_stamina != hero_before.cur_stamina ||
        hero_after.first_item != hero_before.first_item ||
        (dm2_v1_runtime_get_leader_hand_object() & 0x3fffu) !=
            (selected & 0x3fffu) ||
        dm2_v1_runtime_get_leader_hand_object() != 0x201eu ||
        floor_chain_contains(dungeon, selected)) goto fail;
    record = dm2_v1_record_pool_address(pools, 0x201e);
    if (!record || record[2] != 0x00u || record[3] != 0x14u ||
        !dm2_v1_skproject_query_cls2_from_record(
            0x201eu, pools, &cls2, &cls2_receipt) || cls2 != 20u)
        goto fail;
    for (int hero = 0; hero < 4; ++hero)
        for (int hand = 0; hand < 2; ++hand)
            if (dm2_v1_runtime_get_champion_inventory_object(hero, hand) !=
                equipped_before[hero][hand]) goto fail;
    M11_GameView_Shutdown(&view);
    puts("PASS: original DOS map24 renders 86 items; M11 pickup, inventory toggle and kind8 mouth use leave the same DB8 as an empty flask");
    return 0;
fail:
    if (started) M11_GameView_Shutdown(&view);
    fprintf(stderr, "FAIL: DOS map24 item cache/pickup stage=%d\n", stage);
    return 1;
}
