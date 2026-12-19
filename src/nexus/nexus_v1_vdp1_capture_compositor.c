#include "nexus_v1_vdp1_capture_compositor.h"
#include "nexus_v1_vdp1_ymir_stepper_capture.h"

#include <stdlib.h>
#include <string.h>

static uint16_t read_le16(const uint8_t *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static int preview_mode0_normal(
    Nexus_V1_Vdp1DirectColorFramebuffer *framebuffer,
    const uint8_t *command, int command_size,
    const uint8_t *vdp1_vram, int vdp1_vram_size,
    const Nexus_V1_Vdp2ColourRamCapture *capture,
    int origin_x, int origin_y, int clip_x, int clip_y,
    int *out_written_pixels, int blend)
{
    Nexus_V1_Vdp1TextureCommand parsed;
    Nexus_V1_Vdp1Mode1PalettePixel *pixels;
    uint32_t count, u, v;
    uint16_t spctl = 0, ccctl = 0;
    int written = 0;
    if (out_written_pixels) *out_written_pixels = 0;
    if (!framebuffer || !out_written_pixels || clip_x < 0 || clip_y < 0 ||
        origin_x < -8192 || origin_x > 8191 || origin_y < -8192 || origin_y > 8191 ||
        nexus_v1_vdp1_texture_command_parse(command, command_size, &parsed) != 0 ||
        !parsed.texture_command || parsed.command_type != 0U ||
        (parsed.draw_mode & ~0x00c0U) != 0U) return 0;
    if (blend) {
        if (!capture || !capture->registers || capture->registers_size < 0x108U) return 0;
        spctl = read_le16(capture->registers + 0xe0U);
        ccctl = read_le16(capture->registers + 0xecU);
        /* Support top-screen ratio only; additive, second-screen, extended,
         * MSB-conditional cases need separate composition. Window masking is
         * outside this capture preview. */
        if ((spctl & 0x0fU) != 6U || ((spctl >> 12U) & 3U) == 3U ||
            (ccctl & 0x0700U)) return 0;
    }
    count = (uint32_t)parsed.texture_width * parsed.texture_height;
    if (!count) return 0;
    pixels = (Nexus_V1_Vdp1Mode1PalettePixel *)malloc((size_t)count * sizeof(*pixels));
    if (!pixels || !nexus_v1_vdp1_resolve_mode0_type6_capture(command, command_size,
            vdp1_vram, vdp1_vram_size, capture, pixels, count)) {
        free(pixels); return 0;
    }
    for (v = 0; v < parsed.texture_height; ++v) {
        for (u = 0; u < parsed.texture_width; ++u) {
            uint32_t source_u = (parsed.control & 0x10U) ? parsed.texture_width - 1U - u : u;
            uint32_t source_v = (parsed.control & 0x20U) ? parsed.texture_height - 1U - v : v;
            const Nexus_V1_Vdp1Mode1PalettePixel *pixel =
                &pixels[source_v * parsed.texture_width + source_u];
            int x = origin_x + parsed.xa + (int)u;
            int y = origin_y + parsed.ya + (int)v;
            if (x < 0 || y < 0 || x >= NEXUS_FB_W || y >= NEXUS_FB_H ||
                x > clip_x || y > clip_y || pixel->kind == NEXUS_V1_VDP1_MODE1_PIXEL_TRANSPARENT)
                continue;
            {
                uint32_t red = pixel->red, green = pixel->green, blue = pixel->blue;
                if (blend && (ccctl & 0x40U)) {
                    uint16_t code = pixel->raw_colour_code;
                    unsigned priority_index = (code >> 12U) & 7U;
                    unsigned priority_word = read_le16(capture->registers + 0xf0U + 2U * (priority_index / 2U));
                    unsigned priority = (priority_word >> ((priority_index & 1U) * 8U)) & 7U;
                    unsigned threshold = (spctl >> 8U) & 7U;
                    unsigned condition = (spctl >> 12U) & 3U;
                    int enabled = condition == 0U ? priority <= threshold :
                        (condition == 1U ? priority == threshold : priority >= threshold);
                    if (enabled) {
                        unsigned ratio_index = (code >> 10U) & 3U;
                        unsigned ratio_word = read_le16(capture->registers + 0x100U + 2U * (ratio_index / 2U));
                        unsigned ratio = 31U - ((ratio_word >> ((ratio_index & 1U) * 8U)) & 31U);
                        uint32_t below = framebuffer->rgba_buffer[y * NEXUS_FB_W + x];
                        red = (red * ratio + ((below >> 16U) & 255U) * (32U - ratio)) >> 5U;
                        green = (green * ratio + ((below >> 8U) & 255U) * (32U - ratio)) >> 5U;
                        blue = (blue * ratio + (below & 255U) * (32U - ratio)) >> 5U;
                    }
                }
                framebuffer->rgba_buffer[y * NEXUS_FB_W + x] = UINT32_C(0xff000000) |
                    (red << 16U) | (green << 8U) | blue;
            }
            ++written;
        }
    }
    free(pixels);
    *out_written_pixels = written;
    return 1;
}

int nexus_v1_vdp1_capture_preview_mode0_normal(
    Nexus_V1_Vdp1DirectColorFramebuffer *fb, const uint8_t *command, int command_size,
    const uint8_t *vram, int vram_size, const Nexus_V1_Vdp2ColourRamCapture *capture,
    int origin_x, int origin_y, int clip_x, int clip_y, int *written)
{
    return preview_mode0_normal(fb, command, command_size, vram, vram_size, capture,
        origin_x, origin_y, clip_x, clip_y, written, 0);
}

int nexus_v1_vdp1_capture_blend_mode0_normal(
    Nexus_V1_Vdp1DirectColorFramebuffer *fb, const uint8_t *command, int command_size,
    const uint8_t *vram, int vram_size, const Nexus_V1_Vdp2ColourRamCapture *capture,
    int origin_x, int origin_y, int clip_x, int clip_y, int *written)
{
    return preview_mode0_normal(fb, command, command_size, vram, vram_size, capture,
        origin_x, origin_y, clip_x, clip_y, written, 1);
}

/* Mednafen's generic Saturn capture deliberately preserves the Saturn bus
 * representation (big-endian uint16 values).  Firestaff's VDP1 command
 * parser operates on its historical little-endian VRAM image.  Normalize
 * only the temporary replay view; the attested raw capture and its receipt
 * remain byte-for-byte untouched. */
static uint8_t *vdp1_replay_words(
    const Nexus_V1_SaturnRuntimeCaptureFrameReceipt *frame,
    int *out_owned)
{
    uint8_t *copy;
    size_t i;

    if (out_owned) *out_owned = 0;
    if (!frame || !frame->vdp1_vram ||
        frame->vdp1_vram_size != NEXUS_V1_SATURN_VDP1_VRAM_BYTES) {
        return NULL;
    }
    if (frame->vdp1_word_order !=
            NEXUS_V1_SATURN_VDP1_WORD_ORDER_BIG) {
        return (uint8_t *)(uintptr_t)frame->vdp1_vram;
    }
    copy = (uint8_t *)malloc(frame->vdp1_vram_size);
    if (!copy) return NULL;
    for (i = 0U; i < frame->vdp1_vram_size; i += 2U) {
        copy[i] = frame->vdp1_vram[i + 1U];
        copy[i + 1U] = frame->vdp1_vram[i];
    }
    if (out_owned) *out_owned = 1;
    return copy;
}

static int bytes_all_zero(const uint8_t *bytes, int size)
{
    int i;
    if (!bytes || size <= 0) return 0;
    for (i = 0; i < size; ++i)
        if (bytes[i] != 0U) return 0;
    return 1;
}

static int swapped_words_equal(const uint8_t *capture, int capture_size,
                               const uint8_t *source, int source_size)
{
    int offset;

    if (!capture || !source || capture_size <= 0 ||
        capture_size != source_size || (source_size & 1) != 0) return 0;
    for (offset = 0; offset < source_size; offset += 2) {
        if (capture[offset] != source[offset + 1] ||
            capture[offset + 1] != source[offset]) return 0;
    }
    return 1;
}

static float edge(float ax, float ay, float bx, float by,
                  float px, float py)
{
    return (px - ax) * (by - ay) - (py - ay) * (bx - ax);
}

/* VDP1 textured quads map their four command vertices in the fixed order
 * A=(0,0), B=(1,0), C=(1,1), D=(0,1).  Both triangles must retain that
 * mapping: the second A/C/D triangle must not treat D as U=1. */
static float quad_u(int vertex)
{
    return (vertex == 1 || vertex == 2) ? 1.0f : 0.0f;
}

static float quad_v(int vertex)
{
    return vertex >= 2 ? 1.0f : 0.0f;
}

static uint8_t expand5(uint16_t word, unsigned shift)
{
    uint8_t value = (uint8_t)(((word >> shift) & 0x1fU) << 3U);
    return (uint8_t)(value | (value >> 5U));
}

static uint32_t bgr555_to_rgba(uint16_t word)
{
    /* Saturn VDP1 BGR555 stores R/G/B in bits 4..0/9..5/14..10. */
    return UINT32_C(0xff000000) |
        ((uint32_t)expand5(word, 0U) << 16U) |
        ((uint32_t)expand5(word, 5U) << 8U) |
        (uint32_t)expand5(word, 10U);
}

static uint32_t apply_uniform_gouraud_rgba(uint32_t rgba, uint16_t shade)
{
    uint16_t base = (uint16_t)(
        ((((rgba >> 16U) & 0xffU) >> 3U) & 0x1fU) |
        (((((rgba >> 8U) & 0xffU) >> 3U) & 0x1fU) << 5U) |
        ((((rgba & 0xffU) >> 3U) & 0x1fU) << 10U) |
        UINT16_C(0x8000));
    uint16_t corrected = 0U;
    unsigned int shift;

    for (shift = 0U; shift <= 10U; shift += 5U) {
        int value = (int)((base >> shift) & 0x1fU) +
            (int)((shade >> shift) & 0x1fU) - 16;
        if (value < 0) value = 0;
        if (value > 31) value = 31;
        corrected |= (uint16_t)((unsigned int)value << shift);
    }
    return bgr555_to_rgba(corrected);
}

static int direct_color_triangle(
    Nexus_V1_Vdp1DirectColorFramebuffer *fb, float xy[4][2],
    int ia, int ib, int ic, const uint8_t *tex, int width, int height,
    int system_clip_state_verified, int system_clip_x, int system_clip_y,
    uint16_t draw_mode, int *written, int *transparent)
{
    float area;
    float min_x, max_x, min_y, max_y;
    int x, y;

    area = edge(xy[ia][0], xy[ia][1], xy[ib][0], xy[ib][1],
                xy[ic][0], xy[ic][1]);
    if (area == 0.0f) return 0;
    min_x = max_x = xy[ia][0];
    min_y = max_y = xy[ia][1];
    for (x = 0; x < 3; ++x) {
        int index = x == 0 ? ia : (x == 1 ? ib : ic);
        if (xy[index][0] < min_x) min_x = xy[index][0];
        if (xy[index][0] > max_x) max_x = xy[index][0];
        if (xy[index][1] < min_y) min_y = xy[index][1];
        if (xy[index][1] > max_y) max_y = xy[index][1];
    }
    /* Mednafen 1.32.1 src/ss/vdp1.cpp::CMD_SetSystemClip and
     * src/ss/vdp1_common.h::PBODY apply the live system clip as the
     * inclusive (0..SysClipX, 0..SysClipY) destination envelope. */
    if (system_clip_state_verified) {
        if (system_clip_x < 0 || system_clip_y < 0) return 0;
        if (max_x > (float)system_clip_x) max_x = (float)system_clip_x;
        if (max_y > (float)system_clip_y) max_y = (float)system_clip_y;
    }
    if (max_x < 0.0f || min_x >= (float)NEXUS_FB_W ||
        max_y < 0.0f || min_y >= (float)NEXUS_FB_H) return 0;
    if (min_x < 0.0f) min_x = 0.0f;
    if (min_y < 0.0f) min_y = 0.0f;
    if (max_x > (float)(NEXUS_FB_W - 1)) max_x = (float)(NEXUS_FB_W - 1);
    if (max_y > (float)(NEXUS_FB_H - 1)) max_y = (float)(NEXUS_FB_H - 1);

    for (y = (int)min_y; y <= (int)max_y; ++y) {
        for (x = (int)min_x; x <= (int)max_x; ++x) {
            float px = (float)x + 0.5f;
            float py = (float)y + 0.5f;
            float w0 = edge(xy[ib][0], xy[ib][1], xy[ic][0], xy[ic][1],
                            px, py) / area;
            float w1 = edge(xy[ic][0], xy[ic][1], xy[ia][0], xy[ia][1],
                            px, py) / area;
            float w2 = 1.0f - w0 - w1;
            float u, v;
            int tx, ty, pixel;
            uint16_t word;

            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
            if (system_clip_state_verified &&
                (x > system_clip_x || y > system_clip_y)) continue;
            u = w0 * quad_u(ia) + w1 * quad_u(ib) + w2 * quad_u(ic);
            v = w0 * quad_v(ia) + w1 * quad_v(ib) + w2 * quad_v(ic);
            tx = (int)(u * (float)width);
            ty = (int)(v * (float)height);
            if (tx < 0) tx = 0;
            if (ty < 0) ty = 0;
            if (tx >= width) tx = width - 1;
            if (ty >= height) ty = height - 1;
            pixel = ty * width + tx;
            word = read_le16(tex + pixel * 2);
            /* Ymir VDP1PlotTexturedLine: in RGB mode bit 15 controls
             * transparency, while ECD independently recognizes exactly
             * 0x7fff as an end code. TPD disables transparent-pixel
             * handling; disabling ECD makes 0x7fff an opaque RGB value. */
            if ((draw_mode & UINT16_C(0x0080)) == 0U &&
                word == UINT16_C(0x7fff)) {
                ++*transparent;
                continue;
            }
            if ((draw_mode & UINT16_C(0x0040)) == 0U &&
                (word & UINT16_C(0x8000)) == 0U) {
                ++*transparent;
                continue;
            }
            fb->rgba_buffer[y * NEXUS_FB_W + x] = bgr555_to_rgba(word);
            ++*written;
        }
    }
    return 1;
}

int nexus_v1_vdp1_capture_decode_direct_color(
    Nexus_V1_Vdp1DirectColorFramebuffer *framebuffer,
    const Nexus_V1_Vdp1CaptureCompositeInput *input,
    Nexus_V1_Vdp1DirectColorCaptureReceipt *out_receipt)
{
    Nexus_V1_Vdp1DirectColorCaptureReceipt receipt;
    Nexus_V1_Vdp1DirectColorFramebuffer *working;
    Nexus_V1_Vdp1TextureCommand command;
    float xy[4][2];

    memset(&receipt, 0, sizeof(receipt));
    receipt.capture_only = 1;
    receipt.fallback_visuals_permitted = 0;
    if (!out_receipt) return 0;
    if (!framebuffer || !input || !input->command || !input->texture_span ||
        input->command_size != NEXUS_V1_VDP1_COMMAND_BYTES ||
        input->texture_span_size <= 0 || input->screen_origin_x < 0 ||
        input->screen_origin_x >= NEXUS_FB_W || input->screen_origin_y < 0 ||
        input->screen_origin_y >= NEXUS_FB_H ||
        !input->original_saturn_capture_verified ||
        nexus_v1_vdp1_texture_command_parse(input->command,
            input->command_size, &command) != 0 || !command.texture_command ||
        command.colour_mode != 5U || !command.texture_source_range_valid ||
        command.texture_byte_count != (uint32_t)input->texture_span_size ||
        (input->texture_span_size & 1) != 0) {
        *out_receipt = receipt;
        return 0;
    }
    working = (Nexus_V1_Vdp1DirectColorFramebuffer *)malloc(sizeof(*working));
    if (!working) {
        *out_receipt = receipt;
        return 0;
    }
    *working = *framebuffer;
    receipt.command_framed = 1;
    receipt.direct_color_mode = 1;
    receipt.source_word_order_verified = 1;
    if (input->dgn_direct_image || input->dgn_direct_image_size != 0 ||
        input->dgn_direct_source_hash_verified) {
        if (!input->dgn_direct_image ||
            input->dgn_direct_image_size != input->texture_span_size ||
            !input->dgn_direct_source_hash_verified ||
            !swapped_words_equal(input->texture_span,
                                 input->texture_span_size,
                                 input->dgn_direct_image,
                                 input->dgn_direct_image_size)) {
            *out_receipt = receipt;
            return 0;
        }
        receipt.source_join_verified = 1;
    }
    receipt.coordinate_words_framed = command.coordinate_words_framed;
    receipt.original_saturn_capture_verified = 1;
    xy[0][0] = (float)input->screen_origin_x + (float)command.xa;
    xy[0][1] = (float)input->screen_origin_y + (float)command.ya;
    xy[1][0] = (float)input->screen_origin_x + (float)command.xb;
    xy[1][1] = (float)input->screen_origin_y + (float)command.yb;
    xy[2][0] = (float)input->screen_origin_x + (float)command.xc;
    xy[2][1] = (float)input->screen_origin_y + (float)command.yc;
    xy[3][0] = (float)input->screen_origin_x + (float)command.xd;
    xy[3][1] = (float)input->screen_origin_y + (float)command.yd;
    if (xy[0][0] == xy[1][0] && xy[0][1] == xy[1][1]) {
        free(working);
        *out_receipt = receipt;
        return 0;
    }
    (void)direct_color_triangle(working, xy, 0, 1, 2, input->texture_span,
        command.texture_width, command.texture_height,
        input->system_clip_state_verified, input->system_clip_x,
        input->system_clip_y, command.draw_mode,
        &receipt.written_pixels, &receipt.transparent_pixels);
    (void)direct_color_triangle(working, xy, 0, 2, 3, input->texture_span,
        command.texture_width, command.texture_height,
        input->system_clip_state_verified, input->system_clip_x,
        input->system_clip_y, command.draw_mode,
        &receipt.written_pixels, &receipt.transparent_pixels);
    /* A completely transparent, source-authenticated command is still a
     * valid capture decode; zero writes are meaningful VDP1 behavior. */
    receipt.valid = 1;
    /* No DGN owner/material receipt is accepted by this API. */
    receipt.renderer_permitted = 0;
    if (receipt.valid) *framebuffer = *working;
    free(working);
    *out_receipt = receipt;
    return receipt.valid;
}

static int composite_triangle(Nexus_Framebuffer *fb,
                              float xy[4][2],
                              int ia, int ib, int ic,
                              const uint8_t *tex, int width, int height,
                              int palette_base,
                              int system_clip_state_verified,
                              int system_clip_x, int system_clip_y,
                              int user_clip_state_verified,
                              int user_clip_x0, int user_clip_y0,
                              int user_clip_x1, int user_clip_y1,
                              uint16_t draw_mode, int *written,
                              int *transparent, int *end_code,
                              const uint16_t end_after[256])
{
    float area;
    float min_x, max_x, min_y, max_y;
    int x, y;

    area = edge(xy[ia][0], xy[ia][1], xy[ib][0], xy[ib][1],
                xy[ic][0], xy[ic][1]);
    if (area == 0.0f) return 0;
    min_x = xy[ia][0];
    max_x = xy[ia][0];
    min_y = xy[ia][1];
    max_y = xy[ia][1];
    for (x = 0; x < 3; ++x) {
        int index = x == 0 ? ia : (x == 1 ? ib : ic);
        if (xy[index][0] < min_x) min_x = xy[index][0];
        if (xy[index][0] > max_x) max_x = xy[index][0];
        if (xy[index][1] < min_y) min_y = xy[index][1];
        if (xy[index][1] > max_y) max_y = xy[index][1];
    }
    /* Keep the indexed mode-1 capture lane on the same live VDP1 envelope. */
    if (system_clip_state_verified) {
        if (system_clip_x < 0 || system_clip_y < 0) return 0;
        if (max_x > (float)system_clip_x) max_x = (float)system_clip_x;
        if (max_y > (float)system_clip_y) max_y = (float)system_clip_y;
    }
    if (max_x < 0.0f || min_x >= (float)NEXUS_FB_W ||
        max_y < 0.0f || min_y >= (float)NEXUS_FB_H) return 0;
    if (min_x < 0.0f) min_x = 0.0f;
    if (min_y < 0.0f) min_y = 0.0f;
    if (max_x > (float)(NEXUS_FB_W - 1)) max_x = (float)(NEXUS_FB_W - 1);
    if (max_y > (float)(NEXUS_FB_H - 1)) max_y = (float)(NEXUS_FB_H - 1);

    for (y = (int)min_y; y <= (int)max_y; ++y) {
        for (x = (int)min_x; x <= (int)max_x; ++x) {
            float px = (float)x + 0.5f;
            float py = (float)y + 0.5f;
            float w0 = edge(xy[ib][0], xy[ib][1], xy[ic][0], xy[ic][1],
                            px, py) / area;
            float w1 = edge(xy[ic][0], xy[ic][1], xy[ia][0], xy[ia][1],
                            px, py) / area;
            float w2 = 1.0f - w0 - w1;
            float u, v;
            int tx, ty, pixel, index;
            uint8_t texel;

            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
            if (system_clip_state_verified &&
                (x > system_clip_x || y > system_clip_y)) continue;
            if ((draw_mode & UINT16_C(0x0400)) != 0U) {
                int inside_user_clip;
                if (user_clip_state_verified) {
                    inside_user_clip = x >= user_clip_x0 &&
                        x <= user_clip_x1 && y >= user_clip_y0 &&
                        y <= user_clip_y1;
                    if (((draw_mode & UINT16_C(0x0200)) == 0U &&
                         !inside_user_clip) ||
                        ((draw_mode & UINT16_C(0x0200)) != 0U &&
                         inside_user_clip)) continue;
                }
            }
            u = w0 * quad_u(ia) + w1 * quad_u(ib) + w2 * quad_u(ic);
            v = w0 * quad_v(ia) + w1 * quad_v(ib) + w2 * quad_v(ic);
            tx = (int)(u * (float)width);
            ty = (int)(v * (float)height);
            if (tx < 0) tx = 0;
            if (ty < 0) ty = 0;
            if (tx >= width) tx = width - 1;
            if (ty >= height) ty = height - 1;
            pixel = ty * width + tx;
            texel = (pixel & 1) == 0 ? (uint8_t)(tex[pixel >> 1] >> 4U) :
                (uint8_t)(tex[pixel >> 1] & 0x0fU);
            if ((draw_mode & 0x0080U) == 0U && (unsigned)tx >= end_after[ty]) continue;
            if (texel == 0U && (draw_mode & 0x0040U) == 0U) {
                ++*transparent;
                continue;
            }
            if (texel == 0x0fU && (draw_mode & 0x0080U) == 0U) {
                ++*end_code;
                continue;
            }
            index = y * NEXUS_FB_W + x;
            fb->color_buffer[index] = (uint8_t)(palette_base + texel);
            fb->z_buffer[index] = 0.0f;
            ++*written;
        }
    }
    return 1;
}

int nexus_v1_vdp1_capture_composite_mode1(
    Nexus_Framebuffer *framebuffer,
    const Nexus_V1_Vdp1CaptureCompositeInput *input,
    Nexus_V1_Vdp1CaptureCompositeReceipt *out_receipt)
{
    Nexus_V1_Vdp1CaptureCompositeReceipt receipt;
    Nexus_Framebuffer *working;
    Nexus_V1_Vdp1TextureCommand command;
    uint16_t palette[16];
    float xy[4][2];
    uint16_t end_after[256];
    int index;
    int source_has_end_code = 0;

    int item_source;
    const uint8_t *source_image;
    const uint8_t *source_palette;
    int source_image_size;
    int source_palette_size;

    for (index = 0; index < 256; ++index) end_after[index] = UINT16_MAX;

    if (!out_receipt) return 0;
    memset(&receipt, 0, sizeof(receipt));
    receipt.fallback_visuals_permitted = 0;
    item_source = input && input->item_source_hash_verified;
    source_image = input ? (item_source ? input->item_image : input->dgn_image) : NULL;
    source_palette = input ? (item_source ? input->item_palette : input->dgn_palette) : NULL;
    source_image_size = input ? (item_source ? input->item_image_size : input->dgn_image_size) : 0;
    source_palette_size = input ? (item_source ? input->item_palette_size : input->dgn_palette_size) : 0;
    if (!framebuffer || !input || !input->command || !input->texture_span ||
        (!input->transparent_capture_noop_verified &&
         (!input->palette_state || !source_image || !source_palette)) ||
        input->command_size != NEXUS_V1_VDP1_COMMAND_BYTES ||
        (!input->transparent_capture_noop_verified &&
         (input->palette_state_size != 32 || source_palette_size != 32 ||
          source_image_size <= 0)) ||
        input->texture_span_size <= 0 ||
        input->screen_origin_x < 0 || input->screen_origin_x >= NEXUS_FB_W ||
        input->screen_origin_y < 0 || input->screen_origin_y >= NEXUS_FB_H ||
        input->palette_slot_base < 0 || input->palette_slot_base > 240 ||
        (input->user_clip_state_verified &&
         (input->user_clip_x0 < 0 || input->user_clip_y0 < 0 ||
          input->user_clip_x1 < input->user_clip_x0 ||
          input->user_clip_y1 < input->user_clip_y0)) ||
        (!input->transparent_capture_noop_verified &&
         (!input->dgn_source_hash_verified && !item_source)) ||
        (item_source && input->dgn_source_hash_verified) ||
        !input->original_saturn_capture_verified ||
        nexus_v1_vdp1_texture_command_parse(input->command,
            input->command_size, &command) != 0 || !command.texture_command ||
        command.colour_mode != 1U || !command.texture_source_range_valid ||
        ((command.draw_mode & UINT16_C(0x0400)) != 0U &&
         !input->user_clip_state_verified) ||
        command.texture_byte_count != (uint32_t)input->texture_span_size ||
        (!input->transparent_capture_noop_verified &&
         (input->texture_span_size != source_image_size ||
          !swapped_words_equal(input->texture_span, input->texture_span_size,
                               source_image, source_image_size) ||
          !swapped_words_equal(input->palette_state, input->palette_state_size,
                               source_palette, source_palette_size))) ||
        (input->transparent_capture_noop_verified &&
         ((command.draw_mode & UINT16_C(0x0040)) != 0U ||
          !bytes_all_zero(input->texture_span, input->texture_span_size)))) {
        *out_receipt = receipt;
        return 0;
    }
    /* Keep a single-command replay atomic as well as the sequence replay.
     * A valid command can still produce no visible pixel when its captured
     * coordinates are outside the host framebuffer; palette and pixels must
     * not be published for that failed receipt. */
    working = (Nexus_Framebuffer *)malloc(sizeof(*working));
    if (!working) {
        *out_receipt = receipt;
        return 0;
    }
    *working = *framebuffer;
    receipt.command_framed = 1;
    receipt.mode1_lookup = 1;
    receipt.coordinate_words_framed = command.coordinate_words_framed;
    receipt.original_saturn_capture_verified = 1;
    receipt.source_join_verified = input->transparent_capture_noop_verified ? 0 : 1;
    receipt.item_source_join_verified = item_source && !input->transparent_capture_noop_verified;
    receipt.palette_join_verified = input->transparent_capture_noop_verified ? 0 : 1;
    receipt.structure3_face_owner_join_verified =
        input->dgn_structure3_face_owner_verified ? 1 : 0;
    receipt.transparent_noop_verified = input->transparent_capture_noop_verified ? 1 : 0;
    receipt.palette_slot_base = input->palette_slot_base;
    receipt.screen_origin_x = input->screen_origin_x;
    receipt.screen_origin_y = input->screen_origin_y;

    if (input->transparent_capture_noop_verified) {
        receipt.transparent_pixels = command.texture_width * command.texture_height;
        receipt.valid = 1;
        receipt.renderer_permitted = 0;
        free(working);
        *out_receipt = receipt;
        return 1;
    }
    for (index = 0; index < 16; ++index) {
        palette[index] = read_le16(input->palette_state + index * 2);
        working->palette[input->palette_slot_base + index] =
            bgr555_to_rgba(palette[index]);
    }
    xy[0][0] = (float)input->screen_origin_x + (float)command.xa;
    xy[0][1] = (float)input->screen_origin_y + (float)command.ya;
    xy[1][0] = (float)input->screen_origin_x + (float)command.xb;
    xy[1][1] = (float)input->screen_origin_y + (float)command.yb;
    xy[2][0] = (float)input->screen_origin_x + (float)command.xc;
    xy[2][1] = (float)input->screen_origin_y + (float)command.yc;
    xy[3][0] = (float)input->screen_origin_x + (float)command.xd;
    xy[3][1] = (float)input->screen_origin_y + (float)command.yd;
    if (!(command.draw_mode & 0x0080U)) {
        int row, column;
        for (row = 0; row < command.texture_height; ++row) {
            int codes_seen = 0;
            for (column = 0; column < command.texture_width; ++column) {
                int pixel = row * command.texture_width + column;
                uint8_t packed = source_image[pixel >> 1];
                uint8_t texel = (pixel & 1) ? packed & 15U : packed >> 4U;
                if (texel == 15U) {
                    source_has_end_code = 1;
                    if (++codes_seen == 2) {
                        end_after[row] = (uint16_t)column;
                        break;
                    }
                }
            }
        }
    }
    if (xy[0][0] == xy[1][0] && xy[0][1] == xy[1][1]) {
        if (input->capture_allow_zero_pixel_command) {
            receipt.valid = 1;
            receipt.renderer_permitted = 0;
            free(working);
            *out_receipt = receipt;
            return 1;
        }
        free(working);
        *out_receipt = receipt;
        return 0;
    }
    (void)composite_triangle(working, xy, 0, 1, 2,
        source_image, command.texture_width, command.texture_height,
        input->palette_slot_base, input->system_clip_state_verified,
        input->system_clip_x, input->system_clip_y,
        input->user_clip_state_verified, input->user_clip_x0,
        input->user_clip_y0, input->user_clip_x1, input->user_clip_y1,
        command.draw_mode,
        &receipt.written_pixels, &receipt.transparent_pixels,
        &receipt.end_code_pixels, end_after);
    (void)composite_triangle(working, xy, 0, 2, 3,
        source_image, command.texture_width, command.texture_height,
        input->palette_slot_base, input->system_clip_state_verified,
        input->system_clip_x, input->system_clip_y,
        input->user_clip_state_verified, input->user_clip_x0,
        input->user_clip_y0, input->user_clip_x1, input->user_clip_y1,
        command.draw_mode,
        &receipt.written_pixels, &receipt.transparent_pixels,
        &receipt.end_code_pixels, end_after);
    receipt.valid = receipt.written_pixels > 0 ||
        input->capture_allow_zero_pixel_command;
    /* Source-row scanning cannot model VDP1's resampling and direction when
     * an end code is encountered. Keep that result capture-only. */
    receipt.renderer_permitted = receipt.written_pixels > 0 && !source_has_end_code &&
        /* This indexed preview does not implement these hardware operations.
         * Their captured pixels remain useful as a diagnostic only. */
        !(command.control & UINT16_C(0x0030)) &&
        !(command.draw_mode & UINT16_C(0x9107));
    if (receipt.valid) *framebuffer = *working;
    free(working);
    *out_receipt = receipt;
    return receipt.valid;
}

int nexus_v1_vdp1_capture_composite_mode1_sequence(
    Nexus_Framebuffer *framebuffer,
    const Nexus_V1_Vdp1CaptureSequenceInput *input,
    Nexus_V1_Vdp1CaptureSequenceReceipt *out_receipt)
{
    Nexus_V1_Vdp1CaptureSequenceReceipt receipt;
    Nexus_Framebuffer *working;
    int i;
    int renderer_accurate = 1;

    memset(&receipt, 0, sizeof(receipt));
    if (!out_receipt) return 0;
    if (!framebuffer || !input || !input->commands ||
        input->command_count <= 0 || input->command_count > 256 ||
        !input->system_clip_state_verified ||
        !input->local_coordinate_state_verified ||
        !input->display_origin_state_verified ||
        !input->command_order_verified || !input->end_record_verified) {
        *out_receipt = receipt;
        return 0;
    }
    if ((input->command_origin_x || input->command_origin_y ||
         input->command_origin_verified) &&
        (!input->command_origin_x || !input->command_origin_y ||
         !input->command_origin_verified)) {
        *out_receipt = receipt;
        return 0;
    }
    working = (Nexus_Framebuffer *)malloc(sizeof(*working));
    if (!working) {
        *out_receipt = receipt;
        return 0;
    }
    *working = *framebuffer;
    receipt.sequence_state_verified = 1;
    receipt.command_count = input->command_count;
    receipt.display_origin_verified = 1;
    receipt.display_origin_x = input->display_origin_x;
    receipt.display_origin_y = input->display_origin_y;
    receipt.command_order_verified = 1;
    receipt.end_record_verified = 1;
    receipt.system_clip_state_verified = input->system_clip_state_verified;
    receipt.system_clip_x = input->system_clip_x;
    receipt.system_clip_y = input->system_clip_y;
    for (i = 0; i < input->command_count; ++i) {
        Nexus_V1_Vdp1CaptureCompositeReceipt command_receipt;
        if (!nexus_v1_vdp1_capture_composite_mode1(
                working, &input->commands[i], &command_receipt)) {
            receipt.command_frames_verified += command_receipt.command_framed;
            receipt.source_joins_verified += command_receipt.source_join_verified;
            receipt.palette_joins_verified += command_receipt.palette_join_verified;
            receipt.structure3_face_owner_joins_verified +=
                command_receipt.structure3_face_owner_join_verified;
            receipt.transparent_pixels += command_receipt.transparent_pixels;
            if (input->commands[i].capture_allow_zero_pixel_command) {
                ++receipt.capture_gap_commands;
                continue;
            }
            free(working);
            *out_receipt = receipt;
            return 0;
        }
        if ((input->command_origin_verified &&
             (!input->command_origin_verified[i] ||
              input->commands[i].screen_origin_x != input->command_origin_x[i] ||
              input->commands[i].screen_origin_y != input->command_origin_y[i])) ||
            (!input->command_origin_verified &&
             (input->commands[i].screen_origin_x != input->display_origin_x ||
              input->commands[i].screen_origin_y != input->display_origin_y))) {
            if (input->commands[i].capture_allow_zero_pixel_command) {
                ++receipt.capture_gap_commands;
                continue;
            }
            free(working);
            *out_receipt = receipt;
            return 0;
        }
        receipt.command_frames_verified += command_receipt.command_framed;
        receipt.source_joins_verified += command_receipt.source_join_verified;
        receipt.palette_joins_verified += command_receipt.palette_join_verified;
        receipt.structure3_face_owner_joins_verified +=
            command_receipt.structure3_face_owner_join_verified;
        receipt.written_pixels += command_receipt.written_pixels;
        receipt.transparent_pixels += command_receipt.transparent_pixels;
        receipt.end_code_pixels += command_receipt.end_code_pixels;
        if (command_receipt.written_pixels > 0 &&
            (!command_receipt.renderer_permitted ||
             (input->commands[i].system_clip_state_verified &&
              (input->commands[i].system_clip_x >= NEXUS_FB_W ||
               input->commands[i].system_clip_y >= NEXUS_FB_H))))
            renderer_accurate = 0;
        receipt.transparent_noop_commands +=
            command_receipt.transparent_noop_verified;
    }
    if (receipt.command_frames_verified + receipt.capture_gap_commands !=
            input->command_count ||
        receipt.source_joins_verified + receipt.transparent_noop_commands +
            receipt.capture_gap_commands != input->command_count ||
        receipt.palette_joins_verified + receipt.transparent_noop_commands +
            receipt.capture_gap_commands !=
            input->command_count) {
        free(working);
        *out_receipt = receipt;
        return 0;
    }
    *framebuffer = *working;
    free(working);
    receipt.valid = receipt.written_pixels > 0 ||
        (input->command_count > 0 && receipt.capture_gap_commands > 0);
    receipt.renderer_permitted = receipt.written_pixels > 0 && renderer_accurate;
    /* The authenticated Saturn envelope can exceed Firestaff's 320x224 V1
     * destination. Preserve the replay receipt, but never present that host
     * crop as a production-equivalent Saturn framebuffer. */
    if (input->system_clip_x >= NEXUS_FB_W ||
        input->system_clip_y >= NEXUS_FB_H)
        receipt.renderer_permitted = 0;
    *out_receipt = receipt;
    return receipt.valid;
}

int nexus_v1_vdp1_capture_composite_mode1_rgba_sequence(
    Nexus_V1_Vdp1RgbaCaptureFramebuffer *framebuffer,
    const Nexus_V1_Vdp1RgbaCaptureSequenceInput *input,
    Nexus_V1_Vdp1RgbaCaptureSequenceReceipt *out_receipt)
{
    Nexus_V1_Vdp1RgbaCaptureSequenceReceipt receipt;
    Nexus_V1_Vdp1RgbaCaptureFramebuffer *working = NULL;
    Nexus_Framebuffer *command_framebuffer = NULL;
    uint32_t previous_trace_index = 0U;
    int i;
    int ok = 0;

    memset(&receipt, 0, sizeof(receipt));
    receipt.capture_only = 1;
    if (!out_receipt) return 0;
    *out_receipt = receipt;
    if (!framebuffer || !input || !input->commands ||
        !input->command_trace_indices || !input->command_origin_x ||
        !input->command_origin_y || !input->command_origin_verified ||
        input->command_count <= 0 ||
        input->command_count > NEXUS_V1_VDP1_SEQUENCE_MAX_COMMANDS ||
        input->trace_draw_command_count < input->command_count ||
        input->trace_row_count < input->trace_draw_command_count ||
        input->trace_row_count <= 0 || !input->trace_complete_verified ||
        !input->command_order_verified ||
        !input->local_coordinate_state_verified ||
        !input->end_record_verified || !input->system_clip_state_verified ||
        input->system_clip_x < 0 || input->system_clip_y < 0) return 0;

    working = (Nexus_V1_Vdp1RgbaCaptureFramebuffer *)malloc(sizeof(*working));
    command_framebuffer = (Nexus_Framebuffer *)malloc(
        sizeof(*command_framebuffer));
    if (!working || !command_framebuffer) goto cleanup;
    *working = *framebuffer;
    receipt.command_order_verified = 1;
    receipt.trace_complete_verified = 1;
    receipt.end_record_verified = 1;
    receipt.local_coordinate_state_verified = 1;
    receipt.system_clip_state_verified = 1;
    receipt.command_count = input->command_count;
    receipt.capture_gap_commands = input->trace_draw_command_count -
        input->command_count;

    for (i = 0; i < input->command_count; ++i) {
        const Nexus_V1_Vdp1CaptureCompositeInput *provided =
            &input->commands[i];
        Nexus_V1_Vdp1CaptureCompositeInput command = *provided;
        Nexus_V1_Vdp1TextureCommand parsed;
        Nexus_V1_Vdp1CaptureCompositeReceipt command_receipt;
        uint32_t trace_index = input->command_trace_indices[i];
        size_t pixel;
        uint16_t gouraud_shades[4] = {0};
        int uniform_shade = 1;

        if (!input->command_origin_verified[i] ||
            trace_index >= (uint32_t)input->trace_row_count ||
            (i > 0 && trace_index <= previous_trace_index) ||
            command.screen_origin_x != input->command_origin_x[i] ||
            command.screen_origin_y != input->command_origin_y[i] ||
            !command.system_clip_state_verified ||
            command.system_clip_x < 0 || command.system_clip_y < 0 ||
            !command.original_saturn_capture_verified ||
            !command.command || command.command_size !=
                NEXUS_V1_VDP1_COMMAND_BYTES ||
            nexus_v1_vdp1_texture_command_parse(command.command,
                command.command_size, &parsed) != 0 ||
            !parsed.texture_command || parsed.command_type != 2U ||
            parsed.colour_mode != 1U ||
            ((parsed.draw_mode & UINT16_C(0x0400)) != 0U &&
             (!command.user_clip_state_verified ||
              command.user_clip_x0 < 0 || command.user_clip_y0 < 0 ||
              command.user_clip_x1 < command.user_clip_x0 ||
              command.user_clip_y1 < command.user_clip_y0))) goto cleanup;

        previous_trace_index = trace_index;
        if ((parsed.draw_mode & UINT16_C(0x0200)) != 0U &&
            (parsed.draw_mode & UINT16_C(0x0400)) == 0U) goto cleanup;
        if ((parsed.draw_mode & UINT16_C(0x0400)) != 0U)
            ++receipt.user_clip_commands_verified;
        if ((parsed.draw_mode & UINT16_C(0x0004)) != 0U) {
            uint32_t table_offset = (uint32_t)parsed.gouraud_table_word << 3U;
            uint16_t shade[4];
            int corner;
            if (!input->vdp1_vram_hash_verified || !input->vdp1_vram ||
                input->vdp1_vram_size < 8 ||
                table_offset > (uint32_t)input->vdp1_vram_size - 8U)
                goto cleanup;
            for (corner = 0; corner < 4; ++corner)
                shade[corner] = read_le16(input->vdp1_vram + table_offset +
                    (uint32_t)corner * 2U);
            memcpy(gouraud_shades, shade, sizeof(shade));
            uniform_shade = shade[0] == shade[1] && shade[0] == shade[2] &&
                shade[0] == shade[3];
        }
        /* The per-command palette is resolved immediately after drawing, so
         * every command can use slot zero without invalidating older pixels. */
        command.palette_slot_base = 0;
        command.capture_allow_zero_pixel_command = 1;
        nexus_fb_init(command_framebuffer);
        nexus_fb_clear(command_framebuffer);
        memset(&command_receipt, 0, sizeof(command_receipt));
        if (!nexus_v1_vdp1_capture_composite_mode1(
                command_framebuffer, &command, &command_receipt) ||
            !command_receipt.valid || !command_receipt.source_join_verified ||
            !command_receipt.palette_join_verified) {
            receipt.source_joins_verified +=
                command_receipt.source_join_verified;
            receipt.palette_joins_verified +=
                command_receipt.palette_join_verified;
            receipt.transparent_pixels += command_receipt.transparent_pixels;
            goto cleanup;
        }
        /* The preceding compositor verifies the retail image and CLUT
         * against the captured spans. Use the shared Ymir scanline stepper
         * for varying shade tables, preserving the existing destination
         * for VDP1 color calculation. */
        if ((parsed.draw_mode & UINT16_C(0x0004)) != 0U && !uniform_shade) {
            Nexus_V1_Vdp1YmirCaptureSurface *surface;
            Nexus_V1_Vdp1YmirCaptureInput stepper = {0};
            Nexus_V1_Vdp1YmirCaptureReceipt stepped;
            surface = (Nexus_V1_Vdp1YmirCaptureSurface *)malloc(sizeof(*surface));
            if (!surface) goto cleanup;
            memcpy(surface->rgba, working->rgba_buffer, sizeof(surface->rgba));
            memset(surface->command_owner, 0xff, sizeof(surface->command_owner));
            stepper.command = command.command;
            stepper.command_size = command.command_size;
            stepper.texture_bytes = command.item_source_hash_verified
                ? command.item_image : command.dgn_image;
            stepper.texture_size = command.texture_span_size;
            stepper.palette_bytes = command.palette_state;
            stepper.palette_size = command.palette_state_size;
            stepper.vdp1_vram = input->vdp1_vram;
            stepper.vdp1_vram_size = input->vdp1_vram_size;
            stepper.vdp1_vram_hash_verified = input->vdp1_vram_hash_verified;
            stepper.command_capture_verified = command.original_saturn_capture_verified;
            stepper.texture_capture_verified = 1;
            stepper.local_origin_verified = 1;
            stepper.local_origin_x = command.screen_origin_x;
            stepper.local_origin_y = command.screen_origin_y;
            stepper.system_clip_verified = command.system_clip_state_verified;
            stepper.sys_clip_h = command.system_clip_x;
            stepper.sys_clip_v = command.system_clip_y;
            stepper.user_clip_verified = command.user_clip_state_verified;
            stepper.user_clip_x0 = command.user_clip_x0;
            stepper.user_clip_y0 = command.user_clip_y0;
            stepper.user_clip_x1 = command.user_clip_x1;
            stepper.user_clip_y1 = command.user_clip_y1;
            stepper.single_density_verified = 1;
            if (!nexus_v1_vdp1_ymir_capture_rasterize_mode1_distorted(
                    surface, &stepper, &stepped) || !stepped.valid) {
                free(surface);
                goto cleanup;
            }
            memcpy(working->rgba_buffer, surface->rgba, sizeof(surface->rgba));
            free(surface);
            ++receipt.source_joins_verified;
            ++receipt.palette_joins_verified;
            receipt.written_pixels += stepped.pixels_written;
            receipt.transparent_pixels += stepped.transparent_texels;
            ++receipt.gouraud_commands_applied;
            continue;
        }
        receipt.source_joins_verified += command_receipt.source_join_verified;
        receipt.palette_joins_verified += command_receipt.palette_join_verified;
        receipt.written_pixels += command_receipt.written_pixels;
        receipt.transparent_pixels += command_receipt.transparent_pixels;
        for (pixel = 0U; pixel < NEXUS_FB_W * NEXUS_FB_H; ++pixel) {
            uint8_t palette_index = command_framebuffer->color_buffer[pixel];
            if (command_framebuffer->z_buffer[pixel] != 1e30f) {
                uint32_t rgba = command_framebuffer->palette[palette_index];
                if ((parsed.draw_mode & UINT16_C(0x0004)) != 0U && uniform_shade)
                    rgba = apply_uniform_gouraud_rgba(rgba, gouraud_shades[0]);
                working->rgba_buffer[pixel] = rgba;
            }
        }
        if ((parsed.draw_mode & UINT16_C(0x0004)) != 0U)
            ++receipt.gouraud_commands_applied;
    }
    if (receipt.source_joins_verified != input->command_count ||
        receipt.palette_joins_verified != input->command_count) goto cleanup;
    receipt.valid = 1;
    receipt.renderer_permitted = 0;
    *framebuffer = *working;
    ok = 1;

cleanup:
    free(command_framebuffer);
    free(working);
    if (!ok) {
        receipt.valid = 0;
        receipt.renderer_permitted = 0;
    }
    *out_receipt = receipt;
    return ok;
}

int nexus_v1_vdp1_capture_replay_vram_sequence(
    Nexus_Framebuffer *framebuffer,
    const Nexus_V1_Vdp1CaptureVramSequenceInput *input,
    Nexus_V1_Vdp1CaptureVramSequenceReceipt *out_receipt)
{
    Nexus_V1_Vdp1CaptureVramSequenceReceipt receipt;
    Nexus_V1_Vdp1CaptureSequenceInput replay_input;
    Nexus_V1_Vdp1CaptureCompositeInput commands[
        NEXUS_V1_VDP1_SEQUENCE_MAX_COMMANDS];
    int command_origin_x[NEXUS_V1_VDP1_SEQUENCE_MAX_COMMANDS];
    int command_origin_y[NEXUS_V1_VDP1_SEQUENCE_MAX_COMMANDS];
    uint8_t command_origin_verified[NEXUS_V1_VDP1_SEQUENCE_MAX_COMMANDS];
    int i;

    if (!out_receipt) return 0;
    memset(&receipt, 0, sizeof(receipt));
    receipt.semantic_admission_blocked = 1;
    memset(&replay_input, 0, sizeof(replay_input));
    memset(commands, 0, sizeof(commands));
    memset(command_origin_x, 0, sizeof(command_origin_x));
    memset(command_origin_y, 0, sizeof(command_origin_y));
    memset(command_origin_verified, 0, sizeof(command_origin_verified));
    if (!framebuffer || !input || !input->vdp1_vram ||
        input->vdp1_vram_size != (int)NEXUS_V1_VDP1_VRAM_BYTES ||
        !input->original_saturn_capture_verified || !input->resolve_material ||
        (input->system_clip_state_present &&
         (input->system_clip_x > 0x1fffU || input->system_clip_y > 0x1fffU)) ||
        !(input->trace_commands ?
          (input->trace_complete_verified && input->trace_offsets &&
           nexus_v1_vdp1_command_sequence_trace(input->trace_commands,
               input->trace_offsets, input->trace_command_count,
               &receipt.command_sequence)) :
          (!input->trace_offsets && !input->trace_command_count &&
           !input->trace_complete_verified && nexus_v1_vdp1_command_sequence_frame(
            &(Nexus_V1_Vdp1CommandSequenceInput){
                input->vdp1_vram, input->vdp1_vram_size, input->copr_word,
                input->system_clip_state_present, input->system_clip_x,
                input->system_clip_y},
            &receipt.command_sequence))) ||
        !receipt.command_sequence.valid || !receipt.command_sequence.complete ||
        !receipt.command_sequence.display_origin_verified ||
        receipt.command_sequence.draw_count <= 0 ||
        receipt.command_sequence.draw_count >
            NEXUS_V1_VDP1_SEQUENCE_MAX_COMMANDS) {
        *out_receipt = receipt;
        return 0;
    }

    /* A trace can begin after the last system-clip command. A captured
     * register value supplies the initial state until the trace changes it. */
    if (input->trace_commands && input->system_clip_state_present) {
        for (i = 0; i < receipt.command_sequence.command_count; ++i) {
            Nexus_V1_Vdp1CommandClipState *clip =
                &receipt.command_sequence.command_clips[i];
            if (clip->system_verified) break;
            clip->system_verified = 1;
            clip->system_x = (uint16_t)input->system_clip_x;
            clip->system_y = (uint16_t)input->system_clip_y;
        }
        if (!receipt.command_sequence.system_clip_state_verified) {
            receipt.command_sequence.system_clip_state_verified = 1;
            receipt.command_sequence.system_clip_x = input->system_clip_x;
            receipt.command_sequence.system_clip_y = input->system_clip_y;
        }
    }

    for (i = 0; i < receipt.command_sequence.command_count; ++i) {
        uint32_t offset = receipt.command_sequence.command_byte_offsets[i];
        uint32_t palette_offset;
        Nexus_V1_Vdp1TextureCommand parsed;
        const uint8_t *command = input->trace_commands ?
            input->trace_commands + (size_t)i * NEXUS_V1_VDP1_COMMAND_BYTES :
            input->vdp1_vram + offset;
        Nexus_V1_Vdp1CaptureCompositeInput *resolved;

        if (read_le16(command) & 0xc000U) {
            if (input->mode1_only_capture) ++receipt.skipped_non_draw_commands;
            continue;
        }
        if (nexus_v1_vdp1_texture_command_parse(
                command, NEXUS_V1_VDP1_COMMAND_BYTES, &parsed) != 0) {
            if (input->mode1_only_capture) {
                ++receipt.skipped_non_draw_commands;
                continue;
            }
            *out_receipt = receipt;
            return 0;
        }
        if (!parsed.texture_command || parsed.end_command) {
            if (input->mode1_only_capture)
                ++receipt.skipped_non_draw_commands;
            continue;
        }
        ++receipt.draw_commands_seen;
        if (receipt.draw_commands_seen >
                NEXUS_V1_VDP1_SEQUENCE_MAX_COMMANDS) {
            ++receipt.unresolved_draw_commands;
            *out_receipt = receipt;
            return 0;
        }
        if (!parsed.texture_source_range_valid ||
            parsed.texture_source_byte_end > NEXUS_V1_VDP1_VRAM_BYTES) {
            if (input->mode1_only_capture) {
                ++receipt.unowned_mode1_draw_commands;
                continue;
            }
            ++receipt.unresolved_draw_commands;
            *out_receipt = receipt;
            return 0;
        }
        if (parsed.colour_mode != 1U) {
            if (!input->mode1_only_capture) {
                ++receipt.unresolved_draw_commands;
                *out_receipt = receipt;
                return 0;
            }
            ++receipt.unowned_non_mode1_draw_commands;
            continue;
        }
        /* CMDCOLR is a VDP1 word address after the documented <<2
         * conversion; this byte-buffer API therefore uses <<3. */
        palette_offset = (((uint32_t)parsed.colour_control & ~UINT32_C(3)) << 3U);
        if (palette_offset > NEXUS_V1_VDP1_VRAM_BYTES - 32U) {
            if (input->mode1_only_capture) {
                ++receipt.unowned_mode1_draw_commands;
                continue;
            }
            ++receipt.unresolved_draw_commands;
            *out_receipt = receipt;
            return 0;
        }
        resolved = &commands[receipt.draw_commands_resolved];
        if (!input->resolve_material(
                input->vdp1_vram, input->vdp1_vram_size, command,
                NEXUS_V1_VDP1_COMMAND_BYTES, &parsed, offset, resolved,
                input->resolver_context)) {
            if (input->mode1_only_capture) {
                ++receipt.unowned_mode1_draw_commands;
                continue;
            }
            ++receipt.unresolved_draw_commands;
            *out_receipt = receipt;
            return 0;
        }
        ++receipt.draw_commands_resolved;
        resolved->command = command;
        resolved->command_size = NEXUS_V1_VDP1_COMMAND_BYTES;
        resolved->texture_span = input->vdp1_vram +
            parsed.texture_source_byte_offset;
        resolved->texture_span_size = (int)parsed.texture_byte_count;
        resolved->palette_state = input->vdp1_vram + palette_offset;
        resolved->palette_state_size = 32;
        resolved->original_saturn_capture_verified = 1;
        resolved->capture_allow_zero_pixel_command = input->mode1_only_capture;
        if (!receipt.command_sequence.command_origin_verified[i]) {
            *out_receipt = receipt;
            return 0;
        }
        resolved->screen_origin_x = receipt.command_sequence.command_origin_x[i];
        resolved->screen_origin_y = receipt.command_sequence.command_origin_y[i];
        command_origin_x[receipt.draw_commands_resolved - 1] =
            receipt.command_sequence.command_origin_x[i];
        command_origin_y[receipt.draw_commands_resolved - 1] =
            receipt.command_sequence.command_origin_y[i];
        command_origin_verified[receipt.draw_commands_resolved - 1] = 1U;
        {
            const Nexus_V1_Vdp1CommandClipState *clip =
                &receipt.command_sequence.command_clips[i];
            resolved->system_clip_state_verified = clip->system_verified;
            resolved->system_clip_x = clip->system_x;
            resolved->system_clip_y = clip->system_y;
            resolved->user_clip_state_verified = clip->user_verified;
            resolved->user_clip_x0 = clip->user_x0;
            resolved->user_clip_y0 = clip->user_y0;
            resolved->user_clip_x1 = clip->user_x1;
            resolved->user_clip_y1 = clip->user_y1;
            if (!clip->system_verified) {
                receipt.system_clip_state_missing = 1;
                if (!input->mode1_only_capture) {
                    *out_receipt = receipt;
                    return 0;
                }
            }
        }
    }
    if ((input->mode1_only_capture &&
         receipt.draw_commands_seen + receipt.skipped_non_draw_commands !=
             receipt.command_sequence.command_count) ||
        (!input->mode1_only_capture &&
         receipt.draw_commands_seen != receipt.command_sequence.draw_count) ||
        receipt.draw_commands_resolved +
            receipt.unowned_non_mode1_draw_commands +
            receipt.unowned_mode1_draw_commands !=
            receipt.draw_commands_seen) {
        *out_receipt = receipt;
        return 0;
    }

    replay_input.commands = commands;
    replay_input.command_count = receipt.draw_commands_resolved;
    replay_input.system_clip_state_verified =
        input->system_clip_state_present ||
        receipt.command_sequence.system_clip_state_verified;
    replay_input.system_clip_x = (int)receipt.command_sequence.system_clip_x;
    replay_input.system_clip_y = (int)receipt.command_sequence.system_clip_y;
    receipt.system_clip_state_verified =
        receipt.command_sequence.system_clip_state_verified;
    receipt.system_clip_x = replay_input.system_clip_x;
    receipt.system_clip_y = replay_input.system_clip_y;
    replay_input.local_coordinate_state_verified =
        receipt.command_sequence.local_coordinate_count > 0;
    replay_input.display_origin_state_verified =
        receipt.command_sequence.display_origin_verified;
    replay_input.display_origin_x = receipt.command_sequence.display_origin_x;
    replay_input.display_origin_y = receipt.command_sequence.display_origin_y;
    replay_input.command_origin_x = command_origin_x;
    replay_input.command_origin_y = command_origin_y;
    replay_input.command_origin_verified = command_origin_verified;
    replay_input.command_order_verified =
        receipt.command_sequence.command_order_verified;
    replay_input.end_record_verified =
        receipt.command_sequence.end_record_verified;
    if (!replay_input.system_clip_state_verified && input->mode1_only_capture) {
        receipt.system_clip_state_missing = 1;
        /* The bounded compositor still needs a clipping envelope. Use its
         * framebuffer bounds only for capture replay and keep renderer
         * permission closed via the explicit receipt above. */
        replay_input.system_clip_state_verified = 1;
    }
    if (!replay_input.system_clip_state_verified && !input->mode1_only_capture)
        replay_input.system_clip_state_verified = 0;
    if ((!replay_input.system_clip_state_verified && !input->mode1_only_capture) ||
        !replay_input.local_coordinate_state_verified ||
        !nexus_v1_vdp1_capture_composite_mode1_sequence(
            framebuffer, &replay_input, &receipt.replay)) {
        *out_receipt = receipt;
        return 0;
    }
    if (receipt.system_clip_state_missing || input->trace_commands)
        receipt.replay.renderer_permitted = 0;
    receipt.valid = 1;
    *out_receipt = receipt;
    return 1;
}

int nexus_v1_vdp1_capture_replay_runtime_frame(
    Nexus_Framebuffer *framebuffer,
    const uint8_t *capture_bytes, size_t capture_byte_count,
    unsigned int frame_index,
    Nexus_V1_Vdp1CaptureSequenceMaterialResolver resolve_material,
    void *resolver_context,
    Nexus_V1_SaturnRuntimeCaptureFrameReceipt *out_frame_receipt,
    Nexus_V1_Vdp1CaptureVramSequenceReceipt *out_replay_receipt)
{
    Nexus_V1_SaturnRuntimeCaptureFrameReceipt frame;
    Nexus_V1_Vdp1CaptureVramSequenceReceipt replay;
    Nexus_V1_Vdp1CaptureVramSequenceInput input;
    uint8_t *replay_vram;
    int replay_vram_owned;

    memset(&frame, 0, sizeof(frame));
    memset(&replay, 0, sizeof(replay));
    if (out_frame_receipt) *out_frame_receipt = frame;
    if (out_replay_receipt) *out_replay_receipt = replay;
    if (!nexus_v1_saturn_runtime_capture_frame(
            capture_bytes, capture_byte_count, frame_index, &frame) ||
        !frame.valid || !frame.vdp1_state_valid || !frame.vdp1_state_present ||
        !frame.vdp1_vram || !resolve_material) {
        if (out_frame_receipt) *out_frame_receipt = frame;
        return 0;
    }
    replay_vram = vdp1_replay_words(&frame, &replay_vram_owned);
    if (!replay_vram) {
        if (out_frame_receipt) *out_frame_receipt = frame;
        return 0;
    }
    memset(&input, 0, sizeof(input));
    input.vdp1_vram = replay_vram;
    input.vdp1_vram_size = (int)frame.vdp1_vram_size;
    input.copr_word = frame.copr_word;
    input.system_clip_state_present = frame.vdp1_system_clip_state_present;
    input.system_clip_x = frame.system_clip_x;
    input.system_clip_y = frame.system_clip_y;
    input.original_saturn_capture_verified = 1;
    input.resolve_material = resolve_material;
    input.resolver_context = resolver_context;
    if (!nexus_v1_vdp1_capture_replay_vram_sequence(
            framebuffer, &input, &replay)) {
        if (out_frame_receipt) *out_frame_receipt = frame;
        if (out_replay_receipt) *out_replay_receipt = replay;
        if (replay_vram_owned) free(replay_vram);
        return 0;
    }
    if (replay_vram_owned) free(replay_vram);
    if (out_frame_receipt) *out_frame_receipt = frame;
    if (out_replay_receipt) *out_replay_receipt = replay;
    return 1;
}

int nexus_v1_vdp1_capture_replay_runtime_frame_mode1_sequence(
    Nexus_Framebuffer *framebuffer,
    const uint8_t *capture_bytes, size_t capture_byte_count,
    unsigned int frame_index,
    Nexus_V1_Vdp1CaptureSequenceMaterialResolver resolve_material,
    void *resolver_context,
    Nexus_V1_SaturnRuntimeCaptureFrameReceipt *out_frame_receipt,
    Nexus_V1_Vdp1CaptureVramSequenceReceipt *out_replay_receipt)
{
    Nexus_V1_SaturnRuntimeCaptureFrameReceipt frame;
    Nexus_V1_Vdp1CaptureVramSequenceReceipt replay;
    Nexus_V1_Vdp1CaptureVramSequenceInput input;
    uint8_t *replay_vram;
    int replay_vram_owned;

    memset(&frame, 0, sizeof(frame));
    memset(&replay, 0, sizeof(replay));
    if (out_frame_receipt) *out_frame_receipt = frame;
    if (out_replay_receipt) *out_replay_receipt = replay;
    if (!framebuffer || !capture_bytes || !resolve_material ||
        !nexus_v1_saturn_runtime_capture_frame(
            capture_bytes, capture_byte_count, frame_index, &frame) ||
        !frame.valid || !frame.vdp1_state_valid || !frame.vdp1_state_present ||
        !frame.vdp1_vram) {
        if (out_frame_receipt) *out_frame_receipt = frame;
        return 0;
    }
    replay_vram = vdp1_replay_words(&frame, &replay_vram_owned);
    if (!replay_vram) {
        if (out_frame_receipt) *out_frame_receipt = frame;
        return 0;
    }
    memset(&input, 0, sizeof(input));
    input.vdp1_vram = replay_vram;
    input.vdp1_vram_size = (int)frame.vdp1_vram_size;
    input.copr_word = frame.copr_word;
    input.system_clip_state_present = frame.vdp1_system_clip_state_present;
    input.system_clip_x = frame.system_clip_x;
    input.system_clip_y = frame.system_clip_y;
    input.original_saturn_capture_verified = 1;
    input.resolve_material = resolve_material;
    input.resolver_context = resolver_context;
    input.mode1_only_capture = 1;
    if (!nexus_v1_vdp1_capture_replay_vram_sequence(
            framebuffer, &input, &replay)) {
        if (out_frame_receipt) *out_frame_receipt = frame;
        if (out_replay_receipt) *out_replay_receipt = replay;
        if (replay_vram_owned) free(replay_vram);
        return 0;
    }
    if (replay_vram_owned) free(replay_vram);
    if (out_frame_receipt) *out_frame_receipt = frame;
    if (out_replay_receipt) *out_replay_receipt = replay;
    return 1;
}

int nexus_v1_vdp1_capture_decode_direct_color_runtime_frame(
    Nexus_V1_Vdp1DirectColorFramebuffer *framebuffer,
    const uint8_t *capture_bytes, size_t capture_byte_count,
    unsigned int frame_index,
    Nexus_V1_SaturnRuntimeCaptureFrameReceipt *out_frame_receipt,
    Nexus_V1_Vdp1CommandSequenceReceipt *out_sequence_receipt,
    Nexus_V1_Vdp1DirectColorCaptureReceipt *out_direct_receipt)
{
    Nexus_V1_SaturnRuntimeCaptureFrameReceipt frame;
    Nexus_V1_Vdp1CommandSequenceReceipt sequence;
    Nexus_V1_Vdp1DirectColorCaptureReceipt direct;
    Nexus_V1_Vdp1CommandSequenceInput sequence_input;
    Nexus_V1_Vdp1CaptureCompositeInput input;
    uint8_t *replay_vram;
    int replay_vram_owned;
    int i;

    memset(&frame, 0, sizeof(frame));
    memset(&sequence, 0, sizeof(sequence));
    memset(&direct, 0, sizeof(direct));
    direct.capture_only = 1;
    direct.fallback_visuals_permitted = 0;
    if (out_frame_receipt) *out_frame_receipt = frame;
    if (out_sequence_receipt) *out_sequence_receipt = sequence;
    if (out_direct_receipt) *out_direct_receipt = direct;
    if (!framebuffer || !capture_bytes ||
        !nexus_v1_saturn_runtime_capture_frame(
            capture_bytes, capture_byte_count, frame_index, &frame) ||
        !frame.valid || !frame.vdp1_state_valid || !frame.vdp1_state_present ||
        !frame.vdp1_vram || frame.vdp1_vram_size != NEXUS_V1_VDP1_VRAM_BYTES) {
        if (out_frame_receipt) *out_frame_receipt = frame;
        return 0;
    }
    replay_vram = vdp1_replay_words(&frame, &replay_vram_owned);
    if (!replay_vram) {
        if (out_frame_receipt) *out_frame_receipt = frame;
        return 0;
    }
    memset(&sequence_input, 0, sizeof(sequence_input));
    sequence_input.vdp1_vram = replay_vram;
    sequence_input.vdp1_vram_size = (int)frame.vdp1_vram_size;
    sequence_input.copr_word = frame.copr_word;
    sequence_input.system_clip_state_present =
        frame.vdp1_system_clip_state_present;
    sequence_input.system_clip_x = frame.system_clip_x;
    sequence_input.system_clip_y = frame.system_clip_y;
    if (!nexus_v1_vdp1_command_sequence_frame(&sequence_input, &sequence) ||
        !sequence.valid || !sequence.complete ||
        !sequence.display_origin_verified || sequence.draw_count <= 0) {
        if (out_frame_receipt) *out_frame_receipt = frame;
        if (out_sequence_receipt) *out_sequence_receipt = sequence;
        if (replay_vram_owned) free(replay_vram);
        return 0;
    }
    for (i = 0; i < sequence.command_count; ++i) {
        Nexus_V1_Vdp1TextureCommand command;
        uint32_t offset = sequence.command_byte_offsets[i];

        if ((read_le16(replay_vram + offset) & 0xc000U) ||
            nexus_v1_vdp1_texture_command_parse(
                replay_vram + offset,
                NEXUS_V1_VDP1_COMMAND_BYTES, &command) != 0 ||
            !command.texture_command || command.colour_mode != 5U) continue;
        memset(&input, 0, sizeof(input));
        input.command = replay_vram + offset;
        input.command_size = NEXUS_V1_VDP1_COMMAND_BYTES;
        input.texture_span = replay_vram +
            command.texture_source_byte_offset;
        input.texture_span_size = (int)command.texture_byte_count;
        input.original_saturn_capture_verified = 1;
        if (!sequence.command_origin_verified[i]) continue;
        input.screen_origin_x = sequence.command_origin_x[i];
        input.screen_origin_y = sequence.command_origin_y[i];
        input.system_clip_state_verified = sequence.command_clips[i].system_verified;
        input.system_clip_x = sequence.command_clips[i].system_x;
        input.system_clip_y = sequence.command_clips[i].system_y;
        if (nexus_v1_vdp1_capture_decode_direct_color(
                framebuffer, &input, &direct)) {
            direct.command_byte_offset = offset;
            if (out_frame_receipt) *out_frame_receipt = frame;
            if (out_sequence_receipt) *out_sequence_receipt = sequence;
            if (out_direct_receipt) *out_direct_receipt = direct;
            if (replay_vram_owned) free(replay_vram);
            return 1;
        }
        break;
    }
    if (out_frame_receipt) *out_frame_receipt = frame;
    if (out_sequence_receipt) *out_sequence_receipt = sequence;
    if (out_direct_receipt) *out_direct_receipt = direct;
    if (replay_vram_owned) free(replay_vram);
    return 0;
}

int nexus_v1_vdp1_capture_replay_runtime_frame_mode1_material(
    Nexus_Framebuffer *framebuffer,
    const uint8_t *capture_bytes, size_t capture_byte_count,
    unsigned int frame_index,
    Nexus_V1_Vdp1CaptureSequenceMaterialResolver resolve_material,
    void *resolver_context,
    Nexus_V1_SaturnRuntimeCaptureFrameReceipt *out_frame_receipt,
    Nexus_V1_Vdp1CommandSequenceReceipt *out_sequence_receipt,
    Nexus_V1_Vdp1CaptureCompositeReceipt *out_composite_receipt,
    uint32_t *out_command_byte_offset)
{
    Nexus_V1_SaturnRuntimeCaptureFrameReceipt frame;
    Nexus_V1_Vdp1CommandSequenceReceipt sequence;
    Nexus_V1_Vdp1CaptureCompositeReceipt composite;
    Nexus_V1_Vdp1CommandSequenceInput sequence_input;
    uint8_t *replay_vram;
    int replay_vram_owned;
    int i;

    memset(&frame, 0, sizeof(frame));
    memset(&sequence, 0, sizeof(sequence));
    memset(&composite, 0, sizeof(composite));
    if (out_frame_receipt) *out_frame_receipt = frame;
    if (out_sequence_receipt) *out_sequence_receipt = sequence;
    if (out_composite_receipt) *out_composite_receipt = composite;
    if (out_command_byte_offset) *out_command_byte_offset = 0U;
    if (!framebuffer || !capture_bytes || !resolve_material ||
        !nexus_v1_saturn_runtime_capture_frame(
            capture_bytes, capture_byte_count, frame_index, &frame) ||
        !frame.valid || !frame.vdp1_state_valid || !frame.vdp1_state_present ||
        !frame.vdp1_vram || frame.vdp1_vram_size != NEXUS_V1_VDP1_VRAM_BYTES) {
        if (out_frame_receipt) *out_frame_receipt = frame;
        return 0;
    }
    replay_vram = vdp1_replay_words(&frame, &replay_vram_owned);
    if (!replay_vram) {
        if (out_frame_receipt) *out_frame_receipt = frame;
        return 0;
    }
    memset(&sequence_input, 0, sizeof(sequence_input));
    sequence_input.vdp1_vram = replay_vram;
    sequence_input.vdp1_vram_size = (int)frame.vdp1_vram_size;
    sequence_input.copr_word = frame.copr_word;
    sequence_input.system_clip_state_present =
        frame.vdp1_system_clip_state_present;
    sequence_input.system_clip_x = frame.system_clip_x;
    sequence_input.system_clip_y = frame.system_clip_y;
    if (!nexus_v1_vdp1_command_sequence_frame(&sequence_input, &sequence) ||
        !sequence.valid || !sequence.complete ||
        !sequence.display_origin_verified || sequence.draw_count <= 0) {
        if (out_frame_receipt) *out_frame_receipt = frame;
        if (out_sequence_receipt) *out_sequence_receipt = sequence;
        if (replay_vram_owned) free(replay_vram);
        return 0;
    }
    for (i = 0; i < sequence.command_count; ++i) {
        Nexus_V1_Vdp1TextureCommand parsed;
        Nexus_V1_Vdp1CaptureCompositeInput input;
        uint32_t offset = sequence.command_byte_offsets[i];
        uint32_t palette_offset;
        const uint8_t *command = replay_vram + offset;

        if ((read_le16(command) & 0xc000U) ||
            nexus_v1_vdp1_texture_command_parse(
                command, NEXUS_V1_VDP1_COMMAND_BYTES, &parsed) != 0 ||
            !parsed.texture_command || parsed.colour_mode != 1U ||
            !parsed.texture_source_range_valid ||
            parsed.texture_source_byte_end > NEXUS_V1_VDP1_VRAM_BYTES) continue;
        palette_offset = (((uint32_t)parsed.colour_control & ~UINT32_C(3)) << 3U);
        if (palette_offset > NEXUS_V1_VDP1_VRAM_BYTES - 32U) continue;
        memset(&input, 0, sizeof(input));
        if (!resolve_material(replay_vram, (int)frame.vdp1_vram_size,
                              command, NEXUS_V1_VDP1_COMMAND_BYTES, &parsed,
                              offset, &input, resolver_context)) continue;
        input.command = command;
        input.command_size = NEXUS_V1_VDP1_COMMAND_BYTES;
        input.texture_span = replay_vram +
            parsed.texture_source_byte_offset;
        input.texture_span_size = (int)parsed.texture_byte_count;
        input.palette_state = replay_vram + palette_offset;
        input.palette_state_size = 32;
        input.original_saturn_capture_verified = 1;
        if (!sequence.command_origin_verified[i]) continue;
        input.screen_origin_x = sequence.command_origin_x[i];
        input.screen_origin_y = sequence.command_origin_y[i];
        input.system_clip_state_verified = sequence.command_clips[i].system_verified;
        input.system_clip_x = sequence.command_clips[i].system_x;
        input.system_clip_y = sequence.command_clips[i].system_y;
        input.user_clip_state_verified = sequence.command_clips[i].user_verified;
        input.user_clip_x0 = sequence.command_clips[i].user_x0;
        input.user_clip_y0 = sequence.command_clips[i].user_y0;
        input.user_clip_x1 = sequence.command_clips[i].user_x1;
        input.user_clip_y1 = sequence.command_clips[i].user_y1;
        if (!nexus_v1_vdp1_capture_composite_mode1(
                framebuffer, &input, &composite)) continue;
        if (out_frame_receipt) *out_frame_receipt = frame;
        if (out_sequence_receipt) *out_sequence_receipt = sequence;
        if (out_composite_receipt) *out_composite_receipt = composite;
        if (out_command_byte_offset) *out_command_byte_offset = offset;
        if (replay_vram_owned) free(replay_vram);
        return 1;
    }
    if (out_frame_receipt) *out_frame_receipt = frame;
    if (out_sequence_receipt) *out_sequence_receipt = sequence;
    if (out_composite_receipt) *out_composite_receipt = composite;
    if (replay_vram_owned) free(replay_vram);
    return 0;
}
