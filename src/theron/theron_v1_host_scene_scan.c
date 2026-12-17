#include "theron_v1_host_scene_scan.h"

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
