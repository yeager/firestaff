/* Authentic Atari ST CSB F0349 held-food route.
 *
 * ReDMCSB PANEL.C F0349 runs four C205/C206 frames, with eight source VBlank
 * waits after each frame, then requests one C08 swallow and redraws F0292.
 * This test resumes the authenticated Atari Utility MINI.DAT and uses one
 * original map-linked food Thing as a controlled handoff into the ordinary
 * C232 mouth pointer route. It does not claim natural pickup parity.
 */
#include "m11_game_view.h"
#include "asset_loader_m11.h"
#include "csb_v1_boot.h"
#include "csb_v1_csbwin_layout_0232.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "csb_v1_dungeon_world_pc34_compat.h"
#include "csb_v1_runtime_pc34_compat.h"
#include "dm1_v1_graphic_ids_pc34_compat.h"
#include "render_sdl_m11.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(condition, message) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL: %s\n", (message)); \
        ++failures; \
    } \
} while (0)

static const int food_amounts[8] = {500, 600, 650, 820, 550, 350, 990, 1400};

static uint16_t find_original_map_food(
    const CSB_V1_RuntimeProfile *runtime, int *out_icon,
    int *out_level, int *out_x, int *out_y)
{
    const CSB_V1_DungeonData *dungeon = runtime ? runtime->dungeon_handle : NULL;
    int level;

    if (out_icon) *out_icon = -1;
    if (out_level) *out_level = -1;
    if (out_x) *out_x = -1;
    if (out_y) *out_y = -1;
    if (!runtime || !dungeon) return THING_NONE;

    for (level = 0; level < dungeon->level_count; ++level) {
        const int width = dungeon->level_widths[level];
        const int height = dungeon->level_heights[level];
        int y;
        if (width <= 0 || height <= 0) continue;
        for (y = 0; y < height; ++y) {
            int x;
            for (x = 0; x < width; ++x) {
                int cursor = csb_v1_dungeon_get_first_thing(
                    dungeon, level, x, y);
                int guard = 0;
                while (cursor >= 0 && cursor != THING_NONE &&
                       cursor != THING_ENDOFLIST && guard++ < 256) {
                    const uint16_t thing = (uint16_t)cursor;
                    int type = -1;
                    int size = 0;
                    const uint8_t *record = csb_v1_dungeon_get_thing_record(
                        dungeon, thing, &type, NULL, &size);
                    const int icon = csb_v1_runtime_object_icon_index(
                        runtime, thing);
                    if (record && type == THING_TYPE_JUNK && size >= 4 &&
                        icon >= 168 && icon <= 175 &&
                        (csb_v1_runtime_object_allowed_slots(runtime, thing) &
                         0x0001u) != 0u &&
                        csb_v1_runtime_get_object_weight_pc34_compat(
                            runtime, thing) > 0) {
                        if (out_icon) *out_icon = icon;
                        if (out_level) *out_level = level;
                        if (out_x) *out_x = x;
                        if (out_y) *out_y = y;
                        return thing;
                    }
                    cursor = csb_v1_dungeon_f0159_get_next_thing_pc34(
                        dungeon, thing);
                }
            }
        }
    }
    return THING_NONE;
}

