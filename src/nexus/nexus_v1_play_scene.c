/* Building the visible part of the dungeon (iwa/map3d3.c) and the clickable
 * areas on screen (iwa/map2d.c). */

#include "nexus_v1_play_internal.h"

enum {
    SQUARE = 0x14000, PARTY = 0x06064564, VIEW_X = 0x06064640, VIEW_Y = 0x06064644,
    VIEW_W = 0x06064648, VIEW_H = 0x0606464c, WALLS = 0x060646ec, WALL_LIST = 0x06064694,
    SEEN = 0x06064690, SEEN_LIST = 0x06064650, BASE_TEXTURE = 0x06049b0a,
    TEXTURE_MODE = 0x06064588, MODEL_TABLE = 0x06064584, SPLITS = 0x06064638,
    FACES = 0x0606463c, MAP_NODE = 0x06049b30, ITEMS_HIDDEN = 0x06067630,
    ITEM_AREAS = 0x060646f0, ITEM_AREA_COUNT = 0x06064dc8, ITEM_AREA_NEXT = 0x06064dc4,
    FLOOR_AREAS = 0x06064ac8, CLICKS_WANTED = 0x06064608
};

/* 0601AE6C: flat picture model of a given shape: 0 lying, 1 and 2 standing
 * on the ground, 4 centred. */
u32 nx_flat_model(u32 shape, u32 two_sided, u32 desc, u32 normal)
{
    u32 m = nx_model_block(r16s(desc + 22u) == -1 ? 0 : r16s(desc + 22u));
    u32 p = r32(m + 8u), f = r32(m + 16u), n = r32(m + 20u), i;
    s32 w = r16s(desc + 12u) * 0x200, h = r16s(desc + 14u), top, bottom;

    w16(m + 2u, 0x100u); w16(m + 4u, 4u); w16(m + 6u, 1u);
    for (i = 0; i < 4u; i++) w16(f + i * 2u, i);
    w16(f + 8u, r16u(desc + 8u)); w16(f + 10u, r16u(desc + 6u));
    if (shape == 0) { top = h * -0x200; bottom = h * 0x200; }
    else if (shape == 4u) { top = h * 0x200; bottom = h * -0x200; }
    else { top = (s32)((u32)h << 10); bottom = 0; }
    for (i = 0; i < 4u; i++) {
        u32 q = p + i * 12u, v = (u32)(i < 2u ? top : bottom);
        w32(q, (u32)(i == 0 || i == 3u ? -w : w));
        w32(q + 4u, shape ? v : 0u); w32(q + 8u, shape ? 0u : v);
    }
    if (shape == 0 && normal) nx_copy(n, normal, 12u);
    else { w32(n, 0); w32(n + 4u, shape ? 0u : 0x10000u); w32(n + 8u, shape ? 0x10000u : 0u); }
    if (shape == 1u || two_sided) w16(m + 2u, r16u(m + 2u) | 0x1000u);
    return m;
}

/* 06017BC8: angles of a normal. */
void nx_normal_angles(u32 normal, u32 out)
{
    s32 x = r32s(normal), y = r32s(normal + 4u);
    w16(out, (u32)nx_atan2(r32s(normal + 8u), nx_sqrt(fxmul(x, x) + fxmul(y, y))));
    w16(out + 2u, 0);
    w16(out + 4u, (u32)nx_atan2(-x, y));
}

/* 0601AA6C: point on a model face from two 8-bit fractions. */
void nx_point_on_face(u32 model, u32 face, u32 u, u32 v, u32 out)
{
    u32 f = face * 12u + r32(model + 16u), p = r32(model + 8u), a[4], i;
    for (i = 0; i < 4u; i++) a[i] = r16u(f + i * 2u) * 12u + p;
    for (i = 0; i < 12u; i += 4u) {
        s32 top = fxmul(r32s(a[1] + i) - r32s(a[0] + i), (s32)((u & 0xffu) << 8)) + r32s(a[0] + i);
        s32 low = fxmul(r32s(a[2] + i) - r32s(a[3] + i), (s32)((u & 0xffu) << 8)) + r32s(a[3] + i);
        w32(out + i, (u32)(top + fxmul(low - top, (s32)((v & 0xffu) << 8))));
    }
}

