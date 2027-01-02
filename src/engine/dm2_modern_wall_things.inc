/* Part of dm2_modern_wall_fixtures.inc: machines, stones, statues, plates,
 * plants and other single things on a wall. Places are given as there. */

static Dm2Paint s_paintGold = { {1.70f, 0.85f, 0.09f}, 1 };
static const Dm2Paint s_paintRed = { {1.25f, 0.05f, 0.04f}, 3 };
static const Dm2Paint s_paintRedPlate = { {1.05f, 0.09f, 0.07f}, 1 };
static const Dm2Paint s_paintBone = { {1.75f, 1.62f, 1.28f}, 3 };
static const Dm2Paint s_paintWhite = { {2.0f, 2.0f, 1.95f}, 3 };
static const Dm2Paint s_paintBlack = { {0.10f, 0.10f, 0.11f}, 1 };
static const Dm2Paint s_paintMachine = { {0.72f, 0.76f, 0.83f}, 1 };
static const Dm2Paint s_paintCarved = { {1.02f, 1.05f, 1.00f}, 3 };
static const Dm2Paint s_paintLeaf = { {0.10f, 0.62f, 0.16f}, 3 };
static const Dm2Paint s_paintRope = { {1.35f, 0.62f, 0.18f}, 0 };

/* Wood, rust and bronze are red and gold is yellow in the sixteen colors of
 * the Amiga and FM Towns editions. */
static void choose_paints(int sixteen)
{
    static Dm2Paint *const paints[5] = { &s_paintOak, &s_paintRust, &s_paintBronze, &s_paintBrass, &s_paintGold };
    static const float colors[2][5][3] = {
        { {0.68f, 0.36f, 0.13f}, {0.95f, 0.38f, 0.08f}, {2.0f, 1.05f, 0.36f}, {1.55f, 0.90f, 0.22f}, {1.70f, 0.85f, 0.09f} },
        { {0.52f, 0.130f, 0.035f}, {0.80f, 0.17f, 0.035f}, {1.05f, 0.26f, 0.06f}, {1.8f, 1.45f, 0.10f}, {1.8f, 1.5f, 0.06f} } };
    for (int i = 0; i < 5; ++i) memcpy(paints[i]->color, colors[sixteen != 0][i], sizeof(paints[i]->color));
}
/* These shine by themselves. */
static const Dm2Paint s_glowRed = { {1.0f, 0.04f, 0.02f}, 2 };
static const Dm2Paint s_glowGreen = { {0.10f, 1.6f, 0.12f}, 2 };

/* A flat piece between four corners of x, y and distance from the wall. */
typedef struct Dm2Sheet { const DM2_ModernFixture *f; const float (*at)[3]; } Dm2Sheet;

static void sheet_point(const void *shape, float a, float b, float out[3])
{
    const Dm2Sheet *s = shape;
    float p[3];
    for (int k = 0; k < 3; ++k)
        p[k] = (s->at[0][k] * (1 - a) + s->at[1][k] * a) * (1 - b) +
            (s->at[3][k] * (1 - a) + s->at[2][k] * a) * b;
    wall_at(s->f, p[0], p[1], p[2], out);
}

static void wall_sheet(const DM2_ModernFixture *f, const float at[4][3], const float inside[3],
                       int kind, const Dm2Paint *paint)
{
    const Dm2Sheet sheet = { f, at };
    float in[3], wide = 0, tall = 0;
    for (int k = 0; k < 3; ++k) {
        wide += (at[1][k] - at[0][k]) * (at[1][k] - at[0][k]);
        tall += (at[3][k] - at[0][k]) * (at[3][k] - at[0][k]);
    }
    wall_at(f, inside[0], inside[1], inside[2], in);
    add_patch(sheet_point, &sheet, 2, 2, kind, in,
              (float[2]){ sqrtf(wide) / wall_unit(f), sqrtf(tall) / wall_unit(f) }, paint, 0);
}

/* A plate cut along an outline that its middle can see all of. */
static void wall_plate(const DM2_ModernFixture *f, const float (*at)[2], int count, float from,
                       float out, float bevel, int kind, int grain, const Dm2Paint *paint)
{
    const int first = s_dm2gl.count;
    float cx = 0, cy = 0, reach = 0;
    for (int i = 0; i < count; ++i) {
        cx += at[i][0] / (float)count;
        cy += at[i][1] / (float)count;
    }
    for (int i = 0; i < count; ++i) reach += hypotf(at[i][0] - cx, at[i][1] - cy) / (float)count;
    for (int i = 0; i < count; ++i) {
        const float *p = at[i], *q = at[(i + 1) % count];
        const float in = fmaxf(0.0f, 1.0f - bevel / reach);
        const float rings[4][2] = { {1, from}, {1, out - bevel}, {in, out}, {0, out} };
        for (int r = 0; r < 3; ++r) {
            const float a = rings[r][0], b = rings[r + 1][0];
            const float sheet[4][3] = {
                { cx + (p[0] - cx) * a, cy + (p[1] - cy) * a, rings[r][1] },
                { cx + (q[0] - cx) * a, cy + (q[1] - cy) * a, rings[r][1] },
                { cx + (q[0] - cx) * b, cy + (q[1] - cy) * b, rings[r + 1][1] },
                { cx + (p[0] - cx) * b, cy + (p[1] - cy) * b, rings[r + 1][1] } };
            const int face = s_dm2gl.count;
            wall_sheet(f, sheet, (float[3]){ cx, cy, r ? -60.0f : 0.5f * (from + out) }, kind,
                       paint);
            if (r == 2) wall_face_out(f, face);
        }
    }
    wall_lay_grain(f, first, grain);
}

static void door_plate(const DM2_ModernFixture *f, float x0, float y0, float x1, float y1,
                       float from, float out, float bevel, int kind, int grain, const Dm2Paint *paint)
{
    const float at[4][2] = { {x0, y0}, {x1, y0}, {x1, y1}, {x0, y1} };
    wall_plate(f, at, 4, from, out, bevel, kind, grain, paint);
}

static void wall_board(const DM2_ModernFixture *f, float x0, float y0, float x1, float y1,
                       float out, int grain, const Dm2Paint *paint)
{
    const float at[4][2] = { {x0, y0}, {x1, y0}, {x1, y1}, {x0, y1} };
    wall_plate(f, at, 4, 0, out, 1.0f, 4, grain, paint);
}

/* A ball with three radii. */
typedef struct Dm2Ball {
    const DM2_ModernFixture *f;
    float x, y, out, wide, tall, deep;
} Dm2Ball;

static void ball_point(const void *shape, float a, float b, float to[3])
{
    const Dm2Ball *s = shape;
    const float turn = 6.2831853f * a, rise = 3.1415927f * (0.002f + 0.996f * b);
    wall_at(s->f, s->x + s->wide * sinf(rise) * cosf(turn), s->y - s->tall * cosf(rise),
            s->out + s->deep * sinf(rise) * sinf(turn), to);
}

static void wall_ball(const DM2_ModernFixture *f, float x, float y, float out, float wide,
                      float tall, float deep, const Dm2Paint *paint)
{
    const Dm2Ball ball = { f, x, y, out, wide, tall, deep };
    const int sides = wide + tall > 13 ? 26 : wide + tall > 6 ? 18 : 10;
    float middle[3];
    wall_at(f, x, y, out, middle);
    add_patch(ball_point, &ball, sides, sides / 2, 3, middle,
              (float[2]){ 6.28f * wide / wall_unit(f), 3.14f * tall / wall_unit(f) }, paint, 0);
}

static void wall_ring(const DM2_ModernFixture *f, float x, float y, float out, float wide,
                      float tall, float r, const Dm2Paint *paint)
{
    enum { PARTS = 32 };
    for (int i = 0; i < PARTS; ++i) {
        const float a = 6.2831853f * (float)i / PARTS;
        const float b = 6.2831853f * (float)(i + 1) / PARTS;
        wall_bar(f, x + wide * cosf(a), y + tall * sinf(a), out, x + wide * cosf(b),
                 y + tall * sinf(b), out, r, r, 3, paint);
    }
}

/* A limb or a stem through points of x, y, distance and radius. */
static void wall_limb(const DM2_ModernFixture *f, const float (*at)[4], int count,
                      const Dm2Paint *paint)
{
    for (int i = 0; i < count; ++i) {
        const float *p = at[i];
        wall_ball(f, p[0], p[1], p[2], p[3], p[3], p[3], paint);
        if (i + 1 < count)
            wall_bar(f, p[0], p[1], p[2], p[4], p[5], p[6], p[3], p[7], 3, paint);
    }
}

static void wall_keyhole(const DM2_ModernFixture *f, float x, float y, float size, float out)
{
    const float slot[4][2] = { {x - 0.35f * size, y}, {x + 0.35f * size, y},
                               {x + 0.75f * size, y + 2.6f * size}, {x - 0.75f * size, y + 2.6f * size} };
    const float at[2][2] = { {1, out + 0.35f}, {0, out + 0.35f} };
    wall_boss(f, x, y, size, size, at, 2, 14, 0, &s_paintDark);
    wall_plate(f, slot, 4, out, out + 0.36f, 0.05f, 3, 0, &s_paintDark);
    if (f->state) {
        /* The key is left in it, turned. */
        const float mid = y + 0.9f * size;
        wall_bar(f, x, mid, out, x, mid, out + 3.0f * size, 0.42f * size, 0.42f * size, 3, &s_paintGold);
        for (int i = 0; i < 10; ++i) {
            const float a = 0.62832f * (float)i, b = a + 0.62832f, r = 1.5f * size;
            wall_bar(f, x + 0.5f * r * cosf(a), mid + r * sinf(a), out + 4.2f * size + 0.9f * r * cosf(a),
                     x + 0.5f * r * cosf(b), mid + r * sinf(b), out + 4.2f * size + 0.9f * r * cosf(b),
                     0.36f * size, 0.36f * size, 3, &s_paintGold);
        }
    }
}

static void wall_studs(const DM2_ModernFixture *f, const float (*at)[2], int count, float r,
                       float from, const Dm2Paint *paint)
{
    for (int i = 0; i < count; ++i) wall_stud(f, at[i][0], at[i][1], r, from, paint);
}

/* A frame with a hollow inside, for screens and windows. */
static void wall_window(const DM2_ModernFixture *f, float x0, float y0, float x1, float y1,
                        float rim, float out, float in, const Dm2Paint *paint)
{
    const float half = 0.5f * fminf(x1 - x0, y1 - y0), r = 1.0f - rim / half;
    const float outer[5][2] = { {1, 0}, {1, out - 1}, {1 - 1 / half, out}, {r + 1 / half, out},
                                {r, out - 1} };
    const float inner[2][2] = { {r, out - 1}, {r, in} }, floor_[2][2] = { {r, in}, {0, in} };
    const float x = 0.5f * (x0 + x1), y = 0.5f * (y0 + y1);
    wall_boss(f, x, y, 0.5f * (x1 - x0), 0.5f * (y1 - y0), outer, 5, 16, 1, paint);
    wall_boss(f, x, y, 0.5f * (x1 - x0), 0.5f * (y1 - y0), inner, 2, 16, 1, paint);
    wall_boss(f, x, y, 0.5f * (x1 - x0), 0.5f * (y1 - y0), floor_, 2, 16, 1, &s_paintDark);
}

/* The machine of a shop: a dial, a screen, a grille and two covers that are
 * different from shop to shop. The screen shows a part of the picture. */
static void wall_old_machine(const DM2_ModernFixture *f);

static void wall_machine(const DM2_ModernFixture *f)
{
    static const Dm2Paint cream = { {1.15f, 1.05f, 0.72f}, 3 };
    static const Dm2Paint dull = { {0.30f, 0.02f, 0.02f}, 3 };
    static const Dm2Paint yellow = { {1.9f, 1.25f, 0.05f}, 0 };
    static const float inside[3] = { 111, 75, 0 };
    static const float body[8][3] = { {50, 65, 9}, {172, 65, 9}, {178, 85, 25}, {44, 85, 25},
                                      {50, 65, 0}, {172, 65, 0}, {178, 85, 0}, {44, 85, 0} };
    static const float rivets[][2] = { {55, 94}, {55, 108}, {55, 119}, {109, 94}, {109, 108},
        {109, 119}, {117, 94}, {117, 108}, {117, 119}, {168, 94}, {168, 108}, {168, 119} };
    const float face = 24.6f;
    if (s_dm2gl.sixteen) {
        wall_old_machine(f);
        return;
    }
    /* The dial. */
    const float dial[6][2] = { {1, 0}, {1, 7}, {0.94f, 9.5f}, {0.86f, 9.5f}, {0.80f, 7}, {0, 7} };
    wall_boss(f, 111.5f, 27, 20.5f, 17.5f, dial, 5, 36, 0, &s_paintMachine);
    wall_boss(f, 111.5f, 27, 20.5f, 17.5f, dial + 4, 2, 36, 0, &cream);
    for (int i = 0; i < 9; ++i) {
        const float turn = 3.1415927f * (0.10f + 0.10f * (float)i);
        wall_bar(f, 111.5f - 5 * cosf(turn), 33 - 4 * sinf(turn), 7.2f, 111.5f - 11 * cosf(turn),
                 33 - (i & 1 ? 9.5f : 11.5f) * sinf(turn), 7.2f, 0.35f, 0.45f, 3, &s_paintDark);
    }
    wall_bar(f, 112, 33, 7.8f, 102, 26, 7.8f, 0.8f, 0.25f, 3, &s_paintRed);
    wall_stud(f, 112, 33, 1.6f, 7, &s_paintSteel);
    wall_box(f, 104, 41, 119, 48, 6, &s_paintMachine);
    /* The rows of cooling ribs. */
    wall_box(f, 51, 53, 171, 65, 7, &s_paintMachine);
    for (int i = 0; i < 4; ++i)
        wall_bar(f, 54, 55 + 2.7f * (float)i, 7.2f, 168, 55 + 2.7f * (float)i, 7.2f, 0.9f, 0.9f, 3,
                 &s_paintSteel);
    /* The sloping grille and its ends. */
    wall_sheet(f, body, inside, 3, &s_paintBlack);
    wall_sheet(f, (const float[4][3]){ {50, 65, 0}, {50, 65, 9}, {44, 85, 25}, {44, 85, 0} },
               inside, 3, &s_paintBlack);
    wall_sheet(f, (const float[4][3]){ {172, 65, 0}, {172, 65, 9}, {178, 85, 25}, {178, 85, 0} },
               inside, 3, &s_paintBlack);
    wall_sheet(f, (const float[4][3]){ {50, 65, 0}, {172, 65, 0}, {172, 65, 9}, {50, 65, 9} },
               inside, 3, &s_paintBlack);
    for (int i = 0; i < 24; ++i) {
        const float x = 53.5f + 5.0f * (float)i, spread = (x - 111) * 0.075f;
        if (x > 86 && x < 135) continue;
        wall_bar(f, x, 67, 10.9f, x + spread, 82, 22.9f, 0.55f, 0.55f, 3, &s_paintMachine);
    }
    wall_box(f, 44, 84, 178, 91, 26, &s_paintBlack);
    wall_bar(f, 46, 85.5f, 25.5f, 176, 85.5f, 25.5f, 0.9f, 0.9f, 3, &s_paintMachine);
    wall_box(f, 47, 90, 175, 121, 22, &s_paintBlack);
    wall_box(f, 51.5f, 91, 111.5f, 121, face, &s_paintMachine);
    wall_box(f, 113.5f, 91, 171, 121, face, &s_paintMachine);
    wall_studs(f, rivets, SDL_arraysize(rivets), 1.2f, face, &s_paintSteel);
    /* The screen. */
    wall_window(f, 88, 46, 133, 85, 5.5f, 28, 24, &s_paintSteel);
    if (f->type == 76) {
        for (int i = 0; i < 3; ++i) {
            const float y = 99.0f + 9.0f * (float)i;
            wall_box(f, 65, y - 2.5f, 76, y + 2.5f, face + 1.5f, &s_paintSteel);
            wall_box(f, 67, y - 1, 74, y + 1, face + 1.9f, &s_paintDark);
            wall_box(f, i == 1 ? 69 : 72, y - 1, i == 1 ? 71 : 74, y + 1, face + 3, &s_paintWhite);
        }
        wall_box(f, 92, 102, 100, 114, face + 0.5f, &s_paintDark);
        wall_plate(f, (const float[4][2]){ {96, 102}, {103, 101}, {108, 108}, {99, 112} }, 4,
                   face + 3, face + 4.5f, 0.6f, 3, 0, &s_paintMachine);
        wall_bar(f, 93, 104, face, 96, 118, face + 1.5f, 0.6f, 0.6f, 3, &s_paintRed);
        wall_bar(f, 95, 110, face, 97, 116, face + 1.0f, 0.5f, 0.5f, 3, &s_paintLeaf);
        for (int i = 0; i < 4; ++i)
            wall_box(f, 122.5f + 4 * (float)i, 98, 124 + 4 * (float)i, 117, face + 0.4f,
                     &s_paintDark);
        wall_window(f, 146, 102, 159, 115, 2.5f, face + 2.5f, face + 0.5f, &s_paintSteel);
        wall_ball(f, 152.5f, 108.5f, face + 1, 4, 4, 3, &s_paintRedPlate);
    } else if (f->type == 77) {
        wall_window(f, 60, 96, 106, 115, 2, face + 1.5f, face + 0.4f, &s_paintSteel);
        wall_box(f, 63, 102, 103, 106, face + 1.6f, &s_paintOak);
        for (int i = 0; i < 7; ++i) {
            const float x = 66.0f + 5.6f * (float)i;
            wall_box(f, x - 1.2f, 102.8f, x + 1.2f, 105.2f, face + 2.6f, &s_paintWhite);
            wall_bar(f, x, 102, face + 1.6f, x + (i & 1 ? 1 : -1), 98, face + 1, 0.5f, 0.5f, 3,
                     i % 3 == 0 ? &s_paintRed : i % 3 == 1 ? &s_paintLeaf : &yellow);
            if (i % 2 == 0)
                wall_bar(f, x, 106, face + 1.6f, x + 3, 112, face + 1, 0.5f, 0.5f, 3,
                         i % 4 ? &yellow : &s_paintRed);
        }
        for (int i = 0; i < 8; ++i)
            wall_box(f, 126 + 4.6f * (float)i, 97, 127.6f + 4.6f * (float)i, 117, face + 0.4f,
                     &s_paintDark);
    } else if (f->type == 131) {
        for (int row = 0; row < 3; ++row)
            for (int i = 0; i < 6; ++i) {
                const float y = row ? 101.5f + 5.5f * (float)row : 97.0f;
                wall_box(f, 60 + 7.6f * (float)i, y - 1.6f, 66 + 7.6f * (float)i, y + 1.6f,
                         face + 1.2f, row == 0 && i > 2 && i < 5 ? &dull : &s_paintSteel);
            }
        for (int row = 0; row < 2; ++row) {
            const float y = row ? 118.0f : 102.5f;
            wall_box(f, 59, y - 2.1f, 105, y + 2.1f, face + 0.7f, &s_paintBlack);
            for (int i = 0; i < 6; ++i) {
                const float x = 60.0f + 7.6f * (float)i;
                wall_plate(f, (const float[4][2]){ {x + 2, y - 2}, {x + 6, y - 2}, {x + 3.5f, y + 2},
                           {x - 0.5f, y + 2} }, 4, face, face + 1.0f, 0.1f, 3, 0, &yellow);
            }
        }
        wall_window(f, 124, 95, 162, 118, 1.2f, face + 0.8f, face + 0.2f, &s_paintMachine);
        wall_box(f, 126, 97, 160, 116, face + 0.5f, &s_paintMachine);
    } else {
        for (int i = 0; i < 2; ++i) {
            const float x = i ? 144.0f : 82.0f;
            wall_ring(f, x, 108.5f, face, 13.5f, 12, 1.6f, &s_paintBlack);
            wall_ring(f, x, 108.5f, face + 1.5f, 12.4f, 11.1f, 0.5f, &s_paintBronze);
            wall_ball(f, x, 108.5f, face - 1, 12, 11, 7, &s_paintSteel);
            wall_box(f, x - 0.8f, 98.5f, x + 0.8f, 118.5f, face + 6.6f, &s_paintBlack);
        }
    }
}