static int draw_and_check_source_frame(
    M11_GameViewState *view, int icon, unsigned char *neutral,
    unsigned char *frame)
{
    DM1_V1_ObjectIconSourceZonePc34 zone;
    const M11_AssetSlot *atlas;
    const int saved_icon = view->v1MouthVisualIconIndex;
    int changed_in_icon = 0;
    int changed_outside = 0;
    int matches_source = 1;
    int y;

    memset(&zone, 0, sizeof(zone));
    if (!dm1_v1_object_icon_source_zone_pc34(icon, &zone) ||
        zone.w != 16 || zone.h != 16) return 0;

    view->v1MouthVisualIconIndex = 0;
    M11_GameView_Draw(view, neutral, 320, 200);
    view->v1MouthVisualIconIndex = icon;
    M11_GameView_Draw(view, frame, 320, 200);
    view->v1MouthVisualIconIndex = saved_icon;

    atlas = M11_AssetLoader_Load(&view->assetLoader,
                                 (unsigned int)zone.graphic_index);
    if (!atlas || !atlas->loaded || !atlas->pixels ||
        zone.x < 0 || zone.y < 0 || zone.x + 16 > (int)atlas->width ||
        zone.y + 16 > (int)atlas->height) return 0;

    for (y = 0; y < 200; ++y) {
        int x;
        for (x = 0; x < 320; ++x) {
            const size_t pixel = (size_t)y * 320u + (size_t)x;
            if (neutral[pixel] != frame[pixel]) {
                if (x >= 56 && x < 72 && y >= 46 && y < 62)
                    ++changed_in_icon;
                else
                    ++changed_outside;
            }
        }
    }
    for (y = 0; y < 16; ++y) {
        int x;
        for (x = 0; x < 16; ++x) {
            const unsigned char expected = (unsigned char)(atlas->pixels[
                (size_t)(zone.y + y) * atlas->width + (size_t)(zone.x + x)] &
                M11_FB_INDEX_MASK);
            if (frame[(size_t)(46 + y) * 320u + (size_t)(56 + x)] !=
                expected) matches_source = 0;
        }
    }
    return changed_in_icon > 0 && changed_outside == 0 && matches_source;
}

