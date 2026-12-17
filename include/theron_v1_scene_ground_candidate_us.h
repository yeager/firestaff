#ifndef THERON_V1_SCENE_GROUND_CANDIDATE_US_H
#define THERON_V1_SCENE_GROUND_CANDIDATE_US_H
#include "theron_v1_scene_ground_lookup.h"

/* Static initial bank $68 candidate only. This receipt does not authenticate
 * the runtime RAM page or assert that the captured $5039 executed its tail. */
typedef struct {
    uint32_t tag;
    char track02_md5[33];
} TheronV1SceneGroundCandidateUS;

bool theron_v1_scene_ground_candidate_read_us(const uint8_t *,size_t,
    const char *,TheronV1SceneGroundCandidateUS *);

/* Project the static candidate with caller-owned live column, prefix and
 * references. This does not establish that the live CPU executes this code.
 * World identity must match the authenticated source. Failure leaves out
 * unchanged. */
bool theron_v1_scene_ground_candidate_us(const TheronV1SceneGroundCandidateUS *,
    const Theron_V1_World *,int,int,uint8_t,uint8_t,const uint8_t *,size_t,
    uint16_t,const uint16_t *,size_t,TheronV1SceneGroundLookup *);
#endif
