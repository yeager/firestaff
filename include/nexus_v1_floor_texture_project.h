#ifndef NEXUS_V1_FLOOR_TEXTURE_PROJECT_H
#define NEXUS_V1_FLOOR_TEXTURE_PROJECT_H

#include "nexus_v1_scene_project_node.h"
#include "nexus_v1_scene_bank_candidates.h"
#include "nexus_v1_floor_decoration_placement.h"
#include "nexus_v1_scene_depth_bucket.h"
#include "nexus_v1_title_scene_transforms.h"
#include "nexus_v1_scene_placement_list.h"

/* Compose the type-two node's matrix with its owning scene parent.
 * The position must have been resolved for this temporary record. */
int nexus_v1_floor_texture_transform(const uint8_t temporary[24],
    const Nexus_V1_FloorTexturePosition *position, const uint8_t *dm, size_t dm_size,
    const int32_t parent[12], int32_t output[12]);
/* Compose a procedural type-0x12 node with its owning scene parent. */
int nexus_v1_structure1f12_transform(const uint8_t temporary[24],
    const Nexus_V1_FloorTexturePosition *position, const uint8_t *dm, size_t dm_size,
    const int32_t parent[12], int32_t output[12]);

/* Project the type-two texture cache using its owning scene matrix. The
 * caller supplies the authenticated temporary record and matching projection
 * state. Scratch buffers may change on failure. Material and draw admission
 * remain the caller's responsibility. */
int nexus_v1_floor_texture_project(const uint8_t temporary[24],
    const int32_t matrix[12], const int32_t direction[3],
    int32_t depth_min, int32_t depth_max, int32_t scale_x, int32_t scale_y,
    int32_t dividend_x, int32_t dividend_y, Nexus_V1_SceneNodeProjectionBuffers *buffers);

/* Project the generated horizontal or vertical type-0x12 quad. The caller
 * supplies the bound scene transform and projection state. */
int nexus_v1_structure1f12_project(const uint8_t temporary[24],
    const int32_t matrix[12], const int32_t direction[3],
    int32_t depth_min, int32_t depth_max, int32_t scale_x, int32_t scale_y,
    int32_t dividend_x, int32_t dividend_y, Nexus_V1_SceneNodeProjectionBuffers *buffers);

/* Resolve the projected quad against its loaded descriptor bank. A textured
 * result also identifies the original Structure2 image for source decoding.
 * The caller binds the live placement, temporary record and bank to one scene.
 * Culled results have source_face_valid clear. Outputs are unchanged on failure. */
typedef struct {
    Nexus_V1_SceneFaceCandidate candidate;
    Nexus_V1_DgnStructure3Face source_face;
    int source_face_valid;
} Nexus_V1_FloorTextureCandidate;

int nexus_v1_floor_texture_candidate(const uint8_t temporary[24],
    const Nexus_V1_FloorTexturePlacement *placement,
    uint16_t resource_base,
    const Nexus_V1_SceneNodeProjectionBuffers *projection,
    const Nexus_V1_SceneBankCandidateState *state,
    Nexus_V1_FloorTextureCandidate *output);

/* Append a projected floor texture with its source image identity retained
 * for rasterization. The caller supplies the scene's depth state. */
int nexus_v1_floor_texture_queue_append(Nexus_V1_SceneDrawQueue *queue, uint32_t node_index,
    const uint8_t temporary[24], const Nexus_V1_FloorTexturePlacement *placement,
    uint16_t resource_base, const Nexus_V1_SceneNodeProjectionBuffers *projection,
    const Nexus_V1_SceneBankCandidateState *state, int backfaces_enabled,
    uint32_t depth_mode, int32_t near_depth, int32_t shift);
/* Append a projected procedural quad using a separately bound Structure2
 * image and resource base. The caller establishes the source selector and
 * scene bank ownership. Unsupported material paths are rejected. */
int nexus_v1_structure1f12_queue_append(Nexus_V1_SceneDrawQueue *queue, uint32_t node_index,
    const uint8_t temporary[24], uint16_t resource_base, uint16_t image_id,
    const Nexus_V1_SceneNodeProjectionBuffers *projection,
    const Nexus_V1_SceneBankCandidateState *state, int backfaces_enabled,
    uint32_t depth_mode, int32_t near_depth, int32_t shift);

typedef struct {
    const uint8_t *dgn, *dm, *ram;
    size_t dgn_size, dm_size, ram_size;
    int verified;
    uint32_t parent_address, record_index, node_index;
    const int32_t *parent_world, *camera_view, *direction;
    int32_t depth_min, depth_max, scale_x, scale_y, dividend_x, dividend_y;
    int backfaces_enabled;
    uint32_t depth_mode;
    int32_t near_depth, shift;
} Nexus_V1_FloorTextureLiveInput;

