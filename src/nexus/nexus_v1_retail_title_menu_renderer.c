#include "nexus_v1_retail_title_menu_renderer.h"
#include "nexus_v1_title_nbg0_source.h"
#include "nexus_v1_title_host_binding.h"
#include "nexus_v1_title_session.h"

#include <string.h>
#include <limits.h>
#include <stdlib.h>

enum {
    NEXUS_TITLE_BIN_BYTES = 112216,
    NEXUS_TITLE_MENU_ICON_COLOR_BASE = 224,
    NEXUS_TITLE_MENU_INACTIVE_TEXT_COLOR_BASE = 208,
    NEXUS_TITLE_MENU_TEXT_COLOR_BASE = 240
};

enum {
    NEXUS_TITLE_NBG0_HIDDEN = 0,
    NEXUS_TITLE_NBG0_MENU = 1,
    NEXUS_TITLE_NBG0_PROMPT = 2
};

#define NEXUS_TITLE_BIN_ENGLISH_FNV1A64 UINT64_C(0xf512153befe61770)
#define NEXUS_TITLE_BIN_JAPANESE_FNV1A64 UINT64_C(0x064414f722d0409c)
#define NEXUS_TITLE_BIN_FRENCH_FNV1A64 UINT64_C(0xf65c7ba80016f715)

typedef struct {
    uint32_t source_offset;
    uint16_t width;
    uint16_t height;
    int16_t x;
    int16_t y;
    uint32_t palette_offset;
    uint8_t colour_base;
    uint8_t flip_x;
} Nexus_V1_RetailTitleMenuSprite;

static uint16_t read_be16(const uint8_t *bytes);
static int render_nbg0_menu(const Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuSprite *sprites, size_t count,
    Nexus_Framebuffer *framebuffer, int show_nbg0, uint8_t *rgba, int preserve_scene);

