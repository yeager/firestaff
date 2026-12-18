#ifndef NEXUS_V1_HUD_LEADER_MARKER_H
#define NEXUS_V1_HUD_LEADER_MARKER_H

#include <stddef.h>
#include <stdint.h>
#include "nexus_v1_scene_vdp1_raster.h"

#define NEXUS_V1_HUD_MARKER_WIDTH 16
#define NEXUS_V1_HUD_MARKER_HEIGHT 41
#define NEXUS_V1_HUD_MARKER_BYTES (NEXUS_V1_HUD_MARKER_WIDTH * NEXUS_V1_HUD_MARKER_HEIGHT)

typedef struct {
    uint8_t pixels[NEXUS_V1_HUD_MARKER_BYTES];
    uint16_t palette[256];
    int valid;
} Nexus_V1_HudLeaderMarker;

/* The caller must authenticate the retail MENU.BPK before loading.
 * The size and byte fingerprint are checked again before decoding entry 144.
 * Failure leaves the output unchanged. */
int nexus_v1_hud_leader_marker_load(const uint8_t *menu, size_t size,
    int source_hash_verified, Nexus_V1_HudLeaderMarker *out);

/* Draw the captured normal-sprite placement in a full Saturn RGBA frame.
 * Palette index zero is transparent. Invalid arguments leave the frame unchanged. */
int nexus_v1_hud_leader_marker_composite(const Nexus_V1_HudLeaderMarker *marker,
    int leader_slot, uint8_t *rgba, size_t capacity, size_t width, size_t height);

typedef struct {
    /* The caller binds the active VDP2 sprite palette mapping and VDP1
     * local coordinates and system clip to the current frame. */
    int display_state_verified;
    int local_x, local_y, sys_clip_h, sys_clip_v;
    unsigned cram_palette_base;
    const uint8_t *cram;
    size_t cram_size;
} Nexus_V1_HudMarkerDisplayState;

/* Draw the source-bound normal 8bpp sprite into native VDP1 words. The
 * observed command uses colour control 0x6000 and the caller establishes
 * its VDP2 palette mapping. Every used source palette entry is checked.
 * Output is unchanged on failure. */
int nexus_v1_hud_leader_marker_draw_words(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const Nexus_V1_HudLeaderMarker *marker, int leader_slot,
    const Nexus_V1_HudMarkerDisplayState *state, uint16_t command_index,
    Nexus_V1_Vdp1YmirCaptureReceipt *receipt);

#endif
