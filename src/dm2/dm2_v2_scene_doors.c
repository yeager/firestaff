#include "dm2_v2_scene_doors.h"
#include "dm2_v1_creature.h"
#include <string.h>

int dm2_v2_scene_capture_doors(const DM2_V2_SceneCells *cells,
    DM2_V2_DoorStateQuery query, void *context, DM2_V2_SceneDoors *out)
{
    int i;
    if (out) memset(out, 0, sizeof(*out));
    if (!cells || !out || !cells->source_hash ||
        cells->valid_count > DM2_V2_SCENE_CELL_COUNT)
        return 0;
    out->source_hash = cells->source_hash;
    for (i = 0; i < DM2_V2_SCENE_CELL_COUNT; ++i) {
        const DM2_V2_SceneCell *cell = &cells->cells[i];
        DM2_V2_SceneDoor *door;
        int state;
        if (!cell->valid || cell->square_type != 4) continue;
        state = query ? query(context, cells->map, cell->map_x, cell->map_y) : -1;
        if (state < 0 || state > 5) {
            out->unresolved_mask |= (uint16_t)(1u << i);
            continue;
        }
        door = &out->doors[out->count++];
        door->source_x = cell->map_x;
        door->source_y = cell->map_y;
        door->right = cell->right;
        door->forward = cell->forward;
        door->source_tile = cell->raw_tile;
        door->state = (uint8_t)state;
        /* Source openness: dm2_v1_creature.c:530-535; runtime state comes
         * from dm2_v1_runtime_get_door_state, not raw tile bits. */
        door->open_pct = (uint8_t)dm2_v1_creature_door_open_pct_from_state(state);
        door->cell_index = (uint8_t)i;
    }
    return 1;
}

int dm2_v2_scene_door_panel_pose(const DM2_V2_SceneDoor *door,
    DM2_V2_SceneDoorPanelPose *out)
{
    if (out) memset(out, 0, sizeof(*out));
    if (!door || !out || door->state != 4u || door->open_pct != 0u ||
        !door->record_source_bound || !door->gfx_source_bound ||
        !door->panel_image_source_bound || door->right < -1 ||
        door->right > 1 || door->forward < 0 || door->forward > 3)
        return 0;
    /* scene_cells.c captures right/forward from the committed party pose;
     * scene_mesh.c projects those values to X/Z unit-cell centers. */
    out->center[0] = (float)door->right;
    out->center[2] = (float)door->forward;
    out->width = 1.0f;
    out->height = 1.0f;
    return 1;
}

int dm2_v2_scene_door_leaf_poses(const DM2_V2_SceneDoor *door,
    DM2_V2_SceneDoorLeaves *out)
{
    float open, visible;
    if (out) memset(out, 0, sizeof(*out));
    if (!door || !out || !door->record_source_bound ||
        !door->gfx_source_bound || door->right < -1 || door->right > 1 ||
        door->forward < 0 || door->forward > 3 || door->opening_dir > 1u ||
        door->state > 5u ||
        door->open_pct != dm2_v1_creature_door_open_pct_from_state(door->state))
        return 0;
    if (door->state == 0u || door->state == 5u) return 1;
    if (!door->panel_image_source_bound) return 0;

    /* DRAW_DOOR splits state 1..3 into right and left image halves when
     * DoorOpeningDir is zero. The other direction uses a vertical crop.
     * These unit-cell dimensions are a presentation convention. The source
     * RAW4 rectangles remain the authority for indexed display projection. */
    open = (float)door->open_pct / 100.0f;
    visible = 1.0f - open;
    if (door->opening_dir == 0u && door->state < 4u) {
        out->count = 2;
        for (unsigned i = 0; i < 2; ++i) {
            DM2_V2_SceneDoorLeaf *leaf = &out->leaves[i];
            leaf->center[0] = (float)door->right +
                (i ? 1.0f : -1.0f) * (1.0f + open) * 0.25f;
            leaf->center[2] = (float)door->forward;
            leaf->width = visible * 0.5f;
            leaf->height = 1.0f;
            leaf->uv[0] = i ? 0.5f : open * 0.5f;
            leaf->uv[1] = 0.0f;
            leaf->uv[2] = i ? 1.0f - open * 0.5f : 0.5f;
            leaf->uv[3] = 1.0f;
        }
    } else {
        DM2_V2_SceneDoorLeaf *leaf = &out->leaves[0];
        out->count = 1;
        leaf->center[0] = (float)door->right;
        leaf->center[1] = -open * 0.5f;
        leaf->center[2] = (float)door->forward;
        leaf->width = 1.0f;
        leaf->height = visible;
        leaf->uv[0] = 0.0f;
        leaf->uv[1] = open;
        leaf->uv[2] = leaf->uv[3] = 1.0f;
    }
    return 1;
}
