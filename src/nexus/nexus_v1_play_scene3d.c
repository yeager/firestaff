/* Matrix stack, vertex transform, lighting and polygon list building. */

#include "nexus_v1_play_internal.h"

/* 3D context at 06096880, one long per field. */
enum {
    CTX = 0x06096880u, CTX_ZMIN = 0, CTX_ZSHIFT = 4, CTX_BUCKETS = 8,
    CTX_PMOD_TEX = 12, CTX_PMOD_POLY = 16, CTX_FOCAL = 20, CTX_SLOPE = 24,
    CTX_CLIP = 28, CTX_TEXTURES = 32, CTX_VLIGHT = 36, CTX_VERTS = 40,
    CTX_SCREEN = 44, CTX_FLAGS = 48, CTX_SHADES = 52, CTX_GOURAUD = 56,
    CTX_CLUT = 60, CTX_LIGHT = 64, CTX_MTX = 68, CTX_MTX2 = 72
};
#define MODEL_STACK 0x0609704cu
#define IDENTITY 0x06097724u
#define WINDOW 0x06097450u

/* ---- fixed-point maths ---- */

s32 nx_div64(s64 num, s32 den)
{
    s64 q;
    if (den == 0) return num < 0 ? INT32_MIN : INT32_MAX;
    if (den == -1 && num == INT64_MIN) return INT32_MAX;
    q = num / den;
    if (q != (s32)q) return ((num < 0) != (den < 0)) ? INT32_MIN : INT32_MAX;
    return (s32)q;
}

s32 nx_cos(u32 angle)
{
    u32 i = (angle & 0xffffu) >> 4;
    if (i & 0x800u) i = 0x1000u - i;
    return (s32)r16s(0x0608745cu + i * 2u) * 4;
}

s32 nx_sin(u32 angle) { return nx_cos(angle + 0xc000u); }

s32 nx_atan2(s32 y, s32 x)
{
    u32 ay = y < 0 ? 0u - (u32)y : (u32)y, ax = x < 0 ? 0u - (u32)x : (u32)x;
    s32 a;
    if (!ax) { if (!ay) return 0; a = 0x400; }
    else if (!ay) a = 0;
    else if (ax == ay) a = 0x200;
    else if (ay > ax)
        a = 0x400 - r16s(0x06088510u + ((u32)nx_div64((s64)((u64)ax << 25), (s32)ay) >> 16) * 2u);
    else
        a = r16s(0x06088510u + ((u32)nx_div64((s64)((u64)ay << 25), (s32)ax) >> 16) * 2u);
    if (x < 0) a = 0x800 - a;
    if (y < 0) a = 0x1000 - a;
    return a * 16;
}

s32 nx_sqrt(s32 v)
{
    s32 g, prev;
    if (v <= 0) return v ? (s32)0xffff0000 : 0;
    g = v > 0x10000 ? v : 0x10000;
    do {
        prev = g;
        g = (s32)((u32)fxdiv(v, g) + (u32)g);
        g = (g + (g < 0)) >> 1;
    } while (g < prev);
    return prev;
}

/* Sine used by the matrix unit (060426A4), interpolated from 0604273C. */
static s32 unit_quarter(s32 a)
{
    u32 e = 0x0604273cu + ((u32)a >> 7) * 4u;
    return (s32)(r16u(e + 2u) + ((r16u(e) * (((u32)a & 0x7fu) << 9)) >> 16));
}

static void unit_sincos(s32 angle, s32 *sn, s32 *cs)
{
    s32 a = (int16_t)angle, neg = a < 0, back;
    if (neg) a = -a;
    back = a > 0x4000;
    if (back) a = 0x8000 - a;
    *sn = unit_quarter(a);
    *cs = unit_quarter(0x4000 - a);
    if (neg) *sn = -*sn;
    if (back) *cs = -*cs;
}

static s32 dot3(u32 m, u32 v)
{
    s64 t = (s64)r32s(m) * r32s(v) + (s64)r32s(m + 4u) * r32s(v + 4u) +
            (s64)r32s(m + 8u) * r32s(v + 8u);
    return (s32)(t >> 16);
}

static void copy_matrix(u32 d, u32 s)
{
    u32 i;
    for (i = 0; i < 48u; i += 4u) w32(d + i, r32(s + i));
}

/* Rotate the columns i and j of a 3x4 matrix. */
static void rotate_columns(u32 m, u32 i, u32 j, s32 sn, s32 cs)
{
    u32 r;
    for (r = 0; r < 48u; r += 16u) {
        s32 a = r32s(m + r + i * 4u), b = r32s(m + r + j * 4u);
        w32(m + r + i * 4u, (u32)(s32)(((s64)a * cs + (s64)b * sn) >> 16));
        w32(m + r + j * 4u, (u32)(s32)(((s64)b * cs - (s64)a * sn) >> 16));
    }
}

