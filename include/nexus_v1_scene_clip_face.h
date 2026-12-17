#ifndef NEXUS_V1_SCENE_CLIP_FACE_H
#define NEXUS_V1_SCENE_CLIP_FACE_H
#include <stdint.h>

typedef struct {
    int16_t left, right, top, bottom;
} Nexus_V1_SceneClipBounds;

/* Reproduce the SH-2 face screen-bound tests and corner reordering at
 * 0x0608f37e..0x0608f4cc. Each word packs signed X then Y. The control
 * result is the pre-material rotation word in R13. The original can
 * replace all four words with its sentinel. Output is unchanged on failure.
 * This operation does not authorize submission. */
int nexus_v1_scene_clip_face(const uint32_t input[4],
                              Nexus_V1_SceneClipBounds bounds,
                              uint32_t output[4], uint32_t *control);
#endif
