#include "theron_v1_scene_command_target.h"
#include "theron_v1_scene_media_internal.h"

#define COMMAND_TAG UINT32_C(0x43544731)

static bool check(const uint8_t *track, size_t size, const char *md5,
    unsigned bank, unsigned address, const uint8_t *expected, size_t n,
    uint8_t *copy)
{
    uint8_t actual[96];
    size_t off = (scene_media_jp(md5) ? 0x81800u : 0x82000u) +
        bank * 8192u + (address & 8191u);
    if (n > sizeof actual ||
        !scene_media_copy_user(track, size, md5, off, actual, n) ||
        (expected && memcmp(actual, expected, n))) return false;
    if (copy) memcpy(copy, actual, n);
    return true;
}

bool theron_v1_scene_command_target_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneCommandTargetSource *out)
{
    uint8_t code[] = {
        0xa5,0xbb,0x38,0xe9,3,0x85,0xb8,0x18,0x69,2,0xaa,0x20,0x71,0x4d,
        0xa6,0x40,0x86,0xba,0xa4,0x41,0x84,0xb9,0x20,0xf1,0x50,0xaa,
        0x29,0xe0,0x85,0xb7,0xc9,0x60,0xd0,0x0c,0xa5,0xb8,0xc9,2,0xd0,
        6,0x8a,0x29,4,0x4c,0xef,0xcc,0xa9,3,0x20,0xe7,0x44,0xa6,0xb8,
        0xbd,0xc6,0x77,0x85,0x2f,0xbd,0xca,0x77,0x85,0x30,0xa5,0x3f,
        0xa6,0xba,0xa4,0xb9,0x20,0x6a,0x50,0x86,0xba,0x84,0xb9,0x20,
        0xf1,0x50
    };
    static const uint8_t trampoline[] = {0x85,0xbb};
    static const uint8_t dispatch[] = {0x20,0xb0,0xd3};
    static const uint8_t jump[] = {0x4c,0x87,0xcd};
    static const uint8_t queue[] = {0x9d,0x04,0x29};
    static const uint8_t bounds[] = {
        0xe0,0x00,0x30,0x03,0xe4,0x2d,0x60,0x38,0x60,0xc0,0x00,0x30,0xfa,0xc4,0x2e,0x60
    };
    uint8_t tile[] = {
        0x20,0xb2,0x4f,0xb0,0x0b,0x20,0xbb,0x4f,0xb0,0x06,0x44,0xca,
        0xc2,0xb1,0x14,0x60,0xa9,0x00,0x60
    };
    static const uint8_t vectors[] = {1,0,255,0,0,1,0,255};
    TheronV1SceneCommandTargetSource s = {0};
    uint8_t retained[8];
    if (!track || !md5 || !out ||
        !theron_v1_scene_camera_read(track, size, md5, &s.transform))
        return false;
    bool jp = scene_media_jp(md5);
    if (!jp) {
        tile[1]=0xb7; tile[6]=0xc0;
        code[12]=0x70; code[23]=0xf6; code[49]=0xed;
        code[54]=0xd4; code[59]=0xd8; code[70]=0x6f; code[77]=0xf6;
    }
    if (!check(track,size,md5,5,0xd395,dispatch,sizeof dispatch,NULL) ||
        !check(track,size,md5,5,0xd3cb,jump,sizeof jump,NULL) ||
        !check(track,size,md5,5,0xcc99,queue,sizeof queue,NULL) ||
        !check(track,size,md5,5,0xcd8d,trampoline,sizeof trampoline,NULL) ||
        !check(track,size,md5,0,jp?0x4fb2:0x4fb7,bounds,sizeof bounds,NULL) ||
        !check(track,size,md5,0,jp?0x50f1:0x50f6,tile,sizeof tile,NULL) ||
        !check(track,size,md5,5,0xcda0,code,sizeof code,NULL) ||
        !check(track,size,md5,3,jp?0x77c6:0x77d4,vectors,sizeof vectors,retained))
        return false;
    memcpy(s.forward,retained,4);
    memcpy(s.lateral,retained+4,4);
    s.tag=COMMAND_TAG;
    *out=s;
    return true;
}

static bool tile_at(uint8_t x, uint8_t y, uint8_t width, uint8_t height,
    TheronV1SceneCommandTileRead read_tile, void *context, uint8_t *tile)
{
    *tile=0;
    if ((x&0x80u) || (y&0x80u) || x>=width || y>=height) return true;
    return read_tile && read_tile(context,x,y,tile);
}

TheronV1SceneCommandTargetRoute theron_v1_scene_command_target(
    const TheronV1SceneCommandTargetSource *source, uint8_t command,
    uint8_t x, uint8_t y, uint8_t facing, uint8_t width, uint8_t height,
    TheronV1SceneCommandTileRead read_tile, void *context,
    TheronV1SceneCommandTargetResult *out)
{
    TheronV1SceneCommandTargetResult r={0};
    TheronV1SceneCameraTarget target;
    uint8_t offsets[5]={0};
    if (!source || source->tag!=COMMAND_TAG || !out ||
        command<3u || command>6u || facing>=4u)
        return THERON_COMMAND_TARGET_INVALID;
    r.selector=(uint8_t)(command-3u);
    if (!tile_at(x,y,width,height,read_tile,context,&r.origin_tile))
        return THERON_COMMAND_TARGET_INVALID;
    r.origin_class=r.origin_tile&0xe0u;
    r.staged_x=x; r.staged_y=y;
    if (r.origin_class==0x60u && r.selector==2u) {
        r.early_return_a=r.origin_tile&4u;
        *out=r;
        return THERON_COMMAND_TARGET_ORIGIN_RETURN;
    }
    r.offset_forward=offsets[3]=source->forward[r.selector];
    r.offset_lateral=offsets[4]=source->lateral[r.selector];
    if (!theron_v1_scene_camera_target(&source->transform,x,y,facing,
            offsets,sizeof offsets,&target) ||
        !tile_at(target.x,target.y,width,height,read_tile,context,&r.target_tile))
        return THERON_COMMAND_TARGET_INVALID;
    r.staged_x=target.x; r.staged_y=target.y;
    r.target_class=r.target_tile&0xe0u;
    *out=r;
    return r.target_class==0x60u ? THERON_COMMAND_TARGET_SPECIAL :
                                    THERON_COMMAND_TARGET_CONTINUE;
}
