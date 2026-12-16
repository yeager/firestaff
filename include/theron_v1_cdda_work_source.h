#ifndef THERON_V1_CDDA_WORK_SOURCE_H
#define THERON_V1_CDDA_WORK_SOURCE_H

#include <stdbool.h>
#include <stdint.h>

/* Apply $40DC STZ $3D at its source execution point. $3D is shared
 * zero-page storage; the caller owns its other readers and writers. */
void theron_v1_source_cdda_work_clear(uint8_t *zp3d);

/* Apply $410A-$4116: compare the byte at $28B7 with $2FFC (US $2FFD),
 * set bit 0 of $3D on unsigned >=, then report whether BBR0 falls
 * through to the CDDA poll. Other bits and a previously set bit survive.
 * A null pointer returns false. */
bool theron_v1_source_cdda_work_compare(uint8_t *zp3d, uint8_t elapsed,
                                            uint8_t limit);

#endif
