/* Part of dm2_modern_crafts.inc: DM2's doors (GDAT category 14), their fittings
 * (category 11) and the posts beside them. A door is built once from its type
 * and then lifted or parted, see add_door in m11_dm2_modern.c. Places are
 * pixels of its picture, which is 96 x 88, and `out` runs towards the party.
 * The shapes follow DM2's pictures with fields 0 and 0x41. */

enum { DOOR_LEFT = 1, DOOR_RIGHT = 2 };

static const Dm2Paint s_doorSteel = { {0.25f, 0.31f, 0.34f}, 1 };
static const Dm2Paint s_doorGrate = { {0.25f, 0.29f, 0.30f}, 1 };
static const Dm2Paint s_doorMossy = { {0.135f, 0.19f, 0.155f}, 1 };
static const Dm2Paint s_doorSlate = { {0.13f, 0.155f, 0.175f}, 0 };
static const Dm2Paint s_doorRust = { {0.30f, 0.13f, 0.045f}, 0 };
static const Dm2Paint s_doorGold = { {1.55f, 0.72f, 0.03f}, 1 };
static const Dm2Paint s_doorCord = { {0.50f, 0.46f, 0.33f}, 1 };
static const Dm2Paint s_doorBand = { {0.10f, 0.065f, 0.035f}, 1 };

static const Dm2Paint s_doorBrass = { {1.05f, 0.45f, 0.06f}, 1 };

/* A spot of rust that runs down. */
static void door_streak(const DM2_ModernFixture *f, float x, float y, float tall, float wide, float out)
{
    wall_ball(f, x, y + 0.5f * tall, out, 0.6f * wide, 0.5f * tall, 0.22f, &s_doorRust);
    wall_ball(f, x + 0.2f * wide, y + 0.22f * tall, out, wide, 0.24f * tall, 0.28f, &s_doorRust);
}

/* The editions with sixteen colors have doors of pale steel with green panels,
 * red wood and no rust. */
static const Dm2Paint s_doorPale = { {0.37f, 0.37f, 0.29f}, 3 };
static const Dm2Paint s_doorGreen = { {0.095f, 0.165f, 0.135f}, 3 };
static const Dm2Paint s_doorSand = { {0.62f, 0.56f, 0.34f}, 3 };

/* 0 and 5: flat bars that cross, with a block on each crossing. */
static void door_grate(const DM2_ModernFixture *f, int type)
{
    static const float down[5] = { 3.5f, 26.5f, 48.5f, 70.5f, 92.5f };
    static const float across[5] = { 3.5f, 22.5f, 42.0f, 62.0f, 82.0f };
    /* The grate with the skull is brown in the caves of sixteen colors. */
    static const Dm2Paint brown = { {0.33f, 0.215f, 0.09f}, 3 };
    const Dm2Paint *paint = s_dm2gl.sixteen ? (type == 5 ? &brown : &s_doorPale) : type == 5 ? &s_doorMossy : &s_doorGrate;
    for (int i = 0; i < 5; ++i) {
        const float x = down[i];
        const float bar[5][2] = { {x - 2.2f, 0}, {x + 2.2f, 0}, {x + 2.2f, 85}, {x, 88}, {x - 2.2f, 85} };
        wall_plate(f, bar, 5, -1.2f, 1.4f, 0.6f, 3, 1, paint);
        door_plate(f, 0, across[i] - 2.3f, 96, across[i] + 2.3f, 0.6f, 2.8f, 0.7f, 3, 0, paint);
    }
    for (int i = 0; i < 25; ++i) {
        const float x = down[i % 5], y = across[i / 5];
        if (type == 5 && i == 12) continue;
        door_plate(f, x - 3.4f, y - 3.4f, x + 3.4f, y + 3.4f, 1, 4.2f, 0.9f, 3, 0, paint);
        wall_stud(f, x, y, 1.3f, 4.1f, &s_doorSteel);
    }
    for (int i = 0; i < 16; ++i) {
        /* Rust gathers under the crossings. */
        const float x = down[i % 5] + 2.0f * sinf(5.1f * (float)i), y = across[(i * 7 / 5) % 5] + 3.0f;
        door_streak(f, x, y, 5 + 4 * sinf(2.3f * (float)i), 1.0f, 2.0f);
    }
    if (type != 5) return;
    /* The skull in the middle: a scowling relief of stone or cast iron whose
     * upper teeth hang free, on a plate that moss runs down. */
    {
        const int old = s_dm2gl.sixteen;
        const Dm2Paint bone = old ? (Dm2Paint){ {0.47f, 0.33f, 0.11f}, 3 } : (Dm2Paint){ {0.25f, 0.27f, 0.235f}, 3 };
        const Dm2Paint plate = old ? (Dm2Paint){ {0.20f, 0.105f, 0.032f}, 3 } : (Dm2Paint){ {0.13f, 0.155f, 0.15f}, 3 };
        const Dm2Paint moss = old ? (Dm2Paint){ {0.03f, 0.15f, 0.02f}, 3 } : (Dm2Paint){ {0.045f, 0.17f, 0.075f}, 3 };
        static const Dm2Paint hollow = { {0.02f, 0.02f, 0.02f}, 0 };
        /* Drips of moss: x, top, foot. */
        static const float drip[9][3] = { {32.5f, 27, 51}, {34.5f, 26.5f, 34}, {38, 26.5f, 30}, {43, 26.5f, 29},
            {56, 26.5f, 32}, {59.5f, 26.5f, 29}, {63.5f, 26.5f, 36}, {34, 50, 57}, {48, 57, 60} };
        door_plate(f, 30, 24.5f, 67, 59.5f, -1.4f, 3.2f, 1.3f, 3, 0, &plate);
        for (int i = 0; i < 9; ++i) {
            const float *k = drip[i];
            wall_ball(f, k[0], k[1] + 1.2f, 3.2f, 1.9f, 1.6f, 0.5f, &moss);
            wall_ball(f, k[0] + 0.2f, 0.5f * (k[1] + k[2]), 3.2f, 0.8f, 0.5f * (k[2] - k[1]), 0.5f, &moss);
        }
        wall_ball(f, 48.3f, 35.5f, 2.6f, 14.4f, 8.4f, 5.6f, &bone);
        wall_ball(f, 48.3f, 42, 2.6f, 12.6f, 7.0f, 4.8f, &bone);
        wall_ball(f, 48.3f, 48, 2.6f, 7.4f, 5.6f, 5.0f, &bone);
        for (int side = 0; side < 2; ++side) {
            const float s = side ? 1.0f : -1.0f;
            const float eye[6][2] = { {48.3f + 2.6f * s, 41.2f}, {48.3f + 6.0f * s, 38.6f}, {48.3f + 11.2f * s, 35.4f},
                {48.3f + 11.6f * s, 39.2f}, {48.3f + 8.6f * s, 43.4f}, {48.3f + 4.4f * s, 43.8f} };
            wall_ball(f, 48.3f + 10.2f * s, 46, 2.8f, 2.7f, 3.0f, 3.2f, &bone);
            wall_plate(f, eye, 6, 2, 8.0f, 0.4f, 3, 0, &hollow);
            /* The brows slope to the nose. */
            wall_bar(f, 48.3f + 1.2f * s, 40.6f, 8.0f, 48.3f + 6.2f * s, 37.2f, 7.9f, 1.9f, 1.5f, 3, &bone);
            wall_bar(f, 48.3f + 6.2f * s, 37.2f, 7.9f, 48.3f + 12.6f * s, 33.8f, 5.0f, 1.5f, 1.0f, 3, &bone);
            wall_bar(f, 48.3f + 5.0f * s, 45.4f, 7.3f, 48.3f + 11.6f * s, 43.4f, 5.0f, 1.3f, 1.2f, 3, &bone);
            wall_ball(f, 48.3f + 1.5f * s, 47.2f, 7.2f, 1.1f, 2.1f, 1.0f, &hollow);
            wall_bar(f, 48.3f + 5.6f * s, 49, 5.4f, 48.3f + 4.9f * s, 54.5f, 5.0f, 1.6f, 0.7f, 3, &bone);
        }
        for (int i = 0; i < 4; ++i) {
            const float x = 48.3f + 2.1f * ((float)i - 1.5f), foot = i == 1 ? 57.6f : i == 2 ? 56.6f : 55.4f;
            wall_bar(f, x, 50.5f, 6.0f, x, foot, 5.4f, 1.1f, 0.6f, 3, &bone);
        }
    }
}

