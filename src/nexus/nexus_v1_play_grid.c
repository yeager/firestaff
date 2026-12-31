/* Map cells, positions and collision geometry (iwa/mapcalc.c, movbody.c). */

#include "nexus_v1_play_internal.h"

enum { SQUARE = 0x14000, HALF = 0x280000, SPAN = 0x500000 };

/* 0601ABA2: map cell record. */
u32 nx_cell(s32 x, s32 y)
{ return ((u32)x + level_width() * (u32)y) * 8u + r32(level(0x14)); }

/* Column of map cells referenced by a cell's object number. */
u32 nx_column(u32 index) { return r32(level(0x10)) + index * 0x18u; }

/* 0601ABC0: position to scene coordinates; writes x and z. */
void nx_scene_position(u32 pos, u32 out)
{
    s32 fx = fxmul(r32s(pos + 8u), 0x400), fy = fxmul(r32s(pos + 12u), 0x400);
    s32 x = SQUARE * r16s(pos), y = SQUARE * r16s(pos + 2u);
    w32(out, (u32)(x + fx + 0xa000));
    w32(out + 8u, (u32)(y + fy + 0xa000));
}

/* 0601AC76: floor height below a position, including ramps. */
void nx_floor_height(u32 pos)
{
    u32 cell = nx_cell(r16s(pos), r16s(pos + 2u)), next;
    s32 h = cell_height(cell), at, a;
    if (r8u(cell + 1u) & 0x20u) {
        if (!(r8u(cell + 1u) & 0x10u)) {
            if ((s32)level_width() <= r16s(pos) + 1) { w32(pos + 16u, (u32)h); return; }
            next = cell + 8u; at = r32s(pos + 8u);
        } else {
            if ((s32)level_height() <= r16s(pos + 2u) + 1) { w32(pos + 16u, (u32)h); return; }
            next = cell + level_width() * 8u; at = r32s(pos + 12u);
        }
        a = fxmul(h, HALF - at);
        h = sdiv(a + fxmul(cell_height(next), at + HALF), 0x50);
    }
    w32(pos + 16u, (u32)h);
}

/* 0601ADDA, 0601AE14, 0601AE3C, 0601ADA6: the window of visible cells. */
s32 nx_view_index(s32 x, s32 y)
{
    x -= r32s(0x06064640u); y -= r32s(0x06064644u);
    if (x < 0 || x >= r32s(0x06064648u) || y < 0 || y >= r32s(0x0606464cu)) return -1;
    return r32s(0x06064648u) * y + x;
}
s32 nx_view_index_of_cell(s32 cell)
{ return nx_view_index(smod(cell, (s32)level_width()), sdiv(cell, (s32)level_width())); }
u32 nx_in_view(s32 x, s32 y)
{
    s32 x0 = r32s(0x06064640u), y0 = r32s(0x06064644u);
    return x0 <= x && x < r32s(0x06064648u) + x0 && y0 <= y && y < r32s(0x0606464cu) + y0;
}
u32 nx_cell_of_view(s32 i)
{
    s32 w = r32s(0x06064648u);
    return ((u32)(sdiv(i, w) + r32s(0x06064644u)) & 0xffu) | (u32)(smod(i, w) + r32s(0x06064640u)) * 0x100u;
}

/* 0601B0B6: distance and direction between two positions. */
void nx_distance(u32 a, u32 b, u32 distance, u32 angle)
{
    u32 t = nx_push(24);
    s32 dx, dz;
    nx_scene_position(a, t); nx_scene_position(b, t + 12u);
    dx = r32s(t) - r32s(t + 12u); dz = r32s(t + 8u) - r32s(t + 20u);
    nx_pop(24);
    if (angle) w16(angle, (u32)nx_atan2(dx, dz));
    if (distance) w32(distance, (u32)nx_sqrt(fxmul(dx, dx) + fxmul(dz, dz)));
}

/* 0601B126: near the middle of the square. */
u32 nx_near_centre(u32 pos)
{ s32 x = r16s(pos + 8u), y = r16s(pos + 12u); return x * x + y * y <= 0x691; }

