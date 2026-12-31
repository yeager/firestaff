/* Doors, moving platforms, switches, plates and texture animation
 * (iwa/movobj.c, swctrl.c, animtask.c, itline.c, overlay.c, dmsound.c). */

#include "nexus_v1_play_internal.h"
#include "nexus_v1_play_platform.h"

/* 0601F4DE: call the level program. */
u32 nx_level_event(u32 index, u32 arg)
{
    u32 magic = r32(0x060792acu);
    if (r8u(magic + 4u) != 'S' || r8u(magic + 5u) != 'C') nx_failed();
    return nx_call(0x00200010u, index, arg, 0, 0);
}

/* ---- sound requests ---- */

/* 0601E8D2 */
u32 nx_loop_slot(void)
{
    u32 i, s = 0x06079150u;
    for (i = 0; i < 16u; i++, s += 12u) if (r8u(s + 1u) == 0xffu) return s;
    nx_failed();
    return s;
}

/* 0601E8FC: repeating sound at a place; period in the upper half. */
u32 nx_loop_sound(u32 what, u32 x, u32 y, u32 volume)
{
    u32 s = nx_loop_slot();
    w8(s + 1u, 1u); w8(s + 2u, what); w8(s + 3u, volume); w8(s + 4u, x); w8(s + 5u, y);
    w8(s + 6u, 0xffu); w8(s + 7u, volume >> 8);
    w16(s + 8u, what >> 16); w16(s + 10u, 0);
    return s;
}

/* 0601E850: let a repeating sound end. */
void nx_loop_stop(u32 i)
{
    u32 s = (i * 12u & 0xffu) + 0x06079150u;
    if (r8u(s + 1u) == 1u) w8(s + 1u, 2u);
}

/* 0601EA88: sound at a place (x -1: at the party). */
u32 nx_play_sound(u32 what, u32 x, u32 y, s32 volume)
{
    s32 far = 0;
    u32 q = 0x06079214u;
    if ((s32)x >= 0) {
        u32 t = nx_push(28), p = t + 4u;
        w16(p, x); w16(p + 2u, y); w32(p + 8u, 0); w32(p + 12u, 0);
        nx_distance(p, r32(0x06064564u), t, t + 24u);
        far = r32s(t);
        nx_pop(28);
    }
    if (far >= 0xa0000) return NX_NONE;
    w32(0x06079220u, 0);
    volume -= (s32)sx((u32)far >> 16) * 4;
    if (volume < 0x40) volume = 0x40;
    w16(q, 0x4000u | (what & 0xffu) >> 6);
    w8(q + 2u, 0);   /* upper bits of the next field */
    nx_set_bits(q, 16, 8, what & 0x3fu);
    w8(q + 4u, 0); w8(q + 5u, 0xffu); w8(q + 6u, (u32)volume); w8(q + 7u, 0);
    w8(q + 3u, 3u);
    return nx_sound_request(q);
}

/* ---- doors ---- */

/* 0601A412: does the closing door meet somebody. */
u32 nx_door_meets_body(u32 d)
{
    s32 bottom = -1;
    u32 i, met = 0;
    if (r32s(d + 8u) > 0xce0000) return 0;
    for (i = 0; i < 0x34u; i++) {
        u32 b = nx_body(i), kind = r8u(b + 1u), args[5];
        if (!r8u(b) || kind > 1u || r16u(b + 0x28u) != r8u(d + 1u) || r16u(b + 0x2au) != r8u(d)) continue;
        if ((r8u(d + 2u) & 7u) == 2u) {
            if (bottom == -1) bottom = fxmul((s32)(r8u(d + 5u) << 10), r32s(d + 8u) >> 8);
            if (r32s(b + 0x20u) + (kind ? 0x8000 : 0x4ccc) < bottom) continue;
        } else if (r32s(d + 8u) > 0xb40000) return met;
        met = 1;
        args[0] = kind ? r8u(b + 2u) : NX_NONE; args[1] = 1; args[2] = 0; args[3] = 3;
        args[4] = nx_door_property(d, 2);
        if (nx_door_property(d, 1) == 2u) args[4] |= 0x10u;
        if (nx_calln(0x06030d02u, 5, args) & 1u) w8(b + 3u, r8u(b + 3u) | 0x40u);
    }
    return met;
}

static void door_state(u32 d, u32 state) { w8(d + 2u, (r8u(d + 2u) & 15u) | state); }

static void door_quiet(u32 d)
{ if (r8u(d + 12u) != 0xffu) { nx_loop_stop((u32)(s32)r8s(d + 12u)); w8(d + 12u, 0xffu); } }

/* 06019EE6: states 0 closed, 1 open, 2 opening, 3 closing, 4 broken,
 * 5 bouncing back from somebody. */
