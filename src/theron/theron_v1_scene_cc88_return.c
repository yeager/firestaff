#include "theron_v1_scene_cc88_return.h"
#include "theron_v1_scene_media_internal.h"

bool theron_v1_scene_cc88_read(const uint8_t *track,size_t size,const char *md5,
    TheronV1SceneCc88Source *out)
{
    static const uint8_t jp[]={0xa5,0xcd,0xf0,0x12,0x4a,0x4a,0x4a,0x4a,
        0xa8,0xa9,3,0x20,0xe7,0x44,0xb9,0x10,0x7a,0x9d,4,0x29,0x80,0x47};
    static const uint8_t us[]={0xa5,0xcd,0xf0,0x12,0x4a,0x4a,0x4a,0x4a,
        0xa8,0xa9,3,0x20,0xed,0x44,0xb9,0x1e,0x7a,0x9d,4,0x29,0x80,0x47};
    static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0,0x53,0x08,0x68,0x28,0x60};
    static const uint8_t tail[]={0xe8,0xe0,4,0x90,1,0x82,0x8e,9,0x29,0x60};
    TheronV1SceneCc88Source result={0};
    uint8_t code[sizeof jp],map[sizeof mapper],end[sizeof tail];
    bool is_jp=scene_media_jp(md5);
    size_t base=is_jp?0x81800u:0x82000u;
    if (!out || !theron_v1_scene_cc80_read(track,size,md5,&result.cc80) ||
        !scene_media_copy_user(track,size,md5,base+5u*8192u+(0xcc88u&8191u),code,sizeof code) ||
        !scene_media_copy_user(track,size,md5,base+((is_jp?0x44e7u:0x44edu)&8191u),map,sizeof map) ||
        !scene_media_copy_user(track,size,md5,base+5u*8192u+(0xcce5u&8191u),end,sizeof end) ||
        !scene_media_copy_user(track,size,md5,base+3u*8192u+
            ((is_jp?0x7a10u:0x7a1eu)&8191u),result.table,sizeof result.table) ||
        memcmp(code,is_jp?jp:us,sizeof code) || memcmp(map,mapper,sizeof map) ||
        memcmp(end,tail,sizeof end)) return false;
    result.ready=true; *out=result;
    return true;
}

TheronV1SceneCc88Route theron_v1_scene_cc88_return(
    const TheronV1SceneCc88Source *source,TheronV1SceneLiveIrq *irq,
    TheronV1ScenePendingInput *pending,TheronV1SceneCc88Queue *queue)
{
    if (!source || !source->ready || !irq || !irq->pad || !queue ||
        queue->read_2908==queue->write_2909 || queue->write_2909>=4u ||
        (irq->pad->zp_cd && queue->base_00!=0x68u) ||
        theron_v1_scene_cc80_return(&source->cc80,irq,pending,
            queue->read_2908,queue->write_2909)!=THERON_CC80_CONTINUE_CC88)
        return THERON_CC88_INVALID;
    if (!irq->pad->zp_cd) return THERON_CC88_CONTINUE_CC9E;
    TheronV1SceneCc88Queue next=*queue;
    unsigned x=next.write_2909;
    next.mpr3=(uint8_t)(next.base_00+3u);
    next.value_2904[x]=source->table[irq->pad->zp_cd>>4u];
    next.write_2909=(uint8_t)(x+1u);
    if (next.write_2909>=4u) next.write_2909=0;
    if (theron_v1_scene_live_irq_after_cc4d(irq)!=THERON_LIVE_IRQ_DONE)
        return THERON_CC88_INVALID;
    *queue=next;
    return THERON_CC88_IRQ_DONE;
}
