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

/* Render the source-bound regional title NBG0 and Start sprite. Transparent
 * NBG0 pixels use the current black title underlay. Failure leaves the
 * framebuffer unchanged. */
int nexus_v1_retail_title_prompt_render(const Nexus_TitleScreen *title,
                                       Nexus_Framebuffer *framebuffer);

/* Overlay the title NBG0 and Start sprite on an existing native RGBA32
 * scene. Transparent NBG0 and sprite texels preserve the scene. The caller
 * must supply the matching VDP1 underlay. Failure leaves it unchanged. */
int nexus_v1_retail_title_prompt_overlay_rgba(const Nexus_TitleScreen *title,
                                              uint8_t *rgba, size_t capacity);

/* Overlay only the Start sprite on a composed title scene whose NBG0 is
 * already present. Transparent texels preserve the scene. */
int nexus_v1_retail_title_prompt_sprite_overlay_rgba(const Nexus_TitleScreen *title,
    uint8_t *rgba, size_t capacity);

/* Compose against the supplied host underlay directly into RGBA32 storage.
 * The underlay remains unchanged. Failure leaves the output unchanged. */
int nexus_v1_retail_title_menu_render_rgba(const Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, Nexus_Framebuffer *underlay,
    int animation_frame, uint8_t *rgba, size_t capacity);

/* Overlay the admitted menu or Configuration page on a native RGBA32
 * scene in place. Transparent pixels retain the supplied scene. Failure
 * leaves the scene unchanged. */
int nexus_v1_retail_title_menu_overlay_rgba(const Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, int animation_frame,
    uint8_t *rgba, size_t capacity);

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
