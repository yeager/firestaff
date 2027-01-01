/* Real DM1 F0115 alcove/floor-item presentation and interaction regression.
 *
 * F0121/F0124 call F0115 after F0107's real alcove wall material.  This
 * walks original maps and party poses for wall-alcove items; PC34, FM Towns,
 * and IIGS may use a naturally rendered floor item when their campaign has
 * no visible wall-alcove item fixture. */

#include "m11_game_view.h"
#include "main_loop_m11.h"
#include "menu_startup_m12.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "dm1_v1_inventory_slot_placement_pc34_compat.h"
#include "dm1_v1_champion_panel_hud_pc34_compat.h"
#include "dm1_v1_wall_ornament_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

enum { kFramebufferWidth = 320, kFramebufferHeight = 200 };

/* The production launcher accepts the preserved PC34 ZIP directly and keeps
 * its members in memory.  This regression used to call StartDm1() only,
 * unintentionally requiring an extracted DATA directory even when the real
 * archive is available.  Exercise the same M12 -> M11 handoff for a regular
 * archive file; retain the direct helper for an explicitly supplied loose
 * corpus used by older local test setups. */
static int start_real_dm1_corpus(M11_GameViewState *state, const char *path,
                                 int fmtowns_japanese)
{
    struct stat st;
    (void)fmtowns_japanese;

    if (!state || !path || !path[0]) return 0;
    if (stat(path, &st) == 0 && S_ISREG(st.st_mode)) {
        M12_StartupMenuState menu;
        M12_StartupMenuInitOptions options;
        int version;
        int opened;

        /* A generic direct launch selects the PC34 profile by default, so
         * choose the exact catalog edition and architecture for this
         * authentic archive before the M12 -> M11 handoff. */
        memset(&options, 0, sizeof(options));
        options.skipScreenshotGalleryScan = 1;
        M12_StartupMenu_InitWithOptions(&menu, path, "dm1", &options);
#if defined(M11_DM1_REAL_MEDIA_PLATFORM_AMIGA20)
        version = M12_AssetStatus_FindVersionIndex("dm1", "amiga20-en");
        if (version >= 0 && M12_AssetStatus_GetVersion(
                &menu.assetStatus, "dm1", (size_t)version)->matched) {
            menu.gameOptions[0].architectureIndex = M12_ARCH_AMIGA;
        }
#elif defined(M11_DM1_REAL_MEDIA_PLATFORM_FMTOWNS)
        version = M12_AssetStatus_FindVersionIndex(
            "dm1", fmtowns_japanese ? "fmtowns-ja" : "fmtowns-en");
        if (version >= 0 && M12_AssetStatus_GetVersion(
                &menu.assetStatus, "dm1", (size_t)version)->matched) {
            menu.gameOptions[0].architectureIndex = M12_ARCH_FM_TOWNS;
        }
#elif defined(M11_DM1_REAL_MEDIA_PLATFORM_IIGS)
        version = M12_AssetStatus_FindVersionIndex("dm1", "iigs21-en");
        if (version >= 0 && M12_AssetStatus_GetVersion(
                &menu.assetStatus, "dm1", (size_t)version)->matched) {
            menu.gameOptions[0].architectureIndex = M12_ARCH_APPLE_IIGS;
        }
#elif defined(M11_DM1_REAL_MEDIA_PLATFORM_PC34)
        version = M12_AssetStatus_FindVersionIndex("dm1", "pc34-en");
        if (version >= 0 && M12_AssetStatus_GetVersion(
                &menu.assetStatus, "dm1", (size_t)version)->matched) {
            menu.gameOptions[0].architectureIndex = M12_ARCH_PC;
        }
#else
        version = M12_AssetStatus_FindVersionIndex("dm1", "st12-en");
        if (version >= 0 && M12_AssetStatus_GetVersion(
                &menu.assetStatus, "dm1", (size_t)version)->matched) {
            menu.gameOptions[0].architectureIndex = M12_ARCH_ATARI_ST;
        }
#endif
        if (version < 0 || !M12_AssetStatus_GetVersion(
                &menu.assetStatus, "dm1", (size_t)version)->matched) {
            M12_StartupMenu_Destroy(&menu);
            return 0;
        }
        menu.selectedIndex = menu.activatedIndex = 0;
        menu.launchRequested = 1;
        menu.gameOptions[0].versionIndex = version;
        menu.gameOptions[0].presentationModeIndex = M12_PRESENTATION_V1_ORIGINAL;
        opened = M11_GameView_OpenSelectedMenuEntry(state, &menu);
        M12_StartupMenu_Destroy(&menu);
        return opened;
    }
    return M11_GameView_StartDm1(state, path);
}

#if defined(M11_DM1_REAL_MEDIA_PLATFORM_FMTOWNS)
/* Independent live pixel oracle for the first authentic F0107 HoC wall
 * ornament encountered by the map sweep. The fixture is global ornament 4,
 * view wall 4: ReDMCSB DUNVIEW.C F0107 selects native graphic 130, D3
 * palette, scale 16, and COORD.C G3026 zone 1008 record {0,4,194,45}.
 * ReDMCSB DEFS.H M078 rounds scaled dimensions; type 0 centers the bitmap
 * on that anchor. F0129 uses Q6 center sampling, then F0132 skips C10. */
