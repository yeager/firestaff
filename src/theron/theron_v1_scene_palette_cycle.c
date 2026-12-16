#include "theron_v1_scene_palette_cycle.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define CYCLE_TAG UINT32_C(0x50435943)

bool theron_v1_scene_palette_cycle_read_jp(const uint8_t *track, size_t size,
    const char *md5, TheronV1ScenePaletteCycleSource *out)
{
    uint8_t code[53], mapper[10];
    if (!out || !scene_media_jp(md5) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !scene_media_copy_user(track,size,md5,0x81800u+5u*8192u+0x1b91u,
                               code,sizeof code) ||
        !scene_media_copy_user(track,size,md5,0x81800u+0x4e7u,mapper,sizeof mapper))
        return false;
    if (code[0]!=0x5a || code[1]!=0xda || code[2]!=0x3a || code[3]!=0x30 ||
        code[19]!=0x20 || code[20]!=0xe7 || code[21]!=0x44 ||
        code[26]!=0xb9 || code[27]!=0xf5 || code[28]!=0xda ||
        code[29]!=0x9d || code[30]!=0xf7 || code[31]!=0x6b ||
        code[37]!=0x9d || code[38]!=0xf7 || code[39]!=0x6b ||
        code[43]!=0x69 || code[44]!=0x1f || code[48]!=0xd0 ||
        mapper[3]!=0x65 || mapper[5]!=0x53 || mapper[6]!=0x08)
        return false;
    out->tag=CYCLE_TAG;
    return true;
}

bool theron_v1_scene_palette_cycle_jp(
    const TheronV1ScenePaletteCycleSource *source, uint8_t a, uint8_t x,
    uint8_t base, const TheronV1ScenePaletteCycleSourceBank *src,
    TheronV1ScenePaletteCycleLiveBank *dst, uint8_t *mpr3)
{
    if (!source || source->tag!=CYCLE_TAG || !mpr3 || x>15u) return false;
    /* DEC A / BMI exits before the mapper. */
    if (!a || a>128u) return true;
    if (!src || !dst || !src->bytes || !dst->bytes ||
        src->bank!=(uint8_t)(base+5u) || dst->bank!=(uint8_t)(base+14u) ||
        src->bank==dst->bank || src->size<0x1bf5u || dst->size<0xcb7u)
        return false;
    uintptr_t sa=(uintptr_t)src->bytes, da=(uintptr_t)dst->bytes;
    if ((sa<=da && da-sa<src->size) || (da<sa && sa-da<dst->size)) return false;
    uint8_t y=(uint8_t)(12u*(unsigned)(a-1u));
    uint8_t dx=(uint8_t)(2u*x);
    *mpr3=dst->bank;
    for (unsigned row=0; row<6u; ++row) {
        size_t dest=0xbf7u+dx;
        dst->bytes[dest]=src->bytes[0x1af5u+y]; ++y; ++dx;
        dst->bytes[0xbf7u+dx]=src->bytes[0x1af5u+y]; ++y;
        dx=(uint8_t)(dx+31u);
    }
    return true;
}
