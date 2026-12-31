/* Moving bodies: the party, creatures, missiles (iwa/movbody.c). */

#include "nexus_v1_play_internal.h"

/*
 * 52 records of 0x3c bytes at 06073ACC: +0 used, +1 kind (0 party, 1
 * creature, 2 scripted, 3 thrown, 4 spell, 5..7 effects), +2 number,
 * +3 request bits (1 move, 2 turn, 4 look, 8 rise, 80 frozen), +6 look angle
 * or node, +8 turn left, +10 turn speed, +12 how it was blocked, +14 radius,
 * +16 facing, +18 travel direction, +20 height left, +24 distance left,
 * +28 speed, +36 flags or part list, +40 position, +46 switch stood on.
 */
enum { BODIES = 0x06073acc, BODY_SIZE = 0x3c, BODY_COUNT = 0x34, STEP_CLIMB = 0x3333 };

/* 0601886A */
u32 nx_body(u32 i) { return BODIES + (u32)sx(i * BODY_SIZE); }

/* 060188F2: free a body. */
void nx_body_free(u32 body)
{
    if (body < BODIES + 0x33u * BODY_SIZE && (body - BODIES) % BODY_SIZE == 0) w8(body, 0);
    else nx_failed();
}

/* 06019D88: next party or creature body in a cell, -1 when none. */
s32 nx_body_in_cell(u32 x, u32 y, s32 from)
{
    for (; from < (s32)BODY_COUNT; from++) {
        u32 b = nx_body((u32)from);
        if (r8u(b) && r8u(b + 1u) <= 1u && r16u(b + 0x28u) == (x & 0xffffu) && r16u(b + 0x2au) == (y & 0xffffu))
            return from;
    }
    return -1;
}

/* 06019A88: height of the top of a body. */
s32 nx_body_top(u32 b) { return r8u(b + 1u) < 3u ? r32s(b + 0x38u) + r32s(b + 0x20u) : r32s(b + 0x20u); }

/* 06019BBC: closer than some number of squares. */
u32 nx_cells_near(u32 a, u32 b, s32 limit)
{
    s32 dx = r16s(b) - r16s(a), dy = r16s(b + 2u) - r16s(a + 2u);
    return dx * dx + dy * dy < limit * limit;
}

/* 06018FAA: ask a body to move. Requests: 1xx walk (xx quarter turns),
 * 200/201 turn, 202/203 turn to the next axis, 300/301 look, 400 rise. */
u32 nx_body_request(u32 b, u32 what, s32 v, s32 ticks)
{
    u32 kind = what & 0xff00u, low = what & 0xffu, bit;
    if (r8u(b + 3u) & 0x80u) return 0;
    if (kind == 0) return 1;
    if (kind == 0x100u) {
        s32 speed;
        if (!r8u(b + 1u) && (r32(b + 0x24u) & 2u)) {
            if (r8u(b + 3u) & 1u) return 0;
            w32(b + 0x24u, r32(b + 0x24u) & ~2u);
        }
        speed = fxmul(0x400, v);
        w32(b + 0x1cu, (u32)speed);
        w32(b + 0x18u, (u32)speed * (u32)ticks);
        w16(b + 0x12u, low << 14);
        bit = 1u;
    } else if (kind == 0x200u) {
        s32 speed;
        if ((s32)what > 0x201) {
            u32 back = low - 3u, facing = r16u(b + 16u);   /* 202: -1, 203: 0 */
            w16(b + 8u, ((((0xffffc000u ^ back) - back) + facing + (low - 2u) * 0x3fffu) & 0xc000u) - facing);
            speed = (v * sx((0xfffffe00u ^ back) - back)) >> 16;
        } else {
            u32 left = low - 1u;
            if (r8u(b + 3u) & 2u) return 0;
            speed = sx((((u32)-v ^ left) - left) * (u32)ticks);
            w16(b + 8u, (u32)speed);
        }
        w16(b + 10u, (u32)speed);
        bit = 2u;
    } else if (kind == 0x300u) {
        w8(b + 5u, (u32)(what == 0x300u ? -ticks : ticks));
        bit = 4u;
    } else if (kind == 0x400u) {
        w32(b + 0x14u, (u32)v);
        bit = 8u;
    } else { nx_failed(); return 1; }
    w8(b + 3u, r8u(b + 3u) | bit);
    return 1;
}

