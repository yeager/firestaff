#include "theron_v1_scene_cold_scan_run_jp.h"
#include "theron_v1_scene_world_source_internal.h"

#include <string.h>

#define COLD_RUN_TAG UINT32_C(0x43525531)

bool theron_v1_scene_cold_run_read_jp(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneColdRunSource *out)
{
    TheronV1SceneColdRunSource source={0};
    if (!out || !md5 || strlen(md5)!=32u ||
        !theron_v1_scene_cold_scan_read_jp(track,size,md5,&source.scan))
        return false;
    memcpy(source.track02_md5,md5,33);
    source.tag=COLD_RUN_TAG;
    *out=source;
    return true;
}

bool theron_v1_scene_cold_run_jp(const TheronV1SceneColdRunSource *source,
    const Theron_V1_World *world,uint8_t mode,uint8_t count,uint8_t x,uint8_t y,
    uint8_t direction,uint8_t x_32,const uint8_t *slots,size_t slots_size,
    TheronV1SceneColdSquareView square_view,void *square_context,
    TheronV1SceneGroundBankView bank_view,void *bank_context,uint8_t *mpr3,
    TheronV1ScenePostGroundState *post,TheronV1SceneColdScan *out)
{
    TheronV1SceneColdScan scan;
    if (!source || source->tag!=COLD_RUN_TAG ||
        !memchr(source->track02_md5,0,sizeof source->track02_md5) ||
        !theron_scene_world_source_matches(world,source->track02_md5) ||
        !square_view || !bank_view || !mpr3 || !post || !out ||
        !theron_v1_scene_cold_scan_begin_jp(&source->scan,mode,count,x,y,
            direction,slots,slots_size,&scan)) return false;

    /* The source cursor advances through at most 30 slots. Check progress
     * explicitly even when a caller supplies inconsistent live state. */
    for (unsigned step=0;step<=30u;++step) {
        TheronV1SceneColdSquare square={0};
        if (!square_view(square_context,scan.x,scan.y,&square)) return false;
        if (scan.route==THERON_COLD_SCAN_HANDLER) {
            TheronV1SceneGroundLookup ground;
            TheronV1SceneColdScan next;
            if (!theron_v1_scene_ground_lookup_jp(&source->scan.lookup,world,
                    world->current_dungeon,world->current_level,scan.x,scan.y,
                    square.column,square.column_size,square.prefix,square.refs,
                    square.ref_count,&ground) ||
                !theron_v1_scene_cold_scan_detach_resume_jp(&source->scan,&scan,
                    ground.handle,x_32,slots,slots_size,bank_view,bank_context,
                    mpr3,&next) || next.cursor<=scan.cursor) return false;
            scan=next;
        } else if (scan.route==THERON_COLD_SCAN_GROUND) {
            if (!theron_v1_scene_cold_scan_ground_jp(&source->scan,&scan,world,
                    world->current_dungeon,world->current_level,square.column,
                    square.column_size,square.prefix,square.refs,square.ref_count,
                    bank_view,bank_context,mpr3,post,&scan)) return false;
            *out=scan;
            return true;
        } else return false;
    }
    return false;
}
