#include "nexus_v1_title_menu_publication.h"

#include <string.h>

void nexus_v1_title_menu_publication_init(Nexus_V1_TitleMenuPublication *state)
{
    if (state) memset(state, 0, sizeof(*state));
}

int nexus_v1_title_menu_publication_capture(
    Nexus_V1_TitleMenuPublication *state, const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int scene_verified)
{
    Nexus_V1_TitleMenuPublicationSnapshot staged;
    if (!state ||
        !nexus_v1_title_menu_layout_from_work_ram(dm, dm_size, ram, ram_size,
            scene_verified, staged.layout, NEXUS_V1_TITLE_MENU_SPRITE_COUNT) ||
        !nexus_v1_title_menu_descriptors_from_work_ram(staged.layout,
            NEXUS_V1_TITLE_MENU_SPRITE_COUNT, ram, ram_size, scene_verified,
            staged.descriptors, sizeof(staged.descriptors))) return 0;
    state->pending = staged;
    state->has_pending = 1;
    return 1;
}

int nexus_v1_title_menu_publication_capture_selection(
    Nexus_V1_TitleMenuPublication *state, const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified,
    unsigned int row, unsigned int frame)
{
    Nexus_V1_TitleMenuPublicationSnapshot staged;
    if (!state || !verified ||
        !nexus_v1_title_menu_layout(dm, dm_size, row, frame, staged.layout,
            NEXUS_V1_TITLE_MENU_SPRITE_COUNT) ||
        !nexus_v1_title_menu_descriptors_from_work_ram(staged.layout,
            NEXUS_V1_TITLE_MENU_SPRITE_COUNT, ram, ram_size, verified,
            staged.descriptors, sizeof(staged.descriptors))) return 0;
    state->pending = staged;
    state->has_pending = 1;
    return 1;
}

int nexus_v1_title_menu_publication_publish(Nexus_V1_TitleMenuPublication *state)
{
    if (!state || !state->has_pending) return 0;
    state->display = state->pending;
    state->has_display = 1;
    state->has_pending = 0;
    return 1;
}

int nexus_v1_title_menu_publication_display(
    const Nexus_V1_TitleMenuPublication *state,
    Nexus_V1_TitleMenuPublicationSnapshot *output)
{
    if (!state || !output || !state->has_display) return 0;
    *output = state->display;
    return 1;
}