/* 1: planks, and the iron ring and cross of fitting 15. */
static void door_planks(const DM2_ModernFixture *f, int fitting)
{
    static const Dm2Paint copper = { {0.62f, 0.17f, 0.03f}, 3 };
    const Dm2Paint *band = s_dm2gl.sixteen ? &copper : &s_doorBand;
    static const float seam[7] = { 0, 10.5f, 26.5f, 48, 66, 80.5f, 96 };
    const int red = s_dm2gl.sixteen;
    for (int i = 0; i < 6; ++i) {
        const float shade = 0.82f + 0.30f * hash3(i, 1, 2, 311), out = 1.4f + 0.9f * hash3(i, 1, 2, 312);
        const Dm2Paint oak = { { (red ? 0.33f : 0.48f) * shade, (red ? 0.088f : 0.235f) * shade, (red ? 0.022f : 0.035f) * shade }, 0 };
        door_plate(f, seam[i] + 0.25f, 0.6f * hash3(i, 1, 2, 313), seam[i + 1] - 0.25f,
                   87.8f - 0.8f * hash3(i, 1, 2, 314), -1.5f, out, 0.55f, 4, 1, &oak);
    }
    door_plate(f, 1, 1, 95, 86.5f, -1.7f, -0.6f, 0.1f, 4, 1, &s_paintSoot);
    if (fitting != 15) return;
    for (int side = 0; side < 2; ++side) {
        const float s = side ? 1.0f : -1.0f;
        /* Half a ring, cut in wedges so that its face stays flat. */
        for (int i = 0; i < 14; ++i) {
            const float a = 1.5707963f - 3.1415927f * (float)i / 14, b = 1.5707963f - 3.1415927f * (float)(i + 1) / 14;
            const float part[4][2] = { {48 + s * 17.0f * cosf(a), 44 + 17.0f * sinf(a)}, {48 + s * 27.3f * cosf(a), 44 + 27.3f * sinf(a)},
                                       {48 + s * 27.3f * cosf(b), 44 + 27.3f * sinf(b)}, {48 + s * 17.0f * cosf(b), 44 + 17.0f * sinf(b)} };
            wall_plate(f, part, 4, 1, 3.6f, 0.15f, 3, 0, band);
            wall_stud(f, 48 + s * 19.3f * cosf(a - 0.11f), 44 + 19.3f * sinf(a - 0.11f), 0.8f, 3.6f, &s_paintCoin);
            wall_stud(f, 48 + s * 25.0f * cosf(a - 0.11f), 44 + 25.0f * sinf(a - 0.11f), 0.8f, 3.6f, &s_paintCoin);
        }
        door_plate(f, 48 + (side ? 0.5f : -5.6f), 0, 48 + (side ? 5.6f : -0.5f), 88, 1, 4.6f, 0.7f, 3, 1, band);
        door_plate(f, side ? 53.0f : 0.0f, 41.6f, side ? 96.0f : 43.0f, 46.6f, 1, 4.2f, 0.7f, 3, 0, band);
        for (int i = 0; i < 20; ++i) {
            /* Bright edges. */
            const float a = 1.5707963f - 3.1415927f * (float)i / 20, b = 1.5707963f - 3.1415927f * (float)(i + 1) / 20;
            for (int k = 0; k < 2; ++k) {
                const float r = k ? 27.2f : 17.1f;
                wall_bar(f, 48 + s * r * cosf(a), 44 + r * sinf(a), 3.2f, 48 + s * r * cosf(b), 44 + r * sinf(b), 3.2f, 0.55f, 0.55f, 3, &s_doorBrass);
            }
        }
        wall_bar(f, 48 + 5.6f * s, 0, 4.2f, 48 + 5.6f * s, 88, 4.2f, 0.4f, 0.4f, 3, &s_doorBrass);
        wall_bar(f, 48 + 5.0f * s, 41.7f, 4.0f, 48 + 48.0f * s, 41.7f, 4.0f, 0.4f, 0.4f, 3, &s_doorBrass);
        wall_boss(f, 48, 44, 8, 8, (const float[5][2]){ {1, 2}, {1, 5.2f}, {0.9f, 6}, {0.62f, 6}, {0.5f, 4.8f} }, 5, 16, 0, band);
        for (int i = 0; i < 13; ++i)
            if (i < 5 || i > 7) wall_stud(f, 48 + 3.1f * s, 3.6f + 6.75f * (float)i, 0.85f, 4.6f, &s_paintCoin);
        for (int i = 0; i < 6; ++i) wall_stud(f, 48 + (10.5f + 6.9f * (float)i) * s, 44.1f, 0.85f, 4.2f, &s_paintCoin);
    }
}

