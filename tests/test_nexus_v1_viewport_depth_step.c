#include "nexus_v1_viewport.h"
#include <limits.h>
#include <stdio.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "Viewport depth step failed at line %d\n", __LINE__); \
    return 1; \
} } while (0)

static Nexus_Viewport viewport;
static Nexus_V1_ViewportSceneBinding binding;

int main(void)
{
    viewport.source_scene = &binding;
    viewport.depth_history.valid = 1;
    viewport.depth_history.current = -100;
    viewport.depth_history.next = -200;
    binding.vertical_step = INT16_MAX;
    CHECK(nexus_viewport_step_gameplay_view(&viewport, 1) == -1);
    CHECK(binding.tilt[0] == 0 && binding.vertical_step == INT16_MAX);
    CHECK(viewport.depth_history.current == -100);
    CHECK(nexus_viewport_step_gameplay_view(&viewport, 2) == -1);
    CHECK(viewport.depth_history.current == -100);
    binding.vertical_step = 0;
    CHECK(nexus_viewport_step_gameplay_view(&viewport, 1) == 1);
    CHECK(binding.tilt[0] == 0x80 && binding.vertical_step == 0x80);
    CHECK(viewport.depth_history.current == -200);
    viewport.depth_history.next = -300;
    CHECK(nexus_viewport_step_gameplay_view(&viewport, 0) == 1);
    CHECK(binding.tilt[0] == 0 && binding.vertical_step == 0);
    CHECK(viewport.depth_history.current == -300);
    CHECK(nexus_viewport_step_gameplay_view(&viewport, 0) == 0);
    CHECK(viewport.depth_history.current == -300);
    return 0;
}
