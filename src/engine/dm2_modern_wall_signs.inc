/* Part of dm2_modern_fixtures.inc: the signs in front of the shops of map 16,
 * the ram's head (9/23) and the two square plates (9/29, 9/43). */

/* Strokes of one width along a line, such as a hem or an inlaid edge. */
static void wall_strokes(const DM2_ModernFixture *f, const float (*at)[2], int count, int closed,
                         float out, float r, const Dm2Paint *paint)
{
    for (int i = 0; i + !closed < count; ++i) {
        const float *p = at[i], *q = at[(i + 1) % count];
        wall_bar(f, p[0], p[1], out, q[0], q[1], out, r, r, 3, paint);
    }
}

static void wall_sword(const DM2_ModernFixture *f)
{
    static const float blade[5][2] = { {118, 43.7f}, {120, 47.3f}, {84.2f, 67.2f}, {79.5f, 68}, {82.6f, 64.2f} };
    static const Dm2Paint red = { {0.60f, 0.02f, 0.02f}, 3 };
    wall_plate(f, blade, 5, 4, 6, 1.2f, 3, 0, &s_paintSteel);
    wall_bar(f, 118, 46, 5.8f, 88, 62.8f, 5.8f, 0.5f, 0.5f, 3, &s_paintPlate);
    wall_bar(f, 116.6f, 41, 5.5f, 121.6f, 50, 5.5f, 1.4f, 1.4f, 3, &red);
    wall_ball(f, 116.4f, 40.6f, 5.5f, 1.9f, 1.9f, 1.9f, &s_paintSteel);
    wall_ball(f, 121.8f, 50.4f, 5.5f, 1.9f, 1.9f, 1.9f, &s_paintSteel);
    wall_bar(f, 119, 45.5f, 5.5f, 127.5f, 40.7f, 5.5f, 1.5f, 1.3f, 3, &red);
    for (int i = 0; i < 4; ++i) {
        const float t = 0.2f + 0.2f * (float)i;
        wall_ball(f, 119 + 8.5f * t, 45.5f - 4.8f * t, 5.5f, 1.8f, 1.8f, 1.8f, i & 1 ? &red : &s_paintSteel);
    }
    wall_ball(f, 128.8f, 40, 5.5f, 2.3f, 2.3f, 2.1f, &s_paintSteel);
}

static void wall_shield(const DM2_ModernFixture *f)
{
    static const float edge[10][2] = { {-11.5f, -9}, {-7, -13}, {0, -14.5f}, {7, -13}, {11.5f, -9}, {11.5f, 2},
                                       {7.5f, 10}, {0, 14.5f}, {-7.5f, 10}, {-11.5f, 2} };
    static const float field[6][2] = { {114, 45.5f}, {114, 54.7f}, {110.8f, 61.5f}, {104.5f, 65.3f},
                                       {98.4f, 61.8f}, {97, 59} };
    static const Dm2Paint red = { {0.62f, 0.02f, 0.02f}, 3 }, pale = { {0.46f, 0.43f, 0.36f}, 1 };
    float rim[10][2], inner[10][2];
    for (int i = 0; i < 10; ++i) {
        rim[i][0] = 104.5f + edge[i][0];
        rim[i][1] = 53 + edge[i][1];
        inner[i][0] = 104.5f + 0.84f * edge[i][0];
        inner[i][1] = 53 + 0.84f * edge[i][1];
    }
    wall_plate(f, rim, 10, 4, 6.2f, 1.0f, 3, 0, &s_paintSteel);
    wall_plate(f, inner, 10, 6, 7, 3.0f, 3, 0, &pale);
    wall_plate(f, field, 6, 6.6f, 7.5f, 0.6f, 3, 0, &red);
    for (int i = 0; i < 10; ++i) wall_ball(f, 104.5f + 0.92f * edge[i][0], 53 + 0.92f * edge[i][1], 6.2f, 0.7f, 0.7f, 0.6f, &s_paintPlate);
}

