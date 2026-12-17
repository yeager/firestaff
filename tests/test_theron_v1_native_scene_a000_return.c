#include "theron_v1_native_scene_a000_return.h"
#include "theron_v1_native_scene_a000.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void rts(TheronV1ColdCpu *c,const uint8_t *ram)
{
    uint8_t lo=ram[0x100u+(uint8_t)(c->sp+1u)];
    uint8_t hi=ram[0x100u+(uint8_t)(c->sp+2u)];
    c->sp+=2; c->pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);
}
static void run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneA000ReturnSource src;
    TheronV1NativeSceneA000Source call;
    assert(theron_v1_native_scene_a000_return_read(track,(size_t)len,md5,&src));
    assert(!theron_v1_native_scene_a000_return_read(track,(size_t)len,
        "00000000000000000000000000000000",&src));
    assert(theron_v1_native_scene_a000_read(track,(size_t)len,md5,&call));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    memcpy(cd+8u*8192u,call.entry,sizeof call.entry);
    memcpy(cd+(call.helper_pc&0x1fffu),call.inline_helper,sizeof call.inline_helper);
    memcpy(cd+8u*8192u+0x10u,src.entry,sizeof src.entry);
    memcpy(cd+(src.helper_pc&0x1fffu),src.helper,sizeof src.helper);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x70,0x71,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    const uint16_t returns[]={0xa0c8,0xa0d0,0xa0d8,0xa0e0,0xa0e8,0xa0fd,
        0xa118,0xa139,0xa14f,0xa162,0xa172,0xa188,0xa19b};
    unsigned total=0,cycles=0;
    for (unsigned k=0;k<sizeof returns/sizeof returns[0];k++) {
        /* The caller's older inline pointer is already live. */
        ram[1]=0x76; ram[2]=0x98;
        ram[0x1ef]=(uint8_t)returns[k]; ram[0x1f0]=(uint8_t)(returns[k]>>8);
        TheronV1ColdCpu cpu={.pc=0xa000,.sp=0xee};
        TheronV1NativeSceneA000Result a=THERON_NATIVE_SCENE_A000_STEP;
        for (unsigned i=0;i<100 && a==THERON_NATIVE_SCENE_A000_STEP;i++) {
            a=theron_v1_native_scene_a000_step(&call,&bus,&cpu,&cycles);
            assert(a!=THERON_NATIVE_SCENE_A000_INVALID);
        }
        assert(a==THERON_NATIVE_SCENE_A000_CALL && cpu.pc==call.camera_pc);
        rts(&cpu,ram); assert(cpu.pc==0xa010);
        TheronV1NativeA000ReturnResult r=theron_v1_native_scene_a000_return_step(
            &src,&bus,&cpu,&cycles);
        assert(r==THERON_NATIVE_A000_RETURN_TILE && cpu.pc==src.tile_pc && cycles==7);
        /* The independently tested tile owner returns through the JSR frame. */
        rts(&cpu,ram); assert(cpu.pc==0xa013);
        cpu.a=(k&1u) ? 0x1fu : 0x9fu;
        for (unsigned i=0;i<30 && r!=THERON_NATIVE_A000_RETURN_DONE;i++) {
            r=theron_v1_native_scene_a000_return_step(&src,&bus,&cpu,&cycles);
            assert(r!=THERON_NATIVE_A000_RETURN_INVALID); total+=cycles;
        }
        assert(r==THERON_NATIVE_A000_RETURN_DONE && cpu.pc==(uint16_t)(returns[k]+3u));
        assert(cpu.sp==0xf0 && cpu.x==((k&1u) ? 0u : 0x80u));
        assert(ram[1]==0x76 && ram[2]==0x98);
    }
    TheronV1ColdCpu cpu={.pc=0xa011,.sp=0xf0};
    assert(theron_v1_native_scene_a000_return_step(&src,&bus,&cpu,&cycles)==THERON_NATIVE_A000_RETURN_INVALID);
    cd[(src.helper_pc&0x1fffu)]^=1; cpu.pc=0xa010;
    assert(theron_v1_native_scene_a000_return_step(&src,&bus,&cpu,&cycles)==THERON_NATIVE_A000_RETURN_INVALID);
    free(track); free(ram); free(cd);
    printf("Native scene A000 return: 13 frames, %u cycles\n",total);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) return 77;
    if (jp) run(jp,"b7afb338ad31be1025b53f9aff12d73a");
    if (us) run(us,"f23601102138f87c33025877767ebf76");
    return 0;
}
