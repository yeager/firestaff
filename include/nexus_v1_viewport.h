
#ifndef NEXUS_V1_VIEWPORT_H
#define NEXUS_V1_VIEWPORT_H

#include "nexus_v1_rasterizer.h"
#include "nexus_v1_dungeon.h"
#include "nexus_v1_engine.h"
#include "nexus_v1_game_scene.h"
#include "nexus_v1_scene_light.h"
#include "nexus_v1_vdp1_capture_compositor.h"
#include "nexus_v1_vdp2_capture_compositor.h"
#include "nexus_v1_vdp2_tilemap_capture_compositor.h"
#include "nexus_v1_stabg_capture_compositor.h"

/* Render the 3D dungeon viewport from party position.
 * View distance: 4 squares ahead (like DM1 D0-D3).
 * Renders walls, floor, ceiling, and creatures in view. */

#define NEXUS_VIEW_DISTANCE 4

typedef enum {
    NEXUS_VIEWPORT_SCENE_UNBOUND,
    NEXUS_VIEWPORT_SCENE_WAITING,
    NEXUS_VIEWPORT_SCENE_RETIRED,
    NEXUS_VIEWPORT_SCENE_LEVEL_UNVERIFIED,
    NEXUS_VIEWPORT_SCENE_DM_UNAVAILABLE,
    NEXUS_VIEWPORT_SCENE_LIGHT_INVALID,
    NEXUS_VIEWPORT_SCENE_PARTY_INVALID,
    NEXUS_VIEWPORT_SCENE_QUEUE_INVALID,
    NEXUS_VIEWPORT_SCENE_RENDER_REJECTED,
    NEXUS_VIEWPORT_SCENE_READY,
    NEXUS_VIEWPORT_SCENE_SOURCE_REQUIRED
} Nexus_V1_ViewportSceneStatus;

typedef struct {
    int attempted;
    int ready;
    int used_real_dgn_route;
    int blocked;
    int fallback_visuals_permitted;
    int no_draw_structure2_source;
    int no_draw_structure1f_semantics;
    /* A complete source-bound Structure3 scene supersedes the older
     * Structure1B/MNS raster path until original Saturn material and VDP1
     * semantics are independently captured. */
    int no_draw_structure3_source_scene;
    int structure3_mesh_rendered;
    int structure3_mesh_face_count;
    int structure3_mesh_textured_face_count;
    int structure3_mesh_flat_color_face_count;
    int structure3_mesh_animated_static_fallback_face_count;
    int active_level_source_consumed;
    Nexus_V1_DgnActiveLevelRendererSourceReceipt active_level_source;
    int structure3_source_packet_consumed;
    int structure3_source_geometry_bound;
    int structure3_source_no_draw;
    int structure3_runtime_vdp1_command_framed;
    int structure3_runtime_vdp1_texture_format_framed;
    int structure3_runtime_vdp1_coordinate_words_framed;
    int structure3_runtime_vdp1_vram_window_bound;
    Nexus_V1_DgnStructure3Vdp1VramWindowReceipt
        structure3_runtime_vdp1_vram_window;
    int structure3_runtime_vdp1_command_vram_bound;
    Nexus_V1_DgnStructure3Vdp1CommandVramReceipt
        structure3_runtime_vdp1_command_vram;
    Nexus_V1_DgnStructure3Vdp1CommandFramingReceipt
        structure3_runtime_vdp1_command;
    /* A package-owned Structure3 face/vertex/normal packet may be consumed
     * before any external Saturn capture exists. It is a no-draw source
     * staging lane, separate from the opaque capture packet above. */
    int structure3_package_geometry_consumed;
    int structure3_package_geometry_bound;
    int structure3_package_geometry_no_draw;
    int structure3_package_geometry_scene_consumed;
    Nexus_V1_DgnStructure3PackageGeometrySceneReceipt
        structure3_package_geometry_scene;
    int structure3_animated_material_scene_consumed;
    Nexus_V1_DgnStructure3AnimatedMaterialSceneReceipt
        structure3_animated_material_scene;
    int structure3_animated_material_image_scene_consumed;
    Nexus_V1_DgnStructure3AnimatedMaterialImageSceneReceipt
        structure3_animated_material_image_scene;
    int structure3_untextured_face_scene_consumed;
    Nexus_V1_DgnStructure3UntexturedFaceSceneReceipt
        structure3_untextured_face_scene;
    int structure3_complete_source_scene_consumed;
    Nexus_V1_DgnStructure3CompleteSourceSceneReceipt
        structure3_complete_source_scene;
    int structure1f_source_scene_consumed;
    Nexus_V1_DgnStructure1FSourceSceneReceipt structure1f_source_scene;
    int structure1f2_face_adjacency_transform_consumed;
    Nexus_V1_DgnStructure1F2FaceAdjacencyTransformReceipt
        structure1f2_face_adjacency_transform;
    int m11_direct_lev_dungeon_no_draw_consumed;
    Nexus_V1_DgnM11DirectLevNoDrawReceipt m11_direct_lev_dungeon_no_draw;
    int structure1c_source_scene_consumed;
    Nexus_V1_DgnStructure1CSourceSceneReceipt structure1c_source_scene;
    int structure2_payload_anchor_scene_consumed;
    Nexus_V1_DgnStructure2PayloadAnchorSceneReceipt
        structure2_payload_anchor_scene;
    int party_x;
    int party_y;
    int party_dir;
    int command_count;
    int floor_count;
    int ceiling_count;
    int wall_count;
    int missing_material_count;
    int first_missing_material_id;
    Nexus_V1_DgnRenderCommandKind first_missing_material_kind;
    int material_surface_count;
    int floor_material_surface_count;
    int ceiling_material_surface_count;
    int wall_material_surface_count;
    int static_mns_material_surface_count;
    int static_mns_floor_material_surface_count;
    int bpk_material_surface_count;
    int bpk_floor_material_surface_count;
    int bpk_ceiling_material_surface_count;
    int bpk_wall_material_surface_count;
    int rasterized_command_count;
    int palette_synced;
    int written_pixels;
    int captured_frame_ready;
    uint32_t frame_hash;
} Nexus_V1_DgnViewportRenderReceipt;

