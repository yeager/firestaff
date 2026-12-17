#ifndef NEXUS_V1_HUD_LEADER_MARKER_H
#define NEXUS_V1_HUD_LEADER_MARKER_H

#include <stddef.h>
#include <stdint.h>

#define NEXUS_V1_HUD_MARKER_WIDTH 16
#define NEXUS_V1_HUD_MARKER_HEIGHT 41
#define NEXUS_V1_HUD_MARKER_BYTES (NEXUS_V1_HUD_MARKER_WIDTH * NEXUS_V1_HUD_MARKER_HEIGHT)

typedef struct {
    uint8_t pixels[NEXUS_V1_HUD_MARKER_BYTES];
    uint16_t palette[256];
    int valid;
} Nexus_V1_HudLeaderMarker;

/* The caller must authenticate the Japanese retail MENU.BPK before loading.
 * The size and byte fingerprint are checked again before decoding entry 144.
 * Failure leaves the output unchanged. */
int nexus_v1_hud_leader_marker_load(const uint8_t *menu, size_t size,
    int source_hash_verified, Nexus_V1_HudLeaderMarker *out);

/* Draw the captured normal-sprite placement in a full Saturn RGBA frame.
 * Palette index zero is transparent. Invalid arguments leave the frame unchanged. */
int nexus_v1_hud_leader_marker_composite(const Nexus_V1_HudLeaderMarker *marker,
    int leader_slot, uint8_t *rgba, size_t capacity, size_t width, size_t height);

#endif