/* The machine of the editions with sixteen colors: a plain bench with a
 * screen and a thick dial, over two green doors with rivets and scratches. */
static void wall_old_machine(const DM2_ModernFixture *f)
{
    static const Dm2Paint cream = { {0.95f, 0.92f, 0.74f}, 3 }, bench = { {0.66f, 0.66f, 0.54f}, 3 };
    static const Dm2Paint black = { {0.045f, 0.048f, 0.045f}, 3 }, door = { {0.045f, 0.095f, 0.055f}, 3 };
    static const Dm2Paint scratch = { {0.40f, 0.40f, 0.32f}, 3 }, yellow = { {1.2f, 0.95f, 0.05f}, 3 };
    static const Dm2Paint blue = { {0.03f, 0.04f, 0.45f}, 3 };
    static const float inside[3] = { 111, 75, 0 };
    static const float rim[7][2] = { {1, 0}, {1, 8}, {0.95f, 11}, {0.82f, 11.5f}, {0.74f, 9}, {0.70f, 7}, {0, 7} };
    static const float slope[4][3] = { {53, 66, 9}, {170, 66, 9}, {172, 83, 23}, {51, 83, 23} };
    const float face = 23.4f;
    wall_boss(f, 111.5f, 28, 18.5f, 17.0f, rim, 6, 40, 0, &black);
    wall_boss(f, 111.5f, 28, 18.5f, 17.0f, rim + 5, 2, 40, 0, &cream);
    for (int i = 0; i < 9; ++i) {
        const float turn = 3.1415927f * (0.10f + 0.10f * (float)i);
        wall_bar(f, 111.5f - 4.5f * cosf(turn), 32 - 4 * sinf(turn), 7.2f, 111.5f - 9 * cosf(turn),
                 32 - 10.5f * sinf(turn), 7.2f, 0.35f, 0.45f, 3, &s_paintDark);
    }
    wall_box(f, 105, 32, 108, 33.4f, 7.3f, &blue);
    wall_box(f, 112, 32, 115.5f, 33.4f, 7.3f, &yellow);
    wall_box(f, 115.5f, 32, 118, 33.4f, 7.3f, &s_paintRed);
    wall_bar(f, 113, 32, 7.8f, 101.5f, 24.5f, 7.8f, 0.7f, 0.3f, 3, &s_paintRed);
    /* The bench: an upright back, a slope and its black edges. */
    wall_box(f, 53, 53, 170, 67, 8, &scratch);
    wall_sheet(f, slope, inside, 3, &bench);
    for (int i = 0; i < 2; ++i) {
        const float x = i ? 171.5f : 51.5f, s = i ? 1.0f : -1.0f;
        wall_sheet(f, (const float[4][3]){ {x - s, 66, 0}, {x - s, 66, 9}, {x + s, 83, 23}, {x + s, 83, 0} },
                   inside, 3, &black);
        wall_bar(f, x - s, 64, 8.5f, x + 4 * s, 83, 23, 3, 3, 3, &black);
        wall_box(f, x - (i ? 1 : 4), 82, x + (i ? 4 : 1), 122, 24, &black);
    }
    wall_box(f, 47, 82, 176, 90, 26, &black);
    wall_box(f, 47, 89, 176, 122, 21, &black);
    wall_box(f, 53, 91, 111, 121, face, &door);
    wall_box(f, 112, 91, 170, 121, face, &door);
    for (int i = 0; i < 20; ++i) {
        static const float across[4] = { 56, 108.5f, 114.5f, 167 };
        wall_stud(f, across[i & 3], 94 + 6.0f * (float)(i >> 2), 0.9f, face, &bench);
    }
    /* Scratches, others on each machine. */
    for (int i = 0; i < 16; ++i) {
        const float x = 62 + 98 * hash3(i, f->type, 1, 181), y = 97 + 18 * hash3(i, f->type, 2, 181);
        const float turn = 2.6f * hash3(i >> 2, f->type, 3, 181) + 0.5f * hash3(i, f->type, 4, 181);
        const float reach = 2 + 6 * hash3(i, f->type, 5, 181);
        if (fabsf(x - 111.5f) < 9) continue;
        wall_bar(f, x - reach * cosf(turn), y - 0.6f * reach * sinf(turn), face,
                 x + reach * cosf(turn), y + 0.6f * reach * sinf(turn), face, 0.5f, 0.15f, 3, &scratch);
    }
    /* Rust runs down from the edge. */
    for (int i = 0; i < 5; ++i) {
        static const Dm2Paint rust = { {0.34f, 0.045f, 0.02f}, 3 };
        const float x = i < 2 ? 58 + 4.0f * (float)i : 150 + 7.0f * (float)(i - 2);
        wall_bar(f, x, 90, face, x + 1, 94 + 5 * hash3(i, f->type, 6, 181), face, 1.3f, 0.3f, 3, &rust);
    }
    wall_window(f, 88, 46, 133, 85, 5.5f, 28, 24, &black);
}

/* The standing stones of the forest, each with its own sign. */
static void wall_obelisk(const DM2_ModernFixture *place)
{
    /* It stands among the leaves. */
    DM2_ModernFixture sunk = *place;
    const DM2_ModernFixture *f = &sunk;
    static const float section[6][2] = { {-1, 0}, {-0.96f, 0.42f}, {-0.45f, 1}, {0.45f, 1},
                                         {0.96f, 0.42f}, {1, 0} };
    static const float level[4][3] = { {126, 29.5f, 27}, {86, 27.6f, 25}, {45, 25.5f, 22},
                                       {17, 1.0f, 7} };
    static const Dm2Paint pale = { {1.95f, 1.84f, 1.46f}, 0 };
    static const float bolt[2][4][2] = { { {119, 68}, {106, 89}, {114, 88}, {117, 80} },
                                         { {106.5f, 107}, {121, 84}, {112, 85}, {109.5f, 93} } };
    const Dm2Paint sign = { {1.99f, s_dm2gl.sixteen ? 1.8f : 0.98f, s_dm2gl.sixteen ? 0.30f : 0.06f}, s_dm2gl.sixteen ? 3 : 1 };
    const Dm2Paint amber = { {1.99f, s_dm2gl.sixteen ? 1.8f : 0.78f, s_dm2gl.sixteen ? 0.30f : 0.08f}, s_dm2gl.sixteen ? 3 : 1 };
    const float x = 110, front = 25.2f;
    const Dm2Paint *stone = &pale;
    sunk.out -= 0.05f;
    for (int j = 0; j < 3; ++j)
        for (int i = 0; i < 5; ++i) {
            float at[4][3];
            for (int k = 0; k < 4; ++k) {
                const float *l = level[k < 2 ? j : j + 1], *s = section[k == 0 || k == 3 ? i : i + 1];
                at[k][0] = x + l[1] * s[0];
                at[k][1] = l[0];
                at[k][2] = l[2] * s[1] - 4;
                if (j == 2 && k > 1) at[k][2] += 6;
            }
            wall_sheet(f, at, (float[3]){ x, 60, 0 }, 3, stone);
        }
    if (f->type == 30) {
        for (int i = 0; i < 8; ++i) {
            const float turn = 0.7854f * (float)i + 0.2f, cx = cosf(turn), cy = sinf(turn);
            const float petal[5][2] = { {108 + 3 * cx - 2 * cy, 86 + 3 * cy + 2 * cx},
                {108 + 10 * cx - 3.2f * cy, 86 + 10 * cy + 3.2f * cx}, {108 + 14.5f * cx, 86 + 14.5f * cy},
                {108 + 10 * cx + 3.2f * cy, 86 + 10 * cy - 3.2f * cx},
                {108 + 3 * cx + 2 * cy, 86 + 3 * cy - 2 * cx} };
            wall_plate(f, petal, 5, front - 6, front - 1, 1.2f, 3, 0, &sign);
        }
        wall_ball(f, 108, 86, front - 3, 5, 5, 3, &sign);
        wall_keyhole(f, 108, 85, 1.5f, front + 0.1f);
    } else if (f->type == 112) {
        static const float plate[][2] = { {96, 90}, {97, 86}, {101, 82}, {108, 80}, {115, 82},
                                          {119, 86}, {120, 90} };
        wall_plate(f, plate, 7, front - 6, front - 1, 1, 4, 0, &sign);
        wall_keyhole(f, 108, 84, 1.3f, front - 0.8f);
    } else if (f->type == 123) {
        /* A crescent of short pieces between two arcs. */
        for (int i = 0; i < 12; ++i) {
            const float a = -1.35f + 2.7f * (float)i / 12, b = -1.35f + 2.7f * (float)(i + 1) / 12;
            const float piece[4][2] = {
                { 117 - 14 * cosf(a), 87 + 16.5f * sinf(a) }, { 117 - 14 * cosf(b), 87 + 16.5f * sinf(b) },
                { 115 - 5.6f * cosf(b), 87 + 16.2f * sinf(b) },
                { 115 - 5.6f * cosf(a), 87 + 16.2f * sinf(a) } };
            wall_plate(f, piece, 4, front - 6, front - 1, 0.02f, 3, 0, &sign);
        }
        wall_keyhole(f, 106, 85, 1.0f, front - 0.8f);
    } else if (f->type == 124) {
        wall_plate(f, bolt[0], 4, front - 6, front - 1, 0.8f, 3, 0, &amber);
        wall_plate(f, bolt[1], 4, front - 6, front - 0.8f, 0.8f, 3, 0, &amber);
    } else if (f->type == 117) {
        /* Rows of worn signs. */
        for (int i = 0; i < 3; ++i) {
            wall_ring(f, 104 + 11 * (float)(i & 1), 56 + 17 * (float)i, front - 3 + 0.5f * (float)i,
                      7, 7, 1.1f, stone);
            wall_bar(f, 97, 64.5f + 17 * (float)i, front - 2.4f, 123, 64.5f + 17 * (float)i,
                     front - 2.4f, 1.0f, 1.0f, 3, stone);
            wall_bar(f, 101, 51 + 17 * (float)i, front - 2.6f, 119, 61 + 17 * (float)i,
                     front - 2.6f, 0.9f, 0.9f, 3, stone);
        }
    }
}

/* The banner of the eye. */
typedef struct Dm2Banner { const DM2_ModernFixture *f; float x0, x1, y0, y1, dip; } Dm2Banner;

static float banner_out(float x, float y)
{
    const float drop = (y - 36) / 66.0f;
    return 4.5f + 1.5f * drop * sinf(0.23f * x + 1.1f * drop) + 0.7f * drop * sinf(0.61f * x);
}

static void banner_point(const void *shape, float a, float b, float out[3])
{
    const Dm2Banner *s = shape;
    const float x = s->x0 + (s->x1 - s->x0) * a;
    const float y = s->y0 + (s->y1 + s->dip * (1 - fabsf(2 * a - 1)) - s->y0) * b;
    wall_at(s->f, x, y, banner_out(x, y), out);
}

static void banner_line(const DM2_ModernFixture *f, float x0, float y0, float x1, float y1, float r,
                        const Dm2Paint *paint)
{
    const int parts = 1 + (int)(hypotf(x1 - x0, y1 - y0) / 5.0f);
    for (int i = 0; i < parts; ++i) {
        const float a = (float)i / (float)parts, b = (float)(i + 1) / (float)parts;
        const float ax = x0 + (x1 - x0) * a, ay = y0 + (y1 - y0) * a;
        const float bx = x0 + (x1 - x0) * b, by = y0 + (y1 - y0) * b;
        wall_bar(f, ax, ay, banner_out(ax, ay) + 0.2f, bx, by, banner_out(bx, by) + 0.2f, r, r, 3,
                 paint);
    }
}

static void wall_drop(const DM2_ModernFixture *f, float x, float y, float size, float from,
                      float out, const Dm2Paint *paint)
{
    float at[17][2];
    for (int i = 0; i < 17; ++i) {
        const float t = 6.2831853f * (float)i / 17, up = 0.5f * (1 - cosf(t));
        /* Round below and drawn out to a point above. */
        at[i][0] = x + size * sinf(t) * powf(sinf(0.5f * t), 1.6f);
        at[i][1] = y - size * 1.55f + 3.1f * size * up;
    }
    wall_plate(f, at, 17, from, out, 0.12f * size, 3, 0, paint);
}

