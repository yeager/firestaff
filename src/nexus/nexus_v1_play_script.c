/* Queued events, services for the level programs, and throwing and casting
 * (iwa/itline.c, iwa/scripter.c, iwa/projctl.c). */

#include "nexus_v1_play_internal.h"

enum { VIEW = 0x0606455c, HAND = 0x060645c8, PARTY_BODY = 0x06064568 };

static s32 b24(u32 v) { return (s32)(v << 24) >> 8; }

/* 0601F60E: look through the party's eyes (0) or through another eye. */
void nx_view_select(u32 which, u32 pos)
{
    enum { EYE = 0x060792d8 };
    u32 scene = which * 20u + 0x060792b0u;
    w32(VIEW, scene);
    w8(VIEW + 0x15u, which);
    if (!which) {
        if (!pos) {
            u32 b = r32(VIEW + 12u);
            w32(VIEW + 8u, b + 0x28u);
            nx_scene_position(b + 0x28u, scene);
        }
    } else if (!pos) {
        nx_copy(EYE, r32(VIEW + 8u), 20u);
        w32(VIEW + 8u, EYE);
        nx_copy(scene, r32(VIEW + 4u), 20u);
    } else {
        w32(VIEW + 8u, EYE);
        nx_copy(EYE, pos, 20u);
        nx_floor_height(EYE);
        nx_scene_position(EYE, scene);
        w32(scene + 4u, r32(pos + 16u));
    }
}

/* 0601FBAE: take back a queued event if it is still the same. */
u32 nx_timer_cancel(u32 i, u32 e)
{
    u32 t = i * 8u + 0x060792ecu, k;
    if (r16s(t) == -1) return 0;
    for (k = 2; k < 8u; k++) if (r8u(t + k) != r8u(e + k)) return 0;
    w16(t, 0xffffu);
    return 1;
}

/* ---- queued events: number, then up to five bytes ---- */

/* 0601FCE2: switch between the party's view and another. */
u32 nx_event_view(u32 e)
{
    u32 which = r8u(e + 3u);
    if (which) {
        nx_hand_mode_end();
        w32(0x0604be28u, 1u);
        w8(r32(PARTY_BODY) + 3u, r8u(r32(PARTY_BODY) + 3u) & 0x7fu);
        nx_views_close();
        nx_events_stop();
    }
    nx_view_select(which, 0);
    if (!which) { w32(NX_REDRAW, 1u); w32(0x06064608u, 1u); nx_events_start(); }
    return 0;
}

/* 0601FD3A: move the other eye. */
u32 nx_event_view_move(u32 e)
{
    u32 scene = r32(VIEW), what = r8u(e + 3u) & 0x7fu, add = r8u(e + 3u) & 0x80u, pos;
    if (scene == r32(VIEW + 4u)) return 0;
    if (what == 0) {
        pos = r32(VIEW + 8u);
        if (!add) {
            w16(pos, r8u(e + 4u)); w16(pos + 2u, r8u(e + 5u));
            w32(pos + 8u, (u32)b24(r8u(e + 6u))); w32(pos + 12u, (u32)b24(r8u(e + 7u)));
            w32(NX_REDRAW, 1u);
        } else if (nx_step(pos, (s32)(r32(e + 4u) & 0xffffu), (s32)(r8u(e + 5u) << 8))) w32(NX_REDRAW, 1u);
    } else if (what == 1u) {
        s32 v = (s32)(r32(e + 4u) << 8) >> 8;
        w32(scene + 4u, (u32)v + (add ? r32(scene + 4u) : 0u));
    } else if (what == 2u) w16(scene + 14u, r16u(e + 6u) + (add ? r16u(scene + 14u) : 0u));
    else if (what == 3u) w16(scene + 12u, r16u(e + 6u) + (add ? r16u(scene + 12u) : 0u));
    if (!add || !(r8u(e + 4u) & 0x1fu)) return 0;
    w8(e + 4u, r8u(e + 4u) - 1u);
    w16(e, (r8u(e + 4u) >> 5) + 1u);
    return 1;
}