/* 2: four panels of slate in frames of steel. */
static void door_steel(const DM2_ModernFixture *f)
{
    const int pale = s_dm2gl.sixteen;
    const Dm2Paint *steel = pale ? &s_doorPale : &s_doorSteel, *stud = pale ? &s_doorPale : &s_enamel;
    door_plate(f, 0, 0, 96, 86.5f, -1.5f, 0.6f, 0.2f, 3, 0, pale ? &s_doorGreen : &s_doorSlate);
    for (int n = 0; n < 4; ++n) {
        const int right = n & 1, low = n >> 1;
        const float x0 = right ? 48.4f : 0.6f, x1 = right ? 95.4f : 47.6f, y0 = low ? 43.2f : 1.2f, y1 = low ? 85.6f : 42.2f;
        const float w = 8.0f, c = 6.5f;
        const float top[4][2] = { {x0, y0}, {x1, y0}, {x1 - w, y0 + w}, {x0 + w, y0 + w} };
        const float foot[4][2] = { {x0 + w, y1 - w}, {x1 - w, y1 - w}, {x1, y1}, {x0, y1} };
        const float left[4][2] = { {x0, y0}, {x0 + w, y0 + w}, {x0 + w, y1 - w}, {x0, y1} };
        const float side[4][2] = { {x1 - w, y0 + w}, {x1, y0}, {x1, y1}, {x1 - w, y1 - w} };
        const float nx = right ? x0 + w - 0.5f : x1 - w - c + 0.5f, ny = low ? y0 + w - 0.5f : y1 - w - c + 0.5f;
        wall_plate(f, top, 4, 0, 4.0f, 0.8f, 3, 0, steel);
        wall_plate(f, foot, 4, 0, 4.0f, 0.8f, 3, 0, steel);
        wall_plate(f, left, 4, 0, 4.0f, 0.8f, 3, 1, steel);
        wall_plate(f, side, 4, 0, 4.0f, 0.8f, 3, 1, steel);
        /* The step in the corner towards the middle of the door. */
        door_plate(f, nx, ny, nx + c, ny + c, 0, 3.9f, 0.8f, 3, 0, steel);
        wall_stud(f, nx + 0.5f * c, ny + 0.5f * c, 1.35f, 3.9f, stud);
        for (int i = 0; i < 3; ++i) {
            const float u = 0.20f + 0.30f * (float)i;
            wall_stud(f, x0 + u * (x1 - x0), y0 + 3.9f, 1.25f, 4.0f, stud);
            wall_stud(f, x0 + (u + 0.08f) * (x1 - x0), y1 - 3.9f, 1.25f, 4.0f, stud);
            wall_stud(f, x0 + 3.9f, y0 + u * (y1 - y0) + 2, 1.25f, 4.0f, stud);
            wall_stud(f, x1 - 3.9f, y0 + u * (y1 - y0) + 2, 1.25f, 4.0f, stud);
        }
        /* Scratches in the slate. */
        for (int i = 0; i < 5 && !pale; ++i) {
            const float x = x0 + 13 + 20 * hash3(n, i, 1, 321), y = y0 + 13 + 14 * hash3(n, i, 1, 322);
            wall_bar(f, x, y, 0.7f, x + 3 + 3 * hash3(n, i, 1, 323), y - 3 - 3 * hash3(n, i, 1, 324), 0.7f, 0.22f, 0.1f, 3, steel);
        }
    }
    if (pale) return;
    door_streak(f, 15, 2, 12, 2.0f, 4.0f);
    door_streak(f, 28.5f, 1, 11, 1.2f, 4.0f);
    door_streak(f, 28.5f, 42, 22, 1.1f, 3.9f);
    door_streak(f, 28, 9, 26, 1.0f, 0.8f);
    door_streak(f, 59, 42.5f, 10, 1.6f, 4.0f);
    door_streak(f, 80.5f, 43, 11, 2.2f, 4.0f);
    door_streak(f, 79, 52, 16, 0.9f, 0.8f);
    for (int i = 0; i < 12; ++i) {
        const float x = 8.0f * (float)i;
        wall_plate(f, (const float[3][2]){ {x + 0.6f, 85.6f}, {x + 7.4f, 85.6f}, {x + 4, 88} }, 3, -1, 2, 0.3f, 3, 0, &s_doorRust);
    }
}

/* 3: round bars through two rails. */
static void door_bars(const DM2_ModernFixture *f)
{
    const Dm2Paint *paint = s_dm2gl.sixteen ? &s_doorPale : &s_doorGrate;
    static const float at[5] = { 7.2f, 27, 48.2f, 68, 88 };
    door_plate(f, 0, 10.2f, 96, 13.8f, -1.6f, 1.6f, 0.9f, 3, 0, paint);
    door_plate(f, 0, 72.2f, 96, 75.8f, -1.6f, 1.6f, 0.9f, 3, 0, paint);
    for (int i = 0; i < 5; ++i) {
        wall_bar(f, at[i], 0, 0, at[i], 85.5f, 0, 2.5f, 2.5f, 3, paint);
        wall_bar(f, at[i], 85.5f, 0, at[i], 88, 0, 2.5f, 0.5f, 3, paint);
        for (int k = 0; k < 3 && !s_dm2gl.sixteen; ++k)
            wall_ball(f, at[i] + 1.2f * (hash3(i, k, 3, 331) - 0.5f), 8 + 74 * hash3(i, k, 3, 332), 0.8f,
                      2.0f, 2.5f + 4 * hash3(i, k, 3, 333), 2.1f, &s_doorRust);
        wall_boss(f, at[i], 12, 3.6f, 3.0f, (const float[4][2]){ {1, 0}, {1, 2.2f}, {0.8f, 3.0f}, {0, 3.0f} }, 4, 16, 1, paint);
        wall_boss(f, at[i], 74, 3.6f, 3.0f, (const float[4][2]){ {1, 0}, {1, 2.2f}, {0.8f, 3.0f}, {0, 3.0f} }, 4, 16, 1, paint);
    }
}

/* 7: a web of iron cords in a frame, with a red stone in the middle. */
static const Dm2Paint s_doorWebFrame = { {0.24f, 0.27f, 0.22f}, 1 };

static void door_web_frame(const DM2_ModernFixture *f)
{
    const Dm2Paint *frame = s_dm2gl.sixteen ? &s_doorSand : &s_doorWebFrame;
    door_plate(f, 0, 0, 96, 3.2f, -1.4f, 2.0f, 0.9f, 3, 0, frame);
    door_plate(f, 0, 84.6f, 96, 87.8f, -1.4f, 2.0f, 0.9f, 3, 0, frame);
    door_plate(f, 0, 2, 3, 86, -1.4f, 1.9f, 0.9f, 3, 1, frame);
    door_plate(f, 93, 2, 96, 86, -1.4f, 1.9f, 0.9f, 3, 1, frame);
}

