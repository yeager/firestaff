/* Every PC34 creature ID needs an identifiable volume, not a shared billboard.
 * IDs follow ReDMCSB CHAMPION.H C000..C026. */
#include "dm1_modern_creature_mesh.h"
#include "dm1_v1_creature_render_pc34_compat.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static DM1ModernCreatureMesh meshes[DM1_MODERN_CREATURE_TYPES];
static const struct { int id; const char *name; } catalog[] = {
    {DM1_CREATURE_GIANT_SCORPION, "Giant Scorpion"},
    {DM1_CREATURE_SWAMP_SLIME, "Swamp Slime"},
    {DM1_CREATURE_GIGGLER, "Giggler"},
    {DM1_CREATURE_WIZARD_EYE, "Wizard Eye"},
    {DM1_CREATURE_PAIN_RAT, "Pain Rat"},
    {DM1_CREATURE_RUSTER, "Ruster"},
    {DM1_CREATURE_SCREAMER, "Screamer"},
    {DM1_CREATURE_ROCKPILE, "Rockpile"},
    {DM1_CREATURE_GHOST, "Ghost"},
    {DM1_CREATURE_STONE_GOLEM, "Stone Golem"},
    {DM1_CREATURE_MUMMY, "Mummy"},
    {DM1_CREATURE_BLACK_FLAME, "Black Flame"},
    {DM1_CREATURE_SKELETON, "Skeleton"},
    {DM1_CREATURE_COUATL, "Couatl"},
    {DM1_CREATURE_VEXIRK, "Vexirk"},
    {DM1_CREATURE_MAGENTA_WORM, "Magenta Worm"},
    {DM1_CREATURE_TROLIN, "Trolin"},
    {DM1_CREATURE_GIANT_WASP, "Giant Wasp"},
    {DM1_CREATURE_ANIMATED_ARMOUR, "Animated Armour"},
    {DM1_CREATURE_MATERIALIZER, "Materializer"},
    {DM1_CREATURE_WATER_ELEMENTAL, "Water Elemental"},
    {DM1_CREATURE_OITU, "Oitu"},
    {DM1_CREATURE_DEMON, "Demon"},
    {DM1_CREATURE_LORD_CHAOS, "Lord Chaos"},
    {DM1_CREATURE_RED_DRAGON, "Red Dragon"},
    {DM1_CREATURE_LORD_ORDER, "Lord Order"},
    {DM1_CREATURE_GREY_LORD, "Grey Lord"}
};

static int same_geometry(const DM1ModernCreatureMesh *a,
                         const DM1ModernCreatureMesh *b)
{
    if (a->vertexCount != b->vertexCount || a->indexCount != b->indexCount)
        return 0;
    for (unsigned i = 0; i < a->vertexCount; ++i) {
        const DM1ModernCreatureVertex *x = &a->vertices[i], *y = &b->vertices[i];
        if (fabsf(x->x-y->x) > 0.0001f || fabsf(x->y-y->y) > 0.0001f ||
            fabsf(x->z-y->z) > 0.0001f) return 0;
    }
    return 1;
}

int main(void)
{
    _Static_assert(DM1_CREATURE_TYPE_COUNT == DM1_MODERN_CREATURE_TYPES,
                   "Modern must cover every source creature");
    _Static_assert(sizeof(catalog)/sizeof(catalog[0]) == DM1_CREATURE_TYPE_COUNT,
                   "Catalog must cover every source creature");
    for (int i = 0; i < DM1_CREATURE_TYPE_COUNT; ++i) {
        const char *name = dm1_modern_creature_name(i);
        if (catalog[i].id != i || !name || strcmp(name, catalog[i].name) ||
            !dm1_modern_creature_mesh_build(i, 0.4f, &meshes[i]) ||
            !meshes[i].vertexCount || !meshes[i].indexCount) {
            fprintf(stderr, "Invalid source creature %d\n", i);
            return 1;
        }
        for (int j = 0; j < i; ++j) {
            if (same_geometry(&meshes[i], &meshes[j])) {
                fprintf(stderr, "Shared geometry for %s and %s\n",
                        name, catalog[j].name);
                return 1;
            }
        }
    }
    puts("PASS distinct 3D geometry for all PC34 creature IDs");
    return 0;
}
