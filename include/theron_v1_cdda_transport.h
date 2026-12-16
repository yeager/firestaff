#ifndef THERON_V1_CDDA_TRANSPORT_H
#define THERON_V1_CDDA_TRANSPORT_H

#include "theron_v1_cdda_sequence_source.h"
#include "theron_v1_track02.h"

typedef struct {
    Theron_CddaStream stream;
    unsigned int track;
} Theron_V1_CddaTransport;

typedef enum {
    THERON_V1_CDDA_TRANSPORT_ERROR = -1,
    THERON_V1_CDDA_TRANSPORT_IDLE = 0,
    THERON_V1_CDDA_TRANSPORT_PLAYING = 1,
    THERON_V1_CDDA_TRANSPORT_FINISHED = 2
} Theron_V1_CddaTransportStatus;

/* Initialize to zero. Apply only the source sequence's track-13/17
 * CD_PLAY requests. The caller supplies the verified Track 02 MD5 and
 * its paired CUE. Other commands are rejected without changing transport.
 * A failed replacement leaves the current stream intact. */
bool theron_v1_cdda_transport_play(Theron_V1_CddaTransport *transport,
                                    const Theron_V1_CddaCommand *command,
                                    const char *cue_path,
                                    const char *verified_track02_md5);

/* Call regularly while active. Finishes after the source and SDL queue
 * drain. The caller owns CD_SUBQ, pause, fade and source IRQ timing. */
Theron_V1_CddaTransportStatus theron_v1_cdda_transport_pump(
    Theron_V1_CddaTransport *transport);
void theron_v1_cdda_transport_stop(Theron_V1_CddaTransport *transport);

#endif
