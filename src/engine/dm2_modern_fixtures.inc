/* Part of dm2_modern_gl.c: DM2's still "creatures" that are furniture. Each
 * one is built from a few turned or displaced surfaces. Sizes are measured in
 * the picture one square ahead, where a square is FOCAL / (1 + EYE) = 125
 * pixels wide. */

typedef void (*Dm2Shape)(const void *shape, float a, float b, float out[3]);

static const Dm2Paint s_paintStone = { {0.98f, 1.02f, 0.88f}, 0 };
static const Dm2Paint s_paintRock = { {1.55f, 0.76f, 0.30f}, 0 };
/* choose_paints changes some of these. */
static Dm2Paint s_paintOak = { {0.68f, 0.36f, 0.13f}, 0 };
static const Dm2Paint s_paintPlank = { {0.92f, 0.54f, 0.19f}, 0 };
static const Dm2Paint s_paintBark = { {0.95f, 0.72f, 0.46f}, 0 };
static const Dm2Paint s_paintIron = { {0.34f, 0.34f, 0.36f}, 1 };
static Dm2Paint s_paintBronze = { {2.0f, 1.05f, 0.36f}, 1 };
static const Dm2Paint s_paintWater = { {0.06f, 0.26f, 1.20f}, 3 };
static const Dm2Paint s_paintBlood = { {0.55f, 0.02f, 0.02f}, 1 };

/* A sheet over a and b from 0 to 1. The normal points away from `inside`.
 * size is the sheet's extent in squares, for the grain of the stone. */
static void add_patch(Dm2Shape shape, const void *arg, int across, int up, int kind,
                      const float inside[3], const float size[2], const Dm2Paint *paint,
                      float foot)
{
    static const int corner[6][2] = { {0,0}, {1,0}, {1,1}, {0,0}, {1,1}, {0,1} };
    const float step = 0.004f;
    Dm2Vertex *out = more_vertices(6 * across * up);
    Dm2Vertex *grid;
    if (!out) return;
    grid = malloc((size_t)((across + 1) * (up + 1)) * sizeof(*grid));
    if (!grid) { s_dm2gl.failed = 1; return; }
    for (int j = 0; j <= up; ++j)
        for (int i = 0; i <= across; ++i) {
            const float a = (float)i / (float)across, b = (float)j / (float)up;
            const float da = i < across ? step : -step, db = j < up ? step : -step;
            Dm2Vertex *v = &grid[j * (across + 1) + i];
            float more[3], away = 0;
            memset(v, 0, sizeof(*v));
            shape(arg, a, b, v->at);
            memcpy(v->flat, v->at, sizeof(v->flat));
            shape(arg, a + da, b, more);
            for (int k = 0; k < 3; ++k) v->across[k] = (more[k] - v->at[k]) / da;
            shape(arg, a, b + db, more);
            for (int k = 0; k < 3; ++k) v->along[k] = (more[k] - v->at[k]) / db;
            cross3(v->across, v->along, v->normal);
            normalize3(v->normal);
            normalize3(v->across);
            normalize3(v->along);
            for (int k = 0; inside && k < 3; ++k) away += v->normal[k] * (v->at[k] - inside[k]);
            if (away < 0) for (int k = 0; k < 3; ++k) v->normal[k] = -v->normal[k];
            v->uv[0] = a * size[0] / (kind == 4 ? 1.0f : 1.5f);
            v->uv[1] = b * size[1] / (kind == 4 ? 1.0f : 1.5f);
            v->local[0] = 0.5f;
            v->local[1] = b;
            v->corners[2] = foot;
            v->kind = (float)kind;
            for (int k = 0; paint && k < 3; ++k)
                v->paint[k] = (uint8_t)(255.0f * fminf(1.0f, 0.5f * paint->color[k]));
            v->paint[3] = !paint ? 0 : paint->metal == 2 ? 64 : paint->metal == 3 ? 96 :
                paint->metal == 4 ? 112 : paint->metal == 5 ? 144 : paint->metal ? 255 : 128;
        }
    for (int j = 0; j < up; ++j)
        for (int i = 0; i < across; ++i)
            for (int k = 0; k < 6; ++k)
                *out++ = grid[(j + corner[k][1]) * (across + 1) + i + corner[k][0]];
    free(grid);
}

/* One band of a turned body, from (r0, y0) to (r1, y1). Rock is uneven by
 * its place in the map, so it looks the same from every side. */
typedef struct Dm2Band {
    const Dm2Frame *frame;
    float x, z, r0, y0, r1, y1, rough, from, to;
} Dm2Band;

static void band_point(const void *shape, float a, float b, float out[3])
{
    const Dm2Band *s = shape;
    const float turn = 6.2831853f * (s->from + (s->to - s->from) * a);
    /* Angles belong to the map as well. */
    const float mx = cosf(turn), my = sinf(turn);
    float r = s->r0 + (s->r1 - s->r0) * b;
    const float y = s->y0 + (s->y1 - s->y0) * b;
    if (s->rough > 0) {
        const Dm2Frame *f = s->frame;
        const float at[3] = { f->x + s->x * f->right[0] + s->z * f->ahead[0] + mx * r, y,
                              f->y + s->x * f->right[1] + s->z * f->ahead[1] + my * r };
        r *= 1.0f + s->rough * (noise3(at, 5.0f, 5.0f, 91) + 0.45f * noise3(at, 13.0f, 13.0f, 92));
    }
    out[0] = s->x + r * (mx * s->frame->right[0] + my * s->frame->right[1]);
    out[1] = y;
    out[2] = s->z + r * (mx * s->frame->ahead[0] + my * s->frame->ahead[1]);
}

/* profile holds pairs of radius and height above the floor. */
static void add_turned(const Dm2Frame *frame, float x, float z, float base,
                       const float (*profile)[2], int count, int sides, int kind,
                       const Dm2Paint *paint, float rough)
{
    float wide = 0, done = 0;
    for (int i = 0; i < count; ++i) wide = fmaxf(wide, profile[i][0]);
    for (int i = 0; i + 1 < count; ++i) {
        const int first = s_dm2gl.count;
        const Dm2Band band = { frame, x, z, profile[i][0], base + profile[i][1],
            profile[i + 1][0], base + profile[i + 1][1], rough, 0, 1 };
        const float rise = band.y1 - band.y0;
        const float inside[3] = { x, 0.5f * (band.y0 + band.y1) - 2.0f * (band.r0 - band.r1), z };
        const float length = sqrtf(rise * rise + (band.r1 - band.r0) * (band.r1 - band.r0));
        const int steps = 1 + (int)(length / (rough > 0 ? 0.025f : 0.12f));
        add_patch(band_point, &band, sides, steps, kind, inside,
                  (float[2]){ 6.2831853f * wide, length }, paint, i ? 0.0f : 0.8f);
        /* The grain runs on from band to band. */
        for (int n = first; n < s_dm2gl.count; ++n)
            s_dm2gl.vertices[n].uv[1] += done / (kind == 4 ? 1.0f : 1.5f);
        done += length;
    }
}

/* A flat or curved bar between two points, with its own cross-section. */
typedef struct Dm2Bar { float from[3], to[3], side[3], up[3], r0, r1; } Dm2Bar;

static void bar_point(const void *shape, float a, float b, float out[3])
{
    const Dm2Bar *s = shape;
    const float turn = 6.2831853f * b, r = s->r0 + (s->r1 - s->r0) * a;
    for (int k = 0; k < 3; ++k)
        out[k] = s->from[k] + (s->to[k] - s->from[k]) * a +
            r * (cosf(turn) * s->side[k] + sinf(turn) * s->up[k]);
}