void nx_doors_move(s32 ticks)
{
    u32 d;
    for (d = r32(level(0x30)); r8u(d) != 0xffu; d += 16u) {
        u32 state = r8u(d + 2u) & 0xf0u;
        if (state == 0x20u) {
            if ((s32)add32(d + 8u, (u32)ticks * 0x1ccccu) >= 0x1000000) {
                w32(d + 8u, 0x1000000u);
                door_state(d, 0x10u);
                door_quiet(d);
            }
        } else if (state == 0x30u) {
            add32(d + 8u, 0u - (u32)ticks * 0x1ccccu);
            if (nx_door_meets_body(d)) {
                if (r8u(d + 7u) == 0xffu) door_state(d, 0x50u);
                else {
                    u32 own = r8u(d + 3u) & 0x7fu, i = own, leaf = d;
                    if (r8u(d + 7u) != own) leaf = nx_door(NX_NONE, r8u(d + 7u));
                    for (;;) {
                        door_state(leaf, 0x50u);
                        if (own < i) add32(leaf + 8u, 0u - (u32)ticks * 0x48000u);
                        if (r8u(leaf + 6u) == 0xffu) break;
                        i = r8u(leaf + 6u);
                        leaf = nx_door(NX_NONE, i);
                    }
                }
            }
            if (r32s(d + 8u) < 1) { w32(d + 8u, 0); door_state(d, 0); door_quiet(d); }
        } else if (state == 0x50u) {
            if ((s32)add32(d + 8u, (u32)ticks * 0x2b333u) >= 0xe60000) door_state(d, 0x30u);
        } else continue;
        nx_move_door_node(d);
    }
}

/* 0601A09C: 0 toggle, 1 open, 2 close a door and its other leaves. */
u32 nx_door_command(u32 number, u32 what)
{
    u32 d = r32(level(0x30)) + number * 16u, first = 1, changed = 0;
    if (r8u(d + 7u) != 0xffu && r8u(d + 7u) != (r8u(d + 3u) & 0x7fu)) d = nx_door(NX_NONE, r8u(d + 7u));
    for (;; first = 0) {
        u32 state = r8u(d + 2u) & 0xf0u;
        if (state != 0x40u) {
            if (what == 0) { state = state == 0 || state == 0x30u ? 0x20u : 0x30u; changed = 1; }
            else if (what == 1u) { if (state != 0x10u) { state = 0x20u; changed = 1; } }
            else if (what == 2u && state) { state = 0x30u; changed = 1; }
            door_state(d, state);
            if (first && r8u(d + 12u) == 0xffu && (state == 0x30u || state == 0x20u))
                w8(d + 12u, r8u(nx_loop_sound(r32((r8u(d + 13u) & 7u) * 4u + 0x06049c68u), r8u(d + 1u), r8u(d), 0x7f)));
        }
        if (r8u(d + 6u) == 0xffu) break;
        d = nx_door(NX_NONE, r8u(d + 6u));
    }
    return changed;
}

/* ---- moving platforms ---- */

static void refresh_column(u32 job, u32 column)
{
    u32 x = r16u(job + 4u), y = r16u(job + 6u);
    s32 n = nx_column_node(x, y);
    if (n != -1) nx_place_column(nx_node((u32)n), column, r16s(job + 4u), r16s(job + 6u));
}

static u32 have_node(u32 job) { return nx_column_node(r16u(job + 4u), r16u(job + 6u)) != -1; }

