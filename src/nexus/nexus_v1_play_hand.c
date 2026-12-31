/* Pointer, hand, clicks into the view and the queue of pad commands
 * (iwa/map2d.c, iwa/camera.c, yam/mouse.c, yam/event.c). */

#include "nexus_v1_play_internal.h"

enum { HAND = 0x060645c8, AREAS = 0x060646f0, FLOOR = 0x06064ac8, ORDER = 0x06064d98,
       ITEMS = 0x06064610, PICTURES = 0x06064618, AREA_END = 0x2000, AREA_ROUND = 0x3000,
       MOUSE_ON = 0x0607fb60, MOUSE_RECT = 0x06048774, MOUSE_HOT = 0x0607fb84, MOUSE_KEYS = 0x0607fb78,
       EV_HEAD = 0x06079810, EV_COUNT = 0x06079814, EV_QUEUE = 0x060797b0, EV_MODE = 0x06079818,
       PAD_HELD = 0x0604b990, PAD_NEW = 0x0604b992, PAUSED = 0x06049b54, PAUSE = 0x06049b58,
       DEVICE = 0x0607979c, PARTY_BODY = 0x06064568, CHANGED = 0x06064608 };

/* ---- areas of the view that can be clicked ---- */

/* 06014B3E: point in an area, a little beside counts too. */
u32 nx_in_area(u32 p, s32 margin, u32 area)
{
    static const int8_t beside[5][2] = { {0, 0}, {-1, 0}, {1, 0}, {0, -1}, {0, 1} };
    u32 t, i, r = 0;
    if (r16u(area) == AREA_ROUND) return nx_in_circle(p, area + 4u, r16s(area + 2u) + margin);
    t = nx_push(4);
    margin = sx((u32)margin);
    for (i = 0; i < (margin ? 5u : 1u) && !r; i++) {
        w16(t, r16u(p) + (u32)(beside[i][0] * margin));
        w16(t + 2u, r16u(p + 2u) + (u32)(beside[i][1] * margin));
        r = nx_in_box(t, area) != 0;
    }
    nx_pop(4);
    return r;
}

/* 0601556E: nearest area under a point, or -1. */
s32 nx_area_at(u32 p, u32 margin, u32 hand)
{
    u32 o, i;
    s32 now = r8s(hand + 0x34u);
    if (now != -1 && nx_in_area(p, (s32)margin, (u32)(s32)sx((u32)(now * 24)) + AREAS)) return now;
    for (o = ORDER, i = 0; r8s(o) != -1; o++, i++)
        if (nx_in_area(p, (s32)margin, (u32)(s32)sx((u32)(r8s(o) * 24)) + AREAS)) {
            if (hand) w8(hand + 0x3bu, i);
            return r8s(o);
        }
    return -1;
}

/* 06015400: sort the areas, far ones first in the list's keys, and see what
 * is under the pointer now. */
void nx_areas_sort(u32 hand)
{
    enum { KEYS = 0x0607892c };
    u32 n = 0, a, i, k, p;
    s32 was, now;
    for (a = AREAS; r16u(a) != AREA_END; a += 24u, n++) { w32(KEYS + n * 4u, r32(a + 16u)); w8(ORDER + n, n); }
    for (i = 0; i + 1u < n; i++) {
        s32 key = r32s(KEYS + i * 4u);
        u32 which = r8u(ORDER + i);
        for (k = i + 1u; k < n; k++)
            if (key < r32s(KEYS + k * 4u)) {
                u32 other = r8u(ORDER + k);
                s32 other_key = r32s(KEYS + k * 4u);
                w8(ORDER + k, which); w32(KEYS + k * 4u, (u32)key);
                which = other; key = other_key;
            }
        w8(ORDER + i, which);
    }
    w8(ORDER + n, 0xffu);
    w8(hand + 0x3au, n); w8(hand + 0x3bu, n - 1u);
    add32(hand, 0u - 0xa00000u); add32(hand + 4u, 0u - 0x700000u);
    p = nx_push(4);
    w16(p, r16u(hand)); w16(p + 2u, r16u(hand + 4u));
    was = r8s(hand + 0x34u);
    w8(hand + 0x34u, 0xffu);
    now = nx_area_at(p, 8, hand);
    w8(hand + 0x34u, (u32)now);
    nx_pop(4);
    if (now != was && (now == -1 || was == -1)) nx_cursor_set(hand, 0xff);
    add32(hand, 0xa00000u); add32(hand + 4u, 0x700000u);
}

