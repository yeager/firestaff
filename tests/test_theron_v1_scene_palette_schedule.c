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
    TheronV1SceneMainDisplaySource main_source;
    assert(theron_v1_scene_main_display_read(raw,(size_t)size,md5,&main_source));
    assert(theron_v1_scene_sprite_palette_read(raw,(size_t)size,md5,&sprite));
    assert(theron_v1_scene_palette_owner_read(raw,(size_t)size,md5,&background));
    assert(theron_v1_scene_vblank_wait_source_read(raw,(size_t)size,md5,&timer));
    uint8_t bank_bytes[8192]={0}, bank74_bytes[8192]={0}, mpr2_bytes[0x11f]={0};
    size_t base=jp?0x81800u:0x82000u;
    assert(scene_media_copy_user(raw,(size_t)size,md5,base+14u*8192u+0xbf7u,
                                 bank_bytes+0xbf7u,0x80u));
    size_t index_offset=jp ? 0x93du : 0x911u;
    assert(scene_media_copy_user(raw,(size_t)size,md5,base+12u*8192u+index_offset,
                                 bank74_bytes+index_offset,256u));
    assert(scene_media_copy_user(raw,(size_t)size,md5,base+0x11du,
                                 mpr2_bytes+0x11du,2u));
    free(raw);
    TheronV1ScenePaletteBank mpr2={0x68,mpr2_bytes,sizeof mpr2_bytes};
    TheronV1ScenePaletteBank bank={0x76,bank_bytes,sizeof bank_bytes};
    TheronV1PaletteSchedule schedule={0};
    TheronV1SceneClock clock={0};
    TheronV1SceneIrqPalette queue={0};
    TheronV1VcePalettePorts vce;
    theron_v1_vce_palette_init(&vce);
    uint8_t scratch[64]={0}, mpr3=0, redraw=255;
    const uint8_t *pair=mpr2_bytes+0x11du;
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
        if (!i) {
            TheronV1ScenePaletteBank invalid=mpr2;
            invalid.bank=0x69;
            assert(!theron_v1_palette_schedule_resume_sprite_first(&schedule,0x68,
                &invalid,scratch,&queue));
            invalid=mpr2; invalid.size=0x11eu;
            assert(!theron_v1_palette_schedule_resume_sprite_first(&schedule,0x68,
                &invalid,scratch,&queue));
            /* A live bank mutation must be observed at the resume boundary. */
            TheronV1PaletteSchedule alternate=schedule;
            TheronV1SceneIrqPalette alternate_queue=queue;
            uint8_t alternate_scratch[64], alternate_bank[0x11f];
            memcpy(alternate_scratch,scratch,sizeof alternate_scratch);
            memcpy(alternate_bank,mpr2_bytes,sizeof alternate_bank);
            alternate_bank[0x11d]=0x34; alternate_bank[0x11e]=1;
            TheronV1ScenePaletteBank live={0x68,alternate_bank,sizeof alternate_bank};
            assert(theron_v1_palette_schedule_resume_sprite_first(&alternate,0x68,
                &live,alternate_scratch,&alternate_queue));
            for (unsigned j=0;j<32u;j+=2u)
                assert(alternate_scratch[j]==0x34 && alternate_scratch[j+1u]==1);
            assert(theron_v1_palette_schedule_resume_sprite_first(&schedule,0x68,
                &mpr2,scratch,&queue));
        } else {
            assert(theron_v1_palette_schedule_resume(&schedule,pair,scratch,&queue,&redraw));
        }
        if (i==1 && !jp) {
            uint64_t hash=UINT64_C(14695981039346656037);
            for (unsigned j=0;j<32u;++j) {
                unsigned index=j<16u ? 0x100u+j : 0x120u+j-16u;
                hash=(hash^(uint8_t)vce.colors[index])*UINT64_C(1099511628211);
                hash=(hash^(uint8_t)(vce.colors[index]>>8u))*UINT64_C(1099511628211);
            }
            assert(hash==UINT64_C(0x2c3cb5f4b23efc64));
        }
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
    TheronV1ScenePaletteBank bank74={0x74,bank74_bytes,sizeof bank74_bytes};
    TheronV1SceneMainDisplayRam ram={.redraw_2926=redraw};
    TheronV1SceneMainDisplay display={.route=THERON_MAIN_DISPLAY_DONE};
    uint8_t selector=0xff;
    assert(bank74_bytes[index_offset]==0); /* cold $29=0 */
    assert(theron_v1_palette_schedule_publish_begin(&schedule,&display,&ram,&queue)
        ==THERON_PALETTE_PUBLISH_INVALID);
    uint8_t live_zp29=0;
    assert(theron_v1_palette_schedule_base_map(&schedule,&background,0x68,&mpr3));
    assert(schedule.phase==THERON_PAL_BASE_MAPPED && mpr3==0x74);
    /* An IRQ can change $29 after the mapper returns. Use the live value,
     * and reject a changed MPR3 rather than reading a stale bank view. */
    mpr3=0x75;
    assert(theron_v1_palette_schedule_base_read(&schedule,&background,0x68,&live_zp29,
        &bank74,&bank,&mpr3,&selector,scratch,&ram)==THERON_PALETTE_OWNER_INVALID);
    assert(schedule.phase==THERON_PAL_BASE_MAPPED && mpr3==0x75);
    mpr3=0x74;
    assert(theron_v1_palette_schedule_base_read(&schedule,&background,0x68,&live_zp29,
        &bank74,&bank,&mpr3,&selector,scratch,&ram)==THERON_PALETTE_OWNER_DONE);
    assert(schedule.phase==THERON_PAL_BASE_DONE && selector==0 && mpr3==0x76);
    assert(ram.palette_2dfe==1 && !queue.count);
    assert(!memcmp(scratch,bank_bytes+0xbf7,32));
    assert(theron_v1_palette_schedule_publish_begin(&schedule,&display,&ram,&queue)
        ==THERON_PALETTE_PUBLISH_INVALID);
    assert(theron_v1_palette_schedule_display_begin(&schedule,&display,&main_source,&ram,0x68)
        ==THERON_MAIN_DISPLAY_CALL_A097);
    assert(schedule.phase==THERON_PAL_DRAW_EXTERNAL && ram.mpr5==0x70);
    assert(theron_v1_palette_schedule_publish_begin(&schedule,&display,&ram,&queue)
        ==THERON_PALETTE_PUBLISH_INVALID);
    /* The caller executes $A097 including the scene. */
    assert(theron_v1_palette_schedule_after_a097(&schedule,&display,&ram)
        ==THERON_MAIN_DISPLAY_MERGE);
    assert(schedule.phase==THERON_PAL_MERGE_READY && ram.irq_enabled);
    assert(ram.zp05==1 && ram.zp06==1);
    /* An IRQ can update pending RAM after CLI and before the merge. */
    ram.pending_27a0=4;
    assert(theron_v1_palette_schedule_publish_begin(&schedule,&display,&ram,&queue)
        ==THERON_PALETTE_PUBLISH_CLEAR_COUNTER);
    assert(ram.redraw_2926==4 && !ram.pending_27a0 && ram.palette_2dfe==1);
    assert(queue.source==0x28bc && !queue.destination && queue.count==16);
    assert(theron_v1_scene_irq_palette_flush(&queue,scratch,sizeof scratch,&vce));
    assert(theron_v1_palette_schedule_publish_finish(&schedule,&display,&ram)
        ==THERON_PALETTE_PUBLISH_DONE);
    assert(schedule.phase==THERON_PAL_COMPLETE && !ram.palette_2dfe && !queue.count);
    assert(theron_v1_palette_schedule_publish_finish(&schedule,&display,&ram)
        ==THERON_PALETTE_PUBLISH_INVALID);
    /* INC is byte-wide. A wrapped counter suppresses publication. */
    schedule.phase=THERON_PAL_BACKGROUND_DONE;
    ram.palette_2dfe=255;
    assert(theron_v1_palette_schedule_base_zero(&schedule,&background,0x68,0,
        &bank74,&bank,&mpr3,&selector,scratch,&ram)==THERON_PALETTE_OWNER_DONE);
    assert(!ram.palette_2dfe);
    display.route=THERON_MAIN_DISPLAY_DONE;
    assert(theron_v1_palette_schedule_display_begin(&schedule,&display,&main_source,&ram,0x68)
        ==THERON_MAIN_DISPLAY_CALL_A097);
    assert(theron_v1_palette_schedule_after_a097(&schedule,&display,&ram)
        ==THERON_MAIN_DISPLAY_MERGE);
    assert(theron_v1_palette_schedule_publish_begin(&schedule,&display,&ram,&queue)
        ==THERON_PALETTE_PUBLISH_DONE);
    assert(schedule.phase==THERON_PAL_COMPLETE && !queue.count);
    /* The sampled byte is live, not the value present at the map entry. */
    TheronV1PaletteSchedule alternate={.phase=THERON_PAL_BACKGROUND_DONE};
    TheronV1SceneMainDisplayRam alternate_ram={0};
    uint8_t alternate_selector=0, alternate_scratch[32]={0};
    live_zp29=0; bank74_bytes[index_offset+1u]=1;
    assert(theron_v1_palette_schedule_base_map(&alternate,&background,0x68,&mpr3));
    live_zp29=1;
    assert(theron_v1_palette_schedule_base_read(&alternate,&background,0x68,&live_zp29,
        &bank74,&bank,&mpr3,&alternate_selector,alternate_scratch,&alternate_ram)
        ==THERON_PALETTE_OWNER_CONTINUE_C1E4);
    assert(alternate.phase==THERON_PAL_BASE_EXTERNAL && mpr3==0x74 &&
        !alternate_ram.palette_2dfe);
    /* Nonzero record enters the caller-owned $C1E4 subroutine sequence. */
    bank74_bytes[index_offset]=1;
    schedule.phase=THERON_PAL_BACKGROUND_DONE;
    assert(theron_v1_palette_schedule_base_zero(&schedule,&background,0x68,0,
        &bank74,&bank,&mpr3,&selector,scratch,&ram)==THERON_PALETTE_OWNER_CONTINUE_C1E4);
    assert(schedule.phase==THERON_PAL_BASE_EXTERNAL && mpr3==0x74 && !ram.palette_2dfe);
    TheronV1ScenePaletteSelectorSource select_source;
    uint8_t table[9];
    /* The selector source and table are authenticated against the media. */
    f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long source_size=ftell(f); assert(source_size>0 && !fseek(f,0,SEEK_SET));
    uint8_t *source_raw=malloc((size_t)source_size);
    assert(source_raw && fread(source_raw,1,(size_t)source_size,f)==(size_t)source_size);
    fclose(f);
    assert(theron_v1_scene_palette_selector_read(source_raw,(size_t)source_size,md5,&select_source));
    assert(scene_media_copy_user(source_raw,(size_t)source_size,md5,
        base+2u*8192u+0x283u,table,sizeof table));
    free(source_raw);
    TheronV1SceneBaseContinuation continuation={.call=THERON_BASE_CALL_5B60};
    assert(theron_v1_palette_schedule_base_index(&schedule,&continuation,&background,
        0x68,8,table,sizeof table,&bank,&mpr3,&selector,scratch,&ram)
        ==THERON_PALETTE_OWNER_INVALID);
    /* The completed call sequence is tested in the selector test. */
    continuation.call=THERON_BASE_CALL_DONE;
    assert(theron_v1_palette_schedule_base_index(&schedule,&continuation,&background,
        0x68,8,table,sizeof table,&bank,&mpr3,&selector,scratch,&ram)
        ==THERON_PALETTE_OWNER_DONE);
    assert(schedule.phase==THERON_PAL_BASE_DONE && selector==table[8] && ram.palette_2dfe==1);
    schedule.phase=THERON_PAL_BASE_EXTERNAL;
    display.route=THERON_MAIN_DISPLAY_MERGE;
    assert(theron_v1_palette_schedule_publish_begin(&schedule,&display,&ram,&queue)
        ==THERON_PALETTE_PUBLISH_INVALID);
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