static int render_retail_configuration_page(
    const Nexus_TitleScreen *title,
    const uint8_t *source,
    size_t source_size,
    const Nexus_V1_RetailTitleMenuState *state,
    Nexus_Framebuffer *framebuffer, uint8_t *rgba, int preserve_scene)
{
    Nexus_V1_RetailTitleMenuSprite sprites[18];
    const uint32_t active_palette = 0x170aa;
    const uint32_t inactive_palette = 0x172d2;
    const int row_y[] = {60, 83, 106, 128, 175};
    const int marker_right_x[] = {234, 295, 271, 233, 68};
    size_t count = 0;
    size_t index;
    uint32_t music_on_palette = state->music_enabled ? active_palette : inactive_palette;
    uint32_t music_off_palette = state->music_enabled ? inactive_palette : active_palette;
    uint8_t music_on_base = state->music_enabled
                                ? NEXUS_TITLE_MENU_TEXT_COLOR_BASE
                                : NEXUS_TITLE_MENU_INACTIVE_TEXT_COLOR_BASE;
    uint8_t music_off_base = state->music_enabled
                                 ? NEXUS_TITLE_MENU_INACTIVE_TEXT_COLOR_BASE
                                 : NEXUS_TITLE_MENU_TEXT_COLOR_BASE;
    uint32_t sound_mono_palette = state->stereo_enabled ? inactive_palette : active_palette;
    uint32_t sound_stereo_palette = state->stereo_enabled ? active_palette : inactive_palette;
    uint8_t sound_mono_base = state->stereo_enabled
                                  ? NEXUS_TITLE_MENU_INACTIVE_TEXT_COLOR_BASE
                                  : NEXUS_TITLE_MENU_TEXT_COLOR_BASE;
    uint8_t sound_stereo_base = state->stereo_enabled
                                    ? NEXUS_TITLE_MENU_TEXT_COLOR_BASE
                                    : NEXUS_TITLE_MENU_INACTIVE_TEXT_COLOR_BASE;
    uint32_t level_normal_palette = state->easy_level_enabled ? inactive_palette : active_palette;
    uint32_t level_easy_palette = state->easy_level_enabled ? active_palette : inactive_palette;
    uint8_t level_normal_base = state->easy_level_enabled
                                   ? NEXUS_TITLE_MENU_INACTIVE_TEXT_COLOR_BASE
                                   : NEXUS_TITLE_MENU_TEXT_COLOR_BASE;
    uint8_t level_easy_base = state->easy_level_enabled
                                  ? NEXUS_TITLE_MENU_TEXT_COLOR_BASE
                                  : NEXUS_TITLE_MENU_INACTIVE_TEXT_COLOR_BASE;
    uint32_t gauge_on_palette = state->monster_gauge_enabled ? active_palette : inactive_palette;
    uint32_t gauge_off_palette = state->monster_gauge_enabled ? inactive_palette : active_palette;
    uint8_t gauge_on_base = state->monster_gauge_enabled
                                ? NEXUS_TITLE_MENU_TEXT_COLOR_BASE
                                : NEXUS_TITLE_MENU_INACTIVE_TEXT_COLOR_BASE;
    uint8_t gauge_off_base = state->monster_gauge_enabled
                                 ? NEXUS_TITLE_MENU_INACTIVE_TEXT_COLOR_BASE
                                 : NEXUS_TITLE_MENU_TEXT_COLOR_BASE;
    size_t marker_image, marker_palette;

    if (state->configuration_row < NEXUS_V1_RETAIL_CONFIGURATION_MUSIC ||
        state->configuration_row > NEXUS_V1_RETAIL_CONFIGURATION_EXIT ||
        (state->music_enabled != 0 && state->music_enabled != 1) ||
        (state->stereo_enabled != 0 && state->stereo_enabled != 1) ||
        (state->easy_level_enabled != 0 && state->easy_level_enabled != 1) ||
        (state->monster_gauge_enabled != 0 && state->monster_gauge_enabled != 1) ||
        !nexus_v1_title_menu_marker_span(state->marker_clock.frame,
                                       &marker_image, &marker_palette)) return 0;

#define ADD_CONFIG_SPRITE(offset, w, h, x, y, palette, base, flip) \
    do { \
        sprites[count++] = (Nexus_V1_RetailTitleMenuSprite){ \
            (offset), (w), (h), (x), (y), (palette), (base), (flip) \
        }; \
    } while (0)

#define ADD_CONFIG_OPTION(offset, option, palette, base) \
    do { \
        const Nexus_V1_RetailConfigurationOption *rect = \
            &nexus_v1_retail_configuration_options[option]; \
        ADD_CONFIG_SPRITE(offset, rect->width, rect->height, rect->x, rect->y, \
                          palette, base, 0); \
    } while (0)

    ADD_CONFIG_SPRITE(0x1a592,232,37,45,20,active_palette,
                      NEXUS_TITLE_MENU_TEXT_COLOR_BASE,0);
    ADD_CONFIG_SPRITE(0x170ca,56,18,31,65,0x170aa,
                      NEXUS_TITLE_MENU_TEXT_COLOR_BASE,0);
    ADD_CONFIG_OPTION(0x172f2,NEXUS_V1_CONFIG_MUSIC_ON,music_on_palette,music_on_base);
    ADD_CONFIG_OPTION(0x1748a,NEXUS_V1_CONFIG_MUSIC_OFF,music_off_palette,music_off_base);
    ADD_CONFIG_SPRITE(0x1787e,56,17,31,88,0x170aa,
                      NEXUS_TITLE_MENU_TEXT_COLOR_BASE,0);
    ADD_CONFIG_OPTION(0x17a8a,NEXUS_V1_CONFIG_SOUND_MONO,sound_mono_palette,sound_mono_base);
    ADD_CONFIG_OPTION(0x17dea,NEXUS_V1_CONFIG_SOUND_STEREO,sound_stereo_palette,sound_stereo_base);
    ADD_CONFIG_SPRITE(0x183f2,104,16,29,111,0x170aa,
                      NEXUS_TITLE_MENU_TEXT_COLOR_BASE,0);
    ADD_CONFIG_OPTION(0x18762,NEXUS_V1_CONFIG_LEVEL_NORMAL,level_normal_palette,level_normal_base);
    ADD_CONFIG_OPTION(0x18a9a,NEXUS_V1_CONFIG_LEVEL_EASY,level_easy_palette,level_easy_base);
    ADD_CONFIG_SPRITE(0x19132,128,18,31,132,0x170aa,
                      NEXUS_TITLE_MENU_TEXT_COLOR_BASE,0);
    ADD_CONFIG_OPTION(0x195e2,NEXUS_V1_CONFIG_GAUGE_ON,gauge_on_palette,gauge_on_base);
    ADD_CONFIG_OPTION(0x1977a,NEXUS_V1_CONFIG_GAUGE_OFF,gauge_off_palette,gauge_off_base);
    ADD_CONFIG_SPRITE(0x1a40e,40,17,31,179,0x170aa,
                      NEXUS_TITLE_MENU_TEXT_COLOR_BASE,0);
    if (state->configuration_row <= NEXUS_V1_RETAIL_CONFIGURATION_EXIT) {
        int marker_y = row_y[state->configuration_row];
        ADD_CONFIG_SPRITE(marker_image,24,24,10,marker_y,
                          marker_palette,
                          NEXUS_TITLE_MENU_ICON_COLOR_BASE,0);
        ADD_CONFIG_SPRITE(marker_image,24,24,
                          marker_right_x[state->configuration_row],marker_y,
                          marker_palette,
                          NEXUS_TITLE_MENU_ICON_COLOR_BASE,1);
    }
#undef ADD_CONFIG_OPTION
#undef ADD_CONFIG_SPRITE

    if (count > sizeof(sprites) / sizeof(sprites[0])) {
        return 0;
    }
    /* CNFD records precede each configuration image by 46 bytes. The
     * Japanese, English and French retail files share these record IDs and
     * dimensions while their image pixels may differ. Verify the source
     * headers before modifying the framebuffer. */
    {
        static const uint32_t record_ids[] = {
            32U, 1U, 2U, 4U, 7U, 8U, 10U, 13U, 14U, 16U, 19U, 20U, 22U, 31U
        };
        if (count != sizeof(record_ids) / sizeof(record_ids[0]) + 2U)
            return 0;
        for (index = 0; index < sizeof(record_ids) / sizeof(record_ids[0]); ++index) {
            const size_t image = sprites[index].source_offset;
            const uint8_t *header;
            uint32_t id;
            if (image < 46U || image > source_size) return 0;
            header = source + image - 46U;
            id = ((uint32_t)header[4] << 24U) |
                 ((uint32_t)header[5] << 16U) |
                 ((uint32_t)header[6] << 8U) | header[7];
            if (memcmp(header, "CNFD", 4U) != 0 ||
                id != record_ids[index] || memcmp(header + 8U, "pp", 2U) != 0 ||
                read_be16(header + 10U) != sprites[index].width ||
                read_be16(header + 12U) != sprites[index].height)
                return 0;
        }
    }
    if (!title->retail_menu_layout_valid || !title->retail_menu_nbg0_bitmap)
        return 0;
    /* NBG0 remains in VRAM but has priority zero on Configuration. */
    return render_nbg0_menu(title, sprites, count, framebuffer, 0, rgba, preserve_scene);
}

