#include "theron_v1_native_game_abi.h"
#include "theron_v1_cold_stage2_prefix.h"
#include "theron_v1_scene_physical_video_io.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool no_read(void *c,uint32_t a,uint8_t *v)
{ (void)c; (void)a; (void)v; return false; }
static bool no_write(void *c,uint32_t a,uint8_t v)
{ (void)c; (void)a; (void)v; return false; }
int main(int argc,char **argv)
{
    assert(argc==6);
    FILE *f=fopen(argv[1],"rb"); assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f); assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)length); assert(track);
    assert(fread(track,1,(size_t)length,f)==(size_t)length); fclose(f);
    Theron_V1_BootProfile *profile=calloc(1,sizeof *profile); assert(profile);
    assert(theron_v1_scene_cold_bootstrap_read(track,(size_t)length,argv[2],&profile->scene_cold_bootstrap));
    profile->assets_verified=1; memcpy(profile->graphics_md5,argv[2],33);
    uint8_t *ram=malloc(8192),*cd=malloc(262144),backup[2048]={0};
    TheronV1ColdMemoryValidity *valid=malloc(sizeof *valid);
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
    assert(ram && cd && valid && vdc);
    memset(ram,0xa5,8192); memset(cd,0xa5,262144);
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,sizeof backup,
        NULL,0,theron_v1_scene_physical_video_io_read,theron_v1_scene_physical_video_io_write,NULL};
    TheronV1SceneColdMappedBus bus={0}; uint8_t map[8]={0},control=0;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,map,false));
    TheronV1VdcDisplayClock display={0}; TheronV1VcePalettePorts vce={0};
    theron_v1_vdc_device_init(vdc); theron_v1_vce_palette_init(&vce);
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    TheronV1ScenePhysicalVideoIo io={0};
    assert(theron_v1_scene_physical_video_io_bind(&io,&bus,&display,&vce,&control,no_read,no_write,NULL));
    bus.storage.other_context=&io;
    TheronV1ColdCpu cpu={0};
    assert(!theron_v1_native_game_abi_init(&bus,&cpu,valid,NULL));
    assert(theron_v1_native_game_abi_init(&bus,&cpu,valid,profile));
    assert(!theron_v1_native_game_abi_init(&bus,&cpu,valid,profile));
    assert(cpu.pc==0x4002 && cpu.a==0 && cpu.x==255 && cpu.y==255 && cpu.sp==255 && cpu.p==0x81);
    assert(vdc->ports.registers[5]==0x88 && control==4);
    uint8_t value;
    assert(!theron_v1_scene_cold_bus_read(&bus,0x2001,&value));
    for (unsigned a=0x20b9;a<=0x20bb;a++)
        assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)a,&value) && value==0);
    assert(theron_v1_scene_cold_bus_read(&bus,0x20d6,&value) && value==0);
    assert(!theron_v1_scene_cold_bus_read(&bus,0x20b8,&value));
    assert(!theron_v1_scene_cold_bus_read(&bus,0x20d5,&value));
    assert(!theron_v1_scene_cold_bus_read(&bus,0x20fa,&value));
    assert(!theron_v1_scene_cold_bus_read(&bus,0x5800,&value));
    assert(theron_v1_scene_cold_bus_read(&bus,0x20e7,&value) && value==0x80);
    assert(theron_v1_scene_cold_bus_read(&bus,0x2242,&value) && value==0);
    unsigned cycles;
    for (unsigned i=0;cpu.pc!=0x4011;i++) {
        assert(i<3 && theron_v1_cold_stage2_prefix_step(&bus,&cpu,&cycles)==THERON_STAGE2_PREFIX_STEP);
        assert(cycles);
    }
    for (unsigned i=0;i<128;i++) {
        assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(0x2700+i),&value) && value==0);
    }
    assert(theron_v1_scene_cold_bus_write(&bus,0x20fa,0x31));
    assert(theron_v1_scene_cold_bus_read(&bus,0x20fa,&value) && value==0x31);
    free(track); free(profile); free(ram); free(cd); free(valid); free(vdc);
    return 0;
}