static void wall_mug(const DM2_ModernFixture *f)
{
    static const Dm2Paint foam = { {1.95f, 1.60f, 1.30f}, 3 }, beer = { {1.50f, 0.78f, 0.48f}, 3 };
    static const Dm2Paint glass = { {0.95f, 0.98f, 0.92f}, 3 };
    wall_bar(f, 105, 62, 5, 105, 44, 5, 7.4f, 6.4f, 4, &beer);
    for (int i = 0; i < 2; ++i)
        wall_bar(f, 105, i ? 60.5f : 48.5f, 5, 105, i ? 58.3f : 46.3f, 5, i ? 7.8f : 7.1f, i ? 7.7f : 7.0f, 3, &glass);
    wall_ring(f, 112.8f, 52.5f, 6, 3.6f, 5, 1.1f, &glass);
    for (int i = 0; i < 7; ++i)
        wall_ball(f, 98.8f + 2.1f * (float)i, 43.4f - (i & 1 ? 1.1f : 0) + (i == 1 ? 1.5f : 0), 7 + (i & 1 ? 1.5f : 0),
                  2.5f, i == 1 ? 3.6f : 2.3f, 2.6f, &foam);
}

static void wall_tunic(const DM2_ModernFixture *f)
{
    static const Dm2Paint cloth = { {0.07f, 0.06f, 0.42f}, 4 }, hem = { {0.60f, 0.58f, 0.60f}, 4 };
    for (int side = 0; side < 2; ++side) {
        const float s = side ? 1.0f : -1.0f;
        const float body[5][2] = { {104.8f, 45}, {104.8f + 5 * s, 37.5f}, {104.8f + 9 * s, 39}, {104.8f + 8.5f * s, 65}, {104.8f, 65.4f} };
        const float sleeve[6][2] = { {104.8f + 5 * s, 37.5f}, {104.8f + 13 * s, 40.5f}, {104.8f + 17 * s, 49.5f},
                                     {104.8f + 14 * s, 51.5f}, {104.8f + 10.5f * s, 48.5f}, {104.8f + 8.5f * s, 50} };
        const float edge[9][2] = { {104.8f, 45.2f}, {104.8f + 5 * s, 37.5f}, {104.8f + 13 * s, 40.5f}, {104.8f + 17 * s, 49.5f},
                                   {104.8f + 14 * s, 51.5f}, {104.8f + 10.5f * s, 48.5f}, {104.8f + 8.7f * s, 50},
                                   {104.8f + 8.7f * s, 65.2f}, {104.8f, 65.6f} };
        wall_plate(f, body, 5, 4, 5.6f, 1.5f, 3, 0, &cloth);
        wall_plate(f, sleeve, 6, 4, 5.5f, 1.5f, 3, 0, &cloth);
        wall_strokes(f, edge, 9, 0, 5.1f, 0.7f, &hem);
        /* Folds in the cloth. */
        for (int i = 0; i < 2; ++i)
            wall_bar(f, 104.8f + (2.3f + 3.4f * (float)i) * s, 64, 5.0f, 104.8f + (3 + 2 * (float)i) * s,
                     49 - 3 * (float)i, 4.7f, 1.3f, 0.5f, 3, &cloth);
    }
}

