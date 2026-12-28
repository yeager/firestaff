#include "csb_v22_wide_potion.h"
#include "csb_v22_shared_potion.h"
#include "csb_v22_actor_packet.h"
#include "csb_v1_fmtowns_graphics_dat.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read_square(void *context, int level, int x, int y)
{
    return csb_v1_dungeon_f0151_get_square_pc34(context, level, x, y);
}

static int check_placement(const CSB_V22_WideThings *things, int index,
                           const CSB_V22_WideCells *cells, int dir)
{
    const CSB_V22_SceneThing *thing = &things->items[index];
    CSB_V22_WidePotionPlacement p;
    CSB_V22_SceneThing source = *thing;
    int visible;
    float x, z;
    /* The source helper computes the same quarter-square coordinates even
     * when the temporary source ID is unrelated to the wide cell. */
    if (source.view_square == CSB_V22_NO_SOURCE_VIEW_SQUARE)
        source.view_square = 0;
    if (!csb_v22_scene_potion_position_pc34(&source, dir, &visible, &x, &z) ||
        !csb_v22_wide_potion_placement(things, index, cells, dir, &p) ||
        p.x != x || p.z != z ||
        p.visible != (thing->view_square == CSB_V22_NO_SOURCE_VIEW_SQUARE
                      ? 1 : visible) ||
        p.variant != (thing->object_subtype <= 5 ? 3 :
                      thing->object_subtype <= 15 ? 0 :
                      thing->object_subtype <= 19 ? 1 : 2)) return 0;
    return 1;
}

static int check_local(void)
{
    CSB_V22_WideThings things = {0};
    CSB_V22_WideCells cells = {0};
    CSB_V22_WidePotionPlacement p, saved;
    float *local = malloc((size_t)CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8 * sizeof(float));
    float *world = malloc((size_t)CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8 * sizeof(float));
    int count, ok = 0;
    if (!local || !world) goto done;
    things.count = cells.count = 1;
    things.items[0].type = 8;
    for (int square = 0; square <= CSB_V22_SCENE_SNAPSHOT_CELLS; ++square) {
        CSB_V22_SceneCell local_cell = {2, 4};
        if (square < CSB_V22_SCENE_SNAPSHOT_CELLS &&
            !csb_v22_scene_cell_from_pc34_view_square(square, &local_cell)) goto done;
        cells.cells[0].depth = things.items[0].depth = local_cell.depth;
        cells.cells[0].lateral = things.items[0].lateral = local_cell.lateral;
        things.items[0].view_square = square == CSB_V22_SCENE_SNAPSHOT_CELLS
            ? CSB_V22_NO_SOURCE_VIEW_SQUARE : square;
        for (int dir = 0; dir < 4; ++dir) for (int cell = 0; cell < 4; ++cell)
            for (int sub = 0; sub <= 20; ++sub) {
                things.items[0].cell = cell;
                things.items[0].object_subtype = sub;
                if (!check_placement(&things, 0, &cells, dir)) goto done;
            }
    }
    things.items[0].object_subtype = 16;
    if (!csb_v22_wide_potion_placement(&things, 0, &cells, 0, &p) ||
        !csb_v22_shared_potion_build(local,
            (size_t)CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8, &count) ||
        !csb_v22_wide_potion_translate(&p, local, count, world,
            (size_t)CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8)) goto done;
    for (int i = 0; i < count; ++i) {
        if (world[i*8] != local[i*8] + p.x ||
            world[i*8+1] != local[i*8+1] * (17.0f/18.0f) ||
            world[i*8+2] != local[i*8+2] + p.z ||
            memcmp(world+i*8+3, local+i*8+3, 5*sizeof(float))) goto done;
    }
    saved = p;
    things.items[0].view_square = 0; /* Does not match the wide cell. */
    if (csb_v22_wide_potion_placement(&things, 0, &cells, 0, &p) ||
        memcmp(&p, &saved, sizeof(p)) ||
        csb_v22_wide_potion_translate(&p, local, count, world, 1)) goto done;
    ok = 1;
done:
    free(local); free(world);
    return ok;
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
    const unsigned items[] = {501, 567, 579, 566};
    for (unsigned i = 0; i < sizeof(items)/sizeof(items[0]); ++i) {
        CSB_V1_FmtownsItemDecodeReceipt receipt;
        if (!csb_v1_fmtowns_graphics_decode_item(graphics, (size_t)size,
                items[i], pixels, sizeof(pixels), &receipt) ||
            receipt.width != 16 || receipt.height < 17 || receipt.height > 18)
            goto done;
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
                        /* The original initial CSB dungeon has no C08 floor
                         * records. Inject a potion aspect at a real source
                         * Thing location to exercise both central and wide
                         * placement without modifying the loaded media. */
                        if (things.items[i].type != 4) continue;
                        things.items[i].type = 8;
                        things.items[i].object_subtype = (uint8_t)((central + extra) % 21);
                        if (!check_placement(&things, i, &cells, dir)) goto done;
                        if (things.items[i].view_square == CSB_V22_NO_SOURCE_VIEW_SQUARE)
                            ++extra;
                        else ++central;
                    }
                }
    ok = central >= 5 && extra >= 5;
    printf("F31 injected potion placement: %d central, %d extra source locations; 4 source graphics decoded\n",
           central, extra);
done:
    csb_v1_dungeon_free(&dungeon);
    free(graphics);
    return ok ? 0 : 1;
}

int main(int argc, char **argv)
{
    if (!check_local()) { fputs("Wide potion local check failed\n", stderr); return 1; }
    if (argc == 2 && !strcmp(argv[1], "--local")) return 0;
    return check_original(getenv("FIRESTAFF_CSB_DUNGEON_DAT"),
                          getenv("FIRESTAFF_CSB_GRAPHICS_DAT"));
}
