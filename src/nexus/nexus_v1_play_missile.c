/* Thrown items, spells and their effects (iwa/projctl.c). */

#include "nexus_v1_play_internal.h"

enum { STEP_DOWN = 0x3333, EFFECTS = 0x06049ee0, ITEM_TABLE = 0x06064610 };

/* 06018930: fill in a new body. */
void nx_body_setup(u32 b, u32 pos, u32 kind, u32 facing)
{
    w8(b + 1u, kind); w8(b + 3u, 0); w8(b + 4u, 0); w8(b + 5u, 0);
    w16(b + 6u, 0); w16(b + 16u, facing); w16(b + 18u, 0); w16(b + 8u, 0); w16(b + 10u, 0); w16(b + 12u, 0);
    if (kind != 6u) {
        nx_copy(b + 0x28u, pos, 20u);
        nx_floor_height(b + 0x28u);
        w8(b + 0x2cu, 0);
        w32(b + 0x18u, 0); w32(b + 0x1cu, 0); w32(b + 0x14u, 0);
    }
    w16(b + 0x2eu, 0xffffu);
    if (kind == 0) { w16(b + 14u, 0x24u); w8(b + 2u, 0); w32(b + 0x20u, 0xb333u); w8(b, 2u); return; }
    if (kind == 1u) w8(b + 13u, 0);
    else if (kind <= 4u) w32(b + 0x20u, r32(pos + 16u));
    else if (kind > 7u) { nx_failed(); return; }
    w8(b, 1u);
}

/* 06018890: take a free body; the party always has the last one. */
u32 nx_new_body(u32 kind, u32 pos, u32 facing)
{
    u32 last = 0x06073acc + 0xbf4u, b = last;
    if (kind) for (b = 0x06073accu; b < last && r8u(b); b += 0x3cu) {}
    if (kind && b >= last) { nx_failed(); return 0; }
    nx_body_setup(b, pos, kind, facing);
    return b;
}

/* 0601CD52: stop the animations; returns what the effect leaves behind. */
s32 nx_effect_end(u32 b)
{
    u32 e = r32(r8u(b + 2u) * 4u + EFFECTS), n, p = b + (r8u(b + 1u) == 4u ? 0x12u : 12u);
    for (n = r8u(e + 1u); n && r8u(p) != 0xffu; n--, p++) if (r8u(p) != 0xfeu) nx_animation_stop(r8u(p));
    return r8s(e + 3u);
}

/* 0601C0A8: start an animation of the level by number. */
u32 nx_start_animation(u32 number)
{
    u32 base = r32(0x0606462cu), a, r;
    if (!base) nx_failed();
    for (a = base + 4u; r8u(a) != (number & 0xffu); a += 8u) if (r8u(a) == 0xffu) { nx_failed(); return NX_NONE; }
    w8(a + 2u, 0);
    r = nx_animation_setup(a, base + (u32)r16s(base + 2u), 1);
    return r ? r8u(r) : NX_NONE;
}

/* 0601CC6C: start the animations of an effect. */
void nx_effect_start(u32 b)
{
    u32 e = r32(r8u(b + 2u) * 4u + EFFECTS), kind = r8u(e) & 15u, p = e + 8u, i;
    u32 out = b + (kind ? 12u : 18u);
    if (r8u(e + 1u) > (kind ? 4u : 6u)) nx_failed();
    for (i = 0; i < r8u(e + 1u); i++, p += kind ? 12u : 8u) {
        u32 v = r16u(p + 6u);
        if (v & 0x8000u) w8(out + i, 0xfeu);
        else if (v & 0x4000u) w8(out + i, r8u(out + (v & 7u)));
        else {
            u32 a = nx_start_animation(v);
            w8(out + i, a);
            if ((a & 0xffffu) == 0xffffu) return;
        }
        if (kind == 2u) { w8(out + i + 1u, r8u(out + i)); return; }
    }
}

