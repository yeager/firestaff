/* Creature models: loading, posing, moving textures and hit points
 * (yam/monsobj.c, yam/textanm.c). */

#include "nexus_v1_play_internal.h"
#include "nexus_v1_play_platform.h"

enum { TEXTURE = 0x0607a2fc, MODEL_COUNT = 0x0607a300, MODELS = 0x0607a304, MODEL = 0x28,
       POSES = 0x0607a584, POSE = 0x26c, POSE_COUNT = 32, HEADER = 0x0607f304, BUFFER = 0x06075900,
       GLOWS = 0x06079d54, GLOW_USED = 0x06079d64, GLOW_KEY = 0x06096800, GLOW_TEXTURE = 0x06079d50,
       /* node */ NODE = 0x34, MESH = 0x18, NEXT = 0x1c, CHILD = 0x20, HOOK = 0x2c };

typedef void (*Each)(u32 node, u32 arg);

/* 060339A8 */
static void each(u32 node, Each f, u32 arg)
{
    for (; node; node = r32(node + NEXT)) {
        f(node, arg);
        if (r32(node + CHILD)) each(r32(node + CHILD), f, arg);
    }
}

/* 060339DC: part of a model by number. */
u32 nx_node_find(u32 node, u32 number)
{
    u32 found;
    for (; node; node = r32(node + NEXT)) {
        if (r16u(node) == number) return node;
        if (r32(node + CHILD) && (found = nx_node_find(r32(node + CHILD), number)) != 0) return found;
    }
    return 0;
}

/* ---- textures that move ---- */

static int moving(u32 track, u32 poly)
{ return r16u(track + 14u) == (r16u(poly + 10u) & 0x3000u) && (r16u(poly + 8u) & 0xc000u) == 0x4000u; }

/* 0602DC2C: next picture of a track. */
void nx_film_run(u32 t, s32 ticks)
{
    u32 at, was, now, p;
    if (!(r32(t) & 2u)) return;
    add32(t + 8u, (u32)ticks);
    at = r32(t + 16u);
    now = was = r16u(at);
    while ((s32)r16u(at + 2u) < r32s(t + 8u)) {
        u32 next = at + 4u;
        add32(t + 8u, 0u - r16u(at + 2u));
        if (r16u(next) != 0xfffeu) { at = next; if (r16u(next) == 0xffffu) at = r32(r32(t + 4u) * 4u + r32(r32(t + 20u) + 0x24u)); }
        now = r16u(at);
    }
    w32(t + 16u, at);
    if (now & 0xc000u) nx_failed();
    if (was == now) return;
    for (p = r32(t + 24u) + 14u; r16s(p + 8u); p += 12u)
        if (moving(t, p)) w16(p + 10u, r16u(t + 14u) | (r16u(p + 10u) & 0xc000u) | now);
}

/* 0602DCF2 */
void nx_film_init(u32 t, u32 pose, u32 polys)
{
    nx_fill(t, 0, 0x1c);
    w32(t, 1); w32(t + 24u, polys); w32(t + 20u, r32(pose + 20u));
}

/* 0602DD1E: stop a track; the first picture comes back. */
void nx_film_stop(u32 t)
{
    u32 p;
    if (!(r32(t) & 2u)) return;
    for (p = r32(t + 24u) + 14u; r16s(p + 8u); p += 12u)
        if (moving(t, p)) w16(p + 10u, r16u(t + 12u) | (r16u(p + 10u) & 0xc000u));
    w16(r32(t + 24u) + 8u + ((r16u(t + 14u) >> 12) - 1u) * 2u, 0);
    w32(t, r32(t) & ~2u);
}