static void add_bar(const float from[3], const float to[3], float r0, float r1, int kind,
                    const Dm2Paint *paint)
{
    Dm2Bar bar = { .r0 = r0, .r1 = r1 };
    float along[3], length = 0, middle[3];
    const float pole[3] = { 0.12f, 0.98f, 0.05f };
    for (int k = 0; k < 3; ++k) {
        bar.from[k] = from[k];
        bar.to[k] = to[k];
        along[k] = to[k] - from[k];
        length += along[k] * along[k];
        middle[k] = 0.5f * (from[k] + to[k]);
    }
    cross3(along, fabsf(along[1]) > 0.8f * sqrtf(length) ? (float[3]){ 1, 0, 0.1f } : pole,
           bar.side);
    normalize3(bar.side);
    cross3(bar.side, along, bar.up);
    normalize3(bar.up);
    add_patch(bar_point, &bar, 4, 10, kind, middle,
              (float[2]){ sqrtf(length), 6.2831853f * fmaxf(r0, r1) }, paint, 0);
}

/* A thin stick with three sides, for brush. */
static void add_twig(const float from[3], const float to[3], float r0, float r1, const Dm2Paint *paint)
{
    Dm2Bar bar = { .r0 = r0, .r1 = r1 };
    float along[3], middle[3];
    for (int k = 0; k < 3; ++k) {
        bar.from[k] = from[k];
        bar.to[k] = to[k];
        along[k] = to[k] - from[k];
        middle[k] = 0.5f * (from[k] + to[k]);
    }
    cross3(along, (float[3]){ 0.12f, 0.98f, 0.05f }, bar.side);
    normalize3(bar.side);
    cross3(bar.side, along, bar.up);
    normalize3(bar.up);
    add_patch(bar_point, &bar, 1, 3, 0, middle, (float[2]){ 0.1f, 6.2831853f * r0 }, paint, 0);
}

/* A piece of a tube whose rings meet those of the next piece. */
typedef struct Dm2Ring { float at[3], side[3], up[3], r; } Dm2Ring;

static void vine_point(const void *shape, float a, float b, float out[3])
{
    const Dm2Ring *s = shape;
    const float turn = 6.2831853f * b;
    float ring[2][3];
    for (int n = 0; n < 2; ++n)
        for (int k = 0; k < 3; ++k)
            ring[n][k] = s[n].at[k] + s[n].r * (cosf(turn) * s[n].side[k] + sinf(turn) * s[n].up[k]);
    for (int k = 0; k < 3; ++k) out[k] = ring[0][k] + (ring[1][k] - ring[0][k]) * a;
}

/* A bent branch through its knots: place and radius. */
static void add_branch(const float (*knots)[4], int count, int fine, int sides, const Dm2Paint *paint)
{
    Dm2Ring ring[2];
    float side[3] = { 0, 0, 0 };
    for (int n = 0; n <= (count - 1) * fine; ++n) {
        const int i = n / fine < count - 1 ? n / fine : count - 2;
        const float t = (float)(n - i * fine) / (float)fine;
        const float *p[4] = { knots[i ? i - 1 : 0], knots[i], knots[i + 1], knots[i + 2 < count ? i + 2 : count - 1] };
        float way[3], middle[3], length = 0, across = 0;
        for (int k = 0; k < 4; ++k) {
            /* Catmull-Rom and its slope. */
            const float c1 = 0.5f * (p[2][k] - p[0][k]), c2 = p[0][k] - 2.5f * p[1][k] + 2 * p[2][k] - 0.5f * p[3][k];
            const float c3 = 1.5f * (p[1][k] - p[2][k]) + 0.5f * (p[3][k] - p[0][k]);
            const float value = p[1][k] + t * (c1 + t * (c2 + t * c3));
            if (k == 3) { ring[1].r = value; break; }
            ring[1].at[k] = value;
            way[k] = c1 + t * (2 * c2 + 3 * t * c3);
        }
        normalize3(way);
        if (!n) cross3(way, (float[3]){ 0.48f, 0.36f, 0.80f }, side);
        for (int k = 0; k < 3; ++k) across += side[k] * way[k];
        for (int k = 0; k < 3; ++k) side[k] -= across * way[k];
        normalize3(side);
        memcpy(ring[1].side, side, sizeof(side));
        cross3(side, way, ring[1].up);
        if (n) {
            for (int k = 0; k < 3; ++k) {
                const float d = ring[1].at[k] - ring[0].at[k];
                length += d * d;
                middle[k] = 0.5f * (ring[0].at[k] + ring[1].at[k]);
            }
            add_patch(vine_point, ring, 1, sides, 3, middle,
                      (float[2]){ 0.5f * sqrtf(length), 6.2831853f * ring[0].r }, paint, 0);
        }
        ring[0] = ring[1];
    }
}

/* A point beside a fixture, turned with the map. */
static void beside(const Dm2Frame *frame, float x, float z, float mx, float my, float y,
                   float out[3])
{
    out[0] = x + mx * frame->right[0] + my * frame->right[1];
    out[1] = y;
    out[2] = z + mx * frame->ahead[0] + my * frame->ahead[1];
}

/* A slab with an outline: straight sides and a round head. */
typedef struct Dm2Slab {
    const Dm2Frame *frame;
    float x, z, base, half, tall, thick, cos_, sin_;
    int face; /* 0 front, 1 back, 2 rim */
} Dm2Slab;

static void slab_point(const void *shape, float a, float b, float out[3])
{
    const Dm2Slab *s = shape;
    float across, y, depth;
    if (s->face < 2) {
        const float head = sqrtf(fmaxf(0.0f, 1.0f - powf(fabsf(2 * a - 1), 2.6f)));
        across = (2 * a - 1) * s->half;
        y = b * (s->tall - 0.55f * s->half + 0.55f * s->half * head);
        depth = (s->face ? 0.5f : -0.5f) * s->thick;
    } else {
        /* Up one side, over the head and down the other. */
        const float t = 2 * a - 1;
        const float head = sqrtf(fmaxf(0.0f, 1.0f - powf(fabsf(t) / 0.6f, 2.6f)));
        across = s->half * fmaxf(-1.0f, fminf(1.0f, t / 0.6f));
        y = fabsf(t) < 0.6f ? s->tall - 0.55f * s->half + 0.55f * s->half * head
            : (s->tall - 0.55f * s->half) * (1 - fabsf(t)) / 0.4f;
        depth = (b - 0.5f) * s->thick;
    }
    beside(s->frame, s->x, s->z, across * s->cos_ - depth * s->sin_,
           across * s->sin_ + depth * s->cos_, s->base + y, out);
}

static void add_slab(const Dm2Frame *frame, float x, float z, float half, float tall,
                     float thick, int way, const Dm2Paint *paint)
{
    static const float turn[4][2] = { {1, 0}, {0, 1}, {-1, 0}, {0, -1} };
    Dm2Slab slab = { frame, x, z, -DM2_SCENE_GROUND, half, tall, thick,
                     turn[way & 3][0], turn[way & 3][1], 0 };
    const float inside[3] = { x, slab.base + 0.4f * tall, z };
    for (slab.face = 0; slab.face < 3; ++slab.face)
        add_patch(slab_point, &slab, 20, slab.face < 2 ? 4 : 1, 3, inside,
                  slab.face < 2 ? (float[2]){ 2 * half, tall }
                                : (float[2]){ 2 * tall, thick }, paint, slab.face < 2 ? 1.0f : 0);
}

