#include "dm1_v1_floor_pit_fmtowns.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "m11_game_view.h"
#include "main_loop_m11.h"
#include "menu_startup_m12.h"
#include "asset_loader_m11.h"
#include "asset_status_m12.h"
#include "dm1_v1_fmtowns_graphics_dat.h"
#include "render_sdl_m11.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ReDMCSB COORD.C G3016 F20E/F20J C007 starts at x=0; PC34's x=48 is not
 * the FMTowns viewport origin. */
enum { FB_W = 320, FB_H = 200, VIEWPORT_X = 0, VIEWPORT_Y = 33 };

static int start_real_dm1(M11_GameViewState *state, const char *path,
                          const char *version_id, int japanese)
{
    M12_StartupMenuState menu;
    int opened;
    M12_StartupMenu_InitWithDataDir(&menu, path, "dm1");
    menu.gameOptions[0].architectureIndex = M12_ARCH_FM_TOWNS;
    menu.gameOptions[0].versionIndex =
        M12_AssetStatus_FindVersionIndex("dm1", version_id);
    if (menu.gameOptions[0].versionIndex < 0) {
        M12_StartupMenu_Destroy(&menu);
        return 0;
    }
    if (!M11_PrepareDirectLaunchForGame(&menu, "dm1")) {
        M12_StartupMenu_Destroy(&menu);
        return 0;
    }
    opened = M11_GameView_OpenSelectedMenuEntry(state, &menu);
    if (!opened || !state->dm1FmtownsStartupReceiptValid ||
        state->dm1FmtownsStartupReceipt.language !=
            (japanese ? DM1_FMTOWNS_LANG_JP : DM1_FMTOWNS_LANG_EN)) {
        const M12_LaunchIntent intent = M12_StartupMenu_GetLaunchIntent(&menu);
        fprintf(stderr,
                "F20 selection requested=%s version-index=%d intent-index=%d opened=%d receipt-valid=%d receipt-language=%d\n",
                version_id, menu.gameOptions[0].versionIndex,
                intent.options.versionIndex, opened,
                state->dm1FmtownsStartupReceiptValid,
                state->dm1FmtownsStartupReceipt.language);
    }
    M12_StartupMenu_Destroy(&menu);
    return opened && state->dm1FmtownsStartupReceiptValid &&
        state->dm1FmtownsStartupReceipt.language ==
            (japanese ? DM1_FMTOWNS_LANG_JP : DM1_FMTOWNS_LANG_EN);
}

static int test_source_route_table(void)
{
    static const int graphics[12] = {49, 50, 49, 51, 52, 51,
                                      53, 54, 53, 55, 56, 55};
    static const int invisible[12] = {-1, -1, -1, 57, 58, 57,
                                       59, 60, 59, 61, 62, 61};
    int i;
    if (dm1_v1_fmtowns_floor_pit_plan_count() != 12) return 0;
    for (i = 0; i < 12; ++i) {
        DM1_V1_FmtownsFloorPitPlan plan;
        if (!dm1_v1_fmtowns_floor_pit_plan_at(i, &plan) ||
            plan.zone_index != 850 + i ||
            plan.visible_graphic != graphics[i] ||
            plan.invisible_graphic != invisible[i]) return 0;
        if (plan.rel_side == -1 && plan.flip_horizontally) return 0;
        if (plan.rel_side == 1 && !plan.flip_horizontally) return 0;
    }
    return dm1_v1_fmtowns_floor_pit_square_is_open(0x08) &&
        dm1_v1_fmtowns_floor_pit_square_is_invisible(0x0c) &&
        !dm1_v1_fmtowns_floor_pit_square_is_open(0x04);
}