/* 0601A640: run the twelve movement jobs. */
void nx_moving_objects(s32 ticks)
{
    u32 j, i, k;
    for (j = 0x06074704u, i = 0; i < 12u; i++, j += 12u) {
        u32 job = r32(j + 8u), cell, col;
        s32 b;
        if (!job || r16s(j) == -1 || r16s(j) == -2) continue;
        if (r16s(job + 2u)) {
            add16(j, (u32)ticks);
            if (r16s(job + 2u) < r16s(j)) { w32(j + 8u, 0); ticks -= r16s(j) - r16s(job + 2u); }
        }
        cell = nx_cell(r16s(job + 4u), r16s(job + 6u));
        switch (r8u(job)) {
        case 1: {
            static const uint8_t field[3] = { 0x14, 2, 0x16 };
            col = nx_column(nx_bits(cell + 4u, 8, 12));
            for (k = 0; k < 3u; k++) {
                add32(col + 4u + k * 4u, (u32)(ticks * r16s(job + 8u + k * 2u) * 0x40));
                add16(col + field[k], (u32)(ticks * r16s(job + 14u + k * 2u)));
            }
            refresh_column(job, col);
            break;
        }
        case 2: {
            s32 h = cell_height(cell) >> 11, steps, speed = r16s(job + 8u);
            add16(j + 4u, (u32)ticks);
            steps = r16s(j + 4u) >> 1;
            w16(j + 4u, r16u(j + 4u) & 1u);
            if (!steps) break;
            h += steps * speed;
            if (speed < 1 ? h <= (s32)r16u(job + 10u) : (s32)r16u(job + 10u) <= h) {
                h = r16u(job + 10u);
                w32(j + 8u, 0);
            }
            nx_set_bits(cell, 22, 10, (u32)h);
            if (nx_in_view(r16s(job + 4u), r16s(job + 6u))) w32(NX_REDRAW, 1u);
            for (b = 0; (b = nx_body_in_cell(r16u(job + 4u), r16u(job + 6u), b)) != -1; b++)
                nx_floor_height(nx_body((u32)b) + 0x28u);
            break;
        }
        case 3: {
            s32 speed = r32s(job + 8u), end = r32s(job + 12u);
            col = nx_column(nx_bits(cell + 4u, 8, 12));
            add32(col + 8u, (u32)(speed * ticks));
            if (speed < 1 ? r32s(col + 8u) <= end : end <= r32s(col + 8u)) { w32(col + 8u, (u32)end); w32(j + 8u, 0); }
            if (have_node(job)) {
                refresh_column(job, col);
                if (nx_find_thing(r16u(job + 4u), r16u(job + 6u), 0x10u, 0)) w32(NX_REDRAW, 1u);
            }
            for (b = 0; (b = nx_body_in_cell(r16u(job + 4u), r16u(job + 6u), b)) != -1; b++)
                add32(nx_body((u32)b) + 0x38u, (u32)(speed * ticks));
            break;
        }
        case 4:
            col = nx_column(nx_bits(cell + 4u, 8, 12));
            w32(job + 12u, col); w32(job + 8u, (u32)ticks);
            if (nx_level_event(r8u(job + 1u), job)) { w32(j + 8u, 0); w8(job + 1u, 0); }
            refresh_column(job, col);
            break;
        default: break;
        }
        if (!r32(j + 8u) && r8u(job + 1u)) nx_level_event(r8u(job + 1u), job);
    }
}

/* ---- texture animation ---- */

/* 0601BCFE */
void nx_animations_unshown(void)
{
    u32 i, a = 0x06074ce8u;
    for (i = 0; i < 8u; i++, a += 32u) if (r8u(a + 2u) != 0x7fu && r8u(a + 1u)) w8(a + 2u, 0x7fu);
}

/* 0601BE06: advance every animation. */
void nx_animate(s32 ticks)
{
    u32 a = 0x060747a8u, i;
    w32(0x06049c94u, r32s(0x06049c94u) < ticks ? 0u : r32(0x06049c94u) - (u32)ticks);
    for (i = 0; i < 0x5cu; i++, a += 16u) {
        u32 p;
        if (r8u(a + 2u) & 0x7fu) { if (r8u(a + 2u) == 2u) w8(a + 2u, 0x7fu); continue; }
        p = r32(a + 12u);
        add16(a + 4u, (u32)ticks);
        for (;;) {
            s32 wait = r16u(p + 2u) & 0x3fffu;
            u32 end = 0, again;
            if (r16s(a + 4u) < wait) break;
            add16(a + 4u, (u32)-wait);
            do {
                u32 v = r16u(p + 4u);
                again = 0;
                p += 4u;
                if (v == 0xfffcu) w16(a + 10u, r16u(a + 10u) ^ 0x8000u);
                else if (v == 0xfffdu) w16(a + 10u, r16u(a + 10u) ^ 0x4000u);
                else if (v == 0xfffeu) { p += (u32)((r16s(p + 2u) - 1) * 4); again = 1; }
                else if (v == 0xffffu) { w8(a + 2u, (r8u(a + 2u) & 0x7fu) | 2u); end = 1; }
                else if (v & 0x8000u) { }
                else if (r8u(a + 1u) == 1u) w16(a + 10u, v);
                else {
                    w16(a + 10u, (r16u(a + 10u) & 0xc000u) | (v ? v : r16u(0x06049b0au)));
                    w16(a + 8u, (r16u(p + 2u) & 0x8000u ? 0x5088u : 0x50a8u) | (r16u(p + 2u) & 0x4000u ? 0x100u : 0u));
                }
            } while (again);
            if (end) break;
        }
        w32(a + 12u, p);
        if (r8u(a + 1u) == 1u && r16s(a + 8u) != -1)
            w32(nx_node(r16u(a + 8u)) + 24u, r16u(a + 10u) ? r32((u32)(r16s(a + 10u) * 4) + r32(0x06064584u)) : 0u);
    }
}

