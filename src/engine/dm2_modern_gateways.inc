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

/* The mouth of a cave is a rope of rock along its rim, with folds that run the
 * way the rock has flowed. a goes round the rope and b along it. */
typedef struct Dm2Mouth {
    const DM2_ModernFixture *f;
    const Dm2Frame *frame;
} Dm2Mouth;

static void mouth_point(const void *shape, float a, float b, float out[3])
{
    /* The middle line in x and y and how wide and deep the rock is. */
    static const float rim[][4] = { {30, 116, 18, 22}, {31, 98, 16, 20}, {33, 74, 14, 17}, {37, 48, 12, 14}, {42, 25, 15, 17},
        {62, 5, 18, 21}, {90, -3, 14, 24}, {124, -3, 14, 25}, {156, 4, 16, 21}, {180, 22, 15, 16}, {187, 48, 13, 15},
        {192, 74, 15, 18}, {194, 98, 18, 21}, {195, 116, 20, 23} };
    enum { LAST = 13 };
    const Dm2Mouth *s = shape;
    const Dm2Frame *f = s->frame;
    const float t = b * (LAST - 0.001f), u = t - floorf(t), turn = 6.2831853f * a;
    const int i = (int)t, before = i ? i - 1 : 0, after = i + 2 > LAST ? LAST : i + 2;
    float p[4], way[2], map[3], at[3], bend, grow, length;
    for (int k = 0; k < 4; ++k) {
        const float *const r[4] = { rim[before], rim[i], rim[i + 1], rim[after] };
        p[k] = 0.5f * (2 * r[1][k] + (r[2][k] - r[0][k]) * u +
                       (2 * r[0][k] - 5 * r[1][k] + 4 * r[2][k] - r[3][k]) * u * u +
                       (3 * r[1][k] - r[0][k] - 3 * r[2][k] + r[3][k]) * u * u * u);
    }
    way[0] = rim[i + 1][0] - rim[i][0];
    way[1] = rim[i + 1][1] - rim[i][1];
    if (u < 0.5f && i) {
        way[0] = (0.5f + u) * way[0] + (0.5f - u) * (rim[i][0] - rim[i - 1][0]);
        way[1] = (0.5f + u) * way[1] + (0.5f - u) * (rim[i][1] - rim[i - 1][1]);
    } else if (u >= 0.5f && i + 2 <= LAST) {
        way[0] = (1.5f - u) * way[0] + (u - 0.5f) * (rim[i + 2][0] - rim[i + 1][0]);
        way[1] = (1.5f - u) * way[1] + (u - 0.5f) * (rim[i + 2][1] - rim[i + 1][1]);
    }
    length = sqrtf(way[0] * way[0] + way[1] * way[1]);
    wall_at(s->f, p[0] - way[1] / length * p[2] * cosf(turn), p[1] + way[0] / length * p[2] * cosf(turn),
            p[3] * sinf(turn), at);
    map[0] = f->x + at[0] * f->right[0] + at[2] * f->ahead[0];
    map[1] = at[1];
    map[2] = f->y + at[0] * f->right[1] + at[2] * f->ahead[1];
    /* Folds, then lumps. */
    bend = turn + 1.3f * noise3(map, 2.6f, 2.6f, 171);
    grow = 1 + 0.70f * noise3((float[3]){ 1.5f * cosf(bend), 0.35f * t, 1.5f * sinf(bend) }, 1.9f, 1.5f, 172) +
        0.50f * noise3(map, 2.6f, 2.6f, 173) + 0.22f * noise3(map, 6.5f, 4.0f, 174) + 0.08f * noise3(map, 15.0f, 11.0f, 175);
    wall_at(s->f, p[0] - way[1] / length * p[2] * cosf(turn) * grow, p[1] + way[0] / length * p[2] * cosf(turn) * grow,
            p[3] * sinf(turn) * grow, out);
}