/* 06019454: does a circle point hit something in its square. Returns the
 * direction of the side it hits or -1; which gets the door number. */
s32 nx_probe_hit(u32 probe, u32 from, u32 which)
{
    u32 cell = nx_cell(r16s(probe), r16s(probe + 2u)), solid = 0, box, path, t;
    s32 r;
    w32(which, NX_NONE);
    t = nx_push(20); box = t + 8u; path = t;
    if (r8u(cell + 1u) & 1u) {
        u32 door;
        r = -1;
        if (r32(probe) == r32(from) && r8u(from + 5u)) goto done;
        door = nx_door_box((u32)(s32)r16s(probe), (u32)(s32)r16s(probe + 2u), which);
        if (!door) goto done;
        box = door;
    } else {
        s32 d, top;
        if (!r8u(from + 4u)) {
            u32 there;
            if (r32(0x060494e0u) && r8u(from + 5u)) {
                if (!(r8u(cell + 1u) & 0x20u)) w32(probe + 16u, (u32)cell_height(cell));
                else nx_floor_height(probe);
                d = nx_abs(r32s(from + 16u) - r32s(probe + 16u));
                there = nx_cell(r16s(from), r16s(from + 2u));
                if ((r8u(cell + 1u) & 0x20u) || (r8u(there + 1u) & 0x20u)) d = fxmul(d, 0xb333);
                if (d > 0x3d70) {
                    if (nx_platform_height(cell, path)) {
                        top = r32s(path);
                        solid = nx_abs(r32s(from + 16u) - top) > STEP_CLIMB;
                    } else solid = 1;
                }
            }
        } else {
            r = -1;
            if (!r8u(from + 5u)) goto done;
            if ((r8u(cell + 4u) & 0x40u) && nx_bits(cell + 4u, 2, 2) == 2u) goto done;
            if (nx_abs(r32s(from + 16u) - cell_height(cell)) < STEP_CLIMB) goto done;
            solid = 1;
        }
        if (solid) {     /* a stand-in cell that is solid all over */
            cell = 0x060746fcu;
            w8(cell + 4u, r8u(cell + 4u) & 0xf7u);
            w16(cell + 6u, r16u(cell + 6u) | 0xfffu);
        }
        r = -1;
        if (nx_cell_box(cell, box)) goto done;
        if ((r16u(box + 6u) & 0xffu) == 0x80u) {
            w16(path, r16u(probe + 8u)); w16(path + 2u, r16u(probe + 12u));
            r = nx_in_circle(path, box, r16s(box + 4u)) ? 1 : -1;
            goto done;
        }
    }
    w16(path, (u32)(r16s(from + 8u) + (r16s(from) - r16s(probe)) * 0x50));
    w16(path + 2u, (u32)(r16s(from + 12u) + (r16s(from + 2u) - r16s(probe + 2u)) * 0x50));
    w16(path + 4u, r16u(probe + 8u)); w16(path + 6u, r16u(probe + 12u));
    r = nx_hit_side(path, box);
done:
    nx_pop(20);
    return r;
}

/* The wall direction to slide along: the axis nearest to the way we go. */
static s32 slide_axis(s32 way, s32 wall)
{
    if (sx((u32)nx_axis_angle(way, 0x4000 + wall)) < sx((u32)nx_axis_angle(way, wall))) return sx((u32)wall) + 0x4000;
    return sx((u32)wall);
}

static s32 nearer(s32 way, s32 a, s32 b)
{ return sx((u32)nx_axis_angle(way, a)) < sx((u32)nx_axis_angle(way, b)) ? a : b; }

/* 06019100: move with a radius. Five feelers check the way. Result bits:
 * 1 new square, 2 blocked, 4 edge of map, 8 left side, 10 may slide (the
 * axis is in the upper half), 20 a door is in the way. A negative radius
 * reports the first hit with the door number in bits 8 and up. */