/* The pole, the straps and the board of a signpost, with what the shop sells. */
static void wall_signpost(const DM2_ModernFixture *f)
{
    static const float bend[][2] = { {144, 121}, {144, 38}, {142, 31}, {137, 27.5f},
                                     {130, 26.5f}, {76, 26.5f} };
    for (int i = 0; i + 1 < (int)SDL_arraysize(bend); ++i)
        wall_bar(f, bend[i][0], bend[i][1], 3, bend[i + 1][0], bend[i + 1][1], 3, 2.2f, 2.2f, 4,
                 &s_paintOak);
    for (int i = 0; i < 2; ++i) {
        const float x = i ? 121.0f : 89.0f;
        wall_bar(f, x, 24, 3, x, 36, 3, 1.5f, 1.5f, 3, &s_paintSteel);
        wall_bar(f, x - 2, 26.5f, 3, x + 2, 26.5f, 3, 3.1f, 3.1f, 3, &s_paintSteel);
    }
    for (int i = 0; i < 3; ++i) {
        const float y = 34 + 13.4f * (float)i, a = i == 1 ? 1.2f : 0, b = i == 2 ? 1.0f : 0;
        const float plank[8][2] = { {76 + a, y + 0.5f}, {90, y + 0.2f}, {118, y + 0.6f}, {135 - b, y + 0.2f},
                                    {134.4f + a, y + 12.6f}, {112, y + 13}, {94, y + 12.7f}, {76.5f - b, y + 13} };
        wall_plate(f, plank, 8, 1, 4, 0.9f, 4, 0, &s_paintOak);
    }
    if (f->type == 51) wall_shield(f);
    else if (f->type == 89) wall_sword(f);
    else if (f->type == 90) wall_mug(f);
    else wall_tunic(f);
}

static void wall_ram(const DM2_ModernFixture *place)
{
    /* How far each of its four states has thrust out, from the side pictures. */
    static const float thrust[4] = { 0, 11, 43, 55 };
    const float reach = thrust[place->state & 3];
    DM2_ModernFixture head = *place;
    const DM2_ModernFixture *f = &head;
    static const Dm2Paint bronze = { {0.95f, 0.42f, 0.05f}, 3 }, red = { {0.40f, 0.045f, 0.02f}, 3 };
    static const Dm2Paint horn = { {0.74f, 0.71f, 0.58f}, 3 };
    static const Dm2Paint glow = { {0.75f, 0.01f, 0.01f}, 2 }, ice = { {0.05f, 0.45f, 1.1f}, 2 };
    const Dm2Paint *mask = s_dm2gl.sixteen ? &red : &bronze, *eye = s_dm2gl.sixteen ? &ice : &glow;
    /* A horn from its root, out over the top, round and out to its point. */
    static const float turn[9][4] = { {7, 54, 4, 5.4f}, {15, 49, 6, 5.3f}, {25, 48.5f, 7, 5.0f}, {32, 55, 7, 4.6f},
        {31, 65, 7, 4.1f}, {23.5f, 69.5f, 8, 3.5f}, {17, 64, 10, 2.9f}, {20, 57, 12.5f, 2.2f}, {29, 54, 15, 0.5f} };
    enum { STEPS = 64 };
    head.out += reach / 160.0f;
    if (reach > 0) {
        /* The shaft in its collar. */
        wall_bar(place, 112, 63, -2, 112, 63, reach + 6, 7.6f, 7.6f, 3, mask);
        wall_bar(place, 112, 63, -2, 112, 63, 4, 10.5f, 10.5f, 3, &horn);
        wall_bar(place, 112, 63, 4, 112, 63, 5.5f, 10.5f, 8.4f, 3, &horn);
    }
    wall_ball(f, 112, 54, 4, 7.5f, 8.5f, 7, mask);
    wall_ball(f, 112, 58.5f, 5, 14, 9, 8, mask);
    wall_bar(f, 112, 60, 6, 112, 79, 10, 9, 4.4f, 3, mask);
    wall_ball(f, 112, 79.5f, 10, 4.6f, 3.6f, 4.4f, mask);
    wall_bar(f, 112, 52, 12, 112, 76, 14.2f, 1.6f, 1.2f, 3, mask);
    for (int side = 0; side < 2; ++side) {
        const float s = side ? 1.0f : -1.0f;
        float last[4] = { 0 };
        wall_bar(f, 112 + 2 * s, 61.5f, 14.5f, 112 + 12 * s, 55.5f, 9, 1.5f, 1.3f, 3, mask);
        wall_ball(f, 112 + 6.6f * s, 61, 11.6f, 2.7f, 1.7f, 1.7f, &s_paintDark);
        wall_ball(f, 112 + 6.4f * s, 61, 12.5f, 1.4f, 1.0f, 1.0f, eye);
        wall_bar(f, 112 + 8 * s, 64.5f, 10, 112 + 3.6f * s, 76, 12, 1.5f, 0.8f, 3, mask);
        wall_ball(f, 112 + 1.9f * s, 79, 14.1f, 0.8f, 1.1f, 0.6f, &s_paintDark);
        for (int i = 0; i <= STEPS; ++i) {
            const float t = 8.0f * (float)i / STEPS;
            const int k = t >= 7.999f ? 7 : (int)t;
            const float u = t - (float)k;
            float now[4];
            for (int n = 0; n < 4; ++n) {
                const float a = turn[k ? k - 1 : 0][n], b = turn[k][n], c = turn[k + 1][n], d = turn[k < 7 ? k + 2 : 8][n];
                now[n] = b + 0.5f * u * (c - a + u * (2 * a - 5 * b + 4 * c - d + u * (3 * (b - c) + d - a)));
            }
            /* The ridges of its growth. */
            if (i) wall_bar(f, 112 + last[0] * s, last[1], last[2], 112 + now[0] * s, now[1], now[2],
                            last[3] * (i & 1 ? 1.06f : 0.86f), fmaxf(0.1f, now[3]) * (i & 1 ? 0.86f : 1.06f), 3, &horn);
            memcpy(last, now, sizeof(last));
        }
    }
}

