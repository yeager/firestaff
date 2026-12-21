#ifndef NEXUS_V1_TITLE_CAMERA_SEED_H
#define NEXUS_V1_TITLE_CAMERA_SEED_H

#include "nexus_v1_scene_camera.h"
#include "nexus_v1_vdp2_scene_compositor.h"
#include "nexus_v1_title_scene_graph.h"

/* Reproduce the replacement path at 06010cce..06010d46 and
 * 060892ce..060893b6. The caller establishes the active pose pointers.
 * The first translation is retained from previous. The two pose destination
 * pointers must alias and the angle source must be separate. Failure leaves
 * output unchanged. */
int nexus_v1_title_camera_seed(const uint8_t *work_ram_high, size_t ram_size,
    int scene_verified, const Nexus_V1_SceneCamera *previous,
    Nexus_V1_SceneCamera *output);

/* Apply the pose-copy stores at 06010CF8..06010D2E to owned work RAM.
 * The caller establishes the active pointers and boundary. The subsequent
 * camera setter remains separate. Failure leaves RAM unchanged. */
int nexus_v1_title_pose_apply(uint8_t *work_ram_high, size_t ram_size, int verified);

/* Apply the title camera setter's replacement path at 060892CE. The
 * intermediate position and aliased pose pointer must already be active.
 * First translation is retained. Failure leaves RAM unchanged. */
int nexus_v1_title_camera_apply(uint8_t *work_ram_high, size_t ram_size, int verified);

/* Apply the X/Z stores of 0601ABC0 to the active pose from its live
 * placement. The vertical coordinate and angles remain independently owned.
 * The retail program and its live instructions must match. Failure leaves
 * work RAM unchanged. */
int nexus_v1_title_placement_xz_apply(const uint8_t *dm, size_t dm_size,
    uint8_t *work_ram_high, size_t ram_size, int verified);

/* Initialize projection and camera at the admitted zero-mode title boundary.
 * The loader and allocator must have established the source objects and
 * pointers. DM.BIN is a separate immutable source. Failure preserves RAM. */
int nexus_v1_title_scene_initialize(const uint8_t *dm, size_t dm_size,
    uint32_t entry_state, uint8_t *work_ram_high, size_t ram_size, int verified);

/* Initialize the zero-mode title pose and camera from the live level.
 * The caller supplies the stack position address and established scene
 * resources. The previous camera translation remains caller-owned.
 * Failure leaves RAM unchanged. */
int nexus_v1_title_scene_initialize_from_start(const uint8_t *dm, size_t dm_size,
    const uint8_t *dgn, size_t dgn_size, uint32_t entry_state,
    uint8_t *work_ram_high, size_t ram_size, int verified, uint32_t position_address);

/* Reconstruct the program, VDP1 pool layout, terrain and initial title camera in caller-owned
 * RAM. Other level sections and display resources remain the caller's
 * responsibility. The caller supplies the level allocation and stack address.
 * Failure leaves RAM unchanged. */
int nexus_v1_title_scene_bootstrap(const uint8_t *dm, size_t dm_size,
    const uint8_t *dgn, size_t dgn_size, uint32_t entry_state,
    uint8_t *work_ram_high, size_t ram_size, uint32_t level_address,
    uint32_t position_address);

/* Continue from the completed platform bootstrap without reloading the
 * program or replacing the live VDP1/VDP2 state. The caller owns the level
 * allocation and stack address. Failure leaves RAM unchanged. */
int nexus_v1_title_scene_bootstrap_from_platform(Nexus_V1_PlatformPhase phase,
    const uint8_t *dm, size_t dm_size, const uint8_t *dgn, size_t dgn_size,
    uint32_t entry_state, uint8_t *ram, size_t ram_size,
    uint32_t level_address, uint32_t position_address);

/* Compose title initialization with the scene texture and graph loaders.
 * The caller supplies the live allocator state in RAM and VDP1 VRAM, and
 * owns the allocation addresses. Earlier title allocations must already be
 * reserved. Both images remain unchanged on failure. */
int nexus_v1_title_scene_bootstrap_loaded(const uint8_t *dm, size_t dm_size,
    const uint8_t *dgn, size_t dgn_size, uint32_t entry_state,
    uint8_t *ram, size_t ram_size, uint8_t *vram, size_t vram_size,
    uint32_t level_address, uint32_t position_address, uint32_t pool_base,
    uint32_t directory_base, const Nexus_V1_TitleGridMeshLayout *layout);

/* Load textures and publish the scene graph from the completed platform
 * state. Both images remain unchanged on failure. */
int nexus_v1_title_scene_bootstrap_loaded_from_platform(Nexus_V1_PlatformPhase phase,
    const uint8_t *dm, size_t dm_size, const uint8_t *dgn, size_t dgn_size,
    uint32_t entry_state, uint8_t *ram, size_t ram_size, uint8_t *vram, size_t vram_size,
    uint32_t level_address, uint32_t position_address, uint32_t pool_base,
    uint32_t directory_base, const Nexus_V1_TitleGridMeshLayout *layout);

/* Check the completed zero-mode setup against its retail source and apply
 * the pose copy. entry_state is the long read at 0601100E before setup.
 * The caller establishes the snapshot's provenance and timing. */
int nexus_v1_title_camera_initial_pose(const uint8_t *dm, size_t dm_size,
    uint32_t entry_state, const uint8_t *ram, size_t size, int verified,
    const Nexus_V1_SceneCamera *previous, Nexus_V1_SceneCamera *output);

#endif