/* 0601B020: stretch the points of a model. */
void nx_stretch_model(u32 model, s32 sx_, s32 sy, s32 sz)
{
    u32 p = r32(model + 8u), i;
    for (i = 0; i < r16u(model + 4u); i++, p += 12u) {
        if (sx_ != 0x10000) w32(p, (u32)fxmul(r32s(p), sx_));
        if (sy != 0x10000) w32(p + 4u, (u32)fxmul(r32s(p + 4u), sy));
        if (sz != 0x10000) w32(p + 8u, (u32)fxmul(r32s(p + 8u), sz));
    }
}

/* 06013C40: hang the things of a list on a column node. */
void nx_show_on_column(u32 node, u32 thing)
{
    u32 model = r32(node + 24u), d = nx_push(28), n = 0;
    w16(node + 10u, r16u(node + 10u) | 0x8000u);
    while (thing != 0xffffu) {
        u32 t = nx_thing(thing), m, shape;
        n = nx_new_node(0x500u, r16u(n ? n : node), n != 0);
        nx_fill(d, 0, 28u);
        nx_column_look(t, d);
        shape = r16u(d + 2u);
        nx_point_on_face(model, (u32)(s32)r16s(d), r8u(d + 4u), r8u(d + 5u), n + 12u);
        nx_normal_angles(r32(model + 20u) + r8u(t + 1u) * 12u, n + 4u);
        w16(n + 6u, r16u(d + 10u));
        w16(n + 2u, 3u);
        m = r32(d + 20u);
        if (shape != 3u) {
            m = nx_flat_model(shape, 0, d, 0);
            if (shape == 2u) w16(n + 10u, r16u(n + 10u) | 2u);
        }
        w32(n + 24u, m);
        if (r8u(t) == 0x21u) w32(n + 0x2cu, 0);
        else { w32(n + 0x2cu, 0x060144a6u); w32(n + 0x30u, thing); }
        thing = r16u(t + 16u);
    }
    nx_pop(28);
}

/* 06013BE6: show one thing on a column. */
void nx_show_one_on_column(u32 thing, u32 node)
{
    u32 t = nx_thing(thing), next = r16u(t + 16u);
    w16(t + 16u, 0xffffu);
    nx_show_on_column(node, thing);
    w16(t + 16u, next);
}

/* 06013888: show the things on one floor square. Returns the item count. */
s32 nx_show_on_floor(u32 root, u32 x, u32 y, u32 square, u32 only)
{
    u32 cell = nx_cell((s32)x, (s32)y), t, i, n = 0, d, tmp, corner, m, flags = r8u(cell + 1u);
    s32 items = 0, platform = 0, slope = 0;
    u32 on_platform = 0;

    tmp = nx_push(32); d = tmp + 4u;
    if (nx_platform_height(cell, tmp)) {
        platform = r32s(tmp);
        on_platform = nx_abs(r32s(r32(PARTY) + 16u) - platform) < 0x3333;
    }
    if ((s32)only < 0) {
        t = nx_first_thing(x, y, tmp);
        i = r32(tmp);
        if (!t) nx_failed();
    } else { i = only; t = nx_thing(i); }
    m = r32(root + 24u);
    corner = r32(m + 8u) + square * 0x30u;
    if (flags & 0x20u)
        slope = nx_atan2(r32s(corner + (flags & 0x10u ? 0x28u : 0x10u)) - r32s(corner + 4u), SQUARE);
    while (t) {
        u32 kind = r8u(t) == 0x10u ? 0x400u : 0x300u;
        nx_fill(d, 0, 28u);
        w16(d + 20u, on_platform);
        if (nx_floor_look(t, d)) {
            if (kind == 0x400u && items > 5 && r32(ITEMS_HIDDEN)) add32(ITEMS_HIDDEN, 1u);
            else {
                s32 px, pz, py = platform;
                u32 shape = r16u(d + 4u);
                n = nx_new_node(kind, r16u(n ? n : root), n != 0);
                if (kind == 0x400u) { items++; w16(d + 22u, r16u(n)); }  /* its own model block */
                px = r16s(d) * 0x400 + 0xa000; pz = r16s(d + 2u) * 0x400 + 0xa000;
                w16(n + 4u, 0); w16(n + 6u, r16u(d + 10u)); w16(n + 8u, 0);
                if (!on_platform) {
                    py = r32s(corner + 4u);
                    if (flags & 0x20u) {
                        s32 grade = fxdiv(nx_sin((u32)slope), nx_cos((u32)slope));
                        py += fxmul(grade, flags & 0x10u ? pz : px);
                        w16(n + (flags & 0x10u ? 4u : 8u), (u32)slope);
                    }
                }
                w32(n + 12u, (u32)px + x * SQUARE);
                w32(n + 16u, (u32)py);
                w32(n + 20u, (u32)pz + y * SQUARE);
                m = r32(d + 16u);
                if (shape != 3u) {
                    m = nx_flat_model(shape, 0, d, r32(r32(root + 24u) + 20u) + square * 12u);
                    if (shape == 2u) w16(n + 10u, r16u(n + 10u) | 2u);
                }
                w32(n + 24u, m);
                w32(n + 0x2cu, r8u(t) == 0x10u ? 0x060144a6u : 0u);
                w32(n + 0x30u, i);
            }
        }
        i = r16u(t + 16u);
        t = i == 0xffffu ? 0 : nx_thing(i);
        if (t && r8u(t + 2u) != (x & 0xffu)) t = 0;
    }
    nx_pop(32);
    return items;
}

