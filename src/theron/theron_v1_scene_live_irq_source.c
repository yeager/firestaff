#include "theron_v1_scene_live_irq_source.h"
#include "theron_v1_host_live_pad.h"

enum { IDLE, PAD, D26B, CC4D, BLOCKED, RESET };

typedef struct {
    TheronV1SceneSpriteIrq *sprites;
    Theron_V1_VdcDevice *vdc;
    bool ok;
} SpriteCall;

static void sprite_call(void *context)
{
    SpriteCall *c = context;
    c->ok = theron_v1_scene_sprite_irq_source(c->sprites, c->vdc, false);
}

static TheronV1SceneLiveIrqResult post(TheronV1SceneLiveIrq *irq)
{
    TheronV1SceneJoypadRoute route = theron_v1_scene_joypad_post(irq->pad, irq->sprites);
    if (route == THERON_JOYPAD_CALL_CC4D) {
        irq->stage = CC4D;
        return THERON_LIVE_IRQ_CALL_CC4D;
    }
    if (route == THERON_JOYPAD_DONE) {
        *irq = (TheronV1SceneLiveIrq){0};
        return THERON_LIVE_IRQ_DONE;
    }
    irq->stage = BLOCKED;
    return THERON_LIVE_IRQ_INVALID;
}

TheronV1SceneLiveIrqResult theron_v1_scene_live_irq_begin(
    TheronV1SceneLiveIrq *irq, TheronV1SceneClock *clock,
    Theron_V1_CddaSequence *sequence, TheronV1SceneSpriteIrq *sprites,
    TheronV1SceneJoypadIrq *pad, uint8_t status, uint8_t zp08,
    const TheronV1SceneLiveDisplay *display)
{
    if (!irq || irq->stage != IDLE || !clock || !sequence || !sprites || !pad)
        return THERON_LIVE_IRQ_INVALID;
    SpriteCall call = {sprites, display ? display->vdc : NULL, false};
    TheronV1SceneIrqDisplayWork work;
    const TheronV1SceneIrqDisplayWork *p = NULL;
    /* The callback cannot fail after display_work's VDC preflight when
     * the sprite input is valid and binary mode is in effect. */
    if (display && !display->decimal_mode) {
        work = (TheronV1SceneIrqDisplayWork){display->palette, display->ram_28bc,
            display->ram_size, display->vce, display->vdc, display->zp05,
            display->zp06, sprite_call, &call};
        p = &work;
    }
    TheronV1SceneIrqDispatch route = theron_v1_scene_irq_dispatch_source(
        clock, sequence, status, zp08, p);
    if (route == THERON_SCENE_IRQ_INVALID) return THERON_LIVE_IRQ_INVALID;
    if (route == THERON_SCENE_IRQ_SKIPPED) return THERON_LIVE_IRQ_SKIPPED;
    irq->clock = clock; irq->sprites = sprites; irq->pad = pad;
    if (route == THERON_SCENE_IRQ_DISPLAY_UNSUPPORTED ||
        (route == THERON_SCENE_IRQ_DISPLAY && !call.ok)) {
        irq->stage = BLOCKED;
        return THERON_LIVE_IRQ_UNSUPPORTED;
    }
    irq->stage = PAD;
    return THERON_LIVE_IRQ_POLL_PAD;
}

static TheronV1SceneLiveIrqResult joypad_continue(TheronV1SceneLiveIrq *irq)
{
    TheronV1SceneJoypadRoute route = theron_v1_scene_joypad_begin(irq->pad, irq->sprites);
    if (route == THERON_JOYPAD_CALL_D26B) {
        irq->stage = D26B;
        return THERON_LIVE_IRQ_CALL_D26B;
    }
    if (route == THERON_JOYPAD_POST_READY) return post(irq);
    if (route == THERON_JOYPAD_DONE) {
        *irq = (TheronV1SceneLiveIrq){0};
        return THERON_LIVE_IRQ_DONE;
    }
    irq->stage = BLOCKED;
    return THERON_LIVE_IRQ_INVALID;
}

