#ifndef NEXUS_V1_TITLE_PRESENTATION_H
#define NEXUS_V1_TITLE_PRESENTATION_H

#include "nexus_v1_title_scene_render.h"
#include "nexus_v1_title.h"
#include "nexus_v1_retail_title_menu.h"

typedef enum {
    NEXUS_V1_TITLE_PRESENTATION_SCENE,
    NEXUS_V1_TITLE_PRESENTATION_PROMPT,
    NEXUS_V1_TITLE_PRESENTATION_MENU
} Nexus_V1_TitlePresentationMode;

/* All scene inputs borrow caller-owned, verified active title state. The
 * caller owns the workspace and must initialize its empty draw queue before
 * each call. The menu mode requires a published, source-only menu. Prompt
 * mode uses the regional title asset and never draws the menu. The existing
 * prompt overlay applies only the Start sprite to the composed title scene,
 * which already includes NBG0 through the title VDP2 compositor.
 *
 * RGBA32 bytes, camera and window change only on success. Workspace may
 * change on failure. Output storage must not overlap input or workspace.
 * This adapter does not establish scene ownership or advance publication.
 */
int nexus_v1_title_present_rgba(
    Nexus_V1_TitlePresentationMode mode, const Nexus_TitleScreen *title,
    const Nexus_V1_TitleSceneRenderInput *scene,
    Nexus_V1_TitleSceneRenderWorkspace *workspace,
    const Nexus_V1_SceneCamera *previous_camera,
    const int32_t position[3], const uint16_t angles[3],
    int32_t height_offset, int16_t vertical_step,
    const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_TitleSceneTransform *transforms, size_t transform_capacity,
    Nexus_V1_SceneCamera *camera, Nexus_V1_SceneWindow *window,
    const Nexus_V1_TitleSceneMenuInput *menu, uint8_t *rgba, size_t capacity);

/* Render Configuration using a source scene without NBG0, which has
 * priority zero on that page. Outputs are published only on success. */
int nexus_v1_title_present_configuration_rgba(const Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state,
    const Nexus_V1_TitleSceneRenderInput *scene,
    Nexus_V1_TitleSceneRenderWorkspace *workspace,
    const Nexus_V1_SceneCamera *previous_camera,
    const int32_t position[3], const uint16_t angles[3],
    int32_t height_offset, int16_t vertical_step,
    const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_TitleSceneTransform *transforms, size_t transform_capacity,
    Nexus_V1_SceneCamera *camera, Nexus_V1_SceneWindow *window,
    const uint8_t *title_cg, size_t title_cg_size,
    const Nexus_V1_TitleSceneMenuInput *source_maps, uint8_t *rgba, size_t capacity);

#endif