static void wall_banner(const DM2_ModernFixture *f)
{
    static const Dm2Paint thread = { {1.9f, 1.30f, 0.12f}, 0 };
    static const Dm2Paint silver = { {1.7f, 1.8f, 2.0f}, 1 };
    static const float rays[][4] = { {75, 42, 89, 49}, {92, 42, 98, 47}, {111, 38, 111, 42},
        {131, 47, 137, 42}, {137, 49, 148, 43}, {142, 53, 154, 48}, {74, 50, 83, 53},
        {73, 62, 84, 58}, {139, 58, 149, 61}, {73, 71, 80, 69}, {80, 79, 85, 74}, {99, 70, 97, 75},
        {106, 71, 105, 76}, {117, 71, 118, 76}, {124, 70, 127, 75}, {142, 74, 147, 80} };
    static const float drops[][2] = { {86, 69}, {138, 69}, {112, 82} };
    static const float charms[][3] = { {69, 93, 99}, {90, 97, 104}, {133, 97, 104}, {154, 93, 98} };
    const Dm2Banner cloth = { f, 68, 156, 35, 90, 14 };
    const int first = s_dm2gl.count;
    float in[3];
    wall_at(f, 112, 60, -100, in);
    add_patch(banner_point, &cloth, 48, 12, 3, in, (float[2]){ 0.55f, 0.4f }, &s_paintRed, 0);
    wall_lay_grain(f, first, 0);
    wall_bar(f, 65, 34.5f, 4.5f, 158, 34.5f, 4.5f, 2.2f, 2.2f, 4, &s_paintOak);
    wall_ball(f, 64, 34.5f, 4.5f, 2.6f, 2.6f, 2.6f, &s_paintGold);
    wall_ball(f, 159, 34.5f, 4.5f, 2.6f, 2.6f, 2.6f, &s_paintGold);
    banner_line(f, 68, 90, 112, 104, 1.1f, &thread);
    banner_line(f, 112, 104, 156, 90, 1.1f, &thread);
    banner_line(f, 75, 86, 112, 97.5f, 0.5f, &silver);
    banner_line(f, 112, 97.5f, 149, 86, 0.5f, &silver);
    for (int i = 0; i < (int)SDL_arraysize(rays); ++i)
        banner_line(f, rays[i][0], rays[i][1], rays[i][2], rays[i][3], 0.55f, &thread);
    for (int i = 0; i < 14; ++i) {
        const float a = (float)i / 14, b = (float)(i + 1) / 14;
        const float ax = 89 + 47 * a, bx = 89 + 47 * b;
        const float ay = 11 * sinf(3.1416f * a), by = 11 * sinf(3.1416f * b);
        banner_line(f, ax, 56 - ay, bx, 56 - by, 1.0f, &s_paintBlack);
        banner_line(f, ax, 56 + 0.95f * ay, bx, 56 + 0.95f * by, 0.9f, &s_paintBlack);
        banner_line(f, ax, 54.4f - 1.03f * ay, bx, 54.4f - 1.03f * by, 0.45f, &silver);
    }
    wall_ball(f, 112.5f, 56, banner_out(112, 56) - 0.6f, 9.5f, 8.6f, 1.7f, &thread);
    wall_ball(f, 112.5f, 56, banner_out(112, 56), 5.2f, 5.2f, 1.7f, &s_paintDark);
    for (int i = 0; i < 3; ++i) {
        const float x = drops[i][0], y = drops[i][1], out = banner_out(x, y);
        wall_drop(f, x, y, 3.6f, 0, out + 0.8f, &silver);
        wall_drop(f, x, y + 0.8f, 2.4f, 0, out + 1.2f, &s_paintDark);
    }
    /* Two spiders. */
    for (int i = 0; i < 2; ++i) {
        const float x = i ? 127.5f : 96.5f, y = 85;
        wall_ball(f, x, y, banner_out(x, y), 2.6f, 3.2f, 1.4f, &s_paintBlack);
        for (int leg = 0; leg < 8; ++leg) {
            const float side = leg & 1 ? 1.0f : -1.0f, down = (float)(leg / 2) * 2.4f - 4.2f;
            banner_line(f, x + side * 1.5f, y + 0.3f * down, x + side * 4.6f, y + down - 1.2f, 0.4f,
                        &s_paintBlack);
            banner_line(f, x + side * 4.6f, y + down - 1.2f, x + side * 6.2f, y + down + 1.4f, 0.35f,
                        &s_paintBlack);
        }
    }
    for (int i = 0; i < 4; ++i) {
        const float x = charms[i][0], y = charms[i][2];
        wall_bar(f, x, charms[i][1] - 1, 4, x, y, 4, 0.5f, 0.5f, 3, &s_paintGold);
        for (int k = 0; k < 4; ++k) {
            const float turn = 1.5708f * (float)k;
            wall_bar(f, x, y, 4, x + 4 * cosf(turn), y + 4 * sinf(turn), 4, 1.2f, 0.1f, 3, &silver);
        }
    }
    wall_bar(f, 112, 103, 4, 112, 108, 4, 0.8f, 0.6f, 3, &s_paintGold);
    for (int i = 0; i < 8; ++i) {
        const float a = -1.5f + 3.0f * (float)i / 8, b = -1.5f + 3.0f * (float)(i + 1) / 8;
        const float ra = 1.4f * cosf(a) + 0.15f, rb = 1.4f * cosf(b) + 0.15f;
        wall_bar(f, 110 + 5 * cosf(a), 112.5f + 5 * sinf(a), 4, 110 + 5 * cosf(b),
                 112.5f + 5 * sinf(b), 4, ra, rb, 3, &silver);
    }
}

/* The knight on a tomb slab. */
static void wall_knight(const DM2_ModernFixture *f)
{
    static const float left[][4] = { {99, 47, 11, 6}, {97, 60, 11, 4.4f}, {108, 53, 15, 3.6f},
                                     {116, 46, 16.5f, 3.0f} };
    static const float right[][4] = { {125, 47, 11, 6}, {127, 60, 11, 4.4f}, {116, 54, 16, 3.6f},
                                      {107, 47, 17, 3.0f} };
    const Dm2Paint *stone = &s_paintCarved;
    wall_window(f, 82, 18, 142, 124, 4, 9, 5, stone);
    wall_box(f, 86, 22, 138, 120, 5.4f, stone);
    wall_ball(f, 112, 35, 8, 9.5f, 11, 7, stone);      /* the hood */
    wall_ball(f, 112, 36.5f, 11, 5.6f, 7.6f, 7, stone);
    wall_ball(f, 109.6f, 35, 17, 1.2f, 0.8f, 0.9f, &s_paintDark);
    wall_ball(f, 114.4f, 35, 17, 1.2f, 0.8f, 0.9f, &s_paintDark);
    wall_bar(f, 112, 34, 17, 112, 38.5f, 18.6f, 0.8f, 1.3f, 3, stone);
    wall_bar(f, 110, 41.3f, 16.4f, 114, 41.3f, 16.4f, 0.6f, 0.6f, 3, stone);
    wall_ball(f, 112, 53, 7, 14, 14, 7, stone);
    wall_ball(f, 112, 66, 7, 12, 8, 6.4f, stone);
    for (int i = 0; i < 7; ++i) {
        const float x = 101.0f + 3.7f * (float)i;
        wall_bar(f, 112 + 0.75f * (x - 112), 65, 12, x, 77, 12, 1.8f, 2.5f, 3, stone);
    }
    wall_limb(f, left, 4, stone);
    wall_limb(f, right, 4, stone);
    wall_box(f, 100, 60, 124, 64, 14.5f, stone);
    for (int i = 0; i < 2; ++i) {
        const float s = i ? 1.0f : -1.0f;
        const float leg[3][4] = { {112 + 6.3f * s, 76, 9, 5}, {112 + 6.3f * s, 95, 9, 4.2f},
                                  {112 + 6.3f * s, 112, 8, 3.4f} };
        wall_limb(f, leg, 3, stone);
        wall_ball(f, 112 + 6.8f * s, 115.5f, 10, 4.6f, 3.2f, 6, stone);
        banner_line(f, 112 + 6.4f * s, 40, 112, 43.5f, 0.8f, &s_paintGold);
        wall_bar(f, 112 + 6.4f * s, 37, 12.5f, 112, 43.5f, 17, 0.8f, 0.8f, 3, &s_paintGold);
    }
    wall_ball(f, 112, 62, 14.5f, 3.2f, 3.0f, 1.5f, &s_paintGold);
    wall_ball(f, 112, 62, 15.5f, 2.0f, 2.0f, 1.4f, &(const Dm2Paint){ {0.05f, 0.10f, 1.3f}, 1 });
}

/* A gargoyle that holds up a torch. */
static void wall_gargoyle(const DM2_ModernFixture *f)
{
    static const float holding[][4] = { {109, 73, 14, 5}, {97, 78, 17, 4}, {90, 63, 19, 3.2f},
                                        {88, 61, 19, 3.6f} };
    static const float resting[][4] = { {131, 74, 13, 5}, {137, 87, 16, 4}, {132, 97, 22, 3} };
    static const Dm2Paint gray = { {0.23f, 0.27f, 0.22f}, 3 };
    const Dm2Paint *stone = &gray;
    if (f->figure) {
        /* The fist of the sculpted one is higher and further out. */
        wall_bar(f, 87.4f, 66, 28, 87.4f, 33, 28, 1.7f, 2.4f, 4, &s_paintOak);
        wall_bar(f, 87.4f, 34, 28, 87.4f, 30, 28, 2.8f, 2.4f, 4, &s_paintDark);
        wall_ball(f, 119.2f, 50.2f, 22.6f, 1.3f, 0.8f, 1.0f, &s_glowRed);
        wall_ball(f, 125.2f, 50.2f, 22.6f, 1.3f, 0.8f, 1.0f, &s_glowRed);
        return;
    }
    wall_bar(f, 88, 78, 19, 88, 44, 19, 1.8f, 2.4f, 4, &s_paintOak);
    wall_bar(f, 88, 45, 19, 88, 41, 19, 2.8f, 2.4f, 4, &s_paintDark);
    wall_box(f, 99, 99, 141, 107, 28, stone);
    wall_ball(f, 120, 87, 12, 14, 13, 13, stone);
    wall_ball(f, 120, 74, 11, 12, 9, 9, stone);
    wall_ball(f, 120, 90, 19, 8, 7, 7, stone);
    wall_limb(f, holding, 4, stone);
    wall_limb(f, resting, 3, stone);
    for (int i = 0; i < 2; ++i) {
        const float s = i ? 1.0f : -1.0f, x = 118;
        const float leg[3][4] = { {120 + 10 * s, 92, 12, 6}, {120 + 14 * s, 85, 23, 5},
                                  {120 + 14.5f * s, 97, 23, 3.6f} };
        wall_limb(f, leg, 3, stone);
        for (int toe = 0; toe < 3; ++toe)
            wall_bar(f, 120 + 14.5f * s + 2.4f * (float)(toe - 1), 98, 23,
                     120 + 14.5f * s + 3.2f * (float)(toe - 1), 99, 29, 1.7f, 0.8f, 3, stone);
        /* Ears, brows and eyes. */
        wall_bar(f, x + 6 * s, 57, 16, x + 12 * s, 47, 13, 3.4f, 0.2f, 3, stone);
        wall_bar(f, x + 1.5f * s, 57.5f, 25, x + 7.5f * s, 53, 22, 1.5f, 1.3f, 3, stone);
        wall_ball(f, x + 4.2f * s, 57.3f, 23, 2.0f, 1.3f, 1.6f, &s_glowRed);
        wall_bar(f, x + 1.6f * s, 63, 28, x + 0.9f * s, 64.5f, 28.6f, 0.7f, 0.5f, 3, &s_paintDark);
        wall_bar(f, x + 2.6f * s, 67, 26, x + 2.4f * s, 69.5f, 26.5f, 0.6f, 0.1f, 3, &s_paintBone);
    }
    wall_ball(f, 118, 58, 16, 9, 8.5f, 9, stone);
    wall_ball(f, 118, 64.5f, 21, 6, 5, 7, stone);
    wall_bar(f, 118, 57, 25, 118, 63, 28.5f, 1.5f, 2.2f, 3, stone);
    wall_bar(f, 113.5f, 67, 25, 118, 68, 27.4f, 0.6f, 0.6f, 3, &s_paintDark);
    wall_bar(f, 118, 68, 27.4f, 122.5f, 67, 25, 0.6f, 0.6f, 3, &s_paintDark);
    wall_ball(f, 120, 91.5f, 26, 0.9f, 0.9f, 0.5f, &s_paintDark);
    for (int i = 0; i < 4; ++i)
        wall_bar(f, 85.5f, 59.0f + 2 * (float)i, 21, 90, 59.0f + 2 * (float)i, 22, 1.2f, 1.2f, 3,
                 stone);
}

