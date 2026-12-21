#ifndef NEXUS_V1_FACE_VISIBILITY_H
#define NEXUS_V1_FACE_VISIBILITY_H

#include <stdint.h>

/* Transform a source normal with the rotation part of a 16.16 matrix.
 * The SH-2 MAC result is extracted at bits 16..47. Arrays may alias. */
int nexus_v1_face_transform_normal(const int32_t matrix[12],
                                    const int32_t normal[3],
                                    int32_t transformed[3]);

/* Reproduce the face flag word at SH-2 0x0608eece..0x0608ef92.
 * Inputs are the transformed normal, the direction vector, and the first
 * two transformed face vertices. The second vertex is used when the first
 * has zero depth. The low word holds the sort bucket and the high word
 * records the facing rejection. Selected depths zero and one are rejected
 * as markers. This does not establish draw ownership or clipping. */
/* Compute the 0..31 lighting bucket for a camera-space normal. */
int nexus_v1_face_normal_shade(const int32_t normal[3],
    const int32_t direction[3], uint32_t *shade);
int nexus_v1_face_visibility_flags(const int32_t normal[3],
                                    const int32_t direction[3],
                                    const int32_t first[3],
                                    const int32_t second[3],
                                    uint32_t *flags);

#endif