/* 6 and 2. */
static void gate_cave(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    /* In a cave it is the rock of the walls. */
    static const Dm2Paint orange = { {1.42f, 0.70f, 0.13f}, 0 };
    static const Dm2Paint brown = { {1.15f, 0.48f, 0.15f}, 0 }, black = { {0.20f, 0.20f, 0.21f}, 0 };
    const int old = s_dm2gl.sixteen && f->type != 2;
    const Dm2Paint *paint = f->type == 2 ? NULL : old ? &brown : &orange;
    const Dm2Mouth mouth = { f, frame };
    float middle[3];
    const int first = s_dm2gl.count;
    wall_at(f, 112, 60, 0, middle);
    /* A rope has no inside that one point could stand for. All its normals turn
     * like those of its first ring. */
    add_patch(mouth_point, &mouth, 56, 150, 3, NULL, (float[2]){ 1, 4 }, paint, 0);
    if (s_dm2gl.count > first) {
        const int ring = 56 * 6;
        float core[3] = { 0, 0, 0 }, away = 0;
        for (int n = 0; n < ring; ++n)
            for (int k = 0; k < 3; ++k) core[k] += s_dm2gl.vertices[first + n].at[k] / ring;
        for (int n = 0; n < ring; ++n) {
            const Dm2Vertex *v = &s_dm2gl.vertices[first + n];
            for (int k = 0; k < 3; ++k) away += v->normal[k] * (v->at[k] - core[k]);
        }
        for (int n = first; away < 0 && n < s_dm2gl.count; ++n)
            for (int k = 0; k < 3; ++k) s_dm2gl.vertices[n].normal[k] *= -1;
    }
    lay_around(f, first, middle, 0);
    {
        /* A slab leans out over it. */
        const Dm2Block slab = { f, frame, 114, 0, 10, 92, 15, 29, 0.05f, 0.45f, 3.0f, 9 };
        stand_stone(f, &slab, old ? &black : paint);
    }
    /* No sky shows between the rim and the dark of the cave. */
    if (f->type == 6) stand_block(frame, f, 112, 14, -12, 66, 15, 12, 0, 0.25f, paint);
    for (int i = 0; i < 9; ++i) {
        /* Stones hang from the roof and lie at the foot. */
        const float x = 62.0f + 12.5f * (float)i, tall = 5 + 6 * fabsf(sinf(2.7f * (float)i));
        wall_bar(f, x, 7, 4 * sinf(5.0f * (float)i), x + 1, 13 + tall, 4 * sinf(5.0f * (float)i), 3.8f, 0.4f, 3,
                 paint);
        if (f->type == 2 && (i < 3 || i > 5))
            wall_bar(f, x - (i < 3 ? 8.0f : -8.0f), 114, 7 * cosf(5.0f * (float)i), x - (i < 3 ? 8.5f : -8.5f),
                     104 - 1.3f * tall, 7 * cosf(5.0f * (float)i), 6.5f, 0.4f, 3, paint);
        else if (i < 3 || i > 5)
            stand_block(frame, f, x - (i < 3 ? 6.0f : -6.0f), 110, 8 * sinf(3.0f * (float)i), 7, 4, 7, 0, 0.25f,
                        paint);
    }
}

/* A field stone, rounder than a block. */
static void gate_cobble(const Dm2Frame *frame, const DM2_ModernFixture *f, float x, float y, float out,
                        float wide, float tall, float deep, const Dm2Paint *paint)
{
    const Dm2Block stone = { f, frame, x, y, out, wide, tall, deep,
        0.16f * (hash3((int)x, (int)y, 3, 158) - 0.5f), 0.30f, 2.7f, 0 };
    stand_stone(f, &stone, paint);
}

