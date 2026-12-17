#ifndef THERON_V1_NATIVE_PAD_IRQ_H
#define THERON_V1_NATIVE_PAD_IRQ_H
#include "theron_v1_native_cold_runtime.h"
#include "theron_v1_host_pad_irq.h"
#include "theron_v1_host_irq_tail.h"
#include "theron_v1_scene_physical_pad.h"

/* The CPU owner supplies the real interrupt sampling latch at each source
 * instruction's final cycle. This callback must not execute CPU work or
 * advance time. Return false to fault the fragment. */
typedef bool (*TheronV1NativePadLastCycle)(void *,uint8_t p,TheronV1CpuIrqSample *);
typedef enum {
    THERON_NATIVE_PAD_INVALID=-1,
    THERON_NATIVE_PAD_BLOCKED=-2,
    THERON_NATIVE_PAD_BACKPRESSURE=-3,
    THERON_NATIVE_PAD_FAILED=-4,
    THERON_NATIVE_PAD_RETURN=0,
    THERON_NATIVE_PAD_RESET=1
} TheronV1NativePadResult;

/* Run only the authenticated pad subroutine after the source JSR has
 * actually entered it. The runtime bus must already route physical pad I/O
 * to port. Runtime CPU is authoritative at entry and return. The caller owns
 * IRQ acceptance, the preceding handler, subsequent continuation and sample
 * latch. No IRQ is scheduled here. A failed fragment may have bus effects;
 * discard/reconstruct the machine. BLOCKED/BACKPRESSURE have no effects. */
TheronV1NativePadResult theron_v1_native_pad_irq_run(TheronV1NativeColdRuntime *,
    const TheronV1HostPadSource *,TheronV1ScenePhysicalPad *,
    TheronV1CpuClockSpeed,uint64_t boundary_budget,TheronV1NativePadLastCycle,
    void *sample_context,TheronV1HostPadResult *);
typedef enum {
    THERON_NATIVE_TAIL_INVALID=-1,
    THERON_NATIVE_TAIL_BLOCKED=-2,
    THERON_NATIVE_TAIL_BACKPRESSURE=-3,
    THERON_NATIVE_TAIL_FAILED=-4,
    THERON_NATIVE_TAIL_GATE_RETURN=0,
    THERON_NATIVE_TAIL_JOYPAD_CONTINUE=1
} TheronV1NativeTailResult;
/* After a successful pad RTS, execute $4349/$434C through the $4701/$4707
 * gate on the same live machine. Source shadows must match live RAM. The
 * caller owns subsequent IRQ/joypad work and must not also run the older
 * scene_live_irq_pad continuation for the same invocation. */
TheronV1NativeTailResult theron_v1_native_irq_tail_run(TheronV1NativeColdRuntime *,
    const TheronV1HostIrqTailSource *,TheronV1SceneClock *,TheronV1SceneSpriteIrq *,
    TheronV1CpuClockSpeed,uint64_t boundary_budget,TheronV1NativePadLastCycle,void *);
typedef struct { bool ready,jp; } TheronV1NativeIrqRestoreSource;
typedef enum {
    THERON_NATIVE_RESTORE_INVALID=-1,
    THERON_NATIVE_RESTORE_BLOCKED=-2,
    THERON_NATIVE_RESTORE_BACKPRESSURE=-3,
    THERON_NATIVE_RESTORE_FAILED=-4,
    THERON_NATIVE_RESTORE_RETURN=0
} TheronV1NativeRestoreResult;
bool theron_v1_native_irq_restore_source_read(const uint8_t *,size_t,const char *,
    TheronV1NativeIrqRestoreSource *);
/* Entry is the normal IRQ epilogue after the joypad gate or completed joypad
 * continuation. Restores MPR6, MPR3, X, Y, A, P and PC from the live stack.
 * The caller owns the preceding handler and arbitration of the returned RTI
 * sample. No interrupt is entered here. */
TheronV1NativeRestoreResult theron_v1_native_irq_restore_run(TheronV1NativeColdRuntime *,
    const TheronV1NativeIrqRestoreSource *,TheronV1CpuClockSpeed,uint64_t boundary_budget,
    TheronV1NativePadLastCycle,void *,TheronV1CpuIrqSample *);
typedef struct { bool ready,jp; } TheronV1NativeJoypadSource;
typedef enum {
    THERON_NATIVE_JOYPAD_INVALID=-1,
    THERON_NATIVE_JOYPAD_BLOCKED=-2,
    THERON_NATIVE_JOYPAD_BACKPRESSURE=-3,
    THERON_NATIVE_JOYPAD_FAILED=-4,
    THERON_NATIVE_JOYPAD_POST=0,
    THERON_NATIVE_JOYPAD_CALL=1
} TheronV1NativeJoypadResult;
bool theron_v1_native_joypad_source_read(const uint8_t *,size_t,const char *,
    TheronV1NativeJoypadSource *);
/* Entry is the zero-gate branch of $4701/$4707. CALL leaves the actual
 * $D26B/$D279 JSR frame on the stack. The callee and post processing remain
 * caller-owned. POST reaches $4728/$472E with no external call. */
TheronV1NativeJoypadResult theron_v1_native_joypad_prefix_run(
    TheronV1NativeColdRuntime *,const TheronV1NativeJoypadSource *,
    TheronV1CpuClockSpeed,uint64_t boundary_budget,TheronV1NativePadLastCycle,void *);
#endif