/* 0601C014: free animation slot for objects (1) or switches (2). */
u32 nx_animation_slot(u32 kind)
{
    u32 i = kind == 2u ? 0x54u : 0x14u, end = kind == 2u ? 0x5cu : 0x54u, a;
    for (a = i * 16u + 0x060747a8u; r8u(a + 2u) != 0x7fu; a += 16u) if (++i >= end) { nx_failed(); return 0; }
    if (kind == 2u) w32(a + 12u, (i - 0x54u) * 16u + 0x06074d68u);
    return a;
}

/* 0601C120 */
void nx_animation_stop(u32 i) { w8(i * 16u + 0x060747aau, 0x7fu); }

/* 0601BD80: show one picture for a while, then another. */
u32 nx_animate_switch(u32 model, u32 ticks, u32 first, u32 then, u32 mode)
{
    u32 a = nx_animation_slot(2), p = r32(a + 12u), dim;
    if (model <= 1u) {
        w8(a + 1u, model); w8(a + 2u, 0); w16(a + 10u, first); w16(a + 6u, 0);
        dim = !model && !(mode & 0x20u) ? 0x8000u : 0u;
        w16(p, first); w16(p + 2u, ticks | dim); w16(p + 4u, then); w16(p + 6u, dim); w16(p + 8u, 0xffffu);
        w32(0x06049c94u, ticks << 1);
    }
    w16(a + 4u, 0);
    w16(a + 8u, mode);
    return r8u(a);
}

/* ---- the event queue (iwa/itline.c) ---- */

/* 0601FBEE: count down queued events and run those that are due. */
void nx_timers_run(s32 ticks)
{
    u32 i, e = 0x060792ecu;
    w32(0x060794ecu, (u32)ticks);
    for (i = 0; i < 0x40u; i++, e += 8u) {
        if (r16s(e) == -1) continue;
        if (sx((u32)ticks) < r16s(e)) add16(e, (u32)-ticks);
        else if (!nx_call(r32(0x0604a530u + r8u(e + 2u) * 4u), e, 0, 0, 0)) w16(e, 0xffffu);
    }
}

/* 0601FB8E */
u32 nx_timer_slot(u32 index)
{
    u32 i;
    for (i = 0; i < 0x40u; i++)
        if (r16s(0x060792ecu + i * 8u) == -1) { w32(index, i); return 0x060792ecu + i * 8u; }
    return 0;
}

/* 0601FB3A: queue an event, or a list of them ending with -1. */
s32 nx_timer_add(u32 from, u32 many)
{
    u32 t = nx_push(4);
    s32 n = -1, slot;
    do {
        u32 e = nx_timer_slot(t);
        if (!e) { nx_pop(4); return n; }
        nx_copy(e, from, 8u);
        from += 8u;
        n++;
    } while (many && r16s(from) != -1);
    slot = r32s(t);
    nx_pop(4);
    return many ? 0 : slot;
}

/* ---- switches and plates ---- */

/* 0601B652: what a simple switch does to its door. */
u32 nx_switch_door(u32 result, u32 action, u32 flags)
{
    u32 what = r8u(action + 2u) & 0x7fu;
    if (what == 3u) what = flags & 8u ? 1u : 2u;
    return nx_door_command(r8u(action + 1u), what) ? result | 1u : result;
}

/* 0601B260: something changes on a plate. Causes: 1 party, 2 creature,
 * 4 item, 8 and 10 missiles, 80 left. */
u32 nx_switch_change(u32 t, u32 cause)
{
    u32 r = 0, sound = NX_NONE, kind = r8u(t + 9u) & 7u;
    cause &= 0xffu;
    if (kind == 2u) {
        if (r8u(t + 12u) == 4u) {
            w8(t + 9u, cause == 4u ? r8u(t + 9u) | 8u : r8u(t + 9u) & 0xf7u);
            r = 4;
        }
        if ((r8u(t + 9u) & 8u) && (cause & r8u(t + 12u))) r |= 0x40u;
        return r;
    }
    if ((cause & 7u) && (r8u(t + 9u) & 8u)) return 0x20u;
    if (cause == 0x80u) {
        u32 want;
        if (!(r8u(t + 9u) & 8u)) return 0;
        want = (r8u(t + 12u) & 1u ? 8u : 0u) | (r8u(t + 12u) & 2u ? 4u : 0u) | (r8u(t + 12u) & 4u ? 2u : 0u);
        if (!nx_plate_load(r8u(t + 2u), r8u(t + 3u), want, 0)) { w8(t + 9u, r8u(t + 9u) & 0xf7u); r = 4; }
        else { if (kind != 3u) return 0x20u; r = 0x20; }
    }
    if (!(cause & r8u(t + 12u))) return r;
    if (cause & 7u) { r |= 4u; w8(t + 9u, r8u(t + 9u) | 8u); }
    if (kind == 0) {
        if (cause & 1u) sound = 0x12;
        r = nx_switch_door(r, t + 12u, r8u(t + 9u));
    } else if (kind == 3u) {
        u32 e;
        if (cause & 1u) sound = 0x12;
        e = nx_level_event(r8u(t + 13u), t);
        if (e & 1u) { r &= ~4u; w8(t + 9u, r8u(t + 9u) ^ 8u); }
        if (e & 2u) { sound = e >> 8 & 0xffu; if (sound == 0xffu) sound = NX_NONE; }
    } else nx_failed();
    if (sound != NX_NONE) nx_play_sound(sound, NX_NONE, NX_NONE, 0x7f);
    return r;
}