/* 0602DD9E: start one. */
void nx_film_start(u32 t, u32 which)
{
    u32 p, n = 0;
    s32 i;
    if (r32s(r32(t + 20u) + 0x20u) <= (s32)which) nx_failed();
    if ((r32(t) & 2u) && r32(t + 4u) == which) return;
    nx_film_stop(t);
    for (i = 0; i < 3 && r16s(r32(t + 24u) + 8u + (u32)i * 2u); i++) ;
    if (i > 2) nx_failed();
    w16(t + 14u, (u32)(i + 1) << 12);
    w32(t + 4u, which);
    w32(t + 16u, r32(which * 4u + r32(r32(t + 20u) + 0x24u)));
    w32(t + 8u, 0);
    w16(t + 12u, r16u(r32(t + 16u)) & 0xfffu);
    w32(t, r32(t) | 2u);
    w16(r32(t + 24u) + 8u + (u32)i * 2u, 1);
    for (p = r32(t + 24u) + 14u; r16s(p + 8u); p += 12u)
        if (r16u(t + 12u) == (r16u(p + 10u) & 0x3fffu) && (r16u(p + 8u) & 0xc000u) == 0x4000u) {
            n++;
            w16(p + 10u, r16u(p + 10u) | r16u(t + 14u));
        }
    if (!n) nx_failed();
}

/* 0602DEAA */
void nx_films_stop(u32 pose) { u32 i; for (i = 0; i < 9u; i++) nx_film_stop(pose + 0x34u + i * 0x1cu); }

/* ---- a texture over a whole part: death, stone ---- */

/* 0602DFD8 */
void nx_glow_free(u32 node)
{
    u32 v = r16u(node + 10u);
    if (v & 0x800u) add16(GLOW_USED + (v >> 5 & 0x1fu) * 2u, 0xffff);
    w16(node + 10u, 0);
}

/* 0602E048 */
void nx_glow_start(u32 pose, u32 node, u32 kind)
{
    if ((s32)kind > 3 || !r32(pose + 4u)) nx_failed();
    w8(node + 0x28u, 1u | (kind << 1 & 6u));
    w8(node + 0x29u, 0xff);
    nx_films_stop(pose);
    w32(pose, r32(pose) | 0x80u);
}

static void glow_end(u32 node, u32 arg)
{
    (void)arg;
    if (r8u(node + 0x28u) & 1u) { w8(node + 0x28u, 0); nx_glow_free(node); }
}

/* 0602E0D4 */
void nx_glows_stop(u32 pose)
{
    if (!r32(pose + 4u)) nx_failed();
    each(r32(pose + 4u), glow_end, 0);
    w32(pose, r32(pose) & ~0x80u);
}

/* 0602E118: next picture over a part; pictures in use are counted. */
void nx_glow_run(u32 node, u32 ticks)
{
    u32 f, seq, i, k, key, v;
    s32 left;
    if (!node) { nx_failed(); return; }
    f = r8u(node + 0x28u);
    if (!(f & 1u)) return;
    i = f >> 3;
    seq = r32(GLOWS + (f >> 1 & 3u) * 4u) + i * 6u;
    if (r8u(node + 0x29u) == 0xffu) { w8(node + 0x29u, r8u(seq)); return; }
    if (r8u(node + 0x29u) == 0xfeu) return;
    left = (s32)r8u(node + 0x29u) - r32s(ticks);
    while (left <= 0) {
        i++; seq += 6u;
        if (i > 0x1fu || r8u(seq) == 0xfeu) { w8(node + 0x29u, 0xfe); return; }
        w8(node + 0x28u, (r8u(node + 0x28u) & 7u) | i << 3);
        left += (s32)r8u(seq);
    }
    w8(node + 0x29u, (u32)left);
    v = r16u(seq + 4u) & 0xcfffu; key = r16u(seq + 2u);
    if ((v & 0xc000u) == 0x4000u) key &= 0x3fffu;
    key = key << 16 | v;
    for (k = 0; k < 32u; k++) if (r16s(GLOW_USED + k * 2u) && r32(GLOW_KEY + k * 4u) == key) break;
    if (k == 32u) {
        for (k = 0; k < 32u && r16s(GLOW_USED + k * 2u); k++) ;
        if (k == 32u) return;
        w32(GLOW_KEY + k * 4u, key);
    }
    nx_glow_free(node);
    w16(node + 10u, k * 0x20u + 0x800u);
    add16(GLOW_USED + k * 2u, 1);
}

