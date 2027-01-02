/* Part of dm2_modern_gl.c: DM2's loose items that have no scanned model. Each
 * is built once from tubes, lumps and plates and then moved about. Places are
 * pixels of the item's own picture (0,0 is its top left) on a plane that
 * leans away from the party by the item's tilt, so that it looks as wide and
 * as tall as the picture. `out` runs from that plane towards the eye. The
 * fixture's `x` is the width and `z` the height of the picture, `out` the
 * tilt and `wall` 6, see wall_at. */

/* A point on a smooth way through `count` rows of `stride` numbers. */
static void craft_along(const float *at, int stride, int count, int closed, float t, float to[8])
{
    const int parts = closed ? count : count - 1;
    float where = t * (float)parts;
    int i = (int)floorf(where);
    if (!closed && i >= parts) i = parts - 1;
    if (!closed && i < 0) i = 0;
    where -= (float)i;
    for (int k = 0; k < stride; ++k) {
        float p[4];
        for (int n = 0; n < 4; ++n) {
            int row = i + n - 1;
            row = closed ? (row % count + count) % count : row < 0 ? 0 : row >= count ? count - 1 : row;
            p[n] = at[row * stride + k];
        }
        to[k] = 0.5f * (2 * p[1] + (p[2] - p[0]) * where +
            (2 * p[0] - 5 * p[1] + 4 * p[2] - p[3]) * where * where +
            (3 * p[1] - p[0] - 3 * p[2] + p[3]) * where * where * where);
    }
}

/* A tube along x, y, out with one radius in the plane and one out of it. */
typedef struct Dm2Tube {
    const DM2_ModernFixture *f;
    const float (*at)[5];
    int count, closed;
} Dm2Tube;

static void tube_point(const void *shape, float a, float b, float to[3])
{
    const Dm2Tube *s = shape;
    const float turn = 6.2831853f * a;
    float p[8], q[8], dx, dy, size;
    const float e = 0.01f / (float)s->count;
    craft_along(s->at[0], 5, s->count, s->closed, b, p);
    if (s->closed || b + e < 1) craft_along(s->at[0], 5, s->count, s->closed, b + e, q);
    else {
        craft_along(s->at[0], 5, s->count, s->closed, b - e, q);
        for (int k = 0; k < 3; ++k) q[k] = 2 * p[k] - q[k];
    }
    /* The picture is flatter than the plane. */
    dx = q[0] - p[0];
    dy = (q[1] - p[1]) / s->f->z;
    size = hypotf(dx, dy) + 1e-6f;
    wall_at(s->f, p[0] - dy / size * p[3] * cosf(turn), p[1] + dx / size * p[3] * cosf(turn) * s->f->z,
            p[2] + p[4] * sinf(turn), to);
}

static void craft_tube(const DM2_ModernFixture *f, const float (*at)[5], int count, int closed,
                       int kind, const Dm2Paint *paint)
{
    const Dm2Tube tube = { f, at, count, closed };
    const int steps = count > 20 ? 5 * count : 9 * count, sides = 12;
    float span = 0;
    const int first = s_dm2gl.count;
    float zero[3] = { 0, 0, 0 };
    for (int i = 0; i + 1 < count; ++i) span += hypotf(at[i + 1][0] - at[i][0], at[i + 1][1] - at[i][1]);
    add_patch(tube_point, &tube, sides, steps, kind, zero, (float[2]){ 0.12f, span / CRAFT_UNIT }, paint, 0);
    /* Its normals point away from the middle line, not from one point. */
    for (int n = first; n < s_dm2gl.count; ++n) {
        Dm2Vertex *v = &s_dm2gl.vertices[n];
        float p[8], mid[3], away = 0;
        craft_along(at[0], 5, count, closed, v->local[1], p);
        wall_at(f, p[0], p[1], p[2], mid);
        for (int k = 0; k < 3; ++k) away += v->normal[k] * (v->at[k] - mid[k]);
        if (away < 0) for (int k = 0; k < 3; ++k) v->normal[k] = -v->normal[k];
    }
    /* Round the ends. */
    for (int end = 0; end < 2 && !closed; ++end) {
        const float *p = at[end ? count - 1 : 0];
        if (p[3] > 0.25f) wall_ball(f, p[0], p[1], p[2], p[3], p[3] * f->z, p[4], paint);
    }
}

/* Cloth, leather or beaten plate: a closed outline that swells in the middle. */
typedef struct Dm2Lump {
    const DM2_ModernFixture *f;
    const float (*at)[2];
    int count;
    float cx, cy, base, tall, fold;
} Dm2Lump;

/* Soft valleys between sharper creases, as in cloth that was dropped. */
static float craft_folds(float x, float y)
{
    const float a = 0.34f * x + 0.9f * y + 1.5f * sinf(0.13f * x), b = 0.62f * x - 0.35f * y + sinf(0.5f * y);
    return 1.5f * (1 - fabsf(sinf(0.5f * a))) + 0.9f * (1 - fabsf(sinf(0.5f * b))) - 1.0f;
}

static void lump_point(const void *shape, float a, float b, float to[3])
{
    const Dm2Lump *s = shape;
    const float r = b;
    float p[8], x, y, out;
    craft_along(s->at[0], 2, s->count, 1, a, p);
    x = s->cx + (p[0] - s->cx) * r;
    y = s->cy + (p[1] - s->cy) * r;
    out = s->base + s->tall * powf(fmaxf(0.0f, 1 - r * r * r * r), 0.45f);
    out += s->fold * craft_folds(x, y) * (1 - r * r * r * r);
    /* The edge goes down to what lies below, so that nothing shows inside. */
    if (r > 0.97f) out *= 0.12f;
    wall_at(s->f, x, y, out, to);
}

static void craft_lump(const DM2_ModernFixture *f, const float (*at)[2], int count, float base,
                       float tall, float fold, int kind, const Dm2Paint *paint)
{
    Dm2Lump lump = { f, at, count, 0, 0, base, tall, fold };
    const int first = s_dm2gl.count;
    float in[3];
    float x0 = 1e9f, x1 = -1e9f;
    for (int i = 0; i < count; ++i) {
        lump.cx += at[i][0] / (float)count;
        lump.cy += at[i][1] / (float)count;
        x0 = fminf(x0, at[i][0]);
        x1 = fmaxf(x1, at[i][0]);
    }
    wall_at(f, lump.cx, lump.cy, base - 200, in);
    /* A pattern needs small faces. */
    add_patch(lump_point, &lump, x1 - x0 > 60 ? 220 : 110, x1 - x0 > 60 ? 48 : 26, kind, in, (float[2]){ 2 * (x1 - x0) / CRAFT_UNIT, 0.5f * (x1 - x0) / CRAFT_UNIT },
              paint, 0);
    /* Threads and rings of mail run straight through. */
    for (int n = first; n < s_dm2gl.count; ++n) {
        Dm2Vertex *v = &s_dm2gl.vertices[n];
        v->uv[0] = v->at[0];
        v->uv[1] = v->at[1] * sinf(f->out) + v->at[2] * cosf(f->out);
        memcpy(v->across, (float[3]){ 1, 0, 0 }, sizeof(v->across));
        memcpy(v->along, (float[3]){ 0, sinf(f->out), cosf(f->out) }, sizeof(v->along));
    }
}

/* Colors faces by their place in the picture. `edge` is 1 at an outline. */
typedef void (*CraftDye)(float x, float y, float edge, int face, float color[3]);

static void craft_dye(const DM2_ModernFixture *f, int first, CraftDye dye)
{
    for (int n = first; n + 2 < s_dm2gl.count; n += 3) {
        Dm2Vertex *v = &s_dm2gl.vertices[n];
        float mid[3] = {0}, color[3], edge = 0, up;
        for (int i = 0; i < 3; ++i) {
            for (int k = 0; k < 3; ++k) mid[k] += v[i].at[k] / 3;
            edge += v[i].local[1] / 3;
        }
        for (int k = 0; k < 3; ++k) color[k] = (float)v->paint[k] / 127.5f;
        up = mid[1] * sinf(f->out) + mid[2] * cosf(f->out);
        dye(mid[0] * CRAFT_UNIT + 0.5f * f->x, (float)f->type - up * CRAFT_UNIT * f->z, edge, n / 3, color);
        for (int i = 0; i < 3; ++i)
            for (int k = 0; k < 3; ++k)
                v[i].paint[k] = (uint8_t)(255.0f * fminf(1.0f, fmaxf(0.0f, 0.5f * color[k])));
    }
}

#define SET(c, r, g, b) ((c)[0] = (r), (c)[1] = (g), (c)[2] = (b))
#define TUBE(paint, ...) do { static const float t_[][5] = { __VA_ARGS__ }; \
    craft_tube(f, t_, (int)SDL_arraysize(t_), 0, 3, paint); } while (0)
#define STICK(paint, ...) do { static const float t_[][5] = { __VA_ARGS__ }; \
    craft_tube(f, t_, (int)SDL_arraysize(t_), 0, 4, paint); } while (0)
#define LOOP(paint, ...) do { static const float t_[][5] = { __VA_ARGS__ }; \
    craft_tube(f, t_, (int)SDL_arraysize(t_), 1, 3, paint); } while (0)
#define LUMP(paint, base, tall, fold, ...) do { static const float t_[][2] = { __VA_ARGS__ }; \
    craft_lump(f, t_, (int)SDL_arraysize(t_), base, tall, fold, 3, paint); } while (0)
#define PLATE(paint, kind, from, to, bevel, ...) do { static const float t_[][2] = { __VA_ARGS__ }; \
    wall_plate(f, t_, (int)SDL_arraysize(t_), from, to, bevel, kind, 0, paint); } while (0)

/* What is carried is cleaner than what hangs on a wall. */
static const Dm2Paint s_paintBlade = { {1.7f, 1.7f, 1.6f}, 1 };
static const Dm2Paint s_paintArmor = { {1.5f, 1.46f, 1.28f}, 1 };
static const Dm2Paint s_paintCoin = { {2.0f, 1.30f, 0.22f}, 1 };
static const Dm2Paint s_paintBuckle = { {1.9f, 1.25f, 0.40f}, 1 };
static const Dm2Paint s_dyeLeather = { {0.80f, 0.36f, 0.12f}, 3 };
static const Dm2Paint s_dyeHide = { {0.40f, 0.18f, 0.08f}, 3 };
static const Dm2Paint s_dyeWood = { {1.30f, 0.66f, 0.26f}, 0 };
static const Dm2Paint s_dyeRed = { {1.30f, 0.03f, 0.03f}, 4 };
static const Dm2Paint s_dyeWhite = { {1.65f, 1.65f, 1.60f}, 3 };
static const Dm2Paint s_dyeLinen = { {1.80f, 1.80f, 1.75f}, 4 };
static const Dm2Paint s_dyeBrown = { {1.05f, 0.48f, 0.14f}, 4 };
static const Dm2Paint s_dyeBlack = { {0.19f, 0.19f, 0.21f}, 4 };
static const Dm2Paint s_dyeBlue = { {0.15f, 0.95f, 1.60f}, 4 };
static const Dm2Paint s_dyeMail = { {1.7f, 1.7f, 1.68f}, 5 };
static const Dm2Paint s_gemRed = { {1.10f, 0.02f, 0.03f}, 1 };
static const Dm2Paint s_gemBlue = { {0.03f, 0.10f, 1.10f}, 1 };
static const Dm2Paint s_gemGreen = { {0.03f, 0.90f, 0.08f}, 1 };
static const Dm2Paint s_enamel = { {1.55f, 1.55f, 1.50f}, 3 };

/* A chain or cord. With `links` it is made of small rings. */
static void craft_chain(const DM2_ModernFixture *f, const float (*at)[2], int count, int closed,
                        float r, int links, const Dm2Paint *paint)
{
    float span = 0, step;
    int parts;
    for (int i = 0; i + 1 < count + closed; ++i)
        span += hypotf(at[(i + 1) % count][0] - at[i][0], (at[(i + 1) % count][1] - at[i][1]) / f->z);
    step = links ? 2.6f * r : 0.6f * r + 0.5f;
    parts = (int)(span / step) + 2;
    if (parts > 90) parts = 90;
    for (int i = 0; i < parts; ++i) {
        float p[8], q[8];
        craft_along(at[0], 2, count, closed, (float)i / (float)parts, p);
        craft_along(at[0], 2, count, closed, (float)(i + 1) / (float)parts, q);
        if (links) wall_ball(f, p[0], p[1], r, i & 1 ? 0.75f * r : 1.35f * r, (i & 1 ? 0.75f : 1.0f) * r * f->z,
                             i & 1 ? 1.3f * r : 0.7f * r, paint);
        else wall_bar(f, p[0], p[1], r, q[0], q[1], r, r, r, 3, paint);
    }
}

#define CHAIN(paint, closed, r, links, ...) do { static const float t_[][2] = { __VA_ARGS__ }; \
    craft_chain(f, t_, (int)SDL_arraysize(t_), closed, r, links, paint); } while (0)

/* A cut stone. */
static void craft_gem(const DM2_ModernFixture *f, float x, float y, float wide, float tall,
                      float from, float deep, const Dm2Paint *paint)
{
    float at[8][2];
    for (int i = 0; i < 8; ++i) {
        at[i][0] = x + wide * cosf(0.7854f * (float)i + 0.39f);
        at[i][1] = y + tall * sinf(0.7854f * (float)i + 0.39f);
    }
    wall_plate(f, (const float (*)[2])at, 8, from, from + deep, 0.45f * wide, 3, 0, paint);
}

/* A ring that lies in the picture. */
static void craft_hoop(const DM2_ModernFixture *f, float x, float y, float wide, float tall, float out,
                       float r, const Dm2Paint *paint)
{
    float at[12][5];
    for (int i = 0; i < 12; ++i) {
        const float a = 0.5235988f * (float)i;
        at[i][0] = x + wide * cosf(a);
        at[i][1] = y + tall * sinf(a);
        at[i][2] = out;
        at[i][3] = at[i][4] = r;
    }
    craft_tube(f, (const float (*)[5])at, 12, 1, 3, paint);
}

/* A ring around a tube that runs along the picture. */
typedef struct Dm2Wrap { const DM2_ModernFixture *f; float x, y, out, r, wide, thick; } Dm2Wrap;

static void wrap_point(const void *shape, float a, float b, float to[3])
{
    const Dm2Wrap *s = shape;
    const float turn = 6.2831853f * a, over = 6.2831853f * b;
    const float r = s->r + s->thick * sinf(over);
    wall_at(s->f, s->x + s->wide * cosf(over), s->y + r * cosf(turn) * s->f->z,
            s->out + r * sinf(turn), to);
}

