#include "dm2_v2_live_door_leaf_material.h"

/* DRAW_DOOR only owns the center square for each depth. The side squares
 * have separate frame routing and must not be used as panel identities. */
static int door_view_square(const DM2_V2_SceneDoor *door)
{
    static const int squares[] = {
        DM2_SQ_D0C, DM2_SQ_D1C, DM2_SQ_D2C, DM2_SQ_D3C
    };
    if (!door || door->right != 0 || door->forward < 0 || door->forward > 3)
        return -1;
    return squares[door->forward];
}

DM2_V2_DoorMaterialSnapshot *dm2_v2_door_leaf_material_from_command(
    const DM2_V2_SceneDoor *door,
    const DM2_V1_GdatDoorOverlayM11Command *command,
    const uint8_t rgb8[256][3])
{
    DM2_V2_DoorMaterialSnapshot *snapshot;
    int square = door_view_square(door);
    if (square < 0 || !command || !rgb8 ||
        !door->record_source_bound || !door->gfx_source_bound ||
        !door->panel_image_source_bound || !door->panel_image_receipt_hash ||
        door->state < 1u || door->state > 4u || door->opening_dir > 1u ||
        command->kind != DM2_V1_GDAT_DOOR_PANEL ||
        command->category != DM2_GDAT_CATEGORY_DOORS ||
        command->view_square != square ||
        command->entry_index != door->door_gfx_index ||
        command->field != door->panel_image_field ||
        command->door_state != door->state ||
        command->door_open_pct != door->open_pct ||
        command->door_opening_dir != door->opening_dir ||
        command->mirror_flip != 0u ||
        !command->material_receipt_hash || !command->selection_hash ||
        !command->geometry_hash) return NULL;
    if (door->opening_dir == 0u && door->state < 4u) {
        if ((command->width & 1u) || command->width < 2u ||
            command->source_width != command->width / 2u ||
            (command->source_x != 0u &&
             command->source_x != command->width / 2u)) return NULL;
    } else if (command->source_x != 0u ||
               command->source_width != command->width) return NULL;
    if (command->source_y != 0u ||
        command->source_height != command->height) return NULL;
    snapshot = dm2_v2_door_material_snapshot_create(command, rgb8);
    if (!snapshot) return NULL;
    /* A split command samples only half of this decoded image. The world
     * leaf adapter supplies UVs into the entire closed panel instead. */
    snapshot->source_x = 0u;
    snapshot->source_y = 0u;
    snapshot->source_width = snapshot->width;
    snapshot->source_height = snapshot->height;
    return snapshot;
}

DM2_V2_DoorMaterialSnapshot *dm2_v2_live_door_leaf_material_capture(
    const DM2_V1_AssetLoader *loader, const DM2_V2_SceneDoor *door,
    const DM2_V1_ViewportM11FrameReceipt *frame,
    const uint8_t rgb8[256][3])
{
    DM2_V1_GdatEntryQueryReceipt image;
    DM2_V2_DoorMaterialSnapshot *snapshot = NULL;
    unsigned matched = 0u;
    unsigned halves = 0u;
    int square = door_view_square(door);
    if (!loader || !door || !frame || !rgb8 || square < 0 ||
        !frame->valid || !frame->frame_generation ||
        !frame->door_material_plan_consumed ||
        frame->door_material_plan_command_count <= 0 ||
        frame->door_material_plan_command_count >
            DM2_V1_GDAT_DOOR_OVERLAY_M11_COMMAND_MAX ||
        !door->panel_image_source_bound || !door->panel_image_receipt_hash ||
        !dm2_v1_query_gdat_entry_if_loadable(loader, DM2_GDAT_CATEGORY_DOORS,
            door->door_gfx_index, DM2_GDAT_ENTRY_TYPE_IMAGE,
            door->panel_image_field, &image) ||
        image.receipt_hash != door->panel_image_receipt_hash) return NULL;
    for (int i = 0; i < frame->door_material_plan_command_count; ++i) {
        DM2_V1_RuntimeDoorPanelCopy *copy =
            dm2_v1_runtime_copy_last_door_overlay_command(frame, (unsigned)i);
        const DM2_V1_GdatDoorOverlayM11Command *command;
        if (!copy) goto fail;
        command = &copy->command;
        if (command->kind == DM2_V1_GDAT_DOOR_PANEL &&
            command->view_square == square) {
            if (door->opening_dir == 0u && door->state < 4u) {
                unsigned half = command->source_x == 0u ? 1u : 2u;
                if (halves & half) {
                    dm2_v1_runtime_free_door_panel_copy(copy);
                    goto fail;
                }
                halves |= half;
            }
            if (!snapshot) {
                snapshot = dm2_v2_door_leaf_material_from_command(
                    door, command, rgb8);
                if (!snapshot) {
                    dm2_v1_runtime_free_door_panel_copy(copy);
                    goto fail;
                }
            } else if (command->decoded_hash != snapshot->decoded_hash ||
                       command->palette_hash != snapshot->palette_hash ||
                       command->material_receipt_hash != snapshot->material_receipt_hash) {
                dm2_v1_runtime_free_door_panel_copy(copy);
                goto fail;
            } else {
                DM2_V2_DoorMaterialSnapshot *check =
                    dm2_v2_door_leaf_material_from_command(door, command, rgb8);
                if (!check) {
                    dm2_v1_runtime_free_door_panel_copy(copy);
                    goto fail;
                }
                dm2_v2_door_material_snapshot_free(check);
            }
            ++matched;
        }
        dm2_v1_runtime_free_door_panel_copy(copy);
    }
    if (matched != ((door->opening_dir == 0u && door->state < 4u) ? 2u : 1u) ||
        (door->opening_dir == 0u && door->state < 4u && halves != 3u))
        goto fail;
    return snapshot;
fail:
    dm2_v2_door_material_snapshot_free(snapshot);
    return NULL;
}
