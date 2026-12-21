#ifndef NEXUS_V1_TITLE_SCENE_RENDER_H
#define NEXUS_V1_TITLE_SCENE_RENDER_H

#include "nexus_v1_title_scene_project.h"
#include "nexus_v1_scene_bank_candidates.h"
#include "nexus_v1_vdp2_scene_compositor.h"
#include "nexus_v1_hud_scene.h"
#include "nexus_v1_title_vdp1_bank.h"
#include "nexus_v1_title_menu_publication.h"
#include "nexus_v1_magic_surface.h"
#include "nexus_v1_floor_texture_project.h"

typedef struct {
    const Nexus_V1_TitleSceneTransform *nodes;
    size_t node_count;
    const Nexus_V1_SceneWindow *window;
    const Nexus_V1_Level *level;
    const uint8_t *dgn;
    int dgn_size, source_hash_verified;
    uint16_t ground_selector_base;
    const uint16_t *grid_flags;
    const int32_t *direction;
    int32_t depth_min, depth_max, scale_x, scale_y, dividend_x, dividend_y;
    const Nexus_V1_SceneBankCandidateState *candidates;
    int backfaces_enabled;
    uint32_t depth_mode;
    int32_t near_depth, depth_shift, depth_shift_base;
    const Nexus_V1_SceneVdp1Bank *bank;
    const Nexus_V1_SceneVdp1PacketState *packet;
    const Nexus_V1_SceneShadeState *shading;
    const Nexus_V1_SceneVdp1RasterState *raster;
    const Nexus_V1_Vdp2SceneInput *display;
    int descending_buckets;
    /* Optional active-scene work RAM for the VDP2 register shadows. */
    const uint8_t *work_ram_high;
    size_t work_ram_size;
    int work_ram_scene_verified;
    /* Optional verified line-start snapshots for gameplay, including HUD.
     * HUD-specific row or line inputs must be empty when these are supplied. */
    const uint8_t *gameplay_line_registers;
    size_t gameplay_line_stride, gameplay_line_count;
    int gameplay_lines_verified;
    /* Optional retail Magic ring submitted after the scene and HUD marker.
     * The caller establishes this order and keeps the source alive. */
    const Nexus_V1_MagicRingOverlay *magic_ring;
    /* Bind terrain projection to the current level in work RAM. */
    int live_grid_required;
    /* Optional verified live floor texture order and scene parent. */
    const Nexus_V1_FloorTextureRenderInput *floor_textures;
    /* Resolve the supported retail floor root for each live gameplay frame. */
    int bind_live_floor_textures;
    /* Optional live traversal binding. Both addresses must refer to the same
     * verified work-RAM image. The complete graph is checked before drawing. */
    uint32_t live_scene_root, live_scene_directory;
} Nexus_V1_TitleSceneRenderInput;

/* Enable live mesh projection when the generated graph matches the
 * authenticated program root and loaded level directory. Leave explicit
 * bindings and unmatched graphs unchanged. */
void nexus_v1_scene_resolve_render_binding(Nexus_V1_TitleSceneRenderInput *scene,
    const uint8_t *dm, size_t dm_size);

#define NEXUS_V1_FLOOR_TEXTURE_ORDER_CAPACITY 256u

/* Prepare an automatic binding after constructing the live graph. The scene
 * and binding must remain in scope through rendering. */
int nexus_v1_title_scene_bind_floor_textures(Nexus_V1_TitleSceneRenderInput *scene,
    const uint8_t *dm, size_t dm_size, const Nexus_V1_SceneCamera *camera,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_FloorTextureOrder *order, size_t capacity, Nexus_V1_FloorTextureBinding *binding);

typedef struct {
    Nexus_V1_SceneNodeProjectionBuffers *projection;
    Nexus_V1_SceneFaceCandidate *candidates;
    size_t candidate_capacity;
    /* Set only when the caller's projection workspace starts each node clear. */
    int clear_projection_per_node;
    Nexus_V1_SceneDrawQueue *queue;
    Nexus_V1_SceneVdp1WordSurface *surface, *scratch;
    Nexus_V1_SceneVdp1RasterWorkspace *raster;
    Nexus_V1_HudSceneWorkspace *hud_workspace;
    /* Clear camera and screen once per frame, retaining partial writes
     * between nodes. Mutually exclusive with clear_projection_per_node. */
    int clear_projection_per_frame;
    /* Optional owned cache for repeated Magic ring frames. */
    Nexus_V1_MagicRingRenderCache *magic_ring_cache;
} Nexus_V1_TitleSceneRenderWorkspace;

typedef struct {
    size_t nodes, queued;
    Nexus_V1_SceneVdp1BatchReceipt draws;
    Nexus_V1_Vdp2SceneReceipt composition;
    int live_nodes_bound;
} Nexus_V1_TitleSceneRenderReceipt;

/* Render a supported source title graph with explicitly bound scene state.
 * The queue must be initialized and empty. Workspace may change on failure.
 * Frame and receipt change only on success. Live scene admission, ordering
 * and display ownership must be established by the caller. */
int nexus_v1_title_scene_render(Nexus_V1_Vdp2SceneFrame *frame,
    const Nexus_V1_TitleSceneRenderInput *input,
    Nexus_V1_TitleSceneRenderWorkspace *workspace,
    Nexus_V1_TitleSceneRenderReceipt *receipt);