static void craft_band(const DM2_ModernFixture *f, float x, float y, float out, float r,
                       float wide, float thick, const Dm2Paint *paint)
{
    const Dm2Wrap band = { f, x, y, out, r, 0.5f * wide, thick };
    float mid[3];
    wall_at(f, x, y, out, mid);
    /* Its inner half is hidden in the tube. */
    add_patch(wrap_point, &band, 24, 8, 3, mid, (float[2]){ 0.1f, 0.02f }, paint, 0);
}

/* ---- Patterns ---- */

static float craft_noise(float x, float y, float scale, int salt)
{
    return noise3((float[3]){ x * scale, y * scale, 0.5f }, 1.0f, 1.0f, salt);
}

/* Bands of plates that overlap. */
static void dye_bands(float x, float y, float edge, int face, float c[3])
{
    (void)edge; (void)face;
    if (sinf(1.9f * x + 0.35f * y) > 0.88f) for (int k = 0; k < 3; ++k) c[k] *= 0.35f;
}

static void dye_rainbow(float x, float y, float edge, int face, float c[3])
{
    static const float band[7][3] = { {1.8f, 1.5f, 0.05f}, {1.8f, 0.7f, 0.03f}, {1.4f, 0.04f, 0.03f},
        {0.05f, 0.9f, 0.05f}, {0.9f, 0.15f, 1.4f}, {0.25f, 0.05f, 0.4f}, {0.05f, 0.3f, 1.5f} };
    int i = (int)((x - 3.0f + 0.4f * y) / 6.0f);
    (void)edge; (void)face;
    i = i < 0 ? 0 : i > 6 ? 6 : i;
    SET(c, band[i][0], band[i][1], band[i][2]);
}

static void dye_scales(float x, float y, float edge, int face, float c[3])
{
    const float scale = sinf(2.3f * x) * sinf(2.3f * y + 1.1f * x);
    (void)edge; (void)face;
    for (int k = 0; k < 3; ++k) c[k] *= scale > 0 ? 1.15f : 0.35f;
}

static void dye_beetle(float x, float y, float edge, int face, float c[3])
{
    (void)edge; (void)face;
    if (craft_noise(x, y, 0.9f, 201) > 0.56f) SET(c, 1.9f, 1.4f, 0.05f);
}

static void dye_toadstool(float x, float y, float edge, int face, float c[3])
{
    static const float spot[][3] = { {8, 2.0f, 1.8f}, {12.5f, 1.6f, 1.5f}, {11, 4.6f, 1.9f}, {15.5f, 4.4f, 1.7f},
                                     {18.5f, 7.5f, 1.5f}, {15, 7.4f, 1.3f} };
    (void)edge; (void)face;
    for (size_t i = 0; i < SDL_arraysize(spot); ++i)
        if (hypotf(x - spot[i][0], 1.4f * (y - spot[i][1])) < spot[i][2]) SET(c, 1.3f, 0.03f, 0.03f);
}

static void dye_speckle(float x, float y, float edge, int face, float c[3])
{
    (void)edge; (void)face;
    if (craft_noise(x, y, 1.1f, 202) > 0.67f) SET(c, 1.7f, 1.65f, 1.5f);
}

static void dye_blue_trim(float x, float y, float edge, int face, float c[3])
{
    (void)face;
    if (s_dm2gl.sixteen) {
        /* Gold streaks instead of the blue hem. */
        if (edge > 0.93f || craft_noise(0.35f * x + y, 2.2f * y, 0.5f, 203) > 0.68f) SET(c, 1.8f, 0.95f, 0.10f);
        return;
    }
    if ((edge > 0.90f && x < 41 && y > 4) || (x < 40 && y > 5 && craft_noise(0.6f * x, 3.0f * y, 0.45f, 203) > 0.58f))
        SET(c, 0.20f, 1.45f, 1.75f);
}

static void dye_wood_shield(float x, float y, float edge, int face, float c[3])
{
    const float grain = craft_noise(0.25f * x, 1.6f * y, 1.0f, 204);
    (void)edge; (void)face;
    SET(c, 0.55f + 0.75f * grain, 0.25f + 0.38f * grain, 0.09f + 0.10f * grain);
    if (fabsf(y - 6.2f) < 0.35f || fabsf(y - 14.5f) < 0.35f) for (int k = 0; k < 3; ++k) c[k] *= 0.25f;
}

static void dye_painted_shield(float x, float y, float edge, int face, float c[3])
{
    /* Two black wedges and a black bar on white. */
    (void)edge; (void)face;
    if ((x < 23 && y < 9.5f - 0.18f * (x - 4)) || (x > 35 && x < 43 && y < 9.5f) ||
        (x > 37 && x < 58 && y >= 9.5f && y < 15.5f - 0.18f * (x - 37))) SET(c, 0.07f, 0.07f, 0.08f);
}

static void dye_cross_shield(float x, float y, float edge, int face, float c[3])
{
    const float grain = craft_noise(0.2f * x, 1.4f * y, 1.0f, 205);
    (void)edge; (void)face;
    for (int k = 0; k < 3; ++k) c[k] *= 0.75f + 0.5f * grain;
    if (fabsf(x - 38.0f + 0.12f * (y - 10)) < 0.9f || (x > 38 && fabsf(y - 10.3f) < 0.6f)) SET(c, 0.03f, 1.0f, 1.3f);
}

static void dye_iron(float x, float y, float edge, int face, float c[3])
{
    const float n = craft_noise(x, 2 * y, 0.35f, 206), rust = craft_noise(x, 2 * y, 0.6f, 207);
    (void)edge; (void)face;
    for (int k = 0; k < 3; ++k) c[k] *= 0.6f + 0.8f * n;
    if (rust > 0.66f) SET(c, 0.75f, 0.28f, 0.07f);
}

static void dye_sunrise(float x, float y, float edge, int face, float c[3])
{
    const float dx = x - 37.5f, dy = 1.9f * (11.0f - y), r = hypotf(0.8f * dx, dy), a = atan2f(dy, 0.8f * dx);
    (void)edge; (void)face;
    if (r < 7) SET(c, 1.95f, 1.7f, 0.10f);
    else if (r < 12) SET(c, 1.9f, 0.95f, 0.05f);
    else if (sinf(17 * a) > 0.05f) SET(c, 1.7f, 0.62f, 0.04f);
    else SET(c, 0.12f, 0.30f, 0.75f);
}

static void dye_ember(float x, float y, float edge, int face, float c[3])
{
    (void)edge; (void)face;
    if (y > 5 && craft_noise(x, 1.4f * y, 0.45f, 208) > 0.36f) SET(c, 2.4f, 0.10f, 0.03f);
}

static void dye_eye(float x, float y, float edge, int face, float c[3])
{
    const float r = hypotf((x - 13) / 6.0f, (y - 5.2f + 0.25f * (x - 13)) / 3.4f);
    const float vein = fabsf(sinf(0.9f * x + 2.5f * craft_noise(x, y, 0.3f, 209)) );
    (void)edge; (void)face;
    if (r < 0.40f) SET(c, 0.03f, 0.03f, 0.03f);
    else if (r < 1.0f) SET(c, 1.15f, 0.03f, 0.02f);
    else if (vein < 0.05f && y > 6) SET(c, 1.35f, 0.75f, 0.65f);
}

static void dye_dull_rows(float x, float y, float edge, int face, float c[3])
{
    const float n = craft_noise(x, 1.4f * y, 0.6f, 211);
    (void)edge; (void)face;
    for (int k = 0; k < 3; ++k) c[k] *= n > 0.58f ? 1.1f : n > 0.42f ? 0.75f : 0.45f;
}

/* The other shape of some things on the Amiga and FM Towns. */
static void dye_star(float x, float y, float edge, int face, float c[3])
{
    const float dx = x - 15.6f, dy = y - 2.0f, r = hypotf(dx, 0.8f * dy), a = atan2f(dy, dx);
    const float ray = fabsf(a / 0.5236f - floorf(a / 0.5236f) - 0.5f);
    (void)edge; (void)face;
    if (r < 3.5f || ray < 0.5f * (1.0f - r / 14.5f)) SET(c, 1.9f, 1.35f, 0.06f);
}

static void dye_gold_marks(float x, float y, float edge, int face, float c[3])
{
    (void)face;
    if (edge > 0.97f || fabsf(craft_noise(0.5f * x, 1.3f * y, 0.5f, 210) - 0.5f) < 0.07f) SET(c, 1.9f, 1.25f, 0.06f);
}

static void dye_gold_tips(float x, float y, float edge, int face, float c[3])
{
    const float dx = (x - 24.4f) / 23.0f, dy = (y - 9.6f) / 10.0f, r = hypotf(dx, dy);
    (void)edge; (void)face;
    if (r > 0.80f) SET(c, 1.9f, 1.45f, 0.10f);
}

static void dye_yarn(float x, float y, float edge, int face, float c[3])
{
    (void)edge; (void)face;
    if (sinf(2.4f * x + 1.4f * y) > 0.25f) SET(c, 0.05f, 0.75f, 1.5f);
}

/* ---- The items ---- */

static void craft_shield(const DM2_ModernFixture *f, int type)
{
    /* 31, 42 and 47 have a narrower picture. */
    const float left = type == 31 || type == 42 || type == 47 ? -6.0f : 0.0f;
    static const float edge[14][2] = { {7, 11}, {9, 5.5f}, {15, 3.2f}, {25, 2.4f}, {38, 3}, {52, 5.2f}, {66, 8},
        {75, 10.6f}, {66, 13.2f}, {54, 16}, {40, 18.2f}, {25, 19.6f}, {14, 18.8f}, {9, 16} };
    static const Dm2Paint rims[] = { {{1.30f, 0.03f, 0.03f}, 1}, {{2.0f, 1.35f, 0.12f}, 1}, {{1.7f, 1.7f, 1.7f}, 1},
                                     {{1.15f, 1.15f, 1.05f}, 1} };
    static const Dm2Paint faces[] = { {{0.75f, 0.02f, 0.02f}, 3}, {{0.03f, 0.75f, 1.10f}, 1}, {{0.8f, 0.4f, 0.15f}, 3},
                                      {{1.10f, 1.10f, 1.12f}, 1}, {{1.6f, 1.6f, 1.55f}, 3}, {{1.55f, 0.62f, 0.06f}, 3},
                                      {{0.04f, 0.10f, 1.25f}, 1} };
    float at[14][2], rim[14][5];
    const Dm2Paint *face = &faces[type == 28 ? 0 : type == 29 ? (s_dm2gl.sixteen ? 6 : 1) : type == 30 ? 2 : type == 47 ? 4 : type == 52 ? 5 : 3];
    const Dm2Paint *band = &rims[type == 28 ? 0 : type == 29 && !s_dm2gl.sixteen ? 1 : type == 52 ? 3 : 2];
    const int first = s_dm2gl.count, dish = type != 29;
    for (int i = 0; i < 14; ++i) {
        at[i][0] = rim[i][0] = edge[i][0] + left;
        at[i][1] = rim[i][1] = edge[i][1] - (left != 0 ? 1.0f : 0.0f);
        rim[i][2] = 5.5f;
        rim[i][3] = type == 52 ? 1.9f : 1.5f;
        rim[i][4] = 1.3f;
    }
    /* All but one lie with the hollow side up. */
    craft_lump(f, (const float (*)[2])at, 14, 5.5f, dish ? -5.0f : 4.5f, 0, 3, face);
    if (type == 30) craft_dye(f, first, dye_wood_shield);
    if (type == 47) craft_dye(f, first, dye_painted_shield);
    if (type == 52) craft_dye(f, first, dye_cross_shield);
    craft_tube(f, (const float (*)[5])rim, 14, 1, 3, band);
    if (type == 52)
        for (int i = 0; i < 16; ++i) {
            float p[8];
            craft_along(rim[0], 5, 14, 1, ((float)i + 0.5f) / 16.0f, p);
            wall_ball(f, p[0], p[1], 7, 0.9f, 1.2f, 0.7f, i % 5 == 2 ? &s_paintCoin : &s_paintBlade);
        }
    if (type == 28 || type == 52 || type == 30) {
        const Dm2Paint *strap = type == 30 ? &s_paintCoin : &s_paintBlack;
        const float x = type == 30 ? 20.0f : 21.0f, y = type == 30 ? 8.0f : 9.5f;
        const float loop[4][5] = { {x + 2, y, 4, 1.1f, 0.8f}, {x + 13, y, 4, 1.1f, 0.8f},
                                   {x + 11, y + 5.5f, 4, 1.1f, 0.8f}, {x, y + 5.5f, 4, 1.1f, 0.8f} };
        for (int i = 0; i < 4; ++i) {
            wall_bar(f, loop[i][0], loop[i][1], 3.6f, loop[(i + 1) % 4][0], loop[(i + 1) % 4][1], 3.6f, 1.1f, 1.1f, 3, strap);
            wall_ball(f, loop[i][0], loop[i][1], 4.2f, 1.3f, 1.6f, 1.0f, &s_paintBlade);
        }
    } else if (dish) {
        TUBE(&s_dyeLeather, {38, 6, 3, 2.2f, 0.7f}, {31, 8, 6, 2.4f, 0.8f}, {28, 11, 6.5f, 2.4f, 0.8f}, {31, 16, 3, 2.2f, 0.7f});
        TUBE(&s_paintBlade, {20, 7.5f, 3, 0.9f, 0.9f}, {16.5f, 9, 6, 0.9f, 0.9f}, {17, 12, 6, 0.9f, 0.9f}, {19, 13.5f, 3, 0.9f, 0.9f});
    }
}