/* 06013B98: show one floor thing. */
u32 nx_show_one_on_floor(u32 thing)
{
    u32 t = nx_thing(thing), next = r16u(t + 16u), r;
    s32 square = nx_view_index(r8u(t + 2u), r8u(t + 3u));
    w16(t + 16u, 0xffffu);
    r = (u32)nx_show_on_floor(nx_node(0), r8u(t + 2u), r8u(t + 3u), (u32)square, thing);
    w16(t + 16u, next);
    return r;
}

/* 06013E36: node of the column in a cell. */
s32 nx_column_node(u32 x, u32 y)
{
    u32 w;
    for (w = WALL_LIST; r16s(w) != -1; w += 4u)
        if (r8u(w + 2u) == (x & 0xffu) && r8u(w + 3u) == (y & 0xffu)) return r16s(w);
    return -1;
}

/* 06013E62: an item left; show a hidden one near it. */
void nx_show_hidden_item(s32 x, s32 y)
{
    u32 d, tmp, i, t;
    if (!r32(ITEMS_HIDDEN)) return;
    for (d = 0x06049b60u; r8s(d) != 0x7f; d += 2u) {
        s32 cx = r8s(d) + x, cy = y + r8s(d + 1u);
        if (!nx_in_view(cx, cy) || !(r8u(nx_cell(cx, cy) + 1u) & 0x40u)) continue;
        tmp = nx_push(4);
        t = nx_first_thing((u32)cx, (u32)cy, tmp);
        i = r32(tmp);
        nx_pop(4);
        if (!t) nx_failed();
        while (t) {
            if (r8u(t) == 0x10u && !nx_find_item_node((s32)i, 0) && nx_show_one_on_floor(i)) {
                add32(ITEMS_HIDDEN, NX_NONE);
                return;
            }
            i = r16u(t + 16u);
            t = i == 0xffffu ? 0 : nx_thing(i);
            if (t && r8u(t + 2u) != ((u32)cx & 0xffu)) t = 0;
        }
    }
}

/* 06013DC4: put a column node in place. */
void nx_place_column(u32 node, u32 column, s32 x, s32 y)
{
    u32 p = nx_push(20);
    w32(node + 12u, (u32)(x * SQUARE + r32s(column + 4u) + 0xa000));
    w32(node + 20u, (u32)(y * SQUARE + r32s(column + 12u) + 0xa000));
    w16(p, (u32)x); w16(p + 2u, (u32)y); w32(p + 8u, 0); w32(p + 12u, 0);
    nx_floor_height(p);
    w32(node + 16u, (u32)(r32s(column + 8u) + r32s(p + 16u)));
    nx_pop(20);
    w16(node + 6u, r16u(column + 2u));
    w16(node + 4u, r16u(column + 0x14u));
    w16(node + 8u, r16u(column + 0x16u));
}

/* 06013D64: a column seen through a cell that only refers to it. */
void nx_place_far_column(u32 node, u32 column, u32 cell)
{
    u32 s = r32(SEEN);
    w32(SEEN, s + 2u);
    w16(s, cell);
    if (r32s(SEEN) - SEEN_LIST > 0x3f) nx_failed();
    w16(r32(SEEN), 0xffffu);
    nx_place_column(node, column, smod((s32)cell, (s32)level_width()), sdiv((s32)cell, (s32)level_width()));
}