/* 29: red enamel in a yellow edge, with a window in it. */
static void wall_red_plate(const DM2_ModernFixture *f)
{
    static const Dm2Paint red = { {0.72f, 0.01f, 0.01f}, 3 }, yellow = { {1.25f, 0.95f, 0.06f}, 1 };
    static const float window[6][2] = { {105, 38}, {113, 38}, {117.5f, 43}, {117.5f, 50.5f}, {110, 50.5f}, {105, 46} };
    static const float outer[4][2] = { {103.4f, 36.4f}, {119.6f, 36.4f}, {119.6f, 52.6f}, {103.4f, 52.6f} };
    static const float piece[6][4][2] = {
        { {103, 36}, {120, 36}, {120, 38}, {103, 38} }, { {103, 50.5f}, {120, 50.5f}, {120, 53}, {103, 53} },
        { {103, 37}, {105, 37}, {105, 52}, {103, 52} }, { {117.5f, 37}, {120, 37}, {120, 52}, {117.5f, 52} },
        { {113, 37.5f}, {118.5f, 37.5f}, {118.5f, 44}, {117.5f, 43} }, { {104, 45}, {110, 50.5f}, {109, 51.5f}, {104, 51.5f} } };
    wall_box(f, 103.5f, 36.5f, 119.5f, 52.5f, 1.3f, &s_paintBlack);
    for (int i = 0; i < 6; ++i) wall_plate(f, piece[i], 4, 0, 3, 0.05f, 3, 0, &red);
    wall_strokes(f, outer, 4, 1, 2.8f, 0.75f, &yellow);
    wall_strokes(f, window, 6, 1, 2.8f, 0.55f, &yellow);
    if (f->state) {
        /* Pressed, it is lit from behind. */
        static const Dm2Paint lit = { {1.35f, 1.15f, 0.06f}, 2 };
        wall_plate(f, window, 6, 1, 2.2f, 0.1f, 3, 0, &lit);
        wall_strokes(f, (const float[4][2]){ {109, 47.5f}, {109, 41.5f}, {114, 47}, {114, 41} }, 4, 0, 2.5f, 0.7f, &red);
        return;
    }
    for (int i = 0; i < 3; ++i)
        wall_bar(f, 109 + 2.2f * (float)i, 42, 1.3f, 109 + 2.2f * (float)i, 46.5f, 1.3f, 0.5f, 0.5f, 3, &s_paintSteel);
}