static void craft_weapon(const DM2_ModernFixture *f, int type)
{
    static const Dm2Paint ivory = { {1.9f, 1.55f, 0.85f}, 1 };
    static const Dm2Paint cobra = { {0.72f, 0.34f, 0.11f}, 3 };
    static const Dm2Paint blossom = { {0.04f, 0.10f, 1.35f}, 3 };
    static const Dm2Paint leaf = { {0.15f, 0.75f, 0.28f}, 3 };
    int first = s_dm2gl.count;
    switch (type) {
    case 7: /* scythe */
        STICK(&s_dyeWood, {22, 2, 1, 1.2f, 1.2f}, {32, 4, 1.5f, 1.2f, 1.2f}, {40, 8, 1.5f, 1.2f, 1.2f}, {50, 13, 1.5f, 1.2f, 1.2f},
              {60, 14.5f, 1.2f, 1.2f, 1.2f}, {68, 14, 1, 1.1f, 1.1f});
        STICK(&s_dyeWood, {68, 14, 1, 1, 1}, {69, 11, 3, 1, 1}, {68, 8, 4, 1, 1}, {66, 8, 4, 1.1f, 1.1f});
        STICK(&s_dyeWood, {39, 7.5f, 1.5f, 1, 1}, {39.3f, 4, 3, 1, 1}, {39, 0.8f, 4, 1.1f, 1.1f});
        TUBE(&s_paintBlade, {0.5f, 16, 1, 0.2f, 0.2f}, {5, 11, 1.4f, 1.7f, 0.5f}, {13, 5, 1.6f, 2.8f, 0.6f},
             {20, 2, 1.6f, 2.6f, 0.7f}, {24, 1.8f, 1.5f, 1.4f, 0.9f});
        craft_hoop(f, 23.5f, 2, 1.2f, 1.6f, 2, 0.6f, &s_paintIron);
        break;
    case 17: /* forked blade */
        TUBE(&s_paintBlade, {2, 6.4f, 1.5f, 1.4f, 1.3f}, {7, 6.4f, 1.5f, 1.6f, 1.4f}, {13, 6.3f, 1.5f, 1.3f, 1.3f});
        wall_ball(f, 1.5f, 6.5f, 1.5f, 1.6f, 2.4f, 1.6f, &s_paintCoin);
        TUBE(&s_paintBlade, {15, 6, 1.5f, 1.3f, 0.7f}, {21, 3.8f, 1.5f, 1.5f, 0.6f}, {28.5f, 2, 1.5f, 0.2f, 0.2f});
        TUBE(&s_paintBlade, {15, 7, 1.5f, 1.3f, 0.7f}, {20, 10.4f, 1.5f, 1.5f, 0.6f}, {27, 13, 1.5f, 0.2f, 0.2f});
        wall_ball(f, 14.6f, 6.4f, 2, 2.1f, 2.9f, 2, &s_gemBlue);
        break;
    case 29: /* whip */
        TUBE(&s_dyeHide, {1, 10.5f, 2, 1.9f, 1.9f}, {16, 10.5f, 2, 1.9f, 1.9f}, {33, 10.5f, 2, 1.9f, 1.9f});
        TUBE(&s_dyeLeather, {33, 10.5f, 2, 2, 2}, {46, 10.5f, 2, 1.8f, 1.8f});
        for (int i = 0; i < 9; ++i) craft_band(f, 4 + 3.3f * (float)i, 10.5f, 2, 1.95f, 0.7f, 0.5f, &s_dyeLeather);
        craft_band(f, 41, 10.5f, 2, 2.2f, 1.4f, 0.9f, &s_dyeHide);
        TUBE(&s_paintBlade, {46, 10.5f, 2, 1.8f, 1.8f}, {51, 10.6f, 2, 1.4f, 1.4f}, {55, 11, 2, 0.4f, 0.4f});
        TUBE(&s_dyeHide, {44, 9, 3, 1, 1}, {36, 8, 1.5f, 0.9f, 0.9f}, {29, 6.6f, 1, 0.9f, 0.9f}, {23, 5.6f, 1, 0.9f, 0.9f},
             {23, 2.8f, 1, 0.9f, 0.9f}, {29, 1, 1, 0.9f, 0.9f}, {40, 1.2f, 1, 0.8f, 0.8f}, {49, 3.2f, 1, 0.8f, 0.8f},
             {57, 3, 1, 0.8f, 0.8f}, {61, 5.5f, 1, 1.1f, 1}, {63.5f, 9, 1, 0.5f, 0.5f});
        break;
    case 35: /* wand of many colors */
        TUBE(&s_enamel, {4, 2.6f, 1.4f, 0.8f, 0.8f}, {10, 3.4f, 1.4f, 1.1f, 1.1f}, {17, 4, 1.4f, 1.3f, 1.3f}, {25, 5.4f, 1.4f, 1.5f, 1.4f},
             {34, 6.6f, 1.4f, 1.6f, 1.5f}, {43, 7.8f, 1.4f, 1.3f, 1.3f});
        craft_dye(f, first, dye_rainbow);
        break;
    case 36: { /* twisted staff */
        float wire[118][5];
        float turn = 0, x = 1.5f;
        for (int i = 0; i < 118; ++i) {
            const int tight = x > 26 && x < 45;
            turn += tight ? 1.0f : 0.62f;
            x += tight ? 0.30f : 0.72f;
            wire[i][0] = fminf(x, 57.0f);
            wire[i][1] = 4 + 2.0f * cosf(turn);
            wire[i][2] = 2.4f + 1.8f * sinf(turn);
            wire[i][3] = wire[i][4] = 0.75f;
        }
        craft_tube(f, (const float (*)[5])wire, 118, 0, 3, &s_paintBlade);
        TUBE(&s_paintIron, {2, 4, 2.4f, 0.6f, 0.6f}, {57, 4, 2.4f, 0.6f, 0.6f});
        TUBE(&s_paintCoin, {56, 5.4f, 2.4f, 1.2f, 1.6f}, {60, 3.4f, 2.6f, 2.9f, 2.4f}, {63.5f, 1.4f, 2.4f, 2, 1.8f}, {66, 1.6f, 2.2f, 0.4f, 0.4f});
        TUBE(&s_paintCoin, {59, 5, 2.4f, 1, 1}, {63, 4.4f, 2.6f, 1, 1}, {66, 3.6f, 2.4f, 0.3f, 0.3f});
        break; }
    case 37: /* staff with a green stone in a ring */
        STICK(&s_dyeWood, {6, 5, 1.8f, 1.5f, 1.5f}, {26, 5, 1.8f, 1.5f, 1.5f}, {46, 5, 1.8f, 1.5f, 1.5f});
        TUBE(&s_paintBlade, {0.8f, 5, 1.8f, 1.5f, 1.5f}, {6, 5, 1.8f, 1.8f, 1.8f});
        TUBE(&s_paintCoin, {44, 5, 1.8f, 1.9f, 1.9f}, {50, 5, 1.8f, 1.2f, 1.2f});
        LOOP(&s_paintCoin, {49.5f, 4.9f, 1.8f, 1, 1}, {54, 0.9f, 1.8f, 1, 1}, {64, 0.9f, 1.8f, 1, 1}, {69.6f, 4.9f, 1.8f, 1, 1},
             {64, 9, 1.8f, 1, 1}, {54, 9, 1.8f, 1, 1});
        for (int i = 0; i < 4; ++i)
            wall_bar(f, i & 1 ? 65 : 53, i & 2 ? 8.6f : 1.3f, 1.8f, 59, 4.9f, 2, 0.6f, 0.6f, 3, &s_paintCoin);
        craft_gem(f, 59, 4.9f, 4.4f, 2.9f, 0.5f, 3.6f, &s_gemGreen);
        break;
    case 39: /* golden staff with a cross blade */
        TUBE(&ivory, {1.5f, 6.5f, 2, 1.3f, 1.3f}, {4, 6.5f, 2, 1.9f, 1.9f}, {27, 6.5f, 2, 1.9f, 1.9f}, {29, 6.5f, 2, 1.2f, 1.2f});
        TUBE(&ivory, {28, 6.5f, 2, 0.9f, 0.9f}, {52, 6.4f, 2, 0.7f, 0.7f});
        craft_band(f, 4.6f, 6.5f, 2, 2, 1.1f, 0.7f, &s_paintCoin);
        craft_band(f, 26, 6.5f, 2, 2, 1.1f, 0.7f, &s_paintCoin);
        wall_ball(f, 32.5f, 6.6f, 2, 2, 2.6f, 2, &s_paintCoin);
        TUBE(&s_paintCoin, {37.5f, 11.4f, 2, 0.9f, 0.9f}, {42, 6.5f, 2.4f, 1.2f, 1.2f}, {45.5f, 1.5f, 2, 0.9f, 0.9f});
        PLATE(&s_paintCoin, 3, 1, 2.8f, 0.7f, {42, 0.2f}, {49, 0.2f}, {47.5f, 2.4f}, {43.5f, 2.6f});
        PLATE(&s_paintCoin, 3, 1, 2.8f, 0.7f, {33, 12.8f}, {34.5f, 10.2f}, {39.5f, 10}, {41, 12.8f});
        craft_gem(f, 42, 6.5f, 1.8f, 1.8f, 2.6f, 1.6f, &s_gemRed);
        break;
    case 40: /* cobra staff */
        TUBE(&cobra, {0.5f, 11, 1.2f, 0.6f, 0.6f}, {9, 10.5f, 1.4f, 1.1f, 1.1f}, {16, 7.2f, 1.6f, 1.3f, 1.3f}, {23.5f, 4, 1.6f, 1.4f, 1.4f},
             {31, 7, 1.6f, 1.4f, 1.4f}, {37, 9.2f, 1.6f, 1.4f, 1.4f}, {44, 7.4f, 1.6f, 1.6f, 1.5f}, {52, 4, 2, 2.2f, 1.6f}, {61, 3.6f, 3, 2.2f, 1.7f}, {68, 9, 4, 1.8f, 1.7f});
        LUMP(&cobra, 1, 2.2f, 0, {43, 8}, {48, 3.6f}, {54, 0.9f}, {60, 0.9f}, {64.5f, 4}, {67.5f, 8.5f}, {63, 8.6f}, {57, 7.8f}, {50, 8});
        craft_dye(f, first, dye_scales);
        TUBE(&cobra, {65, 7, 4, 1.8f, 1.6f}, {68, 9, 4.5f, 2, 1.8f}, {70, 10.6f, 4, 1, 0.9f});
        wall_ball(f, 68, 8.2f, 6, 0.6f, 0.8f, 0.5f, &s_gemRed);
        break;
    case 26: { /* crossbow */
        static const Dm2Paint oak = { {1.05f, 0.45f, 0.13f}, 0 }, horn = { {1.25f, 1.02f, 0.66f}, 3 };
        STICK(&oak, {2.5f, 6.6f, 3, 1.6f, 1.6f}, {6, 6, 3, 2.4f, 2}, {12, 6.8f, 3, 2.2f, 2}, {20, 11, 3, 2.2f, 2}, {30, 12.4f, 3, 2.2f, 2}, {38, 14.4f, 2.8f, 1.5f, 1.6f}, {46, 15, 2.6f, 1.9f, 1.9f}, {53, 16.4f, 2.4f, 2.3f, 2.1f}, {58.5f, 17, 2.2f, 1.9f, 1.8f});
        STICK(&horn, {13, 10.6f, 4.6f, 2, 1.1f}, {19, 9, 4.8f, 1.9f, 1.1f}, {26, 5.4f, 5, 1.5f, 0.9f}, {32.5f, 1.8f, 5.4f, 0.8f, 0.6f});
        STICK(&horn, {15, 10, 4.6f, 2, 1.1f}, {10, 12.6f, 4.2f, 1.8f, 1.1f}, {5, 15.6f, 3.4f, 1.4f, 0.9f}, {0.8f, 18.6f, 2.4f, 0.7f, 0.6f});
        STICK(&s_paintSteel, {13, 7.4f, 5, 0.9f, 0.6f}, {20, 5.2f, 5.4f, 0.9f, 0.6f}, {32, 0.7f, 5.6f, 0.5f, 0.5f});
        STICK(&s_paintSteel, {12, 8.4f, 5, 0.9f, 0.6f}, {5, 12.6f, 4.2f, 0.9f, 0.6f}, {0.6f, 17.4f, 2.6f, 0.5f, 0.5f});
        wall_bar(f, 32.4f, 1.8f, 5.4f, 31, 11.4f, 5.4f, 0.22f, 0.22f, 3, &s_dyeWhite);
        wall_bar(f, 0.8f, 18.4f, 2.6f, 31, 11.6f, 5.4f, 0.22f, 0.22f, 3, &s_dyeWhite);
        wall_ball(f, 31, 11.4f, 4.8f, 1.5f, 1.3f, 1, &s_paintSteel);
        TUBE(&s_paintSteel, {5.4f, 5, 3.6f, 0.6f, 0.6f}, {6, 1.6f, 4, 0.6f, 0.6f}, {9, 0.8f, 4, 0.6f, 0.6f}, {10.4f, 2, 4, 0.6f, 0.6f}, {10.2f, 5.4f, 3.6f, 0.6f, 0.6f});
        TUBE(&s_paintSteel, {33, 11.6f, 5, 0.8f, 0.7f}, {38, 11.4f, 5, 0.8f, 0.7f}, {41, 9.6f, 5, 0.5f, 0.5f});
        TUBE(&s_paintIron, {36, 15.6f, 3, 0.7f, 0.7f}, {39, 18, 3, 0.6f, 0.6f}, {45, 19, 2.6f, 0.5f, 0.5f});
        break; }
    case 27: { /* arrow: a golden shaft with two pale rings and gray feathers */
        static const Dm2Paint shaft = { {1.55f, 0.92f, 0.16f}, 3 }, dull = { {0.75f, 0.40f, 0.10f}, 3 };
        static const Dm2Paint gray = { {0.85f, 0.85f, 0.80f}, 3 }, gold = { {1.55f, 1.25f, 0.45f}, 3 };
        wall_bar(f, 1, 2.5f, 2, 22, 2.5f, 2, 0.75f, 0.75f, 3, &dull);
        wall_bar(f, 22, 2.5f, 2, 42, 2.5f, 2, 0.75f, 0.75f, 3, &shaft);
        for (int i = 0; i < 2; ++i) wall_bar(f, 17.4f + 3.4f * (float)i, 2.5f, 2, 18.8f + 3.4f * (float)i, 2.5f, 2, 0.95f, 0.95f, 3, &s_dyeWhite);
        PLATE(&gray, 3, 1.7f, 2.3f, 0.15f, {0.5f, 0.3f}, {6, 0.3f}, {9.5f, 2.2f}, {1.6f, 2.2f});
        PLATE(&gold, 3, 1.7f, 2.3f, 0.15f, {1.6f, 2.8f}, {9.5f, 2.8f}, {6, 4.7f}, {0.5f, 4.7f});
        wall_petal(f, (const float[3][3]){ {9, 2.5f, 2.4f}, {5, 2.4f, 4.6f}, {1, 2.5f, 4.4f} }, 0.5f, &gray);
        STICK(&s_paintBlade, {41.4f, 2.5f, 2, 1.0f, 0.9f}, {42.2f, 2.5f, 2, 1.9f, 0.8f}, {46, 2.5f, 2, 0.1f, 0.1f});
        break; }
    case 28: { /* slayer: a moon on a black shaft */
        static const Dm2Paint vane = { {0.22f, 0.62f, 0.30f}, 3 };
        wall_bar(f, 3, 3.5f, 2, 46, 3.5f, 2, 0.7f, 0.7f, 3, &s_paintBlack);
        STICK(&s_paintBlade, {3.6f, 0.2f, 2, 0.3f, 0.4f}, {1.6f, 1.6f, 2, 0.8f, 0.6f}, {0.9f, 3.5f, 2, 1.1f, 0.7f}, {1.6f, 5.4f, 2, 0.8f, 0.6f}, {3.6f, 6.8f, 2, 0.3f, 0.4f});
        PLATE(&vane, 3, 1.6f, 2.4f, 0.2f, {37.5f, 2.6f}, {40, 0.2f}, {46.5f, 0.2f}, {45, 3.5f}, {46.5f, 6.8f}, {40, 6.8f}, {37.5f, 4.4f});
        break; }
    case 33: { /* crooked branch with pale leaves */
        static const Dm2Paint bark = { {1.15f, 0.48f, 0.13f}, 0 }, pale = { {0.55f, 1.25f, 0.60f}, 3 };
        STICK(&bark, {0.5f, 9, 1.4f, 0.8f, 0.8f}, {6, 7.8f, 1.6f, 1.3f, 1.3f}, {13, 7.2f, 1.6f, 1.3f, 1.3f}, {19, 5, 2, 1.4f, 1.4f}, {25, 4.4f, 2, 1.5f, 1.5f}, {31, 6, 1.8f, 1.4f, 1.4f}, {38, 5.6f, 1.6f, 1.2f, 1.2f}, {46, 7.4f, 1.5f, 1.2f, 1.2f}, {54, 7.4f, 1.5f, 1, 1}, {59, 6, 1.6f, 0.5f, 0.5f});
        STICK(&bark, {7, 7.8f, 1.6f, 1, 1}, {4.4f, 6, 2.4f, 0.8f, 0.8f}, {3, 3.8f, 3, 0.4f, 0.4f});
        STICK(&bark, {23, 4.6f, 2, 1.1f, 1.1f}, {25.6f, 2.8f, 3, 0.9f, 0.9f}, {24, 0.4f, 4, 0.4f, 0.4f});
        STICK(&bark, {36, 5.8f, 1.6f, 1, 1}, {39.4f, 3.8f, 2.6f, 0.8f, 0.8f}, {42.6f, 1.6f, 3.4f, 0.4f, 0.4f});
        wall_petal(f, (const float[3][3]){ {22.5f, 4.4f, 2.5f}, {18, 1.2f, 3.8f}, {12, 0.6f, 3} }, 1.4f, &pale);
        wall_petal(f, (const float[3][3]){ {51, 5.6f, 2.4f}, {46.6f, 2.6f, 4}, {43.6f, 0.4f, 3} }, 2, &pale);
        break; }
    case 41: { /* branch with blue flowers */
        static const float bloom[3][2] = { {43, 2.6f}, {46, 11}, {35, 12.6f} };
        static const float leaves[5][4] = { {15, 3.6f, 11, 0.6f}, {25, 3.4f, 24, 0.2f}, {18, 5, 18.5f, 9.5f}, {30, 5.4f, 33, 8.6f}, {36, 12, 39.5f, 13.6f} };
        STICK(&s_dyeWood, {0.5f, 3.6f, 1.4f, 1.5f, 1.4f}, {10, 4.8f, 1.4f, 1.3f, 1.3f}, {20, 4.6f, 1.4f, 1.2f, 1.2f}, {30, 3.6f, 1.4f, 0.9f, 0.9f}, {42, 2.4f, 1.6f, 0.5f, 0.5f});
        STICK(&s_dyeWood, {24, 4.8f, 1.4f, 1, 1}, {34, 7, 1.4f, 0.8f, 0.8f}, {45, 10.5f, 1.6f, 0.5f, 0.5f});
        STICK(&s_dyeWood, {22, 5, 1.4f, 1, 1}, {29, 8.8f, 1.4f, 0.7f, 0.7f}, {34, 12, 1.6f, 0.5f, 0.5f});
        for (int i = 0; i < 5; ++i)
            wall_petal(f, (const float[3][3]){ {leaves[i][0], leaves[i][1], 1.5f}, {0.5f * (leaves[i][0] + leaves[i][2]),
                0.5f * (leaves[i][1] + leaves[i][3]), 3.2f}, {leaves[i][2], leaves[i][3], 1.2f} }, 1.5f, &leaf);
        for (int i = 0; i < 3; ++i) {
            for (int k = 0; k < 5; ++k) {
                const float a = 1.2566f * (float)k + (float)i;
                wall_ball(f, bloom[i][0] + 1.7f * cosf(a), bloom[i][1] + 1.6f * sinf(a), 2, 1.35f, 1.3f, 0.6f, &blossom);
            }
            wall_ball(f, bloom[i][0], bloom[i][1], 2.6f, 0.8f, 0.9f, 0.6f, &s_dyeWhite);
        }
        break; }
    case 42: /* double trident */
        TUBE(&s_paintCoin, {5, 9.5f, 1.8f, 1, 1}, {20, 9.5f, 1.8f, 1.2f, 1.2f}, {42, 9.5f, 1.8f, 1.2f, 1.2f}, {61, 9.2f, 1.8f, 1, 1});
        TUBE(&s_paintCoin, {7, 9.5f, 1.8f, 2, 1.6f}, {4, 9.5f, 1.8f, 1.6f, 1.3f}, {1.5f, 9.6f, 1.8f, 0.2f, 0.2f});
        TUBE(&s_paintCoin, {60, 9.2f, 1.8f, 2, 1.6f}, {63, 9.1f, 1.8f, 1.6f, 1.3f}, {66, 9, 1.8f, 0.2f, 0.2f});
        for (int end = 0; end < 2; ++end)
            for (int side = 0; side < 2; ++side) {
                const float s = side ? 1.0f : -1.0f, x = end ? 49.0f : 18.5f, way = end ? 1.0f : -1.0f;
                const float prong[6][5] = { {x, 9.5f, 1.8f, 1, 1}, {x - 0.5f * way, 9.5f + 3 * s, 1.8f, 1, 1}, {x + 1.5f * way, 9.5f + 5.4f * s, 1.8f, 1, 1},
                    {x + 6 * way, 9.5f + 6 * s, 1.8f, 1.1f, 1.1f}, {x + 9 * way, 9.5f + 6 * s, 1.8f, 1.8f, 1.5f}, {x + 13 * way, 9.5f + 6 * s, 1.8f, 0.2f, 0.2f} };
                craft_tube(f, prong, 6, 0, 3, &s_paintCoin);
            }
        wall_ball(f, 18.5f, 9.5f, 1.8f, 1.8f, 2.4f, 1.8f, &s_paintCoin);
        wall_ball(f, 49, 9.5f, 1.8f, 1.8f, 2.4f, 1.8f, &s_paintCoin);
        break;
    default: /* jeweled beetle */
        wall_ball(f, 10, 3.8f, 3, 5.8f, 3.6f, 3.6f, &s_gemRed);
        craft_dye(f, first, dye_beetle);
        wall_ball(f, 15.3f, 5.6f, 3, 2, 1.9f, 1.8f, &s_paintBlack);
        craft_gem(f, 14.8f, 5.4f, 1.2f, 1, 4.2f, 1, &s_gemGreen);
        for (int i = 0; i < 6; ++i) {
            const float s = i & 1 ? 1.0f : -1.0f, x = 6 + 3.5f * (float)(i / 2);
            wall_bar(f, x, 4 + 2 * s, 2, x + 0.5f * s - 1, 4.4f + 4 * s, 3, 0.5f, 0.4f, 3, &s_paintBlack);
            wall_bar(f, x + 0.5f * s - 1, 4.4f + 4 * s, 3, x + 1 + s, 5 + 4.8f * s, 0.2f, 0.4f, 0.2f, 3, &s_paintBlack);
        }
        break;
    }
}