TheronV1SceneLiveIrqResult theron_v1_scene_live_irq_pad(
    TheronV1SceneLiveIrq *irq, uint8_t first, uint8_t second)
{
    if (!irq || irq->stage != PAD || !irq->clock || !irq->pad || !irq->sprites ||
        irq->clock->irq.stage != 2u) return THERON_LIVE_IRQ_INVALID;
    TheronV1ScenePadResult result = theron_v1_scene_pad_latch(irq->pad, first, second);
    if (result == THERON_PAD_RESET_E000) {
        irq->stage = RESET;
        return THERON_LIVE_IRQ_RESET_E000;
    }
    if (result != THERON_PAD_RETURN || !theron_v1_scene_clock_irq_finish(irq->clock)) {
        irq->stage = BLOCKED;
        return THERON_LIVE_IRQ_INVALID;
    }
    /* $4349/$434C increments the timer before $4701/$4707. */
    return joypad_continue(irq);
}

TheronV1SceneLiveIrqResult theron_v1_scene_live_irq_after_d26b(TheronV1SceneLiveIrq *irq)
{
    if (!irq || irq->stage != D26B || !irq->pad || !irq->sprites)
        return THERON_LIVE_IRQ_INVALID;
    return post(irq);
}

TheronV1SceneLiveIrqResult theron_v1_scene_live_irq_after_cc4d(TheronV1SceneLiveIrq *irq)
{
    if (!irq || irq->stage != CC4D || !irq->pad ||
        !theron_v1_scene_joypad_finish(irq->pad)) return THERON_LIVE_IRQ_INVALID;
    *irq = (TheronV1SceneLiveIrq){0};
    return THERON_LIVE_IRQ_DONE;
}

TheronV1SceneLiveIrqResult theron_v1_scene_live_irq_host_pad(
    TheronV1SceneLiveIrq *irq,const TheronV1HostPadSource *pad_source,
    const TheronV1HostIrqTailSource *tail_source,TheronV1SystemIrq1Cpu *cpu,
    const TheronV1HostCpuIrqBus *bus)
{
    if (!irq || irq->stage!=PAD || !irq->clock || !irq->pad || !irq->sprites ||
        irq->clock->irq.stage!=2 || !pad_source || !tail_source ||
        !pad_source->ready || !tail_source->ready || pad_source->jp!=tail_source->jp)
        return THERON_LIVE_IRQ_INVALID;
    TheronV1HostPadResult sample;
    TheronV1HostPadRoute pad_route=theron_v1_host_pad_irq(pad_source,cpu,bus,&sample);
    if (pad_route==THERON_HOST_PAD_INVALID) return THERON_LIVE_IRQ_INVALID;
    irq->pad->input_28b8=sample.latched;
    if (pad_route==THERON_HOST_PAD_RESET) {
        irq->stage=RESET;
        return THERON_LIVE_IRQ_RESET_E000;
    }
    /* The physical pad has already latched $28B8 and executed RTS.
     * Failure from here cannot be retried as a fresh pad poll. */
    if (bus->peek(bus->context,0x28b8)!=sample.latched) {
        irq->stage=BLOCKED; return THERON_LIVE_IRQ_INVALID;
    }
    TheronV1HostIrqTailRoute tail=theron_v1_host_irq_tail(
        tail_source,cpu,bus,irq->clock,irq->sprites);
    if (tail==THERON_IRQ_TAIL_GATE_RETURN) {
        *irq=(TheronV1SceneLiveIrq){0}; return THERON_LIVE_IRQ_DONE;
    }
    if (tail==THERON_IRQ_TAIL_JOYPAD_CONTINUE) return joypad_continue(irq);
    irq->stage=BLOCKED;
    return THERON_LIVE_IRQ_INVALID;
}