static int check_fmtowns_f0107_framebuffer_oracle(
    const M11_GameViewState *state, const unsigned char *framebuffer,
    int japanese, const M11_Dm1WallOrnamentHostPresentationReceipt *receipt)
{
    static const unsigned char palette_d3[16] = {
        0, 0, 12, 3, 4, 3, 0, 6, 3, 9, 10, 11, 0, 1, 0, 2
    };
    enum { fixture_global = 4, fixture_view = 4, fixture_graphic = 130,
           fixture_scale = 16, anchor_x = 194, anchor_y = 45,
           viewport_x = 0, viewport_y = 33 };
    const M11_AssetSlot *source;
    unsigned char isolated[kFramebufferWidth * kFramebufferHeight];
    M11_Dm1WallOrnamentHostPresentationReceipt isolated_receipt;
    int width, height, x0, y0, transparent = 0, opaque = 0;
    int live_frame_differences = 0;
    if (!state || !framebuffer || !receipt || !receipt->valid ||
        receipt->globalOrnamentIndex != fixture_global ||
        receipt->viewWallIndex != fixture_view ||
        receipt->graphicIndex != fixture_graphic ||
        receipt->sourceScaleX32 != fixture_scale ||
        receipt->sourceScaleY32 != fixture_scale ||
        receipt->transparentColor != 10 || receipt->flipHorizontal != 0 ||
        !receipt->paletteMapValid ||
        memcmp(receipt->paletteMap, palette_d3, sizeof(palette_d3)) != 0) {
        fprintf(stderr,
            "F20%s F0107 oracle identity mismatch: global=%d view=%d graphic=%d scale=%d,%d flip=%d C%d\n",
            japanese ? "J" : "E", receipt ? receipt->globalOrnamentIndex : -1,
            receipt ? receipt->viewWallIndex : -1,
            receipt ? receipt->graphicIndex : -1,
            receipt ? receipt->sourceScaleX32 : -1,
            receipt ? receipt->sourceScaleY32 : -1,
            receipt ? receipt->flipHorizontal : -1,
            receipt ? receipt->transparentColor : -1);
        return 0;
    }
    source = M11_AssetLoader_Load((M11_AssetLoader *)&state->assetLoader,
                                  fixture_graphic);
    if (!source || !source->loaded || !source->pixels ||
        source->width != 28 || source->height != 28) {
        fprintf(stderr, "F20%s F0107 graphic 130 must be authentic 28x28 media\n",
                japanese ? "J" : "E");
        return 0;
    }
    /* M078_SCALED_DIMENSION; COORD.C type-0 anchor uses rounded half size. */
    width = ((int)source->width * fixture_scale + (fixture_scale >> 1)) >> 5;
    height = ((int)source->height * fixture_scale + (fixture_scale >> 1)) >> 5;
    x0 = anchor_x - ((width + 1) >> 1);
    y0 = anchor_y - ((height + 1) >> 1);
    if (receipt->destinationX != viewport_x + x0 ||
        receipt->destinationY != viewport_y + y0 ||
        receipt->width != width || receipt->height != height ||
        receipt->sampledSourceX != 0 || receipt->sampledSourceY != 0) {
        fprintf(stderr,
            "F20%s F0107 rect mismatch: got=(%d,%d %dx%d source=%d,%d) expected=(%d,%d %dx%d)\n",
            japanese ? "J" : "E", receipt->destinationX,
            receipt->destinationY, receipt->width, receipt->height,
            receipt->sampledSourceX, receipt->sampledSourceY,
            viewport_x + x0, viewport_y + y0, width, height);
        return 0;
    }
    /* A later F0107 inscription or adjacent wall layer may legitimately
     * overpaint a live scene pixel. Re-run the same source-selected F0107
     * route into a sentinel surface, retaining the live HoC pose/edition and
     * requiring the probe's receipt to identify the identical fixture. */
    memset(isolated, 0xfe, sizeof(isolated));
    if (!M11_GameView_ProbeDrawDm1WallOrnamentAt(
            (M11_GameViewState *)state, isolated, kFramebufferWidth,
            kFramebufferHeight, fixture_global, fixture_view)) {
        fprintf(stderr, "F20%s F0107 isolated framebuffer draw failed\n",
                japanese ? "J" : "E");
        return 0;
    }
    memset(&isolated_receipt, 0, sizeof(isolated_receipt));
    M11_GameView_GetDm1WallOrnamentHostPresentationReceipt(&isolated_receipt);
    if (!isolated_receipt.valid ||
        isolated_receipt.destinationX != receipt->destinationX ||
        isolated_receipt.destinationY != receipt->destinationY ||
        isolated_receipt.width != receipt->width ||
        isolated_receipt.height != receipt->height ||
        isolated_receipt.sampledSourceX != receipt->sampledSourceX ||
        isolated_receipt.sampledSourceY != receipt->sampledSourceY) {
        fprintf(stderr, "F20%s isolated F0107 receipt differs from live draw\n",
                japanese ? "J" : "E");
        return 0;
    }
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            /* F0129_VIDEO_BlitShrinkWithPaletteChanges samples Q6 pixel
             * centres: for 28->14 this selects source coordinates 1,3,...27. */
            const int sx = (64 + x * 128) >> 6;
            const int sy = (64 + y * 128) >> 6;
            const unsigned char index = source->pixels[sy * source->width + sx] & 15u;
            const unsigned char expected = palette_d3[index];
            if (expected == 10) {
                ++transparent;
                if (isolated[(viewport_y + y0 + y) * kFramebufferWidth +
                             viewport_x + x0 + x] != 0xfe) {
                    fprintf(stderr,
                        "F20%s F0107 C10 hole was not transparent at (%d,%d)\n",
                        japanese ? "J" : "E", viewport_x + x0 + x,
                        viewport_y + y0 + y);
                    return 0;
                }
                continue; /* F0132 leaves the already-rendered wall pixel. */
            }
            ++opaque;
            if (framebuffer[(viewport_y + y0 + y) * kFramebufferWidth +
                            viewport_x + x0 + x] != expected) {
                ++live_frame_differences;
            }
            if (isolated[(viewport_y + y0 + y) * kFramebufferWidth +
                         viewport_x + x0 + x] != expected) {
                fprintf(stderr,
                    "F20%s F0107 pixel mismatch at (%d,%d): got=%u expected=%u source=(%d,%d)\n",
                    japanese ? "J" : "E", viewport_x + x0 + x,
                    viewport_y + y0 + y,
                    isolated[(viewport_y + y0 + y) * kFramebufferWidth +
                             viewport_x + x0 + x], expected, sx, sy);
                return 0;
            }
        }
    }
    if (opaque == 0 || transparent == 0) {
        fprintf(stderr, "F20%s F0107 pixel oracle lacked opaque pixels or C10 holes\n",
                japanese ? "J" : "E");
        return 0;
    }
    fprintf(stderr,
        "ok: F20%s ReDMCSB F0107/F0129/C10 pixel oracle global=4 view=4 graphic=130 rect=(%d,%d %dx%d) opaque=%d C10=%d live-layer-differences=%d\n",
        japanese ? "J" : "E", viewport_x + x0, viewport_y + y0,
        width, height, opaque, transparent, live_frame_differences);
    return 1;
}
#endif

