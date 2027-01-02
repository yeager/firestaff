/* Part of dm2_modern_fixtures.inc: machines, stone gates and other things in
 * the middle of a square. They use the helpers for walls. Places are pixels
 * of the picture one square ahead, where a square is FOCAL / (1 + EYE) = 125
 * pixels wide, the middle is column 112 and the floor is at row 103. The
 * distance `out` runs from the middle towards the side it faces. */

#define STAND_FLOOR 103.25f

static void stand_way(const Dm2Frame *frame, int heading)
{
    static const float way[4][2] = { {0, -1}, {1, 0}, {0, 1}, {-1, 0} };
    const float *d = way[heading & 3];
    float at[3];
    beside(frame, 0, 0, d[0], d[1], 0, at);
    s_standOut[0] = at[0];
    s_standOut[1] = at[2];
    beside(frame, 0, 0, d[1], -d[0], 0, at);
    s_standRight[0] = at[0];
    s_standRight[1] = at[2];
}

/* A weathered block with round edges. Its shape comes from its place in the
 * map, so it is the same from every side. */
typedef struct Dm2Block {
    const DM2_ModernFixture *f;
    const Dm2Frame *frame;
    float x, y, out, wide, tall, deep, taper, rough, square, lean;
} Dm2Block;

static void block_point(const void *shape, float a, float b, float to[3])
{
    const Dm2Block *s = shape;
    const float turn = 6.2831853f * a, rise = 3.1415927f * (0.01f + 0.98f * b);
    float d[3] = { sinf(rise) * cosf(turn), -cosf(rise), sinf(rise) * sinf(turn) };
    const float size = powf(powf(fabsf(d[0]), s->square) + powf(fabsf(d[1]), s->square) +
                            powf(fabsf(d[2]), s->square), -1.0f / s->square);
    const Dm2Frame *f = s->frame;
    float at[3], map[3], grow;
    float y = s->y;
    for (int k = 0; k < 3; ++k) d[k] *= size;
    y += s->lean * d[0];
    grow = 1 + s->taper * d[1];
    wall_at(s->f, s->x + s->wide * d[0] * grow, y + s->tall * d[1], s->out + s->deep * d[2] * grow, at);
    map[0] = f->x + at[0] * f->right[0] + at[2] * f->ahead[0];
    map[1] = at[1];
    map[2] = f->y + at[0] * f->right[1] + at[2] * f->ahead[1];
    grow *= 1 + s->rough * (noise3(map, 4.0f, 4.0f, 95) + 0.5f * noise3(map, 11.0f, 11.0f, 96));
    wall_at(s->f, s->x + s->wide * d[0] * grow, y + s->tall * d[1] * (0.4f + 0.6f * grow),
            s->out + s->deep * d[2] * grow, to);
}

/* Lays the grain of a stone flat on the side that each of its triangles faces. */
static void lay_around(const DM2_ModernFixture *f, int first, const float middle[3], float shift)
{
    float axes[3][3] = { {0}, {0, -1, 0}, {0} };
    wall_axes(f, axes[0], axes[2]);
    for (int n = first; n + 2 < s_dm2gl.count; n += 3) {
        Dm2Vertex *v = &s_dm2gl.vertices[n];
        float most = -1;
        int away = 2;
        for (int axis = 0; axis < 3; ++axis) {
            float sum = 0;
            for (int i = 0; i < 3; ++i)
                for (int k = 0; k < 3; ++k) sum += v[i].normal[k] * axes[axis][k];
            if (fabsf(sum) > most) { most = fabsf(sum); away = axis; }
        }
        for (int i = 0; i < 3; ++i) {
            const float *u = axes[away == 0 ? 2 : 0], *w = axes[away == 1 ? 2 : 1];
            v[i].uv[0] = v[i].uv[1] = shift;
            for (int k = 0; k < 3; ++k) {
                v[i].uv[0] += (v[i].at[k] - middle[k]) * u[k] / 1.5f;
                v[i].uv[1] += (v[i].at[k] - middle[k]) * w[k] / 1.5f;
            }
            memcpy(v[i].across, u, sizeof(v[i].across));
            memcpy(v[i].along, w, sizeof(v[i].along));
        }
    }
}

static void stand_stone(const DM2_ModernFixture *f, const Dm2Block *block, const Dm2Paint *paint)
{
    const int first = s_dm2gl.count, large = block->wide > 24;
    float middle[3];
    wall_at(f, block->x, block->y, block->out, middle);
    add_patch(block_point, block, large ? 48 : 28, large ? 28 : 16, 3, middle, (float[2]){ 1, 1 }, paint, 0);
    lay_around(f, first, middle, 0.137f * block->x + 0.071f * block->y);
}

/* A boulder that plugs the hole in a cave wall, leaning like its picture. */
static void wall_plug(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    const Dm2Block rock = { f, frame, 109, 58, -4, 14.5f, 11.3f, 9, 0, 0.10f, 2.3f, -3.5f };
    wall_ball(f, 109, 58, -10, 19, 15, 5, &s_paintDark);
    stand_stone(f, &rock, NULL);
}

static void stand_block(const Dm2Frame *frame, const DM2_ModernFixture *f, float x, float y,
                        float out, float wide, float tall, float deep, float taper, float rough,
                        const Dm2Paint *paint)
{
    const Dm2Block block = { f, frame, x, y, out, wide, tall, deep, taper, rough, 5, 0 };
    stand_stone(f, &block, paint);
}

/* A box with its own front and back. */
static void stand_box(const DM2_ModernFixture *f, float x0, float y0, float o0, float x1, float y1,
                      float o1, int kind, const Dm2Paint *paint)
{
    const float in[3] = { 0.5f * (x0 + x1), 0.5f * (y0 + y1), 0.5f * (o0 + o1) };
    for (int side = 0; side < 6; ++side) {
        float at[4][3];
        for (int k = 0; k < 4; ++k) {
            const int a = k == 1 || k == 2, b = k > 1;
            at[k][0] = side < 2 ? (side ? x1 : x0) : a ? x1 : x0;
            at[k][1] = side < 2 ? (b ? y1 : y0) : side < 4 ? (side == 2 ? y0 : y1) : b ? y1 : y0;
            at[k][2] = side < 2 ? (a ? o1 : o0) : side < 4 ? (b ? o1 : o0) : side == 4 ? o0 : o1;
        }
        wall_sheet(f, at, in, kind, paint);
    }
}

/* The gates of standing stones. 61 and 62 are the legs and 63 is the beam
 * between them. Each faces along the beam. foot is the row of the lowest point. */
static int gate_stone(const DM2_ModernFixture *f, int file, float foot, float out, float size,
                      float length)
{
    DM2_ModernBody *body = &s_dm2gl.masks[s_dm2gl.mask_count];
    float at[3];
    if (s_dm2gl.mask_count >= DM2_MASKS) return 0;
    wall_at(f, 112, foot, out, at);
    /* A flat gray with sixteen colors, where the mesh shader makes what is far
     * away brighter. */
    const float away = fminf(1.0f, fmaxf(0.0f, (at[2] + DM2_SCENE_EYE - 1.4f) / 2.2f));
    const float gray = s_dm2gl.sixteen ? 0.50f - 0.24f * away : 1.0f;
    *body = (DM2_ModernBody){ .model = file, .x = at[0], .y = at[1], .z = at[2],
        .turn = atan2f(s_standOut[0], s_standOut[1]), .size = size, .part = length,
        .tint = { gray, gray, gray } };
    if (!dm2_modern_body_known(body)) return 0;
    ++s_dm2gl.mask_count;
    return 1;
}

static void stand_gate(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    /* The sculpted stones, files 220 and 221. Seen from the side 61 is two
     * legs with a slit between them, each at the end of its own beam. */
    if (f->type == 61) {
        if (gate_stone(f, 221, 38.0f, -55, 118, 0.42f) && gate_stone(f, 221, 38.0f, 55, 118, 0.42f) &&
            gate_stone(f, 220, STAND_FLOOR + 1.0f, -32, 118, 1) && gate_stone(f, 220, STAND_FLOOR + 1.0f, 32, 118, 1))
            return;
    } else if (gate_stone(f, 221, 38.0f, f->type == 62 ? 28.0f : 0.0f, 118, f->type == 62 ? 0.58f : 1.0f) &&
        (f->type == 63 || gate_stone(f, 220, STAND_FLOOR + 1.0f, 14, 118, 1)))
        return;
    static const Dm2Paint gray = { {1.00f, 1.02f, 1.08f}, 0 };
    if (f->type != 63) {
        const float at = f->type == 62 ? 14.0f : 0.0f;
        stand_block(frame, f, 112, 66, at, 50, 39, f->type == 62 ? 24 : 30, 0.07f, 0.16f, &gray);
        /* Boulders at its foot. */
        for (int i = 0; i < 7; ++i) {
            const float x = 66.0f + 15.3f * (float)i, size = 9 + 3 * sinf(2.3f * (float)i);
            wall_ball(f, x, 101, at + (i & 1 ? 26.0f : -25.0f), 1.2f * size, size, size, &gray);
        }
    }
    if (f->type == 62)
        stand_block(frame, f, 112, 8, 28, 42, 19, 38, 0, 0.10f, &gray);
    else
        stand_block(frame, f, 112, 8, 0, 42, 19, 66, 0, 0.10f, &gray);
}

/* Rust that has run down the boiler from a seam: a few thin streaks side by
 * side, all of different length. */
static void boiler_rust(const DM2_ModernFixture *f, const float (*tank)[2], int count,
                        float turn, float height, int salt)
{
    static const Dm2Paint rust = { {0.62f, 0.27f, 0.10f}, 0 };
    for (int i = 0; i < 7; ++i) {
        const float a = turn + 0.045f * ((float)i - 3.0f) + 0.02f * hash3(i, salt, 1, 231);
        const float fall = 0.020f + 0.075f * hash3(i, salt, 2, 232) * hash3(i, salt, 3, 233);
        float at[2][2];
        for (int end = 0; end < 2; ++end) {
            const float y = height - (end ? fall : 0.0f);
            float r = tank[count - 1][0];
            for (int k = 0; k + 1 < count; ++k)
                if (y <= tank[k][1] && y > tank[k + 1][1])
                    r = tank[k][0] + (tank[k + 1][0] - tank[k][0]) *
                        (tank[k][1] - y) / (tank[k][1] - tank[k + 1][1]);
            at[end][0] = 125 * r - 0.25f;
            at[end][1] = STAND_FLOOR - 125 * y;
        }
        wall_bar(f, 112 + at[0][0] * cosf(a), at[0][1], at[0][0] * sinf(a),
                 112 + at[1][0] * cosf(a), at[1][1], at[1][0] * sinf(a),
                 0.9f + 0.5f * hash3(i, salt, 4, 234), 0.25f, 0, &rust);
    }
}

