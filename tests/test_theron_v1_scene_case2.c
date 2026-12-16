#include "theron_v1_scene_case2.h"
#include <assert.h>

int main(void)
{
    for (unsigned flags = 0; flags < 256; ++flags)
        for (unsigned count = 0; count <= 9; ++count)
            for (unsigned stage = 0; stage <= 9; ++stage) {
                uint8_t f = (uint8_t)flags;
                TheronV1SceneCase2Cursor c = {0, 0, THERON_SCENE2_DONE};
                bool ok = theron_v1_scene_case2_begin(&f, stage, count, &c);
                assert(ok == (count && count <= 8 && stage < count));
                if (!ok) {
                    assert(f == flags && c.action == THERON_SCENE2_DONE);
                    continue;
                }
                assert(f == (flags | 0x5b));
                assert(c.stage == stage && c.action == THERON_SCENE2_REDISPATCH);
                assert(theron_v1_scene_case2_advance(&c) && c.action == THERON_SCENE2_CB65);
                assert(theron_v1_scene_case2_advance(&c) && c.action == THERON_SCENE2_CB73);
                assert(theron_v1_scene_case2_advance(&c) && c.action == THERON_SCENE2_D69C);
                for (unsigned row = 0; row < 30; ++row) {
                    assert(c.action == THERON_SCENE2_D69C && c.row == row && c.stage == stage);
                    assert(theron_v1_scene_case2_advance(&c));
                }
                assert(c.action == THERON_SCENE2_43C5);
                assert(theron_v1_scene_case2_advance(&c) && c.action == THERON_SCENE2_437E);
                assert(theron_v1_scene_case2_advance(&c) && c.action == THERON_SCENE2_INC_2926);
                assert(theron_v1_scene_case2_advance(&c) && c.action == THERON_SCENE2_420A);
                assert(theron_v1_scene_case2_advance(&c) && c.action == THERON_SCENE2_DONE);
                assert(!theron_v1_scene_case2_advance(&c));
            }
    return 0;
}
