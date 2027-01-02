#include "csb_v22_creature_walk.h"
#include "csb_v22_door_glide.h"
#include "csb_v22_glide.h"
#include "csb_v22_source_projection.h"

#include <stdio.h>

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); return 1; } } while (0)

static int near_to(float a, float b) { return fabsf(a - b) < 0.002f; }

/* The eye on the map: squares east and south of the middle of square 0,0. */
static int eye_on_map(const CSB_V22_GlideView *view, const float projection[16],
                      float out[3], float torch[2])
{
    static const float carried[3] = {0.26f, 0.78f, -0.10f};
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    const int d = view->pose.direction, r = (d + 1) & 3;
    float moved[16], eye[3], lamp[3];
    csb_v22_glide_projection(view, projection, moved);
    if (!csb_v22_projection_eye(moved, eye)) return 0;
    out[0] = (float)view->pose.x + eye[0] * (float)dx[r] - eye[2] * (float)dx[d];
    out[1] = (float)view->pose.y + eye[0] * (float)dy[r] - eye[2] * (float)dy[d];
    out[2] = eye[1];
    csb_v22_glide_carried(moved, carried, lamp);
    torch[0] = (float)view->pose.x + lamp[0] * (float)dx[r] - lamp[2] * (float)dx[d];
    torch[1] = (float)view->pose.y + lamp[0] * (float)dy[r] - lamp[2] * (float)dy[d];
    return lamp[1] == carried[1] &&
        (view->gliding || !memcmp(lamp, carried, sizeof(lamp)));
}

/* Seen from a party at 5,5: the place of a member, in the view. */
static CSB_V22_WalkPlace member(int x, int y, int cell, int direction, int look)
{
    return (CSB_V22_WalkPlace){ 7, 0, x, y, cell, direction, 1, 5, 5, look, 0 };
}

static int creature_walk(void)
{
    static CSB_V22_CreatureWalk walk;
    CSB_V22_WalkPlace at = member(5, 2, 4, 2, 0);
    float x = 0, z = -3, angle = 1.5707963f;
    /* Without a clock it stands where the game has it. */
    csb_v22_creature_walk(&walk, &at, &x, &z, &angle);
    CHECK(x == 0 && z == -3 && !walk.moving);
    walk.clock = 1000;
    csb_v22_creature_walk(&walk, &at, &x, &z, &angle);
    CHECK(x == 0 && z == -3 && !walk.moving);
    /* One step nearer. It starts where it was. */
    at = member(5, 3, 4, 2, 0);
    walk.clock = 1100; z = -2;
    csb_v22_creature_walk(&walk, &at, &x, &z, &angle);
    CHECK(fabsf(z + 3) < 0.001f && walk.moving);
    walk.clock = 1220; z = -2;
    csb_v22_creature_walk(&walk, &at, &x, &z, &angle);
    CHECK(fabsf(z + 2.5f) < 0.001f && fabsf(x) < 0.001f);
    /* The party turns right. The creature goes on along the same way. */
    at = member(5, 3, 4, 2, 1);
    x = -2; z = 0; angle = 0;
    csb_v22_creature_walk(&walk, &at, &x, &z, &angle);
    CHECK(fabsf(x + 2.5f) < 0.001f && fabsf(z) < 0.001f && fabsf(angle) < 0.001f);
    walk.clock = 1340; walk.moving = 0; x = -2; z = 0;
    csb_v22_creature_walk(&walk, &at, &x, &z, &angle);
    CHECK(x == -2 && z == 0 && !walk.moving);
    /* From west to north is a quarter to the right, not three to the left. */
    at = member(5, 3, 4, 3, 0);
    walk.clock = 2000; x = 0; z = -2; angle = 3.1415927f;
    csb_v22_creature_walk(&walk, &at, &x, &z, &angle);
    walk.clock = 2300; x = 0; z = -2; angle = 3.1415927f;
    csb_v22_creature_walk(&walk, &at, &x, &z, &angle);
    at = member(5, 3, 4, 0, 0);
    angle = -1.5707963f;
    csb_v22_creature_walk(&walk, &at, &x, &z, &angle);
    walk.clock = 2420; angle = -1.5707963f;
    csb_v22_creature_walk(&walk, &at, &x, &z, &angle);
    CHECK(fabsf(angle + 2.3561945f) < 0.001f);
    /* A teleporter is no walk. */
    at = member(5, 0, 4, 0, 0);
    walk.clock = 2900; walk.moving = 0; z = -5;
    csb_v22_creature_walk(&walk, &at, &x, &z, &angle);
    CHECK(z == -5 && !walk.moving);
    /* It walks out of the picture, and then it is gone. */
    at = member(6, 0, 4, 0, 0);
    walk.clock = 3000;
    CHECK(csb_v22_creature_walk_hidden(&walk, &at, 1, -5));
    x = 1; z = -5;
    csb_v22_creature_walk(&walk, &at, &x, &z, &angle);
    CHECK(fabsf(x) < 0.001f);
    walk.clock = 3120;
    CHECK(csb_v22_creature_walk_hidden(&walk, &at, 1, -5));
    walk.clock = 3240; walk.moving = 0;
    CHECK(!csb_v22_creature_walk_hidden(&walk, &at, 1, -5) && !walk.moving);
    /* A step among hidden places stays hidden. Then it walks into view. */
    at = member(6, 1, 4, 0, 0);
    walk.clock = 3300;
    CHECK(!csb_v22_creature_walk_hidden(&walk, &at, 1, -4) && !walk.moving);
    walk.clock = 3600;
    CHECK(!csb_v22_creature_walk_hidden(&walk, &at, 1, -4));
    at = member(5, 1, 4, 0, 0);
    walk.clock = 3700; x = 0; z = -4;
    csb_v22_creature_walk(&walk, &at, &x, &z, &angle);
    CHECK(fabsf(x - 1) < 0.001f && walk.moving);
    /* A missile keeps its pace from tick to tick. */
    memset(&walk, 0, sizeof(walk));
    for (int tick = 0; tick < 5; ++tick)
        for (int frame = 0; frame < 4; ++frame) {
            const float ahead = (float)(tick * 4 + frame) / 8.0f;
            at = member(5, 4 - tick / 2, tick & 1 ? 0 : 3, 0, 0);
            at.flies = 1;
            csb_v22_creature_walk_frame(&walk, 1000 + (uint64_t)(tick * 4 + frame) * 83 / 2);
            x = 0; z = -0.75f - 0.5f * (float)tick; angle = 0;
            csb_v22_creature_walk(&walk, &at, &x, &z, &angle);
            CHECK(fabsf(z + 0.75f + (tick ? ahead - 0.5f : 0.0f)) < 0.005f);
        }
    /* The next one with the same number does not come from where that hit. */
    csb_v22_creature_walk_frame(&walk, 1900);
    csb_v22_creature_walk_frame(&walk, 1940);
    at = member(5, 4, 3, 0, 0);
    at.flies = 1;
    x = 0; z = -0.75f;
    csb_v22_creature_walk(&walk, &at, &x, &z, &angle);
    CHECK(z == -0.75f && !walk.moving);
    return 0;
}

