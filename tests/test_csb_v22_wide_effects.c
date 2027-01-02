#include "csb_v22_wide_effects.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read_square(void *context, int level, int x, int y)
{
    return csb_v1_dungeon_f0151_get_square_pc34(context, level, x, y);
}

static int check_one(const CSB_V22_WideThings *things, int index,
                     const CSB_V22_WideCells *cells, int dir)
{
    const CSB_V22_SceneThing *t = &things->items[index];
    CSB_V22_SceneThing source = *t;
    CSB_V22_WideEffectPlacement p;
    int visible = 0, mirror = 0, scale = 0;
    float x = 0, z = 0;
    int extra = source.view_square == CSB_V22_NO_SOURCE_VIEW_SQUARE;
    if (extra) {
        static const int squares[5] = {0, 3, 6, 11, 16};
        source.view_square = squares[source.depth];
    }
    switch (source.type) {
    case 7:
        if (!csb_v22_scene_scroll_position_pc34(&source, dir, &visible, &x, &z)) return 0;
        break;
    case 9:
        if (!csb_v22_scene_chest_position_pc34(&source, dir, &visible, &mirror, &x, &z)) return 0;
        break;
    case 14:
        if (!csb_v22_scene_projectile_position_pc34(&source, dir, &visible, &x, &z)) return 0;
        break;
    case 15:
        if (!csb_v22_scene_explosion_position_pc34(&source, dir, &visible, &x, &z) ||
            !(scale = csb_v22_scene_explosion_scale_pc34(&source))) return 0;
        break;
    default: return 0;
    }
    if (!csb_v22_wide_effect_placement(things, index, cells, dir, &p) ||
        p.type != t->type || p.visible != (extra ? 1 : visible) ||
        p.x != x || p.z != z || p.explosion_scale != scale) return 0;
    if (extra && t->type == 9) {
        int c = (t->cell - dir + 4) & 3;
        mirror = t->lateral > 0 || (t->lateral == 0 && (c == 1 || c == 2));
    }
    return p.mirror == mirror;
}

static int local(void)
{
    CSB_V22_WideThings things = {0};
    CSB_V22_WideCells cells = {0};
    CSB_V22_WideEffectPlacement output, saved;
    static const int types[] = {7, 9, 14, 15};
    things.count = cells.count = 1;
    for (int sq = 0; sq <= CSB_V22_SCENE_SNAPSHOT_CELLS; ++sq) {
        CSB_V22_SceneCell local_cell = {2, 4};
        if (sq < CSB_V22_SCENE_SNAPSHOT_CELLS &&
            !csb_v22_scene_cell_from_pc34_view_square(sq, &local_cell)) return 0;
        cells.cells[0].depth = things.items[0].depth = local_cell.depth;
        cells.cells[0].lateral = things.items[0].lateral = local_cell.lateral;
        things.items[0].view_square = sq == CSB_V22_SCENE_SNAPSHOT_CELLS
            ? CSB_V22_NO_SOURCE_VIEW_SQUARE : sq;
        for (int d = 0; d < 4; ++d) for (int c = 0; c < 4; ++c)
            for (unsigned k = 0; k < sizeof(types)/sizeof(types[0]); ++k)
                for (int a = 0; a < 4; ++a) {
                    things.items[0].type = types[k];
                    things.items[0].cell = c;
                    things.items[0].explosion_centered = a & 1;
                    things.items[0].explosion_attack = a * 80;
                    if (sq == 0 && types[k] == 15) continue;
                    if (!check_one(&things, 0, &cells, d)) return 0;
                }
    }
    memset(&output, 0x5a, sizeof(output)); saved = output;
    things.items[0].type = 15; things.items[0].explosion_centered = 2;
    if (csb_v22_wide_effect_placement(&things, 0, &cells, 0, &output) ||
        memcmp(&output, &saved, sizeof(output))) return 0;
    things.items[0].explosion_centered = 0;
    things.items[0].explosion_type = 50;
    if (csb_v22_wide_effect_placement(&things, 0, &cells, 0, &output) ||
        memcmp(&output, &saved, sizeof(output))) return 0;
    things.items[0].type = 7; things.items[0].object_subtype = 1;
    if (csb_v22_wide_effect_placement(&things, 0, &cells, 0, &output) ||
        memcmp(&output, &saved, sizeof(output))) return 0;
    return 1;
}

static int original(const char *path)
{
    CSB_V1_DungeonData dungeon = {0};
    CSB_V22_SceneSnapshot snapshot;
    CSB_V22_WideCells cells;
    CSB_V22_WideThings things;
    static const int types[] = {7, 9, 14, 15};
    int central = 0, extra = 0, ok = 0;
    FILE *f;
    if (!path || !(f = fopen(path, "rb"))) return 77;
    fclose(f);
    if (csb_v1_dungeon_load_from_file(&dungeon, path)) return 1;
    for (int level = 0; level < dungeon.level_count && (central < 8 || extra < 8); ++level)
        for (int x = 0; x < dungeon.level_widths[level] && (central < 8 || extra < 8); ++x)
            for (int y = 0; y < dungeon.level_heights[level] && (central < 8 || extra < 8); ++y)
                for (int dir = 0; dir < 4 && (central < 8 || extra < 8); ++dir) {
                    if (!csb_v22_scene_snapshot_build(read_square, &dungeon, level,
                            x, y, dir, &snapshot) ||
                        !csb_v22_wide_cells_build(read_square, &dungeon, level,
                            x, y, dir, 32, 9, &cells) ||
                        !csb_v22_wide_things_collect_pc34(&dungeon, &cells,
                            &snapshot, &things)) goto done;
                    for (int i = 0; i < things.count; ++i) {
                        CSB_V22_SceneThing saved = things.items[i];
                        if (saved.view_square == 0) continue;
                        /* Substitute effect types at authentic Thing locations.
                         * The initial dungeon need not contain live C14/C15. */
                        for (unsigned k = 0; k < sizeof(types)/sizeof(types[0]); ++k) {
                            things.items[i].type = types[k];
                            things.items[i].object_subtype = 0;
                            things.items[i].explosion_type = 0;
                            things.items[i].explosion_centered = k & 1u;
                            things.items[i].explosion_attack = 160;
                            if (!check_one(&things, i, &cells, dir)) goto done;
                        }
                        things.items[i] = saved;
                        if (saved.view_square == CSB_V22_NO_SOURCE_VIEW_SQUARE) ++extra;
                        else ++central;
                    }
                }
    ok = central >= 8 && extra >= 8;
done:
    csb_v1_dungeon_free(&dungeon);
    printf("F31 controlled effect placements: central=%d extra=%d\n", central, extra);
    return ok ? 0 : 1;
}