static void stand_boiler(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    static const float tank[][2] = { {0, 0.665f}, {0.12f, 0.66f}, {0.20f, 0.640f}, {0.218f, 0.60f},
        {0.250f, 0.47f}, {0.290f, 0.32f}, {0.300f, 0.25f}, {0.270f, 0.16f}, {0.200f, 0.11f}, {0, 0.10f} };
    static const Dm2Paint plate = { {0.66f, 0.74f, 0.70f}, 3 };
    static const Dm2Paint lead = { {0.24f, 0.26f, 0.31f}, 1 };
    static const float way[12][3] = { {109, 26, 0}, {103, 17, 0}, {93, 15, 0}, {84, 22, 0}, {79, 35, 0},
        {73, 46, 0}, {66, 58, 0}, {65, 73, 0}, {73, 89, 0}, {87, 100, 0}, {101, 102, 0}, {107, 110, 0} };
    add_turned(frame, f->x, f->z, -DM2_SCENE_GROUND, tank, SDL_arraysize(tank), 44, 3, &plate, 0);
    for (int ring = 0; ring < 6; ++ring) {
        static const float level[6][2] = { {0.236f, 0.535f}, {0.258f, 0.445f}, {0.2745f, 0.385f},
                                           {0.2935f, 0.30f}, {0.301f, 0.235f}, {0.2555f, 0.142f} };
        const float r = 125 * level[ring][0], y = STAND_FLOOR - 125 * level[ring][1];
        for (int i = 0; i < 30; ++i) {
            const float a = 0.2094395f * (float)i;
            wall_ball(f, 112 + r * cosf(a), y, r * sinf(a), 1.0f, 1.0f, 1.0f, &s_paintSteel);
        }
        if (ring & 1) continue;
        for (int i = 0; i < 30; ++i) {
            const float a = 0.2094395f * (float)i, b = a + 0.2094395f, q = r + (ring == 4 ? -0.4f : 1.5f);
            wall_bar(f, 112 + q * cosf(a), y + 5, q * sinf(a), 112 + q * cosf(b), y + 5, q * sinf(b),
                     0.8f, 0.8f, 3, &s_paintBlack);
        }
    }
    for (int side = 0; side < 4; ++side) {
        const float a = 1.5708f * (float)side;
        for (int i = 1; i < 6; ++i) {
            const float r = 125 * tank[i + 1][0] + 0.4f, q = 125 * tank[i + 2][0] + 0.4f;
            wall_bar(f, 112 + r * cosf(a), STAND_FLOOR - 125 * tank[i + 1][1], r * sinf(a),
                     112 + q * cosf(a), STAND_FLOOR - 125 * tank[i + 2][1], q * sinf(a), 0.9f, 0.9f, 3,
                     &s_paintBlack);
        }
    }
    for (int i = 0; i < 9; ++i) {
        static const float seam[3] = { 0.47f, 0.32f, 0.535f };
        boiler_rust(f, tank, SDL_arraysize(tank), 0.70f * (float)i + 0.3f, seam[i % 3], i);
    }
    for (int side = 0; side < 2; ++side) {
        /* A smooth curve through the points of `way` (Catmull-Rom). */
        float hose[11 * 5 + 1][4];
        for (int i = 0; i < 11 * 5 + 1; ++i) {
            const int k = i < 55 ? i / 5 : 10;
            const float t = (float)(i - 5 * k) / 5.0f;
            const float *p[4] = { way[k ? k - 1 : 0], way[k], way[k + 1], way[k < 10 ? k + 2 : 11] };
            for (int c = 0; c < 3; ++c)
                hose[i][c] = 0.5f * (2 * p[1][c] + t * (p[2][c] - p[0][c] +
                    t * (2 * p[0][c] - 5 * p[1][c] + 4 * p[2][c] - p[3][c] +
                    t * (3 * p[1][c] - p[0][c] - 3 * p[2][c] + p[3][c]))));
            if (side) hose[i][0] = 224 - hose[i][0];
            hose[i][3] = 7.2f;
        }
        for (int i = 0; i < 55; ++i) {
            const float *q = hose[i], *n = hose[i + 1];
            wall_bar(f, q[0], q[1], q[2], n[0], n[1], n[2], q[3], n[3], 3, &lead);
            /* Just enough to close the bends. */
            wall_ball(f, q[0], q[1], q[2], 0.96f * q[3], 0.96f * q[3], 0.96f * q[3], &lead);
        }
        for (int foot = 0; foot < 2; ++foot)
            wall_bar(f, side ? 137 : 87, 84, foot ? 16 : -16, side ? 142 : 82, 103, foot ? 21 : -21,
                     4, 5, 3, &s_paintPlate);
    }
    wall_bar(f, 112, 22, 0, 112, 14, 0, 2.6f, 2.2f, 3, &s_paintPlate);
    wall_ball(f, 112, 13, 0, 3.4f, 3.4f, 3.4f, &s_paintSteel);
}

/* A crooked arc of lightning between two places, in the units of the wall
 * things. `bend` is how far it strays. */
static void stand_arc(const DM2_ModernFixture *f, const float from[3], const float to[3], float bend,
                      float thick, int seed, const Dm2Paint *paint)
{
    enum { PARTS = 14 };
    float last[3] = { from[0], from[1], from[2] };
    for (int i = 1; i <= PARTS; ++i) {
        const float t = (float)i / PARTS, stray = bend * sinf(3.14159f * t);
        float next[3];
        for (int c = 0; c < 3; ++c)
            next[c] = from[c] + (to[c] - from[c]) * t + 2 * stray * (hash3(i, seed, c, 213) - 0.5f);
        wall_bar(f, last[0], last[1], last[2], next[0], next[1], next[2], thick * (1.1f - 0.6f * t + 0.6f / PARTS),
                 thick * (1.1f - 0.6f * t), 3, paint);
        memcpy(last, next, sizeof(last));
    }
}

/* The ore on its glowing stand. */
static void stand_ore(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    const Dm2Paint ore = { {s_dm2gl.sixteen ? 0.66f : 1.50f, s_dm2gl.sixteen ? 0.19f : 0.72f, s_dm2gl.sixteen ? 0.05f : 0.17f}, 0 };
    static const Dm2Paint green = { {0.22f, 0.95f, 0.45f}, 1 };
    static const Dm2Paint lit = { {0.9f, 0.75f, 0.05f}, 2 };
    static const float cone[][2] = { {0.27f, 0}, {0.27f, 0.02f}, {0.175f, 0.145f}, {0.0f, 0.15f} };
    static const float ring[][2] = { {0.180f, 0.135f}, {0.190f, 0.145f}, {0.180f, 0.158f}, {0.15f, 0.158f} };
    /* A peak of crystal with deep, uneven grooves from top to foot. */
    static const float rings[7][2] = { {12, 88}, {28, 80}, {33, 70}, {23, 52}, {14, 36}, {6, 21}, {0.5f, 7} };
    enum { SIDES = 14 };
    float at[7][SIDES][3], heart[3];
    wall_at(f, 112, 60, 0, heart);
    for (int k = 0; k < 7; ++k)
        for (int i = 0; i < SIDES; ++i) {
            const float a = 6.2831853f * ((float)i + 0.3f * (float)(k & 1) + 0.45f * (hash3(k, i, 1, 184) - 0.5f)) / SIDES;
            const float r = rings[k][0] * ((i & 1 ? 0.74f : 1.0f) + 0.20f * hash3(k, i, 2, 185));
            const float y = rings[k][1] + (k && k < 6 ? 11.0f * (hash3(k, i, 3, 186) - 0.5f) : 0.0f);
            wall_at(f, 112 + r * cosf(a), y, r * sinf(a), at[k][i]);
        }
    for (int k = 0; k < 6; ++k)
        for (int i = 0; i < SIDES; ++i) {
            const int n = (i + 1) % SIDES;
            for (int half = 0; half < 2; ++half) {
                const float tone = 0.72f + 0.56f * hash3(k, 2 * i + half, 4, 187);
                Dm2Paint paint = ore;
                for (int c = 0; c < 3; ++c) paint.color[c] *= tone;
                if (f->state == 1 || f->state == 2) {
                    /* It glows yellow from within. */
                    const float glow = (k < 4 ? 0.35f : 0.15f) + 0.35f * hash3(k, 2 * i + half, 5, 216);
                    paint.color[0] *= 1 + (s_dm2gl.sixteen ? 2.6f : 0.6f) * glow;
                    paint.color[1] *= 1 + (s_dm2gl.sixteen ? 0.0f : 1.3f) * glow;
                }
                if (k & 1) add_facet(half ? at[k][n] : at[k][i], half ? at[k + 1][n] : at[k][n], half ? at[k][i] : at[k + 1][n], heart, &paint);
                else add_facet(half ? at[k][n] : at[k][i], half ? at[k + 1][n] : at[k][n], half ? at[k + 1][i] : at[k + 1][i], heart, &paint);
                if (k & 1 && half) add_facet(at[k][i], at[k + 1][n], at[k + 1][i], heart, &paint);
            }
        }
    /* Lightning climbs it: all over (1), less (2) and about its foot (3). */
    for (int i = 0; f->state && i < 16; ++i) {
        /* Blue, and the color of fire in the Amiga and FM Towns editions. */
        const Dm2Paint hot = s_dm2gl.sixteen ? (Dm2Paint){ {1.9f, 0.55f, 0.02f}, 2 } : (Dm2Paint){ {0.10f, 0.85f, 1.9f}, 2 };
        const Dm2Paint core = s_dm2gl.sixteen ? (Dm2Paint){ {2.0f, 1.5f, 0.6f}, 2 } : (Dm2Paint){ {1.2f, 1.9f, 2.1f}, 2 };
        const int step = f->state, tall = step == 1 ? 5 : step == 2 ? 4 : 1;
        int at_side = (i + step) % SIDES;
        for (int k = 0; k < tall; ++k) {
            const int next = k > 3 ? at_side : (at_side + (hash3(i, k, step, 214) > 0.5f ? 1 : SIDES - 1)) % SIDES;
            const float *p = at[k][at_side], *q = at[k + 1][next];
            float last[3] = { p[0], p[1], p[2] };
            for (int n = 1; n <= 7; ++n) {
                const float t = (float)n / 7, stray = n < 7 ? 0.05f : 0.0f;
                float way[3], out = 0;
                for (int c = 0; c < 3; ++c)
                    way[c] = p[c] + (q[c] - p[c]) * t + stray * (hash3(i * 5 + k, n + 7 * step, c, 215) - 0.5f);
                /* It lies on the surface, not inside. */
                out = 1.0f + 0.012f / fmaxf(0.03f, hypotf(way[0] - heart[0], way[2] - heart[2]));
                way[0] = heart[0] + (way[0] - heart[0]) * out;
                way[2] = heart[2] + (way[2] - heart[2]) * out;
                add_bar(last, way, 0.0046f - 0.0008f * (float)k, 0.0042f - 0.0008f * (float)k, 2, k ? &hot : &core);
                memcpy(last, way, sizeof(last));
            }
            at_side = next;
        }
    }
    add_turned(frame, f->x, f->z, -DM2_SCENE_GROUND, cone, SDL_arraysize(cone), 8, 3, &green, 0);
    add_turned(frame, f->x, f->z, -DM2_SCENE_GROUND, ring, SDL_arraysize(ring), 32, 3, &s_paintBrass, 0);
    for (int i = 0; i < 4; ++i) {
        const float a = 0.7854f + 1.5708f * (float)i, cx = cosf(a), cz = sinf(a);
        wall_bar(f, 112 + 24 * cx, 88, 24 * cz, 112 + 30 * cx, 95, 30 * cz, 4, 4, 3, &s_paintSteel);
        wall_bar(f, 112 + 30 * cx, 95, 30 * cz, 112 + 37 * cx, 104, 37 * cz, 2.6f, 2.6f, 3, &s_paintPlate);
    }
    for (int side = 0; side < 4; ++side) {
        stand_way(frame, f->heading + side);
        for (int i = 0; i < 4; ++i) {
            const float y = 89.0f + 3.3f * (float)i, out = 24.5f + 2.5f * (float)i;
            stand_box(f, 110.5f, y, out - 3, 113.5f, y + 1.8f, out + 0.6f, 3, i == 3 ? &s_glowRed : &lit);
        }
    }
}

/* The cauldron is cast in one piece: a smooth pot with a skull on each of its
 * four sides and flames between them, all raised from its surface. */
static float cauldron_bump(float x, float y, float rx, float ry)
{
    const float d = sqrtf(x * x / (rx * rx) + y * y / (ry * ry));
    const float t = fminf(1.0f, fmaxf(0.0f, (1.16f - d) / 0.32f));
    return t * t * (3 - 2 * t);
}

/* u runs around the pot from the middle of a skull and v down, in the units of
 * the wall things. */
