#include "theron_v1_scene_wait_source.h"
#include "theron_v1_scene_clock_source.h"
#include "theron_v1_scene_live_irq_source.h"
#include <assert.h>
#include <stdio.h>

static void tick(TheronV1SceneClock *clock, Theron_V1_CddaSequence *seq)
{
    TheronV1SceneLiveIrq irq = {0};
    TheronV1SceneSpriteIrq sprites = {0};
    TheronV1SceneJoypadIrq pad = {0};
    /* A busy display still polls the pad and increments the timer.
     * The sprite gate takes the source's immediate gameplay return. */
    sprites.gate_2922 = 1;
    assert(theron_v1_scene_live_irq_begin(&irq, clock, seq, &sprites, &pad,
        0, 1, NULL) == THERON_LIVE_IRQ_POLL_PAD);
    assert(theron_v1_scene_live_irq_pad(&irq, 15, 15) == THERON_LIVE_IRQ_DONE);
    assert(pad.input_28b8 == 0 && sprites.partial_2927 == 1);
}

int main(void)
{
    TheronV1SceneWait w = {0};
    TheronV1SceneMainWait main = {0};
    TheronV1SceneClock clock = {0};
    Theron_V1_CddaSequence seq = {0};
    clock.timer_28b7 = 255;
    assert(theron_v1_scene_wait_begin(&w, 0xe7));
    assert(w.stage == THERON_WAIT_SAMPLE && !(w.p & 4));
    assert(!theron_v1_scene_wait_begin(&w, 0));
    assert(theron_v1_scene_wait_sample(&w, clock.timer_28b7));
    assert(theron_v1_scene_wait_compare(&w, clock.timer_28b7));
    assert(w.stage == THERON_WAIT_COMPARE && (w.p & 3) == 3);
    /* An IRQ between LDA and CMP changes the observed comparison. */
    tick(&clock, &seq);
    assert(clock.timer_28b7 == 0);
    assert(theron_v1_scene_wait_compare(&w, clock.timer_28b7));
    assert(w.stage == THERON_WAIT_RESTORE && !(w.p & 4));
    assert(theron_v1_scene_wait_restore(&w) && w.p == 0xe7);
    assert(theron_v1_scene_main_after_wait(&main, &w, &clock.timer_28b7, 0)
        == THERON_MAIN_INIT_411F_4210);
    uint8_t zp44 = 0;
    assert(theron_v1_scene_main_after_init(&main, &zp44) == THERON_MAIN_STEP_47D3);
    assert(zp44 == 255);
    assert(theron_v1_scene_main_after_step(&main, 0, 0, 0) == THERON_MAIN_INIT_411F_4210);
    assert(theron_v1_scene_main_after_init(&main, &zp44) == THERON_MAIN_STEP_47D3);
    assert(theron_v1_scene_main_after_step(&main, 255, 0, 0) == THERON_MAIN_DISPLAY_4222);
    assert(theron_v1_scene_main_after_display(&main) == THERON_MAIN_CONTINUE_4DBD);
    assert(theron_v1_scene_main_after_display(&main) == THERON_MAIN_INVALID);

    assert(theron_v1_scene_wait_counted_begin(&w, 2, 10));
    assert(w.stage == THERON_WAIT_DONE && w.x == 10);
    assert(theron_v1_scene_wait_counted_begin(&w, 4, 0));
    unsigned iterations = 0;
    do {
        assert(w.stage == THERON_WAIT_SAMPLE && !(w.p & 4));
        assert(theron_v1_scene_wait_sample(&w, 0));
        /* Equal values after 256 IRQs cannot be distinguished from none. */
        assert(theron_v1_scene_wait_compare(&w, 0) && w.stage == THERON_WAIT_COMPARE);
        assert(theron_v1_scene_wait_compare(&w, 1));
        assert(theron_v1_scene_wait_restore(&w) && (w.p & 4));
        ++iterations;
        if (w.stage == THERON_WAIT_BETWEEN) {
            assert(!(w.p & 2));
            assert(theron_v1_scene_wait_next(&w));
        }
    } while (w.stage != THERON_WAIT_DONE);
    assert(iterations == 256 && w.x == 0 && (w.p & 2));

    for (unsigned a = 0; a < 256; ++a)
        for (unsigned b = 0; b < 256; ++b) {
            assert(theron_v1_scene_wait_begin(&w, 0x45));
            assert(theron_v1_scene_wait_sample(&w, a));
            assert(theron_v1_scene_wait_compare(&w, b));
            assert(!!(w.p & 1) == (a >= b));
            assert(!!(w.p & 2) == (a == b));
            assert(!!(w.p & 128) == !!((uint8_t)(a-b) & 128));
            if (a == b) assert(theron_v1_scene_wait_compare(&w, (uint8_t)(b+1)));
            assert(theron_v1_scene_wait_restore(&w) && w.p == 0x45);
        }
    puts("PASS: source wait, IRQ interleaving and main-loop boundaries");
    return 0;
}
