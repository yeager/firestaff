#include "theron_v1_scene_handler_return.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define RETURN_TAG UINT32_C(0x48525431)
#define RETURN_US_TAG UINT32_C(0x48525432)

static const uint8_t code_0[] = {0xa5,0xb9,0x20,0xe7,0x44,0xa0,0x00,0xa9,0xfe,0x91,0xb7,0xc8,0xa9,0xff,0x91,0xb7,0x68,0x85,0x37,0x68,0x85,0x36,0x60};
static const uint8_t code_1[] = {0x20,0xdd,0x45,0x9a,0xca,0x60};
static const uint8_t code_2[] = {0x85,0xd8,0x84,0xd9,0x68,0x7a,0x85,0xd4,0x84,0xd5,0x18,0x69};
static const uint8_t code_3[] = {0xa4,0xd9,0xa5,0xd8,0x20,0xff,0xff,0x85,0xd8,0x68,0x53,0x40,0xa5};
static const uint8_t code_4[] = {0xa6,0x32,0xa4,0x33,0x5a,0x20,0x8b,0x5d,0x7a,0x84,0x33,0xe6,0xb9,0xa5,0xb9,0xc9,0x1e,0x90,0xd2,0xa6,0x32,0xa4,0x33,0x20};
static const uint8_t code_5[] = {0x85,0xd8,0x84,0xd9,0x68,0x18,0x69,0x01,0x85,0xd4,0x68,0x69,0x00,0x85,0xd5,0xa9,0x45,0x48,0xa9,0x77,0x48,0xa5,0xd5,0x48,0xa5,0xd4,0x48,0xc2,0xb1,0xd4,0x8d,0x71,0x45,0x38,0x65,0xd6,0x85,0xd6,0xa8,0xe9,0x01,0x8d,0x6f,0x45,0xad,0x71,0x45,0x99,0xff,0x22,0xc3,0xbb,0x20,0x00,0x23,0x00,0x00,0xa4,0xd9};
static const uint8_t code_6[] = {0x85,0xd8,0x84,0xd9,0xa4,0xd6,0xb9,0xff,0x22,0x8d,0x98,0x45,0x98,0x38,0xe9,0x02,0x8d,0x94,0x45,0xa5,0xd6,0x18,0xed,0x98,0x45,0x85,0xd6,0xc3,0x00,0x23,0xbb,0x20,0x00,0x00,0xa4};
static const uint8_t code_7[] = {0x20,0x3a,0x45,0x09};

static bool check(const uint8_t *track, size_t size, const char *md5,
    unsigned bank, unsigned address, const uint8_t *expected, size_t length)
{
    uint8_t bytes[64];
    size_t user = (scene_media_jp(md5) ? 0x81800u : 0x82000u) + (bank - 0x68u) * 0x2000u + (address & 0x1fffu);
    return length <= sizeof bytes &&
        scene_media_copy_user(track,size,md5,user,bytes,length) &&
        !memcmp(bytes,expected,length);
}

bool theron_v1_scene_handler_return_read_jp(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneHandlerReturnSource *out)
{
    if (!out || !scene_media_jp(md5) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5))
        return false;
    if (!check(track,size,md5,0x6eu,0xcc70u,code_0,sizeof code_0)) return false;
    if (!check(track,size,md5,0x68u,0x5d8bu,code_1,sizeof code_1)) return false;
    if (!check(track,size,md5,0x68u,0x45ddu,code_2,sizeof code_2)) return false;
    if (!check(track,size,md5,0x68u,0x461bu,code_3,sizeof code_3)) return false;
    if (!check(track,size,md5,0x6au,0xcdb5u,code_4,sizeof code_4)) return false;
    if (!check(track,size,md5,0x68u,0x453au,code_5,sizeof code_5)) return false;
    if (!check(track,size,md5,0x68u,0x4578u,code_6,sizeof code_6)) return false;
    if (!check(track,size,md5,0x6eu,0xca9eu,code_7,sizeof code_7)) return false;
    out->tag = RETURN_TAG;
    return true;
}

/* US relocates the handler calls and self-modifying operands. Verify
 * each corresponding instruction window against the selected track. */
bool theron_v1_scene_handler_return_read_us(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneHandlerReturnSource *out)
{
    if (!out || !md5 ||
        (strcmp(md5,THERON_TRACK02_MD5_US_BIN) && strcmp(md5,THERON_TRACK02_MD5_US_ISO)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    uint8_t c0[sizeof code_0], c1[sizeof code_1], c4[sizeof code_4];
    uint8_t c5[sizeof code_5], c6[sizeof code_6], c7[sizeof code_7];
    memcpy(c0,code_0,sizeof c0); c0[3]=0xed;
    memcpy(c1,code_1,sizeof c1); c1[1]=0xe3;
    memcpy(c4,code_4,sizeof c4); c4[6]=0x8d;
    memcpy(c5,code_5,sizeof c5);
    c5[19]=0x7d; c5[31]=0x77; c5[42]=0x75; c5[45]=0x77;
    memcpy(c6,code_6,sizeof c6);
    c6[10]=0x9e; c6[17]=0x9a; c6[23]=0x9e;
    memcpy(c7,code_7,sizeof c7); c7[1]=0x40;
    if (!check(track,size,md5,0x6e,0xcc70,c0,sizeof c0) ||
        !check(track,size,md5,0x68,0x5d8d,c1,sizeof c1) ||
        !check(track,size,md5,0x68,0x45e3,code_2,sizeof code_2) ||
        !check(track,size,md5,0x68,0x4621,code_3,sizeof code_3) ||
        !check(track,size,md5,0x6a,0xcdc8,c4,sizeof c4) ||
        !check(track,size,md5,0x68,0x4540,c5,sizeof c5) ||
        !check(track,size,md5,0x68,0x457e,c6,sizeof c6) ||
        !check(track,size,md5,0x6e,0xca9e,c7,sizeof c7)) return false;
    out->tag=RETURN_US_TAG;
    return true;
}

static bool handler_return(const TheronV1SceneHandlerReturnSource *source,
    uint16_t saved_handle, uint8_t saved_y, uint8_t saved_cursor,
    TheronV1SceneHandlerReturn *out, uint32_t tag)
{
    if (!source || source->tag != tag || !out ||
        saved_handle == 0xfffeu || saved_handle == 0xffffu ||
        ((saved_handle >> 10) & 15u) != 6u || saved_cursor >= 30u)
        return false;
    TheronV1SceneHandlerReturn result;
    result.handle = saved_handle;
    result.pose_y = saved_y;
    result.cursor = (uint8_t)(saved_cursor + 1u);
    result.scan_again = result.cursor < 0x1eu;
    *out = result;
    return true;
}

bool theron_v1_scene_handler_return_jp(const TheronV1SceneHandlerReturnSource *s,
    uint16_t h,uint8_t y,uint8_t cursor,TheronV1SceneHandlerReturn *out)
{ return handler_return(s,h,y,cursor,out,RETURN_TAG); }

bool theron_v1_scene_handler_return_us(const TheronV1SceneHandlerReturnSource *s,
    uint16_t h,uint8_t y,uint8_t cursor,TheronV1SceneHandlerReturn *out)
{ return handler_return(s,h,y,cursor,out,RETURN_US_TAG); }