static void door_web(const DM2_ModernFixture *f)
{
    const Dm2Paint *frame = s_dm2gl.sixteen ? &s_doorSand : &s_doorWebFrame;
    const Dm2Paint *cord = s_dm2gl.sixteen ? &s_doorSand : &s_doorCord;
    const float thick = s_dm2gl.sixteen ? 1.45f : 1.0f;
    static const Dm2Paint ruby = { {1.5f, 0.02f, 0.02f}, 1 };
    static const float reach[12][2] = { {93.5f, 44.5f}, {93.5f, 72}, {79, 86}, {60, 86}, {36, 86}, {17, 86}, {2.5f, 72},
                                        {2.5f, 44.5f}, {2.5f, 18}, {33, 2.5f}, {63, 2.5f}, {93.5f, 18} };
    static const float ring[4] = { 0.28f, 0.50f, 0.72f, 0.93f };
    const float cx = 48, cy = 44.5f;
    for (int i = 0; i < 12; ++i) {
        const float *p = reach[i], *q = reach[(i + 1) % 12];
        wall_bar(f, cx, cy, 0.6f, p[0], p[1], 0, 1.25f * thick, 1.15f * thick, 3, cord);
        for (int k = 0; k < 4; ++k) {
            /* Each thread sags towards the middle. */
            const float r = ring[k], in = r * 0.985f;
            const float a[2] = { cx + (p[0] - cx) * r, cy + (p[1] - cy) * r }, b[2] = { cx + (q[0] - cx) * r, cy + (q[1] - cy) * r };
            const float m[2] = { cx + (0.5f * (p[0] + q[0]) - cx) * in, cy + (0.5f * (p[1] + q[1]) - cy) * in };
            if (k == 3 && (i == 0 || i == 6 || i == 3 || i == 9)) continue;
            wall_bar(f, a[0], a[1], 0.6f, m[0], m[1], 0.5f, 1.1f * thick, 1.05f * thick, 3, cord);
            wall_bar(f, m[0], m[1], 0.5f, b[0], b[1], 0.6f, 1.05f * thick, 1.1f * thick, 3, cord);
            wall_ball(f, a[0], a[1], 0.6f, 1.7f, 1.7f, 1.5f, cord);
        }
    }
    wall_boss(f, cx, cy, 6.6f, 6.6f, (const float[6][2]){ {1, -1}, {1, 2.6f}, {0.88f, 3.6f}, {0.70f, 3.6f}, {0.60f, 2.6f}, {0, 2.6f} }, 6, 16, 0, frame);
    wall_ball(f, cx, cy, 2.6f, 3.9f, 3.9f, 2.6f, &ruby);
}

/* 4, 9 and 10: leaves of carved stone. Rays spread from a ball or a mask. */
typedef struct Dm2Relief { const DM2_ModernFixture *f; int type; } Dm2Relief;

/* How far the stone stands out. */
static float relief_height(int type, float x, float y)
{
    /* The grooves between the rays, in degrees under the horizon. */
    static const float groove[11] = { -90, -38, -26, -13, 0, 13, 27, 42, 66, 79, 90 };
    const float dx = fabsf(x - 48), dy = y - 34, r = hypotf(dx, dy), a = 57.29578f * atan2f(dy, dx + 0.001f);
    float h = 0.6f, ray = 0;
    for (int i = 0; i < 10; ++i) {
        const float mid = 0.5f * (groove[i] + groove[i + 1]), half = 0.5f * (groove[i + 1] - groove[i]);
        const float u = (a - mid) / half;
        if (fabsf(u) < 1) ray = sqrtf(1 - u * u) * fminf(1.0f, r * half * 0.0174533f / 3.0f);
    }
    h += 3.0f * ray + 0.5f * (craft_noise(x, y, 0.16f, 341) - 0.5f) + 0.25f * (craft_noise(x, y, 0.5f, 342) - 0.5f);
    /* Cracks. */
    h -= 0.5f * fmaxf(0.0f, 1 - 16 * fabsf(craft_noise(x, y, 0.09f, 343) - 0.5f));
    if (type != 9) {
        const float ball = r / 19.0f;
        if (ball < 1) return 3.0f + 8.0f * sqrtf(1 - ball * ball) - 1.5f * fmaxf(0.0f, 1 - dx);
        h *= fminf(1.0f, (r - 19.0f) / 3.0f);
    }
    /* The two leaves meet here. */
    return h - 1.5f * fmaxf(0.0f, 1 - dx);
}

static void relief_point(const void *shape, float a, float b, float to[3])
{
    const Dm2Relief *s = shape;
    const float x = 96 * a, y = 14.8f + 73.2f * b;
    wall_at(s->f, x, y, relief_height(s->type, x, y), to);
}

/* Light from above and dark in the grooves, as in DM2's picture. The lamps of
 * the party come straight at the door and would show it flat. */
static float relief_shade(int type, float x, float y)
{
    const float h = relief_height(type, x, y), e = 0.8f;
    const float lit = 0.42f * (relief_height(type, x, y + e) - relief_height(type, x, y - e)) +
        0.20f * (relief_height(type, x + e, y) - relief_height(type, x - e, y));
    const float deep = fminf(1.0f, fmaxf(0.0f, (h + 0.2f) / 3.6f));
    return fmaxf(0.05f, deep * deep * (1.0f + fmaxf(-0.6f, fminf(0.6f, lit))));
}

static void dye_sun(float x, float y, float edge, int face, float c[3])
{
    const float r = hypotf(x - 48, y - 34), n = craft_noise(x, y, 0.13f, 344), fine = craft_noise(x, y, 0.45f, 345);
    const float moss = fminf(1.0f, 0.85f * fmaxf(0.0f, 4.0f * (0.7f * n + 0.9f * fine - 0.60f + 0.26f * fmaxf(0.0f, 1 - fabsf(r - 21) / 12))));
    /* The ball is of stone too in the editions with sixteen colors. */
    const float stone[3] = { 1.15f, 1.17f, 1.05f }, green[3] = { 0.07f, 0.33f, 0.16f };
    const float gold[3] = { s_dm2gl.sixteen ? 1.15f : 1.9f, s_dm2gl.sixteen ? 1.15f : 0.62f, s_dm2gl.sixteen ? 1.05f : 0.02f };
    const float shade = relief_shade(4, x, y), light = 1 - fminf(1.0f, hypotf(x - 41, y - 27) / 32);
    const float rim = r < 19 ? (0.25f + 1.1f * light) * (0.70f + 0.6f * craft_noise(x * 2.2f, y * 0.35f, 0.3f, 347)) * (1 - 0.6f * powf(r / 19, 6)) * (fabsf(x - 48) < 0.7f ? 0.1f : 1) : shade;
    (void)edge; (void)face;
    for (int k = 0; k < 3; ++k) c[k] = rim * ((r < 19 ? gold[k] : stone[k]) * (1 - moss) + green[k] * moss);
}

