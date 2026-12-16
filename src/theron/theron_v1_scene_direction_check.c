#include "theron_v1_scene_direction_check.h"
#include "theron_v1_scene_media_internal.h"

bool theron_v1_scene_direction_check_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneDirectionCheckSource *out)
{
    static const uint8_t direct[]={0xad,0x0d,0x29,0xf0,0x0d,0xc9,0x0d,0x90,0x20};
    static const uint8_t setup_jp[]={
        0x0a,0xaa,0xbd,0xce,0x77,0x85,0xc5,0xbd,0xcf,0x77,0x85,0xc6,
        0xa0,1,0xb1,0xc5,0x85,0xc7,0xc8,0xb1,0xc5,0xc9,0xfe,0xd0,6,
        0xa2,0x0c,0x44,0x56,0xa0,2,0x85,0xc8,0xae,0x0e,0x29};
    static const uint8_t setup_us[]={
        0x0a,0xaa,0xbd,0xdc,0x77,0x85,0xc5,0xbd,0xdd,0x77,0x85,0xc6,
        0xa0,1,0xb1,0xc5,0x85,0xc7,0xc8,0xb1,0xc5,0xc9,0xfe,0xd0,6,
        0xa2,0x0c,0x44,0x56,0xa0,2,0x85,0xc8,0xae,0x0e,0x29};
    TheronV1SceneDirectionCheckSource s={0};
    uint8_t actual[sizeof setup_jp];
    if (!out || !theron_v1_scene_direction_dispatch_read(track,size,md5,&s.dispatch) ||
        !theron_v1_scene_search_source_read(track,size,md5,&s.search) ||
        !theron_v1_scene_turn_source_read(track,size,md5,&s.turn)) return false;
    bool jp=s.dispatch.coordinates.jp;
    size_t bank=(jp?0x81800u:0x82000u)+3u*8192u;
    if (!scene_media_copy_user(track,size,md5,
            bank+((jp?0xd4ecu:0xd4fau)&8191u),actual,sizeof direct) ||
        memcmp(actual,direct,sizeof direct) ||
        !scene_media_copy_user(track,size,md5,
            bank+((jp?0xd515u:0xd523u)&8191u),actual,sizeof setup_jp) ||
        memcmp(actual,jp?setup_jp:setup_us,sizeof setup_jp)) return false;
    s.ready=true;
    *out=s;
    return true;
}

bool theron_v1_scene_direction_check_with_special(const TheronV1SceneDirectionCheckSource *s,
    const uint8_t *bank,size_t size,uint8_t mode,uint8_t aux,
    const TheronV1SceneDirectionSpecialInputs *special,
    TheronV1SceneDirectionSprite *sprite,TheronV1SceneDirectionCheckReceipt *out)
{
    if (!s || !s->ready || !bank || size!=8192u || !mode || mode>12u ||
        !sprite || !out) return false;
    size_t offset=(s->dispatch.coordinates.jp?0x17ceu:0x17dcu)+2u*mode;
    uint16_t pointer=(uint16_t)(bank[offset] | (uint16_t)bank[offset+1]<<8);
    if (pointer<0x6000u || pointer>0x7f00u) return false;
    const uint8_t *window=bank+(pointer&8191u);
    uint8_t c8=window[2];
    if (c8==0xfeu) {
        TheronV1SceneDirectionSpecialResult result;
        if (!special || !special->source ||
            special->source->jp!=s->dispatch.coordinates.jp ||
            special->sprite_x!=sprite->sprite_x_2e7a ||
            !theron_v1_scene_direction_special(special->source,
                special->live_table,special->table_size,special->sprite_x,
                special->visibility,&result)) return false;
        /* $D532 reloads Y=2; $D534 stores the returned A to C8.
         * $D536 reloads X from aux. The coordinate reader starts at Y=2. */
        c8=result.a;
    }
    TheronV1SceneCoordinateResult coords;
    TheronV1SceneCoordinateRoute route=theron_v1_scene_direction_coordinates(
        &s->dispatch.coordinates,window,256,&coords);
    if (route==THERON_COORDINATES_INVALID) return false;
    TheronV1SceneDirectionSprite next=*sprite;
    TheronV1SceneDirectionCheckReceipt receipt={.pointer=pointer,
        .c7=window[1],.c8=c8};
    if (route==THERON_COORDINATES_RETURN) {
        receipt.cpu=(TheronV1SceneDirectionDispatch){coords.c9,coords.ca,aux,coords.y,0};
    } else if (theron_v1_scene_direction_dispatch(&s->dispatch,window,256,
        &coords,aux,&next,&receipt.cpu)==THERON_DIRECTION_DISPATCH_INVALID) return false;
    *sprite=next;
    *out=receipt;
    return true;
}