static int check_native_f20_pit_asset_sizes(M11_GameViewState *state)
{
    static const unsigned short expected_width[14] = {
        80, 64, 80, 88, 64, 139, 32, 172, 80, 90, 64, 160, 30, 172
    };
    static const unsigned short expected_height[14] = {
        8, 8, 12, 12, 24, 24, 12, 12, 12, 12, 24, 24, 12, 12
    };
    unsigned int graphic;
    for (graphic = 49u; graphic <= 62u; ++graphic) {
        const M11_AssetSlot *slot = M11_AssetLoader_Load(&state->assetLoader,
                                                        graphic);
        if (!slot || !slot->loaded || !slot->pixels ||
            slot->width != expected_width[graphic - 49u] ||
            slot->height != expected_height[graphic - 49u]) {
            fprintf(stderr,
                    "F20 floor-pit graphic %u is %ux%u, expected %ux%u\n",
                    graphic, slot ? slot->width : 0u,
                    slot ? slot->height : 0u,
                    expected_width[graphic - 49u],
                    expected_height[graphic - 49u]);
            return 0;
        }
    }
    for (graphic = 0u; graphic < 12u; ++graphic) {
        DM1_V1_FmtownsFloorPitPlan plan;
        int alternate;
        if (!dm1_v1_fmtowns_floor_pit_plan_at((int)graphic, &plan)) return 0;
        for (alternate = 0; alternate < 2; ++alternate) {
            const int selected = alternate ? plan.invisible_graphic :
                                              plan.visible_graphic;
            const M11_AssetSlot *slot;
            DM1_V1_FmtownsFloorPitBlit blit;
            int expected_x;
            if (selected < 0) continue;
            slot = M11_AssetLoader_Load(&state->assetLoader,
                                        (unsigned int)selected);
            if (!slot || !slot->loaded || !slot->pixels ||
                !dm1_v1_fmtowns_floor_pit_resolve_blit(
                    &plan, (int)slot->width, (int)slot->height, &blit))
                return 0;
            expected_x = plan.center_x
                ? 112 - (((int)slot->width + 1) >> 1)
                : plan.right_x ? 224 - (int)slot->width : 0;
            if (blit.destination_x != expected_x ||
                blit.destination_y != plan.y || blit.source_x != 0 ||
                blit.source_y != 0 || blit.width != (int)slot->width ||
                blit.height != (int)slot->height) {
                fprintf(stderr,
                        "F20 C696 zone %d resolved graphic %d to (%d,%d) %dx%d, expected (%d,%d) %ux%u\n",
                        plan.zone_index, selected, blit.destination_x,
                        blit.destination_y, blit.width, blit.height,
                        expected_x, plan.y, slot->width, slot->height);
                return 0;
            }
        }
    }
    return 1;
}

