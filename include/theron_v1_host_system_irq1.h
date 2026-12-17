#ifndef THERON_V1_HOST_SYSTEM_IRQ1_H
#define THERON_V1_HOST_SYSTEM_IRQ1_H
#include "theron_v1_system_irq1_dispatch.h"

typedef enum {
    THERON_HOST_SYSIRQ_INVALID=-1,
    THERON_HOST_SYSIRQ_GAME,
    THERON_HOST_SYSIRQ_SYSTEM_CONTINUE,
    THERON_HOST_SYSIRQ_DEVICE_WORK,
    THERON_HOST_SYSIRQ_INTERRUPTED
} TheronV1HostSystemIrqResult;

/* At System Card $E870 after CPU IRQ entry, follow the direct game path
 * through its one live VDC status read, or stop at the System Card work
 * boundary. The mapped bus must share the reserved VDC. The caller owns
 * later IRQ work and RTI. Source mapping, code, and dispatch pointers must
 * remain stable during the fragment. The hardware callbacks own time.
 * INVALID is a preflight failure. INTERRUPTED means partial progress and
 * the caller must recover or discard the live state. */
TheronV1HostSystemIrqResult theron_v1_host_system_irq1_dispatch(
    const TheronV1SystemIrq1Source *,TheronV1SceneHostIrq *,
    TheronV1SystemIrq1Cpu *,TheronV1HostVdcBus *,
    const TheronV1HostCpuIrqBus *,TheronV1SceneLiveIrq *,
    TheronV1SceneClock *,Theron_V1_CddaSequence *,
    TheronV1SceneSpriteIrq *,TheronV1SceneJoypadIrq *,
    const TheronV1SceneLiveDisplay *,uint8_t *status,
    TheronV1SceneLiveIrqResult *route);
#endif
