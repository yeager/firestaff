#include "theron_v1_scene_cc80_return.h"
#include "theron_v1_scene_media_internal.h"

bool theron_v1_scene_cc80_read(const uint8_t *track,size_t size,const char *md5,
    TheronV1SceneCc80Source *out)
{
    static const uint8_t entry[]={0xae,0x09,0x29,0xec,0x08,0x29,0xf0,0x66};
    static const uint8_t ret[]={0x60};
    TheronV1SceneCc80Source result={0};
    uint8_t actual[sizeof entry],end[sizeof ret];
    size_t base=(scene_media_jp(md5)?0x81800u:0x82000u)+5u*8192u;
    if (!out || !theron_v1_scene_cc4d_read(track,size,md5,&result.cc4d) ||
        !scene_media_copy_user(track,size,md5,base+(0xcc80u&8191u),actual,sizeof actual) ||
        !scene_media_copy_user(track,size,md5,base+(0xcceeu&8191u),end,sizeof end) ||
        memcmp(actual,entry,sizeof actual) || memcmp(end,ret,sizeof end)) return false;
    result.ready=true; *out=result;
    return true;
}

TheronV1SceneCc80Route theron_v1_scene_cc80_return(
    const TheronV1SceneCc80Source *source,TheronV1SceneLiveIrq *irq,
    TheronV1ScenePendingInput *pending,uint8_t queue_read,uint8_t queue_write)
{
    if (!source || !source->ready || !pending || pending->pending_2e06 ||
        theron_v1_scene_cc4d_pending_return(&source->cc4d,irq,pending)!=
            THERON_CC4D_CONTINUE_CC80) return THERON_CC80_INVALID;
    if (queue_read!=queue_write) return THERON_CC80_CONTINUE_CC88;
    if (theron_v1_scene_live_irq_after_cc4d(irq)!=THERON_LIVE_IRQ_DONE)
        return THERON_CC80_INVALID;
    return THERON_CC80_IRQ_DONE;
}
