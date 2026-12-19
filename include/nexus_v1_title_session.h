#ifndef NEXUS_V1_TITLE_SESSION_H
#define NEXUS_V1_TITLE_SESSION_H

#include "nexus_v1_gameplay_workspace.h"
#include "nexus_v1_title_host_binding.h"

/* Own the render workspace, decoded binding, pose, menu and a copy of the
 * admitted work RAM. Hardware bank, raster, packet, display and grid flags
 * are copied. Source assets, level, DM.BIN and menu assets remain borrowed
 * and must outlive the session. The title owns the session.
 * The caller establishes the source boundary and verification of the RAM.
 * Installation renders the supplied active menu state before publishing.
 * Failure leaves the previous binding and title unchanged. */
int nexus_v1_title_session_install(Nexus_TitleScreen *title,
    const Nexus_V1_TitleSceneRenderInput *scene,
    const uint8_t *ram, size_t ram_size, int scene_verified,
    const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    const Nexus_V1_TitleSceneMenuInput *menu,
    const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_GameplayWorkspaceCapacity capacity);

/* Detach and destroy only the session owned by this title. */
void nexus_v1_title_session_clear(Nexus_TitleScreen *title);

#endif