static int square_is_walkable(const M11_GameViewState *state,
                              int mapIndex, int x, int y)
{
    const struct DungeonMapDesc_Compat *map;
    unsigned char square;
    int index;

    if (!state || !state->world.dungeon || !state->world.dungeon->tiles ||
        mapIndex < 0 || mapIndex >= (int)state->world.dungeon->header.mapCount) {
        return 0;
    }
    map = &state->world.dungeon->maps[mapIndex];
    if (x < 0 || y < 0 || x >= (int)map->width || y >= (int)map->height ||
        !state->world.dungeon->tiles[mapIndex].squareData) {
        return 0;
    }
    index = x * (int)map->height + y;
    square = state->world.dungeon->tiles[mapIndex].squareData[index];
    return ((square & DUNGEON_SQUARE_MASK_TYPE) >> 5) ==
        DUNGEON_ELEMENT_CORRIDOR;
}

static int front_square_is_wall(const M11_GameViewState *state,
                                int mapIndex, int x, int y, int direction)
{
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    const struct DungeonMapDesc_Compat *map;
    int frontX;
    int frontY;
    int index;

    if (!state || !state->world.dungeon || !state->world.dungeon->tiles ||
        mapIndex < 0 || mapIndex >= (int)state->world.dungeon->header.mapCount) {
        return 0;
    }
    map = &state->world.dungeon->maps[mapIndex];
    frontX = x + dx[direction & 3];
    frontY = y + dy[direction & 3];
    if (frontX < 0 || frontY < 0 || frontX >= (int)map->width ||
        frontY >= (int)map->height || !state->world.dungeon->tiles[mapIndex].squareData) {
        return 0;
    }
    index = frontX * (int)map->height + frontY;
    return ((state->world.dungeon->tiles[mapIndex].squareData[index] &
             DUNGEON_SQUARE_MASK_TYPE) >> 5) == DUNGEON_ELEMENT_WALL;
}

/* ReDMCSB DUNGEON.C:F0161/F0163/F0164 store the authoritative floor
 * ownership in the square's Thing chain.  Do not infer success from a HUD
 * message or the inventory mirror: inspect the loaded compact table after
 * each live transaction. */
static int square_contains_thing_exactly_once(const M11_GameViewState *state,
                                              int map_index, int x, int y,
                                              unsigned short target)
{
    unsigned short current;
    unsigned short target_identity;
    int count = 0;
    int guard = 0;

    if (!state || !state->world.dungeon || !state->world.things) return 0;
    current = F0511_DUNGEON_GetSquareFirstThing_Compat(
        state->world.dungeon, state->world.things, map_index, x, y);
    target_identity = (unsigned short)(target & 0x3fffu);
    while (current != THING_NONE && current != THING_ENDOFLIST &&
           guard++ < 64) {
        if ((current & 0x3fffu) == target_identity) ++count;
        current = F0512_DUNGEON_GetThingNext_Compat(
            state->world.things, current);
    }
    return count == 1 && guard < 64;
}

#if defined(M11_DM1_REAL_MEDIA_PLATFORM_FMTOWNS) || \
    defined(M11_DM1_REAL_MEDIA_PLATFORM_IIGS) || \
    defined(M11_DM1_REAL_MEDIA_PLATFORM_PC34)
static int exercise_real_item_transaction(
    M11_GameViewState *state,
    const M11_Dm1FloorItemHostPresentationReceipt *presentation,
    const char *route)
{
    unsigned short picked;
    unsigned int allowedSlots;
    int targetSlot = -1;
    int targetBox;
    int iconIndex;
    int clickX;
    int clickY;
    DM1_V1_InventorySlotBoxZonePc34 targetZone;
    M11_GameInputResult result;

    if (!state || !presentation || !presentation->valid ||
        presentation->destinationW <= 0 || presentation->destinationH <= 0 ||
        presentation->transparentColor != 10) {
        return 0;
    }
    clickX = presentation->destinationX + presentation->destinationW / 2;
    clickY = presentation->destinationY + presentation->destinationH / 2;
    result = M11_GameView_HandlePointer(state, clickX, clickY, 1);
    picked = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state);
    if (result != M11_GAME_INPUT_REDRAW || picked == THING_NONE) {
        fprintf(stderr,
                "real %s item was not pickable at (%d,%d) size=%dx%d result=%d hand=%u inventory=%d\n",
                route, clickX, clickY, presentation->destinationW,
                presentation->destinationH, result, (unsigned int)picked,
                state->inventoryPanelActive);
        return 0;
    }

    allowedSlots = dm1_v1_dungeon_get_object_allowed_slots_pc34(
        state->world.things, picked);
    if (allowedSlots & 0x0200u) {
        targetSlot = CHAMPION_SLOT_HAND_LEFT;
    } else if (allowedSlots & 0x0040u) {
        targetSlot = CHAMPION_SLOT_QUIVER_1;
    } else if (allowedSlots & 0x0080u) {
        targetSlot = CHAMPION_SLOT_QUIVER_2;
    } else if (allowedSlots & 0x0100u) {
        targetSlot = CHAMPION_SLOT_POUCH_1;
    } else if (allowedSlots & 0xffffu) {
        targetSlot = CHAMPION_SLOT_BACKPACK_1;
    }
    targetBox = dm1_v1_inventory_source_slot_box_for_champion_slot_pc34(
        targetSlot);
    if (targetSlot < 0 || targetBox <= 0 ||
        !dm1_v1_inventory_source_slot_box_zone_pc34(targetBox, &targetZone) ||
        !M11_GameView_ToggleInventoryPanel(state)) {
        fprintf(stderr, "real %s item inventory panel/slot unavailable\n", route);
        return 0;
    }

    result = M11_GameView_HandlePointer(
        state, DM1_VIEWPORT_X + targetZone.x + targetZone.w / 2,
        DM1_VIEWPORT_Y + targetZone.y + targetZone.h / 2, 1);
    if (result != M11_GAME_INPUT_REDRAW ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state) != THING_NONE ||
        state->world.party.champions[0].inventory[targetSlot] != picked) {
        fprintf(stderr, "real %s item did not enter legal source slot\n", route);
        return 0;
    }
    iconIndex = dm1_v1_dungeon_get_object_icon_index_pc34(
        state->world.things, picked, 0);
