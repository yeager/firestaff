#include "theron_v1_scene_open_scan.h"
#include "theron_v1_scene_tile_setup.h"
#include "theron_v1_scene_media_internal.h"

#define OPEN_TAG UINT32_C(0x4f534331)
static const uint8_t setup_jp[]={
    0xa5,0x3f,0x48,0xa5,0x43,0x1a,0x48,0xa9,0x0c,0x20,0xe7,0x44,
    0xe6,0x3f,0xa5,0xb8,0xf0,0x06,0xfa,0xda,0x44,0x22,0x85,0x4e,
    0xe6,0x3f,0xa5,0xb7,0xf0,0x06,0xfa,0xda,0x44,0x16,0x85,0x4f,
    0xe6,0x3f,0xa5,0xb6,0xf0,0x06,0xfa,0xda,0x44,0x0a,0x85,0x50,
    0x68,0x3a,0x85,0x43,0x68,0x85,0x3f,0x60,
};
static const uint8_t setup_us[]={
    0xa5,0x3f,0x48,0xa5,0x43,0x1a,0x48,0xa9,0x0c,0x20,0xed,0x44,
    0xe6,0x3f,0xa5,0xb8,0xf0,0x06,0xfa,0xda,0x44,0x22,0x85,0x4e,
    0xe6,0x3f,0xa5,0xb7,0xf0,0x06,0xfa,0xda,0x44,0x16,0x85,0x4f,
    0xe6,0x3f,0xa5,0xb6,0xf0,0x06,0xfa,0xda,0x44,0x0a,0x85,0x50,
    0x68,0x3a,0x85,0x43,0x68,0x85,0x3f,0x60,
};
static const uint8_t classify_jp[]={
    0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60,
};
static const uint8_t classify_us[]={
    0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60,
};

bool theron_v1_scene_open_scan_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneOpenScanSource *out)
{
    TheronV1SceneTileSetupSource t;
    uint8_t bytes[sizeof setup_jp];
    if (!out || !theron_v1_scene_tile_setup_read(track,size,md5,&t))
        return false;
    size_t base=t.jp ? 0x81800u : 0x82000u;
    if (!scene_media_copy_user(track,size,md5,base+(t.jp ? 0x17cbu : 0x17cdu),
            bytes,sizeof setup_jp) ||
        memcmp(bytes,t.jp ? setup_jp : setup_us,sizeof setup_jp) ||
        !scene_media_copy_user(track,size,md5,base+(t.jp ? 0x110cu : 0x1111u),
            bytes,sizeof classify_jp) ||
        memcmp(bytes,t.jp ? classify_jp : classify_us,sizeof classify_jp))
        return false;
    *out=(TheronV1SceneOpenScanSource){t.jp,OPEN_TAG}; return true;
}

/* $57CB tests $B8, $B7, $B6 in order. Each $5803 may change live
 * scratch, so the next predicate is read only after the call returns. */
static TheronV1SceneOpenScanRoute advance(const TheronV1SceneOpenScanSource *s,
    uint8_t *ram,TheronV1SceneOpenScan *state,TheronV1SceneOpenScanCall *call)
{
    unsigned shift=s->jp ? 0u : 2u;
    while (state->phase<3u) {
        uint8_t test=ram[0xb8u-state->phase];
        if (test) {
            state->pending=true;
            *call=(TheronV1SceneOpenScanCall){(uint16_t)(0x5803u+shift),
                                             test,state->stack_x};
            return THERON_OPEN_SCAN_CALL_5803;
        }
        ++state->phase;
        if (state->phase<3u) ++ram[0x3f];
    }
    ram[0x43]=state->saved_y;
    ram[0x3f]=state->saved_direction;
    state->pending=false;
    /* $55B6..$55C9 and $510C. $FE/$FF is the empty reference. */
    uint8_t type=(uint8_t)((ram[0x37]&0x3cu)>>2u);
    bool empty=ram[0x36]==0xfeu && ram[0x37]==0xffu;
    *call=empty ? (TheronV1SceneOpenScanCall){(uint16_t)(0x560du+shift),0xff,0} :
        (TheronV1SceneOpenScanCall){(uint16_t)((type<=3u ? 0x55cbu : 0x560du)+shift),type,0};
    return empty || type>3u ? THERON_OPEN_SCAN_STOP_ITEM : THERON_OPEN_SCAN_DRAW_ITEM;
}

TheronV1SceneOpenScanRoute theron_v1_scene_open_scan_begin(
    const TheronV1SceneOpenScanSource *s,uint16_t pc,uint8_t *ram,size_t size,
    const TheronV1BitmapBlockBus *bus,TheronV1SceneMapMpr map,bool decimal,
    TheronV1SceneOpenScan *state,TheronV1SceneOpenScanCall *call)
{
    if (!s || s->tag!=OPEN_TAG || pc!=(s->jp ? 0x55b1u : 0x55b3u) ||
        !ram || size<8192u || !bus || !map || decimal || !state ||
        state->pending || !call) return THERON_OPEN_SCAN_INVALID;
    *state=(TheronV1SceneOpenScan){ram[0x3f],ram[0x43],
                                   (uint8_t)(ram[0x43]+1u),0,false};
    map(bus->context,3,(uint8_t)(ram[0]+0x0cu));
    ++ram[0x3f];
    return advance(s,ram,state,call);
}

TheronV1SceneOpenScanRoute theron_v1_scene_open_scan_resume(
    const TheronV1SceneOpenScanSource *s,uint8_t *ram,size_t size,
    uint8_t a,bool decimal,TheronV1SceneOpenScan *state,TheronV1SceneOpenScanCall *call)
{
    if (!s || s->tag!=OPEN_TAG || !ram || size<8192u || decimal || !state ||
        !state->pending || state->phase>=3u || !call) return THERON_OPEN_SCAN_INVALID;
    ram[0x4eu+state->phase]=a;
    state->pending=false; ++state->phase;
    if (state->phase<3u) ++ram[0x3f];
    return advance(s,ram,state,call);
}
