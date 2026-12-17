#ifndef THERON_V1_STARTUP_AFTER_BAT_H
#define THERON_V1_STARTUP_AFTER_BAT_H
#include "theron_v1_system_irq1_dispatch.h"
#include "theron_v1_startup_display.h"

typedef struct {
    uint32_t tag;
    bool jp;
    char track02_md5[33];
    uint8_t code[0x3a];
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
#endif
