#ifndef THERON_V1_SCENE_POSE_OWNER_H
#define THERON_V1_SCENE_POSE_OWNER_H

#include "theron_v1_scene_record_pose.h"
#include "theron_v1_scene_ground_chain.h"

typedef struct {
    TheronV1SceneRecordPoseSource pose;
    uint32_t tag;
    bool jp;
} TheronV1ScenePoseOwnerSource;

typedef struct {
    uint16_t handle_0036, pointer_003a;
    uint8_t mpr3;
    TheronV1SceneRecordPoseState pose;
} TheronV1ScenePoseSelection;

typedef struct {
    uint8_t x_27ee, y_27ef, value_27f0, type_27f1;
} TheronV1ScenePartyFields;

/* Authenticate the regional $5142 selector and $C48B–$C4A0 party stores. */
bool theron_v1_scene_pose_owner_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1ScenePoseOwnerSource *out);

/* Project one $5142 lookup and the subsequent $C27A–$C2A2 decode.
 * The caller supplies the live $36/$37 handle, $00 base, and live physical
 * bank views. This is the first descriptor, not a chain walk. The caller
 * owns the $502F trigger, external $C72F/$539D calls, and $C2AF copy.
 * Only pointers wholly within mapped page 3 are supported. No writes to
 * bank views are performed. Views can alias. Failure leaves out unchanged. */
bool theron_v1_scene_pose_select(const TheronV1ScenePoseOwnerSource *source,
    uint8_t base_0000, uint16_t handle_0036,
    const TheronV1SceneRecordPoseState *before,
    TheronV1SceneGroundBankView view, void *context,
    TheronV1ScenePoseSelection *out);

/* Project $C48E–$C4A0 after the caller has executed $C14E.
 * Values are live after that call. $27F1 is the result of $5104/$5109,
 * whose low two bits are the high two bits of $37. It is not a facing
 * direction. This function does not establish that $C48B was reached. */
bool theron_v1_scene_pose_party_store(const TheronV1ScenePoseOwnerSource *source,
    const TheronV1SceneRecordPoseState *after_c14e, uint8_t handle_high_0037,
    TheronV1ScenePartyFields *party);
#endif
