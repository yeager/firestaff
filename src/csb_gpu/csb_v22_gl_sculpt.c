#include "csb_v22_gl_sculpt.h"

#include "dm1_modern_creature_skin.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* The 82-pixel Mummy graphic is 0.9 squares high in this scene. */
#define SCULPT_PIXEL (0.9f / 82.0f)

static uint64_t s_clock;
static int s_bodies;

void csb_v22_sculpt_set_clock(uint64_t milliseconds) { s_clock = milliseconds; }
uint64_t csb_v22_sculpt_clock(void) { return s_clock; }
int csb_v22_sculpt_moving(void) { return s_clock && s_bodies; }
void csb_v22_sculpt_begin_scene(void) { s_bodies = 0; }

float csb_v22_sculpt_phase(uint32_t tick, uint32_t key)
{
    /* The walk repeats after 4.8 seconds, or 29 ticks of 166 ms. */
    const double turn = s_clock ? (double)(s_clock % 4833u) / 4833.0
                                : (double)(tick % 29u) / 29.0;
    s_bodies = 1;
    return (float)(6.283185307 * fmod(turn + 0.23 * (double)(key & 63u), 1.0));
}

float csb_v22_sculpt_seconds(uint32_t tick, uint32_t key)
{
    const uint64_t now = s_clock ? s_clock : (uint64_t)tick * 166u;
    s_bodies = 1;
    return (float)(now % 3600000u) * 0.001f + 3.7f * (float)(key & 63u);
}

float csb_v22_sculpt_water(void)
{
    s_bodies = 1;
    return (float)fmod((double)s_clock * 0.001, 62.83185307179586);
}

/* Ease the strike in over 250 ms and out over 350 ms, as in DM1. */
float csb_v22_sculpt_strike(uint32_t key, int attacking)
{
    static struct { uint32_t key; uint64_t seen; float value; } strikes[64];
    const float target = attacking ? 1.0f : 0.0f;
    int at = 0;
    if (!s_clock) return target;
    for (int i = 0; i < 64; ++i) {
        if (strikes[i].key == key && strikes[i].seen) { at = i; break; }
        if (strikes[i].seen < strikes[at].seen) at = i;
    }
    if (strikes[at].key != key || s_clock < strikes[at].seen ||
        s_clock - strikes[at].seen > 1000u) {
        strikes[at].key = key;
        strikes[at].value = 0.0f;
        strikes[at].seen = s_clock;
    }
    const float elapsed = (float)(s_clock - strikes[at].seen);
    strikes[at].value = strikes[at].value < target
        ? fminf(target, strikes[at].value + elapsed / 250.0f)
        : fmaxf(target, strikes[at].value - elapsed / 350.0f);
    strikes[at].seen = s_clock;
    return strikes[at].value;
}

int csb_v22_sculpt_file(int type)
{
    /* DUNGEON.C G0243 for CSB: these numbers are other creatures than in
     * DM1. Rive, Black Flame and Zytaz have no solid body. */
    switch (type) {
    case 1: case 3: case 4: case 16: case 17: case 22: return 40 + type;
    /* The bodies of DM1 in other colors. CSB drew its Vexirk again, in gray.
     * F0093 paints its worms ochre, as their only level lists the Scorpion last. */
    case 14: case 15: return 40 + type;
    case 8: case 11: case 19: return -1;
    default: return type >= 0 && type <= 26 ? type : -1;
    }
}

void csb_v22_sculpt_free(CSB_V22_Sculpt *sculpt)
{
    if (!sculpt) return;
    dm1_modern_creature_sculpt_free(&sculpt->body);
    free(sculpt->color);
    free(sculpt->pose);
    memset(sculpt, 0, sizeof(*sculpt));
}