static float cauldron_relief(float u, float v)
{
    const float side = fabsf(u), x = side / 1.24f, y = (v + 1) / 1.24f;
    float up = 3.4f * fmaxf(cauldron_bump(x, y + 4, 13.0f, 10.5f), 0.9f * cauldron_bump(x, y - 8, 8.0f, 7.0f));
    up += 1.0f * cauldron_bump(x - 9.0f, y - 2.6f, 3.0f, 1.5f); /* cheek */
    up += 0.8f * cauldron_bump(x, y + 1, 1.1f, 3.0f); /* bridge of the nose */
    up -= 5.0f * cauldron_bump(x - 5.2f, y + 2.0f - 0.22f * (x - 5.2f), 3.5f, 2.9f);
    up -= 3.0f * cauldron_bump(x, y - 3.4f, 0.9f + 0.30f * fmaxf(0, y - 2), 1.8f);
    if (y > 6.2f && y < 13 && x < 7) {
        const float row = fminf(1.0f, fminf(y - 6.2f, 13 - y)) * fminf(1.0f, 7 - x);
        up += row * (0.8f * fabsf(sinf(1.5f * x)) - 1.6f * expf(-3.0f * (y - 9.6f) * (y - 9.6f)));
    }
    if (side > 17) {
        /* Tongues of fire that rise and lean away from the skull. */
        const float w = side - 17, lick = sinf(0.62f * w + 0.30f * v + 1.1f * sinf(0.33f * v + 0.2f * w));
        const float top = -12 + 5 * sinf(0.8f * w);
        const float room = fminf(1.0f, 0.3f * w) * fminf(1.0f, fmaxf(0.0f, 0.10f * (v - top))) *
            fminf(1.0f, fmaxf(0.0f, 0.2f * (18 - v)));
        up += 3.2f * room * powf(0.5f + 0.5f * lick, 1.4f);
    }
    return up;
}

static void cauldron_point(const void *shape, float a, float b, float out[3])
{
    static const float pot[][2] = { /* radius and height */
        {29, 0}, {43, 2.5f}, {52, 9}, {55, 18}, {52, 28}, {45, 36.5f}, {40.5f, 41}, {42.5f, 43.5f}, {46.5f, 46},
        {46.5f, 48.6f}, {42, 49.6f} };
    const DM2_ModernFixture *f = shape;
    const float turn = 1.5707963f * (a - 0.5f), at = b * (float)(SDL_arraysize(pot) - 1);
    const int i = (int)fminf(fmaxf(at, 0), (float)SDL_arraysize(pot) - 2);
    const float t = at - (float)i;
    float p[2], y, r;
    for (int k = 0; k < 2; ++k) {
        /* A curve through the points, so that the pot has no edges. */
        const float p1 = pot[i][k], p2 = pot[i + 1][k];
        const float p0 = i ? pot[i - 1][k] : p1, p3 = i + 2 < (int)SDL_arraysize(pot) ? pot[i + 2][k] : p2;
        p[k] = p1 + 0.5f * t * (p2 - p0 + t * (2 * p0 - 5 * p1 + 4 * p2 - p3 + t * (3 * (p1 - p2) + p3 - p0)));
    }
    y = STAND_FLOOR - p[1];
    r = p[0] + (p[1] < 40 ? cauldron_relief(51 * turn, y - 79) * fminf(1.0f, 0.3f * (40 - p[1])) : 0.0f);
    wall_at(f, 112 + r * sinf(turn), y, r * cosf(turn), out);
}

static void stand_cauldron(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    static const float lip[][2] = { {0.335f, 0.3955f}, {0.318f, 0.392f}, {0.300f, 0.382f}, {0.285f, 0.34f} };
    static const float brew[][2] = { {0.303f, 0.372f}, {0, 0.372f} };
    static const float hood[][2] = { {0, 0.590f}, {0.38f, 0.585f}, {0.41f, 0.570f}, {0.43f, 0.578f},
        {0.425f, 0.635f}, {0.40f, 0.645f}, {0.29f, 0.70f}, {0.28f, 0.72f} };
    static const Dm2Paint olive = { {0.62f, 0.36f, 0.065f}, 3 };
    static const Dm2Paint green = { {0.05f, 0.55f, 0.10f}, 3 };
    const float base = -DM2_SCENE_GROUND;
    add_turned(frame, f->x, f->z, base, lip, SDL_arraysize(lip), 52, 3, &olive, 0);
    add_turned(frame, f->x, f->z, base, brew, 2, 40, 3, &green, 0);
    add_turned(frame, f->x, f->z, base, hood, SDL_arraysize(hood), 52, 3, &s_paintPlate, 0);
    for (int i = 0; i < 20; ++i) {
        const float a = 0.314159f * (float)i;
        wall_ball(f, 112 + 53.5f * cosf(a), 27, 53.5f * sinf(a), 1.2f, 1.2f, 1.2f, &s_paintSteel);
    }
    for (int i = 0; i < 9; ++i) {
        const float a = 2.4f * (float)i, r = 10.0f * sqrtf((float)i);
        wall_ball(f, 112 + r * cosf(a), STAND_FLOOR - 46.8f, r * sinf(a), 3.2f - 0.2f * (float)i, 1.5f,
                  3.2f - 0.2f * (float)i, &green);
    }
    /* The Original shows the skull from every side. */
    for (int side = 0; side < 4; ++side) {
        float inside[3];
        stand_way(frame, f->heading + side);
        wall_at(f, 112, 80, 0, inside);
        for (int i = 0; i < 2; ++i) {
            static const Dm2Paint soot = { {0.05f, 0.022f, 0.008f}, 3 };
            wall_ball(f, 112 + (i ? 6.6f : -6.6f), 75.4f, 47.6f, 3.5f, 2.9f, 3.2f, &soot);
        }
        /* Nobody sees the far side. */
        if (s_standOut[1] > 0.5f)
            add_patch(cauldron_point, f, 16, 20, 3, inside, (float[2]){ 0.65f, 0.45f }, &olive, 0);
        else
        {
            static const Dm2Paint worn = { {0.98f, 0.57f, 0.10f}, 3 };
            const int first = s_dm2gl.count;
            add_patch(cauldron_point, f, 84, 84, 3, inside, (float[2]){ 0.65f, 0.45f }, &worn, 0);
            /* Soot stays where nobody can polish. */
            for (int n = first; n + 5 < s_dm2gl.count; n += 6) {
                /* One color for both triangles of a patch, from its middle. */
                Dm2Vertex *q = &s_dm2gl.vertices[n];
                const float u = 80 * (0.5f * (q[0].uv[0] + q[2].uv[0]) * 1.5f / 0.65f - 0.5f);
                const float y = DM2_SCENE_HORIZON - 62.5f * (q[0].at[1] + q[2].at[1]);
                const float clean = y < 62 ? 1.0f
                    : fminf(1.0f, fmaxf(0.30f, 0.50f + 0.17f * cauldron_relief(u, y - 79)));
                for (int i = 0; i < 6; ++i)
                    for (int k = 0; k < 3; ++k) q[i].paint[k] = (uint8_t)((float)q[i].paint[k] * clean);
            }
        }
    }
}

/* A bar that follows a round wall of radius `r` around the middle. */
static void stand_rib(const DM2_ModernFixture *f, float u0, float y0, float u1, float y1, float r,
                      float thick0, float thick1, const Dm2Paint *paint)
{
    wall_bar(f, 112 + r * sinf(u0 / r), y0, r * cosf(u0 / r), 112 + r * sinf(u1 / r), y1,
             r * cosf(u1 / r), thick0, thick1, 3, paint);
}

/* The cauldron of the Amiga and FM Towns editions: a straight iron pot with a
 * hanging handle and a fan of ribs on each side. */
static void stand_iron_pot(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    static const float pot[][2] = { {0.27f, 0}, {0.355f, 0.018f}, {0.392f, 0.06f}, {0.402f, 0.13f},
        {0.400f, 0.30f}, {0.392f, 0.345f}, {0.415f, 0.355f}, {0.420f, 0.385f}, {0.408f, 0.396f},
        {0.372f, 0.394f}, {0.362f, 0.34f} };
    static const float brew[][2] = { {0.368f, 0.368f}, {0, 0.368f} };
    static const float hood[][2] = { {0, 0.590f}, {0.38f, 0.585f}, {0.41f, 0.570f}, {0.43f, 0.578f} };
    static const float skirt[][2] = { {0.43f, 0.578f}, {0.34f, 0.655f}, {0.29f, 0.665f}, {0.28f, 0.72f} };
    static const Dm2Paint iron = { {0.15f, 0.175f, 0.14f}, 3 }, worn = { {0.30f, 0.31f, 0.24f}, 3 };
    static const Dm2Paint green = { {0.06f, 0.30f, 0.07f}, 3 }, red = { {0.55f, 0.03f, 0.02f}, 3 };
    static const Dm2Paint brass = { {1.10f, 0.85f, 0.10f}, 3 };
    const float base = -DM2_SCENE_GROUND;
    add_turned(frame, f->x, f->z, base, pot, SDL_arraysize(pot), 60, 3, &iron, 0);
    add_turned(frame, f->x, f->z, base, brew, 2, 40, 3, &green, 0);
    add_turned(frame, f->x, f->z, base, hood, SDL_arraysize(hood), 52, 3, &red, 0);
    add_turned(frame, f->x, f->z, base, skirt, SDL_arraysize(skirt), 52, 3, &s_paintPlate, 0);
    for (int i = 0; i < 26; ++i) {
        const float a = 2.4f * (float)i, r = 8.6f * sqrtf((float)i);
        wall_ball(f, 112 + r * cosf(a), STAND_FLOOR - 46.2f, r * sinf(a), 2.6f - 0.06f * (float)i, 1.2f,
                  2.6f - 0.06f * (float)i, i % 7 == 3 ? &brass : &green);
    }
    for (int side = 0; side < 4; ++side) {
        const float top = STAND_FLOOR - 45, r = 50.6f;
        stand_way(frame, f->heading + side);
        for (int i = 0; i < 2; ++i) {
            const float s = i ? 1.0f : -1.0f;
            wall_ball(f, 112 + 14 * s, top, 52.5f, 3.6f, 2.6f, 2.4f, &worn);
            wall_ball(f, 112 + 14 * s, top, 54.6f, 1.5f, 1.2f, 1, &red);
            wall_bar(f, 112 + 13 * s, top, 54, 112 + 13 * s, top + 13, 54.5f, 1.5f, 1.5f, 3, &worn);
            wall_bar(f, 112 + 13 * s, top + 13, 54.5f, 112 + 8 * s, top + 18, 54.5f, 1.5f, 1.5f, 3, &worn);
            for (int k = 0; k < 3; ++k)
                wall_ball(f, 112 + 13 * s, top + 4 + 4 * (float)k, 55.7f, 0.9f, 1.3f, 0.8f, &brass);
            /* The fan. */
            for (int k = 0; k < 7; ++k) {
                const float a = -0.95f + 0.19f * (float)k, in = 10, reach = 30 - 1.0f * fabsf((float)k - 3);
                stand_rib(f, s * (3 + in * cosf(a)), STAND_FLOOR - 15 + in * sinf(a),
                          s * (3 + reach * cosf(a)), STAND_FLOOR - 15 + 0.72f * reach * sinf(a), r,
                          0.5f, 1.35f, &worn);
            }
            stand_rib(f, 0, STAND_FLOOR - 21, s * 9, STAND_FLOOR - 17, r, 0.9f, 0.8f, &worn);
            stand_rib(f, s * 9, STAND_FLOOR - 17, s * 6, STAND_FLOOR - 7, r, 0.8f, 0.8f, &worn);
            stand_rib(f, s * 6, STAND_FLOOR - 7, 0, STAND_FLOOR - 5, r, 0.8f, 0.8f, &worn);
            stand_rib(f, s * 9, STAND_FLOOR - 17, s * 17, STAND_FLOOR - 7, r, 0.9f, 0.5f, &worn);
            wall_ball(f, 112 + 4.5f * s, STAND_FLOOR - 15, r - 0.3f, 2, 1.5f, 1.5f, &worn);
        }
        wall_bar(f, 104, top + 18, 54.5f, 120, top + 18, 54.5f, 1.5f, 1.5f, 3, &worn);
        wall_ball(f, 112, top + 18, 55.8f, 2.4f, 1.8f, 1.2f, &red);
    }
}

