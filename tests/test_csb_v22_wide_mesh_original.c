#include "csb_v22_wide_mesh.h"
#include "csb_v22_door_source.h"
#include "csb_v22_source_projection.h"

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

/* Compare every central source cell's geometry, ignoring only the different
 * source identity and door-set assignment. Extruded door edges may appear
 * later in the original mesh, so compare as multisets. */
static int compare_pose(CSB_V1_DungeonData *d, int level, int x, int y, int dir,
                        int *compared, int *extra, int *doors)
{
    CSB_V22_SceneSnapshot snapshot;
    CSB_V22_SceneMesh narrow;
    CSB_V22_WideCells cells;
    CSB_V22_WideMesh wide;
    if (!csb_v22_scene_snapshot_build_with_doors(read_square,
            csb_v22_door_vertical_from_dungeon, d, level, x, y, dir, &snapshot) ||
        !csb_v22_scene_mesh_build(&snapshot, &narrow) ||
        !csb_v22_wide_cells_build(read_square, d, level, x, y, dir, 32, 9, &cells) ||
        !csb_v22_wide_mesh_build(&cells, level, dir, csb_v22_door_vertical_from_dungeon,
                                 read_set, d, &wide)) return 0;
    for (int s = 0; s < CSB_V22_SCENE_SNAPSHOT_CELLS; ++s) {
        int index = -1;
        unsigned char matched[16] = {0};
        const CSB_V22_SnapshotCell *c = &snapshot.cells[s];
        for (int i = 0; i < cells.count; ++i)
            if (cells.cells[i].depth == c->local.depth &&
                cells.cells[i].lateral == c->local.lateral) index = i;
        if (index < 0 || cells.cells[index].map_x != c->map_x ||
            cells.cells[index].map_y != c->map_y ||
            cells.cells[index].raw_square != c->raw_square) return 0;
        /* The narrow mesh is a geometry generator, whereas the F31
         * schedule draws D4 objects only. Wide D4 keeps plain floor
         * and ceiling for the extended projection. */
        if (c->local.depth == 4 &&
            (c->square_type == 2 || c->square_type == 3 || c->square_type == 4)) {
            int floor=0, ceiling=0;
            for (int q=0;q<wide.quad_count;++q) {
                if (wide.quads[q].source_square!=index) continue;
                floor += wide.quads[q].surface==CSB_V22_MESH_FLOOR;
                ceiling += wide.quads[q].surface==CSB_V22_MESH_CEILING;
                if (wide.quads[q].surface!=CSB_V22_MESH_FLOOR &&
                    wide.quads[q].surface!=CSB_V22_MESH_CEILING) return 0;
            }
            if (floor!=1 || ceiling!=1) return 0;
            *compared += 2;
            continue;
        }
        for (int q = 0; q < narrow.quad_count; ++q) {
            CSB_V22_MeshQuad a = narrow.quads[q];
            int found = 0, n = 0;
            if (a.source_square != s || a.surface == CSB_V22_MESH_TELEPORTER_FIELD ||
                (c->local.depth == 4 && a.surface == CSB_V22_MESH_WALL))
                continue;
            for (int j = 0; j < wide.quad_count; ++j) {
                CSB_V22_MeshQuad b = wide.quads[j];
                if (b.source_square != index) continue;
                if (n >= 16) return 0;
                b.source_square = s;
                if (b.surface == CSB_V22_MESH_DOOR ||
                    b.surface == CSB_V22_MESH_DOOR_DESTROYED) {
                    if (b.door_set != read_set(d, level, c->map_x, c->map_y)) return 0;
                    b.door_set = a.door_set;
                }
                /* Match duplicate quads by marking their wide index within cell. */
                if (!matched[n] && !memcmp(&a, &b, sizeof(a))) {
                    matched[n] = 1;
                    found = 1;
                    if (a.surface == CSB_V22_MESH_DOOR ||
                        a.surface == CSB_V22_MESH_DOOR_DESTROYED) ++*doors;
                    break;
                }
                ++n;
            }
            /* The wall beside the party has its next length in place of
             * the front face. */
            if (!found && c->local.depth == 0 &&
                (c->local.lateral == -1 || c->local.lateral == 1) &&
                a.surface == CSB_V22_MESH_WALL && a.normal[2] > 0.5f)
                for (int j = 0; j < wide.quad_count; ++j) {
                    const CSB_V22_MeshQuad *b = &wide.quads[j];
                    float z = 0;
                    if (b->source_square != index ||
                        b->normal[0] * (float)c->local.lateral > -0.5f) continue;
                    for (int v = 0; v < 4; ++v) z += b->vertices[v].z;
                    if (b->surface == CSB_V22_MESH_WALL && z == 4.0f) ++found;
                }
            if (found != 1) return 0;
            ++*compared;
        }
        int expected = 0, actual = 0;
        for (int q = 0; q < narrow.quad_count; ++q)
            expected += narrow.quads[q].source_square == s &&
                        narrow.quads[q].surface != CSB_V22_MESH_TELEPORTER_FIELD &&
                        !(c->local.depth == 4 &&
                          narrow.quads[q].surface == CSB_V22_MESH_WALL);
        for (int q = 0; q < wide.quad_count; ++q)
            actual += wide.quads[q].source_square == index;
        /* The ceiling of the party's row goes on behind it. */
        for (int q = 0; q < narrow.quad_count; ++q)
            if (c->local.depth == 0 && narrow.quads[q].source_square == s &&
                narrow.quads[q].surface == CSB_V22_MESH_CEILING) {
                ++expected;
                break;
            }
        if (expected != actual) return 0;
    }
    for (int q = 0; q < wide.quad_count; ++q) {
        const CSB_V22_WideCell *c = &cells.cells[wide.quads[q].source_square];
        int central = 0;
        for (int s = 0; s < CSB_V22_SCENE_SNAPSHOT_CELLS; ++s)
            central |= c->depth == snapshot.cells[s].local.depth &&
                       c->lateral == snapshot.cells[s].local.lateral;
        if (!central) ++*extra;
    }
    return 1;
}

