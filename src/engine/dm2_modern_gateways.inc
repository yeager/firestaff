/* Part of dm2_modern_fixtures.inc: DM2's FLOOR_GFX that stand up, which are
 * gateways to another map, an altar and undergrowth. They have `wall` 5.
 * Places are pixels of the picture one square ahead at the depth of its feet:
 * GATE_UNIT to the square, middle column 112 and the floor at row 110. `out`
 * runs towards the party. */

static void gate_leaves(const Dm2Frame *frame, const DM2_ModernFixture *f, int id, float x,
                        float y, float out, float ball, int leaves)
{
    const int mx = (int)lroundf(frame->x + f->x * frame->right[0] + f->z * frame->ahead[0]);
    const int my = (int)lroundf(frame->y + f->x * frame->right[1] + f->z * frame->ahead[1]);
    float at[3];
    if (s_dm2gl.count > s_dm2gl.limit) return;
    wall_at(f, x, y, out, at);
    add_leaf_ball(frame, mx, my, 300 + id, at, ball / GATE_UNIT, leaves,
                  f->z < 1.3f ? 1.0f : f->z < 2.4f ? 1.3f : 1.7f);
}

/* Mirrors an outline and adds it on both sides. */
static void gate_pair(const DM2_ModernFixture *f, const float (*at)[2], int count, float from,
                      float out, const Dm2Paint *paint)
{
    float other[8][2];
    for (int i = 0; i < count; ++i) {
        other[i][0] = 224.0f - at[count - 1 - i][0];
        other[i][1] = at[count - 1 - i][1];
    }
    wall_plate(f, at, count, from, out, 1.0f, 3, 0, paint);
    wall_plate(f, other, count, from, out, 1.0f, 3, 0, paint);
}

/* 6 and 2: the mouth of a cave. */
static void gate_cave(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    /* Its middle line in x and y. */
    static const float rim[][2] = { {40, 108}, {38, 80}, {43, 50}, {47, 22}, {64, 4}, {92, -3}, {124, -2},
        {152, 4}, {172, 20}, {182, 48}, {187, 80}, {184, 108} };
    enum { STONES = 34 };
    /* In a cave it is the rock of the walls. */
    const Dm2Paint *paint = f->type == 2 ? NULL : &s_paintRock;
    for (int i = 0; i < STONES; ++i) {
        const float t = (float)i * 11.0f / (STONES - 1) * 0.9999f, u = t - floorf(t);
        const float *p = rim[(int)t], *q = rim[(int)t + 1];
        const float size = 8 + 7 * hash3(i, 3, 7, 141), side = 7 * (hash3(i, 3, 7, 142) - 0.5f);
        stand_block(frame, f, p[0] + (q[0] - p[0]) * u + side, p[1] + (q[1] - p[1]) * u - side,
                    12 * (hash3(i, 3, 7, 143) - 0.5f), size + 3 * hash3(i, 3, 7, 144),
                    size + 5 * hash3(i, 3, 7, 145), 17 + 6 * hash3(i, 3, 7, 146), 0.0f, 0.42f, paint);
    }
    for (int i = 0; i < 9; ++i) {
        /* Stones hang from the roof and lie at the foot. */
        const float x = 62.0f + 12.5f * (float)i, tall = 5 + 6 * fabsf(sinf(2.7f * (float)i));
        wall_bar(f, x, 7, 4 * sinf(5.0f * (float)i), x + 1, 13 + tall, 4 * sinf(5.0f * (float)i), 3.8f, 0.4f, 3,
                 paint);
        if (i < 3 || i > 5)
            stand_block(frame, f, x - (i < 3 ? 6.0f : -6.0f), 108, 8 * sinf(3.0f * (float)i), 7, 5, 7, 0, 0.25f,
                        paint);
    }
}

