#include "csb_v22_world_pick.h"
#include <assert.h>
#include <limits.h>
#include <math.h>
#include <string.h>

/* Same camera as csb_v22_gl_frame_bridge_projection, without SDL/GL. */
static void camera(int w, int h, float p[16])
{
    const float n = 0.05f, f = 10.0f;
    memset(p, 0, 16 * sizeof(*p));
    p[0] = (float)h / w; p[5] = 1;
    p[10] = (f+n)/(n-f); p[11] = -1;
    p[13] = -0.5f; p[14] = 2*f*n/(n-f);
}

int main(void)
{
    CSB_V22_PickViewport v = {13, 27, 768, 216};
    CSB_V22_PickRay ray, saved;
    CSB_V22_PickCell cell, old;
    float p[16];
    double point[3], previous[3] = {1, 2, 3};
    camera(v.width, v.height, p);
    for (int y = 0; y < v.height; y += 17)
        for (int x = 0; x < v.width; x += 31) {
            assert(csb_v22_world_pick_ray(&v, x+v.x, y+v.y, p, &ray));
            double nx = 2.0*(x+0.5)/v.width-1, ny = 1-2.0*(y+0.5)/v.height;
            assert(fabs(ray.origin[0]) < 1e-8 && fabs(ray.origin[1]-.5) < 1e-8 &&
                   fabs(ray.origin[2]) < 1e-8);
            assert(fabs(ray.direction[0]/-ray.direction[2] - nx/p[0]) < 1e-6);
            assert(fabs(ray.direction[1]/-ray.direction[2] - ny) < 1e-6);
            assert(fabs(ray.direction[0]*ray.direction[0] +
                        ray.direction[1]*ray.direction[1] +
                        ray.direction[2]*ray.direction[2] - 1) < 1e-10);
            assert(fabs(ray.near_distance * -ray.direction[2] - .05) < 1e-7);
            assert(fabs(ray.far_distance * -ray.direction[2] - 10) < 1e-4);
            if (ray.direction[1] < -.15 && csb_v22_world_pick_plane(&ray, 0, point)) {
                double z = -point[2];
                assert(z > 0 && fabs(point[0]/z - nx/p[0]) < 1e-6);
                assert(fabs((point[1]-.5)/z - ny) < 1e-6);
            }
        }
    saved = ray;
    assert(!csb_v22_world_pick_ray(&v, 12, 27, p, &ray));
    assert(!csb_v22_world_pick_ray(&v, 781, 27, p, &ray));
    assert(!memcmp(&saved, &ray, sizeof(ray)));
    v.x = INT_MIN; v.y = INT_MAX;
    assert(!csb_v22_world_pick_ray(&v, INT_MAX, INT_MIN, p, &ray));
    v = (CSB_V22_PickViewport){0,0,1,1};
    assert(csb_v22_world_pick_ray(&v, 0, 0, p, &ray));
    assert(!csb_v22_world_pick_plane(&ray, 0, previous));
    assert(previous[0] == 1 && previous[1] == 2 && previous[2] == 3);
    memset(p, 0, sizeof(p));
    assert(!csb_v22_world_pick_ray(&v, 0, 0, p, &ray));
    p[0] = NAN;
    assert(!csb_v22_world_pick_ray(&v, 0, 0, p, &ray));
    memset(p, 0, sizeof(p)); p[0]=p[5]=p[10]=p[15]=1;
    assert(!csb_v22_world_pick_ray(&v, 0, 0, p, &ray)); /* Orthographic. */

    static const int expected[4][2] = {{14,8},{14,12},{10,12},{10,8}};
    for (int d = 0; d < 4; ++d) {
        assert(csb_v22_world_pick_cell(2, -2, 12, 10, d, &cell));
        assert(cell.depth == 2 && cell.lateral == 2);
        assert(cell.map_x == expected[d][0] && cell.map_y == expected[d][1]);
    }
    assert(csb_v22_world_pick_cell(-.5, .5, 12, 10, 0, &cell));
    assert(cell.depth == 0 && cell.lateral == 0);
    assert(csb_v22_world_pick_cell(.5, -.5, 12, 10, 0, &cell));
    assert(cell.depth == 1 && cell.lateral == 1);
    old = cell;
    assert(!csb_v22_world_pick_cell(0, -1, 0, 0, 0, &cell));
    assert(!csb_v22_world_pick_cell(NAN, 0, 0, 0, 0, &cell));
    assert(!csb_v22_world_pick_cell(1e300, 0, 0, 0, 0, &cell));
    assert(!memcmp(&old, &cell, sizeof(cell)));
    return 0;
}
