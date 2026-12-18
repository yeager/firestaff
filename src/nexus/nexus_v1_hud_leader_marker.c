#include "nexus_v1_hud_leader_marker.h"
#include "nexus_v1_bpk_archive.h"
#include "nexus_v1_bpx_bpk.h"
#include "nexus_v1_vdp1_ymir_stepper_internal.h"
#include <string.h>

int nexus_v1_hud_leader_marker_load(const uint8_t *menu, size_t size,
    int source_hash_verified, Nexus_V1_HudLeaderMarker *out)
{
    Nexus_V1_HudLeaderMarker candidate;
    Nexus_V1_BpkSurfaceEntry surface;
    uint64_t fingerprint = UINT64_C(1469598103934665603);
    size_t i, written = 0;
    uint64_t expected;
    if (!menu || !out || !source_hash_verified) return 0;
    switch (size) {
    case NEXUS_V1_MENU_BPK_SIZE:
        expected = UINT64_C(0x40203424894456e6);
        break;
    case NEXUS_V1_MENU_BPK_ENGLISH_SIZE:
        expected = UINT64_C(0xc66099d17e9ca77f);
        break;
    case NEXUS_V1_MENU_BPK_FRENCH_SIZE:
        expected = UINT64_C(0x9d21a7fbe744fef6);
        break;
    default:
        return 0;
    }
    for (i = 0; i < size; ++i) {
        fingerprint ^= menu[i];
        fingerprint *= UINT64_C(1099511628211);
    }
    if (fingerprint != expected) return 0;
    memset(&candidate, 0, sizeof(candidate));
    if (nexus_v1_bpk_archive_decode_surface(menu, size, 144, candidate.pixels,
            sizeof(candidate.pixels), &surface, &written) != 0 ||
        surface.width != NEXUS_V1_HUD_MARKER_WIDTH ||
        surface.height != NEXUS_V1_HUD_MARKER_HEIGHT ||
        written != sizeof(candidate.pixels) ||
        nexus_v1_bpk_archive_copy_palette_words_be16(menu, size,
            candidate.palette, NULL) != 0) return 0;
    candidate.valid = 1;
    *out = candidate;
    return 1;
}

int nexus_v1_hud_leader_marker_composite(const Nexus_V1_HudLeaderMarker *marker,
    int leader_slot, uint8_t *rgba, size_t capacity, size_t width, size_t height)
{
    size_t x, y, left;
    if (!marker || !marker->valid || !rgba || leader_slot < 0 || leader_slot >= 4 ||
        width != 320 || height != 224 || capacity < 320U * 224U * 4U) return 0;
    left = 64U + 64U * (size_t)leader_slot;
    for (y = 0; y < NEXUS_V1_HUD_MARKER_HEIGHT; ++y) {
        for (x = 0; x < NEXUS_V1_HUD_MARKER_WIDTH; ++x) {
            uint8_t index = marker->pixels[y * NEXUS_V1_HUD_MARKER_WIDTH + x];
            uint16_t word;
            size_t dst;
            if (!index) continue;
            word = marker->palette[index];
            dst = ((y + 4U) * width + left + x) * 4U;
            rgba[dst] = (uint8_t)((word & 31U) << 3U);
            rgba[dst + 1U] = (uint8_t)(((word >> 5U) & 31U) << 3U);
            rgba[dst + 2U] = (uint8_t)(((word >> 10U) & 31U) << 3U);
            rgba[dst + 3U] = 255U;
        }
    }
    return 1;
}

static void marker_command_word(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8U);
}

int nexus_v1_hud_leader_marker_draw_words(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const Nexus_V1_HudLeaderMarker *marker, int leader_slot,
    const Nexus_V1_HudMarkerDisplayState *state, uint16_t command_index,
    Nexus_V1_Vdp1YmirCaptureReceipt *receipt)
{
    Nexus_V1_Vdp1YmirCaptureInput input;
    uint8_t command[32] = {0}, used[256] = {0};
    size_t i;
    if (!surface || !marker || !marker->valid || !state || !receipt ||
        !state->display_state_verified || !state->cram || state->cram_size != 4096U ||
        state->cram_palette_base > 2048U - 256U || leader_slot < 0 || leader_slot >= 4)
        return 0;
    for (i = 0; i < sizeof(marker->pixels); ++i) used[marker->pixels[i]] = 1;
    for (i = 1; i < 256U; ++i) if (used[i]) {
        size_t offset = (state->cram_palette_base + i) * 2U;
        uint16_t word = (uint16_t)(((uint16_t)state->cram[offset] << 8U) |
                                   state->cram[offset + 1U]);
        if (word != marker->palette[i]) return 0;
    }
    /* Frame-300 command 80: normal sprite, 8bpp colour bank, end codes
     * disabled, 16x41. The source span replaces the VRAM address. */
    marker_command_word(command, 0x1000U);
    marker_command_word(command + 4, 0x00a0U);
    marker_command_word(command + 6, 0x6000U);
    marker_command_word(command + 10, 0x0229U);
    marker_command_word(command + 12, (uint16_t)(64 + leader_slot * 64));
    marker_command_word(command + 14, 4U);
    memset(&input, 0, sizeof(input));
    input.command = command; input.command_size = sizeof(command);
    input.texture_bytes = marker->pixels; input.texture_size = sizeof(marker->pixels);
    input.source_image_join_verified = 1; input.command_index = command_index;
    input.local_origin_verified = 1;
    input.local_origin_x = state->local_x; input.local_origin_y = state->local_y;
    input.system_clip_verified = 1;
    input.sys_clip_h = state->sys_clip_h; input.sys_clip_v = state->sys_clip_v;
    input.single_density_verified = 1;
    return nexus_v1_vdp1_ymir_rasterize_source_mode4_normal_words(surface, &input, receipt);
}