/* 0601A384: move a door leaf node to its current opening. */
void nx_move_door_node(u32 door)
{
    u32 n, way = r8u(door + 2u) & 7u, other = r8u(door + 3u) & 0x80u;
    s32 d;
    if (r16s(door + 14u) == -1) return;
    n = nx_node(r16u(door + 14u));
    d = fxmul((s32)(r8u(door + 5u) << 10), r32s(door + 8u) >> 8);
    if (way == 0) {
        if (!other) w32(n + 12u, (u32)(d + r32s(n + 0x30u)));
        else w32(n + 20u, (u32)(r32s(n + 0x30u) - d));
    } else if (way == 1u) {
        if (!other) w32(n + 12u, (u32)(r32s(n + 0x30u) - d));
        else w32(n + 20u, (u32)(d + r32s(n + 0x30u)));
    } else if (way == 2u) w32(n + 16u, (u32)(d + r32s(n + 0x30u)));
}

/* 0601A25A: show the door leaves of a cell. */
void nx_show_door(u32 x, u32 y, u32 corner, u32 parent)
{
    u32 d = nx_door(x, y), n;
    if (r8u(d + 7u) != 0xffu && r8u(d + 7u) != (r8u(d + 3u) & 0x7fu)) d = nx_door(NX_NONE, r8u(d + 7u));
    for (;;) {
        if (r8u(d + 1u) == (x & 0xffu) && r8u(d) == (y & 0xffu)) {
            u32 way = r8u(d + 2u) & 7u;
            n = nx_new_node(0x200u, parent, 0);
            w32(n + 12u, r32(corner) + 0xa000u); w32(n + 20u, r32(corner + 8u) + 0xa000u);
            w32(n + 16u, r32(corner + 4u));
            w16(d + 14u, r16u(n));
            w32(n + 24u, r32(r32(MODEL_TABLE) + r8u(d + 4u) * 4u));
            w16(n + 6u, 0); w16(n + 8u, 0); w16(n + 4u, 0);
            if (r8u(d + 3u) & 0x80u) { w16(n + 6u, 0x4000u); w32(n + 0x30u, r32(n + 20u)); }
            else w32(n + 0x30u, r32(n + 12u));
            if (way == 2u) w32(n + 0x30u, r32(n + 16u));
            if (way == 1u) add16(n + 6u, 0x8000u);
            nx_move_door_node(d);
        }
        if (r8u(d + 6u) == 0xffu) break;
        d = nx_door(NX_NONE, r8u(d + 6u));
    }
}

/* 0601A1BA: door leaves have no node yet. */
void nx_doors_unshown(void)
{
    u32 d = r32(level(0x30));
    if (d) for (; r8u(d) != 0xffu; d += 16u) w16(d + 14u, 0xffffu);
}

/* 0601370C: ceiling above the visible floor. */
void nx_show_ceiling(u32 root, u32 centre)
{
    u32 floor = r32(root + 24u), m = nx_model_block(2), f, sf, n, sn, node;
    s32 i, count = r32s(VIEW_W) * r32s(VIEW_H);
    (void)centre;
    w16(m + 4u, r16u(floor + 4u)); w16(m + 6u, 0); w16(m + 2u, 0x100u);
    f = r32(m + 16u); sf = r32(floor + 16u); n = r32(m + 20u); sn = r32(floor + 20u);
    for (i = 0; i < count; i++, sf += 12u, sn += 12u) {
        u32 v = r16u(sf), top = v >> 14, t, k = (u32)i * 4u;
        w16(sf, v & 0x3fffu);
        if (!top) continue;
        t = r8u(top + r32(NX_LEVEL) + 8u);
        w32(n, 0u - r32(sn)); w32(n + 4u, 0u - r32(sn + 4u)); w32(n + 8u, 0u - r32(sn + 8u));
        n += 12u;
        w16(f, k); w16(f + 6u, k + 1u); w16(f + 4u, k + 2u); w16(f + 2u, k + 3u);
        w16(f + 10u, r16u(BASE_TEXTURE) + t); w16(f + 8u, r16u(TEXTURE_MODE + t * 2u));
        f += 12u;
        add16(m + 6u, 1u);
    }
    node = nx_new_node(0x200u, r16u(root), 0);
    w16(node + 4u, 0); w16(node + 8u, 0); w16(node + 6u, 0);
    w32(node + 12u, 0); w32(node + 16u, 0x1c000u); w32(node + 20u, 0);
    w32(node + 24u, m);
}

/* Writing position while the floor model grows edge walls. */
typedef struct { u32 model, point, face, normal; } Walls;

