#include "theron_v1_scene_collision_gate.h"
#include "theron_v1_scene_media_internal.h"

#define GATE_TAG UINT32_C(0x43474131)

static bool check(const uint8_t *track, size_t size, const char *md5,
    unsigned address, const uint8_t *expected, size_t n)
{
    uint8_t actual[64];
    size_t off=(scene_media_jp(md5)?0x81800u:0x82000u)+5u*8192u+
        (address&8191u);
    return n<=sizeof actual && scene_media_copy_user(track,size,md5,off,actual,n) &&
        !memcmp(actual,expected,n);
}

bool theron_v1_scene_collision_gate_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneCollisionGateSource *out)
{
    static const uint8_t producer[]={0x85,0xb5,0x29,0xe0,0x85,0xb4,0xc9,0x60,0xd0,0x1c};
    static const uint8_t gate[]={
        0x64,0xb6,0xa5,0xb4,0xc9,0x00,0xd0,0x05,0xe6,0xb6,0x4c,0x46,0xce,
        0xc9,0x80,0xd0,0x14,0xa5,0xb5,0x29,0x07,0xc9,0x00,0xf0,0x0a,
        0xc9,0x01,0xf0,0x06,0xc9,0x05,0xf0,0x02,0xe6,0xb6,0x80,0x0c,
        0xc9,0xc0,0xd0,0x08,0xa5,0xb5,0x29,0x05,0xd0,0x02,0xe6,0xb6,
        0xa5,0xda,0xf0,0x50,0xa5,0xb6,0xf0,0x35
    };
    static const uint8_t branch[]={0xa5,0xb6,0xf0,0x06,0x20,0x3a,0xcc,0x07,0x3d,0x60};
    if (!track || !md5 || !out ||
        (!scene_media_jp(md5) && strcmp(md5,THERON_TRACK02_MD5_US_BIN) &&
            !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !check(track,size,md5,0xcdef,producer,sizeof producer) ||
        !check(track,size,md5,0xce15,gate,sizeof gate) ||
        !check(track,size,md5,0xce9a,branch,sizeof branch)) return false;
    *out=(TheronV1SceneCollisionGateSource){GATE_TAG};
    return true;
}

bool theron_v1_scene_collision_gate(
    const TheronV1SceneCollisionGateSource *source, uint8_t tile, uint8_t da,
    TheronV1SceneCollisionGateResult *out)
{
    if (!source || source->tag!=GATE_TAG || !out || (tile&0xe0u)==0x60u)
        return false;
    uint8_t cls=tile&0xe0u, flag=0;
    if (cls==0) flag=1;
    else if (cls==0x80u) {
        uint8_t low=tile&7u;
        flag=(uint8_t)(low!=0 && low!=1 && low!=5);
    } else if (cls==0xc0u) flag=(uint8_t)((tile&5u)==0);
    uint16_t next=da ? (flag?0xce4eu:0xce83u) : (flag?0xce9eu:0xcea4u);
    *out=(TheronV1SceneCollisionGateResult){cls,flag,next};
    return true;
}
