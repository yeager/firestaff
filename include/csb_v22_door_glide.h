#ifndef FIRESTAFF_CSB_V22_DOOR_GLIDE_H
#define FIRESTAFF_CSB_V22_DOOR_GLIDE_H

#include <stdint.h>
#include <string.h>

/* A door opens or closes in four steps, one for each tick (TIMELINE.C F0241).
 * In CSB Modern it goes from step to step without a jump. The game only knows
 * the steps. Zero-initialize the tracks. */
enum { CSB_V22_DOOR_STEP_MS = 166, CSB_V22_DOOR_TRACKS = 32,
       CSB_V22_DOOR_SLOW_MS = 70, CSB_V22_DOOR_REST_MS = 10000 };

typedef struct CSB_V22_DoorTrack {
    int level, x, y, state;
    float from;             /* Where it was when the game moved it. */
    uint64_t start, seen;   /* A seen of 0 is an empty track. */
} CSB_V22_DoorTrack;

typedef struct CSB_V22_DoorGlide {
    uint64_t clock;         /* Host milliseconds. 0 shows the steps of the game. */
    int moving;             /* A door is on its way in this frame. */
    int late;
    uint64_t drawn, rest;
    CSB_V22_DoorTrack track[CSB_V22_DOOR_TRACKS];
} CSB_V22_DoorGlide;

/* Call once before the doors of a frame. A computer that cannot keep up shows
 * the steps of the game for a while. */
static inline void csb_v22_door_glide_frame(CSB_V22_DoorGlide *glide, uint64_t ms)
{
    if (glide->moving && glide->drawn && ms > glide->drawn + CSB_V22_DOOR_SLOW_MS) ++glide->late;
    else if (glide->moving) glide->late = 0;
    if (glide->late >= 3) {
        glide->late = 0;
        glide->rest = ms + CSB_V22_DOOR_REST_MS;
    }
    glide->clock = ms;
    glide->drawn = ms;
    glide->moving = 0;
}

/* How far the door is closed, from 0 to 4, when the game has it at `state`. */
static inline float csb_v22_door_glide_place(CSB_V22_DoorGlide *glide,
    int level, int x, int y, int state)
{
    const uint64_t ms = glide->clock;
    CSB_V22_DoorTrack *t = NULL;
    float part, now;
    if (!ms || state < 0 || state > 4) return (float)state;
    for (int i = 0; i < CSB_V22_DOOR_TRACKS && !t; ++i) {
        CSB_V22_DoorTrack *at = &glide->track[i];
        if (at->seen && at->level == level && at->x == x && at->y == y) t = at;
    }
    if (!t || ms < t->seen || ms - t->seen > 1000u || ms < glide->rest) {
        if (!t) {
            t = &glide->track[0];
            for (int i = 1; i < CSB_V22_DOOR_TRACKS; ++i)
                if (glide->track[i].seen < t->seen) t = &glide->track[i];
        }
        memset(t, 0, sizeof(*t));
        t->level = level; t->x = x; t->y = y; t->state = state;
        t->from = (float)state;
        t->start = ms;
    }
    t->seen = ms;
    part = ms - t->start >= CSB_V22_DOOR_STEP_MS ? 1.0f
        : (float)(ms - t->start) / (float)CSB_V22_DOOR_STEP_MS;
    now = t->from + part * ((float)t->state - t->from);
    if (state != t->state) {
        t->from = now;
        t->state = state;
        t->start = ms;
    }
    if (now != (float)state) glide->moving = 1;
    return now;
}

#endif