/* 14 is a gate of boulders and 15 has a beam of wood across them. */
static void gate_boulders(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    static const Dm2Paint gray = { {0.92f, 0.90f, 0.76f}, 0 };
    const int wood = f->type == 15;
    const float left = wood ? 42 : 30, right = wood ? 70 : 68, top = wood ? 26 : 14;
    for (int side = 0; side < 2; ++side) {
        float y = 112;
        for (int row = 0; y > top; ++row) {
            /* Large stones carry smaller ones. */
            const float tall = (9 + 9 * hash3(row, side, f->type, 151)) * (1.15f - 0.004f * (112 - y));
            const int count = hash3(row, side, f->type, 152) < 0.4f ? 1 : 2;
            const float cut = left + (right - left) * (0.32f + 0.36f * hash3(row, side, f->type, 153));
            for (int k = 0; k < count; ++k) {
                const float a = (k ? cut : left) - 2 * hash3(row, side, k, 154);
                const float b = (k || count == 1 ? right : cut) + 4 * (hash3(row, side, k, 155) - 0.4f);
                const float x = 0.5f * (a + b), out = 9 * (hash3(row, side, k, 156) - 0.5f);
                stand_block(frame, f, side ? 224 - x : x, y - 0.5f * tall, out, 0.54f * (b - a), 0.60f * tall,
                            17 + 4 * hash3(row, side, k, 157), 0.12f * (hash3(row, side, k, 158) - 0.5f), 0.30f, &gray);
            }
            y -= tall;
        }
    }
    if (wood) {
        stand_box(f, 43, 13, -15, 181, 24, 15, 4, &s_paintOak);
        for (int i = 0; i < 2; ++i) {
            const float s = i ? 1.0f : -1.0f;
            wall_bar(f, 112 + 50 * s, 40, 8, 112 + 34 * s, 23, 8, 3.4f, 3.4f, 4, &s_paintOak);
            wall_bar(f, 112 + 50 * s, 40, -8, 112 + 34 * s, 23, -8, 3.4f, 3.4f, 4, &s_paintOak);
        }
    } else {
        stand_block(frame, f, 52, 1, 2, 31, 13, 24, 0, 0.26f, &gray);
        stand_block(frame, f, 114, -2, 0, 40, 12, 22, 0, 0.26f, &gray);
        stand_block(frame, f, 176, 1, 3, 32, 14, 24, 0, 0.26f, &gray);
    }
    for (int i = 0; i < 14; ++i) {
        /* Ivy. */
        const float s = i & 1 ? 1.0f : -1.0f;
        const float x = 112 + s * (40 + 24 * fabsf(sinf(1.9f * (float)i)));
        gate_leaves(frame, f, i, x, 20 + 6.2f * (float)i, 21, 6, 26);
    }
}

/* 26, 27 and 28 are arches of dressed stone, with joints between the blocks. */
static void gate_arch(const DM2_ModernFixture *f)
{
    static const Dm2Paint pale = { {1.12f, 1.10f, 0.96f}, 0 };
    static const float tall[][4] = { /* outer x, y and inner x, y */
        {29, 111, 50, 111}, {29, 88, 50, 88}, {29, 66, 50, 66}, {30, 45, 51, 47}, {34, 22, 55, 31},
        {44, 2, 63, 18}, {60, -13, 74, 8}, {84, -20, 90, 3}, {112, -22, 112, 2} };
    static const float low[][4] = {
        {42, 111, 50, 111}, {42, 86, 50, 86}, {42, 61, 50, 61}, {42, 36, 51, 40}, {42, 8, 61, 27},
        {73, 8, 74, 16}, {112, 8, 112, 16} };
    const int outside = f->type == 26;
    const float (*path)[4] = outside ? tall : low;
    const int count = outside ? (int)SDL_arraysize(tall) : (int)SDL_arraysize(low);
    const float deep = outside ? 17.0f : 12.0f;
    for (int i = 0; i + 1 < count; ++i) {
        const float *p = path[i], *q = path[i + 1];
        const float block[4][2] = { {p[0], p[1]}, {p[2], p[3]}, {q[2], q[3]}, {q[0], q[1]} };
        const float more = i & 1 ? 0.8f : 0.0f;
        gate_pair(f, block, 4, -deep, deep + more, &pale);
    }
}