/* 06019E6C: door leaf by cell (or by record number when x is -1). */
u32 nx_door(u32 x, u32 y)
{
    u32 d = r32(level(0x30));
    if (x == NX_NONE) return d + y * 16u;
    for (; r8u(d) != 0xffu; d += 16u)
        if (r8u(d) == (y & 0xffu) && r8u(d + 1u) == (x & 0xffu)) return d;
    nx_failed();
    return 0;
}

/* 0601A1DC: one property of a door. */
u32 nx_door_property(u32 door, u32 what)
{
    switch (what) {
    case 0: return r8u(door + 2u) & 0xf0u;
    case 1: return r8u(door + 2u) & 7u;
    case 2: return r8u(door + 13u) & 7u;
    case 3: return r8u(door + 13u) & 8u;
    case 4: return r8u(door + 13u) & 0x10u;
    case 5: return (r8u(door + 2u) & 8u) != 0;
    default: nx_failed(); return 0x148u;
    }
}

/* 0601B164: collision box of a door that is not fully open. */
u32 nx_door_box(u32 x, u32 y, u32 number)
{
    u32 d = nx_door(x, y);
    if ((r8u(d + 2u) & 0xf0u) == 0x10u) return 0;
    if (number) w32(number, r8u(d + 3u) & 0x7fu);
    if (nx_door_property(d, 2) == 4u) return 0x06049c8cu;
    return r8u(d + 3u) & 0x80u ? 0x06049c84u : 0x06049c7cu;
}

/* 0601B1D2: solid box of a cell; 1 when the cell is open. */
u32 nx_cell_box(u32 cell, u32 box)
{
    u32 n = r16u(cell + 6u) & 0xfffu, b, i;
    if ((r8u(cell + 4u) & 8u) || !n) return 1;
    if (n == 0xfffu) {
        w16(box + 2u, (u32)-0x28); w16(box, (u32)-0x28); w16(box + 6u, 0x28u); w16(box + 4u, 0x28u);
        return 0;
    }
    b = r32(level(0x18)) + n * 4u;
    for (i = 0; i < 4u; i++) w16(box + i * 2u, (u32)(s32)r8s(b + i));
    return 0;
}

/* 06019898: top of a platform standing on the cell. */
u32 nx_platform_height(u32 cell, u32 out)
{
    if (!(r8u(cell + 4u) & 0x40u) || nx_bits(cell + 4u, 2, 2) != 2u) return 0;
    if (!(r8u(cell + 4u) & 0x80u)) cell = r32(level(0x14)) + nx_bits(cell + 4u, 8, 12) * 8u;
    w32(out, r32(nx_column(nx_bits(cell + 4u, 8, 12)) + 8u) + (u32)cell_height(cell));
    return 1;
}

/* 060197D6: carry a position over to the next square. */
s32 nx_wrap_position(u32 pos)
{
    s32 moved = 0, i;
    for (i = 0; i < 2; i++) {
        u32 sq = pos + (u32)i * 2u, f = pos + 8u + (u32)i * 4u;
        if (r32s(f) < -HALF) {
            if (!r16u(sq)) return -1;
            add16(sq, 0xffffu); add32(f, SPAN);
        } else if (r32s(f) < HALF) continue;
        else {
            if ((s32)r8u(level(2u + (u32)i)) - 1 <= r16s(sq)) return -1;
            add16(sq, 1u); add32(f, 0u - SPAN);
        }
        moved = 1;
    }
    return moved;
}

/* 0601974E: step in a direction; unchanged when that leaves the map. */
s32 nx_step(u32 pos, s32 distance, s32 angle)
{
    s32 dx = fxmul(distance, nx_sin((u32)sx((u32)angle)));
    s32 dy = fxmul(distance, nx_cos((u32)sx((u32)angle)));
    u32 fx = r32(pos + 8u), fy = r32(pos + 12u), sq = r32(pos);
    s32 r;
    add32(pos + 8u, (u32)dx * 0x40u);
    add32(pos + 12u, (u32)dy * 0x40u);
    r = nx_wrap_position(pos);
    if (r < 0) { w32(pos + 8u, fx); w32(pos + 12u, fy); w32(pos, sq); }
    return r;
}