/* 06013F90: no areas. */
void nx_areas_clear(void) { w32(0x06064dc4u, AREAS); w16(AREAS, AREA_END); w32(0x06064dc8u, 0); }

/* 0601439C: floor square under a point: cell and quarter. */
s32 nx_floor_square_at(u32 p)
{
    u32 f;
    for (f = FLOOR; r16u(f) != AREA_END; f += 24u)
        if (nx_in_polygon(p, f, 4)) {
            u32 q = nx_tile_quarter(p, f);
            return (s32)(nx_cell_of_view(r16s(f + 22u)) << 8 | q);
        }
    return -1;
}

/* 060143FC: place on a platform under a point. */
s32 nx_platform_at(u32 p)
{
    u32 t = nx_push(24), pos = t + 4u;
    s32 r = -1;
    if (nx_screen_to_floor(r16s(p), r16s(p + 2u), pos) >= 0 &&
        nx_platform_height(nx_cell(r16s(pos), r16s(pos + 2u)), t) &&
        nx_abs(r32s(r32(0x06064564u) + 16u) - r32s(t)) < 0x3333)
        r = r16s(pos) << 16 | r16s(pos + 2u) << 8 | (s32)nx_quarter(r32s(pos + 8u), r32s(pos + 12u)) | 0x80;
    nx_pop(24);
    return r;
}

/* ---- the hand ---- */

/* 060349CC: point of the picture that is the tip. */
void nx_pointer_tip(u32 x, u32 y)
{
    add32(HAND, r16u(MOUSE_HOT) << 16); add32(HAND + 4u, r16u(MOUSE_HOT + 2u) << 16);
    w16(MOUSE_HOT, x); w16(MOUSE_HOT + 2u, y);
    add32(HAND, 0u - (x << 16)); add32(HAND + 4u, 0u - (y << 16));
}

static void hand_picture(u32 hand, u32 p) { w16(hand + 0x10u, r8u(p + 1u)); w8(hand + 0x15u, r8u(p)); }

/* 0601F81C: picture of the hand: 0 empty, 1 item, 2 spell, FF as before. */
void nx_cursor_set(u32 hand, u32 what)
{
    u32 pictures = r32(PICTURES);
    what &= 0xffu;
    if (what <= 2u) {
        w8(hand + 0x13u, what);
        if (!what) { hand_picture(hand, pictures + 0x84u); nx_pointer_tip(0, 0); }
        else if (what == 1u) hand_picture(hand, pictures + (u32)(r16s(r8u(hand + 0x14u) * 0x28u + r32(ITEMS) + 0x14u) * 2));
        else hand_picture(hand, pictures + r8u(hand + 0x14u) * 2u + 0x8au);
        w8(hand + 0x35u, 0);
        if (what != 2u) w8(hand + 0x34u, 0xffu);
        w8(hand + 0x3bu, r8u(hand + 0x3au) - 1u);
        w8(hand + 0x37u, 0);
        if (what) nx_pointer_tip(8, 8);
    } else if (what == 0xffu) {
        if (!r8u(hand + 0x13u)) {
            u32 p = pictures + (r8u(hand + 0x34u) == 0xffu ? 0x84u : 0x88u);
            nx_pointer_tip(0, 0);
            hand_picture(hand, p);
            w8(hand + 0x35u, 0);
        } else if (r8u(hand + 0x13u) == 1u) {
            if (r8u(hand + 0x34u) == 0xffu) w8(hand + 0x35u, 0);
            else { w8(hand + 0x35u, r8u(pictures + 0x81u)); w8(hand + 0x36u, r8u(pictures + 0x80u)); }
        }
    } else nx_failed();
    w32(0x060644c0u, r8u(hand + 0x15u) * 0x20u + r32(0x06064614u));
    w16(hand + 0x18u, 0x80u); w16(hand + 0x1au, 0x7160u); w16(hand + 0x1cu, 0x10u); w16(hand + 0x1eu, 0x10u);
    w32(hand + 0x30u, 0);
    if (r8u(hand + 0x35u)) {
        w32(0x060644c4u, r8u(hand + 0x36u) * 0x20u + r32(0x06064614u));
        w16(hand + 0x38u, 0x73e0u);
    }
}