/* The talking terminal in the caves. Its screen shows the picture. */
static void wall_terminal(const DM2_ModernFixture *place)
{
    /* It stands back in the rock. */
    DM2_ModernFixture sunk = *place;
    const DM2_ModernFixture *f = &sunk;
    const int old = s_dm2gl.sixteen;
    const Dm2Paint shell = old ? (Dm2Paint){ {0.33f, 0.125f, 0.035f}, 3 }
                               : (Dm2Paint){ {0.135f, 0.15f, 0.15f}, 1 };
    const Dm2Paint edge = old ? (Dm2Paint){ {0.60f, 0.40f, 0.22f}, 3 }
                              : (Dm2Paint){ {0.36f, 0.39f, 0.36f}, 1 };
    const Dm2Paint deep = old ? (Dm2Paint){ {0.125f, 0.045f, 0.014f}, 3 }
                              : (Dm2Paint){ {0.055f, 0.06f, 0.06f}, 1 };
    static const Dm2Paint stain = { {0.155f, 0.062f, 0.036f}, 3 };
    static const Dm2Paint yellow = { {1.9f, 1.3f, 0.05f}, 0 };
    static const float inside[3] = { 111, 60, 0 };
    sunk.out -= 0.08f;
    wall_window(f, 81, 16, 140, 62, 5.5f, 24, 19, &shell);
    wall_box(f, 83, 12, 138, 17, 20, old ? &shell : &s_paintBlack);
    for (int i = 0; i < 10 && !old; ++i) {
        const float x = (i < 5 ? 84.0f : 117.0f) + 3.8f * (float)(i % 5);
        wall_plate(f, (const float[4][2]){ {x + 1, 13}, {x + 3, 13}, {x + 2, 16}, {x, 16} }, 4, 19,
                   20.4f, 0.1f, 3, 0, &yellow);
    }
    if (!old) {
        wall_boss(f, 110, 14, 8, 4.5f, (const float[4][2]){ {1, 0}, {1, 23}, {0.8f, 25}, {0, 25} }, 4,
                  20, 1, &shell);
        wall_box(f, 106, 13, 114, 15.5f, 25.6f, &s_glowRed);
    }
    for (int i = 0; i < 2; ++i) {
        const float x = i ? 115.0f : 104.0f;
        wall_window(f, x - 5, 54, x + 5, 64, 2.4f, 28, 26, &edge);
        wall_box(f, x - 2.6f, 56.4f, x + 2.6f, 61.6f, 27, &s_glowGreen);
    }
    /* The rounded trunk. */
    for (int i = 0; i < 10; ++i) {
        const float a = 3.1416f * (float)i / 10, b = 3.1416f * (float)(i + 1) / 10;
        const float ax = -cosf(a), bx = -cosf(b);
        const float at[4][3] = { {112 + 32 * ax, 63, 4 + 18 * sinf(a)},
            {112 + 32 * bx, 63, 4 + 18 * sinf(b)}, {112 + 34 * bx, 122, 4 + 19 * sinf(b)},
            {112 + 34 * ax, 122, 4 + 19 * sinf(a)} };
        const float lid[4][3] = { {112 + 32 * ax, 63, 4 + 18 * sinf(a)},
            {112 + 32 * bx, 63, 4 + 18 * sinf(b)}, {112 + 32 * bx, 63, 0}, {112 + 32 * ax, 63, 0} };
        wall_sheet(f, at, inside, 3, &shell);
        wall_sheet(f, lid, inside, 3, &shell);
    }
    if (old) {
        /* Two doors with the worn paint left on them, between pale strips. */
        static const Dm2Paint worn = { {0.66f, 0.56f, 0.35f}, 3 };
        for (int i = 0; i < 2; ++i) {
            const float s = i ? 1.0f : -1.0f, top = i ? 68.0f : 82.0f;
            static const float way[4][2] = { {0, 0}, {1, 0}, {1, 1}, {0, 1} };
            /* The doors bend with the trunk: three strips each. */
            for (int n = 0; n < 3; ++n) {
                float plate[20][2];
                const float x0 = 110.5f + s * (8.0f + 7.2f * (float)n), x1 = x0 + 7.4f * s;
                const float first = top + (n == 1 ? 0.0f : 0.8f);
                const float last = 118.5f - 1.2f * (float)n;
                for (int k = 0; k < 20; ++k) {
                    const float t = (float)(k % 5) / 5.0f, *a = way[k / 5], *b = way[(k / 5 + 1) & 3];
                    const float u = a[0] + t * (b[0] - a[0]), v = a[1] + t * (b[1] - a[1]);
                    /* Rust eats the free edges. */
                    const float bite = 1.5f * hash3(k, i, n, 223);
                    plate[k][0] = x0 + u * (x1 - x0);
                    plate[k][1] = first + v * (last - first) + (v < 0.01f ? bite : v > 0.99f ? -bite : 0.0f);
                    if (n == 0 && u < 0.01f) plate[k][0] += 0.8f * bite * s;
                    if (n == 2 && u > 0.99f) plate[k][0] -= 0.8f * bite * s;
                }
                wall_plate(f, plate, 20, 10, (const float[3]){ 23.2f, 21.6f, 18.0f }[n], 0.3f, 3, 0, &worn);
            }
            for (int k = 0; k < 4; ++k) {
                const float y = 78.0f + 11.0f * (float)k;
                wall_bar(f, 110.5f + 7.5f * s, y, 23.6f, 110.5f + 11.5f * s, y, 23.4f, 0.9f, 0.9f, 3, &stain);
            }
            wall_box(f, 110.5f + 3.6f * s - 2.2f, 63, 110.5f + 3.6f * s + 2.2f, 122.5f, 24.6f, &shell);
            wall_bar(f, 110.5f + 3.6f * s, 64, 24.8f, 110.5f + 3.6f * s, 122, 24.8f, 0.9f, 0.9f, 3, &edge);
        }
        wall_box(f, 109.8f, 63, 111.2f, 122.5f, 24.2f, &s_paintBlack);
        /* A small green light behind a flap. */
        wall_window(f, 83, 66, 102, 79, 1.2f, 23.4f, 21, &deep);
        wall_bar(f, 86, 69.5f, 23.4f, 100, 69.5f, 23.8f, 0.7f, 0.7f, 3, &edge);
        wall_ball(f, 88, 74.5f, 21, 1.5f, 1.8f, 1.4f, &s_glowGreen);
    } else {
        /* Patches of rust, x, y, width and height, on the worn iron. */
        static const float rust[9][4] = { {97, 90, 1.5f, 5}, {100.5f, 101, 2.2f, 3}, {87, 88, 1.6f, 3},
            {120, 94, 1.3f, 4}, {121, 112, 1.5f, 4}, {127, 82, 2.4f, 1.6f}, {97, 114, 1.2f, 4}, {131, 109, 1.6f, 3},
            {90, 110, 2.0f, 2} };
        for (int i = 0; i < 9; ++i) {
            const float *k = rust[i], a = (k[0] - 112) / 33;
            for (int n = 0; n < 3; ++n)
                wall_ball(f, k[0] + k[2] * (hash3(i, n, 0, 224) - 0.5f) * 1.6f, k[1] + k[3] * ((float)n - 1) * 0.6f,
                          3.9f + 18.6f * sqrtf(1 - a * a), k[2] * (0.5f + 0.5f * hash3(i, n, 1, 224)), 0.5f * k[3], 0.35f, &stain);
        }
        /* The strips at the seam grip each other with teeth. */
        wall_box(f, 102, 64, 108.4f, 122, 24.4f, &shell);
        wall_box(f, 112.6f, 64, 118.5f, 122, 24.4f, &shell);
        wall_box(f, 108, 64, 113, 122, 23.4f, &s_paintBlack);
        for (int i = 0; i < 11; ++i) {
            const float y = 66.0f + 5.0f * (float)i;
            if (i & 1) wall_box(f, 108, y, 111.2f, y + 4.0f, 24.4f, &shell);
            else wall_box(f, 109.8f, y, 113, y + 4.0f, 24.4f, &shell);
        }
        wall_bar(f, 102.2f, 64.5f, 24.3f, 102.2f, 121.5f, 24.3f, 0.5f, 0.5f, 3, &edge);
        wall_bar(f, 118.3f, 64.5f, 24.3f, 118.3f, 121.5f, 24.3f, 0.5f, 0.5f, 3, &edge);
        for (int i = 0; i < 3; ++i) {
            const float y = 78.0f + 15.0f * (float)i;
            wall_box(f, 93, y, 98, y + 1.8f, 22.0f, &s_paintBlack);
            wall_box(f, 120, y, 125, y + 1.8f, 22.0f, &s_paintBlack);
            wall_bar(f, 93, y + 2.2f, 21.8f, 98, y + 2.2f, 22.4f, 0.35f, 0.35f, 3, &edge);
            wall_bar(f, 120, y + 2.2f, 22.4f, 125, y + 2.2f, 21.8f, 0.35f, 0.35f, 3, &edge);
        }
        wall_boss(f, 123, 69.5f, 4.2f, 2.3f, (const float[4][2]){ {1, 18}, {1, 22.6f}, {0.8f, 23.4f}, {0, 23.4f} }, 4,
                  18, 1, &edge);
        /* The flap with its green light and the pipe down from it. */
        wall_window(f, 82, 66, 101, 80, 1.1f, 22.6f, 20.8f, &edge);
        wall_box(f, 83, 67, 100, 79, 21.2f, &deep);
        wall_ball(f, 86, 72.5f, 21.2f, 1.4f, 1.7f, 1, &s_glowGreen);
        wall_bar(f, 90, 70, 21.6f, 99, 69, 22.0f, 0.5f, 0.5f, 3, &edge);
        wall_bar(f, 84.5f, 82, 16.2f, 83.5f, 120, 17.0f, 0.9f, 0.9f, 3, &edge);
        wall_ball(f, 84, 108, 16.8f, 2.0f, 2.0f, 1.8f, &edge);
        wall_bar(f, 127.5f, 82, 20.0f, 127.8f, 121, 20.4f, 0.6f, 0.6f, 3, &edge);
        wall_window(f, 131, 86, 144, 104, 1.6f, 19.5f, 17, &shell);
        for (int i = 0; i < 5; ++i)
            wall_bar(f, 133, 89 + 2.9f * (float)i, 18, 142, 89 + 2.9f * (float)i, 18, 0.9f, 0.9f, 3, &s_paintBronze);
    }
    /* The hoses at its sides. */
    for (int i = 0; i < 2; ++i) {
        const float s = i ? 1.0f : -1.0f;
        static const Dm2Paint hose_cream = { {1.05f, 0.92f, 0.64f}, 3 }, hose_iron = { {0.46f, 0.47f, 0.44f}, 1 };
        /* In sixteen colors they bend in again at the floor. */
        const float hose[7][3] = { {111 + 33 * s, 47, 9}, {111 + 38.5f * s, 51, 9}, {111 + 42.5f * s, 59, 9},
            {111 + 44 * s, 70, 9}, {111 + 44.5f * s, 88, 9}, {111 + 43.5f * s, 104, 9},
            {111 + (old ? 38.0f : 44.0f) * s, old ? 117.0f : 106.0f, 9} };
        float limb[7][4];
        for (int k = 0; k < 7; ++k) {
            memcpy(limb[k], hose[k], sizeof(hose[k]));
            limb[k][3] = 3.2f;
        }
        wall_limb(f, limb, 7, old ? &stain : &s_paintBlack);
        for (int n = 0; n < 6; ++n) {
            const float dx = hose[n + 1][0] - hose[n][0], dy = hose[n + 1][1] - hose[n][1];
            const int count = (int)(sqrtf(dx * dx + dy * dy) / 3.7f + 0.5f);
            for (int k = 0; k < count; ++k) {
                const float t = ((float)k + 0.2f) / (float)count, u = t + 0.62f / (float)count;
                wall_bar(f, hose[n][0] + t * dx, hose[n][1] + t * dy, 9, hose[n][0] + u * dx, hose[n][1] + u * dy, 9,
                         4.3f, 4.3f, 3, old ? &hose_cream : &hose_iron);
            }
        }
        if (old) continue;
        wall_bar(f, 111 + 44 * s, 102, 9, 111 + 44 * s, 107, 9, 7.0f, 7.0f, 3, &hose_iron);
        wall_bar(f, 111 + 44 * s, 107, 9, 111 + 44 * s, 121, 9, 4.0f, 3.4f, 3, &hose_iron);
    }
}

static void wall_skull(const DM2_ModernFixture *f)
{
    wall_ball(f, 111, 49.5f, 5, 9, 8.6f, 9, &s_paintBone);
    wall_ball(f, 111, 56, 6, 7.6f, 5, 7, &s_paintBone);
    wall_ball(f, 111, 63, 7, 5.2f, 5.6f, 5, &s_paintBone);
    for (int i = 0; i < 2; ++i) {
        const float s = i ? 1.0f : -1.0f;
        wall_ball(f, 111 + 4.0f * s, 54, 11.4f, 2.8f, 2.5f, 2.4f, &s_paintDark);
        wall_bar(f, 111 + 1.2f * s, 50.8f, 13.2f, 111 + 7 * s, 51, 10.6f, 1.2f, 1.2f, 3, &s_paintBone);
        wall_bar(f, 111 + 3.5f * s, 58, 12, 111 + 8 * s, 56.5f, 7, 1.4f, 1.1f, 3, &s_paintBone);
    }
    wall_bar(f, 111, 56.5f, 13.2f, 111, 59.5f, 13.4f, 0.4f, 1.2f, 3, &s_paintDark);
    wall_bar(f, 107, 63.4f, 11, 115, 63.4f, 11, 0.7f, 0.7f, 3, &s_paintDark);
    for (int i = 0; i < 6; ++i) {
        const float x = 107.5f + 1.4f * (float)i, out = 12.2f - 0.12f * (x - 111) * (x - 111);
        wall_bar(f, x, 61, out, x, 63.2f, out, 0.7f, 0.6f, 3, &s_paintWhite);
        wall_bar(f, x, 63.7f, out - 0.3f, x, 65.6f, out - 0.3f, 0.6f, 0.7f, 3, &s_paintWhite);
    }
}

/* The worn lip of a hole. It hides the straight edges of the niche. */
typedef struct Dm2Lip {
    const DM2_ModernFixture *f;
    float x, y, wide, tall, r0, o0, r1, o1, square;
} Dm2Lip;

static void lip_point(const void *shape, float a, float b, float out[3])
{
    const Dm2Lip *s = shape;
    const float turn = 6.2831853f * a, r = s->r0 + (s->r1 - s->r0) * b;
    const float wave = 0.09f * sinf(3 * turn + s->x) + 0.06f * sinf(7 * turn + 2 * s->x) +
        0.04f * sinf(13 * turn + s->y);
    const float grow = r * (1 + (s->square > 2 ? 0.7f : 1.0f) * wave) * powf(powf(fabsf(cosf(turn)), s->square) + powf(fabsf(sinf(turn)), s->square),
                                             -1 / s->square);
    wall_at(s->f, s->x + s->wide * grow * cosf(turn), s->y + s->tall * grow * sinf(turn),
            s->o0 + (s->o1 - s->o0) * b, out);
}

static void wall_rim(const DM2_ModernFixture *f, float x, float y, float wide, float tall, const float ring[4][2],
                     float square)
{
    for (int i = 0; i < 3; ++i) {
        const Dm2Lip lip = { f, x, y, wide, tall, ring[i][0], ring[i][1], ring[i + 1][0],
                             ring[i + 1][1], square };
        const int first = s_dm2gl.count;
        float in[3];
        wall_at(f, x, y, -300, in);
        add_patch(lip_point, &lip, 48, 1, 0, in, (float[2]){ 0.2f, 0.1f }, NULL, 0);
        /* The inside of the hole looks towards its middle. */
        if (ring[i + 1][1] < ring[i][1] - 4)
            for (int n = first; n < s_dm2gl.count; ++n) {
                Dm2Vertex *v = &s_dm2gl.vertices[n];
                float mid[3], away = 0, deep = 0, size = 0;
                wall_at(f, x, y, 0, mid);
                /* Little light reaches its back. */
                for (int k = 0; k < 3; ++k) {
                    deep += 300 * (mid[k] - v->at[k]) * (mid[k] - in[k]);
                    size += (mid[k] - in[k]) * (mid[k] - in[k]);
                }
                v->local[0] = 0;
                v->corners[1] = 1 + 1.1f * fminf(1, fmaxf(0, (deep / size - 2) / 18));
                for (int k = 0; k < 3; ++k) away += v->normal[k] * (mid[k] - v->at[k]);
                if (away < 0) for (int k = 0; k < 3; ++k) v->normal[k] = -v->normal[k];
            }
        wall_lay_grain(f, first, 0);
    }
}

static void wall_lip(const DM2_ModernFixture *f, float x, float y, float wide, float tall)
{
    static const float ring[4][2] = { {2.00f, -5}, {1.55f, 1.0f}, {1.0f, -1.5f}, {0.88f, -9} };
    wall_rim(f, x, y, wide, tall, ring, 2);
}

/* The hole in a cave wall is nearly square, and things lie in it. */
static void wall_cave_hole(const DM2_ModernFixture *f)
{
    static const float ring[4][2] = { {1.20f, -12}, {1.10f, -3.4f}, {0.99f, -2.2f}, {0.93f, -16} };
    static const float in[4][2] = { {0.93f, -16}, {0.91f, -30}, {0.86f, -44}, {0.70f, -56} };
    wall_rim(f, 113.5f, 64.0f, 36, 22.7f, ring, 3);
    wall_rim(f, 113.5f, 64.0f, 36, 22.7f, in, 3);
}

/* A hiding place under the hedge: roots bend around a dark hollow with old
 * leaves, and the thickest one lies across its sill. */
static void wall_hollow(const DM2_ModernFixture *f)
{
    static const Dm2Paint bark[2] = { { {0.62f, 0.50f, 0.42f}, 0 }, { {0.42f, 0.34f, 0.29f}, 0 } };
    static const Dm2Paint litter[3] = { { {0.17f, 0.065f, 0.02f}, 3 }, { {0.07f, 0.10f, 0.035f}, 3 }, { {0.09f, 0.05f, 0.025f}, 3 } };
    for (int ring = 0; ring < 4; ++ring) {
        const float grow = 0.94f + 0.085f * (float)ring, phase = 1.9f * (float)ring;
        float at[19][4];
        for (int i = 0; i < 19; ++i) {
            const float turn = 2.95f + 3.53f * (float)i / 18.0f + 0.15f * sinf(phase);
            at[i][0] = 100 + 31 * grow * cosf(turn) + 2.6f * sinf(5 * turn + phase) + 1.5f * sinf(11 * turn + 3 * phase);
            at[i][1] = 97 + 25 * grow * sinf(turn) + 2.4f * sinf(4 * turn + 2 * phase) + 1.3f * sinf(9 * turn + phase);
            at[i][2] = -12 + 2.0f * (float)ring + 2.0f * sinf(4 * turn + phase);
            at[i][3] = (1.25f + 0.55f * sinf(3 * turn + phase)) * (ring == 1 ? 1.5f : 1.0f);
        }
        wall_limb(f, at, 19, &bark[ring & 1]);
    }
    for (int k = 0; k < 4; ++k) {
        float at[13][4];
        for (int i = 0; i < 13; ++i) {
            const float t = (float)i / 12.0f, x = 64 + 74 * t;
            at[i][0] = x;
            at[i][1] = 111 + 3.2f * (float)k + 2.6f * sinf(0.16f * x + 1.7f * (float)k) + 5 * (2 * t - 1) * (2 * t - 1);
            at[i][2] = -12 + 4.0f * (float)k + 2 * sinf(0.21f * x + (float)k);
            at[i][3] = (k == 1 ? 3.4f : 2.3f) * (0.55f + 0.45f * sinf(3.1416f * t));
        }
        wall_limb(f, at, 13, &bark[k & 1]);
    }
    /* Stems that grip the ground on both sides. */
    for (int k = 0; k < 8; ++k) {
        const float side = k & 1 ? 1.0f : -1.0f, x = 100 + side * (31 + 3.4f * (float)(k / 2));
        float at[9][4];
        for (int i = 0; i < 9; ++i) {
            const float t = (float)i / 8.0f;
            at[i][0] = x + side * (1 - t) * (1 - t) * (4 + 5 * hash3(k, 1, 0, 202)) + 1.8f * sinf(9 * t + (float)k);
            at[i][1] = 122 - t * (12 + 20 * hash3(k, 2, 0, 202));
            at[i][2] = -8 + 3.0f * (float)(k / 2) * (1 - t) + 2 * sinf(7 * t + 2 * (float)k) - 8 * t;
            at[i][3] = (2.3f + hash3(k, 3, 0, 202)) * (1 - 0.72f * t);
        }
        wall_limb(f, at, 9, &bark[k >> 1 & 1]);
    }
    for (int i = 0; i < 46; ++i) {
        const float x = 74 + 52 * hash3(i, 1, 0, 201), deep = -18 - 40 * hash3(i, 2, 0, 201);
        const float side = (x - 100) / 27, y = i % 3 ? 110.5f - 2.5f * hash3(i, 3, 0, 201)
                                                      : 78 + 24 * side * side + 6 * hash3(i, 4, 0, 201);
        wall_ball(f, x, y, i % 3 ? deep : -46, 2.0f + 1.3f * hash3(i, 5, 0, 201), 0.7f + 0.5f * hash3(i, 6, 0, 201),
                  1.6f, &litter[i % 3]);
    }
}

/* The oil pump in its hollow. */
static void wall_pump(const DM2_ModernFixture *f)
{
    static const float ring[4][2] = { {1.30f, -5}, {1.13f, 0.6f}, {0.99f, -1.5f}, {0.87f, -4.5f} };
    /* The Original shows its pipes from the side too. */
    const float o = 2;
    const float left[5][4] = { {76, 34, o, 3.6f}, {78, 41, o, 3.6f}, {85, 47, o, 3.6f},
                               {93, 49, o, 3.4f}, {101, 49, o, 3.4f} };
    float right[5][4];
    for (int i = 0; i < 5; ++i) {
        memcpy(right[i], left[i], sizeof(right[i]));
        right[i][0] = 227 - left[i][0];
    }
    wall_rim(f, 113.6f, 70.5f, 48, 47, ring, 6);
    wall_limb(f, left, 5, &s_paintPlate);
    wall_limb(f, right, 5, &s_paintPlate);
    for (int i = 0; i < 2; ++i) {
        const float x = i ? 151.0f : 76.0f, neck = i ? 131.0f : 96.0f;
        wall_bar(f, x, 9, o, x, 30, o, 4.6f, 4.6f, 3, &s_paintPlate);
        wall_bar(f, x, 28, o, x, 36, o, 6, 6, 3, &s_paintPlate);
        wall_bar(f, neck - 1.5f, 49, o, neck + 1.5f, 49, o, 5, 5, 3, &s_paintPlate);
    }
    wall_ball(f, 114, 43, o, 14, 5, 13, &s_paintPlate);
    wall_bar(f, 114, 43, o, 114, 55, o, 14, 14, 3, &s_paintPlate);
    wall_bar(f, 114, 54, o, 114, 57, o, 16, 16, 3, &s_paintPlate);
    wall_ball(f, 114, 57, o, 15, 7, 14, &s_paintPlate);
    wall_bar(f, 114, 62, o, 114, 68, o, 4, 3.4f, 3, &s_paintPlate);
    wall_bar(f, 114, 66, o, 114, 110, -4, 2.2f, 2.0f, 3, &s_paintPlate);
    for (int i = 0; i < 11; ++i)
        wall_ball(f, 92.0f + 4.3f * (float)i, 111.0f - 4 * sinf(0.3f * (float)i), -9 + 4 * sinf(2.1f * (float)i),
                  5.5f, 4, 5, &s_paintBlack);
}

