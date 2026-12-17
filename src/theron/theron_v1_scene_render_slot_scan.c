#include "theron_v1_scene_render_slot_scan.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define SCAN_TAG UINT32_C(0x53534331)
#define SCAN_US_TAG UINT32_C(0x53534332)

static bool source_bytes(const uint8_t *track, size_t size, const char *md5,
    unsigned bank, unsigned address, const uint8_t *expected, size_t length)
{
    uint8_t bytes[64];
    size_t user = (scene_media_jp(md5) ? 0x81800u : 0x82000u) + (bank - 0x68u) * 0x2000u + (address & 0x1fffu);
    return length <= sizeof bytes &&
        scene_media_copy_user(track,size,md5,user,bytes,length) &&
        !memcmp(bytes,expected,length);
}

static const uint8_t gate_code[] = {
    0xad,0xfb,0x2e,0xd0,0x06,0xa6,0xba,0x20,0x02,0xc0,0x60,0xa9,
    0xa0,0x20,0x3f,0xcd,0x60,
};

static const uint8_t entry_code[] = {
    0x20,0x3a,0x45,0x03,0x85,0xbb,0xa5,0xda,0x38,0xe9,0x01,0x85,
    0xba,0xa5,0xbb,0xc9,0xa2,0xd0,
};

static const uint8_t setup_code[] = {
    0x9c,0xf9,0x2d,0xa6,0x40,0xa4,0x41,0xa5,0x3f,0x20,0xaf,0x50,
    0x64,0xb9,0xa6,
};

static const uint8_t scan_code[] = {
    0xa6,0xba,0xa5,0xb9,0x20,0x8d,0x5b,0xb9,0x0b,0x2c,0x85,0x36,
    0xb9,0x83,0x2c,0x85,0x37,0xc9,0xff,0xd0,0x06,0xa5,0x36,0xc9,
    0xff,0xf0,0x0b,0xa6,0x32,0xa4,0x33,0x5a,0x20,0x8b,0x5d,0x7a,
    0x84,0x33,0xe6,0xb9,0xa5,0xb9,0xc9,0x1e,0x90,0xd2,0xa6,0x32,
    0xa4,0x33,0x20,
};

static const uint8_t index_code[] = {
    0x0a,0x0a,0x85,0x8a,0x8a,0x18,0x65,0x8a,0xa8,0x60,
};

static bool scan_read(const uint8_t *track, size_t size, const char *md5,
    TheronV1SceneRenderSlotScanSource *out, bool jp)
{
    TheronV1SceneRenderSlotScanSource result;
    bool us = md5 && (!strcmp(md5,THERON_TRACK02_MD5_US_BIN) ||
                      !strcmp(md5,THERON_TRACK02_MD5_US_ISO));
    if (!out || (jp ? !scene_media_jp(md5) : !us) ||
        !theron_v1_scene_camera_read(track,size,md5,&result.camera)) return false;
    uint8_t gate[sizeof gate_code], entry[sizeof entry_code];
    uint8_t setup[sizeof setup_code], scan[sizeof scan_code], index[sizeof index_code];
    memcpy(gate,gate_code,sizeof gate); memcpy(entry,entry_code,sizeof entry);
    memcpy(setup,setup_code,sizeof setup); memcpy(scan,scan_code,sizeof scan);
    memcpy(index,index_code,sizeof index);
    if (!jp) {
        gate[1]=0xfc; gate[14]=0x52; /* $2EFC and $CD52 */
        entry[1]=0x40; /* $4540 */
        setup[1]=0xfa; setup[10]=0xb4; /* $2DFA and $50B4 */
        scan[5]=0x8f; scan[8]=0x0c; scan[13]=0x84; scan[33]=0x8d; /* $5B8F, $2C84, $5D8D */
    }
    if (!source_bytes(track,size,md5,0x6a,jp ? 0xcc9a : 0xccad,gate,sizeof gate) ||
        !source_bytes(track,size,md5,0x6a,jp ? 0xcd3f : 0xcd52,entry,sizeof entry) ||
        !source_bytes(track,size,md5,0x6a,jp ? 0xcd8c : 0xcd9f,setup,sizeof setup) ||
        !source_bytes(track,size,md5,0x6a,jp ? 0xcd9a : 0xcdad,scan,sizeof scan) ||
        !source_bytes(track,size,md5,0x68,jp ? 0x5b8d : 0x5b8f,index,sizeof index))
        return false;
    result.tag=jp ? SCAN_TAG : SCAN_US_TAG;
    *out=result;
    return true;
}

