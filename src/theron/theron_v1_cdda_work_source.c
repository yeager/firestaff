#include "theron_v1_cdda_work_source.h"

void theron_v1_source_cdda_work_clear(uint8_t *zp3d) {
    if (zp3d) *zp3d = 0;
}

bool theron_v1_source_cdda_work_compare(uint8_t *zp3d, uint8_t elapsed,
                                            uint8_t limit) {
    if (!zp3d) return false;
    if (elapsed >= limit) *zp3d |= 1u;
    return (*zp3d & 1u) != 0;
}
