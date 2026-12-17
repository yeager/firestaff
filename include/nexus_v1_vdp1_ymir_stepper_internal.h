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
/* Source-bound colour-bank sprites, normal or distorted. */
int nexus_v1_vdp1_ymir_rasterize_source_bank_words(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const Nexus_V1_Vdp1YmirCaptureInput *input,
    Nexus_V1_Vdp1YmirCaptureReceipt *receipt);
#endif