/* The parts of the suit of black cloth and white plates. */
static void craft_suit(const DM2_ModernFixture *f, int type)
{
    int first;
    switch (type) {
    case 43:
        LUMP(&s_dyeBlack, 0.5f, 6, 1.2f, {1, 14}, {3, 4}, {10, 1}, {22, 1.5f}, {30, 6}, {33, 12}, {28, 17}, {14, 18}, {4, 17});
        first = s_dm2gl.count;
        LUMP(&s_enamel, 5.6f, 3.4f, 0, {0.4f, 13}, {1, 5}, {4, 0.6f}, {9, 1}, {9.4f, 8}, {8, 14});
        LUMP(&s_enamel, 5.6f, 3.4f, 0, {10, 16}, {11, 9}, {15, 4}, {20, 1}, {23, 1.6f}, {22, 6}, {18, 10.4f}, {13, 14.4f});
        LUMP(&s_enamel, 5.6f, 3.4f, 0, {23, 17}, {25, 11}, {29, 7}, {32, 8}, {33, 12}, {29, 16.4f});
        craft_dye(f, first, dye_bands);
        break;
    case 44:
        LUMP(&s_dyeBlack, 0.5f, 6.4f, 1.3f, {0.5f, 12}, {3, 4}, {10, 1}, {22, 2}, {34, 0.6f}, {47, 1.6f}, {56, 8}, {55, 15}, {44, 17}, {34, 15}, {30, 22}, {18, 21}, {6, 17});
        first = s_dm2gl.count;
        LUMP(&s_enamel, 6.2f, 3.4f, 0, {3, 8}, {6, 2}, {12, 0.4f}, {15, 1}, {13, 6}, {8, 8.4f});
        LUMP(&s_enamel, 6.2f, 3.4f, 0, {0.5f, 15}, {12, 14}, {20, 9}, {27, 6}, {31, 9}, {27, 16}, {16, 19.4f}, {5, 18});
        LUMP(&s_enamel, 6.2f, 3.4f, 0, {42, 13.4f}, {50, 12.6f}, {53, 18}, {50.6f, 23.4f}, {45, 23.6f}, {43.6f, 18});
        TUBE(&s_enamel, {36, 1.4f, 5, 1.4f, 1.2f}, {47, 3, 5.6f, 2.4f, 1.6f}, {54, 7.4f, 4.6f, 2, 1.6f}, {58, 13, 3, 0.7f, 0.7f});
        TUBE(&s_enamel, {32, 22.4f, 1.4f, 1, 1}, {33, 17, 3, 1.4f, 1.2f}, {37, 13.6f, 5, 1.6f, 1.4f}, {45, 13.4f, 6, 1.6f, 1.4f});
        craft_dye(f, first, dye_bands);
        break;
    case 45:
        LUMP(&s_dyeBlack, 0.5f, 6.4f, 1.3f, {0.6f, 19}, {4, 8}, {14, 3.6f}, {26, 5}, {38, 1.4f}, {49, 6}, {55, 15}, {51, 21}, {42, 18}, {34, 19}, {24, 23.4f}, {10, 23});
        first = s_dm2gl.count;
        LUMP(&s_enamel, 5.0f, 3.6f, 0, {6, 9}, {10, 6}, {17, 6}, {18.4f, 9}, {12, 10.4f});
        TUBE(&s_enamel, {4, 17, 4, 2.6f, 2.6f}, {13, 12.4f, 5.4f, 2.8f, 2.6f}, {23, 10.6f, 5.8f, 2.8f, 2.4f}, {34, 11, 5.4f, 2, 2});
        LUMP(&s_enamel, 5.0f, 3.6f, 0, {36, 12.6f}, {44, 13}, {53, 16}, {49, 19}, {45.6f, 24}, {40.4f, 21.6f}, {37, 17});
        TUBE(&s_enamel, {30, 4.6f, 5, 1.4f, 1.4f}, {37, 2.4f, 6, 2.4f, 1.6f}, {44, 4.6f, 5.4f, 2.4f, 1.6f}, {48, 10.4f, 4, 1.2f, 1.2f});
        TUBE(&s_dyeLeather, {6, 16, 2.4f, 1.8f, 0.9f}, {8, 20, 1.8f, 1.6f, 0.8f}, {8, 24, 0.8f, 1.2f, 0.7f});
        craft_dye(f, first, dye_bands);
        break;
    case 46:
        TUBE(&s_dyeBlack, {24, 8, 3, 2, 2}, {33, 10, 3.6f, 4.6f, 3}, {42, 12, 3.6f, 4.4f, 3});
        TUBE(&s_dyeBlack, {2, 23, 2, 2.4f, 1.8f}, {8, 20, 2.4f, 3.4f, 2.2f});
        TUBE(&s_dyeHide, {18, 10.4f, 2.4f, 1.6f, 1.2f}, {30, 15, 2.4f, 1.8f, 1.2f});
        first = s_dm2gl.count;
        LUMP(&s_enamel, 2.6f, 2.6f, 0, {16, 6}, {20, 0.6f}, {26, 4}, {34, 7}, {31, 11}, {22, 10});
        LUMP(&s_enamel, 2.6f, 2.6f, 0, {4, 19}, {9, 10}, {12, 8}, {17, 13}, {13, 19.4f}, {8, 22.4f});
        LUMP(&s_enamel, 2.6f, 2.6f, 0, {16, 11}, {26, 13.4f}, {38, 18}, {35, 20.6f}, {22, 17});
        LUMP(&s_enamel, 2.6f, 2.6f, 0, {41, 13}, {46, 8}, {55, 8.6f}, {58, 13}, {52, 18.6f}, {43, 18.4f});
        wall_ball(f, 42.5f, 5, 3.4f, 2.6f, 2.6f, 2, &s_enamel);
        TUBE(&s_dyeLeather, {55, 11.6f, 3, 2.4f, 1.2f}, {59, 15, 2.4f, 1.8f, 1}, {61, 20, 1, 1.2f, 0.7f});
        TUBE(&s_dyeLeather, {44, 20.6f, 1.2f, 1.2f, 0.8f}, {52, 23.6f, 1, 1.4f, 0.8f}, {58, 24, 0.8f, 1, 0.6f});
        craft_dye(f, first, dye_bands);
        break;
    default:
        LUMP(&s_dyeBlack, 0.5f, 6, 1.2f, {1, 14}, {3, 3}, {12, 3}, {24, 2.5f}, {32, 6}, {33, 12}, {29, 17}, {16, 19}, {3, 18});
        first = s_dm2gl.count;
        LUMP(&s_enamel, 5.8f, 3.4f, 0, {0.4f, 16}, {1, 6}, {4, 0.6f}, {9, 1}, {8, 8}, {7, 17});
        LUMP(&s_enamel, 5.8f, 3.4f, 0, {12, 9}, {20, 3.4f}, {30, 3}, {27, 7}, {18, 11}, {13, 13});
        LUMP(&s_enamel, 5.8f, 3.4f, 0, {17, 14.4f}, {24, 9}, {26.4f, 11.6f}, {22, 16.4f});
        LUMP(&s_enamel, 5.8f, 3.4f, 0, {25, 15}, {27, 9.4f}, {31, 7}, {33, 11}, {30, 16.4f});
        craft_dye(f, first, dye_bands);
        break;
    }
}

