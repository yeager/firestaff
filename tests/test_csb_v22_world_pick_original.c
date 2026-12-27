/* Check the Modern projection against the source D0C-relative square mapping
 * on original F31 dungeon coordinates. This is geometry, not source click
 * rectangle or sensor admission verification. */
#include "csb_v22_world_pick.h"
#include "csb_v22_source_projection.h"
#include "csb_v22_wide_cells.h"
#include "csb_v22_scene_cell.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static int read_square(void *context, int level, int x, int y)
{
    return csb_v1_dungeon_f0151_get_square_pc34(context, level, x, y);
}

int main(int argc, char **argv)
{
    static CSB_V1_DungeonData dungeon;
    CSB_V22_PickViewport viewport = {37, 19, 768, 216};
    CSB_V22_WideCells cells;
    float p[16] = {0};
    int checked = 0;
    if (argc != 2) return 1;
    FILE *f = fopen(argv[1], "rb");
    if (!f) return 77;
    fclose(f);
    if (csb_v1_dungeon_load_from_file(&dungeon, argv[1])) return 1;
    if (!csb_v22_source_projection(viewport.width, viewport.height, p)) return 1;
    for (int dir = 0; dir < 4; ++dir) {
        if (!csb_v22_wide_cells_build(read_square, &dungeon, 0, 8, 15, dir,
                viewport.width, viewport.height, &cells)) return 1;
        for (int id = 0; id < 19; ++id) {
            CSB_V22_SceneCell local;
            int mx, my, index = -1;
            if (!csb_v22_scene_cell_from_pc34_view_square(id, &local) ||
                !csb_v22_scene_cell_map_position(id, 8, 15, dir, &mx, &my))
                return 1;
            for (int i = 0; i < cells.count; ++i)
                if (cells.cells[i].depth == local.depth &&
                    cells.cells[i].lateral == local.lateral) index = i;
            if (index < 0 || cells.cells[index].map_x != mx ||
                cells.cells[index].map_y != my ||
                cells.cells[index].raw_square != read_square(&dungeon, 0, mx, my))
                return 1;
            /* The other centers project onto the source floor and must
             * return the same source square. */
            if (local.depth == 0) continue;
            double w = -p[11] * local.depth + p[15];
            double nx = local.lateral * p[0] / w;
            double ny = (-p[9]*local.depth + p[13]) / w;
            int px = viewport.x + (int)((nx+1)*viewport.width/2);
            int py = viewport.y + (int)((1-ny)*viewport.height/2);
            CSB_V22_PickRay ray;
            CSB_V22_PickCell picked;
            double point[3];
            if (!csb_v22_world_pick_ray(&viewport, px, py, p, &ray) ||
                !csb_v22_world_pick_plane(&ray, 0, point) ||
                !csb_v22_world_pick_cell(point[0], point[2], 8, 15, dir, &picked) ||
                picked.map_x != mx || picked.map_y != my ||
                picked.depth != local.depth || picked.lateral != local.lateral)
                return 1;
            ++checked;
        }
    }
    printf("F31 projected floor picks match %d source square centers across four directions\n", checked);
    return checked == 64 ? 0 : 1;
}
