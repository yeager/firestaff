#ifndef DM1_SOURCE_CURRENT_MOUSE_FIXTURE_H
#define DM1_SOURCE_CURRENT_MOUSE_FIXTURE_H
#include "m11_game_view.h"
/* A separately declared current driver state, not the queued DOWN mask.
 * Fixture only: old coherent headers keep their previous test behavior. */
#ifdef M11_DM1_SOURCE_HOLD_PROVIDER_PC34_COMPAT
static struct M11_Dm1CurrentMouseState dm1_test_mouse_current;
static int dm1_test_read_current_mouse(void *user,struct M11_Dm1CurrentMouseState *out)
{
    const struct M11_Dm1CurrentMouseState *current=user;
    if(!current||!out)return 0;
    *out=*current;return 1;
}
static uint64_t dm1_test_clock_now;
static int dm1_test_read_clock(void *user,uint64_t *out)
{
    if(!user || !out)return 0;
    *out=dm1_test_clock_now;return 1;
}
static void dm1_test_current_mouse(M11_GameViewState *view,int x,int y,int buttons)
{
    const struct M11_Dm1CurrentMouseProvider provider={dm1_test_read_current_mouse,&dm1_test_mouse_current};
    dm1_test_mouse_current.x=x;dm1_test_mouse_current.y=y;dm1_test_mouse_current.buttons=buttons;
    M11_GameView_BindDm1CurrentMouse(view,&provider);
    const struct M11_Dm1SourceHoldClockProvider clock={dm1_test_read_clock,view};
    (void)M11_GameView_BindDm1SourceHoldClock(view,&clock);
}
#else
static void dm1_test_current_mouse(M11_GameViewState *view,int x,int y,int buttons)
{(void)view;(void)x;(void)y;(void)buttons;}
#endif
/* Drive real host milliseconds through the source-clock API after an
 * actual public eye press. Old coherent headers retain synchronous behavior. */
static inline M11_GameInputResult dm1_test_finish_eye_delay(M11_GameViewState *view,
                                                   M11_GameInputResult result)
{
    (void)view;
#ifdef M11_DM1_SOURCE_HOLD_PROVIDER_PC34_COMPAT
    static const uint32_t elapsed[8]={15,14,14,15,14,14,14,15};
    if(M11_GameView_Dm1SourceEyeDelayPending(view)) {
        for(unsigned int i=0;i<8;i++) {
            DM1_V1_VBlankTiming_Update(&view->vblankTiming,elapsed[i]);
            dm1_test_clock_now+=elapsed[i];
            (void)M11_GameView_PollDm1SourceHoldClock(view);
        }
        if(M11_GameView_Dm1SourceEyeDelayPending(view))return M11_GAME_INPUT_IGNORED;
    }
#endif
    return result;
}
static inline M11_GameInputResult dm1_test_eye_button(M11_GameViewState *view,int x,int y,int buttons)
{
    return dm1_test_finish_eye_delay(view,M11_GameView_HandlePointerButton(view,x,y,buttons));
}
static inline M11_GameInputResult dm1_test_eye_pointer(M11_GameViewState *view,int x,int y,int primary)
{
    return dm1_test_finish_eye_delay(view,M11_GameView_HandlePointer(view,x,y,primary));
}
#endif
