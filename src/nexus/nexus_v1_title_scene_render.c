#include "nexus_v1_title_scene_render.h"
#include "nexus_v1_title_nbg0_source.h"
#include <stdlib.h>
#include <string.h>

typedef struct {
    Nexus_V1_HudSceneInput input;
    Nexus_V1_Vdp1YmirCaptureReceipt receipt;
} HudDrawContext;

static int insert_hud_marker(Nexus_V1_SceneVdp1WordSurface *surface, void *context)
{
    HudDrawContext *hud = context;
    return nexus_v1_hud_scene_draw_marker(surface, &hud->input, &hud->receipt);
}

static int render_scene(Nexus_V1_Vdp2SceneFrame *frame,
    const Nexus_V1_TitleSceneRenderInput *in, Nexus_V1_TitleSceneRenderWorkspace *ws,
    Nexus_V1_TitleSceneRenderReceipt *title_receipt,
    Nexus_V1_GameplaySceneRenderReceipt *gameplay_receipt,
    const Nexus_V1_HudSceneInput *hud, Nexus_V1_HudSceneReceipt *hud_receipt,
    const Nexus_V1_TitleSceneMenuInput *menu, Nexus_V1_SceneVdp1BatchReceipt *menu_receipt)
{
    Nexus_V1_TitleSceneRenderReceipt result = {0};
    Nexus_V1_Vdp2SceneInput display;
    HudDrawContext hud_draw;
    size_t i;
    if (!frame || !in || !ws || (!title_receipt && !gameplay_receipt) ||
        ((hud != NULL || hud_receipt != NULL) && (!hud || !hud_receipt || !gameplay_receipt)) ||
        ((menu != NULL || menu_receipt != NULL) &&
         (!menu || !menu_receipt || !title_receipt || gameplay_receipt)) ||
        !in->nodes || in->node_count < 2 ||
        in->node_count > 256 || !in->window || !in->level || !in->dgn ||
        in->dgn_size <= 0 || !in->source_hash_verified || !in->grid_flags ||
        !in->direction || !in->candidates || !in->bank || !in->packet || !in->raster ||
        !in->display || !in->display->display || !in->display->display_state_verified ||
        !ws->projection || !ws->candidates || !ws->queue || ws->queue->count ||
        !ws->surface || !ws->scratch || ws->surface == ws->scratch || !ws->raster ||
        in->display->display == ws->surface || in->display->display == ws->scratch) return 0;
    if (ws->clear_projection_per_node && (!ws->projection->camera || !ws->projection->screen ||
        ws->projection->projected_vertex_capacity > SIZE_MAX / sizeof(*ws->projection->camera) ||
        ws->projection->projected_vertex_capacity > SIZE_MAX / sizeof(*ws->projection->screen)))
        return 0;
    for (i = 0; i < in->node_count; ++i) {
        size_t vertices, faces, count;
        if (ws->clear_projection_per_node) {
            size_t n = ws->projection->projected_vertex_capacity;
            memset(ws->projection->camera, 0, n * sizeof(*ws->projection->camera));
            memset(ws->projection->screen, 0, n * sizeof(*ws->projection->screen));
        }
        if (i == 0) {
            Nexus_V1_FlatGridProjection ground;
            if (!nexus_v1_title_scene_project_ground(&in->nodes[i], in->dgn,
                    (size_t)in->dgn_size, in->window, in->ground_selector_base,
                    in->grid_flags, in->direction, in->depth_min, in->depth_max,
                    in->scale_x, in->scale_y, in->dividend_x, in->dividend_y,
                    ws->projection, &ground) ||
                !nexus_v1_scene_ground_bank_candidates(&ground, ws->projection,
                    in->candidates, ws->candidates, ws->candidate_capacity, &count))
                return 0;
            vertices = ground.vertex_count;
            faces = ground.face_count;
        } else if (i + 1 == in->node_count) {
            Nexus_V1_FlatGridProjection ceiling;
            size_t first = ws->queue->count, j;
            if (in->nodes[i].node.mesh_source != NEXUS_V1_SCENE_BUILTIN_MESH ||
                in->nodes[i].node.mesh_index != 2u ||
                !nexus_v1_grid_ceiling_project(in->dgn, (size_t)in->dgn_size,
                    in->window->x, in->window->z, in->window->width, in->window->height,
                    in->ground_selector_base, in->grid_flags, in->nodes[i].view,
                    in->direction, in->depth_min, in->depth_max, in->scale_x,
                    in->scale_y, in->dividend_x, in->dividend_y, ws->projection, &ceiling))
                return 0;
            if (!ceiling.face_count) { ++result.nodes; continue; }
            if (!nexus_v1_scene_ground_bank_candidates(&ceiling, ws->projection,
                    in->candidates, ws->candidates, ws->candidate_capacity, &count))
                return 0;
            vertices = ceiling.vertex_count;
            faces = ceiling.face_count;
            if (count != faces || !nexus_v1_scene_draw_queue_append(ws->queue, (uint32_t)i,
                    vertices, faces, ws->projection, ws->candidates, in->backfaces_enabled,
                    in->depth_mode, in->near_depth, in->depth_shift)) return 0;
            for (j = first; j < ws->queue->count; ++j) ws->queue->faces[j].generated_grid = 1;
            ++result.nodes;
            continue;
        } else {
            Nexus_V1_DgnStructure3MeshEntryReceipt mesh;
            if (!nexus_v1_title_scene_project_transformed(&in->nodes[i], in->level,
                    in->dgn, in->dgn_size, in->direction, in->depth_min, in->depth_max,
                    in->scale_x, in->scale_y, in->dividend_x, in->dividend_y,
                    ws->projection, &mesh) ||
                !nexus_v1_scene_bank_candidates(&mesh, ws->projection, in->candidates,
                    ws->candidates, ws->candidate_capacity, &count)) return 0;
            vertices = (size_t)mesh.vertex_count;
            faces = (size_t)mesh.face_count;
        }
        if (count != faces || !nexus_v1_scene_draw_queue_append(ws->queue, (uint32_t)i,
                vertices, faces, ws->projection, ws->candidates, in->backfaces_enabled,
                in->depth_mode, in->near_depth, in->depth_shift)) return 0;
        ++result.nodes;
    }
    result.queued = ws->queue->count;
    *ws->surface = *in->display->display;
    if (hud) {
        size_t first = in->raster->command_index;
        if (hud->marker_command_index == NEXUS_V1_VDP1_YMIR_CAPTURE_NO_OWNER ||
            hud->marker_command_index < first ||
            (size_t)hud->marker_command_index - first > ws->queue->count) return 0;
        hud_draw.input = *hud;
        hud_draw.input.scene = in->display;
        if (!nexus_v1_scene_vdp1_rasterize_queue_insert(ws->surface, ws->scratch,
                in->dgn, in->dgn_size, in->source_hash_verified, in->bank, ws->queue, 0,
                in->ground_selector_base, in->descending_buckets, in->packet, in->shading,
                in->raster, ws->raster, (size_t)hud->marker_command_index - first,
                insert_hud_marker, &hud_draw, &result.draws)) return 0;
    } else if (!nexus_v1_scene_vdp1_rasterize_queue_shaded(ws->surface, ws->scratch,
            in->dgn, in->dgn_size, in->source_hash_verified, in->bank, ws->queue, 0,
            in->ground_selector_base, in->descending_buckets, in->packet, in->shading, in->raster,
            ws->raster, &result.draws)) return 0;
    display = *in->display;
    display.display = ws->surface;
    if (menu) {
        if (menu->vram_bus || menu->vram_size) {
            if (!nexus_v1_title_menu_vdp1_draw_vram_words(ws->surface,
                    menu->layout, menu->count, menu->descriptors, menu->descriptor_size,
                    menu->descriptors_verified, menu->title_bin, menu->title_size,
                    display.cram, display.cram_size, menu->vram_bus, menu->vram_size,
                    menu->raster, menu_receipt)) return 0;
        } else if (!nexus_v1_title_menu_vdp1_draw_words(ws->surface,
                menu->layout, menu->count, menu->descriptors, menu->descriptor_size,
                menu->descriptors_verified, menu->title_bin, menu->title_size,
                display.cram, display.cram_size, menu->raster, menu_receipt)) return 0;
    }
    if (gameplay_receipt) {
        Nexus_V1_GameplaySceneRenderReceipt gameplay;
        if (hud) {
            Nexus_V1_HudSceneInput bound = *hud;
            Nexus_V1_HudSceneReceipt composed;
            bound.scene = &display;
            if (!nexus_v1_hud_scene_compose_after_marker(frame, &bound,
                    &hud_draw.receipt, &composed)) return 0;
            gameplay.composition = composed.composition;
            *hud_receipt = composed;
        } else if (!nexus_v1_vdp2_scene_compose_gameplay(frame, &display,
                                                          &gameplay.composition)) return 0;
        gameplay.nodes = result.nodes;
        gameplay.queued = result.queued;
        gameplay.draws = result.draws;
        *gameplay_receipt = gameplay;
    } else {
        if (!nexus_v1_vdp2_scene_compose_title(frame, &display, &result.composition)) return 0;
        *title_receipt = result;
    }
    return 1;
}

