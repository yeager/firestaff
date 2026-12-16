#include "theron_v1_scene_direction_special.h"
#include "theron_v1_scene_media_internal.h"

bool theron_v1_scene_direction_special_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneDirectionSpecialSource *out)
{
    static const uint8_t jp_code[]={
        0xad,0x7a,0x2e,0xc9,0xff,0xf0,0x17,0xdd,0xa8,0xd5,0x90,0x04,
        0xca,0xca,0x80,0xf7,0xbd,0xa7,0xd5,0x10,0x09,0x29,0x7f,
        0xac,0x1c,0x2e,0xd0,0x02,0xa9,0x06,0x60};
    static const uint8_t us_code[]={
        0xad,0x7b,0x2e,0xc9,0xff,0xf0,0x17,0xdd,0xb6,0xd5,0x90,0x04,
        0xca,0xca,0x80,0xf7,0xbd,0xb5,0xd5,0x10,0x09,0x29,0x7f,
        0xac,0x1d,0x2e,0xd0,0x02,0xa9,0x06,0x60};
    static const uint8_t table[]={0x0c,0xff,0x0b,0xa2,0x8a,0x86,0x89,
        0x71,0x88,0x5e,0x87,0x4b,0x05,0x40};
    bool jp=scene_media_jp(md5);
    TheronV1SceneDirectionSpecialSource s={0};
    uint8_t actual[sizeof jp_code];
    size_t base=(jp?0x81800u:0x82000u)+3u*8192u;
    if (!track || !md5 || !out ||
        (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !scene_media_copy_user(track,size,md5,base+((jp?0xd588u:0xd596u)&8191u),
            actual,sizeof actual) ||
        memcmp(actual,jp?jp_code:us_code,sizeof actual) ||
        !scene_media_copy_user(track,size,md5,base+((jp?0xd5a7u:0xd5b5u)&8191u),
            s.table,sizeof s.table) || memcmp(s.table,table,sizeof table)) return false;
    s.ready=true; s.jp=jp;
    *out=s;
    return true;
}

bool theron_v1_scene_direction_special(
    const TheronV1SceneDirectionSpecialSource *source,
    const uint8_t *table,size_t size,uint8_t sprite_x,uint8_t visibility,
    TheronV1SceneDirectionSpecialResult *out)
{
    if (!source || !source->ready || !table || size!=sizeof source->table ||
        !out || memcmp(table,source->table,size)) return false;
    TheronV1SceneDirectionSpecialResult r={.a=sprite_x,.x=12,.y=2};
    if (sprite_x==0xffu) {
        /* CMP #$FF sets Z/C even though A has its high bit set. */
        r.z=true; r.c=true;
    } else {
        /* At X=0 the authenticated threshold is $FF, so the loop
         * necessarily stops before X could wrap. */
        while (sprite_x>=table[r.x+1u]) r.x=(uint8_t)(r.x-2u);
        r.a=table[r.x];
        r.n=(r.a&0x80u)!=0; r.z=r.a==0;
        if (r.n) {
            r.a &= 0x7fu;
            r.read_visibility=true;
            r.y=visibility;
            if (!visibility) {
                r.a=6; r.n=false; r.z=false;
            } else {
                /* LDY, not A, supplies N/Z at the RTS. */
                r.n=(visibility&0x80u)!=0; r.z=false;
            }
        }
        /* The taken BCC leaves C clear. */
    }
    *out=r;
    return true;
}