/* 06088910, 06088950, 0608898A: matrix stack. */
void nx_mtx_init(u32 stack, u32 depth, u32 base)
{
    w16(stack, depth); w32(stack + 8u, base); w32(stack + 4u, base);
    copy_matrix(base, IDENTITY);
}
void nx_mtx_push(u32 stack)
{
    u32 m = r32(stack + 4u);
    copy_matrix(m + 48u, m);
    w32(stack + 4u, m + 48u);
}
void nx_mtx_pop(u32 stack) { add32(stack + 4u, (u32)-48); }

/* 060889EC, 06088ABC, 06088B8C: rotations by the coarse table. */
void nx_mtx_rot_x(u32 stack, u32 a)
{ rotate_columns(r32(stack + 4u), 1, 2, nx_sin(a), nx_cos(a)); }
void nx_mtx_rot_y(u32 stack, u32 a)
{ rotate_columns(r32(stack + 4u), 2, 0, nx_sin(a), nx_cos(a)); }
void nx_mtx_rot_z(u32 stack, u32 a)
{ rotate_columns(r32(stack + 4u), 0, 1, nx_sin(a), nx_cos(a)); }

/* 06088C72: out = a * b for 3x4 matrices. */
void nx_mtx_mul(u32 a, u32 b, u32 out)
{
    u32 r, c;
    for (c = 0; c < 4u; c++)
        for (r = 0; r < 3u; r++) {
            u32 row = a + r * 16u;
            s64 t = (s64)r32s(row) * r32s(b + c * 4u) +
                    (s64)r32s(row + 4u) * r32s(b + 16u + c * 4u) +
                    (s64)r32s(row + 8u) * r32s(b + 32u + c * 4u);
            if (c == 3u) t += (s64)r32s(row + 12u) * 65536;
            w32(out + r * 16u + c * 4u, (u32)(s32)(t >> 16));
        }
}

/* 06088DF8 */
void nx_mtx_vec(u32 m, u32 v, u32 out)
{
    w32(out, (u32)dot3(m, v));
    w32(out + 4u, (u32)dot3(m + 16u, v));
    w32(out + 8u, (u32)dot3(m + 32u, v));
}

/* Matrix unit steps: translate, then rotate about one axis. */
static void unit_translate(u32 m, s32 x, s32 y, s32 z)
{
    u32 r;
    for (r = 0; r < 48u; r += 16u) {
        s64 t = (s64)r32s(m + r) * x + (s64)r32s(m + r + 4u) * y +
                (s64)r32s(m + r + 8u) * z + ((s64)r32s(m + r + 12u) << 16);
        w32(m + r + 12u, (u32)(s32)(t >> 16));
    }
}

static void unit_rotate(u32 m, int axis, s32 angle)
{
    s32 sn, cs;
    unit_sincos(angle, &sn, &cs);
    if (axis == 0) rotate_columns(m, 1, 2, sn, cs);
    else if (axis == 1) rotate_columns(m, 2, 0, sn, cs);
    else rotate_columns(m, 0, 1, sn, cs);
}

static void unit_rotate_all(u32 m, u32 order, s32 ax, s32 ay, s32 az)
{
    static const uint8_t seq[6][3] = {
        {0, 1, 2}, {1, 0, 2}, {0, 2, 1}, {2, 0, 1}, {2, 1, 0}, {1, 2, 0}
    };
    s32 a[3];
    int i;
    a[0] = ax; a[1] = ay; a[2] = az;
    if (order > 5u) return;
    for (i = 0; i < 3; i++) unit_rotate(m, seq[order][i], a[seq[order][i]]);
}

/* 0608A09C: camera matrix and view-space light vector. */
void nx_camera_update(void)
{
    u32 m = 0x060969d4u;
    nx_mtx_init(0x06097034u, 1u, m);
    m = r32(0x06097038u);
    w32(m + 40u, 0u - r32(m + 40u));     /* the view looks along negative z */
    unit_translate(m, r32s(0x0609707cu), r32s(0x06097080u), r32s(0x06097084u));
    unit_rotate_all(m, r32(0x0609709cu), -(s32)r16s(0x06097094u),
                    -(s32)r16s(0x06097096u), r16s(0x06097098u));
    unit_translate(m, (s32)(0u - r32(0x06097088u)), (s32)(0u - r32(0x0609708cu)),
                   (s32)(0u - r32(0x06097090u)));
    nx_mtx_vec(0x060969d4u, 0x06097064u, 0x06097070u);
    copy_matrix(r32(MODEL_STACK + 4u), IDENTITY);
}