/* 59 and 60 stand on four feet with petals. The others have a fluted post on a star. */
static void add_table(const Dm2Frame *frame, float x, float z, int lion)
{
    static const float leg[][2] = { {0.045f, 0.045f}, {0.068f, 0.065f}, {0.070f, 0.10f}, {0.058f, 0.12f},
        {0.072f, 0.14f}, {0.070f, 0.20f}, {0.082f, 0.235f}, {0.100f, 0.25f}, {0.105f, 0.275f}, {0.13f, 0.29f},
        {0.20f, 0.305f} };
    static const float rim[][2] = { {0.30f, 0.300f}, {0.47f, 0.305f}, {0.494f, 0.311f}, {0.498f, 0.348f},
        {0.488f, 0.356f} };
    /* The editions with sixteen colors have red wood. */
    const float red[3] = { s_dm2gl.sixteen ? 0.95f : 1, s_dm2gl.sixteen ? 0.42f : 1, s_dm2gl.sixteen ? 0.32f : 1 };
    const Dm2Paint foot = { {0.58f * red[0], 0.34f * red[1], 0.12f * red[2]}, 0 };
    const Dm2Paint edge = { {0.36f * red[0], 0.21f * red[1], 0.08f * red[2]}, 0 };
    const Dm2Paint plank = { {0.92f * red[0], 0.54f * red[1], 0.19f * red[2]}, 0 };
    enum { PLANKS = 9 };
    const float base = -DM2_SCENE_GROUND;
    if (lion) add_turned(frame, x, z, base, leg, SDL_arraysize(leg), 24, 4, &foot, 0);
    add_turned(frame, x, z, base, rim, SDL_arraysize(rim), 48, 4, &edge, 0);
    for (int i = 0; i < 12 && !lion; ++i) {
        const Dm2Paint dark = { {0.26f * red[0], 0.17f * red[1], 0.10f * red[2]}, 0 };
        const float a = 0.5236f * (float)i, cx = cosf(a), cy = sinf(a), reach = i & 1 ? 0.20f : 0.235f;
        float from[3], to[3];
        beside(frame, x, z, 0.055f * cx, 0.055f * cy, base + 0.06f, from);
        beside(frame, x, z, 0.100f * cx, 0.100f * cy, base + 0.31f, to);
        add_bar(from, to, 0.021f, 0.034f, 4, &dark);
        beside(frame, x, z, 0.03f * cx, 0.03f * cy, base + 0.075f, from);
        beside(frame, x, z, 0.62f * reach * cx, 0.62f * reach * cy, base + 0.050f, to);
        add_bar(from, to, 0.030f, 0.034f, 4, &plank);
        memcpy(from, to, sizeof(from));
        beside(frame, x, z, reach * cx, reach * cy, base + 0.010f, to);
        add_bar(from, to, 0.034f, 0.008f, 4, &plank);
    }
    for (int i = 0; i < 4 && lion; ++i) {
        /* Four short legs in a cross. Each ends in three thick petals behind a
         * band of steel. The posts of the editions with sixteen colors have a
         * blue stone over each leg. */
        static const Dm2Paint steel = { {0.72f, 0.74f, 0.72f}, 1 }, blue = { {0.01f, 0.03f, 1.5f}, 1 };
        static const float petal[5][3] = { {0.120f, 0.064f, 0.022f}, {0.155f, 0.066f, 0.044f}, {0.195f, 0.054f, 0.043f},
            {0.230f, 0.034f, 0.027f}, {0.252f, 0.014f, 0.006f} };
        const float a = 1.5707963f * (float)i, cx = cosf(a), cy = sinf(a);
        float from[3], to[3];
        beside(frame, x, z, 0.03f * cx, 0.03f * cy, base + 0.155f, from);
        beside(frame, x, z, 0.095f * cx, 0.095f * cy, base + 0.100f, to);
        add_bar(from, to, 0.030f, 0.036f, 4, &foot);
        memcpy(from, to, sizeof(from));
        beside(frame, x, z, 0.145f * cx, 0.145f * cy, base + 0.060f, to);
        add_bar(from, to, 0.036f, 0.046f, 4, &foot);
        beside(frame, x, z, 0.120f * cx, 0.120f * cy, base + 0.066f, from);
        beside(frame, x, z, 0.136f * cx, 0.136f * cy, base + 0.064f, to);
        add_bar(from, to, 0.057f, 0.057f, 3, &steel);
        add_bar(to, from, 0.057f, 0.030f, 3, &steel);
        add_bar(from, to, 0.057f, 0.040f, 3, &steel);
        for (int k = -1; k <= 1; ++k)
            for (int n = 0; n < 4; ++n) {
                const float turn = a + 0.52f * (float)k * (float)n / 4, next = a + 0.52f * (float)k * (float)(n + 1) / 4;
                const float *u = petal[n], *v = petal[n + 1], less = k ? 0.84f : 1.0f;
                beside(frame, x, z, u[0] * cosf(turn), u[0] * sinf(turn), base + u[1] * less, from);
                beside(frame, x, z, v[0] * cosf(next), v[0] * sinf(next), base + v[1] * less, to);
                add_bar(from, to, u[2] * less, v[2] * less, 4, k ? &foot : &edge);
            }
        if (!s_dm2gl.sixteen) continue;
        beside(frame, x, z, 0.060f * cx, 0.060f * cy, base + 0.215f, from);
        beside(frame, x, z, 0.094f * cx, 0.094f * cy, base + 0.213f, to);
        add_bar(from, to, 0.038f, 0.034f, 4, &edge);
        memcpy(from, to, sizeof(from));
        beside(frame, x, z, 0.090f * cx, 0.090f * cy, base + 0.213f, to);
        add_bar(from, to, 0.034f, 0.020f, 4, &edge);
        beside(frame, x, z, 0.104f * cx, 0.104f * cy, base + 0.213f, to);
        add_bar(from, to, 0.025f, 0.018f, 3, &blue);
        memcpy(from, to, sizeof(from));
        beside(frame, x, z, 0.109f * cx, 0.109f * cy, base + 0.213f, to);
        add_bar(from, to, 0.018f, 0.0f, 3, &blue);
    }
    /* The boards run along one axis of the map. */
    for (int i = 0; i < PLANKS; ++i) {
        enum { CUTS = 6 };
        const float r = 0.489f, gap = 0.0055f;
        const float lo = -r + 2 * r * (float)i / PLANKS + gap;
        const float hi = -r + 2 * r * (float)(i + 1) / PLANKS - gap;
        const float tone = 0.55f + 0.60f * hash3(i, 3, 7, 95);
        Dm2Paint paint = plank;
        for (int k = 0; k < 3; ++k) paint.color[k] *= tone;
        for (int c = 0; c < CUTS; ++c) {
            static const int spot[6][2] = { {0,0}, {1,0}, {1,1}, {0,0}, {1,1}, {0,1} };
            Dm2Vertex *v = more_vertices(6);
            if (!v) return;
            for (int k = 0; k < 6; ++k, ++v) {
                const float across = lo + (hi - lo) * (float)(c + spot[k][1]) / CUTS;
                const float reach = sqrtf(fmaxf(0, r * r - across * across));
                const float along = spot[k][0] ? reach : -reach;
                memset(v, 0, sizeof(*v));
                beside(frame, x, z, along, across, base + 0.358f, v->at);
                memcpy(v->flat, v->at, sizeof(v->flat));
                v->normal[1] = 1;
                v->across[0] = frame->right[0]; v->across[2] = frame->ahead[0];
                v->along[0] = frame->right[1]; v->along[2] = frame->ahead[1];
                v->uv[0] = along + 2.3f * hash3(i, 5, 1, 96);
                v->uv[1] = across + hash3(i, 5, 2, 97);
                v->local[0] = v->local[1] = 0.5f;
                v->kind = 4;
                for (int n = 0; n < 3; ++n)
                    v->paint[n] = (uint8_t)(255.0f * fminf(1.0f, 0.5f * paint.color[n]));
                v->paint[3] = 128;
            }
        }
    }
}

