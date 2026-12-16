#include "theron_v1_cdda_schedule_source.h"
#include <assert.h>
#include <stddef.h>

int main(void) {
    for (unsigned int status = 0; status < 256; ++status) {
        Theron_V1_CddaSequence s = {2, 1, 7};
        bool tick = theron_v1_source_cdda_irq(&s, (uint8_t)status);
        assert(tick == !(status & 4));
        assert(s.poll_delay == (tick ? 0 : 1));
        assert(s.fade_delay == (tick ? 6 : 7));
    }
    assert(!theron_v1_source_cdda_irq(NULL, 0));
    for (unsigned int flags = 0; flags < 256; ++flags) {
        Theron_V1_CddaSequence s = {2, 0, 0};
        Theron_V1_CddaCommands out = {.count = 3};
        Theron_V1_CddaSubq subq = {true, 3};
        assert(theron_v1_source_cdda_main_eligible((uint8_t)flags) == !!(flags & 1));
        if (!(flags & 1)) {
            assert(theron_v1_source_cdda_service(&s, (uint8_t)flags, NULL, &out)
                   == THERON_V1_CDDA_SERVICE_SKIPPED);
            assert(s.phase == 2 && s.poll_delay == 0 && out.count == 0);
        } else {
            assert(theron_v1_source_cdda_service(&s, (uint8_t)flags, NULL, &out)
                   == THERON_V1_CDDA_SERVICE_NEEDS_SUBQ);
            assert(s.phase == 2 && s.poll_delay == 0 && out.count == 3);
            assert(theron_v1_source_cdda_service(&s, (uint8_t)flags, &subq, &out)
                   == THERON_V1_CDDA_SERVICE_POLLED);
            assert(s.phase == 3 && s.poll_delay == 10 && out.count == 1);
            assert(out.commands[0].command == THERON_V1_AUDIO_CD_PLAY &&
                   out.commands[0].al == 0x17);
        }
    }
    {
        Theron_V1_CddaSequence s = {5, 0, 0};
        Theron_V1_CddaCommands out;
        assert(theron_v1_source_cdda_service(&s, 1, NULL, &out)
               == THERON_V1_CDDA_SERVICE_POLLED);
        assert(out.count == 3 && s.phase == 1);
        assert(out.commands[0].command == THERON_V1_AUDIO_CD_PAUSE);
        assert(out.commands[1].command == THERON_V1_AUDIO_CD_FADE);
        assert(out.commands[2].command == THERON_V1_AUDIO_CD_PLAY);
    }
    return 0;
}
