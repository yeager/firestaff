#include "dm2_v2_live_door_leaf_material.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static DM2_V1_GdatDoorOverlayM11Command commands[2];
static unsigned available;
static uint32_t image_hash;

/* The live boundary is mocked here. The DOS frame gate exercises the real
 * source owners separately. */
int dm2_v1_query_gdat_entry_if_loadable(const DM2_V1_AssetLoader *loader,
    int category, int index, int type, int field,
    DM2_V1_GdatEntryQueryReceipt *out)
{
    if (!loader || category != DM2_GDAT_CATEGORY_DOORS || index != 2 ||
        type != DM2_GDAT_ENTRY_TYPE_IMAGE || field != 0 || !out) return 0;
    memset(out, 0, sizeof(*out));
    out->receipt_hash = image_hash;
    return 1;
}

DM2_V1_RuntimeDoorPanelCopy *dm2_v1_runtime_copy_last_door_overlay_command(
    const DM2_V1_ViewportM11FrameReceipt *frame, unsigned index)
{
    DM2_V1_RuntimeDoorPanelCopy *copy;
    if (!frame || frame->frame_generation != 1u || index >= available) return NULL;
    copy = calloc(1u, sizeof(*copy));
    if (copy) copy->command = commands[index];
    return copy;
}

void dm2_v1_runtime_free_door_panel_copy(DM2_V1_RuntimeDoorPanelCopy *copy)
{
    free(copy);
}

static uint32_t hash_bytes(const uint8_t *bytes, size_t count)
{
    uint32_t hash = 2166136261u;
    for (size_t i = 0u; i < count; ++i) {
        hash ^= bytes[i];
        hash *= 16777619u;
    }
    return hash;
}

int main(void)
{
    uint8_t pixels[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    uint8_t rgb[256][3] = {{0}};
    DM2_V1_AssetLoader loader = {0};
    DM2_V1_ViewportM11FrameReceipt frame = {0};
    DM2_V2_SceneDoor door = {0};
    DM2_V2_DoorMaterialSnapshot *snapshot;
    for (unsigned i = 0; i < 256; ++i) rgb[i][0] = (uint8_t)i;
    door.record_source_bound = door.gfx_source_bound =
        door.panel_image_source_bound = 1u;
    door.panel_image_receipt_hash = image_hash = 42u;
    door.door_gfx_index = 2u;
    door.state = 2u;
    door.open_pct = 50u;
    door.forward = 1;
    for (unsigned i = 0; i < 2; ++i) {
        DM2_V1_GdatDoorOverlayM11Command *c = &commands[i];
        c->kind = DM2_V1_GDAT_DOOR_PANEL;
        c->category = DM2_GDAT_CATEGORY_DOORS;
        c->entry_index = 2u;
        c->view_square = DM2_SQ_D1C;
        c->door_state = 2u;
        c->door_open_pct = 50u;
        c->pixels = pixels;
        c->width = 4u;
        c->height = 2u;
        c->source_x = i ? 0u : 2u;
        c->source_width = 2u;
        c->source_height = 2u;
        c->color_key = 2u;
        for (unsigned p = 0; p < 16; ++p) c->palette16[p] = (uint8_t)p;
        c->decoded_hash = hash_bytes(pixels, sizeof(pixels));
        c->palette_hash = hash_bytes(c->palette16, 16u);
        c->material_receipt_hash = c->selection_hash = c->geometry_hash = 1u;
    }
    frame.valid = frame.door_material_plan_consumed = 1;
    frame.frame_generation = 1u;
    frame.door_material_plan_command_count = 2;
    available = 2u;
    snapshot = dm2_v2_live_door_leaf_material_capture(&loader, &door, &frame, rgb);
    if (!snapshot) return 1;
    if (snapshot->source_x || snapshot->source_y ||
        snapshot->source_width != 4u || snapshot->source_height != 2u ||
        snapshot->rgba[0] != 1u || snapshot->rgba[7] != 0u ||
        snapshot->rgba[12] != 4u) {
        dm2_v2_door_material_snapshot_free(snapshot);
        return 1;
    }
    dm2_v2_door_material_snapshot_free(snapshot);
    image_hash = 43u;
    if (dm2_v2_live_door_leaf_material_capture(&loader, &door, &frame, rgb)) return 1;
    image_hash = 42u;
    frame.frame_generation = 2u;
    if (dm2_v2_live_door_leaf_material_capture(&loader, &door, &frame, rgb)) return 1;
    frame.frame_generation = 1u;
    commands[1].entry_index = 3u;
    if (dm2_v2_live_door_leaf_material_capture(&loader, &door, &frame, rgb)) return 1;
    commands[1].entry_index = 2u;
    commands[1].decoded_hash ^= 1u;
    if (dm2_v2_live_door_leaf_material_capture(&loader, &door, &frame, rgb)) return 1;
    commands[1].decoded_hash ^= 1u;
    commands[1].source_x = commands[0].source_x;
    if (dm2_v2_live_door_leaf_material_capture(&loader, &door, &frame, rgb)) return 1;
    commands[1].source_x = 0u;
    commands[1].source_width = 1u;
    if (dm2_v2_live_door_leaf_material_capture(&loader, &door, &frame, rgb)) return 1;
    commands[1].source_width = 2u;
    frame.door_material_plan_command_count = 1;
    if (dm2_v2_live_door_leaf_material_capture(&loader, &door, &frame, rgb)) return 1;
    door.opening_dir = commands[0].door_opening_dir = 1u;
    commands[0].source_x = 0u;
    commands[0].source_width = commands[0].width;
    snapshot = dm2_v2_live_door_leaf_material_capture(&loader, &door, &frame, rgb);
    if (!snapshot) return 1;
    dm2_v2_door_material_snapshot_free(snapshot);
    puts("PASS: live door leaf source binding");
    return 0;
}
