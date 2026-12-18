#include "theron_v1_host_scene_scan.h"
#include <string.h>

typedef struct {
    TheronV1HostSceneScan *scene;
    TheronV1VdcDisplayClock *clock;
    TheronV1HostScanCallback callback;
    void *context;
    TheronV1HostScenePublication *publication;
} SceneScanContext;

static bool publish_at_start(SceneScanContext *ctx)
{
    TheronV1HostSceneScan *s=ctx->scene;
    if (!theron_v1_vdc_display_at_start(ctx->clock)) return true;
    bool ok;
    if (s->region==THERON_HOST_SCENE_JP) {
        if (!s->presentation.jp->drawn) return true;
        if (s->publish_only)
            ok=theron_v1_boot_scene_present_publish_scan_start_jp(
                s->presentation.jp,ctx->clock,s->vce);
        else
            ok=theron_v1_boot_scene_present_scan_start_jp(s->presentation.jp,
                ctx->clock,s->vce,s->presentation_is_v2,s->hud_launch_mode,
                s->framebuffer,s->width,s->height);
    } else {
        if (!s->presentation.us->drawn) return true;
        if (s->publish_only)
            ok=theron_v1_boot_scene_present_publish_scan_start_us(
                s->presentation.us,ctx->clock,s->vce);
        else
            ok=theron_v1_boot_scene_present_scan_start_us(s->presentation.us,
                ctx->clock,s->vce,s->presentation_is_v2,s->hud_launch_mode,
                s->framebuffer,s->width,s->height);
    }
    *ctx->publication=ok?THERON_HOST_SCENE_PUBLISHED:THERON_HOST_SCENE_PUBLICATION_FAILED;
    return ok;
}

static bool scene_scan_event(void *context,TheronV1HostScanEvent event,
    unsigned line,int scan_event)
{
    SceneScanContext *ctx=context;
    if (event==THERON_HOST_SCAN_LINE_STARTED && !publish_at_start(ctx))
        return false;
    return ctx->callback(ctx->context,event,line,scan_event);
}

bool theron_v1_host_scene_scan_frame(TheronV1HostSceneScan *s,
    TheronV1VdcDisplayClock *clock,Theron_V1_VdcDevice *device,
    TheronV1HostScanCallback callback,void *context,
    TheronV1HostScenePublication *publication)
{
    if (!publication) return false;
    *publication=THERON_HOST_SCENE_NO_PUBLICATION;
    if (!s || !clock || !device || !callback || !s->vce ||
        !s->vce_control || (!s->publish_only &&
        (!s->framebuffer || s->width<=0 || s->height<=0)))
        return false;
    if (s->region==THERON_HOST_SCENE_JP) {
        if (!s->presentation.jp ||
            (s->presentation.jp->drawn && s->presentation.jp->vdc!=device)) return false;
    } else if (s->region==THERON_HOST_SCENE_US) {
        if (!s->presentation.us ||
            (s->presentation.us->drawn && s->presentation.us->vdc!=device)) return false;
    } else return false;
    SceneScanContext ctx={s,clock,callback,context,publication};
    return theron_v1_host_scan_frame(clock,device,s->vce_control,scene_scan_event,&ctx);
}

typedef struct {
    const TheronV1HostScanout *input;
    TheronV1VdcDisplayClock *clock;
    Theron_V1_VdcDevice *device;
    TheronV1HostScanCallback callback;
    void *context;
    TheronV1VceScanFrame frame;
    uint16_t timing[5];
    uint8_t active_control;
    bool started;
} HostScanoutContext;

static bool memory_overlaps(const void *a,size_t an,const void *b,size_t bn)
{
    uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    if (an>UINTPTR_MAX-x || bn>UINTPTR_MAX-y) return true;
    return x<y+bn && y<x+an;
}