/* A raised line that winds along the frame. */
static void gate_wave(const DM2_ModernFixture *f, float x0, float y0, float x1, float y1, int turns)
{
    const float dx = x1 - x0, dy = y1 - y0, size = hypotf(dx, dy);
    float px = 0, py = 0;
    for (int i = 0; i <= 4 * turns; ++i) {
        const float t = (float)i / (4.0f * (float)turns), wave = 2.4f * sinf(1.5707963f * (float)i);
        const float x = x0 + dx * t - dy / size * wave, y = y0 + dy * t + dx / size * wave;
        if (i) {
            wall_bar(f, px, py, 14, x, y, 14, 0.9f, 0.9f, 3, &s_paintSteel);
            wall_bar(f, 224 - px, py, 14, 224 - x, y, 14, 0.9f, 0.9f, 3, &s_paintSteel);
        }
        px = x;
        py = y;
    }
}

/* 54 and 55: the carved frame of a stronghold. */
static void gate_carved(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    static const Dm2Paint stone = { {0.30f, 0.30f, 0.33f}, 3 };
    static const float leg[4][2] = { {40, 26}, {50, 30}, {50, 111}, {40, 111} };
    static const float slope[4][2] = { {40, 26}, {60, 2}, {70, 11}, {50, 31} };
    const int outside = f->type == 54;
    gate_pair(f, leg, 4, -13, 13, &stone);
    gate_pair(f, slope, 4, -13, 13, &stone);
    gate_wave(f, 45, 108, 45, 32, 7);
    gate_wave(f, 46, 27, 64, 7, 3);
    stand_box(f, 60, outside ? -20 : 4, -13, 164, outside ? 11 : 18, 13, 3, &stone);
    wall_bar(f, 60, outside ? 10 : 17, 13, 164, outside ? 10 : 17, 13, 1.2f, 1.2f, 3, &s_paintSteel);
    if (!outside) return;
    wall_bar(f, 60, -19, 13, 164, -19, 13, 1.2f, 1.2f, 3, &s_paintSteel);
    for (int i = 0; i < 3; ++i) {
        const float x = 82 + 30 * (float)i;
        const float shield[5][2] = { {x - 9, -16}, {x + 9, -16}, {x + 8, -4}, {x, 7}, {x - 8, -4} };
        wall_plate(f, shield, 5, 12, 16, 1.5f, 3, 0, &s_paintPlate);
        wall_bar(f, x, -14, 16, x, 4, 16, 0.9f, 0.9f, 3, &s_paintSteel);
        wall_bar(f, x - 7, -9, 16, x + 7, -9, 16, 0.9f, 0.9f, 3, &s_paintSteel);
    }
    for (int side = 0; side < 2; ++side)
        for (int i = 0; i < 5; ++i) {
            /* The rock that it is cut into. */
            const float x = 30 + 4 * sinf(2.0f * (float)i + (float)side), y = 100 - 26 * (float)i;
            stand_block(frame, f, side ? 224 - x : x, y, -8, 13, 16, 18, 0, 0.25f, &s_paintRock);
        }
}

/* 31: a square frame in a cave, with a strip of steel on the inside. */
static void gate_square(const DM2_ModernFixture *f)
{
    static const Dm2Paint stone = { {0.42f, 0.24f, 0.11f}, 0 };
    static const float leg[4][2] = { {36, 12}, {53, 12}, {53, 112}, {36, 112} };
    static const float strip[4][2] = { {53, 14}, {56, 14}, {56, 112}, {53, 112} };
    gate_pair(f, leg, 4, -14, 14, &stone);
    gate_pair(f, strip, 4, -8, 8, &s_paintIron);
    stand_box(f, 36, 0, -15, 188, 20, 15, 3, &stone);
    stand_box(f, 53, 20, -8, 171, 23, 8, 3, &s_paintIron);
    for (int i = 0; i < 9; ++i)
        for (int side = 0; side < 2; ++side)
            wall_stud(f, side ? 169.5f : 54.5f, 22 + 10 * (float)i, 1.2f, 8, &s_paintSteel);
}