/* A drum of cable in an arched recess. */
static void wall_drum(const DM2_ModernFixture *f)
{
    static const float in_[8][2] = { {65, 121}, {65, 64}, {72, 50}, {95, 34}, {129, 34}, {152, 50},
                                     {159, 64}, {159, 121} };
    static const float out_[8][2] = { {57, 121}, {57, 61}, {66, 44}, {92, 26}, {132, 26}, {158, 44},
                                      {167, 61}, {167, 121} };
    /* It presses the bellows together and lets go. */
    static const float pressed[4] = { 69, 76, 86, 76 };
    const float o = -26, top = pressed[f->state & 3];
    static const Dm2Paint red = { {0.50f, 0.045f, 0.03f}, 3 };
    const Dm2Paint *disc = s_dm2gl.sixteen ? &red : &s_paintOak;
    for (int i = 0; i < 7; ++i)
        wall_plate(f, (const float[4][2]){ {out_[i][0], out_[i][1]}, {out_[i + 1][0], out_[i + 1][1]},
                   {in_[i + 1][0], in_[i + 1][1]}, {in_[i][0], in_[i][1]} }, 4, -9, 5, 1.2f, 3, 0,
                   &s_paintStone);
    wall_bar(f, 111, 28, o, 111, top, o, 3.2f, 3.2f, 3, &s_paintSteel);
    wall_ball(f, 111, 42, o, 9, 7, 9, &s_paintSteel);
    wall_ball(f, 111, top, o, 31, 2.4f, 25, disc);
    wall_bar(f, 111, top - 0.5f, o, 111, top + 3, o, 31, 30, 4, disc);
    for (int i = 0; i < 9; ++i) {
        const float y = top + 5 + (109.2f - top - 5) / 8 * (float)i;
        wall_ball(f, 111, y, o, 26, 3.2f, 23, &s_paintBlack);
    }
    wall_bar(f, 111, 113, o, 111, 117, o, 30, 31, 4, disc);
    wall_ball(f, 111, 113, o, 30, 2, 25, disc);
}

/* The skeleton of a miner in the rock, with a pick. */
static void wall_miner(const DM2_ModernFixture *f)
{
    static const float spine[][4] = { {111, 45, 7, 1.2f}, {113, 52, 7, 1.5f}, {113, 60, 6, 1.5f},
                                      {116, 68, 6, 1.6f} };
    static const float arm[][4] = { {106, 50, 8, 1.6f}, {103, 58, 9, 1.2f}, {108, 64, 10, 1.4f},
                                    {98, 64, 11, 1.2f}, {92, 59, 12, 1.8f} };
    static const float other[][4] = { {118, 50, 8, 1.6f}, {126, 54, 9, 1.2f}, {133, 55, 9, 1.4f},
                                      {139, 59, 8, 1.6f} };
    static const float thigh[][4] = { {118, 71, 7, 2.0f}, {116, 77, 9, 1.4f}, {122, 88, 9, 1.8f} };
    static const float shin[][4] = { {130, 67, 8, 2.2f}, {135, 80, 9, 1.5f}, {142, 90, 9, 1.8f} };
    wall_ball(f, 108, 34, 7, 5, 5, 5, &s_paintBone);
    wall_ball(f, 109, 40, 8, 3, 2.6f, 3, &s_paintBone);
    wall_ball(f, 106, 36, 11, 1.4f, 1.4f, 1.3f, &s_paintDark);
    wall_ball(f, 110.6f, 36, 11, 1.4f, 1.4f, 1.3f, &s_paintDark);
    wall_limb(f, spine, 4, &s_paintBone);
    wall_limb(f, arm, 5, &s_paintBone);
    wall_limb(f, other, 4, &s_paintBone);
    wall_limb(f, thigh, 3, &s_paintBone);
    wall_limb(f, shin, 3, &s_paintBone);
    for (int i = 0; i < 5; ++i)
        for (int side = 0; side < 2; ++side) {
            const float s = side ? 1.0f : -1.0f, y = 48.5f + 2.6f * (float)i, w = 6.5f - 0.5f * (float)i;
            wall_bar(f, 112.5f, y, 7, 112.5f + s * w, y - 1, 9.5f, 0.8f, 0.7f, 3, &s_paintBone);
            wall_bar(f, 112.5f + s * w, y - 1, 9.5f, 112.5f + s * 0.4f * w, y + 2, 12, 0.7f, 0.5f, 3,
                     &s_paintBone);
        }
    wall_ball(f, 120, 70, 6, 6, 4, 3.5f, &s_paintBone);
    if (!f->state) return; /* somebody has taken its axe */
    wall_bar(f, 86, 46, 12, 102, 77, 12, 1.0f, 1.0f, 4, &s_paintOak);
    wall_plate(f, (const float[6][2]){ {76, 39}, {82, 41}, {90, 41}, {93, 50}, {84, 49}, {77, 45} }, 6,
               10.5f, 13, 0.8f, 3, 0, &s_paintSteel);
}

/* The falls behind the mill wheel. */
static void falls_point(const void *shape, float a, float b, float out[3])
{
    const DM2_ModernFixture *f = shape;
    const float y = 122 * b, lean = b > 0.35f ? (b - 0.35f) * 9 : 0;
    const float wide = 12.5f + 9 * b * b;
    wall_at(f, 122 + lean + (2 * a - 1) * wide, y,
            3 + 2.0f * sinf(17 * a + 1.5f * sinf(7 * b)) + 3 * (1 - (2 * a - 1) * (2 * a - 1)), out);
}

static void wall_mill(const DM2_ModernFixture *f)
{
    static const Dm2Paint wet = { {0.42f, 0.30f, 0.18f}, 0 };
    static const Dm2Paint foam = { {0.75f, 0.95f, 1.25f}, 3 };
    const float x = 105, y = 75, o = 17, turn = 0.5235988f / 5 * (float)(f->state % 5);
    float in[3];
    wall_at(f, 122, 60, -100, in);
    add_patch(falls_point, f, 40, 20, 3, in, (float[2]){ 0.3f, 0.2f }, &s_paintWater, 0);
    for (int i = 0; i < 26; ++i)
        wall_ball(f, 105.0f + 1.7f * (float)i, 121.0f - 2.5f * fabsf(sinf(1.9f * (float)i)),
                  9 + 6 * sinf(2.3f * (float)i), 3.2f, 2.2f, 3, &foam);
    for (int side = 0; side < 2; ++side)
        for (int i = 0; i < 24; ++i) {
            const float a = 0.2617994f * (float)i + turn, b = a + 0.2617994f, out = o + (side ? 5.0f : -5.0f);
            wall_bar(f, x + 28 * cosf(a), y + 26 * sinf(a), out, x + 28 * cosf(b), y + 26 * sinf(b), out,
                     1.8f, 1.8f, 4, &wet);
            if (i & 1) continue;
            wall_bar(f, x, y, out, x + 38 * cosf(a), y + 35 * sinf(a), out, 1.5f, 1.3f, 4, &wet);
        }
    for (int i = 0; i < 12; ++i) {
        const float a = 0.5235988f * (float)i + turn, cx = cosf(a), cy = 0.93f * sinf(a);
        const float at[4][3] = { {x + 32 * cx, y + 32 * cy, o - 9}, {x + 41 * cx, y + 41 * cy, o - 9},
                                 {x + 41 * cx, y + 41 * cy, o + 9}, {x + 32 * cx, y + 32 * cy, o + 9} };
        wall_sheet(f, at, (float[3]){ x - cy, y + cx, o }, 4, &wet);
    }
    wall_bar(f, x, y, 0, x, y, o + 8, 7, 7, 3, &s_paintIron);
    wall_ball(f, x, y, o + 8, 7, 7, 2.5f, &s_paintIron);
    wall_ball(f, x, y, o + 10, 2.6f, 2.6f, 1.6f, &s_paintBronze);
}

static void wall_spikes(const DM2_ModernFixture *f)
{
    static const Dm2Paint wood = { {0.75f, 0.45f, 0.22f}, 0 };
    static const Dm2Paint tar = { {0.22f, 0.17f, 0.14f}, 0 };
    const float x = 112, y = 75, o = 10;
    for (int i = 0; i < 8; ++i) {
        const float a = 0.7854f * (float)i + 0.31f - 0.7854f / 4 * (float)(f->state & 3), cx = cosf(a), cy = sinf(a);
        wall_bar(f, x + 10 * cx, y + 9 * cy, o, x + 40 * cx, y + 36 * cy, o, 4.6f, 3.6f, 4, &wood);
        wall_bar(f, x + 40 * cx, y + 36 * cy, o, x + 53 * cx, y + 46 * cy, o, 3.6f, 0.1f, 4, &tar);
    }
    wall_boss(f, x, y, 16.5f, 13.5f, (const float[6][2]){ {1, 0}, {1, 14}, {0.92f, 16}, {0.42f, 16},
              {0.40f, 18.5f}, {0.26f, 18.5f} }, 6, 24, 0, &s_paintPlate);
    wall_ball(f, x, y, 17, 4, 4, 3, &s_paintBronze);
    for (int i = 0; i < 8; ++i) {
        const float a = 0.7854f * (float)i;
        wall_stud(f, x + 11 * cosf(a), y + 9 * sinf(a), 1.4f, 16, &s_paintSteel);
    }
}

/* Loading ledges of planks, one at each side, that hang from a steel pipe. */
static void wall_ledges(const DM2_ModernFixture *f)
{
    static const Dm2Paint old = { {0.68f, 0.40f, 0.18f}, 0 };
    static const Dm2Paint pipe = { {0.42f, 0.47f, 0.54f}, 1 };
    wall_bar(f, -4, 8, 19, 228, 8, 19, 2.6f, 2.6f, 3, &pipe);
    /* They hang from a belt that runs to the right, a square in six steps. */
    for (int side = 0; side < (f->state % 6 ? 1 : 2); ++side) {
        const float x = -4.5f + 160.0f * (float)side + 26.667f * (float)(f->state % 6), post = x + 35;
        if (f->type == 65 && f->state) {
            /* A hatch below empties it. */
            static const float open[6] = { 0, 4, 15, 15, 12, 4 };
            wall_box(f, x + 13, 46, x + 60, 46 + open[f->state % 6], 16, &old);
        }
        for (int i = 0; i < 4; ++i) {
            const float y = 26.0f + 5.1f * (float)i, in = 2.3f * (float)i;
            wall_plate(f, (const float[4][2]){ {x + in, y}, {x + 73 - in, y}, {x + 70.8f - in, y + 4.8f},
                       {x + 2.2f + in, y + 4.8f} }, 4, 0, 24 - 0.5f * (float)i, 0.8f, 4, 0, &old);
            wall_stud(f, x + 4 + in, y + 2.4f, 0.8f, 24 - 0.5f * (float)i, &s_paintSteel);
            wall_stud(f, x + 69 - in, y + 2.4f, 0.8f, 24 - 0.5f * (float)i, &s_paintSteel);
        }
        wall_board(f, post - 4.5f, -2, post + 4.5f, 26, 15, 1, &old);
        wall_stud(f, post, 16, 2.0f, 15, &s_paintIron);
        /* The clamp that carries the post. */
        wall_bar(f, post - 5, 8, 19, post + 5, 8, 19, 4.4f, 4.4f, 4, &s_paintIron);
        wall_bar(f, post + 2, -2, 19, post + 2, 8, 19, 3.2f, 3.8f, 4, &s_paintIron);
    }
}

static void wall_crystals(const DM2_ModernFixture *f)
{
    static const Dm2Paint gap = { {0.16f, 0.07f, 0.03f}, 0 };
    static const Dm2Paint emerald = { {0.08f, 1.05f, 0.30f}, 1 };
    static const Dm2Paint light = { {0.35f, 1.6f, 0.75f}, 1 };
    for (int i = 0; i < 26; ++i) {
        const float t = (float)i / 25, sway = sinf(3.9f * (float)i), other = cosf(2.3f * (float)i);
        const float wide = 9 * (1 - 0.75f * t), x = 97 + 30 * t + wide * sway, y = 26 + 40 * t + 0.5f * wide * other;
        const float size = (2.9f - 1.6f * t) * (0.8f + 0.25f * other), tall = 4.5f * size;
        const float dx = 0.5f * sway + 0.15f, dy = -0.45f - 0.3f * other;
        wall_bar(f, x, y, -2, x + dx * tall * 0.7f, y + dy * tall * 0.7f, 0.72f * tall, size, size, 3,
                 i % 3 ? &emerald : &light);
        wall_bar(f, x + dx * tall * 0.7f, y + dy * tall * 0.7f, 0.72f * tall, x + dx * tall,
                 y + dy * tall, tall, size, 0.05f, 3, i % 3 ? &emerald : &light);
    }
    for (int i = 0; i < 12; ++i) {
        const float t = (float)i / 11, r = (11 - 7 * t) * (1 + 0.2f * sinf(2.9f * (float)i));
        wall_ball(f, 94 + 35 * t, 22 + 47 * t, 0, r, r, 0.7f, &gap);
    }
}

/* Roots around a lock in the rock. */
static void wall_roots(const DM2_ModernFixture *f)
{
    static const Dm2Paint dead = { {0.52f, 0.27f, 0.11f}, 0 };
    for (int i = 0; i < 22; ++i) {
        const float a = 0.2856f * (float)i, cx = cosf(a), cy = sinf(a);
        const float bend = 0.6f * sinf(2.9f * (float)i), reach = 21 + 8 * sinf(5.3f * (float)i);
        const float root[4][4] = { {112 + 13 * cx, 41 + 9 * cy, 2, 2.4f},
            {112 + 19 * cosf(a + bend), 41 + 17 * sinf(a + bend), 5, 2.2f},
            {112 + reach * cosf(a + 0.5f * bend), 41 + reach * sinf(a + 0.5f * bend), 4, 1.7f},
            {112 + (reach + 9) * cosf(a - bend), 41 + (reach + 9) * sinf(a - bend), -1, 0.8f} };
        wall_limb(f, root, 4, &dead);
    }
    /* The key in it, which points the other way when it is turned. */
    const float x = f->state ? 132.0f : 93.0f;
    for (int i = 0; i < 12; ++i) {
        const float a = 0.5236f * (float)i, b = a + 0.5236f;
        wall_bar(f, x + 4.6f * cosf(a), 43.5f + 6.6f * sinf(a), 9, x + 4.6f * cosf(b),
                 43.5f + 6.6f * sinf(b), 9, 1.3f, 1.3f, 3, &s_paintSteel);
    }
    wall_bar(f, f->state ? 128 : 97, 43, 9, 112, 43, 2, 1.7f, 1.5f, 3, &s_paintSteel);
}

/* A petal or leaf from its root to its tip, `wide` across. */
static void wall_petal(const DM2_ModernFixture *f, const float at[3][3], float wide,
                       const Dm2Paint *paint)
{
    enum { PARTS = 6 };
    const float dx = at[2][0] - at[0][0], dy = at[2][1] - at[0][1], size = hypotf(dx, dy) + 0.01f;
    const float nx = -dy / size, ny = dx / size;
    float rim[PARTS + 1][3], half[PARTS + 1];
    for (int i = 0; i <= PARTS; ++i) {
        const float t = (float)i / PARTS;
        for (int k = 0; k < 3; ++k)
            rim[i][k] = (1 - t) * (1 - t) * at[0][k] + 2 * t * (1 - t) * at[1][k] + t * t * at[2][k];
        half[i] = wide * sinf(3.1416f * powf(0.06f + 0.92f * t, 0.8f));
    }
    for (int i = 0; i < PARTS; ++i)
        for (int side = 0; side < 2; ++side) {
            const float s = side ? 1.0f : -1.0f;
            const float sheet[4][3] = { {rim[i][0], rim[i][1], rim[i][2]},
                {rim[i + 1][0], rim[i + 1][1], rim[i + 1][2]},
                {rim[i + 1][0] + s * nx * half[i + 1], rim[i + 1][1] + s * ny * half[i + 1],
                 rim[i + 1][2] - 0.4f * half[i + 1]},
                {rim[i][0] + s * nx * half[i], rim[i][1] + s * ny * half[i], rim[i][2] - 0.4f * half[i]} };
            wall_sheet(f, sheet, (float[3]){ rim[i][0], rim[i][1] + 10, -60 }, 3, paint);
        }
}