static uint16_t read_be16(const uint8_t *bytes)
{
    return (uint16_t)(((uint16_t)bytes[0] << 8) | bytes[1]);
}

static uint64_t fnv1a64(const uint8_t *bytes, size_t size)
{
    uint64_t value = UINT64_C(1469598103934665603);
    size_t index;
    for (index = 0; index < size; ++index) {
        value ^= bytes[index];
        value *= UINT64_C(1099511628211);
    }
    return value;
}

/* English and French retail share the start program and DM.BIN. Their
 * TITLE.BIN files carry localized sprite pixels at the same offsets. */
static int western_title_source_matches(int region, uint64_t hash)
{
    return (region == NEXUS_V1_TITLE_MENU_SOURCE_ENGLISH &&
            hash == NEXUS_TITLE_BIN_ENGLISH_FNV1A64) ||
           (region == NEXUS_V1_TITLE_MENU_SOURCE_FRENCH &&
            hash == NEXUS_TITLE_BIN_FRENCH_FNV1A64);
}

static uint8_t blend_channel_over_black(uint16_t bgr555, unsigned shift)
{
    unsigned component = ((unsigned)bgr555 >> shift) & 31U;
    /* Captured Japanese and English menu sprites use VDP1 colour calculation
     * ratio 31/32 over the authenticated black back-screen at visible texels. */
    return (uint8_t)(((component << 3U) * 31U) / 32U);
}

/* The host framebuffer is indexed. Preserve the observed NBG0 colours and
 * the active menu's sprite colours in a single palette when they fit.
 * This reconstructs the NBG0 endpoint over black. Other VDP1 scene draws
 * and intermediate VDP2 writes remain independently owned.
 */
static int intern_title_colour(uint32_t colour, uint32_t palette[256],
                               size_t *count, uint8_t *index)
{
    size_t i;
    for (i = 0; i < *count; ++i) {
        if (palette[i] == colour) {
            *index = (uint8_t)i;
            return 1;
        }
    }
    if (*count == 256U) return 0;
    palette[*count] = colour;
    *index = (uint8_t)(*count);
    ++*count;
    return 1;
}