#if defined(M11_DM1_REAL_MEDIA_PLATFORM_IIGS)
    if (iconIndex < 0) {
#else
    if (!state->dm1ObjectNameTableValid || iconIndex < 0 ||
        state->dm1ObjectNames[iconIndex][0] == '\0') {
#endif
        fprintf(stderr, "real %s placed item lost its source name/icon\n", route);
        return 0;
    }

    result = M11_GameView_HandlePointer(
        state, DM1_VIEWPORT_X + targetZone.x + targetZone.w / 2,
        DM1_VIEWPORT_Y + targetZone.y + targetZone.h / 2, 1);
    if (result != M11_GAME_INPUT_REDRAW ||
        state->world.party.champions[0].inventory[targetSlot] != THING_NONE ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state) != picked ||
        !M11_GameView_DropItem(state) ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state) != THING_NONE ||
        !square_contains_thing_exactly_once(
            state, state->world.party.mapIndex, state->world.party.mapX,
            state->world.party.mapY, picked)) {
        fprintf(stderr,
                "real %s item did not return to the hand and drop once on the floor\n",
                route);
        return 0;
    }
    printf("ok: real DM1 %s pickup/place/drop thing=%u map=%d party=(%d,%d,%d)\n",
           route, (unsigned int)picked, state->world.party.mapIndex,
           state->world.party.mapX, state->world.party.mapY,
           state->world.party.direction);
    return 1;
}
#endif

/* Diagnostic ownership audit for the real corpus.  A wall alcove can only
 * present F0115 material when its raw square chain contains both a map-local
 * G0192 ornament sensor and an ordinary item Thing.  Keep this in the
 * regression's failure output so a missing corpus fixture cannot be confused
 * with a renderer failure. */
static int count_real_alcove_item_squares(M11_GameViewState *state, int mapIndex)
{
    const struct DungeonMapDesc_Compat *map;
    int x, y, count = 0;

    if (!state || !state->world.dungeon || !state->world.things ||
        mapIndex < 0 || mapIndex >= (int)state->world.dungeon->header.mapCount ||
        !state->ornamentCacheLoaded[mapIndex]) return 0;
    map = &state->world.dungeon->maps[mapIndex];
    (void)dm1_v1_wall_ornament_wire_current_map_alcove_list_pc34(
        mapIndex, state->wallOrnamentIndices[mapIndex], 16);
    for (y = 0; y < (int)map->height; ++y) {
        for (x = 0; x < (int)map->width; ++x) {
            unsigned short thing;
            int guard = 0, alcove = 0, item = 0;
            int square = x * (int)map->height + y;
            if (((state->world.dungeon->tiles[mapIndex].squareData[square] &
                  DUNGEON_SQUARE_MASK_TYPE) >> 5) != DUNGEON_ELEMENT_WALL) continue;
            thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                state->world.dungeon, state->world.things, mapIndex, x, y);
            while (thing != THING_NONE && thing != THING_ENDOFLIST && guard++ < 64) {
                int type = THING_GET_TYPE(thing);
                if (type >= THING_TYPE_WEAPON && type <= THING_TYPE_JUNK) item = 1;
                if (type == THING_TYPE_SENSOR) {
                    int index = THING_GET_INDEX(thing);
                    if (index >= 0 && index < state->world.things->sensorCount &&
                        state->world.things->sensors[index].ornamentOrdinal > 0 &&
                        dm1_v1_wall_ornament_is_alcove_local_ordinal_pc34(
                            state->world.things->sensors[index].ornamentOrdinal)) {
                        alcove = 1;
                    }
                }
                thing = F0512_DUNGEON_GetThingNext_Compat(state->world.things, thing);
            }
            if (alcove && item) ++count;
        }
    }
    return count;
}

#if defined(M11_DM1_REAL_MEDIA_PLATFORM_PC34)
static void press(M11_GameViewState *state, unsigned char *pixels, int x, int y)
{
    M11_GameView_Draw(state, pixels, 320, 200);
    (void)M11_GameView_HandlePointerButton(state, x, y, M11_DM1_MOUSE_MASK_LEFT);
    (void)M11_GameView_HandlePointerButtonRelease(state, x, y, M11_DM1_MOUSE_MASK_LEFT);
}