static bool scanout_event(void *opaque,TheronV1HostScanEvent event,
    unsigned line,int flags)
{
    HostScanoutContext *ctx=opaque;
    const TheronV1HostScanout *s=ctx->input;
    const Theron_V1_VdcScanClock *scan=&ctx->clock->scan;
    if (event==THERON_HOST_SCAN_LINE_STARTED) {
        unsigned first=scan->display_start_counter;
        unsigned height=scan->display_height;
        unsigned dc=scan->display_counter;
        if (dc>=first && dc-first<height) {
            unsigned row=dc-first;
            if (ctx->clock->device!=ctx->device || !scan->line_started ||
                ctx->clock->vblank_phase || height!=s->height ||
                first+height!=scan->vblank_counter ||
                row!=ctx->frame.next_line) return false;
            /* The scan clock latched VSR/VDR/VCR at frame origin. */
            for (unsigned i=0;i<2;++i)
                if (ctx->device->ports.registers[0x0au+i]!=ctx->timing[i])
                    return false;
            if (!ctx->started) {
                ctx->active_control=*s->vce_control & 7u;
                ctx->started=true;
            } else if ((*s->vce_control & 7u)!=ctx->active_control) return false;
            bool drawn=ctx->clock->dma_burst ?
                theron_v1_vce_scan_overscan_line(&ctx->frame,s->vce,*s->vce_control) :
                theron_v1_vce_scan_line_control(&ctx->frame,ctx->device,s->vce,
                    ctx->device->ports.registers[7]&0x3ffu,*s->background_y,
                    *s->vce_control);
            if (!drawn) return false;
        }
    }
    return ctx->callback(ctx->context,event,line,flags);
}

bool theron_v1_host_scanout_frame(const TheronV1HostScanout *s,
    TheronV1VdcDisplayClock *clock,Theron_V1_VdcDevice *device,
    TheronV1HostScanCallback callback,void *context,
    TheronV1HostScenePublication *publication)
{
    if (!publication) return false;
    *publication=THERON_HOST_SCENE_NO_PUBLICATION;
    if (!s || !clock || !device || !callback || !s->viewport ||
        !s->viewport->initialized || !s->viewport->fb.data ||
        s->viewport->vram_trace_loaded || !s->vce || !s->vce_control ||
        !s->background_y ||
        s->viewport->fb.w<=0 || s->viewport->fb.h<=0 ||
        s->viewport->fb.stride<s->viewport->fb.w ||
        (size_t)s->viewport->fb.stride>SIZE_MAX/(size_t)s->viewport->fb.h ||
        s->capacity>SIZE_MAX/sizeof(uint32_t) ||
        s->width!=((device->ports.registers[0x0b]&0x7fu)+1u)*8u ||
        s->height!=(device->ports.registers[0x0d]&0x1ffu)+1u)
        return false;
    HostScanoutContext ctx={.input=s,.clock=clock,.device=device,
        .callback=callback,.context=context};
    for (unsigned i=0;i<5;++i) ctx.timing[i]=device->ports.registers[0x0au+i];
    if (!theron_v1_vce_scan_begin(&ctx.frame,s->staging_rgba,s->stride,
            s->capacity,s->width,s->height)) return false;
    size_t staging_bytes=((size_t)(s->height-1u)*s->stride+s->width)*sizeof(uint32_t);
    size_t viewport_bytes=(size_t)s->viewport->fb.stride*s->viewport->fb.h;
    if (memory_overlaps(s->staging_rgba,staging_bytes,s->viewport->fb.data,viewport_bytes) ||
        memory_overlaps(s->staging_rgba,staging_bytes,s->viewport,sizeof *s->viewport))
        return false;
    if (!theron_v1_host_scan_frame(clock,device,s->vce_control,scanout_event,&ctx) ||
        !ctx.started || !theron_v1_vce_scan_finish(&ctx.frame)) {
        *publication=THERON_HOST_SCENE_PUBLICATION_FAILED;
        return false;
    }
    if (!theron_vp_publish_native_scanout(s->viewport,s->staging_rgba,s->stride,
            s->capacity,s->width,s->height)) {
        *publication=THERON_HOST_SCENE_PUBLICATION_FAILED;
        return false;
    }
    *publication=THERON_HOST_SCENE_PUBLISHED;
    return true;
}

typedef struct {
    TheronV1HostSceneRegion region;
    union {
        TheronV1BootScenePresentationJP jp;
        TheronV1BootScenePresentationUS us;
    } saved;
    TheronV1BootSceneRuntime runtime;
    char digest[33];
    TheronV1HostScanCallback callback;
    void *context;
    const TheronV1HostSceneScan *scene;
    const void *presentation;
    const TheronV1VcePalettePorts *vce;
    const uint8_t *control;
} ColdScanContext;

