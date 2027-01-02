/* Part of dm2_modern_fixtures.inc: ladders, fences, pipes and other things on
 * a wall. A place on the wall is given in the 224x136 view of a wall one
 * square ahead, where a square is FOCAL / (0.5 + EYE) = 160 pixels wide and
 * the floor is at row 121, and as the distance out from the wall in pixels. */

static const Dm2Paint s_paintSteel = { {0.72f, 0.74f, 0.77f}, 1 };
static const Dm2Paint s_paintPlate = { {0.52f, 0.53f, 0.50f}, 1 };
static const Dm2Paint s_paintPipe = { {0.60f, 0.63f, 0.56f}, 3 };
/* Green panels of the editions with sixteen colors. */
static const Dm2Paint s_paintSage = { {0.125f, 0.215f, 0.175f}, 3 };
static const Dm2Paint s_paintGray = { {1.20f, 1.18f, 1.05f}, 0 };
static Dm2Paint s_paintRust = { {0.95f, 0.38f, 0.08f}, 0 };
static Dm2Paint s_paintBrass = { {1.55f, 0.90f, 0.22f}, 1 };
static const Dm2Paint s_paintGem = { {0.10f, 0.75f, 0.25f}, 1 };
static const Dm2Paint s_paintFence = { {0.55f, 0.52f, 0.50f}, 1 };
static const Dm2Paint s_paintSoot = { {0.10f, 0.05f, 0.02f}, 0 };
static const Dm2Paint s_paintDark = { {0.01f, 0.01f, 0.01f}, 0 };

/* Things in the middle of a square use these helpers with `wall` 4, in the
 * scale of dm2_modern_standing_things.inc. These are their ways in the view. */
static float s_standRight[2], s_standOut[2];

/* Gateways have `wall` 5 and their own scale, see dm2_modern_gateways.inc. */
#define GATE_UNIT 138.67f
#define CRAFT_UNIT 125.4f

static float wall_unit(const DM2_ModernFixture *f)
{
    return f->wall == 6 ? CRAFT_UNIT : f->wall == 5 ? GATE_UNIT : f->wall == 4 ? DM2_SCENE_FOCAL / (1.0f + DM2_SCENE_EYE) : 160.0f;
}

static void wall_at(const DM2_ModernFixture *f, float px, float py, float out, float at[3])
{
    float u = (px - DM2_SCENE_CENTER_X) / 160.0f;
    if (f->wall == 6) {
        /* A loose item, see dm2_modern_crafts.inc. */
        const float up = ((float)f->type - py) / (CRAFT_UNIT * f->z), lift = (out + 0.6f) / CRAFT_UNIT;
        at[0] = (px - 0.5f * f->x) / CRAFT_UNIT;
        at[1] = up * sinf(f->out) + lift * cosf(f->out);
        at[2] = up * cosf(f->out) - lift * sinf(f->out);
        return;
    }
    if (f->wall >= 4) {
        const float unit = wall_unit(f);
        u = (px - DM2_SCENE_CENTER_X) / unit;
        if (f->wall == 5) u *= 1.0f - f->out;
        at[0] = f->x + u * s_standRight[0] + out / unit * s_standOut[0];
        at[1] = (DM2_SCENE_HORIZON - py) / unit;
        at[2] = f->z + u * s_standRight[1] + out / unit * s_standOut[1];
        return;
    }
    out = out / 160.0f + f->out;
    if (f->heading) u = -u;
    at[0] = f->x + (f->wall == 1 ? u : f->wall == 2 ? -out : out);
    at[1] = (DM2_SCENE_HORIZON - py) / 160.0f;
    at[2] = f->z + (f->wall == 1 ? -out : f->wall == 2 ? -u : u);
}

static void wall_bar(const DM2_ModernFixture *f, float x0, float y0, float o0,
                     float x1, float y1, float o1, float r0, float r1, int kind,
                     const Dm2Paint *paint)
{
    float from[3], to[3];
    wall_at(f, x0, y0, o0, from);
    wall_at(f, x1, y1, o1, to);
    add_bar(from, to, r0 / wall_unit(f), r1 / wall_unit(f), kind, paint);
}

/* The way along a wall and the way out of it. */
static void wall_axes(const DM2_ModernFixture *f, float along[3], float out[3])
{
    float zero[3], one[3], away[3];
    wall_at(f, 0, 0, 0, zero);
    wall_at(f, wall_unit(f), 0, 0, one);
    wall_at(f, 0, 0, wall_unit(f), away);
    for (int k = 0; k < 3; ++k) { along[k] = one[k] - zero[k]; out[k] = away[k] - zero[k]; }
}

/* Lays the grain of patches that face the room flat on the wall, along the
 * rows with `grain` 0 and along the columns with 1. */
static void wall_lay_grain(const DM2_ModernFixture *f, int first, int grain)
{
    float along[3], out[3];
    wall_axes(f, along, out);
    for (int n = first; n < s_dm2gl.count; ++n) {
        Dm2Vertex *v = &s_dm2gl.vertices[n];
        const float scale = v->kind == 4 ? 1.0f : 1.0f / 1.5f;
        float u = 0, facing = 0;
        for (int k = 0; k < 3; ++k) {
            facing += v->normal[k] * out[k];
            u += v->at[k] * along[k];
        }
        if (fabsf(facing) < 0.6f) continue;
        v->uv[grain] = u * scale;
        v->uv[!grain] = -v->at[1] * scale;
        memcpy(grain ? v->along : v->across, along, sizeof(v->along));
        memcpy(grain ? v->across : v->along, (float[3]){ 0, -1, 0 }, sizeof(v->along));
    }
}

