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
    /* Reset the multitap index while selecting the high nibble. */
    assert(theron_v1_scene_physical_pad_write(pad,0x1ff000u,3));
    assert(theron_v1_scene_physical_pad_read(pad,0x1ff000u,&value) && value==0x36);
    assert(theron_v1_scene_physical_pad_read(pad,0x1ff800u,&value) && value==0x5a);
    assert(theron_v1_scene_physical_pad_write(pad,0x1ff800u,0xa5) && cd==0xa5);
    assert(!theron_v1_scene_physical_pad_read(pad,0x1ff801u,&value));
    /* The native frontend selects a mouse on the live master epoch. */
    r.line.busy=true;
    assert(!theron_v1_native_cold_runtime_set_mouse(&r,true));
    r.line.busy=false; r.line.master.elapsed_master=90003u;
    assert(theron_v1_native_cold_runtime_set_mouse(&r,true));
    assert(theron_v1_native_cold_runtime_set_mouse(&r,true));
    assert(pad->mouse_clock_context==&r.line.master.elapsed_master);
    assert(theron_v1_scene_physical_pad_mouse_update(pad,20,-35,1));
    assert(theron_v1_scene_physical_pad_write(pad,0x1ff000u,0));
    assert(theron_v1_scene_physical_pad_write(pad,0x1ff000u,3));
    /* SEL-high reads latch the packet. Writes only change the lines. */
    assert(pad->mouse.last_latch==0u);
    assert(theron_v1_scene_physical_pad_read(pad,0x1ff000u,&value));
    assert(pad->mouse.last_latch==30001u);
    /* A transferred master-clock peripheral follows the new owner. */
    uint64_t transferred=r.line.master.elapsed_master;
    assert(theron_v1_scene_physical_pad_rebind_master_mouse(pad,
        &r.line.master.elapsed_master,&transferred));
    r.line.master.elapsed_master=1u;
    transferred+=30u;
    assert(theron_v1_scene_physical_pad_write(pad,0x1ff000u,0));
    assert(pad->mouse.last_write==30011u);
    assert(theron_v1_native_cold_runtime_set_mouse(&r,false));
    assert(!pad->mouse_clock && !pad->mouse.buttons);
    r.video.fallback_context=NULL;
    assert(!theron_v1_native_cold_runtime_pad(&r));
    return 0;
}
