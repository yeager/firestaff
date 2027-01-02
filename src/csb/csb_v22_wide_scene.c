#include "csb_v22_wide_scene.h"
#include "csb_v22_scene_source.h"
#include "csb_v22_door_source.h"
#include "csb_v1_boot.h"
#include "csb_v22_source_projection.h"

#include <stdlib.h>
#include <string.h>

static int read_square(void *context, int level, int x, int y)
{
    return csb_v1_dungeon_f0151_get_square_pc34(context, level, x, y);
}

static int read_door_set(void *context, int level, int x, int y)
{
    return csb_v22_door_set_from_dungeon(context, level, x, y);
}

/* Geometry also depends on door records outside the 19 source cells.
 * Capture their vertical and set fields even when the current door state
 * emits no panel. A later source mutation must invalidate the packet. */
static void geometry_door_fields(const CSB_V1_DungeonData *dungeon, int level,
    const CSB_V22_WideCells *cells, int8_t vertical[CSB_V22_WIDE_MAX_CELLS],
    int8_t sets[CSB_V22_WIDE_MAX_CELLS])
{
    memset(vertical,-1,CSB_V22_WIDE_MAX_CELLS);
    memset(sets,-1,CSB_V22_WIDE_MAX_CELLS);
    for (int i=0;i<cells->count;++i) {
        const CSB_V22_WideCell *cell=&cells->cells[i];
        if (cell->depth>=4 || (cell->raw_square>>5)!=4) continue;
        vertical[i]=(int8_t)csb_v22_door_vertical_from_dungeon(
            (void *)dungeon,level,cell->map_x,cell->map_y);
        sets[i]=(int8_t)csb_v22_door_set_from_dungeon(
            dungeon,level,cell->map_x,cell->map_y);
    }
}

/* DUNGEON.C F0172 shows a closed fake wall as a wall. Stairs are built behind
 * a wall face nearer to the party, so they close the view here. `door` gets
 * the face bits and the set of a closed door. A grate does not hide what is
 * behind it, so a door never counts as solid. */
static int far_solid(const CSB_V1_RuntimeProfile *runtime, int depth,
                      int lateral, int door[2])
{
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    const int d = runtime->party_dir & 3, r = (d + 1) & 3;
    const int x = runtime->party_x + depth * dx[d] + lateral * dx[r];
    const int y = runtime->party_y + depth * dy[d] + lateral * dy[r];
    const int raw = read_square(runtime->dungeon_handle, runtime->current_level, x, y);
    const int type = raw >> 5;
    if (raw < 0 || type == 0 || type == 3 || (type == 6 && !(raw & 4)))
        return 1;
    if (door && type == 4 && (raw & 7) == 4) {
        door[0] = ((raw >> 3) & 1) != (d & 1) ? 16 : 32;
        door[1] = read_door_set(runtime->dungeon_handle, runtime->current_level, x, y);
        if (door[1] < 0 || door[1] > 3) door[0] = door[1] = 0;
    }
    return 0;
}

static int scene_cell(const CSB_V22_WideScene *scene, int depth, int lateral)
{
    for (int i = 0; i < scene->cells.count; ++i)
        if (scene->cells.cells[i].depth == depth &&
            scene->cells.cells[i].lateral == lateral) return 1;
    return 0;
}

/* An eye on its way turns up to 45 degrees, where a 32:9 picture reaches a
 * little behind the party, and comes out between two squares. Collect the
 * squares it meets there. The scene draws all walls of its own solid squares. */
