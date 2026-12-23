#include "dm1_modern_t447_item_probe.h"
#include "asset_loader_m11.h"
#include "render_sdl_m11.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { PAGE = 320 * 200, MAX_RECT = 224 * 136 };

int dm1_modern_t447_item_probe(M11_GameViewState *state,
    Dm1ModernT447ItemProbeResult *out)
{
    uint8_t *base = NULL, *variant[2] = {NULL, NULL}, *restored = NULL;
    uint8_t *original = NULL;
    uint8_t projected[MAX_RECT], changed[2][MAX_RECT];
    uint8_t rgba[MAX_RECT * 4];
    uint8_t creatureRgba[64u * 82u * 4u];
    M11_Dm1FloorItemHostPresentationReceipt item = {0};
    M11_Dm1CreatureHostPresentationReceipt creature = {0};
    const M11_AssetSlot *slot = NULL;
    unsigned int width = 0, height = 0, spriteW = 0, spriteH = 0;
    unsigned int creatureW = 0, creatureH = 0;
    unsigned int opaque = 0, owned = 0, covered = 0, mummyCovered = 0;
    int transparent = -1, ok = 0;
    size_t sourceCount = 0;
    if (!state || !out || state->world.gameTick != 447u ||
        state->world.party.mapIndex != 1 ||
        state->world.party.mapX != 6 || state->world.party.mapY != 0 ||
        state->world.party.direction != 2) return 0;
    memset(out, 0, sizeof(*out));
    base = malloc(PAGE); restored = malloc(PAGE);
    variant[0] = malloc(PAGE); variant[1] = malloc(PAGE);
    if (!base || !restored || !variant[0] || !variant[1]) goto done;
    M11_GameView_Draw(state, base, 320, 200);
    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&item);
    M11_GameView_GetDm1CreatureHostPresentationReceipt(&creature);
    if (!item.valid || !item.floorItemLane || item.graphicsId != 500 ||
        item.sourceThing != 0xdc1du || item.sourceMapIndex != 1 ||
        item.sourceMapX != 6 || item.sourceMapY != 3 ||
        item.sourceCell != 3 ||
        item.destinationX != 110 || item.destinationY != 99 ||
        item.destinationW != 17 || item.destinationH != 3 ||
        !item.sourceThing || !creature.valid ||
        creature.groupThing != 0x10a9u ||
        creature.destinationW != 64 || creature.destinationH != 82 ||
        !M11_GameView_CopyDm1CreatureProjectedRgba(state, creatureRgba,
            sizeof(creatureRgba), &creatureW, &creatureH) ||
        creatureW != 64u || creatureH != 82u ||
        !M11_GameView_CopyDm1FloorItemProjectedIndexed(state, projected,
            sizeof(projected), &width, &height, &transparent) ||
        width != 17u || height != 3u || transparent != 10 ||
        !M11_GameView_CopyDm1FloorItemProjectedRgba(state, rgba,
            sizeof(rgba), &spriteW, &spriteH) ||
        spriteW != width || spriteH != height) goto done;
    slot = M11_AssetLoader_Load(&state->assetLoader, 500);
    if (!slot || !slot->pixels || !slot->width || !slot->height ||
        slot->width > 1024u || slot->height > 1024u ||
        slot->width > SIZE_MAX / slot->height) goto done;
    sourceCount = (size_t)slot->width * slot->height;
    original = malloc(sourceCount);
    if (!original) goto done;
    memcpy(original, slot->pixels, sourceCount);
    /* ReDMCSB DUNVIEW.C F0115 selects the floor Thing, F0129 derives its
     * depth bitmap, and F0791 copies C10-masked pixels before the nearer
     * creature pass. Two marker colors distinguish final ownership from a
     * coincidental equal-index pixel after that later source composition. */
    for (int pass = 0; pass < 2; ++pass) {
        uint8_t marker = pass ? 15u : 0u;
        unsigned int w = 0, h = 0;
        int key = -1;
        for (size_t i = 0; i < sourceCount; ++i)
            slot->pixels[i] = original[i] == 10u ? 10u : marker;
        M11_GameView_Draw(state, variant[pass], 320, 200);
        if (!M11_GameView_CopyDm1FloorItemProjectedIndexed(state,
                changed[pass], sizeof(changed[pass]), &w, &h, &key) ||
            w != width || h != height || key != transparent) goto done;
    }
    for (unsigned int i = 0; i < width * height; ++i) {
        unsigned int x = i % width, y = i / width;
        int pageX = item.destinationX + (int)x;
        int pageY = item.destinationY + (int)y;
        size_t pageAt = (size_t)pageY * 320u + (size_t)pageX;
        int creatureX = pageX - creature.destinationX;
        int creatureY = pageY - creature.destinationY;
        if (projected[i] == (uint8_t)transparent) {
            if (rgba[i * 4u + 3u]) goto done;
            continue;
        }
        ++opaque;
        if (!rgba[i * 4u + 3u] || changed[0][i] == transparent ||
            changed[1][i] == transparent || changed[0][i] == changed[1][i])
            goto done;
        if (variant[0][pageAt] != variant[1][pageAt]) {
            if (variant[0][pageAt] != (uint8_t)(16u | changed[0][i]) ||
                variant[1][pageAt] != (uint8_t)(16u | changed[1][i]))
                goto done;
            ++owned;
        } else {
            ++covered;
            if (creatureX >= 0 && creatureY >= 0 &&
                creatureX < creature.destinationW &&
                creatureY < creature.destinationH &&
                creatureRgba[((size_t)creatureY * creatureW +
                    (size_t)creatureX) * 4u + 3u]) ++mummyCovered;
        }
    }
    out->sourceThing = item.sourceThing;
    out->sourceX = item.sourceMapX;
    out->sourceY = item.sourceMapY;
    out->sourceCell = item.sourceCell;
    out->projectedOpaque = opaque;
    out->finalOwned = owned;
    out->finalCovered = covered;
    out->mummyCovered = mummyCovered;
    ok = 1;
done:
    if (original && slot && slot->pixels) {
        memcpy(slot->pixels, original, sourceCount);
        M11_GameView_Draw(state, restored, 320, 200);
        if (!base || memcmp(base, restored, PAGE) != 0) ok = 0;
    }
    free(base); free(variant[0]); free(variant[1]); free(restored);
    free(original);
    return ok;
}