static int recruit_first_mirror_champion(M11_GameViewState *state,
                                         unsigned char *pixels)
{
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    const struct DungeonMapDesc_Compat *map = &state->world.dungeon->maps[0];
    for (int x = 0; x < (int)map->width; ++x)
        for (int y = 0; y < (int)map->height; ++y) {
            unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                state->world.dungeon, state->world.things, 0, x, y);
            for (int guard = 0; guard < 64 && thing != THING_NONE &&
                 thing != THING_ENDOFLIST; ++guard) {
                if (THING_GET_TYPE(thing) == THING_TYPE_SENSOR &&
                    state->world.things->sensors[THING_GET_INDEX(thing)]
                        .sensorType == 127) {
                    const int cell = THING_GET_CELL(thing);
                    state->world.party.mapIndex = 0;
                    state->world.party.mapX = x + dx[cell];
                    state->world.party.mapY = y + dy[cell];
                    state->world.party.direction = (cell + 2) & 3;
                    press(state, pixels, 112, 83);
                    press(state, pixels, 130, 115);
                    if (state->world.party.championCount == 1 &&
                        !state->candidateMirrorPanelActive) return 1;
                }
                thing = F0512_DUNGEON_GetThingNext_Compat(
                    state->world.things, thing);
            }
        }
    return 0;
}
#endif