/* 23: two winged beasts of stone crouch on boulders below a vine. */
static void gate_beasts(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    static const Dm2Paint stone = { {0.74f, 0.76f, 0.74f}, 0 };
    static const Dm2Paint vine = { {0.95f, 0.62f, 0.25f}, 0 };
    float stem[8][4];
    for (int side = 0; side < 2; ++side) {
        const float s = side ? 1.0f : -1.0f;
    /* The hedges cover what is further out. */
#define AT(x) (112 + (92 - (x)) * s)
        const float arm[4][4] = { {AT(48), 26, 6, 6}, {AT(60), 40, 12, 5}, {AT(63), 54, 16, 4}, {AT(61), 66, 19, 3.5f} };
        const float leg[4][4] = { {AT(44), 60, 4, 10}, {AT(58), 56, 14, 8}, {AT(54), 72, 15, 5.5f}, {AT(60), 80, 20, 4.5f} };
        const float tail[4][4] = { {AT(38), 66, -4, 5}, {AT(29), 80, 2, 3.5f}, {AT(32), 94, 14, 2.5f}, {AT(38), 100, 22, 1} };
        stand_block(frame, f, AT(48), 96, 2, 20, 17, 22, 0, 0.18f, &stone);
        stand_block(frame, f, AT(46), 86, -4, 17, 10, 18, 0, 0.14f, &stone);
        wall_ball(f, AT(46), 58, 0, 13, 14, 13, &stone);
        wall_ball(f, AT(48), 38, 2, 12, 17, 11, &stone);
        wall_ball(f, AT(54), 25, 5, 10, 9, 9, &stone);
        wall_ball(f, AT(61), 11, 9, 8, 8.5f, 9, &stone);
        wall_ball(f, AT(65), 15, 15, 5, 4.5f, 6, &stone);
        wall_limb(f, arm, 4, &stone);
        wall_limb(f, leg, 4, &stone);
        wall_limb(f, tail, 4, &stone);
        for (int i = 0; i < 2; ++i) {
            const float z = i ? 13.0f : 5.0f;
            wall_bar(f, AT(60), 5, z, AT(54), -4, z + (i ? 4 : -4), 2.4f, 1.5f, 3, &stone);
            wall_bar(f, AT(54), -4, z + (i ? 4 : -4), AT(62), -11, z + (i ? 6 : -6), 1.5f, 0.2f, 3, &stone);
            wall_ball(f, AT(66.5f), 9, i ? 14.0f : 7.0f, 1.7f, 1.3f, 1.7f, &s_paintDark);
        }
        for (int i = 0; i < 5; ++i) {
            /* The wing. */
            const float tip = (float)i;
            wall_petal(f, (const float[3][3]){ {AT(46), 22, -6}, {AT(34 - 2 * tip), 2 + 7 * tip, -9 - tip},
                       {AT(26 - tip), 14 + 17 * tip, -10 - tip} }, 9, &stone);
            wall_bar(f, AT(46), 22, -5, AT(34 - 2 * tip), 2 + 7 * tip, -8 - tip, 1.5f, 1.1f, 3, &stone);
        }
#undef AT
    }
    for (int i = 0; i < 8; ++i) {
        stem[i][0] = 60 + 14.9f * (float)i;
        stem[i][1] = -6 + 5 * sinf(1.9f * (float)i);
        stem[i][2] = 2 * cosf(2.5f * (float)i);
        stem[i][3] = 2.2f;
    }
    wall_limb(f, stem, 8, &vine);
    for (int i = 0; i < 16; ++i) {
        const float x = 74 + 5.1f * (float)i, tall = 8 + 13 * fabsf(sinf(2.1f * (float)i));
        const float out = 3 * sinf(4.0f * (float)i);
        wall_bar(f, x, -6, out, x + 2 * sinf(3.0f * (float)i), tall, out, 1.0f, 0.3f, 3, &vine);
        gate_leaves(frame, f, i, x, tall - 12, out, 6, 14);
    }
}