typedef enum {
    NEXUS_V1_DGN_HOST_ROUTE_MISSING = 0,
    NEXUS_V1_DGN_HOST_ROUTE_READY_RENDERED_MESH = 1,
    NEXUS_V1_DGN_HOST_ROUTE_BLOCKED_HANDOFF = 2,
    NEXUS_V1_DGN_HOST_ROUTE_BLOCKED_VIEWPORT_NOT_RENDERED = 3,
    NEXUS_V1_DGN_HOST_ROUTE_BLOCKED_MATERIALS = 4,
    NEXUS_V1_DGN_HOST_ROUTE_BLOCKED_RASTER = 5,
    NEXUS_V1_DGN_HOST_ROUTE_BLOCKED_STRUCTURE2_SOURCE = 6,
    NEXUS_V1_DGN_HOST_ROUTE_BLOCKED_STRUCTURE1F_SEMANTICS = 7,
    NEXUS_V1_DGN_HOST_ROUTE_BLOCKED_STRUCTURE3_SOURCE_SCENE = 8
} Nexus_V1_DgnViewportHostRouteStatus;

typedef struct {
    Nexus_V1_DgnViewportHostRouteStatus status;
    Nexus_V1_DgnRendererHandoffStatus handoff_status;
    int package_consumed;
    int host_route_consumed;
    int can_present_runtime_dgn;
    int blocks_runtime_dgn;
    int fallback_visuals_permitted;
    int no_draw_structure2_source;
    int no_draw_structure1f_semantics;
    int no_draw_structure3_source_scene;
    int active_level_source_consumed;
    Nexus_V1_DgnActiveLevelRendererSourceReceipt active_level_source;
    int level;
    int party_x;
    int party_y;
    int party_dir;
    int command_count;
    int floor_count;
    int ceiling_count;
    int wall_count;
    int material_surface_count;
    int static_mns_material_surface_count;
    int static_mns_floor_material_surface_count;
    int bpk_material_surface_count;
    int bpk_floor_material_surface_count;
    int bpk_ceiling_material_surface_count;
    int bpk_wall_material_surface_count;
    int rasterized_command_count;
    int written_pixels;
    int palette_synced;
    int captured_frame_ready;
    uint32_t frame_hash;
    int missing_material_count;
    int first_missing_material_id;
    Nexus_V1_DgnRenderCommandKind first_missing_material_kind;
    int post_grid_0x30_ref_unique_count;
    int max_post_grid_0x30_ref;
} Nexus_V1_DgnViewportHostRouteReceipt;