/* F31E/J prison arrival at (18,4,S). F0127 draws G114 in the outer
 * 30 columns on each side. The two sides must leave the middle 164
 * columns open to group 0x1007, even on a wider display. */
static int check_stair_landing(CSB_V1_DungeonData *d)
{
    CSB_V22_SceneSnapshot snapshot;
    CSB_V22_SceneMesh mesh;
    float p[16];
    int sides[2] = {0, 0}, floor = 0, ceiling = 0;
    float top[2] = {0}, middle[2] = {0}, bottom[2] = {0};
    if (!csb_v22_source_projection(224, 136, p) ||
        !csb_v22_scene_snapshot_build_with_doors(read_square,
            csb_v22_door_vertical_from_dungeon, d, 1, 18, 4, 2, &snapshot) ||
        snapshot.cells[0].raw_square != 0x6c ||
        !csb_v22_scene_mesh_build(&snapshot, &mesh)) return 0;
    for (int q = 0; q < mesh.quad_count; ++q) {
        const CSB_V22_MeshQuad *quad = &mesh.quads[q];
        if (quad->source_square != 0) continue;
        if (quad->surface == CSB_V22_MESH_FLOOR) { ++floor; continue; }
        if (quad->surface == CSB_V22_MESH_CEILING) { ++ceiling; continue; }
        if (quad->surface != CSB_V22_MESH_STAIR_TREAD &&
            quad->surface != CSB_V22_MESH_STAIR_RISER) return 0;
        int right = quad->vertices[0].x > 0;
        for (int v = 0; v < 4; ++v) {
            const CSB_V22_MeshVertex *vertex = &quad->vertices[v];
            float w = p[11] * vertex->z + p[15];
            float offset = 112.0f * p[0] * vertex->x / w;
            float y = 68.0f * (1.0f - (p[5] * vertex->y +
                p[9] * vertex->z + p[13]) / w);
            float width = 112.0f - (right ? offset : -offset);
            if (width > 30.001f || y < 57.999f || y > 102.001f) return 0;
            if (y < 58.001f) top[right] = fmaxf(top[right], width);
            if (y >= 75.999f && y <= 88.001f)
                middle[right] = fmaxf(middle[right], width);
            if (y > 101.999f) bottom[right] = fmaxf(bottom[right], width);
        }
        ++sides[right];
    }
    /* G114 with C10 transparency reaches column 0 at the top, 29
     * across the middle and 8 at the foot. Allow one pixel at the edges. */
    for (int side = 0; side < 2; ++side)
        if (top[side] <= 0 || top[side] > 2.001f ||
            middle[side] < 28.999f ||
            bottom[side] < 7.999f || bottom[side] > 10.001f) return 0;
    return floor == 1 && ceiling == 1 && sides[0] && sides[0] == sides[1];
}

