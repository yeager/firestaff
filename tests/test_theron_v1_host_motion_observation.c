#include "m11_game_view.h"
#include "theron_v1_host_pad_adapter.h"
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdlib.h>

int main(void)
{
    /* Host UI state only. No game data or source clock is fabricated. */
    M11_GameViewState *view=calloc(1,sizeof *view);
    assert(view);
    view->active=1;
    view->debugMovementTraceEnabled=1;
    view->sourceKind=M11_GAME_SOURCE_THERON_TRACK02;
    view->theronState.startup_phase=THERON_STARTUP_PHASE_IN_DUNGEON;
    view->theronState.level_loaded=1;
    view->pointerPositionKnown=1;
    view->pointerX=190;
    view->pointerY=130; /* Turn left panel cell. */
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_UP,1,1);
    assert(view->theronHostMotionSampleValid);
    assert(view->theronHostMotionPad==(THERON_PAD_UP|THERON_PAD_LEFT|THERON_PAD_II));
    view->pointerY=150; /* Step left panel cell. */
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_RIGHT,1,1);
    assert(view->theronHostMotionPad==(THERON_PAD_RIGHT|THERON_PAD_LEFT));
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_II|THERON_PAD_DOWN,0,1);
    assert(view->theronHostMotionPad==(THERON_PAD_II|THERON_PAD_DOWN));
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_UP,1,0);
    assert(!view->theronHostMotionSampleValid && !view->theronHostMotionPad);
    view->inventoryPanelActive=1;
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_UP,1,1);
    assert(!view->theronHostMotionSampleValid && !view->theronHostMotionPad);
    view->inventoryPanelActive=0;
    view->pointerPositionKnown=0;
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_UP,1,1);
    assert(view->theronHostMotionSampleValid && view->theronHostMotionPad==THERON_PAD_UP);
    /* The test owns IRQ acceptance. The view only supplies the current
     * observation after the source has requested a pad poll. */
    TheronV1SceneLiveIrq irq={0};
    TheronV1SceneClock clock={.timer_28b7=255};
    Theron_V1_CddaSequence sequence={1,2,1};
    TheronV1SceneSpriteIrq sprites={.gate_2922=1};
    TheronV1SceneJoypadIrq pad={0};
    assert(theron_v1_scene_live_irq_begin(&irq,&clock,&sequence,&sprites,
        &pad,0x20,1,NULL)==THERON_LIVE_IRQ_POLL_PAD);
    unsigned pending=irq.stage;
    view->theronHostMotionSampleValid=0;
    assert(M11_GameView_TheronPollHostPad(view,&irq)==THERON_LIVE_IRQ_INVALID);
    assert(irq.stage==pending && !pad.input_28b8 && clock.timer_28b7==255);
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_UP|THERON_PAD_II,0,1);
    view->pauseReasons=1; /* A context change invalidates even a prior sample. */
    assert(M11_GameView_TheronPollHostPad(view,&irq)==THERON_LIVE_IRQ_INVALID);
    assert(irq.stage==pending && !pad.input_28b8 && clock.timer_28b7==255);
    view->pauseReasons=0;
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_UP|THERON_PAD_II,0,1);
    assert(M11_GameView_TheronPollHostPad(view,&irq)==THERON_LIVE_IRQ_DONE);
    assert(pad.input_28b8==(THERON_PAD_UP|THERON_PAD_II) && !clock.timer_28b7);
    assert(M11_GameView_TheronPollHostPad(view,&irq)==THERON_LIVE_IRQ_INVALID);
    assert(theron_v1_scene_live_irq_begin(&irq,&clock,&sequence,&sprites,
        &pad,0x20,1,NULL)==THERON_LIVE_IRQ_POLL_PAD);
    M11_GameView_TheronObserveHostMotion(view,0,0,1);
    assert(M11_GameView_TheronPollHostPad(view,&irq)==THERON_LIVE_IRQ_DONE);
    assert(!pad.input_28b8 && clock.timer_28b7==1);
    assert(M11_GameView_TheronPollHostPad(NULL,&irq)==THERON_LIVE_IRQ_INVALID);
    free(view);
    return 0;
}
