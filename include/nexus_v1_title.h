#ifndef NEXUS_V1_TITLE_H
#define NEXUS_V1_TITLE_H

#include "nexus_v1_engine.h"
#include "nexus_v1_rasterizer.h"
#include "nexus_v1_title_sequence.h"
#include "nexus_v1_title_menu_layout.h"
#include <stddef.h>
#include <stdint.h>

enum {
    NEXUS_V1_TITLE_RENDER_MAX_RECTS = 40,
    NEXUS_V1_TITLE_MAP_COUNT = 5,
    NEXUS_V1_TITLE_MAP_CELLS = 64 * 28,
    NEXUS_V1_TITLE_MAP_CELL_BYTES = NEXUS_V1_TITLE_MAP_CELLS * 4,
    NEXUS_V1_TITLE_MAP_WIDTH = 512,
    NEXUS_V1_TITLE_MAP_HEIGHT = 224
};

typedef enum {
    NEXUS_V1_TITLE_RENDER_PLAN_TITLE_ART = 0,
    NEXUS_V1_TITLE_RENDER_PLAN_WARNING_ART = 1
} Nexus_V1_TitleRenderPlanKind;

typedef struct {
    int x;
    int y;
    int w;
    int h;
    uint8_t color;
} Nexus_V1_TitleRenderRect;

typedef struct {
    Nexus_V1_TitleRenderPlanKind kind;
    Nexus_V1_BootPhase boot_phase;
    int input_frame;
    int frame_in_phase;
    int title_frame;
    int reveal_y0;
    int reveal_y1;
    uint8_t edge_color;
    int copy_width;
    int copy_height;
    int pulse;
    int prompt_visible;
    uint8_t prompt_base_color;
    Nexus_V1_TitleRenderRect rects[NEXUS_V1_TITLE_RENDER_MAX_RECTS];
    int rect_count;
} Nexus_V1_TitleRenderPlan;

typedef struct {
    uint8_t *pixels;
    int width;
    int height;
    int loaded;
    uint8_t *warning_pixels;
    int warning_width;
    int warning_height;
    int warning_loaded;
    uint32_t warning_palette_rgba[256];
    int warning_palette_loaded;
    uint8_t *decoded_map_pixels[NEXUS_V1_TITLE_MAP_COUNT];
    uint16_t decoded_map_palette[16];
    /* Per-map raw MAPD receipts. The second cell word's high bits are kept
     * opaque until a Saturn VDP2 consumer assigns their meaning. */
    uint32_t decoded_map_source_offsets[NEXUS_V1_TITLE_MAP_COUNT];
    uint32_t decoded_map_cell_bytes[NEXUS_V1_TITLE_MAP_COUNT];
    uint16_t decoded_map_tile_min[NEXUS_V1_TITLE_MAP_COUNT];
    uint16_t decoded_map_tile_max[NEXUS_V1_TITLE_MAP_COUNT];
    uint16_t decoded_map_word0_or[NEXUS_V1_TITLE_MAP_COUNT];
    uint16_t decoded_map_word1_or[NEXUS_V1_TITLE_MAP_COUNT];
    uint16_t decoded_map_word1_attribute_or[NEXUS_V1_TITLE_MAP_COUNT];
    uint64_t decoded_map_cell_fnv1a64[NEXUS_V1_TITLE_MAP_COUNT];
    int decoded_map_count;
    int decoded_map_source_bound;
    /* Authentic regional retail TITLE.BIN retained only when its complete
     * byte fingerprint matches an admitted sprite-capture corpus. */
    uint8_t *retail_menu_source_bytes;
    size_t retail_menu_source_size;
    int retail_menu_source_region;
    /* Menu geometry decoded from the authenticated shared DM.BIN table. */
    Nexus_V1_TitleMenuLayoutSprite
        retail_menu_layout[3][NEXUS_V1_TITLE_MENU_SPRITE_COUNT];
    int retail_menu_layout_valid;
    /* Authenticated regional NBG0 bitmap, in Saturn byte order. */
    uint8_t *retail_menu_nbg0_bitmap;
    /* Optional caller-owned live scene binding. Detach before destroying it. */
    struct Nexus_V1_TitleHostBinding *scene_binding;
    /* Optional session owned and released by the title. */
    struct Nexus_V1_TitleSession *owned_scene_session;
    /* Owned authenticated TITLE.CG member for the source display upload. */
    uint8_t *retail_title_cg;
    size_t retail_title_cg_size;
} Nexus_TitleScreen;

enum {
    NEXUS_V1_TITLE_MENU_SOURCE_NONE = 0,
    NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE = 1,
    NEXUS_V1_TITLE_MENU_SOURCE_ENGLISH = 2,
    NEXUS_V1_TITLE_MENU_SOURCE_FRENCH = 3
};

/* DMWeb TITLE.BIN MAPD/TIBG composition: five 64x28 maps selecting the
 * 8x8 4bpp tiles stored in TITLE.CG.  This is a source-format decoder only;
 * it does not claim a Saturn VDP1/VDP2 presentation rectangle. */
int nexus_v1_title_bin_is_retail(const uint8_t *data, int size);
/* Transfer one authenticated MAPD plane and its palette into separate
 * Saturn bus-order VDP2 VRAM and CRAM images. Other bytes remain unchanged.
 * The source and destinations must not overlap. This models the observed
 * transfer endpoint, without selecting a display mode or advancing time. */
int nexus_v1_title_mapd_upload(const uint8_t *mapd, size_t mapd_size,
    unsigned plane, uint8_t *vram, size_t vram_size, uint8_t *cram, size_t cram_size);
/* Copy the authenticated MAPD palette to CRAM bank two. */
int nexus_v1_title_mapd_palette(const uint8_t *mapd, size_t mapd_size,
    uint8_t *cram, size_t cram_size);
int nexus_v1_title_decode_mapd(const uint8_t *mapd, size_t mapd_size,
                               const uint8_t *title_cg,
                               size_t title_cg_bytes,
                               Nexus_TitleScreen *title);

int nexus_title_load(Nexus_TitleScreen *title, Nexus_V1_Engine *engine);
void nexus_title_free(Nexus_TitleScreen *title);
int nexus_title_min_boot_frames(void);
int nexus_title_start_ready_frames(void);
int nexus_title_boot_warning_frames(void);
int nexus_title_boot_start_ready_frames(void);
int nexus_title_boot_reveal_complete(int frame);
int nexus_title_start_ready(int frame);
int nexus_title_full_boot_start_ready(int frame);
int nexus_v1_title_build_render_plan(const Nexus_TitleScreen *title,
                                     int frame,
                                     Nexus_V1_TitleRenderPlan *out_plan);
void nexus_render_title(const Nexus_TitleScreen *title,
                        Nexus_Framebuffer *fb,
                        int frame);
/* Render the title portion of the boot timeline using boot-global frames.
 * An unavailable title or invalid frame leaves the framebuffer unchanged. */
int nexus_render_boot_title_frame(const Nexus_TitleScreen *title,
                                  Nexus_Framebuffer *fb,
                                  int boot_frame);

#endif