int main(void)
{
    const char *dataDir = getenv("FIRESTAFF_DM1_DATA_DIR");
    int fmtownsJapanese = 0;
    M11_GameViewState state;
    unsigned char framebuffer[kFramebufferWidth * kFramebufferHeight];
    static unsigned char cloudFrame[kFramebufferWidth * kFramebufferHeight];
    int checkedAlcoveCloud = 0;
    int mapIndex;
    int renderedAlcoveItems = 0;
    int renderedAlcoveItemsOnWalls = 0;
#if defined(M11_DM1_REAL_MEDIA_PLATFORM_FMTOWNS)
    int renderedFmtownsWallOrnaments = 0;
    int verifiedFmtownsWallOracle = 0;
    {
        const char *language = getenv("FIRESTAFF_DM1_FMTOWNS_JAPANESE");
        fmtownsJapanese = language && strcmp(language, "1") == 0;
    }
#endif
    int sourceAlcoveItemSquares = 0;
    unsigned char sourceMapAudited[32] = {0};
#if defined(M11_DM1_REAL_MEDIA_PLATFORM_FMTOWNS) || \
    defined(M11_DM1_REAL_MEDIA_PLATFORM_IIGS) || \
    defined(M11_DM1_REAL_MEDIA_PLATFORM_PC34)
    int haveFloorItemFallback = 0;
    int floorFallbackMap = 0;
    int floorFallbackX = 0;
    int floorFallbackY = 0;
    int floorFallbackDirection = 0;
#endif

    if (!dataDir || !dataDir[0]) {
        puts("SKIP: FIRESTAFF_DM1_DATA_DIR is not selected");
        return 77;
    }
    M11_GameView_Init(&state);
    if (!start_real_dm1_corpus(&state, dataDir, fmtownsJapanese)) {
        M11_GameView_Shutdown(&state);
        fputs("configured DM1 corpus is unavailable\n", stderr);
        return 1;
    }
    /* OBJECT.C F0031 resolves PC/ST/Amiga display names from M564 by icon
     * index. Apple IIGS has a distinct native name source and must not be
     * rejected for lacking that later PC-family object table. */
#if !defined(M11_DM1_REAL_MEDIA_PLATFORM_IIGS)
    if (!state.dm1ObjectNameTableValid ||
        state.dm1ObjectNames[0][0] == '\0') {
        fprintf(stderr, "DM1 M564 object-name table was not loaded\n");
        M11_GameView_Shutdown(&state);
        return 1;
    }
#endif
    state.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
#if defined(M11_DM1_REAL_MEDIA_PLATFORM_PC34)
    /* The source input phase that ends a pickup needs a whole champion, so
     * recruit one from an original mirror. */
    if (!recruit_first_mirror_champion(&state, framebuffer)) {
        fputs("original mirror champion could not be recruited\n", stderr);
        M11_GameView_Shutdown(&state);
        return 1;
    }
#else
    state.world.party.championCount = 1;
    state.world.party.activeChampionIndex = 0;
    state.world.party.champions[0].present = 1;
    state.world.party.champions[0].hp.current = 100;
    state.world.party.champions[0].hp.maximum = 100;
#endif

    for (mapIndex = 0;
         mapIndex < (int)state.world.dungeon->header.mapCount;
         ++mapIndex) {
        const struct DungeonMapDesc_Compat *map = &state.world.dungeon->maps[mapIndex];
        int y;
        for (y = 0; y < (int)map->height; ++y) {
            int x;
            for (x = 0; x < (int)map->width; ++x) {
                int direction;
                if (!square_is_walkable(&state, mapIndex, x, y)) continue;
                for (direction = 0; direction < 4; ++direction) {
                    M11_Dm1FloorItemHostPresentationReceipt receipt;
                    state.world.party.mapIndex = mapIndex;
                    state.world.party.mapX = x;
                    state.world.party.mapY = y;
                    state.world.party.direction = direction;
                    ++state.world.gameTick;
                    if (F0729_TIMELINE_IsNativePC34_Compat(&state.world.timeline))
                        (void)F0724_TIMELINE_Tick_Compat(&state.world.timeline, 1u);
                    memset(framebuffer, 0, sizeof(framebuffer));
                    M11_GameView_Draw(&state, framebuffer,
                                      kFramebufferWidth, kFramebufferHeight);
#if defined(M11_DM1_REAL_MEDIA_PLATFORM_FMTOWNS)
                    {
                        M11_Dm1WallOrnamentHostPresentationReceipt wall;
                        memset(&wall, 0, sizeof(wall));
                        M11_GameView_GetDm1WallOrnamentHostPresentationReceipt(
                            &wall);
                        if (wall.valid) {
                            if (!verifiedFmtownsWallOracle) {
                                if (!check_fmtowns_f0107_framebuffer_oracle(
                                        &state, framebuffer, fmtownsJapanese,
                                        &wall)) {
                                    M11_GameView_Shutdown(&state);
                                    return 1;
                                }
                                verifiedFmtownsWallOracle = 1;
                            }
                            if (wall.graphicIndex < 121 ||
                                wall.graphicIndex > 240 ||
                                wall.transparentColor != 10 ||
                                (wall.sourceScaleX32 != 16 &&
                                 wall.sourceScaleX32 != 20) ||
                                (wall.sourceScaleY32 != 16 &&
                                 wall.sourceScaleY32 != 20)) {
                                fprintf(stderr,
                                    "FM Towns wall ornament used an invalid F20 receipt: graphic=%d scale=%d,%d\n",
                                    wall.graphicIndex, wall.sourceScaleX32,
                                    wall.sourceScaleY32);
                                M11_GameView_Shutdown(&state);
                                return 1;
                            }
                            ++renderedFmtownsWallOrnaments;
                        }
                    }
#endif
                    if (!sourceMapAudited[mapIndex]) {
                        sourceAlcoveItemSquares +=
                            count_real_alcove_item_squares(&state, mapIndex);
                        sourceMapAudited[mapIndex] = 1;
                    }
                    memset(&receipt, 0, sizeof(receipt));
                    M11_GameView_GetDm1AlcoveItemHostPresentationReceipt(&receipt);
                    if (receipt.valid) {
                        ++renderedAlcoveItems;
                        if (front_square_is_wall(&state, mapIndex, x, y,
                                                 direction)) {
                            ++renderedAlcoveItemsOnWalls;
                        }
                    }
                    /* DUNVIEW.C F0115 shows explosions in an alcove: FUSE
                     * makes its cloud on the square ahead, wall or not. */
                    if (!checkedAlcoveCloud && receipt.valid &&
                        !receipt.floorItemLane &&
                        (receipt.sourceZoneRow == 6 ||
                         (receipt.sourceZone >= 2548 &&
                          (receipt.sourceZone - 2548) % 7 == 6)) &&
                        front_square_is_wall(&state, mapIndex, x, y, direction)) {
                        static const int stepX[4] = {0, 1, 0, -1};
                        static const int stepY[4] = {-1, 0, 1, 0};
                        const struct ExplosionList_Compat saved =
                            state.world.explosions;
                        struct ExplosionInstance_Compat *cloud =
                            &state.world.explosions.entries[0];
                        int pixel, changed = 0;
                        memset(&state.world.explosions, 0,
                               sizeof(state.world.explosions));
                        state.world.explosions.count = 1;
                        cloud->reserved0 = 1;
                        cloud->explosionType = C003_EXPLOSION_HARM_NON_MATERIAL;
                        cloud->mapIndex = mapIndex;
                        cloud->mapX = x + stepX[direction];
                        cloud->mapY = y + stepY[direction];
                        cloud->centered = 1;
                        cloud->cell = EXPLOSION_CELL_CENTERED;
                        cloud->attack = 255;
                        cloud->maxFrames = 1;
                        memset(cloudFrame, 0, sizeof(cloudFrame));
                        M11_GameView_Draw(&state, cloudFrame,
                                          kFramebufferWidth, kFramebufferHeight);
                        state.world.explosions = saved;
                        for (pixel = 0; pixel < (int)sizeof(cloudFrame); ++pixel)
                            changed += cloudFrame[pixel] != framebuffer[pixel];
                        if (changed < 300) {
                            fprintf(stderr, "FUSE's cloud is missing in the alcove: %d pixels\n",
                                    changed);
                            M11_GameView_Shutdown(&state);
                            return 1;
                        }
                        checkedAlcoveCloud = 1;
                        M11_GameView_Draw(&state, framebuffer,
                                          kFramebufferWidth, kFramebufferHeight);
                    }
                    /* PC34/I34 use C2548 for alcoves; F20 uses C2540.
                     * Atari and Amiga report native F0132 rectangles. */
                    {
                        const int sourceBlitMatches = receipt.usesF0791Blit
#if defined(M11_DM1_REAL_MEDIA_PLATFORM_FMTOWNS)
                            ? (receipt.sourceZone >= 2540 &&
                               receipt.sourceZone <= 2560)
#else
                            ? receipt.sourceZone >= 2548
#endif
                            : receipt.sourceZone == -1;
#if defined(M11_DM1_REAL_MEDIA_PLATFORM_FMTOWNS)
                        if (receipt.valid && !receipt.floorItemLane &&
                            ((receipt.sourceZone - 2540) % 7 !=
                                receipt.sourceZoneRow ||
                             (receipt.sourceZoneRow != 0 &&
                              receipt.sourceZoneRow != 3 &&
                              receipt.sourceZoneRow != 6) ||
                             receipt.sourceScaleIndex !=
                                (receipt.sourceZoneRow == 6 ? 0 :
                                 receipt.sourceZoneRow == 3 ? 1 : 2))) {
                            fprintf(stderr,
                                "F20 alcove receipt violates C2540 scale/row: "
                                "zone=%d row=%d scale=%d\n",
                                receipt.sourceZone, receipt.sourceZoneRow,
                                receipt.sourceScaleIndex);
                            M11_GameView_Shutdown(&state);
                            return 1;
                        }
#endif
#if defined(M11_DM1_REAL_MEDIA_PLATFORM_PC34)
                        /* DUNVIEW.C F0115:5001-5075: G2030[2 * depth - 2]
                         * and the C2548 anchor. Every D1C anchor stands on
                         * the shelf, at row 88 or 92. */
                        if (receipt.valid && !receipt.floorItemLane) {
                            const int row = (receipt.sourceZone - 2548) % 7;
                            const int bottom = receipt.destinationY - 33 +
                                receipt.destinationH;
                            if (receipt.sourceScaleUnits !=
                                    (row == 6 ? 27 : row >= 3 ? 18 : 12) ||
                                (row == 6 && (bottom < 80 || bottom > 100))) {
                                fprintf(stderr,
                                    "PC34 alcove object off the shelf: "
                                    "zone=%d scale=%d bottom=%d\n",
                                    receipt.sourceZone,
                                    receipt.sourceScaleUnits, bottom);
                                M11_GameView_Shutdown(&state);
                                return 1;
                            }
                        }
#endif
                    if (receipt.valid && !receipt.floorItemLane &&
                        sourceBlitMatches && receipt.transparentColor == 10 &&
                        receipt.destinationW > 0 &&
                        receipt.destinationH > 0 && receipt.graphicsId > 0 &&
                        front_square_is_wall(&state, mapIndex, x, y, direction)) {
                        int clickX = receipt.destinationX + receipt.destinationW / 2;
                        int clickY = receipt.destinationY + receipt.destinationH / 2;
                        M11_GameInputResult clickResult =
                            M11_GameView_HandlePointer(&state, clickX, clickY, 1);
                        if (clickResult != M11_GAME_INPUT_REDRAW ||
                            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) ==
                                THING_NONE) {
                            fprintf(stderr,
                                    "real alcove item was not pickable at (%d,%d) size=%dx%d result=%d hand=%u inventory=%d\\n",
                                    clickX, clickY, receipt.destinationW, receipt.destinationH,
                                    clickResult,
                                    (unsigned int)DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state),
                                    state.inventoryPanelActive);
                            M11_GameView_Shutdown(&state);
                            return 1;
                        }
                        {
                            unsigned short picked =
                                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state);
                            int pickedIconIndex;
                            DM1_V1_InventorySlotBoxZonePc34 targetZone;
                            int targetSlot = -1;
                            int targetBox = 0;
                            unsigned int allowedSlots =
                                dm1_v1_dungeon_get_object_allowed_slots_pc34(
                                    state.world.things, picked);
                            if (allowedSlots & 0x0200u) {
                                targetSlot = CHAMPION_SLOT_HAND_LEFT;
                            } else if (allowedSlots & 0x0040u) {
                                targetSlot = CHAMPION_SLOT_QUIVER_1;
                            } else if (allowedSlots & 0x0080u) {
                                targetSlot = CHAMPION_SLOT_QUIVER_2;
                            } else if (allowedSlots & 0x0100u) {
                                targetSlot = CHAMPION_SLOT_POUCH_1;
                            } else if (allowedSlots & 0xFFFFu) {
                                targetSlot = CHAMPION_SLOT_BACKPACK_1;
                            }
                            targetBox = dm1_v1_inventory_source_slot_box_for_champion_slot_pc34(
                                targetSlot);
                            if (targetSlot < 0 || targetBox <= 0 ||
                                !dm1_v1_inventory_source_slot_box_zone_pc34(
                                    targetBox, &targetZone) ||
                                !M11_GameView_ToggleInventoryPanel(&state)) {
                                fprintf(stderr, "real alcove item inventory panel did not open\n");
                                M11_GameView_Shutdown(&state);
                                return 1;
                            }
                            clickResult = M11_GameView_HandlePointer(
                                &state,
                                DM1_VIEWPORT_X + targetZone.x + targetZone.w / 2,
                                DM1_VIEWPORT_Y + targetZone.y + targetZone.h / 2,
                                1);
                            if (clickResult != M11_GAME_INPUT_REDRAW ||
                                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) != THING_NONE ||
                                state.world.party.champions[0].inventory[targetSlot] != picked) {
                                fprintf(stderr, "real item did not place into legal source slot result=%d held=%u target=%u allowed=0x%x icon=%d panel=%d point=(%d,%d)\n",
                                        clickResult,
                                        (unsigned int)DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state),
                                        (unsigned int)state.world.party.champions[0].inventory[targetSlot],
                                        allowedSlots,
                                        dm1_v1_dungeon_get_object_icon_index_pc34(state.world.things, picked, 0),
                                        state.inventoryPanelActive,
                                        DM1_VIEWPORT_X + targetZone.x + targetZone.w / 2,
                                        DM1_VIEWPORT_Y + targetZone.y + targetZone.h / 2);
                                M11_GameView_Shutdown(&state);
                                return 1;
                            }
                            pickedIconIndex = dm1_v1_dungeon_get_object_icon_index_pc34(
                                state.world.things, picked, 0);
#if defined(M11_DM1_REAL_MEDIA_PLATFORM_IIGS)
                            if (pickedIconIndex < 0) {
#else
                            if (!state.dm1ObjectNameTableValid ||
                                pickedIconIndex < 0 ||
                                state.dm1ObjectNames[pickedIconIndex][0] == '\0') {
#endif
                                fprintf(stderr, "real placed item lost its M564 name\n");
                                M11_GameView_Shutdown(&state);
                                return 1;
                            }
                            /* ReDMCSB PANEL.C:F0302 first moves a selected
                             * inventory object into G4055 (the mouse hand).
                             * The keyboard drop command is not allowed to
                             * invent a direct quiver-to-floor shortcut, so
                             * execute that real UI leg before F0374/F0373.
                             * This is the user-visible failure mode behind
                             * disappearing/duplicated objects: after the
                             * legal transaction, dropping must create
                             * exactly one floor owner.  The generic keyboard
                             * pickup command intentionally selects the
                             * source pile-top object, which can be a
                             * different real Thing on an occupied square;
                             * its targeted pointer route is covered by the
                             * original alcove pickup above. */
                            clickResult = M11_GameView_HandlePointer(
                                &state,
                                DM1_VIEWPORT_X + targetZone.x + targetZone.w / 2,
                                DM1_VIEWPORT_Y + targetZone.y + targetZone.h / 2,
                                1);
                            if (clickResult != M11_GAME_INPUT_REDRAW ||
                                state.world.party.champions[0].inventory[targetSlot] !=
                                    THING_NONE ||
                                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) !=
                                    picked) {
                                fprintf(stderr,
                                        "real item did not return from legal slot to mouse hand\n");
                                M11_GameView_Shutdown(&state);
                                return 1;
                            }
                            if (!M11_GameView_DropItem(&state) ||
                                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) !=
                                    THING_NONE ||
                                !square_contains_thing_exactly_once(
                                    &state, state.world.party.mapIndex,
                                    state.world.party.mapX,
                                    state.world.party.mapY, picked)) {
                                fprintf(stderr,
                                        "real item floor drop did not retain one source owner\n");
                                M11_GameView_Shutdown(&state);
                                return 1;
                            }
                            printf("ok: real DM1 alcove pickup/place thing=%u target=C%d allowed=0x%x\n",
                                   (unsigned int)picked,
                                   targetZone.zoneId,
                                   allowedSlots);
                        }
                        printf("ok: real DM1 alcove item map=%d party=(%d,%d,%d) graphic=%d zone=%d\n",
                               mapIndex, x, y, direction, receipt.graphicsId,
                               receipt.sourceZone);
                        M11_GameView_Shutdown(&state);
                        printf("FUSE cloud in an alcove %s\n",
                               checkedAlcoveCloud ? "shown" : "not tried");
                        return 0;
                    }
                    }
