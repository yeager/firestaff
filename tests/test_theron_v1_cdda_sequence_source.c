#include "theron_v1_cdda_sequence_source.h"

#include <assert.h>
#include <stdio.h>

static void check_play(const Theron_V1_CddaCommand *cmd, uint8_t track, uint8_t next) {
    assert(cmd->command == THERON_V1_AUDIO_CD_PLAY);
    assert(cmd->a == 0x83u && cmd->bh == 0x80u && cmd->dh == 0x83u);
    assert(cmd->al == track && cmd->cl == next);
}

static void test_request(void) {
    static const uint8_t phase[] = {1, 1, 2, 1, 5, 6, 6};
    for (unsigned int p = 0; p < 7; ++p) {
        Theron_V1_CddaSequence s = {(uint8_t)p, 7, 9};
        Theron_V1_CddaCommands out;
        assert(theron_v1_source_cdda_request(&s, &out));
        assert(s.phase == phase[p] && s.poll_delay == 7u);
        if (p == 0 || p == 3) {
            assert(out.count == 1u);
            check_play(&out.commands[0], 0x13u, 0x14u);
        } else if (p == 4 || p == 5) {
            assert(out.count == 1u && s.fade_delay == 0x96u);
            assert(out.commands[0].command == THERON_V1_AUDIO_CD_FADE);
            assert(out.commands[0].a == 0x0cu);
        } else {
            assert(out.count == 0u && s.fade_delay == 9u);
        }
    }
}

static void test_poll(void) {
    static const uint8_t zero_phase[] = {0, 2, 2, 4, 4};
    static const uint8_t nonzero_phase[] = {0, 1, 3, 3, 3};
    for (unsigned int p = 0; p <= 4; ++p) {
        for (unsigned int status = 0; status < 3; ++status) {
            Theron_V1_CddaSequence s = {(uint8_t)p, 0, 0};
            Theron_V1_CddaSubq subq = {status != 2u, status == 1u};
            Theron_V1_CddaCommands out;
            assert(theron_v1_source_cdda_needs_subq(&s) == (p != 0u));
            assert(theron_v1_source_cdda_poll(&s, &subq, &out));
            assert(s.poll_delay == 10u);
            assert(s.phase == (status == 2u && p ? 0u :
                               status == 1u ? nonzero_phase[p] : zero_phase[p]));
            if (status == 1u && (p == 2u || p == 4u)) {
                assert(out.count == 1u);
                check_play(&out.commands[0], 0x17u, 0x18u);
            } else assert(out.count == 0u);
        }
    }
    for (unsigned int p = 5; p <= 6; ++p) {
        Theron_V1_CddaSequence s = {(uint8_t)p, 0, 1};
        Theron_V1_CddaCommands out;
        assert(theron_v1_source_cdda_poll(&s, NULL, &out) && out.count == 0u);
        for (unsigned int i = 0; i < 10; ++i) theron_v1_source_cdda_tick(&s);
        assert(s.poll_delay == 0u && s.fade_delay == 0u);
        assert(theron_v1_source_cdda_poll(&s, NULL, &out));
        assert(out.count == (p == 5u ? 3u : 2u));
        assert(out.commands[0].command == THERON_V1_AUDIO_CD_PAUSE);
        assert(out.commands[1].command == THERON_V1_AUDIO_CD_FADE);
        assert(out.commands[1].a == 0u);
        if (p == 5u) {
            assert(s.phase == 1u);
            check_play(&out.commands[2], 0x13u, 0x14u);
        } else assert(s.phase == 6u);
    }
    {
        Theron_V1_CddaSequence s = {1, 0, 0};
        Theron_V1_CddaCommands out;
        assert(!theron_v1_source_cdda_poll(&s, NULL, &out));
        assert(s.phase == 1u && s.poll_delay == 0u);
        s.phase = 7;
        assert(!theron_v1_source_cdda_request(&s, &out));
        assert(!theron_v1_source_cdda_poll(&s, NULL, &out));
    }
}

int main(void) {
    test_request();
    test_poll();
    puts("PASS: theron_v1_cdda_sequence_source");
    return 0;
}
