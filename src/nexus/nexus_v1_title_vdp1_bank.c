#include "nexus_v1_title_vdp1_bank.h"
#include "nexus_v1_vdp1_ymir_stepper_internal.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

static int title_vdp1_bank_words(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const uint8_t packet[32], size_t packet_size,
    const uint8_t *title_bin, size_t title_size,
    size_t source_offset, int source_join_verified, const uint8_t *uploaded_image,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_SceneVdp1RasterReceipt *receipt)
{
    Nexus_V1_Vdp1TextureCommand parsed;
    Nexus_V1_Vdp1YmirCaptureInput input;
    Nexus_V1_Vdp1YmirCaptureReceipt raster;
    uint8_t command[32];
    size_t i, length;
    uint64_t fingerprint = UINT64_C(1469598103934665603);
    if (!receipt) return 0;
    memset(receipt, 0, sizeof(*receipt));
    if (!surface || !packet || packet_size != sizeof(command) ||
        !title_bin || title_size != 112216U || !source_join_verified ||
        !state || !state->state_verified)
        return 0;
    for (i = 0; i < sizeof(command); i += 2) {
        command[i] = packet[i + 1];
        command[i + 1] = packet[i];
    }
    if (nexus_v1_vdp1_texture_command_parse(command, sizeof(command), &parsed) ||
        !parsed.texture_command || parsed.colour_mode != 0U ||
        (parsed.command_type != 0U && parsed.command_type != 2U) ||
        (parsed.control & 0x8000U) || !parsed.texture_source_range_valid)
        return 0;
    length = parsed.texture_byte_count;
    if (!length || length > INT_MAX || source_offset > title_size ||
        length > title_size - source_offset) return 0;
    for (i = 0; i < title_size; ++i) {
        fingerprint ^= title_bin[i];
        fingerprint *= UINT64_C(1099511628211);
    }
    if (fingerprint != UINT64_C(0x064414f722d0409c)) return 0;
    memset(&input, 0, sizeof(input));
    input.command = command;
    input.command_size = sizeof(command);
    input.texture_bytes = uploaded_image ? uploaded_image : title_bin + source_offset;
    input.texture_size = (int)length;
    input.source_image_join_verified = 1;
    input.command_index = state->command_index;
    input.local_origin_verified = 1;
    input.local_origin_x = state->local_x;
    input.local_origin_y = state->local_y;
    input.system_clip_verified = 1;
    input.sys_clip_h = state->sys_clip_h;
    input.sys_clip_v = state->sys_clip_v;
    input.user_clip_verified = state->user_clip_verified;
    input.user_clip_x0 = state->user_clip_x0;
    input.user_clip_y0 = state->user_clip_y0;
    input.user_clip_x1 = state->user_clip_x1;
    input.user_clip_y1 = state->user_clip_y1;
    input.even_odd_coord_select_verified = state->even_odd_verified;
    input.even_odd_coord_select = state->even_odd_coord_select;
    input.single_density_verified = state->single_density;
    input.vdp1_vram = state->vram_le;
    input.vdp1_vram_size = state->vram_size;
    input.vdp1_vram_hash_verified = state->vram_verified;
    if (!nexus_v1_vdp1_ymir_rasterize_source_bank_words(surface, &input, &raster))
        return 0;
    receipt->valid = 1;
    receipt->pixels_written = raster.pixels_written;
    receipt->transparent_texels = raster.transparent_texels;
    receipt->clipped_pixels = raster.system_or_host_clipped_pixels +
                              raster.user_clipped_pixels;
    return 1;
}

int nexus_v1_title_vdp1_bank_words(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const uint8_t packet[32], size_t packet_size,
    const uint8_t *title_bin, size_t title_size,
    size_t source_offset, int source_join_verified,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_SceneVdp1RasterReceipt *receipt)
{
    return title_vdp1_bank_words(surface, packet, packet_size, title_bin, title_size,
        source_offset, source_join_verified, NULL, state, receipt);
}

