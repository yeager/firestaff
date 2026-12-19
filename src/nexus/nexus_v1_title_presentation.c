#include "nexus_v1_title_presentation.h"
#include "nexus_v1_retail_title_menu_renderer.h"

#include <stdlib.h>
#include <string.h>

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
    const Nexus_V1_TitleSceneMenuInput *menu, uint8_t *rgba, size_t capacity)
{
    const size_t bytes = (size_t)NEXUS_FB_W * NEXUS_FB_H * 4U;
    Nexus_V1_Vdp2SceneFrame *frame;
    Nexus_V1_SceneCamera next_camera;
    Nexus_V1_SceneWindow next_window;
    Nexus_V1_TitleSceneRenderReceipt scene_receipt;
    Nexus_V1_TitleSceneMenuReceipt menu_receipt;
    uint8_t *staged;
    int ok = 0;

    if (!rgba || capacity < bytes || !camera || !window ||
        mode < NEXUS_V1_TITLE_PRESENTATION_SCENE ||
        mode > NEXUS_V1_TITLE_PRESENTATION_MENU ||
        (mode == NEXUS_V1_TITLE_PRESENTATION_PROMPT && !title) ||
        (mode == NEXUS_V1_TITLE_PRESENTATION_MENU &&
         (!menu || !menu->source_display_only || !menu->publication)) ||
        (mode != NEXUS_V1_TITLE_PRESENTATION_MENU && menu)) return 0;
    frame = malloc(sizeof(*frame));
    staged = malloc(bytes);
    if (!frame || !staged) goto done;

    if (mode == NEXUS_V1_TITLE_PRESENTATION_MENU) {
        ok = nexus_v1_live_title_scene_render_menu(frame, scene, workspace,
            previous_camera, position, angles, height_offset, vertical_step,
            dm, dm_size, camera_parent, scene_parent, transforms, transform_capacity,
            &next_camera, &next_window, menu, &menu_receipt);
    } else {
        ok = nexus_v1_live_title_scene_render(frame, scene, workspace,
            previous_camera, position, angles, height_offset, vertical_step,
            dm, dm_size, camera_parent, scene_parent, transforms, transform_capacity,
            &next_camera, &next_window, &scene_receipt);
    }
    if (!ok) goto done;
    ok = nexus_v1_vdp2_scene_rgba_bytes(frame, staged, bytes);
    if (ok && mode == NEXUS_V1_TITLE_PRESENTATION_PROMPT)
        ok = nexus_v1_retail_title_prompt_sprite_overlay_rgba(title, staged, bytes);
    if (ok) {
        memcpy(rgba, staged, bytes);
        *camera = next_camera;
        *window = next_window;
    }
done:
    free(staged);
    free(frame);
    return ok;
}
