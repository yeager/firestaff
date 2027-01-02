#include "csb_v1_boot.h"
#include "csb_v22_wide_scene.h"
#include "csb_v22_source_projection.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static CSB_V22_WideScene scene;
static CSB_V22_WideDrawPacket reference;
static CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT];
static CSB_V22_WideScene cached_scene;
static CSB_V22_WideGeometryCache geometry_cache;

static int check_cached_frame(CSB_V1_RuntimeProfile *runtime, int width, int height,
    const CSB_V1_F31DoorFrame *doors, int expected_reuse)
{
    if (!csb_v22_wide_scene_prepare_frame_cached(runtime,width,height,rects,
            &cached_scene,doors,&geometry_cache) ||
        geometry_cache.reused!=expected_reuse ||
        !csb_v22_wide_scene_prepare_frame(runtime,width,height,rects,&scene,doors))
        return 0;
    return cached_scene.valid && cached_scene.unresolved_groups==scene.unresolved_groups &&
        !memcmp(&cached_scene.snapshot,&scene.snapshot,sizeof(scene.snapshot)) &&
        !memcmp(&cached_scene.cells,&scene.cells,sizeof(scene.cells)) &&
        cached_scene.mesh.quad_count==scene.mesh.quad_count &&
        !memcmp(cached_scene.mesh.quads,scene.mesh.quads,
            (size_t)scene.mesh.quad_count*sizeof(scene.mesh.quads[0])) &&
        cached_scene.packet.vertex_count==scene.packet.vertex_count &&
        cached_scene.packet.wall_count==scene.packet.wall_count &&
        !memcmp(cached_scene.packet.vertices,scene.packet.vertices,
            (size_t)scene.packet.vertex_count*CSB_V22_DRAW_VERTEX_FLOATS*sizeof(float)) &&
        !memcmp(cached_scene.packet.walls,scene.packet.walls,
            (size_t)scene.packet.wall_count*sizeof(scene.packet.walls[0])) &&
        cached_scene.things.count==scene.things.count &&
        !memcmp(cached_scene.things.items,scene.things.items,
            (size_t)scene.things.count*sizeof(scene.things.items[0])) &&
        !memcmp(cached_scene.things.cell_indices,scene.things.cell_indices,
            (size_t)scene.things.count*sizeof(scene.things.cell_indices[0]));
}

