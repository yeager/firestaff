#include "csb_v22_wide_pointer.h"
#include "csb_v22_source_projection.h"

#include <assert.h>
#include <limits.h>
#include <math.h>
#include <string.h>

static void check_size(int width, int height, int viewport_y)
{
    CSB_V22_WideHud hud, bad;
    CSB_V22_PickViewport world = {0, 0, width, height};
    CSB_V22_PointerHit hit, saved;
    CSB_V22_PickRay expected;
    float projection[16], invalid[16] = {0};
    int sx, sy;
    assert(csb_v22_wide_hud_layout(width, height, viewport_y, &hud));
    assert(csb_v22_source_projection(width, height, projection));
    memset(&hit, 0x5a, sizeof(hit));
    saved = hit;
    assert(csb_v22_wide_pointer_route(&hud, &world, -1, 0, projection, &hit) ==
           CSB_V22_POINTER_OUTSIDE);
    assert(csb_v22_wide_pointer_route(&hud, &world, width, height-1, projection, &hit) ==
           CSB_V22_POINTER_OUTSIDE);
    assert(csb_v22_wide_pointer_route(&hud, &world, 0, height, projection, &hit) ==
           CSB_V22_POINTER_OUTSIDE);
    assert(!memcmp(&hit, &saved, sizeof(hit)));
    /* Check every edge of each HUD strip against the compositor mapping. */
    for (int i=0; i<3; ++i) {
        CSB_V22_HudRect r = hud.destination[i];
        int xs[2] = {r.x, r.x+r.width-1};
        int ys[2] = {r.y, r.y+r.height-1};
        for (int a=0; a<2; ++a) for (int b=0; b<2; ++b) {
            assert(csb_v22_wide_hud_hit(&hud, xs[a], ys[b], &sx, &sy));
            assert(csb_v22_wide_pointer_route(&hud, &world, xs[a], ys[b], NULL, &hit) ==
                   CSB_V22_POINTER_HUD);
            assert(hit.pixel_x == xs[a] && hit.pixel_y == ys[b] &&
                   hit.source_x == sx && hit.source_y == sy);
        }
    }
    {
        int x = hud.destination[0].width-1;
        int y = hud.destination[0].height;
        assert(csb_v22_wide_pointer_route(&hud, &world, x, y, projection, &hit) ==
               CSB_V22_POINTER_WORLD);
        assert(csb_v22_world_pick_ray(&world, x, y, projection, &expected));
        assert(!memcmp(&hit.ray, &expected, sizeof(expected)));
        /* Reproject a point on the routed ray into the actual drawable
         * viewport. The ray must pass through the selected pixel center. */
        {
            double q[4] = {0, 0, 0, 0}, point[4];
            for (int i=0; i<3; ++i)
                point[i] = hit.ray.origin[i] + 2.0 * hit.ray.direction[i];
            point[3] = 1.0;
            for (int r=0; r<4; ++r)
                for (int c=0; c<4; ++c) q[r] += projection[c*4+r] * point[c];
            assert(fabs(q[0]/q[3] - (2.0*(x+0.5)/width-1.0)) < 1e-6);
            assert(fabs(q[1]/q[3] - (1.0-2.0*(y+0.5)/height)) < 1e-6);
        }
        saved = hit;
        assert(csb_v22_wide_pointer_route(&hud, &world, x, y, invalid, &hit) ==
               CSB_V22_POINTER_INVALID);
        assert(csb_v22_wide_pointer_route(&hud, &world, x, y, NULL, &hit) ==
               CSB_V22_POINTER_INVALID);
        assert(!memcmp(&hit, &saved, sizeof(hit)));
        bad = hud; bad.destination[1].height++;
        assert(csb_v22_wide_pointer_route(&bad, &world, x, y, projection, &hit) ==
               CSB_V22_POINTER_INVALID);
        assert(!memcmp(&hit, &saved, sizeof(hit)));
    }
    /* Full display HUD wins even outside a smaller world viewport. */
    world = (CSB_V22_PickViewport){10, 10, width/2, height/2};
    assert(csb_v22_wide_pointer_route(&hud, &world,
        hud.destination[2].x+hud.destination[2].width-1, hud.destination[2].height-1,
                                      projection, &hit) == CSB_V22_POINTER_HUD);
    assert(csb_v22_wide_pointer_route(&hud, &world,
        hud.destination[1].x+hud.destination[1].width-1,
                                      height-1, projection, &hit) == CSB_V22_POINTER_HUD);
    if (hud.destination[1].x > 0)
        assert(csb_v22_wide_pointer_route(&hud, &world, width-1, height-1,
                                          projection, &hit) == CSB_V22_POINTER_OUTSIDE);
    assert(csb_v22_wide_pointer_route(&hud, &world, 0, hud.destination[0].height,
                                      projection, &hit) == CSB_V22_POINTER_OUTSIDE);
    assert(csb_v22_source_projection(world.width, world.height, projection));
    assert(csb_v22_wide_pointer_route(&hud, &world, 10, 10, projection, &hit) ==
           (csb_v22_wide_hud_hit(&hud, 10, 10, &sx, &sy) ?
             CSB_V22_POINTER_HUD : CSB_V22_POINTER_WORLD));
    world.x = INT_MAX;
    assert(csb_v22_wide_pointer_route(&hud, &world, 0, 0, projection, &hit) ==
           CSB_V22_POINTER_INVALID);
}

int main(void)
{
    CSB_V22_WideHud hud;
    CSB_V22_PickViewport world = {0,0,3840,2160};
    CSB_V22_PointerHit hit, direct;
    float projection[16];
    for (int y=31; y<=33; y+=2) {
        check_size(320,200,y);
        check_size(3840,2160,y);
        check_size(7680,2160,y);
    }
    assert(csb_v22_wide_hud_layout(3840,2160,31,&hud));
    assert(csb_v22_source_projection(3840,2160,projection));
    assert(csb_v22_wide_pointer_route_window(&hud,&world,1920,1080,100,300,
                                             projection,&hit) == CSB_V22_POINTER_WORLD);
    assert(hit.pixel_x == 201 && hit.pixel_y == 601);
    assert(csb_v22_wide_pointer_route(&hud,&world,201,601,projection,&direct) ==
           CSB_V22_POINTER_WORLD);
    assert(!memcmp(&hit.ray,&direct.ray,sizeof(hit.ray)));
    direct = hit;
    assert(csb_v22_wide_pointer_route_window(&hud,&world,1920,1080,1920,0,
                                             projection,&hit) == CSB_V22_POINTER_OUTSIDE);
    assert(csb_v22_wide_pointer_route_window(&hud,&world,0,1080,0,0,
                                             projection,&hit) == CSB_V22_POINTER_INVALID);
    assert(!memcmp(&hit,&direct,sizeof(hit)));
    assert(csb_v22_wide_pointer_route_window(&hud,&world,1920,1080,1919,1079,
                                             projection,&hit) == CSB_V22_POINTER_WORLD);
    assert(hit.pixel_x == 3839 && hit.pixel_y == 2159);
    return 0;
}
