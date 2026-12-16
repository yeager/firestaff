#ifndef THERON_V1_CDDA_SCHEDULE_SOURCE_H
#define THERON_V1_CDDA_SCHEDULE_SOURCE_H

#include "theron_v1_cdda_sequence_source.h"

/* $42BF-$42DF (JP): after reading VDC status, skip the countdown
 * path when bit 2 is set. The caller owns the single status read and
 * the IRQ schedule. A false result means no countdown was applied. */
bool theron_v1_source_cdda_irq(Theron_V1_CddaSequence *sequence,
                                 uint8_t vdc_status);

typedef enum {
    THERON_V1_CDDA_SERVICE_INVALID = -1,
    THERON_V1_CDDA_SERVICE_SKIPPED = 0,
    THERON_V1_CDDA_SERVICE_NEEDS_SUBQ = 1,
    THERON_V1_CDDA_SERVICE_POLLED = 2
} Theron_V1_CddaServiceResult;

/* $4114-$4119 (JP): BBR0 $3D bypasses the poll when bit 0 is clear.
 * Query needs_subq only when this gate is open. If a subQ response is
 * required but absent, the sequence and output are unchanged. */
bool theron_v1_source_cdda_main_eligible(uint8_t zp3d);
Theron_V1_CddaServiceResult theron_v1_source_cdda_service(
    Theron_V1_CddaSequence *sequence, uint8_t zp3d,
    const Theron_V1_CddaSubq *subq, Theron_V1_CddaCommands *out);

#endif
