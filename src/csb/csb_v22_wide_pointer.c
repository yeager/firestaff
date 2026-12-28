#include "csb_v22_wide_pointer.h"

#include <stdint.h>
#include <string.h>

static int valid_geometry(const CSB_V22_WideHud *layout,
                          const CSB_V22_PickViewport *world)
{
    CSB_V22_WideHud expected;
    if (!layout || !world ||
        !csb_v22_wide_hud_layout(layout->width, layout->height,
                                 layout->source[0].height, &expected) ||
        memcmp(layout, &expected, sizeof(expected))) return 0;
    return world->x >= 0 && world->y >= 0 &&
           world->width > 0 && world->height > 0 &&
           world->width <= layout->width && world->height <= layout->height &&
           world->x <= layout->width - world->width &&
           world->y <= layout->height - world->height;
}

CSB_V22_PointerRoute csb_v22_wide_pointer_route(
    const CSB_V22_WideHud *layout, const CSB_V22_PickViewport *world,
    int pixel_x, int pixel_y, const float view_projection[16],
    CSB_V22_PointerHit *output)
{
    CSB_V22_PointerHit hit = {0};
    if (!output || !valid_geometry(layout, world)) return CSB_V22_POINTER_INVALID;
    if (pixel_x < 0 || pixel_y < 0 ||
        pixel_x >= layout->width || pixel_y >= layout->height)
        return CSB_V22_POINTER_OUTSIDE;
    hit.pixel_x = pixel_x;
    hit.pixel_y = pixel_y;
    if (csb_v22_wide_hud_hit(layout, pixel_x, pixel_y,
                             &hit.source_x, &hit.source_y)) {
        *output = hit;
        return CSB_V22_POINTER_HUD;
    }
    if (pixel_x < world->x || pixel_y < world->y ||
        pixel_x - world->x >= world->width || pixel_y - world->y >= world->height)
        return CSB_V22_POINTER_OUTSIDE;
    if (!csb_v22_world_pick_ray(world, pixel_x, pixel_y, view_projection, &hit.ray))
        return CSB_V22_POINTER_INVALID;
    *output = hit;
    return CSB_V22_POINTER_WORLD;
}

CSB_V22_PointerRoute csb_v22_wide_pointer_route_window(
    const CSB_V22_WideHud *layout, const CSB_V22_PickViewport *world,
    int window_width, int window_height, int window_x, int window_y,
    const float view_projection[16], CSB_V22_PointerHit *output)
{
    int x, y;
    if (!output || !valid_geometry(layout, world) ||
        window_width <= 0 || window_height <= 0) return CSB_V22_POINTER_INVALID;
    if (window_x < 0 || window_y < 0 ||
        window_x >= window_width || window_y >= window_height)
        return CSB_V22_POINTER_OUTSIDE;
    x = (int)(((int64_t)window_x * 2 + 1) * layout->width / ((int64_t)window_width * 2));
    y = (int)(((int64_t)window_y * 2 + 1) * layout->height / ((int64_t)window_height * 2));
    return csb_v22_wide_pointer_route(layout, world, x, y, view_projection, output);
}