/* Straightens the normals of a flat face, which has none in its middle. */
static void wall_face_out(const DM2_ModernFixture *f, int first)
{
    float along[3], out[3];
    wall_axes(f, along, out);
    for (int n = first; n < s_dm2gl.count; ++n)
        memcpy(s_dm2gl.vertices[n].normal, out, sizeof(out));
    wall_lay_grain(f, first, 0);
}

/* A plate with beveled edges, or a ring or stud turned around the way out of
 * the wall. The profile holds pairs of radius and distance from the wall. */
typedef struct Dm2Boss {
    const DM2_ModernFixture *f;
    float x, y, wide, tall, r0, o0, r1, o1, turn;
    int square;
} Dm2Boss;

static void boss_point(const void *shape, float a, float b, float out[3])
{
    const Dm2Boss *s = shape;
    const float turn = 6.2831853f * a + s->turn, r = s->r0 + (s->r1 - s->r0) * b;
    float cx = cosf(turn), cy = sinf(turn);
    if (s->square) {
        const float most = fmaxf(fabsf(cx), fabsf(cy));
        cx /= most;
        cy /= most;
        /* The bevel is as wide on the long sides as on the short ones. */
        cx = cx * (s->wide - (1 - r) * fminf(s->wide, s->tall));
        cy = cy * (s->tall - (1 - r) * fminf(s->wide, s->tall));
    } else {
        cx *= r * s->wide;
        cy *= r * s->tall;
    }
    wall_at(s->f, s->x + cx, s->y + cy, s->o0 + (s->o1 - s->o0) * b, out);
}

static void wall_boss(const DM2_ModernFixture *f, float x, float y, float wide, float tall,
                      const float (*profile)[2], int count, int sides, int square,
                      const Dm2Paint *paint)
{
    for (int i = 0; i + 1 < count; ++i) {
        Dm2Boss boss = { f, x, y, wide, tall, profile[i][0], profile[i][1],
                         profile[i + 1][0], profile[i + 1][1], 0, square };
        const float in = profile[i + 1][1] < profile[i][1] ? 60.0f : -60.0f;
        const int first = s_dm2gl.count;
        float inside[3];
        /* A step that goes back towards the wall shows its inner side. */
        wall_at(f, x, y, in, inside);
        add_patch(boss_point, &boss, sides, 1, 3, inside,
                  (float[2]){ 4 * (wide + tall) / wall_unit(f), 0.1f }, paint, 0);
        if (profile[i][1] == profile[i + 1][1]) wall_face_out(f, first);
    }
}

static void wall_box(const DM2_ModernFixture *f, float x0, float y0, float x1, float y1,
                     float out, const Dm2Paint *paint)
{
    const float least = 0.5f * fminf(x1 - x0, y1 - y0);
    const float edge = fmaxf(0.0f, 1.0f - 1.2f / least);
    const float box[4][2] = { {1, 0}, {1, out - 1.2f}, {edge, out}, {0, out} };
    wall_boss(f, 0.5f * (x0 + x1), 0.5f * (y0 + y1), 0.5f * (x1 - x0), 0.5f * (y1 - y0),
              box, 4, 16, 1, paint);
}

static void wall_stud(const DM2_ModernFixture *f, float x, float y, float r, float from,
                      const Dm2Paint *paint)
{
    const float stud[4][2] = { {1, from}, {0.9f, from + 0.45f * r}, {0.5f, from + 0.8f * r},
                               {0, from + 0.9f * r} };
    wall_boss(f, x, y, r, r, stud, 4, 8, 0, paint);
}

/* A riveted plate that holds a pipe. */
static void wall_bracket(const DM2_ModernFixture *f, float x0, float y0, float x1, float y1)
{
    wall_box(f, x0, y0, x1, y1, 7.0f, &s_paintPipe);
    if (s_dm2gl.sixteen) wall_box(f, x0 + 4.5f, y0 + 4, x1 - 4.5f, y1 - 4, 7.6f, &s_paintSage);
    for (int i = 0; i < 4; ++i)
        wall_stud(f, i & 1 ? x1 - 3.5f : x0 + 3.5f, i & 2 ? y1 - 3.5f : y0 + 3.5f, 1.3f, 7.0f,
                  &s_paintSteel);
}

static void wall_frame(const DM2_ModernFixture *f, float x0, float y0, float x1, float y1)
{
    const float w = 4.5f;
    wall_box(f, x0, y0, x1, y0 + w, 7.0f, &s_paintPipe);
    wall_box(f, x0, y1 - w, x1, y1, 7.0f, &s_paintPipe);
    wall_box(f, x0, y0 + w, x0 + w, y1 - w, 6.5f, &s_paintPipe);
    wall_box(f, x1 - w, y0 + w, x1, y1 - w, 6.5f, &s_paintPipe);
}

static void wall_ball(const DM2_ModernFixture *f, float x, float y, float out, float wide,
                      float tall, float deep, const Dm2Paint *paint);

static void wall_curve(const DM2_ModernFixture *f, const float (*at)[2], int count, float out,
                       float r, const Dm2Paint *paint)
{
    for (int i = 0; i + 1 < count; ++i)
        wall_bar(f, at[i][0], at[i][1], out, at[i + 1][0], at[i + 1][1], out, r, r, 3, paint);
    /* No gap shows on the outside of a bend. */
    for (int i = 1; i + 1 < count; ++i) wall_ball(f, at[i][0], at[i][1], out, r, r, r, paint);
}