/* 0608A284: light direction from its three angles. */
void nx_light_update(void)
{
    u32 s = 0x06097040u;
    nx_mtx_init(s, 1u, 0x06096a04u);
    nx_mtx_rot_z(s, (u32)(s32)r16s(0x06097060u));
    nx_mtx_rot_y(s, (u32)(s32)r16s(0x0609705eu));
    nx_mtx_rot_x(s, (u32)(s32)r16s(0x0609705cu));
    nx_mtx_vec(0x06096a04u, 0x06097440u, 0x06097064u);
}

/* Angles given directly or as a direction vector. */
static void read_angles(u32 mode, u32 src, s32 out[4])
{
    out[3] = 0;
    if (mode & 2u) {
        s32 x = r32s(src), y = r32s(src + 4u), z = r32s(src + 8u);
        out[0] = nx_atan2(y, z); out[1] = nx_atan2(z, x); out[2] = nx_atan2(y, x);
    } else {
        int i;
        for (i = 0; i < 4; i++) out[i] = r16s(src + (u32)i * 2u);
    }
}

static void store_angles(u32 mode, u32 dst, u32 src)
{
    s32 a[4];
    u32 i;
    read_angles(mode, src, a);
    for (i = 0; i < ((mode & 1u) ? 4u : 3u); i++) {
        if ((mode & 1u) && !(i == 3u && (mode & 2u))) w16(dst + i * 2u, (u32)a[i]);
        else if (!(mode & 1u)) add16(dst + i * 2u, (u32)a[i]);
    }
}

/* 06089240 */
void nx_light_set(u32 mode, u32 src)
{
    store_angles(mode, 0x0609705cu, src);
    nx_light_update();
}

static void store_vector(u32 mode, u32 dst, u32 src)
{
    u32 i;
    for (i = 0; i < 12u; i += 4u) {
        if (mode & 1u) w32(dst + i, r32(src + i));
        else add32(dst + i, r32(src + i));
    }
}

/* 060892CE */
void nx_camera_set(u32 mode, u32 eye, u32 angles, u32 order, u32 offset)
{
    w32(0x0609709cu, order & 0xffffu);
    if (offset) store_vector(mode, 0x0609707cu, offset);
    if (eye) store_vector(mode, 0x06097088u, eye);
    if (angles) store_angles(mode, 0x06097094u, angles);
}

/* ---- vertex and face stages ---- */

/* 0608ED00: transform to view space and project. The third view coordinate
 * is replaced by 1 behind the camera and 0 when the vertex is unusable. */
static void project_vertices(u32 m, u32 src, u32 out, u32 scr, s32 n,
                             u32 focal, u32 slope, u32 clip)
{
    s32 fx = r32s(focal), fy = r32s(focal + 4u);
    s32 kx = r32s(slope), ky = r32s(slope + 4u);
    s32 znear = r32s(clip), zfar = r32s(clip + 4u);

    do {
        s32 z = (s32)((u32)dot3(m + 32u, src) + r32(m + 44u)), x, y, lim, q;
        int kill = 0;
        if (znear > z) { w32(out + 8u, 1u); goto next; }
        if (z > zfar) {
            if ((s32)((u32)z + (u32)zfar) > 0) { w32(out + 8u, 0u); goto next; }
            z = zfar;
        }
        w32(out + 8u, (u32)z);
        q = nx_div64((s64)((u64)(s64)fx << 32), z);
        x = (s32)((u32)dot3(m, src) + r32(m + 12u));
        w32(out, (u32)x);
        lim = fxmul(kx, z);
        kill = (s32)((u32)zfar << 2) > z;
        if (lim == 0 || (x <= lim && x > (s32)(0u - (u32)lim)))
            w16(scr, (u32)(s32)(((s64)x * q) >> 32));
        else if (kill) { w32(out + 8u, 0u); goto next; }
        else w16(scr, (u32)(x > lim ? -0x320 : 0x320));

        q = nx_div64((s64)((u64)(s64)fy << 32), z);
        y = (s32)((u32)dot3(m + 16u, src) + r32(m + 28u));
        w32(out + 4u, (u32)y);
        lim = fxmul(ky, z);
        if (lim == 0 || (y <= lim && y >= (s32)(0u - (u32)lim)))
            w16(scr + 2u, (u32)(s32)(((s64)y * q) >> 32));
        else if (kill) {
            w32(out + 8u, 0u);
            w16(scr + 2u, (u32)(s32)(((s64)y * q) >> 32));
        } else w16(scr + 2u, (u32)(y > lim ? -0x320 : 0x320));
next:
        src += 12u; out += 12u; scr += 4u;
    } while (--n);
}

static u32 light_level(const s32 nrm[3], u32 light)
{
    s64 t = (s64)nrm[0] * r32s(light) + (s64)nrm[1] * r32s(light + 4u) +
            (s64)nrm[2] * r32s(light + 8u);
    u32 v = (((u32)(t >> 16) + 0x10000u) * 16u) >> 16;
    return v < 32u ? v : 31u;
}

