#ifndef THERON_V1_SCENE_COLD_HOST_H
#define THERON_V1_SCENE_COLD_HOST_H

#include "theron_v1_scene_cold_mapped_bus.h"

/* Architectural state at an instruction boundary. This bounded executor does
 * not own CPU clocks, IRQ arbitration or System Card execution. */
typedef struct {
    uint16_t pc;
    uint8_t a, x, y, p, sp;
} TheronV1ColdCpu;

typedef struct {
    TheronV1SceneColdMappedBus bus;
    TheronV1ColdCpu cpu;
    uint16_t external_target, external_resume;
    uint8_t external_sp;
    bool bound, waiting;
} TheronV1SceneColdHost;

typedef enum {
    THERON_COLD_HOST_INVALID=-1,
    THERON_COLD_HOST_STEP,
    THERON_COLD_HOST_EXTERNAL,
    THERON_COLD_HOST_BOUNDARY
} TheronV1ColdHostResult;

/* Bind an already populated cold bus and explicit CPU state at $40FA.
 * The bus mapping is copied; backing storage remains caller owned. */
bool theron_v1_scene_cold_host_bind(TheronV1SceneColdHost *host,
    const TheronV1SceneColdMappedBus *bus, const TheronV1ColdCpu *cpu);

/* Execute one source-checked instruction in the bounded startup path.
 * EXTERNAL means a JSR has pushed its return address and entered System
 * Card code. BOUNDARY leaves $4125, $42EE or $41AB unexecuted.
 * TII performs ordered live copies. No cycle or IRQ timing is modeled. */
TheronV1ColdHostResult theron_v1_scene_cold_host_step(TheronV1SceneColdHost *host);

/* Inspect the next source-checked instruction without effects. A zero
 * cycle count indicates an existing external or boundary handoff. */
bool theron_v1_scene_cold_host_cycles(TheronV1SceneColdHost *host,
    unsigned *cycles);

/* Optional instruction-level clock handoff. The callback runs once after
 * a successful instruction, including the JSR that enters an external
 * service. It receives base HuC6280 CPU cycles. Bus stalls, subcycle
 * ordering and IRQ arbitration remain caller owned. Repeated EXTERNAL,
 * BOUNDARY and INVALID results do not advance the clock. */
typedef void (*TheronV1ColdAdvance)(void *context, unsigned cpu_cycles);
TheronV1ColdHostResult theron_v1_scene_cold_host_step_timed(
    TheronV1SceneColdHost *host, TheronV1ColdAdvance advance, void *context);

/* Accept the actual state after the external service has returned by RTS.
 * Its bus effects and MPR changes must already be applied to host->bus.
 * The saved return address and restored SP are checked. No BIOS is simulated. */
bool theron_v1_scene_cold_host_resume(TheronV1SceneColdHost *host,
    const TheronV1ColdCpu *returned);
#endif