/* Plants and mushrooms in front of a hedge. */
static const Dm2Paint s_paintFruit = { {1.5f, 0.035f, 0.02f}, 3 };

static void wall_plant(const DM2_ModernFixture *place)
{
    /* It stands among the leaves. */
    DM2_ModernFixture sunk = *place;
    const DM2_ModernFixture *f = &sunk;
    static const Dm2Paint coral = { {1.05f, 0.05f, 0.05f}, 3 };
    static const Dm2Paint sky = { {0.12f, 0.35f, 1.5f}, 3 };
    static const Dm2Paint cap = { {0.62f, 0.34f, 0.22f}, 3 };
    static const Dm2Paint pad[3] = { { {0.07f, 0.75f, 0.36f}, 3 }, { {0.08f, 0.52f, 0.12f}, 3 }, { {0.05f, 0.62f, 0.50f}, 3 } };
    static const Dm2Paint twig = { {1.35f, 0.55f, 0.12f}, 3 };
    /* State 0 is what is left when somebody has picked it. */
    if (!f->state && f->type != 119 && f->type != 120) return;
    sunk.out -= 0.07f;
    if (f->figure) {
        for (int i = 0; f->type == 119 && i < 26; ++i) {
            const float x = 74.0f + 3.4f * (float)i, o = 26 + 11 * sinf(2.6f * (float)i);
            wall_petal(f, (const float[3][3]){ {x, 121, o}, {x + 1, 116, o + 3},
                       {x + 5 * sinf(1.7f * (float)i), 113 + 2 * cosf((float)i), o + 6} }, 2.6f,
                       &pad[i % 3]);
        }
        /* DM2's fruit is large and glossy. */
        if (f->type == 120) wall_ball(f, 115, 36, 11, 10.5f, 10, 10.5f, &s_paintFruit);
    } else if (f->type == 69 || f->type == 70) {
        wall_bar(f, 114, 121, 9, 113, 106, 9, 2.6f, 2.0f, 3, &s_paintBone);
        wall_ball(f, 113, 105.5f, 9, 12, 2.2f, 10, &cap);
        wall_ball(f, 113, 104.5f, 9, 11.5f, 6.5f, 9.5f, &cap);
        for (int i = 0; f->type == 69 && i < 9; ++i) {
            const float a = 0.7f * (float)i, r = 3.5f + 0.75f * (float)i;
            const float x = r * cosf(a), z = 0.8f * r * fabsf(sinf(a));
            wall_ball(f, 113 + x, 104.5f - 6.5f * sqrtf(fmaxf(0, 1 - x * x / 132 - z * z / 90)), 9 + z,
                      1.5f, 0.9f, 1.4f, &s_paintBlood);
        }
        wall_bar(f, 121, 121, 12, 122, 114, 12, 1.4f, 1.0f, 3, &s_paintBone);
        wall_ball(f, 122, 113.5f, 12, 4.4f, 2.8f, 4, &cap);
    } else if (f->type == 119) {
        static const float stem[][4] = { {122, 82, 14, 2.6f}, {124, 90, 14, 3.2f}, {129, 98, 14, 4},
                                         {131, 106, 13, 3.6f} };
        static const float fork[][4] = { {138, 86, 16, 1.6f}, {134, 93, 15, 2.6f}, {129, 99, 14, 3.4f} };
        static const float roots[5][3] = { {109, 114, 16}, {118, 118, 20}, {126, 120, 22},
                                           {136, 119, 20}, {148, 113, 15} };
        static const float tips[6][2] = { {130, 55}, {138, 69}, {133, 81}, {113, 97}, {101, 80},
                                          {101, 68} };
        wall_limb(f, stem, 4, &coral);
        wall_limb(f, fork, 3, &coral);
        for (int i = 0; i < 5; ++i) {
            const float *r = roots[i];
            const float root[3][4] = { {129, 101, 13, 3.4f},
                {0.45f * 129 + 0.55f * r[0], 107, 0.5f * (13 + r[2]), 2.9f}, {r[0], r[1], r[2], 1.8f} };
            wall_limb(f, root, 3, &coral);
        }
        for (int i = 0; f->state && i < 6; ++i) {
            const float *t = tips[i];
            wall_petal(f, (const float[3][3]){ {118, 73, 18}, {0.5f * (118 + t[0]), 0.5f * (73 + t[1]) - 3, 25},
                       {t[0], t[1], 17} }, i == 0 || i == 3 ? 4.6f : 3.8f, &s_paintWhite);
        }
        if (f->state) wall_ball(f, 118, 73, 19, 3, 2.6f, 2.4f, &sky);
        for (int i = 0; i < 26; ++i) {
            const float x = 74.0f + 3.4f * (float)i, o = 12 + 8 * sinf(2.6f * (float)i);
            wall_petal(f, (const float[3][3]){ {x, 121, o}, {x + 1, 116, o + 3},
                       {x + 5 * sinf(1.7f * (float)i), 113 + 2 * cosf((float)i), o + 6} }, 1.6f,
                       i % 3 ? &s_paintLeaf : &sky);
        }
    } else if (f->type == 120) {
        wall_bar(f, 115, 121, 12, 115, 78, 12, 7, 4.6f, 3, &s_paintLeaf);
        for (int i = 0; i < 5; ++i)
            wall_ball(f, 115, 117.0f - 9 * (float)i, 12, 7.6f - 0.5f * (float)i, 3.2f, 7.4f - 0.5f * (float)i,
                      &s_paintLeaf);
        for (int i = 0; i < 9; ++i) {
            const float a = 0.698f * (float)i, cx = cosf(a), cz = sinf(a);
            wall_petal(f, (const float[3][3]){ {115 + 2 * cx, 62, 12 + 2 * cz}, {115 + 19 * cx, 60, 12 + 15 * cz},
                       {115 + 22 * cx, 84, 12 + 17 * cz} }, 5, &s_paintLeaf);
        }
        for (int i = 0; i < 34; ++i) {
            const float a = 0.37f * (float)i, up = 9 * sinf(1.9f * (float)i);
            wall_bar(f, 115, 59, 12, 115 + 30 * cosf(a), 59 - up, 12 + 14 * sinf(a), 0.55f, 0.15f, 3,
                     &s_paintWhite);
        }
        for (int i = 0; i < 8; ++i) {
            const float a = 0.785f * (float)i;
            wall_petal(f, (const float[3][3]){ {115, 60, 12}, {115 + 11 * cosf(a), 58, 12 + 10 * sinf(a)},
                       {115 + 11 * cosf(a), 48, 12 + 11 * sinf(a)} }, 3.6f, &twig);
        }
        if (f->state) wall_ball(f, 115, 43, 12, 15, 13.5f, 13, &coral);
    } else {
        static const float stem[][4] = { {111, 116, 9, 2.2f}, {113, 100, 10, 2.0f}, {112, 88, 11, 1.8f},
                                         {114, 76, 13, 1.2f} };
        static const float side[2][3][4] = { { {112, 90, 11, 1.6f}, {107, 84, 13, 1.3f}, {107, 74, 14, 1.0f} },
                                             { {113, 92, 11, 1.6f}, {118, 86, 13, 1.3f}, {122, 81, 14, 1.0f} } };
        static const float flower[3][2] = { {107, 73}, {117, 70}, {122, 81} };
        wall_limb(f, stem, 4, &twig);
        wall_limb(f, side[0], 3, &twig);
        wall_limb(f, side[1], 3, &twig);
        for (int k = 0; k < 3; ++k) {
            const float x = flower[k][0], y = flower[k][1];
            for (int i = 0; i < 5; ++i) {
                const float a = 1.2566f * (float)i + (float)k;
                wall_petal(f, (const float[3][3]){ {x, y, 14}, {x + 2.5f * cosf(a), y + 2.5f * sinf(a), 17},
                           {x + 5.5f * cosf(a), y + 5 * sinf(a), 15.5f} }, 2.1f, &sky);
            }
            wall_ball(f, x, y, 15.5f, 1.1f, 1.1f, 1, &s_paintGold);
        }
    }
}

/* A torn web below the ceiling. */
static void wall_web(const DM2_ModernFixture *f)
{
    static const Dm2Paint silk = { {1.60f, 1.62f, 1.52f}, 3 };
    static const float line[][6] = { {90, 9, 97, 30, 110, 36}, {100, 7, 104, 30, 110, 36},
        {110, 7, 111, 24, 110, 36}, {122, 7, 119, 26, 110, 36}, {134, 10, 126, 28, 110, 36},
        {97, 30, 96, 40, 95, 50}, {104, 34, 105, 44, 103, 52}, {110, 36, 111, 46, 108, 55},
        {119, 30, 120, 38, 121, 47} };
    for (int i = 0; i < (int)SDL_arraysize(line); ++i)
        for (int k = 0; k < 6; ++k) {
            float at[2][2];
            for (int n = 0; n < 2; ++n) {
                const float t = (float)(k + n) / 6;
                for (int c = 0; c < 2; ++c)
                    at[n][c] = (1 - t) * (1 - t) * line[i][c] + 2 * t * (1 - t) * line[i][2 + c] +
                        t * t * line[i][4 + c];
            }
            wall_bar(f, at[0][0], at[0][1], 5, at[1][0], at[1][1], 5, 0.38f, 0.38f, 3, &silk);
        }
    for (int ring = 1; ring < 4; ++ring)
        for (int i = 0; i < 4; ++i) {
            const float t = 0.24f * (float)ring;
            const float *a = line[i], *b = line[i + 1];
            wall_bar(f, a[0] + (a[4] - a[0]) * t * 0.9f, a[1] + (a[5] - a[1]) * t, 5,
                     b[0] + (b[4] - b[0]) * t * 0.9f, b[1] + (b[5] - b[1]) * t + 1, 5, 0.32f, 0.32f, 3,
                     &silk);
        }
    /* The Original also draws it from the side, where it hangs across the
     * corner between the wall and the ceiling. */
    for (int i = 0; i < 7; ++i) {
        static const float end[7][2] = { {45, 7}, {37, 19}, {30, 27}, {22, 35}, {15, 42}, {8, 52}, {1.5f, 64} };
        static const float knot[5] = { 0.20f, 0.38f, 0.56f, 0.74f, 0.91f };
        const float *a = end[i], *b = end[i < 6 ? i + 1 : 6];
        wall_bar(f, 111, 6, 0.5f, 111, a[1], a[0], 0.45f, 0.38f, 3, &silk);
        for (int ring = 0; ring < 5 && i < 6; ++ring) {
            /* The threads sag towards the corner. */
            const float p = knot[ring], q = 0.47f * p;
            const float out = q * (a[0] + b[0]), y = 6 + q * (a[1] + b[1] - 12);
            if (ring == 4 && (i == 1 || i == 4)) continue;
            wall_bar(f, 111, 6 + p * (a[1] - 6), p * a[0], 111, y, out, 0.32f, 0.32f, 3, &silk);
            wall_bar(f, 111, y, out, 111, 6 + p * (b[1] - 6), p * b[0], 0.32f, 0.32f, 3, &silk);
        }
    }
}

/* Plates, rings, handles and pictures. */
/* A toothed wheel with a ring, a cross and a hub, from `from` and outwards. */
static void wall_gear(const DM2_ModernFixture *f, float x, float y, float r, float from,
                      int teeth, float turn, const Dm2Paint *paint, const Dm2Paint *rim)
{
    enum { TEETH_MAX = 20 };
    float edge[TEETH_MAX * 4][2];
    for (int i = 0; i < teeth * 4; ++i) {
        static const float at[4] = { 0.0f, 0.18f, 0.42f, 0.60f };
        const float a = turn + 6.2831853f * ((float)(i / 4) + at[i % 4]) / (float)teeth;
        const float reach = i % 4 == 1 || i % 4 == 2 ? r : 0.85f * r;
        edge[i][0] = x + reach * cosf(a);
        edge[i][1] = y + reach * sinf(a);
    }
    wall_plate(f, (const float (*)[2])edge, teeth * 4, from, from + 2.2f, 0.5f, 3, 0, rim);
    wall_boss(f, x, y, 0.76f * r, 0.76f * r, (const float[4][2]){ {1, from + 2}, {1, from + 3}, {0.95f, from + 3.3f}, {0, from + 3.3f} },
              4, 28, 0, paint);
    for (int i = 0; i < 4; ++i) {
        const float a = turn + 1.5707963f * (float)i;
        wall_bar(f, x + 0.3f * r * cosf(a), y + 0.3f * r * sinf(a), from + 3.3f,
                 x + 0.66f * r * cosf(a), y + 0.66f * r * sinf(a), from + 3.3f, 0.06f * r, 0.06f * r, 3, rim);
    }
    wall_boss(f, x, y, 0.27f * r, 0.27f * r, (const float[6][2]){ {1, from + 3}, {1, from + 4.4f}, {0.85f, from + 4.8f},
              {0.45f, from + 4.8f}, {0.40f, from + 3.6f}, {0, from + 3.6f} }, 6, 20, 0, paint);
}

/* The drive behind a steel frame. The wheel in the middle is missing until the
 * party puts it on its peg (9/42, the pictures from 4 have it). */
static void wall_gears(const DM2_ModernFixture *f)
{
    static const Dm2Paint plate = { {0.16f, 0.195f, 0.24f}, 1 }, copper = { {0.040f, 0.014f, 0.005f}, 0 };
    static const Dm2Paint wheel = { {0.15f, 0.17f, 0.155f}, 1 }, teeth = { {0.26f, 0.10f, 0.035f}, 1 };
    /* A tooth further in each of its three pictures. */
    const float turn = f->state ? 6.2831853f / 48 * (float)(f->state - 1) : 0;
    wall_window(f, 72, 29, 152, 99, 16, 11, 1, &plate);
    wall_box(f, 88, 45, 136, 83, 1.3f, &copper);
    wall_gear(f, 92, 77, 15.5f, 1.5f, 16, -turn, &wheel, &teeth);
    wall_gear(f, 132, 77, 15.5f, 1.5f, 16, -turn + 0.2f, &wheel, &teeth);
    if (f->state) wall_gear(f, 112.5f, 55, 15.5f, 3.2f, 16, turn + 0.1f, &wheel, &teeth);
    else {
        wall_boss(f, 112.5f, 55, 4.2f, 4.2f, (const float[4][2]){ {1, 1}, {1, 4}, {0.8f, 4.6f}, {0, 4.6f} }, 4, 18, 0, &wheel);
        wall_ball(f, 112.5f, 55, 4.4f, 1.9f, 1.9f, 2.2f, &s_paintSteel);
    }
    /* The sill hides what the wheels reach below it. */
    wall_plate(f, (const float[4][2]){ {73, 82.6f}, {151, 82.6f}, {151, 98}, {73, 98} }, 4, 1, 11.2f, 1, 3, 0, &plate);
    for (int i = 0; i < 2; ++i)
        wall_plate(f, (const float[4][2]){ {i ? 135.6f : 73, 30}, {i ? 151 : 88.4f, 30}, {i ? 151 : 88.4f, 98}, {i ? 135.6f : 73, 98} },
                   4, 1, 11.1f, 1, 3, 1, &plate);
    wall_studs(f, (const float[4][2]){ {77, 35}, {147, 35}, {77, 93}, {147, 93} }, 4, 2.2f, 11, &s_paintSteel);
    for (int i = 0; i < 4; ++i) {
        const float x = i & 1 ? 147 : 77, y = i & 2 ? 95.5f : 37.5f;
        wall_box(f, x - 0.7f, y, x + 0.7f, y + 3.5f, 11.3f, &s_paintRust);
    }
}

/* The showcase of a shop (9/114): a board with a window in a golden ring, two
 * arrows that leaf through the goods, and plates for the prices and the name.
 * The goods are a body of their own in front of the glass. */