int main(int argc, char **argv)
{
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile *runtime, *before;
    FILE *file;
    int level, x, y, dir, group = -1;
    if (argc != 3 || !(file = fopen(argv[1], "rb"))) return 77;
    fclose(file);
    memset(&dungeon, 0, sizeof(dungeon));
    if (csb_v1_dungeon_load_from_file(&dungeon, argv[1]) ||
        csb_v1_dungeon_initialize_new_game_sft_pc34(&dungeon) ||
        csb_v1_dungeon_initialize_new_game_things_pc34(&dungeon) ||
        !csb_v1_dungeon_initial_party_pose_pc34(&dungeon, &level, &x, &y, &dir))
        return 1;
    runtime = calloc(1, sizeof(*runtime));
    before = malloc(sizeof(*before));
    if (!runtime || !before) return 1;
    csb_v1_runtime_init(runtime, NULL);
    runtime->variant_id = strcmp(argv[2], "J") == 0
        ? CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN;
    runtime->dungeon_handle = &dungeon;
    runtime->current_level = level;
    runtime->party_x = x; runtime->party_y = y; runtime->party_dir = dir;
    for (int i = 0; i < CSB_V22_F31_SURFACE_COUNT; ++i) {
        rects[i].width = rects[i].height = 16;
        rects[i].u0 = rects[i].v0 = 0.1f;
        rects[i].u1 = rects[i].v1 = 0.9f;
    }
    /* Stair rails take their wood from G251 and need its real size. */
    rects[CSB_V22_F31_DOOR_D1C_SET1].width = 96;
    rects[CSB_V22_F31_DOOR_D1C_SET1].height = 88;
    for (int aspect = 0; aspect < 2; ++aspect) {
        for (dir = 0; dir < 4; ++dir) {
            runtime->party_dir = dir;
            memcpy(before, runtime, sizeof(*before));
            if (!csb_v22_wide_scene_prepare(runtime, aspect ? 32 : 16,
                    9, rects, &scene) || !scene.valid ||
                memcmp(before, runtime, sizeof(*before)) ||
                !csb_v22_wide_visible_packet_build(&scene.cells, &scene.mesh,
                    rects, &reference) ||
                scene.packet.vertex_count != reference.vertex_count ||
                scene.packet.wall_count != reference.wall_count ||
                memcmp(scene.packet.vertices, reference.vertices,
                    (size_t)reference.vertex_count * CSB_V22_DRAW_VERTEX_FLOATS * sizeof(float)) ||
                memcmp(scene.packet.walls, reference.walls,
                    (size_t)reference.wall_count * sizeof(reference.walls[0])))
                return 1;
            /* The live path must retain exactly the full packet, without
             * first building and discarding the standalone visible packet. */
            if (!csb_v22_wide_scene_prepare_full(runtime, aspect ? 32 : 16,
                    9, rects, &scene) || !scene.valid ||
                memcmp(before, runtime, sizeof(*before)) ||
                !csb_v22_wide_draw_packet_build(&scene.mesh, rects, &reference) ||
                scene.packet.vertex_count != reference.vertex_count ||
                scene.packet.wall_count != reference.wall_count ||
                memcmp(scene.packet.vertices, reference.vertices,
                    (size_t)reference.vertex_count * CSB_V22_DRAW_VERTEX_FLOATS * sizeof(float)) ||
                memcmp(scene.packet.walls, reference.walls,
                    (size_t)reference.wall_count * sizeof(reference.walls[0])))
                return 1;
        }
    }
    /* Compare cached and uncached original geometry through source mutations.
     * The live Thing pass must still run when the geometry is reused. */
    {
        CSB_V1_F31DoorFrame doors={0,17,6,1,{0},{0}};
        size_t off=dungeon.level_offsets[0]+18*dungeon.level_heights[0]+6;
        uint8_t raw=dungeon.raw_data[off];
        int set=dungeon.map_door_set0[0];
        runtime->current_level=0; runtime->party_x=17; runtime->party_y=6;
        runtime->party_dir=1;
        if (!check_cached_frame(runtime,16,9,&doors,0) ||
            !check_cached_frame(runtime,16,9,&doors,1)) return 1;
        doors.flip[0]=1;
        if (!check_cached_frame(runtime,16,9,&doors,0) ||
            !check_cached_frame(runtime,16,9,&doors,1)) return 1;
        dungeon.raw_data[off]=(uint8_t)((raw&~7u)|2u);
        if (!check_cached_frame(runtime,16,9,&doors,0) ||
            !check_cached_frame(runtime,16,9,&doors,1)) return 1;
        dungeon.map_door_set0[0]=(set+1)&3;
        if (!check_cached_frame(runtime,16,9,&doors,0)) return 1;
        rects[0].u0=0.2f;
        if (!check_cached_frame(runtime,16,9,&doors,0)) return 1;
        rects[0].u0=0.1f;
        dungeon.raw_data[off]=raw; dungeon.map_door_set0[0]=set;
        /* This grate rises. With a clock it goes from step to step without a
         * jump, and stands where the game has it at the end. */
        {
            static const int steps[]={4,3,2,1,0,1,2,3,4};
            uint64_t ms=1000;
            float last=0.0f, lowest=2.0f, highest=-1.0f;
            for (int k=0; k<9*9; ++k, ms+=21) {
                float bottom=2.0f, lower=2.0f;
                dungeon.raw_data[off]=(uint8_t)((raw&~7)|steps[k/9]);
                csb_v22_door_glide_frame(&geometry_cache.doors,ms);
                if (!csb_v22_wide_scene_prepare_frame_cached(runtime,16,9,rects,
                        &cached_scene,&doors,&geometry_cache)) return 1;
                for (int q=0; q<cached_scene.mesh.quad_count; ++q) {
                    const CSB_V22_MeshQuad *quad=&cached_scene.mesh.quads[q];
                    const CSB_V22_WideCell *cell=&cached_scene.cells.cells[quad->source_square];
                    if (quad->surface!=CSB_V22_MESH_DOOR || cell->depth!=1 || cell->lateral ||
                        quad->normal[2]<0.5f) continue;
                    for (int v=0; v<4; ++v) {
                        if (quad->vertices[v].y<bottom) bottom=quad->vertices[v].y;
                        if (quad->vertices[v].v<lower) lower=quad->vertices[v].v;
                    }
                }
                if (bottom>1.0f) bottom=1.0f;
                else if (lower>0.02f) return 1; /* It shows its lower part. */
                if (k && fabsf(bottom-last)>0.05f) return 1;
                last=bottom;
                if (bottom<lowest) lowest=bottom;
                if (bottom>highest) highest=bottom;
                if (k%9==8 && steps[k/9]==2 && geometry_cache.doors.moving) return 1;
            }
            if (lowest>0.001f || highest<0.999f || last>0.05f) return 1;
            /* Without a clock the door jumps, as the game has it. */
            csb_v22_door_glide_frame(&geometry_cache.doors,0);
            dungeon.raw_data[off]=(uint8_t)((raw&~7)|2);
            if (!check_cached_frame(runtime,16,9,&doors,0) ||
                geometry_cache.doors.moving) return 1;
            dungeon.raw_data[off]=raw;
        }
        if (!check_cached_frame(runtime,32,9,&doors,0) ||
            !check_cached_frame(runtime,32,9,&doors,1)) return 1;
        if (!csb_v22_wide_scene_prepare_full(runtime,32,9,rects,&cached_scene) ||
            !check_cached_frame(runtime,32,9,&doors,0)) return 1;
        if (csb_v22_wide_scene_prepare_frame_cached(NULL,32,9,rects,&cached_scene,
                &doors,&geometry_cache) || geometry_cache.valid || cached_scene.valid ||
            !check_cached_frame(runtime,32,9,&doors,0)) return 1;
    }
    /* The carved stone view goes on beyond the third row. Five squares east
     * of (13,6) is a closed door. Opening it must rebuild the geometry,
     * although it lies outside the near cells. */
    {
        size_t off=dungeon.level_offsets[0]+18*dungeon.level_heights[0]+6;
        uint8_t raw=dungeon.raw_data[off];
        runtime->party_x=13; runtime->party_y=6; runtime->party_dir=1;
        geometry_cache.carved_stone=1;
        if ((raw>>5)!=4 || (raw&7)!=4) return 1;
        for (int open=0; open<2; ++open) {
            int doors_seen=0, aside=0;
            if (open) dungeon.raw_data[off]=(uint8_t)(raw&~7u);
            for (int again=0; again<2; ++again)
                if (!csb_v22_wide_scene_prepare_frame_cached(runtime,16,9,rects,
                        &cached_scene,NULL,&geometry_cache) ||
                    geometry_cache.reused!=again) return 1;
            for (int i=0; i<cached_scene.beyond.count; ++i) {
                const int faces=cached_scene.beyond.cells[i].faces;
                if (cached_scene.beyond.cells[i].lateral) continue;
                if (cached_scene.beyond.cells[i].depth==4) aside=faces&14;
                if (faces&48) {
                    if (cached_scene.beyond.cells[i].depth!=5 || !(faces&16)) return 1;
                    ++doors_seen;
                }
            }
            /* The corridor has a wall on both sides at the fourth row. */
            if (doors_seen!=!open || aside!=12) return 1;
            const int near_end=cached_scene.mesh.quad_count*6;
            if (cached_scene.packet.vertex_count<=near_end) return 1;
            for (int v=near_end; v<cached_scene.packet.vertex_count; ++v) {
                const float z=cached_scene.packet.vertices[v*CSB_V22_DRAW_VERTEX_FLOATS+2];
                if (z>-3.49f || z<-8.51f) return 1;
            }
            /* For an eye on its way the squares beside and behind the party
             * are there too. The still view comes back as it was. */
            {
                const int still=cached_scene.packet.vertex_count;
                int behind=0, back_wall=0;
                geometry_cache.passing=1;
                if (!csb_v22_wide_scene_prepare_frame_cached(runtime,16,9,rects,
                        &cached_scene,NULL,&geometry_cache) || geometry_cache.reused ||
                    cached_scene.packet.vertex_count<=still ||
                    cached_scene.packet.wall_count>CSB_V22_WIDE_MAX_WALLS) return 1;
                for (int i=0; i<cached_scene.beyond.count; ++i) {
                    const int faces=cached_scene.beyond.cells[i].faces;
                    const int lateral=cached_scene.beyond.cells[i].lateral;
                    if (faces&64 && (cached_scene.beyond.cells[i].depth || !lateral))
                        return 1;
                    if (cached_scene.beyond.cells[i].depth>=0) continue;
                    if (!(faces&1) || (faces&2)) return 1;
                    /* No wall here stands between the eye and the party. */
                    if ((faces&4 && lateral>=0) || (faces&8 && lateral<=0)) return 1;
                    behind+=abs(lateral)<=1;
                }
                if (behind!=3) return 1;
                /* Across the corridor before the door the wall is behind the
                 * party. */
                runtime->party_dir=0; runtime->party_x=17;
                if (!csb_v22_wide_scene_prepare_frame_cached(runtime,16,9,rects,
                        &cached_scene,NULL,&geometry_cache)) return 1;
                for (int i=0; i<cached_scene.beyond.count; ++i)
                    if (cached_scene.beyond.cells[i].faces&64) {
                        if (cached_scene.beyond.cells[i].depth) return 1;
                        back_wall|=!cached_scene.beyond.cells[i].lateral;
                    }
                if (!back_wall) return 1;
                runtime->party_dir=1; runtime->party_x=13;
                geometry_cache.passing=0;
                if (!csb_v22_wide_scene_prepare_frame_cached(runtime,16,9,rects,
                        &cached_scene,NULL,&geometry_cache) || geometry_cache.reused ||
                    cached_scene.packet.vertex_count!=still) return 1;
            }
            /* Far walls throw no shadows. */
            if (!csb_v22_wide_scene_prepare_frame(runtime,16,9,rects,&scene,NULL) ||
                scene.beyond.count || scene.packet.vertex_count!=near_end ||
                scene.packet.wall_count!=cached_scene.packet.wall_count) return 1;
        }
        dungeon.raw_data[off]=raw;
        geometry_cache.carved_stone=0;
    }
    /* D1C, D2C and D3C of the same original gate at (18,6). Validate
     * the clear span between jambs and that the masked shadow follows it. */
    runtime->current_level = 0;
    runtime->party_y = 6;
    runtime->party_dir = 1;
    for (int depth = 1; depth <= 3; ++depth) {
        static const int spans[] = {86, 58, 40};
        int found = 0;
        runtime->party_x = 18 - depth;
        if (!csb_v22_wide_scene_prepare_full(runtime, 16, 9, rects, &scene)) return 1;
        for (int i = 0; i < scene.packet.wall_count; ++i) {
            const CSB_V22_DrawWall *wall = &scene.packet.walls[i];
            if (!wall->masked || fabsf(wall->z0 + depth) > 0.05f ||
                wall->z0 != wall->z1 || wall->x0 * wall->x1 >= 0.0f) continue;
            float w = CSB_V22_PROJECTION_A - CSB_V22_PROJECTION_B*wall->z0;
            float pixels = 80.0f * fabsf(wall->x1 - wall->x0) / w;
            if (fabsf(pixels - spans[depth-1]) > 0.001f ||
                fabsf(wall->x1 + wall->x0) > 0.001f) return 1;
            ++found;
        }
        if (found != 1) return 1;
    }
    /* Keep the original vertical prison gate first. Then substitute
     * the other three sets to check that only Ra can reflect.
     * C3791..3, C3761..3 and C3731..3 use inclusive bottom anchors. */
    {
        static const int rows[3][3] = {{23,45,67}, {17,32,47}, {11,21,31}};
        static const int heights[] = {88,61,38};
        size_t offset = dungeon.level_offsets[0] + 18*dungeon.level_heights[0] + 6;
        uint8_t raw = dungeon.raw_data[offset];
        if (raw != 0x94 || dungeon.map_door_set0[0] != 0) return 1;
        for (int set = 0; set <= 3; ++set) for (int depth = 1; depth <= 3; ++depth) {
            dungeon.map_door_set0[0] = set;
            runtime->party_x = 18 - depth;
            for (int state = 1; state <= 3; ++state) {
                int faces = 0, masks = 0, mask_index = -1;
                float fraction = (float)rows[depth-1][state-1] / heights[depth-1];
                float top_v = (float)(rows[depth-1][state-1]-1) / (heights[depth-1]-1);
                dungeon.raw_data[offset] = (uint8_t)((raw & ~7) | state);
                if (!csb_v22_wide_scene_prepare_full(runtime, 16, 9, rects, &scene))
                    return 1;
                for (int i = 0; i < scene.mesh.quad_count; ++i) {
                    const CSB_V22_MeshQuad *q = &scene.mesh.quads[i];
                    const CSB_V22_WideCell *cell = &scene.cells.cells[q->source_square];
                    if (cell->depth != depth || cell->lateral ||
                        q->surface != CSB_V22_MESH_DOOR) continue;
                    if (q->door_set != set) return 1;
                    ++faces;
                    for (int j = 0; j < 4; ++j) {
                        const CSB_V22_MeshVertex *v = &q->vertices[j];
                        if (fabsf(v->y - (v->v > 0 ? 1 : 1 - fraction)) > 1e-5f ||
                            fabsf(v->v - (v->v > 0 ? top_v : 0)) > 1e-5f)
                            return 1;
                    }
                }
                for (int i = 0; i < scene.packet.wall_count; ++i) {
                    const CSB_V22_DrawWall *wall = &scene.packet.walls[i];
                    if (!wall->masked || fabsf(wall->z0 + depth) > 0.05f ||
                        wall->x0 * wall->x1 >= 0.0f) continue;
                    ++masks;
                    mask_index = i;
                    if (fabsf(wall->bottom - (1 - fraction)) > 1e-5f ||
                        wall->top != 1 || fabsf(wall->v0 - 0.1f) > 1e-5f ||
                        fabsf(wall->v1 - (0.1f + 0.8f*top_v)) > 1e-5f)
                        return 1;
                }
                if (faces != 6 || masks != 1) return 1;
                /* The shadow uses the same reflected source rows. A pose
                 * or state change invalidates the previous F0128 page. */
                for (int stale = 0; stale <= 2; ++stale) {
                    CSB_V1_F31DoorFrame frame = {0,18-depth,6,1,{0},{0}};
                    frame.flip[depth-1] = 3;
                    frame.state[depth-1] = (uint8_t)(state + (stale == 1));
                    if (stale == 2) ++frame.x;
                    if (!csb_v22_wide_scene_prepare_frame(runtime, 16, 9, rects,
                            &scene, &frame) || mask_index >= scene.packet.wall_count)
                        return 1;
                    const CSB_V22_DrawWall *wall = &scene.packet.walls[mask_index];
                    float start = stale || set != 3 ? 0.1f : 0.9f;
                    float end = stale || set != 3 ? 0.9f : 0.1f;
                    if (!wall->masked || fabsf(wall->u0 - start) > 1e-5f ||
                        fabsf(wall->u1 - end) > 1e-5f || fabsf(wall->v0 - start) > 1e-5f ||
                        fabsf(wall->v1 - (start + (end-start)*top_v)) > 1e-5f)
                        return 1;
                }
            }
        }
        dungeon.raw_data[offset] = raw;
        dungeon.map_door_set0[0] = 0;
    }
    if (dungeon.level_count > 1) {
        runtime->current_level = 1;
        runtime->party_x = 2; runtime->party_y = 10; runtime->party_dir = 3;
        if (!csb_v22_wide_scene_prepare(runtime, 32, 9, rects, &scene)) return 1;
        for (int i = 0; i < scene.things.count; ++i)
            if (scene.things.items[i].type == 4) { group = i; break; }
        if (group < 0 || scene.unresolved_groups < 1) return 1;
        if (!check_cached_frame(runtime,32,9,NULL,0) ||
            !check_cached_frame(runtime,32,9,NULL,1)) return 1;
        {
            const CSB_V22_SceneThing thing = scene.things.items[group];
            CSB_V1_RuntimeActiveGroupState *active = &runtime->active_group_state[0];
            memset(active, 0, sizeof(*active));
            active->valid = 1;
            active->group_thing = thing.handle;
            active->map_index = runtime->current_level;
            active->map_x = thing.map_x; active->map_y = thing.map_y;
            active->cells = 0xff;
            runtime->active_group_state_count = 1;
            if (!check_cached_frame(runtime,32,9,NULL,1) ||
                !cached_scene.things.items[group].active_group_resolved ||
                cached_scene.things.items[group].active_cells != 0xff) return 1;
            if (!csb_v22_wide_scene_prepare(runtime, 32, 9, rects, &scene) ||
                !scene.things.items[group].active_group_resolved ||
                scene.things.items[group].active_cells != 0xff) return 1;
        }
    }
    if (group < 0) return 1;
    if (csb_v22_wide_scene_prepare(runtime, 33, 9, rects, &scene) || scene.valid ||
        csb_v22_wide_scene_prepare(NULL, 16, 9, rects, &scene) || scene.valid)
        return 1;
    printf("F31 wide scene: source geometry and runtime ownership verified, live group=%s\n",
           group >= 0 ? "resolved" : "not present in fixture");
    runtime->dungeon_handle = NULL;
    csb_v1_runtime_cleanup(runtime);
    free(before); free(runtime);
    csb_v1_dungeon_free(&dungeon);
    return 0;
}