static void dye_mask(float x, float y, float edge, int face, float c[3])
{
    const float n = (0.7f + 0.4f * craft_noise(x, y, 0.2f, 346)) * relief_shade(9, x, y);
    (void)edge; (void)face;
    SET(c, 1.55f * n, 1.50f * n, 1.32f * n);
}

static void door_relief(const DM2_ModernFixture *f, int type)
{
    const Dm2Relief relief = { f, type };
    const int first = s_dm2gl.count;
    float in[3];
    door_plate(f, 0, 14.8f, 96, 88, -3, 0.5f, 0.1f, 3, 0, &s_doorSlate);
    wall_at(f, 48, 44, -400, in);
    add_patch(relief_point, &relief, 144, 110, 3, in, (float[2]){ 96 / CRAFT_UNIT, 73.2f / CRAFT_UNIT }, &s_dyeWhite, 0);
    craft_dye(f, first, type == 9 ? dye_mask : dye_sun);
    if (type != 9) return;
    /* A horned face with tusks and a long beard. */
    for (int side = 0; side < 2; ++side) {
        const float s = side ? 1.0f : -1.0f;
#define AT(x) (48 + (x) * s)
        static const Dm2Paint carved = { {0.95f, 0.92f, 0.80f}, 3 };
        const float horn[4][5] = { {AT(7), 33, 3, 3.4f, 3.4f}, {AT(13), 30, 5, 2.8f, 2.8f}, {AT(14), 23, 6, 1.9f, 1.9f}, {AT(10), 17, 5, 0.6f, 0.6f} };
        const float brow[4][5] = { {AT(1), 40, 6, 1.6f, 2}, {AT(7), 37.5f, 7, 2.3f, 2.4f}, {AT(15), 35.5f, 6, 2.0f, 2}, {AT(21), 31, 3, 0.8f, 1} };
        const float cheek[4][5] = { {AT(4), 47, 6, 2.2f, 2.4f}, {AT(10), 48.5f, 6.5f, 2.8f, 2.6f}, {AT(17), 45, 5, 2.4f, 2.4f}, {AT(24), 37, 3, 0.8f, 1} };
        const float tusk[6][5] = { {AT(4), 56, 6, 2.6f, 2.4f}, {AT(12), 62, 7, 2.9f, 2.6f}, {AT(21), 63, 7, 2.5f, 2.4f}, {AT(27), 56, 6, 2.0f, 2},
                                   {AT(31), 47, 5, 1.5f, 1.5f}, {AT(38), 43, 4, 0.5f, 0.6f} };
        const float beard[4][5] = { {AT(5), 66, 5, 2.4f, 2.4f}, {AT(9), 73, 5.5f, 2.6f, 2.4f}, {AT(13), 80, 4.5f, 2.0f, 2}, {AT(20), 86, 3, 0.7f, 0.8f} };
        craft_tube(f, horn, 4, 0, 3, &carved);
        craft_tube(f, brow, 4, 0, 3, &carved);
        craft_tube(f, cheek, 4, 0, 3, &carved);
        craft_tube(f, tusk, 6, 0, 3, &carved);
        craft_tube(f, beard, 4, 0, 3, &carved);
        wall_ball(f, AT(10), 42.5f, 4.6f, 4.2f, 2.4f, 2.6f, &carved);
        wall_ball(f, AT(9.5f), 42.5f, 6.6f, 1.3f, 1.5f, 0.9f, &s_paintDark);
        wall_ball(f, AT(2.8f), 51.5f, 6.5f, 2.6f, 2.2f, 2.6f, &carved);
        wall_ball(f, AT(3.1f), 52.6f, 8.4f, 0.9f, 0.7f, 0.8f, &s_paintDark);
        wall_bar(f, AT(4.6f), 58, 7.5f, AT(3.6f), 65, 7.5f, 1.1f, 0.2f, 3, &s_enamel);
#undef AT
    }
    {
        static const Dm2Paint carved = { {0.95f, 0.92f, 0.80f}, 3 };
        const float nose[4][5] = { {48, 30, 4, 2.2f, 2.4f}, {48, 38, 6, 2.0f, 2.4f}, {48, 46, 7.5f, 2.3f, 2.6f}, {48, 51.5f, 8.2f, 2.8f, 2.6f} };
        craft_tube(f, nose, 4, 0, 3, &carved);
        wall_ball(f, 48, 60, 5.0f, 5.0f, 4.8f, 1.8f, &s_paintDark);
        wall_ball(f, 48, 68.5f, 4.0f, 6, 3.6f, 3.6f, &carved);
    }
}

/* 10 with fitting 9: two dragons of gold on green marble. */
static void dye_marble(float x, float y, float edge, int face, float c[3])
{
    const float n = craft_noise(x, y, 0.06f, 351), vein = fabsf(n + 0.3f * craft_noise(x, y, 0.2f, 352) - 0.65f);
    const float light = fmaxf(0.0f, 1 - 14 * vein);
    (void)edge; (void)face;
    SET(c, 0.01f + 0.03f * light, 0.10f + 0.18f * n + 0.20f * light, 0.01f + 0.04f * light);
}

static void dye_gold(float x, float y, float edge, int face, float c[3])
{
    /* Rows of scales, bright above and the color of copper below. */
    const float row = y * 0.62f, u = (x < 48 ? x : 96 - x) * 0.62f + 0.5f * floorf(row);
    const float a = u - floorf(u) - 0.5f, b = row - floorf(row), scale = 1 - fminf(1.0f, 4 * a * a + b * b);
    const float shade = 0.55f + 0.60f * scale + 0.25f * (craft_noise(x, y, 0.15f, 353) - 0.5f);
    (void)edge; (void)face;
    SET(c, 1.65f * shade, 0.95f * shade * shade + 0.06f * shade, 0.03f * shade);
    if (s_dm2gl.sixteen) SET(c, 2.0f * shade, 1.55f * shade, 0.04f * shade);
}

static void marble_point(const void *shape, float a, float b, float to[3])
{
    wall_at(shape, 96 * a, 88 * b, 1, to);
}

