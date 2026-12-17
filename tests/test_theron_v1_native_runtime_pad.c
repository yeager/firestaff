#include "theron_v1_native_cold_runtime.h"
#include <assert.h>
#include <string.h>

static bool fallback_read(void *ctx,uint32_t address,uint8_t *value)
{
    if (address!=0x1ff800u || !value) return false;
    *value=*(uint8_t *)ctx;
    return true;
}
static bool fallback_write(void *ctx,uint32_t address,uint8_t value)
{
    if (address!=0x1ff800u) return false;
    *(uint8_t *)ctx=value;
    return true;
}
int main(void)
{
    TheronV1NativeColdRuntime r;
    uint8_t cd=0x5a,value=0;
    memset(&r,0,sizeof r);
    assert(!theron_v1_native_cold_runtime_attach_pad(&r));
    assert(!theron_v1_native_cold_runtime_pad(&r));
    r.bound=true;
    r.video.cold=&r.host.bus;
    r.host.bus.storage.read_other=theron_v1_scene_physical_video_io_read;
    r.host.bus.storage.write_other=theron_v1_scene_physical_video_io_write;
    r.host.bus.storage.other_context=&r.video;
    r.video.read_fallback=fallback_read;
    r.video.write_fallback=fallback_write;
    r.video.fallback_context=&cd;
    r.line.busy=true;
    assert(!theron_v1_native_cold_runtime_attach_pad(&r));
    r.line.busy=false;
    assert(theron_v1_native_cold_runtime_attach_pad(&r));
    assert(!theron_v1_native_cold_runtime_attach_pad(&r));
    TheronV1ScenePhysicalPad *pad=theron_v1_native_cold_runtime_pad(&r);
    assert(pad==&r.pad && pad->held==0 && pad->select==0);
    pad->held=0x91; /* I, Up, Left */
    assert(theron_v1_scene_physical_pad_read(pad,0x1ff000u,&value) && value==0x3e);
    assert(theron_v1_scene_physical_pad_write(pad,0x1ff000u,1));
    assert(theron_v1_scene_physical_pad_read(pad,0x1ff000u,&value) && value==0x36);
    assert(theron_v1_scene_physical_pad_read(pad,0x1ff800u,&value) && value==0x5a);
    assert(theron_v1_scene_physical_pad_write(pad,0x1ff800u,0xa5) && cd==0xa5);
    assert(!theron_v1_scene_physical_pad_read(pad,0x1ff801u,&value));
    r.video.fallback_context=NULL;
    assert(!theron_v1_native_cold_runtime_pad(&r));
    return 0;
}