int main(void)
{
    if (creature_walk()) return 1;
    static const CSB_V22_GlidePose start = {2, 10, 10, 1};
    /* A step to the north, south, east and west, and a turn to each side. */
    static const CSB_V22_GlidePose ends[6] = {
        {2, 10, 9, 1}, {2, 10, 11, 1}, {2, 11, 10, 1}, {2, 9, 10, 1},
        {2, 10, 10, 2}, {2, 10, 10, 0}};
    static const CSB_V22_GlidePose jumps[5] = {
        {2, 12, 10, 1}, {2, 11, 11, 1}, {2, 10, 10, 3}, {2, 11, 10, 2}, {3, 10, 9, 1}};
    float projection[16];
    CHECK(csb_v22_source_projection(1920, 1080, projection));
    for (int i = 0; i < 6; ++i) {
        CSB_V22_Glide glide = {0};
        CSB_V22_GlideView view = csb_v22_glide_frame(&glide, &start, 1000, 1);
        float eye[3], last[3], first[3], torch[2], torch_last[2], old_half = 0.0f, new_half = 0.0f;
        int seen_old = 0, seen_new = 0;
        CHECK(!view.gliding && csb_v22_glide_same_pose(&view.pose, &start));
        CHECK(eye_on_map(&view, projection, first, torch_last));
        /* The eye stands 71/58 of a square behind the party. */
        CHECK(near_to(first[0], 10.0f - 71.0f / 58.0f) && near_to(first[1], 10.0f));
        memcpy(last, first, sizeof(last));
        for (uint64_t ms = 1000; ms <= 1200; ms += 4) {
            view = csb_v22_glide_frame(&glide, &ends[i], ms, 1);
            CHECK(eye_on_map(&view, projection, eye, torch));
            /* No jump anywhere, also where the view changes square. */
            CHECK(fabsf(eye[0] - last[0]) < 0.07f && fabsf(eye[1] - last[1]) < 0.07f);
            CHECK(near_to(eye[2], CSB_V22_PROJECTION_EYE_Y));
            /* The torch goes with the party. */
            CHECK(fabsf(torch[0] - torch_last[0]) < 0.07f && fabsf(torch[1] - torch_last[1]) < 0.07f);
            memcpy(torch_last, torch, sizeof(torch_last));
            memcpy(last, eye, sizeof(last));
            if (!view.gliding) continue;
            CHECK(ms < 1000 + CSB_V22_GLIDE_MS);
            if (i >= 4) {
                /* A turn keeps the eye out of the rock on both sides. */
                const int old = csb_v22_glide_same_pose(&view.pose, &start);
                CHECK(old ? eye[1] > 9.5f && eye[1] < 10.5f : eye[0] > 9.5f && eye[0] < 10.5f);
                if (old) { ++seen_old; old_half = view.turn; }
                else if (!seen_new++) new_half = view.turn;
            }
        }
        CHECK(!view.gliding && csb_v22_glide_same_pose(&view.pose, &ends[i]));
        if (i >= 4) {
            /* The first view ends 45 degrees round, and the next begins there. */
            CHECK(seen_old > 10 && seen_new > 10);
            CHECK(fabsf(fabsf(old_half) - 0.7854f) < 0.08f &&
                  fabsf(fabsf(new_half) - 0.7854f) < 0.08f && old_half * new_half < 0.0f &&
                  (old_half > 0.0f) == (i == 4));
        }
    }
    /* Longer ways, half turns, a step with a turn and stairs show at once. */
    for (int i = 0; i < 5; ++i) {
        CSB_V22_Glide glide = {0};
        (void)csb_v22_glide_frame(&glide, &start, 1000, 1);
        CHECK(!csb_v22_glide_frame(&glide, &jumps[i], 1010, 1).gliding && !glide.start);
    }
    {
        CSB_V22_Glide glide = {0};
        CSB_V22_GlideView view;
        /* No clock, or turned off. */
        (void)csb_v22_glide_frame(&glide, &start, 0, 1);
        CHECK(!csb_v22_glide_frame(&glide, &ends[0], 0, 1).gliding);
        CHECK(!csb_v22_glide_frame(&glide, &start, 2000, 0).gliding);
        /* The next step begins before the first has ended. */
        CHECK(csb_v22_glide_frame(&glide, &ends[2], 3000, 1).gliding);
        view = csb_v22_glide_frame(&glide, &start, 3050, 1);
        CHECK(view.gliding && csb_v22_glide_same_pose(&view.pose, &ends[2]) && view.ahead < 0.0f);
        /* A slow computer gets still views for the next twenty steps. */
        CHECK(csb_v22_glide_frame(&glide, &ends[2], 4000, 1).gliding);
        CHECK(csb_v22_glide_frame(&glide, &ends[2], 4010, 1).gliding);
        /* One late frame is forgiven, also when a smooth glide follows. */
        CHECK(csb_v22_glide_frame(&glide, &ends[2], 4100, 1).gliding);
        CHECK(!csb_v22_glide_frame(&glide, &ends[2], 4200, 1).gliding);
        for (uint64_t ms = 4300; ms < 4460; ms += 20)
            CHECK(csb_v22_glide_frame(&glide, &start, ms, 1).gliding);
        CHECK(!csb_v22_glide_frame(&glide, &start, 4480, 1).gliding);
        /* Two late glides in a row are not. */
        CHECK(csb_v22_glide_frame(&glide, &ends[2], 4500, 1).gliding);
        CHECK(csb_v22_glide_frame(&glide, &ends[2], 4510, 1).gliding);
        CHECK(csb_v22_glide_frame(&glide, &ends[2], 4600, 1).gliding);
        CHECK(csb_v22_glide_frame(&glide, &start, 4700, 1).gliding);
        CHECK(csb_v22_glide_frame(&glide, &start, 4710, 1).gliding);
        CHECK(!csb_v22_glide_frame(&glide, &start, 4800, 1).gliding);
        for (int i = 0; i < CSB_V22_GLIDE_PAUSE; ++i)
            CHECK(!csb_v22_glide_frame(&glide, i & 1 ? &start : &ends[2], 5000 + 300 * i, 1).gliding);
        CHECK(csb_v22_glide_frame(&glide, &ends[2], 20000, 1).gliding);
    }
    {
        CSB_V22_DoorGlide doors = {0};
        float last = 4.0f;
        /* A door closes or opens one step in a tick, at an even speed. */
        for (uint64_t ms = 1000; ms < 2000; ms += 20) {
            const int state = ms < 1166 ? 4 : ms < 1332 ? 3 : ms < 1498 ? 2 : 1;
            float place;
            csb_v22_door_glide_frame(&doors, ms);
            place = csb_v22_door_glide_place(&doors, 0, 3, 4, state);
            CHECK(place <= last && last - place < 0.16f && place >= (float)state);
            CHECK(csb_v22_door_glide_place(&doors, 0, 3, 5, 4) == 4.0f);
            last = place;
        }
        CHECK(last == 1.0f && !doors.moving);
        /* A door that has not been seen for a while is where it is. */
        csb_v22_door_glide_frame(&doors, 9000);
        CHECK(csb_v22_door_glide_place(&doors, 0, 3, 4, 4) == 4.0f && !doors.moving);
        /* No clock, and a broken door. */
        csb_v22_door_glide_frame(&doors, 0);
        CHECK(csb_v22_door_glide_place(&doors, 0, 3, 4, 2) == 2.0f);
        csb_v22_door_glide_frame(&doors, 9020);
        CHECK(csb_v22_door_glide_place(&doors, 0, 3, 4, 5) == 5.0f && !doors.moving);
        /* A computer that is always late shows the steps for a while. */
        for (int k = 0; k < 12; ++k) {
            csb_v22_door_glide_frame(&doors, 9100 + 100 * (uint64_t)k);
            (void)csb_v22_door_glide_place(&doors, 0, 3, 4, k & 1);
        }
        CHECK(!doors.moving && doors.rest);
    }
    puts("CSB Modern steps and turns glide without a jump");
    return 0;
}
