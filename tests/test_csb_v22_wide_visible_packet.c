#include "csb_v22_wide_visible_packet.h"
#include "csb_v22_door_source.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int synthetic(void *context, int level, int x, int y)
{
    (void)context; (void)level;
    return x == 10 && y == 9 ? 0 : 0x20;
}

static int original_square(void *context, int level, int x, int y)
{
    return csb_v1_dungeon_f0151_get_square_pc34(context, level, x, y);
}

static int door_set(void *context, int level, int x, int y)
{
    return csb_v22_door_set_from_dungeon(context, level, x, y);
}

static int check(const CSB_V22_WideCells *cells, const CSB_V22_WideMesh *mesh,
                 int *removed)
{
    static CSB_V22_WideDrawPacket full, visible, before;
    static CSB_V22_WideMesh invalid;
    CSB_V22_WideVisibility proof;
    CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT];
    int kept = 0;
    for (int i = 0; i < CSB_V22_F31_SURFACE_COUNT; ++i) {
        rects[i].width = rects[i].height = 16;
        rects[i].u0 = rects[i].v0 = 0.1f;
        rects[i].u1 = rects[i].v1 = 0.9f;
    }
    if (!csb_v22_wide_visibility_build(cells, &proof) ||
        !csb_v22_wide_draw_packet_build(mesh, rects, &full) ||
        !csb_v22_wide_visible_packet_build(cells, mesh, rects, &visible) ||
        visible.wall_count != full.wall_count ||
        memcmp(visible.walls, full.walls,
               (size_t)full.wall_count * sizeof(full.walls[0]))) return 0;
    for (int q = 0; q < mesh->quad_count; ++q) {
        const CSB_V22_MeshQuad *quad = &mesh->quads[q];
        int type = cells->cells[quad->source_square].raw_square >> 5;
        int bounded = quad->surface == CSB_V22_MESH_WALL ||
                      quad->surface == CSB_V22_MESH_FLOOR ||
                      quad->surface == CSB_V22_MESH_CEILING;
        if (proof.blocker[quad->source_square] >= 0 &&
            bounded && (type == 0 || type == 1 || type == 6)) {
            ++*removed;
            continue;
        }
        if (memcmp(&visible.vertices[kept * 6 * CSB_V22_DRAW_VERTEX_FLOATS],
                   &full.vertices[q * 6 * CSB_V22_DRAW_VERTEX_FLOATS],
                   6 * CSB_V22_DRAW_VERTEX_FLOATS * sizeof(float))) return 0;
        ++kept;
    }
    if (visible.vertex_count != kept * 6) return 0;
    before = visible;
    invalid = *mesh;
    invalid.quads[0].source_square = cells->count;
    if (csb_v22_wide_visible_packet_build(cells, &invalid, rects, &visible) ||
        memcmp(&before, &visible, sizeof(before))) return 0;
    return 1;
}

int asset_read_virtual_path_alloc(const char *path, uint8_t **bytes, size_t *size)
{
    (void)path; (void)bytes; (void)size;
    return 0;
}

int main(int argc, char **argv)
{
    static CSB_V22_WideCells cells;
    static CSB_V22_WideMesh mesh;
    int removed = 0;
    if (argc > 1 && !strcmp(argv[1], "--original")) {
        const char *path = getenv("FIRESTAFF_CSB_DUNGEON_DAT");
        CSB_V1_DungeonData dungeon;
        int level, x, y, dir;
        if (!path || !*path) return 77;
        if (csb_v1_dungeon_load_from_file(&dungeon, path)) return 1;
        if (!csb_v1_dungeon_initial_party_pose_pc34(&dungeon, &level, &x, &y, &dir))
            return 1;
        for (dir = 0; dir < 4; ++dir)
            if (!csb_v22_wide_cells_build(original_square, &dungeon, level, x, y,
                    dir, 32, 9, &cells) ||
                !csb_v22_wide_mesh_build(&cells, level, dir,
                    csb_v22_door_vertical_from_dungeon, door_set, &dungeon, &mesh) ||
                !check(&cells, &mesh, &removed)) {
                csb_v1_dungeon_free(&dungeon); return 1;
            }
        csb_v1_dungeon_free(&dungeon);
    } else {
        if (!csb_v22_wide_cells_build(synthetic, NULL, 0, 10, 10, 0, 32, 9, &cells) ||
            !csb_v22_wide_mesh_build(&cells, 0, 0, NULL, NULL, NULL, &mesh) ||
            !check(&cells, &mesh, &removed) || !removed) return 1;
    }
    printf("Wide visible packet: %d camera quads removed, shadows retained\n", removed);
    return 0;
}
