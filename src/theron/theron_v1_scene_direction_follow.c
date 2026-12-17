#include "theron_v1_scene_direction_follow.h"
#include "theron_v1_scene_media_internal.h"

bool theron_v1_scene_direction_follow_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneDirectionFollowSource *out)
{
    static const uint8_t current_jp[]={0x20,0xec,0xd4,0xf0,0x59,0x10,0x56,
        0x20,0x79,0xd4,0xd0,0x51};
    static const uint8_t current_us[]={0x20,0xfa,0xd4,0xf0,0x59,0x10,0x56,
        0x20,0x87,0xd4,0xd0,0x51};
    static const uint8_t idle_jp[]={0xa5,0xdb,0xf0,0x22,0xad,0xba,0x2e,0x29,1,
        0xd0,0x10,0xae,0x3a,0x2e,0xe0,0xde,0xb0,9,0xa9,0x0d,0xe0,0xaa,
        0xb0,8,0x1a,0x80,5,0xa2,0x18,0x20,0x88,0xd5,0x8d,0x0d,0x29,0x4c,0x79,0xd4};
    static const uint8_t idle_us[]={0xa5,0xdb,0xf0,0x22,0xad,0xbb,0x2e,0x29,1,
        0xd0,0x10,0xae,0x3b,0x2e,0xe0,0xde,0xb0,9,0xa9,0x0d,0xe0,0xaa,
        0xb0,8,0x1a,0x80,5,0xa2,0x18,0x20,0x96,0xd5,0x8d,0x0d,0x29,0x4c,0x87,0xd4};
    TheronV1SceneDirectionFollowSource s={0};
    uint8_t actual[sizeof idle_jp];
    if (!out || !theron_v1_scene_direction_sub312_read(track,size,md5,&s.sub312) ||
        !theron_v1_scene_input_dispatch_read(track,size,md5,&s.dispatch)) return false;
    s.jp=s.sub312.jp;
    if (s.jp!=s.dispatch.jp) return false;
    size_t base=(s.jp?0x81800u:0x82000u)+3u*8192u;
    if (!scene_media_copy_user(track,size,md5,base+((s.jp?0xd3bcu:0xd3cau)&8191u),
            actual,sizeof current_jp) || memcmp(actual,s.jp?current_jp:current_us,sizeof current_jp) ||
        !scene_media_copy_user(track,size,md5,base+((s.jp?0xd41au:0xd428u)&8191u),
            actual,sizeof idle_jp) || memcmp(actual,s.jp?idle_jp:idle_us,sizeof idle_jp))
        return false;
    s.ready=true; *out=s;
    return true;
}

enum { CHECK=1,SPECIAL,SEARCH,TAIL,DONE };
static bool valid(const TheronV1SceneDirectionFollowSource *s,
    const TheronV1SceneDirectionFollowState *v,const TheronV1SceneDirectionFollow *c)
{
    return s && s->ready && v && c && v->input.sprite_y_2e3a==v->sprite.sprite_y_2e3a;
}

static TheronV1SceneDirectionFollowRoute idle(
    TheronV1SceneDirectionFollowState *v,TheronV1SceneDirectionFollow *c)
{
    if (!v->zp_db) {
        v->input.gate.mode_290d=0;
        v->input.gate.repeat_2920=0;
        if (v->sprite.sprite_x_2e7a<0x2e) v->sprite.sprite_x_2e7a=0x2e;
        bool reset=(v->sprite.sprite_flags_2eba&1u) || v->sprite.sprite_y_2e3a>=0xdeu;
        if (reset) {
            v->sprite.sprite_flags_2eba=0;
            v->sprite.sprite_y_2e3a=v->input.sprite_y_2e3a=0xde;
        }
        c->stage=DONE; c->return_a=v->sprite.sprite_y_2e3a;
        return THERON_FOLLOW_RETURN;
    }
    if ((v->sprite.sprite_flags_2eba&1u) || v->sprite.sprite_y_2e3a>=0xdeu) {
        c->stage=SPECIAL;
        return THERON_FOLLOW_CALL_D588;
    }
    v->input.gate.mode_290d=v->sprite.sprite_y_2e3a<0xaau?0x0e:0x0d;
    c->stage=TAIL;
    return THERON_FOLLOW_TAIL_SEARCH;
}

TheronV1SceneDirectionFollowRoute theron_v1_scene_direction_follow_current(
    const TheronV1SceneDirectionFollowSource *s,TheronV1SceneDirectionFollowState *v,
    TheronV1SceneDirectionFollow *c)
{
    if (!valid(s,v,c) || c->stage) return THERON_FOLLOW_INVALID;
    *c=(TheronV1SceneDirectionFollow){v,CHECK,0};
    return THERON_FOLLOW_CALL_D4EC;
}

TheronV1SceneDirectionFollowRoute theron_v1_scene_direction_follow_idle(
    const TheronV1SceneDirectionFollowSource *s,TheronV1SceneDirectionFollowState *v,
    TheronV1SceneDirectionFollow *c)
{
    if (!valid(s,v,c) || c->stage) return THERON_FOLLOW_INVALID;
    *c=(TheronV1SceneDirectionFollow){v,0,0};
    return idle(v,c);
}

TheronV1SceneDirectionFollowRoute theron_v1_scene_direction_follow_check(
    const TheronV1SceneDirectionFollowSource *s,TheronV1SceneDirectionFollowState *v,
    TheronV1SceneDirectionFollow *c,uint8_t a,bool n,bool z)
{
    if (!valid(s,v,c) || c->state!=v || c->stage!=CHECK) return THERON_FOLLOW_INVALID;
    if (z) return idle(v,c);
    if (!n) {
        c->stage=DONE; c->return_a=a;
        return THERON_FOLLOW_RETURN;
    }
    c->stage=SEARCH;
    return THERON_FOLLOW_SEARCH;
}

TheronV1SceneDirectionFollowRoute theron_v1_scene_direction_follow_special(
    const TheronV1SceneDirectionFollowSource *s,TheronV1SceneDirectionFollowState *v,
    TheronV1SceneDirectionFollow *c,uint8_t a)
{
    if (!valid(s,v,c) || c->state!=v || c->stage!=SPECIAL) return THERON_FOLLOW_INVALID;
    v->input.gate.mode_290d=a;
    c->stage=TAIL;
    return THERON_FOLLOW_TAIL_SEARCH;
}

TheronV1SceneDirectionFollowRoute theron_v1_scene_direction_follow_search(
    const TheronV1SceneDirectionFollowSource *s,TheronV1SceneDirectionFollowState *v,
    TheronV1SceneDirectionFollow *c,uint8_t a,bool z)
{
    if (!valid(s,v,c) || c->state!=v || (c->stage!=SEARCH && c->stage!=TAIL))
        return THERON_FOLLOW_INVALID;
    bool tail=c->stage==TAIL;
    c->stage=DONE;
    if (!tail && z) return THERON_FOLLOW_POST_SEARCH;
    c->return_a=a;
    return THERON_FOLLOW_RETURN;
}
