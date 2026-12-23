#include "dm1_modern_t447_wall_probe.h"
#include "asset_loader_m11.h"
#include <stdlib.h>
#include <string.h>

enum { PAGE = 320 * 200, WALL_GRAPHICS = 15 };

typedef struct WallAsset {
    const M11_AssetSlot *slot;
    uint8_t *original;
    size_t count;
} WallAsset;

static int probe_background(M11_GameViewState *state, unsigned graphic,
    uint8_t *mask, unsigned *outOwned)
{
    const M11_AssetSlot *slot = M11_AssetLoader_Load(
        &state->assetLoader, graphic);
    uint8_t *original = NULL, *variant[2] = {NULL, NULL};
    size_t count;
    int ok = 0;
    if (!slot || !slot->pixels || !slot->width || !slot->height ||
        slot->width > 1024u || slot->height > 1024u) return 0;
    count = (size_t)slot->width * slot->height;
    original = malloc(count);
    variant[0] = malloc(PAGE); variant[1] = malloc(PAGE);
    if (!original || !variant[0] || !variant[1]) goto done;
    memcpy(original, slot->pixels, count);
    memset(mask, 0, PAGE);
    *outOwned = 0;
    for (int pass = 0; pass < 2; ++pass) {
        uint8_t marker = pass ? 15u : 0u;
        for (size_t i = 0; i < count; ++i)
            slot->pixels[i] = marker;
        M11_GameView_Draw(state, variant[pass], 320, 200);
    }
    for (int y = 33; y < 169; ++y) for (int x = 0; x < 224; ++x) {
        size_t at = (size_t)y * 320u + x;
        if (variant[0][at] != variant[1][at]) {
            mask[at] = 1u;
            ++*outOwned;
        }
    }
    ok = 1;
done:
    if (original) memcpy(slot->pixels, original, count);
    free(original); free(variant[0]); free(variant[1]);
    return ok;
}

int dm1_modern_t447_wall_probe(M11_GameViewState *state,
    Dm1ModernT447WallProbeResult *out, uint8_t *finalMask,
    uint8_t *floorMask, uint8_t *ceilingMask, size_t maskCapacity)
{
    WallAsset assets[WALL_GRAPHICS] = {{0}};
    uint8_t *base = NULL, *variant[2] = {NULL, NULL}, *restored = NULL;
    int ok = 0;
    if (!state || !out || !finalMask || !floorMask || !ceilingMask ||
        maskCapacity < PAGE ||
        state->world.gameTick != 447u || state->world.party.mapIndex != 1 ||
        state->world.party.mapX != 6 || state->world.party.mapY != 0 ||
        state->world.party.direction != 2) return 0;
    memset(out, 0, sizeof(*out));
    memset(finalMask, 0, PAGE);
    out->wallSet = state->world.dungeon->maps[1].wallSet;
    out->floorSet = state->world.dungeon->maps[1].floorSet;
    if (out->wallSet < 0 || out->wallSet > 3 ||
        out->floorSet < 0 || out->floorSet > 3) return 0;
    base = malloc(PAGE); restored = malloc(PAGE);
    variant[0] = malloc(PAGE); variant[1] = malloc(PAGE);
    if (!base || !restored || !variant[0] || !variant[1]) goto done;
    M11_GameView_Draw(state, base, 320, 200);
    /* ReDMCSB DUNVIEW.C F0096/F0104 selects the fifteen wall-face records
     * G93..G107 from M646 plus 40 records per current map wall set. */
    for (int i = 0; i < WALL_GRAPHICS; ++i) {
        unsigned graphic = (unsigned)(93 + 40 * out->wallSet + i);
        const M11_AssetSlot *slot = M11_AssetLoader_Load(
            &state->assetLoader, graphic);
        if (!slot || !slot->pixels || !slot->width || !slot->height ||
            slot->width > 1024u || slot->height > 1024u) goto done;
        assets[i].slot = slot;
        assets[i].count = (size_t)slot->width * slot->height;
        assets[i].original = malloc(assets[i].count);
        if (!assets[i].original) goto done;
        memcpy(assets[i].original, slot->pixels, assets[i].count);
        ++out->loadedGraphics;
    }
    for (int pass = 0; pass < 2; ++pass) {
        uint8_t marker = pass ? 15u : 0u;
        for (int i = 0; i < WALL_GRAPHICS; ++i)
            for (size_t j = 0; j < assets[i].count; ++j)
                assets[i].slot->pixels[j] =
                    assets[i].original[j] == 10u ? 10u : marker;
        M11_GameView_Draw(state, variant[pass], 320, 200);
    }
    for (int y = 33; y < 169; ++y) for (int x = 0; x < 224; ++x) {
        size_t at = (size_t)y * 320u + x;
        if (variant[0][at] != variant[1][at]) {
            finalMask[at] = 1u;
            ++out->finalOwned;
        }
    }
    for (int i = 0; i < WALL_GRAPHICS; ++i)
        memcpy(assets[i].slot->pixels, assets[i].original, assets[i].count);
    ok = out->loadedGraphics == WALL_GRAPHICS && out->finalOwned > 0u &&
        probe_background(state, (unsigned)(78 + out->floorSet * 2),
            floorMask, &out->floorOwned) &&
        probe_background(state, (unsigned)(79 + out->floorSet * 2),
            ceilingMask, &out->ceilingOwned);
done:
    for (int i = 0; i < WALL_GRAPHICS; ++i)
        if (assets[i].slot && assets[i].original)
            memcpy(assets[i].slot->pixels, assets[i].original, assets[i].count);
    if (base && restored) {
        M11_GameView_Draw(state, restored, 320, 200);
        if (memcmp(base, restored, PAGE) != 0) ok = 0;
    }
    for (int i = 0; i < WALL_GRAPHICS; ++i) free(assets[i].original);
    free(base); free(variant[0]); free(variant[1]); free(restored);
    return ok;
}