#if defined(M11_DM1_REAL_MEDIA_PLATFORM_FMTOWNS) || \
    defined(M11_DM1_REAL_MEDIA_PLATFORM_IIGS) || \
    defined(M11_DM1_REAL_MEDIA_PLATFORM_PC34)
                    /* Use an item from an original rendered floor square
                     * when no wall-alcove object is visible in this pose.
                     * This keeps PC34 and editions without a wall fixture on
                     * the same real pickup/inventory/drop route; do not
                     * manufacture a Thing or alter source media. */
                    {
                        M11_Dm1FloorItemHostPresentationReceipt floorReceipt;
                        memset(&floorReceipt, 0, sizeof(floorReceipt));
                        M11_GameView_GetDm1FloorItemHostPresentationReceipt(
                            &floorReceipt);
                        if (!haveFloorItemFallback && floorReceipt.valid &&
                            floorReceipt.floorItemLane &&
                            floorReceipt.destinationW > 0 &&
                            floorReceipt.destinationH > 0 &&
                            floorReceipt.graphicsId > 0) {
                            /* Do not stop at an easy floor-item fixture. Scan
                             * every original map first so a later real wall
                             * alcove cannot be hidden by this fallback. */
                            haveFloorItemFallback = 1;
                            floorFallbackMap = mapIndex;
                            floorFallbackX = x;
                            floorFallbackY = y;
                            floorFallbackDirection = direction;
                        }
                    }