static void wall_pipe(const DM2_ModernFixture *f, float from, float to)
{
    wall_bar(f, from, 64, 3.6f, to, 64, 3.6f, 3.4f, 3.4f, 3, &s_paintPipe);
    if (from < 33) wall_bracket(f, 27, 53, 54, 75);
    if (to > 191) wall_bracket(f, 170, 53, 197, 75);
}

static void wall_ladder(const DM2_ModernFixture *f, int kind, const Dm2Paint *paint, float top,
                        float foot)
{
    for (int side = 0; side < 2; ++side) {
        const float x = side ? 129.0f : 93.0f;
        /* Rough poles are a little crooked. */
        const float bend = kind == 4 ? 1.2f : 0.0f;
        wall_bar(f, x, foot, 7, x + bend, 0.5f * (foot + top), 7, 3.8f, 3.4f, kind, paint);
        wall_bar(f, x + bend, 0.5f * (foot + top), 7, x - bend, top, 7, 3.4f, 3.0f, kind, paint);
    }
    for (int i = -2; i < 6; ++i) {
        const float y = 21.0f + 28.5f * (float)i, lean = i & 1 ? 0.8f : -0.8f;
        if (y < top + 4 || y > foot - 4) continue;
        wall_bar(f, 82, y - lean, 11, 142, y + lean, 11, 3.6f, 3.4f, kind, paint);
    }
}

static void wall_climbing_pole(const Dm2Frame *frame, const DM2_ModernFixture *f, float top,
                               float first)
{
    static const float heap[][2] = { {0.24f, -0.02f}, {0.17f, 0.035f}, {0.09f, 0.075f},
                                     {0, 0.09f} };
    static const Dm2Paint wood = { {0.62f, 0.235f, 0.085f}, 0 };
    static const Dm2Paint iron = { {0.48f, 0.49f, 0.46f}, 3 };
    float foot[3];
    wall_bar(f, 111, 121, 8, 111, top, 7, 4.2f, 3.2f, 4, &wood);
    for (float y = first; y < 115; y += 28) {
        wall_bar(f, 89, y + 0.7f, 11, 132, y - 0.7f, 11, 2.9f, 2.6f, 4, &wood);
        /* The sawn ends, seen from the side. */
        wall_bar(f, 89, y + 0.7f, 11, 88.4f, y + 0.72f, 11, 2.9f, 0.1f, 4, &wood);
        wall_bar(f, 132, y - 0.7f, 11, 132.6f, y - 0.72f, 11, 2.6f, 0.1f, 4, &wood);
        /* A clamp of gray iron with four rivets, and a ring halfway down. */
        wall_box(f, 105, y - 4.3f, 117, y + 4.3f, 16, &iron);
        for (int i = 0; i < 4; ++i)
            wall_bar(f, i & 1 ? 114.6f : 107.4f, y + (i & 2 ? 2.4f : -2.4f), 15,
                     i & 1 ? 114.6f : 107.4f, y + (i & 2 ? 2.4f : -2.4f), 17, 1.0f, 0.4f, 3, &iron);
        if (f->type != 58 && y + 28 < 115) wall_bar(f, 111, y + 11, 8, 111, y + 17, 8, 4.9f, 4.9f, 3, &iron);
    }
    if (frame->cave) return;
    wall_at(f, 111, 121, 8, foot);
    add_turned(frame, foot[0], foot[2], -DM2_SCENE_GROUND, heap, SDL_arraysize(heap), 28, 3,
               &s_paintBark, 0.22f);
}

static void wall_fence(const DM2_ModernFixture *f)
{
    enum { POSTS = 9 };
    static const Dm2Paint rust = { {0.42f, 0.31f, 0.235f}, 3 }, worn = { {0.62f, 0.56f, 0.48f}, 3 };
    static const Dm2Paint mauve = { {0.24f, 0.17f, 0.19f}, 3 }, pale = { {0.38f, 0.30f, 0.33f}, 3 };
    const Dm2Paint *post = s_dm2gl.sixteen ? &mauve : &rust, *tip = s_dm2gl.sixteen ? &pale : &worn;
    for (int i = 0; i < POSTS; ++i) {
        const float x = 32.0f + 160.0f * ((float)i + 0.5f) / POSTS;
        wall_bar(f, x, 121, 3, x, 44, 3, 1.15f, 1.15f, 3, post);
        wall_bar(f, x, 46, 3, x, 43.6f, 3, 2.1f, 2.1f, 3, tip);
        wall_bar(f, x, 43.6f, 3, x, 41, 3, 1.1f, 2.0f, 3, tip);
        wall_bar(f, x, 41, 3, x, 36, 3, 2.0f, 2.5f, 3, tip);
        wall_bar(f, x, 36, 3, x, 31, 3, 2.5f, 1.4f, 3, tip);
        wall_bar(f, x, 31, 3, x, 25, 3, 1.4f, 0.1f, 3, tip);
    }
    for (int i = 0; i < 3; ++i) {
        const float y = i == 0 ? 55.0f : i == 1 ? 84.0f : 109.0f;
        wall_bar(f, 32, y, 3, 192, y, 3, 1.5f, 1.5f, 3, tip);
        for (int end = 0; end < 2; ++end) wall_bar(f, end ? 192 : 32, y, 3, end ? 192.5f : 31.5f, y, 3, 1.5f, 0.05f, 3, tip);
    }
}

/* A wooden torch in an iron basket. An empty basket has no
 * torch, and the flame is a picture of its own. */