static void craft_garment(const DM2_ModernFixture *f, int type)
{
    static const Dm2Paint cape = { {0.055f, 0.055f, 0.062f}, 4 }, brown = { {0.36f, 0.135f, 0.030f}, 4 };
    static const Dm2Paint cyan = { {0.20f, 1.45f, 1.75f}, 4 };
    static const Dm2Paint yellow = { {1.95f, 1.55f, 0.08f}, 4 };
    static const Dm2Paint plate = { {1.25f, 1.27f, 1.18f}, 1 };
    static const Dm2Paint white = { {1.45f, 1.50f, 1.60f}, 4 };
    int first = s_dm2gl.count;
    switch (type) {
    case 0: /* brown cloak */
        LUMP(&brown, 0.4f, 4, 1.3f, {6, 8}, {8, 4.4f}, {16, 3}, {28, 3}, {40, 6}, {50, 9.4f}, {61, 13}, {55, 14.6f}, {47, 19.4f}, {40, 17}, {32, 13.4f}, {25, 16.6f}, {19, 15}, {10, 12});
        TUBE(&s_paintCoin, {37, 15.6f, 3.6f, 1.2f, 0.5f}, {43, 13.6f, 5, 1.8f, 0.6f}, {47, 11, 5.6f, 1.6f, 0.6f}, {44.4f, 8.4f, 5, 1.6f, 0.6f}, {52, 9, 3, 1.2f, 0.5f});
        CHAIN(&s_paintBlade, 0, 0.7f, 1, {3.5f, 14.6f}, {9, 13.8f}, {15.5f, 16}, {15, 18}, {9.5f, 18.6f}, {13, 20.4f}, {20, 20}, {23, 16.4f});
        break;
    case 1: /* black cape */
        LUMP(&cape, 0.4f, 3.4f, 1.5f, {1, 8}, {8, 5}, {16, 1.4f}, {24, 0.6f}, {34, 1.4f}, {44, 5}, {52, 9}, {45, 9.4f}, {41, 11.4f}, {36, 9.6f}, {30, 9.6f}, {25, 12.4f}, {22, 16.4f}, {18, 13.4f}, {12, 12}, {6, 9.4f});
        TUBE(&s_paintCoin, {25, 5, 4.6f, 1, 0.5f}, {31, 3.6f, 5.4f, 1.6f, 0.6f}, {38.6f, 6.4f, 4.4f, 1, 0.5f});
        CHAIN(&s_paintBlade, 0, 0.6f, 1, {42.6f, 12.4f}, {45, 16.6f}, {48.6f, 16}, {50, 13.6f}, {47.4f, 12}, {49.6f, 9.6f});
        break;
    case 9: /* red bodice */
        LUMP(&s_dyeRed, 0.6f, 6, 0.8f, {7, 5}, {14, 2}, {25, 4.4f}, {42, 3.4f}, {49, 1.4f}, {55, 6}, {58, 16}, {50, 17}, {38, 21.4f}, {31, 24}, {27, 19.4f}, {19, 19}, {12, 14});
        TUBE(&s_dyeRed, {48, 2, 5, 1.4f, 1.6f}, {53, 7, 6, 2, 2}, {55.6f, 15.6f, 3.4f, 1.4f, 1.6f});
        wall_ball(f, 15.6f, 5.6f, 5, 8, 5.4f, 5.4f, &s_dyeRed);
        wall_ball(f, 23.4f, 11.8f, 6, 8.8f, 7, 6, &s_dyeRed);
        LUMP(s_dm2gl.sixteen ? &yellow : &cyan, 0.4f, 2.6f, 0, {0.4f, 6}, {5, 12}, {8.6f, 19}, {18, 22.8f}, {26.4f, 20.4f}, {31, 24.4f}, {37, 17}, {24, 6}, {8, 4});
        LUMP(&yellow, 1.4f, 3.4f, 0, {3, 4}, {7.6f, 11}, {13, 17.4f}, {22, 20}, {28.6f, 18}, {24, 6}, {8, 3});
        break;
    case 11: /* white robe */
        LUMP(&s_dyeLinen, 0.4f, 3.6f, 1.2f, {1, 9}, {10, 5.4f}, {24, 3.4f}, {36, 1}, {46, 3}, {57, 5}, {56, 8}, {46, 10}, {38, 14}, {28, 15}, {16, 14}, {6, 13});
        craft_dye(f, first, dye_blue_trim);
        TUBE(&s_paintCoin, {36.6f, 5, 5, 0.7f, 0.5f}, {40, 1, 2.6f, 0.8f, 0.5f}, {47, 3.6f, 3.4f, 0.8f, 0.5f}, {56.4f, 6, 1.4f, 0.7f, 0.5f});
        break;
    case 15: /* shirt of fine mail */
        LUMP(&s_dyeMail, 0.4f, 5, 0.3f, {1, 7}, {6, 2.4f}, {15, 1.2f}, {28, 0.6f}, {36, 3}, {46, 5}, {53, 10}, {46, 11.4f}, {41, 13.6f}, {34, 12}, {28, 9.6f}, {25, 12.6f}, {16, 12.4f}, {12, 9}, {4, 9});
        LUMP(&s_dyeMail, 2, 5, 0, {13, 7}, {15, 2.4f}, {21, 1.4f}, {26, 4}, {28, 9}, {25, 12.6f}, {17, 12.4f});
        LUMP(&s_dyeMail, 1.6f, 4.4f, 0, {28, 3.4f}, {34, 3}, {41, 7}, {44, 11.6f}, {41, 14}, {34, 12.4f}, {29, 8});
        break;
    case 19: /* studded leather */
        LUMP(&s_dyeHide, 0.4f, 6, 0.35f, {1, 8}, {8, 3.4f}, {18, 0.8f}, {36, 0.6f}, {48, 3}, {62, 8}, {52, 11}, {40, 9.4f}, {34, 13}, {26, 14}, {14, 11}, {4, 11.6f});
        craft_hoop(f, 8.6f, 8, 6.4f, 3, 4, 1.3f, &s_dyeLeather);
        craft_hoop(f, 30, 12.4f, 4.8f, 2, 3, 1.2f, &s_dyeLeather);
        wall_ball(f, 8.6f, 8, 3, 6, 4, 1.6f, &s_paintDark);
        wall_ball(f, 30, 12.4f, 2, 4.4f, 2.8f, 1.6f, &s_paintDark);
        for (int i = 0; i < 44; ++i) {
            const float x = 17 + 3.6f * (float)(i % 11) + (i / 11 & 1 ? 1.8f : 0.0f), y = 2.4f + 2.4f * (float)(i / 11);
            const float r = fabsf(x - 34) / 26 + fabsf(y - 6) / 9;
            if (r < 0.95f && !(x < 26 && y > 8)) wall_ball(f, x, y, 0.4f + 6 * powf(1 - r * r * r * r, 0.45f), 0.55f, 0.7f, 0.6f, &s_paintBlade);
        }
        break;
    case 21: /* heavy shirt of mail */
        LUMP(&s_dyeMail, 0.4f, 6, 1.1f, {0.6f, 7.6f}, {8, 4.6f}, {17, 2.6f}, {22, 0.6f}, {31, 1}, {39, 4}, {46, 8.6f}, {52.6f, 12}, {45, 14}, {37, 16.6f}, {28, 18.4f}, {18, 16}, {9, 12});
        craft_dye(f, first, dye_dull_rows);
        TUBE(&s_dyeHide, {1, 9.4f, 2, 0.8f, 0.7f}, {9, 13, 2, 0.8f, 0.7f}, {18, 17, 2, 0.8f, 0.7f}, {28, 18.8f, 2, 0.8f, 0.7f}, {38, 17, 2, 0.8f, 0.7f}, {46, 14.2f, 2, 0.8f, 0.7f});
        break;
    case 34: /* white tunic with sleeves of mail */
        LUMP(&s_dyeMail, 0.6f, 5.4f, 0.3f, {1, 9}, {5, 5}, {12, 4}, {16, 7}, {15.4f, 12}, {9, 14.4f}, {3, 13});
        LUMP(&s_dyeMail, 0.4f, 5, 0.4f, {34, 8}, {42, 3.6f}, {51, 1}, {57.6f, 2.4f}, {52, 7}, {49, 13}, {42, 16}, {35, 18.6f}, {31, 17});
        LUMP(&white, 1.2f, 6.4f, 1.0f, {4, 2.4f}, {11, 0.8f}, {19, 2.6f}, {30, 3}, {41, 2}, {50, 0.8f}, {43, 5}, {35, 8.6f}, {32, 14}, {26, 20}, {22, 17}, {14, 16}, {7, 16}, {15, 11.4f}, {14, 5.6f});
        break;
    case 35: /* white breeches over mail */
        LUMP(&s_dyeMail, 0.4f, 4.6f, 0.3f, {34, 6}, {41, 4}, {48, 8}, {52.6f, 11}, {46, 12.6f}, {38, 13});
        LUMP(&white, 0.8f, 6, 1.0f, {5, 4}, {11, 0.8f}, {20, 2}, {31, 3}, {39, 5}, {37, 11}, {27, 14}, {17, 16}, {10, 15}, {5, 11});
        LUMP(&s_dyeMail, 2, 5.4f, 0, {25, 7}, {28, 3.4f}, {34, 2.8f}, {40, 7}, {41, 13}, {36, 16.6f}, {28, 16.4f}, {25, 12});
        wall_ball(f, 6.8f, 9, 4, 6.4f, 5.4f, 4, &s_dyeMail);
        break;
    case 22: /* mail hose */
        LUMP(&s_dyeMail, 0.4f, 6, 0.4f, {4, 9}, {12, 4}, {22, 0.8f}, {32, 1.4f}, {41, 5}, {38, 10}, {34, 15}, {24, 12.4f}, {14, 11});
        for (int i = 0; i < 2; ++i) {
            const float x = i ? 27.5f : 8, y = i ? 17.4f : 13.4f;
            const float leg[2][5] = { {x + (i ? 2 : 3), y - 4, 2.4f, 4.6f, 3}, {x, y, 2.4f, 5, 2.4f} };
            craft_tube(f, leg, 2, 0, 3, &s_dyeHide);
            craft_hoop(f, x, y, 5, 2.4f, 3.4f, 1.1f, &s_dyeLeather);
            wall_ball(f, x, y, 4, 4.4f, 3, 1.1f, &s_paintDark);
        }
        break;
    case 23: /* red collar */
        craft_hoop(f, 14.4f, 5.2f, 9, 4, 1.8f, 1.7f, &s_dyeRed);
        craft_hoop(f, 14.4f, 5.2f, 9, 4, 3.4f, 0.5f, &s_paintCoin);
        PLATE(&s_dyeRed, 3, 1, 3.6f, 1, {17.4f, 4.6f}, {24, 10.6f}, {19, 11.8f}, {11, 11.4f});
        wall_bar(f, 17.4f, 4.6f, 3.4f, 24, 10.6f, 3.4f, 0.7f, 0.7f, 3, &s_paintCoin);
        wall_bar(f, 17.4f, 4.6f, 3.4f, 11, 11.2f, 3.4f, 0.7f, 0.7f, 3, &s_paintCoin);
        TUBE(&s_dyeBlue, {0.6f, 1, 1, 0.8f, 0.4f}, {2.4f, 4, 1.2f, 1, 0.4f}, {4.6f, 6.4f, 1.2f, 0.7f, 0.4f});
        break;
    case 32: /* breast plate */
        TUBE(&s_dyeHide, {1, 14, 1.8f, 1.6f, 1.6f}, {8, 13.4f, 2, 3, 2}, {17, 16.6f, 1.4f, 1.2f, 1.2f});
        wall_ball(f, 45, 14, 2, 5, 4, 2.4f, &s_dyeLeather);
        LUMP(&plate, 0.6f, 8, 0.1f, {0.6f, 12.4f}, {8, 9}, {16, 6.4f}, {18, 2.4f}, {28, 1}, {40, 3}, {47, 8}, {46, 13}, {36, 15.6f}, {23, 17}, {17, 12.6f}, {9, 10.6f});
        TUBE(&plate, {18, 3.4f, 4, 0.7f, 0.7f}, {28, 6, 8.4f, 0.8f, 0.7f}, {40, 6.4f, 7.4f, 0.7f, 0.7f}, {46.6f, 9, 3.4f, 0.5f, 0.5f});
        wall_ball(f, 54, 12.4f, 3.4f, 6, 6, 3.6f, &plate);
        craft_hoop(f, 54, 12.4f, 6, 4.4f, 2.6f, 0.7f, &s_paintBlade);
        break;
    case 33: /* knee guards */
        TUBE(&s_dyeHide, {1, 6, 1.4f, 1.6f, 1}, {10, 4.6f, 2, 3.4f, 1.6f}, {21, 4, 2, 2.4f, 1.4f});
        TUBE(&s_dyeHide, {22, 1.4f, 1.6f, 2.4f, 1.2f}, {27, 1, 2, 3, 1.4f}, {33, 2.4f, 1.6f, 1.6f, 1});
        LUMP(&s_dyeHide, 0.4f, 3, 0.5f, {12, 10}, {14, 3}, {23, 1}, {32, 3}, {33, 11}, {31, 18}, {22, 19.4f}, {14, 18});
        LUMP(&s_dyeHide, 0.4f, 3, 0.5f, {28, 3}, {35, 1}, {45, 3.4f}, {54, 8.4f}, {55, 13.4f}, {46, 14}, {35, 11});
        LUMP(&s_enamel, 2.6f, 5, 0, {14, 11}, {16, 5.6f}, {22, 3.6f}, {28.6f, 6}, {31, 11}, {28.4f, 16.4f}, {21.6f, 18}, {15.6f, 15.6f});
        LUMP(&s_enamel, 2.4f, 4.4f, 0, {29.6f, 4}, {34, 2}, {43, 3.6f}, {52, 8}, {54, 11.4f}, {48, 12}, {37, 9.4f}, {31, 7});
        break;
    case 37: /* plated shoes */
        TUBE(&s_dyeHide, {1, 8.4f, 1.4f, 1.4f, 1.2f}, {12, 11, 1.4f, 1.8f, 1.2f}, {22, 13, 1.4f, 1.4f, 1.2f});
        TUBE(&s_enamel, {3, 5, 2.6f, 2, 1.8f}, {11, 7.4f, 3.4f, 3.2f, 2.6f}, {21, 10, 2.6f, 2.4f, 2});
        TUBE(&s_enamel, {19, 2, 2.6f, 1.8f, 1.6f}, {26, 4, 3.4f, 2.8f, 2.4f}, {34, 6.4f, 2.6f, 2, 1.8f});
        first = s_dm2gl.count;
        LUMP(&s_dyeHide, 0.6f, 3.6f, 0, {21, 12}, {26, 8}, {35, 6.4f}, {39, 8}, {34, 13}, {25, 16});
        LUMP(&s_dyeHide, 0.6f, 4, 0, {38, 10}, {44, 4}, {53, 2}, {55, 5.4f}, {49, 11}, {40, 13});
        for (int i = 0; i < 24; ++i) {
            const int k = i / 12, n = i % 12;
            const float x = (k ? 47.0f : 30.0f) + 2.8f * ((float)(n % 4) - 1.5f), y = (k ? 7.4f : 11.0f) + 2.1f * ((float)(n / 4) - 1) - 0.42f * (x - (k ? 47.0f : 30.0f));
            wall_ball(f, x, y, k ? 4 : 3.7f, 0.55f, 0.7f, 0.6f, &s_paintBlade);
        }
        break;
    case 51: /* tall boots of plate */
        for (int i = 0; i < 2; ++i) {
            static const Dm2Paint steel = { {0.62f, 0.64f, 0.68f}, 1 };
            const Dm2Paint *boot = s_dm2gl.sixteen ? &steel : &s_enamel;
            const float x = 17.0f * (float)i;
            const float leg[6][5] = { {16.4f + x, 0.8f, 0, 0.2f, 0.2f}, {16.4f + x, 1.0f, 0, 5.2f, 4.8f}, {16.6f + x, 3, 0, 5.4f, 5}, {17 + x, 8, 0, 5.4f, 5}, {17 + x, 14, 0, 4.4f, 4.4f}, {17 + x, 21, 1, 4.6f, 4.6f} };
            const float foot[4][5] = { {15 + x, 24, 1, 4.6f, 4.4f}, {19 + x, 25.4f, 3, 4.6f, 4.4f}, {24 + x, 27, 5, 4, 3.8f}, {28 + x, 28.6f, 6, 2.6f, 2.6f} };
            const float strap[2][5] = { {9.8f + x, 8, -1, 1.4f, 2.4f}, {10.4f + x, 20, -1, 1.4f, 2.4f} };
            craft_tube(f, leg, 6, 0, 3, boot);
            craft_tube(f, foot, 4, 0, 3, boot);
            craft_tube(f, strap, 2, 0, 3, &s_dyeLeather);
            wall_ball(f, 16.4f + x, 0.7f, 0, 4.4f, 0.7f, 4.2f, &s_paintDark);
            for (int k = 0; k < 4; ++k) wall_ball(f, 9.6f + x, 7 + 4.4f * (float)k, 1.4f, 1.5f, 0.8f, 1, &s_paintCoin);
            for (int k = 0; k < 3; ++k) {
                static const float ring[3][2] = { {13, 5}, {20, 4.8f}, {2.4f, 5.8f} };
                for (int n = 0; n < 16; ++n) {
                    const float a = 0.3927f * (float)n, b = a + 0.3927f, r = ring[k][1];
                    wall_bar(f, 16.8f + x + r * cosf(a), ring[k][0], r * sinf(a), 16.8f + x + r * cosf(b), ring[k][0], r * sinf(b), 0.5f, 0.5f, 3, &s_paintBlade);
                }
            }
        }
        break;
    default: craft_suit(f, type); break;
    }
}

