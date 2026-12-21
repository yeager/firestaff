#include "nexus_v1_viewport.h"
#include "nexus_v1_scene_depth_bucket.h"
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
    int32_t shift;
    CHECK(nexus_v1_scene_depth_shift(-450862, -102630, 5, &shift) && shift == 10);
    CHECK(nexus_v1_scene_depth_shift(-605979, -45412, 5, &shift) && shift == 11);
    CHECK(nexus_v1_scene_depth_shift(0, 0, 5, &shift) && shift == 0);
    CHECK(!nexus_v1_scene_depth_shift(1, 0, 5, &shift));
    viewport.source_scene = &binding;
    viewport.source_scene_frame_valid = 1;
    viewport.source_scene_status = NEXUS_VIEWPORT_SCENE_READY;
    viewport.depth_history.valid = 1;
    viewport.depth_history.current = -100;
    viewport.depth_history.next = -200;
    viewport.depth_history.current_shift = 10;
    viewport.depth_history.next_shift = 11;
    binding.vertical_step = INT16_MAX;
    CHECK(nexus_viewport_step_gameplay_view(&viewport, 1) == -1);
    CHECK(binding.tilt[0] == 0 && binding.vertical_step == INT16_MAX);
    CHECK(viewport.depth_history.current == -100);
    CHECK(viewport.depth_history.current_shift == 10);
    CHECK(nexus_viewport_source_scene_ready(&viewport));
    CHECK(nexus_viewport_step_gameplay_view(&viewport, 2) == -1);
    CHECK(viewport.depth_history.current == -100);
    binding.vertical_step = 0;
    CHECK(nexus_viewport_step_gameplay_view(&viewport, 1) == 1);
    CHECK(binding.tilt[0] == 0x80 && binding.vertical_step == 0x80);
    CHECK(viewport.depth_history.current == -200);
    CHECK(viewport.depth_history.current_shift == 11);
    CHECK(!nexus_viewport_source_scene_ready(&viewport));
    CHECK(viewport.source_scene_status == NEXUS_VIEWPORT_SCENE_WAITING);
    viewport.source_scene_frame_valid = 1;
    viewport.source_scene_status = NEXUS_VIEWPORT_SCENE_READY;
    viewport.depth_history.next = -300;
    CHECK(nexus_viewport_step_gameplay_view(&viewport, 0) == 1);
    CHECK(binding.tilt[0] == 0 && binding.vertical_step == 0);
    CHECK(viewport.depth_history.current == -300);
    CHECK(!nexus_viewport_source_scene_ready(&viewport));
    CHECK(nexus_viewport_step_gameplay_view(&viewport, 0) == 0);
    CHECK(viewport.depth_history.current == -300);
    viewport.source_scene_frame_valid = 1;
    viewport.depth_history.next = -400;
    CHECK(nexus_viewport_advance_scene_depth(&viewport) == 1);
    CHECK(!nexus_viewport_source_scene_ready(&viewport));
    viewport.source_scene_frame_valid = 1;
    viewport.source_scene_status = NEXUS_VIEWPORT_SCENE_READY;
    CHECK(nexus_viewport_request_gameplay_frame(&viewport) == 1);
    CHECK(viewport.source_scene_status == NEXUS_VIEWPORT_SCENE_WAITING);
    CHECK(!nexus_viewport_source_scene_ready(&viewport));
    CHECK(viewport.depth_history.current == -400);
    viewport.source_scene_frame_valid = -1;
    CHECK(nexus_viewport_request_gameplay_frame(&viewport) == 0);
    CHECK(nexus_viewport_request_gameplay_frame(NULL) == 0);
    viewport.depth_history.next = -500;
    CHECK(nexus_viewport_advance_scene_depth(&viewport) == 0);
    CHECK(nexus_viewport_step_gameplay_view(&viewport, 1) == -1);
    CHECK(viewport.depth_history.current == -400 && viewport.source_scene_frame_valid == -1);
    return 0;
}