static void find_around(const CSB_V22_WideScene *scene,
    const CSB_V1_RuntimeProfile *runtime, CSB_V22_WideFar *out)
{
    static const int next[4][3] = {{1, 0, 2}, {0, -1, 4}, {0, 1, 8}, {-1, 0, 64}};
    for (int depth = -1; depth <= CSB_V22_WIDE_MAX_DEPTH; ++depth)
        for (int lateral = -5; lateral <= 5; ++lateral) {
            int faces = !scene_cell(scene, depth, lateral);
            /* The floor right behind the party shows also where rock is. */
            if (!(depth < 0 && abs(lateral) <= 1) && (depth || lateral) &&
                far_solid(runtime, depth, lateral, NULL)) continue;
            for (int side = 0; side < 4; ++side) {
                const int d = depth + next[side][0], l = lateral + next[side][1];
                /* Behind the party only walls that face away from it: others
                 * would stand before an eye that comes from there. */
                if (depth < 0 && (side == 0 || side == 3 || lateral * next[side][1] < 1)) continue;
                if (depth > 0 && side == 3) continue;
                if (!scene_cell(scene, d, l) && far_solid(runtime, d, l, NULL))
                    faces |= next[side][2];
            }
            if (!faces || out->count >= CSB_V22_WIDE_FAR_MAX) continue;
            out->cells[out->count].depth = (int8_t)depth;
            out->cells[out->count].lateral = (int8_t)lateral;
            out->cells[out->count].door_set = 0;
            out->cells[out->count++].faces = (uint8_t)faces;
        }
}

/* The original draws walls up to the third row (DUNVIEW.C F0128). In the
 * carved stone view that left a black box at the end of a long corridor.
 * Collect what can be reached from that row. */
static void find_far(const CSB_V22_WideScene *scene,
    const CSB_V1_RuntimeProfile *runtime, int width, int height,
    CSB_V22_WideFar *out)
{
    enum { ROWS = CSB_V22_WIDE_FAR_DEPTH - 2, SPAN = 33 };
    uint8_t reached[ROWS][SPAN] = {{0}};
    for (int i = 0; i < scene->cells.count; ++i) {
        const CSB_V22_WideCell *cell = &scene->cells.cells[i];
        if (cell->depth == 3)
            reached[0][cell->lateral + 16] = !far_solid(runtime, 3, cell->lateral, NULL);
    }
    for (int row = 0; row < ROWS; ++row) {
        const int depth = row + 3;
        /* Open squares side by side lead to each other. */
        for (int pass = 0; row && pass < 2; ++pass)
            for (int n = 1; n < SPAN; ++n) {
                const int at = pass ? SPAN - 1 - n : n, from = pass ? at + 1 : at - 1;
                if (reached[row][from] && !reached[row][at])
                    reached[row][at] = !far_solid(runtime, depth, at - 16, NULL);
            }
        for (int at = 0; at < SPAN; ++at) {
            const int lateral = at - 16, aside = abs(lateral);
            int faces = depth > 4, ahead, door[2] = {0, 0};
            if (!reached[row][at]) continue;
            ahead = !far_solid(runtime, depth + 1, lateral, NULL);
            if (ahead && row + 1 < ROWS) reached[row + 1][at] = 1;
            /* The same cone as csb_v22_wide_cells_build. */
            if (aside && (int64_t)(2 * aside - 1) * height >
                         (int64_t)(2 * depth + 1) * width) continue;
            if (!ahead) faces |= 2;
            if (row && far_solid(runtime, depth, lateral - 1, NULL)) faces |= 4;
            if (row && far_solid(runtime, depth, lateral + 1, NULL)) faces |= 8;
            if (row) far_solid(runtime, depth, lateral, door);
            faces |= door[0];
            if (!faces || out->count >= CSB_V22_WIDE_FAR_MAX) continue;
            out->cells[out->count].depth = (int8_t)depth;
            out->cells[out->count].lateral = (int8_t)lateral;
            out->cells[out->count].door_set = (uint8_t)door[1];
            out->cells[out->count++].faces = (uint8_t)faces;
        }
    }
}

/* Plain quads after the packet of the near squares. They cast no shadow and
 * own no ornament. A full packet leaves the rest dark. */
