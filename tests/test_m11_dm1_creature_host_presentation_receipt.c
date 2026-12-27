#include "m11_game_view.h"
#include "dm1_v1_creature_render_pc34_compat.h"
#include "render_sdl_m11.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char* pc34_graphics_path(void)
{
    static char path[2048];
    const char* root = getenv("FIRESTAFF_DM1_DATA_DIR");

    if (!root || !root[0]) return NULL;
    snprintf(path, sizeof(path), "%s/GRAPHICS.DAT", root);
    return path;
}

int main(void)
{
    const char* graphicsPath = pc34_graphics_path();
    M11_GameViewState state;
    M11_Dm1CreatureHostPresentationReceipt receipt;
    unsigned char framebuffer[320 * 200];
    unsigned char projected[224u * 136u * 4u];
    unsigned int projectedWidth = 0, projectedHeight = 0;
    unsigned char rgbPalette[256][3];
    unsigned char rgb6[256][3];

    if (!graphicsPath) {
        puts("SKIP: FIRESTAFF_DM1_DATA_DIR is not selected");
        return 0;
    }
    M11_GameView_Init(&state);
    if (!M11_AssetLoader_Init(&state.assetLoader, graphicsPath)) {
        fprintf(stderr, "configured PC34 GRAPHICS.DAT failed to load\n");
        M11_GameView_Shutdown(&state);
        return 1;
    }
    state.assetsAvailable = 1;
    state.sourceKind = M11_GAME_SOURCE_DIRECT_DUNGEON;

    /* The legacy viewport helper is intentionally test-only.  The real
     * production selector is dm1_creature_sprite_for_view(), which consumes
     * ReDMCSB G0219/G0243 native and derived indices.  Admit the full PC34
     * native corpus here so a single Mummy smoke check cannot hide a stale
     * source index. The Mummy draw below also exercises F0675 materialization
     * of a derived D2 surface; derived IDs are cache addresses, not required
     * GRAPHICS.DAT records. */
    {
        int creatureType;
        int depthIndex;
        for (creatureType = 0;
             creatureType < DM1_CREATURE_TYPE_COUNT;
             ++creatureType) {
            {
                const M11_AssetSlot *slot;
                const unsigned int nativeIndex = dm1_creature_native_sprite_for_view(
                    creatureType, 0, 0, 0);
                if (nativeIndex == 0u) {
                    fprintf(stderr,
                            "real PC34 creature type %d has no native source graphic\n",
                            creatureType);
                    M11_GameView_Shutdown(&state);
                    return 1;
                }
                slot = M11_AssetLoader_Load(&state.assetLoader, nativeIndex);
                if (!slot || !slot->loaded || !slot->pixels ||
                    slot->width == 0 || slot->height == 0) {
                    fprintf(stderr,
                            "real PC34 creature type %d native graphic %u has no decoded pixels\n",
                            creatureType, nativeIndex);
                    M11_GameView_Shutdown(&state);
                    return 1;
                }
            }
            for (depthIndex = 1; depthIndex < 3; ++depthIndex) {
                if (dm1_creature_sprite_for_view(
                        creatureType, depthIndex, 0, 0, 0, NULL) == 0u) {
                    fprintf(stderr,
                            "real PC34 creature type %d depth %d has no derived source index\n",
                            creatureType, depthIndex);
                    M11_GameView_Shutdown(&state);
                    return 1;
                }
            }
        }
    }
    memset(framebuffer, 0, sizeof(framebuffer));
    if (!M11_GameView_ProbeDrawDm1CreatureHostReceipt(
            &state, framebuffer, 320, 200)) {
        fprintf(stderr, "real PC34 F0115 creature blit failed\n");
        M11_GameView_Shutdown(&state);
        return 1;
    }
    memset(&receipt, 0, sizeof(receipt));
    M11_GameView_GetDm1CreatureHostPresentationReceipt(&receipt);
    {
        unsigned int i;
        for (i = 0; i < 256u; ++i) {
            rgb6[i][0] = (unsigned char)(i & 63u);
            rgb6[i][1] = (unsigned char)((i >> 2u) & 63u);
            rgb6[i][2] = (unsigned char)((i >> 4u) & 63u);
        }
        if (M11_Render_SetIndexedPaletteRgb6(rgb6) != M11_RENDER_OK) return 1;
    }
    if (!receipt.valid || !receipt.creatureLane ||
        receipt.creatureType != DM1_CREATURE_MUMMY || receipt.depthIndex != 1 ||
        receipt.graphicsId <= 0 || receipt.transparentColor < 0 ||
        receipt.destinationW <= 0 || receipt.destinationH <= 0 ||
        receipt.assetWidth <= 0 || receipt.assetHeight <= 0 ||
        receipt.paletteChecksum == 0) {
        fprintf(stderr, "real PC34 F0115 creature receipt incomplete\n");
        M11_GameView_Shutdown(&state);
        return 1;
    }
    if (!M11_GameView_CopyDm1CreatureProjectedRgba(
            &state, projected, sizeof(projected),
            &projectedWidth, &projectedHeight) ||
        projectedWidth != (unsigned int)receipt.destinationW ||
        projectedHeight != (unsigned int)receipt.destinationH ||
        M11_GameView_CopyDm1CreatureProjectedRgba(
            &state, projected, 1u, &projectedWidth, &projectedHeight)) {
        fprintf(stderr, "real PC34 creature projected copy failed\n");
        M11_GameView_Shutdown(&state);
        return 1;
    }
    if (!M11_Render_CopyIndexedPaletteRgb8(rgbPalette)) return 1;
    {
        unsigned int x, y, opaque = 0;
        for (y = 0; y < projectedHeight; ++y) for (x = 0; x < projectedWidth; ++x) {
            const unsigned int source = (y * projectedWidth + x) * 4u;
            const unsigned int target =
                (unsigned int)(receipt.destinationY + (int)y) * 320u +
                (unsigned int)(receipt.destinationX + (int)x);
            if (!projected[source + 3u]) continue;
            ++opaque;
            if (memcmp(projected + source,
                       rgbPalette[0x10u | (framebuffer[target] & 15u)], 3u)) {
                fprintf(stderr, "creature projected pixel differs from classic blit\n");
                M11_GameView_Shutdown(&state);
                return 1;
            }
        }
        if (!opaque) return 1;
    }
    M11_GameView_Shutdown(&state);
    puts("ok: real PC34 F0115 creature host material receipt");
    return 0;
}