static bool cold_binding_current(const ColdScanContext *c)
{
    const TheronV1BootSceneRuntime *r;
    const Theron_V1_BootProfile *profile;
    if (c->scene->region!=c->region || c->scene->vce!=c->vce ||
        c->scene->vce_control!=c->control) return false;
    if (c->region==THERON_HOST_SCENE_JP) {
        const TheronV1BootScenePresentationJP *p=c->scene->presentation.jp;
        const TheronV1BootScenePresentationJP *q=&c->saved.jp;
        if (!p || p!=c->presentation || !p->drawn || p->profile!=q->profile || p->world!=q->world ||
            p->runtime!=q->runtime || p->viewport!=q->viewport ||
            p->assets!=q->assets || p->vdc!=q->vdc ||
            !theron_v1_boot_scene_present_current_jp(p)) return false;
        r=p->runtime; profile=p->profile;
    } else {
        const TheronV1BootScenePresentationUS *p=c->scene->presentation.us;
        const TheronV1BootScenePresentationUS *q=&c->saved.us;
        if (!p || p!=c->presentation || !p->drawn || p->profile!=q->profile || p->world!=q->world ||
            p->runtime!=q->runtime || p->viewport!=q->viewport ||
            p->assets!=q->assets || p->vdc!=q->vdc ||
            !theron_v1_boot_scene_present_current_us(p)) return false;
        r=p->runtime; profile=p->profile;
    }
    return !memcmp(r,&c->runtime,sizeof *r) &&
        !memcmp(profile->graphics_md5,c->digest,sizeof c->digest);
}

static bool cold_scan_event(void *opaque,TheronV1HostScanEvent event,
    unsigned line,int flags)
{
    ColdScanContext *c=opaque;
    return cold_binding_current(c) &&
        c->callback(c->context,event,line,flags) && cold_binding_current(c);
}

bool theron_v1_host_cold_scanout_frame(const TheronV1HostSceneScan *scene,
    const TheronV1HostScanout *scanout,TheronV1VdcDisplayClock *clock,
    Theron_V1_VdcDevice *device,TheronV1HostScanCallback callback,void *context,
    TheronV1HostScenePublication *publication)
{
    if (!publication) return false;
    *publication=THERON_HOST_SCENE_NO_PUBLICATION;
    if (!scene || !scanout || !clock || !device || !callback ||
        scene->vce!=scanout->vce || scene->vce_control!=scanout->vce_control)
        return false;
    ColdScanContext c={.region=scene->region,.callback=callback,
        .context=context,.scene=scene,.vce=scanout->vce,
        .control=scanout->vce_control};
    const TheronV1BootSceneRuntime *r;
    const Theron_V1_BootProfile *profile;
    Theron_V1_World *world;
    if (scene->region==THERON_HOST_SCENE_JP) {
        TheronV1BootScenePresentationJP *p=scene->presentation.jp;
        if (!p || !p->drawn || p->viewport!=scanout->viewport || p->vdc!=device ||
            !theron_v1_boot_scene_present_current_jp(p)) return false;
        c.presentation=p; c.saved.jp=*p; r=p->runtime; profile=p->profile; world=p->world;
    } else if (scene->region==THERON_HOST_SCENE_US) {
        TheronV1BootScenePresentationUS *p=scene->presentation.us;
        if (!p || !p->drawn || p->viewport!=scanout->viewport || p->vdc!=device ||
            !theron_v1_boot_scene_present_current_us(p)) return false;
        c.presentation=p; c.saved.us=*p; r=p->runtime; profile=p->profile; world=p->world;
    } else return false;
    memcpy(&c.runtime,r,sizeof c.runtime);
    memcpy(c.digest,profile->graphics_md5,sizeof c.digest);
    TheronV1HostScanout input=*scanout;
    if (!theron_v1_host_scanout_frame(&input,clock,device,cold_scan_event,&c,
            publication)) return false;
    theron_vp_bind_native_cold_pose(input.viewport,world);
    if (scene->region==THERON_HOST_SCENE_JP) scene->presentation.jp->drawn=false;
    else scene->presentation.us->drawn=false;
    return true;
}
