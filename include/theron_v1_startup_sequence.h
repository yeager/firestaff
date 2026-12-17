#ifndef THERON_V1_STARTUP_SEQUENCE_H
#define THERON_V1_STARTUP_SEQUENCE_H
#include "theron_v1_startup_far_entry.h"
#include "theron_v1_startup_clear.h"
#include "theron_v1_startup_mapper.h"
#include "theron_v1_startup_palette_entry.h"
#include "theron_v1_startup_wait.h"
#include "theron_v1_startup_palette_next.h"
#include "theron_v1_startup_finish.h"
#include "theron_v1_startup_far_return.h"

typedef struct {
    TheronV1StartupFarSource far;
    TheronV1StartupClearSource clear;
    TheronV1StartupMapperSource mapper;
    TheronV1StartupPaletteEntrySource palette;
    TheronV1StartupWaitSource wait;
    TheronV1StartupPaletteNextSource palette_next;
    TheronV1StartupFinishSource finish;
    bool ready;
} TheronV1StartupSequenceSource;

typedef struct {
    unsigned phase;
    uint8_t saved_mpr6;
    bool started;
    TheronV1StartupFarEntry far;
    TheronV1StartupClear clear;
    TheronV1StartupMapper mapper;
    TheronV1StartupPaletteEntry palette;
    TheronV1StartupWait wait;
    TheronV1StartupPaletteNext palette_next;
    TheronV1StartupFinish finish;
} TheronV1StartupSequence;

typedef enum {
    THERON_SEQUENCE_INVALID=-1,
    THERON_SEQUENCE_STEP,
    THERON_SEQUENCE_TIMED_STEP,
    THERON_SEQUENCE_VDC_IRQ,
    THERON_SEQUENCE_OTHER_IRQ,
    THERON_SEQUENCE_RETURN
} TheronV1StartupSequenceResult;

bool theron_v1_startup_sequence_read(const uint8_t *,size_t,const char *,
    TheronV1StartupSequenceSource *);
/* Begin with zeroed state at the regional far JSR. The caller owns the
 * mapped bus, CPU cycles and IRQ delivery between steps. TIMED_STEP and
 * IRQ results have already advanced hardware for the CMP/BEQ instruction.
 * On IRQ, the caller executes interrupt entry and return before resuming.
 * RETURN stops after the far wrapper restores the caller mapping ($41E3/$41E6). This sequence does not initialize the machine. */
TheronV1StartupSequenceResult theron_v1_startup_sequence_step(
    const TheronV1StartupSequenceSource *,TheronV1StartupSequence *,
    TheronV1SystemIrq1Cpu *,uint8_t mpr[8],const TheronV1HostCpuIrqBus *,
    const TheronV1SceneClock *,TheronV1VdcDisplayClock *,TheronV1SceneHostIrq *,
    const TheronV1SceneWaitHardware *,uint16_t *vector);
#endif