static void rotate_normal(u32 m, u32 v, s32 out[3])
{ out[0] = dot3(m, v); out[1] = dot3(m + 16u, v); out[2] = dot3(m + 32u, v); }

/* 0608EECE: light level per face; the high half is set for back faces. */
static void light_faces(u32 m, u32 faces, u32 normals, u32 out, u32 light,
                        s32 n, u32 verts)
{
    do {
        u32 v = verts + r16u(faces) * 12u, res;
        u32 z = r32(v + 8u);
        if (!z) { v = verts + r16u(faces + 2u) * 12u; z = r32(v + 8u); }
        if (z <= 1u) res = 0xffff0000u;
        else {
            s32 k[3];
            s64 t;
            rotate_normal(m, normals, k);
            res = light_level(k, light);
            t = (s64)k[0] * r32s(v) + (s64)k[1] * r32s(v + 4u) + (s64)k[2] * r32s(v + 8u);
            if ((s32)(t >> 16) >= 0) res |= 0xffff0000u;
        }
        w32(out, res);
        faces += 12u; normals += 12u; out += 4u;
    } while (--n);
}

/* 0608A308 */
void nx_stage_vertices(u32 job)
{
    s32 n = r32s(job);
    if (!n) return;
    project_vertices(r32(CTX + CTX_MTX), r32(job + 12u), r32(job + 24u), r32(job + 28u), n,
                     r32(CTX + CTX_FOCAL), r32(CTX + CTX_SLOPE), r32(CTX + CTX_CLIP));
    if (r32(job + 20u)) {                /* 0608EFB8: light level per vertex */
        u32 v = r32(job + 20u), out = r32(job + 36u);
        s32 i, k[3];
        for (i = 0; i < n; i++) {
            rotate_normal(r32(CTX + CTX_MTX), v + (u32)i * 12u, k);
            w32(out + (u32)i * 4u, light_level(k, r32(CTX + CTX_LIGHT)));
        }
    }
    if (r32(job + 40u)) {                /* 0608EE78: world positions */
        u32 m = r32(CTX + CTX_MTX2), v = r32(job + 12u), out = r32(job + 40u), r;
        s32 i;
        for (i = 0; i < n; i++, v += 12u, out += 12u)
            for (r = 0; r < 3u; r++)
                w32(out + r * 4u, (u32)dot3(m + r * 16u, v) + r32(m + r * 16u + 12u));
    }
}

/* 0608A376 */
void nx_stage_lighting(u32 job)
{
    if (r32(job + 4u))
        light_faces(r32(CTX + CTX_MTX), r32(job + 8u), r32(job + 16u), r32(job + 32u),
                    r32(CTX + CTX_LIGHT), r32s(job + 4u), r32(CTX + CTX_VERTS));
}

static int point_visible(u32 p)
{
    s32 x = r16s(p), y = r16s(p + 2u);
    return x >= r32s(WINDOW) && x <= r32s(WINDOW + 4u) &&
           y >= r32s(WINDOW + 8u) && y <= r32s(WINDOW + 12u);
}

static void swap32(u32 a, u32 b) { u32 t = r32(a); w32(a, r32(b)); w32(b, t); }

static u32 corner_distance(u32 p)
{
    s32 x = r16s(p), y = r16s(p + 2u);
    return (u32)(x * x) + (u32)(y * y);
}

/* Put a visible or near corner first, so VDP1 can stop early. The result is
 * the texture flip that keeps the picture unchanged (0608F360..0608F4CA). */
static u32 order_corners(u32 p)
{
    u32 pick, all = 0xffffffffu, any = 0, i;

    if (point_visible(p)) return 0;
    if (point_visible(p + 8u)) pick = 2;
    else if (point_visible(p + 4u)) pick = 1;
    else if (point_visible(p + 12u)) pick = 3;
    else {
        s32 best, d;
        for (i = 0; i < 4u; i++) {
            u32 y = (u32)(s32)r16s(p + i * 4u + 2u);
            all &= y; any |= y;
        }
        if ((all >> 16) == (any >> 16)) {
            for (i = 0; i < 4u; i++) w32(p + i * 4u, (u32)-128);
            return r32(WINDOW + 12u);    /* retail leaves this limit behind */
        }
        pick = 0;
        best = (s32)corner_distance(p);
        d = (s32)corner_distance(p + 4u);
        if (best > d) { pick++; best = d; }
        d = (s32)corner_distance(p + 8u);
        if (best > d) pick++;
        if (!pick) return 0;
    }
    if (pick == 2u) { swap32(p, p + 8u); swap32(p + 4u, p + 12u); return 0xc000u; }
    if (pick == 1u) { swap32(p, p + 4u); swap32(p + 8u, p + 12u); return 0x4000u; }
    swap32(p, p + 12u); swap32(p + 4u, p + 8u);
    return 0x8000u;
}