/* 0601FEA0: put a body somewhere else. */
u32 nx_event_place(u32 e)
{
    u32 b = nx_body(r8u(e + 3u));
    w16(b + 0x28u, r8u(e + 4u)); w16(b + 0x2au, r8u(e + 5u));
    w32(b + 0x34u, 0); w32(b + 0x30u, 0);
    nx_floor_height(b + 0x28u);
    if (r16s(e + 6u) != -1) w16(b + 16u, r16u(e + 6u));
    if (b == r32(VIEW + 12u) && b + 0x28u == r32(VIEW + 8u)) w32(NX_REDRAW, 1u);
    if (r16s(b + 0x2eu) != -1) {
        w8(b + 4u, 0);
        nx_switch_change(nx_thing((u32)(s32)r16s(b + 0x2eu)), 0x80u);
        w16(b + 0x2eu, 0xffffu);
    }
    return 0;
}

/* 0601FF1A, 0601FF4E: light and sound. */
u32 nx_event_light(u32 e)
{
    if (r8u(e + 3u) == 0xffu) nx_light_step((u32)(s32)r8s(e + 4u)); else nx_light_effect(r8u(e + 3u));
    return 0;
}
u32 nx_event_sound(u32 e)
{ nx_play_sound((u32)(s32)r8s(e + 3u), (u32)(s32)r8s(e + 4u), r8u(e + 5u), (s32)r8u(e + 6u)); return 0; }

static u32 switched(u32 flags, u32 how)
{ return how == 0 ? flags & 0xf7u : how == 1u ? flags | 8u : how == 2u ? flags ^ 8u : flags; }

/* 0601FF76: set a plate; one that has become a teleporter works at once. */
u32 nx_event_plate(u32 e)
{
    u32 x = r8u(e + 3u), y = r8u(e + 4u), tmp = nx_push(4), t = nx_find_thing(x, y, 0x12u, tmp), b;
    s32 thing = r32s(tmp), n;
    nx_pop(4);
    if (!t) nx_failed();
    w8(t + 9u, switched(r8u(t + 9u), r8u(e + 5u)));
    nx_plate_mark(t);
    n = nx_thing_node(thing);
    if (n != -1) nx_show_plate(n, t);
    if (!(r8u(t + 9u) & 8u) || (r8u(t + 9u) & 7u) != 2u) return 0;
    if (nx_find_thing(x, y, 0x10u, 0)) nx_plate_event(x, y, 4);
    b = r32(PARTY_BODY);
    if (r8u(t + 2u) == r8u(b + 0x29u) && r8u(t + 3u) == r8u(b + 0x2bu)) nx_step_on(b, 1);
    return 0;
}

/* 0602007A: set a wall switch. */
u32 nx_event_switch(u32 e)
{
    u32 tmp = nx_push(4), t = nx_thing_on_wall(0x80000000u | r8u(e + 4u), r8u(e + 5u), r16s(e + 6u), 0x22u, tmp);
    s32 thing = r32s(tmp), n;
    nx_pop(4);
    if (!t) nx_failed();
    w8(t + 7u, switched(r8u(t + 7u), r8u(e + 3u)));
    n = nx_thing_node(thing);
    if (n != -1) nx_show_switch(0, (u32)n, t);
    return 0;
}

/* 06020138, 06020170, 06020186, 060201A8: doors, moving things, falling
 * items, the level's map. */
u32 nx_event_door(u32 e)
{
    u32 d = nx_door(r8u(e + 3u), r8u(e + 4u));
    nx_door_command(r8u(d + 3u) & 0x7fu, r32(r8u(e + 5u) * 4u + 0x0604a57cu));
    return 0;
}
u32 nx_event_movement(u32 e) { nx_moving_start(r8u(e + 3u)); return 0; }
u32 nx_event_items(u32 e) { nx_move_items(r8u(e + 3u), r8u(e + 4u), r8u(e + 5u), r8u(e + 6u)); return 0; }
void nx_event_player(u32 e) { (void)e; nx_drink_fountain(); }

