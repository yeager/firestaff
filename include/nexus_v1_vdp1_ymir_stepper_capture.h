#ifndef NEXUS_V1_VDP1_YMIR_STEPPER_CAPTURE_H
#define NEXUS_V1_VDP1_YMIR_STEPPER_CAPTURE_H

#include <stdint.h>

#include "nexus_v1_dungeon.h"
#include "nexus_v1_rasterizer.h"

#define NEXUS_V1_VDP1_YMIR_CAPTURE_NO_OWNER UINT16_MAX

/* Capture comparison entry points for the shared Ymir integer VDP1 stepper.
 * These entry points never grant renderer admission. The source-bound scene
 * adapter uses the same stepper through its internal interface. */
typedef struct {
    uint32_t rgba[NEXUS_FB_W * NEXUS_FB_H];
    uint16_t command_owner[NEXUS_FB_W * NEXUS_FB_H];
} Nexus_V1_Vdp1YmirCaptureSurface;

typedef struct {
    const uint8_t *command;
    int command_size;
    const uint8_t *texture_bytes;
    int texture_size;
    const uint8_t *palette_bytes;
    int palette_size;
    const uint8_t *vdp1_vram;
    int vdp1_vram_size;
    int command_capture_verified;
    int texture_capture_verified;
    uint16_t command_index;
    int source_image_join_verified;
    int direct_source_join_verified;
    int palette_join_verified;
    int vdp1_vram_hash_verified;
    int local_origin_verified;
    int local_origin_x;
    int local_origin_y;
    int system_clip_verified;
    int sys_clip_h;
    int sys_clip_v;
    int user_clip_verified;
    int user_clip_x0;
    int user_clip_y0;
    int user_clip_x1;
    int user_clip_y1;
    int even_odd_coord_select_verified;
    int even_odd_coord_select;
    /* This module currently models Ymir's single-density path only. */
    int single_density_verified;
} Nexus_V1_Vdp1YmirCaptureInput;

typedef struct {
    int valid;
    int capture_only;
    int renderer_permitted;
    int command_verified;
    int texture_capture_verified;
    int source_image_join_verified;
    int palette_join_verified;
    int local_origin_verified;
    int system_clip_verified;
    int user_clip_verified;
    int single_density_verified;
    int gouraud_verified;
    int gouraud_applied;
    int high_speed_shrink_applied;
    int pixels_written;
    int transparent_texels;
    int end_code_stops;
    /* Major-axis prefix steps skipped by the Ymir system-clip stepper. */
    int system_clip_prefix_steps_skipped;
    int system_or_host_clipped_pixels;
    int user_clipped_pixels;
} Nexus_V1_Vdp1YmirCaptureReceipt;

/* Render one authenticated VDP1 type-2, mode-1 distorted sprite using the
 * integer stepping rules in Ymir's vdp1_steppers.hpp and
 * SoftwareVDPRenderer::VDP1PlotTexturedQuad/VDP1PlotTexturedLine.
 *
 * Coordinates in the command are signed 13-bit values; local_origin_* is
 * Ymir's captured VDP1 local-coordinate state. sys_clip_h/v are inclusive.
 * texture_bytes and palette_bytes must be the authentic spans selected by the
 * captured command, supplied either from hash-verified captured VRAM or from
 * a retail source/palette join established by the caller. The join flags
 * attest those supplied bytes; they do not by themselves claim unique retail
 * asset ownership. Verified all-zero transparent no-ops may use their captured
 * spans. If Gouraud is enabled, the table is read from the hash-verified full
 * VDP1 VRAM snapshot.
 * The destination is updated atomically only on a valid receipt.
 *
 * Unsupported command features (mesh rendering, double density, malformed
 * user clipping, unavailable Gouraud/VRAM facts) are rejected. */
int nexus_v1_vdp1_ymir_capture_rasterize_mode1_distorted(
    Nexus_V1_Vdp1YmirCaptureSurface *surface,
    const Nexus_V1_Vdp1YmirCaptureInput *input,
    Nexus_V1_Vdp1YmirCaptureReceipt *out_receipt);

/* Replay one authenticated colour-mode-5 direct-RGB distorted sprite. The
 * source bytes must be a hash-verified retail DGN Structure2 encoding 28h
 * image, not a copy taken from captured VDP1 VRAM. */
int nexus_v1_vdp1_ymir_capture_rasterize_mode5_distorted(
    Nexus_V1_Vdp1YmirCaptureSurface *surface,
    const Nexus_V1_Vdp1YmirCaptureInput *input,
    Nexus_V1_Vdp1YmirCaptureReceipt *out_receipt);

/* Replay one authenticated type-0 normal sprite through the same direct-RGB
 * texel and quad steppers as Ymir. The retail DGN source join is still
 * required by the caller. */
int nexus_v1_vdp1_ymir_capture_rasterize_mode5_normal(
    Nexus_V1_Vdp1YmirCaptureSurface *surface,
    const Nexus_V1_Vdp1YmirCaptureInput *input,
    Nexus_V1_Vdp1YmirCaptureReceipt *out_receipt);

/* Replay a type-0 mode-4 normal sprite using the exact captured 8-bit
 * character span. This reports capture evidence separately from a retail
 * DGN source join: captured bytes never imply DGN ownership. */
int nexus_v1_vdp1_ymir_capture_rasterize_mode4_normal_capture(
    Nexus_V1_Vdp1YmirCaptureSurface *surface,
    const Nexus_V1_Vdp1YmirCaptureInput *input,
    Nexus_V1_Vdp1YmirCaptureReceipt *out_receipt);

/* Replay the four non-antialiased edges of one authenticated type-5 VDP1
 * polyline command. */
int nexus_v1_vdp1_ymir_capture_rasterize_polyline(
    Nexus_V1_Vdp1YmirCaptureSurface *surface,
    const Nexus_V1_Vdp1YmirCaptureInput *input,
    Nexus_V1_Vdp1YmirCaptureReceipt *out_receipt);

/* Replay one authenticated untextured type-4 polygon using the same Ymir
 * quad/scanline edge steppers. This diagnostic path supports flat RGB555
 * fill only; Gouraud, mesh, and unsupported states are rejected. It does not
 * require or claim a retail material source join. */
int nexus_v1_vdp1_ymir_capture_rasterize_polygon(
    Nexus_V1_Vdp1YmirCaptureSurface *surface,
    const Nexus_V1_Vdp1YmirCaptureInput *input,
    Nexus_V1_Vdp1YmirCaptureReceipt *out_receipt);

#endif