/* Verify an original staircase at D4 and again at D3.
 * DUNVIEW.C:8468-8499 calls F0115 at D4 and draws square geometry at D3. */
static int check_stair_horizon(CSB_V1_DungeonData *d)
{
    for (int l=0;l<d->level_count;++l)
        for (int x=0;x<d->level_widths[l];++x)
            for (int y=0;y+4<d->level_heights[l];++y) {
                int raw=csb_v1_dungeon_get_raw_square(d,l,x,y);
                if (raw<0 || (raw>>5)!=3) continue;
                for (int depth=3;depth<=4;++depth) {
                    CSB_V22_WideCells cells;
                    CSB_V22_WideMesh mesh;
                    int target=-1, floor=0, ceiling=0, special=0;
                    if (!csb_v22_wide_cells_build(read_square,d,l,x,y+depth,0,32,9,&cells) ||
                        !csb_v22_wide_mesh_build(&cells,l,0,csb_v22_door_vertical_from_dungeon,
                                                  read_set,d,&mesh)) return 0;
                    for (int i=0;i<cells.count;++i)
                        if (cells.cells[i].depth==depth && cells.cells[i].lateral==0)
                            target=i;
                    if (target<0 || cells.cells[target].raw_square!=raw) return 0;
                    for (int q=0;q<mesh.quad_count;++q) {
                        if (mesh.quads[q].source_square!=target) continue;
                        int surface=mesh.quads[q].surface;
                        floor += surface==CSB_V22_MESH_FLOOR;
                        ceiling += surface==CSB_V22_MESH_CEILING;
                        special += surface==CSB_V22_MESH_STAIR_TREAD ||
                                   surface==CSB_V22_MESH_STAIR_RISER;
                    }
                    if (depth==4 ? (floor!=1 || ceiling!=1 || special) : !special)
                        return 0;
                }
                printf("F31 original stairs at level %d (%d,%d) D3/D4 verified\n",l,x,y);
                return 1;
            }
    return 0;
}

/* Original doors have no D4 panel. At D3 the same source door
 * still produces its panel. Also exercise a synthetic visible pit
 * against the original map's geometry, since this dungeon has no pits. */
