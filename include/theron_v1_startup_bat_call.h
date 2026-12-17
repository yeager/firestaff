#ifndef THERON_V1_STARTUP_BAT_CALL_H
#define THERON_V1_STARTUP_BAT_CALL_H

#include "theron_v1_startup_bat_wait.h"
#include "theron_v1_host_cpu_irq.h"

typedef struct {
    uint32_t tag;
    bool jp;
    char track02_md5[33];
    uint8_t code[0xa1]; /* $D868..$D908 or $D8A3..$D943 */
} TheronV1StartupBatCallSource;

typedef struct {
    uint16_t target;
    uint8_t bank, saved_mpr6;
} TheronV1StartupBatCall;

/* Authenticate the regional $41A7 descriptor, far wrapper and BAT body. */
bool theron_v1_startup_bat_call_read(const uint8_t *,size_t,const char *,
    TheronV1StartupBatCallSource *);

/* At $41A7, inspect the live instruction and descriptor. This resolves
 * the call only. The caller executes the JSR and $45DD/$45E3 wrapper,
 * including its stack, mapping, IRQ and timing effects. */
bool theron_v1_startup_bat_call_resolve(const TheronV1StartupBatCallSource *,
    uint16_t pc,const uint8_t mpr[8],const TheronV1HostCpuIrqBus *,
    TheronV1StartupBatCall *);

/* At the actual mapped BAT callee, verify its code and table against
 * retained source before applying the existing bounded VDC draw and
 * entering the first wait. The caller owns the source loop's CPU/IRQ
 * execution and must account for intervening writes before this bulk
 * projection. The bus and VDC must refer to the same live machine. */
bool theron_v1_startup_bat_call_enter(const TheronV1StartupBatCallSource *,
    const TheronV1StartupBatCall *,uint16_t pc,const uint8_t mpr[8],
    const TheronV1HostCpuIrqBus *,Theron_V1_StartupDisplay *,
    const TheronV1SceneAssets *,Theron_V1_VdcDevice *,
    TheronV1StartupBatWait *,const TheronV1SceneVblankWaitSource *,bool *irq_enabled);

/* Resume the first wait and project the source SEI, DMA register setup
 * and CLI. On DONE the second wait must be entered with IRQs enabled.
 * DMA cycles and intervening interrupt delivery remain caller-owned. */
TheronV1SceneVblankWaitResult theron_v1_startup_bat_call_after_wait(
    TheronV1StartupBatWait *,Theron_V1_StartupDisplay *,
    const TheronV1SceneVblankWaitSource *,const TheronV1SceneClock *,bool *,
    const TheronV1SceneAssets *,Theron_V1_VdcDevice *);
#endif