u32 nx_move_circle(u32 pos, s32 distance, s32 angle, s32 radius)
{
    u32 t = nx_push(64), from = t, to = t + 20u, probe = t + 40u, which = t + 60u, r, door_bit;
    s32 hits[5] = {0}, doors[5] = {0}, mask = 0, i, any = radius < 0, moved, a, left, right;

    angle = sx((u32)angle);
    nx_copy(from, pos, 20u); nx_copy(to, pos, 20u);
    w8(from + 5u, !any);
    if (any) radius = -radius;
    moved = nx_step(to, distance, angle);
    a = angle - 0x2aaa;
    for (i = 0; i < 5; i++, a += 0x1555) {
        s32 hit;
        nx_copy(probe, to, 20u);
        nx_step(probe, i == 0 || i == 4 ? fxmul(radius, 0x11999) : radius, a);
        hit = nx_probe_hit(probe, from, which);
        if (hit == -1) continue;
        if (any) {
            r = (r32s(which) >= 0 ? 0x22u : 2u) | r32(which) << 8;
            goto done;
        }
        mask |= 1 << i;
        hits[i] = sx((u32)hit); doors[i] = r32s(which);
    }
    if (!mask) {
        r = moved == -1 ? 4u : (u32)moved;
        if (moved != -1) nx_copy(pos, to, 20u);
        goto done;
    }
    left = sx((u32)angle - 0x1555u); right = sx((u32)angle + 0x1555u);
    if (mask == 1 || mask == 2 || mask == 3) {
        door_bit = ((mask & 1) && doors[0] != -1) || ((mask & 2) && doors[1] != -1) ? 0x20u : 0u;
        r = 0x12u | door_bit;
        if (mask != 3) a = slide_axis(right, hits[mask - 1]);
        else a = hits[0] == hits[1] ? hits[0] : nearer(right, hits[0], hits[1]);
        r |= (u32)a << 16;
    } else if (mask == 8 || mask == 16 || mask == 24) {
        door_bit = ((mask & 16) && doors[4] != -1) || ((mask & 8) && doors[3] != -1) ? 0x20u : 0u;
        r = 0x1au | door_bit;
        if (mask != 24) a = slide_axis(left, hits[mask == 16 ? 4 : 3]);
        else a = hits[3] == hits[4] ? hits[4] : nearer(left, hits[3], hits[4]);
        r |= (u32)a << 16;
    } else {
        /* Feelers that missed count here with leftover values in the
         * original; only doors that were really touched count in this port. */
        r = 2u;
        for (i = 1; i < 4; i++) if ((mask >> i & 1) && doors[i] != -1) r = 0x22u;
    }
done:
    nx_pop(64);
    return r;
}

/* 06019AA0: do two bodies touch; the direction is in the upper half. */
u32 nx_bodies_touch(u32 pos, u32 other, s32 radius, s32 top)
{
    u32 t = nx_push(24), a = t, b = t + 12u, hit = 0, part;
    s32 h = nx_body_top(other);
    nx_scene_position(pos, a); nx_scene_position(other + 0x28u, b);
    w32(a + 4u, r32(a + 8u)); w32(b + 4u, r32(b + 8u));
    if (nx_abs(h - top) <= (radius + (s32)r16u(other + 14u)) * 0x400 &&
        nx_within(b, a, (radius + (s32)r16u(other + 14u)) * 0x400)) hit = 1;
    if (!hit && r8u(other + 1u) == 1u) {
        for (part = r32(other + 0x24u); part; part = r32(part + 20u)) {
            s32 reach = r32s(part + 12u) + radius * 0x400;
            if (nx_abs(h + r32s(part + 4u) - top) > reach) continue;
            add32(b, r32(part)); add32(b + 4u, r32(part + 8u));
            if (nx_within(b, a, reach)) { hit = 3; break; }
            add32(b, 0u - r32(part)); add32(b + 4u, 0u - r32(part + 8u));
        }
    }
    if (hit) hit |= (u32)nx_atan2(r32s(a) - r32s(b), r32s(a + 4u) - r32s(b + 4u)) << 16;
    nx_pop(24);
    return hit;
}