/* All referenced storage remains owned by the caller and must outlive the
 * binding. Display, texture and HUD state must describe the active scene.
 * The frame and camera are published only after a successful render. */
typedef struct {
    const Nexus_V1_TitleSceneRenderInput *scene;
    Nexus_V1_TitleSceneRenderWorkspace *workspace;
    /* Optional canonical DM.BIN. NULL and zero size use the engine cache. */
    const uint8_t *dm;
    size_t dm_size;
    const int32_t *camera_parent, *scene_parent;
    uint32_t radius;
    int32_t vertical_offset, height_offset;
    int16_t vertical_step;
    uint16_t tilt[3];
    Nexus_V1_TitleSceneTransform *transforms;
    size_t transform_capacity;
    Nexus_V1_SceneCamera camera;
    Nexus_V1_SceneWindow window;
    Nexus_V1_Vdp2SceneFrame *frame;
    const Nexus_V1_HudSceneInput *hud;
    /* Optional live source light override. NULL uses the retail gameplay
     * light with the current player heading. */
    const Nexus_V1_SceneLight *light;
    Nexus_V1_GameplaySceneRenderReceipt scene_receipt;
    Nexus_V1_HudSceneReceipt hud_receipt;
} Nexus_V1_ViewportSceneBinding;

typedef struct {
    int count, leader, dash;
    int slots[NEXUS_MAX_PARTY][9];
} Nexus_V1_HudVisualState;

typedef struct {
    uint8_t placement[16];
    int32_t height;
    uint16_t heading;
    int bound;
} Nexus_V1_ViewportPoseState;

typedef struct Nexus_Viewport {
    Nexus_Framebuffer fb;
    Nexus_V1_ViewportSceneBinding *source_scene;
    Nexus_V1_SceneDepthHistory depth_history;
    int source_scene_frame_valid;
    /* Values used by the last successfully composed gameplay frame. */
    int render_state_valid;
    Nexus_V1_HudVisualState hud_state;
    Nexus_V1_ViewportPoseState pose_state;
    Nexus_Camera cam;
    int render_wireframe;  /* debug mode */
    const Nexus_V1_Engine *material_engine;
    uint32_t material_generation;
    uint32_t base_palette[256];
    uint8_t floor_material_palette_map[NEXUS_DMDF_MATERIAL_COUNT][256];
    uint8_t wall_material_palette_map[NEXUS_DMDF_MATERIAL_COUNT][256];
    int material_palette_valid;
    Nexus_V1_DgnStructure3RenderPacket structure3_source_packet;
    /* First packet is retained as an inspection exemplar; the receipt records
     * traversal of the complete source-bound static-material scene. */
    Nexus_V1_DgnStructure3PackageGeometryPacket structure3_package_geometry;
    Nexus_V1_DgnStructure3AnimatedMaterialPacket structure3_animated_material;
    Nexus_V1_DgnStructure3AnimatedMaterialImagePacket
        structure3_animated_material_image;
    Nexus_V1_DgnStructure3UntexturedFacePacket structure3_untextured_face;
    Nexus_V1_DgnStructure1FSourcePacket structure1f_source_packet;
    Nexus_V1_DgnStructure1F2FaceAdjacencyTransformReceipt
        structure1f2_face_adjacency_transform;
    Nexus_V1_DgnStructure1CSourcePacket structure1c_source_packet;
    Nexus_V1_DgnStructure2PayloadAnchorPacket structure2_payload_anchor_packet;
    /* Capture replay is an explicit authenticated lane. It never supplies
     * the normal DGN mesh renderer and remains unused until the caller has
     * captured display-origin/system-clip state as part of the same trace. */
    Nexus_V1_Vdp1CaptureCompositeReceipt last_vdp1_capture_receipt;
    Nexus_V1_Vdp1CaptureSequenceReceipt last_vdp1_sequence_receipt;
    /* VDP1 colour mode 5 is retained in a separate RGBA capture surface.
     * It must not be quantized into the indexed DGN framebuffer or treated
     * as an owned material without an exact Saturn source join. */
    Nexus_V1_Vdp1DirectColorFramebuffer last_vdp1_direct_color_framebuffer;
    Nexus_V1_Vdp1DirectColorCaptureReceipt
        last_vdp1_direct_color_capture_receipt;
    Nexus_V1_Vdp2CaptureCompositeReceipt last_vdp2_capture_receipt;
    Nexus_V1_Vdp2TilemapCaptureReceipt last_vdp2_tilemap_capture_receipt;
    Nexus_V1_StabgCaptureReceipt last_stabg_capture_receipt;
    Nexus_V1_DgnViewportRenderReceipt last_dgn_render_receipt;
    Nexus_V1_ViewportSceneStatus source_scene_status;
} Nexus_Viewport;

