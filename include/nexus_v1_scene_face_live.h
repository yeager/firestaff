#ifndef NEXUS_V1_SCENE_FACE_LIVE_H
#define NEXUS_V1_SCENE_FACE_LIVE_H

#include "nexus_v1_scene_face_material.h"

typedef enum {
    NEXUS_V1_LIVE_FACE_VISIBILITY,
    NEXUS_V1_LIVE_FACE_SCREEN,
    NEXUS_V1_LIVE_FACE_DEPTH,
    NEXUS_V1_LIVE_FACE_MATERIAL
} Nexus_V1_LiveFaceStage;

typedef struct {
    Nexus_V1_LiveFaceStage stage;
    uint32_t face_address, visibility, corners[4];
    int32_t depths[4];
    Nexus_V1_SceneFaceMaterial material;
} Nexus_V1_LiveFace;

/* Execute the face gates at 0608F098..0608F1D4 and, when admitted,
 * the material stores at 0608F1E4. The node supplies the face and
 * visibility arrays. The live renderer context supplies the projected
 * screen and camera arrays. vertex_count bounds both arrays.
 * A culled face is a successful result. Failure leaves RAM and output
 * unchanged. Command construction and bucket insertion follow separately. */
int nexus_v1_scene_face_prepare_live(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, size_t face_index, size_t vertex_count,
    Nexus_V1_LiveFace *output);
#endif