typedef struct { u32 kind, mode, clut, value; } Material;

static void emit_textured(u32 cmd, const Material *m, u32 value, u32 gouraud)
{
    u32 tex = r32(CTX + CTX_TEXTURES) + (value & 0x7ffu) * 10u, colr;
    w16(cmd, 0x1002u | ((value & 0xc000u) >> 10));
    w16(cmd + 8u, r16u(tex)); w16(cmd + 10u, r16u(tex + 2u));
    w16(cmd + 4u, (m->mode & 0xffffffc7u) | gouraud | r16u(tex + 4u) | r32(CTX + CTX_PMOD_TEX));
    colr = r16u(tex + 6u);
    if (m->clut == 8u) colr = colr * 4u + r32(CTX + CTX_CLUT);
    w16(cmd + 6u, colr);
}

static void emit_plain(u32 cmd, const Material *m, u32 colr, u32 gouraud)
{
    if (m->clut == 8u) colr = colr * 4u + r32(CTX + CTX_CLUT);
    w16(cmd + 6u, colr);
    w16(cmd, (r32(CTX + CTX_FLAGS) & 0xc000u) ? 0x1005u : 0x1004u);
    w16(cmd + 4u, m->mode | r32(CTX + CTX_PMOD_POLY) | gouraud);
}

/* Material of a face, with animated tiles resolved. Returns 0 to skip it. */
static int face_material(u32 job, u32 face, Material *m)
{
    u32 word, over = r32(job + 44u);

    if (over) { word = over & 0xffffu; m->value = (u32)((s32)over >> 16) & 0xffffu; }
    else { word = r16u(face + 8u); m->value = (u32)(s32)r16s(face + 10u); }
    m->kind = word >> 14;
    if (!over && m->kind == 1u && (m->value & 0x800u)) {
        u32 tile = 0x060747a8u + (m->value & 0x7ffu) * 16u;
        word = r16u(tile + 8u);
        m->value = (m->value & 0xc000u) ^ (u32)(s32)r16s(tile + 10u);
        if (r8s(tile + 2u) == 2) { w16(face + 10u, m->value); w16(face + 8u, word); }
        if (!m->value) return 0;
    }
    m->mode = (word & 0x7ffu) | 0x400u;
    m->clut = word & 0x38u;
    return 1;
}

/* 0608F040: build one VDP1 command per visible face and link it into the
 * depth bucket lists. */