/* 060201AE: change a cell. */
u32 nx_event_cell(u32 e)
{
    u32 cell = nx_cell(r8u(e + 4u), r8u(e + 5u));
    if (r8u(e + 3u) == 0) nx_set_bits(cell + 4u, 4, 1, r16u(e + 6u));
    else if (r8u(e + 3u) == 1u) nx_set_bits(cell, 4, 5, r16u(e + 6u));
    return 0;
}

/* 0602022C: leave the level. */
u32 nx_event_leave(u32 e)
{
    enum { NEXT = 0x06064544 };
    u32 how = r8u(e + 7u);
    w16(NEXT, r8u(e + 3u)); w16(NEXT + 4u, r8u(e + 4u)); w16(NEXT + 6u, r8u(e + 5u));
    w32(NEXT + 12u, 0); w32(NEXT + 16u, 0);
    w16(NEXT + 2u, r8u(e + 6u) << 8);
    if (how == 2u && r8u(HAND + 0x13u) == 1u) nx_hand_store();
    if (how < 4u) { static const uint8_t code[4] = { 1, 7, 3, 5 }; w32(0x06064634u, code[how]); }
    nx_events_stop();
    return 0;
}

static void party_moved(u32 b)
{
    u32 t = nx_push(4);
    w32(NX_REDRAW, 1u);
    w8(b + 0x2du, 0); w16(b + 0x2eu, 0);
    if (!nx_platform_height(nx_cell(r16s(b + 0x28u), r16s(b + 0x2au)), t)) w8(b + 0x2cu, 0);
    nx_pop(4);
}

/* 0602029C: carry the party somewhere: at once, or walking and turning. */
u32 nx_event_party(u32 e)
{
    u32 b = r32(PARTY_BODY), what = r8u(e + 3u), pos = b + 0x28u, to, t;
    s32 far, angle, facing = 0, reach;
    if (what == 0) {
        w16(pos, r8u(e + 4u)); w16(pos + 2u, r8u(e + 5u));
        w32(pos + 8u, (u32)b24(r8u(e + 6u))); w32(pos + 12u, (u32)b24(r8u(e + 7u)));
        w32(NX_REDRAW, 1u);
        return 0;
    }
    if (what == 1u) { w16(b + 16u, r16u(e + 4u)); return 0; }
    if (what == 3u) { add16(b + 16u, r16u(e + 4u)); return 0; }
    if (what != 4u && what != 5u) return 0;
    t = nx_push(28); to = t + 8u;
    w16(to, r8u(e + 4u)); w16(to + 2u, r8u(e + 5u));
    if (what == 5u) { w16(to, r8u(e + 4u) & 0x3fu); w16(to + 2u, r8u(e + 5u) & 0x3fu); }
    w32(to + 8u, (u32)b24(r8u(e + 6u))); w32(to + 12u, (u32)b24(r8u(e + 7u)));
    nx_distance(to, pos, t, t + 4u);
    far = r32s(t); angle = r16s(t + 4u);
    if (what == 5u) {
        s32 step = r32s(0x060794ecu) * 0x100, turn;
        facing = sx(((r8u(e + 4u) & 0xc0u) << 2 | (r8u(e + 5u) & 0xc0u)) << 6);
        turn = sx((u32)(facing - r16s(b + 16u)));
        if (nx_abs(turn) < sx((u32)step)) w16(b + 16u, (u32)facing);
        else add16(b + 16u, (u32)(turn < 0 ? -step : step));
    }
    reach = r32s(0x060794ecu) * (what == 4u ? 0x800 : 0x600);
    if (reach < far) {
        if (nx_step(pos, reach, angle)) party_moved(b);
        nx_pop(28);
        w16(e, 1u);
        return 1;
    }
    if (r16u(pos) != r16u(to) || r16u(pos + 2u) != r16u(to + 2u)) party_moved(b);
    w16(pos, r16u(to)); w16(pos + 2u, r16u(to + 2u));
    w32(pos + 8u, r32(to + 8u)); w32(pos + 12u, r32(to + 12u));
    nx_pop(28);
    if (what == 5u && r16s(b + 16u) != facing) { w16(e, 1u); return 1; }
    return 0;
}

