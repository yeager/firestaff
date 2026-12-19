#include "nexus_v1_title_host_binding.h"
#include "nexus_v1_dungeon.h"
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

int nexus_v1_title_host_render(const Nexus_TitleScreen *title,
    Nexus_V1_TitlePresentationMode mode, uint8_t *rgba, size_t capacity)
{
    Nexus_V1_TitleHostBinding *b;
    Nexus_V1_SceneDrawQueue *q;
    if (!title || !(b = title->scene_binding) || !b->workspace ||
        !(q = b->workspace->queue) ||
        !nexus_v1_scene_draw_queue_init(q, q->heads, q->tails, q->bucket_count,
            q->links, q->faces, q->capacity)) return 0;
    return nexus_v1_title_present_rgba(mode, title, b->scene, b->workspace,
        &b->camera, b->position, b->angles, b->height_offset, b->vertical_step,
        b->dm, b->dm_size, b->camera_parent, b->scene_parent, b->transforms,
        b->transform_capacity, &b->camera, &b->window,
        mode == NEXUS_V1_TITLE_PRESENTATION_MENU ? b->menu : NULL, rgba, capacity);
}