static void wall_face(const Walls *w, u32 k, u32 a, u32 b, u32 c, u32 d, u32 mode)
{
    u32 f = w->face + k * 12u;
    w16(f, a); w16(f + 2u, b); w16(f + 4u, c); w16(f + 6u, d); w16(f + 8u, mode);
}

/* One step between two squares: a1,a2 are the point numbers on this side,
 * b1,b2 on the other. Steps higher than 0.8 are split in two. */
static void edge_wall(Walls *w, u32 a1, u32 a2, u32 b1, u32 b2, u32 axis)
{
    u32 p = r32(w->model + 8u), pa1 = p + a1 * 12u, pa2 = p + a2 * 12u;
    u32 pb1 = p + b1 * 12u, pb2 = p + b2 * 12u, n = r16u(w->model + 4u), split, t, k;
    u32 normal, flat = axis, mid = 8u - axis;   /* axis 0: across x, 8: across z */

    split = nx_abs(r32s((axis ? pa2 : pa1) + 4u) - r32s((axis ? pb2 : pb1) + 4u)) > 0xcccc;
    if (!split) wall_face(w, 0, a1, b1, b2, a2, 0x2000u);
    else {
        u32 q = w->point;
        w32(q + flat, r32(pa1 + flat));
        w32(q + mid, (u32)((r32s(pa1 + mid) + r32s(pa2 + mid)) >> 1));
        w32(q + 4u, (u32)((r32s(pa1 + 4u) + r32s(pa2 + 4u)) >> 1));
        w32(q + 12u + flat, r32(pb1 + flat));
        w32(q + 12u + mid, (u32)((r32s(pb1 + mid) + r32s(pb2 + mid)) >> 1));
        w32(q + 16u, (u32)((r32s(pb1 + 4u) + r32s(pb2 + 4u)) >> 1));
        w->point += 24u;
        wall_face(w, 0, a1, b1, n + 1u, n, 0);
        wall_face(w, 1, n, n + 1u, b2, a2, 0);
        w16(w->model + 4u, n + 2u);
    }
    normal = r32s(pa1 + 4u) + r32s(pa2 + 4u) < r32s(pb1 + 4u) + r32s(pb2 + 4u) ? 0xffff0000u : 0x10000u;
    for (k = 0; k <= split; k++) { w32(w->normal + k * 12u + 4u, 0); w32(w->normal + k * 12u + mid, 0); }
    w32(w->normal + flat, normal); w32(w->normal + 12u + flat, normal);
    t = r8u(level(8));
    for (k = 0; k <= split; k++) {
        u32 f = w->face + k * 12u;
        w16(f + 10u, r16u(BASE_TEXTURE) + t);
        w16(f + 8u, r16u(f + 8u) | r16u(t * 2u + TEXTURE_MODE));
    }
    add16(w->model + 6u, split + 1u);
    w->face += (split + 1u) * 12u;
    w->normal += (split + 1u) * 12u;
    add32(SPLITS, split);
}

static void floor_corners(u32 cell, u32 p, s32 x, s32 y)
{
    s32 h = cell_height(cell), a = h, b = h;   /* right and lower neighbours */
    u32 flags = r8u(cell + 1u);
    if (flags & 0x20u) {
        if (!(flags & 0x10u)) { if (x + 1 < (s32)level_width()) a = cell_height(cell + 8u); }
        else if (y + 1 < (s32)level_height()) b = cell_height(cell + level_width() * 8u);
    }
    w32(p + 4u, (u32)h);
    w32(p + 16u, (u32)a);
    w32(p + 28u, (u32)((flags & 0x30u) == 0x30u ? b : a));
    w32(p + 40u, (u32)b);
}

