#include "theron_v1_pending_damage_source.h"

#include <assert.h>
#include <stdio.h>

static uint16_t source_add(uint16_t pending, uint16_t damage) {
    unsigned int lo, hi;
    if (damage & 0x8000u) damage = 0u;
    lo = (pending & 255u) + (damage & 255u);
    hi = (pending >> 8u) + (damage >> 8u) + (lo >> 8u);
    return (uint16_t)((hi << 8u) | (lo & 255u));
}

static void check_consume(uint16_t pending, uint16_t hp) {
    Theron_V1_DamageConsumption result =
        theron_v1_source_pending_damage_consume(pending, hp);
    unsigned int lo = (hp & 255u) - (pending & 255u);
    int hi = (int)(hp >> 8u) - (int)(pending >> 8u) - (lo > 255u);
    if (!pending) {
        assert(result.action == THERON_V1_DAMAGE_NONE && result.hp == hp);
    } else if (!hp) {
        assert(result.action == THERON_V1_DAMAGE_ALREADY_DEAD && result.hp == hp);
    } else if (hi < 0 || (hi == 0 && (lo & 255u) == 0u)) {
        assert(result.action == THERON_V1_DAMAGE_DISPATCH_DEATH && result.hp == hp);
    } else {
        assert(result.action == THERON_V1_DAMAGE_SURVIVED);
        assert(result.hp == (uint16_t)(((unsigned int)hi << 8u) | (lo & 255u)));
    }
}

int main(void) {
    static const uint16_t boundaries[] = {
        0u, 1u, 22u, 255u, 256u, 32767u, 32768u, 65534u, 65535u
    };
    for (unsigned int value = 0u; value <= 65535u; ++value) {
        for (unsigned int i = 0u; i < sizeof(boundaries) / sizeof(boundaries[0]); ++i) {
            uint16_t b = boundaries[i], v = (uint16_t)value;
            assert(theron_v1_source_pending_damage_add(b, v) == source_add(b, v));
            check_consume(b, v);
            check_consume(v, b);
        }
    }
    assert(theron_v1_source_pending_damage_add(65535u, 1u) == 0u);
    assert(theron_v1_source_pending_damage_add(100u, 32768u) == 100u);
    puts("PASS: theron_v1_pending_damage_source");
    return 0;
}