/* 0602E238: eight pictures of 32 by 32 dots from a file. */
void nx_glow_load(u32 name, u32 kind, u32 clut)
{
    u32 list = nx_high_cleared(nx_file_size(name) + 0xb4u), raw = list + 0xb4u, seq = r32(0x0604b5f4u + kind * 4u), i;
    if (!list) nx_failed();
    if (r32s(nx_file_load(name, raw)) < 0) nx_failed();
    w16(raw + 6u, 0);
    nx_clut_load(clut, raw + 6u);
    for (i = 0; i < 8u; i++, seq += 6u) {
        u32 t = list + i * 20u;
        w16(t, r32(GLOW_TEXTURE)); w16(t + 2u, 8); w16(t + 4u, clut); w16(t + 6u, 0x20); w16(t + 8u, 0x20);
        w32(t + 12u, raw + 0x26u + i * 0x226u);
        w32(t + 16u, 0);
        w8(seq, 8); w16(seq + 4u, 0x4008); w16(seq + 2u, r16u(t));
        add32(GLOW_TEXTURE, 1);
    }
    w16(list + 160u, 0xffff);
    w8(seq, 0xfe);
    nx_textures_load(list);
    nx_high_give(list);
    w32(GLOWS + kind * 4u, r32(0x0604b5f4u + kind * 4u));
}

/* 0602E208 */
void nx_glows_load(void) { nx_glow_load(0x06047534u, 0, 0xc0 - 2); nx_glow_load(0x06047540u, 1, 0xc0 - 1); }

/* 0602DEF4 */
void nx_glows_boot(void) { w32(GLOW_TEXTURE, 0x300); nx_glows_load(); }

/* ---- models ---- */

/* 06089582: a list of textures; 20 bytes each. */
void nx_textures_load(u32 p)
{
    for (; r16u(p) != 0xffffu; p += 20u) {
        nx_texture_load((u32)r16s(p), (u32)r16s(p + 2u), (u32)r16s(p + 4u), (u32)r16s(p + 6u), (u32)r16s(p + 8u), r32(p + 12u));
        if (r32(p + 16u)) nx_clut_load((u32)r16s(p + 4u), r32(p + 16u));
    }
}

/* 06033390: read the file of a creature: head and motions, then textures. */
u32 nx_model_read(u32 kind, u32 head, u32 rest)
{
    char name[32];
    u32 at = r32(kind * 4u + 0x0604b844u), i, file, size, n, h;
    for (i = 0; i < 31u && r8u(at + i); i++) name[i] = (char)r8u(at + i);
    name[i] = 0;
    file = nx_platform_file_open(name);
    if (!file) return 0;
    size = nx_platform_file_size(file);
    if (!nx_platform_file_read(file, 0, HEADER, 0x800)) return 0;
    n = r32(HEADER + 0x24u);
    h = nx_high_cleared(n);
    if (!nx_platform_file_read(file, 0, h, n) || !nx_platform_file_read(file, n & ~0x7ffu, r32(BUFFER), size - n)) return 0;
    w32(head, h); w32(rest, r32(BUFFER));
    return 1;
}

/* 0603351C */
void nx_mesh_fix(u32 base, u32 m)
{
    u32 i, p;
    w16(m + 2u, (r16u(m + 2u) & 0x3cffu) | 0x100u);
    for (i = 8; i < 24u; i += 4u) add32(m + i, base);
    for (i = 0, p = r32(m + 16u); i < r16u(m + 6u); i++, p += 12u)
        if ((r16u(p + 8u) & 0xc000u) == 0x4000u)
            w16(p + 10u, (r16u(p + 10u) & 0xc000u) | ((r16u(p + 10u) & 0x3fffu) + r16u(TEXTURE + 2u)));
}

