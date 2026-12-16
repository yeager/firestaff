#ifndef THERON_V1_SCENE_HOST_IRQ_H
#define THERON_V1_SCENE_HOST_IRQ_H

#include "theron_v1_scene_live_irq_source.h"
#include "theron_v1_vdc_display_clock.h"

/* One CPU acceptance pending the source's VDC status read. Zero initialize.
 * The CPU owns interrupt masking and instruction timing. */
typedef struct {
    TheronV1VdcDisplayClock *accepted;
} TheronV1SceneHostIrq;

typedef enum {
    THERON_HOST_IRQ_INVALID = -1,
    THERON_HOST_IRQ_IDLE = 0,
    THERON_HOST_IRQ_MASKED,
    THERON_HOST_IRQ_ACCEPTED,
    THERON_HOST_IRQ_DEFERRED
} TheronV1SceneHostIrqResult;

/* At the CPU interrupt sampling boundary, consider only the modeled VDC
 * line. A masked interrupt remains asserted and unacknowledged. The caller
 * must arbitrate any other CPU interrupt sources separately. */
TheronV1SceneHostIrqResult theron_v1_scene_host_irq_accept(
    TheronV1SceneHostIrq *host, TheronV1VdcDisplayClock *vdc_clock,
    bool cpu_irq_enabled);

/* CPU state at the actual instruction sampling boundary. mask_delay
 * contains enabled source bits (timer=4, IRQ1=2, IRQ2=1), and pending
 * contains the live CPU input bits, including the IRQ1 pulse at bit 9.
 * previous_p is the CPU's interrupt-sampling status latch. */
typedef struct {
    uint8_t previous_p,mask_delay;
    uint16_t pending;
} TheronV1CpuIrqSample;

/* Return the selected HuC6280 vector, or zero when no IRQ is accepted.
 * This projects the PCE Fast CPU's priority and delayed mask at a supplied
 * boundary. It advances no CPU cycles or instruction state. */
uint16_t theron_v1_cpu_irq_vector(TheronV1CpuIrqSample sample);

/* Reserve the VDC only if IRQ1 wins CPU arbitration. A higher-priority
 * source returns DEFERRED for the caller to handle. The asserted VDC
 * contributes its IRQ1 level to the supplied pending bits. No status is read.
 */
TheronV1SceneHostIrqResult theron_v1_scene_host_irq_accept_cpu(
    TheronV1SceneHostIrq *host,TheronV1VdcDisplayClock *vdc_clock,
    TheronV1CpuIrqSample sample);

/* At $42BF (US address shifted by region), read/acknowledge the live VDC
 * status and dispatch the source IRQ. No status is sampled at acceptance.
 * The caller must ensure no other VDC status sources are pending, and owns
 * CPU timing, pad samples and external continuations. A dispatched result
 * can be UNSUPPORTED after earlier source effects, as in live_irq_begin.
 * False leaves the acceptance and all source state unchanged. */
bool theron_v1_scene_host_irq_read_dispatch(
    TheronV1SceneHostIrq *host, TheronV1SceneLiveIrq *irq,
    TheronV1SceneClock *clock, Theron_V1_CddaSequence *sequence,
    TheronV1SceneSpriteIrq *sprites, TheronV1SceneJoypadIrq *pad,
    uint8_t zp08, const TheronV1SceneLiveDisplay *display,
    uint8_t *status, TheronV1SceneLiveIrqResult *route);

#endif
