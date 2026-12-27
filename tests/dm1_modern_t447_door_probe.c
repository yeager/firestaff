#include "dm1_modern_t447_door_probe.h"
#include "asset_loader_m11.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum { PAGE = 320 * 200 };

typedef struct SourceAsset {
    const M11_AssetSlot *slot;
    uint8_t *original;
    size_t count;
} SourceAsset;

int dm1_modern_t447_door_probe(M11_GameViewState *state,
    Dm1ModernT447DoorProbeResult *out,
    uint8_t *finalMask, size_t maskCapacity)
{
    uint8_t *base = NULL, *variant[2] = {NULL, NULL}, *restored = NULL;
    uint8_t owned[PAGE] = {0};
    M11_Dm1DoorHostPresentationReceipt door = {0};
    SourceAsset assets[3] = {{0}};
    int assetCount = 0, ok = 0;
    if (!state || !out || (finalMask && maskCapacity < PAGE) ||
        state->world.gameTick != 447u ||
        state->world.party.mapIndex != 1 ||
        state->world.party.mapX != 6 || state->world.party.mapY != 0 ||
        state->world.party.direction != 2) return 0;
    memset(out, 0, sizeof(*out));
    base = malloc(PAGE); restored = malloc(PAGE);
    variant[0] = malloc(PAGE); variant[1] = malloc(PAGE);
    if (!base || !restored || !variant[0] || !variant[1]) goto done;
    M11_GameView_Draw(state, base, 320, 200);
    M11_GameView_GetDm1DoorHostPresentationReceipt(&door);
    if (!door.valid || door.depthIndex != 0 || door.doorState != 0 ||
        door.panelVisible || door.frameCount != 3 || door.blitCount != 3)
        goto done;
    for (int i = 0; i < 3; ++i) {
        const M11_AssetSlot *slot;
        int found = 0;
        out->graphic[i] = door.graphicsId[i];
        out->x[i] = door.destinationX[i];
        out->y[i] = door.destinationY[i];
        out->width[i] = door.width[i];
        out->height[i] = door.height[i];
        if (out->x[i] < 0 || out->y[i] < 0 ||
            out->width[i] < 1 || out->height[i] < 1 ||
            out->x[i] + out->width[i] > 320 ||
            out->y[i] + out->height[i] > 200) goto done;
        for (int j = 0; j < assetCount; ++j)
            found |= assets[j].slot &&
                assets[j].slot->graphicIndex == (unsigned)door.graphicsId[i];
        if (found) continue;
        slot = M11_AssetLoader_Load(&state->assetLoader,
            (unsigned)door.graphicsId[i]);
        if (!slot || !slot->pixels || !slot->width || !slot->height ||
            slot->width > 1024u || slot->height > 1024u) goto done;
        assets[assetCount].slot = slot;
        assets[assetCount].count = (size_t)slot->width * slot->height;
        assets[assetCount].original = malloc(assets[assetCount].count);
        if (!assets[assetCount].original) goto done;
        memcpy(assets[assetCount].original, slot->pixels,
            assets[assetCount].count);
        ++assetCount;
    }
    /* ReDMCSB DUNVIEW.C F0104/F0111 draws D1C door frames before the
     * foreground F0115 Thing pass. Distinct in-memory source colors expose
     * which frame pixels survive the completed source compositor. */
    for (int pass = 0; pass < 2; ++pass) {
        uint8_t marker = pass ? 15u : 0u;
        for (int j = 0; j < assetCount; ++j)
            for (size_t k = 0; k < assets[j].count; ++k)
                assets[j].slot->pixels[k] =
                    assets[j].original[k] == 10u ? 10u : marker;
        M11_GameView_Draw(state, variant[pass], 320, 200);
    }
    for (int i = 0; i < 3; ++i)
        for (int y = out->y[i]; y < out->y[i] + out->height[i]; ++y)
            for (int x = out->x[i]; x < out->x[i] + out->width[i]; ++x) {
                size_t at = (size_t)y * 320u + (size_t)x;
                if (variant[0][at] == variant[1][at]) continue;
                ++out->finalOwned[i];
                if (!owned[at]) { owned[at] = 1; ++out->unionOwned; }
            }
    /* Public PC34 T447 receipt: the open door leaves a substantial stone
     * frame in the final viewport. The panel is absent, not the frame. */
    ok = out->graphic[0] == 91 && out->graphic[1] == 87 &&
         out->graphic[2] == 87 &&
         out->finalOwned[0] == 406u && out->finalOwned[1] == 2308u &&
         out->finalOwned[2] == 2248u && out->unionOwned == 4916u;
    if (ok && finalMask) memcpy(finalMask, owned, PAGE);
done:
    for (int j = 0; j < assetCount; ++j)
        if (assets[j].slot && assets[j].original)
            memcpy(assets[j].slot->pixels, assets[j].original,
                assets[j].count);
    if (assetCount && base && restored) {
        M11_GameView_Draw(state, restored, 320, 200);
        if (memcmp(base, restored, PAGE) != 0) ok = 0;
    }
    for (int j = 0; j < assetCount; ++j) free(assets[j].original);
    free(base); free(variant[0]); free(variant[1]); free(restored);
    return ok;
}