/* 0601F6E0: pointer in the view: what is under it, look down, turn. */
void nx_pointer_run(u32 hand, s32 ticks)
{
    enum { VIEW = 0x0606455c, AT_EDGE = 0x0607fb18, TURN = 0x0607fb14 };
    s32 x = r16s(hand), y = r16s(hand + 4u);
    u32 body;
    if (r32(VIEW) != r32(VIEW + 4u)) return;
    ticks = sx((u32)ticks);
    if (!r32(CHANGED)) {
        u32 p = nx_push(4);
        s32 now;
        w16(p, (u32)x); w16(p + 2u, (u32)y);
        now = nx_area_at(p, 8, hand);
        nx_pop(4);
        if (now != r8s(hand + 0x34u)) { w8(hand + 0x34u, (u32)now); nx_cursor_set(hand, 0xff); }
    }
    if (r8u(hand + 0x37u)) {
        if (!r32(AT_EDGE) && r16s(hand + 0x3cu) == x && r16s(hand + 0x3eu) == y) return;
        w8(hand + 0x37u, 0);
    }
    body = r32(VIEW + 12u);
    if (y > 0x3c || r16s(body + 6u) > 0) {
        s32 want = sx((u32)sdiv((y - 0x3c) * 0x1000, r16s(hand + 14u) - 0x3c)), now = r16s(body + 6u), d, most = ticks * 0x60;
        if (want < 0) want = 0;
        d = sx((u32)(want - now));
        if (want != now) {
            if (d < 1) { if (d <= sx((u32)-most)) want = now - most; }
            else if (sx((u32)most) <= d) want = now + most;
            w16(body + 6u, (u32)want);
            w32(CHANGED, 1u);
        }
    }
    if (r32(AT_EDGE)) { add16(body + 16u, (u32)(ticks * r16s(TURN))); w32(CHANGED, 1u); }
}

/* 0601F9E8: jump to the next thing that can be clicked. */
u32 nx_pointer_next(u32 hand, u32 x_out, u32 y_out)
{
    u32 i = r8u(hand + 0x3bu);
    if (!r8u(hand + 0x3au)) return 0;
    do {
        u32 a;
        s32 which, x, y;
        if (!i) i = r8u(hand + 0x3au);
        i--;
        which = r8s(ORDER + i);
        if (which == r8s(hand + 0x34u) && r8u(hand + 0x3au) == 1u) return 0;
        a = (u32)(which * 24) + AREAS;
        if (r16u(a) == AREA_ROUND) { x = r16s(a + 4u); y = r16s(a + 6u); }
        else { x = (r16s(a) + r16s(a + 4u)) / 2; y = (r16s(a + 2u) + r16s(a + 6u)) / 2; }
        if (y <= -0x40) continue;
        if (x < r16s(hand + 8u)) x = r16s(hand + 8u);
        if (y < r16s(hand + 10u)) y = r16s(hand + 10u);
        if (r16s(hand + 12u) < x) x = r16s(hand + 12u);
        if (r16s(hand + 14u) < y) y = r16s(hand + 14u);
        w32(x_out, (u32)x + 0xa0u); w32(y_out, (u32)y + 0x70u);
        w8(hand + 0x37u, 1u); w16(hand + 0x3cu, (u32)x); w16(hand + 0x3eu, (u32)y);
        w8(hand + 0x3bu, i); w8(hand + 0x34u, (u32)which);
        nx_cursor_set(hand, 0xff);
        nx_play_sound(0xf, NX_NONE, 0, 0x7f);
        return 1;
    } while (i != r8u(hand + 0x3bu));
    return 0;
}

/* 060142AA: exchange the item in the hand with one on the floor or in an
 * alcove (2: the alcove is empty now, 0: nothing changed). */
u32 nx_exchange(u32 hand, u32 t, u32 kind)
{
    u32 item = 0xff, state = 0, there, there_state;
    kind &= 0xffu;
    if (kind == 0x10u) {
        item = r8u(hand + 0x14u); state = r16u(hand + 0x16u);
        w8(hand + 0x14u, r8u(t + 6u)); w8(t + 6u, item);
        w16(hand + 0x16u, r16u(t + 14u)); w16(t + 14u, state);
        return 1;
    }
    if (kind != 0x20u) { nx_failed(); return 0; }
    if (r8u(hand + 0x13u) == 1u) { item = r8u(hand + 0x14u); state = r16u(hand + 0x16u); }
    there = r8u(t + 4u); there_state = r16u(t + 6u);
    if (there == 0xffu) w8(hand + 0x14u, 0xffu);
    else { w8(hand + 0x14u, there); w16(hand + 0x16u, there_state); }
    nx_cursor_set(hand, there != 0xffu);
    if (there == item && there_state == state) return 0;
    w8(t + 4u, item); w16(t + 6u, state);
    return item == 0xffu ? 2u : 1u;
}