/* 060335CE: offsets in the parts become addresses. */
void nx_nodes_fix(u32 base, u32 off)
{
    while (off) {
        u32 n = off + base, m = r32(n + MESH) + base, k;
        w32(n + MESH, m);
        nx_mesh_fix(base, m);
        if (!r32(n + 0x30u)) { w16(m + 24u, 0); w16(m + 26u, 0); }
        else {
            k = r32(n + 0x30u) + base;
            w32(m + 24u, k);
            add32(r32(k + 16u) ? 0x0607fb04u : 0x0607fb08u, 1);
            w32(n + 0x30u, 0);
        }
        if (r32(n + CHILD)) { nx_nodes_fix(base, r32(n + CHILD)); add32(n + CHILD, base); }
        off = r32(n + NEXT);
        if (off) w32(n + NEXT, off + base);
    }
}

/* 06033694: its textures get their numbers. */
void nx_model_textures(u32 t)
{
    u32 p, base = r32(TEXTURE);
    s32 last = (s32)base;
    for (p = r32(t + 0x1cu) + t; r16u(p) != 0xffffu; p += 20u) {
        if (r32(p + 16u)) nx_failed();
        w16(p, r16u(p) + base);
        if (last <= (s32)r16u(p)) last = (s32)r16u(p);
        add32(p + 12u, t);
    }
    nx_textures_load(r32(t + 0x1cu) + t);
    w32(TEXTURE, (u32)last + 1u);
    if (last + 1 >= 0x400) nx_failed();
}

/* 0603374E */
u32 nx_model_fix(u32 kind, u32 h)
{
    (void)kind;
    if (r32(h) != 0x444d4446u) nx_failed();
    nx_nodes_fix(h, r32(h + 0x1cu));
    nx_model_textures(r32(h + 0x24u) + h);
    return r32(h + 0x1cu) + h;
}

/* 06033788: model of a kind of creature, loaded when it is new. */
u32 nx_model(u32 kind)
{
    u32 i, k, n = r32(MODEL_COUNT), t, h, rest, m, tracks = 0;
    if (r32(0x06079e48u)) return 0;
    for (i = 0; (s32)i < (s32)n; i++) if (r32(MODELS + i * MODEL + 4u) == kind) return i;
    if ((s32)n > 15) nx_failed();
    t = nx_push(8);
    if (!nx_model_read(kind, t, t + 4u)) { nx_failed(); nx_pop(8); return 0; }
    h = r32(t); rest = r32(t + 4u);
    nx_pop(8);
    if (!r32(h + 0x20u) || !r32(h + 0x24u)) nx_failed();
    m = r32(h + 0x20u) + h;
    for (i = 0; (s32)i < r32s(m + 8u); i++) {
        add32(m + 16u + i * 4u, m);
        for (k = r32(m + 16u + i * 4u); r32(k) && r32(k) != 0xffffffffu; k += 4u) {
            add32(k, m);
            add32(r32(k) + 4u, r32(k));
        }
    }
    w32(h + 0x24u, rest - h);
    k = MODELS + (u32)sx(n * MODEL);
    nx_fill(k, 0, MODEL);
    w16(k + 28u, r16u(TEXTURE + 2u));
    w32(k, nx_model_fix(kind, h));
    w32(k + 4u, kind); w32(k + 8u, h); w32(k + 12u, r32(h + 0x20u) + h); w32(k + 16u, rest);
    if (r32(rest + 0x20u)) {
        u32 from = rest + r32(rest + 0x20u);
        w32(k + 20u, from);
        tracks = nx_low_take(r32(from));
        nx_memmove(tracks, from, r32(from));
    }
    w32(k + 24u, r16u(h + 0x2au));
    add32(MODEL_COUNT, 1);
    if (tracks) {
        u32 to = nx_high_take(r32(tracks)), p;
        w32(k + 20u, to);
        nx_memmove(to, tracks, r32(tracks));
        w32(k + 32u, r32(to + 4u)); w32(k + 36u, to + 8u);
        for (i = 0; (s32)i < r32s(k + 32u); i++) {
            add32(to + 8u + i * 4u, r32(k + 20u));
            for (p = r32(to + 8u + i * 4u); r16u(p) != 0xffffu && r16u(p) != 0xfffeu; p += 4u) add16(p, r16u(k + 28u));
        }
        nx_low_give(tracks);
    }
    return r32(MODEL_COUNT) - 1u;
}