/* 06019DDC: a creature shoves the party aside. */
u32 nx_push_party(u32 body)
{
    u32 party = r32(0x06064568u), t;
    if (r32(party + 0x24u) & 2u) return 0;
    t = nx_push(8);
    nx_distance(body + 0x28u, party + 0x28u, t, t + 4u);
    w32(party + 0x24u, r32(party + 0x24u) | 2u);
    w32(party + 0x1cu, 0x1000u); w32(party + 0x18u, 0x8000u);
    w16(party + 0x12u, r16u(t + 4u) + 0x8000u - r16u(party + 0x10u));
    nx_pop(8);
    w8(party + 3u, r8u(party + 3u) | 1u);
    nx_play_sound(0x2d, NX_NONE, 0, 0x7f);
    return 1;
}

/* 06019BEC: what a collision means for the two bodies. */
void nx_body_hit(u32 body, u32 other, u32 angle, u32 first)
{
    u32 who, kind = r8u(body + 1u), what = r8u(other + 1u), e;
    if (kind == 0) who = NX_NONE;
    else if (kind == 1u) who = r8u(body + 2u);
    else {
        if (kind == 2u) { if (what == 3u) w8(body + 4u, 3u); return; }
        nx_failed();
        return;
    }
    if (what == 1u) {
        if (first && who == NX_NONE && !r8u(other + 12u)) {
            u32 t = nx_push(4);
            s32 a;
            nx_distance(body + 0x28u, other + 0x28u, 0, t);
            a = sx(r16u(t) - (r16u(other + 16u) + r16u(other + 18u)) + 0x4000u);
            nx_pop(4);
            if (a >= 0) w8(other + 12u, a < 0x2aaa ? 2u : a < 0x5554 ? 3u : 1u);
        }
    } else if (what == 2u) { w8(other + 4u, 1u); return; }
    else if (what > 4u) nx_failed();
    if (what < 3u) return;
    {
        /* Thrown item 11 and 12 are bombs; they and spells do no blow. */
        u32 args[5], n = r8u(other + 2u);
        args[0] = who; args[1] = 1u; args[2] = (u32)(sx(angle) - r16s(body + 16u));
        args[3] = what == 3u && n != 11u && n != 12u; args[4] = other;
        e = nx_calln(0x06030d02u, 5, args);
    }
    if ((e & 1u) && kind == 1u) w8(body + 3u, r8u(body + 3u) | 0x40u);
    if (what == 3u && kind == 1u && (e & 2u)) w8(other + 2u, 0xffu);
}

/* 06019924: collision with other bodies. */
u32 nx_body_collide(u32 b)
{
    static const uint8_t against[5] = { 2, 1, 1, 7, 7 };
    u32 kind = r8u(b + 1u), i, other = BODIES;
    s32 radius = r16u(b + 14u), reach = sdiv(radius, 0x50), top = -1;
    if (kind > 4u) { nx_failed(); return 0; }
    for (i = 0; i < BODY_COUNT; i++, other += BODY_SIZE) {
        u32 hit, shoved = 0;
        if (other == b || !r8u(other)) continue;
        if (!((r8u(other + 1u) < 8u ? against[kind] >> r8u(other + 1u) : 0) & 1u)) continue;
        if (!nx_cells_near(b + 0x28u, other + 0x28u, reach + sdiv(r16u(other + 14u), 0x50) + 2)) continue;
        if (top == -1) top = nx_body_top(b);
        hit = nx_bodies_touch(b + 0x28u, other, radius, top);
        if (!hit) continue;
        if ((hit & 2u) && !kind) {     /* the party against a large creature */
            if (r32(b + 0x24u) & 1u) continue;
            w32(b + 0x24u, r32(b + 0x24u) | 1u);
            shoved = nx_push_party(other);
        } else shoved = 1;
        nx_body_hit(other, b, (u32)((s32)hit >> 16), 1);
        if (r8u(b + 1u) < 2u) nx_body_hit(b, other, (u32)(((s32)hit >> 16) + 0x8000), 0);
        return (u32)r8u(other + 1u) * 0x10000u + shoved + 1u;
    }
    return 0;
}