void nx_stage_faces(u32 job)
{
    u32 face = r32(job + 4u), shade = r32(job + 8u), flags = r32(CTX + CTX_FLAGS);
    u32 verts = r32(CTX + CTX_VERTS), screen = r32(CTX + CTX_SCREEN);
    s32 left;

    for (left = r32s(job); left; left--, face += 12u, shade += 4u) {
        s32 lit = r32s(shade), bright = lit & 255, zs[4], sum = 0, zmin, zmax, key, far;
        s32 depth_light;
        int front = lit >= 0, i, over_y = 1, under_y = 1, over_x = 1, under_x = 1;
        u32 pt[4], cmd, n, slot, bucket, mode, value, flip;
        Material m;

        if (!front) {
            if (!(flags & 0x1000u)) continue;
            bright = 31 - bright;
        }
        for (i = 0; i < 4; i++) {
            s32 x, y;
            pt[i] = r32(screen + r16u(face + (u32)i * 2u) * 4u);
            x = (int16_t)(pt[i] >> 16); y = (int16_t)pt[i];
            if (r32s(WINDOW + 12u) >= y) over_y = 0;
            if (r32s(WINDOW + 8u) <= y) under_y = 0;
            if (r32s(WINDOW + 4u) >= x) over_x = 0;
            if (r32s(WINDOW) <= x) under_x = 0;
        }
        if (over_y || under_y || over_x || under_x) goto reject;
        for (i = 0; i < 4; i++) {
            zs[i] = r32s(verts + r16u(face + (u32)i * 2u) * 12u + 8u);
            sum = (s32)((u32)sum + (u32)zs[i]);
        }
        zmin = zmax = zs[0];
        for (i = 1; i < 4; i++) {
            if (zs[i] < zmin) zmin = zs[i];
            if (zs[i] > zmax) zmax = zs[i];
        }
        if (zmax >= 0 || !face_material(job, face, &m)) goto reject;

        mode = r32(job + 40u);
        mode = mode ? mode - 1u : (u32)(s32)r16s(face + 8u) & 0x3000u;
        key = mode == 0u ? zmin : mode == 0x1000u ? zmax : sum >> 2;
        far = (s32)(0x80000u + (u32)(sum >> 2));
        depth_light = far > 0 ? fxmul(far >> 3, (bright >> 1) + 17) : 0;
        if (key < r32s(job + 12u)) w32(job + 12u, (u32)key);
        if (r32s(job + 16u) < key) w32(job + 16u, (u32)key);
        bucket = 0;
        if (r32s(CTX + CTX_ZMIN) < key) {
            s32 d = (s32)((u32)key - r32(CTX + CTX_ZMIN)), sh = r32s(CTX + CTX_ZSHIFT);
            bucket = sh < 0 ? (u32)d : (u32)(sh > 31 ? (d < 0 ? -1 : 0) : d >> sh);
            if (r32(CTX + CTX_BUCKETS) <= bucket) bucket = r32(CTX + CTX_BUCKETS) - 1u;
        }
        slot = r32(job + 20u) + bucket * 4u;
        n = r32(job + 28u);
        w32(job + 28u, n + 1u);
        cmd = r32(job + 24u) + n * 32u;
        if (r16s(slot) == -1) w16(slot, n);
        else w16(r32(job + 24u) + (u32)(s32)r16s(slot + 2u) * 32u + 2u, n);
        w16(slot + 2u, n);
        for (i = 0; i < 4; i++) w32(cmd + 12u + (u32)i * 4u, pt[i]);
        flip = order_corners(cmd + 12u);
        w16(cmd + 28u, 0u);
        value = m.kind == 1u ? flip ^ m.value : m.value;

        switch (flags & 0x300u) {
        case 0x100u:
            if (m.kind == 1u) {
                if (r32(CTX + CTX_SHADES)) {
                    u32 table = r32(r32(CTX + CTX_SHADES)), out = r32(job + 32u);
                    u32 g = r16u(table + (u32)depth_light * 2u);
                    w16(cmd + 28u, r32(job + 36u));
                    add32(job + 36u, 1u); add32(job + 32u, 8u);
                    for (i = 0; i < 4; i++) w16(out + (u32)i * 2u, g);
                } else w16(cmd + 28u, (u32)depth_light + r32(CTX + CTX_GOURAUD));
                emit_textured(cmd, &m, value, 4u);
            } else if (m.kind == 2u) {
                u32 table = r32(r32(CTX + CTX_SHADES) + value * 4u);
                emit_plain(cmd, &m, (u32)(s32)r16s(table + (u32)depth_light * 2u), 0u);
            } else {
                u32 l = (u32)depth_light, c = 0x8000u;
                c += ((value & 31u) * l) >> 5;
                c += (((value & 0x3e0u) >> 5) * l) & 0x3e0u;
                c += ((((value & 0x7c00u) >> 10) * l) & 0x3e0u) << 5;
                emit_plain(cmd, &m, c, 0u);
            }
            break;
        case 0x200u: {
            u32 table = r32(CTX + CTX_SHADES) ? r32(r32(CTX + CTX_SHADES)) : 0x0608f8fcu;
            u32 out = r32(job + 32u), levels = r32(CTX + CTX_VLIGHT);
            w16(cmd + 28u, r32(job + 36u));
            add32(job + 36u, 1u); add32(job + 32u, 8u);
            for (i = 0; i < 4; i++) {
                s32 b = r32s(levels + r16u(face + (u32)i * 2u) * 4u);
                if (!front) b = 31 - b;
                w16(out + (u32)i * 2u, r16u(table + (u32)b * 2u));
            }
            if (m.kind == 1u) emit_textured(cmd, &m, value, 4u);
            else emit_plain(cmd, &m, value, 4u);
            break; }
        case 0u:
            if (m.kind == 1u) emit_textured(cmd, &m, value, 0u);
            else emit_plain(cmd, &m, value, 0u);
            break;
        default:
            break;
        }
        continue;
reject:
        w32(shade, 0xffffffffu);
    }
}

/* ---- models ---- */