static void add_barrel(const Dm2Frame *frame, float x, float z)
{
    enum { STAVES = 14, RINGS = 12 };
    const float base = -DM2_SCENE_GROUND, tall = 0.60f;
    const float inside[3] = { x, base + 0.5f * tall, z };
    for (int i = 0; i < STAVES; ++i) {
        const float tone = 0.80f + 0.4f * hash3(i, 9, 2, 98);
        Dm2Paint paint = s_paintOak;
        for (int k = 0; k < 3; ++k) paint.color[k] *= tone * 0.82f;
        for (int ring = 0; ring < RINGS; ++ring) {
            const float t0 = (float)ring / RINGS, t1 = (float)(ring + 1) / RINGS;
            const Dm2Band band = { frame, x, z,
                0.258f + 0.26f * t0 * (1 - t0), base + tall * t0,
                0.258f + 0.26f * t1 * (1 - t1), base + tall * t1, 0,
                ((float)i + 0.02f) / STAVES, ((float)i + 0.98f) / STAVES };
            const int first = s_dm2gl.count;
            add_patch(band_point, &band, 2, 1, 4, inside, (float[2]){ 0.12f, 0.05f },
                      &paint, ring ? 0.0f : 0.8f);
            /* The grain runs up the stave. */
            for (int n = first; n < s_dm2gl.count; ++n) {
                Dm2Vertex *v = &s_dm2gl.vertices[n];
                const float a = v->uv[0];
                float swap[3];
                v->uv[0] = v->at[1] + 3.1f * hash3(i, 9, 4, 99);
                v->uv[1] = a + hash3(i, 9, 5, 99);
                memcpy(swap, v->across, sizeof(swap));
                memcpy(v->across, v->along, sizeof(swap));
                memcpy(v->along, swap, sizeof(swap));
            }
        }
    }
    for (int i = 0; i < 4; ++i) {
        static const float heights[4] = { 0.002f, 0.165f, 0.385f, 0.556f };
        const float y = heights[i], t = y / tall, s = (y + 0.045f) / tall;
        const float r = 0.265f + 0.26f * t * (1 - t), q = 0.265f + 0.26f * s * (1 - s);
        const float hoop[4][2] = { {r - 0.012f, y}, {r, y}, {q, y + 0.045f},
                                   {q - 0.012f, y + 0.045f} };
        add_turned(frame, x, z, base, hoop, 4, 32, 3, &s_paintIron, 0);
    }
    {
        static const float head[][2] = { {0.258f, 0.60f}, {0.238f, 0.60f}, {0.232f, 0.575f},
                                         {0.0f, 0.575f} };
        add_turned(frame, x, z, base, head, SDL_arraysize(head), 28, 4, &s_paintOak, 0);
    }
}

static void add_bowl_of_fire(const Dm2Frame *frame, float x, float z)
{
    static const Dm2Paint dark = { {0.95f, 0.52f, 0.15f}, 1 };
    static const Dm2Paint inner = { {0.55f, 0.29f, 0.09f}, 3 };
    static const float foot[][2] = { {0.180f, 0}, {0.185f, 0.012f}, {0.175f, 0.020f}, {0.11f, 0.038f},
        {0.060f, 0.058f}, {0.042f, 0.085f} };
    static const float cup[][2] = { {0.030f, 0.255f}, {0.055f, 0.275f}, {0.095f, 0.320f}, {0.145f, 0.385f},
        {0.178f, 0.450f}, {0.188f, 0.490f} };
    static const float lip[][2] = { {0.188f, 0.487f}, {0.198f, 0.494f}, {0.196f, 0.506f}, {0.178f, 0.506f},
        {0.165f, 0.475f}, {0.0f, 0.45f} };
    static const float loop[7][2] = { {0.030f, 0.245f}, {0.085f, 0.270f}, {0.150f, 0.325f}, {0.205f, 0.400f},
        {0.232f, 0.455f}, {0.228f, 0.490f}, {0.192f, 0.500f} };
    const float base = -DM2_SCENE_GROUND;
    add_turned(frame, x, z, base, foot, SDL_arraysize(foot), 30, 3, &dark, 0);
    /* The stem is a pile of rings. */
    for (int i = 0; i < 8; ++i) {
        const float y = 0.083f + 0.022f * (float)i, r = i == 0 || i == 7 ? 0.040f : 0.030f;
        const float ring[4][2] = { {r - 0.008f, y}, {r, y + 0.006f}, {r, y + 0.015f}, {r - 0.008f, y + 0.022f} };
        add_turned(frame, x, z, base, ring, 4, 18, 3, &dark, 0);
    }
    add_turned(frame, x, z, base, cup, SDL_arraysize(cup), 30, 3, &inner, 0);
    add_turned(frame, x, z, base, lip, SDL_arraysize(lip), 30, 3, &dark, 0);
    for (int i = 0; i < 6; ++i) {
        const float a = 0.5236f + 1.0472f * (float)i, mx = cosf(a), my = sinf(a);
        for (int k = 0; k < 6; ++k) {
            float from[3], to[3];
            beside(frame, x, z, loop[k][0] * mx, loop[k][0] * my, base + loop[k][1], from);
            beside(frame, x, z, loop[k + 1][0] * mx, loop[k + 1][0] * my, base + loop[k + 1][1], to);
            add_bar(from, to, 0.0115f, 0.0115f, 3, &dark);
        }
        /* A band lies on the cup between the loops. */
        for (int k = 1; k < 5; ++k) {
            const float turn = a + 0.5236f;
            float from[3], to[3];
            beside(frame, x, z, cup[k][0] * cosf(turn), cup[k][0] * sinf(turn), base + cup[k][1], from);
            beside(frame, x, z, cup[k + 1][0] * cosf(turn), cup[k + 1][0] * sinf(turn), base + cup[k + 1][1], to);
            add_bar(from, to, 0.008f, 0.008f, 3, &dark);
        }
    }
}

/* A flat face between four corners. */
static void quad_point(const void *shape, float a, float b, float out[3])
{
    const float (*at)[3] = shape;
    for (int k = 0; k < 3; ++k)
        out[k] = (1 - b) * (at[0][k] + a * (at[1][k] - at[0][k])) + b * (at[3][k] + a * (at[2][k] - at[3][k]));
}

/* A flat triangle with its own straight normal, for crystals and splinters. */
static void add_facet(const float a[3], const float b[3], const float c[3], const float inside[3],
                      const Dm2Paint *paint)
{
    Dm2Vertex *v = more_vertices(3);
    const float *at[3] = { a, b, c };
    float side[3], other[3], up[3], normal[3], away = 0;
    if (!v) return;
    for (int k = 0; k < 3; ++k) { side[k] = b[k] - a[k]; other[k] = c[k] - a[k]; }
    cross3(side, other, normal);
    normalize3(normal);
    normalize3(side);
    for (int k = 0; k < 3; ++k) away += normal[k] * (a[k] - inside[k]);
    if (away < 0) for (int k = 0; k < 3; ++k) normal[k] = -normal[k];
    cross3(normal, side, up);
    for (int i = 0; i < 3; ++i, ++v) {
        memset(v, 0, sizeof(*v));
        memcpy(v->at, at[i], sizeof(v->at));
        memcpy(v->flat, v->at, sizeof(v->flat));
        memcpy(v->normal, normal, sizeof(v->normal));
        memcpy(v->across, side, sizeof(v->across));
        memcpy(v->along, up, sizeof(v->along));
        for (int k = 0; k < 3; ++k) {
            v->uv[0] += (at[i][k] - a[k]) * side[k] / 1.5f;
            v->uv[1] += (at[i][k] - a[k]) * up[k] / 1.5f;
            v->paint[k] = (uint8_t)(255.0f * fminf(1.0f, 0.5f * paint->color[k]));
        }
        v->uv[0] += a[0];
        v->uv[1] += a[1];
        v->local[0] = v->local[1] = 0.5f;
        v->kind = 3;
        v->paint[3] = paint->metal == 2 ? 64 : paint->metal == 3 ? 96 : paint->metal ? 255 : 128;
    }
}

/* A flat-topped block, `behind` the middle of its square as it faces way.
 * size is half its length, its foot, half its depth and how tall it is. */
static void add_plinth(const Dm2Frame *frame, float x, float z, float behind, const float size[4],
                       int way, const Dm2Paint *paint)
{
    static const float turn[4][2] = { {1, 0}, {0, 1}, {-1, 0}, {0, -1} };
    static const float round[4][2] = { {-1, -1}, {1, -1}, {1, 1}, {-1, 1} };
    const float *t = turn[way & 3];
    float at[2][4][3], inside[3];
    for (int k = 0; k < 4; ++k)
        for (int up = 0; up < 2; ++up) {
            const float a = round[k][0] * (size[0] - 0.012f * (float)up);
            const float b = behind + round[k][1] * (size[2] - 0.012f * (float)up);
            beside(frame, x, z, a * t[0] - b * t[1], a * t[1] + b * t[0],
                   -DM2_SCENE_GROUND + size[1] + (up ? size[3] : 0), at[up][k]);
        }
    for (int k = 0; k < 3; ++k) inside[k] = 0.5f * (at[0][0][k] + at[1][2][k]);
    for (int k = 0; k < 5; ++k) {
        float face[4][3];
        const int n = (k + 1) & 3;
        for (int i = 0; i < 4; ++i)
            memcpy(face[i], k == 4 ? at[1][i] : at[i > 1][i == 0 || i == 3 ? k : n], sizeof(face[i]));
        add_patch(quad_point, face, 6, 2, 3, inside,
                  (float[2]){ 2 * size[k == 1 || k == 3 ? 2 : 0], k == 4 ? 2 * size[2] : size[3] }, paint, 0);
    }
}