/* 06018CD4: one step of the party or a creature. */
u32 nx_body_walk(u32 b, s32 distance)
{
    u32 pos = b + 0x28u, saved = nx_push(24), r, radius = r16u(b + 14u) << 10, cell, hit;
    s32 angle = r16s(b + 16u) + r16s(b + 18u);

    nx_copy(saved, pos, 20u);
    if (!r32(0x060494e0u) && !r8u(b + 1u)) {
        r = (u32)nx_step(pos, distance, angle);
        if (r == NX_NONE) r = 4u;
    } else r = nx_move_circle(pos, distance, angle, (s32)radius);
    if (r & 2u) {
        if (!r8u(b + 1u)) {
            if (r & 0x10u) {          /* slide along the wall */
                s32 way = (s32)r >> 16, d = sx((u32)(way - r16s(b + 16u) - r16s(b + 18u)));
                if (d < 0) d = sx((u32)-d);
                if (d > 0x4000 || (d & 0x8000)) way += 0x8000;
                r = nx_move_circle(pos, fxmul(distance, 0xd999), way, (s32)radius);
                if (r & 2u)
                    r = nx_move_circle(pos, fxmul(distance, 0x6666), angle + (r & 8u ? -0x4000 : 0x4000), (s32)radius);
            }
        } else {
            w8(b + 12u, r & 0x10u ? (r & 8u ? 1u : 2u) : 3u);
            if (r & 0x20u) w8(b + 12u, r8u(b + 12u) | 0x80u);
        }
    }
    if (r != 4u) {
        if (!(r & 1u)) { if (!r8u(pos + 4u)) nx_floor_height(pos); }
        else {
            u32 on = 0;
            cell = nx_cell(r16s(pos), r16s(pos + 2u));
            if (nx_platform_height(cell, saved + 20u) &&
                nx_abs(r32s(saved + 20u) - r32s(pos + 16u)) < STEP_CLIMB) { on = 1; w8(pos + 4u, 1u); }
            if (!on) {
                s32 h = r32s(pos + 16u), d;
                w8(pos + 4u, 0);
                nx_floor_height(pos);
                d = r32s(pos + 16u) - h;
                if (nx_abs(d) >= STEP_CLIMB) nx_body_request(b, 0x400u, d, 0);
                w32(pos + 16u, (u32)h);
            }
        }
    }
    if (!(r & 2u)) {
        hit = nx_body_collide(b);
        if (!hit) { if (!r8u(b + 1u)) w32(b + 0x24u, r32(b + 0x24u) & ~1u); }
        else {
            nx_copy(pos, saved, 20u);
            if (hit & 1u) { w32(b + 0x18u, 0); w8(b + 3u, r8u(b + 3u) & 0xfeu); }
            r = 2u;
        }
    }
    nx_pop(24);
    if (r & 1u) {
        u32 stood = r8u(b + 4u) & 2u && r16s(b + 0x2eu) != -1;
        w8(b + 4u, 0);
        if (stood) {
            nx_switch_change(nx_thing(r16u(b + 0x2eu)), 0x80u);
            w16(b + 0x2eu, 0xffffu);
        }
    } else if (!(r8u(b + 4u) & 2u) && !(r & 2u) && nx_near_centre(pos)) w8(b + 4u, 3u);
    return r;
}

static void turn_body(u32 b, s32 ticks)
{
    s32 step = sx((u32)(r16s(b + 10u) * ticks)), left = r16s(b + 8u);
    if (nx_abs(left) < nx_abs(step)) step = left;
    add16(b + 16u, (u32)step);
    add16(b + 8u, 0u - (u32)step);
    if (!r16u(b + 8u)) w8(b + 3u, r8u(b + 3u) & 0xfdu);
}

static void party_look(u32 b, s32 ticks)
{
    s32 a = r16s(b + 6u), by = r8s(b + 5u);
    if (!by) {                      /* back to level */
        s32 n = sx((u32)(a < 1 ? a + (ticks << 7) : a - (ticks << 7)));
        w16(b + 6u, (u32)((a < 1 ? n > 0 : n < 0) ? 0 : n));
    } else {
        s32 n = sx((u32)(a + by * 0x80));
        if (by < 1) { if (n < -0x1000) n = -0x1000; }
        else if (n > 0x1000) n = 0x1000;
        w16(b + 6u, (u32)n);
    }
    w8(b + 3u, r8u(b + 3u) & 0xfbu);
    w8(b + 5u, 0);
}

