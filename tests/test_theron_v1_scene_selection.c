#include "theron_v1_scene_selection.h"
#include <assert.h>

int main(void)
{
    assert(!theron_v1_scene_commit_initial_selection(0, 0, 1, true));
    for (unsigned count = 0; count <= 5; ++count)
        for (unsigned slot = 0; slot <= 5; ++slot)
            for (unsigned selected = 0; selected <= 5; ++selected)
                for (unsigned counter = 0; counter < 256; ++counter)
                    for (unsigned success = 0; success <= 1; ++success) {
                        TheronV1SceneSelection state = {
                            (uint8_t)selected, (uint8_t)counter
                        };
                        bool expected = success && !selected && count &&
                                        count <= 4 && slot < count;
                        bool actual = theron_v1_scene_commit_initial_selection(
                            &state, slot, count, success != 0);
                        assert(actual == expected);
                        assert(state.selected_one_based ==
                               (expected ? slot + 1 : selected));
                        assert(state.redraw_counter ==
                               (uint8_t)(counter + (expected ? 1 : 0)));
                    }
    return 0;
}
