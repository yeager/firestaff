#include "m11_game_view.h"
#include "asset_loader_m11.h"
#include "dm1_v1_viewport_floor_ceiling_items_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static int start_real_dm1_corpus(M11_GameViewState* state, const char* path)
{
    if (!state || !path || !path[0]) return 0;
    /* This is a renderer/material regression, not a launcher-selection test.
     * Load the explicitly selected PC34 archive directly so unrelated
     * installed editions cannot change the startup-menu default. */
    return M11_GameView_StartDm1(state, path);
}

static int find_real_floor_item_pose(M11_GameViewState* state,
                                     int relativeForward,
                                     int relativeSide,
                                     unsigned char* framebuffer)
{
    const struct DungeonDatState_Compat* dungeon = state->world.dungeon;
    int mapIndex;

    if (!dungeon || !dungeon->maps) return 0;
    for (mapIndex = 1; mapIndex < (int)dungeon->header.mapCount; ++mapIndex) {
        const struct DungeonMapDesc_Compat* map = &dungeon->maps[mapIndex];
        int x;
        for (x = 0; x < (int)map->width; ++x) {
                int y;
                for (y = 0; y < (int)map->height; ++y) {
                    int direction;
                    for (direction = 0; direction < 4; ++direction) {
                        static const int kForwardX[4] = { 0, 1, 0, -1 };
                        static const int kForwardY[4] = { -1, 0, 1, 0 };
                        int rightX = kForwardY[direction];
                        int rightY = -kForwardX[direction];
                        int partyX = x - relativeForward * kForwardX[direction]
                            - relativeSide * rightX;
                        int partyY = y - relativeForward * kForwardY[direction]
                            - relativeSide * rightY;
                        int sampledMapX;
                        int sampledMapY;
                        int elementType;
                        int floorItems = 0;
                        int summaryItems;
                        if (partyX < 0 || partyY < 0 ||
                            partyX >= (int)map->width ||
                            partyY >= (int)map->height) {
                            continue;
                        }
                        state->world.partyMapIndex = mapIndex;
                        state->world.newPartyMapIndex = mapIndex;
                        state->world.party.mapIndex = mapIndex;
                        state->world.party.mapX = partyX;
                        state->world.party.mapY = partyY;
                        state->world.party.direction = direction;
                        if (M11_GameView_ProbeViewportFloorItemCounts(
                                state, relativeForward, relativeSide,
                                &sampledMapX, &sampledMapY,
                                &elementType, &floorItems, &summaryItems) &&
                            floorItems > 0) {
                            M11_Dm1F0115FloorItemRuntimeCaptureReceipt receipt;
                            memset(framebuffer, 0, 320 * 200);
                            M11_GameView_Draw(state, framebuffer, 320, 200);
                            memset(&receipt, 0, sizeof(receipt));
                            M11_GameView_GetDm1F0115FloorItemRuntimeCaptureReceipt(&receipt);
                            if (receipt.valid && receipt.presentation.floorItemLane) {
                                printf("real F0115 floor-item pose: map=%d party=(%d,%d,d%d) item=(%d,%d) relative=(%d,%d) graphic=%d hit=(%d,%d %dx%d)\n",
                                       mapIndex, partyX, partyY, direction,
                                       sampledMapX, sampledMapY,
                                       relativeForward, relativeSide,
                                       receipt.presentation.graphicsId,
                                       receipt.presentation.destinationX,
                                       receipt.presentation.destinationY,
                                       receipt.presentation.destinationW,
                                       receipt.presentation.destinationH);
                                return 1;
                            }
                        }
                    }
                }
        }
    }
    return 0;
}

static uint32_t real_asset_fnv1a(const unsigned char* pixels, size_t count)
{
    uint32_t hash = UINT32_C(2166136261);
    size_t i;
    for (i = 0; i < count; ++i) {
        hash = (hash ^ pixels[i]) * UINT32_C(16777619);
    }
    return hash;
}