/* The leaves of one twig: a ball of cards around `end`. */
static void add_leaf_ball(const Dm2Frame *frame, int mx, int my, int id, const float end[3],
                          float ball, int leaves, float grow)
{
    for (int n = 0; n < leaves; ++n) {
        const int seed = id * 997 + n;
        const float a = 6.2831853f * hash3(mx, my, seed, 111);
        const float c = 2 * hash3(mx, my, seed, 112) - 1, r = sqrtf(1 - c * c);
        const float spread = cbrtf(hash3(mx, my, seed, 113));
        const float size = (0.013f + 0.012f * hash3(mx, my, seed, 114)) * grow;
        float way[3], at[3], u[3], v[3], normal[3];
        beside(frame, 0, 0, r * cosf(a), r * sinf(a), c, way);
        for (int k = 0; k < 3; ++k) {
            at[k] = end[k] + ball * spread * way[k] * (k == 1 ? 0.75f : 1.0f);
            normal[k] = way[k] + (k == 1 ? 0.5f : 0.0f) +
                0.9f * (hash3(mx, my, seed, 115 + k) - 0.5f);
            v[k] = hash3(mx, my, seed, 118 + k) - 0.5f - (k == 1 ? 0.5f : 0.0f);
        }
        normalize3(normal);
        cross3(normal, v, u);
        normalize3(u);
        cross3(u, normal, v);
        for (int k = 0; k < 3; ++k) { u[k] *= 0.62f * size; v[k] *= 2.0f * size; }
        add_card(at, u, v, normal, hash3(mx, my, seed, 121),
                 (0.30f + 0.70f * spread) * (0.72f + 0.28f * c), 5);
    }
}

/* Its leaves are lighter than a hedge, and a dull green in the mist. */
static void lighten_leaves(int first, float light, int mist)
{
    for (int i = first; i < s_dm2gl.count; ++i) {
        static const uint8_t greens[2][4] = { { 70, 147, 64, 200 }, { 84, 112, 52, 200 } };
        if (s_dm2gl.vertices[i].kind != 5) continue;
        s_dm2gl.vertices[i].corners[1] *= mist ? 0.5f * light : light;
        s_dm2gl.vertices[i].corners[2] = -1; /* a tree, not a hedge */
        memcpy(s_dm2gl.vertices[i].paint, greens[mist != 0], sizeof(greens[0]));
    }
}

/* Leaves on the sculpted oak (file 213) and the entwined tree (219). The
 * places are the ends of the boughs in widths of the model. The sizes are those of s_figures. */
static void add_crown(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    static const float oak[][3] = {
        {0.21f, 0.76f, -0.44f}, {0.50f, 0.59f, -0.20f}, {0.00f, 0.81f, 0.44f},
        {-0.43f, 0.64f, 0.28f}, {-0.49f, 0.60f, 0.12f}, {0.14f, 0.87f, -0.35f},
        {0.50f, 0.47f, -0.02f}, {0.36f, 0.66f, -0.24f}, {-0.29f, 0.69f, 0.30f},
        {-0.43f, 0.48f, -0.14f}, {0.04f, 0.85f, 0.28f}, {0.22f, 0.70f, -0.29f},
        {-0.08f, 0.70f, 0.35f}, {0.13f, 0.92f, -0.03f}, {-0.35f, 0.63f, 0.15f},
        {0.37f, 0.58f, -0.11f}, {-0.37f, 0.57f, -0.01f}, {0.04f, 0.75f, -0.24f},
        {0.12f, 0.78f, -0.11f}, {0.24f, 0.66f, -0.14f}, {0.01f, 0.77f, 0.16f},
        {0.32f, 0.47f, -0.00f}, {-0.15f, 0.65f, 0.21f}, {-0.27f, 0.50f, -0.09f},
        {0.11f, 0.72f, 0.03f}, {-0.19f, 0.59f, 0.08f} };
    static const float entwined[][3] = {
        {-0.04f, 0.87f, 0.48f}, {-0.15f, 1.07f, -0.14f}, {-0.20f, 0.77f, 0.46f},
        {-0.13f, 0.86f, -0.41f}, {-0.05f, 0.95f, 0.31f}, {-0.50f, 0.58f, 0.24f},
        {0.03f, 0.73f, -0.48f}, {0.33f, 0.56f, -0.44f}, {-0.12f, 0.94f, -0.26f},
        {-0.06f, 0.82f, 0.36f}, {-0.15f, 0.95f, -0.08f}, {-0.06f, 0.75f, -0.37f},
        {-0.29f, 0.68f, 0.31f}, {0.21f, 0.58f, -0.40f}, {-0.20f, 0.86f, 0.08f},
        {-0.04f, 0.85f, 0.23f} };
    const int thin = f->type == 4, step = f->z + DM2_SCENE_EYE < 2.6f ? 0 : f->z + DM2_SCENE_EYE < 3.7f ? 1 : 2;
    const float (*ends)[3] = thin ? entwined : oak;
    const int count = thin ? (int)SDL_arraysize(entwined) : (int)SDL_arraysize(oak);
    const float unit = (thin ? 112.0f : 135.0f) / 125.4f, c = cosf(f->out), s = sinf(f->out);
    const int mx = (int)lroundf(frame->x + f->x * frame->right[0] + f->z * frame->ahead[0]);
    const int my = (int)lroundf(frame->y + f->x * frame->right[1] + f->z * frame->ahead[1]);
    const int leaves = (const int[2][3]){ { 330, 180, 100 }, { 34, 24, 17 } }[thin][step];
    const float grow = (const float[2][3]){ { 1.0f, 1.3f, 1.7f }, { 0.78f, 0.90f, 1.15f } }[thin][step];
    const int first = s_dm2gl.count;
    for (int i = 0; i < count && s_dm2gl.count <= s_dm2gl.limit; ++i) {
        const float *e = ends[i];
        /* The lowest boughs of the oak hide its trunk no more than in Original. */
        const float lift = thin ? 0 : 0.03f + 0.50f * fmaxf(0.0f, 0.76f - e[1]);
        const float at[3] = { f->x + unit * (e[2] * s - e[0] * c), unit * (e[1] + lift) - DM2_SCENE_GROUND,
                              f->z + unit * (e[2] * c + e[0] * s) };
        add_leaf_ball(frame, mx, my, i, at, (thin ? 0.075f : 0.16f) + 0.04f * hash3(mx, my, i, 106),
                      leaves, thin ? 1.8f * grow : grow);
    }
    /* Ivy about the foot of the entwined tree. */
    for (int i = 0; thin && i < 9 && s_dm2gl.count <= s_dm2gl.limit; ++i) {
        const float a = 0.698f * (float)i + f->out, reach = 0.13f + 0.07f * hash3(mx, my, i, 107);
        float at[3];
        beside(frame, f->x, f->z, reach * cosf(a), reach * sinf(a), 0.02f - DM2_SCENE_GROUND, at);
        add_leaf_ball(frame, mx, my, 40 + i, at, 0.045f, leaves / 2, 0.75f * grow);
    }
    lighten_leaves(first, !thin ? 1.7f : s_dm2gl.sixteen ? 1.35f : 2.2f, frame->vines);
}