/* One authenticated VDP2-plane + VDP1-command-window composition. The
 * caller supplies the layer order explicitly; no Saturn layer placement is
 * inferred from host draw order. The operation is capture-only and atomic. */
typedef struct {
    const Nexus_V1_Vdp2CaptureCompositeInput *vdp2_bitmap;
    const Nexus_V1_Vdp2TilemapCaptureInput *vdp2_tilemap;
    const Nexus_V1_StabgCaptureInput *vdp2_stabg;
    const Nexus_V1_Vdp1CaptureSequenceInput *vdp1_sequence;
    int vdp2_is_tilemap;
    int vdp2_is_stabg;
    int vdp1_over_vdp2;
    int vdp2_over_vdp1;
    int layer_order_verified;
} Nexus_V1_Vdp12CaptureCompositionInput;

typedef struct {
    int valid;
    int layer_order_verified;
    int vdp2_verified;
    int vdp1_verified;
    int vdp1_over_vdp2;
    int vdp2_over_vdp1;
    int vdp2_source_stabg;
    int renderer_permitted;
    int vdp2_written_pixels;
    int vdp1_written_pixels;
} Nexus_V1_Vdp12CaptureCompositionReceipt;

void nexus_viewport_init(Nexus_Viewport *vp);

/* Bind an independently source-owned gameplay scene. Passing NULL unbinds it.
 * A bound scene that fails to render remains unavailable for presentation.
 * The caller must refresh display resources when the active scene changes. */
int nexus_viewport_bind_gameplay_scene(Nexus_Viewport *vp,
    Nexus_V1_ViewportSceneBinding *binding);
/* Retire the bound level before its source storage is freed. The viewport
 * remains on the source route until the caller binds the replacement. */
void nexus_viewport_invalidate_gameplay_scene(Nexus_Viewport *vp);
/* Detach owned storage while keeping the source route closed until rebind. */
void nexus_viewport_retire_gameplay_scene(Nexus_Viewport *vp);
/* Request a new video frame for a live binding without retiring its level. */
int nexus_viewport_request_gameplay_frame(Nexus_Viewport *vp);
int nexus_viewport_source_scene_ready(const Nexus_Viewport *vp);
/* True when the live party display differs from the last rendered HUD. */
int nexus_viewport_hud_changed(const Nexus_Viewport *vp, const Nexus_V1_Engine *engine);
/* True when the live pose differs from the last successful scene render. */
int nexus_viewport_pose_changed(const Nexus_Viewport *vp, const Nexus_V1_Engine *engine);

/* Advance the source camera pitch by one video frame. A zero selector
 * recenters the view. Returns 1 on change, 0 when stationary, -1 if unbound
 * or invalid. The next scene render consumes the updated pitch. */
int nexus_viewport_step_gameplay_view(Nexus_Viewport *vp, int selector);
/* Advance the depth state once at a video edge, even if the camera is fixed. */
int nexus_viewport_advance_scene_depth(Nexus_Viewport *vp);
const char *nexus_viewport_gameplay_scene_status_name(Nexus_V1_ViewportSceneStatus status);

/* Render one frame */
void nexus_viewport_render(Nexus_Viewport *vp, Nexus_V1_Engine *engine);

/* Replay one already-authenticated Saturn VDP1 mode-1 command into the
 * viewport framebuffer. The input must carry an explicit captured display
 * origin; this is not a coordinate inference or a production mesh route. */
int nexus_viewport_replay_vdp1_capture(
    Nexus_Viewport *vp,
    const Nexus_V1_Vdp1CaptureCompositeInput *input,
    Nexus_V1_Vdp1CaptureCompositeReceipt *out_receipt);

int nexus_viewport_replay_vdp1_capture_sequence(
    Nexus_Viewport *vp,
    const Nexus_V1_Vdp1CaptureSequenceInput *input,
    Nexus_V1_Vdp1CaptureSequenceReceipt *out_receipt);

