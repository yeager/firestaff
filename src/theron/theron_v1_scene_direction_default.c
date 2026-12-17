#include "theron_v1_scene_direction_default.h"
#include "theron_v1_scene_media_internal.h"

bool theron_v1_scene_direction_default_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneDirectionDefaultSource *out)
{
    static const uint8_t jp_code[]={
        0xad,0x0d,0x29,0xf0,0x0d,0xc9,0x0d,0x90,0x20,0xa6,0xdb,0xd0,0x1c,
        0xa9,0,0x8d,0x0d,0x29,0xa9,2,0x85,0xc9,0xa2,0x0c,0x20,0x88,0xd5,
        0x85,0xc8,0xa9,0xff,0x85,0xc7,0x85,0xca,0xa9,0x50,0x8d,0x11,0x29,0x60};
    static const uint8_t us_code[]={
        0xad,0x0d,0x29,0xf0,0x0d,0xc9,0x0d,0x90,0x20,0xa6,0xdb,0xd0,0x1c,
        0xa9,0,0x8d,0x0d,0x29,0xa9,2,0x85,0xc9,0xa2,0x0c,0x20,0x96,0xd5,
        0x85,0xc8,0xa9,0xff,0x85,0xc7,0x85,0xca,0xa9,0x50,0x8d,0x11,0x29,0x60};
    TheronV1SceneDirectionDefaultSource s={0};
    uint8_t actual[sizeof jp_code];
    if (!out || !theron_v1_scene_direction_special_read(track,size,md5,&s.special))
        return false;
    s.jp=s.special.jp;
    size_t offset=(s.jp?0x81800u:0x82000u)+3u*8192u+((s.jp?0xd4ecu:0xd4fau)&8191u);
    if (!scene_media_copy_user(track,size,md5,offset,actual,sizeof actual) ||
        memcmp(actual,s.jp?jp_code:us_code,sizeof actual)) return false;
    s.ready=true; *out=s;
    return true;
}

bool theron_v1_scene_direction_check_default(
    const TheronV1SceneDirectionDefaultInputs *in,uint8_t *mode,
    TheronV1SceneDirectionSprite *sprite,TheronV1SceneDirectionCheckReceipt *out)
{
    if (!in || !in->source || !in->source->ready || !mode || !sprite || !out ||
        (*mode && (*mode<0x0du || in->db))) return false;
    TheronV1SceneDirectionSpecialResult r;
    if (!theron_v1_scene_direction_special(&in->source->special,in->table,
            in->table_size,sprite->sprite_x_2e7a,in->visibility,&r)) return false;
    TheronV1SceneDirectionCheckReceipt receipt={
        .pointer=0,.c7=0xff,.c8=r.a,
        .cpu={.c9=2,.ca=0xff,.x=r.x,.y=r.read_visibility?r.y:in->entry_y,.a=0x50}
    };
    *mode=0;
    sprite->last_2911=0x50;
    *out=receipt;
    return true;
}
