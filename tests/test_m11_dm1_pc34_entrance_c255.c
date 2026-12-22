/* F0797's transient C255 must not modify the live campaign or its caches. */
#include "m11_game_view.h"
#include "memory_graphics_dat_pc34_compat.h"
#include "vga_palette_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static M11_GameViewState state;
static M11_AssetSlot cache[M11_ASSET_CACHE_SLOTS];
static unsigned char first[136 * 225], second[136 * 225];

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    struct MemoryGraphicsDatState_Compat stream;
    struct MemoryGraphicsDatState_Compat *live;
    struct DungeonDatState_Compat *dungeon;
    struct DungeonThings_Compat *things;
    int x, y, direction, map, used, i, varied = 0, ok = 0;
    long position;
    FILE *media;
    if (!archive || !archive[0] || !(media = fopen(archive, "rb"))) {
        puts("skip: DM1 PC34 archive is not available");
        return 77;
    }
    fclose(media);
    M11_GameView_Init(&state);
    if (!M11_GameView_StartDm1(&state, archive)) goto done;
    live = (struct MemoryGraphicsDatState_Compat *)state.assetLoader.fileState;
    if (!live || (!live->file && !live->memoryData)) goto done;
    stream = *live;
    position = live->file ? ftell(live->file) : -1;
    dungeon = state.world.dungeon;
    things = state.world.things;
    x = state.world.party.mapX;
    y = state.world.party.mapY;
    map = state.world.party.mapIndex;
    direction = state.world.party.direction;
    used = state.assetLoader.cacheUsed;
    memcpy(cache, state.assetLoader.cache, sizeof(cache));
    /* A full live cache must not prevent the private render or be modified. */
    state.assetLoader.cacheUsed = M11_ASSET_CACHE_SLOTS;
    memset(first, 0xff, sizeof(first));
    memset(second, 0xff, sizeof(second));
    if (M11_GameView_RenderDm1Pc34EntranceC255(&state, first, 135u * 225u + 223u, 225) ||
        !M11_GameView_RenderDm1Pc34EntranceC255(&state, first, sizeof(first), 225) ||
        !M11_GameView_RenderDm1Pc34EntranceC255(&state, second, sizeof(second), 225))
        goto restore;
    if (state.world.dungeon != dungeon || state.world.things != things ||
        state.world.party.mapX != x || state.world.party.mapY != y ||
        state.world.party.mapIndex != map || state.world.party.direction != direction ||
        state.assetLoader.cacheUsed != M11_ASSET_CACHE_SLOTS ||
        memcmp(cache, state.assetLoader.cache, sizeof(cache)) ||
        memcmp(&stream, live, sizeof(stream)) ||
        (live->file && ftell(live->file) != position) ||
        memcmp(first, second, sizeof(first))) goto restore;
    for (i = 0; i < 136; ++i) {
        int col;
        if (first[i * 225 + 224] != 0xff) goto restore;
        for (col = 0; col < 224; ++col)
            if (first[i * 225 + col] != first[0]) varied = 1;
    }
    ok = varied;
    if (ok && getenv("FIRESTAFF_TEST_C255_REFERENCE_PPM")) {
        /* Local DOSBox-X capture only. Never commit the original frame. */
        static const char header[] = "P6\n224 136\n255\n";
        char actual_header[sizeof(header) - 1];
        FILE *reference = fopen(getenv("FIRESTAFF_TEST_C255_REFERENCE_PPM"), "rb");
        int mismatches = 0;
        if (!reference || fread(actual_header, 1, sizeof(actual_header), reference) !=
                sizeof(actual_header) || memcmp(actual_header, header, sizeof(actual_header))) ok = 0;
        if (ok) for (int row = 0; row < 136; ++row)
            for (int col = 0; col < 224; ++col) {
                unsigned char rgb[3];
                unsigned char index = first[row * 225 + col];
                const unsigned char *expected = F9011_VGA_GetSpecialColorRgb_Compat(
                    index & 15u, VGA_PALETTE_PC34_SPECIAL_ENTRANCE);
                if (fread(rgb, 1, sizeof(rgb), reference) != sizeof(rgb) ||
                    index < 16u || index > 31u || !expected || memcmp(rgb, expected, 3))
                    ++mismatches;
            }
        if (reference) {
            if (fgetc(reference) != EOF) ok = 0;
            fclose(reference);
        }
        if (mismatches) ok = 0;
        fprintf(stderr, "DM1 PC34 entrance matched-frame differing pixels: %d / 30464\n", mismatches);
    }
restore:
    state.assetLoader.cacheUsed = used;
done:
    M11_GameView_Shutdown(&state);
    if (!ok) fprintf(stderr, "FAIL: isolated DM1 PC34 C255 render\n");
    return ok ? 0 : 1;
}