int csb_v22_sculpt_load(CSB_V22_Sculpt *sculpt, int type)
{
    const int file = csb_v22_sculpt_file(type);
    if (!sculpt || file < 0) return 0;
    if (sculpt->tried) return sculpt->color != NULL;
    sculpt->tried = 1;
    /* Two skins belong to bodies that DM1 has too. */
    if (!dm1_modern_creature_sculpt_load(file == 54 || file == 55 ? file - 40 : file, &sculpt->body)) return 0;
    sculpt->pose = malloc((size_t)sculpt->body.vertexCount * sizeof(*sculpt->pose));
    sculpt->color = sculpt->pose ? dm1_modern_creature_skin_load(file) : NULL;
    if (!sculpt->color ||
        !dm1_modern_creature_sculpt_pose(&sculpt->body, 0.0f, 0.0f, sculpt->pose)) {
        csb_v22_sculpt_free(sculpt);
        sculpt->tried = 1;
        return 0;
    }
    sculpt->detail = sculpt->color + DM1_MODERN_SKIN_BYTES;
    for (size_t i = 0; i < DM1_MODERN_SKIN_BYTES; i += 4) {
        uint8_t *color = sculpt->color + i, *detail = sculpt->detail + i;
        const uint8_t rough = color[3], glow = detail[3];
        color[3] = rough < 5 ? 0 : (uint8_t)(255 - glow / 2);
        /* The torch is yellower here than in DM1 Modern, for which the shared
         * skins are painted. It turned linen tan and the ochre Oitu red. */
        if (file < 40) {
            color[1] = (uint8_t)fminf(255.0f, color[1] * 1.15f);
            color[2] = (uint8_t)fminf(255.0f, color[2] * 1.40f);
        }
        detail[3] = rough;
    }
    float scale = SCULPT_PIXEL * sculpt->body.span *
        (sculpt->body.frame > 0.0f ? sculpt->body.frame : 64.0f), top = 0.0f;
    for (unsigned i = 0; i < sculpt->body.vertexCount; ++i)
        top = fmaxf(top, sculpt->pose[i][1]);
    /* The tallest graphics are cut by the ceiling zone in F0115. */
    if (scale * top > 0.94f) scale = 0.94f / top;
    sculpt->scale = scale;
    /* The blow may reach past the square, so only the walk counts here. */
    sculpt->left = sculpt->right = sculpt->back = sculpt->front = 0.0f;
    for (int step = 0; step < 4; ++step) {
        if (!dm1_modern_creature_sculpt_pose(&sculpt->body, 1.5707963f * (float)step,
                                             0.0f, sculpt->pose)) continue;
        for (unsigned i = 0; i < sculpt->body.vertexCount; ++i) {
            const float *p = sculpt->pose[i];
            sculpt->left = fminf(sculpt->left, scale * p[0]);
            sculpt->right = fmaxf(sculpt->right, scale * p[0]);
            sculpt->back = fminf(sculpt->back, scale * p[2]);
            sculpt->front = fmaxf(sculpt->front, scale * p[2]);
        }
    }
    return 1;
}

/* Slide a stretch of the body into its room. */
static float slide(float low, float high, float room_low, float room_high)
{
    if (high - low > room_high - room_low) return room_high - high;
    if (high > room_high) return room_high - high;
    return low < room_low ? room_low - low : 0.0f;
}

/* A swing may lift a weapon higher than the resting body, which only just fits
 * under the ceiling. Shorten what is raised beside the head, as if the arm
 * leaned over, so the weapon is not cut off. DUNVIEW.C F0115 keeps every
 * creature graphic below the ceiling too. */
#define SCULPT_SHOULDER 0.62f
#define SCULPT_CEILING 0.97f

static float under_ceiling(float y, float beside, float top)
{
    if (top <= SCULPT_CEILING || y <= SCULPT_SHOULDER) return y;
    const float low = SCULPT_SHOULDER + (y - SCULPT_SHOULDER) *
        (SCULPT_CEILING - SCULPT_SHOULDER) / (top - SCULPT_SHOULDER);
    const float t = fminf(1.0f, fmaxf(0.0f, (beside - 0.12f) / 0.1f));
    return fminf(y + (low - y) * t * t * (3.0f - 2.0f * t), SCULPT_CEILING);
}