static int verify_real_apple_f0129_scale(
    const M11_AssetSlot* apple,
    const DM1_ItemSpriteBlitPlan* plan,
    const unsigned char* palette,
    const unsigned char* expectedSourceX,
    const unsigned char* expectedSourceY,
    const char* label)
{
    unsigned char rendered[19 * 13];
    int transparentPixels = 0;
    int paintedPixels = 0;
    int y;

    if (!apple || !plan || !palette || !expectedSourceX ||
        !expectedSourceY || !label || apple->width != 19u ||
        apple->height != 13u || plan->draw_w <= 0 || plan->draw_h <= 0 ||
        plan->draw_w > 19 || plan->draw_h > 13) return 0;
    memset(rendered, 0xa5, sizeof(rendered));
    if (!dm1_v1_f0129_blit_indexed_pc34(
            apple->pixels, apple->width, apple->height,
            rendered, plan->draw_w, plan->draw_h, 0, 0,
            plan->draw_w, plan->draw_h, palette,
            plan->use_mirror, 10)) {
        return 0;
    }
    for (y = 0; y < plan->draw_h; ++y) {
        int x;
        for (x = 0; x < plan->draw_w; ++x) {
            const int sampleX = plan->use_mirror
                ? plan->draw_w - 1 - x : x;
            const unsigned char source = apple->pixels[
                (size_t)expectedSourceY[y] * apple->width +
                expectedSourceX[sampleX]];
            const unsigned char mapped =
                palette[source & 0x0fu];
            const unsigned char expected = mapped == 10u ? 0xa5u : mapped;
            if (rendered[y * plan->draw_w + x] != expected) {
                fprintf(stderr,
                        "real PC34 apple F0129 %s pixel mismatch at %d,%d: "
                        "source=%u expected=%u actual=%u\n",
                        label, x, y, source, expected,
                        rendered[y * plan->draw_w + x]);
                return 0;
            }
            if (mapped == 10u) ++transparentPixels;
            else ++paintedPixels;
        }
    }
    if (!transparentPixels || !paintedPixels) return 0;
    printf("real PC34 graphic 526 F0129 %s raster: 19x13 -> %dx%d "
           "scale-index=%d units=%d palette-index=%d Q6; "
           "C10 holes=%d painted=%d\n",
           label, plan->draw_w, plan->draw_h, plan->scale_index,
           plan->scale_units, plan->palette_index,
           transparentPixels, paintedPixels);
    return 1;
}

static int verify_real_apple_f0129_d2(const M11_AssetSlot* apple)
{
    static const unsigned char expectedSourceX14[8] = {
        1, 3, 5, 8, 10, 13, 15, 17
    };
    static const unsigned char expectedSourceY14[5] = { 1, 3, 6, 9, 11 };
    static const unsigned char expectedSourceX18[10] = {
        0, 2, 4, 6, 8, 10, 12, 14, 16, 17
    };
    static const unsigned char expectedSourceY18[7] = {
        0, 2, 4, 6, 8, 10, 11
    };
    DM1_ItemSpriteBlitPlan plan;

    if (!apple || apple->width != 19u || apple->height != 13u) return 0;
    if (!dm1_item_sprite_blit_plan(
            &plan, 10, 29, 2, 0, 2, 11,
            0, 33, 0, 33, 224, 136,
            (int)apple->width, (int)apple->height) ||
        plan.scale_index != 2 || plan.palette_index != 1 ||
        plan.scale_units != 18 || plan.draw_w != 10 || plan.draw_h != 7 ||
        !verify_real_apple_f0129_scale(
            apple, &plan, DM1_FloorOrnPalette_D2,
            expectedSourceX18, expectedSourceY18, "D2-cell-2")) {
        return 0;
    }
    if (!dm1_item_sprite_blit_plan(
            &plan, 10, 29, 0, 0, 2, 11,
            0, 33, 0, 33, 224, 136,
            (int)apple->width, (int)apple->height) ||
        plan.scale_index != 3 || plan.palette_index != 2 ||
        plan.scale_units != 14 || plan.draw_w != 8 || plan.draw_h != 5 ||
        !verify_real_apple_f0129_scale(
            apple, &plan, DM1_FloorOrnPalette_D3,
            expectedSourceX14, expectedSourceY14, "D2-cell-0")) {
        return 0;
    }
    return 1;
}

