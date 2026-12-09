/* End-to-end CSB FM Towns MINI.DAT bootstrap proof.
 *
 * MINI.DAT is the authenticated F31 bootstrap state shipped with the real
 * CD, not a player-created CSBGAME slot.  It must enter through the normal
 * CHTWE/CHTWJ startup route, where M11 keeps its archive member in RAM.  Do
 * not pass it through savePath: that boundary is deliberately reserved for
 * a native C5 user save and must reject a bootstrap image. */

#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static int failures;

static void check(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

static int f0170_source_ordinal(int map_index, int map_x, int map_y,
                               int map_width, int map_height,
                               unsigned short seed, int count)
{
    const unsigned int value1 =
        (unsigned int)(2000 + (map_x << 5) + map_y);
    const unsigned int value2 =
        (unsigned int)(3000 + (map_index << 6) + map_width + map_height);
    const unsigned int random_index =
        ((((value1 * 31417u) >> 1) + (value2 * 11u) + seed) >> 2) % 30u;
    return random_index < (unsigned int)count
        ? (int)random_index + 1
        : 0;
}

static int audit_original_f0172_ordinals(M11_GameViewState *view)
{
    CSB_V1_BootProfile *profile;
    const CSB_V1_DungeonData *dungeon;
    const int saved_level = view && view->csbBootProfile
        ? ((CSB_V1_BootProfile *)view->csbBootProfile)->runtime.current_level : 0;
    const int saved_x = view && view->csbBootProfile
        ? ((CSB_V1_BootProfile *)view->csbBootProfile)->runtime.party_x : 0;
    const int saved_y = view && view->csbBootProfile
        ? ((CSB_V1_BootProfile *)view->csbBootProfile)->runtime.party_y : 0;
    const int saved_dir = view && view->csbBootProfile
        ? ((CSB_V1_BootProfile *)view->csbBootProfile)->runtime.party_dir : 0;
    int eligible = 0;
    int compared = 0;
    int nonzero = 0;
    int later_map_nonzero = 0;
    int sensor_overrides = 0;
    int sensor_zero_overrides = 0;
    int teleporter_squares = 0;
    int teleporter_sensor_overrides = 0;
    int stairs_squares = 0;
    int mismatches = 0;
    int map_index;

    if (!view || !view->active || !view->csbBootProfile) {
        return 0;
    }
    profile = (CSB_V1_BootProfile *)view->csbBootProfile;
    dungeon = profile->runtime.dungeon_handle;
    if (!dungeon || !dungeon->raw_data || dungeon->level_count <= 0) {
        return 0;
    }
    for (map_index = 0; map_index < dungeon->level_count; ++map_index) {
        int x;
        const int width = dungeon->level_widths[map_index];
        const int height = dungeon->level_heights[map_index];
        const int ornament_count =
            dungeon->map_random_floor_ornament_count[map_index];
        if (width <= 0 || height <= 0 || ornament_count < 0 ||
            ornament_count > 30) {
            ++mismatches;
            continue;
        }
        for (x = 0; x < width; ++x) {
            int y;
            for (y = 0; y < height; ++y) {
                const int raw_value = csb_v1_dungeon_get_raw_square(
                    dungeon, map_index, x, y);
                const unsigned char square = (unsigned char)raw_value;
                int element = (square & 0xE0u) >> 5;
                int floor_square;
                int thing;
                int expected = 0;
                int sensor_override = 0;
                int guard = 0;

                if (raw_value < 0 || raw_value > 0xff) continue;
                if (element == DUNGEON_ELEMENT_FAKEWALL &&
                    (square & 0x04u) != 0u) {
                    element = DUNGEON_ELEMENT_CORRIDOR;
                }
                floor_square = element == DUNGEON_ELEMENT_CORRIDOR ||
                    element == DUNGEON_ELEMENT_PIT ||
                    element == DUNGEON_ELEMENT_TELEPORTER;
                if (element == DUNGEON_ELEMENT_STAIRS) ++stairs_squares;
                if (element == DUNGEON_ELEMENT_TELEPORTER) {
                    ++teleporter_squares;
                }
                if (!floor_square && element != DUNGEON_ELEMENT_STAIRS) {
                    continue;
                }
                ++eligible;
                if (element == DUNGEON_ELEMENT_CORRIDOR &&
                    (square & 0x08u) != 0u && ornament_count > 0) {
                    expected = f0170_source_ordinal(
                        map_index, x, y, width, height,
                        dungeon->ornament_random_seed, ornament_count);
                }
                /* A sensor in the eligible SFT prefix wins over F0170,
                 * including an explicit source ordinal of zero. */
                thing = floor_square
                    ? csb_v1_dungeon_get_first_thing(dungeon,
                                                     map_index, x, y)
                    : -1;
                guard = 0;
                while (thing >= 0 && thing != THING_ENDOFLIST &&
                       thing != THING_NONE && guard++ < 64) {
                    const unsigned short handle = (unsigned short)thing;
                    int thing_type = -1;
                    int record_size = 0;
                    const uint8_t *record = csb_v1_dungeon_get_thing_record(
                        dungeon, handle, &thing_type, NULL, &record_size);
                    if (!record) break;
                    if (thing_type > THING_TYPE_SENSOR) break;
                    if (thing_type == THING_TYPE_SENSOR) {
                        sensor_override = 1;
                        if (record_size >= 6) {
                            const uint16_t flags_word =
                                (uint16_t)record[4] |
                                ((uint16_t)record[5] << 8);
                            expected = (int)((flags_word >> 12) & 0x0fu);
                            if (expected == 0) ++sensor_zero_overrides;
                        }
                        if (element == DUNGEON_ELEMENT_TELEPORTER) {
                            ++teleporter_sensor_overrides;
                        }
                        break;
                    }
                    thing = (int)csb_v1_dungeon_f0159_get_next_thing_pc34(
                        dungeon, handle);
                }
                if (sensor_override) ++sensor_overrides;
                {
                    int actual;
                    profile->runtime.current_level = map_index;
                    profile->runtime.party_x = x;
                    profile->runtime.party_y = y;
                    profile->runtime.party_dir = 0;
                    actual = csb_v1_boot_floor_ornament_ordinal_pc34(
                        profile, 0, 0);
                    ++compared;
                    if (actual != expected) {
                        if (mismatches < 8) {
                            fprintf(stderr,
                                "FAIL: live F0172 map=%d xy=%d,%d got=%d expected=%d\n",
                                map_index, x, y, actual, expected);
                        }
                        ++mismatches;
                    }
                }
                if (expected > 0) {
                    ++nonzero;
                    if (map_index > 0) ++later_map_nonzero;
                }
            }
        }
    }
    profile->runtime.current_level = saved_level;
    profile->runtime.party_x = saved_x;
    profile->runtime.party_y = saved_y;
    profile->runtime.party_dir = saved_dir;
    printf("original FM Towns MINI.DAT F0172: maps=%u eligible=%d compared=%d nonzero=%d later_map_nonzero=%d sensor_overrides=%d sensor_zero=%d teleporter_squares=%d teleporter_sensor_overrides=%d stairs_squares=%d mismatches=%d\n",
           (unsigned)dungeon->level_count, eligible, compared, nonzero,
           later_map_nonzero, sensor_overrides, sensor_zero_overrides,
           teleporter_squares, teleporter_sensor_overrides,
           stairs_squares, mismatches);
    return eligible > 0 && nonzero > 0 &&
           later_map_nonzero > 0 && sensor_overrides > 0 &&
           teleporter_squares > 0 && stairs_squares > 0 &&
           mismatches == 0;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_CSB_FMTOWNS_ARCHIVE");
    const char *language = getenv("FIRESTAFF_CSB_FMTOWNS_GAME_LANGUAGE");
    M11_GameLaunchSpec spec;
    M11_GameViewState view;
    M11_BootProbeReceipt probe;
    uint8_t framebuffer[320 * 200];
    unsigned tick;
    const int japanese = language && strcmp(language, "ja") == 0;

    if (!archive || !archive[0] ||
        (language && language[0] && strcmp(language, "en") != 0 &&
         !japanese)) {
        puts("SKIP: CSB FM Towns archive and en/ja language are required");
        return 77;
    }

    memset(&spec, 0, sizeof(spec));
    spec.title = "CHAOS STRIKES BACK";
    spec.gameId = "csb";
    spec.sourceId = "csb";
    spec.dataDir = archive;
    spec.verifiedAssetMd5 = japanese
        ? "761d6fc588b31aeaaa9caf3725e111b9"
        : "405b757038eea3c263e60f240854d6de";
    spec.csbFmtownsJapanese = japanese;
    spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.presentationWidth = 320;
    spec.presentationHeight = 200;

    M11_GameView_Init(&view);
    check(M11_GameView_Start(&view, &spec) == 1,
          "authentic F31 media enters the M11 title startup boundary");
    /* MINI.DAT is loaded by CHTWE/CHTWJ after the independently-owned
     * ANIMTW TITLE.ANM and SWITCHTW programs.  A direct M11 start is not a
     * direct dungeon start: drive the exact F31 program sequence and the
     * visible C004 Prison command before asking the boot probe for the live
     * F0435 state. */
    for (tick = 0u; tick < 630u; ++tick) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    for (tick = 0u; tick < 80u &&
                    view.csbFmtownsSwitchVblanksRemaining != 0u; ++tick) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    check(view.csbFmtownsSwitchBound &&
              view.csbFmtownsSwitchVblanksRemaining == 0u,
          "TITLE.ANM reaches the ready source-owned SWITCHTW page");
    check(M11_GameView_HandlePointerButton(&view, 52, 110,
                                           DM1_V1_MOUSE_MASK_LEFT_PC34) ==
              M11_GAME_INPUT_REDRAW &&
              view.csbFmtownsGameHandoffReceipt.valid &&
              view.csbState.startup_entrance_active,
          "SWITCHTW Game enters the selected language-owned CHTWE/CHTWJ route");
    check(M11_GameView_HandlePointerButton(&view, 250, 50,
                                           DM1_V1_MOUSE_MASK_LEFT_PC34) ==
              M11_GAME_INPUT_REDRAW &&
              view.csbState.startup_entrance_opening_active,
          "C004 Prison command starts the native F31 entrance transition");
    for (tick = 0u; tick < 240u && view.csbState.startup_entrance_active;
         ++tick) {
        (void)M11_GameView_AdvanceIdleTick(&view);
    }
    memset(&probe, 0, sizeof(probe));
    check(M11_GameView_GetBootProbeReceipt(&view, &probe) &&
              !probe.startupActive && probe.levelLoaded &&
              probe.mapIndex == 4 && probe.partyX == 22 && probe.partyY == 18 &&
              probe.partyDir == 2 && probe.championCount == 1,
          "MINI.DAT publishes its source-owned bootstrap party pose");
    check(view.csbBootProfile &&
              ((const CSB_V1_BootProfile *)view.csbBootProfile)->variant_id ==
                  (japanese ? CSB_V1_VARIANT_FMTOWNS_JA
                            : CSB_V1_VARIANT_FMTOWNS_EN) &&
              view.csbFmtownsGameHandoffReceipt.valid,
          "MINI.DAT startup remains bound to the selected CHTWE/CHTWJ profile");
    check(M11_GameView_HandleInput(&view, M12_MENU_INPUT_TURN_RIGHT) ==
              M11_GAME_INPUT_REDRAW,
          "bootstrapped MINI.DAT session accepts a source-owned turn");
    check(audit_original_f0172_ordinals(&view),
          "live FM Towns viewport matches ReDMCSB F0172 for original MINI.DAT maps");
    {
        CSB_V1_BootProfile *profile =
            (CSB_V1_BootProfile *)view.csbBootProfile;
        CSB_V1_DungeonData *dungeon = profile->runtime.dungeon_handle;
        const int square = csb_v1_dungeon_get_raw_square(dungeon, 4, 23, 11);
        int thing = csb_v1_dungeon_get_first_thing(dungeon, 4, 23, 11);
        CSB_V1_F0141G0209ObjectInfoReceiptPc34 potion;
        int found_potion = 0;
        int guard = 0;

        check(square >= 0 && (square & 0x10) != 0,
              "authentic F31 MINI map4 (23,11) contains an object chain");
        while (thing >= 0 && thing != THING_ENDOFLIST &&
               thing != THING_NONE && guard++ < 64) {
            int thing_type = -1;
            const uint8_t *record = csb_v1_dungeon_get_thing_record(
                dungeon, (uint16_t)thing, &thing_type, NULL, NULL);
            if (!record) break;
            if (thing_type == THING_TYPE_POTION &&
                csb_v1_runtime_f0141_g0209_object_info_receipt_pc34(
                    dungeon, (uint16_t)thing, &potion) &&
                potion.valid && potion.thing_type == THING_TYPE_POTION &&
                csb_v1_viewport_f0115_object_native_graphic_for_source_zone_pc34(
                    potion.thing_type, potion.subtype, 2532) >= 498 &&
                csb_v1_viewport_f0115_object_native_graphic_for_source_zone_pc34(
                    potion.thing_type, potion.subtype, 2532) <= 583) {
                found_potion = 1;
                break;
            }
            thing = (int)csb_v1_dungeon_f0159_get_next_thing_pc34(
                dungeon, (uint16_t)thing);
        }
        check(found_potion,
              "authentic F31 MINI map4 (23,11) resolves a potion through F0141");
        check(csb_v1_dungeon_get_raw_square(dungeon, 4, 23, 12) >= 0,
              "authentic F31 MINI map4 (23,12) is a valid approach square");

        profile->runtime.party_x = 23;
        profile->runtime.party_y = 12;
        profile->runtime.party_dir = 0;
        view.world.party.mapIndex = 4;
        view.world.party.mapX = 23;
        view.world.party.mapY = 12;
        view.world.party.direction = 0;
        csb_v1_dungeon_set_current(dungeon);
        csb_v1_dungeon_set_current_level(4);
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        check(view.csbState.runtime_viewport_source_session_ready &&
                  view.csbState.runtime_object_sprite_drawn_count > 0 &&
                  view.csbState.runtime_object_icon_drawn_count == 0 &&
                  view.csbState.runtime_object_marker_drawn_count == 0,
              "F31 live render uses native F0115 sprites without icon or marker substitution");
    }
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&view, framebuffer, 320, 200);
    check(view.csbState.runtime_viewport_source_session_ready &&
              view.csbState.runtime_viewport_pixel_hash != 0u,
          "live FM Towns render consumes the MINI.DAT source viewport callback");
    M11_GameView_Shutdown(&view);
    if (failures) return 1;
    printf("PASS: authentic CSB FM Towns %s MINI.DAT boots through M11\n",
           japanese ? "Japanese" : "English");
    return 0;
}