/* A leafy tree: a trunk that forks twice and a cloud of leaves at the ends. */
static void add_tree(const Dm2Frame *frame, float x, float z)
{
    enum { BOUGHS = 7, TWIGS = 3 };
    const float base = -DM2_SCENE_GROUND, fork = 0.34f;
    const float thick = 0.075f;
    const float distance = z + DM2_SCENE_EYE;
    const int mx = (int)lroundf(frame->x + x * frame->right[0] + z * frame->ahead[0]);
    const int my = (int)lroundf(frame->y + x * frame->right[1] + z * frame->ahead[1]);
    const int leaves = distance < 2.6f ? 230 : distance < 3.7f ? 130 : 75;
    const float grow = distance < 2.6f ? 1.0f : distance < 3.7f ? 1.3f : 1.7f;
    const float trunk[][2] = { {2.1f * thick, 0}, {1.35f * thick, 0.05f}, {1.05f * thick, 0.13f},
        {0.92f * thick, 0.24f}, {0.98f * thick, fork} };
    add_turned(frame, x, z, base, trunk, SDL_arraysize(trunk), 18, 0, &s_paintBark, 0.22f);
    for (int i = 0; i < BOUGHS; ++i) {
        const float turn = 6.2831853f * ((float)i + 0.7f * hash3(mx, my, i, 101)) / BOUGHS;
        const float out = 0.24f * (i ? 0.75f + 0.4f * hash3(mx, my, i, 102) : 0.1f);
        const float up = fork + (i ? 0.14f + 0.20f * hash3(mx, my, i, 103) : 0.30f);
        float root[3], tip[3];
        beside(frame, x, z, 0.3f * thick * cosf(turn), 0.3f * thick * sinf(turn),
               base + fork - 0.05f, root);
        beside(frame, x, z, out * cosf(turn), out * sinf(turn), base + up, tip);
        add_bar(root, tip, 0.55f * thick, 0.24f * thick, 0, &s_paintBark);
        for (int j = 0; j < TWIGS; ++j) {
            const int id = i * TWIGS + j;
            const float spin = turn + 2.0f * (hash3(mx, my, id, 104) - 0.5f) + (float)(j - 1);
            const float reach = 0.10f + 0.09f * hash3(mx, my, id, 105);
            const float ball = 0.125f * (0.8f + 0.5f * hash3(mx, my, id, 106));
            float end[3];
            beside(frame, tip[0], tip[2], reach * cosf(spin), reach * sinf(spin),
                   tip[1] + 0.03f + 0.10f * hash3(mx, my, id, 107), end);
            add_bar(tip, end, 0.24f * thick, 0.09f * thick, 0, &s_paintBark);
            if (s_dm2gl.count > s_dm2gl.limit) return;
            add_leaf_ball(frame, mx, my, id, end, ball, leaves, grow);
        }
    }
}

/* A gnarled tree: two pale trunks wind about each other, with crooked boughs
 * that end in tufts of long leaves. */
static void add_twisted_tree(const Dm2Frame *frame, float x, float z)
{
    static const Dm2Paint wood = { {1.10f, 0.92f, 0.56f}, 0 };
    /* Trunk, height, turn in the map, length and rise. */
    static const float bough[][5] = { {0, 0.30f, 2.7f, 0.24f, 0.02f}, {1, 0.36f, 5.9f, 0.27f, 0.05f},
        {0, 0.44f, 3.6f, 0.26f, 0.10f}, {1, 0.50f, 0.6f, 0.24f, 0.12f}, {0, 0.56f, 2.1f, 0.18f, 0.14f},
        {1, 0.60f, 4.9f, 0.20f, 0.13f}, {0, 0.64f, 0.2f, 0.15f, 0.16f}, {1, 0.64f, 3.1f, 0.14f, 0.17f} };
    enum { STEPS = 13 };
    const float base = -DM2_SCENE_GROUND, distance = z + DM2_SCENE_EYE;
    const int mx = (int)lroundf(frame->x + x * frame->right[0] + z * frame->ahead[0]);
    const int my = (int)lroundf(frame->y + x * frame->right[1] + z * frame->ahead[1]);
    const int leaves = distance < 2.6f ? 46 : distance < 3.7f ? 30 : 20;
    const int first = s_dm2gl.count;
    float line[2][STEPS + 1][3];
    for (int k = 0; k < 2; ++k)
        for (int i = 0; i <= STEPS; ++i) {
            const float t = (float)i / STEPS, a = 3.1416f * (float)k + 5.2f * t;
            const float wide = 0.055f + 0.06f * sinf(6.0f * t) * t + 0.05f * t;
            beside(frame, x, z, wide * cosf(a) + 0.05f * sinf(4.0f * t), wide * sinf(a), base + 0.66f * t, line[k][i]);
            if (i) add_bar(line[k][i - 1], line[k][i], 0.043f - 0.028f * (t - 1.0f / STEPS), 0.043f - 0.028f * t, 4, &wood);
        }
    for (int i = 0; i < 9; ++i) {
        /* Roots. */
        const float a = 0.698f * (float)i, reach = 0.15f + 0.05f * sinf(2.6f * (float)i);
        float from[3], to[3];
        beside(frame, x, z, 0.05f * cosf(a), 0.05f * sinf(a), base + 0.075f, from);
        beside(frame, x, z, reach * cosf(a + 0.3f), reach * sinf(a + 0.3f), base - 0.004f, to);
        add_bar(from, to, 0.034f, 0.009f, 4, &wood);
    }
    for (int i = 0; i < (int)SDL_arraysize(bough); ++i) {
        const float *b = bough[i], turn = b[2];
        const float *root = line[(int)b[0]][(int)(b[1] / 0.66f * STEPS)];
        float mid[3], end[3], spur[3], twig[3];
        beside(frame, root[0], root[2], 0.55f * b[3] * cosf(turn - 0.35f), 0.55f * b[3] * sinf(turn - 0.35f),
               root[1] + 0.15f * b[4] - 0.01f, mid);
        beside(frame, root[0], root[2], b[3] * cosf(turn + 0.15f), b[3] * sinf(turn + 0.15f), root[1] + b[4], end);
        beside(frame, mid[0], mid[2], 0.10f * cosf(turn - 1.3f), 0.10f * sinf(turn - 1.3f), mid[1] + 0.09f, twig);
        beside(frame, root[0], root[2], 0.10f * cosf(turn + 2.2f), 0.10f * sinf(turn + 2.2f), root[1] - 0.03f, spur);
        add_bar(root, mid, 0.024f, 0.015f, 4, &wood);
        add_bar(mid, end, 0.015f, 0.008f, 4, &wood);
        add_bar(mid, twig, 0.011f, 0.004f, 4, &wood);
        add_bar(root, spur, 0.014f, 0.001f, 4, &wood);
        if (s_dm2gl.count > s_dm2gl.limit) break;
        add_leaf_ball(frame, mx, my, 40 + i, end, 0.085f, leaves, 1.9f);
        add_leaf_ball(frame, mx, my, 60 + i, twig, 0.055f, leaves / 2, 1.7f);
    }
    lighten_leaves(first, 2.2f, frame->vines);
}

#include "dm2_modern_wall_fixtures.inc"
#include "dm2_modern_standing_things.inc"
#include "dm2_modern_gateways.inc"

static void add_doorway(const Dm2Frame *frame, const DM2_ModernFixture *place);
static void stand_skull_brazier(const Dm2Frame *frame, const DM2_ModernFixture *f);

