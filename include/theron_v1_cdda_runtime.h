#ifndef THERON_V1_CDDA_RUNTIME_H
#define THERON_V1_CDDA_RUNTIME_H

#include "theron_v1_cdda_schedule_source.h"
#include "theron_v1_cdda_transport.h"

typedef struct {
    Theron_V1_CddaSequence sequence;
    Theron_V1_CddaTransport transport;
} Theron_V1_CddaRuntime;

typedef enum {
    THERON_V1_CDDA_RUNTIME_TRANSPORT_ERROR = -2,
    THERON_V1_CDDA_RUNTIME_INVALID = -1,
    THERON_V1_CDDA_RUNTIME_SKIPPED = 0,
    THERON_V1_CDDA_RUNTIME_OK = 1
} Theron_V1_CddaRuntimeResult;

/* Zero-initialize before use. The caller supplies the source event, IRQ
 * status, main-loop flag and verified media. Commands execute in source order.
 * On transport failure the sequence remains unchanged, but earlier commands
 * in the batch may already have taken effect. completed reports that count. */
Theron_V1_CddaRuntimeResult theron_v1_cdda_runtime_request(
    Theron_V1_CddaRuntime *runtime, const char *cue, const char *md5,
    unsigned *completed);
Theron_V1_CddaRuntimeResult theron_v1_cdda_runtime_service(
    Theron_V1_CddaRuntime *runtime, uint8_t zp3d, const char *cue,
    const char *md5, unsigned *completed);
bool theron_v1_cdda_runtime_irq(Theron_V1_CddaRuntime *runtime,
                                  uint8_t vdc_status);
Theron_V1_CddaTransportStatus theron_v1_cdda_runtime_pump(
    Theron_V1_CddaRuntime *runtime);
void theron_v1_cdda_runtime_stop(Theron_V1_CddaRuntime *runtime);

#endif