static int title_menu_vdp1_draw_words(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const Nexus_V1_TitleMenuLayoutSprite *layout, size_t count,
    const uint8_t *descriptors, size_t descriptor_size, int descriptors_verified,
    const uint8_t *title_bin, size_t title_size, const uint8_t *cram, size_t cram_size,
    const uint8_t *vram, size_t vram_size,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_SceneVdp1BatchReceipt *receipt)
{
    Nexus_V1_SceneVdp1WordSurface *staged;
    Nexus_V1_SceneVdp1BatchReceipt result = {0};
    size_t i;
    int ok = 0;
    if (!surface || !layout || count != NEXUS_V1_TITLE_MENU_SPRITE_COUNT ||
        !descriptors || descriptor_size < count * 10U || !descriptors_verified ||
        !title_bin || title_size != 112216U || !cram || cram_size != 0x1000U ||
        !state || !state->state_verified || !receipt ||
        ((vram != NULL) != (vram_size != 0)) || (vram && vram_size != 0x80000U) ||
        state->command_index > UINT16_MAX - count) return 0;
    staged = malloc(sizeof(*staged));
    if (!staged) return 0;
    *staged = *surface;
    for (i = 0; i < count; ++i) {
        const uint8_t *descriptor = descriptors + i * 10U;
        Nexus_V1_TitleMenuSource source;
        Nexus_V1_SceneVdp1RasterState draw = *state;
        Nexus_V1_SceneVdp1RasterReceipt raster;
        uint8_t packet[32] = {0};
        const uint8_t *uploaded = NULL;
        size_t address, bytes;
        unsigned colour = ((unsigned)descriptor[6] << 8U) | descriptor[7];
        size_t palette = (size_t)(colour & 0x03f0U) * 2U;
        if ((colour & 0xfc0fU) != 0x5000U ||
            !nexus_v1_title_menu_sprite_source(layout[i].sprite_id, &source) ||
            source.palette_offset > title_size - 32U || palette > cram_size - 32U ||
            memcmp(cram + palette, title_bin + source.palette_offset, 32U) ||
            !nexus_v1_title_menu_command_prefix(&layout[i], descriptor, 10U, 1,
                0, packet, 16U)) goto done;
        if (vram) {
            address = (size_t)(((unsigned)descriptor[0] << 8U) | descriptor[1]) * 8U;
            bytes = (size_t)source.width * source.height / 2U;
            if (address > vram_size || bytes > vram_size - address ||
                source.image_offset > title_size || bytes > title_size - source.image_offset ||
                memcmp(vram + address, title_bin + source.image_offset, bytes)) goto done;
            uploaded = vram + address;
        }
        draw.command_index = (uint16_t)(state->command_index + i);
        if (!title_vdp1_bank_words(staged, packet, sizeof(packet), title_bin,
                title_size, source.image_offset, 1, uploaded, &draw, &raster)) goto done;
        ++result.commands;
        result.pixels_written += (size_t)raster.pixels_written;
        result.transparent_texels += (size_t)raster.transparent_texels;
        result.clipped_pixels += (size_t)raster.clipped_pixels;
    }
    *surface = *staged;
    *receipt = result;
    ok = 1;
done:
    free(staged);
    return ok;
}

int nexus_v1_title_menu_vdp1_draw_words(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const Nexus_V1_TitleMenuLayoutSprite *layout, size_t count,
    const uint8_t *descriptors, size_t descriptor_size, int descriptors_verified,
    const uint8_t *title_bin, size_t title_size, const uint8_t *cram, size_t cram_size,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_SceneVdp1BatchReceipt *receipt)
{
    return title_menu_vdp1_draw_words(surface, layout, count, descriptors, descriptor_size,
        descriptors_verified, title_bin, title_size, cram, cram_size, NULL, 0, state, receipt);
}

int nexus_v1_title_menu_vdp1_draw_vram_words(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const Nexus_V1_TitleMenuLayoutSprite *layout, size_t count,
    const uint8_t *descriptors, size_t descriptor_size, int descriptors_verified,
    const uint8_t *title_bin, size_t title_size, const uint8_t *cram, size_t cram_size,
    const uint8_t *vram_bus, size_t vram_size,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_SceneVdp1BatchReceipt *receipt)
{
    if (!vram_bus || vram_size != 0x80000U) return 0;
    return title_menu_vdp1_draw_words(surface, layout, count, descriptors, descriptor_size,
        descriptors_verified, title_bin, title_size, cram, cram_size, vram_bus, vram_size,
        state, receipt);
}
