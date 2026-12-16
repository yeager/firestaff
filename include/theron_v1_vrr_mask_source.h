#ifndef THERON_V1_VRR_MASK_SOURCE_H
#define THERON_V1_VRR_MASK_SOURCE_H

#include <stdbool.h>
#include <stdint.h>

/* Model $B9C5 followed by $BA05-$BA47 for a bounded, nonempty
 * row range. vrr contains the 32 bytes actually read from alternating
 * VDC ports, in transfer order. first_row and height represent $BA/$B8.
 * mask and control are the already-computed $A9/$B7 bytes. The result
 * is the complete $2062 buffer. The caller owns VRR timing and inputs.
 * Invalid pointers or ranges leave the output unchanged. */
bool theron_v1_vrr_mask_buffer(const uint8_t vrr[32], uint8_t first_row,
                                  uint8_t height, uint8_t mask, uint8_t control,
                                  uint8_t buffer[32]);

#endif