/* 06013FA4: click into the view. */
u32 nx_click_view(u32 hand)
{
    u32 p = nx_push(4), a, t, x, y, done = 0, thing, node;
    s32 where;
    w16(p, r16u(hand)); w16(p + 2u, r16u(hand + 4u));
    if (r8s(hand + 0x34u) == -1) {
        if (r8u(hand + 0x13u) == 1u) {
            s32 py = r16s(p + 2u);
            where = nx_floor_square_at(p);
            where = where == -1 ? nx_platform_at(p) : (s32)nx_reachable_spot((u32)where);
            if (where < 0 || py < 0x2d) {
                if (py < 0x3c && r16s(r32(0x06064560u) + 12u) < 0x400) { done = 1; nx_throw_hand(); }
            } else {
                done = 1;
                thing = (u32)nx_lay_item((u32)where, (u32)(s32)r8s(hand + 0x14u), (u32)(s32)r16s(hand + 0x16u));
                nx_show_one_on_floor(thing);
                nx_play_sound(9, NX_NONE, 0, 0x7f);
                nx_cursor_set(hand, 0);
                nx_plate_event((u32)(where >> 16), (u32)where >> 8 & 0xffu, 4);
            }
        }
        nx_pop(4);
        return done;
    }
    nx_pop(4);
    a = (u32)sx((u32)(r8s(hand + 0x34u) * 24)) + AREAS;
    thing = r16u(a + 22u); node = r8u(a + 21u);
    t = nx_thing(thing);
    switch (r8u(t)) {
    case 0x10:
        x = (u32)(s32)r8s(t + 2u); y = (u32)(s32)r8s(t + 3u);
        if (r8u(hand + 0x13u) == 1u) {
            nx_exchange(hand, t, 0x10);
            nx_remove_node((s32)node);
            nx_show_one_on_floor(thing);
            nx_cursor_set(hand, 1);
            nx_plate_event(x, y, 0x80); nx_plate_event(x, y, 4);
            nx_play_sound(0xf, NX_NONE, 0, 0x7f);
        } else {
            w8(hand + 0x13u, 1u);
            w8(hand + 0x14u, r8u(t + 6u)); w16(hand + 0x16u, r16u(t + 14u));
            if (nx_remove_thing(thing)) nx_failed();
            nx_remove_node((s32)node);
            nx_show_hidden_item((s32)x, (s32)y);
            nx_cursor_set(hand, 1);
            if (nx_plate_event(x, y, 0x80) == -1) nx_play_sound(0xf, NX_NONE, 0, 0x7f);
        }
        break;
    case 0x20:
        if (nx_exchange(hand, t, 0x20)) {
            u32 column = nx_ancestor(node, 0x200);
            nx_remove_node((s32)node);
            nx_show_one_on_column(thing, column);
            if (r8u(t + 8u) != 0xffu) nx_level_event(r8u(t + 8u), t);
            nx_play_sound(0xf, NX_NONE, 0, 0x7f);
        }
        break;
    case 0x22: {
        u32 r = nx_press_switch(t, 1, r8u(hand + 0x13u) == 1u ? r8u(hand + 0x14u) : NX_NONE);
        if (r & 12u) nx_show_switch(r, node, t);
        if (r & 2u) nx_cursor_set(hand, 0);
        break;
    }
    default: nx_failed(); break;
    }
    return 1;
}

/* ---- pointer mode ---- */

/* 060347D8, 0603482A */
void nx_pointer_init(void)
{
    static const uint8_t clear[] = { 0x0c, 0x64, 0x68, 0x6c, 0x70, 0x80, 0x7c, 0x74, 0x78, 0x5c, 0x8c };
    u32 i;
    for (i = 0; i < sizeof clear; i++) w32(0x0607fb00u + clear[i], 0);
    w16(MOUSE_HOT, 0); w16(MOUSE_HOT + 2u, 0);
    nx_pointer_place(0xa0, 0x70);
    nx_pointer_limit(MOUSE_RECT);
    w32(MOUSE_ON, 0);
}
void nx_pointer_reset(void) { nx_pointer_limit(MOUSE_RECT); nx_pointer_place(0xa0, 0x70); nx_pointer_tip(0, 0); }

