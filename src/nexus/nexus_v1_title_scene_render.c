#include "nexus_v1_title_scene_render.h"
#include "nexus_v1_title_scene_initial.h"
#include "nexus_v1_title_nbg0_source.h"
#include "nexus_v1_title_cg.h"
#include "nexus_v1_scene_depth_bucket.h"
#include "nexus_v1_flat_grid_project.h"
#include "nexus_v1_title_scene_live_binding.h"
#include "nexus_v1_scene_project_bound_node.h"
#include <stdlib.h>
#include <string.h>

int nexus_v1_title_scene_bind_floor_textures(Nexus_V1_TitleSceneRenderInput *scene,
    const uint8_t *dm, size_t dm_size, const Nexus_V1_SceneCamera *camera,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_FloorTextureOrder *order, size_t capacity, Nexus_V1_FloorTextureBinding *binding)
{
    if (!scene) return 0;
    if (!scene->bind_live_floor_textures) return 1;
    if (!scene->live_grid_required || scene->floor_textures || scene->dgn_size <= 0 ||
        !nexus_v1_floor_texture_bind(scene->dgn, (size_t)scene->dgn_size, dm, dm_size,
            scene->work_ram_high, scene->work_ram_size, scene->work_ram_scene_verified,
            scene->window, scene->nodes, scene->node_count, camera, camera_parent, scene_parent,
            order, capacity, binding)) return 0;
    scene->floor_textures = &binding->render;
    return 1;
}