/* ---- one creature's own copy ---- */

/* 06033A48 */
void nx_pose_free(u32 p)
{
    if (r32(p + 4u)) nx_high_give(r32(p + 4u));
    if (r32(p + 0x25cu)) nx_high_give(r32(p + 0x25cu));
    if (r32(p + 0x30u)) nx_high_give(r32(r32(p + 0x30u) + 4u));
    if (r32(p) & 0x80u) nx_glows_stop(p);
    nx_fill(p, 0, POSE);
}

/* 06033A92 */
static void copy_nodes(u32 to, u32 n, u32 *used)
{
    while (n) {
        u32 d = (*used)++ * NODE + to;
        nx_copy(d, n, NODE);
        if (r32(n + CHILD)) { w32(d + CHILD, *used * NODE + to); copy_nodes(to, r32(n + CHILD), used); }
        n = r32(n + NEXT);
        if (n) w32(d + NEXT, *used * NODE + to);
    }
}

/* 06033B08 */
static void copy_meshes(u32 to, u32 n, u32 *used)
{
    for (; n; n = r32(n + NEXT)) {
        u32 d = (*used)++ * 0x28u + to;
        nx_copy(d, r32(n + MESH), 0x28);
        w32(n + MESH, d);
        if (r32(n + CHILD)) copy_meshes(to, r32(n + CHILD), used);
    }
}

/* 06033B78, 06033BBC */
static void copy_polys(u32 n, u32 at)
{
    u32 m = r32(n + MESH), to = r32(at);
    nx_copy(to, r32(m + 16u), r16u(m + 6u) * 12u);
    w32(m + 16u, to);
    w32(at, to + r16u(m + 6u) * 12u);
}
static void count_polys(u32 n, u32 at) { add32(at, r16u(r32(n + MESH) + 6u)); }

/* 06033BCA: points on the parts: 1 strikes, 0 is struck. */
static void hook(u32 n, u32 arg)
{
    u32 k = r32(r32(n + MESH) + 24u), p, a, b = 0;
    if (!k) return;
    if (r32(k + 16u) == 1u) { w32(n + HOOK, 0x06034498u); w32(n + 0x30u, arg | 0x1000000u); }
    if (r32(k + 16u) || !r32(k + 12u)) return;
    w32(n + HOOK, 0x06034652u); w32(n + 0x30u, arg | 0x1000000u);
    p = (u32)sx((arg >> 16 & 0xffu) * POSE) + POSES;
    if (r16s(p + 0x22u) > 4) nx_failed();
    a = p + 0x88u + (u32)(int8_t)(r8s(p + 0x23u) * 24);
    nx_vec_clear(a);
    w32(a + 12u, r32(k + 12u)); w32(a + 20u, 0);
    if (r16s(p + 0x22u)) { b = p + 0x88u + (u32)(int8_t)((r8s(p + 0x23u) - 1) * 24); w32(b + 20u, a); }
    w32(a + 16u, b);
    add16(p + 0x22u, 1);
}