static uint32_t title_colour(uint16_t word)
{
    return UINT32_C(0xff000000) |
        ((uint32_t)blend_channel_over_black(word, 0) << 16U) |
        ((uint32_t)blend_channel_over_black(word, 5) << 8U) |
        blend_channel_over_black(word, 10);
}

static uint32_t title_colour_unblended(uint16_t word)
{
    return UINT32_C(0xff000000) | ((uint32_t)(word & 31U) << 19U) |
        ((uint32_t)((word >> 5U) & 31U) << 11U) |
        ((uint32_t)((word >> 10U) & 31U) << 3U);
}

/* Ymir's normal colour calculation uses the top layer's 31/32 ratio.
 * Work in unsigned channels to preserve the renderer's rounding. */
static void title_blend_rgba(uint8_t *pixel, uint32_t top, const uint8_t *bottom)
{
    pixel[0] = (uint8_t)((31U * ((top >> 16U) & 255U) + bottom[0]) >> 5U);
    pixel[1] = (uint8_t)((31U * ((top >> 8U) & 255U) + bottom[1]) >> 5U);
    pixel[2] = (uint8_t)((31U * (top & 255U) + bottom[2]) >> 5U);
    pixel[3] = 255U;
}

static int render_nbg0_menu(const Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuSprite *sprites, size_t count,
    Nexus_Framebuffer *framebuffer, int show_nbg0, uint8_t *rgba, int preserve_scene)
{
    enum { UNDERLAY = 256, SPRITES = 512, MAX_SPRITES = 18, TOKENS = 512 + 16 * MAX_SPRITES };
    uint8_t cram[NEXUS_V1_TITLE_NBG0_PALETTE_BYTES];
    uint8_t mapped[TOKENS] = {0}, seen[TOKENS] = {0};
    uint32_t colours[TOKENS] = {0}, raw_colours[TOKENS] = {0}, palette[256] = {0};
    uint16_t *tokens;
    size_t used = 0, x, y, i;
    int ok = 0;
    if (!title->retail_menu_nbg0_bitmap || count > MAX_SPRITES ||
        !nexus_v1_title_nbg0_build_palette(title->retail_menu_source_bytes,
            title->retail_menu_source_size, cram, sizeof(cram))) return 0;
    tokens = malloc((size_t)NEXUS_FB_W * NEXUS_FB_H * sizeof(*tokens));
    if (!tokens) return 0;
    colours[0] = UINT32_C(0xff000000);
    for (i = 1; i < 256U; ++i) {
        uint16_t word = read_be16(cram + i * 2U);
        colours[i] = title_colour(word);
        if (preserve_scene) raw_colours[i] = title_colour_unblended(word);
    }
    if (!preserve_scene)
        memcpy(colours + UNDERLAY, framebuffer->palette, sizeof(framebuffer->palette));
    for (y = 0; y < NEXUS_FB_H; ++y) for (x = 0; x < NEXUS_FB_W; ++x) {
        size_t pixel = y * NEXUS_FB_W + x;
        uint8_t texel = show_nbg0 ? title->retail_menu_nbg0_bitmap[y * 512U + x] : 0;
        tokens[pixel] = texel ? texel : preserve_scene ? TOKENS :
            (show_nbg0 != NEXUS_TITLE_NBG0_PROMPT &&
             (!show_nbg0 || title->retail_menu_source_region != NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE))
                ? (uint16_t)(UNDERLAY + framebuffer->color_buffer[pixel]) : 0;
    }
    for (i = 0; i < count; ++i) {
        const Nexus_V1_RetailTitleMenuSprite *sprite = &sprites[i];
        unsigned colour, sy, sx;
        if ((size_t)sprite->source_offset + (size_t)sprite->width * sprite->height / 2U >
                title->retail_menu_source_size ||
            (size_t)sprite->palette_offset + 32U > title->retail_menu_source_size) goto done;
        for (colour = 1; colour < 16U; ++colour) {
            uint16_t word = read_be16(title->retail_menu_source_bytes +
                sprite->palette_offset + colour * 2U);
            if (preserve_scene)
                raw_colours[SPRITES + i * 16U + colour] = title_colour_unblended(word);
            colours[SPRITES + i * 16U + colour] = title_colour(word);
        }
        for (sy = 0; sy < sprite->height; ++sy) for (sx = 0; sx < sprite->width; ++sx) {
            int dx = sprite->x + (int)sx, dy = sprite->y + (int)sy;
            size_t dot;
            unsigned packed, index;
            if (dx < 0 || dx >= NEXUS_FB_W || dy < 0 || dy >= NEXUS_FB_H) continue;
            dot = (size_t)sy * sprite->width + (sprite->flip_x ? sprite->width - 1U - sx : sx);
            packed = title->retail_menu_source_bytes[sprite->source_offset + dot / 2U];
            index = (dot & 1U) ? packed & 15U : packed >> 4U;
            if (index) tokens[(size_t)dy * NEXUS_FB_W + (size_t)dx] =
                (uint16_t)(SPRITES + i * 16U + index);
        }
    }
    if (rgba) {
        for (i = 0; i < (size_t)NEXUS_FB_W * NEXUS_FB_H; ++i) {
            if (tokens[i] == TOKENS) continue;
            if (preserve_scene) {
                unsigned token = tokens[i];
                uint8_t *pixel = rgba + i * 4U;
                uint8_t below[4];
                unsigned nbg0 = show_nbg0 ? title->retail_menu_nbg0_bitmap[
                    (i / NEXUS_FB_W) * 512U + i % NEXUS_FB_W] : 0U;
                memcpy(below, pixel, sizeof(below));
                /* Without extended colour calculation the second layer is
                 * used unblended when a menu sprite is above NBG0. */
                if (token >= SPRITES && nbg0) {
                    uint32_t color = raw_colours[nbg0];
                    below[0] = (uint8_t)(color >> 16U);
                    below[1] = (uint8_t)(color >> 8U);
                    below[2] = (uint8_t)color;
                } else if (token >= SPRITES) {
                    /* The menu sprite replaces the VDP1 scene pixel. With
                     * NBG0 absent, its second screen is the black back screen. */
                    below[0] = below[1] = below[2] = 0;
                }
                title_blend_rgba(pixel, raw_colours[token], below);
                continue;
            }
            uint32_t color = colours[tokens[i]];
            rgba[i * 4U] = (uint8_t)(color >> 16U);
            rgba[i * 4U + 1U] = (uint8_t)(color >> 8U);
            rgba[i * 4U + 2U] = (uint8_t)color;
            rgba[i * 4U + 3U] = 255U;
        }
        ok = 1;
        goto done;
    }
    for (i = 0; i < (size_t)NEXUS_FB_W * NEXUS_FB_H; ++i) {
        unsigned token = tokens[i];
        if (!seen[token]) {
            if (!intern_title_colour(colours[token], palette, &used, &mapped[token])) goto done;
            seen[token] = 1;
        }
    }
    memcpy(framebuffer->palette, palette, sizeof(palette));
    for (i = 0; i < (size_t)NEXUS_FB_W * NEXUS_FB_H; ++i)
        framebuffer->color_buffer[i] = mapped[tokens[i]];
    ok = 1;
done:
    free(tokens);
    return ok;
}

