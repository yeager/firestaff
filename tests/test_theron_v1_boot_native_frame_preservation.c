#include "theron_v1_boot.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#ifdef NDEBUG
#error This test requires assertions
#endif

/* Detect any attempt to compose legacy graphics over a native snapshot. */
int theron_vp_render_dungeon(Theron_V1_Viewport *viewport,
                             const Theron_V1_World *world)
{
    (void)viewport;
    (void)world;
    assert(!"native frame reached the legacy dungeon compositor");
    return 0;
}

void theron_vp_render_ui(Theron_V1_Viewport *viewport,
                         const Theron_V1_World *world, uint32_t flags)
{
    (void)viewport;
    (void)world;
    (void)flags;
    assert(!"native frame reached the legacy UI compositor");
}

int main(void)
{
    static Theron_V1_World world;
    static Theron_V1_Viewport viewport;
    static TrAssetBundle assets;
    unsigned char pixels[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    unsigned char frame[8] = {0};
    viewport.initialized = 1;
    viewport.native_vdc_frame_ready = 1;
    viewport.fb.data = pixels;
    viewport.fb.w = 4;
    viewport.fb.h = 2;
    viewport.fb.stride = 4;
    assert(theron_v1_boot_runtime_render_frame(&world, &viewport, &assets,
                                               0, 0, frame, 4, 2));
    assert(!memcmp(frame, pixels, sizeof pixels));
    puts("PASS: native VDC snapshot bypasses legacy compositors");
    return 0;
}
