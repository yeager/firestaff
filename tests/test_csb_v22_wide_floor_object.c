#include "csb_v22_wide_floor_object.h"
#include "csb_v1_viewport_pc34_compat.h"
#include "csb_v1_fmtowns_graphics_dat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read_square(void *context, int level, int x, int y)
{
    return csb_v1_dungeon_f0151_get_square_pc34(context, level, x, y);
}

static int check_object(const CSB_V22_WideThings *things, int index,
                        const CSB_V22_WideCells *cells, int dir, int ordinal)
{
    const CSB_V22_SceneThing *object = &things->items[index];
    CSB_V22_SceneThing source = *object;
    CSB_V22_WideFloorObjectPlacement p;
    int graphic = csb_v1_viewport_f0115_first_object_native_graphic_pc34(
        object->type, object->object_subtype);
    int visible, mirror, sx, sy, shift_view;
    float x, z;
    if (source.view_square == CSB_V22_NO_SOURCE_VIEW_SQUARE) {
        static const int depth_view[5] = {0, 3, 6, 11, 11};
        source.view_square = 0;
        shift_view = depth_view[object->depth];
    } else shift_view = object->view_square;
    if (!csb_v22_scene_floor_object_position_pc34(
            &source, dir, graphic, &visible, &mirror, &x, &z)) return 0;
    if (object->view_square == CSB_V22_NO_SOURCE_VIEW_SQUARE) {
        visible = 1;
        mirror = (graphic == 498 || graphic == 562 || graphic == 578) &&
                 object->lateral > 0;
    }
    if (visible) {
        if (!csb_v22_scene_floor_pile_shift_pc34(shift_view, object->cell, dir,
                                                  ordinal, &sx, &sy)) return 0;
        float depth_scale = -z > 0.5f ? -z : 0.5f;
        x += (float)sx * depth_scale * 0.010f;
        z += (float)sy * 0.025f;
    }
    return csb_v22_wide_floor_object_placement(things, index, cells, dir,
        ordinal, &p) && p.native_graphic == graphic && p.visible == visible &&
        p.mirror == mirror && p.x == x && p.z == z;
}

static int check_local(void)
{
    CSB_V22_WideThings things = {0};
    CSB_V22_WideCells cells = {0};
    CSB_V22_WideFloorObjectPlacement p, saved;
    CSB_V22_SceneThing *o = &things.items[0];
    static const int types[] = {5, 6, 7, 9, 10};
    static const int counts[] = {46, 58, 1, 1, 53};
    things.count = cells.count = 1;
    for (int square = 0; square <= CSB_V22_SCENE_SNAPSHOT_CELLS; ++square) {
        CSB_V22_SceneCell local = {2, -4};
        if (square < CSB_V22_SCENE_SNAPSHOT_CELLS &&
            !csb_v22_scene_cell_from_pc34_view_square(square, &local)) return 0;
        cells.cells[0].depth = o->depth = local.depth;
        cells.cells[0].lateral = o->lateral = local.lateral;
        o->view_square = square == CSB_V22_SCENE_SNAPSHOT_CELLS
            ? CSB_V22_NO_SOURCE_VIEW_SQUARE : square;
        for (unsigned t = 0; t < sizeof(types)/sizeof(types[0]); ++t)
            for (int sub = 0; sub < counts[t]; ++sub)
                for (int dir = 0; dir < 4; ++dir)
                    for (int cell = 0; cell < 4; ++cell) {
                        o->type = types[t];
                        o->object_subtype = sub;
                        o->cell = cell;
                        if (!check_object(&things, 0, &cells, dir, 7)) return 0;
                    }
    }
    o->type = 9; o->object_subtype = 0;
    if (!csb_v22_wide_floor_object_placement(&things, 0, &cells, 0, 0, &p))
        return 0;
    saved = p;
    o->type = 8; /* Potion has its own adapter. */
    if (csb_v22_wide_floor_object_placement(&things, 0, &cells, 0, 0, &p) ||
        memcmp(&p, &saved, sizeof(p))) return 0;
    o->type = 9; o->view_square = 0;
    if (csb_v22_wide_floor_object_placement(&things, 0, &cells, 0, 0, &p) ||
        csb_v22_wide_floor_object_placement(&things, 0, &cells, 0, -1, &p))
        return 0;
    return 1;
}