static int render_title_menu(const Nexus_TitleScreen *title,
                             const Nexus_V1_RetailTitleMenuState *state,
                             Nexus_Framebuffer *framebuffer,
                             int animation_frame, uint8_t *rgba, int preserve_scene)
{
    const Nexus_V1_RetailTitleMenuSprite *sprites;
    Nexus_V1_RetailTitleMenuSprite resolved[NEXUS_V1_TITLE_MENU_SPRITE_COUNT];
    size_t sprite_count;
    size_t index;
    const uint8_t *source;
    size_t source_size;
    uint64_t source_hash;
    if (!title || !state || (!framebuffer && !(preserve_scene && rgba)) || !state->menu_active ||
        title->retail_menu_source_region == NEXUS_V1_TITLE_MENU_SOURCE_NONE ||
        !title->retail_menu_source_bytes ||
        title->retail_menu_source_size != NEXUS_TITLE_BIN_BYTES) {
        return 0;
    }
    (void)animation_frame;
    source = title->retail_menu_source_bytes;
    source_size = title->retail_menu_source_size;
    source_hash = fnv1a64(source, source_size);
    if (state->configuration_active) {
        const int western_source = western_title_source_matches(
            title->retail_menu_source_region, source_hash);
        const int japanese_source =
            title->retail_menu_source_region ==
                NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE &&
            source_hash == NEXUS_TITLE_BIN_JAPANESE_FNV1A64;
        if (!western_source && !japanese_source) {
            return 0;
        }
        return render_retail_configuration_page(title, source, source_size, state,
                                                 framebuffer, rgba, preserve_scene);
    }
    if (!((title->retail_menu_source_region == NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE &&
           source_hash == NEXUS_TITLE_BIN_JAPANESE_FNV1A64) ||
          western_title_source_matches(title->retail_menu_source_region, source_hash)))
        return 0;
    {
        unsigned int labels = 0, markers = 0;
        const Nexus_V1_TitleMenuLayoutSprite *layout;
        if (!title->retail_menu_layout_valid || !title->retail_menu_nbg0_bitmap ||
            (unsigned int)state->selection >= 3U ||
            state->marker_clock.frame >= NEXUS_V1_TITLE_MENU_MARKER_FRAMES)
            return 0;
        layout = title->retail_menu_layout[state->selection];
        for (index = 0; index < NEXUS_V1_TITLE_MENU_SPRITE_COUNT; ++index) {
            Nexus_V1_TitleMenuSource asset;
            uint16_t id = layout[index].sprite_id;
            int marker = id >= 0x336U && id <= 0x344U;
            if (marker) {
                ++markers;
                id = (uint16_t)(0x336U + state->marker_clock.frame);
            } else {
                unsigned int row;
                if (id < 0x330U || id > 0x335U) return 0;
                row = (id - 0x330U) / 2U;
                if ((id & 1U) != (row == (unsigned int)state->selection) ||
                    (labels & (1U << row))) return 0;
                labels |= 1U << row;
            }
            if ((layout[index].control_flags != 0 &&
                 layout[index].control_flags != 0x10U) ||
                !nexus_v1_title_menu_sprite_source(id, &asset) ||
                asset.width != layout[index].width ||
                asset.height != layout[index].height) return 0;
            resolved[index] = (Nexus_V1_RetailTitleMenuSprite){
                (uint32_t)asset.image_offset, layout[index].width,
                layout[index].height, layout[index].x, layout[index].y,
                (uint32_t)asset.palette_offset,
                marker ? NEXUS_TITLE_MENU_ICON_COLOR_BASE : NEXUS_TITLE_MENU_TEXT_COLOR_BASE,
                (layout[index].control_flags & 0x10U) != 0
            };
        }
        if (labels != 7U || markers != 2U) return 0;
        sprites = resolved;
        sprite_count = NEXUS_V1_TITLE_MENU_SPRITE_COUNT;
    }
    if (!title->retail_menu_layout_valid || !title->retail_menu_nbg0_bitmap ||
        sprite_count != NEXUS_V1_TITLE_MENU_SPRITE_COUNT) return 0;
    return render_nbg0_menu(title, sprites, sprite_count, framebuffer, 1, rgba, preserve_scene);
}

