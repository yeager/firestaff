#include "theron_v1_scene_open_scan_step.h"
#include "theron_v1_scene_media_internal.h"

#define STEP_TAG UINT32_C(0x4f535331)
static const uint8_t step_jp[]={
    0xa5,0x3f,0x29,0x03,0x1a,0x20,0x0d,0x5b,0x86,0x43,0xa6,0x29,
    0xbd,0x35,0x69,0xa2,0x1e,0x4c,0x64,0x57,
};
static const uint8_t step_us[]={
    0xa5,0x3f,0x29,0x03,0x1a,0x20,0x0f,0x5b,0x86,0x43,0xa6,0x29,
    0xbd,0x09,0x69,0xa2,0x1e,0x4c,0x66,0x57,
};
static const uint8_t multiply_jp[]={
    0xa8,0xf0,0x1f,0x86,0x14,0xf0,0x1b,0x64,0x15,0x82,0xc2,0x4a,
    0x85,0xc4,0x90,0x09,0x8a,0x18,0x65,0x14,0xaa,0x98,0x65,0x15,
    0xa8,0x06,0x14,0x26,0x15,0xa5,0xc4,0xd0,0xea,0x60,0x82,0xc2,
    0x60,
};
static const uint8_t multiply_us[]={
    0xa8,0xf0,0x1f,0x86,0x14,0xf0,0x1b,0x64,0x15,0x82,0xc2,0x4a,
    0x85,0xc4,0x90,0x09,0x8a,0x18,0x65,0x14,0xaa,0x98,0x65,0x15,
    0xa8,0x06,0x14,0x26,0x15,0xa5,0xc4,0xd0,0xea,0x60,0x82,0xc2,
    0x60,
};

bool theron_v1_scene_open_scan_step_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneOpenScanStepSource *out)
{
    if (!out || !md5 || !theron_v1_track02_raw_bytes_match_md5(track,size,md5))
        return false;
    bool jp=scene_media_jp(md5);
    size_t base=jp ? 0x81800u : 0x82000u;
    uint8_t bytes[sizeof multiply_jp];
    if (!scene_media_copy_user(track,size,md5,base+(jp ? 0x1803u : 0x1805u),
            bytes,sizeof step_jp) ||
        memcmp(bytes,jp ? step_jp : step_us,sizeof step_jp) ||
        !scene_media_copy_user(track,size,md5,base+(jp ? 0x1b0du : 0x1b0fu),
            bytes,sizeof multiply_jp) ||
        memcmp(bytes,jp ? multiply_jp : multiply_us,sizeof multiply_jp))
        return false;
    *out=(TheronV1SceneOpenScanStepSource){jp,STEP_TAG}; return true;
}

bool theron_v1_scene_open_scan_step(const TheronV1SceneOpenScanStepSource *s,
    const TheronV1SceneOpenScanCall *call,uint8_t *ram,size_t size,
    const TheronV1BitmapBlockBus *bus,bool decimal,TheronV1SceneOpenScanStep *out)
{
    if (!s || s->tag!=STEP_TAG || !call ||
        call->next_pc!=(s->jp ? 0x5803u : 0x5805u) ||
        !ram || size<8192u || !bus || !bus->read || decimal || !out)
        return false;
    /* $5803 forms the multiplier 1..4. $5B0D shifts its 16-bit
     * multiplicand once per multiplier bit, including the final bit. */
    unsigned multiplier=(ram[0x3f]&3u)+1u;
    uint16_t multiplicand=call->x,product=0;
    do {
        unsigned bit=multiplier&1u;
        multiplier>>=1u;
        ram[0xc4]=(uint8_t)multiplier;
        if (bit) product=(uint16_t)(product+multiplicand);
        multiplicand=(uint16_t)(multiplicand<<1u);
    } while (multiplier);
    ram[0x14]=(uint8_t)multiplicand;
    ram[0x15]=(uint8_t)(multiplicand>>8);
    ram[0x43]=(uint8_t)product;
    uint16_t table=(uint16_t)((s->jp ? 0x6935u : 0x6909u)+ram[0x29]);
    uint8_t sample=bus->read(bus->context,table);
    *out=(TheronV1SceneOpenScanStep){(uint16_t)(s->jp ? 0x5764u : 0x5766u),
                                    sample,0x1e,(uint8_t)(product>>8)};
    return true;
}
