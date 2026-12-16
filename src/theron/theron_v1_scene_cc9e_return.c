#include "theron_v1_scene_cc9e_return.h"
#include "theron_v1_scene_media_internal.h"

bool theron_v1_scene_cc9e_read(const uint8_t *track,size_t size,const char *md5,
    TheronV1SceneCc9eSource *out)
{
    static const uint8_t prefix[]={0xa0,0x53,0xa5,0xcb,0xc9,4,0xf0,6,
        0xa0,0x54,0xc9,8,0xd0,0x25,0x5a,0xa5,0xc9,0x4a,0x4a,0x4a,
        0xc9,4,0xb0,0x18,0xa5,0xc7,0x4a,0x4a,0xc9,0x24,0xb0,0x10};
    static const uint8_t tail[]={0x68,0x80,7,0x29,1,0xf0,0x19,
        0xad,0x11,0x29,0x9d,4,0x29,0xa5,0xc7,0x9d,0xfc,0x28,
        0xa5,0xc9,0x9d,0,0x29,0xe8,0xe0,4,0x90,1,0x82,0x8e,9,0x29,0x60};
    TheronV1SceneCc9eSource result={0};
    uint8_t a[sizeof prefix],b[sizeof tail];
    size_t base=(scene_media_jp(md5)?0x81800u:0x82000u)+5u*8192u;
    if (!out || !theron_v1_scene_cc88_read(track,size,md5,&result.cc88) ||
        !scene_media_copy_user(track,size,md5,base+(0xcc9eu&8191u),a,sizeof a) ||
        !scene_media_copy_user(track,size,md5,base+(0xccceu&8191u),b,sizeof b) ||
        memcmp(a,prefix,sizeof a) || memcmp(b,tail,sizeof b)) return false;
    result.ready=true; *out=result;
    return true;
}

TheronV1SceneCc9eRoute theron_v1_scene_cc9e_return(
    const TheronV1SceneCc9eSource *source,TheronV1SceneLiveIrq *irq,
    TheronV1ScenePendingInput *pending,TheronV1SceneCc88Queue *queue,
    uint8_t value_2911,TheronV1SceneCcbeEntry *entry)
{
    if (!source || !source->ready || !irq || !irq->pad || irq->pad->zp_cd ||
        !queue || !entry ||
        theron_v1_scene_cc88_return(&source->cc88,irq,pending,queue)!=
            THERON_CC88_CONTINUE_CC9E) return THERON_CC9E_INVALID;
    uint8_t cb=irq->pad->zp_cb;
    uint8_t y=cb==4u?0x53u:0x54u;
    bool special=cb==4u || cb==8u;
    if (special && irq->pad->zp_c9<0x20u && irq->pad->zp_c7<0x90u) {
        uint8_t a=irq->pad->zp_c7>>2u;
        *entry=(TheronV1SceneCcbeEntry){a,queue->write_2909,y,y,true,false,false};
        return THERON_CC9E_CONTINUE_CCBE;
    }
    TheronV1SceneCc88Queue next=*queue;
    if (special || (cb&1u)) {
        unsigned x=next.write_2909;
        next.value_2904[x]=special?y:value_2911;
        next.x_28fc[x]=irq->pad->zp_c7;
        next.y_2900[x]=irq->pad->zp_c9;
        next.write_2909=(uint8_t)(x+1u);
        if (next.write_2909>=4u) next.write_2909=0;
    }
    if (theron_v1_scene_live_irq_after_cc4d(irq)!=THERON_LIVE_IRQ_DONE)
        return THERON_CC9E_INVALID;
    *queue=next;
    return THERON_CC9E_IRQ_DONE;
}