int nexus_v1_retail_title_menu_render_rgba(const Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, Nexus_Framebuffer *underlay,
    int animation_frame, uint8_t *rgba, size_t capacity)
{
    if (!rgba || capacity < (size_t)NEXUS_FB_W * NEXUS_FB_H * 4U) return 0;
    return render_title_menu(title, state, underlay, animation_frame, rgba, 0);
}

int nexus_v1_retail_title_menu_overlay_rgba(const Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, int animation_frame,
    uint8_t *rgba, size_t capacity)
{
    if (!rgba || capacity < (size_t)NEXUS_FB_W * NEXUS_FB_H * 4U) return 0;
    return render_title_menu(title, state, NULL, animation_frame, rgba, 1);
}

int nexus_v1_retail_title_menu_render(const Nexus_TitleScreen *title,
                                     const Nexus_V1_RetailTitleMenuState *state,
                                     Nexus_Framebuffer *framebuffer,
                                     int animation_frame)
{
    return render_title_menu(title, state, framebuffer, animation_frame, NULL, 0);
}

static int title_prompt_source_valid(const Nexus_TitleScreen *title)
{
    uint64_t hash;
    if (!title ||
        !title->retail_menu_source_bytes ||
        title->retail_menu_source_size != NEXUS_TITLE_BIN_BYTES ||
        !title->retail_menu_nbg0_bitmap) return 0;
    hash = fnv1a64(title->retail_menu_source_bytes, title->retail_menu_source_size);
    return (title->retail_menu_source_region == NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE &&
            hash == NEXUS_TITLE_BIN_JAPANESE_FNV1A64) ||
           western_title_source_matches(title->retail_menu_source_region, hash);
}

int nexus_v1_retail_title_prompt_render(const Nexus_TitleScreen *title,
                                       Nexus_Framebuffer *framebuffer)
{
    /* Japanese Ymir frame 13162 binds command 171 to these image and
     * palette spans. English shares those spans. French uses the same
     * DGT2 header and shared DM.BIN with localized image pixels. */
    const Nexus_V1_RetailTitleMenuSprite prompt = {
        0x1f26U, 168U, 12U, 79, 164, 0x1f06U, 0U, 0U
    };
    if (!framebuffer || !title_prompt_source_valid(title)) return 0;
    return render_nbg0_menu(title, &prompt, 1U, framebuffer, NEXUS_TITLE_NBG0_PROMPT, NULL, 0);
}

