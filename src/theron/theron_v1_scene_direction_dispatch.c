#include "theron_v1_scene_direction_dispatch.h"
#include "theron_v1_scene_media_internal.h"

bool theron_v1_scene_direction_dispatch_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneDirectionDispatchSource *out)
{
    static const uint8_t jp_data[]={
        0xc8,0xc8,0xb1,0xc5,0x30,0x31,0x48,0x88,0xb1,0xc5,0x85,0xcd,
        0x0a,0x8d,0x3a,0x2e,0x08,0xad,0xba,0x2e,0x4a,0x28,0x2a,0x8d,
        0xba,0x2e,0x88,0xb1,0xc5,0x8d,0x11,0x29,0x68,0xc9,0x40,0x08,
        0x0a,0x28,0x6a,0xc2,0x18,0x71,0xc5,0x8d,0x7a,0x2e,0xa9,1,0x60};
    static const uint8_t us_data[]={
        0xc8,0xc8,0xb1,0xc5,0x30,0x31,0x48,0x88,0xb1,0xc5,0x85,0xcd,
        0x0a,0x8d,0x3b,0x2e,0x08,0xad,0xbb,0x2e,0x4a,0x28,0x2a,0x8d,
        0xbb,0x2e,0x88,0xb1,0xc5,0x8d,0x11,0x29,0x68,0xc9,0x40,0x08,
        0x0a,0x28,0x6a,0xc2,0x18,0x71,0xc5,0x8d,0x7b,0x2e,0xa9,1,0x60};
    static const uint8_t skip[]={0xc8,0xc8,0xc8,0xca,0x80,0xbd,0x60};
    TheronV1SceneDirectionDispatchSource s={0};
    uint8_t actual[sizeof jp_data];
    if (!out || !theron_v1_scene_coordinate_source_read(track,size,md5,
            &s.coordinates)) return false;
    bool jp=s.coordinates.jp;
    size_t bank=(jp?0x81800u:0x82000u)+3u*8192u;
    if (!scene_media_copy_user(track,size,md5,
            bank+((jp?0xd550u:0xd55eu)&8191u),actual,sizeof jp_data) ||
        memcmp(actual,jp?jp_data:us_data,sizeof jp_data) ||
        !scene_media_copy_user(track,size,md5,
            bank+((jp?0xd581u:0xd58fu)&8191u),actual,sizeof skip) ||
        memcmp(actual,skip,sizeof skip)) return false;
    s.ready=true;
    *out=s;
    return true;
}

TheronV1SceneDirectionDispatchRoute theron_v1_scene_direction_dispatch(
    const TheronV1SceneDirectionDispatchSource *source,
    const uint8_t *window,size_t size,const TheronV1SceneCoordinateResult *c,
    uint8_t x,TheronV1SceneDirectionSprite *sprite,
    TheronV1SceneDirectionDispatch *out)
{
    if (!source || !source->ready || !source->coordinates.ready || !window ||
        size!=256u || !c || !sprite || !out || !c->records ||
        !c->control || c->control==0xffu || window[c->y]!=c->control ||
        window[(uint8_t)(c->y-2u)]!=c->c9 ||
        window[(uint8_t)(c->y-1u)]!=c->ca)
        return THERON_DIRECTION_DISPATCH_INVALID;
    uint8_t y=c->y, control=c->control, c9=c->c9, ca=c->ca;
    /* X only decreases on the pair-skip branch. At each X there are at
     * most 256 distinct Y positions before a repeated source state. */
    for (unsigned step=0;step<65536u;++step) {
        if (!x) {
            uint8_t packed=window[(uint8_t)(y+2u)];
            y=(uint8_t)(y+2u);
            if (packed&0x80u) {
                *out=(TheronV1SceneDirectionDispatch){c9,ca,x,y,packed};
                return THERON_DIRECTION_DISPATCH_RETURN;
            }
            uint8_t coord=window[(uint8_t)(y-1u)];
            uint8_t transformed=(uint8_t)((packed&0x7fu) |
                (packed>=0x40u?0x80u:0));
            sprite->zp_cd=coord;
            sprite->sprite_y_2e3a=(uint8_t)(coord<<1u);
            sprite->sprite_flags_2eba=(uint8_t)((sprite->sprite_flags_2eba&0xfeu) |
                (coord>>7u));
            sprite->last_2911=control;
            sprite->sprite_x_2e7a=(uint8_t)(transformed+window[0]);
            *out=(TheronV1SceneDirectionDispatch){c9,ca,x,0,1};
            return THERON_DIRECTION_DISPATCH_SPRITE_WRITTEN;
        }
        /* $D581 advances Y three times and decrements X. $D544
         * then reads a control byte. $FF resumes at $D539 with the current Y. */
        y=(uint8_t)(y+3u);
        --x;
        control=window[y];
        while (control==0xffu) {
            /* The global bound also covers a run of $FF records. */
            if (++step>=65536u) return THERON_DIRECTION_DISPATCH_INVALID;
            c9=window[++y];
            ca=window[++y];
            control=window[++y];
        }
        if (!control) {
            *out=(TheronV1SceneDirectionDispatch){c9,ca,x,y,0};
            return THERON_DIRECTION_DISPATCH_RETURN;
        }
    }
    return THERON_DIRECTION_DISPATCH_INVALID;
}
