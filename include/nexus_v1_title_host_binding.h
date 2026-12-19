#ifndef NEXUS_V1_TITLE_HOST_BINDING_H
#define NEXUS_V1_TITLE_HOST_BINDING_H

#include "nexus_v1_title_presentation.h"
#include "nexus_v1_title_scene_binding.h"
#include "nexus_v1_retail_title_menu.h"

/* Borrowed live state. The owner supplies and updates the verified scene,
 * pose and publication at the corresponding source boundaries. All referenced
 * storage must outlive the binding. The queue is reset before each render. */
typedef struct Nexus_V1_TitleHostBinding {
    const Nexus_V1_TitleSceneRenderInput *scene;
    Nexus_V1_TitleSceneRenderWorkspace *workspace;
    Nexus_V1_SceneCamera camera;
    Nexus_V1_SceneWindow window;
    int32_t position[3];
    uint16_t angles[3];
    int32_t height_offset;
    int16_t vertical_step;
    const uint8_t *dm;
    size_t dm_size;
    const int32_t *camera_parent, *scene_parent;
    Nexus_V1_TitleSceneTransform *transforms;
    size_t transform_capacity;
    const Nexus_V1_TitleSceneMenuInput *menu;
    /* Optional stable storage for a scene decoded from verified work RAM. */
    Nexus_V1_TitleSceneBinding *verified_scene;
    /* Enable to drive the published menu from the native input reducer. */
    int native_menu;
    Nexus_V1_TitleMenuPublication native_publication;
} Nexus_V1_TitleHostBinding;

/* Attach only a structurally complete binding with canonical DM.BIN and
 * LEV00.DGN. Passing NULL detaches it. The caller retains ownership. */
int nexus_v1_title_host_bind(Nexus_TitleScreen *title, Nexus_V1_TitleHostBinding *binding);

/* Prepare the source scene and attach it to the host binding. Storage and
 * work RAM must outlive the binding. The caller supplies the live pose and
 * publication. Failure leaves the title and host binding unchanged. */
int nexus_v1_title_host_bind_from_work_ram(Nexus_TitleScreen *title,
    Nexus_V1_TitleHostBinding *host, Nexus_V1_TitleSceneBinding *storage,
    const uint8_t *ram, size_t ram_size, int scene_verified);

/* Bind the scene and initialize the pose at the loader boundary. Failure
 * leaves title, host and storage unchanged. Snapshot timing belongs to the caller. */
int nexus_v1_title_host_bind_initial_from_loader(Nexus_TitleScreen *title,
    Nexus_V1_TitleHostBinding *host, Nexus_V1_TitleSceneBinding *storage,
    const uint8_t *ram, size_t ram_size, int scene_verified,
    const uint8_t *before, size_t before_size, const uint8_t *after_call,
    size_t after_size);

/* Apply the source pose path to an admitted active title scene. The caller
 * establishes that the pose path ran. A pending camera replacement rejects
 * this path. Failure leaves the host unchanged. */
int nexus_v1_title_host_pose_from_work_ram(Nexus_V1_TitleHostBinding *host);

/* Initialize the host pose from the verified completed zero-mode setup.
 * entry_state must be the value read by the initial source branch. */
int nexus_v1_title_host_initial_pose(Nexus_V1_TitleHostBinding *host, uint32_t entry_state);

/* Resolve the loader state before applying the initial pose. The caller
 * supplies snapshots at the loader boundaries documented by the entry helper.
 * Failure leaves the host unchanged. */
int nexus_v1_title_host_initial_pose_from_loader(Nexus_V1_TitleHostBinding *host,
    const uint8_t *before, size_t before_size, const uint8_t *after_call,
    size_t after_size);

/* Render through the source scene adapter. Failure leaves RGBA, camera and
 * window unchanged. The caller owns publication and scene advancement. */
int nexus_v1_title_host_render(Nexus_TitleScreen const *title,
    Nexus_V1_TitlePresentationMode mode, uint8_t *rgba, size_t capacity);

/* Stage the reducer's selection using the verified source descriptors.
 * Publication and camera advance only after a successful frame render. */
int nexus_v1_title_host_render_menu(const Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint8_t *rgba, size_t capacity);
int nexus_v1_title_host_render_configuration(const Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint8_t *rgba, size_t capacity);

#endif