static int check_original(const char *path, const char *graphics_path)
{
    CSB_V1_DungeonData dungeon = {0};
    CSB_V22_SceneSnapshot snapshot;
    CSB_V22_WideCells cells;
    CSB_V22_WideThings things;
    uint8_t *graphics = NULL, pixels[65536];
    int central = 0, extra = 0, ok = 0;
    FILE *f;
    if (!path || !graphics_path || !(f = fopen(graphics_path, "rb"))) return 77;
    if (fseek(f, 0, SEEK_END)) { fclose(f); return 1; }
    long size = ftell(f);
    if (size <= 0 || size > 1000000 || fseek(f, 0, SEEK_SET) ||
        !(graphics = malloc((size_t)size)) ||
        fread(graphics, 1, (size_t)size, f) != (size_t)size) {
        fclose(f); free(graphics); return 1;
    }
    fclose(f);
    const unsigned items[] = {498, 500, 510, 522, 562, 578};
    for (unsigned i = 0; i < sizeof(items)/sizeof(items[0]); ++i) {
        CSB_V1_FmtownsItemDecodeReceipt receipt;
        if (!csb_v1_fmtowns_graphics_decode_item(graphics, (size_t)size,
                items[i], pixels, sizeof(pixels), &receipt) || !receipt.width ||
            !receipt.height) goto done;
    }
    if (csb_v1_dungeon_load_from_file(&dungeon, path)) goto done;
    for (int level = 0; level < dungeon.level_count && (central < 5 || extra < 5); ++level)
        for (int x = 0; x < dungeon.level_widths[level] && (central < 5 || extra < 5); ++x)
            for (int y = 0; y < dungeon.level_heights[level] && (central < 5 || extra < 5); ++y)
                for (int dir = 0; dir < 4 && (central < 5 || extra < 5); ++dir) {
                    if (!csb_v22_scene_snapshot_build(read_square, &dungeon,
                            level, x, y, dir, &snapshot) ||
                        !csb_v22_wide_cells_build(read_square, &dungeon, level,
                            x, y, dir, 32, 9, &cells) ||
                        !csb_v22_wide_things_collect_pc34(&dungeon, &cells,
                            &snapshot, &things)) goto done;
                    for (int i = 0; i < things.count; ++i) {
                        /* The original initial dungeon has no C05..C10 floor
                         * objects. Inject aspect keys at real group locations
                         * to check placement without modifying the media. */
                        CSB_V22_SceneThing *o = &things.items[i];
                        if (o->type != 4) continue;
                        static const int types[] = {5, 6, 7, 9, 10};
                        o->type = types[(central + extra) % 5];
                        o->object_subtype = o->type == 5 ? 4 : 0;
                        if (!check_object(&things, i, &cells, dir, 3)) goto done;
                        if (o->view_square == CSB_V22_NO_SOURCE_VIEW_SQUARE) ++extra;
                        else ++central;
                    }
                }
    ok = central >= 5 && extra >= 5;
    printf("F31 injected floor objects: %d central, %d extra source locations; 6 graphics decoded\n",
           central, extra);
done:
    csb_v1_dungeon_free(&dungeon);
    free(graphics);
    return ok ? 0 : 1;
}

int main(int argc, char **argv)
{
    if (!check_local()) { fputs("Wide floor-object local check failed\n", stderr); return 1; }
    if (argc == 2 && !strcmp(argv[1], "--local")) return 0;
    return check_original(getenv("FIRESTAFF_CSB_DUNGEON_DAT"),
                          getenv("FIRESTAFF_CSB_GRAPHICS_DAT"));
}