/* 060205EC, 06020610: controls on and off; call the level program. */
u32 nx_event_controls(u32 e)
{
    if (!r8u(e + 3u)) nx_events_start();
    else { nx_views_close(); nx_events_stop(); }
    return 0;
}
u32 nx_event_program(u32 e)
{
    u32 r = nx_level_event(r8u(e + 3u), e + 4u);
    if (!r) return 0;
    w16(e, r);
    return 1;
}

/* 0602063A: hurt one champion or all by a share of their health. */
u32 nx_event_harm(u32 e)
{
    s32 i = r8u(e + 3u) == 0xffu ? 0 : (s32)r8u(e + 3u), end = r8u(e + 3u) == 0xffu ? 4 : i + 1;
    s32 share = (s32)r8u(e + 4u);
    for (; i < end; i++) {
        s32 health = nx_champion_health(i), n;
        if (health == -1) continue;
        n = sx((u32)(health * share * 0x100) >> 16);
        if (n > (s32)r8u(e + 5u)) n = r8u(e + 5u);
        if (n < (s32)r8u(e + 6u)) n = r8u(e + 6u);
        nx_hurt((u32)i, (u32)n, 2, r8u(e + 7u));
    }
    return 0;
}

/* 060206E8: disc music. */
u32 nx_event_music(u32 e)
{
    if (!nx_track_playing()) {
        if (r8u(e + 3u) != 2u) nx_track_play(r8u(e + 4u), r8u(e + 5u), r8u(e + 3u));
        return 0;
    }
    if (!r8u(e + 6u) || r8u(e + 3u) == 2u) { nx_track_stop(); w8(e + 6u, 1u); }
    return r8u(e + 3u) == 2u ? 0u : 10u;
}

/* ---- services for the level programs: arguments as longs ---- */

/* 06020770, 06020774 */
u32 nx_service_none(void) { return 0; }
u32 nx_service_none2(void) { return 0; }

/* 06020778: redraw, or set the flag of the creatures. */
u32 nx_service_flag(u32 a)
{ if (!r32(a)) w32(NX_REDRAW, 1u); else if (r32(a) == 1u) w32(0x06079b4cu, r32(a + 4u)); return 0; }

/* 06020798: leave the level in a second, with the controls off. */
u32 nx_service_leave(u32 a)
{
    u32 e = nx_push(8);
    w16(e, 0x3cu); w8(e + 2u, 13u);
    w8(e + 3u, r8u(a + 3u)); w8(e + 4u, r8u(a + 7u)); w8(e + 5u, r8u(a + 11u)); w8(e + 6u, r8u(a + 15u));
    w8(e + 7u, r32(a + 16u));
    if (nx_timer_add(e, 0) == -1) nx_failed();
    w16(e, 0); w8(e + 2u, 4u); w8(e + 3u, 1u);
    nx_timer_add(e, 0);
    nx_pop(8);
    nx_events_stop();
    return 0;
}

/* 060207F4 */
u32 nx_service_creature_node(u32 a) { nx_model(nx_creature_model(r32(a))); return 0; }

/* 0602080E: is a plate (0) or switch down. */
u32 nx_service_is_down(u32 a)
{
    u32 t = r32(a) ? nx_thing_on_wall(r32(a + 4u) | 0x80000000u, r32(a + 8u), r32s(a + 12u), 0x22u, 0)
                   : nx_find_thing(r32(a + 4u), r32(a + 8u), 0x12u, 0);
    if (!t) nx_failed();
    return (r8u(t + (r32(a) ? 7u : 9u)) & 8u) >> 3;
}

/* 060208B2: queue an event (0) or a list of them. */
u32 nx_service_queue(u32 a)
{
    s32 r = r32(a) ? nx_timer_add(r32(a + 4u), 1) : nx_timer_add(a + 4u, 0);
    if (r32(a) ? r != 0 : r == -1) nx_failed();
    return (u32)r;
}

