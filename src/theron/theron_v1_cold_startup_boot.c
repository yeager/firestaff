#include "theron_v1_cold_startup_boot.h"

TheronV1ColdHostResult theron_v1_cold_startup_boot_step(
    TheronV1SceneColdMappedBus *bus,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!bus || !bus->bound || !cpu || !cycles) return THERON_COLD_HOST_INVALID;
    if (cpu->pc==0x42d1) {
        uint8_t lo,hi;
        if (!theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|(uint8_t)(cpu->sp+2u)),&hi) ||
            lo!=0x20 || hi!=0x41) return THERON_COLD_HOST_INVALID;
        *cycles=0; return THERON_COLD_HOST_BOUNDARY;
    }
    if (cpu->pc<0x40fa || cpu->pc>0x411e) return THERON_COLD_HOST_INVALID;
    TheronV1SceneColdHost host={.bus=*bus,.cpu=*cpu,.bound=true};
    unsigned n;
    if (!theron_v1_scene_cold_host_cycles(&host,&n) || !n)
        return THERON_COLD_HOST_INVALID;
    TheronV1ColdHostResult r=theron_v1_scene_cold_host_step(&host);
    if (r!=THERON_COLD_HOST_STEP) return THERON_COLD_HOST_INVALID;
    *bus=host.bus; *cpu=host.cpu; *cycles=n;
    return THERON_COLD_HOST_STEP;
}
