#include "nexus_v1_title_vdp1_bank.h"
#include "nexus_v1_vdp1_ymir_stepper_internal.h"

#include <limits.h>
#include <string.h>

int nexus_v1_title_vdp1_bank_words(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const uint8_t packet[32], size_t packet_size,
    const uint8_t *title_bin, size_t title_size,
    size_t source_offset, int source_join_verified,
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
    input.texture_bytes = title_bin + source_offset;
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
