#include "theron_v1_scene_stage_owner_us.h"
#include "theron_v1_scene_bounds.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_stage_words.h"
#include "theron_v1_scene_pose_us.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>

#define SOURCE_TAG UINT32_C(0x55535354)

typedef struct {
    unsigned bank, address, length;
    uint32_t fnv;
} SourceSpan;

static uint32_t fingerprint(const uint8_t *bytes, size_t length)
{
    uint32_t h = UINT32_C(2166136261);
    while (length--) h = (h ^ *bytes++) * UINT32_C(16777619);
    return h;
}

bool theron_v1_scene_stage_source_read_us(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneStageSourceUS *out)
{
    /* Exact US instruction spans, checked after full media authentication. */
    static const SourceSpan spans[] = {
        {0x6au,0xcbadu,0x11u,UINT32_C(0x24ffccdf)},
        {0x6au,0xcbc4u,0x18u,UINT32_C(0xd126538c)},
        {0x6au,0xcbf7u,0x14u,UINT32_C(0xd7bb2a38)},
        {0x6au,0xcc0au,0x16u,UINT32_C(0x844b218d)},
        {0x6cu,0xd3d7u,0x21u,UINT32_C(0xf6a1822c)},
        {0x6cu,0xd507u,0x58u,UINT32_C(0xde311aba)},
        {0x6cu,0xd55fu,0x14bu,UINT32_C(0x9f21524a)},
        {0x68u,0x5b42u,0x20u,UINT32_C(0x40f3a17c)},
        {0x68u,0x5b8fu,0xau,UINT32_C(0x4dcf3da3)},
        {0x68u,0x4667u,0x18u,UINT32_C(0x6e36f445)},
        {0x68u,0x4248u,0x28u,UINT32_C(0xfd5ea57f)},
    };
    TheronV1SceneStageSourceUS result;
    uint8_t bytes[352];
    if (!track || !md5 || !out ||
        (strcmp(md5,THERON_TRACK02_MD5_US_BIN) &&
         strcmp(md5,THERON_TRACK02_MD5_US_ISO)) ||
        !theron_v1_scene_record_payload_read_us(track,size,md5,&result.payload))
        return false;
    for (unsigned i=0; i<sizeof spans / sizeof spans[0]; ++i) {
        const SourceSpan *s = &spans[i];
        size_t user = 0x82000u + (s->bank-0x68u)*8192u + (s->address&8191u);
        if (s->length > sizeof bytes ||
            !scene_media_copy_user(track,size,md5,user,bytes,s->length) ||
            fingerprint(bytes,s->length) != s->fnv)
            return false;
    }
    result.tag = SOURCE_TAG;
    *out = result;
    return true;
}

static void sync_bounds(TheronV1SceneStageOwnerUS *s)
{
    for (unsigned i=0; i<4; ++i) {
        s->slots[i].bound_2977 = s->bounds[i];
        s->slots[i].bound_297b = s->bounds[4u+i];
    }
}

static void clear_stage(TheronV1SceneStageOwnerUS *s, unsigned stage)
{
    /* US $6C:D3D7 clears the corresponding four-byte-stride arrays.
     * Logical offsets are the same as JP, with US RAM addresses +1. */
    memset(&s->slots[stage],0,sizeof s->slots[stage]);
    memset(s->words[stage],0,sizeof s->words[stage]);
    for (unsigned i=stage; i<sizeof s->bounds; i+=4u) s->bounds[i]=0;
    for (unsigned i=stage; i<28u; i+=4u) {
        s->post.timers[i]=0;
        s->post.values_a[i]=0;
        s->post.values_b[i]=0;
    }
    for (unsigned p=0; p<4; ++p)
        for (unsigned i=stage; i<80u; i+=4u) s->post.planes[p][i]=0;
}

bool theron_v1_scene_stage_prepare_us(TheronV1SceneStageOwnerUS *state,
    const TheronV1SceneStageSourceUS *source, const Theron_V1_World *world,
    int dungeon, int level, int x, int y, const uint8_t override_267c[7],
    bool decimal_mode, TheronV1SceneRecordPayload *receipt)
{
    if (!state || !source || source->tag != SOURCE_TAG || !world ||
        !override_267c || !receipt || decimal_mode || !state->enabled ||
        state->busy || state->active_count >= 4u) return false;
    unsigned stage = state->active_count;
    TheronV1SceneRecordRequestUS request = {
        dungeon,level,x,y,state->enabled,state->busy,state->active_count,(uint8_t)stage
    };
    TheronV1SceneRecordPayload payload;
    if (!theron_v1_scene_record_payload_bind_us(&source->payload,world,&request,
                                               &payload)) return false;
    TheronV1SceneStageOwnerUS next = *state;
    clear_stage(&next,stage);
    sync_bounds(&next);
    if (!theron_v1_scene_stage_init_direction(next.slots,4,next.active_count,
            (uint8_t)stage,next.direction) ||
        !theron_v1_scene_stage_words(&next.random_seed,false,next.words[stage]) ||
        !theron_v1_scene_bounds_store(next.bounds,sizeof next.bounds,
            (uint8_t)stage,payload.bounds) ||
        !theron_v1_scene_stage_post(&next.post,(uint8_t)stage,payload.tail,
            false,&next.sum)) return false;
    /* $68:4248 reads the same $267C gate and words as the JP routine. */
    if (override_267c[0] && (override_267c[0] & 0x7fu) < 7u) {
        uint16_t words[3];
        for (unsigned i=0; i<3; ++i)
            words[i]=(uint16_t)(override_267c[1u+2u*i] |
                (uint16_t)override_267c[2u+2u*i]<<8u);
        if (!theron_v1_scene_bounds_store(next.bounds,sizeof next.bounds,0,words))
            return false;
    }
    sync_bounds(&next);
    next.busy=(uint8_t)(stage+1u);
    next.active_count=(uint8_t)(stage+1u);
    *state=next;
    *receipt=payload;
    return true;
}

bool theron_v1_scene_stage_prepare_party_us(TheronV1SceneStageOwnerUS *state,
    const TheronV1SceneStageSourceUS *source, const Theron_V1_World *world,
    const char *authenticated_md5, const uint8_t override_267c[7],
    bool decimal_mode, TheronV1SceneRecordPayload *receipt)
{
    TheronV1ScenePoseProbe pose;
    if (!theron_v1_scene_pose_probe_us(world, authenticated_md5, 0, &pose))
        return false;
    return theron_v1_scene_stage_prepare_us(state, source, world,
        world->current_dungeon, world->current_level, pose.x, pose.y,
        override_267c, decimal_mode, receipt);
}
