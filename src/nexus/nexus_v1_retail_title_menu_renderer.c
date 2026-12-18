#include "nexus_v1_retail_title_menu_renderer.h"
#include "nexus_v1_title_nbg0_source.h"

#include <string.h>
#include <limits.h>
#include <stdlib.h>

enum {
    NEXUS_TITLE_BIN_BYTES = 112216,
    NEXUS_TITLE_MENU_ENGLISH_ICON_PALETTE = 0x1486,
    NEXUS_TITLE_MENU_TEXT_PALETTE = 0x02f6,
    NEXUS_TITLE_MENU_ICON_COLOR_BASE = 224,
    NEXUS_TITLE_MENU_INACTIVE_TEXT_COLOR_BASE = 208,
    NEXUS_TITLE_MENU_TEXT_COLOR_BASE = 240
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
static void load_capture_palette(const uint8_t *source,
                                 size_t source_offset,
                                 uint8_t colour_base,
                                 uint32_t palette[256]);
static int draw_sprite(const uint8_t *source,
                       size_t source_size,
                       const Nexus_V1_RetailTitleMenuSprite *sprite,
                       Nexus_Framebuffer *framebuffer,
                       const uint8_t *colour_map);

typedef struct {
    uint32_t source_offset;
    uint32_t palette_offset;
} Nexus_V1_RetailMenuMarkerFrame;

static const Nexus_V1_RetailMenuMarkerFrame k_english_configuration_marker_frames[] = {
    {0x15f6,0x15d6}, {0x1746,0x1726}, {0x1896,0x1876}, {0x19e6,0x19c6},
    {0x1b36,0x1b16}, {0x1c86,0x1c66}, {0x1dd6,0x1db6}, {0x0b76,0x0b56},
    {0x0cc6,0x0ca6}, {0x0e16,0x0df6}, {0x0f66,0x0f46}, {0x10b6,0x1096},
    {0x1206,0x11e6}, {0x1356,0x1336}, {0x14a6,0x1486}
};

static const int k_english_configuration_marker_frame_start[] = {
    0, 2, 4, 7, 9, 12, 14, 17, 19, 22, 24, 27, 29, 32, 34
};

static const Nexus_V1_RetailTitleMenuSprite k_new_game_sprites[] = {
    {0x14a6, 24, 24, 104, 144, NEXUS_TITLE_MENU_ENGLISH_ICON_PALETTE, NEXUS_TITLE_MENU_ICON_COLOR_BASE, 0},
    {0x14a6, 24, 24, 191, 144, NEXUS_TITLE_MENU_ENGLISH_ICON_PALETTE, NEXUS_TITLE_MENU_ICON_COLOR_BASE, 0},
    {0x0446, 64,  8, 129, 153, NEXUS_TITLE_MENU_TEXT_PALETTE, NEXUS_TITLE_MENU_TEXT_COLOR_BASE, 0},
    {0x0576, 64,  8, 128, 165, NEXUS_TITLE_MENU_TEXT_PALETTE, NEXUS_TITLE_MENU_TEXT_COLOR_BASE, 0},
    {0x07d6,104,  8, 109, 177, NEXUS_TITLE_MENU_TEXT_PALETTE, NEXUS_TITLE_MENU_TEXT_COLOR_BASE, 0}
};

static const Nexus_V1_RetailTitleMenuSprite k_english_continue_sprites[] = {
    {0x0316, 64,  8, 129, 153, NEXUS_TITLE_MENU_TEXT_PALETTE, NEXUS_TITLE_MENU_TEXT_COLOR_BASE, 0},
    {0x14a6, 24, 24, 104, 156, NEXUS_TITLE_MENU_ENGLISH_ICON_PALETTE, NEXUS_TITLE_MENU_ICON_COLOR_BASE, 0},
    {0x14a6, 24, 24, 191, 156, NEXUS_TITLE_MENU_ENGLISH_ICON_PALETTE, NEXUS_TITLE_MENU_ICON_COLOR_BASE, 0},
    {0x06a6, 64,  8, 128, 165, NEXUS_TITLE_MENU_TEXT_PALETTE, NEXUS_TITLE_MENU_TEXT_COLOR_BASE, 0},
    {0x07d6,104,  8, 109, 177, NEXUS_TITLE_MENU_TEXT_PALETTE, NEXUS_TITLE_MENU_TEXT_COLOR_BASE, 0}
};

static const Nexus_V1_RetailTitleMenuSprite k_english_configuration_sprites[] = {
    {0x0316, 64,  8, 129, 153, NEXUS_TITLE_MENU_TEXT_PALETTE, NEXUS_TITLE_MENU_TEXT_COLOR_BASE, 0},
    {0x0576, 64,  8, 128, 165, NEXUS_TITLE_MENU_TEXT_PALETTE, NEXUS_TITLE_MENU_TEXT_COLOR_BASE, 0},
    {0x1dd6, 24, 24,  85, 168, 0x1db6, NEXUS_TITLE_MENU_ICON_COLOR_BASE, 0},
    {0x1dd6, 24, 24, 211, 168, 0x1db6, NEXUS_TITLE_MENU_ICON_COLOR_BASE, 1},
    {0x09a6,104,  8, 109, 177, NEXUS_TITLE_MENU_TEXT_PALETTE, NEXUS_TITLE_MENU_TEXT_COLOR_BASE, 0}
};

static int render_retail_configuration_page(
    const uint8_t *source,
    size_t source_size,
    const Nexus_V1_RetailTitleMenuState *state,
    Nexus_Framebuffer *framebuffer,
    int animation_frame)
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
    int marker_phase = animation_frame % 37;
    size_t marker_frame = 0;