static void craft_container(const DM2_ModernFixture *f, int type)
{
    static const Dm2Paint hide = { {1.05f, 0.45f, 0.10f}, 3 };
    static const Dm2Paint rims[4] = { {{0.10f, 0.55f, 1.0f}, 1}, {{1.25f, 0.70f, 0.28f}, 1}, {{1.15f, 0.03f, 0.03f}, 1}, {{1.2f, 1.2f, 1.2f}, 1} };
    if (type == 1) { /* sack */
        LUMP(&hide, 0.5f, 8, 0.4f, {21, 9}, {30, 5}, {46, 4}, {60, 7}, {67, 11}, {60, 14}, {46, 15.4f}, {32, 15}, {23, 13.4f});
        TUBE(&hide, {25, 10.6f, 3, 3, 2.6f}, {19, 11.4f, 3.4f, 4.4f, 3.4f}, {13, 12.6f, 3.4f, 5.4f, 3});
        craft_hoop(f, 13, 12.6f, 7, 3.8f, 4.6f, 1.5f, &hide);
        wall_ball(f, 13, 12.6f, 5, 6, 4.4f, 1.6f, &s_paintDark);
        TUBE(&s_dyeWhite, {17, 7, 5, 0.8f, 0.8f}, {23, 8, 7, 0.8f, 0.8f}, {27, 12, 6, 0.8f, 0.8f}, {33, 15.8f, 1, 0.8f, 0.8f}, {41, 16.4f, 0.8f, 0.6f, 0.6f});
        TUBE(&s_dyeWhite, {24, 15, 4, 0.8f, 0.8f}, {25, 11, 6.6f, 0.9f, 0.9f}, {29, 9.4f, 6.4f, 0.9f, 0.9f}, {31, 11.4f, 6, 0.8f, 0.8f}, {26, 12.6f, 6.6f, 0.8f, 0.8f});
    } else if (type == 2) { /* flat chest */
        PLATE(&s_dyeWood, 4, -3, 4, 0.8f, {1, 9}, {14, 0.6f}, {38, 0.6f}, {31, 9});
        PLATE(&s_dyeWood, 4, -4, 3, 0.6f, {1, 9.4f}, {31, 9.4f}, {30.6f, 13.8f}, {1, 13.8f});
        for (int i = 0; i < 2; ++i) {
            const float x = i ? 23.0f : 5.0f, y = i ? 30.0f : 19.0f;
            wall_bar(f, y, 0.8f, 4, x, 9, 4, 1.1f, 1.1f, 3, &s_dyeHide);
            wall_bar(f, x, 9.4f, 3, x, 13.8f, 3, 1.1f, 1.1f, 3, &s_dyeHide);
            wall_ball(f, 0.6f * y + 0.4f * x, 4.2f, 4.8f, 1.5f, 1.3f, 0.7f, &s_paintCoin);
        }
        craft_gem(f, 14.4f, 10.6f, 2.4f, 2.2f, 2.4f, 1.6f, &s_paintCoin);
    } else if (type == 3) { /* quiver */
        TUBE(&s_dyeLeather, {12, 3.6f, 3.4f, 3.4f, 3.4f}, {30, 3.6f, 3.4f, 3.4f, 3.4f}, {52, 3.6f, 3.4f, 3.2f, 3.2f}, {69.6f, 3.6f, 3.4f, 3, 3});
        for (int i = 0; i < 4; ++i) {
            static const float ring[4] = { 11, 16, 62, 70 };
            craft_band(f, ring[i], 3.6f, 3.4f, i > 1 ? 3.2f : 3.6f, i ? 1.6f : 2.2f, 0.8f, &s_dyeHide);
        }
        wall_ball(f, 10.4f, 3.6f, 3.4f, 1.6f, 4.0f, 2.8f, &s_paintDark);
        TUBE(&s_dyeHide, {13, 7.4f, 2, 0.9f, 0.5f}, {21, 10.6f, 1, 0.9f, 0.4f}, {33, 13.8f, 0.8f, 0.9f, 0.4f}, {45, 13.8f, 0.8f, 0.9f, 0.4f}, {57, 9.8f, 1, 0.9f, 0.4f}, {69, 6.6f, 2, 0.9f, 0.5f});
        for (int i = 0; i < 9; ++i) wall_ball(f, 20 + 4.6f * (float)i, 1.8f, 5.6f, 0.5f, 0.6f, 0.4f, &s_paintBuckle);
    } else { /* 8 to 11: boxes for coins */
        static const Dm2Paint dark[2] = { {{0.05f, 0.10f, 1.1f}, 1}, {{0.55f, 0.24f, 0.08f}, 1} };
        const Dm2Paint *rim = s_dm2gl.sixteen && type < 10 ? &dark[type - 8] : &rims[type - 8];
        const float a = type == 8 ? 4.0f : 14.0f, b = type == 8 ? 24.0f : type == 11 ? 30.0f : 40.0f;
        const float c = type == 8 ? 39.0f : type == 11 ? 25.0f : 27.0f, d = type == 8 ? 17.0f : 1.4f;
        const float at[4][2] = { {a, 0.8f}, {b, 0.8f}, {c, 8}, {d, 8} };
        wall_plate(f, at, 4, 0, 2.4f, 0.4f, 3, 0, &s_dyeBlack);
        for (int i = 0; i < 4; ++i) {
            const float *p = at[i], *q = at[(i + 1) % 4];
            wall_bar(f, p[0], p[1], 2, q[0], q[1], 2, 1.4f, 1.4f, 3, rim);
            wall_ball(f, p[0], p[1], 2, 1.7f, 2.2f, 1.7f, rim);
            for (int k = 1; k < 5; ++k)
                wall_ball(f, p[0] + (q[0] - p[0]) * 0.2f * (float)k, p[1] + (q[1] - p[1]) * 0.2f * (float)k, 3.2f, 0.6f, 0.7f, 0.5f, &s_paintBlade);
        }
        if (type == 11) TUBE(&s_dyeLeather, {27, 3, 2, 0.8f, 0.8f}, {34, 1.4f, 1.4f, 0.8f, 0.8f}, {38.6f, 4, 1.2f, 0.8f, 0.8f}, {33, 7, 1.2f, 0.8f, 0.8f}, {25.6f, 6, 2, 0.8f, 0.8f});
    }
}

static void craft_jewel(const DM2_ModernFixture *f, int type)
{
    static const Dm2Paint pearl = { {1.8f, 1.8f, 1.85f}, 1 };
    switch (type) {
    case 2:
        CHAIN(&s_paintCoin, 1, 0.55f, 1, {1.5f, 4.6f}, {8, 1.8f}, {16, 1}, {24, 2}, {30.6f, 5}, {24, 6}, {16, 3.6f}, {8, 6.4f});
        wall_ball(f, 20, 7, 1.4f, 3, 2.6f, 1.2f, &s_paintCoin);
        craft_gem(f, 20, 7, 2, 1.5f, 1.8f, 1.4f, &s_gemRed);
        break;
    case 3: case 37: case 39:
        CHAIN(type == 37 ? &s_paintIron : &s_paintBlade, 1, 0.55f, 1, {1, 4}, {8, 2}, {16, 2}, {22, 0.8f}, {25, 3.6f}, {16, 6}, {8, 6});
        if (type == 3) {
            wall_ball(f, 21, 7, 1.4f, 2.8f, 2.4f, 1.2f, &s_paintBlade);
            craft_gem(f, 21, 7, 1.8f, 1.4f, 1.8f, 1.2f, &s_paintIron);
        } else if (type == 37) {
            craft_hoop(f, 21.4f, 6.4f, 2.4f, 1.8f, 1.2f, 0.7f, &s_paintBlade);
            wall_bar(f, 20, 4.6f, 1.8f, 23, 8.4f, 1.8f, 0.6f, 0.6f, 3, &s_paintBlack);
        } else wall_ball(f, 21, 6.4f, 2, 2.9f, 2.9f, 2.4f, &pearl);
        break;
    case 38:
        CHAIN(&s_paintCoin, 1, 0.6f, 1, {1, 4.6f}, {7, 1.6f}, {13, 1.4f}, {17, 0.6f}, {24, 1.6f}, {29.6f, 4.6f}, {22, 6}, {17, 2.6f}, {8, 6});
        wall_ball(f, 17.6f, 10, 1.6f, 6, 3, 1.2f, &s_paintCoin);
        craft_gem(f, 17.6f, 10, 3, 1.9f, 1.8f, 1.8f, &s_gemBlue);
        for (int i = 0; i < 8; ++i) wall_ball(f, 17.6f + 5.4f * cosf(0.785f * (float)i), 10 + 2.4f * sinf(0.785f * (float)i), 2, 0.8f, 1, 0.8f, &s_paintCoin);
        break;
    case 40:
        CHAIN(&s_dyeHide, 1, 0.6f, 0, {1, 4.4f}, {6, 1.4f}, {13, 1}, {20, 2}, {30.6f, 5}, {25, 6.4f}, {16, 3.4f}, {9, 5});
        craft_hoop(f, 11, 6, 2.6f, 2, 1.4f, 0.9f, &s_paintBlade);
        wall_ball(f, 11, 6, 1, 2, 2, 0.8f, &s_paintBlack);
        break;
    default: { /* 41: a flower of teeth */
        CHAIN(&s_dyeHide, 0, 0.6f, 0, {16, 5}, {25, 1.6f}, {36, 0.6f}, {36, 3}, {28, 5.4f}, {18, 6.8f});
        for (int i = 0; i < 16; ++i) {
            const float a = 0.3927f * (float)i;
            wall_bar(f, 10 + 5.4f * cosf(a), 7.4f + 3.4f * sinf(a), 1.6f, 10 + 9 * cosf(a), 7.4f + 5.8f * sinf(a), 0.8f, 1, 0.15f, 3, &s_paintBone);
        }
        wall_ball(f, 10, 7.4f, 1.4f, 6, 5, 1.4f, &s_paintCoin);
        craft_gem(f, 11.4f, 6.8f, 3, 1.8f, 2.4f, 1.6f, &s_gemRed);
        craft_gem(f, 4.6f, 10.4f, 1.3f, 1, 2, 1.2f, &s_gemBlue);
        break; }
    }
}

/* The lean and the fat of a slice, around a bone. */
static void dye_steak(float x, float y, float edge, int face, float c[3])
{
    const float dx = (x - 13.5f) / 13.0f, dy = (y - 5.0f) / 4.7f, r = hypotf(dx, dy);
    const float vein = fabsf(craft_noise(x, 2.6f * y, 0.55f, 206) - 0.5f) + 0.25f * fabsf(craft_noise(x, 2.6f * y, 1.4f, 207) - 0.5f);
    const float shade = 0.8f + 0.4f * craft_noise(x, 2.6f * y, 1.1f, 208);
    (void)edge; (void)face;
    if (r > 0.995f) SET(c, 0.80f * shade, 0.40f * shade, 0.16f * shade);
    else if (r > 0.86f) SET(c, 1.75f * shade, 1.55f * shade, 1.12f * shade);
    else if (r < 0.08f) SET(c, 0.85f, 0.40f, 0.22f);
    else if (r < 0.24f) SET(c, 1.7f, 1.55f, 1.15f);
    else if (vein < 0.07f) SET(c, 1.55f, 0.75f, 0.58f);
    else SET(c, 1.05f * shade, 0.055f * shade, 0.045f * shade);
}

