#include "csb_v22_world_pick.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

/* Invert the same column-major transform passed to the GL shader. */
static int inverse_matrix(const float matrix[16], double inverse[4][4])
{
    double a[4][8], scale = 0.0;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            double v = matrix[c*4+r];
            if (!isfinite(v)) return 0;
            a[r][c] = v;
            a[r][c+4] = r == c ? 1.0 : 0.0;
            scale = fmax(scale, fabs(v));
        }
    }
    if (!scale) return 0;
    for (int c = 0; c < 4; ++c) {
        int pivot = c;
        for (int r = c+1; r < 4; ++r)
            if (fabs(a[r][c]) > fabs(a[pivot][c])) pivot = r;
        if (fabs(a[pivot][c]) <= scale * 1e-12) return 0;
        if (pivot != c)
            for (int k = 0; k < 8; ++k) {
                double tmp = a[c][k]; a[c][k] = a[pivot][k]; a[pivot][k] = tmp;
            }
        double divisor = a[c][c];
        for (int k = 0; k < 8; ++k) a[c][k] /= divisor;
        for (int r = 0; r < 4; ++r) if (r != c) {
            double factor = a[r][c];
            for (int k = 0; k < 8; ++k) a[r][k] -= factor * a[c][k];
        }
    }
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c) inverse[r][c] = a[r][c+4];
    return 1;
}

static int unproject(double inverse[4][4], const double clip[4], double out[3])
{
    double p[4] = {0};
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c) p[r] += inverse[r][c] * clip[c];
    if (!isfinite(p[3]) || fabs(p[3]) < 1e-15) return 0;
    for (int i = 0; i < 3; ++i) {
        out[i] = p[i] / p[3];
        if (!isfinite(out[i])) return 0;
    }
    return 1;
}

int csb_v22_world_pick_ray(const CSB_V22_PickViewport *viewport,
                          int pixel_x, int pixel_y,
                          const float view_projection[16],
                          CSB_V22_PickRay *output)
{
    double inverse[4][4], near_point[3], far_point[3];
    /* The perspective eye maps to clip x=y=w=0. */
    const double eye_clip[4] = {0, 0, 1, 0};
    double near_clip[4], far_clip[4], near_vector[3], far_vector[3];
    CSB_V22_PickRay ray;
    if (!viewport || !view_projection || !output ||
        viewport->width <= 0 || viewport->height <= 0) return 0;
    int64_t x = (int64_t)pixel_x - viewport->x;
    int64_t y = (int64_t)pixel_y - viewport->y;
    if (x < 0 || x >= viewport->width || y < 0 || y >= viewport->height ||
        !inverse_matrix(view_projection, inverse)) return 0;
    near_clip[0] = 2.0 * ((double)x + 0.5) / viewport->width - 1.0;
    near_clip[1] = 1.0 - 2.0 * ((double)y + 0.5) / viewport->height;
    near_clip[2] = -1.0; near_clip[3] = 1.0;
    memcpy(far_clip, near_clip, sizeof(far_clip)); far_clip[2] = 1.0;
    if (!unproject(inverse, eye_clip, ray.origin) ||
        !unproject(inverse, near_clip, near_point) ||
        !unproject(inverse, far_clip, far_point)) return 0;
    double near2 = 0.0, far2 = 0.0, dot = 0.0;
    for (int i = 0; i < 3; ++i) {
        near_vector[i] = near_point[i] - ray.origin[i];
        far_vector[i] = far_point[i] - ray.origin[i];
        near2 += near_vector[i] * near_vector[i];
        far2 += far_vector[i] * far_vector[i];
        dot += near_vector[i] * far_vector[i];
    }
    if (!isfinite(near2) || !isfinite(far2) || !isfinite(dot) ||
        near2 <= 0 || far2 <= near2 || dot <= 0) return 0;
    ray.near_distance = sqrt(near2);
    ray.far_distance = sqrt(far2);
    for (int i = 0; i < 3; ++i)
        ray.direction[i] = near_vector[i] / ray.near_distance;
    *output = ray;
    return 1;
}

int csb_v22_world_pick_plane(const CSB_V22_PickRay *ray, double height,
                            double point[3])
{
    double p[3], t;
    if (!ray || !point || !isfinite(height) ||
        !isfinite(ray->near_distance) || !isfinite(ray->far_distance) ||
        ray->near_distance < 0 || ray->far_distance < ray->near_distance)
        return 0;
    for (int i = 0; i < 3; ++i)
        if (!isfinite(ray->origin[i]) || !isfinite(ray->direction[i])) return 0;
    if (fabs(ray->direction[1]) < 1e-12) return 0;
    t = (height - ray->origin[1]) / ray->direction[1];
    if (!isfinite(t) || t < ray->near_distance || t > ray->far_distance) return 0;
    for (int i = 0; i < 3; ++i) {
        p[i] = ray->origin[i] + t * ray->direction[i];
        if (!isfinite(p[i])) return 0;
    }
    p[1] = height;
    memcpy(point, p, sizeof(p));
    return 1;
}

int csb_v22_world_pick_cell(double world_x, double world_z,
                          int party_x, int party_y, int direction,
                          CSB_V22_PickCell *output)
{
    static const int fx[4] = {0, 1, 0, -1}, fy[4] = {-1, 0, 1, 0};
    CSB_V22_PickCell cell;
    if (!output || !isfinite(world_x) || !isfinite(world_z) ||
        party_x < 0 || party_x > 31 || party_y < 0 || party_y > 31 ||
        direction < 0 || direction > 3 ||
        world_x < -64.0 || world_x > 64.0 ||
        world_z < -64.0 || world_z > 64.0) return 0;
    /* ReDMCSB DEFS.H:2596-2635 and scene_cell_map_position use
     * cardinal forward/right offsets from D0C. */
    cell.lateral = (int)floor(world_x + 0.5);
    cell.depth = (int)floor(-world_z + 0.5);
    cell.map_x = party_x + cell.depth*fx[direction] +
        cell.lateral*fx[(direction+1)&3];
    cell.map_y = party_y + cell.depth*fy[direction] +
        cell.lateral*fy[(direction+1)&3];
    if (cell.map_x < 0 || cell.map_x > 31 || cell.map_y < 0 || cell.map_y > 31)
        return 0;
    *output = cell;
    return 1;
}