/* 43: blue enamel around a diamond of stone. */
static void wall_blue_plate(const DM2_ModernFixture *f)
{
    static const Dm2Paint blue = { {0.03f, 0.10f, 0.62f}, 3 };
    static const float diamond[4][2] = { {114.5f, 43.7f}, {121.3f, 50.5f}, {114.5f, 57.3f}, {107.7f, 50.5f} };
    static const float outer[4][2] = { {106.4f, 42.4f}, {122.6f, 42.4f}, {122.6f, 58.6f}, {106.4f, 58.6f} };
    wall_box(f, 106.5f, 42.5f, 122.5f, 58.5f, 1.3f, &s_paintGray);
    for (int i = 0; i < 4; ++i) {
        const float s = i & 1 ? 1.0f : -1.0f, t = i & 2 ? 1.0f : -1.0f;
        const float corner[5][2] = { {114.5f + 8.5f * s, 50.5f + 8.5f * t}, {114.5f, 50.5f + 8.5f * t}, {114.5f, 50.5f + 6.8f * t},
                                     {114.5f + 6.8f * s, 50.5f}, {114.5f + 8.5f * s, 50.5f} };
        wall_plate(f, corner, 5, 0, 3, 0.05f, 3, 0, &blue);
    }
    wall_strokes(f, outer, 4, 1, 2.6f, 0.8f, &blue);
    wall_strokes(f, diamond, 4, 1, 2.8f, 0.5f, &blue);
    if (f->state) wall_plate(f, diamond, 4, 1, 2.2f, 0.1f, 3, 0, &(const Dm2Paint){ {0.20f, 0.62f, 1.5f}, 2 });
    else wall_ball(f, 114.5f, 50.5f, 1.2f, 1.6f, 1.6f, 0.9f, &s_paintSteel);
}

/* The same chamber in the editions with sixteen colors: a cupboard of rusty
 * iron with four pale plates and a dim window in each post. */
