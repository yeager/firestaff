#ifndef NEXUS_V1_RETAIL_TITLE_MENU_RENDERER_H
#define NEXUS_V1_RETAIL_TITLE_MENU_RENDERER_H

#include "nexus_v1_retail_title_menu.h"
#include "nexus_v1_rasterizer.h"
#include "nexus_v1_title.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Draw only the Japanese and English title-menu layouts and the regional
 * Configuration foreground authenticated against retail TITLE.BIN, captured
 * CRAM, placement and screenshot pixels. The Configuration text spans are
 * byte-identical in both admitted regional files. The authenticated Japanese
 * layout can also draw the retained NBG0 endpoint over black. Other VDP1
 * scene draws and intermediate VDP2 state remain unbound. Returns 1 only when
 * a retained layout was consumed. */
int nexus_v1_retail_title_menu_render(const Nexus_TitleScreen *title,
                                     const Nexus_V1_RetailTitleMenuState *state,
                                     Nexus_Framebuffer *framebuffer,
                                     int animation_frame);

/* Render an admitted Japanese or English menu at 320x224.
 * English menus retain the source-bound MAPD base used by the host route.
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