static uint32_t render_long(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

void nexus_v1_scene_resolve_render_binding(Nexus_V1_TitleSceneRenderInput *scene,
    const uint8_t *dm, size_t dm_size)
{
    Nexus_V1_TitleSceneNode nodes[256];
    uint32_t root, directory;
    if (!scene || scene->live_scene_root || scene->live_scene_directory ||
        !scene->work_ram_scene_verified || !scene->work_ram_high || !scene->nodes ||
        scene->node_count < 2 || scene->node_count > 256) return;
    for (size_t i = 0; i < scene->node_count; ++i) nodes[i] = scene->nodes[i].node;
    if (nexus_v1_title_scene_resolve_live_nodes(nodes, scene->node_count, scene->work_ram_high,
            scene->work_ram_size, scene->work_ram_scene_verified, dm, dm_size,
            scene->level, scene->dgn, scene->dgn_size, &root, &directory)) {
        scene->live_scene_root = root;
        scene->live_scene_directory = directory;
    }
}

static int render_live_grid(const Nexus_V1_TitleSceneRenderInput *in,
    const uint8_t **grid, const uint8_t **ids)
{
    uint32_t level, address, work_size;
    const uint8_t *header;
    if (!in->work_ram_scene_verified || !in->work_ram_high || in->work_ram_size != 0x100000u ||
        !in->dgn || in->dgn_size < 20)
        return 0;
    work_size = render_long(in->dgn + 0x10);
    level = render_long(in->work_ram_high + 0x6457c);
    if (level < 0x06000000u || level > 0x060fffc8u || (level & 3u) ||
        work_size < 32768u || work_size > 0x06100000u - level) return 0;
    header = in->work_ram_high + (level - 0x06000000u);
    address = render_long(header + 0x14);
    if (header[2] != 64 || header[3] != 64 || address < level ||
        address - level > work_size - 32768u || (address & 3u)) return 0;
    *grid = in->work_ram_high + (address - 0x06000000u);
    *ids = header + 8;
    return 1;
}

static int project_live_grid_node(const Nexus_V1_TitleSceneRenderInput *in,
    size_t index, const uint8_t *grid, const uint8_t *ids, int ceiling,
    Nexus_V1_SceneNodeProjectionBuffers *buffers, Nexus_V1_FlatGridProjection *receipt)
{
    const Nexus_V1_TitleSceneTransform *node = &in->nodes[index];
    if (node->node.mesh_source != NEXUS_V1_SCENE_BUILTIN_MESH ||
        node->node.mesh_index != (unsigned)(ceiling ? 2 : 1)) return 0;
    return nexus_v1_grid_project_live(grid, 32768u, ids, ceiling,
        in->window->x, in->window->z, in->window->width, in->window->height,
        in->ground_selector_base, in->grid_flags, node->view, in->direction,
        in->depth_min, in->depth_max, in->scale_x, in->scale_y,
        in->dividend_x, in->dividend_y, buffers, receipt);
}

typedef struct {
    Nexus_V1_HudSceneInput input;
    Nexus_V1_Vdp1YmirCaptureReceipt receipt;
} HudDrawContext;

static int insert_hud_marker(Nexus_V1_SceneVdp1WordSurface *surface, void *context)
{
    HudDrawContext *hud = context;
    return nexus_v1_hud_scene_draw_marker(surface, &hud->input, &hud->receipt);
}

static int include_grid_depths(const Nexus_V1_SceneDrawQueue *queue, size_t first,
    uint32_t mode, int32_t *minimum, int32_t *maximum, int *valid)
{
    /* SH-2 0608f29c selects face depths before bucketing. The bounds
     * consumed at 06089964 cover the submitted scene faces. */
    if (!queue || !queue->faces || first > queue->count) return 0;
    for (size_t i = first; i < queue->count; ++i) {
        const Nexus_V1_SceneQueuedFace *face = &queue->faces[i];
        int32_t selected;
        uint16_t flags = (uint16_t)(((uint16_t)face->face.flags << 8) | face->face.raw_byte_9);
        if (!nexus_v1_scene_depth_select(face->camera_depths, flags, mode, &selected)) return 0;
        if (!*valid || selected < *minimum) *minimum = selected;
        if (!*valid || selected > *maximum) *maximum = selected;
        *valid = 1;
    }
    return 1;
}

static int render_scene(Nexus_V1_Vdp2SceneFrame *frame,
    const Nexus_V1_TitleSceneRenderInput *in, Nexus_V1_TitleSceneRenderWorkspace *ws,
    Nexus_V1_TitleSceneRenderReceipt *title_receipt,
    Nexus_V1_GameplaySceneRenderReceipt *gameplay_receipt,
    const Nexus_V1_HudSceneInput *hud, Nexus_V1_HudSceneReceipt *hud_receipt,
    const Nexus_V1_TitleSceneMenuInput *menu, Nexus_V1_SceneVdp1BatchReceipt *menu_receipt)
{
    Nexus_V1_TitleSceneRenderReceipt result = {0};
    Nexus_V1_Vdp2SceneInput display, shadow_display;
    Nexus_V1_TitleSceneRenderInput shadow_scene;
    Nexus_V1_SceneBankCandidateState shadow_candidates;
    uint8_t shadow_registers[0x120];
    uint32_t live_addresses[256];
    int live_nodes_bound = 0;
    HudDrawContext hud_draw;
    size_t i, floor_cursor = 0, procedural_cursor = 0;
    int32_t grid_near_depth = 0, grid_far_depth = 0;
    int grid_near_valid = 0;
    const uint8_t *live_grid = NULL, *ceiling_ids = NULL;
    int gameplay_lines = in && (in->gameplay_line_registers ||
        in->gameplay_line_stride || in->gameplay_line_count || in->gameplay_lines_verified);
    if (gameplay_lines && (!gameplay_receipt || !in->gameplay_lines_verified ||
        !in->gameplay_line_registers || !in->display)) return 0;
    if (gameplay_lines && hud && (hud->nbg0_rows || hud->nbg0_row_count ||
        hud->nbg0_rows_verified || hud->nbg1_rows || hud->nbg1_row_count ||
        hud->nbg2_lines || hud->nbg2_line_count || hud->line_registers ||
        hud->line_register_stride || hud->line_register_count ||
        hud->line_registers_verified)) return 0;
    /* Gameplay scanline composition verifies fixed sprite and palette
     * registers against the frame state. Independent HUD lanes are unbound. */
    if (in && in->magic_ring && ((hud && (hud->nbg0_rows ||
        hud->nbg0_row_count || hud->nbg0_rows_verified || hud->nbg1_rows ||
        hud->nbg1_row_count || hud->nbg2_lines || hud->nbg2_line_count ||
        hud->line_registers || hud->line_register_stride || hud->line_register_count ||
        hud->line_registers_verified)) || !gameplay_receipt || menu ||
        !in->magic_ring->after_scene_verified || in->magic_ring->selection >= 6u ||
        !in->magic_ring->menu)) return 0;
    if (in && (in->work_ram_high || in->work_ram_size || in->work_ram_scene_verified)) {
        if (!in->display || !in->display->registers ||
            in->display->registers_size < sizeof(shadow_registers)) return 0;
        memcpy(shadow_registers, in->display->registers, sizeof(shadow_registers));
        if (!nexus_v1_vdp2_scene_registers_from_shadow(in->work_ram_high,
                in->work_ram_size, in->work_ram_scene_verified,
                shadow_registers, sizeof(shadow_registers))) return 0;
        shadow_display = *in->display;
        shadow_display.registers = shadow_registers;
        shadow_display.registers_size = sizeof(shadow_registers);
        shadow_scene = *in;
        shadow_scene.display = &shadow_display;
        in = &shadow_scene;
    }
    if (!frame || !in || !ws || (!title_receipt && !gameplay_receipt) ||
        ((hud != NULL || hud_receipt != NULL) && (!hud || !hud_receipt || !gameplay_receipt)) ||
        ((menu != NULL || menu_receipt != NULL) &&
         (!menu || !menu_receipt || !title_receipt || gameplay_receipt)) ||
        !in->nodes || in->node_count < 2 ||
        in->node_count > 256 || !in->window || !in->level || !in->dgn ||
        in->dgn_size <= 0 || !in->source_hash_verified || !in->grid_flags ||
        !in->direction || !in->candidates || !in->bank || !in->packet || !in->raster ||
        !in->display || (!in->display->display && !(menu && menu->source_display_only)) ||
        !in->display->display_state_verified ||
        !ws->projection || !ws->candidates || !ws->queue || ws->queue->count ||
        !ws->surface || !ws->scratch || ws->surface == ws->scratch || !ws->raster ||
        in->display->display == ws->surface || in->display->display == ws->scratch) return 0;
    if (gameplay_receipt && in->floor_textures && in->work_ram_scene_verified) {
        /* Retail gameplay can submit zero-area clipped commands. Retaining
         * them preserves command order for the HUD and VDP1 receipts. */
        if (!in->work_ram_high || in->work_ram_size != 0x100000u ||
            in->bank->first > 0x7ffu || in->bank->count > 0x800u - in->bank->first ||
            0x4be44u + ((size_t)in->bank->first + in->bank->count) * 10u > in->work_ram_size) return 0;
        shadow_candidates = *in->candidates;
        shadow_candidates.retain_clipped = 1;
        shadow_candidates.global_descriptors = in->work_ram_high + 0x4be44u;
        shadow_candidates.global_descriptor_count = (size_t)in->bank->first + in->bank->count;
        shadow_scene = *in;
        shadow_scene.candidates = &shadow_candidates;
        in = &shadow_scene;
    }
    if (in->live_grid_required && !render_live_grid(in, &live_grid, &ceiling_ids)) return 0;
    if (in->live_scene_root || in->live_scene_directory) {
        Nexus_V1_TitleSceneNode nodes[256];
        if (!in->live_scene_root || !in->live_scene_directory || !in->work_ram_scene_verified ||
            !in->work_ram_high || in->work_ram_size != 0x100000u) return 0;
        for (size_t j = 0; j < in->node_count; ++j) nodes[j] = in->nodes[j].node;
        if (!nexus_v1_title_scene_bind_live_nodes(nodes, in->node_count, in->work_ram_high,
                in->work_ram_size, 1, in->live_scene_root, in->live_scene_directory,
                in->level, in->dgn, in->dgn_size, live_addresses, 256)) return 0;
        live_nodes_bound = 1;
        result.live_nodes_bound = 1;
    }
    if (in->floor_textures) {
        const Nexus_V1_FloorTextureRenderInput *f = in->floor_textures;
        Nexus_V1_FloorTextureOrder *expected = NULL;
        size_t expected_count = 0;
        int matches;
        if (!in->live_grid_required || !in->work_ram_scene_verified || !in->window ||
            !f->live.verified || !f->live.dm || !f->live.parent_world || !f->live.camera_view ||
            f->live.ram != in->work_ram_high || f->live.ram_size != in->work_ram_size ||
            f->live.dgn != in->dgn || f->live.dgn_size != (size_t)in->dgn_size ||
            f->node_count != in->node_count || f->count > UINT16_MAX ||
            (f->count && !f->order) || f->window.x != in->window->x ||
            f->window.z != in->window->z || f->window.width != in->window->width ||
            f->window.height != in->window->height || !in->candidates->bank.descriptors ||
            in->candidates->bank.descriptors != in->bank->descriptors ||
            in->candidates->bank.first != in->bank->first ||
            in->candidates->bank.count != in->bank->count) return 0;
        for (size_t j = 0; j < f->count; ++j)
            if (!f->order[j].before_node || f->order[j].before_node >= in->node_count ||
                (j && f->order[j].before_node < f->order[j-1].before_node)) return 0;
        if (f->count) {
            expected = malloc(f->count * sizeof(*expected));
            if (!expected) return 0;
        }
        matches = nexus_v1_floor_texture_schedule_from_work_ram(in->dgn, (size_t)in->dgn_size,
            in->work_ram_high, in->work_ram_size, in->work_ram_scene_verified, in->window,
            in->nodes, in->node_count, expected, f->count, &expected_count) &&
            expected_count == f->count;
        if (matches) for (size_t j = 0; j < expected_count; ++j)
            if (expected[j].record_index != f->order[j].record_index ||
                expected[j].before_node != f->order[j].before_node) { matches = 0; break; }
        free(expected);
        if (!matches) return 0;
        if (f->procedural_count > NEXUS_V1_STRUCTURE1F12_ORDER_CAPACITY ||
            (f->procedural_count && !f->procedural_order)) return 0;
        {
            Nexus_V1_Structure1F12Order procedural[NEXUS_V1_STRUCTURE1F12_ORDER_CAPACITY];
            size_t n = 0;
            if (!nexus_v1_structure1f12_schedule_from_work_ram(in->dgn, (size_t)in->dgn_size,
                    in->work_ram_high, in->work_ram_size, in->work_ram_scene_verified,
                    in->window, in->nodes, in->node_count, procedural,
                    NEXUS_V1_STRUCTURE1F12_ORDER_CAPACITY, &n) || n != f->procedural_count)
                return 0;
            for (size_t j = 0; j < n; ++j)
                if (procedural[j].record_index != f->procedural_order[j].record_index ||
                    procedural[j].before_node != f->procedural_order[j].before_node ||
                    procedural[j].kind != f->procedural_order[j].kind ||
                    procedural[j].before_texture != f->procedural_order[j].before_texture) return 0;
        }
    }
    if ((ws->clear_projection_per_node && ws->clear_projection_per_frame) ||
        (ws->clear_projection_per_frame != 0 && ws->clear_projection_per_frame != 1)) return 0;
    if ((ws->clear_projection_per_node || ws->clear_projection_per_frame) &&
        (!ws->projection->camera || !ws->projection->screen ||
        ws->projection->projected_vertex_capacity > SIZE_MAX / sizeof(*ws->projection->camera) ||
        ws->projection->projected_vertex_capacity > SIZE_MAX / sizeof(*ws->projection->screen)))
        return 0;
    if (ws->clear_projection_per_frame) {
        size_t n = ws->projection->projected_vertex_capacity;
        memset(ws->projection->camera, 0, n * sizeof(*ws->projection->camera));
        memset(ws->projection->screen, 0, n * sizeof(*ws->projection->screen));
    }
    for (i = 0; i < in->node_count; ++i) {
        size_t vertices, faces, count;
        while (in->floor_textures &&
               ((floor_cursor < in->floor_textures->count &&
                 in->floor_textures->order[floor_cursor].before_node == i) ||
                (procedural_cursor < in->floor_textures->procedural_count &&
                 in->floor_textures->procedural_order[procedural_cursor].before_node == i))) {
            Nexus_V1_FloorTextureLiveInput live = in->floor_textures->live;
            size_t first = ws->queue->count;
            int procedural = procedural_cursor < in->floor_textures->procedural_count &&
                in->floor_textures->procedural_order[procedural_cursor].before_node == i &&
                in->floor_textures->procedural_order[procedural_cursor].before_texture <= floor_cursor;
            if (ws->clear_projection_per_node) {
                size_t n = ws->projection->projected_vertex_capacity;
                memset(ws->projection->camera, 0, n * sizeof(*ws->projection->camera));
                memset(ws->projection->screen, 0, n * sizeof(*ws->projection->screen));
            }
            live.record_index = procedural ?
                in->floor_textures->procedural_order[procedural_cursor].record_index :
                in->floor_textures->order[floor_cursor++].record_index;
            live.node_index = (uint32_t)i;
            live.direction = in->direction;
            live.depth_min = in->depth_min; live.depth_max = in->depth_max;
            live.scale_x = in->scale_x; live.scale_y = in->scale_y;
            live.dividend_x = in->dividend_x; live.dividend_y = in->dividend_y;
            live.backfaces_enabled = in->backfaces_enabled;
            live.depth_mode = in->depth_mode; live.near_depth = in->near_depth;
            live.shift = in->depth_shift;
            if (procedural) {
                uint32_t kind = in->floor_textures->procedural_order[procedural_cursor++].kind;
                if (kind == 3u) {
                    Nexus_V1_DgnStructure3MeshEntryReceipt mesh;
                    if (!nexus_v1_structure1f12_mesh_project_live(&live, in->level, ws->projection, &mesh) ||
                        !nexus_v1_scene_bank_candidates(&mesh, ws->projection, in->candidates,
                            ws->candidates, ws->candidate_capacity, &count) ||
                        count != (size_t)mesh.face_count ||
                        !nexus_v1_scene_draw_queue_append(ws->queue, (uint32_t)i,
                            (size_t)mesh.vertex_count, (size_t)mesh.face_count, ws->projection,
                            ws->candidates, in->backfaces_enabled, in->depth_mode, in->near_depth,
                            in->depth_shift)) return 0;
                } else if (!nexus_v1_structure1f12_enqueue_live(&live, ws->projection,
                               in->candidates, ws->queue)) return 0;
            } else if (!nexus_v1_floor_texture_enqueue_live(&live, ws->projection, in->candidates,
                            ws->queue)) return 0;
            if (gameplay_receipt && !include_grid_depths(ws->queue, first,
                    in->depth_mode, &grid_near_depth, &grid_far_depth, &grid_near_valid)) return 0;
            ++result.nodes;
        }
        if (ws->clear_projection_per_node) {
            size_t n = ws->projection->projected_vertex_capacity;
            memset(ws->projection->camera, 0, n * sizeof(*ws->projection->camera));
            memset(ws->projection->screen, 0, n * sizeof(*ws->projection->screen));
        }
        if (i == 0) {
            Nexus_V1_FlatGridProjection ground;
            if (!(live_grid ? project_live_grid_node(in, i, live_grid, ceiling_ids, 0,
                    ws->projection, &ground) : nexus_v1_title_scene_project_ground(&in->nodes[i], in->dgn,
                    (size_t)in->dgn_size, in->window, in->ground_selector_base,
                    in->grid_flags, in->direction, in->depth_min, in->depth_max,
                    in->scale_x, in->scale_y, in->dividend_x, in->dividend_y,
                    ws->projection, &ground)) ||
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
                !(live_grid ? project_live_grid_node(in, i, live_grid, ceiling_ids, 1,
                    ws->projection, &ceiling) : nexus_v1_grid_ceiling_project(in->dgn, (size_t)in->dgn_size,
                    in->window->x, in->window->z, in->window->width, in->window->height,
                    in->ground_selector_base, in->grid_flags, in->nodes[i].view,
                    in->direction, in->depth_min, in->depth_max, in->scale_x,
                    in->scale_y, in->dividend_x, in->dividend_y, ws->projection, &ceiling)))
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
            if (gameplay_receipt && !include_grid_depths(ws->queue, first, in->depth_mode,
                    &grid_near_depth, &grid_far_depth, &grid_near_valid)) return 0;
            for (j = first; j < ws->queue->count; ++j) ws->queue->faces[j].generated_grid = 1;
            ++result.nodes;
            continue;
        } else {
            Nexus_V1_DgnStructure3MeshEntryReceipt mesh;
            int projected;
            if (live_nodes_bound) {
                Nexus_V1_SceneTransform node = {0};
                size_t offset = live_addresses[i] - UINT32_C(0x06000000);
                node.address = live_addresses[i];
                node.mesh_address = render_long(in->work_ram_high + offset + 24);
                memcpy(node.matrix, in->nodes[i].view, sizeof(node.matrix));
                projected = nexus_v1_scene_project_bound_node(&node, in->work_ram_high,
                    in->work_ram_size, UINT32_C(0x06000000), in->live_scene_directory,
                    in->level, in->dgn, in->dgn_size, in->direction, in->depth_min, in->depth_max,
                    in->scale_x, in->scale_y, in->dividend_x, in->dividend_y, ws->projection, &mesh);
            } else {
                projected = nexus_v1_title_scene_project_transformed(&in->nodes[i], in->level,
                    in->dgn, in->dgn_size, in->direction, in->depth_min, in->depth_max,
                    in->scale_x, in->scale_y, in->dividend_x, in->dividend_y, ws->projection, &mesh);
            }
            if (!projected ||
                !nexus_v1_scene_bank_candidates(&mesh, ws->projection, in->candidates,
                    ws->candidates, ws->candidate_capacity, &count)) return 0;
            vertices = (size_t)mesh.vertex_count;
            faces = (size_t)mesh.face_count;
        }
        size_t first = ws->queue->count;
        if (count != faces || !nexus_v1_scene_draw_queue_append(ws->queue, (uint32_t)i,
                vertices, faces, ws->projection, ws->candidates, in->backfaces_enabled,
                in->depth_mode, in->near_depth, in->depth_shift)) return 0;
        if (gameplay_receipt && !include_grid_depths(ws->queue, first, in->depth_mode,
                &grid_near_depth, &grid_far_depth, &grid_near_valid)) return 0;
        ++result.nodes;
    }
    result.queued = ws->queue->count;
    if (menu && menu->source_display_only) {
        memset(ws->surface, 0, sizeof(*ws->surface));
        memset(ws->surface->command_owner, 0xff, sizeof(ws->surface->command_owner));
    } else {
        *ws->surface = *in->display->display;
    }
    if (hud && hud->party_count) {
        size_t first = in->raster->command_index;
        hud_draw.input = *hud;
        if (hud->marker_after_scene) {
            if (first >= NEXUS_V1_VDP1_YMIR_CAPTURE_NO_OWNER ||
                ws->queue->count >= NEXUS_V1_VDP1_YMIR_CAPTURE_NO_OWNER - first) return 0;
            hud_draw.input.marker_command_index = (uint16_t)(first + ws->queue->count);
        }
        if (hud_draw.input.marker_command_index == NEXUS_V1_VDP1_YMIR_CAPTURE_NO_OWNER ||
            hud_draw.input.marker_command_index < first ||
            (size_t)hud_draw.input.marker_command_index - first > ws->queue->count) return 0;
        if (!hud_draw.input.workspace) hud_draw.input.workspace = ws->hud_workspace;
        hud_draw.input.scene = in->display;
        if (!nexus_v1_scene_vdp1_rasterize_queue_insert(ws->surface, ws->scratch,
                in->dgn, in->dgn_size, in->source_hash_verified, in->bank, ws->queue, 0,
                in->ground_selector_base, in->descending_buckets, in->packet, in->shading,
                in->raster, ws->raster, (size_t)hud_draw.input.marker_command_index - first,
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
        if (menu->source_display_only) {
            size_t pixel;
            for (pixel = 0; pixel < NEXUS_FB_W * NEXUS_FB_H; ++pixel) {
                uint16_t word = ws->surface->words[pixel];
                unsigned index = word & 0x03ffU;
                size_t i;
                if (!word || (word & 0x8000U) || index < 256U) continue;
                for (i = 0; i < menu->count; ++i) {
                    const uint8_t *d = menu->descriptors + i * 10U;
                    unsigned colour = ((unsigned)d[6] << 8U) | d[7];
                    if ((colour & 0x03f0U) == (index & 0x03f0U)) break;
                }
                if (i == menu->count) return 0;
            }
        }
    }
    if (in->magic_ring) {
        const Nexus_V1_MagicRingOverlay *ring = in->magic_ring;
        size_t first = (size_t)in->raster->command_index + ws->queue->count;
        uint16_t palette[256];
        if (hud && hud->party_count) ++first;
        if (first > UINT16_MAX - 10u) return 0;
        if (ws->magic_ring_cache) {
            if (!nexus_v1_magic_ring_render_cached(ws->magic_ring_cache, ws->surface,
                    ws->scratch, ring, display.cram, display.cram_size, display.registers,
                    display.registers_size, (uint16_t)first)) return 0;
        } else {
            for (unsigned slot = 0; slot < 8u; ++slot)
                if (!nexus_v1_magic_ring_surface_palette(ring->menu, ring->menu_size, slot,
                        display.cram, display.cram_size, display.registers,
                        display.registers_size, palette, 256)) return 0;
            if (!nexus_v1_magic_ring_compose_at(ws->surface, ws->scratch, ring->menu,
                    ring->menu_size, ring->selection, (uint16_t)first)) return 0;
        }
    }
    if (gameplay_receipt) {
        Nexus_V1_GameplaySceneRenderReceipt gameplay;
        if (hud) {
            Nexus_V1_HudSceneInput bound = *hud;
            Nexus_V1_HudSceneReceipt composed;
            if (!bound.workspace) bound.workspace = ws->hud_workspace;
            bound.scene = &display;
            if (gameplay_lines) {
                bound.line_registers = in->gameplay_line_registers;
                bound.line_register_stride = in->gameplay_line_stride;
                bound.line_register_count = in->gameplay_line_count;
                bound.line_registers_verified = in->gameplay_lines_verified;
            }
            if (in->magic_ring) {
                if (!nexus_v1_hud_scene_compose_magic(frame, &bound,
                        bound.party_count ? &hud_draw.receipt : NULL,
                        in->magic_ring->menu, in->magic_ring->menu_size, &composed)) return 0;
            } else if (bound.party_count) {
                if (!nexus_v1_hud_scene_compose_after_marker(frame, &bound,
                        &hud_draw.receipt, &composed)) return 0;
            } else if (!nexus_v1_hud_scene_compose(frame, &bound, &composed)) return 0;
            gameplay.composition = composed.composition;
            *hud_receipt = composed;
        } else if (gameplay_lines) {
            typedef struct {
                Nexus_V1_Vdp2YmirNbg0RowState nbg0[NEXUS_FB_H], nbg1[NEXUS_FB_H];
                Nexus_V1_Vdp2Nbg2LineState nbg2[NEXUS_FB_H];
            } Lines;
            Lines *lines = malloc(sizeof(*lines));
            int ok = lines && nexus_v1_vdp2_scene_build_gameplay_scanlines(
                lines->nbg0, lines->nbg1, lines->nbg2, NEXUS_FB_H,
                display.registers, display.registers_size, in->gameplay_line_registers,
                in->gameplay_line_stride, in->gameplay_line_count) &&
                nexus_v1_vdp2_scene_compose_gameplay_scanlines(frame, &display,
                    lines->nbg0, NEXUS_FB_H, lines->nbg1, NEXUS_FB_H,
                    lines->nbg2, NEXUS_FB_H, 1, &gameplay.composition);
            free(lines);
            if (!ok) return 0;
        } else if (!nexus_v1_vdp2_scene_compose_gameplay(frame, &display,
                                                          &gameplay.composition)) return 0;
        gameplay.nodes = result.nodes;
        gameplay.queued = result.queued;
        gameplay.grid_near_depth = grid_near_depth;
        gameplay.grid_far_depth = grid_far_depth;
        gameplay.grid_near_valid = grid_near_valid;
        gameplay.draws = result.draws;
        gameplay.live_nodes_bound = result.live_nodes_bound;
        *gameplay_receipt = gameplay;
    } else {
        if (display.registers && display.registers_size >= 0x22U &&
            display.registers[0x20] == 0 && display.registers[0x21] <= 7 &&
            display.registers[0x21] != 1) {
            if (!nexus_v1_vdp2_scene_compose_title_nbg1(frame, &display,
                    &result.composition)) return 0;
        } else if (!nexus_v1_vdp2_scene_compose_title(frame, &display,
                       &result.composition)) {
            /* The priority stack also supports valid title profiles whose
             * sprite registers or back screen differ from the fast path. */
            if (!display.registers || display.registers_size < 0x22U ||
                display.registers[0x20] || display.registers[0x21] != 1U ||
                !nexus_v1_vdp2_scene_compose_title_nbg1(frame, &display,
                    &result.composition)) return 0;
        }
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
    Nexus_V1_TitleSceneMenuInput bound_menu;
    Nexus_V1_TitleMenuPublicationSnapshot published;
    uint8_t descriptors[NEXUS_V1_TITLE_MENU_SPRITE_COUNT * 10U];
    uint8_t registers[0x120U] = {0};
    uint8_t *memory = NULL;
    int ok;
    if (!menu || !receipt || (menu->source_nbg0 != 0 && menu->source_nbg0 != 1) ||
        (menu->source_menu_palettes != 0 && menu->source_menu_palettes != 1) ||
        (menu->source_display_only != 0 && menu->source_display_only != 1) ||
        ((menu->title_cg != NULL || menu->title_cg_size != 0) &&
            (!menu->source_display_only || !menu->title_cg || !menu->title_cg_size)) ||
        (menu->source_display_only && (!menu->source_nbg0 || !menu->source_menu_palettes ||
            !menu->back_table_dm || !input || !input->work_ram_high ||
            !input->work_ram_scene_verified)) ||
        (menu->publication && (!menu->source_display_only || menu->layout || menu->count ||
            menu->descriptors || menu->descriptor_size || menu->descriptors_verified)) ||
        ((!menu->source_nbg0) && (menu->back_table_dm || menu->back_table_dm_size))) return 0;
    if (menu->source_display_only) {
        /* An enabled tile layer must have source-owned map bytes. */
        if (input->work_ram_high && input->work_ram_size == 0x100000U &&
            (input->work_ram_high[0x95299] & 2U) && !menu->source_nbg1_map)
            return 0;
        if (input->work_ram_high && input->work_ram_size == 0x100000U &&
            (input->work_ram_high[0x95299] & 4U) && !menu->source_nbg2_map)
            return 0;
        bound_menu = *menu;
        if (menu->publication) {
            if (!nexus_v1_title_menu_publication_display(menu->publication, &published)) return 0;
            bound_menu.layout = published.layout;
            bound_menu.count = NEXUS_V1_TITLE_MENU_SPRITE_COUNT;
            memcpy(descriptors, published.descriptors, sizeof(descriptors));
        } else if (!nexus_v1_title_menu_descriptors_from_work_ram(menu->layout, menu->count,
                input->work_ram_high, input->work_ram_size, input->work_ram_scene_verified,
                descriptors, sizeof(descriptors))) return 0;
        bound_menu.descriptors = descriptors;
        bound_menu.descriptor_size = sizeof(descriptors);
        bound_menu.descriptors_verified = 1;
        menu = &bound_menu;
    }
    if (menu->source_nbg0 || menu->source_menu_palettes) {
        size_t i, j;
        if (!input || !input->display) return 0;
        scene = *input;
        display = *input->display;
        if (!menu->source_display_only && (!display.vram || !display.cram ||
            display.vram_size != 0x80000U || display.cram_size != 0x1000U)) return 0;
        memory = menu->source_display_only ? calloc(1, 0x81000U) : malloc(0x81000U);
        if (!memory) return 0;
        if (menu->source_display_only) {
            display.registers = registers;
            display.registers_size = sizeof(registers);
            display.vram_size = 0x80000U;
            display.cram_size = 0x1000U;
            /* Establish the retail initial VRAM state before applying the
             * session's retained bitmap, maps and sprite palettes. */
            if (!nexus_v1_title_maps_initialize(menu->back_table_dm,
                    menu->back_table_dm_size, input->work_ram_high,
                    input->work_ram_size, input->work_ram_scene_verified,
                    memory, 0x80000U)) {
                free(memory);
                return 0;
            }
        } else {
            memcpy(memory, display.vram, 0x80000U);
            memcpy(memory + 0x80000U, display.cram, 0x1000U);
        }
        if (menu->source_nbg0_bitmap &&
            (!menu->source_nbg0 || menu->source_nbg0_bitmap_size !=
                NEXUS_V1_TITLE_NBG0_BITMAP_BYTES)) {
            free(memory);
            return 0;
        }
        if (menu->source_nbg0_bitmap)
            memcpy(memory, menu->source_nbg0_bitmap, NEXUS_V1_TITLE_NBG0_BITMAP_BYTES);
        if ((menu->title_cg &&
             !nexus_v1_title_cg_upload(menu->title_cg, menu->title_cg_size, memory, 0x80000U)) ||
            (menu->source_nbg0 &&
            ((!menu->source_nbg0_bitmap &&
              !nexus_v1_title_nbg0_build_bitmap(menu->title_bin, menu->title_size,
                    memory, 0x80000U)) ||
            !nexus_v1_title_nbg0_build_palette(menu->title_bin, menu->title_size,
                    memory + 0x80000U, 0x1000U))) ||
            ((menu->back_table_dm || menu->back_table_dm_size) &&
             !nexus_v1_title_build_back_table(menu->back_table_dm, menu->back_table_dm_size,
                    memory, 0x80000U))) {
            free(memory);
            return 0;
        }
        if (menu->source_menu_palettes) {
            if (!menu->layout || menu->count != NEXUS_V1_TITLE_MENU_SPRITE_COUNT ||
                !menu->descriptors || menu->descriptor_size < menu->count * 10U) {
                free(memory);
                return 0;
            }
            for (i = 0; i < menu->count; ++i) {
                const uint8_t *descriptor = menu->descriptors + i * 10U;
                Nexus_V1_TitleMenuSource source;
                unsigned colour = ((unsigned)descriptor[6] << 8U) | descriptor[7];
                size_t destination = (size_t)(colour & 0x03f0U) * 2U;
                if ((menu->source_nbg0 && destination < NEXUS_V1_TITLE_NBG0_PALETTE_BYTES) ||
                    !nexus_v1_title_menu_sprite_source(menu->layout[i].sprite_id, &source) ||
                    !nexus_v1_title_menu_upload_palette(menu->layout[i].sprite_id, descriptor,
                        10U, menu->descriptors_verified, menu->title_bin, menu->title_size,
                        memory + 0x80000U, 0x1000U)) {
                    free(memory);
                    return 0;
                }
                for (j = 0; j < i; ++j) {
                    const uint8_t *prior = menu->descriptors + j * 10U;
                    unsigned prior_colour = ((unsigned)prior[6] << 8U) | prior[7];
                    Nexus_V1_TitleMenuSource prior_source;
                    if ((colour & 0x03f0U) == (prior_colour & 0x03f0U) &&
                        (!nexus_v1_title_menu_sprite_source(menu->layout[j].sprite_id, &prior_source) ||
                         memcmp(menu->title_bin + source.palette_offset,
                                menu->title_bin + prior_source.palette_offset, 32U))) {
                        free(memory);
                        return 0;
                    }
                }
            }
        }
        if (menu->source_nbg1_map) {
            if (menu->source_nbg1_map_size != NEXUS_V1_TITLE_NBG1_MAP_BYTES) {
                free(memory);
                return 0;
            }
            memset(memory + 0x20000U, 0, 64);
            memcpy(memory + 0x5c000U, menu->source_nbg1_map, NEXUS_V1_TITLE_NBG1_MAP_BYTES);
        } else if (menu->source_nbg1_map_size) {
            free(memory);
            return 0;
        }
        if (menu->source_nbg2_map) {
            if (menu->source_nbg2_map_size != NEXUS_V1_TITLE_NBG2_MAP_BYTES) {
                free(memory);
                return 0;
            }
            memset(memory + 0x64000U, 0, 64);
            memcpy(memory + 0x60000U, menu->source_nbg2_map, NEXUS_V1_TITLE_NBG2_MAP_BYTES);
        } else if (menu->source_nbg2_map_size) {
            free(memory);
            return 0;
        }
        display.vram = memory;
        display.cram = memory + 0x80000U;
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
    Nexus_V1_TitleSceneMenuInput bound_menu;
    Nexus_V1_TitleMenuLayoutSprite live_layout[NEXUS_V1_TITLE_MENU_SPRITE_COUNT];
    size_t count = 0;
    if (!frame || !scene_template || !scene_template->dgn || scene_template->dgn_size <= 0 ||
        !workspace || !previous_camera ||
        !entity_position || !entity_angles || !transforms || !camera ||
        !window || (!receipt && !menu_receipt) || ((menu != NULL) != (menu_receipt != NULL)) ||
        !workspace->queue || workspace->queue->count)
        return 0;
    scene = *scene_template;
    if (scene.live_grid_required ?
        !nexus_v1_scene_live_transforms_from_work_ram(scene.dgn, (size_t)scene.dgn_size,
            scene.work_ram_high, scene.work_ram_size, scene.work_ram_scene_verified, 5,
            previous_camera, entity_position, entity_angles, height_offset,
            vertical_step, dm, dm_size, camera_parent, scene_parent,
            &next_camera, &next_window, transforms, transform_capacity, &count) :
        !nexus_v1_title_scene_live_transforms(scene.dgn, (size_t)scene.dgn_size,
            previous_camera, entity_position, entity_angles, height_offset,
            vertical_step, dm, dm_size, camera_parent, scene_parent,
            &next_camera, &next_window, transforms, transform_capacity, &count))
        return 0;
    scene.nodes = transforms;
    scene.node_count = count;
    nexus_v1_scene_resolve_render_binding(&scene, dm, dm_size);
    scene.window = &next_window;
    if (menu) {
        if (menu->source_display_only && !menu->layout && !menu->publication) {
            if (!nexus_v1_title_menu_layout_from_work_ram(dm, dm_size,
                    scene.work_ram_high, scene.work_ram_size, scene.work_ram_scene_verified,
                    live_layout, NEXUS_V1_TITLE_MENU_SPRITE_COUNT)) return 0;
            bound_menu = *menu;
            bound_menu.layout = live_layout;
            bound_menu.count = NEXUS_V1_TITLE_MENU_SPRITE_COUNT;
            menu = &bound_menu;
        }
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
    Nexus_V1_FloorTextureBinding floor_binding;
    Nexus_V1_FloorTextureOrder floor_order[NEXUS_V1_FLOOR_TEXTURE_ORDER_CAPACITY];
    size_t count = 0;
    if (!frame || !scene_template || !scene_template->dgn ||
        scene_template->dgn_size <= 0 || !workspace || !workspace->queue ||
        workspace->queue->count || !transforms || !camera || !window || !receipt)
        return 0;
    scene = *scene_template;
    if (scene.live_grid_required ?
        !nexus_v1_scene_live_transforms_from_work_ram(scene.dgn, (size_t)scene.dgn_size,
            scene.work_ram_high, scene.work_ram_size, scene.work_ram_scene_verified,
            radius, previous_camera, position, angles, height_offset, vertical_step,
            dm, dm_size, camera_parent, scene_parent, &next_camera, &next_window,
            transforms, capacity, &count) :
        !nexus_v1_scene_live_transforms(scene.dgn, (size_t)scene.dgn_size,
            radius, previous_camera, position, angles, height_offset, vertical_step,
            dm, dm_size, camera_parent, scene_parent, &next_camera, &next_window,
            transforms, capacity, &count))
        return 0;
    scene.nodes = transforms;
    scene.node_count = count;
    scene.window = &next_window;
    nexus_v1_scene_resolve_render_binding(&scene, dm, dm_size);
    if (!nexus_v1_title_scene_bind_floor_textures(&scene, dm, dm_size, &next_camera,
            camera_parent, scene_parent, floor_order, NEXUS_V1_FLOOR_TEXTURE_ORDER_CAPACITY,
            &floor_binding)) return 0;
    if (!nexus_v1_gameplay_scene_render(frame, &scene, workspace, receipt)) return 0;
    *camera = next_camera;
    *window = next_window;
    return 1;
}