/* 0601D698: too many clouds: let the oldest one fade sooner. */
void nx_limit_clouds(u32 b)
{
    s32 least = 0x2710, count = -1, left;
    u32 i, oldest = 0;
    for (i = 0; i < 0x33u; i++) {
        u32 o = nx_body(i);
        if (!r8u(o) || r8u(o + 1u) != 7u || o == b) continue;
        count++;
        if (r16s(o + 4u) < least) { least = r16s(o + 4u); oldest = o; }
    }
    if (count <= 2) return;
    left = count == 3 ? least >> 1 : count == 4 ? least >> 2 : 1;
    if (oldest) w16(oldest + 4u, left ? (u32)left : 1u);
}

/* 0601CDBA: start an effect, in a new body or in place of a missile. */
u32 nx_effect(u32 what, u32 pos, u32 b)
{
    u32 e = r32(what * 4u + EFFECTS), kind = r8u(e) >> 4;
    if (!b) b = nx_new_body(kind, pos, 0);
    else w8(b + 1u, kind);
    w8(b + 2u, what); w8(b + 3u, 0);
    if (kind == 5u || kind == 6u) {
        w16(b + 4u, r8u(e + 2u)); w16(b + 6u, 0xffffu); w16(b + 8u, 0); w16(b + 10u, 0);
        w32(b + 16u, 0x10000u); w32(b + 20u, 0x10000u);
        w32(b + 24u, (u32)(s32)r16s(e + 4u)); w32(b + 28u, (u32)(s32)r16s(e + 6u));
        if (kind == 6u || pos) w32(b + 32u, r32(b + 0x38u) + 0xb333u);
        if (kind == 5u)
            nx_play_sound(what == 0x15u ? 0x2au : 0x29u, (u32)(s32)r16s(b + 0x28u), (u32)(s32)r16s(b + 0x2au), 0x7f);
    } else if (kind == 7u) {
        nx_limit_clouds(b);
        w16(b + 4u, 0x384u); w16(b + 6u, 0xffffu); w16(b + 8u, 0);
        w32(b + 16u, 0x10000u); w32(b + 20u, 0x10000u);
        w16(b + 10u, r8u(e + 2u) << 8);
        w32(b + 24u, (u32)(r16s(e + 4u) * 0x100)); w32(b + 28u, (u32)(r16s(e + 6u) * 0x100));
        if (!pos) add32(b + 32u, 0u - 0x5999u);
        else w32(b + 32u, r32(b + 0x38u) + 0x5999u);
    }
    nx_effect_start(b);
    return 1;
}

/* 0601CA90: the flat pictures an effect consists of. */
void nx_effect_pictures(u32 what, u32 root, u32 frames, s32 power)
{
    u32 e = r32(what * 4u + EFFECTS), left = r8u(e + 1u), kind = r8u(e) & 15u, p = e + 8u, d;
    w32(root + 24u, 0);
    d = nx_push(24);
    for (; left; left--, frames++) {
        u32 m, n, shape = r8u(p + 2u);
        if (shape == 3u) { nx_failed(); break; }
        if (r8u(frames) == 0xffu) break;
        w16(d + 12u, r8u(p) + (r8u(p) >> 3) * (u32)power);
        w16(d + 14u, r8u(p + 1u) + (r8u(p + 1u) >> 3) * (u32)power);
        w16(d + 8u, r16u(p + 4u));
        w16(d + 6u, r8u(frames) == 0xfeu ? r16u(p + 6u) & 0x7ffu : r8u(frames) | 0x800u);
        w16(d + 22u, 0xffffu);
        m = nx_flat_model(shape, 1, d, 0);
        n = nx_new_node(kind ? 0x700u : 0x600u, r16u(root), 0);
        w16(n + 4u, 0); w16(n + 6u, 0); w16(n + 8u, 0); w32(n + 12u, 0); w32(n + 16u, 0); w32(n + 20u, 0);
        if (kind == 0) {
            w32(n + 20u, r8u(p + 3u) * 0xfffffc00u);
            if (!shape) { w16(n + 4u, 0x4000u); w16(n + 8u, 0xc000u); }
            p += 8u;
        } else if (kind == 1u) {
            w32(n + 20u, 0xffffe000u);
            w32(n + 12u, (u32)(s32)r8s(p + 8u) << 10); w32(n + 16u, (u32)(s32)r8s(p + 9u) << 10);
            w16(n + 8u, r8u(p + 3u) << 8);
            p += 12u;
        } else if (kind == 2u) w16(n + 6u, left == 1u ? 0x6000u : 0x2000u);
        w32(n + 24u, m);
    }
    nx_pop(24);
}

