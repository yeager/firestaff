#include "theron_v1_scene_palette_schedule.h"
#include "theron_v1_scene_irq_display_source.h"
#include "../src/theron/theron_v1_scene_media_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb");
    if (!f || fseek(f,0,SEEK_END)) return 1;
    long size=ftell(f);
    if (size<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *raw=malloc((size_t)size);
    if (!raw || fread(raw,1,(size_t)size,f)!=(size_t)size) return 1;
    fclose(f);
    TheronV1SceneSpritePaletteSource sprite;
    TheronV1ScenePaletteOwnerSource background;
    TheronV1SceneVblankWaitSource timer;
    assert(theron_v1_scene_sprite_palette_read(raw,(size_t)size,md5,&sprite));
    assert(theron_v1_scene_palette_owner_read(raw,(size_t)size,md5,&background));
    assert(theron_v1_scene_vblank_wait_source_read(raw,(size_t)size,md5,&timer));
    uint8_t bank_bytes[8192]={0};
    size_t base=jp?0x81800u:0x82000u;
    assert(scene_media_copy_user(raw,(size_t)size,md5,base+14u*8192u+0xbf7u,
                                 bank_bytes+0xbf7u,0x80u));
    free(raw);
    TheronV1ScenePaletteBank bank={0x76,bank_bytes,sizeof bank_bytes};
    TheronV1PaletteSchedule schedule={0};
    TheronV1SceneClock clock={0};
    TheronV1SceneIrqPalette queue={0};
    TheronV1VcePalettePorts vce;
    theron_v1_vce_palette_init(&vce);
    uint8_t scratch[64]={0}, mpr3=0, redraw=255;
    const uint8_t pair[2]={0,0};
    bool irq_enabled=false;
    assert(!theron_v1_palette_schedule_background(&schedule,&background,0x68,&bank,
        &mpr3,scratch,&queue));
    assert(theron_v1_palette_schedule_sprite(&schedule,&sprite,0x68,&bank,
        &mpr3,scratch,&queue));
    static const unsigned destinations[]={0x100,0x120,0x10,0x30};
    static const unsigned counts[]={32,16,32,16};
    for (unsigned i=0;i<4;++i) {
        assert(queue.destination==destinations[i] && queue.count==counts[i]);
        assert(!theron_v1_palette_schedule_resume(&schedule,pair,scratch,&queue,&redraw));
        assert(theron_v1_palette_schedule_wait_enter(&schedule,&timer,&irq_enabled)
            ==THERON_VBLANK_WAIT_SAMPLE && irq_enabled);
        /* IRQ may run before the first timer read. */
        ++clock.timer_28b7;
        assert(theron_v1_palette_schedule_wait_sample(&schedule,&timer,&clock)
            ==THERON_VBLANK_WAIT_PENDING);
        assert(theron_v1_palette_schedule_wait_poll(&schedule,&timer,&clock,&irq_enabled)
            ==THERON_VBLANK_WAIT_PENDING);
        assert(theron_v1_scene_irq_palette_flush(&queue,scratch,sizeof scratch,&vce));
        ++clock.timer_28b7; /* A completed source IRQ increments $28B7. */
        assert(theron_v1_palette_schedule_wait_poll(&schedule,&timer,&clock,&irq_enabled)
            ==THERON_VBLANK_WAIT_DONE && !irq_enabled);
        if (!i) assert(!theron_v1_palette_schedule_resume(&schedule,NULL,scratch,&queue,&redraw));
        assert(theron_v1_palette_schedule_resume(&schedule,pair,scratch,&queue,&redraw));
        if (i==1) {
            assert(schedule.phase==THERON_PAL_SPRITE_DONE && redraw==0);
            /* The caller has reached $D9B5 after any intervening work. */
            assert(theron_v1_palette_schedule_background(&schedule,&background,0x68,
                &bank,&mpr3,scratch,&queue));
        }
    }
    assert(schedule.phase==THERON_PAL_BACKGROUND_DONE && !queue.count);
    assert(vce.colors[0x120]==0 && vce.colors[0x12f]==0);
    assert(vce.colors[0x39]==0x82);
    assert(theron_v1_palette_schedule_wait_enter(&schedule,&timer,&irq_enabled)
        ==THERON_VBLANK_WAIT_INVALID);
    return 0;
}

int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_US_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *md5[]={"b7afb338ad31be1025b53f9aff12d73a",
        "62a39bbf43415c9739c41c2481080a49","f23601102138f87c33025877767ebf76",
        "ceb02343868f80cec899e9b239aff2da"};
    bool ran=false;
    for (unsigned i=0;i<4;++i) if (paths[i]) {
        ran=true;
        if (run(paths[i],md5[i],i<2)) return 1;
    }
    if (!ran) { puts("SKIP: private Track 02 media not staged"); return 77; }
    puts("PASS: palette schedule, live timer waits and IRQ flushes");
    return 0;
}