/* 060208F6, 06020910: item in the hand. */
u32 nx_service_hand(void) { return r8u(HAND + 0x13u) == 1u ? r8u(HAND + 0x14u) : NX_NONE; }
u32 nx_service_set_hand(u32 a)
{
    if (r32s(a) != -1) { w8(HAND + 0x14u, r32(a)); w16(HAND + 0x16u, r16u(a + 6u)); }
    nx_cursor_set(HAND, r32s(a) != -1);
    return 0;
}

/* 0602093C, 0602095A, 06020960, 0602096C, 06020988 */
u32 nx_service_message(u32 a) { if (r32(0x060494d4u)) nx_message(r32(a)); return 0; }
u32 nx_service_moving_add(u32 a) { return (u32)nx_moving_add(a); }
u32 nx_service_moving_stop(u32 a) { return (u32)nx_moving_stop(r32(a)); }
u32 nx_service_loop(u32 a) { return (u32)(s32)r8s(nx_loop_sound(r32(a), r32(a + 4u), r32(a + 8u), r32(a + 12u))); }
u32 nx_service_loop_stop(u32 a)
{
    u32 s = (r32(a) * 12u & 0xffu) + 0x06079150u;
    if (r8u(s + 1u) == 1u) w8(s + 1u, 2u);
    return r8u(s + 1u);
}

/* 060209D0: address of something. */
u32 nx_service_find(u32 a)
{
    u32 b = r32(a + 4u), c = r32(a + 8u), t;
    s32 i;
    switch (r32(a)) {
    case 0: return r32(VIEW + 4u);
    case 1: return r32(VIEW + 12u) + 0x28u;
    case 2: return nx_column(nx_bits(nx_cell((s32)b, (s32)c) + 4u, 8, 12));
    case 3: return nx_cell((s32)b, (s32)c);
    case 4: return r16u(0x06080090u);
    case 5: t = nx_thing_on_wall(b | 0x80000000u, c, r32s(a + 12u), r32(a + 16u), 0); if (!t) nx_failed(); return t;
    case 6: t = nx_find_thing(b, c, r32(a + 12u), 0); if (!t) nx_failed(); return t;
    case 7: i = nx_body_in_cell(b, c, 0); return i == -1 ? 0u : nx_body((u32)i);
    case 8: return (u32)(s32)r8s(0x06079e58u);
    case 9: return nx_door(b, c);
    case 10: return r32(VIEW + 12u);
    case 11: return 0x06049b4cu;
    default: return a;
    }
}

/* 06020AEE: direction from the party to a place. */
u32 nx_service_direction(u32 a)
{
    u32 t = nx_push(28), p = t + 8u;
    s32 r;
    w16(p, r32(a)); w16(p + 2u, r32(a + 4u)); w32(p + 8u, r32(a + 8u)); w32(p + 12u, r32(a + 12u));
    nx_distance(p, r32(0x06064564u), t, t + 4u);
    r = r16s(t + 4u);
    nx_pop(28);
    return (u32)r;
}

/* 06020B64: does an item (-1: any) lie in a cell. */
u32 nx_service_item_there(u32 a)
{
    u32 t = nx_find_thing(r32(a), r32(a + 4u), 0x10u, 0);
    if (!t) return 0;
    if (r32(a + 8u) == NX_NONE) return 1;
    for (;;) {
        if (r8u(t) == 0x10u && r8u(t + 6u) == r8u(a + 11u)) return 1;
        if (r16u(t + 16u) == 0xffffu) return 0;
        t = nx_thing(r16u(t + 16u));
        if (r8u(t + 2u) != r8u(a + 3u)) return 0;
    }
}

/* 06020BDE: make a creature appear. */
u32 nx_service_creature(u32 a)
{
    u32 d = nx_push(12);
    w8(d, r32(a + 8u)); w8(d + 1u, r8u(a + 3u)); w8(d + 2u, r8u(a + 7u)); w8(d + 3u, r8u(a + 15u));
    w8(d + 4u, r32(a + 16u)); w8(d + 5u, r32(a + 28u)); w16(d + 6u, r16u(a + 22u)); w16(d + 8u, r16u(a + 26u));
    nx_creature_make(d);
    nx_pop(12);
    return 0;
}