static u32 stands_there(u32 b, u32 x, u32 y)
{
    return r16u(b + 0x28u) == (x & 0xffffu) && r16u(b + 0x2au) == (y & 0xffffu) &&
           (r8u(b + 4u) & 2u) && r16s(b + 0x2eu) != -1;
}

/* 0601B810: what lies on the plate in a cell (1 plate, 2 item, 4 creature,
 * 8 party); out gets its number, -2 for a plate made by the level program. */
u32 nx_plate_load(u32 x, u32 y, u32 want, u32 out)
{
    u32 cell = nx_cell((s32)x, (s32)y), r, i;
    if (!(r8u(cell + 4u) & 1u)) {
        u32 t = nx_push(4), found, n;
        found = r8u(cell + 1u) & 0x40u ? nx_find_thing(x, y, 0x12u, t) : 0;
        n = r32(t);
        nx_pop(4);
        if (!found) return 0;
        if (out) w32(out, n);
    } else if (out) w32(out, 0xfffffffeu);
    r = want & 1u;
    if ((want & 2u) && nx_find_thing(x, y, 0x10u, 0)) r |= 2u;
    if (want & 4u)
        for (i = 0; i < 0x33u; i++) if (r8u(nx_body(i) + 1u) == 1u && stands_there(nx_body(i), x, y)) r |= 4u;
    if ((want & 8u) && stands_there(r32(0x06064568u), x, y)) r |= 8u;
    return r;
}

/* 0601B606: show the other state of a plate. */
void nx_show_plate(s32 node, u32 t)
{
    u32 d, n;
    if (r8u(t + 7u) == r8u(t + 6u)) return;
    d = nx_push(24);
    w16(d + 20u, 0);
    nx_floor_look(t, d);
    n = nx_node((u32)node);
    if (r16u(d + 4u) == 3u) w32(n + 24u, r32(d + 16u));
    else {
        u32 f = r32(r32(n + 24u) + 16u);
        w16(f + 8u, r16u(d + 8u)); w16(f + 10u, r16u(d + 6u));
    }
    nx_pop(24);
}

static void plate_changed(s32 thing, u32 t, u32 r)
{ s32 n; if ((r & 4u) && (n = nx_thing_node(thing)) != -1) nx_show_plate(n, t); }

static u32 plate_of_level(u32 x, u32 y, u32 cause)
{
    u32 e = 0x06074794u;
    w8(e + 2u, x); w8(e + 3u, y); w8(e + 12u, cause);
    return nx_level_event(r8u(e + 13u), e);
}

/* 0601BA08: a plate that sends the walker somewhere else. */
void nx_teleport_body(u32 b, u32 action)
{
    if (!r8u(b + 1u)) {
        u32 e = 0x0604a0d8u;
        if (!(r8u(action + 3u) & 0x80u)) e = r32(e + 4u);
        else e = nx_holds_9f() ? r32(e + 16u) : r32(e);
        w8(e + 4u, r8u(action + 1u)); w8(e + 5u, r8u(action + 2u)); w16(e + 6u, r8u(action + 3u) << 14);
        w8(e + 3u, nx_body_index(b));
        nx_views_close();
        nx_events_stop();
        if (nx_timer_add(e, 1)) nx_failed();
    } else if (r8u(b + 1u) == 1u && (r8u(action + 3u) & 0x80u) &&
               !nx_creature_crushed(r8u(b + 2u))) {
        w8(b + 3u, r8u(b + 3u) | 0x40u);
        w32(b + 0x14u, r32(b + 0x20u) + 0x8000u);
        w8(b + 13u, r8u(b + 13u) | 1u);
        nx_play_sound(0x3b, (u32)(s32)r16s(b + 0x28u), (u32)(s32)r16s(b + 0x2au), 0x7f);
    }
}