/* The Amiga and FM Towns editions burn their fires in a bowl of bone with a
 * skull on each side, on a thin stem. */
static void stand_skull_brazier(const Dm2Frame *frame, const DM2_ModernFixture *place)
{
    const DM2_ModernFixture standing = { .x = place->x, .z = place->z, .heading = place->heading, .wall = 4 };
    const DM2_ModernFixture *f = &standing;
    static const float bowl[][2] = { {0.020f, 0.345f}, {0.040f, 0.362f}, {0.055f, 0.395f}, {0.080f, 0.430f},
        {0.125f, 0.460f}, {0.185f, 0.478f}, {0.214f, 0.498f}, {0.216f, 0.508f}, {0.200f, 0.506f}, {0.160f, 0.480f},
        {0, 0.450f} };
    static const float stem[][2] = { {0.070f, 0}, {0.072f, 0.010f}, {0.036f, 0.016f}, {0.034f, 0.030f},
        {0.028f, 0.046f}, {0.020f, 0.052f}, {0.020f, 0.36f} };
    static const Dm2Paint bone = { {1.05f, 1.02f, 0.88f}, 3 }, old = { {0.80f, 0.79f, 0.70f}, 3 };
    static const Dm2Paint red = { {0.80f, 0.03f, 0.02f}, 3 }, blue = { {0.03f, 0.05f, 0.75f}, 3 };
    static const Dm2Paint green = { {0.03f, 0.42f, 0.09f}, 2 }, band = { {0.05f, 0.30f, 0.07f}, 3 };
    const float base = -DM2_SCENE_GROUND;
    add_turned(frame, f->x, f->z, base, bowl, SDL_arraysize(bowl), 40, 3, &old, 0);
    add_turned(frame, f->x, f->z, base, stem, SDL_arraysize(stem), 20, 3, &old, 0);
    for (int i = 0; i < 4; ++i) {
        static const float up[4] = { 0.088f, 0.140f, 0.215f, 0.315f };
        const float r = i ? 0.030f : 0.033f, y = up[i];
        const float ring[4][2] = { {0.018f, y - 0.012f}, {r, y - 0.008f}, {r, y + 0.008f}, {0.018f, y + 0.012f} };
        add_turned(frame, f->x, f->z, base, ring, 4, 20, 3, i ? &bone : &band, 0);
    }
    for (int side = 0; side < 4; ++side) {
        stand_way(frame, f->heading + side);
#define UP(h) (STAND_FLOOR - 125.0f * (h))
        /* Forehead, cheeks and jaw, and the horn of bone at each temple that
         * holds the rim. */
        wall_ball(f, 112, UP(0.458f), 10.0f, 14.5f, 8.2f, 13.0f, &bone);
        wall_ball(f, 112, UP(0.415f), 11.0f, 7.6f, 6.0f, 9.5f, &bone);
        wall_ball(f, 112, UP(0.385f), 10.5f, 5.0f, 4.6f, 8.0f, &bone);
        wall_plate(f, (const float[6][2]){ {107.4f, UP(0.497f)}, {112, UP(0.504f)}, {116.6f, UP(0.497f)},
                   {115.6f, UP(0.468f)}, {112, UP(0.455f)}, {108.4f, UP(0.468f)} }, 6, 18, 24.6f, 1.6f, 3, 0, &green);
        for (int i = 0; i < 2; ++i) {
            const float s = i ? 1.0f : -1.0f;
            const float horn[4][4] = { {112 + 12 * s, UP(0.440f), 14, 2.4f}, {112 + 17 * s, UP(0.462f), 14.5f, 2.8f},
                {112 + 18.5f * s, UP(0.488f), 15, 2.4f}, {112 + 16 * s, UP(0.512f), 15, 1.0f} };
            const float eye[5][2] = { {112 + 2.0f * s, UP(0.436f)}, {112 + 3.4f * s, UP(0.453f)}, {112 + 12.2f * s, UP(0.458f)},
                {112 + 12.0f * s, UP(0.432f)}, {112 + 6.0f * s, UP(0.420f)} };
            wall_limb(f, horn, 4, &bone);
            wall_plate(f, eye, 5, 15, 22.6f, 0.8f, 3, 0, &s_paintDark);
            wall_bar(f, 112 + 1.4f * s, UP(0.452f), 23.4f, 112 + 13.0f * s, UP(0.468f), 18.0f, 1.5f, 1.3f, 3, &bone);
            wall_bar(f, 112 + 5.0f * s, UP(0.413f), 20.4f, 112 + 12.4f * s, UP(0.428f), 17.0f, 1.5f, 1.3f, 3, &bone);
            wall_ball(f, 112 + 16.6f * s, UP(0.447f), 15.5f, 1.1f, 3.4f, 1.6f, &blue);
            wall_ball(f, 112 + 1.1f * s, UP(0.410f), 20.3f, 0.9f, 1.9f, 0.9f, &s_paintDark);
            wall_ball(f, 112 + 2.5f * s, UP(0.315f), 3.0f, 0.9f, 2.0f, 0.9f, &red);
            wall_ball(f, 112 + 2.5f * s, UP(0.140f), 3.0f, 0.9f, 2.0f, 0.9f, &red);
        }
        for (int i = 0; i < 4; ++i)
            wall_bar(f, 109.4f + 1.73f * (float)i, UP(0.385f), 18.6f, 109.6f + 1.6f * (float)i, UP(0.362f),
                     16.8f, 0.45f, 0.35f, 3, &s_paintDark);
#undef UP
    }
}

/* The reactor with its four insulators. */
static void stand_reactor(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    static const float dome[][2] = { {0.03f, 0.75f}, {0.034f, 0.59f}, {0.040f, 0.573f}, {0.075f, 0.567f}, {0.11f, 0.558f},
        {0.145f, 0.546f}, {0.175f, 0.532f}, {0.20f, 0.517f}, {0.22f, 0.501f}, {0.232f, 0.488f},
        {0.236f, 0.480f}, {0.230f, 0.474f}, {0.06f, 0.465f}, {0.055f, 0.445f}, {0.085f, 0.435f},
        {0.055f, 0.42f}, {0.09f, 0.40f}, {0.085f, 0.36f} };
    const Dm2Paint amber = { {s_dm2gl.sixteen ? 0.85f : 1.0f, s_dm2gl.sixteen ? 0.16f : 0.36f, 0.03f}, 2 };
    static const Dm2Paint black = { {0.12f, 0.12f, 0.13f}, 1 }, gray = { {0.27f, 0.28f, 0.29f}, 1 };
    static const float mast[][2] = { {0.045f, 0.565f}, {0.045f, 0.62f}, {0.06f, 0.625f}, {0.06f, 0.67f}, {0.045f, 0.675f}, {0.045f, 0.80f} };
    static const float front[][2] = { {102, 57}, {122, 57}, {137, 70}, {137, 92}, {122, 104}, {102, 104},
                                      {87, 92}, {87, 70} };
    add_turned(frame, f->x, f->z, -DM2_SCENE_GROUND, dome, SDL_arraysize(dome), 56, 3, &gray, 0);
    add_turned(frame, f->x, f->z, -DM2_SCENE_GROUND, mast, SDL_arraysize(mast), 24, 3, &black, 0);
    for (int side = 0; side < 4; ++side) {
        stand_way(frame, f->heading + side);
        wall_plate(f, front, 8, -2, 26, 1.5f, 3, 0, &gray);
        wall_ring(f, 112, 80.5f, 26, 20, 20, 1.8f, &s_paintSteel);
        wall_boss(f, 112, 80.5f, 20, 20, (const float[2][2]){ {1, 26.3f}, {0, 26.3f} }, 2, 30, 0, &s_paintDark);
        wall_ball(f, 112, 80.5f, 25, 7.5f, 7.5f, 6, &s_paintSteel);
        for (int i = 0; i < 8; ++i)
            wall_stud(f, 112 + 22.7f * cosf(0.7854f * (float)i + 0.39f), 80.5f + 22 * sinf(0.7854f * (float)i + 0.39f),
                      1.2f, 26, &s_paintBrass);
    }
    for (int i = 0; i < 4; ++i) {
        const float x = i & 1 ? 158.0f : 66.0f, out = i & 2 ? 32.0f : -32.0f;
        for (int k = 0; k < 6; ++k)
            wall_ball(f, x, 101.0f - 4.4f * (float)k, out, 8.5f - 0.6f * (float)k, 2.8f, 8.5f - 0.6f * (float)k,
                      k & 1 ? &gray : &black);
        wall_bar(f, x, 78, out, x, 60, out, 1.8f, 1.4f, 3, &s_paintSteel);
        wall_ball(f, x, 57, out, 4, 4, 4, &amber);
    }
    if (f->state) {
        /* Lightning strikes its point (1), runs down to the dome (2) and over
         * to the insulators (3). */
        static const Dm2Paint hot = { {0.10f, 0.75f, 1.9f}, 2 }, core = { {1.2f, 1.9f, 2.1f}, 2 };
        for (int i = 0; i < 12; ++i) {
            const float a = 0.5236f * (float)i + 0.3f;
            if (f->state == 1 && i < 5)
                stand_arc(f, (float[3]){ 112 + 7 * (float)(i - 2), -4, 5 }, (float[3]){ 112 + 4 * (float)(i - 2), 16 + 4 * (float)i, 7 },
                          6, i & 1 ? 0.75f : 0.5f, i, i & 1 ? &core : &hot);
            else if (f->state == 2)
                stand_arc(f, i & 1 ? (float[3]){ 112, 14, 5 } : (float[3]){ 112 + 8 * cosf(a), 31, 8 * sinf(a) },
                          (float[3]){ 112 + 37 * cosf(a), 41, 37 * sinf(a) }, 5, i & 1 ? 0.45f : 0.7f, 20 + i, i % 3 ? &hot : &core);
            else if (f->state == 3 && i < 8)
                stand_arc(f, (float[3]){ 112 + (i & 1 ? 30.0f : -30.0f), 37, i & 2 ? 14.0f : -14.0f },
                          (float[3]){ i & 1 ? 158.0f : 66.0f, 55, i & 2 ? 32.0f : -32.0f }, 8, i & 4 ? 0.7f : 0.5f, 40 + i, i & 4 ? &hot : &core);
        }
    }
}