int nexus_v1_title_scene_render(Nexus_V1_Vdp2SceneFrame *frame,
    const Nexus_V1_TitleSceneRenderInput *input,
    Nexus_V1_TitleSceneRenderWorkspace *workspace,
    Nexus_V1_TitleSceneRenderReceipt *receipt)
{
    return render_scene(frame, input, workspace, receipt, NULL, NULL, NULL, NULL, NULL);
}

int nexus_v1_title_scene_render_menu(Nexus_V1_Vdp2SceneFrame *frame,
    const Nexus_V1_TitleSceneRenderInput *input,
    Nexus_V1_TitleSceneRenderWorkspace *workspace,
    const Nexus_V1_TitleSceneMenuInput *menu,
    Nexus_V1_TitleSceneMenuReceipt *receipt)
{
    Nexus_V1_TitleSceneMenuReceipt result;
    Nexus_V1_TitleSceneRenderInput scene;
    Nexus_V1_Vdp2SceneInput display;
    uint8_t *memory = NULL;
    int ok;
    if (!menu || !receipt || (menu->source_nbg0 != 0 && menu->source_nbg0 != 1)) return 0;
    if (menu->source_nbg0) {
        if (!input || !input->display || !input->display->vram || !input->display->cram ||
            input->display->vram_size != 0x80000U || input->display->cram_size != 0x1000U)
            return 0;
        memory = malloc(0x81000U);
        if (!memory) return 0;
        display = *input->display;
        memcpy(memory, display.vram, 0x80000U);
        memcpy(memory + 0x80000U, display.cram, 0x1000U);
        if (!nexus_v1_title_nbg0_build_bitmap(menu->title_bin, menu->title_size,
                memory, 0x80000U) ||
            !nexus_v1_title_nbg0_build_palette(menu->title_bin, menu->title_size,
                memory + 0x80000U, 0x1000U)) {
            free(memory);
            return 0;
        }
        display.vram = memory;
        display.cram = memory + 0x80000U;
        scene = *input;
        scene.display = &display;
        input = &scene;
    }
    ok = render_scene(frame, input, workspace, &result.scene, NULL, NULL, NULL,
        menu, &result.menu);
    free(memory);
    if (!ok) return 0;
    *receipt = result;
    return 1;
}

