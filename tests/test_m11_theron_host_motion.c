#include "m11_game_view.h"
#include "theron_v1_host_pad_adapter.h"
#include "theron_v1_startup_flow.h"
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdlib.h>

int main(void)
{
    M11_GameViewState *view=calloc(1,sizeof *view);
    assert(view);
    view->active=1;
    view->sourceKind=M11_GAME_SOURCE_THERON_TRACK02;
    view->theronState.startup_phase=THERON_STARTUP_PHASE_IN_DUNGEON;
    view->theronState.level_loaded=1;
    view->pointerPositionKnown=1;
    view->pointerX=248; /* middle column, first row: forward */
    view->pointerY=130;
    uint32_t tick=view->world.gameTick;
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_LEFT,1,1);
    assert(view->theronHostMotionSampleValid);
    assert(view->theronHostMotionPad==(THERON_PAD_LEFT|THERON_PAD_UP));
    assert(view->world.gameTick==tick);
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_RIGHT,0,1);
    assert(view->theronHostMotionPad==THERON_PAD_RIGHT);
    view->pointerX=185; /* first column, first row: turn left */
    M11_GameView_TheronObserveHostMotion(view,0,1,1);
    assert(view->theronHostMotionPad==THERON_PAD_LEFT);
    view->pointerX=185; view->pointerY=150; /* step left is unsupported */
    M11_GameView_TheronObserveHostMotion(view,0,1,1);
    assert(view->theronHostMotionSampleValid && !view->theronHostMotionPad);
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_UP,1,0);
    assert(!view->theronHostMotionSampleValid && !view->theronHostMotionPad);
    view->graphicsPopupActive=1;
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_UP,0,1);
    assert(!view->theronHostMotionSampleValid && !view->theronHostMotionPad);
    view->graphicsPopupActive=0;
    view->pauseReasons=1;
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_UP,0,1);
    assert(!view->theronHostMotionSampleValid && !view->theronHostMotionPad);
    view->pauseReasons=0;
    view->theronState.level_loaded=0;
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_UP,0,1);
    assert(!view->theronHostMotionSampleValid && !view->theronHostMotionPad);
    M11_GameView_TheronObserveHostMotion(NULL,0,0,0);
    free(view);
    return 0;
}