/* A drum of masonry that is filled to the brim with dark stone. */
static void add_well(const Dm2Frame *frame, float x, float z)
{
    enum { ROWS = 5, BLOCKS = 26 };
    static const Dm2Paint joint = { {0.42f, 0.42f, 0.38f}, 0 };
    static const Dm2Paint fill = { {0.48f, 0.49f, 0.46f}, 0 };
    static const float core[][2] = { {0.475f, 0}, {0.475f, 0.293f} };
    static const float top[][2] = { {0.475f, 0.293f}, {0.33f, 0.293f}, {0.31f, 0.290f}, {0, 0.290f} };
    const float base = -DM2_SCENE_GROUND;
    const float inside[3] = { x, base + 0.1f, z };
    add_turned(frame, x, z, base, core, 2, 52, 3, &joint, 0);
    add_turned(frame, x, z, base, top, SDL_arraysize(top), 52, 3, &fill, 0.01f);
    for (int row = 0; row <= ROWS; ++row)
        for (int i = 0; i < BLOCKS; ++i) {
            const float tone = 1.02f + 0.55f * (hash3(row, i, 3, 181) - 0.5f);
            const float r = 0.484f + 0.007f * (hash3(row, i, 4, 182) - 0.5f);
            const float turn = 0.5f * (float)(row & 1) + 0.16f * hash3(row, 1, 5, 183);
            const float from = ((float)i + turn + 0.03f) / BLOCKS, to = ((float)i + turn + 0.97f) / BLOCKS;
            const float y = base + 0.059f * (float)row;
            Dm2Paint paint = { {1.35f, 1.37f, 1.27f}, 0 };
            /* The last row lies on top, as the rim. */
            const Dm2Band face = row < ROWS
                ? (Dm2Band){ frame, x, z, r, y + 0.003f, r, y + 0.056f, 0, from, to }
                : (Dm2Band){ frame, x, z, r, base + 0.299f, 0.355f, base + 0.299f, 0, from, to };
            for (int k = 0; k < 3; ++k) paint.color[k] *= tone;
            add_patch(band_point, &face, 3, 1, 3, inside,
                      (float[2]){ 0.117f, row < ROWS ? 0.053f : 0.13f }, &paint, row ? 0.0f : 0.8f);
        }
}

/* Two basins of pale stone around a gilded post with branches. */
static void add_fountain(const Dm2Frame *frame, float x, float z)
{
    static const Dm2Paint marble = { {1.95f, 1.97f, 1.86f}, 0 };
    static const Dm2Paint gilt = { {1.35f, 0.80f, 0.16f}, 1 };
    static const float outer[][2] = { {0.43f, 0}, {0.45f, 0.04f}, {0.485f, 0.095f}, {0.498f, 0.115f},
        {0.498f, 0.142f}, {0.485f, 0.152f}, {0.440f, 0.152f}, {0.428f, 0.140f}, {0.42f, 0.10f} };
    static const float inner[][2] = { {0.19f, 0.09f}, {0.235f, 0.17f}, {0.262f, 0.198f}, {0.262f, 0.212f},
        {0.225f, 0.212f}, {0.215f, 0.18f} };
    static const float post[][2] = { {0.060f, 0.17f}, {0.050f, 0.215f}, {0.034f, 0.24f}, {0.030f, 0.33f},
        {0.042f, 0.345f}, {0.030f, 0.36f}, {0.027f, 0.455f}, {0.040f, 0.47f}, {0.048f, 0.495f}, {0.030f, 0.50f},
        {0, 0.485f} };
    static const float pool[2][2] = { {0.43f, 0.122f}, {0, 0.122f} };
    static const float upper[2][2] = { {0.219f, 0.196f}, {0, 0.196f} };
    const float base = -DM2_SCENE_GROUND;
    add_turned(frame, x, z, base, outer, SDL_arraysize(outer), 48, 3, &marble, 0.008f);
    add_turned(frame, x, z, base, inner, SDL_arraysize(inner), 40, 3, &marble, 0.01f);
    add_turned(frame, x, z, base, pool, 2, 48, 3, &s_paintWater, 0);
    add_turned(frame, x, z, base, upper, 2, 40, 3, &s_paintWater, 0);
    add_turned(frame, x, z, base, post, SDL_arraysize(post), 16, 3, &gilt, 0);
    for (int i = 0; i < 6; ++i) {
        static const float bough[5][3] = { {0.028f, 0.345f, 0.016f}, {0.060f, 0.365f, 0.014f}, {0.082f, 0.395f, 0.011f},
                                           {0.088f, 0.425f, 0.007f}, {0.080f, 0.450f, 0.001f} };
        const float a = 1.0472f * (float)i, cx = cosf(a), cy = sinf(a), drop = i & 1 ? 0.06f : 0.0f;
        for (int k = 0; k < 4; ++k) {
            float from[3], to[3];
            beside(frame, x, z, bough[k][0] * cx, bough[k][0] * cy, base + bough[k][1] - drop, from);
            beside(frame, x, z, bough[k + 1][0] * cx, bough[k + 1][0] * cy, base + bough[k + 1][1] - drop, to);
            add_bar(from, to, bough[k][2], bough[k + 1][2], 3, &gilt);
        }
    }
}

/* A bell of stone with eight edges on a wide foot, under a rusty crown whose
 * points lie on its cap (creature 85, field 0x10). */
static void add_bell(const Dm2Frame *frame, float x, float z)
{
    static const Dm2Paint stone = { {0.62f, 0.66f, 0.60f}, 0 };
    static const Dm2Paint foot = { {0.30f, 0.32f, 0.29f}, 0 };
    static const Dm2Paint crown = { {1.15f, 0.56f, 0.14f}, 0 };
    static const float skirt[][2] = { {0.325f, 0}, {0.33f, 0.012f}, {0.265f, 0.03f}, {0.238f, 0.055f}, {0.235f, 0.10f} };
    static const float body[][2] = { {0.20f, 0.095f}, {0.262f, 0.103f}, {0.274f, 0.118f}, {0.266f, 0.134f},
        {0.20f, 0.158f}, {0.176f, 0.172f}, {0.132f, 0.365f} };
    static const float cap[][2] = { {0.125f, 0.36f}, {0.145f, 0.385f}, {0.185f, 0.402f}, {0.188f, 0.413f},
        {0.168f, 0.445f}, {0.130f, 0.478f}, {0.07f, 0.500f}, {0.0f, 0.506f} };
    static const float dome[][2] = { {0.134f, 0.479f}, {0.072f, 0.505f}, {0.0f, 0.511f} };
    const float base = -DM2_SCENE_GROUND;
    add_turned(frame, x, z, base, skirt, SDL_arraysize(skirt), 8, 3, &foot, 0);
    add_turned(frame, x, z, base, body, SDL_arraysize(body), 8, 3, &stone, 0);
    add_turned(frame, x, z, base, cap, SDL_arraysize(cap), 24, 3, &stone, 0);
    add_turned(frame, x, z, base, dome, SDL_arraysize(dome), 24, 3, &crown, 0);
    for (int i = 0; i < 8; ++i) {
        const float a = 0.785398f * (float)i, cx = cosf(a), cy = sinf(a);
        float from[3], to[3];
        beside(frame, x, z, 0.179f * cx, 0.179f * cy, base + 0.172f, from);
        beside(frame, x, z, 0.136f * cx, 0.136f * cy, base + 0.365f, to);
        add_bar(from, to, 0.011f, 0.009f, 3, &stone);
    }
    for (int i = 0; i < 8; ++i) {
        /* A point in two halves, which bend with the cap. */
        const float turn = 0.785398f * (float)i, middle[3] = { x, base + 0.40f, z };
        static const float shape[5][3] = { {-0.3927f, 0.135f, 0.4795f}, {0.3927f, 0.135f, 0.4795f},
            {-0.15f, 0.158f, 0.460f}, {0.15f, 0.158f, 0.460f}, {0, 0.185f, 0.428f} };
        float at[5][3];
        for (int k = 0; k < 5; ++k)
            beside(frame, x, z, shape[k][1] * cosf(turn + shape[k][0]), shape[k][1] * sinf(turn + shape[k][0]),
                   base + shape[k][2], at[k]);
        add_facet(at[0], at[1], at[2], middle, &crown);
        add_facet(at[1], at[3], at[2], middle, &crown);
        add_facet(at[2], at[3], at[4], middle, &crown);
    }
}