/* Resolve one live S1F slot through placement, scene transform, projection
 * and queue admission. The caller establishes traversal order and binds the
 * parent, projection and bank to the same authenticated scene snapshot.
 * Projection scratch may change on failure. */
int nexus_v1_floor_texture_enqueue_live(const Nexus_V1_FloorTextureLiveInput *input,
    Nexus_V1_SceneNodeProjectionBuffers *projection,
    const Nexus_V1_SceneBankCandidateState *bank, Nexus_V1_SceneDrawQueue *queue);
/* Resolve a type-0x12 slot through live offsets, terrain and scene transforms.
 * record_index is relative to the third S1F group. Selector 255 uses the first
 * source image. Unsupported material paths are rejected. The caller binds the scene bank. */
int nexus_v1_structure1f12_enqueue_live(const Nexus_V1_FloorTextureLiveInput *input,
    Nexus_V1_SceneNodeProjectionBuffers *projection,
    const Nexus_V1_SceneBankCandidateState *bank, Nexus_V1_SceneDrawQueue *queue);
/* Project a kind-three source mesh from the live slot. The mesh receipt binds
 * the authenticated DGN entry. Material and queue admission remain separate. */
int nexus_v1_structure1f12_mesh_project_live(const Nexus_V1_FloorTextureLiveInput *input,
    const Nexus_V1_Level *level, Nexus_V1_SceneNodeProjectionBuffers *projection,
    Nexus_V1_DgnStructure3MeshEntryReceipt *receipt);

typedef struct {
    uint32_t record_index, before_node;
} Nexus_V1_FloorTextureOrder;

/* Match the live placement order against an existing scene graph. Texture
 * records are scheduled before the indicated node, including the ceiling.
 * Query with NULL output and zero capacity. Failure preserves output. */
int nexus_v1_floor_texture_schedule(const Nexus_V1_ScenePlacement *placements,
    size_t placement_count, const Nexus_V1_TitleSceneTransform *nodes, size_t node_count,
    Nexus_V1_FloorTextureOrder *output, size_t capacity, size_t *count);
/* Resolve the ordered placements from the authenticated work-RAM scene.
 * The graph must describe the same window and snapshot. */
int nexus_v1_floor_texture_schedule_from_work_ram(const uint8_t *dgn, size_t dgn_size,
    const uint8_t *ram, size_t ram_size, int verified, const Nexus_V1_SceneWindow *window,
    const Nexus_V1_TitleSceneTransform *nodes, size_t node_count,
    Nexus_V1_FloorTextureOrder *output, size_t capacity, size_t *count);

typedef struct {
    uint32_t record_index, before_node, kind, before_texture;
} Nexus_V1_Structure1F12Order;

#define NEXUS_V1_STRUCTURE1F12_ORDER_CAPACITY 256u

/* Schedule type-0x12 slots alongside the supported model graph. Kinds are
 * retained even when their rendering path is unsupported. */
int nexus_v1_structure1f12_schedule_from_work_ram(const uint8_t *dgn, size_t dgn_size,
    const uint8_t *ram, size_t ram_size, int verified, const Nexus_V1_SceneWindow *window,
    const Nexus_V1_TitleSceneTransform *nodes, size_t node_count,
    Nexus_V1_Structure1F12Order *output, size_t capacity, size_t *count);

typedef struct {
    const Nexus_V1_FloorTextureOrder *order;
    size_t count;
    Nexus_V1_SceneWindow window;
    size_t node_count;
    /* Scene renderer supplies the DGN, RAM, projection and depth state. */
    Nexus_V1_FloorTextureLiveInput live;
    const Nexus_V1_Structure1F12Order *procedural_order;
    size_t procedural_count;
} Nexus_V1_FloorTextureRenderInput;

typedef struct {
    Nexus_V1_FloorTextureRenderInput render;
    int32_t parent_world[12], camera_view[12];
    Nexus_V1_Structure1F12Order procedural_order[NEXUS_V1_STRUCTURE1F12_ORDER_CAPACITY];
} Nexus_V1_FloorTextureBinding;

/* Check the linked retail scene root and resolve the floor texture parent.
 * Output is unchanged when the snapshot does not contain the supported root. */
int nexus_v1_floor_texture_root_from_work_ram(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified, uint32_t *address);

/* Bind the supported retail root and camera to a live graph. The returned
 * render input refers to the binding and caller-owned order storage. Keep both
 * alive and at fixed addresses through rendering. The caller authenticates
 * the sources and supplies the same parents used to build the graph. */
int nexus_v1_floor_texture_bind(const uint8_t *dgn, size_t dgn_size,
    const uint8_t *dm, size_t dm_size, const uint8_t *ram, size_t ram_size, int verified,
    const Nexus_V1_SceneWindow *window, const Nexus_V1_TitleSceneTransform *nodes,
    size_t node_count, const Nexus_V1_SceneCamera *camera,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_FloorTextureOrder *order, size_t capacity, Nexus_V1_FloorTextureBinding *binding);

#endif
