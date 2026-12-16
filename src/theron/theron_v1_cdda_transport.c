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
    theron_v1_cdda_transport_stop(transport);
    transport->stream = next;
    transport->track = track;
    return true;
}

Theron_V1_CddaTransportStatus theron_v1_cdda_transport_pump(
    Theron_V1_CddaTransport *transport) {
    if (!transport) return THERON_V1_CDDA_TRANSPORT_ERROR;
    if (!transport->track) return THERON_V1_CDDA_TRANSPORT_IDLE;
    if (!theron_v1_cdda_stream_pump(&transport->stream)) {
        theron_v1_cdda_transport_stop(transport);
        return THERON_V1_CDDA_TRANSPORT_ERROR;
    }
    if (theron_v1_cdda_stream_finished(&transport->stream)) {
        theron_v1_cdda_transport_stop(transport);
        return THERON_V1_CDDA_TRANSPORT_FINISHED;
    }
    return THERON_V1_CDDA_TRANSPORT_PLAYING;
}

void theron_v1_cdda_transport_stop(Theron_V1_CddaTransport *transport) {
    if (!transport) return;
    theron_v1_cdda_stream_stop(&transport->stream);
    transport->track = 0;
}
