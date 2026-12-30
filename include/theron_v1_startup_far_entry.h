#ifndef THERON_V1_STARTUP_FAR_ENTRY_H
#define THERON_V1_STARTUP_FAR_ENTRY_H
#include "theron_v1_system_irq1_dispatch.h"
#include "theron_v1_scene_cold_host.h"

typedef struct {
    uint16_t wrapper_pc; /* zero selects the canonical regional wrapper */
    uint32_t tag;
    bool jp;
    uint8_t command_call[2][5],command_target[2][8],selected_c7_child_call[5],selected_c7_child_target[8],selected_zero_call[5],selected_zero_target[8],selected_next_call[5],selected_next_target[8],slot_call[5],slot_target[8],reference_call[5],reference_target[8],call[5],bat_call[5],scene_call[5],play_call[5],finish_call[5],game_call[5],sprite_call[5],sprite_child_call[2][5],nested_call[2][5],scene_nested_call[2][5],wrapper[0x4d],deep_call[5],target_call[3][5],object_call[3][5],object_tail_call[5],object_lookup_call[5],object_cf57_call[5],object_5d50_call[5],selected_next_resume[15],selected_next_mapper[8],selected_direct_call[5],selected_direct_target[8];
} TheronV1StartupFarSource;

/* Zero initialize per invocation. The bus must observe the supplied MPRs
 * and writable trampoline operand. */
typedef struct {
    uint16_t next_pc, caller;
    uint8_t saved_mpr6;
    bool active;
} TheronV1StartupFarEntry;
typedef enum {
    THERON_START_FAR_INVALID=-1,
    THERON_START_FAR_STEP,
    THERON_START_FAR_CALLEE
} TheronV1StartupFarResult;

/* Bind only the loaded target's two post-bounds calls to their live,
 * source-qualified regional wrapper and matching saved frame. */
bool theron_v1_startup_far_loaded_bind(TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *,bool jp,TheronV1StartupFarSource *);
bool theron_v1_startup_far_source_read(const uint8_t *,size_t,const char *,
    TheronV1StartupFarSource *);
/* One source instruction at a time, beginning at $41A7 (BAT), $4159 (scene tables), or
 * $41DE/$41E1 (table clear). The
 * caller owns CPU timing and IRQs between calls. On CALLEE the JSR has
 * pushed its live return address and MPR6 selects the target. Decimal
 * and transfer-mode arithmetic are outside this bounded route. */
/* Base CPU cycles for the next source instruction, or zero outside the
 * supported entry. Call before stepping to budget clocks and IRQ sampling. */
unsigned theron_v1_startup_far_entry_cycles(uint16_t pc,bool jp);
/* Conditional branch timing depends on the live status register. */
unsigned theron_v1_startup_far_entry_cycles_p(uint16_t pc,bool jp,uint8_t p);
TheronV1StartupFarResult theron_v1_startup_far_entry_step(
    const TheronV1StartupFarSource *,TheronV1StartupFarEntry *,
    TheronV1SystemIrq1Cpu *,uint8_t mpr[8],const TheronV1HostCpuIrqBus *);
#endif
