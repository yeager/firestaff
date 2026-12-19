#ifndef THERON_V1_STARTUP_AFTER_BAT_H
#define THERON_V1_STARTUP_AFTER_BAT_H
#include "theron_v1_system_irq1_dispatch.h"
#include "theron_v1_startup_display.h"
#include "theron_v1_scene_cold_host.h"

typedef struct {
    uint32_t tag;
    bool jp;
    char track02_md5[33];
    uint8_t code[0x3a];
    uint8_t scene_return, scene_next_call[3], scene_refresh_call[5], finish_clear[19], game_entry[16], game_target[16], game_tile[53];
} TheronV1StartupAfterBatSource;

typedef struct {
    uint16_t target;
    uint8_t bank,saved_mpr6;
} TheronV1StartupAfterBatCall;

typedef enum {
    THERON_AFTER_BAT_INVALID=-1,
    THERON_AFTER_BAT_STEP,
    THERON_AFTER_BAT_FAR_CALL
} TheronV1StartupAfterBatResult;

/* Authenticate the regional $41AC continuation and $45DD/$45E3 call. */
bool theron_v1_startup_after_bat_read(const uint8_t *,size_t,const char *,
    TheronV1StartupAfterBatSource *);

/* Execute one instruction after the BAT return. The caller owns the
 * mapped bus, CPU cycles and IRQ delivery between steps. Stops before
 * the next far JSR and returns its target. The caller executes the
 * trampoline and subsequent external work. */
TheronV1StartupAfterBatResult theron_v1_startup_after_bat_step(
    const TheronV1StartupAfterBatSource *,const Theron_V1_StartupDisplay *,
    TheronV1SystemIrq1Cpu *,const uint8_t mpr[8],
    const TheronV1HostCpuIrqBus *,TheronV1StartupAfterBatCall *);
/* Mapped, timed variant. The caller drains the returned CPU cycles and
 * samples IRQs before the next instruction. FAR_CALL leaves the JSR to
 * the far-entry owner and returns zero cycles. */
TheronV1StartupAfterBatResult theron_v1_startup_after_bat_timed_step(
    const TheronV1StartupAfterBatSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
/* Return from the startup scene wrapper at $418F. The next JSR remains
 * owned by the caller. Execute one RTS with the original nested frame. */
bool theron_v1_startup_scene_return_step(const TheronV1StartupAfterBatSource *,
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
/* Execute STZ and BSR after the startup play far return. */
bool theron_v1_startup_scene_refresh_step(const TheronV1StartupAfterBatSource *,
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_startup_finish_clear_step(const TheronV1StartupAfterBatSource *,
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_startup_finish_return_step(const TheronV1StartupAfterBatSource *,
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
bool theron_v1_startup_game_entry_step(const TheronV1StartupAfterBatSource *,
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
/* $4045 far target and its first tile helper. Stops before hardware calls. */
bool theron_v1_startup_game_target_step(const TheronV1StartupAfterBatSource *,
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *cycles);
#endif
