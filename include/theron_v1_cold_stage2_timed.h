#ifndef THERON_V1_COLD_STAGE2_TIMED_H
#define THERON_V1_COLD_STAGE2_TIMED_H
#include "theron_v1_cold_stage2_dispatch.h"
#include "theron_v1_host_audio_clock_bridge.h"
#include "theron_v1_syscard_bm_read_empty.h"
#include "theron_v1_scene_cold_service.h"

/* Exclusive, borrowed CPU/bus and clock owners at the live $4002 entry.
 * Do not run the alternate $40FA controller concurrently. Callbacks must not
 * mutate the CPU, reenter this owner or advance either clock. */
typedef struct {
    TheronV1SceneColdHost *host;
    TheronV1HostAudioClockBridge *audio;
    uint64_t pending_master;
    TheronV1BmReadEmpty bm_read;
    TheronV1ColdCpu bm_entry;
    bool bm_active;
    bool cd_exec_active, cd_exec_read_wait, cd_exec_handoff;
    unsigned cd_prefix_phase;
    bool colors_wait_active, colors_wait_complete, startup_call_active, startup_service_active;
    TheronV1ColdService startup_service;
    bool bound,busy,faulted,service_wait;
} TheronV1ColdStage2Timed;

typedef enum {
    THERON_STAGE2_TIMED_INVALID=-1,
    THERON_STAGE2_TIMED_FAILED=-2,
    THERON_STAGE2_TIMED_BLOCKED=-3,
    THERON_STAGE2_TIMED_BACKPRESSURE=-4,
    THERON_STAGE2_TIMED_OVERFLOW=-5,
    THERON_STAGE2_TIMED_UNSUPPORTED=-6,
    THERON_STAGE2_TIMED_READY=0,
    THERON_STAGE2_TIMED_STEP,
    THERON_STAGE2_TIMED_SERVICE,
    THERON_STAGE2_TIMED_FRAME,
    THERON_STAGE2_TIMED_WAIT,
    THERON_STAGE2_TIMED_HANDOFF,
    THERON_STAGE2_TIMED_CD_HARDWARE
} TheronV1ColdStage2TimedResult;

bool theron_v1_cold_stage2_timed_bind(TheronV1ColdStage2Timed *,
    TheronV1SceneColdHost *,TheronV1HostAudioClockBridge *);
/* Preflight a conservative source instruction bound before any bus access.
 * On FRAME the instruction may have committed; drain after next_frame before
 * stepping again. The caller supplies speed and arbitrates interrupts between
 * instructions. No external service duration is inferred. */
TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_step(
    TheronV1ColdStage2Timed *,TheronV1CpuClockSpeed,uint64_t boundary_budget);
TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_drain(
    TheronV1ColdStage2Timed *,uint64_t boundary_budget);
bool theron_v1_cold_stage2_timed_next_frame(TheronV1ColdStage2Timed *);
/* The external service owns its duration. Advance only the supplied elapsed
 * ticks, returning consumed ticks even on a frame or failure. The caller
 * retains any remainder across frame boundaries. */
TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_service_advance(
    TheronV1ColdStage2Timed *,uint64_t ticks,uint64_t boundary_budget,uint64_t *consumed);
/* Run only the bounded formatted-empty $E04E case. Speed transitions
 * are owned by the supplied callback. WAIT leaves the CPU in the BIOS
 * VDC wait. Advance caller-owned elapsed ticks separately and poll once
 * per desired status read. READY after poll means the validated $4166
 * return has been applied. The subsequent $4172 delete remains external.
 * Unsupported begin leaves the pending service untouched. */
TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_bm_read_begin(
    TheronV1ColdStage2Timed *,TheronColdServiceSpeed,void *);
TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_bm_read_advance(
    TheronV1ColdStage2Timed *,uint64_t ticks,uint64_t boundary_budget,uint64_t *consumed);
TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_bm_read_poll(
    TheronV1ColdStage2Timed *);
/* The empty $E054 delete uses the same wait and clock ownership.
 * READY after poll validates the $4175 return. */
TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_bm_delete_begin(
    TheronV1ColdStage2Timed *,TheronColdServiceSpeed,void *);
TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_bm_delete_advance(
    TheronV1ColdStage2Timed *,uint64_t ticks,uint64_t boundary_budget,uint64_t *consumed);
TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_bm_delete_poll(
    TheronV1ColdStage2Timed *);
/* Start/poll the bounded cold System Card service reached by the persistent
 * startup host. Advance its elapsed hardware time using service_advance.
 * The caller owns speed changes, VDC status and elapsed time. */
TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_startup_service_begin(
    TheronV1ColdStage2Timed *,TheronColdServiceSpeed,void *);
TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_startup_service_poll(
    TheronV1ColdStage2Timed *);
/* Resume from a real external $E04E or $E054 return when the bounded
 * empty-directory owner does not apply. */
bool theron_v1_cold_stage2_timed_resume(TheronV1ColdStage2Timed *,
    const TheronV1ColdCpu *returned);
/* Step the live startup BM wait with source instruction timing. READY
 * means the RTS completed and its clock drained. previous_p receives the
 * preceding P of each committed instruction for delayed IRQ sampling.
 * FRAME requires next_frame then another call. Start with startup_service_begin.
 * The caller owns IRQ arbitration after READY. */
TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_startup_wait_step(
    TheronV1ColdStage2Timed *,TheronV1CpuClockSpeed,uint64_t budget,uint8_t *previous_p);
/* Resume after external CD_READ or a returning CD_EXEC has applied
 * its actual effects and elapsed time. */
bool theron_v1_cold_stage2_timed_cd_resume(TheronV1ColdStage2Timed *,
    const TheronV1ColdCpu *returned);
/* Execute the source-owned $E00F prefix and return path at the pending
 * CD_EXEC service. SERVICE stops at nested $EC05 CD_READ. UNSUPPORTED
 * leaves $E0F3 unexecuted. HANDOFF means the loaded $4000 entry is ready.
 * Drain and acknowledge frames before retrying after FRAME. */
TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_cd_exec_step(
    TheronV1ColdStage2Timed *,TheronV1CpuClockSpeed,uint64_t boundary_budget);
/* Apply the independently completed nested CD_READ RTS to $EBF8. */
bool theron_v1_cold_stage2_timed_cd_exec_read_resume(
    TheronV1ColdStage2Timed *,const TheronV1ColdCpu *returned);
/* Execute one live System Card $E07B wait instruction on the shared clock.
 * READY denotes the validated return to the regional initializer. */
TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_colors_wait_step(
    TheronV1ColdStage2Timed *,TheronV1CpuClockSpeed,uint64_t boundary_budget);
/* Resume after the actual System Card $E07B wait has returned. */
bool theron_v1_cold_stage2_timed_colors_resume(
    TheronV1ColdStage2Timed *,const TheronV1ColdCpu *returned);
/* Continue a source-initialized CD_READ at $F104 through command
 * selection, handshake, input and completion. Earlier BIOS initialization
 * remains caller owned and must have executed on the live CPU and clock.
 * CD_HARDWARE leaves an unsupported error or further-read path pending.
 * READY denotes a validated return after clock drain. Drain and acknowledge
 * frames before retrying after FRAME. */
TheronV1ColdStage2TimedResult theron_v1_cold_stage2_timed_cd_prefix_step(
    TheronV1ColdStage2Timed *,TheronV1CpuClockSpeed,uint64_t boundary_budget);
#endif