static int run_atari_f0349(const char *data_dir, const char *mini_path)
{
    M11_GameLaunchSpec spec;
    M11_GameViewState view;
    CSB_V1_BootProfile *profile;
    CSB_V1_RuntimeProfile *runtime;
    CSB_V1_CSBWinLayout0232 layout;
    CSB_V1_DungeonData *dungeon;
    CSB_V1_Champion *leader;
    CSB_V1_Champion *consumer;
    const uint8_t *food_record;
    unsigned char neutral[320 * 200];
    unsigned char frame[320 * 200];
    uint16_t food_thing;
    int food_icon = -1;
    int food_level = -1, food_x = -1, food_y = -1;
    int consumer_index = -1;
    int champion_index;
    int consumer_is_synthetic = 0;
    int weight;
    int expected_food;
    int consumer_food_before;
    uint16_t consumer_load_before;
    int leader_food_before;
    int mouth_x, mouth_y;
    uint16_t load_before;
    uint32_t audio_before;
    unsigned int completion_before;
    int tick;
    int result = 1;

    memset(&spec, 0, sizeof(spec));
    spec.title = "CHAOS STRIKES BACK";
    spec.gameId = "csb";
    spec.sourceId = "csb";
    spec.dataDir = data_dir;
    spec.savePath = mini_path;
    spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.presentationWidth = 320;
    spec.presentationHeight = 200;

    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec)) {
        fprintf(stderr, "FAIL: original Atari MINI.DAT starts in M11\n");
        M11_GameView_Shutdown(&view);
        return 1;
    }
    profile = (CSB_V1_BootProfile *)view.csbBootProfile;
    runtime = profile ? &profile->runtime : NULL;
    CHECK(profile && runtime &&
              (profile->variant_id == CSB_V1_VARIANT_ST20_EN ||
               profile->variant_id == CSB_V1_VARIANT_ST21_EN) &&
              runtime->party_state.ChampionCount > 0 &&
              runtime->leader_index >= 0 &&
              runtime->leader_index < runtime->party_state.ChampionCount,
          "authenticated Atari MINI.DAT selects its Atari runtime and leader");
    if (failures || !profile || !runtime) goto cleanup;

    for (tick = 0; tick < 2600 && view.csbState.startup_title_active; ++tick)
        (void)M11_GameView_AdvanceIdleTick(&view);
    CHECK(!view.csbState.startup_title_active &&
              view.csbAtariStRuntimeHandoffComplete && view.csbState.level_loaded,
          "original Atari ANIMATE.SCR hands off before the F0349 route");
    if (failures) goto cleanup;

    dungeon = runtime->dungeon_handle;
    leader = &runtime->party_state.Champions[runtime->leader_index];
    for (champion_index = 0;
         champion_index < runtime->party_state.ChampionCount;
         ++champion_index) {
        const CSB_V1_Champion *candidate =
            &runtime->party_state.Champions[champion_index];
        if (champion_index != runtime->leader_index &&
            candidate->CurrentHealth > 0 &&
            (candidate->Attributes & CSB_V1_CHAMPION_ATTRIBUTE_DEAD) == 0u) {
            consumer_index = champion_index;
            break;
        }
    }
    /* Original Atari Utility MINI.DAT starts with only G0411. Clone the
     * authenticated champion record in memory when necessary so the fixture
     * can exercise F0349's distinct G0423 effect and G0411 load owners. */
    if (consumer_index < 0 &&
        runtime->party_state.ChampionCount < CSB_V1_MAX_CHAMPIONS) {
        consumer_index = runtime->party_state.ChampionCount++;
        runtime->party_state.Champions[consumer_index] = *leader;
        (void)snprintf(runtime->party_state.Champions[consumer_index].Name,
                       sizeof(runtime->party_state.Champions[consumer_index].Name),
                       "PARITY TEST");
        runtime->party_state.Champions[consumer_index].Food = 1500;
        consumer_is_synthetic = 1;
    }
    consumer = consumer_index >= 0
        ? &runtime->party_state.Champions[consumer_index] : NULL;
    food_thing = find_original_map_food(runtime, &food_icon,
                                        &food_level, &food_x, &food_y);
    food_record = food_thing != THING_NONE
        ? csb_v1_dungeon_get_thing_record(dungeon, food_thing, NULL, NULL, NULL)
        : NULL;
    weight = food_thing != THING_NONE
        ? csb_v1_runtime_get_object_weight_pc34_compat(runtime, food_thing) : 0;
    consumer_food_before = consumer ? consumer->Food : 0;
    consumer_load_before = consumer ? consumer->Load : 0u;
    load_before = leader->Load;
    leader_food_before = leader->Food;
    audio_before = runtime->audio_runtime.totalRequests;
    completion_before = view.v1FoodCompletionCount;
    fprintf(stderr,
        "Atari F0349 fixture: party=%d leader=%d nonleader=%d%s food=%04x icon=%d location=%d,%d,%d weight=%d hand=%04x\n",
        runtime->party_state.ChampionCount, runtime->leader_index,
        consumer_index, consumer_is_synthetic ? " (memory clone)" : "",
        food_thing, food_icon, food_level, food_x, food_y,
        weight, runtime->party_state.LeaderHandThing);
    CHECK(runtime->party_state.LeaderHandThing == THING_NONE &&
              consumer_index >= 0 && consumer &&
              food_thing != THING_NONE && food_icon >= 168 && food_icon <= 175 &&
              food_record && food_level >= 0 && food_x >= 0 && food_y >= 0 &&
              weight > 0 && load_before <= UINT16_MAX - (unsigned int)weight,
          "authentic Atari MINI.DAT contains a map-linked, mouth-allowed food Thing");
    if (failures) goto cleanup;

    memset(&layout, 0, sizeof(layout));
    CHECK(profile->graphics_path[0] &&
              csb_v1_csbwin_layout_0232_read_graphics_dat(
                  profile->graphics_path, &layout) && layout.valid,
          "Atari C232 mouth rectangle decodes from original GRAPHICS.DAT");
    if (failures) goto cleanup;

    /* This is an isolated source-input setup using an original linked record;
     * detach it from its authentic map before assigning the transient hand. */
    csb_v1_dungeon_set_current(dungeon);
    csb_v1_dungeon_set_current_level(food_level);
    CHECK(csb_dungeon_move_thing_default(food_thing, food_x, food_y,
                                         -1, -1) == 0,
          "test detaches the original food from its MINI.DAT map chain");
    CHECK(M11_GameView_HandleInput(&view,
              (M12_MenuInput)(M12_MENU_INPUT_CHAMPION_1_INVENTORY +
                              consumer_index)) == M11_GAME_INPUT_REDRAW &&
              view.inventoryPanelActive &&
              view.dm1InventoryChampionOrdinal ==
                  consumer_index + 1,
          "Atari F0355 selects a living non-leader as F0349 inventory owner");
    leader->Load = (uint16_t)(load_before + (unsigned int)weight);
    CHECK(DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(&view, food_thing),
          "controlled hand setup uses the authentic Atari food Thing");
    expected_food = consumer_food_before + food_amounts[food_icon - 168];
    if (expected_food > 2048) expected_food = 2048;
    mouth_x = (layout.mouth_box.x1 + layout.mouth_box.x2) / 2;
    mouth_y = (layout.mouth_box.y1 + layout.mouth_box.y2) / 2;

    CHECK(M11_GameView_HandlePointerButton(
              &view, mouth_x, mouth_y, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
              M11_GAME_INPUT_REDRAW && view.v1FoodCommandPending &&
              view.v1FoodCsbSourceMode && view.v1FoodAwaitingPresentation &&
              view.v1MouthAnimationFrameCount == 4 &&
              runtime->party_state.LeaderHandThing == THING_NONE,
          "ordinary Atari C232 mouth click dispatches F0349 and empties the hand");
    CHECK(consumer->Food == expected_food &&
              consumer->Load == consumer_load_before &&
              leader->Food == leader_food_before &&
              leader->Load == load_before &&
              food_record[0] == 0xffu && food_record[1] == 0xffu &&
              runtime->audio_runtime.totalRequests == audio_before &&
              view.v1FoodCompletionCount == completion_before,
          "F0349 feeds G0423, removes G0411 hand weight and defers C08");
    if (failures) goto cleanup;

    for (tick = 0; tick < 4; ++tick) {
        const int expected_icon = (tick & 1) == 0 ? 206 : 205;
        const uint64_t serial = view.v1FoodPresentationSerial;
        int wait;
        CHECK(view.v1FoodAwaitingPresentation &&
                  view.v1MouthVisualIconIndex == expected_icon,
              "Atari F0349 presents C206/C205 in source order");
        CHECK(draw_and_check_source_frame(&view, expected_icon, neutral, frame),
              "Atari mouth frame matches the original icon at screen (56,46)");
        CHECK(M11_GameView_AcknowledgeFoodPresentation(&view, serial),
              "Atari F0349 acknowledges only the rendered source frame");
        for (wait = 0; wait < 8; ++wait) {
            const M11_GameInputResult advance =
                M11_GameView_AdvanceFoodSourceVblank(&view);
            CHECK(advance == (wait == 7 ? M11_GAME_INPUT_REDRAW
                                        : M11_GAME_INPUT_IGNORED),
                  "Atari F0349 waits exactly eight source VBlanks per frame");
        }
        if (tick < 3) {
            CHECK(view.v1FoodAwaitingPresentation &&
                      view.v1MouthVisualIconIndex ==
                          ((tick & 1) == 0 ? 205 : 206),
                  "Atari F0349 advances only after the eighth source VBlank");
        }
    }
    CHECK(!view.v1FoodCommandPending && !view.v1FoodAwaitingPresentation &&
              view.v1FoodCompletionCount == completion_before + 1u &&
              runtime->audio_runtime.totalRequests == audio_before + 1u &&
              runtime->audio_runtime.lastPlayedSoundIndex ==
                  CSB_V1_SOUND_SWALLOW,
          "Atari F0349 requests exactly one C08 after the fourth delay");
    if (view.inventoryPanelActive) {
        (void)M11_GameView_HandleInput(
            &view, (M12_MenuInput)(M12_MENU_INPUT_CHAMPION_1_INVENTORY +
                                   consumer_index));
    }
    result = failures ? 1 : 0;

cleanup:
    M11_GameView_Shutdown(&view);
    if (!result && failures == 0)
        puts("PASS: authentic Atari CSB F0349 food, animation, and C08 route");
    return result;
}

int main(void)
{
    const char *data_dir = getenv("FIRESTAFF_CSB_DATA_DIR");
    const char *mini_path = getenv("FIRESTAFF_CSB_ATARI_MINI");
    if (!data_dir || !data_dir[0] || !mini_path || !mini_path[0]) {
        puts("SKIP: original Atari ST CSB package and MINI.DAT are required");
        return 77;
    }
    return run_atari_f0349(data_dir, mini_path);
}
