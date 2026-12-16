#include "theron_v1_scene_tail.h"
#include <assert.h>

int main(void)
{
    TheronV1SceneTail t;
    assert(!theron_v1_scene_tail_begin(0, 0, 0, 0, 0, 0));
    assert(!theron_v1_scene_tail_after_5d97(0, 0, 0, 0));
    for (unsigned flags = 0; flags < 256; ++flags)
        for (unsigned stage = 0; stage < 256; ++stage) {
            unsigned comparison = (stage + 1u) & 255u;
            assert(theron_v1_scene_tail_begin(&t, stage, flags, 0, comparison, 0x55));
            assert(t.action == THERON_SCENE_TAIL_DBCF && t.port_flags == 0x55);
            assert(!theron_v1_scene_tail_after_5d97(&t, 0, 0, 0));
            assert(theron_v1_scene_tail_begin(&t, stage, flags, 0x100, comparison, 0x55));
            if (!(flags & 1u)) {
                assert(t.action == THERON_SCENE_TAIL_DADE && t.port_flags == 0x55);
                continue;
            }
            assert(t.action == THERON_SCENE_TAIL_5D97 && t.port_flags == 0x40);
            TheronV1SceneTail alternate = t;
            assert(theron_v1_scene_tail_after_5d97(&t, 0, 0x81, stage));
            assert(t.action == THERON_SCENE_TAIL_CLEAR_RECT);
            assert(t.port_flags == 0x83 && t.surface_index == (uint8_t)(stage + 3u));
            assert(!theron_v1_scene_tail_after_5d97(&t, 0, 0, 0));
            assert(theron_v1_scene_tail_after_5d97(&alternate, 1, 0x81, stage));
            assert(alternate.action == THERON_SCENE_TAIL_43BF && alternate.port_flags == 0x81);
            assert(theron_v1_scene_tail_begin(&t, stage, flags, 1, stage, 0));
            assert(t.action == THERON_SCENE_TAIL_5D97 && t.port_flags == 0xb0);
        }
    for (unsigned selector = 0; selector < 2; ++selector) {
        assert(theron_v1_scene_tail_begin(&t, 0, 1, 1, 0, 0));
        assert(theron_v1_scene_tail_after_5d97(&t, selector, 0, 0));
        assert(theron_v1_scene_tail_begin_dade(&t, 2));
        assert(t.action == THERON_SCENE_TAIL_D961);
    }
    for (unsigned flags = 0; flags < 256; ++flags)
        for (unsigned bits = 0; bits < 256; ++bits)
            for (unsigned state = 0; state < 2; ++state) {
                assert(theron_v1_scene_tail_begin(&t, 0, 0, 1, 0, 0));
                assert(theron_v1_scene_tail_begin_dade(&t, flags));
                assert(!theron_v1_scene_tail_begin_dade(&t, flags));
                if (!(flags & 2u)) {
                    assert(t.action == THERON_SCENE_TAIL_DB31);
                    continue;
                }
                assert(t.action == THERON_SCENE_TAIL_D961);
                TheronV1SceneTail alt = t;
                assert(theron_v1_scene_tail_after_d961(&alt, 0, bits, state));
                assert(alt.action == THERON_SCENE_TAIL_DB31);
                assert(theron_v1_scene_tail_after_d961(&t, 1, bits, state));
                assert(t.action == THERON_SCENE_TAIL_DRAW_45DD);
                assert(t.draw_argument_y == ((bits & 0x80u) || state ? 12 : 1));
            }
    return 0;
}
