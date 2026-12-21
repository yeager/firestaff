#ifndef NEXUS_V1_SCENE_VERTEX_H
#define NEXUS_V1_SCENE_VERTEX_H

#include <stdint.h>
#include <stddef.h>

enum {
    NEXUS_V1_VERTEX_X_WRITTEN = 1,
    NEXUS_V1_VERTEX_Y_WRITTEN = 2,
    NEXUS_V1_VERTEX_Z_WRITTEN = 4
};

typedef struct {
    int32_t xyz[3];
    unsigned written;
} Nexus_V1_SceneVertexResult;

/* Transform a position with a 16.16 matrix, including translation.
 * Matches the point transform at SH-2 0608EE78. The input and output
 * positions may alias. Failure leaves output unchanged. */
int nexus_v1_scene_transform_point(const int32_t matrix[12],
    const int32_t point[3], int32_t output[3]);
/* Reproduce one 0608EECE normal-code entry. The first indexed vertex is
 * used unless its Z word is zero, in which case the second is selected.
 * The output retains the SH-2 sentinel for Z values zero and one. */
int nexus_v1_scene_normal_code(const int32_t matrix[12], const int32_t position[3],
    const int32_t direction[3], const int32_t first[3], const int32_t second[3],
    uint32_t *output);
/* Compose a point batch and a face-flag batch using high work RAM.
 * Points are transformed before normals read the context's camera vertex base.
 * Output spans must be disjoint from source records and each other.
 * Failure leaves RAM unchanged. */
int nexus_v1_scene_bounds_transform(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, uint32_t context_address);
/* Execute the 0608EFb8 normal lighting batch. The caller supplies the
 * direction address from the live R7 argument. Node +0 is the count,
 * +20 the source normals and +36 the destination shade words. Context +64
 * points to the rotation matrix. Failure leaves RAM unchanged. */
int nexus_v1_scene_bounds_normal_shades(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, uint32_t context_address, uint32_t direction_address);
/* Execute only the optional point transformation at the end of 0608A308.
 * Node +40 is the destination and context +72 supplies the matrix. */
int nexus_v1_scene_bounds_transform_points(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, uint32_t context_address);
/* Execute only 0608A376, which computes face flags from the existing
 * camera vertices. The optional point destination at node +40 is untouched.
 * Failure leaves RAM unchanged. */
int nexus_v1_scene_bounds_face_flags(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, uint32_t context_address);

/* Transform consecutive XYZ records as in the loop at 0608EE7C.
 * Input and output may be identical or disjoint. The matrix must be
 * disjoint from the output. Zero points and partial overlaps are rejected. */
int nexus_v1_scene_transform_points(const int32_t matrix[12],
    const int32_t (*points)[3], size_t count, int32_t (*output)[3]);

/* Reproduce the camera-space workspace writes in SH-2 0x0608ed00.
 * Bounds are the signed depth limits and X/Y projection scales passed to
 * that routine. Unwritten coordinates are zero in the result and must
 * leave the caller's existing workspace untouched. This does not produce
 * packed screen coordinates or authorize a draw. */
int nexus_v1_scene_vertex_transform(const int32_t matrix[12],
                                      const int32_t vertex[3],
                                      int32_t depth_min, int32_t depth_max,
                                      int32_t scale_x, int32_t scale_y,
                                      Nexus_V1_SceneVertexResult *output);

#endif
