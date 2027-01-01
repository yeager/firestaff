#include "csb_v22_wide_creature.h"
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

static int check_member(const CSB_V22_WideThings *things, int index,
                        const CSB_V22_WideCells *cells, int dir, int member)
{
    const CSB_V22_SceneThing *group = &things->items[index];
    CSB_V22_SceneThing source = *group;
    CSB_V22_WideCreaturePlacement p;
    int visible;
    float x, z;
    if (source.view_square == CSB_V22_NO_SOURCE_VIEW_SQUARE)
        source.view_square = 0;
    if (!csb_v22_scene_creature_position_pc34(&source, dir, member, &x, &z) ||
        !csb_v22_scene_creature_in_f0115_order_pc34(&source, dir, member, &visible) ||
        !csb_v22_wide_creature_placement(things, index, cells, dir, member, &p))
        return 0;
    return p.x == x && p.z == z &&
        p.visible == (group->view_square == CSB_V22_NO_SOURCE_VIEW_SQUARE ? 1 : visible) &&
        p.heading_delta == ((dir - ((group->active_directions >> (member*2)) & 3) + 4) & 3) &&
        p.aspect == group->active_aspects[member];
}

static int check_worm_template(int delta, float height)
{
    /* Off-center bounds and a diagonal normal expose pivot and scale errors. */
    float vertices[] = {
        -1, 0,      2, 0, 0, 1, 1, 1,
         1, height, 6, 1, 1, 1, 1, 1
    };
    const float x = (delta & 1) ? 0.49f : 0.24f;
    const float z = (delta & 1) ? 0.24f : 0.49f;
    if (!csb_v22_scene_fit_worm_template(vertices, 2, delta)) return 0;
    for (int i = 0; i < 2; ++i) {
        const float *v = vertices + i * 8;
        const float sign = i ? 1.0f : -1.0f;
        if (v[0] != sign * x || v[1] != i * height || v[2] != sign * z ||
            v[3] != i || v[4] != i || v[6] <= 0 ||
            fabsf(v[5] * x - v[6]) > 1e-6f ||
            fabsf(v[7] * z * 0.5f - v[6]) > 1e-6f ||
            fabsf(v[5]*v[5] + v[6]*v[6] + v[7]*v[7] - 1) > 1e-6f)
            return 0;
    }
    return 1;
}

static int check_creature_keys(void)
{
    /* MINI map 6 groups 0x1074 and 0x1075 both used to give their fourth
     * member key 0x41d4. Check every group index and cell tag. */
    uint32_t previous = 0;
    for (unsigned group = 0x1000; group < 0x1400; ++group) {
        for (int member = 0; member < 4; ++member) {
            uint32_t key = csb_v22_scene_creature_key((uint16_t)group, member);
            if (key <= previous) return 0;
            for (unsigned cell = 1; cell < 4; ++cell) {
                uint16_t tagged = (uint16_t)(group | (cell << 14));
                if (csb_v22_scene_creature_key(tagged, member) != key) return 0;
            }
            previous = key;
        }
    }
    return 1;
}

static int check_ant_man_group(void)
{
    /* F31 MINI map 6 group 0x1073 at (15,19), facing the camera at
     * (15,18). The east wall is 0.25 square from members zero and three. */
    CSB_V22_SceneThing g = {0};
    g.type = 4;
    g.creature_type = 16;
    g.active_group_resolved = 1;
    g.depth = 1;
    g.creature_count = 1;
    g.active_cells = 0xff;
    if (csb_v22_scene_needs_quarter_fit(&g)) return 0;
    g.creature_count = 4;
    g.active_cells = 0xb1;
    if (!csb_v22_scene_needs_quarter_fit(&g)) return 0;
    const float sizes[][2] = {
        {0.69146f, 0.41707f}, {0.61463f, 0.37317f},
        {0.68049f, 0.41707f}, {0.53781f, 0.55976f}
    };
    for (int pose = 0; pose < 4; ++pose) {
        const float width = sizes[pose][0], depth = sizes[pose][1];
        float v[] = {0, 0, 0, 0, 0, 1, 0, 0,
                     width, 1, depth, 1, 1, 0, 0, 1};
        if (!csb_v22_scene_fit_quarter_copy(v, 2) ||
            fabsf(v[0] + 0.24f) > 1e-6f || fabsf(v[8] - 0.24f) > 1e-6f ||
            fabsf(v[10] - v[2] - fminf(0.48f, depth)) > 1e-6f ||
            v[1] != 0 || v[9] != 1) return 0;
    }
    for (int member = 0; member < 4; ++member) {
        float x, z;
        if (!csb_v22_scene_creature_position_pc34(&g, 2, member, &x, &z) ||
            x != (member == 0 || member == 3 ? -0.25f : 0.25f) ||
            z != (member < 2 ? -0.75f : -1.25f)) return 0;
    }
    return 1;
}