/* 06033D94 */
void nx_pose_make(u32 p, u32 model)
{
    u32 k = MODELS + (u32)sx(model * MODEL), nodes, meshes, used = 0, t;
    nx_fill(p, 0, POSE);
    w32(p + 24u, model); w32(p + 20u, k); w32(p, 0x20); w32(p + 4u, r32(k));
    if (r32s(k + 24u) > 0x27) nx_failed();
    nodes = nx_high_cleared(r32(k + 24u) * NODE);
    if (!nodes) nx_failed();
    w32(p + 4u, nodes);
    copy_nodes(nodes, r32(k), &used);
    if (used != r32(k + 24u)) nx_failed();
    meshes = nx_high_cleared(r32(k + 24u) * 0x28u);
    if (!meshes) nx_failed();
    w32(p + 0x25cu, meshes);
    used = 0;
    copy_meshes(meshes, nodes, &used);
    if (used != r32(k + 24u)) nx_failed();
    if (r32(k + 20u)) {
        u32 polys;
        t = nx_push(4);
        w32(t, 0);
        each(r32(p + 4u), count_polys, t);
        polys = nx_high_cleared((r32(t) + 1u) * 12u + 0x1cu);
        if (!polys) nx_failed();
        w32(p + 0x30u, polys);
        w32(polys, r32(t)); w32(polys + 4u, polys);
        w32(t, polys + 14u);
        each(r32(p + 4u), copy_polys, t);
        nx_pop(4);
        nx_film_init(p + 0x34u, p, polys); nx_film_init(p + 0x50u, p, polys); nx_film_init(p + 0x6cu, p, polys);
    }
    nx_pose_motion(p, 0, 0);
}

/* 06033CAC */
u32 nx_pose_new(u32 model, u32 body)
{
    u32 i, p;
    for (i = 0, p = POSES; i < POSE_COUNT && r32(p); i++, p += POSE) ;
    if (i == POSE_COUNT) { nx_failed(); return 0; }
    nx_fill(p, 0, POSE);
    nx_pose_make(p, model);
    w16(p + 0x22u, 0);
    each(r32(p + 4u), hook, i << 16 | (u32)sx(body));
    w16(p + 0x24u, r16u(p + 0x22u));
    w16(p + 0x22u, 0);
    return p;
}

/* 06033D1E */
void nx_poses_free(void)
{
    u32 i;
    for (i = 0; i < POSE_COUNT; i++) if (r32(POSES + i * POSE)) nx_pose_free(POSES + i * POSE);
}

/* 06033F3A, 06033F58: angles of a part from and to a frame. */
static void take_frame(u32 n, u32 frame) { nx_copy(n + 4u, frame + 20u + r16u(n) * 8u, 8); }
static void keep_frame(u32 n, u32 frame) { nx_copy(frame + 20u + r16u(n) * 8u, n + 4u, 8); }

/* 06033F7E: start a motion, from its first frame or in some ticks from where
 * the parts are. */
void nx_pose_motion(u32 p, u32 motion, s32 ticks)
{
    u32 f, n = r32(p + 4u);
    if (r32s(r32(r32(p + 20u) + 12u) + 8u) <= (s32)motion) nx_failed();
    w32(p + 8u, motion);
    w32(p, ticks ? 0x25 : 0x21);
    w32(p + 40u, r32(motion * 4u + r32(r32(p + 20u) + 12u) + 16u));
    w16(p + 28u, 0);
    if (!ticks) {
        f = r32(r32(p + 40u));
        w32(p + 44u, f);
        each(n, take_frame, f);
        nx_copy(n + 12u, f + 8u, 12);
    } else {
        f = p + 0x100u;
        w32(p + 44u, f);
        w16(p + 28u, 0xffff);
        w16(f, (u32)ticks); w16(f + 2u, 0); w32(f + 4u, 0);
        each(n, keep_frame, f);
        nx_copy(f + 8u, n + 12u, 12);
    }
    w32(p + 12u, 0);
    w8(p + 30u, 0);
}

