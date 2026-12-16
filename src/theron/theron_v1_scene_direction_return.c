#include "theron_v1_scene_direction_return.h"
#include "theron_v1_scene_media_internal.h"

bool theron_v1_scene_direction_return_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneDirectionReturnSource *out)
{
    static const uint8_t call_jp[]={0x44,0x7b,0x80,0x6a};
    static const uint8_t call_us[]={0x44,0x7b,0x80,0x6a};
    static const uint8_t tail[]={0xee,0x27,0x29,0x80,0x09};
    static const uint8_t irq_jp[]={0x20,0x6b,0xd2,0x80,0x06};
    static const uint8_t irq_us[]={0x20,0x79,0xd2,0x80,0x06};
    bool jp=scene_media_jp(md5);
    uint8_t actual[5],rts;
    if (!track || !md5 || !out ||
        (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    size_t base=jp?0x81800u:0x82000u;
    size_t bank=base+3u*8192u;
    if (!scene_media_copy_user(track,size,md5,bank+((jp?0xd27cu:0xd28au)&8191u),
            actual,sizeof call_jp) || memcmp(actual,jp?call_jp:call_us,sizeof call_jp) ||
        !scene_media_copy_user(track,size,md5,bank+((jp?0xd2eau:0xd2f8u)&8191u),
            actual,sizeof tail) || memcmp(actual,tail,sizeof tail) ||
        !scene_media_copy_user(track,size,md5,bank+((jp?0xd2f8u:0xd306u)&8191u),
            &rts,1) || rts!=0x60u ||
        !scene_media_copy_user(track,size,md5,base+((jp?0x471du:0x4723u)&8191u),
            actual,sizeof irq_jp) || memcmp(actual,jp?irq_jp:irq_us,sizeof irq_jp))
        return false;
    *out=(TheronV1SceneDirectionReturnSource){true,jp};
    return true;
}

TheronV1SceneLiveIrqResult theron_v1_scene_direction_return_irq(
    const TheronV1SceneDirectionReturnSource *source,TheronV1SceneLiveIrq *irq,
    const TheronV1SceneInputDispatchState *state,const TheronV1SceneDirectionSprite *sprite)
{
    if (!source || !source->ready || !irq || !irq->pad || !irq->sprites ||
        !state || !sprite || state->sprite_y_2e3a!=sprite->sprite_y_2e3a)
        return THERON_LIVE_IRQ_INVALID;
    TheronV1SceneLiveIrq next=*irq;
    TheronV1SceneJoypadIrq pad=*irq->pad;
    TheronV1SceneSpriteIrq sprites=*irq->sprites;
    next.pad=&pad; next.sprites=&sprites;
    /* $D2EA increments $2927 before the RTS. The caller's live
     * source shadows are then visible to $4728/$472E. */
    ++sprites.partial_2927;
    sprites.x_low[0]=sprite->sprite_x_2e7a;
    sprites.y_low[0]=sprite->sprite_y_2e3a;
    sprites.flags[0]=sprite->sprite_flags_2eba;
    pad.mode_290d=state->gate.mode_290d;
    pad.byte_2920=state->gate.repeat_2920;
    pad.zp_c7=state->c7; pad.zp_c9=state->c9; pad.zp_cb=state->cb;
    pad.zp_cd=sprite->zp_cd;
    TheronV1SceneLiveIrqResult route=theron_v1_scene_live_irq_after_d26b(&next);
    if (route==THERON_LIVE_IRQ_INVALID) return route;
    TheronV1SceneJoypadIrq *live_pad=irq->pad;
    TheronV1SceneSpriteIrq *live_sprites=irq->sprites;
    *live_pad=pad; *live_sprites=sprites;
    if (route!=THERON_LIVE_IRQ_DONE) {
        next.pad=live_pad; next.sprites=live_sprites;
    }
    *irq=next;
    return route;
}
