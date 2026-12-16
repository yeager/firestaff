#include "theron_v1_scene_input_search.h"

TheronV1SceneSearchRoute theron_v1_scene_input_search_step(
    const TheronV1SceneDirectionCheckSource *source,const uint8_t *bank,size_t size,
    const TheronV1SceneDirectionSpecialInputs *special,
    TheronV1SceneInputDispatchState *state,TheronV1SceneDirectionSprite *sprite,
    TheronV1SceneSearchState *search,TheronV1SceneInputSearchReceipt *out)
{
    if (!source || !source->ready || !state || !sprite || !search || !out ||
        state->gate.mode_290d!=search->mode_290d ||
        state->gate.aux_290e!=search->aux_290e ||
        state->sprite_y_2e3a!=sprite->sprite_y_2e3a)
        return THERON_SEARCH_INVALID;
    TheronV1SceneInputDispatchState next=*state;
    TheronV1SceneDirectionSprite next_sprite=*sprite;
    TheronV1SceneSearchState next_search=*search;
    TheronV1SceneInputSearchReceipt receipt={0};
    TheronV1SceneSearchRoute route=theron_v1_scene_direction_search_check_with_special(
        source,bank,size,special,&next_search,&next_sprite,&receipt.check);
    if (route==THERON_SEARCH_INVALID) return route;
    next.gate.mode_290d=next_search.mode_290d;
    next.gate.aux_290e=next_search.aux_290e;
    next.c7=receipt.check.c7;
    next.c8=receipt.check.c8;
    next.c9=receipt.check.cpu.c9;
    next.ca=receipt.check.cpu.ca;
    next.sprite_y_2e3a=next_sprite.sprite_y_2e3a;
    if (route==THERON_SEARCH_ZERO || route==THERON_SEARCH_ONE ||
        route==THERON_SEARCH_TAIL_RESULT) {
        receipt.returned=true;
        receipt.return_a=route==THERON_SEARCH_ZERO?0u:
            route==THERON_SEARCH_ONE?1u:receipt.check.cpu.a;
    }
    *state=next; *sprite=next_sprite; *search=next_search; *out=receipt;
    return route;
}
