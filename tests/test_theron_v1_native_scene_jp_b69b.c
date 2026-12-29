/* Controlled instruction boundary using original JP code and descriptor data. */
#include "../src/theron/theron_v1_native_scene_jp_b025.h"
#include "../src/theron/theron_v1_native_scene_jp_b69b.h"
#include "../src/theron/theron_v1_native_scene_jp_b775.h"
#include "../src/theron/theron_v1_native_scene_jp_render_restore.h"
#include "../src/theron/theron_v1_native_scene_jp_b29f.h"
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
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
        .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=bram,.backup_size=sizeof bram};
    const uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x78,0x70,0x69,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* Model the two writes made by the original $B004/$B00A instructions. */
    ram[1]=0x0e; ram[2]=0xa2;
    uint8_t lo,hi;
    assert(theron_v1_scene_cold_bus_read(&bus,0xa213,&lo));
    assert(theron_v1_scene_cold_bus_read(&bus,0xa214,&hi));
    assert(lo==0x9f && hi==0xb2);
    assert(theron_v1_scene_cold_bus_write(&bus,0xb026,lo));
    assert(theron_v1_scene_cold_bus_write(&bus,0xb027,hi));
    const uint8_t frame[]={0,0,0x29,0x42,0x76,0x40};
    memcpy(ram+0x1fa,frame,sizeof frame);
    TheronV1ColdCpu cpu={.pc=0xb025,.sp=0xf9,.a=0,.x=3,.y=1,.p=3},before=cpu;
    unsigned cycles=0;
    assert(theron_v1_native_scene_jp_b025_owns(&bus,&cpu));
    ram[0x1fc]^=1;
    assert(!theron_v1_native_scene_jp_b025_step(&bus,&cpu,&cycles));
    assert(!memcmp(&cpu,&before,sizeof cpu)); ram[0x1fc]^=1;
    assert(theron_v1_scene_cold_bus_write(&bus,0xb026,0));
    assert(!theron_v1_native_scene_jp_b025_step(&bus,&cpu,&cycles));
    assert(!memcmp(&cpu,&before,sizeof cpu));
    assert(theron_v1_scene_cold_bus_write(&bus,0xb026,lo));
    assert(theron_v1_native_scene_jp_b025_step(&bus,&cpu,&cycles));
    assert(cpu.pc==0xb29f && cpu.sp==0xf7 && cycles==7 &&
        cpu.a==before.a && cpu.x==before.x && cpu.y==before.y && cpu.p==before.p);
    assert(ram[0x1f9]==0xb0 && ram[0x1f8]==0x27);
    /* The second live entry uses bank $81 and cursor $A217 while
     * retaining the same authenticated $B29F target and outer frame. */
    assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x81));
    ram[1]=0x17; ram[2]=0xa2;
    memcpy(ram+0x1fa,frame,sizeof frame);
    cpu=before;
    assert(theron_v1_native_scene_jp_b025_owns(&bus,&cpu));
    ram[1]=0x0e;
    assert(!theron_v1_native_scene_jp_b025_owns(&bus,&cpu));
    ram[1]=0x17;
    assert(theron_v1_native_scene_jp_b025_step(&bus,&cpu,&cycles));
    assert(cpu.pc==0xb29f && cpu.sp==0xf7 && jb29_root(&bus));
    assert(theron_v1_native_scene_jp_b29f_step(&bus,&cpu,&cycles)==THERON_JP_B29F_STEP);
    assert(cpu.pc==0xb2a2);
    /* A completed display loop restores the caller's saved bank before
     * returning through the far dispatcher. */
    assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x78));
    assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x69));
    static const uint8_t unwind_frame[]={0x07,0xce,0x70,0x0e,0xa2,0x07,
        0x0d,0xc8,0xb2,0x27,0xb0,0x00,0x00,0x29,0x42,0x76,0x40};
    memcpy(ram+0x1ef,unwind_frame,sizeof unwind_frame);
    cpu=(TheronV1ColdCpu){.pc=0xce08,.sp=0xf0,.p=0x80};
    before=cpu; ram[0x1ef]^=1;
    assert(!jb29_render_unwind_step(&bus,&cpu,&cycles));
    assert(!memcmp(&cpu,&before,sizeof cpu)); ram[0x1ef]^=1;
    assert(jb29_render_unwind_step(&bus,&cpu,&cycles) && cpu.pc==0xce09 &&
        cpu.sp==0xf1 && cpu.a==0x70 && cycles==4);
    assert(jb29_render_unwind_step(&bus,&cpu,&cycles) && cpu.pc==0xce0b &&
        bus.mpr[5]==0x70 && cycles==5);
    assert(jb29_render_unwind_step(&bus,&cpu,&cycles) && cpu.pc==0x5917 &&
        cpu.sp==0xef && ram[0x1f1]==0xce && ram[0x1f0]==0x0d);
    /* The clear routine's RTS leaves the real $CE0E continuation. */
    cpu.sp+=2; cpu.pc=0xce0e;
    assert(jb29_render_unwind_step(&bus,&cpu,&cycles) && cpu.pc==0xce11);
    assert(jb29_render_unwind_step(&bus,&cpu,&cycles) && cpu.pc==0x59a3);
    assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x81));
    assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x70));
    ram[1]=0x3b; ram[2]=0xa2; ram[0x47]=0; ram[0x4f]=0;
    assert(theron_v1_scene_cold_bus_write(&bus,0xb026,0x9b));
    assert(theron_v1_scene_cold_bus_write(&bus,0xb027,0xb6));
    memcpy(ram+0x1fa,frame,sizeof frame); cpu=(TheronV1ColdCpu){.pc=0xb025,.sp=0xf9,.p=3};
    assert(theron_v1_native_scene_jp_b025_step(&bus,&cpu,&cycles));
    assert(cpu.pc==0xb69b && cpu.sp==0xf7 && jb69_frame(&bus));
    for(unsigned i=0;i<6;i++) assert(jb69_step(&bus,&cpu,&cycles));
    assert(cpu.pc==0xc1df && cpu.sp==0xf5);
    /* The far dispatcher resumes after the four-byte inline descriptor. */
    cpu.pc=0xb6ad; cpu.sp=0xf7;
    for(unsigned i=0;i<10 && cpu.pc!=0xb028;i++) assert(jb69_step(&bus,&cpu,&cycles));
    assert(cpu.pc==0xb028 && cpu.sp==0xf9);
    /* The far dispatcher selected the next pair of banks. */
    assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x79));
    assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x7a));
    assert(jb69_frame(&bus));
    assert(theron_v1_native_scene_jp_b028_step(&bus,&cpu,&cycles) && cpu.pc==0xb02a);
    ram[1]=0; ram[2]=0; ram[3]=0x42; ram[4]=0xa2;
    cpu=(TheronV1ColdCpu){.pc=0xa242,.sp=0xfb,.p=2};
    assert(jb69_subentry_resume(&bus,&cpu));
    ram[3]^=1; assert(!jb69_subentry_resume(&bus,&cpu)); ram[3]^=1;
    assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x79));
    assert(!jb69_subentry_resume(&bus,&cpu));
    assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x74));
    assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x7a));
    ram[1]=0x44; ram[2]=0xa2;
    memcpy(ram+0x1fa,frame,sizeof frame);
    assert(theron_v1_scene_cold_bus_write(&bus,0xb026,0x75));
    assert(theron_v1_scene_cold_bus_write(&bus,0xb027,0xb7));
    cpu=(TheronV1ColdCpu){.pc=0xb025,.sp=0xf9,.p=3};
    assert(theron_v1_native_scene_jp_b025_step(&bus,&cpu,&cycles));
    assert(cpu.pc==0xb775 && cpu.sp==0xf7 && jb775_frame(&bus));
    before=cpu; ram[0x1f8]^=1;
    assert(!jb775_step(&bus,&cpu,&cycles) && !memcmp(&before,&cpu,sizeof cpu));
    ram[0x1f8]^=1;
    assert(jb775_step(&bus,&cpu,&cycles) && cpu.pc==0xaf88 && cpu.sp==0xf5);
    assert(ram[0x1f6]==0x77 && ram[0x1f7]==0xb7);
    /* The timed TII owner advances the PC to $AF8F. */
    cpu.pc=0xaf8f;
    assert(jb775_step(&bus,&cpu,&cycles) && cpu.y==0xff && cpu.pc==0xaf91);
    assert(jb775_step(&bus,&cpu,&cycles) && cpu.pc==0xaf93);
    assert(jb775_step(&bus,&cpu,&cycles) && cpu.pc==0x45dd && cpu.sp==0xf3);
    assert(ram[0x1f4]==0x95 && ram[0x1f5]==0xaf);
    assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x79));
    assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x7a));
    ram[1]=0x4d; ram[2]=0xa2;
    memcpy(ram+0x1fa,frame,sizeof frame);
    assert(theron_v1_scene_cold_bus_write(&bus,0xb026,0xce));
    assert(theron_v1_scene_cold_bus_write(&bus,0xb027,0xb7));
    cpu=(TheronV1ColdCpu){.pc=0xb025,.sp=0xf9,.p=3};
    assert(theron_v1_native_scene_jp_b025_step(&bus,&cpu,&cycles) && cpu.pc==0xb7ce);
    assert(jb775_step(&bus,&cpu,&cycles) && cpu.pc==0xaf88);
    assert(ram[0x1f6]==0xd0 && ram[0x1f7]==0xb7);
    cpu.pc=0xafe5;
    assert(jb775_step(&bus,&cpu,&cycles) && cpu.a==0);
    assert(jb775_step(&bus,&cpu,&cycles) && cpu.pc==0xb7d1 && cpu.sp==0xf7);
    assert(jb775_step(&bus,&cpu,&cycles) && cpu.pc==0xb7da);
    puts("PASS: qualified JP self-modified scene JSR");
    return 0;
}
