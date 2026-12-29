#include "theron_v1_native_game_command.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(int argc,char **argv)
{
    assert(argc==2);
    FILE *f=fopen(argv[1],"rb"); assert(f);
    unsigned char media[0x51800],ram[8192]={0},cd[262144]={0},bram[2048]={0};
    assert(fread(media,1,sizeof media,f)==sizeof media); fclose(f);
    memcpy(cd,media+0x11800,sizeof cd);
    memcpy(cd+6*8192,media+0x1d800,8192);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
        .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=bram,.backup_size=sizeof bram};
    const uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6d,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1NativePoseFar far={.caller=0x5d4c,.entry_sp=0xee,.phase=2};
    const uint8_t frame[]={0x7d,0x45,0x42,0x50,0x3a,0x50,0xa8,0xc2,
                           0x7d,0x45,0x27,0x46,0x6e,0x50,0x5d,0xe2,0xc5};
    memcpy(ram+0x1e2,frame,sizeof frame);
    ram[0x2d]=5; ram[0x2e]=7;
    const unsigned xs[]={0x80,5,4,4},ys[]={0,0,0x80,6};
    for(unsigned i=0;i<4;i++) {
        TheronV1ColdCpu cpu={.pc=0x4fcb,.sp=0xe1,.x=xs[i],.y=ys[i]};
        unsigned n=0,steps=0;
        while(cpu.pc!=0x4fdf && cpu.pc!=0x4fd3) {
            assert(++steps<20);
            assert(theron_v1_native_pose_target_step(&bus,&cpu,false,&far,&n));
            assert(n==2 || n==4 || n==7 || n==8);
        }
        assert(cpu.sp==0xe1 && cpu.pc==(i==3?0x4fd3:0x4fdf));
    }
    puts("PASS: US square X/Y predicate paths");
}
