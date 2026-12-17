#include "theron_v1_scene_media_internal.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_start_prefix.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t ram[8192];
    uint8_t code[32];
    uint16_t address[5];
    uint8_t value[5];
    unsigned count;
} TestBus;
static void write_byte(void *context,uint16_t address,uint8_t value)
{
    TestBus *bus=context;
    assert(bus->count<5 && address>=0x2000u && address<0x4000u);
    bus->address[bus->count]=address;
    bus->value[bus->count++]=value;
    bus->ram[address-0x2000u]=value;
}
static uint8_t peek_byte(void *context,uint16_t address)
{
    TestBus *bus=context;
    assert(address>=0x4190u && address<0x41b0u);
    return bus->code[address-0x4190u];
}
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
    uint8_t code[32];
    assert(scene_media_copy_user(raw,(size_t)len,md5,
        (region==1?0x81800u:0x82000u)+(0x4190u&8191u),code,sizeof code));
    free(raw);
    assert(source.region==region);
    TheronV1SceneClock clock={.timer_28b7=0x9a};
    TheronV1SceneStartupWait wait={0};
    TheronV1SceneStartupWaitRam ram={0};
    TheronV1SceneSeedCpu cpu={.pc=(uint16_t)(region==1?0x464a:0x4650),.p=0x45};
    TestBus memory={0};
    memcpy(memory.code,code,sizeof code);
    TheronV1HostCpuIrqBus bus={.context=&memory,.write=write_byte,.peek=peek_byte};
    assert(theron_v1_scene_seed_entry_first(&source,&clock,&cpu));
    assert(theron_v1_scene_seed_entry_to_4190(&source,&timer,&clock,&cpu,&wait,&ram));
    memory.code[0]^=1;
    assert(theron_v1_scene_start_prefix_step(&source,&wait,&cpu,&bus)==THERON_START_PREFIX_INVALID);
    assert(memory.count==0 && cpu.pc==0x4190);
    memory.code[0]^=1;
    for(unsigned i=0;i<9;++i) {
        TheronV1SceneSeedCpu bad=cpu; bad.pc=0x4100;
        assert(theron_v1_scene_start_prefix_step(&source,&wait,&bad,&bus)==THERON_START_PREFIX_INVALID);
        if(cpu.pc==0x4192) {
            bad=cpu; bad.a=0;
            assert(theron_v1_scene_start_prefix_step(&source,&wait,&bad,&bus)==THERON_START_PREFIX_INVALID);
        }
        TheronV1SceneStartPrefixResult r=theron_v1_scene_start_prefix_step(&source,&wait,&cpu,&bus);
        assert(r==(i==8?THERON_START_PREFIX_BAT_CALL:THERON_START_PREFIX_STEP));
    }
    assert(cpu.pc==0x41a7 && cpu.a==0xff && (cpu.p&0x82u)==0x80u && memory.count==5);
    bool us=region==2;
    uint16_t expected[]={us?0x2df9:0x2df8,us?0x2e2d:0x2e2c,
        us?0x2e3a:0x2e39,us?0x2e1b:0x2e1a,us?0x2e1c:0x2e1b};
    for(unsigned i=0;i<5;++i) {
        assert(memory.address[i]==expected[i] && memory.value[i]==(i?0xff:1));
        assert(memory.ram[expected[i]-0x2000u]==(i?0xff:1));
    }
    assert(theron_v1_scene_start_prefix_step(&source,&wait,&cpu,&bus)==THERON_START_PREFIX_BAT_CALL);
    assert(memory.count==5);
}
int main(void)
{
    static const struct { const char *env,*md5; unsigned region; } cases[]={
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
    puts("PASS: authenticated $4190 startup prefix and live bus writes");
    return 0;
}