static void wall_torch(const DM2_ModernFixture *f, float head, float foot)
{
    static const Dm2Paint black = { {0.12f, 0.12f, 0.13f}, 1 };
    const float tall = foot - head, thick = 0.075f * tall;
    if (f->state) {
        wall_bar(f, 112, foot, 4, 112, head, 12, 0.7f * thick, thick, 4, &s_paintOak);
        wall_bar(f, 112, head + 1.5f, 11.7f, 112, head - 1, 12.2f, 1.15f * thick, 0.8f * thick, 4,
                 &s_paintDark);
    }
    for (int i = 0; i < 5; ++i) {
        const float turn = 1.2566f * (float)i + 0.3f;
        const float cx = cosf(turn), cy = sinf(turn);
        wall_bar(f, 112 + 1.2f * thick * cx, foot - 0.60f * tall, 8.5f + 1.2f * thick * cy,
                 112 + 2.1f * thick * cx, head + 0.10f * tall, 11 + 2.1f * thick * cy,
                 0.34f * thick, 0.28f * thick, 3, &black);
        wall_bar(f, 112 + 2.1f * thick * cx, head + 0.10f * tall, 11 + 2.1f * thick * cy,
                 112 + 2.7f * thick * cx, head - 0.10f * tall, 12.5f + 2.7f * thick * cy,
                 0.28f * thick, 0.05f, 3, &black);
    }
    wall_bar(f, 112, foot - 0.60f * tall, 0, 112, foot - 0.60f * tall, 9, 0.6f * thick,
             1.3f * thick, 3, &black);
    wall_box(f, 112 - 1.7f * thick, foot - 0.75f * tall, 112 + 1.7f * thick, foot + 0.04f * tall,
             1.6f, &black);
    /* Hoops hold the irons together. */
    for (int hoop = 0; hoop < 2; ++hoop) {
        const float y = head + (hoop ? 0.30f : 0.08f) * tall, r = (hoop ? 1.7f : 2.15f) * thick;
        for (int i = 0; i < 8; ++i) {
            const float a = 0.7854f * (float)i, b = a + 0.7854f;
            wall_bar(f, 112 + r * cosf(a), y, 11 + r * sinf(a), 112 + r * cosf(b), y,
                     11 + r * sinf(b), 0.22f * thick, 0.22f * thick, 3, &black);
        }
    }
}

/* A wooden lever in a dark slot, down or up. */
static void wall_handle(const DM2_ModernFixture *f)
{
    static const Dm2Paint wood = { {0.62f, 0.30f, 0.08f}, 4 };
    wall_box(f, 109.6f, 37.5f, 115.4f, 49.5f, 0.6f, &s_paintSoot);
    wall_bar(f, 112.5f, 43.5f, 0, 112.5f, f->state ? 33 : 54, 7, 1.1f, 1.6f, 4, &wood);
}

static void wall_basin(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    static const float bowl[][2] = { {0.0f, 0.236f}, {0.045f, 0.242f}, {0.095f, 0.272f},
        {0.145f, 0.325f}, {0.168f, 0.350f}, {0.170f, 0.364f}, {0.150f, 0.364f}, {0.12f, 0.34f} };
    static const float pool[2][2] = { {0.148f, 0.356f}, {0.0f, 0.356f} };
    static const Dm2Paint red = { {0.50f, 0.12f, 0.035f}, 3 }, gilt = { {1.9f, 0.80f, 0.06f}, 3 };
    static const Dm2Paint water = { {0.03f, 0.42f, 0.95f}, 1 };
    const Dm2Paint *flow = s_dm2gl.sixteen ? &s_paintWater : &water;
    float at[3];
    wall_at(f, 112, 60, 0, at);
    add_turned(frame, at[0], at[2], -DM2_SCENE_GROUND, bowl, SDL_arraysize(bowl), 40, 3,
               s_dm2gl.sixteen ? &red : &gilt, 0);
    for (int i = 0; i < 7; ++i) {
        const float turn = 0.45f * (float)(i - 3);
        wall_stud(f, 112 + 23.5f * sinf(turn), 70.5f, 1.1f, 23.5f * cosf(turn), &s_paintSteel);
    }
    add_turned(frame, at[0], at[2], -DM2_SCENE_GROUND, pool, 2, 36, 3, flow, 0);
    wall_box(f, 101, 42, 123, 55, 5, &s_paintPlate);
    wall_bar(f, 112, 48, 4, 112, 50, 13, 3.6f, 3.0f, 3, &s_paintSteel);
    wall_bar(f, 112, 50, 12, 112, 65, 14, 1.8f, 1.3f, 3, flow);
}

/* A curtain that hangs in folds from (x0, y0) down to y1. */
typedef struct Dm2Curtain {
    const DM2_ModernFixture *f;
    float x0, x1, y0, y1, flare;
} Dm2Curtain;

static void curtain_point(const void *shape, float a, float b, float out[3])
{
    const Dm2Curtain *s = shape;
    const float fold = sinf(26.0f * a + 1.7f * sinf(4.0f * a + 3.2f * b));
    const float x = s->x0 + (s->x1 - s->x0) * a + s->flare * b * b;
    float down = (s->y1 - s->y0) * b, blown = 0, slope = 0;
    const float deep = 3.6f * fold * (0.55f + 0.45f * b);
    if (s->f->state) {
        /* Seen along the wall, Original's reaches less far down. */
        if (s->f->wall != 1) down *= 0.90f;
        /* The wind lifts it from the wall, in waves that run down. DM2 has
         * four pictures of that, shown twice over (fields 0x04 to 0x21). */
        enum { PARTS = 10 };
        const float phase = 1.5708f * (float)s->f->state, step = down / PARTS;
        down = 0;
        for (int i = 0; i < PARTS; ++i) {
            const float c = b * ((float)i + 0.5f) / PARTS;
            const float lift = 0.12f + 0.80f * c + 0.45f * c * sinf(5.0f * c - phase + 2.2f * a) -
                0.35f * c * c * cosf(3.1416f * a);
            down += step * cosf(lift);
            blown += step * sinf(lift);
            slope = lift;
        }
    }
    wall_at(s->f, x + 0.8f * fold * b, s->y0 + down - deep * sinf(slope) + 0.6f * fold * b * b,
            13.5f + blown + deep * cosf(slope), out);
}

