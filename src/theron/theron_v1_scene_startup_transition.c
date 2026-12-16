#include "theron_v1_scene_startup_transition.h"
#include "theron_v1_startup_timer_source.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define STARTUP_TAG UINT32_C(0x53544754)

typedef struct {
    unsigned bank, address, length;
    uint32_t fnv;
} Span;

static uint32_t fingerprint(const uint8_t *bytes, size_t length)
{
    uint32_t h=UINT32_C(2166136261);
    while (length--) h=(h ^ *bytes++) * UINT32_C(16777619);
    return h;
}

bool theron_v1_scene_startup_source_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneStartupSource *out)
{
    static const Span jp[] = {
                {0x68u,0x4031u,37u,UINT32_C(0x55fc7136)},
        {0x68u,0x4190u,32u,UINT32_C(0x32f8826c)},
        {0x68u,0x4200u,24u,UINT32_C(0x266709b1)},
        {0x68u,0x421du,5u,UINT32_C(0xabf6d8ff)},
        {0x68u,0x464au,24u,UINT32_C(0xab6543e9)},
        {0x6eu,0xdd99u,25u,UINT32_C(0xf64d812e)},
        {0x6au,0xcb9au,25u,UINT32_C(0x419e912f)},
        {0x6au,0xcbfdu,8u,UINT32_C(0xc70c4104)},
        {0x6au,0xcd8cu,10u,UINT32_C(0x1d2d09d0)},
    };
    static const Span us[] = {
                {0x68u,0x4031u,37u,UINT32_C(0x3f016811)},
        {0x68u,0x4190u,32u,UINT32_C(0xda2c8586)},
        {0x68u,0x4200u,24u,UINT32_C(0x4347135b)},
        {0x68u,0x421du,5u,UINT32_C(0xcf05e4a3)},
        {0x68u,0x4650u,24u,UINT32_C(0xab6543e9)},
        {0x6eu,0xdd99u,25u,UINT32_C(0xe8dda871)},
        {0x6au,0xcbadu,25u,UINT32_C(0xa768c9f3)},
        {0x6au,0xcc10u,8u,UINT32_C(0xfd318f0d)},
        {0x6au,0xcd9fu,10u,UINT32_C(0xcb5c315d)},
    };
    if (!track || !md5 || !out) return false;
    bool is_jp = scene_media_jp(md5);
    bool is_us = !strcmp(md5,THERON_TRACK02_MD5_US_BIN) ||
                 !strcmp(md5,THERON_TRACK02_MD5_US_ISO);
    if ((!is_jp && !is_us) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    const Span *spans = is_jp ? jp : us;
    size_t count = is_jp ? sizeof jp/sizeof jp[0] : sizeof us/sizeof us[0];
    size_t base = is_jp ? 0x81800u : 0x82000u;
    uint8_t bytes[64];
    for (size_t i=0; i<count; ++i) {
        const Span *s=&spans[i];
        size_t user=base+(s->bank-0x68u)*8192u+(s->address&8191u);
        if (s->length > sizeof bytes ||
            !scene_media_copy_user(track,size,md5,user,bytes,s->length) ||
            fingerprint(bytes,s->length) != s->fnv) return false;
    }
    TheronV1SceneStartupSource result = {STARTUP_TAG,is_jp ? 1u : 2u};
    *out=result;
    return true;
}

static bool startup_seed(const TheronV1SceneStartupSource *source, unsigned region,
    uint8_t first, uint8_t second, uint16_t gate_seed, uint16_t *seed)
{
    if (!source || source->tag != STARTUP_TAG || source->region != region)
        return false;
    Theron_V1_RngState rng={0};
    theron_v1_source_rng_seed_samples(&rng,first,second);
    uint16_t value=(uint16_t)(rng.state_28b9 | (uint16_t)rng.state_28ba<<8u);
    if (value != gate_seed) return false;
    *seed=value;
    return true;
}

bool theron_v1_scene_startup_prepare_jp(const TheronV1SceneStartupSource *source,
    TheronV1SceneStageOwnerJP *state, const TheronV1SceneRecordPayloadJP *payload,
    const Theron_V1_World *world, int dungeon, int level, int x, int y,
    uint8_t first_sample, uint8_t second_sample, uint16_t gate_seed,
    const uint8_t override_267c[7], bool decimal_mode,
    TheronV1SceneRecordPayload *receipt)
{
    uint16_t seed;
    if (!state || !receipt || state->busy ||
        !startup_seed(source,1,first_sample,second_sample,gate_seed,&seed))
        return false;
    TheronV1SceneStageOwnerJP next=*state;
    /* $421D clears $DA. $6E:DDAF then sets the enable byte.
     * $2DF9 is caller-owned at the gate. */
    next.active_count=0; next.enabled=1; next.random_seed=seed;
    TheronV1SceneRecordPayload result;
    if (!theron_v1_scene_stage_prepare_jp(&next,payload,world,dungeon,level,x,y,
            override_267c,decimal_mode,&result)) return false;
    *state=next; *receipt=result;
    return true;
}

bool theron_v1_scene_startup_prepare_us(const TheronV1SceneStartupSource *source,
    TheronV1SceneStageOwnerUS *state, const TheronV1SceneStageSourceUS *assets,
    const Theron_V1_World *world, int dungeon, int level, int x, int y,
    uint8_t first_sample, uint8_t second_sample, uint16_t gate_seed,
    const uint8_t override_267c[7], bool decimal_mode,
    TheronV1SceneRecordPayload *receipt)
{
    uint16_t seed;
    if (!state || !receipt || state->busy ||
        !startup_seed(source,2,first_sample,second_sample,gate_seed,&seed))
        return false;
    TheronV1SceneStageOwnerUS next=*state;
    next.active_count=0; next.enabled=1; next.random_seed=seed;
    TheronV1SceneRecordPayload result;
    if (!theron_v1_scene_stage_prepare_us(&next,assets,world,dungeon,level,x,y,
            override_267c,decimal_mode,&result)) return false;
    *state=next; *receipt=result;
    return true;
}