/* 14 is a gate of boulders and 15 has a beam of wood across them. */
static void gate_boulders(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    static const Dm2Paint tones[3] = { { {1.02f, 1.02f, 0.88f}, 0 }, { {0.84f, 0.85f, 0.76f}, 0 },
        { {0.70f, 0.74f, 0.60f}, 0 } };
    static const Dm2Paint earth = { {0.20f, 0.13f, 0.07f}, 0 };
    const int wood = f->type == 15;
    static const Dm2Paint damp[3] = { { {0.62f, 0.66f, 0.68f}, 0 }, { {0.50f, 0.54f, 0.55f}, 0 },
        { {0.42f, 0.47f, 0.44f}, 0 } };
    const Dm2Paint *stone = f->type == 15 ? damp : tones;
    const float left = wood ? 42 : 30, right = wood ? 70 : 68, top = wood ? 26 : 14;
    for (int side = 0; side < 2; ++side) {
        float y = 113;
        /* Earth and roots fill the joints. */
        stand_box(f, side ? 224 - right + 3 : left + 3, top, -11, side ? 224 - left - 3 : right - 3, 112, 11, 3, &earth);
        for (int row = 0; y > top - 4; ++row) {
            /* Large stones carry smaller ones. */
            const float tall = (8 + 6 * hash3(row, side, f->type, 151)) * (1.15f - 0.003f * (112 - y));
            const int count = 2 + (hash3(row, side, f->type, 152) < 0.45f) - (tall > 13);
            float a = left - 2 * hash3(row, side, 9, 154);
            for (int k = 0; k < count; ++k) {
                const float wide = (right + 4 * hash3(row, side, 8, 155) - a) / (float)(count - k) *
                    (k + 1 < count ? 0.75f + 0.5f * hash3(row, side, k, 153) : 1.0f);
                const float x = a + 0.5f * wide, out = 6 * (hash3(row, side, k, 156) - 0.5f);
                gate_cobble(frame, f, side ? 224 - x : x, y - 0.5f * tall + 2 * (hash3(row, side, k, 159) - 0.5f),
                            out, 0.60f * wide, 0.66f * tall, 15 + 4 * hash3(row, side, k, 157),
                            &stone[(int)(2.99f * hash3(row, side, k, 160))]);
                a += wide;
            }
            y -= tall;
        }
    }
    /* Red beams in the editions with sixteen colors. */
    static const Dm2Paint red = { {0.62f, 0.125f, 0.03f}, 0 };
    const Dm2Paint *beam = s_dm2gl.sixteen ? &red : &s_paintOak;
    if (wood) stand_box(f, 43, 13, -15, 181, 24, 15, 4, beam);
    for (int i = 0; i < 2; ++i) {
        const float s = i ? 1.0f : -1.0f;
        for (int k = -1; k < 2; k += 2)
            wall_bar(f, 112 + 50 * s, wood ? 40 : 36, 8.0f * (float)k, 112 + 34 * s, wood ? 23 : 15, 8.0f * (float)k,
                     3.4f, 3.4f, 4, beam);
    }
    if (!wood) {
        gate_cobble(frame, f, 52, 1, 2, 32, 15, 24, &tones[0]);
        gate_cobble(frame, f, 114, -2, 0, 42, 14, 22, &tones[1]);
        gate_cobble(frame, f, 176, 1, 3, 33, 16, 24, &tones[0]);
        for (int i = 0; i < 11; ++i)
            /* The threshold. */
            gate_cobble(frame, f, 72 + 8 * (float)i, 109 + 2 * hash3(i, 1, 14, 161), 5 * (hash3(i, 2, 14, 161) - 0.5f),
                        5 + 2 * hash3(i, 3, 14, 161), 3.4f, 8, &tones[i % 3]);
    }
    const int ivy = s_dm2gl.count;
    for (int i = 0; i < (wood ? 20 : 14); ++i) {
        /* Ivy. */
        const float s = i & 1 ? 1.0f : -1.0f;
        const float x = 112 + s * (40 + 24 * fabsf(sinf(1.9f * (float)i)));
        gate_leaves(frame, f, i, x, 20 + (wood ? 4.3f : 6.2f) * (float)i, 17, 6, 26);
    }
    /* Seen from indoors it is as green as outside. */
    if (wood) lighten_leaves(ivy, 1.1f, 0);
}

