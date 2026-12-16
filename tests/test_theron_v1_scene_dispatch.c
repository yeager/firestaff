#include "theron_v1_scene_dispatch.h"
#include <assert.h>

int main(void)
{
    TheronV1SceneDispatch d;
    assert(!theron_v1_scene_dispatch_begin(0, 0, 1, 0, 0, 0));
    assert(!theron_v1_scene_dispatch_begin(&d, 0, 0, 0, 0, 0));
    assert(!theron_v1_scene_dispatch_begin(&d, 8, 8, 0, 0, 0));
    assert(!theron_v1_scene_dispatch_begin(&d, 0, 9, 0, 0, 0));
    for (unsigned flags = 0; flags < 256; ++flags)
        for (unsigned selector = 0; selector < 256; ++selector)
            for (unsigned hp = 0; hp < 3; ++hp) {
                assert(theron_v1_scene_dispatch_begin(&d, 2, 4, flags,
                    hp == 1, hp == 2));
                assert(d.stage == 2 && d.flags == flags);
                if (!flags) {
                    assert(d.action == THERON_SCENE_DISPATCH_RETURN);
                    assert(!theron_v1_scene_dispatch_after_5b97(&d, selector));
                    continue;
                }
                assert(d.action == THERON_SCENE_DISPATCH_5B97);
                assert(theron_v1_scene_dispatch_after_5b97(&d, selector));
                assert(d.selector == selector && d.flags == flags);
                if (!(flags & 0x10)) {
                    assert(d.action == THERON_SCENE_DISPATCH_DA5B);
                    continue;
                }
                if (!hp) {
                    assert(d.action == THERON_SCENE_DISPATCH_DA44);
                    continue;
                }
                assert(d.action == THERON_SCENE_DISPATCH_CASE1);
                for (unsigned post_flags = 0; post_flags < 256; ++post_flags) {
                    TheronV1SceneDispatch next = d;
                    assert(theron_v1_scene_dispatch_after_case1(
                        &next, selector, post_flags));
                    if (!selector) {
                        assert(next.action == THERON_SCENE_DISPATCH_DA5B);
                        assert(next.flags == (post_flags | 0xa3));
                    } else {
                        assert(next.action == THERON_SCENE_DISPATCH_CASE2);
                        assert(next.flags == post_flags);
                        assert(theron_v1_scene_dispatch_after_case2(&next, post_flags));
                        assert(next.action == THERON_SCENE_DISPATCH_DA5B);
                        assert(next.flags == (post_flags | 2));
                        assert(!theron_v1_scene_dispatch_after_case2(&next, 0));
                    }
                }
            }
    return 0;
}
