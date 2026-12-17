#ifndef NEXUS_V1_SATURN_POSITION_H
#define NEXUS_V1_SATURN_POSITION_H

#include <stdint.h>
#include <stddef.h>

/*
 * Convert the signed grid words and signed offset longs consumed by the
 * Japanese retail SH-2 routine at 0x0601abc0 into world X/Z words.
 * Offset inputs are the longs at source offsets 8 and 12. Arithmetic
 * follows the SH-2's 32-bit wrapping and signed fixed multiply.
 * Return zero for a null output pointer. Height is handled separately.
 */
int nexus_v1_saturn_position(int16_t grid_x, int16_t grid_z,
                              int32_t offset_x, int32_t offset_z,
                              int32_t output_xz[2]);

/* Decode the source placement record consumed by 0x0601abc0.
 * The record contains signed grid words at 0/2 and signed offset longs
 * at 8/12 in Saturn byte order. Height is supplied by its separate owner.
 * Output is unchanged on failure. */
int nexus_v1_saturn_placement_position(const uint8_t *record, size_t size,
                                      int32_t height, int32_t position[3]);

/* Convert between the four source heading words and Firestaff's
 * N/E/S/W grid directions. Non-cardinal headings remain continuous
 * source angles and cannot be represented by a grid direction.
 * Outputs are unchanged on failure. */
int nexus_v1_saturn_heading_direction(uint16_t heading, int *direction);
int nexus_v1_saturn_direction_heading(int direction, uint16_t *heading);

#endif