/* 26, 27 and 28 are arches of dressed stone, with joints between the blocks. */
static void gate_arch(const DM2_ModernFixture *f)
{
    static const Dm2Paint pale = { {1.42f, 1.32f, 0.98f}, 0 };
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

/* Curls of gold along the frame: rings that hang in a winding line. */
static void gate_curls(const DM2_ModernFixture *f, float x0, float y0, float x1, float y1, int turns)
{
    static const Dm2Paint gold = { {1.99f, 1.90f, 1.10f}, 3 }, gray = { {1.25f, 1.24f, 1.16f}, 3 };
    static const Dm2Paint white = { {1.7f, 1.7f, 1.65f}, 3 };
    const float dx = x1 - x0, dy = y1 - y0, size = hypotf(dx, dy);
    enum { STEPS = 12 };
    for (int side = 0; side < 2; ++side) {
        float px = 0, py = 0;
        for (int i = 0; i <= STEPS * turns; ++i) {
            /* A line that goes back on itself makes the loops. */
            const float turn = 6.2831853f * (float)i / STEPS, t = (float)i / (float)(STEPS * turns) + 0.55f / (float)turns * sinf(turn);
            const float wave = 2.9f * cosf(turn);
            const float x = x0 + dx * t - dy / size * wave, y = y0 + dy * t + dx / size * wave;
            if (i) wall_bar(f, side ? 224 - px : px, py, 13.4f, side ? 224 - x : x, y, 13.4f, 0.75f, 0.75f, 3, s_dm2gl.sixteen ? &white : f->type == 54 ? &gold : &gray);
            px = x;
            py = y;
        }
    }
}

/* 54 and 55: the carved frame of a stronghold. */
static void gate_carved(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    static const Dm2Paint light = { {1.20f, 1.21f, 1.15f}, 3 }, dull = { {0.34f, 0.34f, 0.33f}, 3 }, dark = { {0.13f, 0.13f, 0.14f}, 3 }, edge = { {0.16f, 0.16f, 0.17f}, 3 };
    static const Dm2Paint panel = { {1.30f, 1.32f, 1.36f}, 3 }, sunk = { {0.42f, 0.43f, 0.46f}, 3 };
    static const float leg[4][2] = { {40, 26}, {49, 30}, {49, 111}, {40, 111} };
    static const float slope[4][2] = { {40, 26}, {60, 2}, {69, 11}, {49, 31} };
    static const float reveal[4][2] = { {49, 30}, {54, 33}, {54, 111}, {49, 111} };
    static const float bevel[4][2] = { {49, 30}, {68, 11}, {73, 15}, {54, 33} };
    const int outside = f->type == 54;
    const Dm2Paint *stone = s_dm2gl.sixteen ? &dark : outside ? &light : &dull;
    gate_pair(f, leg, 4, -13, 13, stone);
    gate_pair(f, slope, 4, -13, 13, stone);
    gate_pair(f, reveal, 4, -13, 9, &edge);
    gate_pair(f, bevel, 4, -13, 9, &edge);
    gate_curls(f, 44.6f, 107, 44.6f, 33, 9);
    gate_curls(f, 46, 27, 63.5f, 7.5f, 3);
    stand_box(f, 62, outside ? -20 : 4, -13, 162, outside ? 14 : 17, 12, 3, outside ? &edge : stone);
    if (!outside) return;
    stand_box(f, 67, 14, -13, 157, 17, 9, 3, &edge);
    {
        /* A bolt, a round shield and a leaf in relief on a pale panel. */
        static const float board[4][2] = { {71, -18}, {153, -18}, {158, 13}, {66, 13} };
        static const float bolt[6][2] = { {75, -9}, {85, 2}, {85, -5}, {94, 10}, {83, 3}, {83, 8} };
        static const float leaf[6][2] = { {130, 7}, {135, -3}, {143, -8}, {150, -5}, {146, 5}, {138, 9} };
        wall_plate(f, board, 4, 11, 14, 1.2f, 3, 0, &panel);
        wall_plate(f, bolt, 6, 13, 16, 0.6f, 3, 0, &sunk);
        wall_ring(f, 112, 0, 14.3f, 10.5f, 10.5f, 1.5f, &sunk);
        wall_ball(f, 112, 0, 13, 8.5f, 8.5f, 3.5f, stone);
        wall_bar(f, 112, -9, 16, 112, 9, 16, 0.9f, 0.9f, 3, &sunk);
        wall_plate(f, leaf, 6, 13, 16, 0.9f, 3, 0, &sunk);
        wall_bar(f, 131, 7, 16, 148, -4, 16, 0.6f, 0.6f, 3, &panel);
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

/* A scanned body that is part of a gate. */
static int gate_body(const DM2_ModernFixture *f, int model, float x, float foot, float out, float turn,
                     float size, const float tint[3])
{
    DM2_ModernBody *body = &s_dm2gl.masks[s_dm2gl.mask_count];
    float at[3];
    if (s_dm2gl.mask_count >= DM2_MASKS) return 0;
    wall_at(f, x, foot, out, at);
    *body = (DM2_ModernBody){ .model = model, .x = at[0], .y = at[1], .z = at[2],
        .turn = turn, .size = size, .tint = { tint[0], tint[1], tint[2] } };
    if (!dm2_modern_body_known(body)) return 0;
    ++s_dm2gl.mask_count;
    return 1;
}

/* The skin of a wing between its shoulder and a bent rim with three claws. */
typedef struct GateWing { const DM2_ModernFixture *f; float s, out, skin; } GateWing;

static void wing_rim(float t, float to[2])
{
    static const float rim[][2] = { {63, 12}, {61, 0}, {56, -10}, {48, -15}, {40, -12}, {34, -4}, {30, 8}, {29, 22}, {31, 36}, {36, 50} };
    enum { LAST = (int)SDL_arraysize(rim) - 1 };
    const float at = t * (float)LAST;
    int i = (int)at;
    if (i >= LAST) i = LAST - 1;
    for (int k = 0; k < 2; ++k) to[k] = rim[i][k] + (rim[i + 1][k] - rim[i][k]) * (at - (float)i);
}

static void wing_point(const void *shape, float a, float b, float to[3])
{
    const GateWing *w = shape;
    const float rib = fabsf(sinf(4.0f * 3.1415927f * a));
    float rim[2], x, y;
    wing_rim(a, rim);
    x = 50 + (rim[0] - 50) * b;
    y = 42 + (rim[1] - 42) * b;
    /* The skin hangs back between the fingers. */
    wall_at(w->f, 112 + (89 - x) * w->s, y, w->out - 7.0f * b * (1.3f - b) + w->skin - 3.2f * rib * b, to);
}

/* 23: two winged beasts of stone crouch on twisted pillars below a vine. */
static void gate_beasts(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    static const Dm2Paint stone = { {0.92f, 0.94f, 0.90f}, 0 }, dark = { {0.62f, 0.64f, 0.62f}, 0 }, skin = { {1.25f, 1.28f, 1.22f}, 3 };
    static const Dm2Paint vine = { {0.95f, 0.62f, 0.25f}, 0 };
    static const float tint[3] = { 1.9f, 2.35f, 2.25f };
    float stem[8][4];
    for (int side = 0; side < 2; ++side) {
        const float s = side ? 1.0f : -1.0f;
        float rim[11][4];
    /* The hedges cover what is further out. */
#define AT(x) (112 + (89 - (x)) * s)
        wall_box(f, side ? AT(62) : AT(34), 104, side ? AT(34) : AT(62), 114, 14, &stone);
        stand_block(frame, f, AT(48), 104, 0, 15, 5, 15, 0, 0.05f, &stone);
        for (int i = 0; i < 4; ++i)
            stand_block(frame, f, AT(48 + 1.5f * (i & 1 ? 1.0f : -1.0f)), 95 - 9.0f * (float)i, 0, 11.5f + 0.9f * (float)(i % 3), 6, 12, 0, 0.16f, i & 1 ? &dark : &stone);
        for (int i = 0; i < 9; ++i) {
            /* A tail winds about the pillar. */
            const float a = 1.05f * (float)i, c = a + 1.05f;
            wall_bar(f, AT(48 + 13 * cosf(a)), 64 + 4.2f * (float)i, 13 * sinf(a), AT(48 + 13 * cosf(c)),
                     68.2f + 4.2f * (float)i, 13 * sinf(c), 3.4f - 0.26f * (float)i, 3.1f - 0.26f * (float)i, 3, &stone);
        }
        stand_block(frame, f, AT(48), 65, 0, 16, 5, 16, 0, 0.10f, &stone);
        (void)gate_body(f, 211, AT(50), 61, 3, atan2f(s_standOut[0], s_standOut[1]) + 0.8f * s, 42, tint);
        for (int layer = 0; layer < 2; ++layer) {
            const GateWing wing = { f, s, -6, layer ? -1.2f : 0.0f };
            float in[3];
            wall_at(f, AT(40), 25, layer ? 60.0f : -80.0f, in);
            add_patch(wing_point, &wing, 48, 12, 3, in, (float[2]){ 0.5f, 0.4f }, &skin, 0);
        }
        for (int i = 0; i < 11; ++i) {
            float at[2];
            wing_rim(0.1f * (float)i, at);
            rim[i][0] = AT(at[0]);
            rim[i][1] = at[1];
            rim[i][2] = -8;
            rim[i][3] = 2.3f - 0.13f * (float)i;
        }
        wall_limb(f, (const float (*)[4])rim, 11, &stone);
        for (int i = 1; i < 4; ++i) {
            float at[2];
            wing_rim(0.25f * (float)i, at);
            wall_bar(f, AT(50), 42, -5, AT(at[0]), at[1], -8, 1.7f, 1.1f, 3, &stone);
            wall_bar(f, AT(at[0]), at[1], -8, AT(at[0] - 3.5f), at[1] + (i < 2 ? -4.5f : 1.0f), -8, 1.2f, 0.2f, 3, &stone);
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
static void gate_trees(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    const Dm2Paint bark = s_dm2gl.sixteen ? (Dm2Paint){ {1.15f, 0.52f, 0.21f}, 0 } : (Dm2Paint){ {0.50f, 0.31f, 0.17f}, 0 };
    /* The mesh shader makes what is far away brighter with sixteen colors. */
    const float away = fminf(1.0f, fmaxf(0.0f, (f->z + DM2_SCENE_EYE - 1.4f) / 2.2f)), old = 1.0f - 0.55f * away;
    const float tint[3] = { s_dm2gl.sixteen ? 2.0f * old : 0.84f, s_dm2gl.sixteen ? 1.15f * old : 0.80f,
                            s_dm2gl.sixteen ? 0.62f * old : 0.60f };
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
        const int oak = gate_body(f, 213, 112 + 66 * s, STAND_FLOOR + 1.0f, -4, side ? 2.6f : 0.45f, 118, tint);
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
    const int leaves = s_dm2gl.count;
    for (int i = 0; i < (int)SDL_arraysize(crown); ++i)
        gate_leaves(frame, f, i, crown[i][0], crown[i][1], 5 * sinf(2.2f * (float)i), crown[i][2],
                    f->z < 1.3f ? 330 : f->z < 2.4f ? 190 : 100);
    if (s_dm2gl.sixteen) lighten_leaves(leaves, 1.7f, 0);
}

/* 62: the altar with the sign of water. It fills its square. */
static void gate_altar(const DM2_ModernFixture *f)
{
    static const Dm2Paint stone = { {0.58f, 0.68f, 0.78f}, 0 }, marble = { {0.20f, 0.36f, 0.20f}, 0 };
    const Dm2Paint *front_ = s_dm2gl.sixteen ? &marble : &stone;
    static const Dm2Paint yellow = { {1.9f, 1.55f, 0.05f}, 3 };
    static const float front[][2] = { {43, 75}, {181, 75}, {120, 110}, {104, 110} };
    wall_plate(f, front, 4, -96, 36, 1.0f, 3, 0, front_);
    stand_box(f, 43, 70, -98, 181, 75.5f, 38, 3, &stone);
    /* Old blood on the slab: middle across and out, half width and half depth. */
    static const Dm2Paint dry = { {0.46f, 0.17f, 0.11f}, 0 }, red = { {0.55f, 0.11f, 0.03f}, 0 };
    static const float stains[][4] = { {90, -26, 24, 9}, {114, -42, 19, 7}, {74, -48, 12, 5}, {134, -14, 11, 5},
                                       {106, -4, 9, 3.5f}, {146, -38, 9, 3} };
    for (int i = 0; i < (int)SDL_arraysize(stains); ++i)
        for (int k = 0; k < 18; k += 2) {
            float at[4][3] = { {stains[i][0], 69.7f, stains[i][1]} };
            const float in[3] = { stains[i][0], 74, stains[i][1] };
            for (int j = 0; j < 3; ++j) {
                const float a = 6.2831853f * (float)((k + j) % 18) / 18.0f;
                const float r = 1 + 0.22f * sinf(3 * a + (float)i) + 0.16f * sinf(5 * a + 2.1f * (float)i);
                at[j + 1][0] = stains[i][0] + stains[i][2] * r * cosf(a);
                at[j + 1][1] = 69.7f;
                at[j + 1][2] = stains[i][1] + stains[i][3] * r * sinf(a);
            }
            wall_sheet(f, at, in, 3, s_dm2gl.sixteen ? &red : &dry);
        }
    wall_boss(f, 112, 89, 15, 15, (const float[4][2]){ {1, 35}, {1, 38}, {0.9f, 39}, {0, 39} }, 4, 40, 0, front_);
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
    const int first = s_dm2gl.count;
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
        /* Clover covers all of it in the editions with sixteen colors. */
        if (s_dm2gl.sixteen ? i % 3 < 1 : leafy && i % 5 < 1) add_leaf_ball(frame, mx, my, 400 + i, mid, 0.05f, f->z < 2.0f ? 26 : 12, f->z < 2.0f ? 0.9f : 1.3f);
    }
    for (int i = first; i < s_dm2gl.count; ++i)
        if (s_dm2gl.vertices[i].kind > 4.5f) s_dm2gl.vertices[i].corners[3] = -1;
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

/* The crust on the fire in the mound: 1 is glowing and 0 is dark. */
static float ember_heat(const Dm2Frame *frame, const DM2_ModernFixture *f, const float at[3])
{
    const float x = at[0] - f->x, z = at[2] - f->z;
    const float map[3] = { x * frame->right[0] + z * frame->ahead[0], 0.3f * (float)f->heading,
                           x * frame->right[1] + z * frame->ahead[1] };
    const float crack = 1 - 2.6f * fabsf(noise3(map, 17.0f, 1.0f, 181) + 0.4f * noise3(map, 41.0f, 1.0f, 182));
    return fminf(1.0f, fmaxf(0.0f, crack + 0.30f - 9.0f * (x * x + z * z)));
}

typedef struct Dm2Ember {
    const DM2_ModernFixture *f;
    const Dm2Frame *frame;
} Dm2Ember;

static void ember_point(const void *shape, float a, float b, float out[3])
{
    const Dm2Ember *s = shape;
    const float r = 0.145f * (1 - b);
    out[0] = s->f->x + r * cosf(6.2831853f * a);
    out[2] = s->f->z + r * sinf(6.2831853f * a);
    out[1] = 0.126f - 0.9f * r * r - DM2_SCENE_GROUND;
    out[1] += 0.014f * (1 - ember_heat(s->frame, s->f, out));
}

static void gate_small_thing(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    static const Dm2Paint white = { {1.75f, 1.75f, 1.70f}, 0 };
    static const Dm2Paint petal = { {1.99f, 1.5f, 0.15f}, 3 }, leaf = { {0.16f, 0.62f, 0.20f}, 3 };
    static const float stone[][2] = { {0.150f, -0.02f}, {0.163f, 0.03f}, {0.150f, 0.08f}, {0.115f, 0.12f},
                                      {0.060f, 0.142f}, {0, 0.148f} };
    static const float cone[][2] = { {0.33f, -0.01f}, {0.235f, 0.030f}, {0.175f, 0.080f}, {0.147f, 0.118f},
                                     {0.135f, 0.120f}, {0.120f, 0.05f} };
    static const Dm2Paint soot = { {0.34f, 0.15f, 0.035f}, 0 };
    if (f->type == 1) {
        add_turned(frame, f->x, f->z + 0.12f, -DM2_SCENE_GROUND, stone, SDL_arraysize(stone), 32, 3, &white, 0);
    } else if (f->type == 8) {
        /* The burning mound. Its fire flickers. */
        const float heat = f->heading == 1 ? 1.0f : 0.75f;
        const Dm2Paint glow = { {1.0f * heat, 0.05f * heat, 0.01f}, 2 };
        add_turned(frame, f->x, f->z, -DM2_SCENE_GROUND, cone, SDL_arraysize(cone), 44, 3, &soot, 0);
        {
            const Dm2Ember fire = { f, frame };
            const int first = s_dm2gl.count;
            add_patch(ember_point, &fire, 72, 20, 3, (float[3]){ f->x, -DM2_SCENE_GROUND, f->z },
                      (float[2]){ 1, 0.2f }, &glow, 0);
            for (int n = first; n < s_dm2gl.count; ++n) {
                Dm2Vertex *v = &s_dm2gl.vertices[n];
                const float hot = ember_heat(frame, f, v->at);
                v->paint[0] = (uint8_t)(127 * heat * fminf(1.5f, 0.10f + 1.9f * hot));
                v->paint[1] = (uint8_t)(127 * heat * 0.75f * hot * hot * hot);
                v->paint[2] = (uint8_t)(127 * heat * 0.14f * hot * hot * hot * hot);
            }
        }
        add_patch(mound_point, f, 132, 10, 3, (float[3]){ f->x, -0.1f - DM2_SCENE_GROUND, f->z },
                  (float[2]){ 1.6f, 0.3f }, NULL, 0);
    } else {
        for (int i = 0; i < 9; ++i) {
            const float a = 0.698f * (float)i, r = 9 + 3 * sinf(2.0f * (float)i), tall = 15 + 8 * fabsf(sinf(1.3f * (float)i));
            const float x = 112 + r * cosf(a), out = r * sinf(a) - 8;
            wall_petal(f, (const float[3][3]){ {112, 110, -8}, {112 + 0.7f * r * cosf(a), 104, 0.7f * r * sinf(a) - 8},
                       {112 + 1.6f * r * cosf(a), 107, 1.6f * r * sinf(a) - 8} }, 2.4f, &leaf);
            if (i % 3 == 1) continue;
            wall_bar(f, 112, 110, -8, x, 110 - tall, out, 0.6f, 0.4f, 3, &leaf);
            wall_ball(f, x, 109 - tall, out, 2.3f, 1.7f, 2.3f, &petal);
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