/* A broken case of glass around two switches. */
static void stand_case(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    static const Dm2Paint blue = { {0.03f, 0.10f, 0.80f}, 1 };
    static const Dm2Paint shard = { {0.95f, 0.82f, 0.04f}, 2 };
    static const Dm2Paint jade = { {0.18f, 0.75f, 0.42f}, 1 };
    static const float edge[7][2] = { {68, 88}, {82, 90}, {92, 84}, {104, 80}, {120, 80}, {134, 87}, {156, 78} };
    for (int side = 0; side < 4; ++side) {
        stand_way(frame, f->heading + side);
        wall_bar(f, 68, 24, 44, 68, 88, 44, 4.4f, 4.4f, 3, &s_paintPlate);
        wall_bar(f, 68, 88, 44, 76, 101, 40, 4.4f, 4.4f, 3, &s_paintPlate);
        stand_box(f, 74, 97, 34, 150, 103, 42, 3, &s_paintPlate);
        for (int i = 0; i < 6; ++i) {
            const float *a = edge[i], *b = edge[i + 1];
            const float glass[4][3] = { {a[0], a[1], 40}, {b[0], b[1], 40}, {b[0], 98, 40}, {a[0], 98, 40} };
            wall_sheet(f, glass, (float[3]){ 112, 90, 0 }, 3, &s_paintPlate);
            wall_bar(f, a[0], a[1], 40, b[0], b[1], 40, 0.9f, 0.9f, 3, &blue);
        }
        for (int i = 0; i < (side & 1 ? 0 : 34); ++i) {
            /* Thin splinters of light that all lean the same way in the map. */
            const float way = side == 2 ? -1.0f : 1.0f;
            const float x = 112 + way * (74 * hash3(side, i, 1, 191) - 40), y = 82 - 56 * hash3(side, i, 2, 192);
            const float out = 8 + 28 * hash3(side, i, 3, 193), size = 5 + 13 * hash3(side, i, 4, 194);
            const float wide = 0.4f + 0.9f * hash3(side, i, 5, 195), lean = way * (0.6f + 0.5f * hash3(side, i, 6, 196));
            float at[4][3], back[3];
            if (fabsf(x + lean * size - 112) > 40) continue;
            wall_at(f, x, y, out, at[0]);
            wall_at(f, x + 0.45f * lean * size - wide, y - 0.5f * size, out, at[1]);
            wall_at(f, x + 0.55f * lean * size + wide, y - 0.5f * size, out, at[2]);
            wall_at(f, x + lean * size, y - size, out, at[3]);
            wall_at(f, x, y, out - 20, back);
            add_facet(at[0], at[1], at[2], back, &shard);
            add_facet(at[3], at[1], at[2], back, &shard);
        }
    }
    stand_way(frame, f->heading);
    for (int i = 0; i < 2; ++i) {
        const float x = i ? 126.0f : 98.0f, y = i ? 68.0f : 64.0f, out = i ? 12.0f : -12.0f;
        stand_box(f, x - 6, 96, out - 5, x + 6, 103, out + 5, 4, &s_paintOak);
        wall_bar(f, x, 97, out, x, y, out, 1.8f, 1.5f, 3, &s_paintSteel);
        wall_bar(f, x, y + 9, out, x, y, out, 0.3f, 8, 3, &jade);
        wall_bar(f, x, y, out, x, y - 9, out, 8, 0.3f, 3, &jade);
    }
}

/* The seated figure behind two tablets. */
static void stand_figure(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    /* Half width, top and bottom of the steps of the square plinth. */
    static const float plinth[6][3] = { {37, 104, 98}, {35, 98, 95.5f}, {32.5f, 95.5f, 93}, {29.5f, 93, 79}, {31.5f, 79, 76.5f}, {33, 76.5f, 72} };
    static const Dm2Paint dark = { {0.55f, 0.53f, 0.56f}, 3 };
    static const Dm2Paint pale = { {1.30f, 1.28f, 1.22f}, 0 };
    static const float sign[4][6][4] = {
        { {-5, -9, 4, -9}, {-5, -9, -6, -3}, {-6, -3, 2, 1}, {0, 6, 5, 6}, {0, 0, 0, 0}, {0, 0, 0, 0} },
        { {5, -8, -3, -9}, {-3, -9, -6, -2}, {-6, -2, -2, 5}, {-2, 5, 5, 3}, {5, 3, 5, -2}, {5, -2, 0, -2} },
        { {-5, -9, 5, -9}, {0, -9, 0, 0}, {-3, 0, 3, 0}, {3, 0, 3, 5}, {3, 5, -3, 5}, {-3, 5, -3, 0} },
        { {-4, -9, 4, -9}, {4, -9, -3, 0}, {-3, 0, 4, 0}, {4, 0, -4, 6}, {0, 0, 0, 0}, {0, 0, 0, 0} } };
    for (int i = 0; i < 6; ++i)
        stand_box(f, 112 - plinth[i][0], plinth[i][2], -plinth[i][0], 112 + plinth[i][0], plinth[i][1], plinth[i][0], 3, &pale);
    if (!f->figure) {
        wall_ball(f, 112, 62, -4, 24, 13, 21, &dark);
        wall_ball(f, 112, 48, -5, 18, 22, 15, &dark);
        wall_ball(f, 112, 33, -5, 20, 12, 13, &dark);
        wall_ball(f, 112, 18, 2, 9.5f, 11.5f, 11, &dark);
        wall_ball(f, 112, 25, 7, 7.5f, 6, 7, &dark);
        wall_bar(f, 112, 15, 12, 112, 21, 16, 1.4f, 2.4f, 3, &dark);
        wall_bar(f, 108, 27, 13.4f, 116, 27, 13.4f, 0.6f, 0.6f, 3, &s_paintDark);
    }
    for (int i = 0; i < 2; ++i) {
        const float s = i ? 1.0f : -1.0f;
        const float arm[4][4] = { {112 + 18 * s, 32, -4, 8}, {112 + 25 * s, 46, 2, 7}, {112 + 17 * s, 53, 13, 5.5f},
                                  {112 + 12 * s, 54, 17, 4.5f} };
        const float leg[3][4] = { {112 + 14 * s, 64, 4, 9}, {112 + 23 * s, 66, 14, 8}, {112 + 6 * s, 69, 20, 5.5f} };
        if (!f->figure) {
            wall_limb(f, arm, 4, &dark);
            wall_limb(f, leg, 3, &dark);
            wall_bar(f, 112 + 8 * s, 14, 1, 112 + 18 * s, 4, 0, 3.4f, 0.4f, 3, &dark);
            wall_bar(f, 112 + 1.5f * s, 14, 12, 112 + 7 * s, 11.5f, 10.5f, 1.4f, 1.2f, 3, &dark);
            wall_ball(f, 112 + 4.2f * s, 16.5f, 11.6f, 1.8f, 1.1f, 1.2f, &s_paintDark);
            for (int k = 0; k < 4; ++k)
                wall_bar(f, 112 + 11 * s + 2 * (float)k - 3, 53, 19, 112 + 11 * s + 2 * (float)k - 3, 57, 20, 1.2f, 0.9f, 3,
                         &dark);
        }
        /* The tablets have straight sides and a round head. */
        {
            float slab[14][2];
            const float x = 112 + 32 * s;
            slab[0][0] = x - 24; slab[0][1] = 104;
            for (int k = 0; k < 12; ++k) {
                const float a = 3.1416f * (float)k / 11;
                slab[k + 1][0] = x - 24 * cosf(a);
                slab[k + 1][1] = 76 - 14 * powf(fabsf(sinf(a)), 0.8f);
            }
            slab[13][0] = x + 24; slab[13][1] = 104;
            wall_plate(f, slab, 14, 40, 49, 1.5f, 3, 0, &pale);
            wall_plate(f, slab, 14, 44, 39, -1.5f, 3, 0, &pale);
            for (int n = 0; n < 2; ++n)
                for (int k = 0; k < 6; ++k) {
                    const float *l = sign[2 * i + n][k], mx = x + (n ? 9.0f : -9.0f);
                    if (l[0] == 0 && l[1] == 0 && l[2] == 0) continue;
                    wall_bar(f, mx + 0.75f * l[0], 79 + 0.75f * l[1], 49, mx + 0.75f * l[2], 79 + 0.75f * l[3], 49,
                             0.8f, 0.8f, 3, &s_paintDark);
                }
            for (int k = 0; k < 5; ++k)
                wall_bar(f, x - 11 + 5.5f * (float)k, k & 1 ? 92 : 94, 49, x - 8.5f + 5.5f * (float)k, k & 1 ? 97 : 94,
                         49, 0.8f, 0.8f, 3, &s_paintDark);
        }
    }
}

/* The gate machine: panes of red light in a frame of steel. */
static void stand_portal(const DM2_ModernFixture *f)
{
    /* The shutter is black in the editions with sixteen colors. */
    const int old = s_dm2gl.sixteen;
    const Dm2Paint red = { {old ? 0.004f : 0.13f, old ? 0.005f : 0.01f, 0.005f}, 2 };
    static const Dm2Paint line = { {0.38f, 0.05f, 0.01f}, 2 };
    static const Dm2Paint gold = { {1.0f, 0.62f, 0.03f}, 2 };
    static const Dm2Paint dull = { {0.13f, 0.12f, 0.095f}, 1 };
    /* The shutter goes up in steps of its rows. */
    const int rows = 5 - (int)(5 * f->out + 0.5f);
    if (rows > 0) stand_box(f, 73, 27, -3, 151, 27 + 12.8f * (float)rows, 1, 3, &red);
    for (int row = 0; row < rows && !old; ++row)
        for (int i = 0; i < 3; ++i) {
            const float x = 86.0f + 26.0f * (float)i, y = 33.4f + 12.8f * (float)row;
            for (int k = 0; k < 4; ++k)
                wall_bar(f, x, y, 1.2f, x + (k & 1 ? 12.0f : -12.0f), y + (k & 2 ? 5.8f : -5.8f), 1.2f, 1.1f, 0.4f, 3,
                         &line);
        }
    for (int i = 0; rows && i < 4; ++i)
        wall_bar(f, 73 + 26 * (float)i, 26, 2, 73 + 26 * (float)i, 28 + 12.8f * (float)rows, 2, 1.7f, 1.7f, 3, &dull);
    for (int i = 0; i <= rows; ++i)
        wall_bar(f, 73, 27 + 12.8f * (float)i, 2, 151, 27 + 12.8f * (float)i, 2, 1.7f, 1.7f, 3, &dull);
    for (int side = 0; side < 2; ++side) {
        const float s = side ? 1.0f : -1.0f;
        const float hose[6][4] = { {112 + 45 * s, 24, 3, 3.2f}, {112 + 54 * s, 24, 3, 3.2f},
            {112 + 58 * s, 32, 3, 3.2f}, {112 + 58 * s, 84, 3, 3.2f}, {112 + 53 * s, 93, 3, 3.2f},
            {112 + 46 * s, 97, 6, 3.2f} };
        const float glow[5][4] = { {112 + 43 * s, 34, 2, 1.0f}, {112 + 51 * s, 56, 2, 1.8f}, {112 + 45 * s, 70, 2, 1.0f},
            {112 + 45 * s, 74, 3, 1.4f}, {112 + 34 * s, 90, 4, 1.0f} };
        stand_box(f, 112 + 60 * s - 4, 18, -9, 112 + 60 * s + 4, 103, 7, 3, &dull);
        stand_box(f, 112 + 48 * s - 7, 20, -8, 112 + 48 * s + 7, 103, -2, 3, &s_paintBlack);
        wall_limb(f, hose, 6, &s_paintSteel);
        wall_limb(f, glow, 5, &gold);
        for (int k = 0; k < 4; ++k)
            wall_ball(f, 112 + 60 * s, 30 + 20 * (float)k, 7, 1.6f, 1.6f, 1.4f, &s_paintSteel);
        wall_bar(f, 112, 15, 1, 112 + 30 * s, 22, 1, 1.6f, 1.2f, 3, &gold);
        wall_bar(f, 112, 91, 5, 112 + 42 * s, 95, 5, 2.4f, 1.3f, 3, &gold);
        wall_bar(f, 112 + 36 * s, 101, 10, 112 + 54 * s, 103, 13, 1.6f, 1.2f, 3, &gold);
    }
    wall_bar(f, 112, 93, 5, 112, 80, 3, 1.6f, 0.2f, 3, &gold);
    stand_box(f, 66, 17, -8, 158, 24, 3, 3, &dull);
    stand_box(f, 66, 93, -8, 158, 103, 8, 3, &dull);
}