static void wall_shop(const DM2_ModernFixture *f)
{
    const int old = s_dm2gl.sixteen;
    const Dm2Paint wood[2] = { { {old ? 0.24f : 0.23f, old ? 0.050f : 0.10f, old ? 0.014f : 0.032f}, 4 },
                               { {old ? 0.18f : 0.17f, old ? 0.035f : 0.075f, old ? 0.010f : 0.026f}, 4 } };
    const Dm2Paint gold = { {1.70f, old ? 1.35f : 0.92f, old ? 0.06f : 0.10f}, 1 };
    static const Dm2Paint plate = { {0.060f, 0.062f, 0.068f}, 1 };
    static const float planks[7] = { 58, 74.5f, 88.5f, 105, 121, 139, 165 };
    const float dim = fminf(1.0f, fmaxf(0.06f, 1.55f - 0.45f * hypotf(f->x, f->z)));
    const Dm2Paint glass = { {0.006f, 0.012f, 0.95f}, 3 }, glint = { {0.35f * dim, 0.50f * dim, 0.70f * dim}, 2 };
    wall_box(f, 58.5f, 9.5f, 164.5f, 121.5f, 1.5f, &s_paintSoot);
    for (int i = 0; i < 6; ++i)
        wall_board(f, planks[i] + 0.25f, 9 + 0.6f * (float)(i * 5 % 3), planks[i + 1] - 0.25f, 122, 3, 1, &wood[i * 2 % 3 == 1]);
    /* The window. */
    wall_boss(f, 112, 58.7f, 45.5f, 23.6f, (const float[9][2]){ {1, 2.5f}, {1, 3.4f}, {0.98f, 5.8f}, {0.92f, 8.6f}, {0.80f, 11.2f},
              {0.64f, 13.3f}, {0.44f, 14.8f}, {0.2f, 15.6f}, {0, 15.8f} }, 9, 56, 0, &glass);
    wall_boss(f, 112, 58.7f, 48.4f, 26.4f, (const float[7][2]){ {1, 2.5f}, {1, 4.6f}, {0.985f, 5.8f}, {0.965f, 6.3f},
              {0.945f, 5.8f}, {0.93f, 4.6f}, {0.93f, 3.0f} }, 7, 56, 0, &gold);
    wall_boss(f, 112, 46.3f, 5.6f, 1.5f, (const float[2][2]){ {1, 12.9f}, {0, 14.6f} }, 2, 16, 0, &glint);
    /* Two claws hold it at each corner. */
    for (int i = 0; i < 4; ++i) {
        const float sx = i & 1 ? 1 : -1, sy = i & 2 ? 1 : -1, x = 112 + 36.0f * sx, y = 58.7f + 16.8f * sy;
        wall_bar(f, x - 1.5f * sx, y - 1.2f * sy, 4.5f, x + 3.5f * sx, y + 2.2f * sy, 5, 1.5f, 1.6f, 3, &gold);
        wall_bar(f, x + 3.0f * sx, y + 2.0f * sy, 5, x + 7.6f * sx, y + 1.0f * sy, 4.2f, 1.4f, 0.5f, 3, &gold);
        wall_bar(f, x + 3.0f * sx, y + 2.0f * sy, 5, x + 1.6f * sx, y + 5.8f * sy, 4.2f, 1.4f, 0.5f, 3, &gold);
    }
    for (int i = 0; i < 2; ++i) {
        /* A head, a shaft and two feathers. */
        static const float part[4][4][2] = { { {15, 0}, {23.5f, 4.6f}, {15, 9.2f}, {16.5f, 4.6f} }, { {3, 2.6f}, {17, 2.6f}, {17, 6.6f}, {3, 6.6f} },
            { {0, 0}, {5, 0.4f}, {8, 4.6f}, {3.6f, 4.6f} }, { {3.6f, 4.6f}, {8, 4.6f}, {5, 8.8f}, {0, 9.2f} } };
        for (int k = 0; k < 4; ++k) {
            float at[4][2];
            for (int q = 0; q < 4; ++q) {
                const float *from = part[k][i ? 3 - q : q];
                at[q][0] = i ? 83.2f - from[0] : 139.4f + from[0];
                at[q][1] = (i ? 89 : 21) + from[1];
            }
            wall_plate(f, (const float (*)[2])at, 4, 2.5f, k == 1 ? 4.4f : 5.2f, 0.9f, 3, 0, &gold);
        }
    }
    door_plate(f, 88, 20.8f, 136, 30.4f, 2.5f, 3.6f, 0.6f, 3, 0, &plate);
    door_plate(f, 88, 88, 136, 98, 2.5f, 3.6f, 0.6f, 3, 0, &plate);
    door_plate(f, 65, 103, 159, 120, 2.5f, 3.6f, 0.6f, 3, 0, &plate);
}

/* The board of a message, `state` is the GRAPHICSSET. The letters are the
 * recorded picture. In the caves they stand on a smooth place in the rock. */
static void wall_text_board(const DM2_ModernFixture *f)
{
    static const Dm2Paint brown = { {0.46f, 0.245f, 0.045f}, 4 }, dark = { {0.60f, 0.32f, 0.055f}, 4 };
    static const Dm2Paint gray = { {0.30f, 0.20f, 0.08f}, 4 }, rock = { {1.1f, 0.50f, 0.16f}, 0 };
    static const Dm2Paint red = { {0.15f, 0.024f, 0.006f}, 4 }, edge = { {0.19f, 0.062f, 0.018f}, 4 };
    const int old = s_dm2gl.sixteen;
    const Dm2Paint *paint = old ? &red : f->state == 1 ? &gray : &brown;
    const Dm2Paint *frame = old ? &edge : f->state == 1 ? &gray : &dark;
    if (f->state == 2) {
        wall_boss(f, 112, 64, 57, 29, (const float[5][2]){ {1, 0}, {0.98f, 1.5f}, {0.94f, 2.4f}, {0.86f, 2.8f}, {0, 2.8f} },
                  5, 40, 1, &rock);
        return;
    }
    wall_box(f, 50, 37, 172, 90, 1.6f, &s_paintSoot);
    for (int i = 0; i < 6; ++i)
        wall_board(f, 52, 39.6f + 8.1f * (float)i, 170, 46.9f + 8.1f * (float)i, 3, 0, paint);
    for (int i = 0; i < 2; ++i) {
        wall_board(f, i ? 168.5f : 48, 38, i ? 174.5f : 54, 89, 4.4f, 1, frame);
        wall_board(f, 48, i ? 88 : 35, 174.5f, i ? 92.5f : 39.5f, 5, 0, frame);
    }
    wall_studs(f, (const float[8][2]){ {50.5f, 37.2f}, {53.5f, 38}, {169, 38}, {172, 37.2f}, {50.5f, 90.3f}, {53.5f, 90.3f},
               {169, 90.3f}, {172, 90.3f} }, 8, 0.7f, 5, &s_paintIron);
}

static void wall_small_thing(const DM2_ModernFixture *f)
{
    static const Dm2Paint globe = { {1.25f, 1.28f, 1.22f}, 3 };
    static const Dm2Paint disc = { {0.48f, 0.55f, 0.66f}, 3 };
    static const Dm2Paint blue = { {0.03f, 0.05f, 0.95f}, 3 };
    static const Dm2Paint ring = { {0.95f, 0.78f, 0.50f}, 1 };
    switch (f->type) {
    case 5:
        wall_box(f, 103, 60, 118, 80, 3, &s_paintBlack);
        wall_ring(f, 110.5f, 67, 3, 3.2f, 3.2f, 0.7f, &s_paintIron);
        wall_keyhole(f, 110.5f, 67, 1.9f, 3);
        break;
    case 6: case 10: {
        const float x = 111, y = f->type == 6 ? 57 : 41, down = f->type == 6 ? 8 : 9;
        const float ring = f->type == 6 ? 6.5f : 8.0f;
        if (f->type == 6) {
            wall_board(f, 98, 54, 124.5f, 69, 3, 0, &s_paintOak);
            wall_stud(f, 101, 57, 1.1f, 3, &s_paintSteel);
            wall_stud(f, 121.5f, 57, 1.1f, 3, &s_paintSteel);
            wall_stud(f, 101, 66, 1.1f, 3, &s_paintSteel);
            wall_stud(f, 121.5f, 66, 1.1f, 3, &s_paintSteel);
        }
        wall_box(f, x - 3.5f, y - 4, x + 3.5f, y + 4, 5, &s_paintIron);
        wall_bar(f, x, y - 1, 3, x, y + 1, 9, 1.8f, 2.4f, 3, &s_paintPlate);
        wall_ring(f, x, y + down, 9, ring, ring, 1.3f, &s_paintPlate);
        break;
    }
    case 7:
        wall_ring(f, 118, 67.5f, 1, 4, 4, 1.6f, &s_paintIron);
        wall_ball(f, 118, 67.5f, 0.5f, 3, 3, 1, &s_paintDark);
        break;
    case 28:
        wall_lip(f, 108, 57.5f, 17, 13.5f);
        break;
    case 46:
        wall_lip(f, 103, 49, 9, 11);
        wall_ball(f, 103, 49, -14, 11, 13, 7, &s_paintDark);
        if (!f->state) break; /* somebody has taken the stone */
        /* A cut blue stone that stands out of its hole, lit from within. */
        wall_box(f, 97, 47, 108, 58, 5, &(const Dm2Paint){ {0.02f, 0.11f, 0.38f}, 2 });
        wall_box(f, 99, 49, 106, 56, 6.5f, &(const Dm2Paint){ {0.03f, 0.26f, 0.56f}, 2 });
        wall_bar(f, 99, 49, 6.6f, 106, 56, 6.6f, 0.5f, 0.5f, 3, &(const Dm2Paint){ {0.01f, 0.08f, 0.25f}, 2 });
        wall_ball(f, 104.3f, 50.5f, 6.5f, 1.3f, 1.0f, 0.8f, &(const Dm2Paint){ {0.55f, 1.1f, 1.3f}, 2 });
        break;
    case 48:
        wall_roots(f);
        break;
    case 95:
        /* A loose stone. */
        wall_ball(f, 145, 102.5f, 0, 12.5f, 5.5f, 8, &s_paintStone);
        break;
    case 96:
        wall_ball(f, 145, 103, -16, 17, 9, 8, &s_paintDark);
        wall_ring(f, 145, 103, -7, 2.6f, 2.6f, 1.1f, &ring);
        wall_bar(f, 145, 103, -14, 145, 103, -7, 1, 1, 3, &ring);
        break;
    case 38:
        wall_cave_hole(f);
        break;
    case 105:
        wall_hollow(f);
        break;
    case 104:
        wall_lip(f, 145, 99.5f, 6, 9.5f);
        wall_ball(f, 145, 99.5f, -20, 9, 12, 6, &s_paintDark);
        break;
    case 11:
        wall_board(f, 100.5f, 32, 123.5f, 96, 4, 1, &s_paintOak);
        wall_studs(f, (const float[4][2]){ {104, 35}, {121, 35}, {104, 93}, {121, 93} }, 4, 1.2f, 4,
                   &s_paintSteel);
        for (int i = 0; i < 2; ++i) {
            const float x = i ? 119.0f : 105.0f;
            wall_box(f, x - 2.4f, 61, x + 2.4f, 65, 8, &s_paintSteel);
            wall_box(f, x - 2.4f, 72, x + 2.4f, 76, 8, &s_paintSteel);
            wall_bar(f, x, f->state ? 62 : 75, 8, x, f->state ? 81 : 56, 9, 1.4f, 1.4f, 3, &s_paintSteel);
        }
        wall_bar(f, 104, f->state ? 81 : 56, 9, 120, f->state ? 81 : 56, 9, 1.5f, 1.5f, 3, &s_paintSteel);
        wall_ball(f, 111, f->state ? 87 : 51, 10, 4.4f, 4.4f, 4.4f, &s_paintGem);
        break;
    case 26:
        wall_box(f, 101, 24, 119, 47, 4, &s_paintGold);
        for (int i = 0; i < 4; ++i) {
            const float x = i & 1 ? 119.5f : 100.5f, y = i & 2 ? 47.0f : 24.0f;
            wall_box(f, x - 3.5f, y - 3.5f, x + 3.5f, y + 3.5f, 5, &s_paintGold);
            wall_stud(f, x, y, 1.4f, 5, &s_paintBronze);
        }
        wall_window(f, 104.5f, 28, 115.5f, 43, 1.6f, 6, 4.4f, &s_paintGold);
        wall_box(f, 106, 29.5f, 114, 41.5f, 4.8f, &s_paintBronze);
        wall_keyhole(f, 110, 33.5f, 1.9f, 4.8f);
        break;
    case 31:
        wall_drop(f, 113, 61, 9.6f, 0, 4, s_dm2gl.sixteen ? &(const Dm2Paint){ {3.2f, 0.20f, 0.12f}, 1 } : &s_paintRedPlate);
        wall_keyhole(f, 113, 63, 1.6f, 4);
        for (int i = 0; i < 9; ++i) {
            const float turn = 0.698f * (float)i + 0.35f;
            wall_stud(f, 113 + 5.4f * cosf(turn), 66.5f + 5.4f * sinf(turn), 0.9f, 4, &s_paintBlood);
        }
        break;
    case 36:
        wall_board(f, 66, 33, 155, 44, 4, 0, &s_paintOak);
        wall_stud(f, 91, 38.5f, 2.6f, 4, &s_paintSteel);
        wall_stud(f, 131, 38.5f, 2.6f, 4, &s_paintSteel);
        for (int i = 0; i < 2; ++i) {
            const float x = i ? 143.5f : 77.5f;
            wall_box(f, x - 5.5f, 32, x + 5.5f, 46, 6, &s_paintPlate);
            for (int k = 0; k < 6; ++k) {
                const float y = 40.0f + 4.2f * (float)k, turn = k & 1 ? 1.4f : 0.0f;
                wall_bar(f, x - 1.4f + turn, y, 7.5f, x - 1.4f + turn, y + 4.8f, 7.5f, 0.7f, 0.7f, 3,
                         &s_paintIron);
                wall_bar(f, x + 1.4f - turn, y, 8.5f - turn, x + 1.4f - turn, y + 4.8f, 8.5f - turn,
                         0.7f, 0.7f, 3, &s_paintIron);
            }
            /* An open shackle. */
            for (int k = 0; k < 9; ++k) {
                const float a = -1.2f + 0.5f * (float)k, b = a + 0.5f;
                wall_bar(f, x + 6 * cosf(a), 70 + 4.5f * sinf(a), 7 + 2.5f * sinf(a),
                         x + 6 * cosf(b), 70 + 4.5f * sinf(b), 7 + 2.5f * sinf(b), 1.5f, 1.5f, 3,
                         &s_paintIron);
            }
            wall_ball(f, x, 65.5f, 7.5f, 1.8f, 1.8f, 1.8f, &s_paintIron);
        }
        break;
    case 41:
        wall_board(f, 105, 41, 122, 59, 4, 0, &s_paintOak);
        wall_window(f, 106.5f, 42.5f, 120.5f, 57.5f, 2, 5, 3, &s_paintBronze);
        if (f->state) {
            /* It has been pressed and shines. */
            static const Dm2Paint lit = { {1.15f, 0.80f, 0.08f}, 2 }, mark = { {0.62f, 0.36f, 0.03f}, 2 };
            wall_box(f, 108, 44, 119, 56, 4.4f, &lit);
            for (int i = 0; i < 4; ++i)
                wall_box(f, 110.5f + 3.6f * (float)(i & 1), 47 + 3.6f * (float)(i / 2),
                         113 + 3.6f * (float)(i & 1), 49.5f + 3.6f * (float)(i / 2), 4.8f, &mark);
            break;
        }
        wall_box(f, 108, 44, 119, 56, 2.2f, &s_paintBlack);
        wall_box(f, 109.5f, 46, 117.5f, 54, 5.5f, &s_paintBronze);
        for (int i = 0; i < 4; ++i)
            wall_box(f, 110.5f + 3.6f * (float)(i & 1), 47 + 3.6f * (float)(i / 2),
                     113 + 3.6f * (float)(i & 1), 49.5f + 3.6f * (float)(i / 2), 5.8f, &s_paintDark);
        break;
    case 42:
        wall_gears(f);
        break;
    case 114:
        wall_shop(f);
        break;
    case DM2_MODERN_BOARD:
        wall_text_board(f);
        break;
    case 45:
        wall_box(f, 102, 28, 124, 57, 3, &s_paintPlate);
        wall_studs(f, (const float[4][2]){ {104, 30.5f}, {121.5f, 30.5f}, {104, 54.5f},
                   {121.5f, 54.5f} }, 4, 1.0f, 3, &s_paintBrass);
        wall_sheet(f, (const float[4][3]){ {107, 31, 3}, {119, 31, 3}, {116, 48, 10}, {109, 48, 10} },
                   (float[3]){ 112.5f, 45, 0 }, 3, &s_paintSteel);
        wall_sheet(f, (const float[4][3]){ {107, 31, 3}, {109, 48, 10}, {109, 48, 3}, {107, 47, 3} },
                   (float[3]){ 112.5f, 45, 0 }, 3, &s_paintSteel);
        wall_sheet(f, (const float[4][3]){ {119, 31, 3}, {116, 48, 10}, {116, 48, 3}, {119, 47, 3} },
                   (float[3]){ 112.5f, 45, 0 }, 3, &s_paintSteel);
        /* Pulled, it hangs lower. */
        for (int k = 0; k < (f->state ? 17 : 11); ++k)
            for (int i = 0; i < 2; ++i) {
                const float a = 0.8f * (float)k + 3.1416f * (float)i, b = a + 0.8f;
                const float y = 46.0f + 3.0f * (float)k;
                wall_bar(f, 112 + 1.1f * cosf(a), y, 7 + 1.1f * sinf(a), 112 + 1.1f * cosf(b),
                         y + 3.2f, 7 + 1.1f * sinf(b), 1.2f, 1.2f, 4, &s_paintRope);
            }
        wall_ring(f, 112, f->state ? 87 : 67, 7, 2.4f, 2.0f, 2.0f, &s_paintRope);
        wall_ball(f, 112, f->state ? 87 : 67, 7.4f, 4.4f, 3.6f, 3.6f, &s_paintRope);
        break;
    case 63: {
        static const Dm2Paint rust = { {0.78f, 0.20f, 0.05f}, 1 };
        const Dm2Paint *plate = s_dm2gl.sixteen ? &rust : &s_paintRedPlate;
        wall_box(f, 87, 43, 136, 81, 4, plate);
        wall_window(f, 105, 38, 118, 46, 2, 5, 2, plate);
        wall_studs(f, (const float[4][2]){ {90, 46}, {133, 46}, {90, 78}, {133, 78} }, 4, 1.3f, 4,
                   &s_paintSteel);
        wall_ring(f, 111.5f, 61.5f, 4.5f, 15, 15, 1.2f, &s_paintBrass);
        if (f->state < 2) {
            /* An eyeball under its lids, with a dark seam where they meet. */
            wall_ball(f, 111.5f, 61.5f, 3, 13.4f, 13.4f, 15, &globe);
            wall_ball(f, 111.5f, 62, 3, 13.55f, 0.55f, 15.15f, &s_paintBlack);
        } else {
            /* It opens (2, 3), looks ahead (4), to its sides (5, 6), or is
             * an empty socket (7). */
            static const Dm2Paint white = { {1.55f, 1.55f, 1.60f}, 1 }, iris = { {0.95f, 0.03f, 0.02f}, 1 };
            static const float look[8] = { 0, 0, 0, 0, 0, -6.0f, 6.0f, 0 };
            const int step = f->state & 7;
            const float x = 111.5f + look[step], apart = step == 2 ? 7.6f : step == 3 ? 9.0f : 9.8f;
            const float front = 3 + 13 * sqrtf(1 - look[step] * look[step] / 158);
            wall_ball(f, 111.5f, 61.5f, 3, 12.6f, 12.6f, step == 7 ? 4 : 13, step == 7 ? &s_paintBlack : &white);
            if (step != 7) {
                wall_ball(f, x, 61.5f, front - 1.4f, 4.7f, 4.9f, 2.6f, &iris);
                wall_ball(f, x, 61.5f, front + 0.4f, 2.1f, 2.5f, 1.3f, &s_paintBlack);
            }
            wall_ball(f, 111.5f, 61.5f - apart, 3, 13.2f, 5.4f, 13.8f, &globe);
            wall_ball(f, 111.5f, 61.5f + apart + 0.6f, 3, 13.0f, 5.0f, 13.6f, &globe);
        }
        for (int i = 0; i < 2; ++i) {
            const float x = i ? 128.5f : 94.5f;
            wall_bar(f, x, 48, 8, x, 75, 8, 1.8f, 1.8f, 3, &s_paintSteel);
            wall_bar(f, x, 49, 3, x, 49, 8.5f, 2, 2, 3, &s_paintSteel);
            wall_bar(f, x, 74, 3, x, 74, 8.5f, 2, 2, 3, &s_paintSteel);
        }
        break;
    }
    case 73:
        wall_box(f, 102, 42, 119, 68, 3, &s_paintPlate);
        wall_ring(f, 110.5f, 53, 3, 3.4f, 3.4f, 0.8f, &s_paintSteel);
        wall_keyhole(f, 110.5f, 52, 1.8f, 3);
        break;
    case 97:
        wall_board(f, 102, 53, 119, 86, 4, 1, &s_paintOak);
        wall_window(f, 103, 54, 118, 69, 1.8f, 5.5f, 4, &s_paintBronze);
        wall_board(f, 105, 56, 116, 67, 4.6f, 1, &s_paintOak);
        wall_window(f, 103, 70, 118, 85, 1.8f, 5.5f, 4, &s_paintBronze);
        wall_board(f, 105, 72, 116, 83, 4.6f, 1, &s_paintOak);
        wall_bar(f, 105.5f, 72.5f, 4.6f, 115.5f, 82.5f, 4.6f, 1.0f, 1.0f, 4, &s_paintOak);
        wall_bar(f, 115.5f, 72.5f, 4.6f, 105.5f, 82.5f, 4.6f, 1.0f, 1.0f, 4, &s_paintOak);
        wall_keyhole(f, 110.5f, 59.5f, 1.8f, 4.6f);
        break;
    case 111:
        wall_board(f, 103, 42, 118, 58, 4, 1, &s_paintOak);
        wall_studs(f, (const float[4][2]){ {105, 44}, {116, 44}, {105, 56}, {116, 56} }, 4, 0.9f, 4,
                   &s_paintBrass);
        wall_keyhole(f, 110.5f, 47.5f, 1.8f, 4);
        break;
    case 116: {
        /* The rising sun. */
        static const float rays[][6] = { {108, 62, 111, 45, 115, 62}, {99, 63, 106, 46, 104, 62},
            {119, 62, 118, 46, 124, 63}, {92, 66, 88, 45, 99, 63}, {124, 63, 135, 45, 131, 66},
            {90, 68, 76, 47, 95, 65}, {128, 65, 146, 47, 133, 68}, {87, 76, 77, 58, 92, 67},
            {131, 67, 146, 58, 136, 76}, {84, 83, 75, 67, 90, 75}, {133, 75, 148, 67, 139, 83} };
        const float frame_[6][2] = { {1, 0}, {1, 7}, {0.93f, 9}, {0.84f, 8}, {0.78f, 4}, {0, 4} };
        wall_boss(f, 111.5f, 64, 44.5f, 28, frame_, 5, 16, 1, &s_paintOak);
        wall_boss(f, 111.5f, 64, 44.5f, 28, frame_ + 4, 2, 16, 1, &blue);
        for (int i = 0; i < (int)SDL_arraysize(rays); ++i)
            wall_plate(f, (const float[3][2]){ {rays[i][0], rays[i][1]}, {rays[i][2], rays[i][3]},
                       {rays[i][4], rays[i][5]} }, 3, 4, 5.4f, 1.0f, 3, 0, &s_paintGold);
        for (int i = 0; i < 14; ++i) {
            const float a = 3.1416f * (float)i / 14, b = 3.1416f * (float)(i + 1) / 14;
            const float s0[4][3] = { {111.5f - 21 * cosf(a), 85 - 23 * sinf(a), 4},
                {111.5f - 21 * cosf(b), 85 - 23 * sinf(b), 4}, {111.5f - 10 * cosf(b), 85 - 11 * sinf(b), 8.5f},
                {111.5f - 10 * cosf(a), 85 - 11 * sinf(a), 8.5f} };
            const float s1[4][3] = { {s0[3][0], s0[3][1], 8.5f}, {s0[2][0], s0[2][1], 8.5f},
                {111.5f, 85, 9.5f}, {111.5f, 85, 9.5f} };
            wall_sheet(f, s0, (float[3]){ 111.5f, 85, -40 }, 3, &s_paintGold);
            wall_sheet(f, s1, (float[3]){ 111.5f, 85, -40 }, 3, &s_paintGold);
        }
        wall_bar(f, 111.5f, 69, 9, 111.5f, 78, 11.5f, 1.2f, 2.0f, 3, &s_paintGold);
        wall_bar(f, 106, 82, 9.8f, 117, 82, 9.8f, 0.6f, 0.6f, 3, &s_paintBronze);
        for (int i = 0; i < 2; ++i) {
            const float s = i ? 1.0f : -1.0f;
            wall_bar(f, 111.5f + 2.5f * s, 71, 9.6f, 111.5f + 10 * s, 69, 7.8f, 1.0f, 0.8f, 3,
                     &s_paintGold);
            wall_ball(f, 111.5f + 6 * s, 73, 8.4f, 2.4f, 1.1f, 1.0f, &s_paintDark);
        }
        break;
    }
    case 118: {
        const Dm2Paint *pane = s_dm2gl.sixteen ? &s_paintSage : &disc;
        wall_boss(f, 111, 63.5f, 23, 23, (const float[4][2]){ {1, 0}, {1, 2}, {0.95f, 3}, {0, 3} }, 4,
                  36, 0, pane);
        for (int i = 1; i < 4; ++i)
            wall_ring(f, 111, 63.5f, 2.6f, 5.2f * (float)i, 5.2f * (float)i, 0.8f, pane);
        for (int k = 0; k < (f->state > 4 ? 4 : f->state); ++k) {
            /* One quarter after another becomes a piece of a starry sky. */
            static const float turn[4] = { 3.14159f, 4.71239f, 0, 1.5708f };
            static const Dm2Paint night = { {0.01f, 0.05f, 0.30f}, 2 }, cloud = { {0.04f, 0.26f, 0.95f}, 2 };
            static const Dm2Paint star = { {0.65f, 1.25f, 1.6f}, 2 };
            float arc[9][2] = { {111, 63.5f} };
            for (int i = 0; i < 8; ++i) {
                arc[i + 1][0] = 111 + 21.5f * cosf(turn[k] + 0.2244f * (float)i);
                arc[i + 1][1] = 63.5f + 21.5f * sinf(turn[k] + 0.2244f * (float)i);
            }
            wall_plate(f, arc, 9, 3, 3.5f, 0.1f, 3, 0, &night);
            for (int i = 0; i < 14; ++i) {
                const float a = turn[k] + 0.14f + 0.095f * (float)i, r = 6 + 0.95f * (float)i;
                wall_bar(f, 111 + r * cosf(a), 63.5f + r * sinf(a), 3.4f, 111 + (r + 1.3f) * cosf(a + 0.1f),
                         63.5f + (r + 1.3f) * sinf(a + 0.1f), 3.4f, 1.3f - 0.05f * (float)i, 1.2f - 0.05f * (float)i, 3, &cloud);
            }
            for (int i = 0; i < 9; ++i) {
                const float a = turn[k] + 0.12f + 1.33f * hash3(i, k, 7, 211), r = 4 + 16 * hash3(i, k, 7, 212);
                wall_ball(f, 111 + r * cosf(a), 63.5f + r * sinf(a), 3.7f, i % 3 ? 0.55f : 1.0f, i % 3 ? 0.55f : 1.0f, 0.5f, &star);
            }
        }
        wall_box(f, 110.2f, 43, 111.8f, 84, 3.8f, &s_paintDark);
        wall_box(f, 91, 62.7f, 131, 64.3f, 3.8f, &s_paintDark);
        wall_ring(f, 111, 63.5f, 4, 24, 24, 3.4f, &s_paintGold);
        /* Bands wind around the ring. */
        for (int i = 0; i < 60; ++i) {
            const float a = 0.10472f * (float)i, b = a + 0.10472f, w = 4.0f;
            const float ra = 24 + 3.3f * cosf(w * a), rb = 24 + 3.3f * cosf(w * b);
            wall_bar(f, 111 + ra * cosf(a), 63.5f + ra * sinf(a), 4 + 3.3f * sinf(w * a),
                     111 + rb * cosf(b), 63.5f + rb * sinf(b), 4 + 3.3f * sinf(w * b), 1.3f, 1.3f, 3,
                     &s_paintBrass);
        }
        break;
    }
    default:
        break;
    }
}

