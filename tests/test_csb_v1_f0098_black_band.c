#include "dm1_v1_viewport_3d_pc34_compat.h"
#include <stdio.h>
#include <string.h>

static unsigned char ceiling[224 * 29], floor_pixels[224 * 70];

static int provide(void *user, int graphic, const uint8_t **pixels,
                   int *width, int *height)
{
    (void)user;
    if (graphic != -2 && graphic != -1) return 0;
    *pixels = graphic == -2 ? ceiling : floor_pixels;
    *width = 224;
    *height = graphic == -2 ? 29 : 70;
    return 1;
}

int main(void)
{
    static unsigned char viewport[228 * 136];
    DM1_Viewport3DState state;
    memset(viewport, 0x5a, sizeof(viewport));
    memset(ceiling, 3, sizeof(ceiling));
    memset(floor_pixels, 12, sizeof(floor_pixels));
    dm1_viewport_3d_init(&state, viewport, 228);
    state.csb_native_door_floor_ornaments = true;
    state.graphic_provider_callback = provide;
    dm1_viewport_3d_draw_floor_ceiling(&state);
    /* STARTUP2.C G0086 begins after 29 rows; F0098 clears 37 rows. */
    for (int y = 0; y < 136; ++y) {
        int expected = y < 29 ? 3 : y < 66 ? 0 : 12;
        for (int x = 0; x < 228; ++x) {
            int value = x < 224 ? expected : 0x5a;
            if (viewport[y * 228 + x] != value) {
                fprintf(stderr, "pixel %d,%d: %u != %d\n",
                        x, y, viewport[y * 228 + x], value);
                return 1;
            }
        }
    }
    puts("CSB F0098 black band: ok");
    return 0;
}
