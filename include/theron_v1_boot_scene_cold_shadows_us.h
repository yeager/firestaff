#ifndef THERON_V1_BOOT_SCENE_COLD_SHADOWS_US_H
#define THERON_V1_BOOT_SCENE_COLD_SHADOWS_US_H

#include "theron_v1_boot_scene_cold_shadows_jp.h"

/* The shadow layout is shared. US source uses $2E3A, $2958 and $2CFC. */
bool theron_v1_scene_cold_shadows_read_us(const uint8_t *,size_t,const char *,
    TheronV1SceneColdShadowsSource *);
bool theron_v1_scene_cold_shadows_start_us(const TheronV1SceneColdShadowsSource *,
    TheronV1SceneColdShadows *);
bool theron_v1_scene_cold_shadows_stage_us(const TheronV1SceneColdShadowsSource *,
    TheronV1SceneColdShadows *,uint8_t stage);
/* Bounded first US $C815 draw. The caller owns the source gate, VDC and timing. */
bool theron_v1_boot_scene_cold_draw_us(const TheronV1SceneColdShadowsSource *,
    const Theron_V1_BootProfile *,const Theron_V1_World *,
    const TheronV1BootSceneRuntime *,Theron_V1_VdcDevice *,
    TheronV1SceneColdShadows *,uint8_t flags[6],uint8_t mode,uint8_t selected_bb);
#endif
