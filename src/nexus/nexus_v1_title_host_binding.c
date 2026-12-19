#include "nexus_v1_title_host_binding.h"
#include "nexus_v1_dungeon.h"
#include "nexus_v1_live_scene_pose.h"
#include <limits.h>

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
    title->scene_binding = host;
    return 1;
}

int nexus_v1_title_host_render(const Nexus_TitleScreen *title,
    Nexus_V1_TitlePresentationMode mode, uint8_t *rgba, size_t capacity)
{
    Nexus_V1_TitleHostBinding *b;
    Nexus_V1_SceneDrawQueue *q;
    const Nexus_V1_TitleSceneRenderInput *scene;
    Nexus_V1_TitleSceneRenderInput live_scene;
    Nexus_V1_SceneCamera next_camera;
    int32_t direction[3];
    if (!title || !(b = title->scene_binding) || !b->workspace ||
        !(q = b->workspace->queue) ||
        !nexus_v1_scene_draw_queue_init(q, q->heads, q->tails, q->bucket_count,
            q->links, q->faces, q->capacity)) return 0;
    scene = b->scene;
    if (b->verified_scene) {
        scene = nexus_v1_title_scene_binding_apply(b->verified_scene);
        if (!scene || !nexus_v1_live_scene_pose(&b->camera, b->position, b->angles,
                b->height_offset, b->vertical_step, &next_camera) ||
            !nexus_v1_scene_light_direction(&b->verified_scene->state.light, &next_camera,
                b->dm, b->dm_size, b->camera_parent, direction)) return 0;
        live_scene = *scene;
        live_scene.direction = direction;
        scene = &live_scene;
    }
    return nexus_v1_title_present_rgba(mode, title, scene, b->workspace,
        &b->camera, b->position, b->angles, b->height_offset, b->vertical_step,
        b->dm, b->dm_size, b->camera_parent, b->scene_parent, b->transforms,
        b->transform_capacity, &b->camera, &b->window,
        mode == NEXUS_V1_TITLE_PRESENTATION_MENU ? b->menu : NULL, rgba, capacity);
}