static int draw_far(CSB_V22_WideScene *scene, const CSB_V22_AtlasRect *rects)
{
    static const float uv[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    static const float normals[8][3] = {
        {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {1, 0, 0}, {-1, 0, 0},
        {0, 0, 1}, {1, 0, 0}, {0, 0, -1}};
    CSB_V22_DrawPacket one;
    CSB_V22_SceneMesh mesh;
    for (int i = 0; i < scene->beyond.count; ++i) {
        const int faces = scene->beyond.cells[i].faces;
        const float l = (float)scene->beyond.cells[i].lateral - 0.5f, r = l + 1.0f;
        const float n = 0.5f - (float)scene->beyond.cells[i].depth, f = n - 1.0f;
        const float x = l + 0.5f, z = n - 0.5f;
        const float corners[8][4][3] = {
            {{l, 0, n}, {r, 0, n}, {r, 0, f}, {l, 0, f}},
            {{l, 1, f}, {r, 1, f}, {r, 1, n}, {l, 1, n}},
            {{l, 0, f}, {r, 0, f}, {r, 1, f}, {l, 1, f}},
            {{l, 0, n}, {l, 0, f}, {l, 1, f}, {l, 1, n}},
            {{r, 0, f}, {r, 0, n}, {r, 1, n}, {r, 1, f}},
            {{l, 0, z}, {r, 0, z}, {r, 1, z}, {l, 1, z}},
            {{x, 0, n}, {x, 0, f}, {x, 1, f}, {x, 1, n}},
            {{r, 0, n}, {l, 0, n}, {l, 1, n}, {r, 1, n}}};
        mesh.quad_count = 0;
        for (int side = 0; side < 8; ++side) {
            if (!(faces & (side < 2 ? 1 : 1 << (side - 1)))) continue;
            CSB_V22_MeshQuad *quad = &mesh.quads[mesh.quad_count++];
            memset(quad, 0, sizeof(*quad));
            quad->surface = side == 0 ? CSB_V22_MESH_FLOOR :
                side == 1 ? CSB_V22_MESH_CEILING :
                side < 5 || side == 7 ? CSB_V22_MESH_WALL : CSB_V22_MESH_DOOR;
            quad->door_set = scene->beyond.cells[i].door_set;
            quad->door_shadow_skip = 1;
            memcpy(quad->normal, normals[side], sizeof(quad->normal));
            /* The normal of a door along the view faces the party. */
            if (side == 6 && x > 0) quad->normal[0] = -1;
            for (int v = 0; v < 4; ++v) {
                quad->vertices[v].x = corners[side][v][0];
                quad->vertices[v].y = corners[side][v][1];
                quad->vertices[v].z = corners[side][v][2];
                quad->vertices[v].u = uv[v][0];
                quad->vertices[v].v = uv[v][1];
            }
        }
        if (!csb_v22_draw_packet_build(&mesh, rects, &one)) return 0;
        if (one.vertex_count > CSB_V22_WIDE_MAX_VERTICES - scene->packet.vertex_count)
            return 1;
        memcpy(scene->packet.vertices +
                   scene->packet.vertex_count * CSB_V22_DRAW_VERTEX_FLOATS,
               one.vertices, (size_t)one.vertex_count *
                   CSB_V22_DRAW_VERTEX_FLOATS * sizeof(float));
        scene->packet.vertex_count += one.vertex_count;
    }
    return 1;
}

static int geometry_cache_matches(const CSB_V22_WideGeometryCache *cache,
    const CSB_V22_WideScene *scene, const CSB_V1_RuntimeProfile *runtime,
    int width, int height, const CSB_V22_AtlasRect *rects,
    const CSB_V1_F31DoorFrame *doors, const int8_t *vertical, const int8_t *sets,
    const float *places)
{
    if (memcmp(cache->door_place,places,sizeof(cache->door_place)) ||
        cache->dungeon!=runtime->dungeon_handle || cache->width!=width ||
        cache->height!=height || cache->has_doors!=!!doors ||
        memcmp(&cache->snapshot,&scene->snapshot,sizeof(scene->snapshot)) ||
        memcmp(&cache->cells,&scene->cells,sizeof(scene->cells)) ||
        memcmp(&cache->beyond,&scene->beyond,sizeof(scene->beyond)) ||
        memcmp(cache->door_vertical,vertical,sizeof(cache->door_vertical)) ||
        memcmp(cache->door_set,sets,sizeof(cache->door_set)) ||
        memcmp(cache->rects,rects,sizeof(cache->rects))) return 0;
    return !doors || (cache->door_pose[0]==doors->level &&
        cache->door_pose[1]==doors->x && cache->door_pose[2]==doors->y &&
        cache->door_pose[3]==doors->direction &&
        !memcmp(cache->door_flip,doors->flip,sizeof(cache->door_flip)) &&
        !memcmp(cache->door_state,doors->state,sizeof(cache->door_state)));
}

/* How much of the door ahead F0111 shows at a step, and the top of that part
 * in the picture. */
static int panel_step(int depth, int state, float *height, float *top)
{
    static const int panel_width[] = {96, 64, 44};
    static const int panel_height[] = {88, 61, 38};
    DM1_CenterDoorBlitPc34 blits[2];
    *height = *top = state >= 4 ? 1.0f : 0.0f;
    if (state < 1 || state > 3) return 1;
    if (csb_v1_viewport_f31_center_door_blits_pc34(depth - 1, state, 1,
            panel_width[depth-1], panel_height[depth-1], blits) != 1) return 0;
    *height = (float)blits[0].height / panel_height[depth-1];
    /* Atlas bounds are texel centers, so N rows span N-1 intervals. */
    *top = (float)(blits[0].height - 1) / (panel_height[depth-1] - 1);
    return 1;
}

/* F31 F0111 draws the front door at C3790, C3760, C3730.
 * A full world-width panel hides outer uprights or boards behind the
 * jambs. Fit the relief to the C726/727, C724/725 and C722/723
 * clear spans. F31 paints the wider door over the frame, while Modern
 * recesses it between the jambs. Apply the same width to
 * the back, edges and moving leaves before building the shadow packet.
 * Keep the floor and ceiling contacts of the world-space panel. */
static void fit_center_panels(CSB_V22_WideScene *scene, int direction,
                              const CSB_V1_F31DoorFrame *doors, int carved_stone,
                              const float *places)
{
    static const float widths[] = {
        155 - (44 + 25), 141 - (65 + 18), 132 - (82 + 10)
    };
    /* F0111 anchors rising leaves at an inclusive bottom row. Convert
     * the source crop to a fraction before fitting the full-size D1
     * texture used at every distance. Atlas V starts at the bottom. */
    float visible_height[4] = {0}, top_v[4] = {0};
    for (int i = 0; i < CSB_V22_SCENE_SNAPSHOT_CELLS; ++i) {
        const CSB_V22_SnapshotCell *cell = &scene->snapshot.cells[i];
        const int depth = cell->local.depth;
        float place = (float)cell->door_state;
        if (depth < 1 || depth > 3 || cell->local.lateral ||
            cell->door_vertical != 1 || cell->door_state < 1 ||
            cell->door_state > 3) continue;
        for (int c = 0; places && c < scene->cells.count; ++c)
            if (scene->cells.cells[c].depth == depth && !scene->cells.cells[c].lateral &&
                places[c] >= 0.0f) place = places[c];
        const int below = (int)place;
        float height[2], top[2];
        if (!panel_step(depth, below, &height[0], &top[0]) ||
            !panel_step(depth, below < 4 ? below + 1 : 4, &height[1], &top[1])) continue;
        visible_height[depth] = height[0] + (place - (float)below) * (height[1] - height[0]);
        top_v[depth] = top[0] + (place - (float)below) * (top[1] - top[0]);
    }
    for (int i = 0; i < scene->mesh.quad_count; ++i) {
        CSB_V22_MeshQuad *quad = &scene->mesh.quads[i];
        if ((quad->surface != CSB_V22_MESH_DOOR &&
             quad->surface != CSB_V22_MESH_DOOR_DESTROYED) ||
             (quad->door_set < 0 || quad->door_set > 3))
            continue;
        const CSB_V22_WideCell *cell = &scene->cells.cells[quad->source_square];
        if ((cell->raw_square >> 5) != 4 ||
            cell->depth < 1 || cell->depth > 3 ||
            ((cell->raw_square >> 3) & 1) == (direction & 1)) continue;
        /* Doors beside the view get the jambs of the nearest door, and so
         * its width. D3L and D3R have their own (F0116, F0117). */
        const int beside = cell->lateral != 0;
        if (beside && (!carved_stone ||
                       (cell->depth == 3 && abs(cell->lateral) == 1))) continue;
        /* Use the near face of give_door_panels_depth, even for the back. */
        const int depth = beside ? 1 : cell->depth;
        const float z = 0.02f - (float)depth;
        const float w = CSB_V22_PROJECTION_A - CSB_V22_PROJECTION_B*z;
        const float scale = widths[depth - 1] * (2.0f*w / 160.0f);
        /* F0111 reflects the full bitmap before clipping. Mapping the
         * cropped coordinates back into that bitmap preserves this order. */
        const int state = cell->raw_square & 7;
        const int flip = doors && quad->door_set == 3 && state >= 1 && state <= 4 &&
            doors->state[cell->depth - 1] == state ? doors->flip[cell->depth - 1] : 0;
        for (int v = 0; v < 4; ++v) {
            CSB_V22_MeshVertex *vertex = &quad->vertices[v];
            vertex->x = (vertex->x - (float)cell->lateral) * scale +
                (float)cell->lateral;
            if (beside) continue;
            if (visible_height[cell->depth] > 0) {
                if (vertex->y < 1) vertex->y = 1 - visible_height[cell->depth];
                else vertex->v = top_v[cell->depth];
            }
            if (flip & 1) vertex->u = 1 - vertex->u;
            if (flip & 2) vertex->v = 1 - vertex->v;
        }
    }
}

/* The mesh has the doors on their way at one of the steps 1 to 3. Move them to
 * where they are. A rising door shows the lower part of its picture, and the
 * halves of a split door go to their sides. */
static void move_door_panels(CSB_V22_WideScene *scene, int direction,
                             const int8_t *vertical, const float *places)
{
    for (int i = 0; i < scene->mesh.quad_count; ++i) {
        CSB_V22_MeshQuad *quad = &scene->mesh.quads[i];
        const int at = quad->source_square;
        if (quad->surface != CSB_V22_MESH_DOOR || at < 0 || at >= scene->cells.count ||
            places[at] < 0.0f) continue;
        const CSB_V22_WideCell *cell = &scene->cells.cells[at];
        const float state = (float)(cell->raw_square & 7), place = places[at];
        if (vertical[at]) {
            for (int v = 0; v < 4; ++v) {
                CSB_V22_MeshVertex *vertex = &quad->vertices[v];
                if (vertex->y < 0.999f) vertex->y += (state - place) * 0.25f;
                else if (fabsf(quad->normal[1]) < 0.5f) vertex->v *= place / state;
            }
        } else {
            const int along = ((cell->raw_square >> 3) & 1) == (direction & 1);
            const float middle = along ? -(float)cell->depth : (float)cell->lateral;
            float sum = 0.0f;
            for (int v = 0; v < 4; ++v)
                sum += along ? quad->vertices[v].z : quad->vertices[v].x;
            const float shift = (sum * 0.25f < middle ? -0.125f : 0.125f) * (state - place);
            for (int v = 0; v < 4; ++v)
                if (along) quad->vertices[v].z += shift;
                else quad->vertices[v].x += shift;
        }
    }
}

/* Give the squares of moving doors the step of the mesh to start from. */
static void find_moving_doors(const CSB_V1_RuntimeProfile *runtime, CSB_V22_WideScene *scene,
                              CSB_V22_DoorGlide *glide, float *places)
{
    for (int i = 0; i < scene->cells.count; ++i) {
        CSB_V22_WideCell *cell = &scene->cells.cells[i];
        const int state = cell->raw_square & 7;
        if ((cell->raw_square >> 5) != 4 || cell->depth > 3 || state > 4) continue;
        float place = csb_v22_door_glide_place(glide, runtime->current_level,
                                               cell->map_x, cell->map_y, state);
        if (place == (float)state) continue;
        if (place < 0.04f) place = 0.04f;
        const int from = place > 3.0f ? 3 : (int)ceilf(place);
        places[i] = place;
        cell->raw_square = (cell->raw_square & ~7) | from;
        for (int k = 0; k < CSB_V22_SCENE_SNAPSHOT_CELLS; ++k) {
            CSB_V22_SnapshotCell *shown = &scene->snapshot.cells[k];
            if (shown->local.depth != cell->depth || shown->local.lateral != cell->lateral)
                continue;
            shown->raw_square = cell->raw_square;
            shown->door_state = from;
            shown->door_vertical = csb_v22_door_vertical_from_dungeon(
                runtime->dungeon_handle, runtime->current_level, cell->map_x, cell->map_y);
        }
    }
}

/* DUNVIEW.C F0112 through F0128: an open pit on the level above shows in the
 * ceiling of squares up to two steps ahead. Front doors and stairs ahead skip
 * it, and so do walls. */
static void ceiling_pits(const CSB_V1_RuntimeProfile *runtime, CSB_V22_WideCells *cells)
{
    for (int i = 0; i < cells->count; ++i) {
        CSB_V22_WideCell *cell = &cells->cells[i];
        const int type = cell->raw_square >> 5;
        int x = cell->map_x, y = cell->map_y, above, raw;
        if (cell->depth > 3 || type == 0 || type == 3 || type == 4 ||
            (type == 6 && !(cell->raw_square & 4))) continue;
        above = csb_v1_dungeon_f0154_get_location_after_level_change_pc34(
            runtime->dungeon_handle, runtime->current_level, -1, &x, &y);
        if (above < 0) continue;
        raw = csb_v1_dungeon_get_raw_square(runtime->dungeon_handle, above, x, y);
        cell->ceiling_pit = raw >= 0 && (raw >> 5) == 2 && (raw & 8);
    }
}

static int prepare(
    const CSB_V1_RuntimeProfile *runtime, int width, int height,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    CSB_V22_WideScene *workspace, int full, const CSB_V1_F31DoorFrame *doors,
    CSB_V22_WideGeometryCache *cache)
{
    int8_t vertical[CSB_V22_WIDE_MAX_CELLS], sets[CSB_V22_WIDE_MAX_CELLS];
    float places[CSB_V22_WIDE_MAX_CELLS];
    int was_cached, reused=0;
    for (int i=0; i<CSB_V22_WIDE_MAX_CELLS; ++i) places[i]=-1.0f;
    if (!workspace) return 0;
    was_cached=cache && cache->valid && cache->owner==workspace &&
        workspace->cache_owner==cache;
    if (cache) { cache->valid=0; cache->reused=0; }
    workspace->cache_owner=NULL;
    workspace->valid = 0;
    workspace->unresolved_groups = 0;
    if (!runtime || !rects || !runtime->dungeon_handle ||
        !csb_v22_scene_variant_supported((int)runtime->variant_id) ||
        runtime->current_level < 0 ||
        runtime->current_level >= runtime->dungeon_handle->level_count ||
        width <= 0 || height <= 0 || (int64_t)width * 5 < (int64_t)height * 8 ||
        (int64_t)width * 9 > (int64_t)height * 32 ||
        !csb_v22_scene_snapshot_build_with_doors(
            read_square, csb_v22_door_vertical_from_dungeon,
            runtime->dungeon_handle, runtime->current_level, runtime->party_x,
            runtime->party_y, runtime->party_dir, &workspace->snapshot) ||
        !csb_v22_wide_cells_build(read_square, runtime->dungeon_handle,
            runtime->current_level, runtime->party_x, runtime->party_y,
            runtime->party_dir, width, height, &workspace->cells))
        return 0;
    if (cache) find_moving_doors(runtime, workspace, &cache->doors, places);
    ceiling_pits(runtime, &workspace->cells);
    memset(&workspace->beyond, 0, sizeof(workspace->beyond));
    if (cache && cache->passing)
        find_around(workspace, runtime, &workspace->beyond);
    if (cache && cache->carved_stone)
        find_far(workspace, runtime, width, height, &workspace->beyond);
    if (doors && (doors->level != runtime->current_level ||
                  doors->x != runtime->party_x || doors->y != runtime->party_y ||
                  doors->direction != runtime->party_dir)) doors = NULL;
    if (cache) {
        geometry_door_fields(runtime->dungeon_handle,runtime->current_level,
                             &workspace->cells,vertical,sets);
        reused=was_cached && geometry_cache_matches(cache,workspace,runtime,
            width,height,rects,doors,vertical,sets,places);
    }
    if (!reused) {
        CSB_V22_WideCells cells=workspace->cells;
        /* The party sees the rails of the stairs it stands on. */
        for (int i=0; cache && cache->carved_stone && i<cells.count; ++i) {
            CSB_V22_WideCell *cell=&cells.cells[i];
            if ((cell->raw_square>>5)!=3 || cell->depth>3) continue;
            if (cell->depth || cell->lateral) cell->raw_square=0;
            else cell->raw_square|=CSB_V22_CARVED_STAIR;
        }
        if (!csb_v22_wide_mesh_build(&cells, runtime->current_level,
                runtime->party_dir, csb_v22_door_vertical_from_dungeon,
                read_door_set, runtime->dungeon_handle, &workspace->mesh)) return 0;
        if (cache) move_door_panels(workspace, runtime->party_dir, vertical, places);
    }
    if (!reused && full) fit_center_panels(workspace, runtime->party_dir, doors,
                                              cache && cache->carved_stone, places);
    if ((!reused && !(full ? csb_v22_wide_draw_packet_build(&workspace->mesh, rects,
                     &workspace->packet) :
                 csb_v22_wide_visible_packet_build(&workspace->cells,
                     &workspace->mesh, rects, &workspace->packet))) ||
        (!reused && !draw_far(workspace, rects)) ||
        !csb_v22_wide_things_collect_pc34(runtime->dungeon_handle,
            &workspace->cells, &workspace->snapshot, &workspace->things))
        return 0;
    csb_v22_wide_things_add_live(runtime, &workspace->cells, &workspace->things);

    /* Use the same live-group owner as the source-framed path. A group
     * outside the active simulation set cannot safely be inferred from its
     * static record. Keep it unresolved for the presentation caller. */
    for (int i = 0; i < workspace->things.count; ++i) {
        CSB_V22_SceneThings one, resolved;
        if (workspace->things.items[i].type != 4) continue;
        one.count = 1;
        one.items[0] = workspace->things.items[i];
        if (!csb_v22_scene_things_resolve_active_groups_pc34(
                runtime, &one, &resolved)) {
            ++workspace->unresolved_groups;
            continue;
        }
        workspace->things.items[i] = resolved.items[0];
    }
    workspace->valid = 1;
    if (cache) {
        cache->owner=workspace;
        cache->dungeon=runtime->dungeon_handle;
        cache->width=width; cache->height=height;
        cache->snapshot=workspace->snapshot;
        cache->cells=workspace->cells;
        cache->beyond=workspace->beyond;
        memcpy(cache->door_vertical,vertical,sizeof(vertical));
        memcpy(cache->door_set,sets,sizeof(sets));
        memcpy(cache->door_place,places,sizeof(places));
        memcpy(cache->rects,rects,sizeof(cache->rects));
        cache->has_doors=!!doors;
        if (doors) {
            cache->door_pose[0]=doors->level; cache->door_pose[1]=doors->x;
            cache->door_pose[2]=doors->y; cache->door_pose[3]=doors->direction;
            memcpy(cache->door_flip,doors->flip,sizeof(cache->door_flip));
            memcpy(cache->door_state,doors->state,sizeof(cache->door_state));
        }
        cache->reused=reused;
        cache->valid=1;
        workspace->cache_owner=cache;
    }
    return 1;
}

int csb_v22_wide_scene_prepare(
    const CSB_V1_RuntimeProfile *runtime, int width, int height,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    CSB_V22_WideScene *workspace)
{
    return prepare(runtime, width, height, rects, workspace, 0, NULL, NULL);
}

int csb_v22_wide_scene_prepare_full(
    const CSB_V1_RuntimeProfile *runtime, int width, int height,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    CSB_V22_WideScene *workspace)
{
    return prepare(runtime, width, height, rects, workspace, 1, NULL, NULL);
}

int csb_v22_wide_scene_prepare_frame(
    const CSB_V1_RuntimeProfile *runtime, int width, int height,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    CSB_V22_WideScene *workspace, const CSB_V1_F31DoorFrame *doors)
{
    return prepare(runtime, width, height, rects, workspace, 1, doors, NULL);
}

int csb_v22_wide_scene_prepare_frame_cached(
    const CSB_V1_RuntimeProfile *runtime, int width, int height,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    CSB_V22_WideScene *workspace, const CSB_V1_F31DoorFrame *doors,
    CSB_V22_WideGeometryCache *cache)
{
    if (!cache) return 0;
    return prepare(runtime,width,height,rects,workspace,1,doors,cache);
}