bool theron_v1_scene_render_slot_scan_read_jp(const uint8_t *track,
    size_t size,const char *md5,TheronV1SceneRenderSlotScanSource *out)
{ return scan_read(track,size,md5,out,true); }

bool theron_v1_scene_render_slot_scan_read_us(const uint8_t *track,
    size_t size,const char *md5,TheronV1SceneRenderSlotScanSource *out)
{ return scan_read(track,size,md5,out,false); }

static bool scan_begin(
    const TheronV1SceneRenderSlotScanSource *source,
    uint8_t gate, uint8_t count, uint8_t x, uint8_t y, uint8_t facing,
    TheronV1SceneRenderSlotScanStart *out, uint32_t tag)
{
    TheronV1SceneCameraTarget target;
    TheronV1SceneRenderSlotScanStart result;
    if (!source || source->tag != tag || !out || !gate ||
        !count || count > 4u ||
        !theron_v1_scene_camera_adjacent(&source->camera,x,y,facing,&target))
        return false;
    result.x = target.x;
    result.y = target.y;
    result.direction = (uint8_t)(count - 1u);
    result.cursor = 0;
    result.busy = 0;
    *out = result;
    return true;
}

static TheronV1SceneRenderSlotScanResult scan_next(
    const TheronV1SceneRenderSlotScanSource *source, uint8_t direction,
    uint8_t cursor, const uint8_t *ram, size_t ram_size,
    TheronV1SceneRenderSlotScanItem *out, uint32_t tag)
{
    if (!source || source->tag != tag || !ram || !out ||
        ram_size < THERON_SCENE_RENDER_SLOT_RAM_SIZE ||
        direction >= 4u || cursor > 30u)
        return THERON_RENDER_SCAN_INVALID;
    for (unsigned stage = cursor; stage < 30u; ++stage) {
        unsigned index = 4u * stage + direction;
        uint16_t handle = (uint16_t)(ram[index] |
                                   (uint16_t)ram[0x78u+index] << 8u);
        if (handle == 0xffffu) continue;
        TheronV1SceneRenderSlotScanItem result = {
            handle, (uint8_t)stage, (uint8_t)index, (uint8_t)(stage+1u)
        };
        *out = result;
        return THERON_RENDER_SCAN_ITEM;
    }
    return THERON_RENDER_SCAN_END;
}

bool theron_v1_scene_render_slot_scan_begin_jp(
    const TheronV1SceneRenderSlotScanSource *s,uint8_t gate,uint8_t count,
    uint8_t x,uint8_t y,uint8_t facing,TheronV1SceneRenderSlotScanStart *out)
{ return scan_begin(s,gate,count,x,y,facing,out,SCAN_TAG); }
bool theron_v1_scene_render_slot_scan_begin_us(
    const TheronV1SceneRenderSlotScanSource *s,uint8_t gate,uint8_t count,
    uint8_t x,uint8_t y,uint8_t facing,TheronV1SceneRenderSlotScanStart *out)
{ return scan_begin(s,gate,count,x,y,facing,out,SCAN_US_TAG); }
TheronV1SceneRenderSlotScanResult theron_v1_scene_render_slot_scan_next_jp(
    const TheronV1SceneRenderSlotScanSource *s,uint8_t direction,uint8_t cursor,
    const uint8_t *ram,size_t size,TheronV1SceneRenderSlotScanItem *out)
{ return scan_next(s,direction,cursor,ram,size,out,SCAN_TAG); }
TheronV1SceneRenderSlotScanResult theron_v1_scene_render_slot_scan_next_us(
    const TheronV1SceneRenderSlotScanSource *s,uint8_t direction,uint8_t cursor,
    const uint8_t *ram,size_t size,TheronV1SceneRenderSlotScanItem *out)
{ return scan_next(s,direction,cursor,ram,size,out,SCAN_US_TAG); }