bool theron_v1_scene_direction_check(const TheronV1SceneDirectionCheckSource *s,
    const uint8_t *bank,size_t size,uint8_t mode,uint8_t aux,
    TheronV1SceneDirectionSprite *sprite,TheronV1SceneDirectionCheckReceipt *out)
{
    return theron_v1_scene_direction_check_with_special(s,bank,size,mode,aux,
        NULL,sprite,out);
}

static TheronV1SceneSearchCheck search_result(uint8_t a)
{
    return (a&0x80u)?THERON_SEARCH_NEGATIVE:
        a?THERON_SEARCH_NONZERO:THERON_SEARCH_IS_ZERO;
}

TheronV1SceneSearchRoute theron_v1_scene_direction_search_check_with_special(
    const TheronV1SceneDirectionCheckSource *s,const uint8_t *bank,size_t size,
    const TheronV1SceneDirectionSpecialInputs *special,
    TheronV1SceneSearchState *state,TheronV1SceneDirectionSprite *sprite,
    TheronV1SceneDirectionCheckReceipt *out)
{
    if (!s || !s->ready || !state || !sprite || !out ||
        state->zp_cd!=sprite->zp_cd || state->coord_2e3a!=sprite->sprite_y_2e3a ||
        state->packed_2eba!=sprite->sprite_flags_2eba) return THERON_SEARCH_INVALID;
    TheronV1SceneSearchState next=*state;
    TheronV1SceneDirectionSprite next_sprite=*sprite;
    TheronV1SceneDirectionCheckReceipt receipt;
    if (!theron_v1_scene_direction_check_with_special(s,bank,size,next.mode_290d,
            next.aux_290e,special,&next_sprite,&receipt)) return THERON_SEARCH_INVALID;
    next.zp_cd=next_sprite.zp_cd;
    next.coord_2e3a=next_sprite.sprite_y_2e3a;
    next.packed_2eba=next_sprite.sprite_flags_2eba;
    TheronV1SceneSearchRoute route=theron_v1_scene_search_resume(
        &s->search,&next,search_result(receipt.cpu.a));
    if (route==THERON_SEARCH_INVALID) return route;
    *state=next;
    *sprite=next_sprite;
    *out=receipt;
    return route;
}

TheronV1SceneTurnRoute theron_v1_scene_direction_turn_check_with_special(
    const TheronV1SceneDirectionCheckSource *s,const uint8_t *bank,size_t size,
    const TheronV1SceneDirectionSpecialInputs *special,
    TheronV1SceneTurnState *state,TheronV1SceneDirectionSprite *sprite,
    TheronV1SceneDirectionCheckReceipt *out)
{
    if (!s || !s->ready || !state || !sprite || !out) return THERON_TURN_INVALID;
    TheronV1SceneTurnState next=*state;
    TheronV1SceneDirectionSprite next_sprite=*sprite;
    TheronV1SceneDirectionCheckReceipt receipt;
    if (!theron_v1_scene_direction_check_with_special(s,bank,size,next.mode_290d,
            next.aux_290e,special,&next_sprite,&receipt)) return THERON_TURN_INVALID;
    next.zp_c7=receipt.c7;
    next.zp_c8=receipt.c8;
    TheronV1SceneTurnCheck check=(receipt.cpu.a&0x80u)?THERON_CHECK_NEGATIVE:
        receipt.cpu.a?THERON_CHECK_NONZERO:THERON_CHECK_ZERO;
    TheronV1SceneTurnRoute route=theron_v1_scene_turn_finish(&s->turn,&next,check);
    if (route==THERON_TURN_INVALID) return route;
    *state=next;
    *sprite=next_sprite;
    *out=receipt;
    return route;
}

TheronV1SceneSearchRoute theron_v1_scene_direction_search_check(
    const TheronV1SceneDirectionCheckSource *s,const uint8_t *bank,size_t size,
    TheronV1SceneSearchState *state,TheronV1SceneDirectionSprite *sprite,
    TheronV1SceneDirectionCheckReceipt *out)
{
    return theron_v1_scene_direction_search_check_with_special(s,bank,size,NULL,
        state,sprite,out);
}

TheronV1SceneTurnRoute theron_v1_scene_direction_turn_check(
    const TheronV1SceneDirectionCheckSource *s,const uint8_t *bank,size_t size,
    TheronV1SceneTurnState *state,TheronV1SceneDirectionSprite *sprite,
    TheronV1SceneDirectionCheckReceipt *out)
{
    return theron_v1_scene_direction_turn_check_with_special(s,bank,size,NULL,
        state,sprite,out);
}