static int check_demon_group(void)
{
    /* F31 MINI map 0 group 0x1078 at (15,27), viewed south from (15,26).
     * G657 front pose, 64 by 87 with 60 units of inferred depth. */
    CSB_V22_SceneThing g = {0};
    g.type = 4;
    g.creature_type = 22;
    g.active_group_resolved = 1;
    g.depth = 1;
    g.creature_count = 1;
    g.active_cells = 0xff;
    if (csb_v22_scene_needs_quarter_fit(&g)) return 0;
    g.creature_count = 4;
    g.active_cells = 0x6c;
    if (!csb_v22_scene_needs_quarter_fit(&g)) return 0;
    const float unit = 0.9f/82;
    float vertices[] = {
        -32*unit, 0,       -30*unit, 0, 1, 1, 0, 0,
         32*unit, 87*unit,  30*unit, 1, 0, 0, 1, 0
    };
    if (!csb_v22_scene_fit_quarter_copy(vertices, 2) ||
        vertices[1] != 0 || vertices[9] != 87*unit) return 0;
    for (int member = 0; member < 4; ++member) {
        float x, z;
        if (!csb_v22_scene_creature_position_pc34(&g, 2, member, &x, &z) ||
            x != (member < 2 ? 0.25f : -0.25f) ||
            z != (member == 0 || member == 3 ? -0.75f : -1.25f)) return 0;
    }
    for (int i = 0; i < 2; ++i) {
        const float edge = i ? 0.24f : -0.24f;
        if (fabsf(vertices[i * 8] - edge) > 1e-6f ||
            fabsf(vertices[i * 8 + 2] - edge) > 1e-6f) return 0;
    }
    return 1;
}

static int check_rockpile_pair(void)
{
    /* F31 prison group 0x100a at (15,5), viewed south from (15,4). */
    CSB_V22_SceneThing g = {0};
    g.type = 4;
    g.creature_type = 7;
    g.active_group_resolved = 1;
    g.depth = 1;
    g.creature_count = 1;
    g.active_cells = 0xff;
    if (csb_v22_scene_needs_quarter_fit(&g)) return 0;
    g.active_cells = 1;
    if (!csb_v22_scene_needs_quarter_fit(&g)) return 0;
    g.creature_count = 2;
    if (!csb_v22_scene_needs_quarter_fit(&g)) return 0;
    for (int member = 0; member < 2; ++member) {
        float x, z;
        float vertices[] = {
            -0.3707f, 0,    -0.2724f, 0, 1, 1, 1, 1,
             0.3983f, 0.6f,  0.3011f, 1, 0, 1, 1, 1
        };
        if (!csb_v22_scene_creature_position_pc34(&g, 2, member, &x, &z) ||
            x != (member ? 0.25f : -0.25f) || z != -0.75f ||
            !csb_v22_scene_fit_quarter_copy(vertices, 2)) return 0;
        for (int i = 0; i < 2; ++i) {
            const float *v = vertices + i * 8;
            const float edge = i ? 0.24f : -0.24f;
            if (fabsf(v[0] - edge) > 1e-6f || fabsf(v[2] - edge) > 1e-6f ||
                v[1] != i * 0.6f || v[3] != i || v[4] != 1 - i ||
                fabsf(v[5] * 0.48f - v[6] * 0.769f) > 1e-6f ||
                fabsf(v[7] * 0.48f - v[6] * 0.5735f) > 1e-6f ||
                fabsf(v[5]*v[5] + v[6]*v[6] + v[7]*v[7] - 1) > 1e-6f)
                return 0;
        }
    }
    g.creature_type = 15;
    return !csb_v22_scene_needs_quarter_fit(&g);
}

