#include "theron_v1_scene_live_irq_source.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static Theron_V1_VdcDevice vdc;
static TheronV1VcePalettePorts vce;
static TheronV1SceneClock clock_state;
static Theron_V1_CddaSequence sequence;
static TheronV1SceneSpriteIrq sprites;
static TheronV1SceneJoypadIrq pad;
static TheronV1SceneLiveIrq irq;
static TheronV1SceneIrqPalette palette;
static uint8_t ram[256], flag, bank;
static unsigned writes;
static TheronV1SceneLiveDisplay display;

static void observe(void *context, uint16_t address, uint16_t value)
{
    (void)context; (void)value;
    assert(address == (writes < 8 ? 0x7f00u + writes : 0x1380u + writes - 8u));
    assert(!palette.count && vce.colors[0] == 0x134);
    assert(clock_state.timer_28b7 == 255 && !vdc.dma.running && flag == 1);
    ++writes;
}

static void reset(void)
{
    memset(&clock_state, 0, sizeof clock_state);
    memset(&sprites, 0, sizeof sprites);
    memset(&pad, 0, sizeof pad);
    memset(&irq, 0, sizeof irq);
    sequence = (Theron_V1_CddaSequence){1,2,1};
    clock_state.timer_28b7 = 255;
    theron_v1_vdc_device_init(&vdc);
    theron_v1_vce_palette_init(&vce);
    theron_v1_scene_irq_palette_init(&palette);
    ram[0] = 0x34; ram[1] = 1;
    flag = 1; bank = 1; writes = 0;
    display = (TheronV1SceneLiveDisplay){&palette,ram,sizeof ram,&vce,&vdc,&flag,&bank,false};
}

static TheronV1SceneLiveIrqResult begin(uint8_t status, uint8_t busy,
                                       const TheronV1SceneLiveDisplay *d)
{
    return theron_v1_scene_live_irq_begin(&irq, &clock_state, &sequence,
        &sprites, &pad, status, busy, d);
}

int main(void)
{
    reset();
    sprites.partial_2927 = 1;
    theron_v1_vdc_device_set_vwr_observer(&vdc, observe, NULL);
    assert(begin(0,0,&display) == THERON_LIVE_IRQ_POLL_PAD);
    assert(writes == 10 && !sprites.partial_2927 && !flag && vdc.dma.running);
    assert(clock_state.timer_28b7 == 255 && clock_state.irq.stage == 2);
    assert(begin(0,0,&display) == THERON_LIVE_IRQ_INVALID);
    assert(theron_v1_scene_live_irq_after_d26b(&irq) == THERON_LIVE_IRQ_INVALID);
    /* A nonzero low input bypasses $D26B; changed input calls $CC4D. */
    assert(theron_v1_scene_live_irq_pad(&irq,15,14) == THERON_LIVE_IRQ_CALL_CC4D);
    assert(clock_state.timer_28b7 == 0 && !clock_state.irq.stage);
    assert(pad.input_28b8 == 1);
    pad.input_28b8 = 0x0c;
    assert(theron_v1_scene_live_irq_after_cc4d(&irq) == THERON_LIVE_IRQ_DONE);
    assert(pad.last_291d == 0x0c);
    assert(theron_v1_scene_live_irq_after_cc4d(&irq) == THERON_LIVE_IRQ_INVALID);

    reset();
    assert(begin(4,0,NULL) == THERON_LIVE_IRQ_SKIPPED);
    assert(sequence.poll_delay == 2 && !clock_state.irq.stage && palette.count == 16);
    assert(begin(0,1,NULL) == THERON_LIVE_IRQ_POLL_PAD);
    assert(palette.count == 16 && !vdc.dma.running);
    assert(theron_v1_scene_live_irq_pad(&irq,15,15) == THERON_LIVE_IRQ_CALL_D26B);
    assert(clock_state.timer_28b7 == 0);
    pad.input_28b8 = 0x12;
    sprites.x_low[0] = 0xa5;
    assert(theron_v1_scene_live_irq_after_d26b(&irq) == THERON_LIVE_IRQ_CALL_CC4D);
    assert(theron_v1_scene_live_irq_after_cc4d(&irq) == THERON_LIVE_IRQ_DONE);

    reset();
    sprites.gate_2922 = 1; sprites.partial_2927 = 255;
    assert(begin(0,1,NULL) == THERON_LIVE_IRQ_POLL_PAD);
    assert(theron_v1_scene_live_irq_pad(&irq,15,15) == THERON_LIVE_IRQ_DONE);
    assert(!sprites.partial_2927 && !pad.last_291d);

    reset();
    assert(begin(0,1,NULL) == THERON_LIVE_IRQ_POLL_PAD);
    assert(theron_v1_scene_live_irq_pad(&irq,15,0) == THERON_LIVE_IRQ_RESET_E000);
    assert(clock_state.timer_28b7 == 255 && clock_state.irq.stage == 2);
    assert(theron_v1_scene_live_irq_pad(&irq,0,0) == THERON_LIVE_IRQ_INVALID);
    assert(begin(0,0,&display) == THERON_LIVE_IRQ_INVALID);

    reset();
    display.decimal_mode = true;
    assert(begin(0,0,&display) == THERON_LIVE_IRQ_UNSUPPORTED);
    assert(clock_state.irq.stage == 2 && palette.count == 16);
    assert(theron_v1_scene_live_irq_pad(&irq,0,0) == THERON_LIVE_IRQ_INVALID);
    reset();
    vdc.dma.running = true;
    assert(begin(0,0,&display) == THERON_LIVE_IRQ_UNSUPPORTED);
    assert(palette.count == 16 && clock_state.timer_28b7 == 255);
    reset();
    display.ram_size = 1;
    assert(begin(0,0,&display) == THERON_LIVE_IRQ_UNSUPPORTED);
    assert(palette.count == 16 && clock_state.irq.stage == 2);
    puts("PASS: live scene IRQ ordering, continuations, skips, reset and failures");
    return 0;
}