/* 29, 32 and 50: two old trees lean together over the way. */
static int gate_oak(const DM2_ModernFixture *f, float x, float turn)
{
    DM2_ModernBody *body = &s_dm2gl.masks[s_dm2gl.mask_count];
    float at[3];
    if (s_dm2gl.mask_count >= DM2_MASKS) return 0;
    wall_at(f, x, STAND_FLOOR + 1.0f, -4, at);
    *body = (DM2_ModernBody){ .model = 213, .x = at[0], .y = at[1], .z = at[2],
        .turn = turn, .size = 118, .tint = { 0.84f, 0.80f, 0.60f } };
    if (!dm2_modern_body_known(body)) return 0;
    ++s_dm2gl.mask_count;
    return 1;
}

static void gate_trees(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    static const Dm2Paint bark = { {0.50f, 0.31f, 0.17f}, 0 };
    static const float crown[][3] = { {24, 34, 20}, {38, 16, 22}, {58, 2, 22}, {82, -8, 22}, {112, -13, 22},
        {142, -8, 22}, {166, 2, 22}, {186, 16, 22}, {200, 34, 20}, {36, 50, 15}, {188, 50, 15},
        {60, 24, 13}, {164, 24, 13}, {96, 6, 13}, {128, 6, 13} };
    for (int side = 0; side < 2; ++side) {
        const float s = side ? 1.0f : -1.0f, more = side ? 2.5f : 0.0f;
        const float trunk[7][4] = { {112 + 64 * s, 112, 0, 21}, {112 + 62 * s, 96, 1, 15.5f}, {112 + (59 + more) * s, 76, 3, 13},
            {112 + (56 - more) * s, 56, 2, 12}, {112 + 49 * s, 38, 0, 9}, {112 + 33 * s, 26, 2, 5.5f},
            {112 + 8 * s, 14, 1, 2.6f} };
        const float bough[4][4] = { {112 + 57 * s, 58, 2, 10}, {112 + 63 * s, 36, -4, 8}, {112 + 58 * s, 12, -3, 4},
            {112 + 40 * s, -8, 0, 2.5f} };
        const int oak = gate_oak(f, 112 + 66 * s, side ? 2.6f : 0.45f);
        for (int i = oak ? 4 : 0; i + 1 < 7; ++i)
            wall_bar(f, trunk[i][0], trunk[i][1], trunk[i][2], trunk[i + 1][0], trunk[i + 1][1], trunk[i + 1][2],
                     trunk[i][3], trunk[i + 1][3], 0, &bark);
        for (int i = oak ? 3 : 0; i + 1 < 4; ++i)
            wall_bar(f, bough[i][0], bough[i][1], bough[i][2], bough[i + 1][0], bough[i + 1][1], bough[i + 1][2],
                     bough[i][3], bough[i + 1][3], 0, &bark);
        for (int i = 0; i < (oak ? 0 : 9); ++i) {
            /* Roots grip the ground. */
            const float a = 0.698f * (float)i + (float)side, reach = 29 + 9 * sinf(2.6f * (float)i);
            const float x = 112 + 63 * s;
            wall_bar(f, x + 5 * cosf(a), 92, 5 * sinf(a), x + 0.6f * reach * cosf(a), 107, 0.6f * reach * sinf(a),
                     8, 5.2f, 0, &bark);
            wall_bar(f, x + 0.6f * reach * cosf(a), 107, 0.6f * reach * sinf(a), x + reach * cosf(a), 112,
                     reach * sinf(a), 5.2f, 1, 0, &bark);
        }
    }
    for (int i = 0; i < (int)SDL_arraysize(crown); ++i)
        gate_leaves(frame, f, i, crown[i][0], crown[i][1], 5 * sinf(2.2f * (float)i), crown[i][2],
                    f->z < 1.3f ? 330 : f->z < 2.4f ? 190 : 100);
}

