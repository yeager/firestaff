#ifndef FIRESTAFF_CSB_V22_GLIDE_H
#define FIRESTAFF_CSB_V22_GLIDE_H

#include "csb_v22_source_projection.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* A step or a turn of the party shows as a short glide in CSB Modern. The
 * game itself has moved at once, as in the original (CLIKMENU.C F0365 and
 * F0366). Only the camera is late. The times are those of DM2 Modern. */
enum { CSB_V22_GLIDE_MS = 180, CSB_V22_GLIDE_SLOW_MS = 70, CSB_V22_GLIDE_PAUSE = 20 };

typedef struct CSB_V22_GlidePose { int level, x, y, direction; } CSB_V22_GlidePose;

typedef struct CSB_V22_Glide {
    CSB_V22_GlidePose last, from;
    int known;             /* `last` holds the pose of the previous frame. */
    int side, ahead, turn; /* Squares to the right and ahead, turns to the right. */
    uint64_t start, drawn; /* A start of 0 is no glide. */
    int frames, pause;
    int late, slow; /* This glide has had a late frame; such glides in a row. */
} CSB_V22_Glide;

/* Where the camera is: seen from `pose`, squares to the right and ahead, and
 * radians to the right. All zero for a still view. */
typedef struct CSB_V22_GlideView {
    CSB_V22_GlidePose pose;
    int gliding;
    float side, ahead, turn;
} CSB_V22_GlideView;

static inline int csb_v22_glide_same_pose(const CSB_V22_GlidePose *a, const CSB_V22_GlidePose *b)
{
    return a->level == b->level && a->x == b->x && a->y == b->y &&
        a->direction == b->direction;
}

/* Call once for each frame with the pose of the party and the host time. Time
 * 0 or `enabled` 0 gives still views. Only a step to the next square and a
 * quarter turn glide. One late frame may come from another program and only
 * makes that glide uneven. A computer that is late in two glides in a row
 * cannot keep up and gets still views for a while. */
static inline CSB_V22_GlideView csb_v22_glide_frame(CSB_V22_Glide *glide,
    const CSB_V22_GlidePose *now, uint64_t ms, int enabled)
{
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    CSB_V22_GlideView view;
    memset(&view, 0, sizeof(view));
    view.pose = *now;
    if (!glide->known || !csb_v22_glide_same_pose(&glide->last, now)) {
        const int mx = now->x - glide->last.x, my = now->y - glide->last.y;
        const int d = now->direction & 3, turn = (d - glide->last.direction) & 3;
        const int step = abs(mx) + abs(my);
        glide->start = 0;
        if (glide->known && ms && enabled && now->level == glide->last.level &&
            ((step == 1 && !turn) || (!step && (turn & 1)))) {
            if (glide->pause > 0) --glide->pause;
            else {
                glide->from = glide->last;
                glide->side = mx * dx[(d + 1) & 3] + my * dy[(d + 1) & 3];
                glide->ahead = mx * dx[d] + my * dy[d];
                glide->turn = turn == 3 ? -1 : turn;
                glide->start = ms > 16 ? ms - 16 : 1;
                glide->drawn = ms;
                glide->frames = 0;
                if (!glide->late) glide->slow = 0;
                glide->late = 0;
            }
        }
        glide->last = *now;
        glide->known = 1;
    }
    if (!glide->start) return view;
    if (!glide->late && glide->frames > 1 && ms > glide->drawn + CSB_V22_GLIDE_SLOW_MS) {
        glide->late = 1;
        if (++glide->slow > 1) {
            glide->pause = CSB_V22_GLIDE_PAUSE;
            glide->slow = 0;
        }
    }
    if (!ms || !enabled || ms < glide->start || glide->pause ||
        ms - glide->start >= CSB_V22_GLIDE_MS) {
        glide->start = 0;
        return view;
    }
    ++glide->frames;
    glide->drawn = ms;
    {
        const float part = (float)(ms - glide->start) / (float)CSB_V22_GLIDE_MS;
        const float done = part * part * (3.0f - 2.0f * part);
        /* Each square has its own view of the way. To the side and round the
         * corner each knows only its own half. Ahead and back the new view
         * takes over, or the old one ends, where the corner of a passage
         * beside the party leaves a 16:9 picture: the still views show the
         * wall beside the party go on behind it (continue_wall_behind). */
        const int old = done < (glide->ahead > 0 ? 0.58f : glide->ahead ? 0.42f : 0.5f);
        const float at = old ? done : done - 1.0f;
        view.gliding = 1;
        if (old) view.pose = glide->from;
        view.side = at * (float)glide->side;
        view.ahead = at * (float)glide->ahead;
        view.turn = at * (float)glide->turn * 1.57079633f;
    }
    return view;
}

static inline float csb_v22_glide_nearer(float s, float c)
{
    return 0.62f * fabsf(2.0f * s * c);
}

/* Put the camera there. The eye stands behind the party. A turn is about the
 * middle of the party's square and draws the eye into it, or it would swing
 * through the rock beside the party. Column-major, as the projection. */
static inline void csb_v22_glide_projection(const CSB_V22_GlideView *view,
    const float projection[16], float output[16])
{
    const float c = cosf(view->turn), s = sinf(view->turn);
    const float nearer = csb_v22_glide_nearer(s, c);
    float world[16] = {0.0f}, result[16];
    world[0] = c; world[2] = -s;
    world[5] = 1.0f;
    world[8] = s; world[10] = c;
    world[12] = -c * view->side + s * view->ahead;
    world[14] = s * view->side + c * view->ahead + nearer;
    world[15] = 1.0f;
    for (int column = 0; column < 4; ++column)
        for (int row = 0; row < 4; ++row) {
            result[column * 4 + row] = 0.0f;
            for (int k = 0; k < 4; ++k)
                result[column * 4 + row] += projection[k * 4 + row] * world[column * 4 + k];
        }
    memcpy(output, result, sizeof(result));
}

/* Where a point that the party carries, such as its torch, is in the squares
 * of the view. `projection` is the one above, or that of a still view, which
 * leaves the point alone. */
static inline void csb_v22_glide_carried(const float projection[16],
    const float point[3], float output[3])
{
    const float back = CSB_V22_PROJECTION_A / CSB_V22_PROJECTION_B;
    const float length = hypotf(projection[3], projection[11]);
    float eye[3], s, c, reach, x, z;
    memmove(output, point, 3 * sizeof(float));
    if (!(length > 1e-6f) || !csb_v22_projection_eye(projection, eye)) return;
    s = projection[3] / length;
    c = -projection[11] / length;
    reach = back - csb_v22_glide_nearer(s, c);
    x = eye[0] + s * reach;
    z = eye[2] - c * reach;
    if (fabsf(s) < 0.0001f && fabsf(x) < 0.001f && fabsf(z) < 0.001f) return;
    output[0] = x + c * point[0] - s * point[2];
    output[2] = z + s * point[0] + c * point[2];
}

#endif