static int check_door_pit_horizon(CSB_V1_DungeonData *d)
{
    static const int dx[4]={0,1,0,-1}, dy[4]={-1,0,1,0};
    for (int l=0;l<d->level_count;++l)
        for (int x=0;x<d->level_widths[l];++x)
            for (int y=0;y<d->level_heights[l];++y) {
                int raw=csb_v1_dungeon_get_raw_square(d,l,x,y);
                if (raw<0 || (raw>>5)!=4 || !(raw&7) || (raw&7)>5) continue;
                for (int dir=0;dir<4;++dir) {
                    int px=x-4*dx[dir], py=y-4*dy[dir];
                    if (px<0 || py<0 || px>=d->level_widths[l] ||
                        py>=d->level_heights[l]) continue;
                    for (int depth=3;depth<=4;++depth) {
                        CSB_V22_WideCells cells;
                        CSB_V22_WideMesh mesh;
                        int target=-1, floor=0, ceiling=0, panels=0;
                        if (!csb_v22_wide_cells_build(read_square,d,l,
                                x-depth*dx[dir],y-depth*dy[dir],dir,32,9,&cells) ||
                            !csb_v22_wide_mesh_build(&cells,l,dir,
                                csb_v22_door_vertical_from_dungeon,read_set,d,&mesh))
                            return 0;
                        for (int i=0;i<cells.count;++i)
                            if (cells.cells[i].depth==depth && !cells.cells[i].lateral)
                                target=i;
                        if (target<0 || cells.cells[target].raw_square!=raw) return 0;
                        for (int q=0;q<mesh.quad_count;++q) {
                            if (mesh.quads[q].source_square!=target) continue;
                            int surface=mesh.quads[q].surface;
                            floor += surface==CSB_V22_MESH_FLOOR;
                            ceiling += surface==CSB_V22_MESH_CEILING;
                            panels += surface==CSB_V22_MESH_DOOR ||
                                      surface==CSB_V22_MESH_DOOR_DESTROYED;
                        }
                        if (floor!=1 || ceiling!=1 || (depth==4 ? panels!=0 : panels==0))
                            return 0;
                    }
                    printf("F31 original door at level %d (%d,%d) D3/D4 verified\n",l,x,y);
                    return 1;
                }
            }
    return 0;
}

static int check_controlled_pit_horizon(CSB_V1_DungeonData *d)
{
    for (int depth=3;depth<=4;++depth) {
        CSB_V22_WideCells cells;
        CSB_V22_WideMesh mesh;
        int target=-1, floor=0, ceiling=0, pit=0;
        if (!csb_v22_wide_cells_build(read_square,d,0,15,6,0,32,9,&cells)) return 0;
        for (int i=0;i<cells.count;++i)
            if (cells.cells[i].depth==depth && !cells.cells[i].lateral) {
                target=i;
                cells.cells[i].raw_square=0x48; /* visible open pit */
            }
        if (target<0 || !csb_v22_wide_mesh_build(&cells,0,0,
                csb_v22_door_vertical_from_dungeon,read_set,d,&mesh)) return 0;
        for (int q=0;q<mesh.quad_count;++q) {
            if (mesh.quads[q].source_square!=target) continue;
            int surface=mesh.quads[q].surface;
            floor += surface==CSB_V22_MESH_FLOOR;
            ceiling += surface==CSB_V22_MESH_CEILING;
            pit += surface==CSB_V22_MESH_PIT_RIM || surface==CSB_V22_MESH_PIT_SHAFT;
        }
        if (ceiling!=1 || (depth==4 ? (floor!=1 || pit) : !pit)) return 0;
    }
    puts("Controlled F31 visible pit D3/D4 verified");
    return 1;
}

