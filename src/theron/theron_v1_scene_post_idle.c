#include "theron_v1_scene_post_idle.h"

TheronV1ScenePostSearchRoute theron_v1_scene_post_idle(
    TheronV1ScenePostSearchRoute entry,const TheronV1SceneIdleDispatchSource *idle,
    const TheronV1SceneSearchSource *source,uint8_t zp_db,uint8_t visibility,
    TheronV1SceneInputDispatchState *state,TheronV1SceneDirectionSprite *sprite,
    TheronV1SceneSearchState *search)
{
    if (entry!=THERON_POST_SEARCH_IDLE || !idle || !idle->ready ||
        !source || !source->ready || idle->jp!=source->jp || !state ||
        !sprite || !search || state->sprite_y_2e3a!=sprite->sprite_y_2e3a)
        return THERON_POST_SEARCH_INVALID;
    TheronV1SceneInputDispatchState s=*state;
    TheronV1SceneDirectionSprite sp=*sprite;
    TheronV1SceneSearchState se=*search;
    TheronV1SceneIdleDispatchState i={.zp_db=zp_db,.mode_290d=s.gate.mode_290d,
        .repeat_2920=s.gate.repeat_2920,.sprite_x_2e7a=sp.sprite_x_2e7a,
        .sprite_y_2e3a=sp.sprite_y_2e3a,.sprite_flags_2eba=sp.sprite_flags_2eba,
        .visibility_2e1c=visibility};
    TheronV1SceneIdleDispatchRoute route=theron_v1_scene_idle_dispatch(idle,&i);
    if (route==THERON_IDLE_DISPATCH_INVALID) return THERON_POST_SEARCH_INVALID;
    s.gate.mode_290d=i.mode_290d;
    s.gate.repeat_2920=i.repeat_2920;
    sp.sprite_x_2e7a=i.sprite_x_2e7a;
    sp.sprite_y_2e3a=i.sprite_y_2e3a;
    sp.sprite_flags_2eba=i.sprite_flags_2eba;
    s.sprite_y_2e3a=sp.sprite_y_2e3a;
    if (route==THERON_IDLE_DISPATCH_SEARCH) {
        se.mode_290d=s.gate.mode_290d;
        se.packed_2eba=sp.sprite_flags_2eba;
        se.coord_2e3a=sp.sprite_y_2e3a;
        se.zp_cd=sp.zp_cd;
        if (theron_v1_scene_search_begin(source,&se)!=THERON_SEARCH_CHECK)
            return THERON_POST_SEARCH_INVALID;
        s.gate.aux_290e=se.aux_290e;
    }
    *state=s; *sprite=sp; *search=se;
    return route==THERON_IDLE_DISPATCH_SEARCH?THERON_POST_SEARCH_SEARCH:
        THERON_POST_SEARCH_RETURN;
}
