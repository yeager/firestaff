#include "theron_v1_scene_ccbe_return.h"
#include "theron_v1_scene_media_internal.h"
#include "theron_v1_rng_source.h"

bool theron_v1_scene_ccbe_read(const uint8_t *track,size_t size,const char *md5,
    TheronV1SceneCcbeSource *out)
{
    static const uint8_t jp[]={0xda,0xaa,0xc2,0xa9,9,0x20,0x74,0x5a,
        0x8a,0x18,0x69,7,0xfa,0x7a,0x80,0x0a};
    static const uint8_t us[]={0xda,0xaa,0xc2,0xa9,9,0x20,0x76,0x5a,
        0x8a,0x18,0x69,7,0xfa,0x7a,0x80,0x0a};
    static const uint8_t divide[]={
        0xc9,0x00,0xf0,0x42,0x84,0x0d,0xa0,0xff,0x84,0x13,0xc2,0xc5,
        0x0d,0x90,0x02,0xd0,0x06,0xc8,0x0a,0x06,0x13,0x80,0xf4,0x85,
        0x11,0x5a,0x98,0x18,0x69,0x08,0xa8,0xa5,0x0d,0x22,0x0a,0x22,
        0x2a,0xb0,0x04,0xc5,0x11,0x90,0x03,0xe5,0x11,0xe8,0x88,0xd0,
        0xf0,0x85,0x0d,0x25,0x13,0x7a,0xf0,0x04,0x4a,0x88,0xd0,0xfc,
        0x85,0x0b,0xa5,0x13,0x49,0xff,0x25,0x0d,0xa8,0x60};
    TheronV1SceneCcbeSource result={0};
    uint8_t code[sizeof jp],helper[sizeof divide];
    bool is_jp=scene_media_jp(md5);
    size_t base=is_jp?0x81800u:0x82000u;
    if (!out || !theron_v1_scene_cc9e_read(track,size,md5,&result.cc9e) ||
        !scene_media_copy_user(track,size,md5,base+5u*8192u+(0xccbeu&8191u),code,sizeof code) ||
        !scene_media_copy_user(track,size,md5,base+((is_jp?0x5a74u:0x5a76u)&8191u),
            helper,sizeof helper) ||
        memcmp(code,is_jp?jp:us,sizeof code) || memcmp(helper,divide,sizeof helper)) return false;
    result.ready=true; *out=result;
    return true;
}

bool theron_v1_scene_ccbe_return(const TheronV1SceneCcbeSource *source,
    TheronV1SceneLiveIrq *irq,TheronV1ScenePendingInput *pending,
    TheronV1SceneCc88Queue *queue,bool binary_mode)
{
    if (!source || !source->ready || !binary_mode || !irq || !irq->pad ||
        !queue || (irq->pad->zp_cb!=4u && irq->pad->zp_cb!=8u) ||
        irq->pad->zp_c7>=0x90u || irq->pad->zp_c9>=0x20u) return false;
    TheronV1SceneCcbeEntry entry;
    if (theron_v1_scene_cc9e_return(&source->cc9e,irq,pending,queue,0,&entry)!=
        THERON_CC9E_CONTINUE_CCBE) return false;
    uint16_t quotient=theron_v1_source_divide_u16_u8(entry.a,9u,NULL);
    TheronV1SceneCc88Queue next=*queue;
    unsigned x=entry.x;
    next.value_2904[x]=(uint8_t)(quotient+7u);
    next.x_28fc[x]=irq->pad->zp_c7;
    next.y_2900[x]=irq->pad->zp_c9;
    next.write_2909=(uint8_t)(x+1u);
    if (next.write_2909>=4u) next.write_2909=0;
    if (theron_v1_scene_live_irq_after_cc4d(irq)!=THERON_LIVE_IRQ_DONE) return false;
    *queue=next;
    return true;
}