/* A spell or a throw of this game is only in the lists of the runtime. */
static int live(void)
{
    static CSB_V1_RuntimeProfile runtime;
    static CSB_V22_WideThings things;
    static CSB_V22_WideCells cells;
    struct ProjectileInstance_Compat *p = runtime.projectiles.entries;
    struct ExplosionInstance_Compat *e = runtime.explosions.entries;
    int direction = -1;
    runtime.current_level = 2;
    for (int i = 0; i < PROJECTILE_LIST_CAPACITY; ++i) p[i].slotIndex = -1;
    for (int i = 0; i < EXPLOSION_LIST_CAPACITY; ++i) e[i].slotIndex = -1;
    /* The party is at 5,5 and looks north: an open square ahead, a wall, and
     * one far to the side that the original does not show. */
    cells.count = 3;
    cells.cells[0] = (CSB_V22_WideCell){.depth = 1, .map_x = 5, .map_y = 4, .raw_square = 0x20};
    cells.cells[1] = (CSB_V22_WideCell){.depth = 2, .map_x = 5, .map_y = 3, .raw_square = 0};
    cells.cells[2] = (CSB_V22_WideCell){.depth = 1, .lateral = 3, .map_x = 8, .map_y = 4,
                                        .raw_square = 0x20};
    for (int i = 0; i < 6; ++i) {
        p[i].slotIndex = i;
        p[i].reserved3 = 1;
        p[i].projectileCategory = PROJECTILE_CATEGORY_MAGICAL;
        p[i].projectileSubtype = PROJECTILE_SUBTYPE_FIREBALL;
        p[i].mapIndex = 2;
        p[i].mapX = 5;
        p[i].mapY = 4;
        p[i].cell = 2;
        p[i].direction = 3;
        p[i].kineticEnergy = 77;
    }
    p[1].projectileCategory = PROJECTILE_CATEGORY_KINETIC; /* A thrown weapon. */
    p[1].reserved1 = 5 << 10 | 9;
    p[1].mapX = 8;
    p[2].mapIndex = 3;      /* On another level. */
    p[3].mapY = 3;          /* In a wall. */
    p[4].reserved3 = 0;     /* Gone. */
    p[5].projectileSubtype = PROJECTILE_SUBTYPE_SMOKE; /* F0142 has no picture. */
    e[7].slotIndex = 7;
    e[7].reserved0 = 1;
    e[7].mapIndex = 2;
    e[7].mapX = 5;
    e[7].mapY = 4;
    e[7].centered = 1;
    e[7].explosionType = 7;
    e[7].attack = 40;
    e[8] = e[9] = e[7];
    e[8].slotIndex = 8;
    e[8].mapY = 3;          /* A rebirth in an alcove. */
    e[8].centered = 0;
    e[8].cell = 2;
    e[8].explosionType = 100;
    e[9].slotIndex = 9;
    e[9].mapY = 3;          /* No other explosion has a place in a wall. */
    csb_v22_wide_things_add_live(&runtime, &cells, &things);
    if (things.count != 4 || things.items[3].explosion_type != 100 ||
        things.items[3].cell != 2 || things.items[3].depth != 2 ||
        things.items[0].type != 14 || things.items[0].projectile_slot != 0xff80 ||
        things.items[0].cell != 2 || things.items[0].projectile_kinetic_energy != 77 ||
        things.items[0].depth != 1 || things.items[0].view_square != 3 ||
        things.cell_indices[0] != 0 ||
        !csb_v22_scene_projectile_direction_pc34(&things.items[0], &runtime, &direction) ||
        direction != 3 ||
        things.items[1].projectile_slot != (5 << 10 | 9) ||
        things.items[1].view_square != CSB_V22_NO_SOURCE_VIEW_SQUARE ||
        things.cell_indices[1] != 2 ||
        things.items[2].type != 15 || things.items[2].explosion_type != 7 ||
        !things.items[2].explosion_centered || things.items[2].explosion_attack != 40)
        return 0;
    /* Those of a loaded game are on their square as well. Show them once. */
    csb_v22_wide_things_add_live(&runtime, &cells, &things);
    return things.count == 4;
}

int main(int argc, char **argv)
{
    if (!live()) { fputs("Live missiles failed\n", stderr); return 1; }
    if (!local()) { fputs("Wide effect placement failed\n", stderr); return 1; }
    if (argc == 2 && !strcmp(argv[1], "--local")) return 0;
    return original(getenv("FIRESTAFF_CSB_DUNGEON_DAT"));
}