static void door_dragons(const DM2_ModernFixture *f)
{
    const int first = s_dm2gl.count;
    float in[3];
    door_plate(f, 0, 0, 96, 88, -2.5f, 0.9f, 0.3f, 3, 0, &s_doorSlate);
    wall_at(f, 48, 44, -400, in);
    add_patch(marble_point, f, 64, 58, 3, in, (float[2]){ 96 / CRAFT_UNIT, 88 / CRAFT_UNIT }, &s_gemGreen, 0);
    craft_dye(f, first, dye_marble);
    for (int side = 0; side < 2; ++side) {
#define AT(x) (side ? 96 - (x) : (x))
        const float body[13][5] = { {AT(28), 11, 4, 3.0f, 2.6f}, {AT(22.5f), 14, 3.5f, 3.0f, 2.6f}, {AT(21), 21, 3.5f, 3.0f, 2.6f}, {AT(25), 28, 3.5f, 3.6f, 3},
            {AT(31), 36, 4, 4.8f, 3.6f}, {AT(33), 45, 4, 5.2f, 3.8f}, {AT(27), 53, 4, 5.6f, 3.9f}, {AT(18), 59, 4, 5.2f, 3.7f},
            {AT(13.5f), 66, 3.5f, 4.2f, 3.2f}, {AT(18), 73, 3, 3.6f, 2.8f}, {AT(27), 74.5f, 3, 3.0f, 2.4f}, {AT(33), 78, 2.5f, 2.0f, 1.8f}, {AT(26), 85, 2, 0.5f, 0.6f} };
        const float upper[4][5] = { {AT(25), 9.5f, 4.5f, 3.2f, 2.8f}, {AT(32), 7.5f, 5, 2.9f, 2.6f}, {AT(39), 6.5f, 4.5f, 1.9f, 2}, {AT(46), 3.5f, 4, 0.7f, 1} };
        const float lower[3][5] = { {AT(28), 13, 4, 2.0f, 2}, {AT(36), 13.5f, 4, 1.5f, 1.6f}, {AT(45), 11.5f, 3.5f, 0.6f, 0.9f} };
        const float crest[3][5] = { {AT(23), 9, 4, 1.8f, 1.6f}, {AT(18), 12.5f, 3.5f, 1.2f, 1.2f}, {AT(17), 19, 3, 0.4f, 0.5f} };
        const float arm[4][5] = { {AT(31), 35, 5, 2.4f, 2.2f}, {AT(37.5f), 38, 5.5f, 1.8f, 1.8f}, {AT(41.5f), 32, 5, 1.5f, 1.5f}, {AT(42.5f), 24, 4, 1.3f, 1.3f} };
        const float thigh[4][5] = { {AT(30), 51, 6, 3.6f, 2.8f}, {AT(36), 57, 6, 2.6f, 2.4f}, {AT(40), 62, 5.5f, 1.8f, 1.8f}, {AT(43), 57.5f, 5, 1.3f, 1.4f} };
        const float shin[3][5] = { {AT(25), 62, 5.5f, 3.0f, 2.4f}, {AT(34), 66.5f, 5, 1.8f, 1.8f}, {AT(42), 66, 4.5f, 1.3f, 1.4f} };
        const float wing[5][5] = { {AT(27), 38, 5, 2.6f, 2.2f}, {AT(20), 41, 5.5f, 2.3f, 2}, {AT(15.5f), 33, 5.5f, 2.0f, 1.8f}, {AT(11.5f), 18, 5, 1.6f, 1.5f}, {AT(3.5f), 1.5f, 4, 0.6f, 0.7f} };
        const int skin = s_dm2gl.count;
        craft_tube(f, body, 13, 0, 3, &s_doorGold);
        craft_tube(f, upper, 4, 0, 3, &s_doorGold);
        craft_tube(f, lower, 3, 0, 3, &s_doorGold);
        craft_tube(f, crest, 3, 0, 3, &s_doorGold);
        craft_tube(f, arm, 4, 0, 3, &s_doorGold);
        craft_tube(f, thigh, 4, 0, 3, &s_doorGold);
        craft_tube(f, shin, 3, 0, 3, &s_doorGold);
        craft_dye(f, skin, dye_gold);
        craft_tube(f, wing, 5, 0, 3, &s_doorGold);
        /* Plates over the belly, scales along the back. */
        for (int i = 0; i < 26; ++i) {
            float p[8], q[8], size;
            const float t = 0.10f + 0.030f * (float)i;
            craft_along(body[0], 5, 13, 0, t, p);
            craft_along(body[0], 5, 13, 0, t + 0.01f, q);
            size = hypotf(q[0] - p[0], q[1] - p[1]) + 1e-5f;
            /* A ridge across the body, then a spike on its back. */
            {
                const float nx = -(q[1] - p[1]) / size, ny = (q[0] - p[0]) / size, s = side ? -1.0f : 1.0f;
                wall_bar(f, p[0] - 0.75f * p[3] * nx, p[1] - 0.75f * p[3] * ny, p[2] + 0.55f * p[4],
                         p[0] + 0.1f * p[3] * nx, p[1] + 0.1f * p[3] * ny, p[2] + 0.98f * p[4], 0.35f, 0.55f, 3, &s_doorGold);
                wall_bar(f, p[0] + 0.1f * p[3] * nx, p[1] + 0.1f * p[3] * ny, p[2] + 0.98f * p[4],
                         p[0] + 0.75f * p[3] * nx, p[1] + 0.75f * p[3] * ny, p[2] + 0.55f * p[4], 0.55f, 0.35f, 3, &s_doorGold);
                wall_bar(f, p[0] + 0.85f * p[3] * nx * s, p[1] + 0.85f * p[3] * ny * s, p[2],
                         p[0] + 1.45f * p[3] * nx * s, p[1] + 1.45f * p[3] * ny * s, p[2], 0.8f, 0.15f, 3, &s_doorGold);
            }
        }
        /* Feathers fan out from the arm of the wing. */
        for (int i = 0; i < 11; ++i) {
            const float t = (float)i / 10;
            float p[8];
            craft_along(wing[0], 5, 5, 0, 0.93f - 0.72f * t, p);
            {
                const float x1 = 0.8f + 14.0f * fmaxf(0.0f, t - 0.55f) / 0.45f, y1 = 9 + 40 * t;
                const float quill[3][5] = { {p[0], p[1], 3.5f, 2.2f, 1.2f}, {AT(0.5f * ((side ? 96 - p[0] : p[0]) + x1) + 1), 0.5f * (p[1] + y1) + 1, 3.2f, 2.9f, 1.3f},
                                            {AT(x1), y1, 2.2f, 0.9f, 0.6f} };
                craft_tube(f, quill, 3, 0, 3, &s_doorGold);
            }
        }
        for (int i = 0; i < 3; ++i) {
            const float k = (float)(i - 1);
            wall_bar(f, AT(42.5f), 24, 4, AT(42.5f + 2.3f * k), 16.5f + 1.2f * k * k, 4.5f, 0.95f, 0.2f, 3, &s_doorGold);
            wall_bar(f, AT(43), 57.5f, 5, AT(44.5f + 1.5f * k), 52.0f + 1.5f * fabsf(k), 5, 0.95f, 0.2f, 3, &s_doorGold);
            wall_bar(f, AT(42), 66, 4.5f, AT(46.5f - 0.6f * fabsf(k)), 65.5f + 2.2f * k, 4.5f, 0.9f, 0.2f, 3, &s_doorGold);
        }
        wall_ball(f, AT(30.5f), 7.2f, 7.4f, 1.2f, 0.9f, 0.7f, &s_paintDark);
        for (int i = 0; i < 4; ++i)
            wall_bar(f, AT(35.0f + 2.6f * (float)i), 8.8f - 0.6f * (float)i, 4.6f, AT(35.4f + 2.6f * (float)i), 11.0f - 0.6f * (float)i, 4.6f, 0.45f, 0.1f, 3, &s_enamel);
#undef AT
    }
}