/* 06020C12 */
u32 nx_service_cancel(u32 a) { return nx_timer_cancel(r32(a), a + 4u); }

/* 06020C24: start a picture with text. */
void nx_service_picture(u32 a)
{
    u32 x = r32(a), y = r32(a + 4u);
    nx_hand_mode_end();
    w32(0x0604be28u, 1u);
    w8(r32(PARTY_BODY) + 3u, r8u(r32(PARTY_BODY) + 3u) & 0x7fu);
    nx_join_open(x, y);
}

/* 06020C52 */
void nx_service_party(u32 a)
{ nx_hurt_all(r32(a), r32(a + 4u), 0); if (r32(a + 8u)) nx_whiten(0); }

/* 06020C78: send the party or a body to another cell. */
s32 nx_service_teleport(u32 a)
{
    u32 who = r32(a + 16u) ? nx_body_index(r32(a + 16u)) : 0x33u, own = r32s(a + 12u) == -1, e, t = nx_push(8);
    s32 r;
    if (own) { e = t; w16(e, r32(a + 20u)); w8(e + 2u, 3u); }
    else e = r32(r32(a + 12u) * 4u + 0x0604a0d8u);
    w8(e + 4u, r8u(a + 3u)); w8(e + 5u, r8u(a + 7u)); w16(e + 6u, r16u(a + 10u)); w8(e + 3u, who);
    r = nx_timer_add(e, !own);
    nx_pop(8);
    if (own ? r == -1 : r != 0) nx_failed();
    return r;
}

/* 06020D34: turn one item into another. */
u32 nx_service_change_item(u32 a)
{
    u32 tmp = nx_push(4), t = nx_find_thing(r32(a), r32(a + 4u), 0x10u, tmp);
    s32 i = r32s(tmp);
    nx_pop(4);
    if (!t) return 0;
    for (;;) {
        if (r8u(t) == 0x10u && r8u(t + 6u) == r8u(a + 11u)) break;
        if (r16u(t + 16u) == 0xffffu) return 0;
        i = r16s(t + 16u);
        t = nx_thing((u32)i);
        if (r8u(t + 2u) != r8u(a + 3u)) return 0;
    }
    w8(t + 6u, r32(a + 12u)); w16(t + 14u, r8u(a + 19u));
    if (nx_in_view(r32s(a), r32s(a + 4u))) {
        s32 n = nx_thing_node(i);
        if (n != -1) nx_remove_node(n);
        nx_show_one_on_floor((u32)i);
        w32(0x06064608u, 1u);
    }
    return 1;
}

/* 06020E24: a missile: 15 a stroke of lightning, else thrown or cast. */
u32 nx_service_missile(u32 a)
{
    if (r32(a) == 0x15u) return nx_strike(r32(a), r32(a + 4u), r32s(a + 8u), r32(a + 12u) | 0xff000000u);
    return nx_throw(r32(a), r32(a + 4u), r32s(a + 8u), r32(a + 12u));
}

/* 06020E6C, 06020E78 */
u32 nx_service_script_body(u32 a) { return nx_new_scripted(r32(a)); }
void nx_service_creature_move(u32 a) { nx_creature_lead(r32(a), r32(a + 4u), r32(a + 8u)); }

/* 06020E88: put something in an alcove. */
void nx_service_alcove(u32 a)
{
    u32 tmp = nx_push(4), t;
    s32 thing, n;
    if (r32(a) == NX_NONE) { t = r32(a + 4u); nx_first_on_column((u32)(s32)r16s(t + 14u), r8u(t + 1u), tmp); }
    else t = nx_thing_on_wall(r32(a) | 0x80000000u, r32(a + 4u), r32s(a + 8u), 0x20u, tmp);
    thing = r32s(tmp);
    nx_pop(4);
    if (!t) nx_failed();
    if (r32(a + 12u) == NX_NONE) w8(t + 4u, 0xffu);
    else { w8(t + 4u, r8u(a + 15u)); w16(t + 6u, r16u(a + 18u)); }
    n = nx_thing_node(thing);
    if (n != -1) {
        u32 column = nx_ancestor((u32)n, 0x200u);
        nx_remove_node(n);
        nx_show_one_on_column((u32)thing, column);
    }
}

