#include "theron_v1_startup_far_entry.h"
#include "theron_v1_startup_after_bat.h"
#include "theron_v1_scene_media_internal.h"
#include "theron_v1_syscard_cdda_fade.h"
#include "theron_v1_syscard_cdda_pause_prefix.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t rd(void *ctx,uint16_t a)
{ uint8_t v=0; assert(theron_v1_scene_cold_bus_read(ctx,a,&v)); return v; }
static void wr(void *ctx,uint16_t a,uint8_t v)
{ assert(theron_v1_scene_cold_bus_write(ctx,a,v)); }
static bool io_write(void *ctx,uint32_t addr,uint8_t v)
{
    unsigned *writes=ctx;
    if(addr!=0x1ff80fu || v!=0x0cu) return false;
    ++*writes; return true;
}
static void run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc(len),*ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(track && ram && cd && fread(track,1,len,f)==(size_t)len); fclose(f);
    TheronV1StartupFarSource far;
    TheronV1StartupAfterBatSource source;
    assert(theron_v1_startup_far_source_read(track,len,md5,&far));
    assert(theron_v1_startup_after_bat_read(track,len,md5,&source));
    assert(scene_media_copy_user(track,len,md5,jp?0x81800u:0x82000u,cd,262144));
    unsigned writes=0;
    TheronV1SceneColdBusStorage storage={.write_other=io_write,.other_context=&writes,.main_ram=ram,.main_size=8192,.cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    TheronV1SceneColdMappedBus bus;
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x70,0x69,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1HostCpuIrqBus io={.context=&bus,.read=rd,.peek=rd,.write=wr};
    ram[0]=0x68; ram[0x67c]=0x80;
    TheronV1SystemIrq1Cpu cpu={0}; cpu.core.pc=0x4045; cpu.core.sp=0xff; cpu.core.p=0x80; cpu.a=0x80;
    TheronV1StartupFarEntry state={0};
    ram[0x67c]=0; assert(theron_v1_startup_far_entry_step(&far,&state,&cpu,bus.mpr,&io)==THERON_START_FAR_INVALID);
    ram[0x67c]=0x80;
    TheronV1StartupFarResult r=THERON_START_FAR_STEP;
    for(unsigned i=0;i<100 && r==THERON_START_FAR_STEP;i++)
        r=theron_v1_startup_far_entry_step(&far,&state,&cpu,bus.mpr,&io);
    assert(r==THERON_START_FAR_CALLEE && cpu.core.pc==(jp?0xdc60:0xde12) && cpu.core.sp==0xfa && bus.mpr[6]==0x6d);
    TheronV1ColdCpu initial={.pc=cpu.core.pc,.sp=cpu.core.sp,.a=cpu.a,.x=cpu.x,.y=cpu.y,.p=cpu.core.p};
    for(unsigned variant=0;variant<2;variant++) {
        TheronV1ColdCpu c=initial;
        unsigned cycles=0;
        uint16_t tile=jp?0x447b:0x4481, flag=jp?0x43d6:0x43d9;
        assert(theron_v1_scene_cold_bus_write(&bus,flag,variant?2:0));
        ram[8]=0;
        ram[0x1fd]^=1; assert(!theron_v1_startup_game_target_step(&source,&bus,&c,&cycles)); ram[0x1fd]^=1;
        bus.mpr[6]^=1; assert(!theron_v1_startup_game_target_step(&source,&bus,&c,&cycles)); bus.mpr[6]^=1;
        for(unsigned i=0;i<32 && c.pc!=0xe02d && c.pc!=0xe018;i++)
            assert(theron_v1_startup_game_target_step(&source,&bus,&c,&cycles));
        assert(c.pc==(variant?0xe02d:0xe018) && c.sp==0xf6);
        if(variant) {
            TheronV1CddaFadeResult r=THERON_CDDA_FADE_STEP;
            for(unsigned i=0;i<8 && r==THERON_CDDA_FADE_STEP;i++)
                r=theron_v1_syscard_cdda_fade_step(&bus,&c,&cycles);
            assert(r==THERON_CDDA_FADE_RETURN && c.pc==tile+29 && c.sp==0xf8 && writes==1);
            assert(theron_v1_scene_cold_bus_write(&bus,jp?0x42bb:0x42be,0));
            for(unsigned i=0;i<32 && c.pc!=0xe018;i++)
                assert(theron_v1_startup_game_target_step(&source,&bus,&c,&cycles));
            assert(c.pc==0xe018 && c.sp==0xf6);
        }
        TheronV1CddaPausePrefixResult r=THERON_CDDA_PAUSE_PREFIX_STEP;
        for(unsigned i=0;i<100 && r==THERON_CDDA_PAUSE_PREFIX_STEP;i++)
            r=theron_v1_syscard_cdda_pause_prefix_step(&bus,&c,&cycles);
        assert(r==THERON_CDDA_PAUSE_PREFIX_SUBQ && c.pc==0xe900);
    }
    printf("%s game far target, fade return and pause subQ prefix passed\n",jp?"JP":"US");
    free(track);free(ram);free(cd);
}
int main(void)
{
    static const struct { const char *env,*md5; bool jp; } cases[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN,true},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO,true},
        {"FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN,false},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO,false}
    };
    bool ran=false;
    for (unsigned i=0;i<sizeof cases/sizeof cases[0];i++) {
        const char *path=getenv(cases[i].env);
        if (path) { run(path,cases[i].md5,cases[i].jp); ran=true; }
    }
    return ran?0:77;
}
