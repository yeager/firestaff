#ifndef NEXUS_V1_SCENE_FACE_GATHER_H
#define NEXUS_V1_SCENE_FACE_GATHER_H

#include "nexus_v1_dungeon.h"

/* Gather four packed screen words in source face order, as SH-2
 * 0x0608f0bc..0x0608f0e2 does. Screen words must include any preserved
 * workspace values from partial writes. The result is a staging candidate;
 * clipping, face flags, material and command admission remain separate.
 * Output is unchanged on invalid indices or input. */
int nexus_v1_scene_face_gather(const Nexus_V1_DgnStructure3Face *face,
                                const uint16_t (*screen)[2], size_t vertex_count,
                                uint32_t output[4]);
#endif
