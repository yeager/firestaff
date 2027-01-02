#ifndef FIRESTAFF_CSB_V22_CREATURE_WALK_H
#define FIRESTAFF_CSB_V22_CREATURE_WALK_H

#include <math.h>
#include <stdint.h>
#include <string.h>

/* A creature moves a whole square or a quarter of one at once (GROUP.C F0267,
 * F0206). In CSB Modern it walks and turns there. The game only knows where
 * it arrives. Zero-initialize the tracks. */
enum { CSB_V22_WALK_MS = 240, CSB_V22_FLIGHT_MS = 166, CSB_V22_WALK_TRACKS = 64 };

typedef struct CSB_V22_WalkTrack {
    uint32_t key, stands;   /* Which creature, and where the game has it. */
    int level, count;
    int shown;              /* 0 when F0115 left it out of the last frame. */
    float at[3];            /* That place in the view of the last frame, on the map. */
    float off[3];           /* How far from there it was when the game moved it. */
    uint64_t start, seen;   /* A seen of 0 is an empty track. */
} CSB_V22_WalkTrack;

typedef struct CSB_V22_CreatureWalk {
    uint64_t clock;         /* Host milliseconds. 0 shows the steps of the game. */
    uint64_t before;        /* The clock of the last frame. */
    int moving;             /* A creature is on its way in this frame. */
    CSB_V22_WalkTrack track[CSB_V22_WALK_TRACKS];
} CSB_V22_CreatureWalk;

/* Where the game has a member of a group, and from where it is seen. */
typedef struct CSB_V22_WalkPlace {
    uint32_t key;
    int level, x, y, cell, direction;
    int count;              /* Members move up in the list when one dies.
                             * For a missile, the thing that flies. */
    int party_x, party_y, party_direction;
    int flies;              /* It moves half a square in each tick (F0219). */
} CSB_V22_WalkPlace;

/* Call once before the creatures and missiles of a frame. */
static inline void csb_v22_creature_walk_frame(CSB_V22_CreatureWalk *walk, uint64_t ms)
{
    if (ms != walk->clock) walk->before = walk->clock;
    walk->clock = ms;
    walk->moving = 0;
}

static inline uint32_t csb_v22_walk_stands(const CSB_V22_WalkPlace *place)
{
    return ((uint32_t)place->x << 16) ^ ((uint32_t)place->y << 8) ^
        ((uint32_t)place->cell << 4) ^ (uint32_t)place->direction;
}

/* x, z and the angle of the heading, atan2(z, x), are in the view's squares
 * with the party at the origin. Moves them back along the way. */
static inline void csb_v22_creature_walk(CSB_V22_CreatureWalk *walk,
    const CSB_V22_WalkPlace *place, float *x, float *z, float *angle)
{
    static const int c[4] = {1, 0, -1, 0}, s[4] = {0, 1, 0, -1};
    const float round = 6.2831853f;
    const int d = place->party_direction & 3;
    const uint64_t ms = walk ? walk->clock : 0;
    const uint32_t stands = csb_v22_walk_stands(place);
    CSB_V22_WalkTrack *t = NULL;
    const int lasts = place->flies ? CSB_V22_FLIGHT_MS : CSB_V22_WALK_MS;
    float at[3], left;
    if (!ms) return;
    at[0] = (float)place->party_x + *x * (float)c[d] - *z * (float)s[d];
    at[1] = (float)place->party_y + *x * (float)s[d] + *z * (float)c[d];
    at[2] = *angle + 0.25f * round * (float)d;
    for (int i = 0; i < CSB_V22_WALK_TRACKS && !t; ++i)
        if (walk->track[i].seen && walk->track[i].key == place->key &&
            walk->track[i].level == place->level) t = &walk->track[i];
    if (!t || ms < t->seen || ms - t->seen > 1000u || t->count != place->count ||
        /* The game soon uses the number of a missile that hit for another. */
        (place->flies && t->seen < walk->before)) {
        if (!t) {
            t = &walk->track[0];
            for (int i = 1; i < CSB_V22_WALK_TRACKS; ++i)
                if (walk->track[i].seen < t->seen) t = &walk->track[i];
        }
        memset(t, 0, sizeof(*t));
        t->key = place->key;
        t->level = place->level;
        t->count = place->count;
        t->stands = stands;
        t->start = ms;
    }
    left = ms - t->start >= (uint64_t)lasts ? 0.0f
        : 1.0f - (float)(ms - t->start) / (float)lasts;
    if (t->stands != stands) {
        for (int i = 0; i < 3; ++i) t->off[i] = t->at[i] + left * t->off[i] - at[i];
        /* The short way round. */
        t->off[2] = remainderf(t->off[2], round);
        /* Farther than a step is a teleporter or a pit. */
        if (hypotf(t->off[0], t->off[1]) > 1.6f) memset(t->off, 0, sizeof(t->off));
        t->stands = stands;
        t->start = ms;
        left = 1.0f;
    }
    t->seen = ms;
    t->shown = 1;
    memcpy(t->at, at, sizeof(at));
    if (left <= 0.0f || (t->off[0] == 0.0f && t->off[1] == 0.0f && t->off[2] == 0.0f)) return;
    walk->moving = 1;
    *x += left * (t->off[0] * (float)c[d] + t->off[1] * (float)s[d]);
    *z += left * (t->off[1] * (float)c[d] - t->off[0] * (float)s[d]);
    *angle += left * t->off[2];
}

/* F0115 leaves out a creature in the outer half of a side square. Returns 1
 * while it still walks there from a place where it was seen. Otherwise only
 * remembers where it is, so that it can walk into view. */
static inline int csb_v22_creature_walk_hidden(CSB_V22_CreatureWalk *walk,
    const CSB_V22_WalkPlace *place, float x, float z)
{
    const CSB_V22_WalkTrack *t = NULL;
    const int moving = walk->moving;
    const int turn = place->direction - 1 - place->party_direction;
    float angle = 1.5707963f * (float)turn;
    if (!walk->clock) return 0;
    for (int i = 0; i < CSB_V22_WALK_TRACKS && !t; ++i)
        if (walk->track[i].seen && walk->track[i].key == place->key &&
            walk->track[i].level == place->level) t = &walk->track[i];
    if (t && t->shown && t->count == place->count && walk->clock >= t->seen &&
        walk->clock - t->seen <= 1000u &&
        (t->stands != csb_v22_walk_stands(place) ||
         walk->clock - t->start < CSB_V22_WALK_MS)) return 1;
    csb_v22_creature_walk(walk, place, &x, &z, &angle);
    walk->moving = moving;
    for (int i = 0; i < CSB_V22_WALK_TRACKS; ++i)
        if (walk->track[i].seen && walk->track[i].key == place->key &&
            walk->track[i].level == place->level) walk->track[i].shown = 0;
    return 0;
}

#endif