/* 62: the altar with the sign of water. It fills its square. */
static void gate_altar(const DM2_ModernFixture *f)
{
    static const Dm2Paint stone = { {0.98f, 0.98f, 1.04f}, 0 };
    static const Dm2Paint yellow = { {1.9f, 1.55f, 0.05f}, 3 };
    static const float front[][2] = { {43, 75}, {181, 75}, {120, 110}, {104, 110} };
    wall_plate(f, front, 4, -96, 36, 1.0f, 3, 0, &stone);
    stand_box(f, 43, 70, -98, 181, 75.5f, 38, 3, &stone);
    wall_boss(f, 112, 89, 15, 15, (const float[4][2]){ {1, 35}, {1, 38}, {0.9f, 39}, {0, 39} }, 4, 40, 0, &stone);
    wall_ring(f, 112, 89, 38.6f, 14.6f, 14.6f, 1.0f, &s_paintCarved);
    for (int row = 0; row < 2; ++row)
        for (int i = 0; i < 12; ++i) {
            const float a = (float)i / 12.0f, b = (float)(i + 1) / 12.0f, y = 85.5f + 7 * (float)row;
            const float r = 1.5f * sinf(3.1416f * a) + 0.4f, q = 1.5f * sinf(3.1416f * b) + 0.4f;
            wall_bar(f, 101 + 22 * a, y - 2.2f * sinf(6.2832f * a), 39, 101 + 22 * b, y - 2.2f * sinf(6.2832f * b), 39, r, q,
                     3, &yellow);
        }
}

/* 5 is dead wood and 58 is brush over the whole square. */
static void gate_brush(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    static const Dm2Paint dead = { {0.62f, 0.44f, 0.34f}, 0 };
    const int mx = (int)lroundf(frame->x + f->x * frame->right[0] + f->z * frame->ahead[0]);
    const int my = (int)lroundf(frame->y + f->x * frame->right[1] + f->z * frame->ahead[1]);
    const int leafy = f->type == 58, count = (leafy ? 130 : 170) * (f->z < 1.5f ? 3 : 2);
    static const Dm2Paint mold = { {0.36f, 0.25f, 0.16f}, 0 };
    static const float heap[][2] = { {0.60f, -0.004f}, {0.45f, 0.012f}, {0.25f, 0.022f}, {0, 0.026f} };
    if (s_dm2gl.count > s_dm2gl.limit) return;
    add_turned(frame, f->x, f->z, -DM2_SCENE_GROUND, heap, SDL_arraysize(heap), 24, 1, &mold, 0);
    for (int i = 0; i < count; ++i) {
        const float x = 0.98f * (hash3(mx, my, i, 131) - 0.5f), y = 0.90f * (hash3(mx, my, i, 132) - 0.5f);
        const float a = 6.2831853f * hash3(mx, my, i, 133), size = 0.08f + 0.13f * hash3(mx, my, i, 134);
        const float bulk = 1 - 1.6f * (x * x + y * y);
        const float rise = (0.02f + 0.10f * hash3(mx, my, i, 135)) * bulk;
        float from[3], mid[3], to[3];
        beside(frame, f->x, f->z, x, y, -DM2_SCENE_GROUND + 0.35f * rise * hash3(mx, my, i, 136), from);
        beside(frame, f->x, f->z, x + 0.55f * size * cosf(a), y + 0.55f * size * sinf(a), -DM2_SCENE_GROUND + rise, mid);
        beside(frame, f->x, f->z, x + size * cosf(a + 0.5f), y + size * sinf(a + 0.5f),
               -DM2_SCENE_GROUND + rise * (0.4f + 1.1f * hash3(mx, my, i, 137)), to);
        add_twig(from, mid, 0.010f, 0.007f, &dead);
        add_twig(mid, to, 0.007f, 0.0015f, &dead);
        /* The leaves are fallen or few. */
        if (leafy && i % 5 < 1) add_leaf_ball(frame, mx, my, 400 + i, mid, 0.05f, f->z < 2.0f ? 26 : 12, f->z < 2.0f ? 0.9f : 1.3f);
    }
}

