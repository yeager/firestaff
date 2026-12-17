#include "theron_v1_native_scene_subwrap.h"
#include "theron_v1_native_scene_camera.h"
#include "../src/theron/theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void simulated_return(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    uint8_t lo,hi;
    assert(theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),&lo));
    assert(theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+2u)),&hi));
    c->sp+=2; c->pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);
}
static void run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track && fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneSubwrapSource s;
    TheronV1NativeSceneCameraSource cam;
    assert(theron_v1_native_scene_subwrap_read(track,(size_t)len,md5,&s));
    assert(theron_v1_native_scene_camera_read(track,(size_t)len,md5,&cam));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0}; assert(ram && cd);
    size_t base=jp ? 0x81800u : 0x82000u;
    assert(scene_media_copy_user(track,(size_t)len,md5,base,cd,8192));
    assert(scene_media_copy_user(track,(size_t)len,md5,base+8u*8192u,cd+8u*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    TheronV1SceneColdMappedBus bus;
    const uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x70,0x69,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    for (unsigned facing=0;facing<4;facing++) {
        memset(ram,0,8192); ram[1]=(uint8_t)(s.pc==0xafe8u ? 0xe1 : 0xef); ram[2]=0xa1;
        ram[0x3f]=(uint8_t)facing; ram[0x40]=2; ram[0x41]=3;
        TheronV1ColdCpu cpu={.pc=(uint16_t)(s.pc+12u),.sp=0xee,.a=1};
        unsigned n=0,steps=0;
        TheronV1NativeSceneSubwrapResult r=THERON_NATIVE_SUBWRAP_STEP;
        while (r==THERON_NATIVE_SUBWRAP_STEP && steps++<100)
            r=theron_v1_native_scene_subwrap_step(&s,&bus,&cpu,&n);
        assert(r==THERON_NATIVE_SUBWRAP_CAMERA && cpu.pc==cam.transform_pc && cpu.sp==0xec);
        uint16_t camera_return=(uint16_t)(s.pc+0x36u);
        TheronV1NativeSceneCameraResult cr=THERON_NATIVE_SCENE_CAMERA_STEP;
        for (steps=0;steps<200 && cr==THERON_NATIVE_SCENE_CAMERA_STEP;steps++)
            cr=theron_v1_native_scene_camera_step_at(&cam,&bus,&cpu,&n,camera_return);
        assert(cr==THERON_NATIVE_SCENE_CAMERA_RETURN && cpu.pc==camera_return && cpu.sp==0xee);
        r=THERON_NATIVE_SUBWRAP_STEP;
        for (steps=0;steps<20 && r==THERON_NATIVE_SUBWRAP_STEP;steps++)
            r=theron_v1_native_scene_subwrap_step(&s,&bus,&cpu,&n);
        assert(r==THERON_NATIVE_SUBWRAP_TILE && cpu.pc==(jp?0x5527:0x5529));
        /* The tile helper has returned to the next JSR. */
        simulated_return(&bus,&cpu);
        r=theron_v1_native_scene_subwrap_step(&s,&bus,&cpu,&n);
        assert(r==THERON_NATIVE_SUBWRAP_DYNAMIC && cpu.pc>=0x8000);
    }
    TheronV1ColdCpu zero={.pc=(uint16_t)(s.pc+12u),.p=2,.sp=0xee};
    unsigned n=0;
    assert(theron_v1_native_scene_subwrap_step(&s,&bus,&zero,&n)==THERON_NATIVE_SUBWRAP_STEP);
    assert(theron_v1_native_scene_subwrap_step(&s,&bus,&zero,&n)==THERON_NATIVE_SUBWRAP_STEP);
    assert(theron_v1_native_scene_subwrap_step(&s,&bus,&zero,&n)==THERON_NATIVE_SUBWRAP_RESUME);
    assert(zero.pc==(jp?0x59a3:0x59a5) && zero.a==7 && zero.sp==0xee);
    free(track); free(ram); free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) return 77;
    if (jp) run(jp,THERON_TRACK02_MD5_JP_BIN,true);
    if (us) run(us,THERON_TRACK02_MD5_US_BIN,false);
    puts("PASS: live scene subwrapper and camera"); return 0;
}
