#ifndef THERON_V1_NATIVE_GAME_RAM_IRQ_H
#define THERON_V1_NATIVE_GAME_RAM_IRQ_H
#include "theron_v1_scene_cold_host.h"

typedef struct { bool ready,jp; } TheronV1GameRamIrqSource;
typedef struct {
    TheronV1GameRamIrqSource source;
    uint8_t call_sp;
    bool active,waiting;
} TheronV1GameRamIrq;
typedef enum {
    THERON_GAME_RAM_IRQ_INVALID=-1,
    THERON_GAME_RAM_IRQ_STEP=0,
    THERON_GAME_RAM_IRQ_CALL,
    THERON_GAME_RAM_IRQ_RETURN
} TheronV1GameRamIrqResult;
/* Authenticate the RAM IRQ entry from the complete original Track 02. */
bool theron_v1_native_game_ram_irq_source(const uint8_t *,size_t,const char *,
    TheronV1GameRamIrqSource *);
/* IRQ1 hardware and System Card dispatch have already pushed their live
 * frames. Borrow the CPU and bus until RETURN. */
bool theron_v1_native_game_ram_irq_begin(TheronV1GameRamIrq *,
    const TheronV1GameRamIrqSource *,TheronV1SceneColdHost *);
/* One instruction, with CPU cycles for the caller's live clock. CALL has
 * committed JSR $4943. Execute the callee on the same CPU/bus/clock, then
 * resume at $3B47 with the original stack depth and MPR2=$82. RETURN has
 * committed RTI; the caller must drain its cycles before checking restoration. */
TheronV1GameRamIrqResult theron_v1_native_game_ram_irq_step(
    TheronV1GameRamIrq *,TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
#endif