int main(void)
{
    const char *path = getenv("FIRESTAFF_CSB_DUNGEON_DAT");
    CSB_V1_DungeonData dungeon;
    int level = -1, x = -1, y = -1, dir = -1, compared = 0, extra = 0, doors = 0, poses = 0;
    if (!path || !*path) return 77;
    if (csb_v1_dungeon_load_from_file(&dungeon, path)) return 1;
    if (!csb_v1_dungeon_initial_party_pose_pc34(&dungeon, &level, &x, &y, &dir))
        goto fail;
    if (!check_stair_landing(&dungeon)) {
        fputs("F31 map 1 stair landing projection mismatch\n", stderr);
        goto fail;
    }
    if (!check_stair_horizon(&dungeon) || !check_door_pit_horizon(&dungeon) ||
        !check_controlled_pit_horizon(&dungeon)) goto fail;
    /* F31's level-zero imaginary wall at (15,6) is walkable under
     * F0366. Its occupied cell must not surround the Modern camera. */
    if ((csb_v1_dungeon_get_raw_square(&dungeon, 0, 15, 6) & 0xe5) != 0xc1)
        goto fail;
    for (dir=0;dir<4;++dir) {
        CSB_V22_WideCells cells;
        CSB_V22_WideMesh mesh;
        int center=-1, count=0;
        if (!csb_v22_wide_cells_build(read_square,&dungeon,0,15,6,dir,32,9,&cells) ||
            !csb_v22_wide_mesh_build(&cells,0,dir,csb_v22_door_vertical_from_dungeon,
                                      read_set,&dungeon,&mesh)) goto fail;
        for (int i=0;i<cells.count;++i)
            if (!cells.cells[i].depth && !cells.cells[i].lateral) center=i;
        if (center<0) goto fail;
        for (int q=0;q<mesh.quad_count;++q) if (mesh.quads[q].source_square==center) {
            if (mesh.quads[q].surface!=CSB_V22_MESH_FLOOR &&
                mesh.quads[q].surface!=CSB_V22_MESH_CEILING) goto fail;
            ++count;
        }
        /* Floor, ceiling and the ceiling that goes on behind. */
        if (count!=3) goto fail;
    }
    /* F31E/J (15,6,N): the corridor at D3L2 opens onto the
     * source horizon. D4 is an object-only pass, not a wall pass. */
    {
        CSB_V22_WideCells cells;
        CSB_V22_WideMesh mesh;
        int far_wall=-1, near_corridor=-1, near_walls=0;
        if (csb_v1_dungeon_get_raw_square(&dungeon,0,12,2)!=0 ||
            csb_v1_dungeon_get_raw_square(&dungeon,0,13,3)!=0x20 ||
            !csb_v22_wide_cells_build(read_square,&dungeon,0,15,6,0,32,9,&cells) ||
            !csb_v22_wide_mesh_build(&cells,0,0,csb_v22_door_vertical_from_dungeon,
                                      read_set,&dungeon,&mesh)) goto fail;
        for (int i=0;i<cells.count;++i) {
            if (cells.cells[i].depth==4 && cells.cells[i].lateral==-3) far_wall=i;
            if (cells.cells[i].depth==2 && cells.cells[i].lateral==-2) near_corridor=i;
        }
        if (far_wall<0 || near_corridor<0) goto fail;
        for (int q=0;q<mesh.quad_count;++q) {
            if (mesh.quads[q].source_square==far_wall &&
                mesh.quads[q].surface==CSB_V22_MESH_WALL) goto fail;
            near_walls += cells.cells[mesh.quads[q].source_square].depth==3 &&
                mesh.quads[q].surface==CSB_V22_MESH_WALL;
        }
        if (!near_walls) goto fail;
    }
    for (dir = 0; dir < 4; ++dir) {
        if (!compare_pose(&dungeon, level, x, y, dir, &compared, &extra, &doors))
            goto fail;
        ++poses;
    }
    if (!compare_pose(&dungeon, 1, 18, 4, 2, &compared, &extra, &doors))
        goto fail;
    ++poses;
    /* Exercise every original door as the center of the next cell. */
    for (level = 0; level < dungeon.level_count; ++level)
        for (x = 0; x < dungeon.level_widths[level]; ++x)
            for (y = 0; y < dungeon.level_heights[level]; ++y) {
                int raw = csb_v1_dungeon_get_raw_square(&dungeon, level, x, y);
                if (raw < 0 || (raw >> 5) != 4 || !(raw & 7) || y >= 31) continue;
                if (csb_v1_dungeon_get_raw_square(&dungeon, level, x, y+1) < 0)
                    continue;
                dir = 0;
                if (!compare_pose(&dungeon, level, x, y+1, 0, &compared, &extra, &doors))
                    goto fail;
                ++poses;
            }
    csb_v1_dungeon_free(&dungeon);
    printf("Original wide mesh: %d poses, %d central quads, %d extra quads, %d door quads\n",
           poses, compared, extra, doors);
    return compared && extra && doors ? 0 : 1;
fail:
    fprintf(stderr, "Original mesh mismatch at level=%d position=%d,%d direction=%d\n",
            level, x, y, dir);
    csb_v1_dungeon_free(&dungeon);
    return 1;
}
