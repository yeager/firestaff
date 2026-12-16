#include "theron_v1_cdda_transport.h"

bool theron_v1_cdda_transport_play(Theron_V1_CddaTransport *transport,
                                    const Theron_V1_CddaCommand *command,
                                    const char *cue_path,
                                    const char *verified_track02_md5) {
    Theron_CddaHandoff handoff;
    Theron_CddaStream next = {0};
    uint8_t track;
    if (!transport || !command || command->a != 0x83 ||
        command->dh != 0x83 ||
        !theron_v1_source_cdda_track_request(command->command, command->bh,
                                               command->al, &track) ||
        (track != 13 && track != 17) ||
        command->cl != (track == 13 ? 0x14 : 0x18)) return false;
    if (theron_v1_cdda_handoff_from_verified_media(cue_path,
            verified_track02_md5, track, &handoff) != THERON_TRACK01_CDDA_AVAILABLE ||
        handoff.index_lba != 0 ||
        !theron_v1_cdda_stream_start(&handoff, &next)) return false;
    next.play_once = 1;
    if (transport->fade_control && !theron_v1_cdda_stream_gain(&next, transport->fade_gain)) {
        theron_v1_cdda_stream_stop(&next);
        return false;
    }
    theron_v1_cdda_stream_stop(&transport->stream);
    transport->stream = next;
    transport->track = track;
    transport->disc_ready = 1;
    transport->paused = 0;
    return true;
}

bool theron_v1_cdda_transport_subq(const Theron_V1_CddaTransport *transport,
                                     Theron_V1_CddaSubq *subq) {
    if (!transport || !subq || (transport->track && !transport->stream.output_started))
        return false;
    subq->success = transport->disc_ready != 0;
    subq->first_byte = !subq->success ? 0 : !transport->track ||
        theron_v1_cdda_stream_finished(&transport->stream) ? 3 :
        transport->paused ? 2 : 0;
    return true;
}

bool theron_v1_cdda_transport_control(Theron_V1_CddaTransport *transport,
                                        const Theron_V1_CddaCommand *command) {
    if (!transport || !command) return false;
    if (command->command == THERON_V1_AUDIO_CD_PAUSE && command->a == 0) {
        /* System Card CD_PAUSE checks subQ and sends $DA only when playing. */
        Theron_V1_CddaSubq subq;
        if (!theron_v1_cdda_transport_subq(transport, &subq) || !subq.success)
            return false;
        if (subq.first_byte != 0) return true;
        if (!theron_v1_cdda_stream_pause(&transport->stream)) return false;
        transport->paused = 1;
        return true;
    }
    if (command->command == THERON_V1_AUDIO_CD_FADE &&
        (command->a == 0 || command->a == 0x0c)) {
        /* $F379 masks A to four bits and writes $180F. */
        if (!command->a && transport->track &&
            !theron_v1_cdda_stream_gain(&transport->stream, 1.0f)) return false;
        if (!command->a || !transport->fade_control) transport->fade_gain = 1.0f;
        transport->fade_control = command->a;
        return true;
    }
    return false;
}

bool theron_v1_cdda_transport_set_fade_gain(Theron_V1_CddaTransport *transport,
                                              float gain) {
    if (!transport || !(gain >= 0.0f && gain <= 1.0f) ||
        (!transport->fade_control && gain != 1.0f)) return false;
    if (transport->track && !theron_v1_cdda_stream_gain(&transport->stream, gain))
        return false;
    transport->fade_gain = gain;
    return true;
}

Theron_V1_CddaTransportStatus theron_v1_cdda_transport_pump(
    Theron_V1_CddaTransport *transport) {
    if (!transport) return THERON_V1_CDDA_TRANSPORT_ERROR;
    if (!transport->track) return THERON_V1_CDDA_TRANSPORT_IDLE;
    if (transport->paused) return THERON_V1_CDDA_TRANSPORT_PAUSED;
    if (!theron_v1_cdda_stream_pump(&transport->stream)) {
        theron_v1_cdda_stream_stop(&transport->stream);
        transport->track = 0;
        transport->paused = 0;
        return THERON_V1_CDDA_TRANSPORT_ERROR;
    }
    if (theron_v1_cdda_stream_finished(&transport->stream)) {
        theron_v1_cdda_stream_stop(&transport->stream);
        transport->track = 0;
        transport->paused = 0;
        return THERON_V1_CDDA_TRANSPORT_FINISHED;
    }
    return THERON_V1_CDDA_TRANSPORT_PLAYING;
}

void theron_v1_cdda_transport_stop(Theron_V1_CddaTransport *transport) {
    if (!transport) return;
    theron_v1_cdda_stream_stop(&transport->stream);
    transport->track = 0;
    transport->paused = 0;
    transport->disc_ready = 0;
    transport->fade_control = 0;
    transport->fade_gain = 0.0f;
}
