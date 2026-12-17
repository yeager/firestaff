#ifndef THERON_V1_NATIVE_GAME_ABI_POWER_H
#define THERON_V1_NATIVE_GAME_ABI_POWER_H
#include "theron_v1_native_game_abi.h"
#include "theron_v1_native_power_on.h"

/* Enter at a newly rebased game epoch. The caller supplies the verified
 * horizontal master-tick phase and IRQ disable mask for that epoch.
 * The VDC scan counter is taken from the paired regional $4002 captures.
 * Requires a fresh power owner with idle devices and no elapsed time.
 * No firmware execution or time before $4002 is represented.
 * Suppress scanout until the game's $4511 clear. The power owner and
 * validity storage must remain alive through stage-two execution.
 * Failure after initialization starts requires discarding the machine. */
bool theron_v1_native_game_abi_power_init(TheronV1NativePowerOn *,
    TheronV1ColdMemoryValidity *,const Theron_V1_BootProfile *,
    uint16_t verified_horizontal_phase,uint8_t verified_irq_disable_mask);
#endif