/* ---- The battlements ---- */

static void wall_timbers(const DM2_ModernFixture *f)
{
    /* The Amiga and FM Towns editions have no mask there but an opening with
     * three posts under a rail, between long slabs of pale stone. */
    static const Dm2Paint pale = { {1.05f, 1.05f, 1.0f}, 0 }, wood = { {0.95f, 0.30f, 0.055f}, 0 };
    wall_box(f, 32.2f, 40.2f, 91, 54, 5, &pale);
    wall_box(f, 133, 40.2f, 191.8f, 54, 5, &pale);
    wall_box(f, 91, 40.4f, 133, 73, 2.2f, &s_paintDark);
    wall_box(f, 88, 53.5f, 91.5f, 74, 4.4f, &pale);
    wall_box(f, 132.5f, 53.5f, 136, 74, 4.4f, &pale);
    wall_box(f, 88, 72.5f, 136, 76, 5, &pale);
    for (int i = -1; i < 2; ++i)
        wall_box(f, 110.1f + 13.8f * (float)i, 46, 113.9f + 13.8f * (float)i, 73, 4, &wood);
    wall_box(f, 91, 42, 133, 46.6f, 5, &wood);
}

static void wall_strokes(const DM2_ModernFixture *f, const float (*at)[2], int count, int closed,
                         float out, float r, const Dm2Paint *paint);

/* A horned mask under the coping, once on every square of the parapet, and
 * four flat stones on top. They are painted into the walls of GRAPHICSSET 4. */
static void wall_parapet(const DM2_ModernFixture *f)
{
    static const Dm2Paint gray = { {0.68f, 0.66f, 0.58f}, 3 }, dark = { {0.10f, 0.095f, 0.085f}, 3 };
    static const Dm2Paint horn = { {0.50f, 0.44f, 0.34f}, 3 };
    static const float shield[][2] = { {94, 46}, {130, 46}, {130.5f, 67}, {125.5f, 76}, {112, 87},
                                       {98.5f, 76}, {93.5f, 67} };
    static const float brow[][2] = { {112, 60}, {99.5f, 53.5f}, {99, 50}, {106, 52}, {112, 55},
                                     {118, 52}, {125, 50}, {124.5f, 53.5f} };
    if (s_dm2gl.sixteen) {
        wall_timbers(f);
        return;
    }
    for (int i = 0; i < 4; ++i)
        wall_box(f, 32.4f + 40 * (float)i, 40.2f, 71.6f + 40 * (float)i, 45.6f, 5, &gray);
    /* It lies on a dark shield with a raised edge. The horns curl over the
     * coping above it. */
    wall_plate(f, shield, 7, -1, 3, 1.4f, 3, 0, &dark);
    wall_strokes(f, shield, 7, 1, 3.4f, 0.75f, &gray);
    for (int i = 0; i < 2; ++i) {
        const float s = i ? 1.0f : -1.0f;
        const float coil[8][4] = { {112 + 1.5f * s, 51.5f, 8, 2.6f}, {112 + 7 * s, 51.5f, 9, 3.3f},
            {112 + 13 * s, 49.5f, 9, 3.3f}, {112 + 16 * s, 45, 9, 2.9f}, {112 + 13.5f * s, 41, 9, 2.4f},
            {112 + 8.5f * s, 40.6f, 9.5f, 1.9f}, {112 + 6.4f * s, 43.6f, 10, 1.4f}, {112 + 9.0f * s, 45.8f, 10.5f, 0.6f} };
        wall_limb(f, coil, 8, &horn);
        for (int k = 0; k < 7; ++k)
            for (int n = 0; n < 3; ++n) {
                const float t = ((float)n + 0.5f) / 3, d = 0.03f;
                float a[4], b[4];
                for (int m = 0; m < 4; ++m) {
                    a[m] = coil[k][m] + (t - d) * (coil[k + 1][m] - coil[k][m]);
                    b[m] = coil[k][m] + (t + d) * (coil[k + 1][m] - coil[k][m]);
                }
                wall_bar(f, a[0], a[1], a[2], b[0], b[1], b[2], a[3] + 0.35f, b[3] + 0.35f, 3, &dark);
            }
    }
    wall_box(f, 107.5f, 40.4f, 116.5f, 45, 7.5f, &horn);
    if (s_dm2gl.mask_count < DM2_MASKS) {
        /* The sculpted mask, file 215. */
        DM2_ModernBody *body = &s_dm2gl.masks[s_dm2gl.mask_count];
        float at[3];
        wall_at(f, 112, 89, 3.0f, at);
        *body = (DM2_ModernBody){ .model = 215, .x = at[0], .y = at[1], .z = at[2],
            .turn = f->wall == 1 ? 3.1415927f : f->wall == 2 ? -1.5707963f : 1.5707963f,
            .size = 33.5f * 125.4f / 160.0f, .tint = { 1.6f, 1.57f, 1.45f } };
        if (dm2_modern_body_known(body)) { ++s_dm2gl.mask_count; return; }
    }
    /* Cheeks, forehead and chin. */
    wall_ball(f, 112, 62, 3, 10.5f, 13, 6, &gray);
    wall_ball(f, 112, 75, 4, 4, 5.5f, 4, &gray);
    wall_plate(f, brow, 8, 6, 9.4f, 1, 3, 0, &gray);
    wall_bar(f, 112, 55, 9, 112, 66, 13, 1.3f, 2.4f, 3, &gray);
    wall_ball(f, 112, 70.4f, 7.4f, 4.6f, 2.0f, 1.2f, &s_paintDark);
    wall_bar(f, 105, 69, 7, 112, 73.4f, 9, 0.9f, 1.3f, 3, &gray);
    wall_bar(f, 112, 73.4f, 9, 119, 69, 7, 1.3f, 0.9f, 3, &gray);
    for (int i = 0; i < 2; ++i) {
        const float s = i ? 1.0f : -1.0f;
        wall_ball(f, 112 + 5.4f * s, 60, 7.4f, 3.0f, 1.5f, 2, &s_paintDark);
        wall_bar(f, 112 + 2.6f * s, 62.6f, 8.4f, 112 + 9 * s, 59.4f, 6.6f, 0.9f, 0.7f, 3, &gray);
        wall_bar(f, 112 + 8.6f * s, 63, 5.6f, 112 + 5.4f * s, 71.5f, 7, 1.7f, 1.2f, 3, &gray);
        wall_bar(f, 112 + 2.2f * s, 69.2f, 8.4f, 112 + 2.0f * s, 71.6f, 8.8f, 0.6f, 0.1f, 3, &s_paintBone);
    }
}
