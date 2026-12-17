#include "theron_v1_track02.h"
#include "theron_v1_scene_seed_entry.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void check(const char *path,const char *md5,unsigned region)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    TheronV1SceneStartupSource source={0};
    TheronV1SceneVblankWaitSource timer={0};
    assert(theron_v1_scene_startup_source_read(raw,(size_t)len,md5,&source));
    assert(theron_v1_scene_vblank_wait_source_read(raw,(size_t)len,md5,&timer));
    free(raw);
    assert(source.region==region);
    for(unsigned first=0;first<256;++first) for(unsigned ticks=0;ticks<256;++ticks) {
        TheronV1SceneClock clock={.timer_28b7=(uint8_t)first};
        TheronV1SceneSeedCpu cpu={.pc=(uint16_t)(region==1?0x464a:0x4650),.p=0x14};
        TheronV1SceneStartupWait wait={0};
        TheronV1SceneStartupWaitRam ram={.zp_db=0xff,.ram_2e09=0x91,.ram_2e0a=0x92};
        TheronV1SceneSeedCpu invalid=cpu;
        invalid.p|=8;
        assert(!theron_v1_scene_seed_entry_first(&source,&clock,&invalid));
        assert(clock.phase==THERON_SCENE_CLOCK_IDLE);
        assert(theron_v1_scene_seed_entry_first(&source,&clock,&cpu));
        unsigned shifted=(first*2u)&255u, sum=shifted+0x42u+(first>>7);
        assert(cpu.a==(uint8_t)sum && (cpu.p&1u)==(sum>>8));
        assert(cpu.pc==(region==1?0x4653:0x4659));
        /* Explicit source IRQ completions can occur between timer reads. */
        Theron_V1_CddaSequence sequence={0};
        assert(!theron_v1_scene_clock_irq_begin(&clock,&sequence,4));
        for(unsigned i=0;i<ticks;++i) {
            assert(theron_v1_scene_clock_irq_begin(&clock,&sequence,0));
            assert(theron_v1_scene_clock_irq_route(&clock,1)==THERON_V1_CDDA_IRQ_BUSY);
            assert(theron_v1_scene_clock_irq_finish(&clock));
        }
        Theron_V1_RngState expected;
        theron_v1_source_rng_seed_samples(&expected,(uint8_t)first,(uint8_t)(first+ticks));
        assert(theron_v1_scene_seed_entry_to_4190(&source,&timer,&clock,&cpu,&wait,&ram));
        assert(cpu.pc==0x4190 && cpu.a==expected.state_28ba);
        assert(clock.rng.state_28b9==expected.state_28b9 &&
            clock.rng.state_28ba==expected.state_28ba &&
            clock.rng.state_28bb==expected.state_28bb);
        unsigned high=(unsigned)(uint8_t)(first+ticks)+0x64u+(sum>>8);
        assert((cpu.p&1u)==(high>>8));
        assert((cpu.p&0x82u)==((cpu.a&0x80u)|(cpu.a?0u:2u)));
        assert(!ram.zp_db && (region==1 ? !ram.ram_2e09 && ram.ram_2e0a==0x92 :
            ram.ram_2e09==0x91 && !ram.ram_2e0a));
        assert(!theron_v1_scene_seed_entry_to_4190(&source,&timer,&clock,&cpu,&wait,&ram));
    }
}
int main(void)
{
    static const struct { const char *env,*md5; int region; } cases[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN,1},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO,1},
        {"FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN,2},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO,2}
    };
    bool ran=false;
    for (unsigned i=0;i<4;++i) {
        const char *path=getenv(cases[i].env);
        if (path) { check(path,cases[i].md5,cases[i].region); ran=true; }
    }
    if (!ran) return 77;
    puts("PASS: authenticated regional startup");
    return 0;
}
