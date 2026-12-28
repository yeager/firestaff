#include "csb_v22_wall_ubo.h"
#include "csb_v22_door_source.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int asset_read_virtual_path_alloc(const char *path, uint8_t **bytes, size_t *size)
{
    (void)path; (void)bytes; (void)size;
    return 0;
}

static int read_square(void *context, int level, int x, int y)
{
    return csb_v1_dungeon_f0151_get_square_pc34(context, level, x, y);
}

static int read_set(void *context, int level, int x, int y)
{
    return csb_v22_door_set_from_dungeon(context, level, x, y);
}

static int check_pose(CSB_V1_DungeonData *d, int level, int x, int y, int dir,
                      const CSB_V22_AtlasRect *rects, int *walls, int *masks)
{
    CSB_V22_WideCells cells;
    CSB_V22_WideMesh mesh;
    CSB_V22_WideDrawPacket packet;
    CSB_V22_WallUBO block;
    if (!csb_v22_wide_cells_build(read_square, d, level, x, y, dir, 32, 9, &cells) ||
        !csb_v22_wide_mesh_build(&cells, level, dir, csb_v22_door_vertical_from_dungeon,
                                 read_set, d, &mesh) ||
        !csb_v22_wide_draw_packet_build(&mesh, rects, &packet) ||
        !csb_v22_wall_ubo_pack(packet.walls, packet.wall_count, &block)) return 0;
    int mask = 0;
    for (int i = 0; i < packet.wall_count; ++i) {
        const CSB_V22_DrawWall *w = &packet.walls[i];
        if (block.segments[i][0] != w->x0 || block.segments[i][1] != w->z0 ||
            block.segments[i][2] != w->x1 || block.segments[i][3] != w->z1 ||
            block.info[i][0] != w->bottom || block.info[i][1] != w->top) return 0;
        if (w->masked) {
            const float uv[4] = {w->u0,w->v0,w->u1,w->v1};
            if (block.info[i][2] != (float)mask ||
                memcmp(block.masks[mask++], uv, sizeof(uv))) return 0;
        } else if (block.info[i][2] != -1.0f) return 0;
    }
    *walls += packet.wall_count;
    *masks += mask;
    return 1;
}

int main(void)
{
    const char *path = getenv("FIRESTAFF_CSB_DUNGEON_DAT");
    const char *graphics_path = getenv("FIRESTAFF_CSB_GRAPHICS_DAT");
    CSB_V1_DungeonData dungeon;
    CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT];
    uint8_t palette[256][3] = {{0}};
    uint8_t *graphics = NULL, *atlas = NULL;
    FILE *file;
    long size;
    int level = -1, x = -1, y = -1, dir = -1, walls = 0, masks = 0, found = 0;
    if (!path || !graphics_path) return 77;
    file = fopen(graphics_path, "rb");
    if (!file) return 1;
    if (fseek(file, 0, SEEK_END) || (size = ftell(file)) <= 0 ||
        fseek(file, 0, SEEK_SET)) { fclose(file); return 1; }
    graphics = malloc((size_t)size);
    atlas = malloc(CSB_V22_F31_ATLAS_RGBA_BYTES);
    if (!graphics || !atlas || fread(graphics, 1, (size_t)size, file) != (size_t)size) {
        fclose(file); free(graphics); free(atlas); return 1;
    }
    fclose(file);
    if (!csb_v22_fmtowns_build_albedo_atlas(graphics, (size_t)size, palette, atlas,
                                            CSB_V22_F31_ATLAS_RGBA_BYTES, rects)) {
        free(graphics); free(atlas); return 1;
    }
    free(graphics); free(atlas);
    if (csb_v1_dungeon_load_from_file(&dungeon, path)) return 1;
    if (!csb_v1_dungeon_initial_party_pose_pc34(&dungeon, &level, &x, &y, &dir) ||
        !check_pose(&dungeon, level, x, y, dir, rects, &walls, &masks)) goto fail;
    for (level = 0; level < dungeon.level_count && !found; ++level)
        for (x = 0; x < dungeon.level_widths[level] && !found; ++x)
            for (y = 0; y + 1 < dungeon.level_heights[level] && !found; ++y) {
                int raw = csb_v1_dungeon_get_raw_square(&dungeon, level, x, y);
                if (raw < 0 || (raw >> 5) != 4 || !(raw & 7) || y >= 31) continue;
                if (!check_pose(&dungeon, level, x, y+1, 0, rects, &walls, &masks)) goto fail;
                found = 1;
            }
    csb_v1_dungeon_free(&dungeon);
    printf("Original wall UBO: %d walls, %d source-masked panels checked\n", walls, masks);
    return found && walls && masks ? 0 : 1;
fail:
    csb_v1_dungeon_free(&dungeon);
    return 1;
}
