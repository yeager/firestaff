#include "nexus_v1_title_host_binding.h"
#include "nexus_v1_dungeon.h"
#include "nexus_v1_live_scene_pose.h"
#include "nexus_v1_title_camera_seed.h"
#include "nexus_v1_title_initial_angle.h"
#include "nexus_v1_title_scene_initial.h"
#include <limits.h>
#include <string.h>

int nexus_v1_title_host_bind(Nexus_TitleScreen *title, Nexus_V1_TitleHostBinding *binding)
{
    if (!title) return 0;
    if (binding) {
        const char *dm_hash = nexus_v1_known_file_md5("DM.BIN");
        const char *level_hash = nexus_v1_known_file_md5("LEV00.DGN");
        if (title->retail_menu_source_region != NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE ||
            !binding->scene || !binding->scene->source_hash_verified ||
            !binding->scene->dgn || binding->scene->dgn_size <= 0 ||
            !binding->workspace || !binding->workspace->queue || !binding->dm ||
            binding->dm_size > INT_MAX || !binding->camera_parent || !binding->scene_parent ||
            !binding->transforms || !binding->transform_capacity || !dm_hash || !level_hash ||
            !nexus_v1_dgn_bytes_match_canonical_md5(binding->dm, (int)binding->dm_size, dm_hash) ||
            !nexus_v1_dgn_bytes_match_canonical_md5(binding->scene->dgn,
                binding->scene->dgn_size, level_hash)) return 0;
    }
    title->scene_binding = binding;
    return 1;
}

int nexus_v1_title_host_bind_from_work_ram(Nexus_TitleScreen *title,
    Nexus_V1_TitleHostBinding *host, Nexus_V1_TitleSceneBinding *storage,
    const uint8_t *ram, size_t ram_size, int verified)
{
    Nexus_TitleScreen probe;
    if (!title || !host || !storage || !host->scene || !host->dm ||
        !host->camera_parent) return 0;
    /* Check the host and source identities before changing the storage. */
    probe = *title;
    if (!nexus_v1_title_host_bind(&probe, host) ||
        !nexus_v1_title_scene_binding_prepare(storage, host->scene, ram, ram_size,
            verified, host->dm, host->dm_size, host->camera_parent)) return 0;
    host->scene = nexus_v1_title_scene_binding_apply(storage);
    host->verified_scene = storage;
    host->camera = storage->state.camera;
    host->native_menu = host->menu && host->menu->source_display_only;
    nexus_v1_title_menu_publication_init(&host->native_publication);
    title->scene_binding = host;
    return 1;
}

int nexus_v1_title_host_initial_pose(Nexus_V1_TitleHostBinding *host, uint32_t entry_state)
{
    const Nexus_V1_TitleSceneRenderInput *scene;
    const uint8_t *ram;
    Nexus_V1_SceneCamera pose;
    if (!host || !host->verified_scene || !(scene = host->scene) ||
        scene != &host->verified_scene->scene || !scene->work_ram_scene_verified ||
        scene->work_ram_size != 0x100000u || !(ram = scene->work_ram_high) ||
        ram[0x6460c] || ram[0x6460d] || ram[0x6460e] || ram[0x6460f] ||
        !nexus_v1_title_camera_initial_pose(host->dm, host->dm_size, entry_state,
            ram, scene->work_ram_size, 1, &host->camera, &pose)) return 0;
    memcpy(host->position, pose.origin_translation, sizeof(host->position));
    memcpy(host->angles, pose.angles, sizeof(host->angles));
    host->height_offset = 0;
    host->vertical_step = 0;
    return 1;
}