/* 06020F54, 06020F5C, 06020F62, 06020F74, 06020F90 */
void nx_service_plate_program(u32 a) { w8(0x060747a1u, r32(a)); }
void nx_service_party_state(u32 a) { (void)a; nx_die_all(); }
void nx_service_lay(u32 a) { nx_drop_item(r32(a), r32(a + 4u), (u32)sx(r32(a + 8u)), 1); }
void nx_service_flash(u32 a) { nx_effect(0x1b, 0, 0); nx_resurrect(r32(a)); }
void nx_service_animation(u32 a) { w8(r32(a) * 16u + 0x060747aau, r32(a + 4u)); }

/* ---- throwing and casting ---- */

/* 0601D440 */
u32 nx_new_scripted(u32 pos) { return nx_new_body(2, pos, 0); }

/* 0601E4A8: a body for a creature, at a position or in the middle of a cell. */
u32 nx_new_creature_body(u32 number, u32 pos, u32 x, u32 y, u32 facing, u32 radius, u32 half, u32 top, u32 extra)
{
    u32 t = nx_push(20), b;
    if (pos) nx_copy(t, pos, 20u);
    else { nx_fill(t, 0, 20u); w16(t, x); w16(t + 2u, y); }
    b = nx_new_body(1, t, (u32)sx(facing));
    nx_pop(20);
    w16(b + 6u, 0xffffu); w8(b + 2u, number); w16(b + 14u, radius); w8(b + 5u, (half & 0xffffu) >> 1);
    w32(b + 32u, top); w32(b + 36u, extra);
    return b;
}

/* 0601D324: lightning strikes the nearest target ahead. */
u32 nx_strike(u32 what, u32 from, s32 angle, u32 power)
{
    u32 t = nx_push(40), here = t, there = t + 20u, at = here, b;
    s32 d;
    nx_copy(here, from, 20u);
    if (power >> 24 != 0xffu) {
        s32 target;
        nx_step(here, 0x1570a, angle);
        target = nx_aim(here, angle);
        if (target == -1) { nx_copy(there, here, 20u); nx_step(there, 0x60000, angle); at = there; }
        else at = nx_body((u32)target) + 0x28u;
        d = nx_line_of_sight(at, here, 0, 0, 0);
        if (d != -1) { nx_step(here, d - 0xa000, angle); at = here; }
    }
    b = nx_new_body(4, at, 0);
    w16(b + 14u, 9u); w32(b + 36u, power); w32(b + 32u, r32(b + 0x38u) + 0xb333u);
    nx_body_collide(b);
    if (nx_in_view(r16s(from), r16s(from + 2u))) nx_light_effect(7);
    nx_effect(what, 0, b);
    nx_pop(40);
    return 1;
}

/* 0601C14C: throw an item or cast a spell. what: 1 from the left, 2 from one
 * side, 80 spell, then its number and the item's state; power: strength in
 * the upper byte. */
