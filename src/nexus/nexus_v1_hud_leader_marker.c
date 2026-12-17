#include "nexus_v1_hud_leader_marker.h"
#include "nexus_v1_bpk_archive.h"
#include "nexus_v1_bpx_bpk.h"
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