/* 06012B7C: build the scene around the party. */
u32 nx_build_scene(s32 px, s32 py, s32 reach)
{
    u32 root, m, p, f, n, cell = 0, node, square = 0, base, s, col;
    s32 x, y, w, h, x0, y0;
    Walls walls;

    w32(SEEN, SEEN_LIST); w16(SEEN_LIST, 0xffffu); w32(WALLS, WALL_LIST);
    root = nx_new_node(0x100u, 0, 0);
    w32(MAP_NODE, root);
    m = nx_model_block(1);
    w16(m + 2u, 0x100u);
    w32(root + 24u, m); w32(root + 0x2cu, 0x0601484au);
    w = h = reach * 2 + 1;
    x0 = px - reach; y0 = py - reach;
    if (x0 < 0) { w += x0; x0 = 0; }
    if ((s32)level_width() < w + x0) w = (s32)level_width() - x0;
    if (y0 < 0) { h += y0; y0 = 0; }
    if ((s32)level_height() < h + y0) h = (s32)level_height() - y0;
    w32(VIEW_X, (u32)x0); w32(VIEW_Y, (u32)y0); w32(VIEW_W, (u32)w); w32(VIEW_H, (u32)h);

    p = r32(m + 8u);
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++, p += 0x30u) {
            u32 l = (u32)((x0 + x) * SQUARE), t = (u32)((y0 + y) * SQUARE);
            w32(p, l); w32(p + 8u, t); w32(p + 12u, l + SQUARE); w32(p + 20u, t);
            w32(p + 24u, l + SQUARE); w32(p + 32u, t + SQUARE); w32(p + 36u, l); w32(p + 44u, t + SQUARE);
        }
    w16(m + 4u, (u32)(w * h * 4));
    f = r32(m + 16u); n = r32(m + 20u); p = r32(m + 8u);
    for (y = 0; y < h; y++) {
        cell = nx_cell(x0, y0 + y);
        for (x = 0; x < w; x++, cell += 8u, p += 0x30u, f += 12u, n += 12u, square++) {
            u32 turn = nx_bits(cell, 0, 2), v = square << 2, t = nx_bits(cell, 4, 5), i, show = 0, from = cell;
            floor_corners(cell, p, x0 + x, y0 + y);
            for (i = 0; i < 4u; i++) w16(f + ((turn + i) & 3u) * 2u, v + i);
            w16(f + 10u, r8u(cell + 4u) & 2u ? t | 0x800u : t + r16u(BASE_TEXTURE));
            if (r8u(cell) & 0x20u) w16(f + 10u, r16u(f + 10u) | 0x8000u);
            if (r8u(cell) & 0x10u) w16(f + 10u, r16u(f + 10u) | 0x4000u);
            w16(f + 8u, r16u(TEXTURE_MODE + t * 2u));
            w16(f, r16u(f) | nx_bits(cell, 13, 2) << 14);
            if (!(r8u(cell + 1u) & 0x20u)) { w32(n + 8u, 0); w32(n, 0); w32(n + 4u, 0x10000u); }
            else nx_face_normal(0x80000, p, p + 12u, p + 24u, n);
            if (r8u(cell + 4u) & 0x80u) show = 1;
            else if (r8u(cell + 4u) & 0x40u) {
                u32 k = nx_bits(cell + 4u, 8, 12);
                if (nx_view_index_of_cell((s32)k) == -1) {
                    from = r32(level(0x14)) + k * 8u;
                    if (!(r8u(from + 4u) & 4u)) { show = 1; w8(from + 4u, r8u(from + 4u) | 4u); }
                    else from = cell;
                }
            }
            if (show) {
                u32 kind = nx_bits(from + 4u, 2, 2);
                node = nx_new_node(0x200u, r16u(root), 0);
                col = nx_column(nx_bits(from + 4u, 8, 12));
                if (from == cell) {
                    w32(node + 12u, r32(col + 4u) + r32(p) + 0xa000u);
                    w32(node + 20u, r32(col + 12u) + r32(p + 8u) + 0xa000u);
                    w32(node + 16u, (u32)((r32s(p + 4u) + r32s(p + 16u) + r32s(p + 28u) + r32s(p + 40u)) >> 2) + r32(col + 8u));
                    w16(node + 6u, r16u(col + 2u)); w16(node + 4u, r16u(col + 0x14u)); w16(node + 8u, r16u(col + 0x16u));
                } else nx_place_far_column(node, col, nx_bits(cell + 4u, 8, 12));
                if (kind == 1u || kind == 2u) {
                    u32 l = r32(WALLS), k = nx_bits(cell + 4u, 8, 12);
                    w16(l, r16u(node));
                    if (from == cell) { w8(l + 2u, (u32)(x + x0)); w8(l + 3u, (u32)(y + y0)); }
                    else { w8(l + 2u, k % level_width()); w8(l + 3u, k / level_width()); }
                    w32(WALLS, l + 4u);
                    if (l + 4u >= WALLS) nx_failed();
                }
                w32(node + 24u, r32(r32(MODEL_TABLE) + r8u(col + 1u) * 4u));
                if (r16u(col + 16u) != 0xffffu) nx_show_on_column(node, r16u(col + 16u));
            }
            if (r8u(cell + 1u) & 1u) nx_show_door((u32)(x0 + x), (u32)(y0 + y), p, r16u(root));
            if (r8u(cell + 1u) & 0x40u) nx_show_on_floor(root, (u32)(x0 + x), (u32)(y0 + y), square, NX_NONE);
        }
    }
    w16(r32(WALLS), 0xffffu);

    w16(m + 6u, square);
    w32(SPLITS, 0);
    walls.model = m; walls.face = f; walls.normal = n;
    base = r32(m + 8u);
    walls.point = base + r16u(m + 4u) * 12u;
    for (y = 0, s = 0; y < h; y++) {
        for (x = 0; x < w; x++, s += 4u) {
            u32 q = base + s * 12u, below = s + (u32)w * 4u, o = base + below * 12u;
            u32 edge = r8u(nx_cell(x0 + x, y0 + y) + 1u) & 8u;
            if (x < w - 1 && edge && (r32(q + 16u) != r32(q + 0x34u) || r32(q + 28u) != r32(q + 0x58u)))
                edge_wall(&walls, s + 1u, s + 2u, s + 4u, s + 7u, 0);
            if (y < h - 1 && edge && (r32(q + 0x28u) != r32(o + 4u) || r32(q + 28u) != r32(o + 16u)))
                edge_wall(&walls, s + 2u, s + 3u, below + 1u, below, 8);
        }
        w32(FACES, r16u(m + 6u));
    }
    nx_show_ceiling(root, (u32)((py - y0) * w - x0 + px));
    w32(SEEN, SEEN_LIST);
    while (r16s(r32(SEEN)) != -1) {
        cell = r32(level(0x14)) + (u32)(r16s(r32(SEEN)) * 8);
        add32(SEEN, 2u);
        w8(cell + 4u, r8u(cell + 4u) & 0xfbu);
    }
    return NX_NONE;
}

