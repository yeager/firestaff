#ifndef CSB_V1_MAGIC_MAP_PRESENTATION_PC34_COMPAT_H
#define CSB_V1_MAGIC_MAP_PRESENTATION_PC34_COMPAT_H

#include <stdint.h>

enum {
    CSB_MAGIC_MAP_PANEL_WIDTH = 144,
    CSB_MAGIC_MAP_PANEL_HEIGHT = 73,
    CSB_MAGIC_MAP_PANEL_PIXELS = CSB_MAGIC_MAP_PANEL_WIDTH * CSB_MAGIC_MAP_PANEL_HEIGHT
};

/* Indexed C024/C101 overlay. Coverage is separate from the palette index so
 * transparent pixels preserve the underlying viewport and inventory. */
typedef struct CSB_MagicMapRaster {
    uint8_t pixels[CSB_MAGIC_MAP_PANEL_PIXELS];
    uint8_t coverage[CSB_MAGIC_MAP_PANEL_PIXELS];
} CSB_MagicMapRaster;

/* Zero-initialize before the first event. */
typedef struct CSB_MagicMapPresentation {
    CSB_MagicMapRaster raster;
    uint64_t generation;
    int valid;
} CSB_MagicMapPresentation;

typedef struct CSB_MagicMapRandom {
    uint32_t seed;
    uint32_t draws;
} CSB_MagicMapRandom;

/* CHAMDRAW.C F0292 and GAMELOOP.C:101-108 refresh the inventory
 * panel; PANEL.C F0347 and F0342 can also draw it synchronously.
 * These are source events, not host-frame notifications. */
typedef enum CSB_MagicMapSourceEvent {
    CSB_MAGIC_MAP_F0347_OPEN_OR_CHANGE = 1,
    CSB_MAGIC_MAP_F0342_DIRECT = 2,
    CSB_MAGIC_MAP_F0292_REFRESH = 3
} CSB_MagicMapSourceEvent;

/* Panel branch of CHAMDRAW.C F0292:1060-1078. Other champion
 * attribute processing and clearing remain owned by the caller. */
typedef enum CSB_PanelDrawRoute {
    CSB_PANEL_NO_DRAW = 0,
    CSB_PANEL_F0345_FOOD,
    CSB_PANEL_F0351_STATISTICS,
    CSB_PANEL_F0342_LEADER_OBJECT,
    CSB_PANEL_F0347_ACTION_HAND
} CSB_PanelDrawRoute;
typedef struct CSB_F0292PanelInput {
    uint16_t champion_attributes;
    int is_inventory_champion;
    int pressing_mouth;
    int pressing_eye;
    int leader_empty_handed;
    int panel_content; /* source G0424, not a host panel enum */
} CSB_F0292PanelInput;
CSB_PanelDrawRoute csb_v1_f0292_panel_route_pc34_compat(
    const CSB_F0292PanelInput *input);

/* BASE.C F0029 updates G0349 once per call, modulo 2^32. */
int16_t csb_v1_magic_map_random_four_pc34_compat(void *random);

/* Render one actual source event, never a host repaint. The renderer starts
 * with an empty overlay and must use the supplied RNG for F0804 random icons.
 * On failure the previous raster and native seed are unchanged. The caller
 * owns source-event scheduling and native map selection/restoration. */
typedef int (*CSB_MagicMapCompose)(void *context, CSB_MagicMapRaster *raster,
                                   CSB_MagicMapRandom *random);
int csb_v1_magic_map_present_event_pc34_compat(
    CSB_MagicMapPresentation *presentation, CSB_MagicMapSourceEvent event,
    uint32_t *native_seed, CSB_MagicMapCompose compose, void *context);

/* Repaint only copies covered pixels. It cannot consume native RNG. */
int csb_v1_magic_map_repaint_pc34_compat(
    const CSB_MagicMapPresentation *presentation, uint8_t *destination,
    int width, int height, int x, int y);
void csb_v1_magic_map_invalidate_pc34_compat(CSB_MagicMapPresentation *presentation);

#endif