int nexus_v1_retail_title_prompt_sprite_overlay_rgba(const Nexus_TitleScreen *title,
    uint8_t *rgba, size_t capacity)
{
    size_t x, y;
    if (!rgba || capacity < (size_t)NEXUS_FB_W * NEXUS_FB_H * 4U ||
        !title_prompt_source_valid(title)) return 0;
    for (y = 0; y < 12U; ++y) for (x = 0; x < 168U; ++x) {
        size_t dot = y * 168U + x;
        unsigned packed = title->retail_menu_source_bytes[0x1f26U + dot / 2U];
        unsigned index = dot & 1U ? packed & 15U : packed >> 4U;
        if (index) {
            uint16_t color = read_be16(title->retail_menu_source_bytes + 0x1f06U + index * 2U);
            size_t pixel = ((y + 164U) * NEXUS_FB_W + x + 79U) * 4U;
            uint8_t below[4];
            memcpy(below, rgba + pixel, sizeof(below));
            title_blend_rgba(rgba + pixel, title_colour_unblended(color), below);
        }
    }
    return 1;
}

int nexus_v1_retail_title_prompt_overlay_rgba(const Nexus_TitleScreen *title,
                                              uint8_t *rgba, size_t capacity)
{
    size_t x, y;
    if (!rgba || capacity < (size_t)NEXUS_FB_W * NEXUS_FB_H * 4U ||
        !title_prompt_source_valid(title)) return 0;
    /* NBG0 is above the supplied VDP1 scene. Zero is transparent. */
    for (y = 0; y < NEXUS_FB_H; ++y) for (x = 0; x < NEXUS_FB_W; ++x) {
        unsigned index = title->retail_menu_nbg0_bitmap[y * 512U + x];
        if (index) {
            uint32_t color = title_colour_unblended(read_be16(title->retail_menu_source_bytes +
                                                              0x2326U + index * 2U));
            size_t pixel = (y * NEXUS_FB_W + x) * 4U;
            uint8_t below[4];
            memcpy(below, rgba + pixel, sizeof(below));
            title_blend_rgba(rgba + pixel, color, below);
        }
    }
    /* Command 171 is a 168x12 normal sprite with direct palette colours. */
    for (y = 0; y < 12U; ++y) for (x = 0; x < 168U; ++x) {
        size_t dot = y * 168U + x;
        unsigned packed = title->retail_menu_source_bytes[0x1f26U + dot / 2U];
        unsigned index = dot & 1U ? packed & 15U : packed >> 4U;
        if (index) {
            uint16_t color = read_be16(title->retail_menu_source_bytes + 0x1f06U + index * 2U);
            size_t pixel = ((y + 164U) * NEXUS_FB_W + x + 79U) * 4U;
            unsigned nbg0 = title->retail_menu_nbg0_bitmap[(y + 164U) * 512U + x + 79U];
            uint32_t top = title_colour_unblended(color);
            if (nbg0) {
                uint32_t second = title_colour_unblended(read_be16(
                    title->retail_menu_source_bytes + 0x2326U + nbg0 * 2U));
                uint8_t below[4] = {(uint8_t)(second >> 16U), (uint8_t)(second >> 8U),
                                    (uint8_t)second, 255U};
                title_blend_rgba(rgba + pixel, top, below);
            } else {
                const uint8_t black[4] = {0, 0, 0, 255U};
                title_blend_rgba(rgba + pixel, top, black);
            }
        }
    }
    return 1;
}

static void framebuffer_to_rgba(const Nexus_Framebuffer *frame, uint8_t *rgba)
{
    size_t pixel;
    const size_t count = (size_t)NEXUS_FB_W * NEXUS_FB_H;
    for (pixel = 0; pixel < count; ++pixel) {
        uint32_t color = frame->palette[frame->color_buffer[pixel]];
        rgba[pixel * 4U] = (uint8_t)(color >> 16U);
        rgba[pixel * 4U + 1U] = (uint8_t)(color >> 8U);
        rgba[pixel * 4U + 2U] = (uint8_t)color;
        /* The indexed host surface is opaque, including its black clear entry. */
        rgba[pixel * 4U + 3U] = 255U;
    }
}

