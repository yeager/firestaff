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
