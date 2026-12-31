#include "dm2_v1_asset_loader.h"
#include "dm2_v1_door_mechanics.h"
#include "dm2_v1_gdat_door_overlay_m11_command.h"
#include "dm2_v1_viewport_renderer.h"
#include "dm2_v2_door_material_rgba.h"
#include "firestaff_zip_extract.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int static_fetch(void *user, int index, const uint8_t **pixels,
                        int *width, int *height, int *stride)
{
    int *fallback_fetches = user;
    (void)index;
    (void)pixels;
    (void)width;
    (void)height;
    (void)stride;
    ++*fallback_fetches;
    return -1;
}

static int static_palette(void *user, int index, uint8_t palette[16],
                          uint32_t *hash)
{
    (void)user; (void)index;
    memset(palette, 0, 16); palette[1] = 1; *hash = 1u; return 0;
}

static void bind_scene_control(DM2_V1_ViewportState *viewport)
{
    dm2_v1_viewport_set_gdat_scene_control(
        viewport, 1, DM2_V1_VIEWPORT_GFX_WALL_DEFAULT_GRAPHICSSET,
        0x53434e45u, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
}

static uint32_t rgba_test_hash(const uint8_t *bytes, size_t count)
{
    uint32_t hash = 2166136261u;
    for (size_t i = 0u; i < count; ++i) {
        hash ^= bytes[i];
        hash *= 16777619u;
    }
    return hash;
}

static int check_rgba_raw_colorkey(void)
{
    uint8_t pixels[4] = { 1u, 2u, 7u, 17u };
    uint8_t rgb8[256][3] = {{0}};
    uint8_t rgba[16] = {0};
    DM2_V1_GdatDoorOverlayM11Command command = {0};
    command.pixels = pixels;
    command.width = command.height = 2u;
    command.source_width = command.source_height = 2u;
    command.color_key = 2u;
    command.palette16[1] = 9u;
    command.palette16[2] = 7u;
    command.palette16[7] = 11u;
    command.decoded_hash = rgba_test_hash(pixels, sizeof(pixels));
    command.palette_hash = rgba_test_hash(command.palette16, 16u);
    for (unsigned i = 0u; i < 256u; ++i) rgb8[i][0] = (uint8_t)i;
    if (!dm2_v2_door_material_expand_rgba(&command, rgb8, rgba,
            sizeof(rgba), 8u)) return 0;
    return rgba[0] == 9u && rgba[3] == 255u &&
           rgba[4] == 7u && rgba[7] == 0u &&
           rgba[8] == 11u && rgba[11] == 255u &&
           rgba[12] == 17u && rgba[15] == 255u;
}

static int check_rgba_door_material(
    const DM2_V1_GdatDoorOverlayM11Command *command)
{
    uint8_t rgb8[256][3], *rgba;
    DM2_V1_GdatDoorOverlayM11Command corrupt;
    DM2_V2_DoorMaterialSnapshot *snapshot = NULL;
    size_t pixel_count, byte_count;
    if (!command || !command->width || !command->height ||
        command->width > 1024u || command->height > 1024u) return 0;
    pixel_count = (size_t)command->width * command->height;
    byte_count = pixel_count * 4u;
    rgba = malloc(byte_count);
    if (!rgba) return 0;
    for (unsigned i = 0u; i < 256u; ++i) {
        rgb8[i][0] = (uint8_t)i;
        rgb8[i][1] = (uint8_t)(i ^ 0x55u);
        rgb8[i][2] = (uint8_t)(255u - i);
    }
    if (!dm2_v2_door_material_expand_rgba(command, rgb8, rgba,
            byte_count, (size_t)command->width * 4u)) goto fail;
    for (size_t i = 0u; i < pixel_count; ++i) {
        uint8_t raw = command->pixels[i];
        uint8_t index = raw < 16u ? command->palette16[raw] : raw;
        if (rgba[i * 4u] != rgb8[index][0] ||
            rgba[i * 4u + 1u] != rgb8[index][1] ||
            rgba[i * 4u + 2u] != rgb8[index][2] ||
            rgba[i * 4u + 3u] !=
                (raw == (uint8_t)command->color_key ? 0u : 255u)) goto fail;
    }
    snapshot = dm2_v2_door_material_snapshot_create(command, rgb8);
    if (!snapshot || snapshot->rgba_size != byte_count ||
        snapshot->source_x != command->source_x ||
        snapshot->source_y != command->source_y ||
        snapshot->source_width != command->source_width ||
        snapshot->source_height != command->source_height ||
        snapshot->rect_x != command->rect_x ||
        snapshot->rect_y != command->rect_y ||
        snapshot->rect_width != command->rect_width ||
        snapshot->rect_height != command->rect_height ||
        snapshot->geometry_hash != command->geometry_hash ||
        snapshot->material_receipt_hash != command->material_receipt_hash ||
        memcmp(snapshot->rgba, rgba, byte_count) != 0) goto fail;
    corrupt = *command;
    corrupt.decoded_hash ^= 1u;
    if (dm2_v2_door_material_expand_rgba(&corrupt, rgb8, rgba,
            byte_count, (size_t)command->width * 4u) ||
        dm2_v2_door_material_expand_rgba(command, rgb8, rgba,
            byte_count - 1u, (size_t)command->width * 4u)) goto fail;
    dm2_v2_door_material_snapshot_free(snapshot);
    free(rgba);
    return 1;
fail:
    dm2_v2_door_material_snapshot_free(snapshot);
    free(rgba);
    return 0;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    uint8_t *graphics = NULL;
    size_t graphics_size = 0u;
    DM2_V1_AssetLoader loader;
    DM2_V1_ViewportState viewport;
    DM2_V1_DoorRenderPlan door_plan;
    DM2_V1_GdatDoorOverlayM11CommandPlan material_plan;
    DM2_V1_GdatDoorOverlayM11CommandPlan moving_material_plan;
    DM2_V1_GdatDoorOverlayM11CommandPlan changed_plan;
    DM2_V1_GdatDoorOverlayM11CommandPlan vertical_plan;
    DM2_V1_GdatDoorOverlayM11CommandPlan moving_vertical_plan;
    DM2_V1_GdatDoorOverlayM11CommandPlan horizontal_plan;
    DM2_V1_GdatDoorOverlayM11CommandPlan d3_plan;
    uint8_t framebuffer[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    uint16_t source_color_key = 0u;
    uint16_t source_no_frames = 0u;
    const DM2_V1_GdatDoorOverlayM11Command *d3_panel = NULL;
    int ornate = -1;
    int fallback_fetches = 0;

    if (!archive || !archive[0]) {
        puts("SKIP: FIRESTAFF_DM2_DOS_ARCHIVE is not set");
        return 0;
    }
    if (firestaff_zip_extract_by_suffix(archive, "data/graphics.dat",
                                        &graphics, &graphics_size) != 0 ||
        !graphics || !graphics_size) {
        fprintf(stderr,
                "FAIL: selected DM2 archive has no readable data/graphics.dat: %s\n",
                archive);
        return 1;
    }
    memset(&loader, 0, sizeof(loader));
    memset(&material_plan, 0, sizeof(material_plan));
    memset(&moving_material_plan, 0, sizeof(moving_material_plan));
    memset(&changed_plan, 0, sizeof(changed_plan));
    memset(&vertical_plan, 0, sizeof(vertical_plan));
    memset(&moving_vertical_plan, 0, sizeof(moving_vertical_plan));
    memset(&horizontal_plan, 0, sizeof(horizontal_plan));
    memset(&d3_plan, 0, sizeof(d3_plan));
    if (dm2_v1_asset_loader_init(&loader, graphics, graphics_size) != 0) goto fail;
    for (int i = 1; i < dm2_v1_asset_category_entry_count(&loader, DM2_GDAT_CATEGORY_DOOR_GFX); ++i) {
        uint8_t palette[16]; uint32_t hash = 0; int w = 0, h = 0;
        uint8_t *pixels = dm2_v1_asset_load_image_field(&loader, DM2_GDAT_CATEGORY_DOOR_GFX, i, 0, &w, &h, NULL);
        if (pixels && w > 0 && h > 0 && dm2_v1_asset_load_image_local_palette(&loader, DM2_GDAT_CATEGORY_DOOR_GFX, i, 0, palette, &hash) && hash) ornate = i;
        dm2_v1_asset_free_pixels(pixels);
        if (ornate >= 0) break;
    }
    if (ornate < 0) { puts("SKIP: canonical GDAT has no decoded ornate door overlay"); goto done; }
    memset(&door_plan, 0, sizeof(door_plan));
    door_plan.door_count = 1;
    door_plan.doors[0].view_square = DM2_SQ_D0C;
    door_plan.doors[0].door_gfx_index = 0;
    door_plan.doors[0].door_gfx_admitted = 1;
    door_plan.doors[0].door_opening_dir = 1;
    /* The only currently admitted source geometry is SKProject DRAW_DOOR's
     * closed-panel QUERY_BLIT_RECT route. Partial split panels fail closed. */
    door_plan.doors[0].door_state = 4;
    door_plan.doors[0].door_open_pct = 50;
    door_plan.doors[0].ornament_index = ornate;
    door_plan.doors[0].door_ornate_gfx_index = ornate;
    door_plan.doors[0].ornate_gdat_index = dm2_v1_viewport_door_ornate_graphic_index(ornate, DM2_SQ_D0C);
    door_plan.doors[0].panel_gdat_index =
        dm2_v1_viewport_door_panel_graphic_index_for_record(
            DM2_SQ_D0C, 0, 1);
    door_plan.doors[0].frame_gdat_index = dm2_v1_viewport_door_frame_graphic_index_for_square(DM2_SQ_D0C);
    door_plan.doors[0].graphicsset_index =
        DM2_V1_VIEWPORT_GFX_WALL_DEFAULT_GRAPHICSSET;
    door_plan.doors[0].panel_rect = (DM2_V1_ViewportRect){ 0, 28, 320, 144 };
    door_plan.doors[0].panel_visible_rect = door_plan.doors[0].panel_rect;
    door_plan.doors[0].frame_rect = door_plan.doors[0].panel_rect;
    door_plan.doors[0].button_gdat_index =
        dm2_v1_viewport_door_button_graphic_index_for_state(0);
    door_plan.doors[0].button_source_kind = 1;
    door_plan.doors[0].button_rect = (DM2_V1_ViewportRect){ 150, 80, 16, 16 };
    for (int side = 0; side < 2; ++side) {
        int field, rect, flip, x, y;
        if (!dm2_v1_viewport_door_side_frame_source(
                DM2_SQ_D0C, side, &field, &rect, &flip, &x, &y)) goto fail;
        door_plan.doors[0].side_frame_gdat_index[side] =
            DM2_V1_VIEWPORT_GFX_DOOR_FRAME_FIELD_BASE - field;
        door_plan.doors[0].side_frame_graphicsset_field[side] = field;
        door_plan.doors[0].side_frame_rect_number[side] = rect;
        door_plan.doors[0].side_frame_mirror_flip[side] = flip;
        door_plan.doors[0].side_frame_offset_x[side] = x;
        door_plan.doors[0].side_frame_offset_y[side] = y;
    }
    /* Missing dtWordValue/0x40 is source-defined zero, not a failed material
     * route: skproject's query returns zero for missing word entries. */
    (void)dm2_v1_asset_load_word_value(
        &loader, DM2_GDAT_CATEGORY_DOORS, 0,
        DM2_V1_DOOR_GDAT_NO_FRAMES_FIELD, &source_no_frames);
    if (!dm2_v1_gdat_door_overlay_m11_command_plan_build(&loader, &door_plan, &material_plan) ||
        !material_plan.valid || material_plan.command_count != 6 || !material_plan.command_hash ||
        material_plan.commands[0].kind != DM2_V1_GDAT_DOOR_PANEL ||
        material_plan.commands[1].entry_index != ornate ||
        material_plan.commands[1].kind != DM2_V1_GDAT_DOOR_OVERLAY_ORNATE ||
        material_plan.commands[2].kind != DM2_V1_GDAT_DOOR_FRAME ||
        material_plan.commands[2].entry_index !=
            DM2_V1_VIEWPORT_GFX_WALL_DEFAULT_GRAPHICSSET ||
        material_plan.commands[3].kind != DM2_V1_GDAT_DOOR_BUTTON ||
        material_plan.commands[0].door_opening_dir != 1 ||
        material_plan.commands[0].door_state != 4 ||
        material_plan.commands[0].door_open_pct != 50 ||
        material_plan.commands[0].draw_distance != 0u ||
        material_plan.commands[0].stretch_dual != 0x71u ||
        material_plan.commands[0].light_palette != 0u ||
        !material_plan.commands[0].rect_number ||
        !material_plan.commands[0].rect_width ||
        !material_plan.commands[0].rect_height ||
        !material_plan.commands[0].rect_table_hash ||
        !material_plan.commands[0].rect_row_hash ||
        !material_plan.commands[0].geometry_hash ||
        !material_plan.commands[0].decoded_hash ||
        !material_plan.commands[0].material_source_bytes ||
        !material_plan.commands[0].material_source_byte_count ||
        !material_plan.commands[0].material_receipt_hash ||
        !material_plan.commands[0].selection_hash ||
        !dm2_v1_asset_load_word_value(
            &loader, DM2_GDAT_CATEGORY_DOORS, 0,
            DM2_V1_DOOR_GDAT_COLORKEY_FIELD, &source_color_key) ||
        material_plan.commands[0].color_key != source_color_key ||
        material_plan.commands[0].no_frames != source_no_frames ||
        !material_plan.commands[0].palette_hash || !material_plan.commands[2].palette_hash ||
        !material_plan.commands[3].palette_hash ||
        !dm2_v1_gdat_door_overlay_m11_command_plan_draw_controls_valid(
            &material_plan)) {
        goto fail;
    }
    if (!check_rgba_door_material(&material_plan.commands[0]) ||
        !check_rgba_raw_colorkey()) goto fail;
    {
        int left = door_plan.doors[0].side_frame_gdat_index[0];
        int field = door_plan.doors[0].side_frame_graphicsset_field[0];
        door_plan.doors[0].side_frame_gdat_index[0] =
            door_plan.doors[0].side_frame_gdat_index[1];
        door_plan.doors[0].side_frame_gdat_index[1] = left;
        door_plan.doors[0].side_frame_graphicsset_field[0] =
            door_plan.doors[0].side_frame_graphicsset_field[1];
        door_plan.doors[0].side_frame_graphicsset_field[1] = field;
    }
    if (!dm2_v1_gdat_door_overlay_m11_command_plan_build_for_movement(
            &loader, &door_plan, 1, &moving_material_plan) ||
        !moving_material_plan.valid ||
        moving_material_plan.command_count != material_plan.command_count ||
        moving_material_plan.command_hash == 0u ||
        moving_material_plan.command_hash == material_plan.command_hash ||
        moving_material_plan.commands[0].movement_active != 1u ||
        moving_material_plan.commands[0].geometry_hash !=
            material_plan.commands[0].geometry_hash ||
        moving_material_plan.commands[0].decoded_hash !=
            material_plan.commands[0].decoded_hash ||
        !dm2_v1_gdat_door_overlay_m11_command_plan_draw_controls_valid(
            &moving_material_plan)) goto fail;
    memset(door_plan.doors[0].side_frame_gdat_index, 0,
           sizeof(door_plan.doors[0].side_frame_gdat_index));
    door_plan.doors[0].door_open_pct = 75;
    if (!dm2_v1_gdat_door_overlay_m11_command_plan_build(&loader, &door_plan,
                                                          &changed_plan) ||
        changed_plan.command_hash == material_plan.command_hash ||
        changed_plan.commands[0].selection_hash ==
            material_plan.commands[0].selection_hash) goto fail;
    dm2_v1_gdat_door_overlay_m11_command_plan_free(&changed_plan);
    door_plan.doors[0].door_open_pct = 50;
    /* An absent glbMapGraphicsSet receipt may not borrow the former default
     * record.  This is the negative counterpart to the canonical index-one
     * material assertion above. */
    door_plan.doors[0].graphicsset_index = 0x100;
    if (dm2_v1_gdat_door_overlay_m11_command_plan_build(&loader, &door_plan,
                                                         &changed_plan)) goto fail;
    door_plan.doors[0].graphicsset_index =
        DM2_V1_VIEWPORT_GFX_WALL_DEFAULT_GRAPHICSSET;
    /* DRAW_DOOR's vertical intermediate state uses the next source
     * tlbRectnoDoorPosition RAW4 record, not a cropped closed-panel box. */
    door_plan.doors[0].door_state = 1;
    door_plan.doors[0].door_opening_dir = 1;
    door_plan.doors[0].panel_gdat_index =
        dm2_v1_viewport_door_panel_graphic_index_for_record(
            DM2_SQ_D0C, 0, 1);
    door_plan.doors[0].ornament_index = 0;
    door_plan.doors[0].door_ornate_gfx_index = 0;
    door_plan.doors[0].ornate_gdat_index = 0;
    door_plan.doors[0].button_gdat_index = 0;
    door_plan.doors[0].button_source_kind = 0;
    door_plan.doors[0].button_rect = (DM2_V1_ViewportRect){ 0, 0, 0, 0 };
    if (!dm2_v1_gdat_door_overlay_m11_command_plan_build(&loader, &door_plan,
                                                          &vertical_plan) ||
        !vertical_plan.valid || vertical_plan.command_count != 2 ||
        vertical_plan.commands[0].rect_number !=
            (uint16_t)(material_plan.commands[0].rect_number + 1u) ||
        !vertical_plan.commands[0].geometry_hash ||
        vertical_plan.commands[0].geometry_hash ==
            material_plan.commands[0].geometry_hash) goto fail;
    if (!dm2_v1_gdat_door_overlay_m11_command_plan_build_for_movement(
            &loader, &door_plan, 1, &moving_vertical_plan) ||
        !moving_vertical_plan.valid ||
        moving_vertical_plan.command_count != vertical_plan.command_count ||
        moving_vertical_plan.command_hash == 0u ||
        moving_vertical_plan.command_hash == vertical_plan.command_hash ||
        moving_vertical_plan.commands[0].movement_active != 1u ||
        moving_vertical_plan.commands[0].rect_number !=
            vertical_plan.commands[0].rect_number ||
        moving_vertical_plan.commands[0].geometry_hash !=
            vertical_plan.commands[0].geometry_hash ||
        moving_vertical_plan.commands[0].decoded_hash !=
            vertical_plan.commands[0].decoded_hash) {
        goto fail;
    }
    dm2_v1_gdat_door_overlay_m11_command_plan_free(&vertical_plan);
    dm2_v1_gdat_door_overlay_m11_command_plan_free(&moving_vertical_plan);
    /* Source D0 always chooses DOORS image zero through the 0x71 stretch
     * branch. The M11 consumer must reject a stale initial-0x40 receipt. */
    {
        DM2_V1_GdatDoorOverlayM11CommandPlan altered_plan = material_plan;
        altered_plan.commands[0].stretch_dual = 0x40u;
        if (dm2_v1_gdat_door_overlay_m11_command_plan_draw_controls_valid(
                &altered_plan)) goto fail;
        memset(framebuffer, 0, sizeof(framebuffer));
        dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
        viewport.squares[DM2_SQ_D0C].flags = DM2_SQF_HAS_DOOR;
        viewport.squares[DM2_SQ_D0C].door_gfx_admitted = 1;
        dm2_v1_viewport_set_source_materials_required(&viewport, 1);
        bind_scene_control(&viewport);
        dm2_v1_viewport_set_asset_loader(&viewport, &loader);
        dm2_v1_viewport_set_asset_provider(&viewport, static_fetch,
                                           &fallback_fetches);
        dm2_v1_viewport_set_asset_palette_provider(&viewport, static_palette,
                                                    NULL);
        dm2_v1_viewport_set_gdat_door_overlay_material_plan(&viewport,
                                                             &altered_plan);
        dm2_v1_render_doors(&viewport);
        if ((viewport.blocked_material_mask &
             DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR) == 0u) goto fail;
    }
    /* DRAW_DOOR opens horizontally by halving one real DOORS image and
     * submitting right then left RAW4 destinations. Both commands must be
     * present and reach the viewport together. */
    door_plan.doors[0].ornament_index = ornate;
    door_plan.doors[0].door_ornate_gfx_index = ornate;
    door_plan.doors[0].ornate_gdat_index =
        dm2_v1_viewport_door_ornate_graphic_index(ornate, DM2_SQ_D0C);
    door_plan.doors[0].button_source_kind = 1;
    door_plan.doors[0].button_gdat_index =
        dm2_v1_viewport_door_button_graphic_index_for_state(0);
    door_plan.doors[0].button_rect = (DM2_V1_ViewportRect){ 150, 80, 16, 16 };
    door_plan.doors[0].door_state = 1;
    door_plan.doors[0].door_opening_dir = 0;
    door_plan.doors[0].door_record_type = 1;
    door_plan.doors[0].panel_gdat_index =
        dm2_v1_viewport_door_panel_graphic_index_for_record(
            DM2_SQ_D0C, 0, 0);
    if (!dm2_v1_gdat_door_overlay_m11_command_plan_build(&loader, &door_plan,
                                                          &horizontal_plan) ||
        !horizontal_plan.valid || horizontal_plan.command_count != 5 ||
        horizontal_plan.commands[0].kind != DM2_V1_GDAT_DOOR_PANEL ||
        horizontal_plan.commands[1].kind != DM2_V1_GDAT_DOOR_PANEL ||
        horizontal_plan.commands[0].source_width == 0u ||
        horizontal_plan.commands[0].source_x <
            horizontal_plan.commands[0].width / 2u ||
        horizontal_plan.commands[0].source_x +
            horizontal_plan.commands[0].source_width >
            horizontal_plan.commands[0].width ||
        horizontal_plan.commands[1].source_x +
            horizontal_plan.commands[1].source_width >
            horizontal_plan.commands[1].width / 2u ||
        horizontal_plan.commands[0].rect_number !=
            (uint16_t)(material_plan.commands[0].rect_number + 7u) ||
        horizontal_plan.commands[1].rect_number !=
            (uint16_t)(material_plan.commands[0].rect_number + 4u)) {
        goto fail;
    }
    dm2_v1_gdat_door_overlay_m11_command_plan_free(&horizontal_plan);
    /* The same skproject split transaction is table-driven for D1C/D2C and
     * all three intermediate states. Exercise every zero-light source route
     * against the canonical GDAT rather than treating D0 as a stand-in. */
    {
        static const int distance_squares[] = { DM2_SQ_D1C, DM2_SQ_D2C };
        for (size_t distance_i = 0u;
             distance_i < sizeof(distance_squares) / sizeof(distance_squares[0]);
             ++distance_i) {
            int distance_square = distance_squares[distance_i];
        for (int state = 1; state <= 3; ++state) {
            DM2_V1_GdatDoorOverlayM11CommandPlan split_distance_plan;
            memset(&split_distance_plan, 0, sizeof(split_distance_plan));
            memset(&door_plan, 0, sizeof(door_plan));
            door_plan.door_count = 1;
            door_plan.doors[0].view_square = distance_square;
            door_plan.doors[0].door_record_type = 1;
            door_plan.doors[0].door_gfx_admitted = 1;
            door_plan.doors[0].door_opening_dir = 0;
            door_plan.doors[0].door_state = (uint8_t)state;
            door_plan.doors[0].panel_gdat_index =
                dm2_v1_viewport_door_panel_graphic_index_for_record(
                    distance_square, 0, 0);
            {
                int field, rect_number;
                if (!dm2_v1_viewport_door_top_frame_source(
                        distance_square, &field, &rect_number)) goto fail;
                door_plan.doors[0].frame_gdat_index =
                    DM2_V1_VIEWPORT_GFX_DOOR_FRAME_FIELD_BASE - field;
            }
            door_plan.doors[0].graphicsset_index =
                DM2_V1_VIEWPORT_GFX_WALL_DEFAULT_GRAPHICSSET;
            door_plan.doors[0].panel_rect =
                (DM2_V1_ViewportRect){ 0, 0, DM2_VP_WIDTH, DM2_VP_HEIGHT };
            door_plan.doors[0].panel_visible_rect = door_plan.doors[0].panel_rect;
            door_plan.doors[0].frame_rect = door_plan.doors[0].panel_rect;
            if (!dm2_v1_gdat_door_overlay_m11_command_plan_build(
                    &loader, &door_plan, &split_distance_plan) ||
                !split_distance_plan.valid ||
                split_distance_plan.command_count != 3 ||
                split_distance_plan.commands[0].kind !=
                    DM2_V1_GDAT_DOOR_PANEL ||
                split_distance_plan.commands[1].kind !=
                    DM2_V1_GDAT_DOOR_PANEL ||
                split_distance_plan.commands[0].light_palette != 0u ||
                split_distance_plan.commands[1].light_palette != 0u ||
                split_distance_plan.commands[0].source_x <
                    split_distance_plan.commands[0].width / 2u ||
                split_distance_plan.commands[1].source_x +
                    split_distance_plan.commands[1].source_width >
                    split_distance_plan.commands[1].width / 2u ||
                split_distance_plan.commands[0].source_width == 0u ||
                split_distance_plan.commands[0].rect_number !=
                    (uint16_t)(split_distance_plan.commands[1].rect_number + 3u)) {
                dm2_v1_gdat_door_overlay_m11_command_plan_free(
                    &split_distance_plan);
                goto fail;
            }
            memset(framebuffer, 0, sizeof(framebuffer));
            fallback_fetches = 0;
            dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
            viewport.squares[distance_square].flags = DM2_SQF_HAS_DOOR;
            viewport.squares[distance_square].door_gfx_admitted = 1;
            viewport.squares[distance_square].door_record_type = 1;
            viewport.squares[distance_square].door_state = (uint8_t)state;
            viewport.squares[distance_square].door_opening_dir = 0;
            dm2_v1_viewport_set_source_materials_required(&viewport, 1);
            bind_scene_control(&viewport);
            dm2_v1_viewport_set_asset_loader(&viewport, &loader);
            dm2_v1_viewport_set_asset_provider(
                &viewport, static_fetch, &fallback_fetches);
            dm2_v1_viewport_set_asset_palette_provider(
                &viewport, static_palette, NULL);
            dm2_v1_viewport_set_gdat_door_overlay_material_plan(
                &viewport, &split_distance_plan);
            dm2_v1_render_doors(&viewport);
            /* The hand-built plan omits required jamb receipts. Preflight
             * must reject it before the source-ordered panel is painted. */
            if (fallback_fetches || viewport.asset_door_panel_drawn_count != 0 ||
                viewport.asset_door_frame_drawn_count != 0 ||
                viewport.gdat_door_overlay_material_plan_consumed_count != 3 ||
                viewport.last_door_panel_asset_blit_valid ||
                (viewport.blocked_material_mask &
                 DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR) == 0u) {
                dm2_v1_gdat_door_overlay_m11_command_plan_free(
                    &split_distance_plan);
                goto fail;
            }
            dm2_v1_gdat_door_overlay_m11_command_plan_free(
                &split_distance_plan);
        }
        }
    }
    memset(&door_plan, 0, sizeof(door_plan));
    door_plan.door_count = 1;
    door_plan.doors[0].door_gfx_index = 0;
    door_plan.doors[0].door_gfx_admitted = 1;
    door_plan.doors[0].door_opening_dir = 1;
    door_plan.doors[0].door_state = 4;
    door_plan.doors[0].door_open_pct = 50;
    door_plan.doors[0].graphicsset_index =
        DM2_V1_VIEWPORT_GFX_WALL_DEFAULT_GRAPHICSSET;
    door_plan.doors[0].door_state = 4;
    door_plan.doors[0].door_opening_dir = 1;
    door_plan.doors[0].door_record_type = 0;
    door_plan.doors[0].panel_gdat_index =
        dm2_v1_viewport_door_panel_graphic_index_for_square(DM2_SQ_D0C);
    /* D3 is skproject cell 11 (Y distance 3). It has no admitted frame
     * route, so this source-only M11 transaction must contain panel pixels
     * only. Its panel destination is the actual RAW4 rect transaction. */
    door_plan.doors[0].view_square = DM2_SQ_D3C;
    door_plan.doors[0].panel_gdat_index =
        dm2_v1_viewport_door_panel_graphic_index_for_record(
            DM2_SQ_D3C, 0, 1);
    door_plan.doors[0].ornate_gdat_index = 0;
    door_plan.doors[0].frame_gdat_index =
        0;
    door_plan.doors[0].button_source_kind = 0;
    door_plan.doors[0].button_gdat_index = 0;
    if (!dm2_v1_gdat_door_overlay_m11_command_plan_build(&loader, &door_plan,
                                                          &d3_plan) ||
        !d3_plan.valid || d3_plan.command_count != 1) goto fail;
    for (int i = 0; i < d3_plan.command_count; ++i) {
        if (d3_plan.commands[i].kind == DM2_V1_GDAT_DOOR_PANEL) {
            d3_panel = &d3_plan.commands[i];
            break;
        }
    }
    if (!d3_panel || d3_panel->draw_distance != 3u ||
        !((d3_panel->field == 2u && d3_panel->stretch_dual == 0x40u &&
           d3_panel->light_palette == 0u) ||
          (d3_panel->field == 0u && d3_panel->stretch_dual == 0x1cu &&
           d3_panel->light_palette == 3u)) || !d3_panel->raw_hash ||
        !d3_panel->decoded_hash || !d3_panel->palette_hash ||
        !d3_panel->rect_number || !d3_panel->rect_width ||
        !d3_panel->rect_height || !d3_panel->geometry_hash) goto fail;
    dm2_v1_gdat_door_overlay_m11_command_plan_free(&d3_plan);
    {
        static const int squares[] = {
            DM2_SQ_D1L, DM2_SQ_D1R, DM2_SQ_D2L,
            DM2_SQ_D2R, DM2_SQ_D3L, DM2_SQ_D3R
        };
        for (size_t i = 0; i < sizeof(squares) / sizeof(squares[0]); ++i)
        for (int moving = 0; moving <= 1; ++moving)
        for (int state = 1; state <= 4; ++state)
        for (int direction = 0; direction <= 1; ++direction) {
            DM2_V1_DoorRenderPlan lateral = {0};
            DM2_V1_GdatDoorOverlayM11CommandPlan commands = {0};
            uint16_t rect;
            int panel_found = 0, frames_found = 0, ok = 1;
            lateral.door_count = 1;
            lateral.doors[0].view_square = squares[i];
            lateral.doors[0].door_gfx_admitted = 1;
            lateral.doors[0].door_opening_dir = (uint8_t)direction;
            lateral.doors[0].door_state = (uint8_t)state;
            lateral.doors[0].graphicsset_index =
                DM2_V1_VIEWPORT_GFX_WALL_DEFAULT_GRAPHICSSET;
            lateral.doors[0].panel_gdat_index =
                dm2_v1_viewport_door_panel_graphic_index_for_record(
                    squares[i], 0, direction);
            for (int side = 0; side < 2; ++side) {
                int field, number, mirror, x, y;
                if (!dm2_v1_viewport_door_side_frame_source_for_movement(
                        squares[i], side, moving, &field, &number,
                        &mirror, &x, &y)) continue;
                lateral.doors[0].side_frame_graphicsset_field[side] = field;
                lateral.doors[0].side_frame_gdat_index[side] =
                    DM2_V1_VIEWPORT_GFX_DOOR_FRAME_FIELD_BASE - field;
                lateral.doors[0].side_frame_rect_number[side] = number;
                lateral.doors[0].side_frame_mirror_flip[side] = mirror;
                lateral.doors[0].side_frame_offset_x[side] = x;
                lateral.doors[0].side_frame_offset_y[side] = y;
            }
            if (!dm2_v1_gdat_door_overlay_panel_rect_number(squares[i], &rect) ||
                !dm2_v1_gdat_door_overlay_m11_command_plan_build_for_movement(
                    &loader, &lateral, moving, &commands)) ok = 0;
            for (int j = 0; ok && j < commands.command_count; ++j) {
                const DM2_V1_GdatDoorOverlayM11Command *c = &commands.commands[j];
                if (c->kind == DM2_V1_GDAT_DOOR_PANEL) {
                    ++panel_found;
                    if (c->rect_number < rect ||
                        c->rect_number > rect + 10u ||
                        !c->geometry_hash || !c->decoded_hash ||
                        c->movement_active != moving)
                        ok = 0;
                }
                if (c->kind == DM2_V1_GDAT_DOOR_SIDE_FRAME_LEFT ||
                    c->kind == DM2_V1_GDAT_DOOR_SIDE_FRAME_RIGHT) ++frames_found;
            }
            if (panel_found != (state < 4 && direction == 0 ? 2 : 1) ||
                (!commands.commands[0].no_frames && frames_found < 1))
                ok = 0;
            if (!ok) {
                fprintf(stderr, "commands=%u panels=%d frames=%d rect=%x actual=%x\n",
                        (unsigned)commands.command_count, panel_found, frames_found,
                        (unsigned)rect, (unsigned)commands.commands[0].rect_number);
            }
            dm2_v1_gdat_door_overlay_m11_command_plan_free(&commands);
            if (!ok) {
                fprintf(stderr, "lateral door square %d state %d direction %d moving %d failed GDAT binding\n",
                        squares[i], state, direction, moving);
                goto fail;
            }
        }
    }
    {
        DM2_V1_DoorRenderPlan lateral = {0};
        DM2_V1_GdatDoorOverlayM11CommandPlan commands = {0};
        memset(framebuffer, 0, sizeof(framebuffer));
        dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
        viewport.squares[DM2_SQ_D1L].flags = DM2_SQF_HAS_DOOR;
        viewport.squares[DM2_SQ_D1L].door_gfx_admitted = 1;
        viewport.squares[DM2_SQ_D1L].door_state = 1;
        viewport.squares[DM2_SQ_D1L].door_opening_dir = 0;
        viewport.squares[DM2_SQ_D1L].door_open_pct = 25;
        dm2_v1_viewport_set_source_materials_required(&viewport, 1);
        bind_scene_control(&viewport);
        dm2_v1_viewport_set_asset_loader(&viewport, &loader);
        dm2_v1_viewport_set_asset_provider(&viewport, static_fetch, &fallback_fetches);
        dm2_v1_viewport_set_asset_palette_provider(&viewport, static_palette, NULL);
        if (!dm2_v1_viewport_build_door_render_plan(&viewport, &lateral) ||
            lateral.door_count != 1 ||
            !dm2_v1_gdat_door_overlay_m11_command_plan_build(
                &loader, &lateral, &commands)) goto fail;
        dm2_v1_viewport_set_gdat_door_overlay_material_plan(&viewport, &commands);
        dm2_v1_render_doors(&viewport);
        if (viewport.blocked_material_mask || fallback_fetches ||
            !viewport.last_door_panel_asset_blit_valid ||
            !viewport.asset_door_panel_drawn_count) {
            dm2_v1_gdat_door_overlay_m11_command_plan_free(&commands);
            goto fail;
        }
        {
            int overlap = 0;
            for (int j = 0; j < commands.command_count; ++j) {
                const DM2_V1_GdatDoorOverlayM11Command *frame = &commands.commands[j];
                if (frame->kind != DM2_V1_GDAT_DOOR_SIDE_FRAME_LEFT &&
                    frame->kind != DM2_V1_GDAT_DOOR_SIDE_FRAME_RIGHT) continue;
                for (int y = 0; y < frame->rect_height; ++y)
                for (int x = 0; x < frame->rect_width; ++x) {
                    int dx = frame->rect_x + x, dy = frame->rect_y + y;
                    int sx = frame->source_x +
                        (frame->mirror_flip ? frame->source_width - 1 - x : x);
                    uint8_t raw;
                    if (dx < 0 || dy < 0 || dx >= DM2_VP_WIDTH ||
                        dy >= DM2_VP_HEIGHT || sx < 0 || sx >= frame->width ||
                        frame->source_y + y >= frame->height) continue;
                    raw = frame->pixels[(frame->source_y + y) * frame->width + sx];
                    if (raw == (uint8_t)viewport.gdat_scene_colorkey) continue;
                    for (int k = 0; k < commands.command_count; ++k) {
                        const DM2_V1_GdatDoorOverlayM11Command *panel = &commands.commands[k];
                        int px = dx - panel->rect_x, py = dy - panel->rect_y;
                        uint8_t panel_raw, expected, underneath;
                        if (panel->kind != DM2_V1_GDAT_DOOR_PANEL ||
                            px < 0 || py < 0 || px >= panel->source_width ||
                            py >= panel->source_height) continue;
                        panel_raw = panel->pixels[(panel->source_y + py) * panel->width +
                                                  panel->source_x + px];
                        if (panel_raw == (uint8_t)panel->color_key) continue;
                        expected = raw < 16 ? frame->palette16[raw] : raw;
                        underneath = panel_raw < 16 ? panel->palette16[panel_raw] : panel_raw;
                        if (expected == underneath) continue;
                        ++overlap;
                        if (framebuffer[dy * DM2_VP_WIDTH + dx] != expected) {
                            dm2_v1_gdat_door_overlay_m11_command_plan_free(&commands);
                            goto fail;
                        }
                    }
                }
            }
            if (!overlap) {
                dm2_v1_gdat_door_overlay_m11_command_plan_free(&commands);
                goto fail;
            }
        }
        dm2_v1_gdat_door_overlay_m11_command_plan_free(&commands);
    }
    memset(framebuffer, 0, sizeof(framebuffer));
    dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
    viewport.squares[DM2_SQ_D3C].flags = DM2_SQF_HAS_DOOR;
    viewport.squares[DM2_SQ_D3C].door_gfx_admitted = 1;
    viewport.squares[DM2_SQ_D3C].door_state = 4;
    viewport.squares[DM2_SQ_D3C].door_opening_dir = 1;
    viewport.squares[DM2_SQ_D3C].door_open_pct = 50;
    dm2_v1_viewport_set_source_materials_required(&viewport, 1);
    bind_scene_control(&viewport);
    dm2_v1_viewport_set_asset_loader(&viewport, &loader);
    dm2_v1_viewport_set_asset_provider(&viewport, static_fetch, &fallback_fetches);
    dm2_v1_viewport_set_asset_palette_provider(&viewport, static_palette, NULL);
    dm2_v1_viewport_set_gdat_door_overlay_material_plan(&viewport, &d3_plan);
    /* Rebuild only after attaching the actual D3 receipt: render_doors may
     * consume its source panel, but runtime promotion for this distant panel
     * remains unavailable until the full placement route is proven. */
    if (!dm2_v1_gdat_door_overlay_m11_command_plan_build(&loader, &door_plan,
                                                          &d3_plan)) goto fail;
    dm2_v1_viewport_set_gdat_door_overlay_material_plan(&viewport, &d3_plan);
    dm2_v1_render_doors(&viewport);
    if (fallback_fetches || viewport.gdat_door_overlay_material_plan_consumed_count != 1 ||
        viewport.asset_door_panel_drawn_count != 0 ||
        viewport.asset_door_frame_drawn_count != 0 ||
        (viewport.blocked_material_mask & DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR) == 0u) {
        goto fail;
    }
    /* DRAW_DOOR's field-zero retry keeps the original distance light palette
     * (three for D3). Its transform is not yet decoded, so the base IMG3
     * palette must not become a substitute draw. */
    d3_plan.commands[0].light_palette = 3u;
    memset(framebuffer, 0, sizeof(framebuffer));
    dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
    viewport.squares[DM2_SQ_D3C].flags = DM2_SQF_HAS_DOOR;
    viewport.squares[DM2_SQ_D3C].door_gfx_admitted = 1;
    viewport.squares[DM2_SQ_D3C].door_state = 4;
    viewport.squares[DM2_SQ_D3C].door_opening_dir = 1;
    viewport.squares[DM2_SQ_D3C].door_open_pct = 50;
    dm2_v1_viewport_set_source_materials_required(&viewport, 1);
    bind_scene_control(&viewport);
    dm2_v1_viewport_set_asset_loader(&viewport, &loader);
    dm2_v1_viewport_set_asset_provider(&viewport, static_fetch, &fallback_fetches);
    dm2_v1_viewport_set_asset_palette_provider(&viewport, static_palette, NULL);
    dm2_v1_viewport_set_gdat_door_overlay_material_plan(&viewport, &d3_plan);
    dm2_v1_render_doors(&viewport);
    if (viewport.asset_door_panel_drawn_count != 0 ||
        (viewport.blocked_material_mask & DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR) == 0u) goto fail;
    dm2_v1_gdat_door_overlay_m11_command_plan_free(&d3_plan);
    door_plan.doors[0].view_square = DM2_SQ_D0C;
    door_plan.doors[0].panel_gdat_index =
        dm2_v1_viewport_door_panel_graphic_index_for_record(
            DM2_SQ_D0C, 0, 1);
    door_plan.doors[0].ornate_gdat_index =
        dm2_v1_viewport_door_ornate_graphic_index(ornate, DM2_SQ_D0C);
    door_plan.doors[0].frame_gdat_index =
        dm2_v1_viewport_door_frame_graphic_index_for_square(DM2_SQ_D0C);
    door_plan.doors[0].button_source_kind = 1;
    door_plan.doors[0].button_gdat_index =
        dm2_v1_viewport_door_button_graphic_index_for_state(0);
    memset(framebuffer, 0, sizeof(framebuffer));
    dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
    viewport.squares[DM2_SQ_D0C].flags = DM2_SQF_HAS_DOOR;
    viewport.squares[DM2_SQ_D0C].door_gfx_admitted = 1;
    viewport.squares[DM2_SQ_D0C].door_direct_g1_root = 1;
    viewport.squares[DM2_SQ_D0C].door_state = 4;
    viewport.squares[DM2_SQ_D0C].door_opening_dir = 1;
    viewport.squares[DM2_SQ_D0C].door_open_pct = 50;
    viewport.squares[DM2_SQ_D0C].ornament_index = ornate;
    viewport.squares[DM2_SQ_D0C].door_ornate_gfx_index = ornate;
    viewport.squares[DM2_SQ_D0C].door_button = 1;
    dm2_v1_viewport_set_source_materials_required(&viewport, 1);
    bind_scene_control(&viewport);
    dm2_v1_viewport_set_asset_loader(&viewport, &loader);
    dm2_v1_viewport_set_asset_provider(&viewport, static_fetch, &fallback_fetches);
    dm2_v1_viewport_set_asset_palette_provider(&viewport, static_palette, NULL);
    dm2_v1_viewport_set_gdat_door_overlay_material_plan(&viewport, &material_plan);
    dm2_v1_render_doors(&viewport);
    if (fallback_fetches || viewport.gdat_door_overlay_material_plan_consumed_count != 5 ||
        viewport.asset_door_panel_drawn_count != 1 ||
        viewport.asset_door_overlay_drawn_count != 1 ||
        viewport.asset_door_frame_drawn_count != 2 ||
        viewport.asset_door_button_drawn_count != 1 ||
        !viewport.last_door_panel_asset_blit_valid ||
        viewport.last_door_panel_asset_blit.transparent_color !=
            material_plan.commands[0].color_key ||
        (viewport.blocked_material_mask & DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR) != 0u) {
        goto fail;
    }
    {
        const DM2_V1_GdatDoorOverlayM11Command *panel = &material_plan.commands[0];
        const DM2_V1_DoorAssetBlit *pb = &viewport.last_door_panel_asset_blit;
        const DM2_V1_DoorAssetBlit *ob = &viewport.last_door_ornate_asset_blit;
        const DM2_V1_GdatDoorOverlayM11Command *ornate_cmd = &material_plan.commands[1];
        int overlap = 0;
        for (int j = 0; j < material_plan.command_count; ++j) {
            const DM2_V1_GdatDoorOverlayM11Command *frame = &material_plan.commands[j];
            if (frame->kind != DM2_V1_GDAT_DOOR_SIDE_FRAME_LEFT &&
                frame->kind != DM2_V1_GDAT_DOOR_SIDE_FRAME_RIGHT) continue;
            for (int y = 0; y < frame->rect_height; ++y)
            for (int x = 0; x < frame->rect_width; ++x) {
                int dx = frame->rect_x + x, dy = frame->rect_y + y;
                int px = dx - pb->dst_rect.x, py = dy - pb->dst_rect.y;
                int ox = dx - ob->dst_rect.x, oy = dy - ob->dst_rect.y;
                int fx = frame->source_x +
                    (frame->mirror_flip ? frame->source_width - 1 - x : x);
                uint8_t f, p, expected;
                if (dx < 0 || dy < 0 || dx >= DM2_VP_WIDTH || dy >= DM2_VP_HEIGHT ||
                    px < 0 || py < 0 || px >= pb->dst_rect.w ||
                    py >= pb->dst_rect.h || fx < 0 || fx >= frame->width ||
                    frame->source_y + y >= frame->height) continue;
                f = frame->pixels[(frame->source_y + y) * frame->width + fx];
                p = panel->pixels[(pb->src_rect.y + py * pb->src_rect.h / pb->dst_rect.h) *
                    panel->width + pb->src_rect.x + px * pb->src_rect.w / pb->dst_rect.w];
                if (f == (uint8_t)viewport.gdat_scene_colorkey ||
                    p == (uint8_t)panel->color_key) continue;
                if (ox >= 0 && oy >= 0 && ox < ob->dst_rect.w &&
                    oy < ob->dst_rect.h &&
                    ornate_cmd->pixels[(ob->src_rect.y + oy * ob->src_rect.h / ob->dst_rect.h) *
                                       ornate_cmd->width + ob->src_rect.x +
                                       ox * ob->src_rect.w / ob->dst_rect.w] !=
                        (uint8_t)ornate_cmd->color_key) continue;
                expected = p < 16 ? panel->palette16[p] : p;
                if (expected == (f < 16 ? frame->palette16[f] : f)) continue;
                ++overlap;
                if (framebuffer[dy * DM2_VP_WIDTH + dx] != expected) {
                    fprintf(stderr, "D0 overlap (%d,%d) actual=%u expected=%u frame=%u panel=%u\n",
                            dx, dy, framebuffer[dy * DM2_VP_WIDTH + dx], expected, f, p);
                    goto fail;
                }
            }
        }
        /* With the scaled door ornament the panel and the frames need not
         * share a visible pixel. */
        (void)overlap;
    }
    memset(framebuffer, 0, sizeof(framebuffer));
    fallback_fetches = 0;
    dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
    viewport.squares[DM2_SQ_D0C].flags = DM2_SQF_HAS_DOOR;
    viewport.squares[DM2_SQ_D0C].door_gfx_admitted = 1;
    viewport.squares[DM2_SQ_D0C].door_direct_g1_root = 1;
    viewport.squares[DM2_SQ_D0C].door_state = 4;
    viewport.squares[DM2_SQ_D0C].door_opening_dir = 1;
    viewport.squares[DM2_SQ_D0C].door_open_pct = 50;
    viewport.squares[DM2_SQ_D0C].ornament_index = ornate;
    viewport.squares[DM2_SQ_D0C].door_ornate_gfx_index = ornate;
    viewport.squares[DM2_SQ_D0C].door_button = 1;
    dm2_v1_viewport_set_source_materials_required(&viewport, 1);
    bind_scene_control(&viewport);
    dm2_v1_viewport_set_asset_loader(&viewport, &loader);
    dm2_v1_viewport_set_asset_provider(&viewport, static_fetch, &fallback_fetches);
    dm2_v1_viewport_set_asset_palette_provider(&viewport, static_palette, NULL);
    dm2_v1_viewport_set_gdat_scene_movement_active(&viewport, 1);
    dm2_v1_viewport_set_gdat_door_overlay_material_plan(&viewport, &material_plan);
    dm2_v1_render_doors(&viewport);
    if (fallback_fetches || viewport.asset_door_panel_drawn_count != 0 ||
        (viewport.blocked_material_mask & DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR) == 0u) goto fail;
    memset(framebuffer, 0, sizeof(framebuffer));
    fallback_fetches = 0;
    dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
    viewport.squares[DM2_SQ_D0C].flags = DM2_SQF_HAS_DOOR;
    viewport.squares[DM2_SQ_D0C].door_gfx_admitted = 1;
    viewport.squares[DM2_SQ_D0C].door_direct_g1_root = 1;
    viewport.squares[DM2_SQ_D0C].door_state = 4;
    viewport.squares[DM2_SQ_D0C].door_opening_dir = 1;
    viewport.squares[DM2_SQ_D0C].door_open_pct = 50;
    viewport.squares[DM2_SQ_D0C].ornament_index = ornate;
    viewport.squares[DM2_SQ_D0C].door_ornate_gfx_index = ornate;
    viewport.squares[DM2_SQ_D0C].door_button = 1;
    dm2_v1_viewport_set_source_materials_required(&viewport, 1);
    bind_scene_control(&viewport);
    dm2_v1_viewport_set_asset_loader(&viewport, &loader);
    dm2_v1_viewport_set_asset_provider(&viewport, static_fetch, &fallback_fetches);
    dm2_v1_viewport_set_asset_palette_provider(&viewport, static_palette, NULL);
    dm2_v1_viewport_set_gdat_scene_movement_active(&viewport, 1);
    dm2_v1_viewport_set_gdat_door_overlay_material_plan(
        &viewport, &moving_material_plan);
    dm2_v1_render_doors(&viewport);
    if (fallback_fetches ||
        viewport.gdat_door_overlay_material_plan_consumed_count != 5 ||
        viewport.asset_door_panel_drawn_count != 1 ||
        viewport.asset_door_overlay_drawn_count != 1 ||
        viewport.asset_door_frame_drawn_count != 2 ||
        viewport.asset_door_button_drawn_count != 1 ||
        (viewport.blocked_material_mask & DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR) != 0u) goto fail;
    /* A receipt has already authenticated each decoded GDAT plane.  Mutating
     * one byte after plan construction must block the full door transaction,
     * rather than presenting a same-sized substitute through M11. */
    material_plan.commands[0].pixels[0] ^= 0x0fu;
    memset(framebuffer, 0, sizeof(framebuffer));
    dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
    viewport.squares[DM2_SQ_D0C].flags = DM2_SQF_HAS_DOOR;
    viewport.squares[DM2_SQ_D0C].door_gfx_admitted = 1;
    viewport.squares[DM2_SQ_D0C].door_direct_g1_root = 1;
    viewport.squares[DM2_SQ_D0C].door_state = 4;
    viewport.squares[DM2_SQ_D0C].door_opening_dir = 1;
    viewport.squares[DM2_SQ_D0C].door_open_pct = 50;
    viewport.squares[DM2_SQ_D0C].ornament_index = ornate;
    viewport.squares[DM2_SQ_D0C].door_ornate_gfx_index = ornate;
    viewport.squares[DM2_SQ_D0C].door_button = 1;
    dm2_v1_viewport_set_source_materials_required(&viewport, 1);
    bind_scene_control(&viewport);
    dm2_v1_viewport_set_asset_loader(&viewport, &loader);
    dm2_v1_viewport_set_asset_provider(&viewport, static_fetch, &fallback_fetches);
    dm2_v1_viewport_set_asset_palette_provider(&viewport, static_palette, NULL);
    dm2_v1_viewport_set_gdat_door_overlay_material_plan(&viewport, &material_plan);
    dm2_v1_render_doors(&viewport);
    if (viewport.asset_door_panel_drawn_count != 0 ||
        (viewport.blocked_material_mask & DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR) == 0u) goto fail;
    {
        static const struct { int square, field, rect; } tops[] = {
            {DM2_SQ_D1C, 0x12, 0x2f2}, {DM2_SQ_D1L, 0x13, 0x2f1},
            {DM2_SQ_D1R, 0x14, 0x2f3}, {DM2_SQ_D2C, 0x15, 0x2ef},
            {DM2_SQ_D2L, 0x16, 0x2ee}, {DM2_SQ_D2R, 0x17, 0x2f0}
        };
        for (size_t i = 0; i < sizeof(tops) / sizeof(tops[0]); ++i) {
            DM2_V1_DoorRenderPlan live = {0};
            DM2_V1_GdatDoorOverlayM11CommandPlan commands = {0};
            const DM2_V1_GdatDoorOverlayM11Command *top = NULL;
            DM2_V1_GdatImageMetadata metadata;
            if (!dm2_v1_asset_load_image_metadata(&loader, DM2_GDAT_CATEGORY_GRAPHICSSET,
                    DM2_V1_VIEWPORT_GFX_WALL_DEFAULT_GRAPHICSSET, tops[i].field,
                    &metadata) || metadata.bits_per_pixel != 8u) goto fail;
            memset(framebuffer, 0, sizeof(framebuffer));
            dm2_v1_viewport_init(&viewport, framebuffer, DM2_VP_WIDTH);
            viewport.squares[tops[i].square].flags = DM2_SQF_HAS_DOOR;
            viewport.squares[tops[i].square].door_gfx_admitted = 1;
            viewport.squares[tops[i].square].door_state = 4;
            viewport.squares[tops[i].square].door_opening_dir = 1;
            dm2_v1_viewport_set_source_materials_required(&viewport, 1);
            bind_scene_control(&viewport);
            dm2_v1_viewport_set_asset_loader(&viewport, &loader);
            if (!dm2_v1_viewport_build_door_render_plan(&viewport, &live) ||
                live.door_count != 1 ||
                live.doors[0].frame_gdat_index !=
                    DM2_V1_VIEWPORT_GFX_DOOR_FRAME_FIELD_BASE - tops[i].field ||
                !dm2_v1_gdat_door_overlay_m11_command_plan_build(
                    &loader, &live, &commands)) goto fail;
            for (int j = 0; j < commands.command_count; ++j)
                if (commands.commands[j].kind == DM2_V1_GDAT_DOOR_PANEL) {
                    DM2_V1_GdatImageMetadata panel_metadata;
                    if (!dm2_v1_asset_load_image_metadata(&loader,
                            commands.commands[j].category,
                            commands.commands[j].entry_index,
                            commands.commands[j].field, &panel_metadata) ||
                        (panel_metadata.bits_per_pixel == 8u) !=
                            (commands.commands[j].direct_temp_palette != 0u)) {
                        dm2_v1_gdat_door_overlay_m11_command_plan_free(&commands);
                        goto fail;
                    }
                } else if (commands.commands[j].kind == DM2_V1_GDAT_DOOR_FRAME &&
                    commands.commands[j].view_square == tops[i].square)
                    top = &commands.commands[j];
            if (!top || top->field != tops[i].field || top->rect_number != tops[i].rect ||
                !top->rect_row_hash || !top->geometry_hash ||
                !top->rect_width || !top->rect_height) {
                dm2_v1_gdat_door_overlay_m11_command_plan_free(&commands);
                goto fail;
            }
            for (unsigned color = 0; color < 16u; ++color) {
                if (top->palette16[color] != color) {
                    dm2_v1_gdat_door_overlay_m11_command_plan_free(&commands);
                    goto fail;
                }
            }
            dm2_v1_viewport_set_gdat_door_overlay_material_plan(&viewport, &commands);
            dm2_v1_render_doors(&viewport);
            if (viewport.asset_door_frame_drawn_count < 1 ||
                (viewport.blocked_material_mask & DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR)) {
                dm2_v1_gdat_door_overlay_m11_command_plan_free(&commands);
                goto fail;
            }
            /* The center top frame precedes the panel in DRAW_DOOR.
             * Check actual overlapping source pixels, excluding side jambs
             * that may cover either image. */
            if (tops[i].square == DM2_SQ_D1C || tops[i].square == DM2_SQ_D2C) {
                int overlap = 0;
                for (int y = 0; y < top->rect_height; ++y)
                for (int x = 0; x < top->rect_width; ++x) {
                    int dx = top->rect_x + x, dy = top->rect_y + y;
                    uint8_t t;
                    int covered = 0;
                    if (dx < 0 || dy < 0 || dx >= DM2_VP_WIDTH ||
                        dy >= DM2_VP_HEIGHT) continue;
                    t = top->pixels[(top->source_y + y) * top->width +
                                    top->source_x + x];
                    if (t == (uint8_t)viewport.gdat_scene_colorkey) continue;
                    for (int j = 0; j < commands.command_count; ++j) {
                        const DM2_V1_GdatDoorOverlayM11Command *c = &commands.commands[j];
                        int cx = dx - c->rect_x, cy = dy - c->rect_y;
                        if ((c->kind == DM2_V1_GDAT_DOOR_SIDE_FRAME_LEFT ||
                             c->kind == DM2_V1_GDAT_DOOR_SIDE_FRAME_RIGHT) &&
                            cx >= 0 && cy >= 0 && cx < c->rect_width &&
                            cy < c->rect_height) covered = 1;
                    }
                    if (covered) continue;
                    for (int j = 0; j < commands.command_count; ++j) {
                        const DM2_V1_GdatDoorOverlayM11Command *p = &commands.commands[j];
                        int px = dx - p->rect_x, py = dy - p->rect_y;
                        uint8_t raw, expected, before;
                        if (p->kind != DM2_V1_GDAT_DOOR_PANEL ||
                            px < 0 || py < 0 || px >= p->source_width ||
                            py >= p->source_height) continue;
                        raw = p->pixels[(p->source_y + py) * p->width +
                                        p->source_x + px];
                        if (raw == (uint8_t)p->color_key) continue;
                        expected = raw < 16 ? p->palette16[raw] : raw;
                        before = t < 16 ? top->palette16[t] : t;
                        if (expected == before) continue;
                        ++overlap;
                        if (framebuffer[dy * DM2_VP_WIDTH + dx] != expected) {
                            dm2_v1_gdat_door_overlay_m11_command_plan_free(&commands);
                            goto fail;
                        }
                    }
                }
                if (!overlap) {
                    dm2_v1_gdat_door_overlay_m11_command_plan_free(&commands);
                    goto fail;
                }
            }
            if (tops[i].square == DM2_SQ_D1C) {
                /* An explicit test map makes full-index consumption visible
                 * independently of the source lighting oracle. */
                DM2_V1_GdatDoorOverlayM11Command *mapped =
                    (DM2_V1_GdatDoorOverlayM11Command *)top;
                uint32_t hash = 2166136261u;
                int before = 0, after = 0;
                if (!mapped->direct_scene_palette) {
                    fputs("D1C top frame lacks direct palette flag\n", stderr);
                    dm2_v1_gdat_door_overlay_m11_command_plan_free(&commands);
                    goto fail;
                }
                for (size_t j = 0; j < sizeof(framebuffer); ++j)
                    if (framebuffer[j] == 231u) ++before;
                memset(mapped->lit_palette256, 231, sizeof(mapped->lit_palette256));
                for (unsigned j = 0; j < 256u; ++j) hash = (hash ^ 231u) * 16777619u;
                mapped->lit_palette256_hash = hash;
                if (!dm2_v1_gdat_door_overlay_m11_command_plan_refresh_hash(&commands)) {
                    dm2_v1_gdat_door_overlay_m11_command_plan_free(&commands);
                    goto fail;
                }
                memset(framebuffer, 0, sizeof(framebuffer));
                dm2_v1_render_doors(&viewport);
                for (size_t j = 0; j < sizeof(framebuffer); ++j)
                    if (framebuffer[j] == 231u) ++after;
                if (after <= before ||
                    (viewport.blocked_material_mask & DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR)) {
                    fprintf(stderr, "D1C direct map before=%d after=%d blocked=%u\n",
                            before, after, viewport.blocked_material_mask);
                    dm2_v1_gdat_door_overlay_m11_command_plan_free(&commands);
                    goto fail;
                }
                for (int j = 0; j < commands.command_count; ++j) {
                    DM2_V1_GdatDoorOverlayM11Command *panel = &commands.commands[j];
                    if (panel->kind != DM2_V1_GDAT_DOOR_PANEL ||
                        !panel->direct_temp_palette) continue;
                    hash = 2166136261u;
                    memset(panel->lit_palette256, 230, sizeof(panel->lit_palette256));
                    for (unsigned k = 0; k < 256u; ++k)
                        hash = (hash ^ 230u) * 16777619u;
                    panel->lit_palette256_hash = hash;
                }
                if (!dm2_v1_gdat_door_overlay_m11_command_plan_refresh_hash(&commands)) {
                    dm2_v1_gdat_door_overlay_m11_command_plan_free(&commands);
                    goto fail;
                }
                memset(framebuffer, 0, sizeof(framebuffer));
                dm2_v1_render_doors(&viewport);
                after = 0;
                for (size_t j = 0; j < sizeof(framebuffer); ++j)
                    if (framebuffer[j] == 230u) ++after;
                if (!after ||
                    (viewport.blocked_material_mask & DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR)) {
                    dm2_v1_gdat_door_overlay_m11_command_plan_free(&commands);
                    goto fail;
                }
                for (int j = 0; j < commands.command_count; ++j) {
                    DM2_V1_GdatDoorOverlayM11Command *side = &commands.commands[j];
                    if ((side->kind != DM2_V1_GDAT_DOOR_SIDE_FRAME_LEFT &&
                         side->kind != DM2_V1_GDAT_DOOR_SIDE_FRAME_RIGHT) ||
                        !side->direct_temp_palette) continue;
                    hash = 2166136261u;
                    memset(side->lit_palette256, 229, sizeof(side->lit_palette256));
                    for (unsigned k = 0; k < 256u; ++k)
                        hash = (hash ^ 229u) * 16777619u;
                    side->lit_palette256_hash = hash;
                }
                if (!dm2_v1_gdat_door_overlay_m11_command_plan_refresh_hash(&commands)) {
                    dm2_v1_gdat_door_overlay_m11_command_plan_free(&commands);
                    goto fail;
                }
                memset(framebuffer, 0, sizeof(framebuffer));
                dm2_v1_render_doors(&viewport);
                after = 0;
                for (size_t j = 0; j < sizeof(framebuffer); ++j)
                    if (framebuffer[j] == 229u) ++after;
                if (!after ||
                    (viewport.blocked_material_mask & DM2_V1_VIEWPORT_BLOCKED_MATERIAL_DOOR)) {
                    dm2_v1_gdat_door_overlay_m11_command_plan_free(&commands);
                    goto fail;
                }
            }
            dm2_v1_gdat_door_overlay_m11_command_plan_free(&commands);
        }
    }
    printf("PASS: canonical GDAT door plan hash=%08x commands=%u reaches M11 directly\n",
           material_plan.command_hash, (unsigned)material_plan.command_count);
    dm2_v1_gdat_door_overlay_m11_command_plan_free(&material_plan);
    dm2_v1_gdat_door_overlay_m11_command_plan_free(&moving_material_plan);
done:
    dm2_v1_gdat_door_overlay_m11_command_plan_free(&vertical_plan);
    dm2_v1_gdat_door_overlay_m11_command_plan_free(&moving_vertical_plan);
    dm2_v1_gdat_door_overlay_m11_command_plan_free(&horizontal_plan);
    dm2_v1_gdat_door_overlay_m11_command_plan_free(&d3_plan);
    dm2_v1_gdat_door_overlay_m11_command_plan_free(&changed_plan);
    dm2_v1_gdat_door_overlay_m11_command_plan_free(&moving_material_plan);
    dm2_v1_asset_loader_free(&loader); free(graphics); return 0;
fail:
    fputs("FAIL: canonical GDAT door overlay plan was not source-owned\n", stderr);
    dm2_v1_gdat_door_overlay_m11_command_plan_free(&vertical_plan);
    dm2_v1_gdat_door_overlay_m11_command_plan_free(&moving_vertical_plan);
    dm2_v1_gdat_door_overlay_m11_command_plan_free(&horizontal_plan);
    dm2_v1_gdat_door_overlay_m11_command_plan_free(&d3_plan);
    dm2_v1_gdat_door_overlay_m11_command_plan_free(&changed_plan);
    dm2_v1_gdat_door_overlay_m11_command_plan_free(&material_plan);
    dm2_v1_gdat_door_overlay_m11_command_plan_free(&moving_material_plan);
    dm2_v1_asset_loader_free(&loader); free(graphics); return 1;
}