int nexus_v1_gameplay_scene_render(Nexus_V1_Vdp2SceneFrame *frame,
    const Nexus_V1_TitleSceneRenderInput *input,
    Nexus_V1_TitleSceneRenderWorkspace *workspace,
    Nexus_V1_GameplaySceneRenderReceipt *receipt)
{
    return render_scene(frame, input, workspace, NULL, receipt, NULL, NULL, NULL, NULL);
}

int nexus_v1_gameplay_scene_render_hud(Nexus_V1_Vdp2SceneFrame *frame,
    const Nexus_V1_TitleSceneRenderInput *input,
    Nexus_V1_TitleSceneRenderWorkspace *workspace,
    const Nexus_V1_HudSceneInput *hud,
    Nexus_V1_GameplaySceneRenderReceipt *receipt,
    Nexus_V1_HudSceneReceipt *hud_receipt)
{
    if (!hud || !hud_receipt) return 0;
    return render_scene(frame, input, workspace, NULL, receipt, hud, hud_receipt, NULL, NULL);
}

static int render_live_title_scene(Nexus_V1_Vdp2SceneFrame *frame,
    const Nexus_V1_TitleSceneRenderInput *scene_template,
    Nexus_V1_TitleSceneRenderWorkspace *workspace,
    const Nexus_V1_SceneCamera *previous_camera,
    const int32_t entity_position[3], const uint16_t entity_angles[3],
    int32_t height_offset, int16_t vertical_step,
    const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_TitleSceneTransform *transforms, size_t transform_capacity,
    Nexus_V1_SceneCamera *camera, Nexus_V1_SceneWindow *window,
    Nexus_V1_TitleSceneRenderReceipt *receipt,
    const Nexus_V1_TitleSceneMenuInput *menu, Nexus_V1_TitleSceneMenuReceipt *menu_receipt)
{
    Nexus_V1_SceneCamera next_camera;
    Nexus_V1_SceneWindow next_window;
    Nexus_V1_TitleSceneRenderInput scene;
    size_t count = 0;
    if (!frame || !scene_template || !scene_template->dgn || scene_template->dgn_size <= 0 ||
        !workspace || !previous_camera ||
        !entity_position || !entity_angles || !transforms || !camera ||
        !window || (!receipt && !menu_receipt) || ((menu != NULL) != (menu_receipt != NULL)) ||
        !workspace->queue || workspace->queue->count)
        return 0;
    scene = *scene_template;
    if (!nexus_v1_title_scene_live_transforms(scene.dgn, (size_t)scene.dgn_size,
            previous_camera, entity_position, entity_angles, height_offset,
            vertical_step, dm, dm_size, camera_parent, scene_parent,
            &next_camera, &next_window, transforms, transform_capacity, &count))
        return 0;
    scene.nodes = transforms;
    scene.node_count = count;
    scene.window = &next_window;
    if (menu) {
        if (!nexus_v1_title_scene_render_menu(frame, &scene, workspace, menu, menu_receipt)) return 0;
    } else if (!nexus_v1_title_scene_render(frame, &scene, workspace, receipt)) return 0;
    *camera = next_camera;
    *window = next_window;
    return 1;
}

