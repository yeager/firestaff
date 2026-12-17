#include "nexus_v1_scene_screen.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stddef.h>

int main(void)
{
    const int32_t matrix[12] = {65536,0,0,0, 0,65536,0,0, 0,0,65536,0};
    const int32_t inside[3] = {65536,-65536,-65536};
    const int32_t clipped[3] = {1000000,-1000000,-3000};
    const int32_t rejected[3] = {1000000,0,-65536};
    const int32_t zero[3] = {0,0,0};
    Nexus_V1_SceneScreenVertex out;
    assert(nexus_v1_scene_screen_vertex(matrix, inside, -1000000, -1000,
                                        -65536, -65536, 256, 256, &out));
    assert(out.screen_written == 3 && out.screen[0] == (uint16_t)-256 && out.screen[1] == 256);
    assert(nexus_v1_scene_screen_vertex(matrix, clipped, -1000000, -1000,
                                        -65536, -65536, 256, 256, &out));
    assert(out.screen_written == 3 && out.screen[0] == (uint16_t)-800 && out.screen[1] == 800);
    assert(nexus_v1_scene_screen_vertex(matrix, rejected, -1000000, -1000,
                                        -65536, -65536, 256, 256, &out));
    assert(out.workspace.written == 5 && out.screen_written == 0);
    assert(!nexus_v1_scene_screen_vertex(NULL, zero, 0, 0, 0, 0, 0, 0, &out));
    return 0;
}