int csb_v22_sculpt_build(const CSB_V22_Sculpt *sculpt,
                         const CSB_V22_SculptPlace *place,
                         float phase, float attack, float *out, size_t floats)
{
    /* Model z points along the creature's heading, model x to its left. */
    static const float heading[4][2] = {{0, -1}, {-1, 0}, {0, 1}, {1, 0}};
    if (!sculpt || !sculpt->color || !place || !out ||
        place->delta < 0 || place->delta > 3 ||
        floats < (size_t)sculpt->body.indexCount * 8u ||
        !dm1_modern_creature_sculpt_pose(&sculpt->body, phase, attack, sculpt->pose))
        return 0;
    float ahead[2] = {heading[place->delta][0], heading[place->delta][1]};
    float side[2] = {ahead[1], -ahead[0]};
    /* Members of a full square stand closer together. */
    const float fit = place->packed ? 0.9f : 1.0f;
    const float all = fit * sculpt->scale;
    float left = fit * sculpt->left, right = fit * sculpt->right;
    float back = fit * sculpt->back, front = fit * sculpt->front;
    float wide = 1.0f, lengthwise = 1.0f;
    const float across = place->packed ? 0.6f : 0.94f;
    /* Along the corridor there is room behind the square. */
    const float along = place->packed ? 0.6f : ahead[0] != 0.0f ? 0.94f : 1.5f;
    if (right - left > across) wide = fmaxf(0.75f, across / (right - left));
    if (front - back > along) lengthwise = fmaxf(0.6f, along / (front - back));
    left *= wide; right *= wide; back *= lengthwise; front *= lengthwise;

    float x = place->x, z = place->z;
    {
        /* Walls stand half a square from the middle. Keep the head on the
         * near side of them and let a long tail give way instead. */
        const float px = x - place->square_x, pz = z - place->square_z;
        const float heading_at = px * ahead[0] + pz * ahead[1];
        const float side_at = px * side[0] + pz * side[1];
        const float room_back = ahead[1] > 0.0f ? -1.2f : -0.47f;
        const float run = slide(heading_at + back, heading_at + front, room_back, 0.47f);
        const float step = slide(side_at + left, side_at + right, -0.47f, 0.47f);
        x += run * ahead[0] + step * side[0];
        z += run * ahead[1] + step * side[1];
    }
    if (place->walk) {
        const float stood = atan2f(ahead[1], ahead[0]);
        float angle = stood;
        csb_v22_creature_walk(place->walk, &place->stands, &x, &z, &angle);
        if (angle != stood) {
            side[0] = ahead[1] = sinf(angle);
            ahead[0] = cosf(angle);
            side[1] = -ahead[0];
        }
    }
    float top = 0.0f;
    for (unsigned i = 0; i < sculpt->body.vertexCount; ++i)
        top = fmaxf(top, place->lift + all * sculpt->pose[i][1]);
    for (unsigned i = 0; i < sculpt->body.indexCount; ++i) {
        const unsigned vertex = sculpt->body.indices[i];
        const float *p = sculpt->pose[vertex];
        const float a = all * wide * p[0], b = all * lengthwise * p[2];
        float n = p[3] / wide, m = p[5] / lengthwise;
        const float size = 1.0f / sqrtf(fmaxf(1e-12f, n * n + p[4] * p[4] + m * m));
        float *v = out + (size_t)i * 8u;
        n *= size;
        m *= size;
        v[0] = x + a * side[0] + b * ahead[0];
        v[1] = under_ceiling(place->lift + all * p[1], hypotf(a, b), top);
        v[2] = z + a * side[1] + b * ahead[1];
        v[3] = sculpt->body.vertices[vertex].uv[0];
        v[4] = sculpt->body.vertices[vertex].uv[1];
        v[5] = n * side[0] + m * ahead[0];
        v[6] = p[4] * size;
        v[7] = n * side[1] + m * ahead[1];
    }
    return 1;
}