static u32 between(u32 from, u32 to, s32 t)
{
    u32 d = (to - from) & 0xffffu;
    return d > 0x8000u ? from - (u32)fxmul((s32)((0u - d) & 0xffffu), t) : from + (u32)fxmul((s32)d, t);
}

/* 06034048: angles between two frames, the short way. */
static void turn_part(u32 n, u32 k)
{
    u32 a = r32(k + 4u) + 20u + r16u(n) * 8u, b = r32(k + 8u) + 20u + r16u(n) * 8u, i;
    for (i = 0; i < 6u; i += 2u) w16(n + 4u + i, between(r16u(a + i), r16u(b + i), r32s(k)));
}

/* What a frame asks for: 2 marks, 3 a sound or strike, 4 moving textures, 5 a glow. */
static void frame_events(u32 p, u32 e)
{
    u32 i, v;
    while (r8u(e) != 0xffu) {
        switch (r8u(e++)) {
        case 2:
            if (r8u(e) > 3u) nx_failed();
            w8(p + 30u + r8u(e), r8u(e + 1u));
            e += 2u;
            break;
        case 3:
            if (r32(p) & 0x200u) break;             /* as in the original, the number is then read as an event */
            if (r32(p + 0x258u)) nx_creature_sound(r32(p + 0x258u), r8u(e));
            e++;
            break;
        case 4:
            v = r8u(e++);
            for (i = 0; i < 3u; i++) {
                u32 t = p + 0x34u + i * 0x1cu;
                if (!v) { if (r32(t + 4u) == r8u(e)) { nx_film_stop(t); break; } }
                else if (!(r32(t) & 2u)) { nx_film_start(t, r8u(e)); break; }
            }
            e++;
            break;
        case 5:
            v = nx_node_find(r32(p + 4u), r8u(e) & 63u);
            if (v) nx_glow_start(p, v, r8u(e) >> 6);
            e++;
            break;
        default: break;
        }
    }
}

/* 06034148: a creature's motion goes on. */
void nx_pose_run(u32 p, s32 ticks)
{
    u32 f = r32(p + 44u), next, list, i, k, n;
    w32(p, r32(p) & ~8u);
    add32(p + 12u, (u32)ticks);
    w16(p + 0x22u, 0);
    while (r32s(p + 12u) > r16s(f)) {
        add32(p + 12u, 0u - (u32)r16s(f));
        add16(p + 28u, 1);
        list = r32(p + 40u);
        f = r32((u32)(r16s(p + 28u) * 4) + list);
        if ((s32)f < 0) { w16(p + 28u, 0); f = r32(list); w32(p, r32(p) | 8u); }
        else if (!f) { add16(p + 28u, 0xffff); f = r32((u32)(r16s(p + 28u) * 4) + list); w32(p, r32(p) | 16u); }
        if (r16s(f + 2u)) frame_events(p, r32(f + 4u));
    }
    w32(p + 44u, f);
    list = r32(p + 40u);
    next = r32((u32)(r16s(p + 28u) * 4) + list + 4u);
    if ((s32)next < 0) next = r32(list);
    else if (!next) next = r32((u32)(r16s(p + 28u) * 4) + list);
    if (!(r32(p) & 0x200u)) {
        s32 t = fxdiv((s32)(r32(p + 12u) << 16), r16s(f) << 16);
        n = r32(p + 4u);
        for (i = 0; i < 12u; i += 4u) w32(n + 12u + i, r32(f + 8u + i) + (u32)fxmul((s32)(r32(next + 8u + i) - r32(f + 8u + i)), t));
        k = nx_push(12);
        w32(k, (u32)t); w32(k + 4u, f); w32(k + 8u, next);
        each(n, turn_part, k);
        nx_pop(12);
    }
    for (i = 0; i < 3u; i++) if (r32(p + 0x34u + i * 0x1cu)) nx_film_run(p + 0x34u + i * 0x1cu, ticks);
    if (r32(p) & 0x80u) {
        k = nx_push(4);
        w32(k, (u32)ticks);
        each(r32(p + 4u), nx_glow_run, k);
        nx_pop(4);
    }
    w32(p, r32(p) & ~3u);
}