static int check_live_pit_variant(M11_GameViewState *state,
                                  unsigned char *framebuffer,
                                  int map_index,
                                  int pit_x,
                                  int pit_y,
                                  int party_x,
                                  int party_y,
                                  int direction,
                                  int tile_index,
                                  unsigned char original_square,
                                  const DM1_V1_FmtownsFloorPitPlan *plan,
                                  int invisible)
{
    struct DungeonMapTiles_Compat *tiles =
        &state->world.dungeon->tiles[map_index];
    int sampled_x = -1;
    int sampled_y = -1;
    int sampled_element = -1;
    unsigned char sampled_square = 0;
    int graphic;
    const M11_AssetSlot *asset;
    DM1_V1_FmtownsFloorPitBlit blit;
    int expected_pixels = 0;
    int matched_pixels = 0;
    int floor_ornament_ordinal = -1;
    /* COORD.C G2068 places F20J's C007 two rows above F20E's. */
    const int viewport_y = state->dm1FmtownsStartupReceipt.language ==
        DM1_FMTOWNS_LANG_JP ? 31 : 33;
    int row;
    int ok = 0;

    if (invisible) {
        if (plan->invisible_graphic < 0) return 0;
        /* The retail maps have no naturally open invisible pit. Exercise the
         * real F20 alternate-graphic branch by toggling only its source flag
         * on this authenticated open HoC pit tile, then restore the byte. */
        tiles->squareData[tile_index] = (unsigned char)(
            original_square | DM1_V1_FMTOWNS_FLOOR_PIT_INVISIBLE_MASK);
    }
    state->world.partyMapIndex = map_index;
    state->world.newPartyMapIndex = map_index;
    state->world.party.mapIndex = map_index;
    state->world.party.mapX = party_x;
    state->world.party.mapY = party_y;
    state->world.party.direction = direction;
    /* Each test pose is a still frame from authenticated map coordinates.
     * Do not carry turn-pan interpolation from the preceding pose into the
     * viewport blit comparison. */
    memset(&state->p5_camera, 0, sizeof(state->p5_camera));
    if (!M11_GameView_ProbeViewportCellClass(
            state, plan->rel_forward, plan->rel_side,
            &sampled_x, &sampled_y, &sampled_square,
            &sampled_element, NULL, NULL, NULL) ||
        sampled_x != pit_x || sampled_y != pit_y ||
        sampled_element != DUNGEON_ELEMENT_PIT ||
        !dm1_v1_fmtowns_floor_pit_square_is_open(sampled_square) ||
        dm1_v1_fmtowns_floor_pit_square_is_invisible(sampled_square) !=
            invisible) {
        goto cleanup;
    }
    (void)M11_GameView_ProbeViewportRenderMetadata(
        state, plan->rel_forward, plan->rel_side, NULL, NULL,
        NULL, NULL, NULL, NULL, &floor_ornament_ordinal);
    graphic = invisible ? plan->invisible_graphic : plan->visible_graphic;
    asset = M11_AssetLoader_Load(&state->assetLoader, (unsigned int)graphic);
    if (!asset || !asset->loaded || !asset->pixels ||
        !dm1_v1_fmtowns_floor_pit_resolve_blit(
            plan, (int)asset->width, (int)asset->height, &blit)) {
        goto cleanup;
    }
    memset(framebuffer, 0, FB_W * FB_H);
    M11_GameView_Draw(state, framebuffer, FB_W, FB_H);
    asset = M11_AssetLoader_Load(&state->assetLoader, (unsigned int)graphic);
    if (!asset || !asset->loaded || !asset->pixels) goto cleanup;
    for (row = 0; row < blit.height; ++row) {
        int column;
        for (column = 0; column < blit.width; ++column) {
            int source_x = blit.source_x + column;
            const int source_y = blit.source_y + row;
            const int screen_x = VIEWPORT_X + blit.destination_x + column;
            const int screen_y = viewport_y + blit.destination_y + row;
            unsigned char source;
            if (plan->flip_horizontally)
                source_x = (int)asset->width - 1 - source_x;
            source = asset->pixels[source_y * (int)asset->width + source_x];
            if (source == DM1_V1_FMTOWNS_FLOOR_PIT_TRANSPARENT_COLOR)
                continue;
            ++expected_pixels;
            if (M11_FB_DECODE_INDEX(
                    framebuffer[screen_y * FB_W + screen_x]) == source)
                ++matched_pixels;
        }
    }
    if (expected_pixels > 0 && matched_pixels > 0) {
        printf("F20 %s pit reaches live framebuffer: map=%d party=(%d,%d,d%d) pit=(%d,%d) cell=(%d,%d) zone=%d graphic=%d anchor=(%d,%d) size=%dx%d flip=%d source=%d matched=%d floor-ornament=%d\n",
               invisible ? "synthetic-invisible" : "natural-visible",
               map_index, party_x, party_y, direction, pit_x, pit_y,
               plan->rel_forward, plan->rel_side, plan->zone_index, graphic,
               blit.destination_x, blit.destination_y, blit.width,
               blit.height, plan->flip_horizontally, expected_pixels,
               matched_pixels, floor_ornament_ordinal);
        ok = 1;
    }

cleanup:
    tiles->squareData[tile_index] = original_square;
    return ok;
}

