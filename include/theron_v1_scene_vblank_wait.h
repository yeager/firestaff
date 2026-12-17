#ifndef THERON_V1_SCENE_VBLANK_WAIT_H
#define THERON_V1_SCENE_VBLANK_WAIT_H
#include "theron_v1_scene_clock_source.h"
#include "theron_v1_vdc_display_clock.h"
#include "theron_v1_scene_host_irq.h"
#include <stddef.h>

typedef struct { bool ready,jp; } TheronV1SceneVblankWaitSource;
bool theron_v1_scene_vblank_wait_source_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneVblankWaitSource *out);

typedef struct {
    uint8_t phase,first,last;
    bool saved_irq_enabled;
} TheronV1SceneVblankWait;
typedef enum {
    THERON_VBLANK_WAIT_INVALID=-1,
    THERON_VBLANK_WAIT_SAMPLE,
    THERON_VBLANK_WAIT_PENDING,
    THERON_VBLANK_WAIT_DONE
} TheronV1SceneVblankWaitResult;

/* At $4526 / $452C, PHP and CLI. Sample the timer separately because an
 * IRQ may occur after CLI and before LDA $28B7. irq_enabled represents
 * the caller's live I flag (inverted). */
TheronV1SceneVblankWaitResult theron_v1_scene_vblank_wait_enter(
    const TheronV1SceneVblankWaitSource *source,TheronV1SceneVblankWait *wait,
    bool *irq_enabled);
TheronV1SceneVblankWaitResult theron_v1_scene_vblank_wait_sample(
    const TheronV1SceneVblankWaitSource *source,TheronV1SceneVblankWait *wait,
    const TheronV1SceneClock *clock);
/* Poll only between completed IRQs. On a changed timer, PLP restores
 * the prior interrupt-enable state. Other saved processor flags remain
 * caller-owned. first/last can be passed to the startup BAT wait. */
TheronV1SceneVblankWaitResult theron_v1_scene_vblank_wait_poll(
    const TheronV1SceneVblankWaitSource *source,TheronV1SceneVblankWait *wait,
    const TheronV1SceneClock *clock,bool *irq_enabled);
/* CPU state at the recurring CMP instruction ($452B JP / $4531 US).
 * Only A/P/PC are relevant; other CPU state remains caller-owned. */
typedef struct { uint16_t pc; uint8_t a,p; } TheronV1SceneWaitCpu;

/* Skip complete equal CMP/BEQ iterations, each 5+4 CPU cycles. The caller
 * supplies a proven uninterrupted cycle horizon: no accepted IRQ, timer
 * change, memory remap or bus stalls during these cycles. Returns consumed
 * cycles, leaving the remainder to the caller. Zero indicates no progress
 * or an unsupported boundary. This does not advance hardware clocks. */
size_t theron_v1_scene_vblank_wait_skip_equal(
    const TheronV1SceneVblankWaitSource *source,
    const TheronV1SceneVblankWait *wait,const TheronV1SceneClock *clock,
    TheronV1SceneWaitCpu *cpu,size_t uninterrupted_cycles);
/* Live high-speed hardware horizon. The caller owns the physical phase
 * relative to the VDC scanline start and the independently established
 * deadline for all other events, including unmodeled VDC events, timer/CD
 * IRQs, CPU stalls and speed changes. No deadline is inferred here.
 * other_event_cycles is a conservative lower bound on time to the next
 * such event, in complete CPU cycles. Zero means no proven horizon. */
typedef struct {
    unsigned master_phase;
    size_t other_event_cycles;
    uint16_t cpu_pending;
    bool sampled_irq,high_speed,valid;
} TheronV1SceneWaitHorizon;

/* Advance the wait CPU and horizon only within the proven quiet interval.
 * Reject pending VDC/CPU IRQ, active DMA, incomplete VBlank and unknown
 * timing. The caller advances hardware by the returned cycles before
 * further execution and updates interrupt latches. */
size_t theron_v1_scene_vblank_wait_advance(
    const TheronV1SceneVblankWaitSource *source,
    const TheronV1SceneVblankWait *wait,const TheronV1SceneClock *clock,
    const TheronV1VdcDisplayClock *video,TheronV1SceneWaitCpu *cpu,
    TheronV1SceneWaitHorizon *horizon);
/* Hardware owner advances actual CPU cycles, including any intervening
 * device events. last_cycle samples IRQ latches with the supplied pre-
 * instruction P, advances the final cycle and returns the arbitration sample
 * at the next instruction boundary. Neither callback may execute a CPU IRQ
 * handler or alter the CPU/wait. The live clock supplies the timer read. */
typedef struct {
    void *context;
    void (*advance)(void *context,unsigned cpu_cycles);
    TheronV1CpuIrqSample (*last_cycle)(void *context,uint8_t p);
} TheronV1SceneWaitHardware;

typedef enum {
    THERON_WAIT_STEP_INVALID=-1,
    THERON_WAIT_STEP_CONTINUE,
    THERON_WAIT_STEP_PLP,
    THERON_WAIT_STEP_VDC_IRQ,
    THERON_WAIT_STEP_OTHER_IRQ
} TheronV1SceneWaitStep;

/* Execute one source CMP absolute or BEQ. On IRQ, PC is the interrupted
 * next instruction; the caller owns CPU interrupt entry and its stack.
 * VDC_IRQ reserves the live VDC on host for later status dispatch. PLP
 * stops before restoring P. Invalid preflight performs no hardware work.
 * The callback owns timing, speed, bus stalls and all hardware events. */
TheronV1SceneWaitStep theron_v1_scene_vblank_wait_step(
    const TheronV1SceneVblankWaitSource *source,TheronV1SceneVblankWait *wait,
    const TheronV1SceneClock *clock,TheronV1VdcDisplayClock *video,
    TheronV1SceneHostIrq *host,TheronV1SceneWaitCpu *cpu,
    const TheronV1SceneWaitHardware *hardware,uint16_t *vector);
#endif
