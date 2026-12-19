#ifndef NEXUS_V1_TITLE_MENU_PUBLICATION_H
#define NEXUS_V1_TITLE_MENU_PUBLICATION_H

#include "nexus_v1_title_menu_layout.h"

/* Owned copies of the layout and descriptor bytes used at command build.
 * Descriptor addresses remain Saturn addresses and do not own VRAM or CRAM. */
typedef struct {
    Nexus_V1_TitleMenuLayoutSprite layout[NEXUS_V1_TITLE_MENU_SPRITE_COUNT];
    uint8_t descriptors[NEXUS_V1_TITLE_MENU_SPRITE_COUNT * 10U];
} Nexus_V1_TitleMenuPublicationSnapshot;

typedef struct {
    Nexus_V1_TitleMenuPublicationSnapshot pending, display;
    int has_pending, has_display;
} Nexus_V1_TitleMenuPublication;

/* Initialize before use. The caller supplies the actual command-build and
 * publication boundaries. No frame number or timing relationship is inferred. */
void nexus_v1_title_menu_publication_init(Nexus_V1_TitleMenuPublication *state);

/* Capture the active Japanese layout and its validated descriptors from work
 * RAM. On failure both slots remain unchanged. scene_verified must come from
 * the caller's scene admission. This replaces any unpublished pending snapshot. */
int nexus_v1_title_menu_publication_capture(
    Nexus_V1_TitleMenuPublication *state, const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int scene_verified);

/* Stage a host selection and marker using the authenticated retail layout
 * and the scene's verified descriptor table. No work RAM is modified. */
int nexus_v1_title_menu_publication_capture_selection(
    Nexus_V1_TitleMenuPublication *state, const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int scene_verified,
    unsigned int selected_row, unsigned int marker_frame);

/* Publish the pending snapshot and consume it. Failure leaves display intact. */
int nexus_v1_title_menu_publication_publish(Nexus_V1_TitleMenuPublication *state);

/* Copy the last published snapshot. Failure leaves output unchanged. */
int nexus_v1_title_menu_publication_display(
    const Nexus_V1_TitleMenuPublication *state,
    Nexus_V1_TitleMenuPublicationSnapshot *output);

#endif
