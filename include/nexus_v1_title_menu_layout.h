#ifndef NEXUS_V1_TITLE_MENU_LAYOUT_H
#define NEXUS_V1_TITLE_MENU_LAYOUT_H

#include <stddef.h>
#include <stdint.h>

#define NEXUS_V1_TITLE_MENU_SPRITE_COUNT 5
#define NEXUS_V1_TITLE_MENU_MARKER_FRAMES 15

typedef struct {
    uint16_t sprite_id;
    int16_t x, y;
    uint16_t width, height;
    uint16_t control_flags;
} Nexus_V1_TitleMenuLayoutSprite;

/* Decode the Japanese DM.BIN's three-row menu table in SH-2 emission order.
 * selected_row and marker_frame must come from the caller's live menu state.
 * Marker dimensions are the observed 24x24 descriptor dimensions. The result
 * identifies sprite IDs, not their runtime VDP1 allocations. Failure leaves
 * output unchanged. */
int nexus_v1_title_menu_layout(
    const uint8_t *dm_bin, size_t dm_size, unsigned int selected_row,
    unsigned int marker_frame, Nexus_V1_TitleMenuLayoutSprite *output,
    size_t output_count);

#endif