/* 0601BAE6: the same for an item lying there. */
void nx_teleport_item(u32 x, u32 y, u32 action)
{
    u32 e = r32(0x0604a0d8u + (r8u(action + 3u) & 0x80u ? 12u : 8u));
    w8(e + 3u, r8u(action + 1u)); w8(e + 4u, r8u(action + 2u)); w8(e + 5u, x); w8(e + 6u, y);
    if (nx_timer_add(e, 1)) nx_failed();
}

/* 0601B6C8: a body steps on the middle of its square. */
s32 nx_step_on(u32 b, u32 cause)
{
    u32 tmp = nx_push(4), x = (u32)(s32)r16s(b + 0x28u), y = (u32)(s32)r16s(b + 0x2au), t, r;
    u32 here = nx_plate_load(x, y, 1, tmp);
    s32 thing = r32s(tmp);
    nx_pop(4);
    if (!here) return -1;
    if (thing == -2) { plate_of_level(x, y, cause); return -1; }
    t = nx_thing((u32)thing);
    r = nx_switch_change(t, cause);
    if (r & 0x40u) nx_teleport_body(b, t + 12u);
    if (!r) return -1;
    plate_changed(thing, t, r);
    return thing;
}

/* 0601B766: an item is laid in or taken from a cell. */
s32 nx_plate_event(u32 x, u32 y, u32 cause)
{
    u32 tmp = nx_push(4), t, r, here;
    s32 thing;
    x = (u32)sx(x); y = (u32)sx(y);
    here = nx_plate_load(x, y, 1, tmp);
    thing = r32s(tmp);
    nx_pop(4);
    if (!here) return -1;
    if (thing == -2) { plate_of_level(x, y, cause); return -1; }
    t = nx_thing((u32)thing);
    r = nx_switch_change(t, cause);
    if (r & 0x40u) nx_teleport_item(x, y, t + 12u);
    if (!r) return -1;
    plate_changed(thing, t, r);
    return thing;
}

/* 0601BB5C: teleporter in the way of a missile. */
u32 nx_teleport_missile(u32 b)
{
    u32 tmp = nx_push(4), t, here = nx_plate_load((u32)(s32)r16s(b + 0x28u), (u32)(s32)r16s(b + 0x2au), 1, tmp);
    s32 thing = r32s(tmp);
    nx_pop(4);
    if (!here || thing == -2) return 0;
    t = nx_thing((u32)thing);
    if (!(r8u(t + 9u) & 8u) || !((r8u(b + 1u) == 3u ? 8u : 0x10u) & r8u(t + 12u))) return 0;
    if ((r8u(t + 9u) & 7u) != 2u) return r8u(t + 9u) & 7u;
    if (r8u(t + 15u) & 0x80u) return r8u(t + 15u);
    w16(b + 0x28u, r8u(t + 13u)); w16(b + 0x2au, r8u(t + 14u));
    w32(b + 0x30u, 0); w32(b + 0x34u, 0);
    w16(b + 16u, r8u(t + 15u) << 14);
    nx_play_sound(0x28, r8u(t + 13u), r8u(t + 14u), 0x7f);
    return 1;
}

/* 0601B3F8: press a switch, or use an item (key) on a lock. */
u32 nx_press_switch(u32 t, u32 by_hand, u32 item)
{
    u32 kind = r8u(t + 7u) & 7u, r, sound = 0x11;
    if (kind == 1u) {
        if ((r8u(t + 7u) & 8u) || item == NX_NONE) return 0;
        r = 0;
        if (r8u(t + 8u) == (item & 0xffu)) {
            sound = 0x10;
            nx_door_command(r8u(t + 9u), 1);
            w8(t + 7u, r8u(t + 7u) ^ 8u);
            r = 7;
        } else sound = 0x19;
    } else {
        if (by_hand & (r8u(t + 8u) == 0)) return 0;
        if (!(r8u(t + 7u) & 0x10u)) { r = 4; w8(t + 7u, r8u(t + 7u) ^ 8u); }
        else {
            if (r32(0x06049c94u)) return 0;
            r = 8;
            w8(t + 7u, r8u(t + 7u) | 8u);
        }
        kind = r8u(t + 7u) & 7u;
        if (kind == 0) r = nx_switch_door(r, t + 8u, r8u(t + 7u));
        else if (kind == 3u) {
            u32 e = nx_level_event(r8u(t + 9u), t);
            if (e & 1u) { r &= ~4u; w8(t + 7u, r8u(t + 7u) ^ 8u); }
            if (e & 2u) { sound = e >> 8 & 0xffu; if (sound == 0xffu) sound = NX_NONE; }
        } else if (kind != 2u) nx_failed();
    }
    if (sound != NX_NONE) nx_play_sound(sound, NX_NONE, NX_NONE, 0x7f);
    return r;
}