static void craft_misc(const DM2_ModernFixture *f, int type)
{
    static const Dm2Paint copper = { {1.8f, 0.72f, 0.18f}, 1 };
    static const Dm2Paint fruit = { {1.45f, 0.55f, 0.06f}, 3 };
    static const Dm2Paint leaf = { {0.14f, 0.52f, 0.24f}, 3 };
    static const Dm2Paint cap = { {0.62f, 0.30f, 0.14f}, 3 };
    static const Dm2Paint cog = { {0.48f, 0.19f, 0.045f}, 3 };
    static const Dm2Paint slate = { {0.55f, 0.56f, 0.58f}, 3 };
    static const Dm2Paint clay = { {0.95f, 0.45f, 0.14f}, 3 };
    static const Dm2Paint moss = { {0.14f, 0.50f, 0.26f}, 3 };
    static const Dm2Paint coal = { {0.08f, 0.08f, 0.09f}, 3 };
    static const Dm2Paint shell = { {1.6f, 1.6f, 1.5f}, 3 };
    static const Dm2Paint glass = { {0.03f, 0.22f, 1.3f}, 1 };
    const int first = s_dm2gl.count;
    switch (type) {
    case 6: craft_gem(f, 6, 3, 5.4f, 2.8f, 0, 4, &copper); break;
    case 8: craft_gem(f, 6, 3, 5.6f, 2.8f, 0, 4, &s_paintCoin); break;
    case 56: craft_gem(f, 5, 3, 4.8f, 2.8f, 0, 4, &s_paintBlade); break;
    case 26: craft_gem(f, 6, 3.4f, 5.2f, 3, 0, 4.6f, &s_gemBlue); break;
    case 27: craft_gem(f, 5.4f, 3.6f, 5, 3.4f, 0, 4.8f, &s_gemRed); break;
    case 28: PLATE(&s_gemGreen, 3, 0, 4, 1.6f, {0.6f, 5}, {5, 2}, {10, 0.6f}, {11.6f, 2.6f}, {7, 6}, {2, 7.4f}); break;
    case 7:
        STICK(&s_dyeWood, {3, 3, 1.6f, 1.4f, 1.4f}, {34, 11, 1.6f, 1.6f, 1.5f});
        STICK(&s_dyeWood, {1, 11.4f, 1.8f, 1.8f, 1.6f}, {20, 6.6f, 3.6f, 1.6f, 1.5f}, {42, 0.9f, 2, 1.4f, 1.3f});
        break;
    case 30:
        TUBE(&fruit, {6.6f, 4.6f, 5, 2.4f, 2.4f}, {6.6f, 9, 5, 5.2f, 5}, {5.6f, 13, 5, 5, 4.6f}, {1.6f, 16.4f, 4, 0.8f, 0.8f});
        craft_dye(f, first, dye_speckle);
        wall_petal(f, (const float[3][3]){ {10, 9.6f, 5}, {14.4f, 5, 7}, {16, 0.6f, 5} }, 1.8f, &leaf);
        wall_petal(f, (const float[3][3]){ {10, 9.6f, 5}, {15, 9.4f, 6.4f}, {18, 13.4f, 3} }, 1.8f, &leaf);
        break;
    case 36:
        {
            float ring[22][2];
            for (int i = 0; i < 22; ++i) {
                const float r = (float)i / 18.0f;
                ring[21 - i][0] = i < 18 ? r : i == 18 ? 0.975f : i < 21 ? 1.0f : 0.96f;
                ring[21 - i][1] = i < 18 ? 4.3f : i == 18 ? 4.1f : i == 19 ? 3.5f : i == 20 ? 0.7f : 0.0f;
            }
            wall_boss(f, 13.5f, 5, 13, 4.7f, (const float (*)[2])ring, 22, 110, 0, &shell);
            craft_dye(f, first, dye_steak);
        }
        break;
    case 33:
        PLATE(&s_paintArmor, 3, 0, 3, 1, {1, 4.2f}, {11, 4.2f}, {16, 1.4f}, {20.5f, 0.4f}, {25, 1.4f}, {30, 4.2f}, {40, 4.2f}, {40, 8.6f}, {1, 8.6f});
        wall_bar(f, 6, 7.4f, 3, 35, 7.4f, 3, 0.9f, 0.9f, 3, &s_paintDark);
        wall_ball(f, 21, 6.4f, 2.6f, 3, 2.6f, 1, &s_paintDark);
        wall_bar(f, 2, 10.6f, 1.2f, 39, 10.6f, 1.2f, 1.1f, 1.1f, 3, &s_paintIron);
        wall_bar(f, 0.8f, 4.4f, 2, 0.8f, 8.4f, 2, 1.3f, 1.3f, 3, &s_gemRed);
        wall_bar(f, 40.2f, 4.4f, 2, 40.2f, 8.4f, 2, 1.3f, 1.3f, 3, &s_gemRed);
        for (int i = 0; i < 4; ++i) wall_stud(f, 5 + 10.4f * (float)i, 5.4f, 0.9f, 3, &s_paintBlade);
        break;
    case 34:
        LUMP(&s_dyeWhite, 2, 6, 0, {4, 1.4f}, {10, 0.4f}, {16, 2}, {20.4f, 6}, {21.4f, 11.4f}, {16, 9.4f}, {10.6f, 7.6f}, {6, 5});
        craft_dye(f, first, dye_toadstool);
        TUBE(&s_dyeWhite, {13, 7, 3, 1.8f, 1.8f}, {7.4f, 10, 2.4f, 2, 2}, {1.8f, 12.6f, 2, 2.6f, 2.2f});
        break;
    case 51:
        LUMP(&cap, 1.6f, 6, 0, {0.8f, 13}, {2, 7}, {6, 3}, {12, 0.6f}, {18, 0.6f}, {17, 3.6f}, {12.4f, 7.4f}, {9, 11.4f}, {4, 14.2f});
        craft_dye(f, first, dye_speckle);
        TUBE(&s_dyeWhite, {10.4f, 8, 3, 1.8f, 1.8f}, {15, 10.4f, 2.6f, 2, 2}, {19.4f, 12.4f, 2, 2.2f, 2});
        break;
    case 44:
        wall_boss(f, 17, 6.5f, 14.4f, 5.2f, (const float[4][2]){ {1, 0.4f}, {1, 2.6f}, {0.92f, 3.2f}, {0, 3.2f} }, 4, 40, 0, &cog);
        craft_hoop(f, 17, 6.5f, 11.6f, 4, 3.4f, 0.8f, &s_dyeHide);
        craft_hoop(f, 17, 6.5f, 4.4f, 1.7f, 3.6f, 1, &cog);
        wall_ball(f, 17, 6.5f, 3, 3, 1.8f, 1, &s_paintDark);
        for (int i = 0; i < 20; ++i) {
            const float a = 0.314159f * (float)i;
            wall_bar(f, 17 + 14 * cosf(a), 6.5f + 5 * sinf(a), 1.6f, 17 + 16.4f * cosf(a), 6.5f + 6 * sinf(a), 1.6f, 1.3f, 1.1f, 3, &cog);
        }
        break;
    case 47: {
        static const float tip[6][2] = { {19, 0.6f}, {46, 7}, {46, 16.4f}, {28.4f, 20.4f}, {1.6f, 16.4f}, {1, 7.4f} };
        for (int i = 0; i < 6; ++i)
            wall_petal(f, (const float[3][3]){ {24.4f, 9.6f, 1.4f}, {24.4f + 0.55f * (tip[i][0] - 24.4f), 9.6f + 0.55f * (tip[i][1] - 9.6f), 5},
                       {tip[i][0], tip[i][1], 2} }, i % 3 == 0 ? 4.4f : 4.0f, &s_dyeWhite);
        if (s_dm2gl.sixteen) craft_dye(f, first, dye_gold_tips);
        for (int i = 0; i < 9; ++i)
            wall_ball(f, 24.4f + 2.6f * cosf(0.7f * (float)i), 9.6f + 1.2f * sinf(0.7f * (float)i), 3.6f, 0.9f, 1.1f, 1.4f, s_dm2gl.sixteen ? &s_gemBlue : &s_paintCoin);
        break; }
    case 48:
        craft_lump(f, (const float[8][2]){ {10, 2}, {37, 1.6f}, {65, 2}, {69, 6}, {71, 11}, {37, 11.6f}, {4, 11}, {6, 6} }, 8, 1, 0.1f, 0, 3, &s_dyeWhite);
        craft_dye(f, first, dye_sunrise);
        for (int i = 0; i < 4; ++i) {
            static const float c[4][2] = { {10, 1.4f}, {65, 1.4f}, {73, 11.8f}, {2, 11.8f} };
            const float *p = c[i], *q = c[(i + 1) % 4];
            wall_bar(f, p[0], p[1], 2, q[0], q[1], 2, 2, 2, 4, &s_dyeWood);
            wall_ball(f, p[0], p[1], 2, 2.1f, 2.8f, 2.1f, &s_dyeWood);
        }
        break;
    case 49:
        PLATE(&glass, 3, 0, 2.2f, 0.8f, {1.4f, 2}, {19.6f, 1.6f}, {14, 8.8f}, {1.4f, 9});
        wall_bar(f, 1.2f, 9.2f, 1, 14.4f, 9.2f, 1, 0.7f, 0.7f, 3, &s_paintBlade);
        wall_bar(f, 14.4f, 9.2f, 1, 20, 1.6f, 1, 0.7f, 0.7f, 3, &s_paintBlade);
        break;
    case 50:
        wall_ball(f, 15.6f, 15, 0, 14.6f, 14.6f, 14.6f, &s_gemRed);
        for (int i = 0; i < 70; ++i) {
            const float y = 0.9f - 1.6f * (float)i / 70.0f, r = sqrtf(1 - y * y), a = 2.39996f * (float)i;
            if (sinf(a) > -0.2f) wall_ball(f, 15.6f + 14.4f * r * cosf(a), 15 - 14.4f * y, 14.4f * r * sinf(a), 0.6f, 0.6f, 0.6f, &s_dyeRed);
        }
        if (s_dm2gl.sixteen) craft_dye(f, first, dye_star);
        break;
    case 53: PLATE(&s_dyeWood, 4, 0, 3, 0.7f, {0.8f, 9}, {28, 1.2f}, {54, 1}, {20.6f, 11.8f}); break;
    case 54: {
        static const float corner[4][2] = { {12.6f, 0.8f}, {44.4f, 0.8f}, {53.4f, 14.8f}, {1, 14.8f} };
        craft_lump(f, (const float[12][2]){ {12.6f, 0.8f}, {13, 0.8f}, {28, 0.8f}, {44, 0.8f}, {44.4f, 0.8f}, {49, 8}, {53.4f, 14.6f}, {53, 14.8f}, {27, 14.8f}, {1.4f, 14.8f}, {1, 14.6f}, {7, 8} },
                   12, 0.6f, 1.2f, 0, 3, &slate);
        if (!s_dm2gl.sixteen) craft_dye(f, first, dye_iron);
        for (int i = 0; i < 4; ++i)
            for (int k = 0; k < 3; ++k) {
                const float *p = corner[i], *q = corner[(i + 1) % 4], t = 0.08f + 0.33f * (float)k;
                const float x = p[0] + (q[0] - p[0]) * t, y = p[1] + (q[1] - p[1]) * t;
                wall_ball(f, x + 0.06f * (27 - x), y + 0.12f * (8 - y), 1.6f, 1, 1.1f, 0.8f, &s_paintBlade);
            }
        break; }
    case 55: { /* a red shell on claws */
        static const float eyes[5][3] = { {19, 9, 2}, {27.6f, 12.4f, 2.4f}, {38, 13, 2.8f}, {49.4f, 12.2f, 2}, {60.6f, 8.4f, 2} };
        static const float legs[5][4] = { {9, 13, 3.4f, 19}, {21, 16, 19.6f, 21.4f}, {38, 17.4f, 36.4f, 24}, {55, 15.6f, 56.4f, 21.4f}, {68, 13, 71.4f, 18.4f} };
        LUMP(&s_dyeRed, 2, 9, 0, {4, 3.4f}, {16, 2.4f}, {38, 1.6f}, {62, 2.6f}, {70, 6}, {71, 12}, {60, 15.6f}, {38, 18}, {16, 15}, {7, 11});
        if (s_dm2gl.sixteen) craft_dye(f, first, dye_gold_marks);
        LOOP(&shell, {5, 4, 2, 0.9f, 0.9f}, {8, 11.4f, 2.4f, 0.9f, 0.9f}, {16, 15.4f, 2.6f, 0.9f, 0.9f}, {38, 18.2f, 2.6f, 0.9f, 0.9f}, {60, 16, 2.6f, 0.9f, 0.9f}, {71, 12.2f, 2.4f, 0.9f, 0.9f}, {70, 5, 2, 0.9f, 0.9f}, {38, 1.6f, 2, 0.9f, 0.9f});
        craft_hoop(f, 33, 5.4f, 14, 2.6f, 10, 1, &s_paintBlade);
        wall_ball(f, 33, 5.4f, 9.6f, 12, 3, 1.4f, &s_paintBlack);
        for (int i = 0; i < 5; ++i) {
            wall_ball(f, eyes[i][0], eyes[i][1], 8.6f, eyes[i][2], 1.5f * eyes[i][2], 1.8f, &s_paintBlack);
            craft_hoop(f, eyes[i][0], eyes[i][1], eyes[i][2] + 0.6f, eyes[i][2] + 0.6f, 9, 0.6f, &shell);
            wall_bar(f, legs[i][0], legs[i][1], 3, legs[i][2], legs[i][3], 1.4f, 1.8f, 1.4f, 3, &shell);
            for (int k = 0; k < 3; ++k)
                wall_bar(f, legs[i][2], legs[i][3], 1.4f, legs[i][2] + 3.4f * (float)(k - 1), legs[i][3] + (k == 1 ? 1.0f : 0.0f), 0.4f, 1.1f, 0.2f, 3, &shell);
        }
        break; }
    case 57:
        wall_ball(f, 14.6f, 14.6f, 0, 13.4f, 8, 12, &clay);
        for (int i = 0; i < 5; ++i) {
            const float y = 9.6f + 2.5f * (float)i, r = 13.4f * sqrtf(fmaxf(0.05f, 1 - (y - 14.6f) * (y - 14.6f) / 64)) + 0.2f;
            for (int n = 0; n < 24; ++n) {
                const float a = 0.2618f * (float)n, b = a + 0.2618f;
                wall_bar(f, 14.6f + r * cosf(a), y, 0.9f * r * sinf(a), 14.6f + r * cosf(b), y, 0.9f * r * sinf(b), 0.8f, 0.8f, 3, &clay);
            }
        }
        wall_ball(f, 14, 6.8f, 0, 9.4f, 3, 8.4f, &moss);
        wall_ball(f, 14, 5.4f, 1, 6, 2, 5.6f, &s_paintDark);
        for (int i = 0; i < 3; ++i) {
            static const float claw[3][4] = { {6, 5.4f, 3, 0.8f}, {21, 5, 24.6f, 0.8f}, {7.4f, 10.4f, 4.4f, 16.6f} };
            const float out = i == 2 ? 10.0f : 2.0f;
            const float at[3][5] = { {claw[i][0], claw[i][1], out, 1.7f, 1.6f}, {0.5f * (claw[i][0] + claw[i][2]) + (i == 2 ? -1.6f : 0.6f), 0.5f * (claw[i][1] + claw[i][3]), out + 2, 1.4f, 1.3f},
                                     {claw[i][2], claw[i][3], out + 1, 0.2f, 0.2f} };
            craft_tube(f, at, 3, 0, 3, &s_paintBone);
        }
        break;
    case 58:
        for (int i = 0; i < 9; ++i) {
            const float a = 2.39996f * (float)i, r = 0.9f * (float)i;
            craft_gem(f, 11 + 0.85f * r * cosf(a), 7.6f + 0.5f * r * sinf(a), 4.6f, 3.4f, 0.4f, 6.4f - 0.5f * (float)i, &coal);
        }
        craft_dye(f, first, dye_ember);
        break;
    case 59: /* wings between antlers */
        for (int side = 0; side < 2; ++side) {
            const float s = side ? 1.0f : -1.0f;
            const float beam[7][5] = { {38.5f + 2 * s, 9, 3, 1.6f, 1.6f}, {38.5f + 9 * s, 12.6f, 2.6f, 1.6f, 1.5f}, {38.5f + 18 * s, 14, 2.2f, 1.5f, 1.4f}, {38.5f + 26 * s, 13, 2.2f, 1.5f, 1.4f},
                                       {38.5f + 32 * s, 9, 2.6f, 1.4f, 1.3f}, {38.5f + 35.4f * s, 5, 2.8f, 1.1f, 1.1f}, {38.5f + 36.6f * s, 0.8f, 3, 0.3f, 0.3f} };
            const float tine[3][5] = { {38.5f + 29 * s, 11.6f, 2.4f, 1.1f, 1.1f}, {38.5f + 27.6f * s, 6, 3, 0.9f, 0.9f}, {38.5f + 28 * s, 1, 3, 0.2f, 0.2f} };
            craft_tube(f, beam, 7, 0, 4, &s_dyeWood);
            craft_tube(f, tine, 3, 0, 4, &s_dyeWood);
            for (int i = 0; i < 6; ++i)
                wall_petal(f, (const float[3][3]){ {38.5f + 7 * s, 9.6f, 2}, {38.5f + (12 + 1.5f * (float)i) * s, 5 + 1.1f * (float)i, 4.4f}, {38.5f + (18 + 2 * (float)i) * s, 5 + 1.4f * (float)i, 2} },
                           2.6f, &s_dyeBlack);
        }
        TUBE(&s_dyeWood, {32, 10, 3, 1.4f, 1.4f}, {34.6f, 4.8f, 4, 2, 2}, {38.5f, 3.4f, 4.4f, 2.4f, 2.2f}, {42.4f, 4.8f, 4, 2, 2}, {45, 10, 3, 1.4f, 1.4f});
        wall_ball(f, 38.5f, 9, 4, 3.4f, 5, 3, &s_dyeWood);
        wall_ball(f, 37, 8, 6.6f, 0.7f, 1, 0.6f, &s_paintDark);
        wall_ball(f, 40, 8, 6.6f, 0.7f, 1, 0.6f, &s_paintDark);
        break;
    case 60: /* tankard */
        TUBE(&s_paintBlade, {8.4f, 17.4f, 0, 4.8f, 4.8f}, {8.4f, 15, 0, 4.4f, 4.4f}, {8.4f, 8, 0, 4.2f, 4.2f}, {8.4f, 3, 0, 4.5f, 4.5f});
        wall_ball(f, 8.4f, 1.4f, 0, 3.8f, 0.9f, 3.8f, &s_paintDark);
        for (int k = 0; k < 3; ++k)
            for (int n = 0; n < 18; ++n) {
                static const float ring[3][2] = { {17.4f, 5}, {14, 4.6f}, {2, 4.4f} };
                const float a = 0.349066f * (float)n, b = a + 0.349066f, r = ring[k][1];
                wall_bar(f, 8.4f + r * cosf(a), ring[k][0], r * sinf(a), 8.4f + r * cosf(b), ring[k][0], r * sinf(b), 0.6f, 0.6f, 3, &s_paintArmor);
            }
        TUBE(&s_paintBlade, {4.6f, 4, 0, 0.7f, 0.9f}, {1.4f, 4.6f, 0, 0.7f, 0.9f}, {1.2f, 9, 0, 0.7f, 0.9f}, {4.6f, 12, 0, 0.7f, 0.9f});
        break;
    case 61:
        TUBE(&s_paintBone, {2.6f, 2.2f, 1.4f, 1.3f, 1.2f}, {9, 2.1f, 1.4f, 0.9f, 0.9f}, {18, 2, 1.4f, 0.9f, 0.9f}, {25, 1.8f, 1.4f, 1.3f, 1.2f});
        for (int i = 0; i < 4; ++i)
            wall_ball(f, i & 1 ? 25.8f : 1.8f, i & 2 ? 3 : 1, 1.4f, 1.5f, 1.4f, 1.3f, &s_paintBone);
        break;
    case 62:
        wall_ball(f, 6.6f, 5, 4, 6, 5.4f, 5, &s_gemBlue);
        craft_dye(f, first, dye_yarn);
        TUBE(&s_gemBlue, {10, 8, 2, 0.5f, 0.5f}, {13, 9.2f, 0.7f, 0.5f, 0.5f}, {16, 8.6f, 0.6f, 0.4f, 0.4f});
        break;
    case 63: case 64:
        wall_ball(f, 11, 7.4f, 4, 9.8f, 8, 6, &s_paintBlade);
        for (int i = 0; i < 18; ++i) {
            const float a = 0.16f + 0.16f * (float)i, b = a + 0.16f;
            wall_bar(f, 11 - 9.9f * cosf(a), 4.6f + 0.6f * sinf(a), 4 + 5.6f * sinf(a), 11 - 9.9f * cosf(b), 4.6f + 0.6f * sinf(b), 4 + 5.6f * sinf(b), 0.7f, 0.7f, 3, &s_paintBlack);
        }
        wall_bar(f, 11.4f, 5, 9.8f, 11.4f, 9.6f, 9.6f, 0.6f, 0.6f, 3, &s_paintBlack);
        wall_bar(f, 11.4f, 9.6f, 9.6f, 11.4f, 13.6f, 6.4f, 0.6f, 0.6f, 3, &s_paintBlack);
        wall_ball(f, 11.6f, 4, 9, 2.6f, 2.4f, 1.8f, type == 63 ? &s_gemRed : &s_gemBlue);
        break;
    default: { /* 66: a great eye */
        wall_ball(f, 16, 14, 0, 12.8f, 12.6f, 12.8f, &s_enamel);
        for (int again = 0; again < 1; ++again) {
            /* Finer faces for the iris. */
            const Dm2Ball ball = { f, 16, 14, 0, 12.9f, 12.7f, 12.9f };
            float in[3];
            wall_at(f, 16, 14, 0, in);
            add_patch(ball_point, &ball, 90, 60, 3, in, (float[2]){ 0.6f, 0.3f }, &s_enamel, 0);
        }
        craft_dye(f, first, dye_eye);
        TUBE(&shell, {22, 18, 6, 2.4f, 2.4f}, {27, 21, 4, 1.9f, 1.9f}, {31, 24.4f, 1, 1.4f, 1.4f});
        TUBE(&s_gemRed, {24, 19, 7.4f, 0.5f, 0.5f}, {29, 23.4f, 4, 0.4f, 0.4f});
        break; }
    }
}