/* 0601484A: note where the floor squares are on screen, for the pointer. */
void nx_floor_areas(u32 root, u32 screen, u32 view, u32 visible)
{
    u32 f, out = FLOOR_AREAS, i, k, n, count = 0;
    s32 near = -0x20000;
    if (!r32(CLICKS_WANTED)) return;
    if (r16s(r32(0x06064560u) + 12u) > 0) near -= r16s(r32(0x06064560u) + 12u) * 8;
    f = r32(r32(root + 24u) + 16u);
    n = (u32)(r32s(VIEW_W) * r32s(VIEW_H));
    for (i = 0; i < n; i++, f += 12u) {
        s32 x[4], y[4], z[4], top, mx, my;
        if (r32s(visible + i * 4u) < 0) continue;
        for (k = 0; k < 4u; k++) {
            u32 v = r16u(f + k * 2u);
            x[k] = r16s(v * 4u + screen); y[k] = r16s(v * 4u + screen + 2u); z[k] = r32s(v * 12u + view + 8u);
            w16(out + k * 4u, (u32)x[k]); w16(out + k * 4u + 2u, (u32)y[k]);
        }
        top = z[0];
        for (k = 1; k < 4u; k++) if (z[k] > top) top = z[k];
        /* The last comparisons mix x and y in the original as well. */
        if ((x[0] == x[1] && x[0] == x[2] && x[0] == x[3] && y[0] == y[1] && x[0] == y[2] && x[0] == y[3]) || top < near)
            continue;
        w32(out + 16u, (u32)((z[0] + z[1] + z[2] + z[3]) >> 2));
        w8(out + 20u, 0);
        w16(out + 22u, i);
        mx = sx((u32)((x[0] + x[1] + x[2] + x[3]) >> 2)); my = sx((u32)((y[0] + y[1] + y[2] + y[3]) >> 2));
        for (k = 0; k < 4u; k++) {
            w16(out + k * 4u, (u32)(x[k] < mx ? x[k] - 2 : x[k] + 2));
            w16(out + k * 4u + 2u, (u32)(y[k] < my ? y[k] - 2 : y[k] + 2));
        }
        out += 24u;
        if (++count > 0x1du) nx_failed();
    }
    w16(out, 0x2000u);
}