int nexus_v1_title_host_bind_initial_from_loader(Nexus_TitleScreen *title,
    Nexus_V1_TitleHostBinding *host, Nexus_V1_TitleSceneBinding *storage,
    const uint8_t *ram, size_t ram_size, int verified,
    const uint8_t *before, size_t before_size, const uint8_t *after_call,
    size_t after_size)
{
    Nexus_TitleScreen staged_title;
    Nexus_V1_TitleHostBinding staged_host;
    Nexus_V1_TitleSceneBinding staged_scene;
    if (!title || !host || !storage ||
        !nexus_v1_title_initial_projection_matches_ram(host->dm, host->dm_size,
            ram, ram_size, verified)) return 0;
    staged_title = *title;
    staged_host = *host;
    if (!nexus_v1_title_host_bind_from_work_ram(&staged_title, &staged_host,
            &staged_scene, ram, ram_size, verified) ||
        !nexus_v1_title_host_initial_pose_from_loader(&staged_host,
            before, before_size, after_call, after_size)) return 0;
    *storage = staged_scene;
    staged_host.scene = nexus_v1_title_scene_binding_apply(storage);
    staged_host.verified_scene = storage;
    *host = staged_host;
    title->scene_binding = host;
    return 1;
}

int nexus_v1_title_host_initial_pose_from_loader(Nexus_V1_TitleHostBinding *host,
    const uint8_t *before, size_t before_size, const uint8_t *after_call,
    size_t after_size)
{
    uint32_t state;
    if (!host ||
        nexus_v1_title_entry_state_from_loader(host->dm, host->dm_size,
            before, before_size, after_call, after_size, &state) !=
            NEXUS_V1_TITLE_ENTRY_READY) return 0;
    return nexus_v1_title_host_initial_pose(host, state);
}

int nexus_v1_title_host_pose_from_work_ram(Nexus_V1_TitleHostBinding *host)
{
    const Nexus_V1_TitleSceneRenderInput *scene;
    const uint8_t *ram;
    Nexus_V1_SceneCamera pose;
    if (!host || !host->verified_scene || !(scene = host->scene) ||
        scene != &host->verified_scene->scene ||
        !scene->work_ram_scene_verified || scene->work_ram_size != 0x100000U ||
        !(ram = scene->work_ram_high) || ram[0x6460c] || ram[0x6460d] ||
        ram[0x6460e] || ram[0x6460f] ||
        !nexus_v1_title_camera_seed(ram, scene->work_ram_size, 1, &host->camera, &pose))
        return 0;
    memcpy(host->position, pose.origin_translation, sizeof(host->position));
    memcpy(host->angles, pose.angles, sizeof(host->angles));
    host->height_offset = 0;
    host->vertical_step = 0;
    return 1;
}

static const Nexus_V1_TitleSceneRenderInput *title_host_scene_for_pose(
    Nexus_V1_TitleHostBinding *b, Nexus_V1_TitleSceneRenderInput *live_scene,
    int32_t direction[3])
{
    const Nexus_V1_TitleSceneRenderInput *scene;
    Nexus_V1_SceneCamera next_camera;
    if (!b) return NULL;
    scene = b->scene;
    if (b->verified_scene) {
        scene = nexus_v1_title_scene_binding_apply(b->verified_scene);
        if (!scene || !nexus_v1_live_scene_pose(&b->camera, b->position, b->angles,
                b->height_offset, b->vertical_step, &next_camera) ||
            !nexus_v1_scene_light_title_direction(&b->verified_scene->state.light,
                b->angles[1], scene->work_ram_high, scene->work_ram_size, &next_camera,
                b->dm, b->dm_size, b->camera_parent, direction)) return NULL;
        *live_scene = *scene;
        live_scene->direction = direction;
        scene = live_scene;
    }
    return scene;
}

static int title_host_reset_queue(Nexus_V1_TitleHostBinding *b)
{
    Nexus_V1_SceneDrawQueue *q;
    return b && b->workspace && (q = b->workspace->queue) &&
        nexus_v1_scene_draw_queue_init(q, q->heads, q->tails, q->bucket_count,
            q->links, q->faces, q->capacity);
}