static void wall_curtain(const DM2_ModernFixture *f, float x0, float x1, float flare)
{
    const Dm2Paint cloth = s_dm2gl.sixteen ? (Dm2Paint){ {0.29f, 0.043f, 0.013f}, 3 }
                                          : (Dm2Paint){ {0.27f, 0.125f, 0.018f}, 3 };
    const Dm2Curtain curtain = { f, x0, x1, 34, 92, flare };
    const int first = s_dm2gl.count;
    float inside[3];
    wall_at(f, 0.5f * (x0 + x1), 63, -200, inside);
    add_patch(curtain_point, &curtain, 72, 14, 3, inside, (float[2]){ 0.32f, 0.36f }, &cloth, 0);
    /* The weave runs down. */
    for (int n = first; n < s_dm2gl.count; ++n) {
        Dm2Vertex *v = &s_dm2gl.vertices[n];
        const float a = v->uv[0];
        float swap[3];
        v->uv[0] = v->uv[1];
        v->uv[1] = a;
        v->paint[3] = 112; /* cloth */
        memcpy(swap, v->across, sizeof(swap));
        memcpy(v->across, v->along, sizeof(swap));
        memcpy(v->along, swap, sizeof(swap));
    }
}

/* A pole of iron and wood without the heap of earth. */
static void wall_iron_pole(const DM2_ModernFixture *f)
{
    wall_bar(f, 111, 175, 8, 111, 42, 8, 3.2f, 3.0f, 4, &s_paintOak);
    for (int i = 0; i < 9; ++i) {
        const float y = 51.0f + 14.0f * (float)i;
        wall_bar(f, 111, y - 3, 8, 111, y + 3, 8, 4.8f, 4.8f, 3, &s_paintPlate);
        if (i & 1) continue;
        wall_bar(f, 90, y, 11, 132, y, 11, 2.7f, 2.7f, 4, &s_paintOak);
        wall_bar(f, 107, y, 11, 115, y, 11, 3.6f, 3.6f, 3, &s_paintPlate);
    }
}

/* A dressed stone mantel around burning logs. */
static void wall_fireplace(const DM2_ModernFixture *f)
{
    static const Dm2Paint marble = { {0.46f, 0.47f, 0.50f}, 3 };
    static const Dm2Paint log = { {0.40f, 0.20f, 0.10f}, 0 };
    static const Dm2Paint soot = { {0.05f, 0.045f, 0.04f}, 0 };
    static const Dm2Paint ember = { {0.75f, 0.20f, 0.05f}, 0 };
    wall_box(f, 78, 60, 143, 121, 1, &soot);
    wall_box(f, 61, 57, 80, 121, 17, &marble);
    wall_box(f, 141, 57, 160, 121, 17, &marble);
    wall_box(f, 61, 56, 160, 68, 16, &marble);
    wall_box(f, 57, 46, 164, 57, 22, &marble);
    wall_box(f, 58, 116, 65, 121, 19, &marble);
    wall_box(f, 156, 116, 163, 121, 19, &marble);
    for (int i = 0; i < 4; ++i) {
        const float lean = i & 1 ? 2.5f : -2.0f, out = i < 2 ? 5.0f + 6.0f * (float)i : 8.0f;
        const float y = i < 2 ? 115.0f : 108.0f - 6.0f * (float)(i - 2);
        const float half = i < 2 ? 25.0f : 20.0f - 4.0f * (float)(i - 2);
        wall_bar(f, 111 - half, y + lean, out, 111 + half, y - lean, out + 2, 3.6f, 3.2f, 4,
                 i == 1 || !f->state ? &log : &ember);
    }
    for (int i = 0; i < 7; ++i) {
        const float x = 84.0f + 9.0f * (float)i;
        wall_bar(f, x, 121, 15, x, 108, 15, 0.9f, 0.9f, 3, &s_paintIron);
    }
    wall_bar(f, 81, 110, 15, 140, 110, 15, 1.1f, 1.1f, 3, &s_paintIron);
}

/* A hand wheel in front of a pipe. */
static void wall_wheel(const DM2_ModernFixture *f, float x, float y)
{
    enum { PARTS = 12 };
    for (int i = 0; i < PARTS; ++i) {
        const float a = 6.2831853f * (float)i / PARTS, b = 6.2831853f * (float)(i + 1) / PARTS;
        wall_bar(f, x + 14 * cosf(a), y + 13 * sinf(a), 15, x + 14 * cosf(b), y + 13 * sinf(b),
                 15, 1.9f, 1.9f, 3, &s_paintPlate);
        if (i % 3 == 0)
            wall_bar(f, x, y, 15, x + 14 * cosf(a), y + 13 * sinf(a), 15, 1.6f, 1.4f, 3,
                     &s_paintPlate);
    }
    wall_bar(f, x, y, 4, x, y, 17, 3.0f, 3.0f, 3, &s_paintSteel);
}

