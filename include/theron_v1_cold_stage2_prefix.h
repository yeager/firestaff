#ifndef THERON_V1_COLD_STAGE2_PREFIX_H
#define THERON_V1_COLD_STAGE2_PREFIX_H
#include "theron_v1_scene_cold_host.h"

typedef enum {
    THERON_STAGE2_PREFIX_INVALID=-1,
    THERON_STAGE2_PREFIX_STEP,
    THERON_STAGE2_PREFIX_BOUNDARY
} TheronStage2PrefixResult;

/* Execute one verified instruction at $4002, $4009 or $4010.
 * $4011 is the unexecuted JSR $E02D boundary. The caller owns the
 * incoming CPU, bus, instruction clock and interrupt arbitration.
 * On success cycles receives the base HuC6280 instruction cycles.
 * TII is ordered, including overlapping source/destination and the
 * mapped stack saves. No BIOS is required or executed. */
TheronStage2PrefixResult theron_v1_cold_stage2_prefix_step(
    TheronV1SceneColdMappedBus *bus, TheronV1ColdCpu *cpu, unsigned *cycles);
#endif
