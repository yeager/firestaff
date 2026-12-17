#include "theron_v1_native_reset.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    uint8_t main_ram[8192], backup[2048], mpr[8];
    uint8_t *cd=malloc(262144);
    assert(cd);
    memset(main_ram,0x55,sizeof main_ram);
    memset(backup,0x66,sizeof backup);
    memset(mpr,0x33,sizeof mpr);
    TheronV1SceneColdBusStorage storage={main_ram,sizeof main_ram,cd,262144,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    TheronV1SceneColdMappedBus bus={0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1ColdCpu cpu={0x1234,0x11,0x22,0x77,0x08,0x44};
    TheronV1NativeReset reset={0};
    assert(theron_v1_native_reset_bind(&reset,&bus,&cpu));
    assert(cpu.pc==0xe0f3 && bus.mpr[7]==0 && bus.mpr[0]==0x33);
    assert(main_ram[0x1ff]==0x55);
    unsigned total=0,steps=0,speed_events=0;
    for (;;) {
        unsigned cycles=0;
        bool speed=false;
        TheronV1NativeResetResult result=theron_v1_native_reset_step(&reset,&cycles,&speed);
        if (result==THERON_NATIVE_RESET_BOUNDARY) { assert(!cycles && !speed); break; }
        assert(result==THERON_NATIVE_RESET_STEP && cycles && ++steps<64);
        total+=cycles;
        if (speed) { assert(cpu.pc==0xe0f5 && cycles==3); speed_events++; }
    }
    const uint8_t expected[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x01,0x00};
    assert(!memcmp(bus.mpr,expected,sizeof expected));
    assert(cpu.pc==0xcb22 && cpu.a==1 && cpu.x==0xff && cpu.y==0x77);
    assert(cpu.sp==0xfd && (cpu.p&0x0c)==4 && speed_events==1);
    assert(main_ram[0x1ff]==0xe1 && main_ram[0x1fe]==0x08);

    for (unsigned i=0;i<0x100;i++) assert(main_ram[i]==0);
    for (unsigned i=0x200;i<0x2000;i++) assert(main_ram[i]==0);
    assert(backup[0]==0x66 && total>0);
    cpu.pc=0xdead;
    unsigned cycles; bool speed;
    assert(theron_v1_native_reset_step(&reset,&cycles,&speed)==THERON_NATIVE_RESET_FAULT);
    free(cd);
    return 0;
}