/* Decode one authenticated Saturn VDP1 colour-mode-5 draw into the
 * viewport's separate RGBA capture surface. This is capture-only and never
 * authorizes the normal indexed viewport renderer. */
int nexus_viewport_replay_vdp1_direct_color_capture(
    Nexus_Viewport *vp,
    const uint8_t *capture_bytes, size_t capture_byte_count,
    unsigned int frame_index,
    Nexus_V1_SaturnRuntimeCaptureFrameReceipt *out_frame_receipt,
    Nexus_V1_Vdp1CommandSequenceReceipt *out_sequence_receipt,
    Nexus_V1_Vdp1DirectColorCaptureReceipt *out_receipt);

int nexus_viewport_replay_vdp2_nbg1_capture(
    Nexus_Viewport *vp,
    const Nexus_V1_Vdp2CaptureCompositeInput *input,
    Nexus_V1_Vdp2CaptureCompositeReceipt *out_receipt);

int nexus_viewport_replay_vdp2_nbg1_tilemap_capture(
    Nexus_Viewport *vp,
    const Nexus_V1_Vdp2TilemapCaptureInput *input,
    Nexus_V1_Vdp2TilemapCaptureReceipt *out_receipt);

/* Compose one authenticated VDP2 NBG1 plane with one authenticated VDP1
 * command window. On any missing join or failed sub-route, the framebuffer is
 * unchanged and the receipt remains non-rendering. */
int nexus_viewport_replay_vdp12_capture_composition(
    Nexus_Viewport *vp,
    const Nexus_V1_Vdp12CaptureCompositionInput *input,
    Nexus_V1_Vdp12CaptureCompositionReceipt *out_receipt);

/* Replay one authenticated raw frame with the bounded NBG1 tilemap beneath
 * the DGN-owned VDP1 mode-1 command sequence.  Layer order is explicit in
 * the function name and the result remains capture-only until the VDP2
 * source owner and text/overlay consumer are independently proven. */
int nexus_viewport_replay_vdp12_runtime_frame_mode1_over_tilemap(
    Nexus_Viewport *vp,
    const uint8_t *capture_bytes, size_t capture_byte_count,
    unsigned int frame_index,
    Nexus_V1_Vdp1CaptureSequenceMaterialResolver resolve_material,
    void *resolver_context,
    int vdp2_source_x, int vdp2_source_y,
    int vdp2_width, int vdp2_height,
    int vdp2_destination_x, int vdp2_destination_y,
    Nexus_V1_SaturnRuntimeCaptureFrameReceipt *out_frame_receipt,
    Nexus_V1_SaturnVdp2RegisterReceipt *out_vdp2_register_receipt,
    Nexus_V1_Vdp2TilemapCaptureReceipt *out_vdp2_receipt,
    Nexus_V1_Vdp1CaptureVramSequenceReceipt *out_vdp1_receipt,
    Nexus_V1_Vdp12CaptureCompositionReceipt *out_receipt);

/* Convert indexed framebuffer to RGBA for SDL presentation */
void nexus_viewport_to_rgba(const Nexus_Viewport *vp, uint32_t *rgba_out);
/* Preserve the framebuffer's full eight-bit channels for indexed hosts. */
void nexus_viewport_palette_rgb8(const Nexus_Viewport *vp, uint8_t rgb8[256][3]);
/* Compose a source-rendered viewport and its retail STABG party panels at
 * Saturn's full 320x224 resolution. The caller must admit the scene first.
 * Invalid party selection or insufficient capacity leaves output unchanged. */
int nexus_viewport_compose_native_rgba(const Nexus_Viewport *vp,
    const Nexus_UI_Manager *ui, size_t party_count, int leader_slot,
    uint8_t *rgba, size_t capacity);


int nexus_viewport_last_dgn_render_receipt(
    const Nexus_Viewport *vp,
    Nexus_V1_DgnViewportRenderReceipt *out_receipt);

/* Returns 1 for a ready route, 0 for a blocked route, and -1 for invalid arguments. */
int nexus_viewport_dgn_host_route_receipt(
    const Nexus_Viewport *vp,
    const Nexus_V1_Engine *engine,
    Nexus_V1_DgnViewportHostRouteReceipt *out_receipt);
const char *nexus_viewport_dgn_host_route_status_name(
    Nexus_V1_DgnViewportHostRouteStatus status);

#endif
