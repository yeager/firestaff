#include "nexus_v1_title_session.h"

#include <stdlib.h>
#include <string.h>

struct Nexus_V1_TitleSession {
    Nexus_V1_TitleHostBinding host;
    Nexus_V1_TitleSceneBinding scene;
    Nexus_V1_TitleSceneMenuInput menu;
    Nexus_V1_GameplayWorkspace *workspace;
    uint8_t *ram;
    int32_t camera_parent[12], scene_parent[12];
};

static void title_session_destroy(struct Nexus_V1_TitleSession *session)
{
    if (!session) return;
    nexus_v1_gameplay_workspace_destroy(session->workspace);
    free(session->ram);
    free(session);
}

void nexus_v1_title_session_clear(Nexus_TitleScreen *title)
{
    struct Nexus_V1_TitleSession *session;
    if (!title || !(session = title->owned_scene_session)) return;
    if (title->scene_binding == &session->host) title->scene_binding = NULL;
    title->owned_scene_session = NULL;
    title_session_destroy(session);
}

int nexus_v1_title_session_install(Nexus_TitleScreen *title,
    const Nexus_V1_TitleSceneRenderInput *scene,
    const uint8_t *ram, size_t ram_size, int verified,
    const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    const Nexus_V1_TitleSceneMenuInput *menu,
    const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_GameplayWorkspaceCapacity capacity)
{
    struct Nexus_V1_TitleSession *session;
    Nexus_TitleScreen staged;
    Nexus_V1_TitleHostBinding initial_host;
    uint8_t *frame = NULL;
    int ok = 0;
    if (!title || !scene || !ram || ram_size != 0x100000u || !verified ||
        !dm || !camera_parent || !scene_parent || !menu ||
        !menu->source_display_only || !state ||
        (title->scene_binding && (!title->owned_scene_session ||
            title->scene_binding != &title->owned_scene_session->host))) return 0;
    session = calloc(1, sizeof(*session));
    if (!session) return 0;
    session->ram = malloc(ram_size);
    session->workspace = nexus_v1_gameplay_workspace_create(capacity);
    frame = malloc((size_t)NEXUS_FB_W * NEXUS_FB_H * 4u);
    if (!session->ram || !session->workspace || !frame) goto done;
    memcpy(session->ram, ram, ram_size);
    memcpy(session->camera_parent, camera_parent, sizeof(session->camera_parent));
    memcpy(session->scene_parent, scene_parent, sizeof(session->scene_parent));
    session->menu = *menu;
    session->menu.publication = NULL;
    session->host.scene = scene;
    session->host.workspace = nexus_v1_gameplay_workspace_render(session->workspace);
    session->host.workspace->clear_projection_per_node = 0;
    session->host.workspace->clear_projection_per_frame = 1;
    session->host.dm = dm;
    session->host.dm_size = dm_size;
    session->host.camera_parent = session->camera_parent;
    session->host.scene_parent = session->scene_parent;
    session->host.transforms = nexus_v1_gameplay_workspace_nodes(session->workspace,
        &session->host.transform_capacity);
    session->host.menu = &session->menu;
    staged = *title;
    if (!nexus_v1_title_host_bind_from_work_ram(&staged, &session->host,
            &session->scene, session->ram, ram_size, verified) ||
        !nexus_v1_title_host_pose_from_work_ram(&session->host)) goto done;
    initial_host = session->host;
    if (!nexus_v1_title_host_render_menu(&staged, state, frame,
            (size_t)NEXUS_FB_W * NEXUS_FB_H * 4u)) goto done;
    /* Validation must not consume the first source pose or publication. */
    session->host = initial_host;
    nexus_v1_title_session_clear(title);
    title->owned_scene_session = session;
    title->scene_binding = &session->host;
    ok = 1;
done:
    free(frame);
    if (!ok) title_session_destroy(session);
    return ok;
}
