#ifndef THERON_V1_SYSTEM_IRQ1_DISPATCH_H
#define THERON_V1_SYSTEM_IRQ1_DISPATCH_H
#include "theron_v1_host_cpu_irq.h"
#include "theron_v1_host_vdc_bus.h"
#include <stddef.h>

/* native_bios selects the source-projected System Card prefix. It is
 * enabled only by the native host handoff after source authentication.
 * The default source reader retains mapped-ROM verification. */
typedef struct { bool ready,jp,native_bios; } TheronV1SystemIrq1Source;
typedef struct { TheronV1HostCpuIrq core; uint8_t a,x,y; } TheronV1SystemIrq1Cpu;
typedef enum {
    THERON_SYSTEM_IRQ1_INVALID=-1,
    THERON_SYSTEM_IRQ1_WORK,
    THERON_SYSTEM_IRQ1_OTHER_VECTOR,
    THERON_SYSTEM_IRQ1_CONTINUE,
    THERON_SYSTEM_IRQ1_DEVICE_WORK,
    THERON_SYSTEM_IRQ1_GAME_DISPATCHED,
    THERON_SYSTEM_IRQ1_GAME_STATUS
} TheronV1SystemIrq1Route;

/* Authenticate the regional game IRQ prologue from original Track 02. */
bool theron_v1_system_irq1_source_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SystemIrq1Source *out);

/* At $E870, project BBS1 and the normal PHA/PHX/PHY prefix. Stops at
 * $E86D (alternate vector) or $E876 (system work). The caller executes
 * system work before calling the dispatch continuation. Stack and mapping
 * must remain stable during each bounded fragment. */
TheronV1SystemIrq1Route theron_v1_system_irq1_enter(
    const TheronV1SystemIrq1Source *,const TheronV1SceneHostIrq *,
    TheronV1SystemIrq1Cpu *,const TheronV1HostCpuIrqBus *);

/* At $E86D after the $E870 BBS1 branch, follow the live $2202
 * pointer and execute the authenticated game PHA/PHY/PHX. No System Card
 * register pushes or BSR occur on this path. Stop before VDC status read. */
TheronV1SystemIrq1Route theron_v1_system_irq1_direct(
    const TheronV1SystemIrq1Source *,const TheronV1SceneHostIrq *,
    TheronV1SystemIrq1Cpu *,const TheronV1HostCpuIrqBus *);

/* At the game status LDA after its register pushes, read the mapped
 * VDC once, execute AND/BEQ, and dispatch the captured status. The
 * adapter and cpu_bus must be the same bound live bus. The caller owns
 * later IRQ work and handles the returned live route. No second status
 * read occurs. The CPU stops at the branch target or the register pulls. */
TheronV1SystemIrq1Route theron_v1_system_irq1_game_status(
    const TheronV1SystemIrq1Source *,TheronV1SceneHostIrq *,
    TheronV1SystemIrq1Cpu *,TheronV1HostVdcBus *,
    const TheronV1HostCpuIrqBus *cpu_bus,TheronV1SceneLiveIrq *,
    TheronV1SceneClock *,Theron_V1_CddaSequence *,TheronV1SceneSpriteIrq *,
    TheronV1SceneJoypadIrq *,uint8_t zp08,const TheronV1SceneLiveDisplay *,
    uint8_t *status,TheronV1SceneLiveIrqResult *route);

/* At $E876, execute LDA $0000 / STA $F6 / BBR5 $F6. The bus
 * read is live and may have device side effects. A clear bit reaches
 * $E8B9; a set bit reaches $E87E for further system work. The caller
 * owns the actual mapping and all subsequent device operations. */
TheronV1SystemIrq1Route theron_v1_system_irq1_work_prefix(
    const TheronV1SystemIrq1Source *,const TheronV1SceneHostIrq *,
    TheronV1SystemIrq1Cpu *,const TheronV1HostCpuIrqBus *);

/* At $E8B4 after real system work, project BBR4 and, when selected,
 * BSR/JMP ($2208) plus game PHA/PHY/PHX. The mapped pointer and code
 * must match the authenticated regional game entry. Stops before the
 * VDC status read; the host IRQ reservation remains active. */
TheronV1SystemIrq1Route theron_v1_system_irq1_dispatch(
    const TheronV1SystemIrq1Source *,const TheronV1SceneHostIrq *,
    TheronV1SystemIrq1Cpu *,const TheronV1HostCpuIrqBus *);
#endif