u32 nx_throw(u32 what, u32 from, s32 angle, u32 power)
{
    u32 t = nx_push(20), pos = from, spell = what & 0x80u, number = what >> 8 & 0xffu, b, sound, light;
    s32 way = angle, free_way, k = (int8_t)(power >> 24) - 2;
    if (what & 2u) {
        s32 out = 0x13e, side = -0x1000;
        if (what & 1u) { out = -out; side = 0x1000; }
        nx_copy(t, from, 20u);
        way = angle + out;
        nx_step(t, 0xab85, side + angle);
        pos = t;
    }
    b = nx_new_body(spell ? 4u : 3u, pos, (u32)way);
    free_way = (s32)nx_can_lie(pos, spell ? 15 : 0x15, 0);
    w16(b + 8u, 0); w8(b + 2u, number); w16(b + 6u, 0xffffu);
    k = (int8_t)k;
    if (k < 0) k = 0;
    if (k > 9) k = 8;
    if (!spell) {
        w8(b + 5u, 0xffu);
        if (r8u(number * 0x28u + r32(0x06064610u) + 0x13u) & 0x40u) w16(b + 10u, 0x500u);
        w8(b + 4u, 1u); w16(b + 14u, 9u); w32(b + 24u, 0);
        if (!free_way) {
            nx_pop(20);
            nx_drop_item(from, number, (u32)sx(what >> 16), 3);
            nx_body_free(b);
            return 1;
        }
        w32(b + 28u, r32((u32)k * 4u + 0x06049cc0u));
        w32(b + 20u, r32(0x06049ce4u));
        sound = 4;
        if (number == 12u) w32(b + 36u, r16u(b + 12u) << 8 | 0x0200005au);
        if (number == 11u) w32(b + 36u, r16u(b + 12u) << 8 | 0x0205005au);
    } else {
        w8(b + 5u, what & 2u ? (u32)nx_aim(pos, way) : 0xffu);
        w32(b + 24u, free_way ? r32((u32)k * 4u + 0x06049c98u) : 0u);
        w16(b + 14u, 9u); w32(b + 36u, power); w32(b + 28u, 0x40000u);
        nx_effect_start(b);
        sound = 0x21; light = 0;
        switch (number) {
        case 0xf: sound = 0x23; light = 3; break;
        case 0x11: case 0x17: sound = 0x24; light = 4; break;
        case 0x12: light = 5; break;
        case 0x13: light = 6; break;
        case 0x16: sound = 0x23; light = 4; w32(b + 28u, 0x20000u); w32(b + 24u, 0x20000u); break;
        default: break;
        }
        if (nx_in_view(r16s(from), r16s(from + 2u))) nx_light_effect(light);
    }
    nx_play_sound(sound, (u32)(s32)r16s(pos), (u32)(s32)r16s(pos + 2u), 0x7f);
    nx_pop(20);
    w16(b + 12u, what >> 16);
    if (r32s(from + 16u) < 0) w32(b + 32u, r32(b + 0x38u) - r32(from + 16u));
    else add32(b + 32u, 0xb333u);
    return 1;
}

/* 0601D710: rain of stones, when the place is in view. */
u32 nx_rockfall(u32 x, u32 y)
{
    if (!nx_in_view((s32)x, (s32)y)) return 0;
    if (nx_timer_add(r32(0x0604a0ecu), 1)) nx_failed();
    return 1;
}

/* 0601E60C: a spell that works right in front of the party. */
void nx_effect_ahead(u32 what, u32 opens, u32 stage, u32 power)
{
    u32 t = nx_push(24), pos = t, door = t + 20u, party, i;
    s32 top, d;
    nx_effect(what + stage, 0, 0);
    nx_copy(pos, r32(VIEW + 8u), 20u);
    party = r32(VIEW + 12u);
    nx_step(pos, 0xc000, r16s(party + 16u));
    w32(door, NX_NONE);
    top = r32s(pos + 16u) + r32s(party + 32u);
    d = nx_line_of_sight(pos, r32(VIEW + 8u), 0, door, 0xc);
    if (d != -1) {
        nx_copy(pos, r32(VIEW + 8u), 20u);
        nx_step(pos, d, r16s(party + 16u));
    }
    for (i = 0; i < 0x33u; i++) {
        u32 b = nx_body(i), hit;
        if (!r8u(b) || r8u(b + 1u) != 1u || (r8u(b + 3u) & 0x40u)) continue;
        hit = nx_bodies_touch(pos, b, 12, top);
        if (!hit) continue;
        {
            u32 args[5];
            args[0] = r8u(b + 2u); args[1] = 1; args[2] = (u32)(((s32)hit >> 16) - r16s(b + 16u)); args[3] = 2; args[4] = power;
            if (nx_calln(0x06030d02u, 5, args)) w8(b + 3u, r8u(b + 3u) | 0x40u);
        }
        nx_pop(24);
        return;
    }
    if (r32s(door) != -1 && opens && nx_door_property(nx_door(NX_NONE, r32(door)), 4)) nx_door_command(r32(door), 1);
    nx_pop(24);
}
