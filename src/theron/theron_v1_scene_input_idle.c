#include "theron_v1_scene_input_idle.h"

TheronV1SceneInputIdleRoute theron_v1_scene_input_idle(
    const TheronV1SceneInputCurrentSource *current,
    const TheronV1SceneInputDispatchSource *dispatch,
    const TheronV1SceneDirectionCheckSource *check,
    const TheronV1SceneIdleDispatchSource *idle,const uint8_t *bank,size_t size,
    const TheronV1SceneDirectionSpecialInputs *special,uint8_t zp_db,uint8_t visibility,
    TheronV1SceneInputDispatchState *state,TheronV1SceneDirectionSprite *sprite,
    TheronV1SceneSearchState *search,TheronV1SceneDirectionCheckReceipt *out,
    bool *checked)
{
    if (!current || !current->ready || !idle || !idle->ready ||
        current->jp!=idle->jp || !state || !sprite || !search || !out ||
        !checked || (special && special->visibility!=visibility))
        return THERON_INPUT_IDLE_INVALID;
    TheronV1SceneInputDispatchState next=*state;
    TheronV1SceneDirectionSprite next_sprite=*sprite;
    TheronV1SceneSearchState next_search=*search;
    TheronV1SceneDirectionCheckReceipt receipt;
    TheronV1SceneInputCurrentRoute route=theron_v1_scene_input_current(current,
        dispatch,check,bank,size,special,&next,&next_sprite,&next_search,&receipt);
    if (route==THERON_INPUT_CURRENT_INVALID) return THERON_INPUT_IDLE_INVALID;
    bool did_check=route==THERON_INPUT_CURRENT_IDLE;
    if (!did_check) {
        if (route!=THERON_INPUT_CURRENT_OTHER) return THERON_INPUT_IDLE_OTHER;
        TheronV1SceneInputDispatchRoute d=theron_v1_scene_input_dispatch(dispatch,&next);
        if (d==THERON_INPUT_DISPATCH_INVALID) return THERON_INPUT_IDLE_INVALID;
        if (d!=THERON_INPUT_DISPATCH_IDLE) return THERON_INPUT_IDLE_OTHER;
    }
    TheronV1SceneIdleDispatchState i={.zp_db=zp_db,.mode_290d=next.gate.mode_290d,
        .repeat_2920=next.gate.repeat_2920,.sprite_x_2e7a=next_sprite.sprite_x_2e7a,
        .sprite_y_2e3a=next_sprite.sprite_y_2e3a,
        .sprite_flags_2eba=next_sprite.sprite_flags_2eba,.visibility_2e1c=visibility};
    TheronV1SceneIdleDispatchRoute ir=theron_v1_scene_idle_dispatch(idle,&i);
    if (ir==THERON_IDLE_DISPATCH_INVALID) return THERON_INPUT_IDLE_INVALID;
    next.gate.mode_290d=i.mode_290d;
    next.gate.repeat_2920=i.repeat_2920;
    next_sprite.sprite_x_2e7a=i.sprite_x_2e7a;
    next_sprite.sprite_y_2e3a=i.sprite_y_2e3a;
    next_sprite.sprite_flags_2eba=i.sprite_flags_2eba;
    next.sprite_y_2e3a=i.sprite_y_2e3a;
    if (ir==THERON_IDLE_DISPATCH_SEARCH) {
        next_search.mode_290d=i.mode_290d;
        next_search.packed_2eba=next_sprite.sprite_flags_2eba;
        next_search.coord_2e3a=next_sprite.sprite_y_2e3a;
        next_search.zp_cd=next_sprite.zp_cd;
        if (theron_v1_scene_search_begin(&check->search,&next_search)!=THERON_SEARCH_CHECK)
            return THERON_INPUT_IDLE_INVALID;
        next.gate.aux_290e=next_search.aux_290e;
    }
    *state=next; *sprite=next_sprite; *search=next_search;
    if (did_check) *out=receipt;
    *checked=did_check;
    return ir==THERON_IDLE_DISPATCH_SEARCH?THERON_INPUT_IDLE_SEARCH:THERON_INPUT_IDLE_RETURN;
}
