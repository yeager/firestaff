#include "theron_v1_cdda_runtime.h"

#include <assert.h>
#include <stdlib.h>

int main(void)
{
    Theron_V1_CddaRuntime runtime = {0};
    unsigned completed = 99;
    const char *cue = getenv("FIRESTAFF_THERON_CDDA_TEST_CUE");
    const char *md5 = getenv("FIRESTAFF_THERON_CDDA_TEST_MD5");
    assert(theron_v1_cdda_runtime_request(&runtime, NULL, NULL, &completed) ==
           THERON_V1_CDDA_RUNTIME_TRANSPORT_ERROR);
    assert(completed == 0 && runtime.sequence.phase == 0);
    assert(theron_v1_cdda_runtime_service(&runtime, 0, NULL, NULL, &completed) ==
           THERON_V1_CDDA_RUNTIME_SKIPPED && completed == 0);
    runtime.sequence = (Theron_V1_CddaSequence){4, 0, 0};
    assert(theron_v1_cdda_runtime_request(&runtime, NULL, NULL, &completed) ==
           THERON_V1_CDDA_RUNTIME_OK);
    assert(completed == 1 && runtime.sequence.phase == 5 &&
           runtime.sequence.fade_delay == 0x96 && runtime.transport.fade_control == 0x0c);
    assert(!theron_v1_cdda_runtime_irq(&runtime, 4));
    assert(runtime.sequence.fade_delay == 0x96);
    assert(theron_v1_cdda_runtime_irq(&runtime, 0));
    assert(runtime.sequence.fade_delay == 0x95);
    theron_v1_cdda_runtime_stop(&runtime);
    if (cue && md5) {
        assert(theron_v1_cdda_runtime_request(&runtime, cue, md5, &completed) ==
               THERON_V1_CDDA_RUNTIME_OK);
        assert(completed == 1 && runtime.sequence.phase == 1 &&
               runtime.transport.track == 13);
        assert(theron_v1_cdda_runtime_service(&runtime, 1, cue, md5, &completed) ==
               THERON_V1_CDDA_RUNTIME_OK);
        assert(completed == 0 && runtime.sequence.phase == 2);
        /* Model the disc's stopped status after the authenticated stream
         * completes, without waiting for the full music track. */
        theron_v1_cdda_stream_stop(&runtime.transport.stream);
        runtime.transport.track = 0;
        for (unsigned i = 0; i < 10; ++i)
            assert(theron_v1_cdda_runtime_irq(&runtime, 0));
        assert(theron_v1_cdda_runtime_service(&runtime, 1, cue, md5, &completed) ==
               THERON_V1_CDDA_RUNTIME_OK);
        assert(completed == 1 && runtime.sequence.phase == 3 &&
               runtime.transport.track == 17);
        assert(theron_v1_cdda_runtime_pump(&runtime) == THERON_V1_CDDA_TRANSPORT_PLAYING);
        theron_v1_cdda_runtime_stop(&runtime);
    }
    return 0;
}