/* Cuts the triangles after `first` at the middle of the door and keeps one
 * side of them. */
static void door_halve(int first, int half)
{
    const int count = s_dm2gl.count - first;
    const float s = half == DOOR_LEFT ? -1.0f : 1.0f;
    Dm2Vertex *old;
    if (count <= 0 || !(old = malloc((size_t)count * sizeof(*old)))) return;
    memcpy(old, s_dm2gl.vertices + first, (size_t)count * sizeof(*old));
    s_dm2gl.count = first;
    for (int n = 0; n + 2 < count; n += 3) {
        Dm2Vertex cut[4];
        int corners = 0;
        for (int i = 0; i < 3; ++i) {
            const Dm2Vertex *p = &old[n + i], *q = &old[n + (i + 1) % 3];
            const float a = s * p->at[0], b = s * q->at[0];
            if (a >= 0) cut[corners++] = *p;
            if ((a >= 0) != (b >= 0)) {
                const float t = a / (a - b);
                Dm2Vertex *v = &cut[corners++];
                const float *from = p->at, *to = q->at;
                *v = *p;
                /* Everything before `kind` is a float that runs evenly. */
                for (size_t k = 0; k < offsetof(Dm2Vertex, kind) / sizeof(float); ++k)
                    ((float *)(void *)v)[k] = from[k] + (to[k] - from[k]) * t;
            }
        }
        for (int i = 0; i + 2 < corners; ++i) {
            Dm2Vertex *out = more_vertices(3);
            if (!out) break;
            out[0] = cut[0]; out[1] = cut[i + 1]; out[2] = cut[i + 2];
        }
    }
    free(old);
}

/* The hole in a door that was broken (field 0x41). */
static int door_gone(int type, const float at[2])
{
    const float dx = (at[0] - 48) / (type == 7 ? 36.0f : type == 2 ? 37.0f : type == 1 ? 38.0f : 32.5f), dy = (at[1] - 51) / (type == 7 ? 36.0f : 40.0f);
    const float ragged = 0.16f * (craft_noise(at[0], at[1], 0.14f, 361) - 0.5f) + 0.10f * (craft_noise(at[0], at[1], 0.6f, 362) - 0.5f);
    const float ax = fabsf(dx), ay = dy > 0 && type != 7 ? 0 : fabsf(dy);
    return powf(powf(ax, 5) + powf(ay, 5), 0.2f) + ragged < 1.0f;
}

static void door_break(const DM2_ModernFixture *f, int first, int type)
{
    const int count = s_dm2gl.count - first;
    Dm2Vertex *list;
    int total = count, room = count * 4 + 30000, n = 0;
    if (count <= 0 || !(list = malloc((size_t)room * sizeof(*list)))) return;
    memcpy(list, s_dm2gl.vertices + first, (size_t)count * sizeof(*list));
    s_dm2gl.count = first;
    while (n + 2 < total) {
        Dm2Vertex t[3];
        float at[3][2], longest = 0;
        int gone = 0, side = 0;
        memcpy(t, list + n, sizeof(t));
        n += 3;
        for (int i = 0; i < 3; ++i) {
            at[i][0] = t[i].at[0] * CRAFT_UNIT + 48;
            at[i][1] = (float)f->type - t[i].at[1] * CRAFT_UNIT;
            gone += door_gone(type, at[i]);
        }
        for (int i = 0; i < 3; ++i) {
            const float reach = hypotf(at[(i + 1) % 3][0] - at[i][0], at[(i + 1) % 3][1] - at[i][1]);
            if (reach > longest) { longest = reach; side = i; }
        }
        if (longest > 2.0f && total + 6 <= room) {
            /* Split its longest side. */
            Dm2Vertex mid = t[side];
            const float *q = t[(side + 1) % 3].at;
            for (size_t k = 0; k < offsetof(Dm2Vertex, kind) / sizeof(float); ++k)
                ((float *)(void *)&mid)[k] = 0.5f * (((float *)(void *)&mid)[k] + q[k]);
            list[total++] = t[side]; list[total++] = mid; list[total++] = t[(side + 2) % 3];
            list[total++] = mid; list[total++] = t[(side + 1) % 3]; list[total++] = t[(side + 2) % 3];
            continue;
        }
        if (gone < 2) {
            Dm2Vertex *out = more_vertices(3);
            if (!out) break;
            memcpy(out, t, sizeof(t));
        }
    }
    free(list);
}

/* `shape` is the door's type, its fitting, whether it is broken and which
 * leaf: see dm2_modern_door_shape. */
static void craft_door(const DM2_ModernFixture *f, int shape)
{
    const int type = shape & 15, fitting = shape >> 4 & 15, half = shape >> 9 & 3, first = s_dm2gl.count;
    switch (type) {
    case 0: case 5: door_grate(f, type); break;
    case 1: door_planks(f, fitting); break;
    case 2: door_steel(f); break;
    case 3: door_bars(f); break;
    case 7: door_web(f); break;
    default:
        if (fitting == 9) door_dragons(f);
        else door_relief(f, type);
    }
    if (shape >> 8 & 1) door_break(f, first, type);
    /* The web tears out of its frame. */
    if (type == 7) door_web_frame(f);
    if (half) {
        const int seam = half == DOOR_LEFT;
        door_halve(first, half);
        /* The edge where the leaves meet. */
        if (type != 0 && type != 3 && type != 5 && type != 7)
            wall_sheet(f, (const float[4][3]){ {48, type == 4 || type == 9 ? 15.0f : 0.5f, -1.5f}, {48, 87.5f, -1.5f}, {48, 87.5f, 1.5f},
                       {48, type == 4 || type == 9 ? 15.0f : 0.5f, 1.5f} }, (const float[3]){ seam ? 0.0f : 96.0f, 44, 0 },
                       type == 1 ? 4 : 3, type == 1 ? &s_paintSoot : &s_doorSlate);
    }
}