/* 06017724, 06017750, 060177AE: point in box, circle and moving circle. */
u32 nx_in_box(u32 p, u32 box)
{
    return r16s(box) <= r16s(p) && r16s(p) <= r16s(box + 4u) &&
           r16s(box + 2u) <= r16s(p + 2u) && r16s(p + 2u) <= r16s(box + 6u);
}
u32 nx_in_circle(u32 p, u32 c, s32 radius)
{
    s32 dx = r16s(p) - r16s(c), dy = r16s(p + 2u) - r16s(c + 2u);
    radius = sx((u32)radius);
    return dx * dx + dy * dy <= radius * radius;
}
u32 nx_within(u32 a, u32 b, s32 radius)
{
    s32 dx = r32s(a) - r32s(b), dy = r32s(a + 4u) - r32s(b + 4u);
    return fxmul(dx, dx) + fxmul(dy, dy) <= fxmul(radius, radius);
}

static void order(s32 a, s32 b, s32 *lo, s32 *hi)
{ if (a < b) { *lo = a; *hi = b; } else { *lo = b; *hi = a; } }

/* 060178B6: do two line segments cross. */
u32 nx_segments_cross(u32 p, u32 q)
{
    s32 ax = r16s(p), ay = r16s(p + 2u), bx = r16s(p + 4u), by = r16s(p + 6u);
    s32 cx = r16s(q), cy = r16s(q + 2u), dx = r16s(q + 4u), dy = r16s(q + 6u);
    s32 l0, h0, l1, h1, l2, h2, l3, h3, s, t;
    order(ax, bx, &l0, &h0); order(ay, by, &l1, &h1);
    order(cx, dx, &l2, &h2); order(cy, dy, &l3, &h3);
    if (h0 < l2 || h2 < l0 || h1 < l3 || h3 < l1) return 0;
    s = sx((u32)(cx - ax)) * sx((u32)(by - ay)) - sx((u32)(bx - ax)) * sx((u32)(cy - ay));
    t = sx((u32)(dx - ax)) * sx((u32)(by - ay)) - sx((u32)(bx - ax)) * sx((u32)(dy - ay));
    return (s < 0 && t > 0) || (s > 0 && t < 0);
}

/* 06017802: which side of a box a movement hits, as an angle, or -1. */
s32 nx_hit_side(u32 path, u32 box)
{
    /* Two corners of the box for each side, in the order they are tried. */
    static const uint8_t corner[4][4] = { {0,1,2,1}, {2,3,2,1}, {2,3,0,3}, {0,1,0,3} };
    static const s32 angle[4] = { 0xc000, 0x8000, 0x4000, 0 };
    u32 seg, i, k;
    s32 hit = -1;
    if (!nx_in_box(path + 4u, box)) return -1;
    seg = nx_push(8);
    for (i = 0; i < 4u && hit == -1; i++) {
        for (k = 0; k < 4u; k++) w16(seg + k * 2u, r16u(box + corner[i][k] * 2u));
        if (nx_segments_cross(path, seg)) { hit = angle[i]; break; }
    }
    nx_pop(8);
    return hit;
}

/* 06017BAC: angle between a direction and an axis. */
s32 nx_axis_angle(s32 a, s32 b)
{
    s32 d = a - b;
    if (sx((u32)d) < 0) d = -d;
    if (sx((u32)d) > 0x4000) d = -0x8000 - d;
    return d;
}

/* 06017C2E: move a scene point. */
void nx_scene_step(u32 p, s32 distance, s32 angle)
{
    s32 dx = fxmul(distance, nx_sin((u32)sx((u32)angle)));
    s32 dz = fxmul(distance, nx_cos((u32)sx((u32)angle)));
    add32(p, (u32)dx); add32(p + 8u, (u32)dz);
}

/* 060280F8: scene coordinates to a map position. */
void nx_map_position(u32 scene, u32 pos)
{
    u32 i;
    for (i = 0; i < 2u; i++) {
        s32 v = r32s(scene + i * 8u);
        w16(pos + i * 2u, (u32)sdiv(v, SQUARE));
        w32(pos + 8u + i * 4u, (u32)fxdiv(smod(v, SQUARE) - 0xa000, 0x400));
    }
    w32(pos + 16u, r32(scene + 4u));
}

