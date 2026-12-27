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

int main(int argc, char **argv)
{
    if (!local()) { fputs("Wide effect placement failed\n", stderr); return 1; }
    if (argc == 2 && !strcmp(argv[1], "--local")) return 0;
    return original(getenv("FIRESTAFF_CSB_DUNGEON_DAT"));
}