/* 0601C8C0: make the picture of a missile. */
void nx_missile_node(u32 b)
{
    u32 kind = r8u(b + 1u), n = nx_new_node(kind == 5u ? 0x700u : 0x600u, 0, 0), m, power = (r32(b + 36u) >> 8 & 0xffu) >> 5;
    if (kind == 4u) {
        nx_effect_pictures(r8u(b + 2u), n, b + 18u, (s32)power);
        w8(b + 3u, r8u(b + 3u) & 0xfeu);
    } else if (kind == 5u || kind == 6u) nx_effect_pictures(r8u(b + 2u), n, b + 12u, 0);
    else if (kind == 7u) nx_effect_pictures(r8u(b + 2u), n, b + 12u, (s32)power);
    else if (kind == 3u) {
        u32 it = r32(ITEM_TABLE) + r8u(b + 2u) * 0x28u;
        if ((r8u(it + 3u) & 7u) == 3u) {
            m = r32((u32)(r16s(it + 22u) * 4) + r32(0x06064628u));
            if (!m) nx_failed();
        } else {
            u32 shape = r8u(it + 0x13u) & 0x20u ? 4u : 0u, d = nx_push(24), dim = r8u(it + 3u) & 0x80u;
            if (r16s(it + 22u) == -1) { w16(d + 6u, r8u((u32)(r16s(it + 20u) * 2) + r32(0x06064618u) + 1u)); dim = 1; }
            else w16(d + 6u, r16u(it + 22u));
            w16(d + 12u, r8u(it + 4u)); w16(d + 14u, r8u(it + 5u));
            w16(d + 8u, dim ? 0x6088u : 0x60a8u);
            w16(d + 22u, 0xffffu);
            m = nx_flat_model(shape, 1, d, 0);
            nx_pop(24);
            w8(b + 3u, shape ? r8u(b + 3u) & 0xfeu : r8u(b + 3u) | 1u);
        }
        w32(n + 24u, m);
    } else nx_failed();
    w16(b + 6u, r16u(n));
}

static void hide(u32 b) { if (r16s(b + 6u) != -1) { nx_remove_node(r16s(b + 6u)); w16(b + 6u, 0xffffu); } }

/* 0601D10C */
void nx_missile_show(u32 b)
{
    if (r8u(b + 1u) != 6u && !nx_in_view(r16s(b + 0x28u), r16s(b + 0x2au))) { hide(b); return; }
    if (r8u(b + 1u) == 7u) hide(b);      /* clouds are rebuilt at each size */
    if (r16s(b + 6u) == -1) nx_missile_node(b);
}

/* 0601D170: the body a missile should steer to. */
s32 nx_aim(u32 pos, s32 angle)
{
    u32 t = nx_push(8), i;
    s32 best = -1, near = 0;
    for (i = 0; i < 0x34u; i++) {
        u32 b = nx_body(i);
        s32 a;
        if (!r8u(b) || r8u(b + 1u) > 1u || (r8u(b + 1u) == 1u && r16s(b + 6u) == -1)) continue;
        nx_distance(b + 0x28u, pos, t, t + 4u);
        if (r32s(t) > 0x60000) continue;
        a = sx(r16u(t + 4u) - (u32)angle);
        if (nx_abs(a) > 0x1500) continue;
        if (best == -1 || r32s(t) < near) { near = r32s(t); best = (s32)i; }
    }
    nx_pop(8);
    return best;
}