static int verify_real_apple_transparency(M11_GameViewState* state,
                                          unsigned char* framebuffer)
{
    const struct DungeonDatState_Compat* dungeon = state->world.dungeon;
    struct DungeonThings_Compat* things = state->world.things;
    unsigned char withApple[320 * 200];
    unsigned char withoutApple[320 * 200];
    int mapIndex;

    if (!dungeon || !things || !things->junks) return 0;
    for (mapIndex = 0; mapIndex < (int)dungeon->header.mapCount; ++mapIndex) {
        const struct DungeonMapDesc_Compat* map = &dungeon->maps[mapIndex];
        int x;
        for (x = 0; x < (int)map->width; ++x) {
            int y;
            for (y = 0; y < (int)map->height; ++y) {
                const unsigned short first = F0511_DUNGEON_GetSquareFirstThing_Compat(
                    dungeon, things, mapIndex, x, y);
                const int sftIndex = F0510_DUNGEON_GetSquareFirstThingIndex_Compat(
                    dungeon, mapIndex, x, y);
                const int thingIndex = (int)THING_GET_INDEX(first);
                M11_Dm1F0115FloorItemRuntimeCaptureReceipt receipt;
                const M11_AssetSlot* apple;
                unsigned short savedFirst;
                int row;
                int transparentPixels = 0;
                int paintedPixels = 0;
                int outsideBoundsDifferences = 0;
                int firstOutsideX = -1;
                int firstOutsideY = -1;

                /* Isolate one original HoC apple so this check compares the
                 * renderer's real C10 holes with the same frame underneath. */
                if (sftIndex < 0 || THING_GET_TYPE(first) != THING_TYPE_JUNK ||
                    thingIndex >= things->junkCount ||
                    things->junks[thingIndex].type != 29 ||
                    F0512_DUNGEON_GetThingNext_Compat(things, first) !=
                        THING_ENDOFLIST) {
                    continue;
                }
                for (int direction = 0; direction < 4; ++direction) {
                    unsigned int comparisonTick;
                    int comparisonMapIndex;
                    int comparisonPartyX;
                    int comparisonPartyY;
                    state->world.partyMapIndex = mapIndex;
                    state->world.newPartyMapIndex = mapIndex;
                    state->world.party.mapIndex = mapIndex;
                    state->world.party.mapX = x;
                    state->world.party.mapY = y;
                    state->world.party.direction = direction;
                    ++state->world.gameTick;
                    comparisonTick = state->world.gameTick;
                    comparisonMapIndex = state->world.partyMapIndex;
                    comparisonPartyX = state->world.party.mapX;
                    comparisonPartyY = state->world.party.mapY;
                    memset(framebuffer, 0, 320 * 200);
                    M11_GameView_Draw(state, framebuffer, 320, 200);
                    if (state->world.gameTick != comparisonTick ||
                        state->world.partyMapIndex != comparisonMapIndex ||
                        state->world.party.mapIndex != comparisonMapIndex ||
                        state->world.party.mapX != comparisonPartyX ||
                        state->world.party.mapY != comparisonPartyY ||
                        state->world.party.direction != direction) {
                        fputs("PC34 apple comparison pose changed during first draw\n",
                              stderr);
                        return 0;
                    }
                    memset(&receipt, 0, sizeof(receipt));
                    M11_GameView_GetDm1F0115FloorItemRuntimeCaptureReceipt(&receipt);
                    if (!receipt.valid || !receipt.presentation.floorItemLane ||
                        receipt.presentation.graphicsId != 526) {
                        continue;
                    }

                    apple = M11_AssetLoader_Load(&state->assetLoader, 526u);
                    if (!apple || apple->width != 19u || apple->height != 13u ||
                        receipt.presentation.assetWidth != (int)apple->width ||
                        receipt.presentation.assetHeight != (int)apple->height ||
                        receipt.presentation.destinationW != (int)apple->width ||
                        receipt.presentation.destinationH != (int)apple->height ||
                        receipt.presentation.transparentColor != 10) {
                        return 0;
                    }
                    /* Independent Python IMG3 decode of the authentic I34E
                     * record, following ReDMCSB IMAGE2.C F0687/F0688/F0689
                     * MEDIA707 and IMAGE3.C's I34E path. The source record,
                     * decoded SHA-256, and provenance are documented in
                     * TODO-dm1.md; this is not a binary-runtime capture. */
                    {
                        const uint32_t actual = real_asset_fnv1a(
                            apple->pixels,
                            (size_t)apple->width * (size_t)apple->height);
                        if (actual != UINT32_C(0x3c8c016d)) {
                            fprintf(stderr,
                                    "PC34 graphic 526 differs from independent MEDIA707 IMG3 decode: FNV1a=%08x expected=3c8c016d\n",
                                    actual);
                            return 0;
                        }
                    }
                    if (!verify_real_apple_f0129_d2(apple)) return 0;
                    printf("real PC34 graphic 526 IMG3 oracle: 19x13 "
                           "FNV1a=3c8c016d independent-python=MEDIA707\n");
                    memcpy(withApple, framebuffer, sizeof(withApple));
                    savedFirst = things->squareFirstThings[sftIndex];
                    things->squareFirstThings[sftIndex] = THING_ENDOFLIST;
                    memset(withoutApple, 0, sizeof(withoutApple));
                    M11_GameView_Draw(state, withoutApple, 320, 200);
                    things->squareFirstThings[sftIndex] = savedFirst;
                    if (state->world.gameTick != comparisonTick ||
                        state->world.partyMapIndex != comparisonMapIndex ||
                        state->world.party.mapIndex != comparisonMapIndex ||
                        state->world.party.mapX != comparisonPartyX ||
                        state->world.party.mapY != comparisonPartyY ||
                        state->world.party.direction != direction) {
                        fputs("PC34 apple comparison pose changed during second draw\n",
                              stderr);
                        return 0;
                    }

                    /* The two draws must describe the same simulation frame:
                     * only the selected square's chain head changes. */
                    {
                        int py;
                        for (py = 0; py < 200; ++py) {
                            int px;
                            for (px = 0; px < 320; ++px) {
                                const int insideApple =
                                    px >= receipt.presentation.destinationX &&
                                    px < receipt.presentation.destinationX +
                                        receipt.presentation.destinationW &&
                                    py >= receipt.presentation.destinationY &&
                                    py < receipt.presentation.destinationY +
                                        receipt.presentation.destinationH;
                                const size_t offset = (size_t)py * 320u +
                                    (size_t)px;
                                if (!insideApple && withApple[offset] !=
                                        withoutApple[offset]) {
                                    if (outsideBoundsDifferences == 0) {
                                        firstOutsideX = px;
                                        firstOutsideY = py;
                                    }
                                    ++outsideBoundsDifferences;
                                }
                            }
                        }
                    }

                    for (row = 0; row < (int)apple->height; ++row) {
                        int col;
                        for (col = 0; col < (int)apple->width; ++col) {
                            const int px = receipt.presentation.destinationX + col;
                            const int py = receipt.presentation.destinationY + row;
                            const unsigned char source =
                                apple->pixels[row * apple->width + col];
                            const int offset = py * 320 + px;
                            if (source == 10u) {
                                ++transparentPixels;
                                if (withApple[offset] != withoutApple[offset]) {
                                        fprintf(stderr,
                                                "PC34 apple source decode or C10 transparency mismatch at %d,%d\n",
                                                col, row);
                                        return 0;
                                }
                            } else {
                                const unsigned char expected = (unsigned char)(
                                    0x10u | (source & 0x0fu));
                                if (withApple[offset] != expected) {
                                    fprintf(stderr,
                                            "PC34 apple pixel mismatch at %d,%d: source=%u expected=%u actual=%u\n",
                                            col, row, source, expected,
                                            withApple[offset]);
                                    return 0;
                                }
                                if (withApple[offset] != withoutApple[offset]) {
                                    ++paintedPixels;
                                }
                            }
                        }
                    }
                    if (!transparentPixels || !paintedPixels) return 0;
                    if (outsideBoundsDifferences != 0) {
                        fprintf(stderr,
                                "PC34 apple changed %d framebuffer pixels outside sprite bounds; first at (%d,%d)\n",
                                outsideBoundsDifferences, firstOutsideX,
                                firstOutsideY);
                        return 0;
                    }
                    printf("real PC34 apple transparency: map=%d square=(%d,%d) "
                           "graphic=526 C10 holes=%d painted=%d "
                           "outside-bounds-differences=%d\n",
                           mapIndex, x, y, transparentPixels, paintedPixels,
                           outsideBoundsDifferences);
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* Compare the captured, native D0C F0115 object against the exact final
 * framebuffer. The source slot is decoded from the original PC34 archive;
 * this check catches wrong asset selection, clipped/misaligned blits, and
 * pixel corruption without using the renderer's own raster helper as oracle. */
static int verify_native_f0115_frame_pixels(
    M11_GameViewState* state,
    const unsigned char* framebuffer,
    const M11_Dm1F0115FloorItemRuntimeCaptureReceipt* capture)
{
    M11_Dm1FloorItemHostPresentationReceipt live;
    const M11_Dm1FloorItemHostPresentationReceipt* p;
    const M11_AssetSlot* source;
    int opaque = 0;
    int transparent = 0;
    int y;

    if (!state || !framebuffer || !capture || !capture->valid ||
        capture->runtimeTick != state->world.gameTick ||
        capture->sourceTick != capture->runtimeTick ||
        capture->materialFNV1a == 0u) return 0;
    p = &capture->presentation;
    memset(&live, 0, sizeof(live));
    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&live);
    if (!p->valid || !p->floorItemLane || !p->usesF0791Blit ||
        p->transparentColor != 10 || p->sourceScaleUnits != 32 ||
        live.valid != p->valid || live.floorItemLane != p->floorItemLane ||
        live.graphicsId != p->graphicsId || live.sourceZone != p->sourceZone ||
        live.destinationX != p->destinationX ||
        live.destinationY != p->destinationY ||
        live.destinationW != p->destinationW ||
        live.destinationH != p->destinationH ||
        live.destinationPixelsChanged != p->destinationPixelsChanged) {
        fputs("PC34 D0C capture does not match the final F0115 presentation receipt\n",
              stderr);
        return 0;
    }
    source = M11_AssetLoader_Load(&state->assetLoader,
                                 (unsigned int)p->graphicsId);
    if (!source || !source->loaded || !source->pixels ||
        source->width != p->assetWidth || source->height != p->assetHeight ||
        p->destinationW != (int)source->width ||
        p->destinationH != (int)source->height || p->sourceMirrored ||
        p->destinationX < 0 || p->destinationY < 0 ||
        p->destinationX + p->destinationW > 320 ||
        p->destinationY + p->destinationH > 200) {
        fputs("PC34 D0C F0115 native source/receipt dimensions disagree\n",
              stderr);
        return 0;
    }
    for (y = 0; y < (int)source->height; ++y) {
        int x;
        for (x = 0; x < (int)source->width; ++x) {
            const unsigned char pixel = source->pixels[
                (size_t)y * source->width + (size_t)x];
            const size_t destination =
                (size_t)(p->destinationY + y) * 320u +
                (size_t)(p->destinationX + x);
            if (pixel == 10u) {
                ++transparent;
                continue;
            }
            /* F0132 writes the source color into the dungeon palette bank,
             * which maps indexed colors 0..15 to 16..31 in this capture. */
            {
                const unsigned char expected =
                    (unsigned char)(0x10u | (pixel & 0x0fu));
                if (framebuffer[destination] != expected) {
                    fprintf(stderr,
                            "PC34 graphic %d final F0115 native pixel mismatch at %d,%d: source=%u framebuffer=%u\n",
                            p->graphicsId, x, y, pixel,
                            framebuffer[destination]);
                    return 0;
                }
            }
            ++opaque;
        }
    }
    if (!opaque) return 0;
    printf("real PC34 final F0115 graphic %d native pixels: %dx%d opaque=%d C10=%d; frame receipt matched tick=%u\n",
           p->graphicsId, p->destinationW, p->destinationH, opaque,
           transparent, capture->runtimeTick);
    return 1;
}

/* ReDMCSB DUNGEON.C G0237 and DUNVIEW.C G0209 (MEDIA720) map 32
 * object rows to the final 20 native graphics, immediately before G584.
 * Check each mapping and the dimensions decoded from the I34E archive. */
static int check_tail_items(M11_GameViewState *state)
{
    static const struct {
        unsigned type, first, last, graphic, width, height;
    } cases[] = {
        {THING_TYPE_WEAPON, 43,43,564,32,14},
        {THING_TYPE_JUNK,   36,36,565,25,10},
        {THING_TYPE_POTION,  0, 5,566,16,18},
        {THING_TYPE_POTION, 16,19,567,16,17},
        {THING_TYPE_ARMOUR,  9, 9,568,61,18},
        {THING_TYPE_ARMOUR, 12,12,568,61,18},
        {THING_TYPE_ARMOUR, 19,20,568,61,18},
        {THING_TYPE_JUNK,   34,34,569,30,23},
        {THING_TYPE_JUNK,   33,33,570,21,24},
        {THING_TYPE_JUNK,   45,45,571,32,15},
        {THING_TYPE_JUNK,   46,46,572,16, 7},
        {THING_TYPE_JUNK,   47,47,573,16,15},
        {THING_TYPE_JUNK,   51,51,573,16,15},
        {THING_TYPE_JUNK,   48,48,574,15, 9},
        {THING_TYPE_JUNK,   25,25,575,23,14},
        {THING_TYPE_JUNK,   49,49,576,15, 8},
        {THING_TYPE_JUNK,   50,50,577,17, 9},
        {THING_TYPE_JUNK,   42,42,578,15,13},
        {THING_TYPE_POTION, 20,20,579,16,18},
        {THING_TYPE_ARMOUR, 56,56,580,48,28},
        {THING_TYPE_WEAPON, 45,45,581,73,13},
        {THING_TYPE_JUNK,    7, 7,582, 9, 4},
        {THING_TYPE_ARMOUR, 57,57,583,55,17}
    };
    unsigned checked = 0;
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        const M11_AssetSlot *asset =
            M11_AssetLoader_Load(&state->assetLoader, cases[i].graphic);
        if (!asset || !asset->pixels || asset->width != cases[i].width ||
            asset->height != cases[i].height) {
            fprintf(stderr, "PC34 G%u native image mismatch\n", cases[i].graphic);
            return 0;
        }
        for (unsigned sub = cases[i].first; sub <= cases[i].last; ++sub) {
            unsigned actual = dm1_item_sprite_index(cases[i].type, sub);
            if (actual != cases[i].graphic) {
                fprintf(stderr, "PC34 item %u/%u expected G%u, got G%u\n",
                        cases[i].type, sub, cases[i].graphic, actual);
                return 0;
            }
            ++checked;
        }
    }
    printf("PC34 G564-G583 verified %u object mappings\n", checked);
    return checked == 32;
}

int main(void)
{
    const char* dataDir = getenv("FIRESTAFF_DM1_DATA_DIR");
    M11_GameViewState state;
    M11_Dm1F0115FloorItemRuntimeCaptureReceipt receipt;
    M11_Dm1FloorItemHostPresentationReceipt stalePresentation;
    unsigned char framebuffer[320 * 200];
    int originalAssetsAvailable;
    const M11_AssetSlot* capturedItemGraphic;

    if (!dataDir || !dataDir[0]) {
        puts("SKIP: FIRESTAFF_DM1_DATA_DIR is not selected");
        return 0;
    }
    M11_GameView_Init(&state);
    if (!start_real_dm1_corpus(&state, dataDir) || !state.assetsAvailable) {
        M11_GameView_Shutdown(&state);
        fputs("configured PC34 corpus could not start\n", stderr);
        return 1;
    }
    if (!check_tail_items(&state)) {
        M11_GameView_Shutdown(&state);
        return 1;
    }
    state.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    state.debugMovementTraceEnabled = 1;
    if (!find_real_floor_item_pose(&state, 0, 0, framebuffer)) {
        M11_GameView_Shutdown(&state);
        puts("skip: real PC34 corpus has no drawable D0C F0115 floor item");
        return 0;
    }
    /* ReDMCSB F7019/G0237 maps junk subtype 29 (apple) to aspect 27 and
     * I34E's first native graphic 526. The pose selected above renders
     * graphic 561, so keep its decoder oracle separate from apple mapping. */
    if (dm1_item_sprite_index(THING_TYPE_JUNK, 29) != 526u) {
        M11_GameView_Shutdown(&state);
        fputs("ReDMCSB PC34 apple graphic mapping changed\n", stderr);
        return 1;
    }
    capturedItemGraphic = M11_AssetLoader_Load(&state.assetLoader, 561u);
    if (!capturedItemGraphic || capturedItemGraphic->width != 16u ||
        capturedItemGraphic->height != 5u ||
        real_asset_fnv1a(capturedItemGraphic->pixels,
                        (size_t)capturedItemGraphic->width *
                            capturedItemGraphic->height) !=
            UINT32_C(0xc8072551)) {
        M11_GameView_Shutdown(&state);
        fputs("real PC34 graphic 561 differs from the ReDMCSB I34E IMG3 decode\n",
              stderr);
        return 1;
    }
    state.world.gameTick += 1u;
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&state, framebuffer, 320, 200);
    memset(&receipt, 0, sizeof(receipt));
    M11_GameView_GetDm1F0115FloorItemRuntimeCaptureReceipt(&receipt);
    if (!receipt.valid || receipt.runtimeTick != state.world.gameTick ||
        receipt.sourceTick != state.world.gameTick ||
        receipt.materialFNV1a == 0u || !receipt.presentation.valid ||
        !receipt.presentation.floorItemLane ||
        !receipt.presentation.usesF0791Blit ||
        receipt.presentation.graphicsId != 561 ||
        receipt.presentation.assetWidth <= 0 || receipt.presentation.assetHeight <= 0) {
        fprintf(stderr, "real D0C F0115 material did not reach final M11 capture\n");
        M11_GameView_Shutdown(&state);
        return 1;
    }
    if (!verify_native_f0115_frame_pixels(&state, framebuffer, &receipt)) {
        M11_GameView_Shutdown(&state);
        fputs("real PC34 F0115 source pixels do not match the final captured frame\n",
              stderr);
        return 1;
    }

    if (!verify_real_apple_transparency(&state, framebuffer)) {
        fprintf(stderr,
                "authentic PC34 apple did not preserve transparent pixels over its dungeon background\n");
        M11_GameView_Shutdown(&state);
        return 1;
    }

    /* A floor-item click target belongs to the most recently rendered
     * frame. If the next frame cannot draw the original material, the old
     * coordinates must not remain interactive. Keep the real source pose
     * and Thing chain; only withdraw the renderer binding for one frame. */
    stalePresentation = receipt.presentation;
    originalAssetsAvailable = state.assetsAvailable;
    state.assetsAvailable = 0;
    state.world.gameTick += 1u;
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&state, framebuffer, 320, 200);
    (void)M11_GameView_HandlePointer(
        &state,
        stalePresentation.destinationX + stalePresentation.destinationW / 2,
        stalePresentation.destinationY + stalePresentation.destinationH / 2,
        1);
    if (M11_GameView_GetV1LeaderHandThing(&state) != THING_NONE) {
        fprintf(stderr,
                "stale floor-item hit target remained active after its source material disappeared\n");
        M11_GameView_Shutdown(&state);
        return 1;
    }

    /* Restore the real media and obtain a fresh frame-local target before
     * proving the authentic source item still picks up normally. */
    state.assetsAvailable = originalAssetsAvailable;
    state.world.gameTick += 1u;
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&state, framebuffer, 320, 200);
    memset(&receipt, 0, sizeof(receipt));
    M11_GameView_GetDm1F0115FloorItemRuntimeCaptureReceipt(&receipt);
    if (!receipt.valid || !receipt.presentation.floorItemLane ||
        receipt.runtimeTick != state.world.gameTick) {
        fprintf(stderr, "real floor-item target did not refresh after source material returned\n");
        M11_GameView_Shutdown(&state);
        return 1;
    }

    /* F0115's real blit rectangle is C080's pickup target. This must not
     * fall back to an approximate pane hit-box or a different chain item. */
    if (M11_GameView_HandlePointer(
            &state,
            receipt.presentation.destinationX + receipt.presentation.destinationW / 2,
            receipt.presentation.destinationY + receipt.presentation.destinationH / 2,
            1) != M11_GAME_INPUT_REDRAW ||
        M11_GameView_GetV1LeaderHandThing(&state) == THING_NONE) {
        fprintf(stderr, "real F0115 floor-item rectangle did not pick up its rendered pile top\n");
        M11_GameView_Shutdown(&state);
        return 1;
    }

    /* Keep the real DUNGEON.DAT pose but withdraw the decoded GRAPHICS.DAT
     * binding. The next frame must clear this consumer rather than retain it. */
    state.world.gameTick += 1u;
    state.assetsAvailable = 0;
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&state, framebuffer, 320, 200);
    memset(&receipt, 0xff, sizeof(receipt));
    M11_GameView_GetDm1F0115FloorItemRuntimeCaptureReceipt(&receipt);
    if (receipt.valid || receipt.runtimeTick != 0u || receipt.materialFNV1a != 0u) {
        fprintf(stderr, "missing GRAPHICS.DAT material retained stale F0115 capture\n");
        M11_GameView_Shutdown(&state);
        return 1;
    }
    M11_GameView_Shutdown(&state);
    puts("ok: real PC34 D0C F0115 material reaches and clears final M11 capture");
    return 0;
}
