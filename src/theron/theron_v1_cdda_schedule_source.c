#include "theron_v1_cdda_schedule_source.h"

bool theron_v1_source_cdda_irq(Theron_V1_CddaSequence *sequence,
                                 uint8_t vdc_status) {
    if (!sequence || (vdc_status & 0x04u)) return false;
    theron_v1_source_cdda_tick(sequence);
    return true;
}

bool theron_v1_source_cdda_main_eligible(uint8_t zp3d) {
    return (zp3d & 1u) != 0;
}

Theron_V1_CddaServiceResult theron_v1_source_cdda_service(
    Theron_V1_CddaSequence *sequence, uint8_t zp3d,
    const Theron_V1_CddaSubq *subq, Theron_V1_CddaCommands *out) {
    if (!sequence || !out || sequence->phase > 6u)
        return THERON_V1_CDDA_SERVICE_INVALID;
    if (!theron_v1_source_cdda_main_eligible(zp3d)) {
        *out = (Theron_V1_CddaCommands){0};
        return THERON_V1_CDDA_SERVICE_SKIPPED;
    }
    if (theron_v1_source_cdda_needs_subq(sequence) && !subq)
        return THERON_V1_CDDA_SERVICE_NEEDS_SUBQ;
    if (!theron_v1_source_cdda_poll(sequence, subq, out))
        return THERON_V1_CDDA_SERVICE_INVALID;
    return THERON_V1_CDDA_SERVICE_POLLED;
}
