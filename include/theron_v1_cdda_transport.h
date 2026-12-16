#ifndef THERON_V1_CDDA_TRANSPORT_H
#define THERON_V1_CDDA_TRANSPORT_H

#include "theron_v1_cdda_sequence_source.h"
#include "theron_v1_track02.h"

typedef struct {
    Theron_CddaStream stream;
    unsigned int track;
    int paused;
    int disc_ready;
    uint8_t fade_control;
    float fade_gain;
} Theron_V1_CddaTransport;

typedef enum {
    THERON_V1_CDDA_TRANSPORT_ERROR = -1,
    THERON_V1_CDDA_TRANSPORT_IDLE = 0,
    THERON_V1_CDDA_TRANSPORT_PLAYING = 1,
    THERON_V1_CDDA_TRANSPORT_FINISHED = 2,
    THERON_V1_CDDA_TRANSPORT_PAUSED = 3
} Theron_V1_CddaTransportStatus;

/* Initialize to zero. Apply only the source sequence's track-13/17
 * CD_PLAY requests. The caller supplies the verified Track 02 MD5 and
 * its paired CUE. Other commands are rejected without changing transport.
 * A failed replacement leaves the current stream intact. */
bool theron_v1_cdda_transport_play(Theron_V1_CddaTransport *transport,
                                    const Theron_V1_CddaCommand *command,
                                    const char *cue_path,
                                    const char *verified_track02_md5);

/* Only the first CD_SUBQ byte is used by the source sequence.
 * A transport without a bound disc returns success=false in subq. */
bool theron_v1_cdda_transport_subq(const Theron_V1_CddaTransport *transport,
                                     Theron_V1_CddaSubq *subq);
/* Apply the sequence's CD_PAUSE or CD_FADE command. A fade command
 * records the hardware control nibble. The caller supplies timed gain
 * updates through set_fade_gain. */
bool theron_v1_cdda_transport_control(Theron_V1_CddaTransport *transport,
                                        const Theron_V1_CddaCommand *command);
bool theron_v1_cdda_transport_set_fade_gain(Theron_V1_CddaTransport *transport,
                                              float gain);
/* Call regularly while active. Finishes after the source and SDL queue
 * drain. The caller owns source IRQ timing and fade progression. */
Theron_V1_CddaTransportStatus theron_v1_cdda_transport_pump(
    Theron_V1_CddaTransport *transport);
void theron_v1_cdda_transport_stop(Theron_V1_CddaTransport *transport);

#endif
