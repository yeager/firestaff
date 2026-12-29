#include "m11_game_view.h"
#include "dm1_modern_door_bitmap.h"
#include "../src/engine/dm1_modern_sunlight.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 320, H = 200, N = W * H };

/* Controlled aperture only. F0112 does not identify a sky on this map.
 * Send rays through all visible C696 texel centres in both directions. */
static int check_grate_shadows(const M11_AssetSlot *panel, uint8_t rawSquare)
{
    static uint8_t rgba[96 * 88 * 4];
    Dm1ModernScene *s = calloc(1, sizeof(*s));
    static const int expectedHoles[] = {7276, 6175, 5013, 3802};
    int mismatches = 0;
    if (!s) return 0;
    for (int i = 0; i < 96 * 88; ++i)
        rgba[4 * i + 3] = panel->pixels[i] == 10 ? 0 : 255;
    s->solid[9][5] = 1;
    s->sourceClass[9][5] = 4;
    s->sourceDoor[9][5] = (Dm1ModernSourceDoor){
        1, rawSquare, 1, 0, 0, 1, 0, 0, {248, 247, 246}, 15, 0, 4};
    s->materials[15].albedo = (Dm1ModernTexture){rgba, 96, 88, 384};
    s->lightIntensity = s->lightDirection[1] = 1;
    s->skyAperture.minX = 4;
    s->skyAperture.maxX = 7;
    s->skyAperture.minZ = 9;
    s->skyAperture.maxZ = 10;
    memset(s->skyAperture.transmission, 255, sizeof(s->skyAperture.transmission));
    /* The reference uses the same F0635 zone clip as the visible slab,
     * independent of the light ray's arithmetic for the lifted rows. */
    for (int state = 4; state >= 1; --state) {
        Dm1ModernDoorZoneBlit slice[2];
        int holes = 0;
        if (dm1_modern_door_pc34_zone_blits(0, state, 1, 96, 88, slice) != 1 ||
            slice->dstY > 16 || slice->width != 96) {
            free(s);
            return 0;
        }
        s->sourceDoor[9][5].rawSquare = (rawSquare & ~7) | state;
        s->sourceDoor[9][5].panelPreviewDoorState = state;
        for (int v = 0; v < 86; ++v) for (int u = 0; u < 96; ++u) {
            int y = v + 16 - slice->dstY;
            int hole = y >= slice->height || panel->pixels[(slice->srcY + y) * 96 + u] == 10;
            float rise = (0.5f - 0.2845f + 0.4705f * (v + 0.5f) / 86) / 0.75f;
            holes += hole;
            for (int sign = -1; sign <= 1; sign += 2) {
                float p[] = {5.5f - sign * 0.25f, 0.5f - rise,
                             9.7625f - 0.525f * (u + 0.5f) / 96};
                s->lightDirection[0] = sign / rise;
                mismatches += dm1_modern_sun_surface(s, p) != hole;
            }
        }
        printf("G248 state %d holes=%d opaque=%d bidirectional errors=%d\n",
               state, holes, 96 * 86 - holes, mismatches);
        if (holes != expectedHoles[state - 1]) ++mismatches;
    }
    free(s);
    return !mismatches;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    M11_GameViewState *view = NULL;
    uint8_t *closed = NULL, *open = NULL;
    struct DungeonMapTiles_Compat *tiles;
    const struct DungeonMapDesc_Compat *map;
    const M11_AssetSlot *panel;
    unsigned char *door;
    unsigned short doorThing;
    int result = 1, transparent = 0, same = 0, orange = 0;
    if (!archive || !archive[0]) { puts("SKIP: PC34 archive unset"); return 0; }
    view = (M11_GameViewState *)calloc(1, sizeof(*view));
    closed = (uint8_t *)calloc(N, 1);
    open = (uint8_t *)calloc(N, 1);
    if (!view || !closed || !open) goto done;
    M11_GameView_Init(view);
    if (!M11_GameView_StartDm1(view, archive) || !view->world.dungeon ||
        !view->world.dungeon->maps || !view->world.dungeon->tiles) goto done;
    map = &view->world.dungeon->maps[0];
    tiles = &view->world.dungeon->tiles[0];
    if (map->width <= 6 || map->height <= 9 || !tiles->squareData) goto done;
    door = &tiles->squareData[5 * map->height + 9];
    if (*door != 0x94u) goto done;
    doorThing = F0511_DUNGEON_GetSquareFirstThing_Compat(
        view->world.dungeon, view->world.things, 0, 5, 9);
    if (THING_GET_TYPE(doorThing) != THING_TYPE_DOOR ||
        THING_GET_INDEX(doorThing) >= (unsigned)view->world.things->doorCount ||
        !view->world.things->doors[THING_GET_INDEX(doorThing)].vertical ||
        view->world.things->doors[THING_GET_INDEX(doorThing)].type != 0 ||
        dm1_v1_door_panel_graphic_for_current_map_depth_pc34(
            view->world.dungeon, 0, 0, 0) != 248) goto done;
    panel = M11_AssetLoader_Load(&view->assetLoader, 248);
    if (!panel || panel->width != 96 || panel->height != 88) goto done;
    if (!check_grate_shadows(panel, *door)) goto done;
    view->world.party.mapIndex = view->world.partyMapIndex = 0;
    view->world.party.mapX = 6;
    view->world.party.mapY = 9;
    view->world.party.direction = 3;
    M11_GameView_Draw(view, closed, W, H);
    /* Controlled source-state comparison: preserve original map/media,
     * change only the source door travel byte for an open background. */
    *door = 0x90u;
    M11_GameView_Draw(view, open, W, H);
    *door = 0x94u;
    for (int y = 72; y < 94; ++y) for (int x = 92; x < 132; ++x) {
        size_t index = (size_t)y * W + x;
        unsigned srcX = (unsigned)(x - 64), srcY = (unsigned)(y - 48);
        if (panel->pixels[(size_t)srcY * 96 + srcX] != 10u) continue;
        ++transparent;
        same += closed[index] == open[index];
        /* LIGHT0 palette dark orange is source index 3 in this region. */
        orange += (closed[index] & 15u) == 3u;
    }
    printf("closed G248 transparent ornament rect=%d matching open=%d orange=%d\n",
           transparent, same, orange);
    if (transparent != 498 || same != 438 || orange != 71) goto done;
    result = 0;
done:
    if (view) { M11_GameView_Shutdown(view); free(view); }
    free(closed); free(open);
    return result;
}