/* 06018A02: move everything. Returns 1 when the view must be rebuilt. */
u32 nx_bodies_move(s32 ticks)
{
    u32 i, b = BODIES, result = 0;
    s32 fall = ticks * 0xccc;
    for (i = 0; i < BODY_COUNT; i++, b += BODY_SIZE) {
        u32 kind = r8u(b + 1u);
        if (!r8u(b)) continue;
        result = 0;
        if (r8u(b + 3u) & 0x80u) continue;
        if (kind == 2u) { nx_scripted_body(b, (u32)ticks); continue; }
        if (kind == 3u || kind == 4u) { nx_missile_move(b, ticks); continue; }
        if (kind > 4u) { nx_effect_move(b, ticks); continue; }
        if (kind == 1u) {
            w8(b + 12u, 0);
            if (r8u(b + 3u) & 0x20u) { w32(b + 0x14u, r32(b + 0x20u)); w8(b + 3u, r8u(b + 3u) & 0xdfu); }
            if (r8u(b + 3u) & 0x40u) {      /* dying: sink into the floor */
                if (r32(b + 0x14u)) {
                    s32 d = (r8u(b + 13u) & 1u ? 0x444 : 0x222) * ticks, left;
                    add32(b + 0x38u, (u32)-d);
                    left = r32s(b + 0x14u) - d;
                    w32(b + 0x14u, (u32)left);
                    if (left < 1) w8(b + 3u, r8u(b + 3u) | 0x20u);
                }
                nx_creature_node(b);
                continue;
            }
        }
        if (kind == 0 && ((r8u(b + 3u) & 4u) || r16u(b + 6u))) party_look(b, ticks);
        if (!(r8u(b + 3u) & 8u)) {
            if (r8u(b + 3u) & 2u) turn_body(b, ticks);
            if (r8u(b + 3u) & 1u) {
                s32 d = r32s(b + 0x1cu) * ticks;
                if (r32s(b + 0x18u) <= d) { d = r32s(b + 0x18u); w8(b + 3u, r8u(b + 3u) & 0xfeu); }
                add32(b + 0x18u, (u32)-d);
                result = nx_body_walk(b, d);
                if (r8u(b + 4u) & 1u) {
                    w16(b + 0x2eu, (u32)nx_step_on(b, kind == 1u ? 2u : 1u));
                    w8(b + 4u, r8u(b + 4u) & 0xfeu);
                }
            }
            if (kind == 1u) nx_creature_node(b);
        } else {
            s32 left = r32s(b + 0x14u);
            if (nx_abs(left) <= fall) {
                add32(b + 0x38u, (u32)left);
                w32(b + 0x14u, 0);
                w8(b + 3u, r8u(b + 3u) & 0xf7u);
            } else {
                add32(b + 0x38u, (u32)(left < 0 ? -fall : fall));
                add32(b + 0x14u, (u32)(left < 0 ? fall : -fall));
            }
        }
    }
    return result & 1u;
}

/* 0601E512: keep the picture of a creature in step with its body. */
void nx_creature_node(u32 b)
{
    u32 n, shown = !(r8u(b + 3u) & 0x20u) && nx_in_view(r16s(b + 0x28u), r16s(b + 0x2au));
    if (!shown) {
        if (r16s(b + 6u) != -1) { nx_remove_node(r16s(b + 6u)); w16(b + 6u, 0xffffu); }
    } else if (r16s(b + 6u) == -1) {
        n = nx_new_node(0x800u, 0, 0);
        w32(n + 24u, 0);
        w32(n + 32u, nx_creature_parts(r8u(b + 2u)));
        w16(b + 6u, r16u(n));
        w16(n + 4u, 0); w16(n + 8u, 0);
    }
    if (r16s(b + 6u) != -1) {
        n = nx_node(r16u(b + 6u));
        nx_scene_position(b + 0x28u, n + 12u);
        w32(n + 16u, r32(b + 0x38u));
        w16(n + 6u, r16u(b + 16u) + 0x8000u);
    }
    if (r8u(b + 3u) & 0x20u) {
        nx_creature_remove(r8u(b + 2u));
        nx_body_free(b);
        if (r8u(b + 13u) & 1u) nx_play_sound(0x2d, (u32)(s32)r16s(b + 0x28u), (u32)(s32)r16s(b + 0x2au), 0x7f);
    }
}

/* 0601887C */
u32 nx_body_index(u32 b) { return (b - BODIES) / BODY_SIZE; }
