#ifndef THERON_V1_SYSCARD_BM_READ_EMPTY_H
#define THERON_V1_SYSCARD_BM_READ_EMPTY_H
#include "theron_v1_scene_cold_service.h"
#include "theron_v1_host_audio_clock_bridge.h"
#include "theron_v1_scene_host_irq.h"

typedef struct {
    TheronV1SceneColdMappedBus *bus;
    uint8_t sp, phase;
    uint16_t return_address;
    bool signature_unwind,read_result,deleting,write_result;
} TheronV1BmReadEmpty;

typedef enum {
    THERON_BM_READ_ERROR=-1,
    THERON_BM_READ_UNSUPPORTED,
    THERON_BM_READ_HIGH,
    THERON_BM_READ_LOW,
    THERON_BM_READ_RETURNED
} TheronV1BmReadResult;

/* Live source prefix from $E04E/$E054 through $FC77 SEI. Initialize
 * with begin, then execute one instruction per step. The caller owns IRQ
 * sampling, acceptance and restoration, including the delayed SEI sample.
 * The clock and speed callback remain borrowed. A frame retains its pending
 * time; acknowledge the frame and step again before sampling another IRQ.
 * If an interrupt changes CPU speed, update the prefix speed to the live
 * value before resuming. The source interrupt owner must restore the CPU
 * and mapping before the next step. */
typedef struct {
    TheronV1ColdCpu initial;
    uint8_t mpr[8];
    uint64_t remaining_master;
    TheronV1SceneColdMappedBus *bus;
    uint16_t pc, startup_target;
    TheronV1CpuClockSpeed speed;
    bool bound,deleting,draining,faulted,ready;
} TheronV1BmPrefix;
typedef enum {
    THERON_BM_PREFIX_ERROR=-1,
    THERON_BM_PREFIX_STEP,
    THERON_BM_PREFIX_FRAME,
    THERON_BM_PREFIX_IRQ,
    THERON_BM_PREFIX_READY
} TheronV1BmPrefixResult;
bool theron_v1_syscard_bm_prefix_begin(TheronV1BmPrefix *,
    TheronV1SceneColdMappedBus *,const TheronV1ColdCpu *,bool deleting,
    TheronV1CpuClockSpeed);
TheronV1BmPrefixResult theron_v1_syscard_bm_prefix_step(TheronV1BmPrefix *,
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,TheronV1HostAudioClockBridge *,
    TheronColdServiceSpeed,void *,TheronV1CpuIrqSample,uint64_t budget);
/* Start the same source prefix for a pending startup BM_FILES/BM_FREE.
 * The cold host must own the live external call frame. */
bool theron_v1_syscard_bm_startup_prefix_begin(TheronV1BmPrefix *,
    TheronV1SceneColdHost *,TheronV1CpuClockSpeed);
/* Continue the empty-directory startup service from the live $FC78 state. */
TheronColdServiceResult theron_v1_cold_service_after_prefix(
    TheronV1ColdService *,TheronV1SceneColdHost *,const TheronV1BmPrefix *,
    TheronColdServiceSpeed,void *);
/* At READY, continue the formatted-empty service without replaying the
 * prefix. The caller retains the live CPU, clock and mapped bus. */
TheronV1BmReadResult theron_v1_syscard_bm_after_prefix(
    TheronV1BmReadEmpty *,const TheronV1BmPrefix *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,TheronColdServiceSpeed,void *);

/* Only the stage-two $E04E call with a formatted empty directory is
 * admitted. The caller owns speed, elapsed time, IRQ arbitration and
 * the bus. Initialize state to zero. Unsupported preflight has no effects.
 * An I/O error after preflight can leave partial effects. */
TheronV1BmReadResult theron_v1_syscard_bm_read_empty_begin(
    TheronV1BmReadEmpty *,TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,
    TheronColdServiceSpeed,void *);
/* The same empty-directory result for the stage-two $E054 call.
 * The state and poll interface are shared with BM_READ. */
TheronV1BmReadResult theron_v1_syscard_bm_delete_empty_begin(
    TheronV1BmReadEmpty *,TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,
    TheronColdServiceSpeed,void *);
/* One VDC status read per poll. RETURNED has performed the BIOS RTS
 * to $4166; pass the resulting CPU to the stage-two entry continuation.
 * The caller advances time between polls. */
TheronV1BmReadResult theron_v1_syscard_bm_read_empty_poll(
    TheronV1BmReadEmpty *,TheronV1ColdCpu *);
#endif
