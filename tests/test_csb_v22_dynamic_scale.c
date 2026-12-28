#include "csb_v22_dynamic_scale.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    CSB_V22_DynamicScale s;
    assert(csb_v22_dynamic_scale_requested(NULL, NULL));
    assert(csb_v22_dynamic_scale_requested("", ""));
    assert(csb_v22_dynamic_scale_requested("1", NULL));
    assert(!csb_v22_dynamic_scale_requested("0", NULL));
    assert(!csb_v22_dynamic_scale_requested("invalid", NULL));
    assert(!csb_v22_dynamic_scale_requested("1", "100"));
    assert(csb_v22_dynamic_scale_initial_level(0, 2160) == 0);
    assert(csb_v22_dynamic_scale_initial_level(1920, 1080) == 0);
    assert(csb_v22_dynamic_scale_initial_level(2560, 1440) == 2);
    assert(csb_v22_dynamic_scale_initial_level(3840, 2160) == 2);
    assert(csb_v22_dynamic_scale_initial_level(7680, 2160) == 3);
    assert(csb_v22_dynamic_scale_initial_level(2147483647, 2147483647) == 3);
    csb_v22_dynamic_scale_init(&s, 1);
    s.level = 1;
    s.samples = 12;
    csb_v22_dynamic_scale_fallback(&s, 0);
    assert(!s.enabled && s.level == 1 && s.samples == 0);
    csb_v22_dynamic_scale_init(&s, 1);
    csb_v22_dynamic_scale_fallback(&s, 1);
    assert(!s.enabled && s.level == 2);
    csb_v22_dynamic_scale_init(&s, 1);
    assert(csb_v22_dynamic_scale_observe(&s, -1) == -1);
    for (int i = 0; i < 29; ++i)
        assert(csb_v22_dynamic_scale_observe(&s, 25) == -1);
    assert(csb_v22_dynamic_scale_observe(&s, 25) == 1);
    csb_v22_dynamic_scale_commit(&s, 1, 1);
    assert(s.level == 1 && csb_v22_dynamic_scale_value(s.level) == 0.85f);
    for (int i = 0; i < 120; ++i)
        assert(csb_v22_dynamic_scale_observe(&s, 5) == -1);
    for (int i = 0; i < 29; ++i)
        assert(csb_v22_dynamic_scale_observe(&s, 16) == -1);
    assert(csb_v22_dynamic_scale_observe(&s, 16) == -1 && s.level == 1);
    for (int i = 0; i < 29; ++i)
        assert(csb_v22_dynamic_scale_observe(&s, 8) == -1);
    assert(csb_v22_dynamic_scale_observe(&s, 8) == 0);
    csb_v22_dynamic_scale_commit(&s, 0, 0);
    assert(!s.enabled && s.level == 1);
    for (int i = 0; i < 100; ++i)
        assert(csb_v22_dynamic_scale_observe(&s, 50) == -1);
    csb_v22_dynamic_scale_init(&s, 1);
    for (int i = 0; i < 29; ++i)
        assert(csb_v22_dynamic_scale_observe(&s, 16) == -1);
    assert(csb_v22_dynamic_scale_observe(&s, 500) == -1);
    csb_v22_dynamic_scale_init(&s, 1);
    for (int level = 1; level <= 3; ++level) {
        while (s.cooldown > 0)
            assert(csb_v22_dynamic_scale_observe(&s, 40) == -1);
        for (int i = 0; i < 29; ++i)
            assert(csb_v22_dynamic_scale_observe(&s, 40) == -1);
        assert(csb_v22_dynamic_scale_observe(&s, 40) == level);
        csb_v22_dynamic_scale_commit(&s, level, 1);
    }
    puts("CSB dynamic scale: hysteresis, cooldown, bounds and failure passed");
    return 0;
}
