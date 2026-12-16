#include "theron_v1_cdda_transport.h"

#include <assert.h>
#include <stdlib.h>

#ifndef FIRESTAFF_NO_SDL_AUDIO
#include <SDL3/SDL.h>
#endif

int main(void) {
    Theron_V1_CddaTransport transport = {0};
    Theron_V1_CddaSequence sequence = {0};
    Theron_V1_CddaCommands commands;
    assert(theron_v1_cdda_transport_pump(&transport) == THERON_V1_CDDA_TRANSPORT_IDLE);
    assert(theron_v1_cdda_transport_pump(NULL) == THERON_V1_CDDA_TRANSPORT_ERROR);
    assert(theron_v1_source_cdda_request(&sequence, &commands) && commands.count == 1);
    {
        Theron_V1_CddaCommand bad = commands.commands[0];
        bad.cl = 0x18;
        assert(!theron_v1_cdda_transport_play(&transport, &bad, NULL, NULL));
        bad = commands.commands[0];
        bad.command = THERON_V1_AUDIO_CD_FADE;
        assert(!theron_v1_cdda_transport_play(&transport, &bad, NULL, NULL));
        assert(!theron_v1_cdda_transport_play(&transport, &commands.commands[0],
                                               NULL, NULL));
        assert(transport.track == 0);
    }
#ifndef FIRESTAFF_NO_SDL_AUDIO
    {
        /* Four bytes exercise finite PCM queue draining only. */
        const uint8_t pcm[4] = {0};
        Theron_CddaHandoff h = {0};
        Theron_CddaStream stream = {0};
        h.status = THERON_TRACK01_CDDA_AVAILABLE;
        h.original_cdda = h.playback_handoff_ready = 1;
        h.audio_file_bytes = h.audio_data_bytes = sizeof(pcm);
        h.audio_sector_count = 1;
        assert(theron_v1_cdda_stream_start_memory(&h, pcm, sizeof(pcm), &stream));
        stream.play_once = 1;
        assert(theron_v1_cdda_stream_pump(&stream));
        assert(stream.input_ended && stream.loop_count == 0);
        for (unsigned int i = 0; i < 300 && !theron_v1_cdda_stream_finished(&stream); ++i)
            SDL_Delay(10);
        assert(theron_v1_cdda_stream_finished(&stream));
        theron_v1_cdda_stream_stop(&stream);
    }
    {
        const char *cue = getenv("FIRESTAFF_THERON_CDDA_TEST_CUE");
        const char *md5 = getenv("FIRESTAFF_THERON_CDDA_TEST_MD5");
        if (cue && md5) {
            Theron_V1_CddaSubq subq = {true, 1};
            assert(theron_v1_cdda_transport_play(&transport, &commands.commands[0], cue, md5));
            assert(transport.track == 13);
            assert(theron_v1_cdda_transport_pump(&transport) == THERON_V1_CDDA_TRANSPORT_PLAYING);
            assert(!theron_v1_cdda_transport_play(&transport, &commands.commands[0],
                                                   cue, "unverified"));
            assert(transport.track == 13);
            sequence = (Theron_V1_CddaSequence){2, 0, 0};
            assert(theron_v1_source_cdda_poll(&sequence, &subq, &commands));
            assert(commands.count == 1 && sequence.phase == 3);
            assert(theron_v1_cdda_transport_play(&transport, &commands.commands[0], cue, md5));
            assert(transport.track == 17);
            assert(theron_v1_cdda_transport_pump(&transport) == THERON_V1_CDDA_TRANSPORT_PLAYING);
            theron_v1_cdda_transport_stop(&transport);
            assert(theron_v1_cdda_transport_pump(&transport) == THERON_V1_CDDA_TRANSPORT_IDLE);
        }
    }
#endif
    return 0;
}
