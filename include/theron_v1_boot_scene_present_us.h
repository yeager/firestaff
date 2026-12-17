#ifndef THERON_V1_BOOT_SCENE_PRESENT_US_H
#define THERON_V1_BOOT_SCENE_PRESENT_US_H
#include "theron_v1_boot_scene_cold_shadows_us.h"
#include "theron_v1_vdc_display_clock.h"

/* Caller owns the CPU/IRQ timing and devices. Zero initialize. */
typedef struct {
    const Theron_V1_BootProfile *profile;
    Theron_V1_World *world;
    const TheronV1BootSceneRuntime *runtime;
    Theron_V1_Viewport *viewport;
    const TrAssetBundle *assets;
    Theron_V1_VdcDevice *vdc;
    bool drawn;
} TheronV1BootScenePresentationUS;

/* Draw at the US $C815 boundary. Failed draws may have made VDC writes. */
bool theron_v1_boot_scene_present_draw_us(TheronV1BootScenePresentationUS *,
    const Theron_V1_BootStartupRuntimeReceipt *,const TheronV1BootSceneRuntime *,
    const TheronV1SceneColdShadowsSource *,Theron_V1_VdcDevice *,
    TheronV1SceneColdShadows *,uint8_t flags[6],uint8_t mode,uint8_t selected_bb);
/* Publish only at the first active line, before CPU work. The caller owns
 * frame stability. A successful publication consumes the pending draw. */
/* Publish the qualified VDC/VCE snapshot without accessing a host
 * framebuffer. The ordinary boot render path can present it later, when the
 * host owns its framebuffer. Success consumes the pending draw. */
bool theron_v1_boot_scene_present_publish_scan_start_us(
    TheronV1BootScenePresentationUS *,const TheronV1VdcDisplayClock *,
    const TheronV1VcePalettePorts *);
bool theron_v1_boot_scene_present_scan_start_us(TheronV1BootScenePresentationUS *,
    const TheronV1VdcDisplayClock *,const TheronV1VcePalettePorts *,
    int presentation_is_v2,int hud_launch_mode,unsigned char *,int width,int height);
/* True while the pending draw still belongs to the current world pose. */
bool theron_v1_boot_scene_present_current_us(const TheronV1BootScenePresentationUS *);
#endif