/* 06017B04: point inside a screen polygon. */
u32 nx_in_polygon(u32 p, u32 poly, s32 n)
{
    s32 x = r16s(p), y = r16s(p + 2u), i;
    u32 inside = 0;
    for (i = 0; i < n; i++) {
        u32 a = poly + (u32)i * 4u, b = i < n - 1 ? a + 4u : poly;
        s32 ay = r16s(a + 2u), by = r16s(b + 2u);
        if (((ay <= y && y < by) || (by <= y && y < ay)) &&
            x < sdiv((y - ay) * (r16s(a) - r16s(b)), ay - by) + r16s(a)) inside ^= 1u;
    }
    return inside;
}

/* 060179FA: crossing point of two lines. */
void nx_line_crossing(u32 a, u32 b, u32 out)
{
    s32 m1 = 0, c1 = 0, m2, c2, x = r16s(a);
    /* An upright second line has slope 0 here, as in the original. An upright
     * first line made the original use leftover registers; use the real
     * crossing point instead. */
    m2 = sdiv((r16s(b + 6u) - r16s(b + 2u)) * 0x10000, r16s(b + 4u) - r16s(b));
    c2 = r16s(b + 2u) * 0x10000 - r16s(b) * m2;
    if (x == r16s(a + 4u)) {
        w16(out, (u32)x);
        w16(out + 2u, (u32)(m2 * x + c2) >> 16);
        return;
    }
    m1 = sdiv((r16s(a + 6u) - r16s(a + 2u)) * 0x10000, r16s(a + 4u) - x);
    c1 = r16s(a + 2u) * 0x10000 - x * m1;
    w16(out, (u32)fxdiv(c1 - c2, m2 - m1) >> 16);
    w16(out + 2u, (u32)fxdiv(fxmul(m1, c2) - fxmul(m2, c1), m1 - m2) >> 16);
}

/* 06017C80: quarter of a floor tile under the pointer, 4 for the middle. */
u32 nx_tile_quarter(u32 p, u32 quad)
{
    u32 t = nx_push(20), x = t + 16u, i, best = 0;
    s32 cx, cy, dx, dy, a, angle[4];
    for (i = 0; i < 4u; i += 2u) {
        w16(t + i, r16u(quad + i)); w16(t + 4u + i, r16u(quad + 8u + i));
        w16(t + 8u + i, r16u(quad + 4u + i)); w16(t + 12u + i, r16u(quad + 12u + i));
    }
    nx_line_crossing(t, t + 8u, x);
    cx = r16s(x); cy = r16s(x + 2u);
    nx_pop(20);
    dx = r16s(p) - cx; dy = r16s(p + 2u) - cy;
    if (dx * dx + dy * dy < 0x258) return 4;
    angle[0] = sx((u32)nx_atan2((r16s(quad + 2u) - cy) * 0x10000, (r16s(quad) - cx) * 0x10000));
    angle[2] = sx((u32)angle[0] - 0x8000u);
    angle[1] = sx((u32)nx_atan2((r16s(quad + 6u) - cy) * 0x10000, (r16s(quad + 4u) - cx) * 0x10000));
    angle[3] = sx((u32)angle[1] - 0x8000u);
    a = sx((u32)nx_atan2(dy * 0x10000, dx * 0x10000));
    for (i = 0; i < 4u; i++) {
        s32 d = sx((u32)(angle[i] - a));
        angle[i] = d < 0 ? sx((u32)-d) : d;
        if (angle[i] < angle[best]) best = i;
    }
    return best;
}

/* 06014FD4: can something of this size lie here (0 no, 1 yes, 2 on a platform). */
u32 nx_can_lie(u32 pos, s32 margin, u32 number)
{
    u32 cell, box, t, p, r = 1, i;
    if (r8u(pos + 4u)) return 1;
    cell = nx_cell(r16s(pos), r16s(pos + 2u));
    t = nx_push(24); box = t; p = t + 12u;
    if (!(r8u(cell + 1u) & 1u)) {
        if (nx_cell_box(cell, box)) {
            if (nx_platform_height(cell, p) && nx_abs(cell_height(cell) - r32s(p)) < 0x1999) r = 2;
            goto done;
        }
    } else if (!(box = nx_door_box((u32)(s32)r16s(pos), (u32)(s32)r16s(pos + 2u), number))) goto done;
    w16(p, r16u(pos + 8u)); w16(p + 2u, r16u(pos + 12u));
    if ((r16u(box + 6u) & 0xffu) == 0x80u) r = !nx_in_circle(p, box, r16s(box + 4u) + margin);
    else if (!margin) r = !nx_in_box(p, box);
    else {
        static const s32 dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
        for (i = 0; i < 4u && r; i++) {
            w16(p, (u32)(r16s(pos + 8u) + dx[i] * margin));
            w16(p + 2u, (u32)(r16s(pos + 12u) + dy[i] * margin));
            if (nx_in_box(p, box)) r = 0;
        }
    }
done:
    nx_pop(24);
    return r;
}