#include "dm2_modern_doors.inc"

/* Builds item `type` of a GDAT category with a picture of wide x tall. */
static void craft_item(int category, int type, float wide, float tall, float tilt)
{
    DM2_ModernFixture fixture = {0};
    const DM2_ModernFixture *f = &fixture;
    if (category == 15) {
        /* A creature that looks away from the party, with its foot below the eye. */
        const Dm2Frame frame = { .right = {1, 0}, .ahead = {0, -1} };
        fixture.type = type % 1000;
        fixture.state = type / 1000;
        (void)add_standing(&frame, f);
        return;
    }
    fixture.wall = 6;
    fixture.type = (int)tall;
    fixture.x = wide;
    fixture.z = sinf(tilt + 0.2215f);
    fixture.out = tilt;
    if (category == 14) {
        /* A door stands upright and is measured as it is. */
        fixture.z = 1;
        if (type >= DM2_MODERN_DOOR_BUTTON) craft_button(f, type - DM2_MODERN_DOOR_BUTTON);
        else craft_door(f, type);
        return;
    }
    if (category == 16) craft_weapon(f, type);
    else if (category == 17 && (type == 28 || type == 29 || type == 30 || type == 31 || type == 42 || type == 47 || type == 52))
        craft_shield(f, type);
    else if (category == 17) craft_garment(f, type);
    else if (category == 20) craft_container(f, type);
    else if (type == 2 || type == 3 || (type >= 37 && type <= 41)) craft_jewel(f, type);
    else craft_misc(f, type);
}

/* ---- Drawing ---- */

enum { CRAFTS = 24 };
typedef struct Dm2Craft { int key, count; uint32_t used; Dm2Vertex *vertices; } Dm2Craft;
static struct { Dm2Craft made[CRAFTS]; Dm2Vertex *moved; int room; uint32_t clock; } s_crafts;

static void free_crafts(void)
{
    for (int i = 0; i < CRAFTS; ++i) free(s_crafts.made[i].vertices);
    free(s_crafts.moved);
    memset(&s_crafts, 0, sizeof(s_crafts));
}

static const Dm2Craft *find_craft(const DM2_ModernBody *body)
{
    const int key = 1 + (s_dm2gl.sixteen << 30) + (body->item << 16) + body->subtype;
    Dm2Craft *slot = &s_crafts.made[0];
    Dm2Vertex *stone = s_dm2gl.vertices;
    const int count = s_dm2gl.count, capacity = s_dm2gl.capacity, failed = s_dm2gl.failed;
    ++s_crafts.clock;
    for (int i = 0; i < CRAFTS; ++i) {
        Dm2Craft *craft = &s_crafts.made[i];
        if (craft->key == key) { craft->used = s_crafts.clock; return craft; }
        if (craft->used < slot->used) slot = craft;
    }
    /* The helpers write to the list of the stone, so lend them an empty one. */
    free(slot->vertices);
    s_dm2gl.vertices = NULL;
    s_dm2gl.count = s_dm2gl.capacity = s_dm2gl.failed = 0;
    craft_item(body->item, body->subtype, fabsf(body->width), body->size,
               dm2_modern_craft_tilt(body->item, body->subtype));
    slot->vertices = s_dm2gl.vertices;
    slot->count = s_dm2gl.failed ? 0 : s_dm2gl.count;
    slot->key = key;
    slot->used = s_crafts.clock;
    s_dm2gl.vertices = stone;
    s_dm2gl.count = count;
    s_dm2gl.capacity = capacity;
    s_dm2gl.failed = failed;
    return slot;
}

/* A spiked ball gathers out of specks: some of its triangles are there, still
 * away from their places. Its middle is at line 40 of the view one square ahead. */
static void scatter(Dm2Vertex *v, int triangle, float gone)
{
    const float middle = (DM2_SCENE_HORIZON - 40.0f) * (1.0f + DM2_SCENE_EYE) / DM2_SCENE_FOCAL;
    const float grow = 1.0f + gone * (0.1f + 1.1f * hash3(triangle, 3, 5, 191));
    const int there = hash3(triangle, 7, 11, 192) >= gone;
    float centre[3] = { 0, 0, 0 }, wide = 0;
    for (int i = 0; i < 3; ++i)
        for (int k = 0; k < 3; ++k) centre[k] += v[i].at[k] / 3.0f;
    for (int i = 0; i < 3; ++i)
        for (int k = 0; k < 3; ++k) wide = fmaxf(wide, fabsf(v[i].at[k] - centre[k]));
    /* A speck is small, and a long splinter of a spike as well. */
    wide = there ? fminf(1.0f, 0.011f / fmaxf(wide, 0.0001f)) : 0;
    for (int i = 0; i < 3; ++i)
        for (int k = 0; k < 3; ++k) {
            const float from = k == 1 ? middle : 0;
            v[i].at[k] = from + grow * (centre[k] - from) + wide * (v[i].at[k] - centre[k]);
        }
}

/* Puts all crafted items of a scene into one list. Returns its length. */
static int place_crafts(const DM2_ModernScene *scene, int *changed)
{
    static DM2_ModernBody last[DM2_SCENE_BODY_MAX];
    static DM2_ModernNiche niches[SDL_arraysize(scene->niches)];
    static int count = -1, niche_count, last_total;
    int total = 0;
    /* Most frames move nothing here. */
    *changed = !s_crafts.moved || count != scene->body_count || niche_count != scene->niche_count ||
        memcmp(last, scene->bodies, (size_t)scene->body_count * sizeof(last[0])) ||
        memcmp(niches, scene->niches, (size_t)scene->niche_count * sizeof(niches[0]));
    if (!*changed) return last_total;
    count = scene->body_count;
    niche_count = scene->niche_count;
    memcpy(last, scene->bodies, (size_t)count * sizeof(last[0]));
    memcpy(niches, scene->niches, (size_t)niche_count * sizeof(niches[0]));
    for (int i = 0; i < scene->body_count; ++i) {
        const DM2_ModernBody *body = &scene->bodies[i];
        const Dm2Craft *craft;
        const float mirror = body->width < 0 ? -1.0f : 1.0f;
        const float part = body->part > 0 ? body->part : 1.0f;
        const int housed = in_alcove(scene, body);
        const float c = cosf(body->turn), s = sinf(body->turn);
        if (body->kind != 2) continue;
        craft = find_craft(body);
        if (!craft->count) continue;
        if (total + craft->count > s_crafts.room) {
            const int room = total + craft->count + 60000;
            Dm2Vertex *more = realloc(s_crafts.moved, (size_t)room * sizeof(*more));
            if (!more) { count = -1; return total; }
            s_crafts.moved = more;
            s_crafts.room = room;
        }
        for (int n = 0; n < craft->count; ++n) {
            Dm2Vertex *v = &s_crafts.moved[total++];
            if (n % 3 == 0) {
                memcpy(v, craft->vertices + n, 3 * sizeof(*v));
                if (body->gone > 0) scatter(v, n / 3, body->gone);
            }
            if (body->turn) {
                float *const turned[4] = { v->at, v->normal, v->across, v->along };
                for (int k = 0; k < 4; ++k) {
                    const float x = turned[k][0], z = turned[k][2];
                    turned[k][0] = c * x + s * z;
                    turned[k][2] = c * z - s * x;
                }
            }
            v->at[0] = body->x + mirror * part * v->at[0];
            v->at[1] = body->y + part * v->at[1];
            v->at[2] = body->z + part * v->at[2];
            v->normal[0] *= mirror;
            v->across[0] *= mirror;
            v->along[0] *= mirror;
            v->flat[0] = body->x;
            v->flat[1] = body->y;
            /* What lies in an alcove gets the light that reaches the wall,
             * and like the stone in there only some of it. */
            v->flat[2] = housed ? roundf(body->z) - 0.52f : body->z;
            if (housed) v->corners[1] = 2;
            if (body->item == 14) {
                for (int k = 0; k < 3; ++k) v->paint[k] = (uint8_t)fminf(255.0f, (float)v->paint[k] * body->tint[0]);
                /* The shader darkens it with the distance, as Original does out of doors. */
                if (body->tint[1] > 0) v->corners[2] = 2;
            }
        }
    }
    return last_total = total;
}
