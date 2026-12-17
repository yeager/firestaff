#include "theron_v1_host_live_pad.h"
#include "theron_v1_host_pad_port.h"
#include "theron_v1_track02.h"
#ifdef THERON_M11_PAD_TEST
#include "m11_theron_host_physical_pad.h"
#include "theron_v1_host_pad_adapter.h"
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { uint8_t mem[65536]; unsigned cycles,timer_writes,latch_writes; } Bus;
static void adv(void *p,unsigned n) { ((Bus*)p)->cycles+=n; }
static TheronV1CpuIrqSample last(void *p,uint8_t flags)
{ (void)flags; ((Bus*)p)->cycles++; return (TheronV1CpuIrqSample){0}; }
static uint8_t rd(void *p,uint16_t a) { return ((Bus*)p)->mem[a]; }
static void wr(void *p,uint16_t a,uint8_t v)
{
    Bus *b=p; if (a==0x28b7) b->timer_writes++;
    if (a==0x28b8) b->latch_writes++;
    b->mem[a]=v;
}
static void copy_code(Bus *b,const uint8_t *t,size_t n,bool jp,bool iso,uint16_t pc,size_t len)
{
    size_t u=(jp?0x81800u:0x82000u)+(pc&8191u);
    size_t o=iso?u-(jp?224u:225u)*2048u:u/2048u*2352u+16u+u%2048u;
    assert(o<=n && len<=n-o); memcpy(b->mem+pc,t+o,len);
}
static void exercise(const char *file,const char *md5,bool jp,bool iso)
{
    FILE *f=fopen(file,"rb"); assert(f); assert(!fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0); rewind(f);
    uint8_t *t=malloc((size_t)len); assert(t);
    assert(fread(t,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1HostPadSource ps={0}; TheronV1HostIrqTailSource ts={0};
    assert(theron_v1_host_pad_source_read(t,(size_t)len,md5,&ps));
    assert(theron_v1_host_irq_tail_source_read(t,(size_t)len,md5,&ts));
    for (unsigned scenario=0;scenario<5;scenario++) {
        Bus b={0}; uint16_t padpc=jp?0x44b0:0x44b6,tailpc=jp?0x4349:0x434c;
        uint16_t gatepc=jp?0x4701:0x4707,ret=jp?0x4348:0x434b;
        copy_code(&b,t,(size_t)len,jp,iso,padpc,55);
        copy_code(&b,t,(size_t)len,jp,iso,tailpc,6);
        copy_code(&b,t,(size_t)len,jp,iso,gatepc,12);
        b.mem[0x21ff]=(uint8_t)ret; b.mem[0x2100]=(uint8_t)(ret>>8);
        b.mem[0x28b7]=255; b.mem[0x2922]=scenario==0?1:0; b.mem[0x2927]=255;
        if (scenario==3) b.mem[tailpc]^=1;
        TheronV1SceneClock clock={0}; clock.timer_28b7=255;
        Theron_V1_CddaSequence sequence={0};
        TheronV1SceneSpriteIrq sprites={0};
        sprites.gate_2922=b.mem[0x2922]; sprites.partial_2927=255;
        TheronV1SceneJoypadIrq pad={0}; pad.mode_290d=scenario==4?0:1; pad.last_291d=1;
        TheronV1SceneLiveIrq irq={0};
        assert(theron_v1_scene_live_irq_begin(&irq,&clock,&sequence,&sprites,&pad,0,1,NULL)==THERON_LIVE_IRQ_POLL_PAD);
        TheronV1SystemIrq1Cpu cpu={{padpc,4,0xfe},0,0,0};
        TheronV1HostCpuIrqBus mem={&b,adv,rd,rd,wr,last},bus;
        TheronV1HostPadPort port; uint8_t mpr[8]={0xff};
        uint8_t held=scenario==2?0x0f:scenario==4?0x01:0x12;
        assert(theron_v1_host_pad_port_bind(&port,mpr,&mem,held,&bus));
#ifdef THERON_M11_PAD_TEST
        M11_GameViewState *view=calloc(1,sizeof *view); assert(view);
        view->active=1; view->sourceKind=M11_GAME_SOURCE_THERON_TRACK02;
        view->theronState.startup_phase=THERON_STARTUP_PHASE_IN_DUNGEON;
        view->theronState.level_loaded=1;
        M11_GameView_TheronObserveHostMotion(view,held,0,0);
        assert(M11_GameView_TheronPollHostPhysicalPad(view,&irq,&ps,&ts,&cpu,mpr,&mem)==
            THERON_LIVE_IRQ_INVALID && b.cycles==0);
        if (scenario==1 || scenario==3) {
            view->pointerPositionKnown=1; view->pointerX=248; view->pointerY=130;
            M11_GameView_TheronObserveHostMotion(view,(uint8_t)(held&~THERON_PAD_UP),1,1);
        } else M11_GameView_TheronObserveHostMotion(view,held,0,1);
        assert(view->theronHostMotionSampleValid && view->theronHostMotionPad==held);
#endif
        TheronV1HostIrqTailSource wrong=ts; wrong.jp=!wrong.jp;
        assert(theron_v1_scene_live_irq_host_pad(&irq,&ps,&wrong,&cpu,&bus)==THERON_LIVE_IRQ_INVALID);
        assert(b.cycles==0 && b.timer_writes==0 && b.latch_writes==0);
#ifdef THERON_M11_PAD_TEST
        TheronV1SceneLiveIrqResult route=M11_GameView_TheronPollHostPhysicalPad(
            view,&irq,&ps,&ts,&cpu,mpr,&mem);
        free(view);
#else
        TheronV1SceneLiveIrqResult route=theron_v1_scene_live_irq_host_pad(&irq,&ps,&ts,&cpu,&bus);
#endif
        assert(pad.input_28b8==held && b.latch_writes==2);
        if (scenario==2) {
            assert(route==THERON_LIVE_IRQ_RESET_E000 && b.timer_writes==0 && clock.irq.stage==2);
            assert(cpu.core.pc==0xe000);
        } else if (scenario==3) {
            assert(route==THERON_LIVE_IRQ_INVALID && b.timer_writes==0 && clock.irq.stage==2);
        } else {
            assert(b.timer_writes==1 && b.mem[0x28b7]==0 && clock.timer_28b7==0 && clock.irq.stage==0);
            if (scenario==0) {
                assert(route==THERON_LIVE_IRQ_DONE && irq.stage==0);
                assert(b.mem[0x2927]==0 && sprites.partial_2927==0 && cpu.core.pc==tailpc+6);
            } else if (scenario==4) {
                assert(route==THERON_LIVE_IRQ_DONE && irq.stage==0 && cpu.core.pc==gatepc+9);
            } else {
                assert(route==THERON_LIVE_IRQ_CALL_D26B && cpu.core.pc==gatepc+9);
                assert(cpu.core.sp==0xfe);
            }
        }
        unsigned cycles=b.cycles;
        assert(theron_v1_scene_live_irq_host_pad(&irq,&ps,&ts,&cpu,&bus)==THERON_LIVE_IRQ_INVALID);
        assert(b.cycles==cycles);
    }
    free(t);
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned count=0;
    for (unsigned i=0;i<4;++i) if(paths[i]) {
        exercise(paths[i],ids[i],i<2,i==1 || i==3); ++count;
    }
    if (!count) return 77;
    puts("PASS: authenticated live pad handoff");
    return 0;
}