/* The pump: a boxer of two flywheels that drives a bellows. */
static void stand_pump(const DM2_ModernFixture *f)
{
    /* Each picture turns the wheels a quarter and the crank follows. */
    const float round = -1.5708f * (float)f->state;
    const float pin_x = 87 + 14 * cosf(round), pin_y = 59 + 14 * sinf(round);
    const float end = pin_x + sqrtf(28.0f * 28.0f - (pin_y - 59) * (pin_y - 59));
    static const Dm2Paint dark = { {0.15f, 0.155f, 0.17f}, 1 }, dull = { {0.24f, 0.25f, 0.27f}, 1 };
    static const Dm2Paint wheel = { {0.44f, 0.40f, 0.27f}, 1 };
    stand_box(f, 58, 88, -34, 156, 103, 34, 4, &s_paintOak);
    stand_box(f, 57, 86, -35, 157, 88.5f, 35, 3, &s_paintPlate);
    for (int i = 0; i < 2; ++i) {
        const float out = i ? 24.0f : -6.0f;
        wall_boss(f, 87, 59, 20, 20, (const float[6][2]){ {0, out - 3}, {0.95f, out - 3}, {1, out - 2}, {1, out + 2},
                  {0.95f, out + 3}, {0, out + 3} }, 6, 40, 0, &wheel);
        for (int k = 0; k < 6; ++k) {
            const float a = round + 1.0472f * (float)k;
            wall_ring(f, 87 + 14 * cosf(a), 59 + 14 * sinf(a), out + 3, 2.6f, 2.6f, 0.9f, &s_paintGold);
            wall_ball(f, 87 + 14 * cosf(a), 59 + 14 * sinf(a), out + 3, 2.2f, 2.2f, 0.5f, &s_paintDark);
        }
        wall_ring(f, 87, 59, out + 3, 6, 6, 1.2f, &s_paintIron);
        wall_ball(f, 87, 59, out + 3, 3, 3, 2, &s_paintDark);
    }
    wall_bar(f, 87, 59, -20, 87, 59, 24, 3.4f, 3.4f, 3, &s_paintSteel);
    stand_box(f, 72, 78, 0, 102, 87, 14, 4, &s_paintOak);
    wall_bar(f, pin_x, pin_y, 29, end, 59, 29, 1.8f, 1.8f, 3, &s_paintSteel);
    wall_bar(f, end - 3, 59, 29, 122, 59, 27, 3.4f, 3.4f, 3, &s_paintSteel);
    wall_ball(f, pin_x, pin_y, 29, 4.4f, 4.4f, 2.4f, &s_paintRust);
    wall_bar(f, 120, 59, 26, 137, 59, 26, 7, 7, 3, &s_paintSteel);
    for (int i = 0; i < 2; ++i) {
        const float x = i ? 139.0f : 127.0f;
        stand_box(f, x - 2.4f, 44, 12, x + 2.4f, 87, 34, 4, &s_paintOak);
    }
    /* The hose bends down behind the posts and runs back. */
    for (int i = 0; i < 15; ++i) {
        const float t = (float)i / 14, a = 1.5708f * fminf(1, t / 0.45f), back = fmaxf(0, t - 0.45f);
        const float x = 141 + 12 * sinf(a), y = 71 - 12 * cosf(a) + 7 * fminf(1, back * 4);
        const float out = 24 - 90 * back;
        wall_ball(f, x, y, out, 6.4f, 7.4f, back > 0 ? 3.6f : 7.0f, i & 1 ? &dull : &dark);
    }
}

/* A wall of logs with stakes through it (creature 81): 0x10 is its back and
 * 0x12 its front. */
static void stand_thorns(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    const int old = s_dm2gl.sixteen;
    const Dm2Paint logs = old ? (Dm2Paint){ {0.24f, 0.05f, 0.015f}, 0 } : (Dm2Paint){ {0.36f, 0.155f, 0.035f}, 0 };
    const Dm2Paint stake = old ? (Dm2Paint){ {0.36f, 0.06f, 0.015f}, 0 } : (Dm2Paint){ {0.62f, 0.27f, 0.06f}, 0 };
    const Dm2Paint tip = old ? (Dm2Paint){ {1.5f, 0.85f, 0.04f}, 0 } : (Dm2Paint){ {1.05f, 0.52f, 0.14f}, 0 };
    /* Where the stakes go through, seen from the front, from the middle. */
    static const signed char at[29][2] = { {43, -30}, {18, -31}, {-23, -33}, {-49, -32}, {52, -18}, {-5, -26},
        {28, -9}, {7, -10}, {-9, -10}, {-27, -16}, {-51, -10}, {48, 1}, {13, -3}, {-13, -1}, {-30, -1}, {27, 3},
        {6, 6}, {-30, 9}, {-49, 5}, {23, 12}, {46, 15}, {-8, 15}, {45, 30}, {29, 32}, {12, 30}, {-7, 26},
        {-28, 23}, {-47, 23}, {-24, 34} };
    const float back = -20, middle = 55;
    (void)frame;
    for (int i = 0; i < 8; ++i) {
        const float y = middle - 36.4f + 10.4f * (float)i, end = 51 + 3.5f * hash3(i, 1, 4, 217);
        const float start = 51 + 3.5f * hash3(i, 2, 4, 217);
        wall_bar(f, 112 - start, y, back, 112 + end, y + 1.5f * (hash3(i, 3, 4, 217) - 0.5f), back, 6.6f, 6.6f, 4, &logs);
        wall_ball(f, 112 - start, y, back, 1.2f, 5.6f, 6.6f, &logs);
        wall_ball(f, 112 + end, y, back, 1.2f, 5.6f, 6.6f, &logs);
    }
    for (int i = 0; i < 29; ++i) {
        const float x = 112 + at[i][0], y = middle + at[i][1];
        const float wide = 0.34f * at[i][0] + 8 * (hash3(i, 1, 5, 217) - 0.5f);
        const float high = 0.30f * at[i][1] + 6 * (hash3(i, 2, 5, 217) - 0.5f);
        const float out = back + 54 + 8 * hash3(i, 3, 5, 217);
        wall_ball(f, x, y, back - 6, 3.6f, 3.0f, 2.6f, old ? &stake : &tip);
        wall_bar(f, x, y, back + 4, x + 0.78f * wide, y + 0.78f * high, out - 12, 4.6f, 5.2f, 4, &stake);
        wall_bar(f, x + 0.78f * wide, y + 0.78f * high, out - 12, x + wide, y + high, out, 5.2f, 0.4f, 4, &tip);
    }
}

/* With f->state the chest lies somewhere, with its foot f->out above the
 * floor. Without it, it is the one that floats. */
static void stand_chest(const DM2_ModernFixture *f)
{
    /* Red with yellow bands in the editions with sixteen colors, where the one
     * that lies about is of dark wood. */
    const int old = s_dm2gl.sixteen;
    const Dm2Paint wood = old && f->state ? (Dm2Paint){ {0.55f, 0.20f, 0.06f}, 0 } : old ? (Dm2Paint){ {0.62f, 0.06f, 0.035f}, 0 } : (Dm2Paint){ {0.62f, 0.27f, 0.09f}, 0 };
    const Dm2Paint band = old ? (Dm2Paint){ {1.9f, 1.6f, 0.06f}, 3 } : (Dm2Paint){ {1.75f, 1.35f, 0.30f}, 3 };
    static const Dm2Paint lock = { {1.35f, 1.35f, 1.25f}, 1 };
    /* The one that floats is larger. */
    const float size = f->state ? 1.0f : 1.3f;
    const float foot = f->state ? STAND_FLOOR - 1 - 125 * f->out : 54, lid = foot - 11.5f * size, high = 5.8f * size;
    const float x0 = 112 - 13.5f * size, x1 = 112 + 13.5f * size, deep = 9.5f * size;
    stand_box(f, x0, lid, -deep, x1, foot, deep, 4, &wood);
    /* The round lid. */
    for (int i = 0; i < 8; ++i) {
        const float a = 3.1416f * (float)i / 8, b = 3.1416f * (float)(i + 1) / 8;
        const float at[4][3] = { {x0, lid - high * sinf(a), deep * cosf(a)}, {x1, lid - high * sinf(a), deep * cosf(a)},
                                 {x1, lid - high * sinf(b), deep * cosf(b)}, {x0, lid - high * sinf(b), deep * cosf(b)} };
        wall_sheet(f, at, (float[3]){ 112, lid + 3, 0 }, 4, &wood);
        for (int side = 0; side < 2; ++side) {
            const float x = side ? x1 : x0;
            const float cap[4][3] = { {x, lid - high * sinf(a), deep * cosf(a)}, {x, lid, 0}, {x, lid, 0},
                                      {x, lid - high * sinf(b), deep * cosf(b)} };
            wall_bar(f, x, lid - high * sinf(a), deep * cosf(a), x, lid - high * sinf(b), deep * cosf(b), 1.1f, 1.1f, 3,
                     &band);
            wall_sheet(f, cap, (float[3]){ 112, lid + 3, 0 }, 4, &wood);
        }
    }
    for (int i = 0; i < 4; ++i) {
        const float x = i & 1 ? x1 : x0, out = i & 2 ? deep : -deep;
        wall_bar(f, x, lid, out, x, foot, out, 1.1f, 1.1f, 3, &band);
        wall_bar(f, x0, foot, out, x1, foot, out, 0.9f, 0.9f, 3, &band);
        wall_bar(f, x, foot, -deep, x, foot, deep, 0.9f, 0.9f, 3, &band);
        wall_bar(f, x, lid, -deep, x, lid, deep, 1.0f, 1.0f, 3, &band);
        wall_ball(f, x, foot, out, 1.9f, 1.9f, 1.9f, &band);
        wall_ball(f, x, lid + 1, out, 1.7f, 1.7f, 1.7f, &band);
    }
    for (int i = 0; i < 2; ++i) {
        const float out = i ? deep : -deep - 1.0f;
        stand_box(f, x0, lid - 1.6f, out, x1, lid + 1.6f, out + 1.0f, 3, &band);
        for (int k = 0; k < 7; ++k)
            wall_ball(f, x0 + (2.1f + 3.8f * (float)k) * size, lid, i ? out + 1.0f : out, 0.6f, 0.6f, 0.5f, &lock);
    }
    stand_box(f, 112 - 2.2f * size, lid - 2.8f * size, deep, 112 + 2.2f * size, lid + 4.2f * size, deep + 1.9f, 3, &lock);
    wall_keyhole(f, 112, lid + 1.2f, 0.75f, deep + 1.9f);
}

/* One of the twelve plates of a steel ball: a goes round it, b from its middle
 * to its edge, which bends down to the seam. */
typedef struct Dm2BallPlate {
    const DM2_ModernFixture *f;
    float y, round, up[3], side[3], over[3];
} Dm2BallPlate;

static void ball_plate_point(const void *shape, float a, float b, float out[3])
{
    const Dm2BallPlate *s = shape;
    const float turn = 6.2831853f * a, fifth = 1.2566371f;
    const float bend = turn - fifth * floorf(turn / fifth + 0.5f);
    /* A five-sided plate with round corners, as far as its neighbors. */
    const float edge = fminf(0.617f / cosf(bend), 0.70f) - 0.075f;
    const float far_out = edge * (b < 0.8f ? b / 0.8f * 0.93f : 0.93f + 0.07f * sinf(7.853982f * (b - 0.8f)));
    const float high = s->round * (b < 0.8f ? 1.0f : 1.0f - 0.10f * (1.0f - cosf(7.853982f * (b - 0.8f))));
    const float c = cosf(turn) * far_out, d = sinf(turn) * far_out, long_way = high / sqrtf(1 + c * c + d * d);
    float way[3];
    for (int k = 0; k < 3; ++k) way[k] = long_way * (s->up[k] + c * s->side[k] + d * s->over[k]);
    wall_at(s->f, 112 + way[0], s->y - way[1], way[2], out);
}

/* The balls of the Amiga and FM Towns editions: steel plates with green or red
 * between them. The green ones have a lamp in front, and all put out spikes
 * to strike, which `state` tells. */