/* 06089EAC: split one mesh into the two halves worked on in parallel. */
static void split_mesh(u32 mesh, u32 mtx, u32 mtx2, u32 wk)
{
    u32 ctx = r32(wk + 20u), a = r32(wk + 24u), b = r32(wk + 28u);
    u32 fa = r32(wk + 32u), fb = r32(wk + 36u);
    u32 nv = r16u(mesh + 4u), nf = r16u(mesh + 6u), hv = nv >> 1, hf = nf >> 1;

    w32(ctx + 68u, mtx); w32(ctx + 72u, mtx2);
    w32(ctx + 48u, r16u(mesh + 2u)); w32(ctx + 52u, r32(mesh + 28u));
    w32(a, hv); w32(a + 4u, hf); w32(b, nv - hv); w32(b + 4u, nf - hf);
    w32(fa, hf); w32(fb, nf - hf);
    w32(a + 8u, r32(mesh + 16u)); w32(b + 8u, r32(a + 8u) + hf * 12u);
    w32(fa + 4u, r32(a + 8u)); w32(fb + 4u, r32(b + 8u));
    w32(a + 12u, r32(mesh + 8u)); w32(b + 12u, r32(a + 12u) + hv * 12u);
    w32(a + 16u, r32(mesh + 20u)); w32(b + 16u, r32(a + 16u) + hf * 12u);
    w32(a + 24u, r32(wk + 4u)); w32(b + 24u, r32(a + 24u) + hv * 12u);
    w32(a + 28u, r32(wk + 8u)); w32(b + 28u, r32(a + 28u) + hv * 4u);
    w32(a + 32u, r32(wk + 12u)); w32(b + 32u, r32(a + 32u) + hf * 4u);
    w32(fa + 8u, r32(a + 32u)); w32(fb + 8u, r32(b + 32u));
    w32(a + 20u, 0u); w32(b + 20u, 0u);
    w32(a + 36u, 0u); w32(b + 36u, hv * 4u);
    w32(a + 40u, r32(wk + 16u));
    w32(b + 40u, r32(wk + 16u) ? r32(a + 40u) + hv * 12u : 0u);
}

/* 06089D4C: draw every mesh of a model with the given matrices. */
void nx_model_draw(u32 model, u32 mtx, u32 mtx2)
{
    enum { WK = 0x060969ac, PA = 0x060968cc, PB = 0x060968f8, FA = 0x06096924, FB = 0x06096954 };
    u32 mesh;

    for (mesh = r32(model + 24u); mesh; mesh = r32(mesh + 36u)) {
        u32 sort = 0, over = 0, attr = r16u(model + 10u);
        split_mesh(mesh, mtx, mtx2, WK);
        nx_stage_vertices(PB); nx_stage_vertices(PA);
        nx_stage_lighting(PB); nx_stage_lighting(PA);
        if (attr & 0x8000u) sort = (attr & 0x3000u) + 1u;
        w32(FB + 40u, sort); w32(FA + 40u, sort);
        if (attr & 0x800u) over = r32(0x06096800u + ((attr >> 5) & 0x3fu) * 4u);
        w32(FA + 44u, over); w32(FB + 44u, over);
        nx_stage_faces(FB); nx_stage_faces(FA);
        if (r32(model + 44u)) {
            u32 kind = r32(model + 48u) & 0xff000000u;
            if (!kind) nx_call(r32(model + 44u), model, r32(WK + 8u), r32(WK + 4u), r32(WK + 12u));
            else if (kind == 0x1000000u) nx_call(r32(model + 44u), model, mtx2, 0u, 0u);
        }
        w32(0x060970c0u, r32s(FA + 12u) < r32s(FB + 12u) ? r32(FA + 12u) : r32(FB + 12u));
        w32(0x060970c4u, r32s(FA + 16u) > r32s(FB + 16u) ? r32(FA + 16u) : r32(FB + 16u));
    }
}

/* 06089A80: place a model, its children and its siblings. Drawing runs one
 * model behind, because retail lets the matrix unit work in the meantime. */
void nx_model_tree(u32 model)
{
    for (; model; model = r32(model + 28u)) {
        u32 m, side;
        nx_mtx_push(MODEL_STACK);
        m = r32(MODEL_STACK + 4u);
        unit_translate(m, r32s(model + 12u), r32s(model + 16u), r32s(model + 20u));
        unit_rotate_all(m, r16u(model + 2u), r16s(model + 4u), r16s(model + 6u), r16s(model + 8u));
        if (r32(0x060971d8u)) {
            side = (r8u(0x060971d7u) ^ 1u) * 48u;
            nx_model_draw(r32(0x06097110u), 0x06097114u + side, 0x06097174u + side);
        }
        side = r8u(0x060971d7u) * 48u;
        nx_mtx_mul(0x060969d4u, m, 0x06097114u + side);
        copy_matrix(0x06097174u + side, m);
        w32(0x060971d8u, 1u);
        w32(0x060971d4u, r32(0x060971d4u) ^ 1u);
        w32(0x06097110u, model);
        if (r32(model + 32u)) nx_model_tree(r32(model + 32u));
        nx_mtx_pop(MODEL_STACK);
    }
}