/* 0601B536: show a pressed switch. */
void nx_show_switch(u32 r, u32 node, u32 t)
{
    u32 d, n, spring = r & 8u;
    if (r8u(t + 5u) == r8u(t + 4u)) {
        if (spring) w8(t + 7u, r8u(t + 7u) & 0xf7u);
        return;
    }
    d = nx_push(24);
    nx_column_look(t, d);
    n = nx_node(node);
    if (r16u(d + 2u) == 3u) {
        w32(n + 24u, r32(d + 20u));
        if (spring) nx_animate_switch(1, 12, r8u(t + 5u), r8u(t + 4u), r16u(n));
    } else {
        u32 f = r32(r32(n + 24u) + 16u);
        w16(n + 6u, r16u(d + 10u));
        w16(f + 8u, r16u(d + 8u));
        if (!spring) w16(f + 10u, r16u(d + 6u));
        else w16(f + 10u, nx_animate_switch(0, 12, r16u(d + 16u), r16u(d + 18u), r16u(d + 8u)) + 0x800u);
    }
    if (spring) w8(t + 7u, r8u(t + 7u) & 0xf7u);
    nx_pop(24);
}

/* ---- music and light ---- */

/* The sound driver is outside the game program: 06040BBC hands it a request. */
u32 nx_sound_request(u32 q) { return nx_platform_sound(q); }

static u32 simple_request(u32 what)
{
    w8(0x06079217u, what);
    return nx_sound_request(0x06079214u);
}

/* 0601E8AC */
void nx_loops_clear(void)
{
    u32 i;
    for (i = 0; i < 16u; i++) { w8(0x06079150u + i * 12u, i); w8(0x06079151u + i * 12u, 0xffu); }
    w32(0x06079220u, 0);
}

/* 0601E81A: silence; also the repeating sounds. */
void nx_sound_stop(u32 loops)
{
    u32 i;
    if (loops) for (i = 0; i < 16u; i++) nx_loop_stop(i);
    w8(0x06079217u, 4u); w16(0x06079214u, 0xffu); w8(0x06079216u, 0);
    nx_sound_request(0x06079214u);
}

/* 0601E780: start the sound program. */
u32 nx_sound_init(void)
{
    u32 r;
    if (simple_request(1)) nx_failed();
    w16(0x06079210u, 0xffffu);
    r = simple_request(0x14);
    w32(0x0607921cu, !(r == 10u || r == 6u || r == 7u));
    return r;
}

/* 0601E7D4: load the sounds of a level. */
void nx_level_music(u32 number)
{
    u32 bank = r8u(number + 0x0604a0f0u);
    nx_sound_stop(1);
    w8(0x06079217u, 2u);
    w8(0x06079214u, 0); w8(0x06079215u, bank);
    if (nx_sound_request(0x06079214u)) nx_failed();
    w16(0x06079210u, bank);
    nx_loops_clear();
}

/* 0601E94E: repeating sounds, and now and then a distant noise. */
void nx_sounds_run(s32 ticks)
{
    u32 i, s = 0x06079150u;
    ticks = sx((u32)ticks);
    for (i = 0; i < 16u; i++, s += 12u) {
        if (r8u(s + 1u) == 0xffu) continue;
        if (r16s(s + 10u) <= ticks) {
            add16(s + 10u, r16u(s + 8u));
            if (r8u(s + 1u) == 2u) { w8(s + 1u, 0xffu); continue; }
            w8(s + 6u, nx_play_sound((u32)(s32)r8s(s + 2u), (u32)(s32)r8s(s + 4u), (u32)(s32)r8s(s + 5u), r8s(s + 3u)));
            if (r8u(s + 7u) && !add8(s + 7u, 0xffu)) w8(s + 1u, 2u);
        }
        add16(s + 10u, (u32)-ticks);
    }
    if ((s32)add32(0x06079220u, (u32)ticks) < 0x258) return;
    if (r32(0x06079224u) && !(r32(0x0607921cu) && simple_request(0x14) == 3u)) {
        u32 clock = r32(0x0604b984u), e = 0x0604a100u + (((clock >> 4) + nx_random()) & 7u) * 4u, q = 0x06079214u;
        w32(q, 0);
        w8(q + 2u, r8u(e)); w8(q + 4u, 0); w8(q + 5u, 0xffu); w8(q + 6u, r8u(e + 1u)); w8(q + 7u, 0);
        w8(q + 3u, 3u);
        nx_sound_request(q);
        add32(0x06079220u, (u32)-r16s(e + 2u));
        return;
    }
    w32(0x06079220u, 0);
}

