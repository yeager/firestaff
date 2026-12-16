#include "theron_v1_scene_input_current.h"
#include "theron_v1_scene_media_internal.h"

bool theron_v1_scene_input_current_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneInputCurrentSource *out)
{
    static const uint8_t jp_code[]={0x20,0xec,0xd4,0xf0,0x59,0x10,0x56,
        0x20,0x79,0xd4,0xd0,0x51};
    static const uint8_t us_code[]={0x20,0xfa,0xd4,0xf0,0x59,0x10,0x56,
        0x20,0x87,0xd4,0xd0,0x51};
    bool jp=scene_media_jp(md5);
    uint8_t actual[sizeof jp_code];
    if (!track || !md5 || !out ||
        (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !scene_media_copy_user(track,size,md5,(jp?0x81800u:0x82000u)+3u*8192u+
            ((jp?0xd3bcu:0xd3cau)&8191u),actual,sizeof actual) ||
        memcmp(actual,jp?jp_code:us_code,sizeof actual)) return false;
    *out=(TheronV1SceneInputCurrentSource){true,jp};
    return true;
}

TheronV1SceneInputCurrentRoute theron_v1_scene_input_current(
    const TheronV1SceneInputCurrentSource *source,
    const TheronV1SceneInputDispatchSource *dispatch,
    const TheronV1SceneDirectionCheckSource *check,const uint8_t *bank,size_t size,
    const TheronV1SceneDirectionSpecialInputs *special,
    TheronV1SceneInputDispatchState *state,TheronV1SceneDirectionSprite *sprite,
    TheronV1SceneSearchState *search,TheronV1SceneDirectionCheckReceipt *out)
{
    if (!source || !source->ready || !dispatch || !dispatch->ready ||
        !check || !check->ready || source->jp!=dispatch->jp ||
        source->jp!=check->dispatch.coordinates.jp || !state || !sprite ||
        !search || !out || state->sprite_y_2e3a!=sprite->sprite_y_2e3a)
        return THERON_INPUT_CURRENT_INVALID;
    TheronV1SceneInputDispatchState next=*state;
    TheronV1SceneInputDispatchRoute route=theron_v1_scene_input_dispatch(dispatch,&next);
    if (route==THERON_INPUT_DISPATCH_INVALID) return THERON_INPUT_CURRENT_INVALID;
    if (route!=THERON_INPUT_DISPATCH_CHECK_CURRENT) return THERON_INPUT_CURRENT_OTHER;
    TheronV1SceneDirectionSprite next_sprite=*sprite;
    TheronV1SceneDirectionCheckReceipt receipt;
    if (!theron_v1_scene_direction_check_with_special(check,bank,size,
        next.gate.mode_290d,next.gate.aux_290e,special,&next_sprite,&receipt))
        return THERON_INPUT_CURRENT_INVALID;
    next.c7=receipt.c7; next.c8=receipt.c8;
    next.c9=receipt.cpu.c9; next.ca=receipt.cpu.ca;
    next.sprite_y_2e3a=next_sprite.sprite_y_2e3a;
    TheronV1SceneSearchState next_search=*search;
    TheronV1SceneInputCurrentRoute result;
    /* $D3BC: BEQ idle, BPL return, otherwise call $D479. */
    if (!receipt.cpu.a) result=THERON_INPUT_CURRENT_IDLE;
    else if (!(receipt.cpu.a&0x80u)) result=THERON_INPUT_CURRENT_RETURN;
    else {
        next_search.mode_290d=next.gate.mode_290d;
        next_search.packed_2eba=next_sprite.sprite_flags_2eba;
        next_search.coord_2e3a=next_sprite.sprite_y_2e3a;
        next_search.zp_cd=next_sprite.zp_cd;
        if (theron_v1_scene_search_begin(&check->search,&next_search)!=THERON_SEARCH_CHECK)
            return THERON_INPUT_CURRENT_INVALID;
        next.gate.aux_290e=next_search.aux_290e;
        result=THERON_INPUT_CURRENT_SEARCH;
    }
    *state=next; *sprite=next_sprite; *search=next_search; *out=receipt;
    return result;
}