int nexus_v1_live_title_scene_render(Nexus_V1_Vdp2SceneFrame *frame,
    const Nexus_V1_TitleSceneRenderInput *scene_template,
    Nexus_V1_TitleSceneRenderWorkspace *workspace,
    const Nexus_V1_SceneCamera *previous_camera,
    const int32_t entity_position[3], const uint16_t entity_angles[3],
    int32_t height_offset, int16_t vertical_step,
    const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_TitleSceneTransform *transforms, size_t transform_capacity,
    Nexus_V1_SceneCamera *camera, Nexus_V1_SceneWindow *window,
    Nexus_V1_TitleSceneRenderReceipt *receipt)
{
    return render_live_title_scene(frame, scene_template, workspace, previous_camera,
        entity_position, entity_angles, height_offset, vertical_step, dm, dm_size,
        camera_parent, scene_parent, transforms, transform_capacity, camera, window,
        receipt, NULL, NULL);
}

int nexus_v1_live_title_scene_render_menu(Nexus_V1_Vdp2SceneFrame *frame,
    const Nexus_V1_TitleSceneRenderInput *scene_template,
    Nexus_V1_TitleSceneRenderWorkspace *workspace,
    const Nexus_V1_SceneCamera *previous_camera,
    const int32_t entity_position[3], const uint16_t entity_angles[3],
    int32_t height_offset, int16_t vertical_step,
    const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_TitleSceneTransform *transforms, size_t transform_capacity,
    Nexus_V1_SceneCamera *camera, Nexus_V1_SceneWindow *window,
    const Nexus_V1_TitleSceneMenuInput *menu, Nexus_V1_TitleSceneMenuReceipt *receipt)
{
    if (!menu || !receipt) return 0;
    return render_live_title_scene(frame, scene_template, workspace, previous_camera,
        entity_position, entity_angles, height_offset, vertical_step, dm, dm_size,
        camera_parent, scene_parent, transforms, transform_capacity, camera, window,
        NULL, menu, receipt);
}

int nexus_v1_live_gameplay_scene_render(Nexus_V1_Vdp2SceneFrame *frame,
    const Nexus_V1_TitleSceneRenderInput *scene_template,
    Nexus_V1_TitleSceneRenderWorkspace *workspace, uint32_t radius,
    const Nexus_V1_SceneCamera *previous_camera,
    const int32_t position[3], const uint16_t angles[3],
    int32_t height_offset, int16_t vertical_step,
    const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_TitleSceneTransform *transforms, size_t capacity,
    Nexus_V1_SceneCamera *camera, Nexus_V1_SceneWindow *window,
    Nexus_V1_GameplaySceneRenderReceipt *receipt)
{
    Nexus_V1_SceneCamera next_camera;
    Nexus_V1_SceneWindow next_window;
    Nexus_V1_TitleSceneRenderInput scene;
    size_t count = 0;
    if (!frame || !scene_template || !scene_template->dgn ||
        scene_template->dgn_size <= 0 || !workspace || !workspace->queue ||
        workspace->queue->count || !transforms || !camera || !window || !receipt)
        return 0;
    scene = *scene_template;
    if (!nexus_v1_scene_live_transforms(scene.dgn, (size_t)scene.dgn_size,
            radius, previous_camera, position, angles, height_offset, vertical_step,
            dm, dm_size, camera_parent, scene_parent, &next_camera, &next_window,
            transforms, capacity, &count))
        return 0;
    scene.nodes = transforms;
    scene.node_count = count;
    scene.window = &next_window;
    if (!nexus_v1_gameplay_scene_render(frame, &scene, workspace, receipt)) return 0;
    *camera = next_camera;
    *window = next_window;
    return 1;
}