/* 06034842, 0603484E, 0603488E, 0603489C, 060348A4, 060348AA */
void nx_pointer_hold(u32 v) { w32(0x0607fb0cu, 1u); w32(0x0607fb10u, v); }
u32 nx_pointer_release(void) { w32(0x0607fb0cu, 0); return r32(0x0607fb10u); }
void nx_pointer_on(void) { w32(MOUSE_ON, 1u); w32(0x0607fb64u, 0); }
void nx_pointer_off(void) { w32(MOUSE_ON, 0); }
u32 nx_pointer_is_on(void) { return r32(MOUSE_ON); }
u32 nx_pointer_in_view(void) { return r32(MOUSE_ON) && !r32(0x0607985cu); }

/* 060348C4 */
void nx_pointer_place(u32 x, u32 y) { w32(HAND, x << 16); w32(HAND + 4u, y << 16); }

/* 06034914: rectangle the pointer stays in. */
void nx_pointer_limit(u32 rect)
{
    u32 i;
    if (!rect) return;
    for (i = 0; i < 4u; i++) {
        w32(HAND + 0x20u + i * 4u, r16u(rect + i * 2u) << 16);
        w16(HAND + 8u + i * 2u, r16u(rect + i * 2u) - (i & 1u ? 0x70u : 0xa0u));
    }
}

/* 06034A7C: remember the hand. */
u32 nx_hand_push(void) { add32(0x0607fb8cu, 1u); nx_memmove(0x0607fb1cu, HAND, 0x40u); return 0x0607fb1cu; }

/* 06034AD0: start pointer mode: limits, click areas, routine for the end. */
void nx_hand_mode(u32 rect, u32 clicks, u32 at_end)
{
    w32(0x0607fb7cu, 1u);
    nx_pointer_limit(rect ? rect : (u32)MOUSE_RECT);
    w32(0x0607fb74u, clicks);
    w32(MOUSE_ON, 1u); w32(0x0607fb64u, 0);
    w32(0x0607fb88u, nx_event_mode());
    nx_event_mode_set(7);
    w32(0x0607fb90u, at_end);
    nx_events_flush();
}

/* 06034B22 */
void nx_hand_mode_end(void)
{
    if (!r32(MOUSE_ON)) return;
    if (r32(0x0607fb90u)) nx_call(r32(0x0607fb90u), 0, 0, 0, 0);
    w32(MOUSE_ON, 0);
    nx_event_mode_set(r32(0x0607fb88u));
    if (r32(0x0607fb8cu)) { add32(0x0607fb8cu, 0xffffffffu); nx_memmove(HAND, 0x0607fb1cu, 0x40u); }
    nx_cursor_set(HAND, r8u(HAND + 0x13u));
    nx_events_flush();
}

/* 06034E74: keep the pointer inside. */
void nx_pointer_clamp(u32 at)
{
    w32(0x0607fb18u, 0);
    if (r32s(at) < r32s(HAND + 0x20u)) { w32(0x0607fb18u, 1u); w32(at, r32(HAND + 0x20u)); }
    if (r32s(at + 4u) < r32s(HAND + 0x24u)) w32(at + 4u, r32(HAND + 0x24u));
    if (r32s(HAND + 0x28u) < r32s(at)) { w32(0x0607fb18u, 1u); w32(at, r32(HAND + 0x28u)); }
    if (r32s(HAND + 0x2cu) <= r32s(at + 4u)) w32(at + 4u, r32(HAND + 0x2cu));
}

/* 06034EBA */
void nx_pointer_keys(u32 table) { w32(MOUSE_KEYS, table); }

/* 06034ED6: command of the rectangle that was clicked. */
u32 nx_click_table(s32 x, s32 y, u32 r)
{
    for (; r16s(r + 8u) >= 1; r += 12u)
        if (r16s(r) <= x && x <= r16s(r + 4u) && r16s(r + 2u) <= y && y <= r16s(r + 6u)) {
            nx_event_send((u32)(s32)r16s(r + 8u), (u32)(s32)r16s(r + 10u), 0);
            return 1;
        }
    return 0;
}