/* The valve below the ceiling: whole with its glass, or broken in two. */
static void wall_valve(const Dm2Frame *frame, const DM2_ModernFixture *f, int whole)
{
    static const Dm2Paint glass = { {0.05f, 0.09f, 0.95f}, 1 };
    static const float bell[][2] = { {0.045f, 0.80f}, {0.045f, 0.70f}, {0.060f, 0.695f},
        {0.060f, 0.665f}, {0.080f, 0.63f}, {0.098f, 0.58f}, {0.103f, 0.52f}, {0.090f, 0.51f} };
    static const float jar[][2] = { {0.080f, 0.51f}, {0.080f, 0.385f} };
    static const float foot[][2] = { {0.092f, 0.395f}, {0.096f, 0.375f}, {0.075f, 0.35f},
        {0.050f, 0.34f}, {0.050f, 0.20f}, {0.062f, 0.195f}, {0.062f, 0.165f}, {0.050f, 0.16f},
        {0.050f, -0.01f} };
    static const float stump[][2] = { {0.036f, 0.27f}, {0.046f, 0.27f}, {0.046f, 0.05f},
        {0.060f, 0.045f}, {0.060f, -0.01f} };
    const float base = -DM2_SCENE_GROUND;
    float at[3];
    wall_at(f, 112, 60, 3, at);
    add_turned(frame, at[0], at[2], base, bell, SDL_arraysize(bell), 24, 3, &s_paintPlate, 0);
    if (whole) {
        add_turned(frame, at[0], at[2], base, jar, 2, 24, 3, &glass, 0);
        for (int i = 0; i < 3; ++i) {
            const float x = 99.0f + 13.0f * (float)i, out = i == 1 ? 16.5f : 7.0f;
            wall_bar(f, x, 39, out, x, 60, out, 1.5f, 1.5f, 3, &s_paintPlate);
        }
        add_turned(frame, at[0], at[2], base, foot, SDL_arraysize(foot), 24, 3, &s_paintPlate, 0);
    } else
        add_turned(frame, at[0], at[2], base, stump, SDL_arraysize(stump), 24, 3, &s_paintPlate, 0);
    wall_wheel(f, 112, whole ? 76.0f : 101.0f);
}

static void wall_diamond(const DM2_ModernFixture *f, float x, float y)
{
    static const float plate[][2] = { {1, 0}, {1, 2.2f}, {0.88f, 3.2f}, {0, 3.2f} };
    static const float rim[][2] = { {1, 3.2f}, {0.95f, 4.2f}, {0.78f, 4.2f}, {0.72f, 3.3f} };
    static const float hole[][2] = { {1, 3.4f}, {0, 3.4f} };
    wall_boss(f, x, y, 14, 14, plate, 4, 4, 0, &s_paintRust);
    wall_boss(f, x, y, 6.2f, 6.2f, rim, 4, 16, 0, &s_paintRust);
    wall_boss(f, x, y, 4.7f, 4.7f, hole, 2, 14, 0, &s_paintDark);
    for (int i = 0; i < 4; ++i)
        wall_stud(f, x + (i == 0 ? 10.0f : i == 1 ? -10.0f : 0),
                  y + (i == 2 ? 10.0f : i == 3 ? -10.0f : 0), 1.0f, 3.2f, &s_paintBronze);
}

#include "dm2_modern_wall_things.inc"
#include "dm2_modern_wall_signs.inc"

static void wall_plug(const Dm2Frame *frame, const DM2_ModernFixture *f);