static int check_worm_placement(void)
{
    static const int rows[] = {58, 43, 59, 43};
    CSB_V22_WideThings things = {0};
    CSB_V22_WideCells cells = {0};
    CSB_V22_SceneThing *g = &things.items[0];
    CSB_V22_WideCreaturePlacement p;
    things.count = cells.count = 1;
    g->type = 4;
    g->creature_type = 15;
    g->active_group_resolved = 1;
    g->view_square = CSB_V22_NO_SOURCE_VIEW_SQUARE;
    cells.cells[0].depth = g->depth = 2;
    cells.cells[0].lateral = g->lateral = -4;
    for (int camera = 0; camera < 4; ++camera) {
        for (int facing = 0; facing < 4; ++facing) {
            const int delta = (camera - facing + 4) & 3;
            g->active_directions = facing | (facing << 2);
            g->creature_count = 1;
            g->active_cells = 0xff;
            if (!check_worm_template(delta, 0.9f * rows[delta] / 82) ||
                (delta == 2 && !check_worm_template(delta, 0.9f * 67 / 82)) ||
                !csb_v22_wide_creature_placement(&things, 0, &cells, camera, 0, &p) ||
                p.x != -4 || p.z != -2) return 0;
            for (int cell = 0; cell < 4; ++cell) {
                const int view = (cell - camera + 4) & 3;
                const float dx = (delta & 1) ? 0 :
                    (view == 0 || view == 3 ? -0.25f : 0.25f);
                const float dz = (delta & 1) ? (view < 2 ? -0.25f : 0.25f) : 0;
                const int packed = cell | ((cell ^ 2) << 2);
                float x, z;
                g->active_cells = packed;
                g->creature_count = 1;
                if (!csb_v22_scene_creature_position_pc34(g, camera, 0, &x, &z) ||
                    x != -4 + dx || z != -2 + dz) return 0;
                g->creature_count = 2;
                for (int member = 0; member < 2; ++member) {
                    const float sign = member ? -1.0f : 1.0f;
                    if (!csb_v22_wide_creature_placement(
                            &things, 0, &cells, camera, member, &p) ||
                        p.x != -4 + sign * dx || p.z != -2 + sign * dz ||
                        g->active_cells != packed) return 0;
                }
            }
        }
    }
    return 1;
}

/* DUNVIEW.C F0115: a centered creature, and a half-square one seen from the
 * front or the back, is drawn after a front door. It stands on the near side
 * of the panel; side doors, open doors and quarter-square groups keep the
 * plain position. */
static int check_front_door_placement(void)
{
    CSB_V22_WideThings things = {0};
    CSB_V22_WideCells cells = {0};
    CSB_V22_SceneThing *g = &things.items[0];
    CSB_V22_WideCreaturePlacement p;
    things.count = cells.count = 1;
    g->type = 4;
    g->active_group_resolved = 1;
    g->view_square = CSB_V22_NO_SOURCE_VIEW_SQUARE;
    cells.cells[0].depth = g->depth = 2;
    cells.cells[0].lateral = g->lateral = -4;
    for (int dir = 0; dir < 4; ++dir)
        for (int vertical = 0; vertical < 2; ++vertical)
            for (int state = 0; state < 6; ++state) {
                const int shut = vertical != (dir & 1) && state >= 1 && state <= 4;
                cells.cells[0].raw_square = 4 << 5 | vertical << 3 | state;
                g->active_directions = dir | dir << 2;
                g->creature_type = 2;
                g->creature_count = 1;
                g->active_cells = 0xff;
                if (!csb_v22_wide_creature_placement(&things, 0, &cells, dir, 0, &p) ||
                    p.x != -4 || fabsf(p.z - (shut ? -1.7f : -2.0f)) > 1e-5f) return 0;
                g->creature_type = 15;
                g->creature_count = 2;
                g->active_cells = 0 | 2 << 2;
                if (!csb_v22_wide_creature_placement(&things, 0, &cells, dir, 0, &p) ||
                    fabsf(p.z - (shut ? -1.7f : -2.0f)) > 1e-5f) return 0;
                g->creature_type = 10;
                for (int cell = 0; cell < 4; ++cell) {
                    float x, z;
                    g->creature_count = 1;
                    g->active_cells = (uint8_t)cell;
                    if (!csb_v22_scene_creature_position_pc34(g, dir, 0, &x, &z) ||
                        !csb_v22_wide_creature_placement(&things, 0, &cells, dir, 0, &p) ||
                        p.x != x || p.z != z) return 0;
                }
            }
    return 1;
}