/* 060144A6: note where an item or switch is on screen. */
void nx_thing_area(u32 node, u32 screen, u32 view, u32 visible)
{
    u32 t, model = r32(node + 24u), a = r32(ITEM_AREA_NEXT), top, p, q, i, n;
    s32 near = -0x20000, x0, x1, y0, y1, z, dx, dy;
    if (!r32(CLICKS_WANTED) || r32s(ITEM_AREA_COUNT) > 0x27) return;
    t = nx_thing(r32(node + 0x30u));
    if (r8u(t) == 0x10u) {
        near = -0x24ccc;
        if (r16s(r32(0x06064560u) + 12u) > 0) near -= r16s(r32(0x06064560u) + 12u) * 8;
    }
    if (r16u(model + 6u) == 1u) {
        s32 behind = 0;
        if (r32s(visible) < 0) return;
        x0 = x1 = r16s(screen); y0 = y1 = r16s(screen + 2u);
        for (i = 1; i < 4u; i++) {
            s32 x = r16s(screen + i * 4u), y = r16s(screen + i * 4u + 2u);
            if (x < x0) x0 = x;
            if (x > x1) x1 = x;
            if (y < y0) y0 = y;
            if (y > y1) y1 = y;
        }
        if (x0 < r16s(0x060645d0u)) x0 = r16s(0x060645d0u);
        if (r16s(0x060645d4u) < x1) x1 = r16s(0x060645d4u);
        if (y0 < r16s(0x060645d2u)) y0 = r16s(0x060645d2u);
        if (r16s(0x060645d6u) < y1) y1 = r16s(0x060645d6u);
        if (x1 <= x0 || y1 <= y0) return;
        z = -0x640000;
        for (i = 0; i < 4u; i++) {
            s32 v = r32s(view + i * 12u + 8u);
            if (v < 0) { behind++; if (v > z) z = v; }
        }
        if (!behind) nx_failed();
        if (z < near) return;
        w16(a, (u32)x0); w16(a + 2u, (u32)y0); w16(a + 4u, (u32)x1); w16(a + 6u, (u32)y1);
        w32(a + 16u, (u32)z);
    } else {
        u32 c = (u32)r16s(model + 0x18u), e = (u32)r16s(model + 0x1au);
        if (c == e) return;
        n = r16u(model + 6u);
        for (i = 0; i < n && r32s(visible + i * 4u) < 0; i++) {}
        if (i >= n) return;
        z = (r32s(e * 12u + view + 8u) + r32s(c * 12u + view + 8u)) >> 1;
        if (z < near) return;
        w32(a + 16u, (u32)z);
        w16(a, 0x3000u);
        w16(a + 4u, (u32)((r16s(screen + e * 4u) + r16s(screen + c * 4u)) >> 1));
        w16(a + 6u, (u32)((r16s(screen + e * 4u + 2u) + r16s(screen + c * 4u + 2u)) >> 1));
        dx = r16s(a + 4u) - r16s(screen + c * 4u); dy = r16s(a + 6u) - r16s(screen + c * 4u + 2u);
        w16(a + 2u, (u32)nx_sqrt((dx * dx + dy * dy) * 0x10000) >> 16);
    }
    top = nx_top_node(r16u(node) & 0xffu);
    p = nx_push(32); q = p + 12u;
    if (!r16u(top + 6u)) { w32(p, r32(node + 12u)); w32(p + 8u, r32(node + 20u)); }
    else {
        s32 c = nx_cos(r16u(top + 6u)), s = nx_sin(r16u(top + 6u));
        w32(p, (u32)(fxmul(r32s(node + 12u), c) + fxmul(r32s(node + 20u), s)));
        w32(p + 8u, (u32)(fxmul(r32s(node + 20u), c) - fxmul(r32s(node + 12u), s)));
    }
    add32(p, r32(top + 12u)); add32(p + 8u, r32(top + 20u));
    w32(p + 4u, r32(node + 16u) + r32(top + 16u));
    nx_map_position(p, q);
    w32(q + 4u, 0);
    z = nx_line_of_sight(q, r32(PARTY), 0, 0, 0);
    nx_pop(32);
    a = r32(ITEM_AREA_NEXT);
    if (z < 1 || -r32s(a + 16u) <= z + 0x4ccc) {
        w8(a + 20u, 0);
        w16(a + 22u, r32(node + 0x30u)); w8(a + 21u, r16u(node));
        w32(ITEM_AREA_NEXT, a + 24u);
        w16(a + 24u, 0x2000u);
        add32(ITEM_AREA_COUNT, 1u);
    } else w16(a, 0x2000u);
}