/* The button on the right post: 0 is small and square, 1 a green stone. */
static void craft_button(const DM2_ModernFixture *f, int which)
{
    static const Dm2Paint stone = { {0.55f, 0.55f, 0.47f}, 3 }, jade = { {0.12f, 0.50f, 0.25f}, 1 };
    static const Dm2Paint iron = { {0.22f, 0.21f, 0.18f}, 1 }, copper = { {0.52f, 0.20f, 0.045f}, 1 };
    if (which) {
        door_plate(f, 0.3f, 0, 13.7f, 13, -2, 2.0f, 1.0f, 3, 0, &stone);
        wall_plate(f, (const float[4][2]){ {7, 0.6f}, {13, 6.5f}, {7, 12.4f}, {1, 6.5f} }, 4, 1.5f, 5.5f, 3.4f, 3, 0, &jade);
    } else {
        door_plate(f, 2.6f, 2, 11.4f, 11, -2, 1.8f, 0.7f, 3, 0, &iron);
        door_plate(f, 4.2f, 3.6f, 9.8f, 9.4f, 1, 3.0f, 0.8f, 3, 0, &copper);
    }
}

/* As block_point, a little rounder: a boulder in a pile. Dark mortar fills the
 * gaps where four meet. */
static void door_stone_point(const void *shape, float a, float b, float to[3])
{
    const Dm2Block *s = shape;
    const float turn = 6.2831853f * a, rise = 3.1415927f * (0.01f + 0.98f * b);
    const float d[3] = { sinf(rise) * cosf(turn), -cosf(rise), sinf(rise) * sinf(turn) };
    const float round = 4.2f;
    const float five = powf(powf(fabsf(d[0]), 5) + powf(fabsf(d[1]), 5) + powf(fabsf(d[2]), 5), 0.2f);
    const float ten = powf(powf(fabsf(d[0]), round) + powf(fabsf(d[1]), round) + powf(fabsf(d[2]), round), 1.0f / round);
    const Dm2Block full = { s->f, s->frame, s->x, s->y, s->out, s->wide * five / ten, s->tall * five / ten,
                            s->deep * five / ten, s->taper, s->rough, 5, 0 };
    block_point(&full, a, b, to);
}

/* As stand_block, with as many faces as a stone in a pile needs. */
static void door_stone(const Dm2Frame *frame, const DM2_ModernFixture *f, float x, float y, float out,
                       float wide, float tall, float deep, float taper, float rough, const Dm2Paint *paint)
{
    const Dm2Block block = { f, frame, x, y, out, wide, tall, deep, taper, rough, 5, 0 };
    float middle[3];
    wall_at(f, x, y, out, middle);
    add_patch(door_stone_point, &block, 28, 16, 3, middle,
              (float[2]){ 4 * (wide + deep) / 125.0f, 2 * tall / 125.0f }, paint, 0);
}

/* The posts of a doorway and the beam over it, between the walls. In a hedge
 * and in rock they are old stones, and there is no beam. */
static void add_doorway(const Dm2Frame *frame, const DM2_ModernFixture *place)
{
    static const Dm2Paint old = { {1.60f, 1.58f, 1.28f}, 0 }, mossy = { {0.36f, 0.37f, 0.24f}, 3 };
    static const Dm2Paint sandy = { {1.75f, 1.30f, 0.44f}, 0 };
    DM2_ModernFixture fixture = *place;
    const DM2_ModernFixture *f = &fixture;
    /* As the masonry of the walls. */
    static const Dm2Paint dressed = { {0.80f, 0.77f, 0.60f}, 0 };
    const Dm2Paint *paint = place->type == 1 && !s_dm2gl.sixteen ? &mossy : place->type == 1 ? &sandy : place->type == 2 ? &old : &dressed;
    const Dm2Paint mortar = { {0.16f * paint->color[0], 0.15f * paint->color[1], 0.14f * paint->color[2]}, 0 };
    const int mx = (int)lroundf(frame->x + f->x * frame->right[0] + f->z * frame->ahead[0]);
    const int my = (int)lroundf(frame->y + f->x * frame->right[1] + f->z * frame->ahead[1]);
    fixture.wall = 4;
    stand_way(frame, f->heading);
    for (int side = 0; side < 2; ++side) {
        const float mid = side ? 169.5f : 54.5f;
        float y = 103.5f;
        /* Dark mortar behind the joints. */
        stand_box(f, mid - 7.6f, 13, -7.8f, mid + 7.6f, 103.5f, 7.8f, 0, &mortar);
        for (int row = 0; y > 15.5f && row < 12; ++row) {
            float tall = (row ? 9.0f : 16.0f) + 6.0f * hash3(mx * 8 + side, my, row, 371);
            const int pair = row && hash3(mx * 8 + side, my, row, 372) > 0.45f;
            if (y - tall < 20) tall = y - 13.5f;
            for (int i = 0; i <= pair; ++i) {
                const float split = pair ? 9.0f + 4.0f * (hash3(mx * 8 + side, my, row, 373) - 0.5f) : 18.5f;
                const float wide = i ? 18.5f - split : split, x = mid - 9.25f + (i ? split : 0) + 0.5f * wide;
                const float shade = 0.72f + 0.5f * hash3(mx * 8 + side, my + 5 * i, row, 375);
                const Dm2Paint own = { { paint->color[0] * shade, paint->color[1] * shade, paint->color[2] * shade }, paint->metal };
                door_stone(frame, f, x, y - 0.5f * tall, 0, 0.5f * wide + (pair ? 1.7f : 0.7f), 0.5f * tall + (pair ? 1.6f : 0.9f),
                           9.6f + 2.4f * hash3(mx * 8 + side, my + i, row, 374), 0, pair ? 0.14f : 0.20f, &own);
            }
            y -= tall;
        }
    }
    if (place->type) return;
    for (int i = 0; i < 5; ++i) {
        const float x = 64 + 9.6f + 19.2f * (float)i;
        for (int back = 0; back < 2; ++back)
            door_stone(frame, f, x, 12.0f, back ? -8.0f : 8.0f, 10.0f, 5.0f, 3.2f, 0, 0.24f, &dressed);
    }
}