/* 0601D24C: steer. */
void nx_missile_steer(u32 b, s32 ticks)
{
    u32 target = nx_body((u32)(s32)r8s(b + 5u)), t;
    s32 far, a, d;
    if (!r8u(target)) { w8(b + 5u, 0xffu); return; }
    t = nx_push(8);
    nx_distance(target + 0x28u, b + 0x28u, t, t + 4u);
    far = r32s(t); a = sx(r16u(t + 4u) - r16u(b + 16u));
    nx_pop(8);
    if (nx_abs(a) > 0x1500) { w8(b + 5u, 0xffu); return; }
    add16(b + 16u, (u32)((a >> 4) * ticks));
    d = r32s(target + 0x38u) + r32s(target + 0x20u) - r32s(b + 32u);
    if (nx_abs(d) < 0xcccc) add32(b + 32u, (u32)((d >> (far > 0x28000 ? 6 : 5)) * ticks));
}

/* 0601D5CC: a cloud hurts those inside it every 64 ticks. */
void nx_cloud_harm(u32 b, s32 ticks)
{
    s32 i;
    if (((r16u(b + 4u) - (u32)ticks) & 0x40u) == (r16u(b + 4u) & 0x40u)) return;
    for (i = 0; (i = nx_body_in_cell(r16u(b + 0x28u), r16u(b + 0x2au), i)) != -1; i++) {
        u32 o = nx_body((u32)i);
        if (nx_bodies_touch(b + 0x28u, o, 0x14, r32s(b + 32u)) &&
            nx_creature_blast(r8u(o + 1u) ? r8u(o + 2u) : NX_NONE, r32(b + 36u)))
            w8(o + 3u, r8u(o + 3u) | 0x40u);
    }
}

/* 0601CF04: flashes and clouds. */
void nx_effect_move(u32 b, s32 ticks)
{
    u32 kind = r8u(b + 1u), n, k;
    if (r16u(b + 10u)) add16(b + 8u, (u32)(r16s(b + 10u) * ticks));
    if (kind == 7u) {
        s32 wave = nx_cos(r16u(b + 8u)), size = r16s(b + 4u) < 0x100 ? r16s(b + 4u) << 8 : 0x10000;
        w32(b + 16u, (u32)(fxmul(wave, r32s(b + 24u)) + size));
        w32(b + 20u, (u32)(size + fxmul(wave, r32s(b + 28u))));
        nx_cloud_harm(b, ticks);
    } else for (k = 0; k < 8u; k += 4u) {
        s32 v = r32s(b + 24u + k);
        if (!v) continue;
        add32(b + 16u + k, (u32)(v * ticks));
        v -= ticks * 0x1ca;
        w32(b + 24u + k, v ? (u32)v : 0xfffffffau);
    }
    add16(b + 4u, (u32)-ticks);
    if (r16s(b + 4u) < 1 || r32s(b + 16u) < 1 || r32s(b + 20u) < 1) {
        s32 next;
        hide(b);
        next = nx_effect_end(b);
        if (next == -1) nx_body_free(b); else nx_effect((u32)next, 0, b);
        return;
    }
    if (r8u(b)) nx_missile_show(b);
    if (r16s(b + 6u) == -1) return;
    n = nx_node(r16u(b + 6u));
    if (kind == 6u) {              /* in front of the party's eyes */
        u32 party = r32(0x06064568u);
        nx_scene_position(r32(0x06064564u), n + 12u);
        nx_scene_step(n + 12u, 0xa666, r16s(party + 16u));
        w32(n + 16u, r32(r32(0x0606455cu) + 4u) + r32(r32(0x06064564u) + 16u));
        w16(n + 6u, r16u(party + 16u));
    } else {
        if (kind != 5u && kind != 7u) nx_failed();
        nx_scene_position(b + 0x28u, n + 12u);
        w32(n + 16u, r32(b + 32u));
        w16(n + 6u, kind == 5u ? r16u(r32(0x06064568u) + 16u) : 0u);
    }
    w16(n + 4u, 0); w16(n + 8u, 0);
    for (n = r32(n + 32u); n; n = r32(n + 28u)) nx_stretch_model(r32(n + 24u), r32s(b + 16u), r32s(b + 20u), 0x10000);
}