int nexus_v1_title_host_render(const Nexus_TitleScreen *title,
    Nexus_V1_TitlePresentationMode mode, uint8_t *rgba, size_t capacity)
{
    Nexus_V1_TitleHostBinding *b;
    Nexus_V1_TitleSceneMenuInput menu;
    const Nexus_V1_TitleSceneMenuInput *bound_menu = NULL;
    Nexus_V1_TitleSceneRenderInput live_scene;
    const Nexus_V1_TitleSceneRenderInput *scene;
    int32_t direction[3];
    if (!title || !(b = title->scene_binding) || !title_host_reset_queue(b) ||
        !(scene = title_host_scene_for_pose(b, &live_scene, direction))) return 0;
    if (mode == NEXUS_V1_TITLE_PRESENTATION_MENU && b->menu) {
        menu = *b->menu;
        if (!menu.title_cg && !menu.title_cg_size) {
            menu.title_cg = title->retail_title_cg;
            menu.title_cg_size = title->retail_title_cg_size;
        }
        bound_menu = &menu;
    }
    return nexus_v1_title_present_rgba(mode, title, scene, b->workspace,
        &b->camera, b->position, b->angles, b->height_offset, b->vertical_step,
        b->dm, b->dm_size, b->camera_parent, b->scene_parent, b->transforms,
        b->transform_capacity, &b->camera, &b->window,
        bound_menu, rgba, capacity);
}

int nexus_v1_title_host_render_configuration(const Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint8_t *rgba, size_t capacity)
{
    Nexus_V1_TitleHostBinding *b;
    Nexus_V1_TitleSceneRenderInput live_scene;
    const Nexus_V1_TitleSceneRenderInput *scene;
    const uint8_t *title_cg;
    size_t title_cg_size;
    int32_t direction[3];
    if (!title || !(b = title->scene_binding) || !b->menu ||
        !title_host_reset_queue(b) ||
        !(scene = title_host_scene_for_pose(b, &live_scene, direction))) return 0;
    title_cg = b->menu->title_cg;
    title_cg_size = b->menu->title_cg_size;
    if (!title_cg && !title_cg_size) {
        title_cg = title->retail_title_cg;
        title_cg_size = title->retail_title_cg_size;
    }
    return nexus_v1_title_present_configuration_rgba(title, state, scene, b->workspace,
        &b->camera, b->position, b->angles, b->height_offset, b->vertical_step,
        b->dm, b->dm_size, b->camera_parent, b->scene_parent, b->transforms,
        b->transform_capacity, &b->camera, &b->window, title_cg,
        title_cg_size, b->menu, rgba, capacity);
}

int nexus_v1_title_host_render_menu(const Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint8_t *rgba, size_t capacity)
{
    Nexus_V1_TitleHostBinding *binding, host;
    Nexus_V1_TitleMenuPublication publication = {0};
    Nexus_V1_TitleSceneMenuInput menu;
    Nexus_TitleScreen staged_title;
    if (!title || !(binding = title->scene_binding) || !binding->native_menu ||
        !binding->verified_scene || !binding->scene || !binding->menu ||
        !state || !state->menu_active || state->configuration_active ||
        state->selection < NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME ||
        state->selection > NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION ||
        !nexus_v1_title_menu_publication_capture_selection(&publication,
            binding->dm, binding->dm_size, binding->scene->work_ram_high,
            binding->scene->work_ram_size, binding->scene->work_ram_scene_verified,
            (unsigned)state->selection, state->marker_clock.frame) ||
        !nexus_v1_title_menu_publication_publish(&publication)) return 0;
    menu = *binding->menu;
    menu.layout = NULL;
    menu.count = 0;
    menu.descriptors = NULL;
    menu.descriptor_size = 0;
    menu.descriptors_verified = 0;
    menu.vram_bus = NULL;
    menu.vram_size = 0;
    menu.publication = &publication;
    host = *binding;
    host.menu = &menu;
    staged_title = *title;
    staged_title.scene_binding = &host;
    if (!nexus_v1_title_host_render(&staged_title, NEXUS_V1_TITLE_PRESENTATION_MENU,
            rgba, capacity)) return 0;
    binding->camera = host.camera;
    binding->window = host.window;
    binding->native_publication = publication;
    return 1;
}