/* 06034F1C: move the pointer with the pad, the 3D pad or a mouse. */
u32 nx_pointer_input(u32 pad)
{
    enum { SPEED = 0x0607fb64, TURN = 0x0607fb14 };
    u32 device = r32(DEVICE), head;
    s32 dx = 0, scale = 0x200000;
    if (r32(PAUSED) || !r32(MOUSE_ON)) return 0;
    if (device == 0) {
        u32 way = (u32)(r16s(PAD_HELD) & 0xf000) >> 12;
        w32(SPEED, r16u(PAD_HELD) & 0x40u ? 0x40000u : 0x20000u);
        if (r8u(pad)) return 0;
        way = way * 8u + 0x0604877cu;
        dx = r32s(way);
        add32(HAND, (u32)fxmul(dx, r32s(SPEED))); add32(HAND + 4u, (u32)fxmul(r32s(way + 4u), r32s(SPEED)));
        nx_pointer_clamp(HAND);
        dx = fxmul(dx, r32s(SPEED));
    } else if (device == 3u) {
        if (r8u(pad) != 0x10u) return 0;
        w32(SPEED, r16u(PAD_HELD) & 0x40u ? 0xc00u : 0x400u);
        dx = ((s32)r8u(pad + 4u) - 0x80) * r32s(SPEED);
        add32(HAND, (u32)dx); add32(HAND + 4u, (u32)(((s32)r8u(pad + 5u) - 0x80) * r32s(SPEED)));
        nx_pointer_clamp(HAND);
    } else if (device == 2u) {
        if (r8u(pad) != 0x20u) return 0;
        add32(HAND, (u32)(r8s(pad + 3u) * 0x10000)); add32(HAND + 4u, (u32)(r8s(pad + 4u) * 0x10000));
        nx_pointer_clamp(HAND);
    }
    if (device == 0 || device == 3u)
        w16(TURN, r32(0x0607fb18u) ? (u32)-(s32)(fxmul(dx, scale) >> 16) : 0u);
    if (r32(MOUSE_KEYS) && nx_key_table(r32(MOUSE_KEYS)) && (head = nx_event_first()) != 0 && r32(head) == 0x2eu) {
        nx_event_next(0);
        if (r32(0x0607fb74u))
            nx_click_table(r16s(HAND) + r16s(MOUSE_HOT), r16s(HAND + 4u) + r16s(MOUSE_HOT + 2u), r32(0x0607fb74u));
    }
    return 0;
}

/* ---- command queue ---- */

/* 060241D0 */
void nx_events_init(void)
{
    static const uint8_t longs[] = { 0xa8, 0xac, 0x9c, 0xa4 };
    u32 i;
    for (i = 0; i < 4u; i++) w32(0x06079700u + longs[i], 0);
    w16(0x06079820u, 0); w16(0x06079822u, 0); w32(0x06079824u, 0); w32(0x06079828u, 0);
    nx_pointer_init();
    w32(EV_MODE, 0); w32(0x06079840u, 0);
    nx_events_stop();
    w32(0x06079844u, 0); w32(0x060644e4u, 0);
}

/* 06024212: end the pause. */
u32 nx_pause_end(void)
{ u32 was = r32(0x060797acu); if (was) { w32(0x060797acu, 0); w32(PAUSE, 0); } return was; }

/* 06024226, 06024248: take commands, or none. */
void nx_events_start(void) { nx_events_flush(); w32(0x0607983cu, 1u); }
void nx_events_stop(void) { w32(0x0607983cu, 0); nx_events_flush(); nx_pause_end(); }

/* 06024276, 0602427C */
u32 nx_events_running(void) { return r32(0x0607983cu); }
void nx_events_flush(void) { w32(EV_HEAD, 0); w32(EV_COUNT, 0); }

/* 06024288, 060242D6: put in a command and take the next. */
u32 nx_event_send(u32 what, u32 a, u32 b)
{
    u32 e;
    if (r32(EV_COUNT) == 8u) return 0;
    e = (u32)((r32s(EV_HEAD) + r32s(EV_COUNT)) % 8) * 12u + EV_QUEUE;
    add32(EV_COUNT, 1u);
    w32(e, what); w32(e + 4u, a); w32(e + 8u, b);
    return 1;
}
u32 nx_event_next(u32 out)
{
    if (!r32(EV_COUNT)) return 0;
    if (out) nx_copy(out, r32(EV_HEAD) * 12u + EV_QUEUE, 12u);
    add32(EV_COUNT, 0xffffffffu);
    w32(EV_HEAD, (u32)((r32s(EV_HEAD) + 1) % 8));
    return 1;
}

/* 06024322, 06024372: how many of a kind wait, and the first. */
u32 nx_events_waiting(u32 what)
{
    u32 n = r32(EV_COUNT), i = r32(EV_HEAD), found = 0;
    for (; n; n--, i = (i + 1u) % 8u) found += r32(i * 12u + EV_QUEUE) == what;
    return found;
}
u32 nx_event_first(void) { return r32(EV_COUNT) ? r32(EV_HEAD) * 12u + EV_QUEUE : 0u; }