static void add_fixture(const Dm2Frame *frame, const DM2_ModernFixture *f)
{
    /* The heights of a pillar stretch to the ceiling. */
    static const float drum[][2] = { {0.315f, 0}, {0.318f, 0.11f}, {0.300f, 0.125f},
        {0.268f, 0.245f}, {0.262f, 0.25f}, {0.225f, 0.26f}, {0.225f, 0.28f},
        {0.265f, 0.29f}, {0.272f, 0.305f}, {0.272f, 0.385f}, {0.245f, 0.41f},
        {0.250f, 0.425f}, {0.285f, 0.568f}, {0.250f, 0.575f}, {0.250f, 0.592f},
        {0.318f, 0.600f}, {0.318f, 0.72f} };
    static const Dm2Paint dull = { {1.15f, 1.18f, 1.04f}, 0 };
    static const float pipe[][2] = { {0.158f, 0}, {0.158f, 0.035f}, {0.130f, 0.045f},
        {0.130f, 0.235f}, {0.158f, 0.24f}, {0.158f, 0.27f}, {0.130f, 0.275f},
        {0.130f, 0.455f}, {0.158f, 0.46f}, {0.158f, 0.49f}, {0.130f, 0.495f},
        {0.130f, 0.66f}, {0.158f, 0.67f}, {0.158f, 0.72f} };
    static const float bollard[][2] = { {0.25f, 0}, {0.29f, 0.02f}, {0.295f, 0.05f}, {0.28f, 0.085f},
        {0.235f, 0.115f}, {0.155f, 0.145f}, {0.118f, 0.19f}, {0.107f, 0.24f}, {0.118f, 0.275f},
        {0.165f, 0.335f}, {0.216f, 0.380f}, {0.226f, 0.385f}, {0.228f, 0.49f}, {0.210f, 0.493f},
        {0.212f, 0.50f}, {0.218f, 0.505f}, {0.216f, 0.585f}, {0.17f, 0.605f}, {0.105f, 0.62f},
        {0.095f, 0.642f}, {0.0f, 0.648f} };
    static const float root[][2] = { {0.46f, -0.02f}, {0.40f, 0.05f}, {0.30f, 0.13f},
        {0.265f, 0.22f}, {0.26f, 0.32f}, {0.275f, 0.42f}, {0.32f, 0.54f}, {0.40f, 0.64f},
        {0.50f, 0.74f} };
    static const Dm2Paint clay = { {1.10f, 0.53f, 0.11f}, 0 };
    static const Dm2Paint ocher = { {2.3f, 1.25f, 0.20f}, 0 }; /* with sixteen colors */
    static const Dm2Paint amber = { {2.1f, 0.82f, 0.09f}, 0 };
    static const Dm2Paint drab = { {0.66f, 0.72f, 0.58f}, 3 };
    float boulder[21][2];
    const float base = -DM2_SCENE_GROUND, x = f->x, z = f->z;
    if (f->wall == 5) { add_gateway(frame, f); return; }
    if (f->wall == 7) { add_doorway(frame, f); return; }
    if (f->wall) { add_wall_fixture(frame, f); return; }
    if (add_standing(frame, f)) return;
    switch (f->type) {
    case 5: case 8:
        add_turned(frame, x, z, base, drum, SDL_arraysize(drum), 40, 3, &dull, 0);
        if (f->type == 8) stand_mark(frame, f);
        break;
    case 39:
        add_turned(frame, x, z, base, pipe, SDL_arraysize(pipe), 40, 3, &drab, 0);
        break;
    case 36:
        add_turned(frame, x, z, base, bollard, SDL_arraysize(bollard), 40, 3,
                   s_dm2gl.sixteen ? &ocher : &s_paintStone, 0);
        for (int i = 0; i < 6; ++i) {
            /* Four pictures take it from one handle to the next. */
            const float turn = 1.0472f * ((float)i + 0.25f * (float)f->state);
            float from[3], mid[3], to[3];
            beside(frame, x, z, 0.20f * cosf(turn), 0.20f * sinf(turn), base + 0.445f, from);
            beside(frame, x, z, 0.40f * cosf(turn), 0.40f * sinf(turn), base + 0.445f, mid);
            beside(frame, x, z, 0.50f * cosf(turn), 0.50f * sinf(turn), base + 0.445f, to);
            add_bar(from, mid, 0.036f, 0.034f, 4, &s_paintOak);
            add_bar(mid, to, 0.034f, 0.004f, 4, &s_paintOak);
        }
        break;
    case 85:
        add_bell(frame, x, z);
        break;
    case 6:
        if (frame->cave) add_turned(frame, x, z, base, root, SDL_arraysize(root), 64, 0, NULL, 0.24f);
        else add_turned(frame, x, z, base, root, SDL_arraysize(root), 64, 3, &s_paintRock, 0.24f);
        break;
    case 7:
        for (int i = 0; i <= 20; ++i) {
            const float a = -0.75f + 2.3208f * (float)i / 20;
            boulder[i][0] = i < 20 ? 0.405f * powf(cosf(a), 0.85f) : 0.0f;
            boulder[i][1] = 0.20f + (a < 0 ? 0.32f : 0.385f) * sinf(a);
        }
        if (frame->cave) add_turned(frame, x, z, base, boulder, SDL_arraysize(boulder), 64, 3,
                                     s_dm2gl.sixteen ? &amber : &clay, 0.13f);
        else add_turned(frame, x, z, base, boulder, SDL_arraysize(boulder), 64, 3, &s_paintRock, 0.13f);
        break;
    case 25: case 59: case 60:
        add_table(frame, x, z, f->type != 25);
        break;
    case 4:
        if (f->figure) add_crown(frame, f);
        else add_twisted_tree(frame, x, z);
        break;
    case 20:
        if (f->figure) add_crown(frame, f);
        else add_tree(frame, x, z);
        break;
    case 45:
        add_barrel(frame, x, z);
        break;
    case 22:
        if (s_dm2gl.sixteen) stand_skull_brazier(frame, f);
        else add_bowl_of_fire(frame, x, z);
        break;
    case 77:
        add_well(frame, x, z);
        break;
    case 19:
        add_fountain(frame, x, z);
        break;
    case 57: {
        /* A plain gray in the Amiga and FM Towns editions. */
        const int old = s_dm2gl.sixteen;
        const Dm2Paint pale = old ? (Dm2Paint){ {0.70f, 0.70f, 0.67f}, 0 } : (Dm2Paint){ {1.66f, 1.62f, 1.30f}, 0 };
        const Dm2Paint edge = old ? (Dm2Paint){ {0.97f, 0.96f, 0.92f}, 0 } : (Dm2Paint){ {1.92f, 1.88f, 1.55f}, 0 };
        const Dm2Paint worn = old ? (Dm2Paint){ {0.58f, 0.58f, 0.55f}, 0 } : (Dm2Paint){ {1.30f, 1.27f, 1.02f}, 0 };
        /* Two stones side by side, across the way they face, and the coffin
         * behind them. */
        static const float step[7][4] = { /* half its length, how high, half its depth, how tall */
            {0.300f, 0.000f, 0.260f, 0.045f}, {0.268f, 0.045f, 0.228f, 0.028f},
            {0.242f, 0.073f, 0.202f, 0.022f}, {0.218f, 0.095f, 0.178f, 0.140f},
            {0.245f, 0.235f, 0.205f, 0.022f}, {0.228f, 0.257f, 0.188f, 0.036f},
            {0.212f, 0.293f, 0.172f, 0.022f} };
        for (int side = -1; side <= 1; side += 2) {
            static const float turn[4][2] = { {1, 0}, {0, 1}, {-1, 0}, {0, -1} };
            float at[3];
            const float across = 0.285f * (float)side, depth = -0.40f;
            const int d = f->heading & 3;
            beside(frame, x, z, across * turn[d][0] - depth * turn[d][1],
                   across * turn[d][1] + depth * turn[d][0], 0, at);
            add_slab(frame, at[0], at[2], 0.19f, 0.36f, 0.10f, d, &pale);
        }
        for (int i = 0; i < 7; ++i) add_plinth(frame, x, z, 0.03f, step[i], f->heading,
                                               i == 3 ? &worn : i & 1 ? &pale : &edge);
        stand_grave_signs(frame, f);
        break;
    }
    default:
        break;
    }
}
