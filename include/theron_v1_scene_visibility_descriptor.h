#ifndef THERON_V1_SCENE_VISIBILITY_DESCRIPTOR_H
#define THERON_V1_SCENE_VISIBILITY_DESCRIPTOR_H

#include "theron_v1_scene_visibility_sample.h"
#include "theron_v1_scene_ground_scan.h"

typedef struct {
    uint32_t tag;
    bool jp;
    TheronV1SceneGroundScanSource records;
} TheronV1SceneVisibilityDescriptorSource;

typedef struct {
    uint8_t record_index, direction, descriptor_type, mask;
    uint8_t bank, scratch_8a, scratch_8c, scratch_8d, a, x, y;
    uint16_t pointer;
} TheronV1SceneVisibilityDescriptor;

typedef enum {
    THERON_VIS_DESC_INVALID = -1,
    THERON_VIS_DESC_FOLLOW_C8C0 = 0,
    THERON_VIS_DESC_TRAMPOLINE = 1
} TheronV1SceneVisibilityDescriptorRoute;

bool theron_v1_scene_visibility_descriptor_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneVisibilityDescriptorSource *out);

/* Enter at $C87B with a type-14 handle and the caller-owned live $532C
 * result (record byte 6), $AE direction masks, and $00/$AD/$BB/$B9/$BA/$B8.
 * The view supplies the live descriptor bank, which can differ from cold
 * media. On TRAMPOLINE the result describes the registers immediately before
 * the $45DD call. Its drawing and subsequent branches are outside this API.
 * Failure leaves out unchanged. */
TheronV1SceneVisibilityDescriptorRoute theron_v1_scene_visibility_descriptor(
    const TheronV1SceneVisibilityDescriptorSource *source,uint16_t handle,
    uint8_t record_byte6,uint8_t base,const uint8_t masks[4],uint8_t ad,
    uint8_t bb,uint8_t b9,uint8_t ba,uint8_t b8,
    TheronV1SceneGroundBankView view,void *context,
    TheronV1SceneVisibilityDescriptor *out);

typedef struct {
    uint16_t record_pointer;
    uint8_t record_bank, record_byte6;
    TheronV1SceneVisibilityDescriptor descriptor;
} TheronV1SceneVisibilityResolved;

/* Resolve $532C/$5331 through the live record tables and enter $C87B.
 * The record and descriptor views must remain stable during the call.
 * The final MPR3 mapping is descriptor.bank. Failure leaves out unchanged. */
TheronV1SceneVisibilityDescriptorRoute theron_v1_scene_visibility_descriptor_resolve(
    const TheronV1SceneVisibilityDescriptorSource *source,uint16_t handle,
    uint8_t base,const uint8_t masks[4],uint8_t ad,uint8_t bb,uint8_t b9,
    uint8_t ba,uint8_t b8,TheronV1SceneGroundBankView view,void *context,
    TheronV1SceneVisibilityResolved *out);
#endif
