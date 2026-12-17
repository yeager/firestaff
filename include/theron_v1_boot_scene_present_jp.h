#ifndef THERON_V1_BOOT_SCENE_PRESENT_JP_H
#define THERON_V1_BOOT_SCENE_PRESENT_JP_H

#include "theron_v1_boot_scene_cold_shadows_jp.h"
#include "theron_v1_vdc_display_clock.h"

/* One cold draw and its subsequent stable display-start publication.
 * Zero initialize. Referenced launch resources and runtime must outlive
 * the transaction. The caller owns CPU/IRQ timing and the live devices. */
typedef struct {
    const Theron_V1_BootProfile *profile;
    Theron_V1_World *world;
    const TheronV1BootSceneRuntime *runtime;
    Theron_V1_Viewport *viewport;
    const TrAssetBundle *assets;
    Theron_V1_VdcDevice *vdc;
    bool drawn;
} TheronV1BootScenePresentationJP;

/* Enter only at the source $C807 boundary. A NULL source uses the
 * authenticated JP source retained in the launch profile. Failure can
 * leave VDC writes or source shadows from the underlying draw.
 * No frame is published. */
bool theron_v1_boot_scene_present_draw_jp(
    TheronV1BootScenePresentationJP *,const Theron_V1_BootStartupRuntimeReceipt *,
    const TheronV1BootSceneRuntime *,const TheronV1SceneColdShadowsSource *,
    Theron_V1_VdcDevice *,TheronV1SceneColdShadows *,uint8_t flags[6],
    uint8_t mode,uint8_t selected_bb);

/* Enter at the first active display line after the caller establishes
 * frame stability. The bound VDC must contain the live draw and any
 * intervening source writes. Publish its snapshot, then invoke the
 * production boot renderer. No clock or IRQ is advanced here.
 * A successful publication consumes the draw even if rendering fails. */
bool theron_v1_boot_scene_present_display_start_jp(
    TheronV1BootScenePresentationJP *,const TheronV1VcePalettePorts *,
    int presentation_is_v2,int hud_launch_mode,
    unsigned char *framebuffer,int width,int height);
/* Scan-clock-qualified publication. Call immediately after line_begin
 * at the first active line, before CPU work. The caller still owns
 * stability of the rest of the frame and palette. A mismatched device,
 * inactive display or unsupported geometry leaves the draw pending. */
/* Publish the qualified VDC/VCE snapshot without accessing a host
 * framebuffer. The ordinary boot render path can present it later, when the
 * host owns its framebuffer. Success consumes the pending draw. */
bool theron_v1_boot_scene_present_publish_scan_start_jp(
    TheronV1BootScenePresentationJP *,const TheronV1VdcDisplayClock *,
    const TheronV1VcePalettePorts *);
bool theron_v1_boot_scene_present_scan_start_jp(
    TheronV1BootScenePresentationJP *,const TheronV1VdcDisplayClock *,
    const TheronV1VcePalettePorts *,int presentation_is_v2,int hud_launch_mode,
    unsigned char *framebuffer,int width,int height);
/* True while the pending draw still belongs to the current world pose. */
bool theron_v1_boot_scene_present_current_jp(const TheronV1BootScenePresentationJP *);
#endif
