#ifndef NEXUS_V1_RETAIL_TITLE_MENU_RENDERER_H
#define NEXUS_V1_RETAIL_TITLE_MENU_RENDERER_H

#include "nexus_v1_retail_title_menu.h"
#include "nexus_v1_rasterizer.h"
#include "nexus_v1_title.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Draw the source-bound menu into an indexed framebuffer when its visible
 * colours fit in 256 entries. Failure leaves the framebuffer unchanged. */
int nexus_v1_retail_title_menu_render(const Nexus_TitleScreen *title,
                                     const Nexus_V1_RetailTitleMenuState *state,
                                     Nexus_Framebuffer *framebuffer,
                                     int animation_frame);

/* Compose against the supplied host underlay directly into RGBA32 storage.
 * The underlay remains unchanged. Failure leaves the output unchanged. */
int nexus_v1_retail_title_menu_render_rgba(const Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, Nexus_Framebuffer *underlay,
    int animation_frame, uint8_t *rgba, size_t capacity);

/* Render the admitted menu with its host title underlay at 320x224.
 * The caller supplies RGBA32 storage. Failure leaves it unchanged. */
int nexus_v1_retail_title_menu_render_native_rgba(
    const Nexus_TitleScreen *title, const Nexus_V1_RetailTitleMenuState *state,
    int animation_frame, uint8_t *rgba, size_t capacity);

/* Present the source-bound boot title at its native 320x224 size.
 * Warning frames and incomplete MAPD sources are rejected without output. */
int nexus_v1_title_render_boot_rgba(const Nexus_TitleScreen *title,
                                  int boot_frame, uint8_t *rgba, size_t capacity);

#ifdef __cplusplus
}
#endif

#endif
