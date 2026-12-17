#include "theron_v1_native_scene_camera.h"
#include "theron_v1_scene_a000.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneCameraSource src={0};
    TheronV1SceneA000Source projection={0};
    assert(theron_v1_native_scene_camera_read(track,(size_t)len,md5,&src));
    assert(!theron_v1_native_scene_camera_read(track,(size_t)len,
        "00000000000000000000000000000000",&src));
    assert(theron_v1_scene_a000_read(track,(size_t)len,md5,&projection));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    memcpy(cd+(src.transform_pc&0x1fffu),src.transform,sizeof src.transform);
    memcpy(cd+((src.transform_pc+26u)&0x1fffu),src.directions,sizeof src.directions);
    memcpy(cd+((src.transform_pc+34u)&0x1fffu),src.adjacent,sizeof src.adjacent);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x70,0x71,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    for (unsigned facing=0;facing<4;facing++) for (unsigned i=0;i<8;i++) {
        memset(ram,0,8192);
        ram[0x2f]=projection.calls[i][3]; ram[0x30]=projection.calls[i][4];
        ram[0x1fe]=0x0f; ram[0x1ff]=0xa0;
        TheronV1ColdCpu cpu={.pc=src.transform_pc,.a=(uint8_t)facing,.x=2,.y=3,
            .p=0,.sp=0xfd};
        TheronV1SceneCameraTarget target;
        assert(theron_v1_scene_camera_target(&projection.camera,2,3,(uint8_t)facing,
            projection.calls[i],5,&target));
        TheronV1NativeSceneCameraResult r=THERON_NATIVE_SCENE_CAMERA_STEP;
        unsigned n=0,cycles=0;
        for (;n<200 && r==THERON_NATIVE_SCENE_CAMERA_STEP;n++) {
            r=theron_v1_native_scene_camera_step(&src,&bus,&cpu,&cycles);
            assert(r!=THERON_NATIVE_SCENE_CAMERA_INVALID && cycles);
        }
        assert(r==THERON_NATIVE_SCENE_CAMERA_RETURN && cpu.pc==0xa010 && cpu.sp==0xff);
        assert(cpu.x==target.x && cpu.y==target.y && ram[0x32]==target.x &&
            ram[0x33]==target.y && ram[0x31]==target.final_direction);
    }
    TheronV1ColdCpu bad={.pc=src.transform_pc,.p=8};
    unsigned cycles=0;
    assert(theron_v1_native_scene_camera_step(&src,&bus,&bad,&cycles)==THERON_NATIVE_SCENE_CAMERA_INVALID);
    free(track); free(ram); free(cd); return 0;
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) { puts("SKIP: private Track 02 media not staged"); return 77; }
    if (jp && run(jp,"b7afb338ad31be1025b53f9aff12d73a")) return 1;
    if (us && run(us,"f23601102138f87c33025877767ebf76")) return 1;
    puts("PASS: live camera instructions and all source call arguments"); return 0;
}