/* 06024394: pressing a direction twice quickly. */
void nx_pad_double(u32 held)
{
    enum { DOUBLE = 0x06079820, STATE = 0x06079824, LEFT = 0x06079848, WAY = 0x0607984c };
    held &= 0xf000u;
    if (r16u(DOUBLE)) {
        if (held) { w16(DOUBLE, r16u(DOUBLE) & 0xfffu); return; }
        w16(DOUBLE, 0);
    }
    switch (r32(STATE)) {
    case 0: if (held) { w32(WAY, held); w32(LEFT, 0xf); w32(STATE, 1); } return;
    case 1: if (add32(LEFT, 0xffffffffu)) { if (!held) w32(STATE, 2); return; } break;
    case 2:
        if (add32(LEFT, 0xffffffffu)) {
            if (held == r32(WAY)) { w32(STATE, 3); w32(LEFT, 5); w16(DOUBLE, r32(WAY)); }
            return;
        }
        break;
    case 3:
        if (held == r32(WAY)) { if (!add32(LEFT, 0xffffffffu)) w16(DOUBLE, r32(WAY)); return; }
        break;
    default: break;
    }
    w32(STATE, 0);
}

/* 060244AC: repeat of a held button. */
void nx_pad_repeat(u32 held, u32 pressed)
{
    enum { REPEAT = 0x06079822, STATE = 0x06079828, LEFT = 0x06079850, WHAT = 0x06079854 };
    if (!r32(STATE)) {
        w16(REPEAT, pressed);
        if (pressed) { w32(WHAT, r16u(REPEAT)); w32(LEFT, 0x14); w32(STATE, 1); }
        return;
    }
    w16(REPEAT, 0);
    if (held != r32(WHAT)) w32(STATE, 0);
    else if (!add32(LEFT, 0xffffffffu)) { w16(REPEAT, r32(WHAT)); w32(LEFT, 6); }
}

/* 06024518: send the first command of a table whose buttons are down. The low
 * bits of the mask: 0 held, 1 pressed, 2 twice, 3 repeated. */
u32 nx_key_table(u32 k)
{
    for (; r16u(k); k += 12u) {
        u32 mask = r16u(k), how = mask & 3u, bits, now;
        if (how == 3u) { bits = mask & 0xfffcu; now = r16u(0x06079822u); }
        else if (how == 2u) { bits = mask & 0xfffdu; now = r16u(0x06079820u); }
        else if (how == 1u) { bits = mask & 0xfffeu; now = r16u(PAD_NEW); }
        else { bits = mask; now = r32(0x06079838u) ? r16u(PAD_HELD) : 0u; }
        if ((now & bits) != bits) continue;
        nx_event_send((u32)(s32)r16s(k + 2u), r32(k + 4u), r32(k + 8u));
        return 1;
    }
    return 0;
}

