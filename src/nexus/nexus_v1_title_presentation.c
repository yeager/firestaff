#include "nexus_v1_title_presentation.h"
#include "nexus_v1_retail_title_menu_renderer.h"
#include "nexus_v1_title_cg.h"
#include "nexus_v1_title_nbg0_source.h"
#include "nexus_v1_title_scene_initial.h"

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
    /* A source-only session reconstructs the title layers for the prompt
     * just as the menu renderer reconstructs them for the menu. */
    if (mode == NEXUS_V1_TITLE_PRESENTATION_PROMPT && scene && scene->display &&
        !scene->display->vram) {
        Nexus_V1_TitleSceneRenderInput bound = *scene;
        Nexus_V1_Vdp2SceneInput display = *scene->display;
        uint8_t registers[0x120] = {0};
        uint8_t *memory = calloc(1, 0x81000U);
        Nexus_V1_SceneVdp1WordSurface *blank = calloc(1, sizeof(*blank));
        if (!memory || !blank || !title || !scene->work_ram_scene_verified ||
            !nexus_v1_title_maps_initialize(dm, dm_size, scene->work_ram_high,
                scene->work_ram_size, scene->work_ram_scene_verified, memory, 0x80000U) ||
            !nexus_v1_title_cg_upload(title->retail_title_cg,
                title->retail_title_cg_size, memory, 0x80000U) ||
            !nexus_v1_title_nbg0_build_bitmap(title->retail_menu_source_bytes,
                title->retail_menu_source_size, memory, 0x80000U) ||
            !nexus_v1_title_nbg0_build_palette(title->retail_menu_source_bytes,
                title->retail_menu_source_size, memory + 0x80000U, 0x1000U) ||
            !nexus_v1_title_build_back_table(dm, dm_size, memory, 0x80000U)) {
            free(blank);
            free(memory);
            return 0;
        }
        memset(blank->command_owner, 0xff, sizeof(blank->command_owner));
        display.display = blank;
        display.vram = memory; display.vram_size = 0x80000U;
        display.cram = memory + 0x80000U; display.cram_size = 0x1000U;
        display.registers = registers; display.registers_size = sizeof(registers);
        bound.display = &display;
        ok = nexus_v1_title_present_rgba(mode, title, &bound, workspace,
            previous_camera, position, angles, height_offset, vertical_step,
            dm, dm_size, camera_parent, scene_parent, transforms, transform_capacity,
            camera, window, NULL, rgba, capacity);
        free(blank);
        free(memory);
        return ok;
    }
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
    const Nexus_V1_TitleSceneMenuInput *source_maps, uint8_t *rgba, size_t capacity)
{
    const size_t bytes = (size_t)NEXUS_FB_W * NEXUS_FB_H * 4U;
    Nexus_V1_TitleSceneRenderInput bound;
    Nexus_V1_Vdp2SceneInput display;
    Nexus_V1_SceneCamera next_camera;
    Nexus_V1_SceneWindow next_window;
    Nexus_V1_TitleSceneRenderReceipt receipt;
    Nexus_V1_SceneVdp1WordSurface *blank = NULL;
    Nexus_V1_Vdp2SceneFrame *frame = NULL;
    uint8_t registers[0x120] = {0};
    uint8_t *memory = NULL, *staged = NULL;
    int ok = 0;
    if (!title || !state || !state->menu_active || !state->configuration_active ||
        !scene || !scene->display || !scene->work_ram_scene_verified ||
        !scene->work_ram_high || !title_cg || !dm || !camera || !window ||
        !rgba || capacity < bytes) return 0;
    memory = calloc(1, 0x81000U);
    blank = calloc(1, sizeof(*blank));
    frame = malloc(sizeof(*frame));
    staged = malloc(bytes);
    if (!memory || !blank || !frame || !staged) goto done;
    /* A caller without retained maps can reconstruct the retail initial
     * tables. The session supplies its current maps when available. */
    if ((!source_maps || !source_maps->source_nbg1_map || !source_maps->source_nbg2_map) &&
        !nexus_v1_title_maps_initialize(dm, dm_size, scene->work_ram_high,
            scene->work_ram_size, scene->work_ram_scene_verified, memory, 0x80000U)) goto done;
    if (!nexus_v1_title_cg_upload(title_cg, title_cg_size, memory, 0x80000U) ||
        !nexus_v1_title_nbg0_build_palette(title->retail_menu_source_bytes,
            title->retail_menu_source_size, memory + 0x80000U, 0x1000U) ||
        !nexus_v1_title_build_back_table(dm, dm_size, memory, 0x80000U)) goto done;
    if (source_maps) {
        if ((source_maps->source_nbg1_map && source_maps->source_nbg1_map_size != NEXUS_V1_TITLE_NBG1_MAP_BYTES) ||
            (!source_maps->source_nbg1_map && source_maps->source_nbg1_map_size) ||
            (source_maps->source_nbg2_map && source_maps->source_nbg2_map_size != NEXUS_V1_TITLE_NBG2_MAP_BYTES) ||
            (!source_maps->source_nbg2_map && source_maps->source_nbg2_map_size)) goto done;
        if (source_maps->source_nbg1_map)
            memcpy(memory + 0x5c000U, source_maps->source_nbg1_map, NEXUS_V1_TITLE_NBG1_MAP_BYTES);
        if (source_maps->source_nbg2_map)
            memcpy(memory + 0x60000U, source_maps->source_nbg2_map, NEXUS_V1_TITLE_NBG2_MAP_BYTES);
    }
    memset(blank->command_owner, 0xff, sizeof(blank->command_owner));
    /* NBG0 has priority zero on Configuration. Leave its bitmap blank.
     * The scene renderer reconstructs register shadows from the verified RAM. */
    display = *scene->display;
    display.display = blank;
    display.vram = memory;
    display.vram_size = 0x80000U;
    display.cram = memory + 0x80000U;
    display.cram_size = 0x1000U;
    display.registers = registers;
    display.registers_size = sizeof(registers);
    bound = *scene;
    bound.display = &display;
    if (!nexus_v1_live_title_scene_render(frame, &bound, workspace, previous_camera,
            position, angles, height_offset, vertical_step, dm, dm_size,
            camera_parent, scene_parent, transforms, transform_capacity,
            &next_camera, &next_window, &receipt) ||
        !nexus_v1_vdp2_scene_rgba_bytes(frame, staged, bytes) ||
        !nexus_v1_retail_title_menu_overlay_rgba(title, state, 0, staged, bytes)) goto done;
    memcpy(rgba, staged, bytes);
    *camera = next_camera;
    *window = next_window;
    ok = 1;
done:
    free(staged);
    free(frame);
    free(blank);
    free(memory);
    return ok;
}