/* A thrown item comes to rest. */
static void item_lands(u32 b, s32 step)
{
    u32 pos = b + 0x28u, r = nx_move_circle(pos, step, r16s(b + 16u), 0x3c00), settled = 0, i, lie = 0;
    while ((r & 2u) && !(r & 0x10u)) {
        nx_step(pos, step << 1, r16s(b + 16u) - 0x8000);
        r = nx_move_circle(pos, step, r16s(b + 16u), 0x3c00);
    }
    if ((r & 0x12u) == 0x12u) add16(b + 16u, r & 8u ? 0x2000u : 0xe000u);
    for (i = 15; i; i--) {
        if (!(r32s(b + 32u) + STEP_DOWN < r32s(b + 0x38u) && !settled)) { settled = 1; lie = nx_can_lie(pos, 0x15, 0); }
        if (lie) {
            if (lie == 2u) w8(b + 0x2cu, 1u);
            nx_drop_item(pos, r8u(b + 2u), r16u(b + 12u), 3);
            return;
        }
        if (nx_step(pos, step << 1, r16s(b + 16u) - 0x8000) == 1) nx_floor_height(pos);
    }
    nx_drop_item(r32(0x06064568u) + 0x28u, r8u(b + 2u), r16u(b + 12u), 3);
}

/* 0601C3D8: thrown items and flying spells. */
void nx_missile_move(u32 b, s32 ticks)
{
    enum { FLYING, WALL, DOOR, FLOOR, SPENT, BODY, BOMB = 10, POISON = 11 };
    u32 pos = b + 0x28u, r, end = FLYING, t, n;
    s32 step, next = -1;

    if (r16u(b + 10u)) add16(b + 8u, (u32)(r16s(b + 10u) * ticks));
    step = fxmul(r32s(b + 28u) * ticks, 0x400);
    r = nx_move_circle(pos, step, r16s(b + 16u), (s32)r16u(b + 14u) * -0x400);
    if (r & 2u) {
        end = r & 0x20u ? DOOR : WALL;
        if (end == DOOR && r8u(b + 1u) == 3u &&     /* small things slip through a grating */
            nx_door_property(nx_door(NX_NONE, r >> 8 & 0xffu), 3) &&
            (r8u(r8u(b + 2u) * 0x28u + r32(ITEM_TABLE) + 0x13u) & 0x10u) && (nx_random() & 0xffffu) > 0x7000u) {
            r = nx_step(pos, step, r16s(b + 16u)) != 0;
            end = FLYING;
        }
    }
    if (end == FLYING) {
        if (r & 1u) {
            nx_floor_height(pos);
            w8(b + 0x2cu, 0);
            t = nx_push(4);
            if (!nx_platform_height(nx_cell(r16s(pos), r16s(pos + 2u)), t)) nx_teleport_missile(b);
            else if (r32s(t) < r32s(b + 32u)) { w32(b + 0x38u, r32(t)); w8(b + 0x2cu, 1u); }
            nx_pop(4);
        }
        if (!r8u(b + 4u)) {
            if (r32s(b + 32u) < r32s(b + 0x38u)) end = FLOOR;
            else if ((s32)add32(b + 24u, (u32)-step) < 0) end = SPENT;
        } else {
            u32 before = r32(b + 32u);
            s32 z = r32s(b + 32u) + r32s(0x06049ce8u) * ticks * (r32s(b + 24u) * 2 + ticks) + ticks * r32s(b + 20u);
            w32(b + 32u, (u32)z);
            if (z < r32s(b + 0x38u)) { w32(b + 32u, before); end = FLOOR; }
            else add32(b + 24u, (u32)ticks);
        }
    }
    if (end == FLYING && nx_body_collide(b)) end = BODY;
    if (end > DOOR) nx_step(pos, step, r16s(b + 16u) - 0x8000);
    if (end != FLYING) {
        if (r8u(b + 1u) == 3u) {
            if (end != FLOOR) {
                if (r8u(b + 2u) == 12u) { end = BOMB; w8(b + 2u, 0xffu); }
                if (r8u(b + 2u) == 11u) { end = POISON; w8(b + 2u, 0xffu); }
            }
            if (r8u(b + 2u) != 0xffu) item_lands(b, step);
        }
        hide(b);
        if (r8u(b + 1u) == 4u) {
            next = nx_effect_end(b);
            if (end == DOOR && r8u(b + 2u) == 0x12u &&
                (r32(0x0604be24u) || nx_door_property(nx_door(NX_NONE, (u32)((s32)r >> 8)), 5)))
                nx_door_command(r >> 8 & 0xffu, 1);
        } else next = end == BOMB ? 2 : end == POISON ? 16 : -1;
        if (next != -1) {
            if (next == 16 && end == BODY) nx_step(pos, 0x2800, r16s(b + 16u));
            else nx_step(pos, 0x5000, r16s(b + 16u) - 0x8000);
            nx_effect((u32)next, 0, b);
            return;
        }
        nx_body_free(b);
    }
    if (!r8u(b)) return;
    nx_missile_show(b);
    if (r8u(b + 5u) != 0xffu) nx_missile_steer(b, ticks);
    if (r16s(b + 6u) == -1) return;
    n = nx_node(r16u(b + 6u));
    nx_scene_position(pos, n + 12u);
    w32(n + 16u, r32(b + 32u));
    if (r8u(b + 3u) & 1u) w16(n + 6u, r16u(b + 10u) ? r16u(b + 8u) : r16u(b + 16u) + 0xb000u);
    else w16(n + 6u, r16u(b + 16u));
    w16(n + 4u, 0); w16(n + 8u, 0);
    if (!(r8u(b + 3u) & 1u))
        for (n = r32(n + 32u); n; n = r32(n + 28u)) w16(n + 6u, r16u(r32(0x06064568u) + 16u) - r16u(b + 16u));
}