static int find_and_check_live_pit(M11_GameViewState *state,
                                   unsigned char *framebuffer)
{
    static const int forward_x[4] = {0, 1, 0, -1};
    static const int forward_y[4] = {-1, 0, 1, 0};
    const struct DungeonDatState_Compat *dungeon = state->world.dungeon;
    int map_index;
    unsigned int natural_visible_mask = 0u;
    unsigned int synthetic_invisible_mask = 0u;
    if (!dungeon || !dungeon->maps || !dungeon->tiles || !dungeon->tilesLoaded)
        return 0;
    for (map_index = 0; map_index < (int)dungeon->header.mapCount; ++map_index) {
        const struct DungeonMapDesc_Compat *map = &dungeon->maps[map_index];
        const struct DungeonMapTiles_Compat *tiles = &dungeon->tiles[map_index];
        int x;
        for (x = 0; x < (int)map->width; ++x) {
            int y;
            for (y = 0; y < (int)map->height; ++y) {
                const int tile_index = x * (int)map->height + y;
                const unsigned char original_square = tiles->squareData[tile_index];
                int plan_index;
                if (((original_square & DUNGEON_SQUARE_MASK_TYPE) >> 5) !=
                        DUNGEON_ELEMENT_PIT ||
                    !dm1_v1_fmtowns_floor_pit_square_is_open(original_square))
                    continue;
                for (plan_index = 0;
                     plan_index < dm1_v1_fmtowns_floor_pit_plan_count();
                     ++plan_index) {
                    DM1_V1_FmtownsFloorPitPlan plan;
                    int direction;
                    if (!dm1_v1_fmtowns_floor_pit_plan_at(plan_index, &plan))
                        continue;
                    for (direction = 0; direction < 4; ++direction) {
                        /* Match m11_direction_vectors(): facing north, right
                         * is +X. The former mirrored vector only exercised
                         * center cells and made the natural-media coverage
                         * look like a center-only set. */
                        const int right_x = -forward_y[direction];
                        const int right_y = forward_x[direction];
                        const int party_x = x - plan.rel_forward * forward_x[direction] -
                            plan.rel_side * right_x;
                        const int party_y = y - plan.rel_forward * forward_y[direction] -
                            plan.rel_side * right_y;
                        int invisible;
                        if (party_x < 0 || party_y < 0 ||
                            party_x >= map->width || party_y >= map->height)
                            continue;
                        for (invisible = 0; invisible <= 1; ++invisible) {
                            unsigned int *mask = invisible
                                ? &synthetic_invisible_mask
                                : &natural_visible_mask;
                            if ((invisible &&
                                 (plan.invisible_graphic < 0 ||
                                  plan.rel_side != 0)) ||
                                (*mask & (1u << plan_index)) != 0u)
                                continue;
                            if (check_live_pit_variant(
                                    state, framebuffer, map_index, x, y,
                                    party_x, party_y, direction, tile_index,
                                    original_square, &plan, invisible)) {
                                *mask |= 1u << plan_index;
                            }
                        }
                    }
                }
            }
        }
    }
    printf("F20 natural visible pit plan coverage mask=0x%03x\n",
           natural_visible_mask);
    printf("F20 synthetic invisible-center plan coverage mask=0x%03x\n",
           synthetic_invisible_mask);
    return natural_visible_mask == 0x0fffu &&
        synthetic_invisible_mask == 0x0490u;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM1_FMTOWNS_ARCHIVE");
    static const char *const versions[2] = {"fmtowns-en", "fmtowns-ja"};
    int japanese;
    if (!archive || !archive[0]) {
        puts("SKIP: FIRESTAFF_DM1_FMTOWNS_ARCHIVE is not selected");
        return 77;
    }
    if (!test_source_route_table()) {
        fputs("F20 C696 pit route table does not match the source records\n", stderr);
        return 1;
    }
    for (japanese = 0; japanese <= 1; ++japanese) {
        M11_GameViewState state;
        unsigned char framebuffer[FB_W * FB_H];
        M11_GameView_Init(&state);
        if (!start_real_dm1(&state, archive, versions[japanese], japanese) ||
            !state.assetsAvailable || !state.assetLoader.legacyDm1 ||
            state.assetLoader.legacyBigEndian) {
            M11_GameView_Shutdown(&state);
            fprintf(stderr, "real F20 archive did not start as %s\n",
                    japanese ? "F20J" : "F20E");
            return 1;
        }
        if (!check_native_f20_pit_asset_sizes(&state)) {
            M11_GameView_Shutdown(&state);
            return 1;
        }
        state.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
        if (!find_and_check_live_pit(&state, framebuffer)) {
            M11_GameView_Shutdown(&state);
            fprintf(stderr,
                    "no authenticated %s open pit reached the expected C696 framebuffer zone\n",
                    japanese ? "F20J" : "F20E");
            return 1;
        }
        M11_GameView_Shutdown(&state);
    }
    puts("ok: F20E and F20J native floor-pit bitmaps and C696 anchors reach live M11 framebuffers");
    return 0;
}