static int check_local(void)
{
    CSB_V22_WideThings things = {0};
    CSB_V22_WideCells cells = {0};
    CSB_V22_WideCreaturePlacement p, saved;
    const int count = CSB_V22_ACTOR_PACKET_MAX_VERTICES + 1;
    float *local = calloc((size_t)count * 8, sizeof(float));
    float *world = calloc((size_t)count * 8, sizeof(float));
    int ok = 0;
    if (!local || !world) goto done;
    things.count = cells.count = 1;
    CSB_V22_SceneThing *g = &things.items[0];
    g->type = 4;
    g->active_group_resolved = 1;
    g->creature_count = 4;
    g->active_cells = 0xe4; /* Four distinct source cells. */
    g->active_directions = 0xe4;
    for (int i = 0; i < 4; ++i) g->active_aspects[i] = (uint8_t)(i * 64);
    for (int square = 0; square <= CSB_V22_SCENE_SNAPSHOT_CELLS; ++square) {
        CSB_V22_SceneCell local_cell = {2, -4};
        if (square < CSB_V22_SCENE_SNAPSHOT_CELLS &&
            !csb_v22_scene_cell_from_pc34_view_square(square, &local_cell)) goto done;
        cells.cells[0].depth = g->depth = local_cell.depth;
        cells.cells[0].lateral = g->lateral = local_cell.lateral;
        g->view_square = square == CSB_V22_SCENE_SNAPSHOT_CELLS
            ? CSB_V22_NO_SOURCE_VIEW_SQUARE : square;
        for (int type = 0; type <= 26; ++type) for (int dir = 0; dir < 4; ++dir)
            for (int member = 0; member < 4; ++member) {
                g->creature_type = (uint8_t)type;
                if (!check_member(&things, 0, &cells, dir, member)) goto done;
            }
    }
    if (!csb_v22_wide_creature_placement(&things, 0, &cells, 2, 1, &p)) goto done;
    for (int i = 0; i < count * 8; ++i) local[i] = (float)(i % 23) * 0.125f;
    if (!csb_v22_wide_creature_translate(&p, local, count, world, (size_t)count * 8))
        goto done;
    for (int i = 0; i < count; ++i) {
        if (world[i*8] != local[i*8] + p.x || world[i*8+2] != local[i*8+2] + p.z)
            goto done;
        for (int c = 1; c < 8; ++c)
            if (c != 2 && world[i*8+c] != local[i*8+c]) goto done;
    }
    saved = p;
    g->active_group_resolved = 0;
    if (csb_v22_wide_creature_placement(&things, 0, &cells, 2, 1, &p) ||
        memcmp(&p, &saved, sizeof(p)) ||
        csb_v22_wide_creature_translate(&p, local, count, world, 1)) goto done;
    g->active_group_resolved = 1;
    g->view_square = 0; /* Does not match the extra cell. */
    if (csb_v22_wide_creature_placement(&things, 0, &cells, 2, 1, &p)) goto done;
    g->view_square = CSB_V22_NO_SOURCE_VIEW_SQUARE;
    g->active_cells = 0xff; /* Center sentinel is valid only for one creature. */
    if (csb_v22_wide_creature_placement(&things, 0, &cells, 2, 1, &p)) goto done;
    g->creature_count = 1;
    if (!csb_v22_wide_creature_placement(&things, 0, &cells, 2, 0, &p) ||
        p.x != (float)g->lateral || p.z != -(float)g->depth ||
        !check_member(&things, 0, &cells, 2, 0)) goto done;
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
    /* ReDMCSB M618=584 and G0219 mummy offset 29 select these aspects. */
    for (unsigned item = 613; item <= 616; ++item) {
        CSB_V1_FmtownsItemDecodeReceipt receipt;
        if (!csb_v1_fmtowns_graphics_decode_item(graphics, (size_t)size,
                item, pixels, sizeof(pixels), &receipt) || !receipt.width ||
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
                        CSB_V22_SceneThing *g = &things.items[i];
                        if (g->type != 4) continue;
                        /* Controlled initial-style live state from the real
                         * GROUP record. F0195/F0183 normally owns activation;
                         * this probe does not run the gameplay timeline. */
                        g->active_group_resolved = 1;
                        g->active_cells = g->group_cells;
                        unsigned d = g->group_direction;
                        g->active_directions = (uint16_t)(d | d<<2 | d<<4 | d<<6);
                        memset(g->active_aspects, 0, sizeof(g->active_aspects));
                        for (int member = 0; member < g->creature_count; ++member) {
                            if (!check_member(&things, i, &cells, dir, member)) goto done;
                            if (g->view_square == CSB_V22_NO_SOURCE_VIEW_SQUARE) ++extra;
                            else ++central;
                        }
                    }
                }
    ok = central >= 5 && extra >= 5;
    printf("F31 controlled creature placement: %d central, %d extra members; mummy aspects decoded\n",
           central, extra);
done:
    csb_v1_dungeon_free(&dungeon);
    free(graphics);
    return ok ? 0 : 1;
}

int main(int argc, char **argv)
{
    if (!check_creature_keys()) { fputs("group key failed\n", stderr); return 1; }
    if (!check_ant_man_group()) { fputs("C16 footprint failed\n", stderr); return 1; }
    if (!check_demon_group()) { fputs("C22 footprint failed\n", stderr); return 1; }
    if (!check_rockpile_pair()) { fputs("C07 footprint failed\n", stderr); return 1; }
    if (!check_worm_placement()) { fputs("C15 footprint failed\n", stderr); return 1; }
    if (!check_front_door_placement()) { fputs("Front door placement failed\n", stderr); return 1; }
    if (!check_local()) { fputs("Wide creature local check failed\n", stderr); return 1; }
    if (argc == 2 && !strcmp(argv[1], "--local")) return 0;
    return check_original(getenv("FIRESTAFF_CSB_DUNGEON_DAT"),
                          getenv("FIRESTAFF_CSB_GRAPHICS_DAT"));
}