/* 0601D458: bodies run by the level program. */
void nx_scripted_body(u32 b, u32 ticks)
{
    u32 r = 0, n;
    w16(b + 18u, ticks);
    nx_level_event(r8u(b + 2u), b);
    if (r32(b + 36u)) r = nx_move_circle(b + 0x28u, r32s(b + 36u), r16s(b + 16u), (s32)r16u(b + 14u) * -0x400);
    if (!(r & 2u)) {
        nx_floor_height(b + 0x28u);
        if (nx_body_collide(b)) nx_level_event(r8u(b + 2u), b);
    } else { w8(b + 4u, 2u); nx_level_event(r8u(b + 2u), b); }
    if (!r8u(b + 2u)) {
        if (r16s(b + 6u) != -1) nx_remove_node(r16s(b + 6u));
        nx_body_free(b);
        return;
    }
    if (r8u(b + 5u) == 0xffu) return;
    if (!nx_in_view(r16s(b + 0x28u), r16s(b + 0x2au))) hide(b);
    else if (r16s(b + 6u) == -1) w16(b + 6u, r16u(nx_new_node(0x600u, 0, 0)));
    if (r16s(b + 6u) == -1) return;
    n = nx_node(r16u(b + 6u));
    nx_scene_position(b + 0x28u, n + 12u);
    w32(n + 16u, r32(b + 32u) + r32(b + 0x38u));
    w16(n + 4u, r16u(b + 8u)); w16(n + 6u, r16u(b + 10u)); w16(n + 8u, r16u(b + 12u));
    w32(n + 24u, r32(r8u(b + 5u) * 4u + r32(0x06064584u)));
}
