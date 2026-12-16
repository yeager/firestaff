#include "theron_v1_scene_cold_scan_jp.h"

#define COLD_SCAN_TAG UINT32_C(0x43534331)

bool theron_v1_scene_cold_scan_read_jp(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneColdScanSource *out)
{
    TheronV1SceneColdScanSource r;
    if (!out || !theron_v1_scene_scan_resume_read_jp(track,size,md5,&r.scan) ||
        !theron_v1_scene_ground_lookup_read_jp(track,size,md5,&r.lookup) ||
        !theron_v1_scene_ground_chain_read_jp(track,size,md5,&r.chain) ||
        !theron_v1_scene_cold_detach_read_jp(track,size,md5,&r.detach) ||
        !theron_v1_scene_post_ground_read_jp(track,size,md5,&r.post)) return false;
    r.tag=COLD_SCAN_TAG;
    *out=r;
    return true;
}

static bool item_result(const TheronV1SceneRenderSlotScanItem *item,
    uint8_t x,uint8_t y,uint8_t direction,TheronV1SceneColdScan *out)
{
    /* $5D8B may dispatch other types, but the modeled return is type 6. */
    if (((item->handle>>10)&15u)!=6u) return false;
    *out=(TheronV1SceneColdScan){THERON_COLD_SCAN_HANDLER,item->handle,
        x,y,direction,item->stage,item->index};
    return true;
}

bool theron_v1_scene_cold_scan_begin_jp(const TheronV1SceneColdScanSource *s,
    uint8_t mode,uint8_t count,uint8_t x,uint8_t y,uint8_t facing,
    const uint8_t *ram,size_t size,TheronV1SceneColdScan *out)
{
    TheronV1SceneRenderSlotScanStart start;
    TheronV1SceneRenderSlotScanItem item;
    if (!s || s->tag!=COLD_SCAN_TAG || !out || count!=1u ||
        !theron_v1_scene_render_slot_scan_begin_jp(&s->scan.scan,mode,count,
            x,y,facing,&start)) return false;
    TheronV1SceneRenderSlotScanResult result=
        theron_v1_scene_render_slot_scan_next_jp(&s->scan.scan,start.direction,
            start.cursor,ram,size,&item);
    if (result==THERON_RENDER_SCAN_ITEM)
        return item_result(&item,start.x,start.y,start.direction,out);
    if (result!=THERON_RENDER_SCAN_END) return false;
    *out=(TheronV1SceneColdScan){THERON_COLD_SCAN_GROUND,0xffff,
        start.x,start.y,start.direction,30,0xff};
    return true;
}

bool theron_v1_scene_cold_scan_resume_jp(const TheronV1SceneColdScanSource *s,
    const TheronV1SceneColdScan *pending,uint8_t x,const uint8_t *ram,
    size_t size,TheronV1SceneColdScan *out)
{
    TheronV1SceneScanResume r;
    if (!s || s->tag!=COLD_SCAN_TAG || !pending || !out ||
        pending->route!=THERON_COLD_SCAN_HANDLER ||
        !theron_v1_scene_scan_resume_jp(&s->scan,pending->handle,pending->y,
            pending->cursor,x,pending->direction,ram,size,&r)) return false;
    if (r.kind==THERON_SCAN_RESUME_ITEM) {
        if (((r.handle>>10)&15u)!=6u) return false;
        *out=(TheronV1SceneColdScan){THERON_COLD_SCAN_HANDLER,r.handle,
            r.x,r.y,pending->direction,r.cursor,r.index};
        return true;
    }
    if (r.kind!=THERON_SCAN_RESUME_GROUND) return false;
    *out=(TheronV1SceneColdScan){THERON_COLD_SCAN_GROUND,r.handle,
        r.x,r.y,pending->direction,r.cursor,r.index};
    return true;
}

bool theron_v1_scene_cold_scan_detach_resume_jp(const TheronV1SceneColdScanSource *s,
    const TheronV1SceneColdScan *pending,uint16_t ground,uint8_t x,
    const uint8_t *ram,size_t size,TheronV1SceneGroundBankView get,void *ctx,
    uint8_t *mpr3,TheronV1SceneColdScan *out)
{
    TheronV1SceneColdScan next;
    TheronV1SceneColdDetachResult removed;
    if (!s || s->tag!=COLD_SCAN_TAG || !pending || !out ||
        pending->route!=THERON_COLD_SCAN_HANDLER ||
        !theron_v1_scene_cold_scan_resume_jp(s,pending,x,ram,size,&next) ||
        !theron_v1_scene_cold_detach_jp(&s->detach,0x68,ground,pending->handle,
            get,ctx,mpr3,&removed)) return false;
    *out=next;
    return true;
}

bool theron_v1_scene_cold_scan_ground_jp(const TheronV1SceneColdScanSource *s,
    const TheronV1SceneColdScan *pending,const Theron_V1_World *world,
    int dungeon,int level,const uint8_t *column,size_t column_size,
    uint16_t prefix,const uint16_t *refs,size_t count,
    TheronV1SceneGroundBankView get,void *ctx,uint8_t *mpr3,
    TheronV1ScenePostGroundState *post,TheronV1SceneColdScan *out)
{
    TheronV1SceneGroundLookup lookup;
    TheronV1SceneGroundChainResult chain;
    if (!s || s->tag!=COLD_SCAN_TAG || !pending || !post || !out || !mpr3 ||
        pending->route!=THERON_COLD_SCAN_GROUND || pending->cursor!=30u ||
        pending->direction!=0u) return false;
    TheronV1ScenePostGroundState next=*post;
    /* Validate the bounded $CDF4 path before any live bank write. */
    if (!theron_v1_scene_post_ground_initial_jp(&s->post,&next) ||
        !theron_v1_scene_ground_lookup_jp(&s->lookup,world,dungeon,level,
            pending->x,pending->y,column,column_size,prefix,refs,count,&lookup) ||
        !theron_v1_scene_ground_chain_jp(&s->chain,0x68,lookup.handle,get,ctx,
            mpr3,&chain)) return false;
    *post=next;
    *out=*pending;
    out->route=THERON_COLD_SCAN_DRAW_C807;
    out->handle=chain.handle;
    return true;
}