static void stand_steel_ball(const DM2_ModernFixture *f)
{
    static const Dm2Paint green = { {0.02f, 0.50f, 0.03f}, 2 }, red = { {0.90f, 0.02f, 0.01f}, 2 };
    static const Dm2Paint light = { {2.0f, 1.75f, 0.25f}, 2 }, steel = { {0.60f, 0.62f, 0.66f}, 1 };
    const int lamp = !(f->type >= 48 && f->type <= 53);
    const float y = 40, round = f->state ? 12.5f : 16.5f;
    float ways[12][3], middle[3];
    wall_at(f, 112, y, 0, middle);
    wall_ball(f, 112, y, 0, 0.91f * round, 0.91f * round, 0.91f * round, lamp ? &green : &red);
    /* One plate looks ahead, one back and five lean from each of them. */
    for (int i = 0; i < 12; ++i) {
        const float a = 1.2566371f * (float)i + (i < 6 ? 0.31415927f : -0.31415927f);
        const float out = i == 0 ? 1.0f : i == 11 ? -1.0f : i < 6 ? 0.4472136f : -0.4472136f;
        const float r = sqrtf(fmaxf(0.0f, 1 - out * out));
        ways[i][0] = r * cosf(a);
        ways[i][1] = r * sinf(a);
        ways[i][2] = out;
    }
    for (int i = 0; i < 12; ++i) {
        Dm2BallPlate plate = { .f = f, .y = y, .round = round };
        int next = -1;
        float along = 0;
        for (int k = 0; k < 12 && next < 0; ++k) {
            along = ways[i][0] * ways[k][0] + ways[i][1] * ways[k][1] + ways[i][2] * ways[k][2];
            if (k != i && along > 0.4f) next = k;
        }
        for (int k = 0; k < 3; ++k) {
            plate.up[k] = ways[i][k];
            plate.side[k] = ways[next][k] - along * ways[i][k];
        }
        normalize3(plate.side);
        cross3(plate.up, plate.side, plate.over);
        if (i == 0 && lamp) {
            /* A ring of steel holds the lamp. */
            wall_ring(f, 112, y, 0.90f * round, 0.46f * round, 0.46f * round, 0.11f * round, &s_paintSteel);
            wall_ball(f, 112, y, 0.80f * round, 0.42f * round, 0.42f * round, 0.24f * round, &light);
            continue;
        }
        add_patch(ball_plate_point, &plate, 30, 10, 3, middle, (float[2]){ 0.2f, 0.1f }, &steel, 0);
    }
    for (int i = 0; f->state && i < 27; ++i) {
        /* To the sides, up and down, and half as thick between them. */
        float way[3] = { (float)(i % 3 - 1), (float)(i / 3 % 3 - 1), (float)(i / 9 - 1) };
        const int sides = (way[0] != 0) + (way[1] != 0) + (way[2] != 0);
        const float reach = sides == 1 ? 24.0f : 21.0f;
        if (sides != 1 && sides != 3) continue;
        if (lamp && sides == 1 && way[2] > 0) continue;
        normalize3(way);
        wall_bar(f, 112 + 0.85f * round * way[0], y - 0.85f * round * way[1], 0.85f * round * way[2],
                 112 + reach * way[0], y - reach * way[1], reach * way[2], sides == 1 ? 3.8f : 3.2f, 0.1f, 3, &s_paintSteel);
    }
}

/* The balls with spikes that guards send out, and the living orb. */
static void stand_ball(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    static const Dm2Paint green = { {0.05f, 0.62f, 0.10f}, 1 };
    static const Dm2Paint orange = { {1.45f, 0.45f, 0.04f}, 1 };
    static const Dm2Paint gray = { {0.75f, 0.75f, 0.72f}, 1 };
    static const Dm2Paint blue = { {0.12f, 0.20f, 0.80f}, 1 };
    static const Dm2Paint violet = { {0.85f, 0.42f, 1.10f}, 3 };
    const Dm2Paint *paint = f->type == 49 ? &orange : f->type == 52 ? &gray : f->type == 69 ? &blue : &green;
    const float y = 40;
    if (f->type == 48) {
        stand_block(frame, f, 112, y, 0, 13, 13, 13, 0, 0.02f, &violet);
        wall_ball(f, 112, y, 0, 15, 15, 15, &violet);
        for (int i = 0; i < 14; ++i) {
            const float up = 1 - 2 * ((float)i + 0.5f) / 14, a = 2.39996f * (float)i, r = sqrtf(1 - up * up);
            wall_ball(f, 112 + 12.4f * r * cosf(a), y - 12.4f * up, 12.4f * r * sinf(a), 5 + 1.5f * sinf(3.0f * (float)i),
                      4, 5, &s_paintLeaf);
        }
        wall_ball(f, 112, y, 13.5f, 5, 5, 4, &orange);
        wall_ball(f, 112, y, 16.6f, 2, 2.6f, 1.4f, &s_paintDark);
        return;
    }
    wall_ball(f, 112, y, 0, 15.5f, 13.5f, 15.5f, paint);
    wall_ball(f, 112, y - 8.4f, 0, 11.5f, 6, 11.5f, &s_paintSteel);
    wall_bar(f, 112, y - 13, 0, 112, y - 23, 0, 3.4f, 0.1f, 3, &s_paintSteel);
    wall_bar(f, 112, y + 11.5f, 0, 112, y + 23, 0, 4, 0.1f, 3, &s_paintSteel);
    for (int side = 0; side < 2; ++side) {
        const float way = side ? 1.0f : -1.0f;
        wall_bar(f, 112 + 11 * way, y + 1, 0, 112 + 29 * way, y + 1, 0, 3.8f, 0.1f, 3, &s_paintSteel);
        wall_bar(f, 112, y + 1, way * 11, 112, y + 1, way * 14.5f, 7.4f, 6.6f, 3, &s_paintIron);
        wall_ball(f, 112, y + 1, way * 12.5f, 6, 6, 5, &s_paintPlate);
        wall_ball(f, 112, y + 1, way * 16.4f, 2.2f, 2.8f, 1.5f, &s_paintDark);
    }
}

static void stand_moss(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    static const Dm2Paint earth = { {1.15f, 0.70f, 0.20f}, 0 };
    static const Dm2Paint moss = { {0.10f, 0.55f, 0.14f}, 0 };
    stand_block(frame, f, 112, 39, 0, 17, 8, 17, 0, 0.18f, &earth);
    wall_ball(f, 112, 47, 0, 15, 11, 15, &moss);
    for (int i = 0; i < 16; ++i) {
        const float a = 2.39996f * (float)i, r = 4 + 0.6f * (float)i;
        wall_ball(f, 112 + r * cosf(a), 52 - 0.02f * r * r, r * sinf(a), 4.5f, 5, 4.5f, &moss);
        if (f->type != 50 || i > 9) continue;
        wall_bar(f, 112 + 0.7f * r * cosf(a), 55, 0.7f * r * sinf(a), 112 + 0.8f * r * cosf(a + 0.3f), 70 + 4 * sinf((float)i),
                 0.8f * r * sinf(a + 0.3f), 1.5f, 1.0f, 3, &earth);
    }
}

/* A heap of rock that falls into a cave passage and can be broken up. Its
 * picture number is in f->out: 0x1e to 0x2a and 0xa6 to 0xaa fall, 0x12 is
 * whole, 0x82 to 0x8a break and 0x2e to 0x3a are what is left. */
static void stand_rockfall(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    static const Dm2Paint rock = { {1.05f, 0.44f, 0.15f}, 0 };
    /* Middle, width and height, in the pixels of the whole heap (146x111). */
    static const uint8_t rocks[13][4] = {
        { 16, 88, 36, 46 }, { 52, 98, 50, 28 }, { 88, 99, 38, 26 }, { 125, 90, 44, 44 },
        { 14, 52, 32, 52 }, { 48, 66, 46, 50 }, { 84, 73, 38, 46 }, { 119, 60, 52, 48 },
        { 24, 21, 32, 28 }, { 55, 32, 38, 36 }, { 77, 15, 36, 24 }, { 110, 28, 60, 50 }, { 90, 45, 34, 34 } };
    const int state = (int)f->out;
    const float lift = state == 0x1e ? 0.95f : state == 0x22 ? 0.62f : state == 0x26 ? 0.40f :
        state == 0x2a ? 0.24f : state == 0xa6 ? 0.12f : state == 0xaa ? 0.04f : 0.0f;
    const float size = lift > 0.1f ? 0.72f : 1.0f;
    const int left = state == 0x2e ? 8 : state == 0x32 ? 4 : state == 0x36 || state == 0x3a ? 0 : 13;
    DM2_ModernFixture place = *f;
    place.out = 0;
    for (int i = 0; i < left; ++i) {
        const float drop = state == 0x32 ? 0.5f : state == 0x2e && i > 3 ? 0.75f : 1.0f;
        const float x = 112 + 0.78f * ((float)rocks[i][0] - 73);
        const float y = 103 - 0.78f * (111 - (float)rocks[i][1]) * drop -
            lift * 78 * (0.5f + hash3(i, 1, 24, 171));
        const float whole = state == 0x8a && (i == 6 || i == 12) ? 0.0f :
            state == 0x8a && (i == 5 || i == 2) ? 0.80f : state == 0x86 && i == 6 ? 0.60f :
            state == 0x82 && i == 6 ? 0.88f : size * drop;
        if (whole <= 0 || y < 12) continue;
        stand_block(frame, &place, x, y, 10 * (hash3(i, 2, 24, 172) - 0.5f), 0.42f * (float)rocks[i][2] * whole,
                    0.43f * (float)rocks[i][3] * whole, (17 + 6 * hash3(i, 3, 24, 173)) * whole,
                    0.60f * (hash3(i, 4, 24, 174) - 0.5f), 0.62f, &rock);
    }
    if (state >= 0x2e && state <= 0x3a)
        for (int i = 0; i < (state == 0x3a ? 9 : 26); ++i) {
            const float grain = 1.4f + 3.0f * hash3(i, 5, 24, 175);
            wall_ball(&place, 112 + 110 * (hash3(i, 6, 24, 176) - 0.5f), 103.5f - 0.6f * grain,
                      50 * (hash3(i, 7, 24, 177) - 0.5f), 1.4f * grain, grain, 1.2f * grain, &rock);
        }
}

/* A bowl of bone on a low foot with claws around it. A spine rises from the
 * blood and carries a horned skull that looks to all four sides, because the
 * Original shows its face from everywhere. */