static void add_wall_fixture(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    static const float elbow[][2] = { {114, 64}, {126, 64.5f}, {135, 68}, {142, 75},
                                      {145.5f, 84}, {146, 104} };
    const int first = s_dm2gl.count;
    switch (f->type) {
    case 4:
        wall_box(f, 98, 50, 126, 66, 3, &s_paintRust);
        wall_boss(f, 112, 55, 5, 5, (const float[4][2]){ {1, 3}, {1, 6}, {0.7f, 7}, {0, 7} }, 4,
                  14, 0, &s_paintSteel);
        wall_bar(f, 112, 55, 7, 112, 74, 10, 2.0f, 2.6f, 3, &s_paintSteel);
        wall_stud(f, 112, 75, 3.4f, 8, &s_paintSteel);
        break;
    case 8: case 74:
        wall_pipe(f, 32, 192);
        break;
    case 12: case 86: {
        /* 86 is the same bend the other way. */
        DM2_ModernFixture bend = *f;
        if (f->type == 86) bend.heading = !bend.heading;
        wall_pipe(&bend, 32, 114);
        wall_bracket(&bend, 88, 53, 115, 75);
        wall_curve(&bend, elbow, SDL_arraysize(elbow), 3.6f, 3.4f, &s_paintPipe);
        wall_bracket(&bend, 133, 102, 160, 121);
        break;
    }
    case 15:
        wall_box(f, 105, 31, 119, 44, 3, &s_paintGray);
        wall_boss(f, 112, 37.5f, 5, 5, (const float[3][2]){ {1, 3}, {0.55f, 5}, {0, 5} }, 3, 4, 0,
                  &s_paintGem);
        break;
    case 25:
        wall_torch(f, 57, 96);
        break;
    case 27:
        wall_pipe(f, 32, 77);
        wall_pipe(f, 150, 192);
        wall_frame(f, 77, 39, 150, 89);
        break;
    case 33:
        wall_climbing_pole(frame, f, 42, 51);
        break;
    case 35: {
        static const Dm2Paint gray = { {0.72f, 0.77f, 0.66f}, 3 };
        static const float hook[][2] = { {87, 121}, {87, 82}, {90, 70}, {98, 60}, {110, 54},
                                         {131, 51} };
        wall_bar(f, 111, 121, 5, 111, 0, 5, 5, 5, 3, &gray);
        wall_curve(f, hook, SDL_arraysize(hook), 14, 4.2f, &gray);
        wall_bar(f, 126, 121, 6, 126, 77, 6, 4.6f, 4.6f, 3, &gray);
        wall_bar(f, 126, 78, 6, 126, 75, 6, 5.6f, 5.6f, 3, &gray);
        break;
    }
    case 44:
        wall_handle(f);
        break;
    case 53:
        wall_pipe(f, 32, 83);
        wall_pipe(f, 143, 192);
        wall_frame(f, 83, 47, 143, 81);
        break;
    case 55:
        wall_pipe(f, 32, 73);
        wall_pipe(f, 147, 192);
        wall_frame(f, 73, 21, 147, 106);
        break;
    case 51: case 89: case 90: case 127:
        wall_signpost(f);
        break;
    case 23:
        wall_ram(f);
        break;
    case 92:
        wall_chamber(f);
        break;
    case 29:
        wall_red_plate(f);
        break;
    case 43:
        wall_blue_plate(f);
        break;
    case 56:
        wall_fireplace(f);
        break;
    case 59:
        wall_iron_pole(f);
        break;
    case 78: case 84:
        wall_valve(frame, f, f->type == 84);
        break;
    case 58:
        wall_climbing_pole(frame, f, 2, 18);
        break;
    case 60: case 61:
        /* They go on through their hatch, see find_hatch. */
        wall_ladder(f, 4, &s_paintOak, f->type == 60 ? -50.0f : 6.0f, f->type == 60 ? 121 : 175);
        break;
    case 121:
        /* The way up without its ladder is state 1. */
        if (!f->state) wall_ladder(f, 4, s_dm2gl.sixteen ? &(const Dm2Paint){ {0.11f, 0.12f, 0.085f}, 0 } : &s_paintGray, -50.0f, 121);
        break;
    case 122:
        if (!f->state) {
            /* A broken one. */
            const Dm2Paint wood = s_dm2gl.sixteen ? (Dm2Paint){ {0.11f, 0.12f, 0.085f}, 0 } : s_paintGray;
            wall_ladder(f, 4, &wood, 66, 175);
            for (int i = 0; i < 2; ++i) {
                const float x = i ? 124.0f : 99.0f;
                wall_bar(f, x, 84, 6, x, i ? 12.0f : 16.0f, 6, 2.6f, 1.6f, 4, &wood);
            }
            wall_bar(f, 94, 32, 9, 129, 33, 9, 3.2f, 3.0f, 4, &wood);
            break;
        }
        wall_ladder(f, 4, s_dm2gl.sixteen ? &(const Dm2Paint){ {0.11f, 0.12f, 0.085f}, 0 } : &s_paintGray, 6.0f, 175);
        break;
    case 62:
        wall_basin(frame, f);
        break;
    case 64:
        wall_diamond(f, 72, 36);
        wall_diamond(f, 156, 36);
        break;
    case 75:
        wall_diamond(f, 113, 37);
        break;
    case 67:
        wall_fence(f);
        break;
    case 71:
        wall_climbing_pole(frame, f, 43, 50);
        break;
    case 80: {
        static const Dm2Paint sill = { {0.40f, 0.41f, 0.39f}, 3 };
        /* Bars and a sill before the picture of the land outside. */
        wall_box(f, 84, 32, 92, 76, 6, &sill);
        wall_box(f, 131, 32, 139, 76, 6, &sill);
        wall_box(f, 84, 32, 139, 44, 6, &sill);
        wall_box(f, 82, 75, 141, 88, 7, &sill);
        for (int i = 0; i < 3; ++i)
            wall_bar(f, 97.0f + 14.5f * (float)i, 44, 5, 97.0f + 14.5f * (float)i, 75, 5, 1.1f, 1.1f,
                     3, &s_paintIron);
        wall_bar(f, 42, 37, 8, 181, 37, 8, 1.8f, 1.8f, 3, &s_paintBrass);
        wall_bar(f, 45, 37, 8, 41, 37, 8, 3.2f, 1.6f, 3, &s_paintBrass);
        wall_bar(f, 178, 37, 8, 182, 37, 8, 3.2f, 1.6f, 3, &s_paintBrass);
        wall_curtain(f, 54, f->state ? 102 : 86, -2);
        wall_curtain(f, f->state ? 120 : 138, 168, 1);
        break;
    }
    case 87: {
        static const Dm2Paint plate = { {0.24f, 0.25f, 0.27f}, 1 };
        wall_box(f, 72, 29, 152, 99, 3, s_dm2gl.sixteen ? &s_paintSage : &plate);
        wall_box(f, 82, 39, 142, 89, 5, s_dm2gl.sixteen ? &s_paintSage : &plate);
        for (int i = 0; i < 12; ++i) {
            const float across = 77.0f + 70.0f * (float)(i % 4) / 3.0f;
            const float up = 34.0f + 60.0f * (float)(i % 4) / 3.0f;
            if (i < 4) wall_stud(f, across, 34, 1.6f, 3, &s_paintSteel);
            else if (i < 8) wall_stud(f, across, 94, 1.6f, 3, &s_paintSteel);
            else if (i % 4 && i % 4 < 3) {
                wall_stud(f, 77, up, 1.6f, 3, &s_paintSteel);
                wall_stud(f, 147, up, 1.6f, 3, &s_paintSteel);
            }
        }
        break;
    }
    case 99: case 100: {
        /* Light behind eight small panes in a wooden frame. */
        Dm2Paint glow = { {0.70f, 0.36f, 0.02f}, 2 };
        Dm2Paint core = { {1.60f, 1.35f, 0.22f}, 2 };
        const Dm2Paint frame_wood = s_dm2gl.sixteen ? (Dm2Paint){ {0.33f, 0.075f, 0.016f}, 4 }
                                                    : (Dm2Paint){ {0.36f, 0.17f, 0.04f}, 4 };
        /* The Original leaves it dark in the distance. */
        const float dim = fminf(1.0f, fmaxf(0.06f, 2.75f - 0.80f * hypotf(f->x, f->z)));
        for (int k = 0; k < 3; ++k) {
            glow.color[k] *= dim;
            core.color[k] *= dim;
        }
        if (s_dm2gl.sixteen) {
            /* A closed shutter with light between its bars. */
            wall_box(f, 103, 27, 118, 44, 5, &glow);
            for (int i = 0; i < 4; ++i) {
                wall_box(f, 102 + 4.3f * (float)i, 26, 105 + 4.3f * (float)i, 45, 6, &frame_wood);
                wall_box(f, 101.5f, 25.6f + 5.4f * (float)i, 119, 28.4f + 5.4f * (float)i, 7, &frame_wood);
            }
            break;
        }
        /* It stands out like a lantern, so its sides shine along the wall. */
        wall_box(f, 103, 27, 118, 44, 6, &glow);
        for (int i = 0; i < 4; ++i) {
            const float y = 29.1f + 4.25f * (float)i, rung = 27.0f + 4.25f * (float)i;
            for (int k = 0; k < 2; ++k) {
                const float x = k ? 118.0f : 103.0f, pane = k ? 114.2f : 106.8f;
                wall_box(f, pane - 2.3f, y - 1.0f, pane + 2.3f, y + 1.0f, 6.3f, &core);
                wall_bar(f, x, y, 1.8f, x, y, 4.6f, 0.9f, 0.9f, 3, &core);
                wall_bar(f, x, rung, 0, x, rung, 6.2f, 0.65f, 0.65f, 4, &frame_wood);
            }
            wall_bar(f, 103, rung, 6.2f, 118, rung, 6.2f, 0.65f, 0.65f, 4, &frame_wood);
        }
        wall_bar(f, 103, 27, 6.2f, 103, 44, 6.2f, 0.9f, 0.9f, 4, &frame_wood);
        wall_bar(f, 110.5f, 27, 6.4f, 110.5f, 44, 6.4f, 0.8f, 0.8f, 4, &frame_wood);
        wall_bar(f, 118, 27, 6.2f, 118, 44, 6.2f, 0.9f, 0.9f, 4, &frame_wood);
        wall_box(f, 101.5f, 25, 119.5f, 27.4f, 7.5f, &frame_wood);
        wall_box(f, 101.5f, 43.6f, 119.5f, 46, 7.5f, &frame_wood);
        break;
    }
    case 9:
        if (f->state) {
            /* The stone beside it has slid away from a tall niche. */
            wall_window(f, 145, 18, 177, 124, 4, 7, 2, &s_paintCarved);
            wall_box(f, 149, 22, 173, 120, 2.6f, &(const Dm2Paint){ {0.50f, 0.53f, 0.46f}, 0 });
        }
        if (!f->figure) wall_knight(f);
        else wall_ball(f, 112, 56, 11.0f, 2.0f, 2.0f, 1.4f, &(const Dm2Paint){ {0.05f, 0.10f, 1.3f}, 1 });
        break;
    case 30: case 112: case 117: case 123: case 124:
        wall_obelisk(f);
        break;
    case 37:
        wall_banner(f);
        break;
    case 76: case 77: case 131: case 132:
        wall_machine(f);
        break;
    case 91:
        wall_terminal(f);
        break;
    case 39:
        wall_pump(f);
        break;
    case 54:
        wall_drum(f);
        break;
    case 65: case 85:
        wall_ledges(f);
        break;
    case 69: case 70: case 119: case 120: case 126:
        wall_plant(f);
        break;
    case 81:
        wall_mill(f);
        break;
    case 82:
        wall_spikes(f);
        break;
    case 94:
        if (!f->figure) wall_miner(f);
        break;
    case 115:
        wall_crystals(f);
        break;
    case 128:
        wall_web(f);
        break;
    case 113:
        if (!f->figure) wall_skull(f);
        for (int i = 0; f->state && i < 2; ++i)
            /* Something looks out of it. */
            wall_ball(f, i ? 115.2f : 107.0f, 54, f->figure ? 11.5f : 13.4f, 1.9f, 1.6f, 1.6f, &(const Dm2Paint){ {1.9f, 1.35f, 0.08f}, 2 });
        break;
    case 129:
        wall_gargoyle(f);
        break;
    case 28:
        wall_small_thing(f);
        wall_plug(frame, f);
        break;
    default:
        wall_small_thing(f);
        break;
    }
    /* What stands in a hole gets the light that arrives at the wall. */
    {
        float along[3], out[3];
        wall_axes(f, along, out);
        for (int i = first; i < s_dm2gl.count; ++i) {
            float *flat = s_dm2gl.vertices[i].flat;
            const float depth = (flat[0] - f->x) * out[0] + (flat[2] - f->z) * out[2];
            if (depth < 0.02f)
                for (int k = 0; k < 3; ++k) flat[k] += out[k] * (0.02f - depth);
        }
    }
}
