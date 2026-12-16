#include "theron_v1_cdda_sequence_source.h"

static void command(Theron_V1_CddaCommands *out,
                    Theron_V1_SyscardAudioCommand vector, uint8_t a) {
    Theron_V1_CddaCommand *cmd = &out->commands[out->count++];
    *cmd = (Theron_V1_CddaCommand){.command = vector, .a = a};
}

static void play(Theron_V1_CddaSequence *sequence,
                 Theron_V1_CddaCommands *out, uint8_t track, uint8_t next,
                 uint8_t phase) {
    Theron_V1_CddaCommand *cmd = &out->commands[out->count++];
    *cmd = (Theron_V1_CddaCommand){
        .command = THERON_V1_AUDIO_CD_PLAY, .a = 0x83u, .bh = 0x80u,
        .al = track, .cl = next, .dh = 0x83u
    };
    sequence->phase = phase;
}

void theron_v1_source_cdda_tick(Theron_V1_CddaSequence *sequence) {
    if (!sequence) return;
    if (sequence->poll_delay) --sequence->poll_delay;
    if (sequence->fade_delay) --sequence->fade_delay;
}

bool theron_v1_source_cdda_request(Theron_V1_CddaSequence *sequence,
                                   Theron_V1_CddaCommands *out) {
    if (!sequence || !out || sequence->phase > 6u) return false;
    *out = (Theron_V1_CddaCommands){0};
    /* $43D9-$440B starts track 13 from phase 0 or 3. Phases 4 and 5
     * request the fade and arm the source's $96 interrupt countdown. */
    if (sequence->phase == 0u || sequence->phase == 3u) {
        play(sequence, out, 0x13u, 0x14u, 1u);
    } else if (sequence->phase == 4u || sequence->phase == 5u) {
        ++sequence->phase;
        sequence->fade_delay = 0x96u;
        command(out, THERON_V1_AUDIO_CD_FADE, 0x0cu);
    }
    return true;
}

bool theron_v1_source_cdda_needs_subq(const Theron_V1_CddaSequence *sequence) {
    return sequence && sequence->poll_delay == 0u &&
           sequence->phase >= 1u && sequence->phase <= 4u;
}

bool theron_v1_source_cdda_poll(Theron_V1_CddaSequence *sequence,
                               const Theron_V1_CddaSubq *subq,
                               Theron_V1_CddaCommands *out) {
    if (!sequence || !out || sequence->phase > 6u ||
        (theron_v1_source_cdda_needs_subq(sequence) && !subq)) return false;
    *out = (Theron_V1_CddaCommands){0};
    if (sequence->poll_delay) return true;
    sequence->poll_delay = 0x0au;

    /* $4461-$447A clears the phase on a CD_SUBQ error. */
    if (sequence->phase >= 1u && sequence->phase <= 4u) {
        if (!subq->success) {
            sequence->phase = 0u;
            return true;
        }
        if (sequence->phase == 1u || sequence->phase == 3u) {
            if (!subq->first_byte) ++sequence->phase;
        } else if (subq->first_byte) {
            play(sequence, out, 0x17u, 0x18u, 3u);
        }
    } else if ((sequence->phase == 5u || sequence->phase == 6u) &&
               !sequence->fade_delay) {
        command(out, THERON_V1_AUDIO_CD_PAUSE, 0u);
        command(out, THERON_V1_AUDIO_CD_FADE, 0u);
        if (sequence->phase == 5u)
            play(sequence, out, 0x13u, 0x14u, 1u);
    }
    return true;
}
