#include "theron_v1_cdda_work_source.h"

#include <assert.h>
#include <stddef.h>

int main(void) {
    theron_v1_source_cdda_work_clear(NULL);
    assert(!theron_v1_source_cdda_work_compare(NULL, 0, 0));
    for (unsigned int flags = 0; flags < 256; ++flags) {
        uint8_t cleared = (uint8_t)flags;
        theron_v1_source_cdda_work_clear(&cleared);
        assert(cleared == 0);
        for (unsigned int elapsed = 0; elapsed < 256; ++elapsed)
            for (unsigned int limit = 0; limit < 256; ++limit) {
                uint8_t value = (uint8_t)flags;
                bool ready = theron_v1_source_cdda_work_compare(
                    &value, (uint8_t)elapsed, (uint8_t)limit);
                assert(value == (flags | (elapsed >= limit ? 1u : 0u)));
                assert(ready == !!(value & 1u));
            }
    }
    return 0;
}