static void stand_blood_fountain(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    static const Dm2Paint bone = { {1.75f, 1.75f, 1.50f}, 0 };
    static const Dm2Paint old = { {1.25f, 1.22f, 1.00f}, 0 };
    static const Dm2Paint blood = { {1.60f, 0.03f, 0.03f}, 1 };
    static const Dm2Paint eye = { {1.3f, 0.85f, 0.05f}, 2 };
    static const float foot[][2] = { {0.12f, 0}, {0.11f, 0.02f}, {0.06f, 0.035f}, {0.055f, 0.055f} };
    static const float bowl[][2] = { {0.055f, 0.05f}, {0.15f, 0.07f}, {0.24f, 0.115f}, {0.295f, 0.165f},
        {0.318f, 0.190f}, {0.322f, 0.200f}, {0.305f, 0.200f}, {0.285f, 0.170f}, {0.20f, 0.11f} };
    static const float pool[][2] = { {0.292f, 0.178f}, {0, 0.178f} };
    const float base = -DM2_SCENE_GROUND;
    add_turned(frame, f->x, f->z, base, foot, SDL_arraysize(foot), 20, 3, &old, 0.02f);
    add_turned(frame, f->x, f->z, base, bowl, SDL_arraysize(bowl), 40, 3, &bone, 0.012f);
    add_turned(frame, f->x, f->z, base, pool, 2, 40, 3, &blood, 0);
    for (int i = 0; i < 18; ++i) {
        /* Ribs under the bowl. They end in knuckles on the rim. */
        const float a = 0.349066f * (float)i, cx = cosf(a), cz = sinf(a);
        static const float rib[5][3] = { {8, 97, 1.0f}, {19.5f, 94.0f, 1.4f}, {30.6f, 88.4f, 1.6f},
                                         {37.6f, 82.2f, 1.6f}, {40.4f, 78.6f, 1.3f} };
        float limb[5][4];
        for (int k = 0; k < 5; ++k) {
            limb[k][0] = 112 + rib[k][0] * cx;
            limb[k][1] = rib[k][1];
            limb[k][2] = rib[k][0] * cz;
            limb[k][3] = rib[k][2];
        }
        wall_limb(f, limb, 5, &bone);
        wall_ball(f, 112 + 40 * cx, 78, 40 * cz, 1.9f, 1.5f, 1.9f, &bone);
    }
    for (int i = 0; i < 5; ++i) {
        const float a = 1.2566f * (float)i + 1.5708f, cx = cosf(a), cz = sinf(a);
        static const float claw[6][3] = { {44, 104, 2.8f}, {48, 101, 3.2f}, {50.5f, 97.5f, 2.8f}, {51, 94, 2.1f},
                                          {49.5f, 91, 1.2f}, {46.5f, 88.6f, 0.3f} };
        float limb[6][4];
        for (int k = 0; k < 6; ++k) {
            limb[k][0] = 112 + claw[k][0] * cx;
            limb[k][1] = claw[k][1];
            limb[k][2] = claw[k][0] * cz;
            limb[k][3] = claw[k][2];
        }
        wall_limb(f, limb, 6, &bone);
    }
    /* The spine, the skull and the spike that the blood comes from. */
    for (int i = 0; i < 7; ++i) {
        const float y = 84.0f - 2.5f * (float)i;
        wall_ball(f, 112, y, 0, 3.0f, 1.5f, 3.0f, i & 1 ? &old : &bone);
    }
    wall_ball(f, 112, 63.5f, 0, 5.0f, 4.0f, 5.0f, &bone);
    wall_bar(f, 112, 61, 0, 112, 52, 0, 2.2f, 0.7f, 3, &bone);
    for (int i = 0; i < 3; ++i) wall_ball(f, 112, 59.0f - 2.2f * (float)i, 0, 2.3f - 0.4f * (float)i, 0.8f, 2.3f - 0.4f * (float)i, &old);
    for (int side = 0; side < 4; ++side) {
        const float horn[5][4] = { {115, 62, 3, 1.5f}, {118, 60.4f, 6, 1.5f}, {119.4f, 57, 7.4f, 1.2f},
                                   {119, 53.6f, 7, 0.8f}, {117.6f, 51, 5.6f, 0.15f} };
        const float run[4][4] = { {112, 71, 6, 0.7f}, {112, 75, 5.6f, 1.0f}, {112.3f, 80, 5.2f, 1.1f}, {112, 84, 5.6f, 1.7f} };
        const float spill[4][4] = { {115, 78, 40.2f, 1.3f}, {115.6f, 84, 37.6f, 1.1f}, {114.6f, 90, 29.5f, 0.9f},
                                    {114.8f, 94, 21, 0.3f} };
        stand_way(frame, f->heading + side);
        wall_limb(f, horn, 5, &old);
        wall_ball(f, 112, 67.4f, 3.6f, 2.6f, 3.4f, 3.0f, &bone);
        wall_ball(f, 112, 70.6f, 4.6f, 1.6f, 0.9f, 1.4f, &s_paintDark);
        for (int i = 0; i < 2; ++i) {
            const float s = i ? 1.0f : -1.0f;
            wall_bar(f, 112 + 0.8f * s, 63.8f, 5.3f, 112 + 4.2f * s, 61.2f, 3.8f, 0.9f, 0.7f, 3, &old);
            wall_ball(f, 112 + 2.1f * s, 64.6f, 4.6f, 1.2f, 0.8f, 0.7f, &eye);
            wall_ball(f, 112 + 0.9f * s, 68.2f, 6.3f, 0.5f, 0.6f, 0.4f, &s_paintDark);
        }
        wall_limb(f, run, 4, &blood);
        wall_limb(f, spill, 4, &blood);
    }
}

/* Signs and cracks on the two gravestones, and stains that the rain left. */
static void stand_grave_signs(const Dm2Frame *frame, const DM2_ModernFixture *place)
{
    static const Dm2Paint cut = { {0.16f, 0.16f, 0.14f}, 0 };
    const Dm2Paint lit = s_dm2gl.sixteen ? (Dm2Paint){ {0.85f, 0.87f, 0.90f}, 0 } : (Dm2Paint){ {1.75f, 1.75f, 1.55f}, 0 };
    static const Dm2Paint rust = { {0.95f, 0.62f, 0.30f}, 0 };
    static const float sign[6][5][2] = {
        { {-3, -4}, {-3, 0}, {2, -1}, {3, -4}, {3, 4} }, { {3, -4}, {-3, -4}, {-3, -1}, {3, 0}, {-2, 4} },
        { {-3, -4}, {3, -4}, {-2, 0}, {-2, 4}, {3, 4} }, { {-3, -3}, {0, -4}, {3, -2}, {-1, 1}, {-3, 4} },
        { {3, -4}, {-3, -3}, {2, 0}, {3, 3}, {-3, 4} }, { {-3, -4}, {-2, 1}, {3, 1}, {3, -4}, {2, 4} } };
    static const float crack[2][7][2] = {
        { {-21, 19}, {-15, 22}, {-13, 27}, {-8, 30}, {-6, 36}, {-1, 39}, {1, 44} },
        { {21, 17}, {16, 22}, {18, 27}, {12, 30}, {11, 36}, {5, 39}, {6, 44} } };
    DM2_ModernFixture loose = *place;
    const DM2_ModernFixture *f = &loose;
    loose.wall = 4;
    for (int face = 0; face < 2; ++face) {
        const float o = face ? -43.6f : 56.4f;
        stand_way(frame, place->heading + 2 * face);
        for (int i = 0; i < 2; ++i) {
            const float x = i ? 147.6f : 76.4f;
            for (int n = 0; n < 3 && !face; ++n)
                for (int k = 0; k < 4; ++k) {
                    const float (*p)[2] = &sign[3 * i + n][k];
                    const float cx = x - 10 + 10 * (float)n;
                    /* A lit edge under the cut makes it look carved. */
                    wall_bar(f, cx + p[0][0] + 0.4f, 74.6f + p[0][1], o - 0.25f, cx + p[1][0] + 0.4f, 74.6f + p[1][1],
                             o - 0.25f, 0.85f, 0.75f, 3, &lit);
                    wall_bar(f, cx + p[0][0], 74 + p[0][1], o, cx + p[1][0], 74 + p[1][1], o, 0.8f, 0.7f, 3, &cut);
                }
            for (int k = 0; k < 6; ++k)
                wall_bar(f, x + crack[i][k][0], 59 + crack[i][k][1], o, x + crack[i][k + 1][0],
                         59 + crack[i][k + 1][1], o, 0.4f, 0.3f, 3, &cut);
            wall_bar(f, x + (i ? 6.0f : 5.0f), 60, o - 0.5f, x + 5, 68, o - 0.5f, 1.2f, 0.4f, 3, &rust);
        }
    }
    /* Scrolls around the coffin. */
    for (int side = 0; side < 4; ++side) {
        static const Dm2Paint carved = { {0.80f, 0.78f, 0.62f}, 0 };
        const float half = side & 1 ? 20.5f : 25.0f, o = side & 1 ? 27.0f : side ? 25.8f : 18.2f;
        const float middle = side & 1 ? (side == 1 ? 3.7f : -3.7f) : 0;
        const int count = side & 1 ? 6 : 8;
        stand_way(frame, place->heading + side);
        for (int i = 0; i < count; ++i) {
            const float cx = 112 + middle + half * ((2 * (float)i + 1) / (float)count - 1), s = i & 1 ? -1.0f : 1.0f;
            float px = cx - half / (float)count, py = 82.3f + 7.0f * s;
            for (int k = 0; k < 12; ++k) {
                const float a = 0.62f * (float)k, r = 6.2f - 0.48f * (float)k;
                const float nx = cx - 0.62f * r * cosf(a), ny = 82.3f + s * r * (sinf(a) + 0.1f);
                wall_bar(f, px, py, o, nx, ny, o, 0.62f, 0.55f, 3, &carved);
                px = nx; py = ny;
            }
        }
    }
}

/* The mark of a beetle on the neck of a pillar: a body, a round shield and
 * legs that curl down, cut into the stone on all four sides. */
static void stand_mark(const Dm2Frame *frame, const DM2_ModernFixture *place)
{
    static const Dm2Paint cut = { {0.13f, 0.13f, 0.11f}, 0 };
    static const float line[9][5][2] = {
        { {0, -9}, {3, -8}, {5, -5}, {4.5f, -2}, {2, 0} }, { {0, -6}, {1.6f, -5}, {1.6f, -3}, {0, -2}, {0, 0} },
        { {2, 0}, {5, -1}, {8, 1}, {8.5f, 5}, {7, 8} }, { {2, 2}, {4.5f, 2}, {6, 4.5f}, {5.5f, 8}, {4, 10} },
        { {0, 0}, {1.8f, 2}, {1.8f, 5}, {1, 8}, {0, 10} }, { {5, -5}, {8, -7}, {9.5f, -5}, {9, -2}, {7.5f, -1} },
        { {3, -8}, {5, -10}, {7, -10}, {8, -9}, {8, -8} }, { {0, 3}, {0.8f, 4}, {0.8f, 5}, {0.4f, 6}, {0, 7} },
        { {7, 8}, {8.5f, 9}, {9.5f, 8}, {9, 7}, {8.5f, 7} } };
    DM2_ModernFixture loose = *place;
    loose.wall = 4;
    for (int side = 0; side < 4; ++side) {
        stand_way(frame, place->heading + side);
        for (int i = 0; i < 9; ++i)
            for (int k = 0; k < 8; ++k) {
                const float s = k & 1 ? 1.0f : -1.0f;
                const float *p = line[i][k / 2], *q = line[i][k / 2 + 1];
                /* The neck gets narrower downwards. */
                const float r = 33.9f - 0.21f * p[1], t = 33.9f - 0.21f * q[1];
                wall_bar(&loose, 112 + s * p[0], 41 + 0.85f * p[1], sqrtf(r * r - p[0] * p[0]),
                         112 + s * q[0], 41 + 0.85f * q[1], sqrtf(t * t - q[0] * q[0]), 0.9f, 0.9f, 3, &cut);
            }
    }
}

static int add_standing(const Dm2Frame *frame, const DM2_ModernFixture *place)
{
    DM2_ModernFixture loose = *place;
    const DM2_ModernFixture *f = &loose;
    loose.wall = 4;
    stand_way(frame, place->heading);
    switch (f->type) {
    case 17: stand_ore(frame, f); break;
    case 24: stand_rockfall(frame, f); break;
    case 26:
        if (s_dm2gl.sixteen) stand_iron_pot(frame, f);
        else stand_cauldron(frame, f);
        break;
    case 37: stand_blood_fountain(frame, f); break;
    case 41: stand_reactor(frame, f); break;
    case 46: stand_case(frame, f); break;
    case 47: stand_boiler(frame, f); break;
    case 58: stand_figure(frame, f); break;
    case 61: case 62: case 63: stand_gate(frame, f); break;
    case 70: stand_portal(f); break;
    case 71: stand_pump(f); break;
    case 81: stand_thorns(frame, f); break;
    case 84: stand_chest(f); break;
    case 27: case 42: case 43: case 48: case 49: case 52: case 69: case 76: case 87:
        if (s_dm2gl.sixteen) stand_steel_ball(f);
        else stand_ball(frame, f);
        break;
    case 50: case 51: case 53:
        if (s_dm2gl.sixteen) stand_steel_ball(f);
        else stand_moss(frame, f);
        break;
    default: return 0;
    }
    return 1;
}