typedef struct {
    const Nexus_V1_TitleMenuLayoutSprite *layout;
    size_t count;
    const uint8_t *descriptors;
    size_t descriptor_size;
    int descriptors_verified;
    const uint8_t *title_bin;
    size_t title_size;
    const Nexus_V1_SceneVdp1RasterState *raster;
    /* Optional Saturn bus-order VRAM containing the uploaded menu sprites. */
    const uint8_t *vram_bus;
    size_t vram_size;
    /* Rebuild NBG0 and its first CRAM bank from the Japanese TITLE.BIN.
     * Other display memory and registers remain caller-bound. */
    int source_nbg0;
    /* Optional Japanese DM.BIN for the initialized back-screen table. */
    const uint8_t *back_table_dm;
    size_t back_table_dm_size;
    /* Rebuild the active menu sprites' CRAM banks from TITLE.BIN. */
    int source_menu_palettes;
    /* Build the bounded title display from source and scene shadows.
     * Unowned indexed sprite colours are rejected. */
    int source_display_only;
    /* Optional verified TITLE.CG upload when reconstructing display memory. */
    const uint8_t *title_cg;
    size_t title_cg_size;
    /* Optional published menu state. In source-only mode this replaces the
     * live layout and descriptors. Leave those fields and count zero. */
    const Nexus_V1_TitleMenuPublication *publication;
    /* Optional owned NBG0 bitmap state. The caller establishes its source
     * transfers and lifetime. Without it the verified endpoint is rebuilt. */
    const uint8_t *source_nbg0_bitmap;
    size_t source_nbg0_bitmap_size;
    /* Optional state-three NBG1 map, stored in Saturn bus byte order.
     * Its initialization also clears the 64-byte area at VRAM 0x20000. */
    const uint8_t *source_nbg1_map;
    size_t source_nbg1_map_size;
    /* NBG2 name table in Saturn bus byte order. */
    const uint8_t *source_nbg2_map;
    size_t source_nbg2_map_size;
} Nexus_V1_TitleSceneMenuInput;

typedef struct {
    Nexus_V1_TitleSceneRenderReceipt scene;
    Nexus_V1_SceneVdp1BatchReceipt menu;
} Nexus_V1_TitleSceneMenuReceipt;

/* Draw the source menu after the scene and before VDP2 composition.
 * The caller must establish the live descriptor, layout and display join.
 * Frame and receipt change only on success. Workspace may change on failure. */
int nexus_v1_title_scene_render_menu(Nexus_V1_Vdp2SceneFrame *frame,
    const Nexus_V1_TitleSceneRenderInput *input,
    Nexus_V1_TitleSceneRenderWorkspace *workspace,
    const Nexus_V1_TitleSceneMenuInput *menu,
    Nexus_V1_TitleSceneMenuReceipt *receipt);

typedef struct {
    size_t nodes, queued;
    /* Selected depth bounds of submitted scene faces. */
    int32_t grid_near_depth;
    int32_t grid_far_depth;
    int grid_near_valid;
    Nexus_V1_SceneVdp1BatchReceipt draws;
    Nexus_V1_Vdp2SceneGameplayReceipt composition;
    int live_nodes_bound;
} Nexus_V1_GameplaySceneRenderReceipt;

/* Render a source-bound scene using the gameplay VDP2 profile. The caller
 * supplies the live graph, matching hardware state and source ownership.
 * The graph generates ground and ceiling faces from source grid cells.
 * Frame and receipt change only on success. Workspace may change on failure. */
int nexus_v1_gameplay_scene_render(Nexus_V1_Vdp2SceneFrame *frame,
    const Nexus_V1_TitleSceneRenderInput *input,
    Nexus_V1_TitleSceneRenderWorkspace *workspace,
    Nexus_V1_GameplaySceneRenderReceipt *receipt);

/* Render the source scene and compose the source HUD in the same frame.
 * The HUD's scene pointer is replaced with the rendered VDP1 surface.
 * The caller supplies the remaining HUD state and memory reservations.
 * Frame and receipts change only on success. */
int nexus_v1_gameplay_scene_render_hud(Nexus_V1_Vdp2SceneFrame *frame,
    const Nexus_V1_TitleSceneRenderInput *input,
    Nexus_V1_TitleSceneRenderWorkspace *workspace,
    const Nexus_V1_HudSceneInput *hud,
    Nexus_V1_GameplaySceneRenderReceipt *receipt,
    Nexus_V1_HudSceneReceipt *hud_receipt);

/* Select the source graph and camera from the same entity pose, then
 * render with the gameplay compositor. The caller supplies the verified
 * radius, hardware state and source ownership. Camera, window, frame and
 * receipt change only on success. Scratch storage may change on failure. */
int nexus_v1_live_gameplay_scene_render(Nexus_V1_Vdp2SceneFrame *frame,
    const Nexus_V1_TitleSceneRenderInput *scene_template,
    Nexus_V1_TitleSceneRenderWorkspace *workspace, uint32_t radius,
    const Nexus_V1_SceneCamera *previous_camera,
    const int32_t entity_position[3], const uint16_t entity_angles[3],
    int32_t height_offset, int16_t vertical_step,
    const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_TitleSceneTransform *transforms, size_t transform_capacity,
    Nexus_V1_SceneCamera *camera, Nexus_V1_SceneWindow *window,
    Nexus_V1_GameplaySceneRenderReceipt *receipt);

/* Select and render the supported title scene from an entity pose. The
 * template supplies source and hardware state. Its nodes and window are
 * replaced by the pose-derived values. Scratch buffers may change on failure.
 * The camera and window outputs change only on success. */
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
    Nexus_V1_TitleSceneRenderReceipt *receipt);

/* Select the live pose-derived title graph and insert the source menu.
 * Camera, window, frame and receipt change only on success. */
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
    const Nexus_V1_TitleSceneMenuInput *menu, Nexus_V1_TitleSceneMenuReceipt *receipt);

#endif