int nexus_v1_retail_title_menu_render_native_rgba(
    const Nexus_TitleScreen *title, const Nexus_V1_RetailTitleMenuState *state,
    int animation_frame, uint8_t *rgba, size_t capacity)
{
    Nexus_Framebuffer frame;
    const size_t count = (size_t)NEXUS_FB_W * NEXUS_FB_H;
    if (!title || !state ||
        (title->retail_menu_source_region != NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE &&
         title->retail_menu_source_region != NEXUS_V1_TITLE_MENU_SOURCE_ENGLISH &&
         title->retail_menu_source_region != NEXUS_V1_TITLE_MENU_SOURCE_FRENCH) ||
        !rgba || capacity < count * 4U) return 0;
    if (title->scene_binding && title->scene_binding->native_menu &&
        title->retail_menu_source_region == NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE)
        return nexus_v1_title_session_render_menu(title, state, rgba, capacity);
    if (title->scene_binding && !state->configuration_active) {
        if (title->scene_binding->native_menu)
            return nexus_v1_title_host_render_menu(title, state, rgba, capacity);
        return nexus_v1_title_host_render(title, NEXUS_V1_TITLE_PRESENTATION_MENU,
            rgba, capacity);
    }
    /* Preserve the existing host underlay until the live 3D scene is bound.
     * Compose the retail layers directly in RGBA so their colour calculation
     * retains the second layer's colour and cannot exhaust an indexed palette. */
    if (state->configuration_active ||
        title->retail_menu_source_region == NEXUS_V1_TITLE_MENU_SOURCE_ENGLISH ||
        title->retail_menu_source_region == NEXUS_V1_TITLE_MENU_SOURCE_FRENCH) {
        Nexus_V1_TitleRenderPlan plan;
        if (animation_frame < 0 ||
            animation_frame > INT_MAX - nexus_title_boot_warning_frames() ||
            !nexus_v1_title_build_render_plan(title,
                animation_frame + nexus_title_boot_warning_frames(), &plan))
            return 0;
        nexus_fb_init(&frame);
        nexus_render_title(title, &frame, animation_frame);
        framebuffer_to_rgba(&frame, rgba);
    } else {
        size_t pixel;
        for (pixel = 0; pixel < count; ++pixel) {
            rgba[pixel * 4U] = 0;
            rgba[pixel * 4U + 1U] = 0;
            rgba[pixel * 4U + 2U] = 0;
            rgba[pixel * 4U + 3U] = 255U;
        }
    }
    return render_title_menu(title, state, NULL, animation_frame, rgba, 1);
}

int nexus_v1_title_render_boot_rgba(const Nexus_TitleScreen *title,
                                  int boot_frame, uint8_t *rgba, size_t capacity)
{
    Nexus_V1_TitleRenderPlan plan;
    Nexus_Framebuffer frame;
    const size_t count = (size_t)NEXUS_FB_W * NEXUS_FB_H;
    if (!rgba || capacity < count * 4U ||
        !nexus_v1_title_build_render_plan(title, boot_frame, &plan) ||
        plan.boot_phase != NEXUS_V1_BOOT_PHASE_TITLE) return 0;
    if (nexus_title_full_boot_start_ready(boot_frame) && title_prompt_source_valid(title)) {
        size_t pixel;
        if (title->owned_scene_session) {
            uint8_t *staged = malloc(count * 4U);
            int ok;
            if (!staged) return 0;
            ok = nexus_v1_title_session_render_scene(title, staged, count * 4U) &&
                nexus_v1_retail_title_prompt_sprite_overlay_rgba(title, staged, count * 4U);
            if (ok) memcpy(rgba, staged, count * 4U);
            free(staged);
            return ok;
        }
        if (title->scene_binding)
            return nexus_v1_title_host_render(title, NEXUS_V1_TITLE_PRESENTATION_PROMPT,
                rgba, capacity);
        /* Until a live 3D title scene is bound, the prompt uses a black
         * underlay. The overlay also accepts a source-rendered scene. */
        for (pixel = 0; pixel < count; ++pixel) {
            rgba[pixel * 4U] = 0;
            rgba[pixel * 4U + 1U] = 0;
            rgba[pixel * 4U + 2U] = 0;
            rgba[pixel * 4U + 3U] = 255U;
        }
        return nexus_v1_retail_title_prompt_overlay_rgba(title, rgba, capacity);
    }
    nexus_fb_init(&frame);
    if (!nexus_render_boot_title_frame(title, &frame, boot_frame)) return 0;
    framebuffer_to_rgba(&frame, rgba);
    return 1;
}
