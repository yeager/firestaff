#include "dm1_modern_vexirk_palette.h"
#include "dm1_v1_creature_render_pc34_compat.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"

#include <stdio.h>
#include <math.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "Failed at line %d: %s\n", __LINE__, #condition); return 1; \
} } while (0)

int main(void)
{
    struct DungeonMapDesc_Compat map;
    Dm1ModernPrimitive p;
    uint8_t rgb6[256][3], remap[16];
    float color[3];
    memset(&map, 0, sizeof(map));
    memset(&p, 0, sizeof(p));
    p.kind = DM1_MODERN_CREATURE;
    p.sourceCreatureMesh = 1;
    p.sourceCreatureType = 14;
    map.creatureTypeCount = 2;
    map.allowedCreatureTypes[0] = 0;
    map.allowedCreatureTypes[1] = 14;
    CHECK(dm1_viewport_3d_build_pc34_indexed_palette_for_map(0, &map, rgb6));
    for (unsigned i = 0; i < 16; ++i) remap[i] = (uint8_t)i;
    CHECK(dm1_modern_bind_vexirk_palette(&p, rgb6, remap));
    CHECK(!memcmp(p.sourceVexirkRobeRgb6[0], rgb6[16 + 3], 3));
    CHECK(!memcmp(p.sourceVexirkRobeRgb6[1], rgb6[16 + 5], 3));
    p.creatureAttack = 1.0f;
    memcpy(remap, dm1_creature_palette_d2(), 16);
    remap[9] = 9;
    remap[10] = 10;
    CHECK(dm1_modern_bind_vexirk_palette(&p, rgb6, remap));
    CHECK(!memcmp(p.sourceVexirkRobeRgb6[0], rgb6[16 + remap[5]], 3));
    CHECK(!memcmp(p.sourceVexirkRobeRgb6[1], rgb6[16 + remap[8]], 3));
    dm1_modern_vexirk_robe_color(&p, 1, color);
    CHECK(fabsf(color[0] - dm1_modern_rgb6_linear(rgb6[16 + remap[8]][0])) < 0.00001f);
    /* A synthetic remap into an owned slot proves the binder reads the
     * map's active RGB, rather than a fixed palette or a global tint. */
    remap[5] = 10;
    CHECK(dm1_modern_bind_vexirk_palette(&p, rgb6, remap));
    CHECK(!memcmp(p.sourceVexirkRobeRgb6[0], rgb6[26], 3));
    CHECK(dm1_viewport_3d_build_pc34_indexed_palette_for_map(3, &map, rgb6));
    CHECK(dm1_modern_bind_vexirk_palette(&p, rgb6, remap));
    CHECK(!memcmp(p.sourceVexirkRobeRgb6[0], rgb6[26], 3));
    CHECK(memcmp(p.sourceVexirkRobeRgb6[0], (uint8_t[3]){0,0,0}, 3));
    uint8_t owned[3];
    memcpy(owned, p.sourceVexirkRobeRgb6[0], 3);
    map.creatureTypeCount = 0;
    CHECK(dm1_viewport_3d_build_pc34_indexed_palette_for_map(3, &map, rgb6));
    CHECK(dm1_modern_bind_vexirk_palette(&p, rgb6, remap));
    CHECK(memcmp(owned, p.sourceVexirkRobeRgb6[0], 3));
    p.sourceCreatureType = 13;
    CHECK(!dm1_modern_bind_vexirk_palette(&p, rgb6, remap));
    CHECK(!p.sourceVexirkPaletteValid);
    return 0;
}