/* 0601EB5E: play a disc track. */
u32 nx_track_play(u32 volume, u32 track, u32 repeat)
{
    if (!r8u(0x06082cfcu) || !r32(0x0607921cu)) return 0;
    w16(0x06079214u, 0x4000u | (repeat ? 0x1000u : 0u) | (volume & 0x3fu));
    w8(0x06079216u, track << 3 | track);
    return simple_request(0x10);
}

/* 0601EBCE, 0601EC18, 0601EC24, 0601EC56, 0601EC70: stop, ask, playing,
 * pause and continue. */
u32 nx_track_stop(void)
{ if (!r32(0x0607921cu)) return 0; w16(0x06079214u, 1u); return simple_request(0x11); }
u32 nx_track_state(void) { return simple_request(0x14); }
u32 nx_track_playing(void) { return r32(0x0607921cu) && simple_request(0x14) == 3u; }
u32 nx_track_pause(void) { return r32(0x0607921cu) ? simple_request(0x12) : 0; }
u32 nx_track_continue(void) { return r32(0x0607921cu) ? simple_request(0x13) : 0; }

/* 0601ECA4: run a light effect. */
void nx_light_effect(u32 which)
{
    u32 p = r32(which * 4u + 0x0604a4f0u);
    if (which == 1u) p += (r8u(0x06079228u) - 3u) * 5u;
    w32(0x0604a514u, p);
    w32(0x06079230u, r8u(p + 4u));
}

/* 0601EF10: colours of the light table. */
void nx_light_colours(u32 v)
{
    u32 to = r32(0x060951f4u), p, i, k;
    if (r8u(v) > 0x12u) return;
    p = r8u(v) * 0x20u + 0x0604a120u;
    for (i = 0; i < 0x20u; i++) {
        u32 c = 0x8000u;
        for (k = 0; k < 3u; k++) c += ((r8u(p + i) * r32(0x0604a518u + r8u(v + 1u + k) * 4u) >> 8) & (k == 2u ? 0x3fu : 0xffu)) << (5u * k);
        for (k = 0; k < 4u; k++, to += 2u) w16(to, c);
    }
}

/* 0601ECD6: light level: -3 the least, -2 darker, -1 brighter, or a number. */
u32 nx_light_step(u32 to)
{
    u32 now = r8u(0x06079228u), n;
    s32 v = (s32)to;
    if (v == -3) n = 3;
    else if (v == -2) { if (now == 10u) return 1; n = now + 1u; }
    else if (v == -1) { if (now == 3u) return 1; n = now - 1u; }
    else { n = (u32)(10 - v); if ((s32)n < 3 || (s32)n > 10) return 1; }
    if (now == (n & 0xffu)) return 0;
    w8(0x06079228u, n);
    w8(0x06079229u, 5u); w8(0x0607922au, 5u); w8(0x0607922bu, 5u);
    nx_light_colours(0x06079228u);
    return 0;
}

/* 0601ED4E */
s32 nx_light_level(void) { return 7 - ((s32)r8u(0x06079228u) - 3); }

/* 0601ED5C: run the light effect. */
void nx_light_run(s32 ticks)
{
    enum { EFFECT = 0x0604a514, LEFT = 0x06079230, NOW = 0x06079234, WANT = 0x06079228 };
    u32 k, any = 0, p = r32(EFFECT), op;
    if (!p) return;
    add32(LEFT, (u32)ticks);
    op = r8u(p);
    if (op == 0xfeu) { w32(EFFECT, 0); return; }
    if (op == 0xfbu || op == 0xfcu) { w32(0x0606460cu, op == 0xfbu); w32(EFFECT, p + 5u); return; }
    if (op == 0xffu) {              /* back to the level's own light */
        while (r32s(LEFT) >= 2) {
            add32(LEFT, 0u - 2u);
            if (r32(NOW) == r32(WANT)) { w32(EFFECT, 0); break; }
            for (k = 0; k < 4u; k++) {
                u32 a = r8u(NOW + k), b = r8u(WANT + k);
                if (a != b) w8(NOW + k, a < b ? a + 1u : a - 1u);
            }
        }
        nx_light_colours(NOW);
        return;
    }
    do {
        p = r32(EFFECT);
        if (r32s(LEFT) < (s32)r8u(p + 4u)) break;
        add32(LEFT, 0u - r8u(p + 4u));
        for (k = 0; k < 5u; k++) w8(NOW + k, r8u(p + k));
        w32(EFFECT, p + 5u);
        any = 1;
    } while (r8u(p + 5u) < 0xf0u);
    if (any) nx_light_colours(NOW);
}
