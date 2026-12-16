#include "theron_v1_scene_case1.h"

#include <assert.h>
#include <string.h>

int main(void)
{
    TheronV1SceneCase1Plan p, old;
    memset(&p, 0xa5, sizeof p);
    old = p;
    for (unsigned flags = 0; flags < 256; ++flags) {
        for (unsigned stage = 0; stage < 10; ++stage) {
            for (unsigned count = 0; count < 10; ++count) {
                for (unsigned selected = 0; selected < 12; ++selected) {
                for (unsigned b = 0; b < 3; ++b) {
                    const uint16_t bounds = b == 0 ? 0 : b == 1 ? 0x00af : 0x1200;
                    p = old;
                    bool ok = theron_v1_scene_case1_plan(flags, bounds, stage, count, selected, &p);
                    assert(ok == ((flags & 0x10) && bounds && count &&
                                  count <= 8 && stage < count));
                    if (!ok) {
                        assert(!memcmp(&p, &old, sizeof p));
                        continue;
                    }
                    const uint8_t rect[] = {1, 0, 0, 0x46, 0x1d};
                    const uint8_t lines[][4] = {{2, 0x14, 9, 0x1a},
                                                {0x16, 0x28, 9, 0x1a}};
                    assert(p.surface_index == stage + 3);
                    assert(!memcmp(p.rectangle, rect, sizeof rect));
                    assert(!memcmp(p.outline, lines, sizeof lines));
                    assert(p.outline_color[0] == 2);
                    assert(p.outline_color[1] == (stage + 1 == selected ? 8 : 2));
                }
                }
            }
        }
    }
    assert(!theron_v1_scene_case1_plan(0x5f, 0xaf, 0, 8, 1, 0));
    return 0;
}