    if (state->configuration_row < NEXUS_V1_RETAIL_CONFIGURATION_MUSIC ||
        state->configuration_row > NEXUS_V1_RETAIL_CONFIGURATION_EXIT ||
        (state->music_enabled != 0 && state->music_enabled != 1) ||
        (state->stereo_enabled != 0 && state->stereo_enabled != 1) ||
        (state->easy_level_enabled != 0 && state->easy_level_enabled != 1) ||
        (state->monster_gauge_enabled != 0 &&
         state->monster_gauge_enabled != 1)) {
        return 0;
    }
    if (marker_phase < 0) {
        marker_phase += 37;
    }
    while (marker_frame + 1 < sizeof(k_english_configuration_marker_frame_start) /
                                      sizeof(k_english_configuration_marker_frame_start[0]) &&
           marker_phase >= k_english_configuration_marker_frame_start[marker_frame + 1]) {
        ++marker_frame;
    }

#define ADD_CONFIG_SPRITE(offset, w, h, x, y, palette, base, flip) \
    do { \
        sprites[count++] = (Nexus_V1_RetailTitleMenuSprite){ \
            (offset), (w), (h), (x), (y), (palette), (base), (flip) \
        }; \
    } while (0)

    ADD_CONFIG_SPRITE(0x1a592,232,37,45,20,active_palette,
                      NEXUS_TITLE_MENU_TEXT_COLOR_BASE,0);
    ADD_CONFIG_SPRITE(0x170ca,56,18,31,65,0x170aa,
                      NEXUS_TITLE_MENU_TEXT_COLOR_BASE,0);
    ADD_CONFIG_SPRITE(0x172f2,24,13,175,67,music_on_palette,music_on_base,0);
    ADD_CONFIG_SPRITE(0x1748a,32,14,205,66,music_off_palette,music_off_base,0);
    ADD_CONFIG_SPRITE(0x1787e,56,17,31,88,0x170aa,
                      NEXUS_TITLE_MENU_TEXT_COLOR_BASE,0);
    ADD_CONFIG_SPRITE(0x17a8a,64,12,174,89,sound_mono_palette,sound_mono_base,0);
    ADD_CONFIG_SPRITE(0x17dea,56,12,243,89,sound_stereo_palette,sound_stereo_base,0);
    ADD_CONFIG_SPRITE(0x183f2,104,16,29,111,0x170aa,
                      NEXUS_TITLE_MENU_TEXT_COLOR_BASE,0);
    ADD_CONFIG_SPRITE(0x18762,56,13,175,111,level_normal_palette,level_normal_base,0);
    ADD_CONFIG_SPRITE(0x18a9a,40,13,236,111,level_easy_palette,level_easy_base,0);
    ADD_CONFIG_SPRITE(0x19132,128,18,31,132,0x170aa,
                      NEXUS_TITLE_MENU_TEXT_COLOR_BASE,0);
    ADD_CONFIG_SPRITE(0x195e2,24,13,175,134,gauge_on_palette,gauge_on_base,0);
    ADD_CONFIG_SPRITE(0x1977a,32,14,204,133,gauge_off_palette,gauge_off_base,0);
    ADD_CONFIG_SPRITE(0x1a40e,40,17,31,179,0x170aa,
                      NEXUS_TITLE_MENU_TEXT_COLOR_BASE,0);
    if (state->configuration_row <= NEXUS_V1_RETAIL_CONFIGURATION_EXIT) {
        int marker_y = row_y[state->configuration_row];
        const Nexus_V1_RetailMenuMarkerFrame *marker =
            &k_english_configuration_marker_frames[marker_frame];
        ADD_CONFIG_SPRITE(marker->source_offset,24,24,10,marker_y,
                          marker->palette_offset,
                          NEXUS_TITLE_MENU_ICON_COLOR_BASE,0);
        ADD_CONFIG_SPRITE(marker->source_offset,24,24,
                          marker_right_x[state->configuration_row],marker_y,
                          marker->palette_offset,
                          NEXUS_TITLE_MENU_ICON_COLOR_BASE,1);
    }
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
    for (index = 0; index < count; ++index) {
        if ((size_t)sprites[index].source_offset +
                ((size_t)sprites[index].width * sprites[index].height) / 2U >
                source_size ||
            source_size < (size_t)sprites[index].palette_offset + 32U) {
            return 0;
        }
        load_capture_palette(source, sprites[index].palette_offset,
                             sprites[index].colour_base, framebuffer->palette);
        if (!draw_sprite(source, source_size, &sprites[index], framebuffer, NULL)) {
            return 0;
        }
    }
    return 1;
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

static void load_capture_palette(const uint8_t *source,
                                 size_t source_offset,
                                 uint8_t colour_base,
                                 uint32_t palette[256])
{
    unsigned index;
    for (index = 1; index < 16; ++index) {
        uint16_t word = read_be16(source + source_offset + index * 2U);
        uint8_t red = blend_channel_over_black(word, 0);
        uint8_t green = blend_channel_over_black(word, 5);
        uint8_t blue = blend_channel_over_black(word, 10);
        palette[colour_base + index] = UINT32_C(0xff000000) |
            ((uint32_t)red << 16U) | ((uint32_t)green << 8U) | blue;
    }
}

static int draw_sprite(const uint8_t *source,
                       size_t source_size,
                       const Nexus_V1_RetailTitleMenuSprite *sprite,
                       Nexus_Framebuffer *framebuffer,
                       const uint8_t *colour_map)
{
    size_t byte_count;
    const uint8_t *pixels;
    uint8_t colour_base;
    int y;
    if (!source || !sprite || !framebuffer || sprite->width == 0 ||
        sprite->height == 0) {
        return 0;
    }
    byte_count = ((size_t)sprite->width * sprite->height) / 2U;
    if ((size_t)sprite->source_offset > source_size ||
        byte_count > source_size - (size_t)sprite->source_offset) {
        return 0;
    }
    pixels = source + sprite->source_offset;
    colour_base = sprite->colour_base;
    for (y = 0; y < sprite->height; ++y) {
        int x;
        int screen_y = sprite->y + y;
        if (screen_y < 0 || screen_y >= NEXUS_FB_H) {
            continue;
        }
        for (x = 0; x < sprite->width; ++x) {
            int screen_x = sprite->x + x;
            size_t texel_index = (size_t)y * sprite->width + (size_t)x;
            uint8_t packed;
            uint8_t texel;
            if (screen_x < 0 || screen_x >= NEXUS_FB_W) {
                continue;
            }
            if (sprite->flip_x) {
                texel_index = (size_t)y * sprite->width +
                              (size_t)(sprite->width - 1 - x);
            }
            packed = pixels[texel_index >> 1U];
            texel = (texel_index & 1U) ? (packed & 15U) : (packed >> 4U);
            if (texel != 0) {
                framebuffer->color_buffer[(size_t)screen_y * NEXUS_FB_W +
                                          (size_t)screen_x] =
                    colour_map ? colour_map[texel] : (uint8_t)(colour_base + texel);
            }
        }
    }
    return 1;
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

static int render_nbg0_menu(const Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuSprite *sprites, size_t count,
    Nexus_Framebuffer *framebuffer)
{
    enum { UNDERLAY = 256, SPRITES = 512, TOKENS = 512 + 16 * NEXUS_V1_TITLE_MENU_SPRITE_COUNT };
    uint8_t cram[NEXUS_V1_TITLE_NBG0_PALETTE_BYTES];
    uint8_t mapped[TOKENS] = {0}, seen[TOKENS] = {0};
    uint32_t colours[TOKENS] = {0}, palette[256] = {0};
    uint16_t *tokens;
    size_t used = 0, x, y, i;
    int ok = 0;
    if (!title->retail_menu_nbg0_bitmap || count > NEXUS_V1_TITLE_MENU_SPRITE_COUNT ||
        !nexus_v1_title_nbg0_build_palette(title->retail_menu_source_bytes,
            title->retail_menu_source_size, cram, sizeof(cram))) return 0;
    tokens = malloc((size_t)NEXUS_FB_W * NEXUS_FB_H * sizeof(*tokens));
    if (!tokens) return 0;
    colours[0] = UINT32_C(0xff000000);
    for (i = 1; i < 256U; ++i)
        colours[i] = title_colour(read_be16(cram + i * 2U));
    memcpy(colours + UNDERLAY, framebuffer->palette, sizeof(framebuffer->palette));
    for (y = 0; y < NEXUS_FB_H; ++y) for (x = 0; x < NEXUS_FB_W; ++x) {
        size_t pixel = y * NEXUS_FB_W + x;
        uint8_t texel = title->retail_menu_nbg0_bitmap[y * 512U + x];
        tokens[pixel] = texel ? texel :
            title->retail_menu_source_region != NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE
                ? (uint16_t)(UNDERLAY + framebuffer->color_buffer[pixel]) : 0;
    }
    for (i = 0; i < count; ++i) {
        const Nexus_V1_RetailTitleMenuSprite *sprite = &sprites[i];
        unsigned colour, sy, sx;
        if ((size_t)sprite->source_offset + (size_t)sprite->width * sprite->height / 2U >
                title->retail_menu_source_size ||
            (size_t)sprite->palette_offset + 32U > title->retail_menu_source_size) goto done;
        for (colour = 1; colour < 16U; ++colour)
            colours[SPRITES + i * 16U + colour] = title_colour(read_be16(
                title->retail_menu_source_bytes + sprite->palette_offset + colour * 2U));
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

int nexus_v1_retail_title_menu_render(const Nexus_TitleScreen *title,
                                     const Nexus_V1_RetailTitleMenuState *state,
                                     Nexus_Framebuffer *framebuffer,
                                     int animation_frame)
{
    const Nexus_V1_RetailTitleMenuSprite *sprites;
    Nexus_V1_RetailTitleMenuSprite resolved[NEXUS_V1_TITLE_MENU_SPRITE_COUNT];
    size_t sprite_count;
    size_t index;
    const uint8_t *source;
    size_t source_size;
    uint64_t source_hash;
    if (!title || !state || !framebuffer || !state->menu_active ||
        title->retail_menu_source_region == NEXUS_V1_TITLE_MENU_SOURCE_NONE ||
        !title->retail_menu_source_bytes ||
        title->retail_menu_source_size != NEXUS_TITLE_BIN_BYTES) {
        return 0;
    }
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
        return render_retail_configuration_page(source, source_size, state,
                                                 framebuffer, animation_frame);
    }
    if (title->retail_menu_source_region == NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE) {
        unsigned int labels = 0, markers = 0;
        const Nexus_V1_TitleMenuLayoutSprite *layout;
        if (!title->retail_menu_layout_valid ||
            !title->retail_menu_nbg0_bitmap ||
            source_hash != NEXUS_TITLE_BIN_JAPANESE_FNV1A64 ||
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
    } else if (!western_title_source_matches(title->retail_menu_source_region,
                                              source_hash)) {
        return 0;
    } else if (state->selection == NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME) {
        sprites = k_new_game_sprites;
        sprite_count = sizeof(k_new_game_sprites) / sizeof(k_new_game_sprites[0]);
    } else if (state->selection == NEXUS_V1_RETAIL_TITLE_MENU_CONTINUE) {
        sprites = k_english_continue_sprites;
        sprite_count = sizeof(k_english_continue_sprites) /
                       sizeof(k_english_continue_sprites[0]);
    } else if (state->selection == NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION) {
        sprites = k_english_configuration_sprites;
        sprite_count = sizeof(k_english_configuration_sprites) /
                       sizeof(k_english_configuration_sprites[0]);
    } else {
        return 0;
    }
    /* The shared Western start program uses the same cyclic marker spans as
     * the Japanese layout. Resolve both markers from the live menu clock. */
    if (title->retail_menu_source_region != NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE) {
        size_t image, palette, first;
        if (sprite_count != NEXUS_V1_TITLE_MENU_SPRITE_COUNT ||
            !nexus_v1_title_menu_marker_span(state->marker_clock.frame, &image, &palette))
            return 0;
        first = state->selection == NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME ? 0U :
                state->selection == NEXUS_V1_RETAIL_TITLE_MENU_CONTINUE ? 1U : 2U;
        memcpy(resolved, sprites, sizeof(resolved));
        resolved[first].source_offset = resolved[first + 1U].source_offset = (uint32_t)image;
        resolved[first].palette_offset = resolved[first + 1U].palette_offset = (uint32_t)palette;
        resolved[first + 1U].flip_x = 1;
        sprites = resolved;
    }
    if (!title->retail_menu_layout_valid || !title->retail_menu_nbg0_bitmap ||
        sprite_count != NEXUS_V1_TITLE_MENU_SPRITE_COUNT) return 0;
    return render_nbg0_menu(title, sprites, sprite_count, framebuffer);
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
    nexus_fb_init(&frame);
    /* Match the host's existing base composition for English menus.
     * Configuration has its own foreground route. */
    if ((title->retail_menu_source_region == NEXUS_V1_TITLE_MENU_SOURCE_ENGLISH ||
         title->retail_menu_source_region == NEXUS_V1_TITLE_MENU_SOURCE_FRENCH) &&
        !state->configuration_active) {
        Nexus_V1_TitleRenderPlan plan;
        if (animation_frame < 0 ||
            animation_frame > INT_MAX - nexus_title_boot_warning_frames() ||
            !nexus_v1_title_build_render_plan(title,
                animation_frame + nexus_title_boot_warning_frames(), &plan))
            return 0;
        nexus_render_title(title, &frame, animation_frame);
    }
    if (!nexus_v1_retail_title_menu_render(title, state, &frame, animation_frame))
        return 0;
    framebuffer_to_rgba(&frame, rgba);
    return 1;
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
    nexus_fb_init(&frame);
    if (!nexus_render_boot_title_frame(title, &frame, boot_frame)) return 0;
    framebuffer_to_rgba(&frame, rgba);
    return 1;
}