/* ---- points that strike and are struck ---- */

/* 06088DAC: a point through a matrix. */
void nx_mtx_point(u32 m, u32 v, u32 to)
{
    u32 i, r[3];
    for (i = 0; i < 3u; i++)
        r[i] = r32(m + i * 16u + 12u) + (u32)(((s64)r32s(v) * r32s(m + i * 16u) + (s64)r32s(v + 4u) * r32s(m + i * 16u + 4u) +
                                              (s64)r32s(v + 8u) * r32s(m + i * 16u + 8u)) >> 16);
    for (i = 0; i < 3u; i++) w32(to + i * 4u, r[i]);
}

static void point_of(u32 k, u32 m, int moved, u32 to)
{
    u32 v = nx_push(12);
    nx_vec_clear(v);
    if (moved) nx_copy(v, k, 12);
    nx_mtx_point(m, v, to);
    nx_pop(12);
}

/* 06034498: a striking part is drawn: does it reach the party, or fly. */
void nx_hook_strike(u32 n, u32 m)
{
    u32 k = r32(r32(n + MESH) + 24u), p, at, eye;
    if (!k) return;
    p = (u32)sx((r32(n + 0x30u) >> 16 & 0xffu) * POSE) + POSES;
    if (r32(k + 16u) != 1u || (!r8u(p + 30u) && !r8u(p + 31u)) || (r32(p) & 0x200u)) return;
    at = nx_push(12);
    point_of(k, m, r8u(p + 31u) != 0, at);
    if (r8u(p + 31u)) nx_call(r32(p + 0x254u), p, n, at, 0);
    else {
        s32 dx, dy, dz;
        eye = nx_push(12);
        nx_scene_position(r32(0x06064564u), eye);
        dx = r32s(eye) - r32s(at);
        dy = r32s(r32(0x06064564u) + 16u) + r32s(r32(0x06064568u) + 32u) - r32s(at + 4u);
        dz = r32s(eye + 8u) - r32s(at + 8u);
        nx_pop(12);
        if (nx_sqrt((s32)((u32)fxmul(dx, dx) + (u32)fxmul(dy, dy) + (u32)fxmul(dz, dz))) < r32s(k + 12u) + 0x3333 && r32(p + 0x254u))
            nx_call(r32(p + 0x254u), p, n, at, 0);
    }
    nx_pop(12);
}

/* 06034652: remember where a part that can be struck is; all but the first
 * as seen from the first. */
void nx_hook_place(u32 n, u32 m)
{
    u32 k = r32(r32(n + MESH) + 24u), p, a, b, at, i;
    if (!k) return;
    p = (u32)sx((r32(n + 0x30u) >> 16 & 0xffu) * POSE) + POSES;
    if (!r16s(p + 0x24u) || r32(k + 16u) || (r32(p) & 0x200u)) return;
    a = p + 0x88u + (u32)(int8_t)(r8s(p + 0x23u) * 24);
    at = nx_push(12);
    point_of(k, m, r16s(p + 0x22u) != 0, at);
    nx_copy(a, at, 12);
    if (r16s(p + 0x22u)) {
        w32(a + 12u, r32(k + 12u));
        for (b = r32(a + 16u); r32(b + 16u); b = r32(b + 16u)) ;
        for (i = 0; i < 12u; i += 4u) add32(a + i, 0u - r32(b + i));
    }
    nx_pop(12);
    add16(p + 0x22u, 1);
    if (r16s(p + 0x24u) <= r16s(p + 0x22u)) w16(p + 0x22u, 0);
}
