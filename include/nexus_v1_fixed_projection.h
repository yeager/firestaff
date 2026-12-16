#ifndef NEXUS_V1_FIXED_PROJECTION_H
#define NEXUS_V1_FIXED_PROJECTION_H

#include <stdint.h>
#include <stddef.h>

/*
 * Compose two row-major 3x4 affine matrices as observed at SH-2 0x06088c72.
 * The output may alias either input. Return zero on arithmetic overflow.
 */
int nexus_v1_fixed_compose(const int32_t left[12], const int32_t right[12],
                          int32_t output[12]);

/*
 * Evaluate the 16.16 matrix projection observed in the Nexus Ymir captures.
 * Matrix rows contain three coefficients followed by a translation.
 * Return zero for invalid pointers, arithmetic overflow or zero depth.
 * Clipping, instance ownership and renderer admission are handled separately.
 */
int nexus_v1_fixed_project(const int32_t xyz[3], const int32_t matrix[12],
                           int32_t xy[2]);

/*
 * Project an ordered vertex stream into SH-2 X-high/Y-low table words.
 * The output must not overlap the inputs. On invalid input or an
 * unrepresentable coordinate, return zero without writing the table.
 */
int nexus_v1_fixed_project_table(const int32_t (*vertices)[3], size_t vertex_count,
                                 const int32_t matrix[12], uint32_t *table,
                                 size_t table_count);

/*
 * Gather the four packed projected vertices in face-index order, as in
 * the SH-2 primitive builder at 0x0608f0c2..0x0608f0e2. Clipping and
 * winding changes occur later. Invalid indices leave the output unchanged.
 */
int nexus_v1_fixed_face(const uint32_t *table, size_t table_count,
                        const uint16_t indices[4], uint32_t corners[4]);

/*
 * Apply the retail primitive builder's screen-bound and distance ordering.
 * Bounds are signed X-min, X-max, Y-min, Y-max. Return 1 for an ordered
 * face, 0 for a horizontal face (the four SH-2 sentinel words are written),
 * or -1 for invalid arguments. Input and output may alias.
 */
int nexus_v1_fixed_face_order(const uint32_t corners[4], const int32_t bounds[4],
                              uint32_t ordered[4]);

#endif