/* 060245E6: buttons to commands, by mode. */
u32 nx_pad_commands(void)
{
    enum { PANEL = 0x06079e50, MENU = 0x06079e54 };
    s32 mode[9];
    u32 i, n, k, held, pressed;
    nx_pad_double((u32)(s32)r16s(PAD_HELD));
    nx_pad_repeat(r16u(PAD_HELD), r16u(PAD_NEW));
    held = r16u(PAD_HELD); pressed = r16u(PAD_NEW);
    if (!held) {
        if (!r32(EV_MODE) && (r16u(0x0604b99eu) & 0x10u) && r32(0x060644e4u)) { nx_event_send(0x11, 0, 0); return 1; }
        return 0;
    }
    if ((pressed & 0x800u) && !r32(0x06079888u)) {
        if (r32(EV_MODE) == 0x12u) { nx_event_send(0x3b, 0, 0); return 1; }
        if (r32(EV_MODE) == 0x13u) { nx_event_send(0x3c, 0, 0); return 1; }
        if (r8u(0x060800c1u)) return r32(EV_MODE);
        if (r32(0x060798dcu) == 4u || r32(0x060798dcu) == 5u) return r32(0x060798dcu);
        w32(0x060797acu, r32(0x060797acu) ^ 1u);
        w32(PAUSE, r32(0x060797acu) != 0);
        return 1;
    }
    if (r32(PAUSED) && !r32(0x06079888u)) return 0;
    for (i = 0; i < 9u; i++) mode[i] = -1;
    mode[0] = r32s(EV_MODE);
    for (i = 0, n = 1; i < n; i++) {
#define APPEND(m) do { for (k = 0; k < 8u && mode[k] >= 0; k++) {} mode[k] = (m); } while (0)
        switch (mode[i]) {
        case 0: if (nx_key_table(0x0604af8cu)) return 1; APPEND(9); n++; break;
        case 2: if (nx_key_table(0x0604b070u)) return 1; APPEND(10); n++; break;
        case 3: if (nx_key_table(0x0604b190u)) return 1; break;
        case 4: nx_failed(); break;
        case 5: {
            s32 more = r32s(r32(PANEL) + 28u);
            if (nx_key_table(0x0604b268u)) return 1;
            if (more == 15 && nx_key_table(0x0604b28cu)) return 1;
            if (more >= 0) { APPEND(more); APPEND(8); n += 2u; }
            break;
        }
        case 6:
            if (nx_key_table(0x0604b2e0u)) break;
            if (r32s(r32(MENU) + 84u) == 15 && nx_key_table(0x0604b304u)) break;
            if (nx_key_table(0x0604b2a4u)) break;
            mode[i + 1u] = r32s(r32(MENU) + 84u); n++;
            break;
        case 7: case 15: break;
        case 8: if (nx_key_table(0x0604b1fcu)) return 1; break;
        case 9: if (nx_key_table(0x0604aec0u)) return 1; break;
        case 10: if (nx_key_table(0x0604b004u)) return 1; break;
        case 12: nx_key_table(0x0604b40cu); break;
        case 13: nx_key_table(0x0604b43cu); break;
        case 14: nx_key_table(0x0604b478u); break;
        case 16: if (pressed & 0xf700u) nx_event_send(0x39, 0, 0); break;
        case 17: nx_key_table(0x0604b0d0u); break;
        case 18: nx_key_table(0x0604b4a8u); break;
        case 19: nx_key_table(0x0604b4f0u); break;
        default: w32(0x06079844u, 1u); return 1;
        }
#undef APPEND
    }
    return 1;
}

/* 06024932: input of one display interval. */
u32 nx_input(u32 pad)
{
    u32 device;
    if (!r32(0x0607983cu) || r32(0x06079840u)) return 0;
    w32(0x06079838u, r32(0x060797a0u) != 0);
    if (r32(0x060797a0u)) w32(0x060797a0u, 0);
    if (nx_pointer_input(pad)) return 1;
    device = r32(DEVICE);
    if (device == 0) { if (r8u(pad)) return 0; nx_pad_commands(); }
    else if (device == 3u) {
        s32 x, y;
        if (r8u(pad) != 0x10u || r8u(pad + 1u) != 6u) return 0;
        if (r32(PAUSED) && !r32(0x06079888u)) return nx_pad_commands();
        x = (s32)r8u(pad + 4u) - 0x80; y = (s32)r8u(pad + 5u) - 0x80;
        if (!r32(EV_MODE) && (x || y))
            nx_event_send(r16u(PAD_HELD) & 0x40u ? 0x33u : r16u(PAD_HELD) & 0x10u ? 0x35u : 0x32u, (u32)x, (u32)y);
        if (!nx_pad_commands() && r32(EV_MODE) == 5u && x * x + y * y > 100 && !nx_events_waiting(0x34))
            nx_event_send(0x34, (u32)x, (u32)y);
    } else if (device == 2u && (r8u(pad) != 0x20u || r8u(pad + 1u) != 5u)) return 0;
    return 1;
}

/* 06024B44, 06024B96, 06024BA0: what the buttons mean now. */
void nx_event_mode_set(u32 mode)
{
    if ((s32)mode > 0x13 || (s32)mode < 0) nx_failed();
    w32(0x0607981cu, r32(EV_MODE));
    w32(EV_MODE, mode);
    if (mode == 7u) nx_pointer_keys(r32(0x0607985cu) ? 0x0604b31cu : 0x0604b37cu);
}
void nx_event_mode_back(void) { w32(EV_MODE, r32(0x0607981cu)); }
u32 nx_event_mode(void) { return r32(EV_MODE); }

/* 06024C1C: the 3D pad's stick as directions. */
void nx_stick_directions(u32 pad)
{
    u32 x = r8u(pad + 4u), y = r8u(pad + 5u), add = 0;
    if ((r16u(PAD_HELD) & 0xf000u) || (!r32(0x060797a8u) && r32(EV_MODE) != 6u)) return;
    if (x < 0x25u) add |= 0x4000u;
    if (x > 0xdau) add |= 0x8000u;
    if (y < 0x25u) add |= 0x1000u;
    if (y > 0xdau) add |= 0x2000u;
    w16(PAD_HELD, r16u(PAD_HELD) | add);
}
