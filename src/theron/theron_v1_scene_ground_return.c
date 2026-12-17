#include "theron_v1_scene_ground_return.h"
#include "theron_v1_scene_ground_bridge.h"
#include "theron_v1_scene_media_internal.h"
#include "theron_v1_scene_world_source_internal.h"
#include <string.h>

#define RETURN_TAG UINT32_C(0x47525431)

bool theron_v1_scene_ground_return_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneGroundReturnSource *out)
{
    static const uint8_t tail[]={0x73,0x36,0x20,0x4b,0x20,0x02,0x00,0x60};
    TheronV1SceneGroundReturnSource r={0};
    TheronV1SceneGroundBridgeSource unused;
    uint8_t actual[sizeof tail];
    if (!out || !theron_v1_scene_ground_dispatch_read(track,size,md5,&r.dispatch) ||
        !theron_v1_scene_ground_bridge_read(track,size,md5,&unused)) return false;
    size_t off=(r.dispatch.jp ? 0x81800u+0x1705u : 0x82000u+0x1707u);
    if (!scene_media_copy_user(track,size,md5,off,actual,sizeof actual) ||
        memcmp(actual,tail,sizeof tail)) return false;
    r.tag=RETURN_TAG;
    *out=r;
    return true;
}

bool theron_v1_scene_ground_return(
    const TheronV1SceneGroundReturnSource *source,const Theron_V1_World *world,
    const TheronV1SceneGateOwner *gate,const TheronV1SceneGroundScan *scan,
    const uint8_t saved_b6_bb[6],uint8_t *ram,size_t size,
    const TheronV1BitmapBlockBus *bus,uint8_t mpr5,uint8_t x,uint8_t y,
    bool decimal,TheronV1SceneGroundReturnCall *out)
{
    if (!source || source->tag!=RETURN_TAG || !world || !gate || !gate->pending ||
        !scan || scan->active || !saved_b6_bb || !ram || size<8192u || !bus ||
        !bus->read || mpr5!=0x70u || decimal || !out ||
        !theron_scene_world_source_matches(world,source->dispatch.track02_md5))
        return false;
    bool jp=source->dispatch.jp;
    uint16_t entry=jp?0xb09eu:0xb121u, call=jp?0xb025u:0xb0a8u;
    uint16_t handle=(uint16_t)(ram[0x36]|(unsigned)ram[0x37]<<8);
    if (gate->gate.draw_entry!=entry || scan->handle!=handle ||
        (handle!=0xfffeu && ((handle>>10)&15u)<=3u) ||
        (uint16_t)(ram[1]|(unsigned)ram[2]<<8)!=gate->raw_return ||
        bus->read(bus->context,call)!=0x20u ||
        bus->read(bus->context,(uint16_t)(call+1u))!=(uint8_t)entry ||
        bus->read(bus->context,(uint16_t)(call+2u))!=(uint8_t)(entry>>8))
        return false;
    uint8_t saved[6];
    memcpy(saved,saved_b6_bb,sizeof saved);
    /* $5705 TII $2036,$204B,2; outer scratch restore; $B09E copies
     * $2711/$2717 to $271D/$271E before testing $47. */
    ram[0x4b]=ram[0x36]; ram[0x4c]=ram[0x37];
    memcpy(ram+0xb6,saved,sizeof saved);
    ram[0x71d]=ram[0x711]; ram[0x71e]=ram[0x717];
    uint8_t family=ram[0x47];
    *out=(TheronV1SceneGroundReturnCall){
        family?(jp?0xac24u:0xac32u):0xc1dfu,
        family?(jp?0xb0d6u:0xb159u):(jp?0xb0b3u:0xb136u),
        family,family?0u:x,y
    };
    return true;
}
