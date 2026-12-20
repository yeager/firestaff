#ifndef NEXUS_V1_VDP1_YMIR_STEPPER_INTERNAL_H
#define NEXUS_V1_VDP1_YMIR_STEPPER_INTERNAL_H
#include "nexus_v1_scene_vdp1_raster.h"

/* Internal source adapter entry point. The caller constructs and validates
 * the command and texture before entering the shared integer stepper. */
int nexus_v1_vdp1_ymir_rasterize_source_distorted(
    Nexus_V1_Vdp1YmirCaptureSurface *surface,
    const Nexus_V1_Vdp1YmirCaptureInput *input,
    Nexus_V1_Vdp1YmirCaptureReceipt *receipt,
    unsigned int color_mode);
int nexus_v1_vdp1_ymir_rasterize_source_words_distorted(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const Nexus_V1_Vdp1YmirCaptureInput *input,
    Nexus_V1_Vdp1YmirCaptureReceipt *receipt,
    unsigned int color_mode);
/* Only for an unpublished queue scratch surface. Failure may modify it. */
int nexus_v1_vdp1_ymir_rasterize_source_words_scratch(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const Nexus_V1_Vdp1YmirCaptureInput *input,
    Nexus_V1_Vdp1YmirCaptureReceipt *receipt,
    unsigned int color_mode);
/* Capture-only replay preserving VDP1 words. The caller authenticates the
 * command and texture spans from the same capture. No source ownership is
 * implied and the receipt remains capture-only. */
int nexus_v1_vdp1_ymir_capture_rasterize_words_distorted(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const Nexus_V1_Vdp1YmirCaptureInput *input,
    Nexus_V1_Vdp1YmirCaptureReceipt *receipt, unsigned int color_mode);
/* Source-bound colour-bank sprites, normal or distorted. */
int nexus_v1_vdp1_ymir_rasterize_source_bank_words(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const Nexus_V1_Vdp1YmirCaptureInput *input,
    Nexus_V1_Vdp1YmirCaptureReceipt *receipt);
/* Source-bound 8bpp scaled sprite with top-left zoom point (5).
 * The caller supplies verified texture and clipping state. */
int nexus_v1_vdp1_ymir_rasterize_source_mode4_scaled_words(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const Nexus_V1_Vdp1YmirCaptureInput *input,
    Nexus_V1_Vdp1YmirCaptureReceipt *receipt);
/* Only for an unpublished scratch surface. Failure may modify it. */
int nexus_v1_vdp1_ymir_rasterize_source_mode4_scaled_scratch(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const Nexus_V1_Vdp1YmirCaptureInput *input,
    Nexus_V1_Vdp1YmirCaptureReceipt *receipt);
/* Source-bound normal 8bpp banked sprite and flat polyline. */
int nexus_v1_vdp1_ymir_rasterize_source_mode4_normal_words(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const Nexus_V1_Vdp1YmirCaptureInput *input,
    Nexus_V1_Vdp1YmirCaptureReceipt *receipt);
int nexus_v1_vdp1_ymir_rasterize_source_polyline_words(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const Nexus_V1_Vdp1YmirCaptureInput *input,
    int command_source_verified, Nexus_V1_Vdp1YmirCaptureReceipt *receipt);
/* Flat source-owned polygon, with color calculation disabled. */
int nexus_v1_vdp1_ymir_rasterize_source_polygon_words(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const Nexus_V1_Vdp1YmirCaptureInput *input,
    int command_source_verified, Nexus_V1_Vdp1YmirCaptureReceipt *receipt);
#endif
