#include "theron_v1_boot_scene_present_jp.h"
#include <string.h>

bool theron_v1_boot_scene_present_current_jp(const TheronV1BootScenePresentationJP *p)
{
    if (!p) return false;
    const TheronV1BootSceneRuntime *r=p->runtime;
    const Theron_V1_World *w=p->world;
    return p->profile && w && r && p->viewport && p->assets && p->vdc &&
        p->profile->assets_verified && r->region==1u &&
        memchr(p->profile->graphics_md5,0,sizeof p->profile->graphics_md5) &&
        memchr(r->track02_md5,0,sizeof r->track02_md5) &&
        !strcmp(p->profile->graphics_md5,r->track02_md5) &&
        w->current_dungeon==r->dungeon && w->current_level==r->level &&
        w->party.leader_x==r->world_x && w->party.leader_y==r->world_y &&
        w->party.leader_dir==r->world_direction;
}

bool theron_v1_boot_scene_present_draw_jp(TheronV1BootScenePresentationJP *p,
    const Theron_V1_BootStartupRuntimeReceipt *launch,
    const TheronV1BootSceneRuntime *runtime,const TheronV1SceneColdShadowsSource *source,
    Theron_V1_VdcDevice *vdc,TheronV1SceneColdShadows *shadows,uint8_t flags[6],
    uint8_t mode,uint8_t selected_bb)
{
    if (!p || p->drawn || !launch || !launch->profile || !launch->world ||
        !launch->viewport || !launch->assets || !runtime || !vdc ||
        !launch->viewport->initialized || !launch->viewport->fb.data ||
        launch->viewport->vram_trace_loaded) return false;
    TheronV1BootScenePresentationJP next={launch->profile,launch->world,runtime,
        launch->viewport,launch->assets,vdc,false};
    if (!source) source=&launch->profile->scene_cold_shadows_source_jp;
    if (!theron_v1_boot_scene_present_current_jp(&next) ||
        !theron_v1_boot_scene_cold_draw_jp(source,launch->profile,launch->world,
            runtime,vdc,shadows,flags,mode,selected_bb)) return false;
    next.drawn=true;
    *p=next;
    return true;
}

static bool publish_display_jp(TheronV1BootScenePresentationJP *p,
    const TheronV1VcePalettePorts *vce)
{
    if (!p || !p->drawn || !theron_v1_boot_scene_present_current_jp(p) || !vce ||
        !theron_vp_publish_native_display_start(p->viewport,p->vdc,vce)) return false;
    theron_vp_bind_native_cold_pose(p->viewport,p->world);
    p->drawn=false;
    return true;
}

bool theron_v1_boot_scene_present_publish_scan_start_jp(
    TheronV1BootScenePresentationJP *p,const TheronV1VdcDisplayClock *clock,
    const TheronV1VcePalettePorts *vce)
{
    return p && clock && p->vdc==clock->device &&
        theron_v1_vdc_display_at_start(clock) && publish_display_jp(p,vce);
}

bool theron_v1_boot_scene_present_display_start_jp(TheronV1BootScenePresentationJP *p,
    const TheronV1VcePalettePorts *vce,int presentation_is_v2,int hud_launch_mode,
    unsigned char *framebuffer,int width,int height)
{
    if (!framebuffer || width<=0 || height<=0 || !publish_display_jp(p,vce))
        return false;
    return theron_v1_boot_runtime_render_frame(p->world,
        p->viewport,p->assets,presentation_is_v2,hud_launch_mode,
        framebuffer,width,height)!=0;
}

bool theron_v1_boot_scene_present_scan_start_jp(TheronV1BootScenePresentationJP *p,
    const TheronV1VdcDisplayClock *clock,const TheronV1VcePalettePorts *vce,
    int presentation_is_v2,int hud_launch_mode,
    unsigned char *framebuffer,int width,int height)
{
    if (!p || !clock || p->vdc!=clock->device ||
        !theron_v1_vdc_display_at_start(clock)) return false;
    return theron_v1_boot_scene_present_display_start_jp(p,vce,
        presentation_is_v2,hud_launch_mode,framebuffer,width,height);
}
