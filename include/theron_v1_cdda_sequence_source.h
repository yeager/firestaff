#ifndef THERON_V1_CDDA_SEQUENCE_SOURCE_H
#define THERON_V1_CDDA_SEQUENCE_SOURCE_H

#include "theron_v1_syscard_audio_source.h"

typedef struct {
    uint8_t phase;       /* $43D6 JP / $43D9 US, supported 0..6 */
    uint8_t poll_delay;  /* $42BA JP / $42BD US */
    uint8_t fade_delay;  /* $42BB JP / $42BE US */
} Theron_V1_CddaSequence;

typedef struct {
    Theron_V1_SyscardAudioCommand command;
    uint8_t a, bh, al, cl, dh;
} Theron_V1_CddaCommand;

typedef struct {
    unsigned int count;
    Theron_V1_CddaCommand commands[3];
} Theron_V1_CddaCommands;

typedef struct {
    bool success;
    uint8_t first_byte;  /* first byte of the CD_SUBQ buffer */
} Theron_V1_CddaSubq;

/* $42D0: call only for the source's eligible non-raster IRQ path. */
void theron_v1_source_cdda_tick(Theron_V1_CddaSequence *sequence);

/* $43D7 JP / $43DA US. Commands are emitted in source order. */
bool theron_v1_source_cdda_request(Theron_V1_CddaSequence *sequence,
                                   Theron_V1_CddaCommands *out);

/* Query before polling. When true, perform CD_SUBQ and pass its result to
 * poll. The source checks the status and first buffer byte synchronously. */
bool theron_v1_source_cdda_needs_subq(const Theron_V1_CddaSequence *sequence);
bool theron_v1_source_cdda_poll(Theron_V1_CddaSequence *sequence,
                               const Theron_V1_CddaSubq *subq,
                               Theron_V1_CddaCommands *out);

#endif
