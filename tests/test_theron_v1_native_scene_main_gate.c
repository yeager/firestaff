#include "theron_v1_native_scene_main_gate.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The external service is represented by its actual RTS stack effect.
 * The test supplies the post-service RAM values at this boundary. */
static void service_return(TheronV1SceneColdMappedBus *bus,TheronV1ColdCpu *cpu)
{
    uint8_t lo,hi;
    ++cpu->sp;
    assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|cpu->sp),&lo));
    ++cpu->sp;
    assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|cpu->sp),&hi));
    cpu->pc=(uint16_t)(((unsigned)hi<<8|lo)+1u);
}

static void test(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)len); assert(media);
    assert(fread(media,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneMainSource source;
    assert(theron_v1_native_scene_main_read(media,(size_t)len,md5,&source));
    assert(!theron_v1_native_scene_main_read(media,(size_t)len,"00000000000000000000000000000000",&source));
    media[0]^=1;
    assert(!theron_v1_native_scene_main_read(media,(size_t)len,md5,&source));
    media[0]^=1;
    unsigned prefix=jp ? 0x4210u : 0x4213u, refresh=jp ? 0x5d7bu : 0x5d7du;
    bool iso=!strcmp(md5,THERON_TRACK02_MD5_JP_ISO) || !strcmp(md5,THERON_TRACK02_MD5_US_ISO);
    uint8_t prefix_code[13], refresh_code[16];
    for (unsigned j=0;j<sizeof prefix_code+sizeof refresh_code;j++) {
        unsigned pc=j<sizeof prefix_code ? prefix+j : refresh+j-sizeof prefix_code;
        size_t user=(jp?0x81800u:0x82000u)+(pc&8191u);
        size_t raw=iso ? user-(jp?224u:225u)*2048u : user/2048u*2352u+16u+user%2048u;
        assert(raw<(size_t)len);
        if (j<sizeof prefix_code) prefix_code[j]=media[raw];
        else refresh_code[j-sizeof prefix_code]=media[raw];
    }
    free(media);
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    memcpy(cd+0x50,source.main,sizeof source.main);
    memcpy(cd+(source.wait_pc&8191u),source.wait,sizeof source.wait);
    memcpy(cd+(source.display_pc&8191u),source.display,sizeof source.display);
    memcpy(cd+(source.mapper_pc&8191u),source.mapper,sizeof source.mapper);
    memcpy(cd+(prefix&8191u),prefix_code,sizeof prefix_code);
    memcpy(cd+(refresh&8191u),refresh_code,sizeof refresh_code);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x81,0x82,0x83,0x84,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    ram[0]=0x68;
    ram[0x44]=0;
    TheronV1ColdCpu cpu={.pc=0x4050,.p=0x04,.sp=0xff};
    unsigned cycles=0,calls=0,wait_compares=0;
    bool saw_a097=false;
    for (unsigned i=0;i<1000;++i) {
        uint16_t pc=cpu.pc;
        TheronV1NativeSceneMainResult r=theron_v1_native_scene_main_step(&source,&bus,&cpu,&cycles);
        assert(r!=THERON_NATIVE_MAIN_INVALID && cycles);
        if (pc==source.wait_pc+5u && ++wait_compares==3u) ram[0x8b7]=1;
        if (r==THERON_NATIVE_MAIN_CALL) {
            ++calls;
            if (calls==1) assert(cpu.pc==0x411f);
            if (calls==2) {
                assert(cpu.pc==(jp ? 0x45dd : 0x45e3));
                assert(ram[0x36]==0xff && ram[0x37]==0xff);
            }
            if (calls==3) { assert(cpu.pc==(jp ? 0x47d3 : 0x47d9)); assert(ram[0x44]==0xff); }
            service_return(&bus,&cpu);
            if (calls==2) cpu.pc+=2; /* Wrapper skips the inline $C141 descriptor. */
        }
        if (r==THERON_NATIVE_MAIN_CALL_A097) {
            assert(cpu.pc==0xa097 && bus.mpr[5]==0x70 && cpu.sp==0xfb);
            uint8_t lo,hi;
            assert(theron_v1_scene_cold_bus_read(&bus,0x2100u|(uint8_t)(cpu.sp+1u),&lo));
            assert(theron_v1_scene_cold_bus_read(&bus,0x2100u|(uint8_t)(cpu.sp+2u),&hi));
            assert((uint16_t)((unsigned)hi<<8|lo)==source.display_pc+7u);
            saw_a097=true; break;
        }
    }
    assert(saw_a097 && calls==3 && wait_compares==4 && ram[0x8b7]==0);
    cpu.pc=0x4050; bus.mpr[2]=0x80;
    assert(!theron_v1_native_scene_main_owns(&source,&bus,cpu.pc));
    bus.mpr[2]=0x68; cd[0x50]^=1;
    assert(theron_v1_native_scene_main_step(&source,&bus,&cpu,&cycles)==THERON_NATIVE_MAIN_INVALID);
    free(ram); free(cd);
    printf("PASS %s main gate\n",jp ? "JP" : "US");
}

int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *jpi=getenv("FIRESTAFF_THERON_TRACK02_JP_ISO");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    const char *usi=getenv("FIRESTAFF_THERON_TRACK02_US_ISO");
    if (!jp && !jpi && !us && !usi) return 77;
    if (jp) test(jp,THERON_TRACK02_MD5_JP_BIN,true);
    if (jpi) test(jpi,THERON_TRACK02_MD5_JP_ISO,true);
    if (us) test(us,THERON_TRACK02_MD5_US_BIN,false);
    if (usi) test(usi,THERON_TRACK02_MD5_US_ISO,false);
    return 0;
}