static void wall_old_chamber(const DM2_ModernFixture *f)
{
    static const Dm2Paint rust = { {0.27f, 0.100f, 0.022f}, 3 }, deep = { {0.125f, 0.048f, 0.014f}, 3 };
    static const Dm2Paint orange = { {0.52f, 0.20f, 0.045f}, 0 }, pale = { {0.44f, 0.31f, 0.155f}, 3 };
    static const Dm2Paint pane = { {0.42f, 0.36f, 0.15f}, 3 }, knob = { {1.0f, 0.85f, 0.55f}, 3 };
    static const Dm2Paint hose = { {0.55f, 0.47f, 0.28f}, 3 };
    const float mid = 111.5f;
    const float back[4][2] = { {75, 13}, {148, 13}, {148, 124}, {75, 124} };
    wall_plate(f, back, 4, -13, -11, 0.5f, 3, 0, &s_paintBlack);
    for (int side = 0; side < 2; ++side) {
        const float s = side ? 1.0f : -1.0f, post = mid + 40.0f * s, wall = mid + 34.5f * s;
        const float lining[4][3] = { {wall, 13, -12}, {wall, 124, -12}, {wall, 124, 6}, {wall, 13, 6} };
        const float leaf[4][2] = { {mid + 0.4f * s, 16}, {mid + 33 * s, 16}, {mid + 33 * s, 112}, {mid + 0.4f * s, 112} };
        wall_sheet(f, lining, (const float[3]){ wall + 30 * s, 60, -4 }, 3, &deep);
        wall_plate(f, leaf, 4, -11, -6, 0.8f, 3, 0, &rust);
        for (int i = 0; i < 2; ++i) {
            const float top = i ? 61.0f : 18.5f, foot = i ? 109.0f : 56.0f;
            float edge[20][2], plate[20][2];
            /* The rust has eaten the edge of each plate. */
            for (int k = 0; k < 20; ++k) {
                static const float way[4][2] = { {0, 0}, {1, 0}, {1, 1}, {0, 1} };
                const float t = (float)(k % 5) / 5.0f, *a = way[k / 5], *b = way[(k / 5 + 1) & 3];
                const float u = a[0] + t * (b[0] - a[0]), v = a[1] + t * (b[1] - a[1]);
                const float bite = 0.6f + 1.9f * hash3(k, i, side, 221);
                const float cx = mid + 13.0f * s, cy = 0.5f * (top + foot), half = 0.5f * (foot - top);
                edge[k][0] = cx + (2 * u - 1) * 11.6f;
                edge[k][1] = cy + (2 * v - 1) * (half + 1.0f);
                plate[k][0] = cx + (2 * u - 1) * (11.4f - bite);
                plate[k][1] = cy + (2 * v - 1) * (half + 0.8f - bite);
            }
            wall_plate(f, edge, 20, -6, -5.4f, 0.2f, 3, 0, &orange);
            wall_plate(f, plate, 20, -5.4f, -4.6f, 0.3f, 3, 0, &pale);
        }
        wall_box(f, fminf(mid + 27 * s, mid + 33 * s), 16, fmaxf(mid + 27 * s, mid + 33 * s), 112, -4, &deep);
        for (int i = 0; i < 9; ++i) {
            const float y = 21.0f + 11.0f * (float)i;
            wall_stud(f, mid + 2.6f * s, y, 1.1f, -6, &deep);
            wall_stud(f, mid + 25.6f * s, y, 1.1f, -5.6f, &deep);
        }
        wall_bar(f, mid + 0.9f * s, 16, -5.5f, mid + 0.9f * s, 112, -5.5f, 0.8f, 0.8f, 3, &rust);
        wall_ball(f, mid + 29.5f * s, 46, -3, 3.2f, 2.2f, 2.2f, &knob);
        /* The post, its window and the hose that shows behind it. */
        wall_box(f, post - 5.8f, 13, post + 5.8f, 126, 8, &rust);
        wall_box(f, post - 6.6f, 9, post + 6.6f, 20, 10, &deep);
        wall_window(f, post - 4.4f, 19.5f, post + 4.4f, 55, 1.6f, 9.6f, 8.2f, &rust);
        wall_box(f, post - 2.9f, 21, post + 2.9f, 53.5f, 8.5f, &pane);
        for (int i = 0; i < 3; ++i) {
            const float x = post + (-3.2f + 3.2f * (float)i);
            wall_bar(f, x, 58, 8.2f, x, 125, 8.2f, 0.9f, 0.9f, 3, i == 1 ? &orange : &deep);
        }
        for (int i = 0; i < 10; ++i)
            wall_ball(f, post + 6.6f * s, 72 + 3.9f * (float)i, 2, 2.3f, 2.9f, 4.0f, i & 1 ? &hose : &rust);
        /* From the side: a bulging lamp over a pale plate. */
        wall_ball(f, post + 5.6f * s, 37, 2, 2.0f, 16, 6, &knob);
        wall_box(f, post + 5.8f * s - 0.5f, 62, post + 5.8f * s + 0.5f, 116, 6.5f, &pale);
    }
    wall_box(f, 72, 10, 151, 15.5f, 6, &deep);
    wall_bar(f, 74, 15.5f, 5.2f, 149, 15.5f, 5.2f, 0.7f, 0.7f, 3, &orange);
    wall_ball(f, mid, 120, -6, 33, 7.5f, 11, &deep);
    wall_ball(f, mid, 117.5f, -5.5f, 29, 5.5f, 9.5f, &rust);
}

/* 92: the chamber that a champion of the first cave sleeps in. Two doors stand
 * back in the rock between tubes of light. */
