#include "theron_v1_scene_camera.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define CAMERA_TAG UINT32_C(0x43414d31)

static bool read_region(const uint8_t *track, size_t size, const char *md5,
    unsigned bank, unsigned address, uint8_t *out, size_t length)
{
    size_t user = (scene_media_jp(md5) ? 0x81800u : 0x82000u) +
        (bank - 0x68u) * 0x2000u + (address & 0x1fffu);
    return scene_media_copy_user(track,size,md5,user,out,length);
}

bool theron_v1_scene_camera_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneCameraSource *out)
{
    static const uint8_t transform[] = {
        0x85,0x31,0x86,0x32,0x84,0x33,0xa5,0x2f,0x44,0x18,0xa5,0x31,
        0x1a,0x29,0x03,0x85,0x31,0xa5,0x30,0x44,0x0d,0xa6,0x32,0xa4,0x33,0x60};
    uint8_t step[] = {
        0xa4,0x31,0x48,0xbe,0x84,0x50,0xf0,0x0a,0x10,0x03,0x49,0xff,0x1a,
        0x18,0x65,0x32,0x85,0x32,0x68,0xbe,0x88,0x50,0xf0,0x0a,0x10,0x03,
        0x49,0xff,0x1a,0x18,0x65,0x33,0x85,0x33,0x60};
    uint8_t command[] = {
        0xb1,0x01,0x85,0x2f,0xc8,0xb1,0x01,0x85,0x30,0xc8,0xb1,0x01,
        0x8d,0x26,0xb0,0xc8,0xb1,0x01,0x8d,0x27,0xb0,0x9c,0x1d,0x27,
        0xa9,0xdf,0x8d,0x1e,0x27,0xa6,0x40,0xa4,0x41,0xa5,0x3f,
        0x20,0x6a,0x50,0x86,0x42,0x84,0x43,0x20,0x27,0x55};
    uint8_t adjacent[] = {
        0x86,0x32,0x84,0x33,0xa8,0xb9,0x84,0x50,0x18,0x65,0x32,0x85,0x32,
        0xaa,0xb9,0x88,0x50,0x18,0x65,0x33,0x85,0x33,0xa8,0x60};
    static const uint8_t directions[] = {0,1,0,0xff,0xff,0,1,0};
    uint8_t check[sizeof command], vectors[sizeof directions];
    TheronV1SceneCameraSource result = {0};
    bool jp = scene_media_jp(md5);
    bool us = md5 && (!strcmp(md5, THERON_TRACK02_MD5_US_BIN) ||
                      !strcmp(md5, THERON_TRACK02_MD5_US_ISO));
    if (us) {
        step[4] = 0x89; step[20] = 0x8d;
        adjacent[6] = 0x89; adjacent[15] = 0x8d;
        command[13] = 0xa9; command[19] = 0xaa;
        command[36] = 0x6f; command[43] = 0x29;
    }
    if (!track || !md5 || !out || (!jp && !us) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !read_region(track,size,md5,0x68,jp ? 0x506a : 0x506f,check,sizeof transform) ||
        memcmp(check,transform,sizeof transform) ||
        !read_region(track,size,md5,0x68,jp ? 0x508c : 0x5091,check,sizeof step) ||
        memcmp(check,step,sizeof step) ||
        !read_region(track,size,md5,0x70,jp ? 0xcff8 : 0xd07b,check,sizeof command) ||
        memcmp(check,command,sizeof command) ||
        !read_region(track,size,md5,0x68,jp ? 0x50af : 0x50b4,check,sizeof adjacent) ||
        memcmp(check,adjacent,sizeof adjacent) ||
        !read_region(track,size,md5,0x68,jp ? 0x5084 : 0x5089,vectors,sizeof vectors) ||
        memcmp(vectors,directions,sizeof directions))
        return false;
    memcpy(result.dx,vectors,4);
    memcpy(result.dy,vectors+4,4);
    result.tag = CAMERA_TAG;
    *out = result;
    return true;
}

bool theron_v1_scene_camera_target(const TheronV1SceneCameraSource *source,
    uint8_t party_x, uint8_t party_y, uint8_t facing,
    const uint8_t *command, size_t length, TheronV1SceneCameraTarget *out)
{
    TheronV1SceneCameraTarget result;
    if (!source || source->tag != CAMERA_TAG || facing >= 4u ||
        !command || length < 5u || !out)
        return false;
    unsigned right = (facing + 1u) & 3u;
    /* $508C adds, negates or ignores each byte according to the
     * direction table. Multiplication in the byte ring has the same result. */
    result.x = (uint8_t)(party_x + source->dx[facing] * command[3] +
                                  source->dx[right] * command[4]);
    result.y = (uint8_t)(party_y + source->dy[facing] * command[3] +
                                  source->dy[right] * command[4]);
    result.final_direction = (uint8_t)right;
    *out = result;
    return true;
}

bool theron_v1_scene_camera_adjacent(const TheronV1SceneCameraSource *source,
    uint8_t party_x, uint8_t party_y, uint8_t facing,
    TheronV1SceneCameraTarget *out)
{
    TheronV1SceneCameraTarget result;
    if (!source || source->tag != CAMERA_TAG || facing >= 4u || !out)
        return false;
    result.x = (uint8_t)(party_x + source->dx[facing]);
    result.y = (uint8_t)(party_y + source->dy[facing]);
    result.final_direction = facing;
    *out = result;
    return true;
}