/* The rough side of a burning mound: ridges that run down from the rim. */
static void mound_point(const void *shape, float a, float b, float out[3])
{
    const DM2_ModernFixture *f = shape;
    const float turn = 6.2831853f * a, wave = 11 * turn + 0.9f * sinf(3 * turn) + 0.5f * sinf(7 * b + 2 * turn);
    const float ridge = powf(0.5f + 0.5f * cosf(wave), 0.7f), middle = sinf(3.1415927f * b);
    const float down = 1 - b, r = 0.152f + 0.255f * powf(down, 1.5f) * (0.80f + 0.30f * ridge) +
        0.060f * (ridge - 0.55f) * (0.4f + middle);
    out[0] = f->x + r * cosf(turn);
    out[1] = 0.128f * b - 0.012f * down + 0.018f * middle * ridge + 0.010f * b * sinf(5 * turn) - DM2_SCENE_GROUND;
    out[2] = f->z + r * sinf(turn);
}

static void gate_small_thing(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    static const Dm2Paint white = { {1.75f, 1.75f, 1.70f}, 0 };
    static const Dm2Paint petal = { {1.9f, 1.5f, 0.15f}, 3 };
    static const float stone[][2] = { {0.150f, -0.02f}, {0.163f, 0.03f}, {0.150f, 0.08f}, {0.115f, 0.12f},
                                      {0.060f, 0.142f}, {0, 0.148f} };
    static const float cone[][2] = { {0.33f, -0.01f}, {0.235f, 0.030f}, {0.175f, 0.080f}, {0.147f, 0.118f},
                                     {0.135f, 0.120f}, {0.120f, 0.05f} };
    static const Dm2Paint soot = { {0.34f, 0.15f, 0.035f}, 0 };
    static const float embers[][2] = { {0.140f, 0.090f}, {0.120f, 0.128f}, {0.07f, 0.142f}, {0, 0.146f} };
    if (f->type == 1) {
        add_turned(frame, f->x, f->z + 0.12f, -DM2_SCENE_GROUND, stone, SDL_arraysize(stone), 32, 3, &white, 0);
    } else if (f->type == 8) {
        /* The burning mound. Its fire flickers. */
        const float heat = f->heading == 1 ? 1.0f : 0.75f;
        const Dm2Paint glow = { {1.0f * heat, 0.05f * heat, 0.01f}, 2 };
        add_turned(frame, f->x, f->z, -DM2_SCENE_GROUND, cone, SDL_arraysize(cone), 44, 3, &soot, 0);
        add_turned(frame, f->x, f->z, -DM2_SCENE_GROUND, embers, 4, 24, 3, &glow, 0);
        add_patch(mound_point, f, 132, 10, 3, (float[3]){ f->x, -0.1f - DM2_SCENE_GROUND, f->z },
                  (float[2]){ 1.6f, 0.3f }, NULL, 0);
    } else {
        for (int i = 0; i < 9; ++i) {
            const float a = 0.698f * (float)i, r = 9 + 3 * sinf(2.0f * (float)i), tall = 15 + 8 * fabsf(sinf(1.3f * (float)i));
            const float x = 112 + r * cosf(a), out = r * sinf(a) - 8;
            wall_petal(f, (const float[3][3]){ {112, 110, -8}, {112 + 0.7f * r * cosf(a), 104, 0.7f * r * sinf(a) - 8},
                       {112 + 1.6f * r * cosf(a), 107, 1.6f * r * sinf(a) - 8} }, 2.4f, &s_paintLeaf);
            if (i % 3) continue;
            wall_bar(f, 112, 110, -8, x, 110 - tall, out, 0.6f, 0.4f, 3, &s_paintLeaf);
            wall_ball(f, x, 109 - tall, out, 2.0f, 1.8f, 2.0f, &petal);
        }
    }
}

static void add_gateway(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    s_standRight[0] = 1;
    s_standRight[1] = 0;
    s_standOut[0] = 0;
    s_standOut[1] = -1;
    switch (f->type) {
    case 2: case 6: gate_cave(frame, f); break;
    case 14: case 15: gate_boulders(frame, f); break;
    case 23: gate_beasts(frame, f); break;
    case 26: case 27: case 28: gate_arch(f); break;
    case 29: case 32: case 50: gate_trees(frame, f); break;
    case 31: gate_square(f); break;
    case 54: case 55: gate_carved(frame, f); break;
    case 62: gate_altar(f); break;
    case 5: case 58: gate_brush(frame, f); break;
    default: gate_small_thing(frame, f); break;
    }
}