static void wall_chamber(const DM2_ModernFixture *f)
{
    static const Dm2Paint door = { {0.15f, 0.153f, 0.135f}, 3 }, dull = { {0.17f, 0.17f, 0.15f}, 1 };
    static const Dm2Paint glow = { {0.01f, 0.42f, 0.72f}, 2 }, heart = { {0.05f, 0.95f, 1.0f}, 2 };
    static const Dm2Paint glass = { {0.02f, 0.06f, 0.35f}, 1 }, rust = { {0.10f, 0.050f, 0.032f}, 3 };
    static const Dm2Paint yellow = { {1.0f, 0.68f, 0.04f}, 3 }, lamp = { {1.0f, 0.72f, 0.20f}, 2 };
    static const Dm2Paint slit = { {0.45f, 0.01f, 0.01f}, 2 };
    /* Streaks of rust under the top of the doors: x, top, foot, width. */
    static const float streak[7][4] = { {95.5f, 25, 35, 1.3f}, {102.5f, 25, 38, 1.5f}, {120.5f, 24, 52, 1.2f},
        {127.5f, 25, 39, 1.6f}, {129.5f, 82, 94, 1.3f}, {126.5f, 90, 100, 1.0f}, {110.2f, 103, 108, 1.0f} };
    const float back[4][2] = { {75, 11}, {147, 11}, {147, 122}, {75, 122} };
    if (s_dm2gl.sixteen) {
        wall_old_chamber(f);
        return;
    }
    wall_plate(f, back, 4, -31, -28, 0.5f, 3, 0, &s_paintBlack);
    for (int side = 0; side < 2; ++side) {
        const float s = side ? 1.0f : -1.0f, mid = 111.3f;
        const float wall = mid + 34.5f * s;
        const float lining[4][3] = { {wall, 11, -29}, {wall, 122, -29}, {wall, 122, 2}, {wall, 11, 2} };
        const float over = wall + 1.5f * s;
        const float skin[4][3] = { {over, 11, -29}, {over, 122, -29}, {over, 122, 2}, {over, 11, 2} };
        const float leaf[4][2] = { {mid + 0.5f * s, 21}, {mid + 23.5f * s, 23}, {mid + 23.5f * s, 110}, {mid + 0.5f * s, 110} };
        const float tube = mid + 39.5f * s, post = mid + 38.5f * s, hose = mid + 46.5f * s;
        wall_sheet(f, lining, (const float[3]){ wall + 30 * s, 60, -14 }, 3, &dull);
        wall_sheet(f, skin, (const float[3]){ wall - 30 * s, 60, -14 }, 3, &dull);
        for (int i = 0; i < 4; ++i)
            wall_bar(f, wall + 1.5f * s, 24 + 28 * (float)i, -29, wall + 1.5f * s, 24 + 28 * (float)i, 1, 1.2f, 1.2f, 3, &s_paintPlate);
        wall_plate(f, leaf, 4, -28, -21, 1.2f, 3, 0, &door);
        wall_bar(f, mid + 1.6f * s, 22, -20.5f, mid + 1.6f * s, 110, -20.5f, 0.9f, 0.9f, 3, &s_paintPlate);
        for (int i = 0; i < 2; ++i) {
            const float y = 47.5f + 31.5f * (float)i;
            wall_ring(f, mid + 16.5f * s, y, -20.8f, 2.6f, 3.3f, 0.7f, &s_paintPlate);
            wall_ball(f, mid + 16.5f * s, y, -21, 2.3f, 3.0f, 0.5f, &s_paintDark);
            wall_bar(f, mid + (25.8f + 3.6f * (float)i) * s, 14, -24 + 7 * (float)i, mid + (25.8f + 3.6f * (float)i) * s, 120,
                     -24 + 7 * (float)i, 1.5f, 1.5f, 3, &dull);
        }
        for (int i = 0; i < 5; ++i)
            wall_ball(f, mid + 4.4f * s, (const float[5]){ 29, 44, 61, 78, 94 }[i], -21, 0.8f, 2.0f, 0.5f, &s_paintDark);
        /* The tube in its blue glass, between two caps. */
        wall_bar(f, tube, 15, 6, tube, 55, 6, 4.3f, 4.3f, 3, &glass);
        wall_bar(f, tube - 0.5f * s, 15, 8.2f, tube - 0.5f * s, 55, 8.2f, 2.8f, 2.8f, 3, &glow);
        wall_bar(f, tube - 0.5f * s, 15, 10.2f, tube - 0.5f * s, 55, 10.2f, 1.1f, 1.1f, 3, &heart);
        wall_boss(f, tube, 13, 5.2f, 2.6f, (const float[4][2]){ {1, 0}, {1, 10.5f}, {0.85f, 12}, {0, 12} }, 4, 16, 1, &dull);
        wall_boss(f, tube, 57, 5.2f, 2.8f, (const float[4][2]){ {1, 0}, {1, 10.5f}, {0.85f, 12}, {0, 12} }, 4, 16, 1, &dull);
        wall_boss(f, post, 92, 4.6f, 34, (const float[4][2]){ {1, 0}, {1, 7}, {0.8f, 8}, {0, 8} }, 4, 16, 1, &s_paintBlack);
        for (int i = 0; i < 5; ++i)
            wall_boss(f, post - 2 * s, 67 + 13.2f * (float)i, 2.3f, 5.4f,
                      (const float[5][2]){ {1, 7}, {1, 10}, {0.8f, 10.6f}, {0.5f, 10.6f}, {0, 9.6f} }, 5, 16, 1, &dull);
        wall_bar(f, post + 2.6f * s, 60, 8, post + 2.6f * s, 124, 8, 0.8f, 0.8f, 3, &s_paintRust);
        /* The hose behind the post. */
        for (int i = 0; i < 11; ++i)
            wall_ball(f, hose, 56 + 4.3f * (float)i, 4, 3.5f, 2.7f, 3.6f, i & 1 ? &s_paintPlate : &dull);
        wall_ball(f, hose + 1.5f * s, 103, 5, 5.2f, 3.6f, 5, &s_paintPlate);
        wall_bar(f, hose, 104, 4, hose, 121, 4, 2.6f, 2.6f, 3, &s_paintPlate);
        for (int i = 0; i < 4; ++i) {
            const float x = mid + (11 + 4.6f * (float)i) * s;
            const float mark[4][2] = { {x - 1, 16.4f}, {x + 0.4f, 16.4f}, {x + 1.6f, 14}, {x + 0.2f, 14} };
            wall_plate(f, mark, 4, 3.5f, 4.3f, 0.1f, 3, 0, &yellow);
        }
    }
    for (int i = 0; i < 7; ++i) {
        const float *k = streak[i];
        const float mid = 0.5f * (k[1] + k[2]), half = 0.5f * (k[2] - k[1]);
        wall_ball(f, k[0], mid, -21, 0.7f * k[3], half, 0.25f, &rust);
        wall_ball(f, k[0] + 0.5f, k[1] + 0.5f * half, -21, k[3], 0.5f * half, 0.3f, &rust);
    }
    wall_ball(f, 111.3f, 117, -14, 31, 7, 13, &dull);
    wall_ball(f, 111.3f, 114.5f, -13, 27, 5.5f, 11, &rust);
    wall_bar(f, 76, 15.2f, 2, 147, 15.2f, 2, 2.0f, 2.0f, 3, &s_paintBlack);
    wall_boss(f, 111.3f, 13.3f, 6.5f, 3.3f, (const float[4][2]){ {1, -6}, {1, 5}, {0.85f, 6.5f}, {0, 6.5f} }, 4, 16, 1, &s_paintPlate);
    wall_bar(f, 107.5f, 14.3f, 6.5f, 115, 14.3f, 6.5f, 0.6f, 0.6f, 3, &slit);
    wall_ball(f, 111.3f, 17.5f, 0, 4.4f, 3.4f, 4, &lamp);
}
