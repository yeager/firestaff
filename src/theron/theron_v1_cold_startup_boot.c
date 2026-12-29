#include "theron_v1_cold_startup_boot.h"
#include "theron_v1_lift_startup.h"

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
    unsigned n=0;
    TheronV1ColdHostResult r;
    if (theron_v1_lift_startup_matches(&host)) {
        /* The stage-two owner advances its clock after this single
         * instruction and can arbitrate IRQs before the next call. */
        r=theron_v1_lift_startup_step(&host,&n);
    } else {
        /* Other regional code and all remaining PCs retain the qualified
         * cold owner. A changed source never enters the generated block. */
        if (!theron_v1_scene_cold_host_cycles(&host,&n) || !n)
            return THERON_COLD_HOST_INVALID;
        r=theron_v1_scene_cold_host_step(&host);
    }
    if (r!=THERON_COLD_HOST_STEP) return THERON_COLD_HOST_INVALID;
    *bus=host.bus; *cpu=host.cpu; *cycles=n;
    return THERON_COLD_HOST_STEP;
}