/* 06089964: depth range of this frame, taken from the previous one. */
void nx_depth_range(void)
{
    enum { FA = 0x06096924, FB = 0x06096954 };
    u32 span, i, bit = 0x80000000u;
    s32 shift;

    if (r32(0x060970d4u)) { w32(0x060970c8u, r32(0x060970b8u)); w32(0x060970ccu, r32(0x060970bcu)); }
    else { w32(0x060970c8u, r32(0x060970c0u)); w32(0x060970ccu, r32(0x060970c4u)); }
    w32(0x060970c0u, 0x7fffffffu); w32(0x060970c4u, 0x80000000u);
    span = r32(0x060970ccu) - r32(0x060970c8u);
    for (i = 0; i < 32u; i++) { span <<= 1; if (span & bit) break; }
    shift = (s32)(r32(0x060970d8u) - i + 17u);
    w32(0x060970dcu, shift < 0 ? 0u : (u32)shift);
    w32(CTX + 64u, 0x06097070u);
    w32(CTX + CTX_ZMIN, r32(0x060970c8u)); w32(CTX + CTX_ZSHIFT, r32(0x060970dcu));
    w32(CTX + CTX_BUCKETS, r16u(0x060970d0u));
    w32(CTX + CTX_PMOD_TEX, r32(0x060970e4u)); w32(CTX + CTX_PMOD_POLY, r32(0x060970e8u));
    w32(CTX + CTX_FOCAL, 0x060970ecu); w32(CTX + CTX_SLOPE, 0x060970f4u);
    w32(CTX + CTX_CLIP, 0x060970fcu);
    w32(CTX + CTX_TEXTURES, r32(0x060951b4u)); w32(CTX + CTX_CLUT, r16u(0x060951ecu));
    w32(CTX + CTX_VERTS, r32(0x060970a4u)); w32(CTX + CTX_SCREEN, r32(0x060970a8u));
    w32(CTX + CTX_VLIGHT, r32(0x060970acu));
    for (i = 0; i < 2u; i++) {
        u32 p = i ? FB : FA, q = 0x060951d4u + i * 12u;
        w32(p + 12u, r32(0x060970c0u)); w32(p + 16u, r32(0x060970c4u));
        w32(p + 20u, r32(q)); w32(p + 24u, r32(q + 4u)); w32(p + 28u, r32(q + 8u));
    }
}

/* 060894D0: draw a model tree with the current camera and light. */
void nx_scene_draw(u32 model)
{
    enum { FA = 0x06096924, FB = 0x06096954 };
    u32 side;

    if (r32(0x060951b0u)) {
        w32(0x060951b0u, 0u);
        w32(0x060968b8u, (u32)(s32)r16s(0x06095234u + r32(0x06095204u) * 16u) & 0xffffu);
        w32(FA + 32u, r32(0x06097108u)); w32(FA + 36u, r32(0x060968b8u) + 32u);
        w32(FB + 32u, r32(0x0609710cu)); w32(FB + 36u, r32(FA + 36u) + r32(0x06097104u));
    }
    if (r32(0x06097058u)) {
        w32(0x06097058u, 0u);
        nx_camera_update();
        nx_depth_range();
    }
    w32(0x060971d8u, 0u); w32(0x060971d4u, 0u);
    nx_model_tree(model);
    side = (r8u(0x060971d7u) ^ 1u) * 48u;
    nx_model_draw(r32(0x06097110u), 0x06097114u + side, 0x06097174u + side);
    w32(0x060951dcu, r32(FA + 28u)); w32(0x060951e8u, r32(FB + 28u));
}

/* 06088F70: reciprocal square root by three Newton steps. */
static s32 inverse_root(s32 v)
{
    s32 scale = 0, i, r = 0x10000;
    if (v <= 0) return 0;
    while (v >= 0x10000) { v >>= 2; scale++; }
    while (v <= 0x4000) { v <<= 2; scale--; }
    for (i = 0; i < 3; i++) r = fxmul(0x30000 - fxmul(fxmul(r, r), v), r) >> 1;
    return scale < 0 ? (s32)((u32)r << -scale) : r >> scale;
}

/* 06088E3C: normal of the plane through three points. */
void nx_face_normal(s32 scale, u32 a, u32 b, u32 c, u32 out)
{
    s32 u[3], v[3], n[3], sum, sign = scale < 0 ? -1 : 1;
    u32 i;
    if (scale < 0) scale = -scale;
    for (i = 0; i < 3u; i++) {
        u[i] = fxmul(scale, r32s(b + i * 4u) - r32s(a + i * 4u));
        v[i] = fxmul(scale, r32s(c + i * 4u) - r32s(b + i * 4u));
    }
    n[0] = fxmul(v[1], u[2]) - fxmul(v[2], u[1]);
    n[1] = fxmul(v[2], u[0]) - fxmul(v[0], u[2]);
    n[2] = fxmul(v[0], u[1]) - fxmul(v[1], u[0]);
    sum = fxmul(n[0], n[0]) + fxmul(n[1], n[1]) + fxmul(n[2], n[2]);
    sum = inverse_root(sum < 0x41 ? 0x41 : sum) * sign;
    for (i = 0; i < 3u; i++) w32(out + i * 4u, (u32)fxmul(sum, n[i]));
}
