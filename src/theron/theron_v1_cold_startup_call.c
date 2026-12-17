#include "theron_v1_cold_startup_call.h"

bool theron_v1_cold_startup_call_bind(TheronV1SceneColdHost *host,
    TheronV1SceneColdMappedBus *bus,const TheronV1ColdCpu *cpu)
{
    uint8_t lo,hi;
    unsigned cycles;
    if (!host || !bus || !bus->bound || !cpu || cpu->pc!=0x42d1 ||
        (cpu->p&0x28u) ||
        !theron_v1_scene_cold_bus_read(bus,
            (uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&lo) ||
        !theron_v1_scene_cold_bus_read(bus,
            (uint16_t)(0x2100u|(uint8_t)(cpu->sp+2u)),&hi) || lo!=0x20 || hi!=0x41)
        return false;
    TheronV1SceneColdHost h={.bus=*bus,.cpu=*cpu,.bound=true};
    if (!theron_v1_scene_cold_host_cycles(&h,&cycles) || !cycles) return false;
    *host=h;
    return true;
}
