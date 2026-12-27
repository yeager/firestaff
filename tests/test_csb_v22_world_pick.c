#include "csb_v22_world_pick.h"
#include "csb_v22_source_projection.h"
#include <assert.h>
#include <limits.h>
#include <math.h>
#include <string.h>

/* Same camera as csb_v22_gl_frame_bridge_projection, without SDL/GL. */
static void camera(int w, int h, float p[16])
{
    assert(csb_v22_source_projection(w, h, p));
}

int main(void)
{
    CSB_V22_PickViewport v = {13, 27, 768, 216};
    CSB_V22_PickRay ray, saved;
    CSB_V22_PickCell cell, old;
    float p[16];
    double point[3], previous[3] = {1, 2, 3};
    camera(v.width, v.height, p);
    {
        float eye[3], shifted[16], transform[16] = {0};
        /* Rotate the local camera about Y and translate it in world space. */
        transform[2]=-1; transform[5]=1; transform[8]=1; transform[15]=1;
        transform[12]=2; transform[13]=-3; transform[14]=4;
        for (int col=0; col<4; ++col)
            for (int row=0; row<4; ++row) {
                shifted[col*4+row]=0;
                for (int k=0;k<4;++k)
                    shifted[col*4+row]+=p[k*4+row]*transform[col*4+k];
            }
        assert(csb_v22_projection_eye(shifted,eye));
        assert(fabs(eye[0]-(4.0-CSB_V22_PROJECTION_A/CSB_V22_PROJECTION_B))<1e-6);
        assert(fabs(eye[1]-(3.0+CSB_V22_PROJECTION_EYE_Y))<1e-6);
        assert(fabs(eye[2]+2.0)<1e-6);
        memset(shifted,0,sizeof(shifted));
        float old_eye[3]={eye[0],eye[1],eye[2]};
        assert(!csb_v22_projection_eye(shifted,eye));
        assert(!memcmp(old_eye,eye,sizeof(eye)));
    }
    for (int y = 0; y < v.height; y += 17)
        for (int x = 0; x < v.width; x += 31) {
            assert(csb_v22_world_pick_ray(&v, x+v.x, y+v.y, p, &ray));
            double nx = 2.0*(x+0.5)/v.width-1, ny = 1-2.0*(y+0.5)/v.height;
            const double eye_z = (double)p[15]/-p[11];
            const double eye_y = CSB_V22_PROJECTION_EYE_Y;
            assert(fabs(ray.origin[0]) < 1e-6 && fabs(ray.origin[1]-eye_y) < 1e-6 &&
                   fabs(ray.origin[2]-eye_z) < 1e-6);
            /* Reproject a point along the ray through the same matrix. */
            double t = 2.0;
            double wx = ray.origin[0]+t*ray.direction[0];
            double wy = ray.origin[1]+t*ray.direction[1];
            double wz = ray.origin[2]+t*ray.direction[2];
            double cw = p[11]*wz+p[15];
            assert(fabs(p[0]*wx/cw-nx) < 1e-6);
            assert(fabs((p[5]*wy+p[9]*wz+p[13])/cw-ny) < 1e-6);
            assert(fabs(ray.direction[0]*ray.direction[0] +
                        ray.direction[1]*ray.direction[1] +
                        ray.direction[2]*ray.direction[2] - 1) < 1e-10);
            assert(fabs(ray.near_distance * -ray.direction[2] -
                        .05 / -p[11]) < 1e-6);
            assert(fabs(ray.far_distance * -ray.direction[2] -
                        (CSB_V22_PROJECTION_A+10*CSB_V22_PROJECTION_B) / -p[11]) < 1e-4);
            if (ray.direction[1] < -.15 && csb_v22_world_pick_plane(&ray, 0, point)) {
                double w = p[11]*point[2]+p[15];
                assert(fabs(p[0]*point[0]/w-nx) < 1e-6);
                assert(fabs((p[9]*point[2]+p[13])/w-ny) < 1e-6);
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
    assert(!csb_v22_world_pick_plane(&ray, NAN, previous));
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