/* 06015178: walk from one position to another; -1 when the way is free. */
s32 nx_line_of_sight(u32 from, u32 to, u32 angle_out, s32 margin, u32 number)
{
    u32 t = nx_push(28), p = t + 8u;
    s32 n, d, r = -1;
    nx_distance(from, to, t, t + 4u);
    if (angle_out) w16(angle_out, r16u(t + 4u));
    if (r32s(t) > 0x5000) {
        n = sdiv((r32s(t) - 0x5000) >> 10, 0x14);
        nx_copy(p, to, 20);
        for (d = 0; n; n--) {
            nx_step(p, 0x5000, r16s(t + 4u));
            d += 0x5000;
            if (!nx_can_lie(p, sx((u32)margin), number)) { r = d; break; }
        }
    }
    nx_pop(28);
    return r;
}

/* 0601606C: quarter of a square from the offsets inside it. */
u32 nx_quarter(s32 fx, s32 fy)
{
    if (nx_abs(fx) < 0x50000 && nx_abs(fy) < 0x50000) return 4;
    return r32(0x06049be8u + ((fx >= 0) | (fy >= 0 ? 2u : 0u)) * 4u);
}

/* 06015242: nearest free spot in a cell as seen from the party. */
u32 nx_reachable_spot(u32 where)
{
    u32 t, p, q = where & 0xffu, r = NX_NONE, i;
    t = nx_push(24); p = t + 4u;
    w16(p, (where >> 16) & 0xffu); w16(p + 2u, (where >> 8) & 0xffu); w32(p + 4u, 0);
    w32(p + 8u, (u32)(s32)r8s(q + 0x06049bdcu) << 16);
    w32(p + 12u, (u32)(s32)r8s(q + 0x06049be1u) << 16);
    if (nx_line_of_sight(p, r32(0x06064564u), t, 0, 0) == -1) {
        s32 a = sx(r16u(t) + 0x8000u);
        for (i = 0; i < 10u; i++) {
            u32 k = nx_can_lie(p, 0x15, 0);
            if (k) {
                r = nx_quarter(r32s(p + 8u), r32s(p + 12u)) |
                    ((u32)r16u(p + 2u) << 8 & 0xff00u) | ((u32)r16u(p) << 16 & 0xff0000u);
                if (k == 2u) r |= 0x80u;
                break;
            }
            nx_step(p, 0x2800, a);
        }
    }
    nx_pop(24);
    return r;
}

/* 06014C14: map position of a screen point on the floor. */
s32 nx_screen_to_floor(s32 x, s32 y, u32 out)
{
    s32 depth, up, side, a, dx, dy, i, d[2];
    u32 party;
    if (y < 0x3c) return -1;
    depth = sdiv((s32)((u32)(110 - y) << 16), 50);
    up = sdiv((s32)((u32)(y - 60) << 16), 50);
    side = fxmul(sdiv((s32)((u32)-x << 16), 160), fxmul(0x18000, depth) + fxmul(0x11999, up));
    depth += 0x10000;
    a = r16s(r32(0x06064568u) + 0x10u);
    dx = fxmul(nx_sin((u32)a), depth) + fxmul(nx_sin((u32)a + 0x4000u), side);
    dy = fxmul(nx_cos((u32)a), depth) + fxmul(nx_cos((u32)a + 0x4000u), side);
    party = r32(0x06064564u);
    d[0] = dx; d[1] = dy;
    for (i = 0; i < 2; i++) {
        u32 o = (u32)i * 2u;
        s32 v = d[i], n = nx_abs(v) >> 16;
        w16(out + o, r16u(party + o) + (u32)(v < 0 ? -n : n));
        v = fxmul(v < 0 ? -SQUARE : SQUARE, nx_abs(v) & 0xffff);
        w32(out + 8u + o * 2u, (u32)v * 0x40u + r32(party + 8u + o * 2u));
    }
    return nx_wrap_position(out);
}
