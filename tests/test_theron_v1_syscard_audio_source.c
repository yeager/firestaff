#include "theron_v1_syscard_audio_source.h"

#include <assert.h>
#include <stdio.h>

int main(void) {
    static const uint16_t vectors[] = {
        0xe012u, 0xe015u, 0xe018u, 0xe01bu, 0xe01eu, 0xe02du,
        0xe030u, 0xe033u, 0xe036u, 0xe039u, 0xe03cu, 0xe03fu,
        0xe042u, 0xe045u
    };
    uint8_t track = 0u;
    for (unsigned int address = 0u; address <= 65535u; ++address) {
        bool expected = false;
        for (unsigned int i = 0u; i < sizeof(vectors) / sizeof(vectors[0]); ++i)
            if (address == vectors[i]) expected = true;
        assert((theron_v1_source_syscard_audio_command((uint16_t)address) !=
                THERON_V1_AUDIO_AUDIO_UNKNOWN) == expected);
    }
    for (unsigned int bcd = 0u; bcd <= 255u; ++bcd) {
        unsigned int tens = bcd >> 4u, units = bcd & 15u;
        bool valid = bcd != 0u && tens <= 9u && units <= 9u;
        assert(theron_v1_source_cdda_track_request(0xe012u, 0x80u,
                                                   (uint8_t)bcd, &track) == valid);
        if (valid) assert(track == tens * 10u + units);
    }
    assert(theron_v1_source_cdda_track_request(0xe012u, 0x80u, 0x13u, &track));
    assert(track == 13u);
    assert(theron_v1_source_cdda_track_request(0xe012u, 0x80u, 0x17u, &track));
    assert(track == 17u);
    assert(!theron_v1_source_cdda_track_request(0xe03fu, 0x80u, 0x13u, &track));
    assert(!theron_v1_source_cdda_track_request(0xe012u, 0x00u, 0x13u, &track));
    assert(!theron_v1_source_cdda_track_request(0xe012u, 0x80u, 0x13u, NULL));
    puts("PASS: theron_v1_syscard_audio_source");
    return 0;
}
