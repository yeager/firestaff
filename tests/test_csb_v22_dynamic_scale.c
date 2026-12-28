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