#endif
                }
            }
        }
    }

#if defined(M11_DM1_REAL_MEDIA_PLATFORM_FMTOWNS) || \
    defined(M11_DM1_REAL_MEDIA_PLATFORM_IIGS) || \
    defined(M11_DM1_REAL_MEDIA_PLATFORM_PC34)
    if (sourceAlcoveItemSquares == 0 && haveFloorItemFallback) {
        M11_Dm1FloorItemHostPresentationReceipt floorReceipt;
        state.world.party.mapIndex = floorFallbackMap;
        state.world.party.mapX = floorFallbackX;
        state.world.party.mapY = floorFallbackY;
        state.world.party.direction = floorFallbackDirection;
        ++state.world.gameTick;
        if (F0729_TIMELINE_IsNativePC34_Compat(&state.world.timeline))
            (void)F0724_TIMELINE_Tick_Compat(&state.world.timeline, 1u);
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&state, framebuffer,
                          kFramebufferWidth, kFramebufferHeight);
        memset(&floorReceipt, 0, sizeof(floorReceipt));
        M11_GameView_GetDm1FloorItemHostPresentationReceipt(&floorReceipt);
        if (!floorReceipt.valid || !floorReceipt.floorItemLane ||
            !exercise_real_item_transaction(&state, &floorReceipt,
                                            "native floor-item")) {
            M11_GameView_Shutdown(&state);
            return 1;
        }
        puts("note: full authentic DM1 corpus scan found no wall-alcove item "
             "squares; floor-item route is fallback only");
        M11_GameView_Shutdown(&state);
        return 0;
    }
#endif

    if (sourceAlcoveItemSquares == 0) {
        /* ReDMCSB DUNVIEW.C F0124 passes the wall square's first Thing to
         * F0115 for C0x0000_CELL_ORDER_ALCOVE.  Preserve a skip when a
         * selected source lacks that combination: this gate must never
         * manufacture an item just to obtain a renderer receipt. */
        puts("SKIP: selected DM1 corpus has no alcove-object or drawable floor-item fixture");
        M11_GameView_Shutdown(&state);
        return 77;
    }
#if defined(M11_DM1_REAL_MEDIA_PLATFORM_FMTOWNS)
    if (renderedFmtownsWallOrnaments == 0 || !verifiedFmtownsWallOracle) {
        fprintf(stderr, "no F20-native F0107 framebuffer oracle was presented from HoC media\n");
        M11_GameView_Shutdown(&state);
        return 1;
    }
#endif
    fprintf(stderr,
            "source alcove objects were not presented "
            "(source alcove-item squares=%d, alcove receipts=%d, "
            "wall-alcove receipts=%d)\n",
            sourceAlcoveItemSquares, renderedAlcoveItems,
            renderedAlcoveItemsOnWalls);
    M11_GameView_Shutdown(&state);
    return 1;
}
