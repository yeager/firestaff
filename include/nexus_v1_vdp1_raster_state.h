#ifndef NEXUS_V1_VDP1_RASTER_STATE_H
#define NEXUS_V1_VDP1_RASTER_STATE_H

#include "nexus_v1_scene_vdp1_raster.h"
#include "nexus_v1_vdp1_command_sequence.h"

/* Apply an executed user clip, system clip or local-coordinate command.
 * The packet uses Saturn bus byte order. Other raster fields remain owned by
 * the caller. Skipped, end and drawing commands are rejected without changes. */
int nexus_v1_vdp1_raster_apply_control(const uint8_t *packet, size_t size,
    Nexus_V1_SceneVdp1RasterState *state);

/* Reconstruct the common raster state of a contiguous range of draw records
 * from an ordered VDP1 command prefix. Commands contain little-endian words,
 * offsets are byte addresses, and register images use Saturn bus byte order.
 * The caller verifies the trace prefix and the initial clip state at its start.
 * Only the 320x224, non-interlaced, 16-bit display profile is supported.
 * Source palette and VRAM ownership are independent and remain unset.
 * Failure leaves output unchanged. */
int nexus_v1_vdp1_raster_state_from_commands(
    const uint8_t *commands, const uint32_t *offsets, size_t count,
    int prefix_verified, const Nexus_V1_Vdp1CommandClipState *initial_clip,
    const uint8_t *vdp1_registers, size_t vdp1_register_size,
    const uint8_t *vdp2_registers, size_t vdp2_register_size,
    size_t first_draw, size_t draw_count, Nexus_V1_SceneVdp1RasterState *output);

#endif
