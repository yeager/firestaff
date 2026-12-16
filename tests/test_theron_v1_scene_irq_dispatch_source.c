#include "theron_v1_scene_irq_dispatch_source.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static Theron_V1_VdcDevice vdc;
static TheronV1VcePalettePorts vce;
static uint8_t ram[256], flag, bank;
static TheronV1SceneIrqPalette palette;
static TheronV1SceneClock clock_state;
static unsigned calls;
static bool start_dma_in_callback;

static void d6ed(void *context)
{
    assert(context == &clock_state);
    assert(clock_state.irq.stage == 2 && clock_state.timer_28b7 == 255);
    assert(!palette.count && vce.colors[0] == 0x134);
    ++calls;
    flag = 1;
    bank = 1;
    if (start_dma_in_callback) theron_v1_vdc_dma_begin(&vdc.dma);
}

static void reset(void)
{
    memset(&clock_state, 0, sizeof clock_state);
    clock_state.timer_28b7 = 255;
    theron_v1_vdc_device_init(&vdc);
    theron_v1_vce_palette_init(&vce);
    theron_v1_scene_irq_palette_init(&palette);
    flag = bank = 0;
    calls = 0;
    start_dma_in_callback = false;
    ram[0] = 0x34; ram[1] = 1;
}

int main(void)
{
    Theron_V1_CddaSequence sequence;
    TheronV1SceneIrqDisplayWork display = {
        &palette, ram, sizeof ram, &vce, &vdc, &flag, &bank, d6ed, &clock_state
    };
    reset();
    sequence = (Theron_V1_CddaSequence){1, 2, 1};
    assert(theron_v1_scene_irq_dispatch_source(NULL, &sequence, 0, 0, &display)
        == THERON_SCENE_IRQ_INVALID);
    assert(theron_v1_scene_irq_dispatch_source(&clock_state, NULL, 0, 0, &display)
        == THERON_SCENE_IRQ_INVALID);
    assert(theron_v1_scene_irq_dispatch_source(&clock_state, &sequence, 4, 0, &display)
        == THERON_SCENE_IRQ_SKIPPED);
    assert(sequence.poll_delay == 2 && sequence.fade_delay == 1 &&
        !clock_state.irq.stage && clock_state.timer_28b7 == 255);
    assert(!calls && palette.count == 16 && !vdc.dma.running);

    /* Busy bypasses all display inputs, even when they are absent. */
    assert(theron_v1_scene_irq_dispatch_source(&clock_state, &sequence, 0, 1, NULL)
        == THERON_SCENE_IRQ_BUSY);
    assert(sequence.poll_delay == 1 && sequence.fade_delay == 0);
    assert(clock_state.irq.stage == 2 && clock_state.timer_28b7 == 255);
    assert(!calls && palette.count == 16 && !vdc.dma.running);
    assert(theron_v1_scene_irq_dispatch_source(&clock_state, &sequence, 0, 0, &display)
        == THERON_SCENE_IRQ_INVALID);
    assert(sequence.poll_delay == 1);
    /* Caller completes the joypad operation before the source increment. */
    assert(theron_v1_scene_clock_irq_finish(&clock_state));
    assert(clock_state.timer_28b7 == 0);

    reset();
    sequence = (Theron_V1_CddaSequence){1, 2, 1};
    assert(theron_v1_scene_irq_dispatch_source(&clock_state, &sequence, 0, 0, &display)
        == THERON_SCENE_IRQ_DISPLAY);
    assert(calls == 1 && clock_state.timer_28b7 == 255 && clock_state.irq.stage == 2);
    assert(!flag && bank && vdc.dma.running && vdc.ports.registers[0x10] == 0x1380);
    assert(vdc.ports.registers[8] == 0xc8 && vdc.ports.selected == 2);
    assert(theron_v1_scene_clock_irq_finish(&clock_state) && clock_state.timer_28b7 == 0);
    assert(!theron_v1_scene_clock_irq_finish(&clock_state));

    reset();
    sequence = (Theron_V1_CddaSequence){1, 2, 1};
    assert(theron_v1_scene_irq_dispatch_source(&clock_state, &sequence, 0, 0, NULL)
        == THERON_SCENE_IRQ_DISPLAY_UNSUPPORTED);
    assert(clock_state.irq.stage == 2 && clock_state.timer_28b7 == 255 && !calls);
    assert(theron_v1_scene_clock_irq_finish(&clock_state));

    reset();
    sequence = (Theron_V1_CddaSequence){1, 2, 1};
    display.ram_size = 1;
    assert(theron_v1_scene_irq_dispatch_source(&clock_state, &sequence, 0, 0, &display)
        == THERON_SCENE_IRQ_DISPLAY_UNSUPPORTED);
    assert(!calls && palette.count == 16 && clock_state.irq.stage == 2);
    assert(theron_v1_scene_clock_irq_finish(&clock_state));
    display.ram_size = sizeof ram;

    reset();
    sequence = (Theron_V1_CddaSequence){1, 2, 1};
    start_dma_in_callback = true;
    assert(theron_v1_scene_irq_dispatch_source(&clock_state, &sequence, 0, 0, &display)
        == THERON_SCENE_IRQ_DISPLAY_UNSUPPORTED);
    assert(calls == 1 && !palette.count && flag && bank && vdc.dma.running);
    assert(clock_state.irq.stage == 2 && clock_state.timer_28b7 == 255);
    assert(theron_v1_scene_clock_irq_finish(&clock_state));
    puts("PASS: ordered source IRQ dispatch, skips, busy and unsupported work");
    return 0;
}
