#include "theron_v1_vrr_mask_source.h"
#include "theron_v1_source_plane_mask.h"

#include <string.h>

bool theron_v1_vrr_mask_buffer(const uint8_t vrr[32], uint8_t first_row,
                                  uint8_t height, uint8_t mask, uint8_t control,
                                  uint8_t buffer[32]) {
    uint8_t result[32];
    unsigned int rows;
    if (!vrr || !buffer || first_row >= 8 || height == 0 || height > 8)
        return false;
    /* $BA0B-$BA17 clamps $B8+$BA to eight, then subtracts $BA.
     * A zero count would wrap the source loop's decrement, so it is
     * outside this bounded helper's contract. */
    rows = (unsigned int)first_row + height;
    if (rows > 8) rows = 8;
    rows -= first_row;
    memcpy(result, vrr, sizeof(result));
    for (unsigned int row = first_row; row < first_row + rows; ++row) {
        uint8_t planes[4] = {result[2 * row], result[2 * row + 1],
                             result[16 + 2 * row], result[17 + 2 * row]};
        theron_v1_source_plane_mask(planes, mask, control);
        result[2 * row] = planes[0];
        result[2 * row + 1] = planes[1];
        result[16 + 2 * row] = planes[2];
        result[17 + 2 * row] = planes[3];
    }
    memcpy(buffer, result, sizeof(result));
    return true;
}
