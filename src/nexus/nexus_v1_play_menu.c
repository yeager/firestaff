/* Menus of round buttons, lists of cells, and the stock of the party
 * (yam/menuctrl.c, yam/inventry.c). */

#include "nexus_v1_play_internal.h"

enum { REDRAW = 0x060798e0, WINDOWS = 0x0607a0d0, WINDOW = 0x06079e54, MENUS = 0x06079e5c,
       MENU = 0x06079e50, MENU_COUNT = 0x0607a0cc, BUTTONS = 0x06079aec, PARTY = 0x06080090,
       CHAMPIONS = 0x0607fba0, SIZE = 0x13c, ITEMS = 0x06064610, EXAMINED = 0x06079868, HOW = 0x06079860,
       PICKED = 0x060798ac, OPEN = 0x0607985c, HAND = 0x060645c8, HELP = 0x06079870, TIP = 0x06079874,
       /* window */
       COL = 0, ROW = 4, TOP_COL = 12, TOP_ROW = 16, SEEN_COLS = 20, SEEN_ROWS = 24, COLS = 28, ROWS = 32,
       CELL_W = 36, CELL_H = 38, BOX = 40, WHICH = 52, WHERE = 56, FLAGS = 60, CLICK = 64, CANCEL_CLICK = 68,
       OLD_COL = 72, OLD_ROW = 76, BEFORE = 80, MODE = 88, PICTURE = 92, LIST = 96, KEY = 100, KEY_ARG = 104,
       DRAW = 108, CHOSEN = 112, MOVED = 116, CLOSED = 120, CURSOR = 124,
       /* menu */
       M_LIST = 4, M_AT = 8, M_CHOSEN_AT = 12, M_MODE = 20, M_BEFORE = 24, M_TIPS = 36, M_WINDOW = 40, M_WINDOW2 = 44,
       M_CLICK = 48, M_LAST = 56, M_SIZES = 60, M_CHOOSE = 92, M_CLOSED = 96, M_MOVED = 100 };

static void click(s32 sound) { if (sound > -1) nx_play_sound((u32)sound, NX_NONE, NX_NONE, 0x7f); }

/* ---- lists ---- */

/* 06031F8E: a list of cells over what is there. */
u32 nx_window_open(u32 box, u32 cell, u32 kind)
{
    u32 w, i;
    for (i = 0, w = WINDOWS; i < 4u; i++, w += 0x80u) {
        if (r32(w + FLAGS)) continue;
        nx_fill(w, 0, 0x80);
        w32(w + BEFORE, r32(WINDOW));
        nx_copy(w + BOX, box, 8);
        nx_copy(w + CELL_W, cell, 4);
        w32(w + SEEN_COLS, (u32)sdiv(r16s(box + 4u) - r16s(box), r16s(cell)));
        w32(w + SEEN_ROWS, (u32)sdiv(r16s(box + 6u) - r16s(box + 2u), r16s(cell + 2u)));
        w32(w + COLS, r32(w + SEEN_COLS)); w32(w + ROWS, r32(w + SEEN_ROWS));
        w32(w + MODE, nx_event_mode());
        w32(w + 0x54u, kind);
        w32(w + FLAGS, 9); w32(w + CLICK, 14); w32(w + CANCEL_CLICK, 14);
        nx_event_mode_set(6);
        w32(WINDOW, w);
        nx_redraw_add(0x20);
        return w;
    }
    nx_failed();
    return 0;
}

static u32 open_cells(u32 box, u32 width, u32 height, u32 kind)
{
    u32 t = nx_push(4), w;
    w16(t, width); w16(t + 2u, height);
    w = nx_window_open(box, t, kind);
    nx_pop(4);
    return w;
}

/* 0603206C: memory for the cells. */
void nx_window_list(u32 w, u32 size)
{
    w32(w + LIST, nx_high_cleared(size));
    if (!r32(w + LIST)) nx_failed();
}

/* 060320E8: close a list. */
void nx_window_close(u32 w)
{
    if (r32(w + LIST)) { nx_high_give(r32(w + LIST)); w32(w + LIST, 0); }
    w32(WINDOW, r32(w + BEFORE));
    nx_event_mode_set(r32(w + MODE));
    nx_fill(w, 0, 0x80);
    nx_redraw_add(0x92);
}

/* 06032128: close all. */
void nx_windows_close(void)
{
    u32 i;
    for (i = 0; i < 4u; i++) nx_window_close(WINDOWS + i * 0x80u);
    w32(WINDOW, 0); w32(0x0607a2d0u, 0);
}

/* 0603261C, 060262F2 */
void nx_window_quit(u32 w) { nx_window_close(w); nx_redraw_add(0x86); }
void nx_window_quit2(u32 w) { nx_window_quit(w); }

static u32 cell_x(u32 w, s32 col) { return (u32)((col - r32s(w + TOP_COL)) * r16s(w + CELL_W) + r16s(w + BOX)); }
static u32 cell_y(u32 w, s32 row) { return (u32)((row - r32s(w + TOP_ROW)) * r16s(w + CELL_H) + r16s(w + BOX + 2u)); }

static void cursor(u32 w)
{
    s32 x = sx(cell_x(w, r32s(w + COL))), y = sx(cell_y(w, r32s(w + ROW)));
    if (r32(w + CURSOR)) nx_call(r32(w + CURSOR), w, (u32)x, (u32)y, 0);
    else nx_frame((u32)(x + y * 0x200) + 0x25e00000u, 0x83, r16s(w + CELL_W), r16s(w + CELL_H));
}

/* 06032162: frame round the chosen cell. */
void nx_window_cursor(void)
{
    if (!r32(WINDOW)) { nx_failed(); return; }
    cursor(r32(WINDOW));
}

/* 06032230: make the list the one the pad moves in. */
void nx_window_enter(void)
{
    u32 w = r32(WINDOW);
    if (!w) { nx_failed(); return; }
    nx_window_cursor();
    if (r32(w + MOVED)) nx_call(r32(w + MOVED), w, 0, 0, 0);
    nx_event_mode_set(6);
}

/* 06032266: a key in a list: 0..3 move, 4 and 6 choose, 5 back. */
void nx_window_key(u32 key, u32 arg)
{
    u32 w = r32(WINDOW), at, count;
    w32(w + KEY, key);
    if (key > 3u) {
        if (key == 4u || key == 6u) {
            click(r32s(w + CLICK));
            w32(w + KEY_ARG, arg);
            if (!r32(w + CHOSEN)) return;
            nx_events_flush();
            nx_call(r32(w + CHOSEN), w, 0, 0, 0);
        } else if (key == 5u) {
            click(r32s(w + CANCEL_CLICK));
            if (!(r32(w + FLAGS) & 0x10u)) { nx_event_mode_set(r32(w + MODE)); nx_window_draw(w, 1); }
            if (!r32(w + CLOSED)) return;
            nx_events_flush();
            nx_call(r32(w + CLOSED), w, 0, 0, 0);
        }
        return;
    }
    w32(w + OLD_COL, r32(w + COL)); w32(w + OLD_ROW, r32(w + ROW));
    nx_redraw_add(0x20);
    at = w + (key & 1u ? COL : ROW); count = r32(w + (key & 1u ? COLS : ROWS));
    if (key == 0 || key == 3u) {
        if (r32s(at) >= 1) add32(at, NX_NONE);
        else if (r32(w + FLAGS) & (key & 1u ? 2u : 4u)) w32(at, count - 1u);
    } else {
        if (r32s(at) < (s32)count - 1) add32(at, 1);
        else if (r32(w + FLAGS) & (key & 1u ? 2u : 4u)) w32(at, 0);
    }
    if (r32s(w + ROW) < r32s(w + TOP_ROW)) add32(w + TOP_ROW, NX_NONE);
    if (r32s(w + TOP_ROW) + r32s(w + SEEN_ROWS) <= r32s(w + ROW)) add32(w + TOP_ROW, 1);
    if (r32s(w + COL) < r32s(w + TOP_COL)) add32(w + TOP_COL, NX_NONE);
    if (r32s(w + TOP_COL) + r32s(w + SEEN_COLS) <= r32s(w + COL)) add32(w + TOP_COL, 1);
    if (r32(w + MOVED)) nx_call(r32(w + MOVED), w, 0, 0, 0);
}

/* 0603242C: draw a list: the pointer always, the cells when asked. */
void nx_window_draw(u32 w, u32 cells)
{
    u32 t;
    s32 x, y;
    if (!w) { nx_failed(); return; }
    if (!r32(w + FLAGS)) return;
    t = nx_push(4);
    if ((r32(w + FLAGS) & 0x20u) && nx_event_mode() == 6u) {
        w16(t, cell_x(w, r16s(w + COL + 2u) + 1) - 4u);
        w16(t + 2u, cell_y(w, r16s(w + ROW + 2u) + 1) - 4u);
        nx_sprite_colours(0x7fffffffu, 0, 0x80, 0x7160, r8u(r32(0x06064618u) + 0x85u), t, 0xffff);
    }
    if (cells) {
        if (r32(w + PICTURE)) nx_picture_draw(r32(w + PICTURE));
        w32(w + FLAGS, r32(w + FLAGS) & ~8u);
        for (y = r32s(w + TOP_ROW); y < r32s(w + TOP_ROW) + r32s(w + SEEN_ROWS); y++)
            for (x = r32s(w + TOP_COL); x < r32s(w + TOP_COL) + r32s(w + SEEN_COLS); x++) {
                w16(t, cell_x(w, x)); w16(t + 2u, cell_y(w, y));
                if (r32(w + DRAW)) nx_call(r32(w + DRAW), w, (u32)x, (u32)y, t);
            }
        if (nx_event_mode() == 6u && w == r32(WINDOW)) cursor(w);
    }
    nx_pop(4);
}

/* ---- pictures of the menus ---- */

/* 06028FE2 */
u32 nx_picture(s32 n)
{
    if (r32s(r32(0x06079b14u) + 8u) < n) { nx_debug_layer(); nx_failed(); }
    return r32((u32)n * 4u + r32(0x06079b14u) + 12u);
}

/* 06029054: textures of the round buttons. */
void nx_buttons_load(void)
{
    s32 n, count = r32s(r32(0x06079b14u) + 8u);
    u32 texture = 0x28c;
    w32(BUTTONS, nx_low_take((u32)count << 1));
    for (n = 0; n < count; n++) {
        u32 p = nx_picture(n), raw;
        w16((u32)n * 2u + r32(BUTTONS), 0);
        if (!(r16u(p + 6u) & 0x10u) || (r16u(p) & 7u)) continue;
        raw = p + 8u;
        if (r16u(p + 6u) & 4u) { raw = nx_high_take(nx_packed_size(p + 8u)); nx_extract(p + 8u, raw); }
        nx_texture_load(texture, 0xa0, 0x4000, (u32)r16s(p), (u32)r16s(p + 2u), raw);
        w16((u32)n * 2u + r32(BUTTONS), texture++);
        if (texture >= 0x300u) nx_failed();
        if (r16u(p + 6u) & 4u) nx_high_give(raw);
    }
    w16(0x06079b20u, texture - 0x28cu);
}

/* 06029188: draw a picture: number, place. */
void nx_picture_draw(u32 d)
{
    u32 p = nx_picture(r16s(d)), raw = p + 8u, packed = r16u(p + 6u) & 4u, to;
    if (packed) { raw = nx_high_take(nx_packed_size(p + 8u)); if (!raw) { nx_failed(); return; } nx_extract(p + 8u, raw); }
    to = nx_pixel(r16s(d + 4u), r16s(d + 6u));
    if (r16u(p + 6u) & 8u) nx_blit_clear(to, raw, r16s(p), r16s(p + 2u));
    else nx_blit(to, raw, r16s(p), r16s(p + 2u));
    if (packed) nx_high_give(raw);
}

/* 06029244: number of items, two small digits. */
void nx_small_number(u32 to, s32 v)
{
    enum { DIGITS = 0x06079b34 };
    s32 k;
    if (v > 99) v = 99;
    for (k = 0; k < 2; k++, to += 5u) {
        s32 d = k ? v % 10 : v / 10;
        if (k || d) nx_blit_clear(to, r32(DIGITS + 12u) + (u32)(d * r32s(DIGITS + 8u)), r32s(DIGITS), r32s(DIGITS + 4u));
    }
}

/* ---- menus ---- */

/* 0603262A: menus that can still be opened. */
s32 nx_menus_left(void) { return 5 - r32s(MENU_COUNT); }

/* 06032650: open a menu of up to eight buttons. */
u32 nx_menu_open(u32 list, u32 arg, u32 choose, u32 kind)
{
    u32 m, i;
    if (r32s(MENU_COUNT) > 4) nx_failed();
    m = (u32)sx(r32(MENU_COUNT) * 0x68u) + MENUS;
    nx_fill(m, 0, 0x68);
    w32(m, 0x18); w32(m + M_BEFORE, r32(MENU));
    w32(m + M_LIST, list); w32(m + 32u, list); w32(m + 16u, arg);
    w32(m + M_MODE, nx_event_mode());
    w32(m + 28u, kind); w32(m + M_CHOOSE, choose);
    w32(m + M_CLICK, 14); w32(m + M_CLICK + 4u, 14);
    for (i = 0; i < 8u; i++) w32(m + M_SIZES + i * 4u, 0x10000);
    for (i = 0; i < 8u; i++) if (r32(list + i * 4u)) { w32(m + M_AT, i); break; }
    w32(MENU, m);
    add32(MENU_COUNT, 1);
    nx_event_mode_set(5);
    return m;
}

/* 06032716: back to the menu before. */
u32 nx_menu_back(void)
{
    u32 m = r32(MENU);
    nx_events_flush();
    if (!r32(MENU_COUNT)) { w32(REDRAW, r32(REDRAW) & ~0x80u); return 0; }
    add32(MENU_COUNT, NX_NONE);
    w32(MENU, r32(m + M_BEFORE));
    if (r32(MENU)) {
        w32(r32(MENU), r32(r32(MENU)) | 8u);
        nx_event_mode_set(r32(m + M_MODE));
        nx_fill(m, 0, 0x68);
    }
    return 1;
}

/* 060328E6 */
void nx_menu_close(void) { nx_menu_back(); nx_redraw_add(0x86); }

/* 060327A0 */
void nx_menus_clear(void)
{
    w32(MENU, 0); w32(MENU_COUNT, 0);
    nx_fill(MENUS, 0, 0x270);
    w32(REDRAW, r32(REDRAW) & ~0x80u);
}

/* 060328C6: explain a button. */
void nx_menu_tip(u32 m, u32 n)
{
    if (!r32(m + M_TIPS)) return;
    w32(TIP, r8u(n + r32(m + M_TIPS)));
    nx_redraw_add(0x100);
}

/* 060327C8: a key in a menu: 0..7 directions, 8 choose, 9 back. */
void nx_menu_key(s32 key)
{
    u32 m = r32(MENU);
    if (!m) { nx_failed(); return; }
    if (key == 8) {
        click(r32s(m + M_CLICK));
        if (r32(m + M_CHOOSE)) { nx_events_flush(); nx_call(r32(m + M_CHOOSE), m, r32(m + M_AT), 0, 0); }
        w32(m + M_CHOSEN_AT, r32(m + M_AT));
    } else if (key == 9) {
        click(r32s(m + M_CLICK + 4u));
        if (r32(m + M_CLOSED)) { nx_events_flush(); nx_call(r32(m + M_CLOSED), m, 0, 0, 0); }
    } else {
        if (key < 0 || key > 7) nx_failed();
        if (r32s(m + M_AT) == key) return;
        nx_menu_tip(m, (u32)key);
        w32(m + M_LAST, r32(m + M_AT));
        if (r32(m + M_MOVED)) nx_call(r32(m + M_MOVED), m, (u32)key, 0, 0);
        w32(m + M_AT, (u32)key);
        nx_redraw_add(0x80);
    }
}

/* Not in the original, which has no mouse: a click at a place in the picture
 * chooses the button or the cell there, as moving to it and pressing A. */
void nx_menu_pick(s32 x, s32 y)
{
    u32 i, mode = nx_event_mode(), w = r32(WINDOW), m = r32(MENU);
    if (mode == 5u && m) {
        s32 best = 145, hit = -1;
        for (i = 0; i < 8u; i++) {
            u32 b = r32(r32(m + M_LIST) + i * 4u);
            s32 dx, dy;
            if (!b) continue;
            dx = x - r16s(b + 4u) - 8; dy = y - r16s(b + 6u) - 8;
            if (dx * dx + dy * dy < best) { best = dx * dx + dy * dy; hit = (s32)i; }
        }
        if (hit < 0) return;
        nx_menu_key(hit);
        nx_menu_key(8);
    } else if (mode == 6u && w) {
        s32 col = x - r16s(w + BOX), row = y - r16s(w + BOX + 2u);
        if (col < 0 || row < 0 || r16s(w + CELL_W) < 1 || r16s(w + CELL_H) < 1) return;
        col /= r16s(w + CELL_W); row /= r16s(w + CELL_H);
        if (col >= r32s(w + SEEN_COLS) || row >= r32s(w + SEEN_ROWS)) return;
        col += r32s(w + TOP_COL); row += r32s(w + TOP_ROW);
        if (col >= r32s(w + COLS) || row >= r32s(w + ROWS)) return;
        w32(w + OLD_COL, r32(w + COL)); w32(w + OLD_ROW, r32(w + ROW));
        if (r32(w + MOVED) == 0x0603b27cu) {         /* the letters of a name */
            col = nx_name_pick(col, row);
            if (col < 0) return;
            w32(w + OLD_COL, (u32)col); w32(w + OLD_ROW, (u32)row);
        }
        w32(w + COL, (u32)col); w32(w + ROW, (u32)row);
        w32(w + KEY, 8);
        nx_redraw_add(0x20);
        if (r32(w + MOVED)) nx_call(r32(w + MOVED), w, 0, 0, 0);
        nx_window_key(4, 0);
    }
}

/* 0603290C: draw a button at its size. */
void nx_button_draw(u32 depth, u32 b, s32 scale, u32 framed)
{
    s32 size = sx((u32)(scale << 4) >> 16), off = half16(size - 16);
    u32 r = nx_push(16), x = r16u(b + 4u) - (u32)off, y = r16u(b + 6u) - (u32)off;
    w16(r, x); w16(r + 2u, y); w16(r + 4u, (u32)size); w16(r + 6u, (u32)size);
    nx_cmd_scaled(depth, 0x500, 0xa0, 0x6000, (u32)r16s((u32)(r16s(b) * 2) + r32(BUTTONS)), r, 0xffff);
    if (framed && depth == 0x1f0u) {
        x--; y--;
        w16(r, x); w16(r + 2u, y); w16(r + 4u, x + (u32)size + 2u); w16(r + 6u, y);
        w16(r + 8u, x + (u32)size + 2u); w16(r + 10u, y + (u32)size + 2u); w16(r + 12u, x); w16(r + 14u, y + (u32)size + 2u);
        nx_cmd_polyline(depth, 0xe0, 0x700c, r, 0xffff);
    }
    nx_pop(16);
}

/* 060329F8: draw a menu; the chosen button grows. */
void nx_menu_draw(u32 m)
{
    u32 i;
    if (r32(m) & 8u) { w32(m, r32(m) & ~8u); nx_menu_tip(m, r32(m + M_AT)); }
    for (i = 0; i < 8u; i++) {
        u32 b = r32(r32(m + M_LIST) + i * 4u), a = m + M_SIZES + i * 4u;
        s32 v = r32s(a), step;
        if (!b) continue;
        if (!r16s((u32)(r16s(b) * 2) + r32(BUTTONS))) nx_failed();
        step = (v - 0x10000) / 8;
        if (i == r32(m + M_AT)) w32(a, v < 0x17333 ? (u32)(v + (step ? step : 0xccc) + 0x1000) : 0x18000u);
        else w32(a, v > 0x10ccc ? (u32)(v - (step + 0x1000)) : 0x10000u);
        nx_button_draw(i == r32(m + M_AT) ? 0x1f0 : 0x180, b, r32s(a), i == r32(m + M_AT) ? r32(m) & 0x10u : 0);
    }
}

/* ---- messages and bars over the view ---- */

/* 06032D28: a message to read; the game waits. */
u32 nx_message(u32 n)
{
    w32(0x0607a2f4u, nx_text(2, (s32)n));
    nx_redraw_add(0x2000);
    if (nx_pointer_is_on()) nx_pointer_off();
    w32(0x0607a2f8u, nx_event_mode());
    nx_event_mode_set(12);
    nx_later_forget(0x83);
    nx_later(0x83, 0, 0, 2);
    w8(0x06079e58u, 1);
    w32(0x06080c90u, 0);
    return 0x06080c90u;
}

/* 06032D86: the message was read. */
void nx_message_end(void)
{
    if (r32(0x0607a2f8u) == 7u) nx_pointer_on();
    nx_clear_box(0x06047dd0u); nx_clear_box(0x06047dc8u);
    nx_redraw_add(0x40);
    nx_event_mode_set(r32(0x0607a2f8u));
    nx_later_forget(0x83);
    nx_later(0x83, 7u - r32(0x06079864u), 2, 2);
    w8(0x06079e58u, 0);
    nx_play_sound(14, NX_NONE, NX_NONE, 0x7f);
}

/* 06032DE0: write the message. */
void nx_message_draw(void)
{
    u32 s = nx_push(16), at = nx_push(4), was;
    nx_copy(at, 0x06047ce8u, 4);
    nx_text_reset(s);
    nx_copy(s + 8u, 0x06047ce8u, 8);
    was = nx_text_settings(s);
    nx_draw_text_at(at, r32(0x0607a2f4u));
    nx_text_settings(was);
    w8(0x06079e58u, 2);
    nx_pop(4); nx_pop(16);
}

/* 06032E98: a small turned picture, the needle of the compass. */
void nx_needle_draw(u32 x, u32 y, s32 angle, u32 texture)
{
    static const int8_t k[4][2] = { {-4, -5}, {11, -5}, {11, 4}, {-4, 4} };
    u32 r = nx_push(16), t = nx_push(8), i;
    for (i = 0; i < 4u; i++) {
        nx_turn(-0x8000 - angle, k[i][0] * 0x10000, k[i][1] * 0x10000, t);
        w16(r + i * 4u, r16u(t) + x); w16(r + i * 4u + 2u, r16u(t + 4u) + y);
    }
    nx_cmd_distorted(0x1f0, 0, 0xa0, 0x6000, texture, r, 0xffff);
    nx_pop(8); nx_pop(16);
}

/* 06033048: show how a creature is hurt: left, taken, whole. */
void nx_harm_bar(s32 left, s32 harm, s32 whole)
{
    enum { BAR = 0x0607a2d4, AT = 0x06048310 };
    s32 w;
    if (!r8u(0x06082cffu)) return;
    if (whole < left) whole = left;
    w32(0x0607a2f0u, BAR);
    nx_copy(BAR + 20u, AT, 8);
    w = r16s(AT + 4u) - r16s(AT);
    w16(BAR + 16u, (u32)w); w16(BAR + 18u, r16u(AT + 6u) - r16u(AT + 2u));
    nx_picture_draw(0x06047c68u);
    w = r16s(BAR + 16u);
    w16(BAR, 60); w16(BAR + 2u, (u32)left); w16(BAR + 4u, (u32)whole); w16(BAR + 6u, (u32)harm);
    w16(BAR + 12u, (u32)w);
    w16(BAR + 8u, (u32)sdiv((left - harm) * w, whole)); w16(BAR + 10u, (u32)sdiv(harm * w, whole));
    w16(BAR + 14u, (u32)w - r16u(BAR + 8u) - r16u(BAR + 10u));
}

/* 06033102: draw the bar. */
void nx_harm_bar_draw(u32 depth, u32 ticks)
{
    static const uint16_t colour[3] = {0x7013, 0x7033, 0x7011};
    u32 b = r32(0x0607a2f0u), r, i;
    s32 x;
    if (!b || !r16s(b)) return;
    add16(b, 0u - ticks);
    if (r16s(b) < 1 || r32(OPEN)) {
        if (!r16s(b + 10u)) { nx_fill_at(0x25e1940bu, 0, 0x80, 6); w16(b, 0); return; }
        w16(b, 10);
    }
    r = nx_push(16);
    x = r16s(b + 20u);
    for (i = 0; i < 3u; i++) {
        s32 w = r16s(b + 8u + (i == 2u ? 6u : i * 2u)), y = r16s(b + 22u);
        if (i && !w) continue;
        w16(r, (u32)x); w16(r + 2u, (u32)y); w16(r + 4u, (u32)(x + w - 1)); w16(r + 6u, (u32)y);
        w16(r + 8u, (u32)(x + w - 1)); w16(r + 10u, (u32)y + 1u); w16(r + 12u, (u32)x); w16(r + 14u, (u32)y + 1u);
        nx_cmd_polygon(depth, 0xe0, colour[i], r, 0xffff);
        x = sx((u32)(x + w));
    }
    if (r16s(b + 10u)) { add16(b + 10u, 0xffff); add16(b + 14u, 1); }
    nx_pop(16);
}

/* ---- the stock ---- */

/* 0602759A: empty the hand. */
void nx_hand_empty(void) { nx_cursor_set(HAND, 0); nx_pointer_tip(0, 0); }

/* 06025040 */
void nx_saving_allowed(void) { w32(0x06079880u, 0); }

/* 06025380: tell about what the hand holds. */
void nx_hand_examine(u32 where)
{
    if (r8u(HAND + 0x13u) != 1u) return;
    w16(EXAMINED, r8u(HAND + 0x14u)); w16(EXAMINED + 4u, r16u(HAND + 0x16u)); w16(EXAMINED + 2u, where);
    nx_redraw_add(0x10);
    nx_scroll(r8u(HAND + 0x14u), 1);
}

/* 060253C8: collect the items of a kind: 0 where they are worn, 1 kind,
 * 2 what they are for. Records: number, state, place, count. */
s32 nx_stock_list(u32 list, s32 room, u32 how, u32 what)
{
    s32 i, k, n = 0;
    for (i = 0; i < room; i++) w16(list + (u32)i * 8u, 0xffff);
    for (i = 0; i < 0x200; i++) {
        u32 p = PARTY + 100u + (u32)i * 4u, rec;
        s32 number = r16s(p);
        if (number == -1) continue;
        rec = (u32)number * 0x28u + r32(ITEMS);
        if (!(how == 0 ? what & r8u(rec + 2u) : how == 1u ? r8u(rec + 1u) == what :
              how == 2u ? what & (u32)r8s((u32)number + 0x0604aad3u) : 0u)) continue;
        for (k = 0; k < room; k++) {
            u32 e = list + (u32)k * 8u;
            if (r16s(e) == number) {
                add16(e + 6u, 1);
                if (r16s(p + 2u) < r16s(e + 2u)) { w16(e + 2u, r16u(p + 2u)); w16(e + 4u, (u32)i); }
                break;
            }
            if (r16s(e) == -1) {
                w16(e, (u32)number); w16(e + 2u, r16u(p + 2u)); w16(e + 4u, (u32)i); w16(e + 6u, 1);
                n++;
                break;
            }
        }
        if (k == room) nx_failed();
    }
    nx_sort(list, n, 8, 0x060253b0u);
    nx_redraw_add(0x20);
    return n;
}

/* 0602553A */
s32 nx_list_find(u32 list, s32 count, s32 number)
{
    s32 i;
    for (i = 0; i < count; i++) if (r16s(list + (u32)i * 8u) == number) return i;
    return -1;
}

/* 0602555A: put the cursor on the item picked last. */
void nx_list_seek(u32 w, s32 count)
{
    s32 i, number = r16s(PICKED);
    if (number < 0) return;
    i = nx_list_find(r32(w + LIST), count, number);
    if (i < 0) { w16(PICKED, 0xffff); return; }
    w32(w + COL, (u32)(i % 6)); w32(w + ROW, (u32)(i / 6));
    if (r32s(w + TOP_ROW) + r32s(w + SEEN_ROWS) <= i / 6) w32(w + TOP_ROW, (u32)(i / 6 - r32s(w + TOP_ROW) - r32s(w + SEEN_ROWS) + 1));
}

/* 06027288: collect again what the list shows. */
void nx_list_refill(u32 w)
{
    s32 count = r32s(w + COLS) * r32s(w + ROWS) + 1;
    u32 k = r32(w + WHICH);
    if (k & 0xffu) nx_stock_list(r32(w + LIST), count, 0, k & 0xffu);
    else if (k & 0xff00u) nx_stock_list(r32(w + LIST), count, 1, k >> 8 & 0xffu);
    else nx_stock_list(r32(w + LIST), count, 2, k >> 16 & 0xffu);
}

static u32 list_at(u32 w) { return r32(w + LIST) + (u32)(r32s(w + ROW) * r32s(w + COLS) + r32s(w + COL)) * 8u; }

/* 060261F8, 06026334: draw a cell of the stock. */
u32 nx_stock_cell(u32 w, s32 x, s32 y, u32 at)
{
    u32 cell = nx_push(0x200), picture = cell + 0x100u, i, e, was;
    nx_copy(cell, 0x060798e8u, 0x100);
    if (!x) for (i = 0; i < 16u; i++) w8(cell + i * 16u, 9);
    if (y == r32s(w + SEEN_ROWS) - 1) nx_fill(cell + 0xf0u, 9, 16);
    if (r32(w + LIST)) {
        u32 t = nx_push(4);
        e = r32(w + LIST) + (u32)(y * r32s(w + COLS) + x) * 8u;
        w16(t, r16u(e)); w16(t + 2u, 0);
        if (r16s(t) > -1 && nx_item_picture(t, picture)) {
            was = nx_target(0x0604a61cu);
            nx_blit_clear(cell, picture, 16, 16);
            nx_small_number(cell + r32(r32(0x060795b0u) + 4u) * 8u + 6u, r16s(e + 6u));
            nx_target(was);
        }
        nx_pop(4);
    }
    nx_blit((u32)(r16s(at) + r16s(at + 2u) * 0x200) + 0x25e00000u, cell, 16, 16);
    nx_pop(0x200);
    return 1;
}
u32 nx_stock_cell2(u32 w, s32 x, s32 y, u32 at) { return nx_stock_cell(w, x, y, at); }

/* 0602645C: tell about the item under the cursor. */
u32 nx_stock_look(u32 w)
{
    u32 e = list_at(w);
    if (r16s(e) == -1) return 1;
    w16(HOW, 4);
    nx_redraw_add(0x10);
    w16(EXAMINED, r16u(e)); w16(EXAMINED + 4u, r16u(e + 2u)); w16(EXAMINED + 2u, r16u(e + 6u));
    nx_scroll(r16s(e), 1);
    return 1;
}

/* 060264A8: the hand gives an item back to the stock. */
void nx_stock_put_back(void)
{
    s32 number;
    u32 w;
    if (!r32(OPEN) || r16s(0x06079886u)) return;
    number = nx_hand_store();
    w = r32(WINDOW);
    if (number != -1 && w) nx_list_refill(w);
    if (r32(WINDOW)) { nx_call(r32(r32(WINDOW) + MOVED), r32(WINDOW), 0, 0, 0); nx_window_cursor(); }
}

/* 060264F0: take an item from the stock into the hand. */
u32 nx_stock_take(u32 w)
{
    u32 e = list_at(w), at;
    w16(PICKED, 0xffff);
    if (r16s(e) == -1) nx_hand_empty();
    else {
        nx_pointer_reset();
        nx_pointer_place(0xa0, 0x70);
        nx_stock_exchange((u32)r16s(e + 4u));
        nx_hand_examine(0);
        nx_list_refill(w);
    }
    if (r32(w + KEY) == 6u && r32(w + KEY_ARG) == 0) return nx_event_send(13, 0, 0);
    if (r32(w + KEY) == 6u && r32(w + KEY_ARG) == 2u) return nx_event_send(0x2c, 7, 0);
    nx_hand_mode(0x06048040u, 0x0604850cu, 0x060264a8u);
    at = 0x06047ff8u + r32(w + WHERE) * 8u;
    w32(HAND, (u32)r16s(at) << 16); w32(HAND + 4u, (u32)r16s(at + 2u) << 16);
    return (u32)r16s(at + 2u);
}

static u32 consumed(u32 w)
{
    u32 e = list_at(w);
    return r16s(e) != -1 && nx_consume(r32(PARTY + 12u), (u32)(r16s(e + 4u) * 4) + PARTY + 100u);
}

/* 060266D0, 06026996: the leader eats or drinks from the list. */
void nx_stock_eat(u32 w)
{
    w16(PICKED, 0xffff);
    if (r32(w + KEY) == 6u) { nx_stock_take(w); return; }
    if (consumed(w)) { nx_list_refill(w); nx_call(r32(w + MOVED), w, 0, 0, 0); }
}
void nx_stock_use(u32 w)
{
    w16(PICKED, 0xffff);
    if (r32(w + KEY) == 6u) { nx_stock_take(w); return; }
    if (consumed(w)) { nx_stock_list(r32(w + LIST), r32s(w + COLS) * r32s(w + ROWS) + 1, 2, 1); nx_call(r32(w + MOVED), w, 0, 0, 0); }
}

/* 06025156: leave the stock. */
u32 nx_stock_leave(u32 m) { (void)m; return nx_event_send(13, 0, 0); }

/* 06025160: stop telling about an item. */
void nx_stock_no_look(u32 w)
{
    (void)w;
    if (r16u(HOW) == 4u) { w16(HOW, 0); nx_redraw_add(0x10); }
    else w32(REDRAW, r32(REDRAW) & ~0x10u);
}

/* 06025A9C: back to the first menu of the stock. */
void nx_submenu_close(u32 m)
{
    if (m) nx_menu_close();
    if (nx_menus_left() != 4) { nx_debug_layer(); nx_failed(); }
    w32(HELP, 8);
    nx_stock_no_look(0);
    nx_redraw_add(0x100);
}

/* 0602606A: close the list opened without a menu. */
void nx_stock_list_close(u32 w) { nx_window_close(w); nx_submenu_close(0); nx_redraw_add(0x86); }

/* 06025F66 */
void nx_submenu_quit(u32 m) { nx_window_close(r32(m + M_WINDOW)); nx_submenu_close(m); }

/* 06025C9E: end the rest. */
void nx_rest_menu_quit(u32 m) { nx_redraw_champions(0x40000); nx_wake(); nx_submenu_close(m); }

static u32 stock_window(u32 box, u32 rows, u32 which, u32 draw, u32 choose, u32 closed)
{
    u32 w = open_cells(box, 16, 16, 0x11);
    w32(w + 48u, 1);
    w32(w + DRAW, draw); w32(w + MOVED, 0x0602645cu); w32(w + CHOSEN, choose);
    if (closed) w32(w + CLOSED, closed);
    w32(w + COLS, 6); w32(w + ROWS, rows); w32(w + WHICH, which); w32(w + WHERE, 1);
    w32(w + FLAGS, r32(w + FLAGS) | 2u);
    return w;
}

static void stock_fill(u32 w)
{
    s32 count = r32s(w + COLS) * r32s(w + ROWS) + 1;
    nx_window_list(w, (u32)count * 8u);
    nx_list_refill(w);
    nx_list_seek(w, count);
}

/* 060255DC: choice in the first menu of the stock: 0 items by where they are
 * worn, 1 order of the party, 2 light, 3 keep the game, 4 rest, 5 keys, 6 food, 7 water. */
void nx_stock_menu(u32 m, u32 choice)
{
    u32 w = 0, sub, k;
    (void)m;
    if (choice == 2u) {
        u32 c = (u32)sx(r32(PARTY + 12u) * SIZE) + CHAMPIONS;
        if (!r32(c + 16u) && !r8u(PARTY + 16u)) return;
        w8(PARTY + 16u, r8u(PARTY + 16u) ^ 1u);
        nx_redraw_add(0x80000);
        return;
    }
    /* Keeping the game is not part of this port yet; the original refuses the
     * choice the same way where keeping is not allowed. */
    if (choice == 3u) return;
    w32(HELP, choice);
    if (choice == 5u) {
        w = stock_window(0x06048128u, 20, 0x20000, 0x060261f8u, 0x060264f0u, 0x0602606au);
        nx_redraw_add(4);
        stock_fill(w);
        nx_window_enter();
    } else {
        k = 0x06047088u + choice * 12u;
        w32(0x060798b4u, k);
        sub = nx_menu_open(r32(k), (u32)r16s(k + 4u), r32(k + 8u), 2);
        if (r16s(k + 6u) > -1) w32(sub + M_TIPS, 0x0604b550u + (u32)(r16s(k + 6u) * 8));
        w32(sub + M_CLOSED, 0x06025a9cu);
        if (choice == 1u) { nx_redraw_add(0x100000); w32(sub + M_MOVED, 0x06026196u); w16(0x06079884u, 0xffff); }
        else if (choice == 6u) {
            w = stock_window(0x06047fa0u, 20, 0x40000, 0x060261f8u, 0x060266d0u, 0x06025160u);
            w32(w + CLICK, NX_NONE);
            nx_redraw_add(4);
            stock_fill(w);
        } else if (choice == 7u) {
            s32 count;
            w = stock_window(0x06048060u, 20, 0, 0x06026a1cu, 0, 0x06025160u);
            nx_redraw_add(4);
            count = r32s(w + COLS) * r32s(w + ROWS) + 1;
            nx_window_list(w, (u32)count * 8u);
            nx_stock_list(r32(w + LIST), count, 2, 1);
            nx_list_seek(w, count);
        } else if (choice == 4u) w32(sub + M_CLOSED, 0x06025c9eu);
        if (w) { nx_event_mode_set(5); w32(sub + M_CLOSED, 0x06025f66u); w32(sub + M_WINDOW, w); }
    }
    nx_screen_kind(1);
    nx_redraw_add(0x86);
    nx_redraw_champions(0x40000);
}

/* 06025048: open the stock. */
void nx_stock_open(u32 number)
{
    u32 m, r = 0x060480d8u;
    w16(0x06079886u, 0); w16(PICKED, number); w32(0x0607987cu, 0);
    if (!r16u(PARTY) || r32(OPEN)) return;
    nx_redraw_champions(0xffebfeffu);
    nx_redraw_set(0xff0817bfu);
    m = nx_menu_open(0x0604b640u, 1, 0x060255dcu, 2);
    w32(m + M_CLOSED, 0x06025156u); w32(m + M_TIPS, 0x0604b550u);
    nx_screen_kind(1);
    w32(HELP, 8); w32(OPEN, 1); w16(HOW, 0);
    if (r16s(0x0607988cu) < 0) w16(PICKED, 0xffff);
    else {
        w16(PICKED, r16u(0x0607988cu));
        w16(EXAMINED, r16u(0x0607988cu)); w16(EXAMINED + 4u, r16u(0x0607988eu)); w16(EXAMINED + 2u, 0);
        w16(HOW, 4);
        nx_scroll(r16s(0x0607988cu), 1);
    }
    w16(0x06049af8u, (u32)half16(r16s(r + 4u) - r16s(r)) + r16u(r));
    w16(0x06049afau, (u32)half16(r16s(r + 6u) - r16s(r + 2u)) + r16u(r + 2u));
    nx_copy(0x06049afcu, r, 8);
    w16(0x06049b04u, 0x68);
    nx_view_scale(0x68, 0x68);
    nx_weigh();
    nx_events_flush();
}

/* 06025200: the view fills the screen again. */
void nx_stock_view_back(void)
{
    w32(0x0607987cu, 0);
    nx_screen_kind(0);
    nx_redraw_set(0xff58177fu);
    nx_redraw_champions(0x1000);
    nx_event_mode_set(0);
    w32(OPEN, 0);
    w16(0x06049af8u, 0xa0); w16(0x06049afau, 0x70);
    w16(0x06049afcu, 0); w16(0x06049afeu, 0); w16(0x06049b00u, 0x140); w16(0x06049b02u, 0xe0);
    w16(0x06049b04u, 0x100);
    nx_view_scale(0x100, 0x100);
}

/* 06025256: close the stock. */
void nx_stock_close(void)
{
    if (!r32(OPEN)) return;
    nx_hand_mode_end();
    nx_menu_back(); nx_menus_clear(); nx_windows_close();
    nx_stock_view_back();
    nx_redraw_set(0xff48177fu);
    nx_redraw_champions(0x8000);
    nx_weigh();
    nx_events_flush();
    if (r16s(0x06079886u) && r8u(HAND + 0x13u) == 1u) nx_event_send(17, 0, 0);
    if (r8u(PARTY + 0x31u)) nx_wake();
    w8(PARTY + 0x30u, 0xff);
    w16(0x0607988cu, 0xffff);
    w16(0x06079886u, 0);
}

/* 06025358: next page about the leader. */
void nx_stock_page(void)
{
    if (!r32(OPEN)) return;
    if (add16(HOW, 1) > 3u && r16s(HOW) > 3) w16(HOW, 0);
    nx_redraw_add(0x10);
}

/* 06025B6A: the items of one place on the body. */
void nx_worn_menu(u32 m, s32 choice)
{
    u32 w;
    s32 count;
    if (choice > 7 || choice < 0) nx_failed();
    if (choice == 4) { nx_submenu_close(m); return; }
    w = stock_window(0x06048038u, 40, r32((u32)choice * 4u + 0x060471b4u), 0x06026334u, 0x060264f0u, 0x060262f2u);
    w32(w + CLICK, 15);
    w32(w + WHERE, (u32)r8s((u32)choice + 0x0604b5a0u));
    count = r32s(w + COLS) * r32s(w + ROWS) + 1;
    nx_window_list(w, (u32)count * 8u);
    nx_list_refill(w);
    nx_list_seek(w, count);
    nx_stock_look(w);
    nx_redraw_add(4);
}

static int paused(void) { return r32(0x06049b58u) || r32(0x06049b54u); }

/* 06025CBA: look at one champion while the others rest. */
void nx_rest_chosen(u32 w)
{
    if (paused()) { nx_events_flush(); return; }
    nx_rest(r32s(w + ROW) * r32s(w + COLS) + r32s(w + COL));
    nx_window_quit(w);
}

/* 06025D50: skip the places without a champion. */
u32 nx_rest_moved(u32 w)
{
    u32 key = r32(w + KEY), n = (u32)(r32s(w + ROW) * r32s(w + COLS)) + r32(w + COL);
    if (r32((u32)sx(n * SIZE) + CHAMPIONS)) { w8(PARTY + 0x30u, n); return 1; }
    if (key == 0) n ^= 1u;
    if (key == 1u || key == 3u) n ^= 2u;
    if (!r32((u32)sx(n * SIZE) + CHAMPIONS)) { w32(w + COL, r32(w + OLD_COL)); w32(w + ROW, r32(w + OLD_ROW)); }
    else { w32(w + COL, n & 1u); w32(w + ROW, (u32)((s32)(n & 2u) / 2)); w8(PARTY + 0x30u, n); }
    return 1;
}

/* 06025DD4 */
void nx_rest_closed(u32 w) { nx_redraw_champions(0x40000); w8(PARTY + 0x30u, 0xff); nx_window_quit(w); }

/* 06025DF2: rest menu: 2 all, 6 one is looked at. */
void nx_rest_menu(u32 m, u32 choice)
{
    if (paused()) { nx_events_flush(); return; }
    if (!r8u(PARTY + 0x31u)) {
        if (choice == 2u) nx_rest(-1);
        else if (choice == 6u && nx_alive() > 1) {
            u32 box = nx_push(8), w, n = r32(PARTY + 12u);
            nx_rect(0, 0, 2, 2, box);
            w = open_cells(box, 1, 1, 2);
            nx_pop(8);
            w32(w + 48u, 1);
            w32(w + CHOSEN, 0x06025cbau); w32(w + MOVED, 0x06025d50u); w32(w + CLOSED, 0x06025dd4u);
            w8(PARTY + 0x30u, n);
            w32(w + COL, n & 1u); w32(w + ROW, (n & 2u) >> 1);
        }
    }
    if (choice == 4u) nx_rest_menu_quit(m);
}

/* 06025EF6: food menu: 0 choose, 6 take, 1 all eat, 2 the leader eats. */
void nx_food_menu(u32 m, u32 choice)
{
    u32 w = r32(WINDOW);
    if (choice == 0) { w32(w + CHOSEN, 0x060266d0u); nx_window_enter(); }
    else if (choice == 6u) { w32(w + CHOSEN, 0x060264f0u); nx_window_enter(); }
    else if (choice == 4u) { nx_window_close(r32(m + M_WINDOW)); nx_submenu_close(m); }
    else if (choice == 1u || choice == 2u) {
        if (choice == 2u) nx_feed(r32(PARTY + 12u)); else nx_feed_all();
        nx_list_refill(r32(WINDOW));
    }
}

/* 06025F7A: potion menu: 0 mix, 1 and 7 what is known, 2 drink, 6 take. */
void nx_potion_menu(u32 m, u32 choice)
{
    u32 w;
    if (choice == 0) { nx_letters_open(); nx_redraw_add(0xa2); }
    else if (choice == 4u) nx_submenu_close(m);
    else if (choice == 2u || choice == 6u) { w32(r32(WINDOW) + CHOSEN, choice == 2u ? 0x06026996u : 0x060264f0u); nx_window_enter(); }
    else if (choice == 1u || choice == 7u) {
        w = open_cells(0x060480b8u, 0x60, 0x10, 2);
        w32(w + 48u, 1);
        w32(w + DRAW, 0x0602680cu); w32(w + CLOSED, 0x06026982u); w32(w + MOVED, 0x06026950u);
        w32(w + COLS, 1);
        nx_redraw_add(4);
        w32(w + WHICH, choice == 7u); w32(w + PICTURE, 0x06047978u + (choice == 7u ? 8u : 0)); w32(w + ROWS, choice == 7u ? 15 : 10);
        nx_spell_look(w);
    }
}

/* 06026040: list of keys. */
void nx_keys_menu(u32 m, u32 choice)
{
    if (choice == 7u) nx_window_enter();
    else if (choice == 4u) nx_submenu_quit(m);
}

/* 060260E8: order of the party: 0 front with back, 2 left, 6 right, 3 by hand. */
void nx_order_menu(u32 m, u32 choice)
{
    static const uint8_t swap[2][2] = { {1, 3}, {0, 2} };
    u32 i, a, b, any = 0;
    for (i = 0; i < 2u; i++) {
        if (choice && choice != (i ? 6u : 2u)) continue;
        a = nx_champion_place(swap[i][0]); b = nx_champion_place(swap[i][1]);
        any = 1;
        if (a) w8(a + 29u, swap[i][1]);
        if (b) w8(b + 29u, swap[i][0]);
    }
    if (choice == 3u) {
        nx_pointer_place(0xd0, 0xa8);
        nx_hand_push();
        nx_hand_empty();
        nx_hand_mode(0x06048118u, 0x060484d0u, 0x060266acu);
    }
    if (choice == 4u) nx_submenu_close(m);
    if (any) nx_redraw_add(0x100000);
}

/* 06026196: the order the cursor would make. */
void nx_order_moved(u32 m, u32 at)
{
    (void)m;
    w16(0x06079884u, at == 0 ? 0u : at == 2u ? 2u : at == 3u ? 3u : at == 6u ? 1u : 0xffffu);
}

/* 060265B0: pick up or put down a champion in the order. */
void nx_order_click(u32 place)
{
    u32 a, b, t;
    if (r32(0x0607fb0cu)) {
        a = nx_pointer_release(); b = nx_champion_place(place);
        if (!b) w8(a + 29u, place);
        else { t = r8u(a + 29u); w8(a + 29u, r8u(b + 29u)); w8(b + 29u, t); }
        nx_redraw_add(0x100000);
        nx_hand_empty();
        return;
    }
    b = nx_champion_place(place);
    if (!b) return;
    w8(HAND + 0x14u, r8u(b + 0x13bu));
    nx_cursor_set(HAND, 2);
    nx_pointer_tip(0, 0);
    nx_paint_box(place * 12u + 0x060484d0u, 15);
    nx_pointer_hold(b);
}

/* 060266AC */
void nx_order_end(void)
{
    nx_hand_empty();
    if (r32(0x0607fb0cu)) { nx_pointer_release(); nx_redraw_add(0x100000); }
}

/* 06026744: a known spell or mixture and its number. */
u32 nx_spell_known(u32 w, u32 n, u32 spell, u32 number)
{
    u32 i, s = r32(0x06079b48u);
    if (!r8u((r32(w + WHICH) ? 0x52u : 0x48u) + PARTY + n)) return 0;
    if (!r32(w + WHICH)) n |= 0x80u;
    for (i = 0; i < 25u; i++, s += 0x1cu) if (r8u(s + 11u) == n) break;
    if (i == 25u) nx_failed();
    w32(spell, s); w32(number, i);
    return 1;
}

/* 0602680C: a line in the list of known spells. */
u32 nx_spell_cell(u32 w, u32 x, u32 y, u32 at)
{
    u32 t = nx_push(24), s = t, line = t + 8u, r;
    s32 cx = r16s(at) / 8, cy = r16s(at + 2u) / 8;
    (void)x;
    nx_fill_at((u32)(r16s(at) + r16s(at + 2u) * 0x200) + 0x25e00000u, y & 1u ? 0x75 : 0x76, r16s(w + CELL_W), r16s(w + CELL_H));
    r = nx_spell_known(w, y, s, t + 4u);
    if (!r) {
        nx_fill(line, 0x80, 12); w8(line + 12u, 0);
        nx_tile_text(cx, cy, line, 0); nx_tile_text(cx, cy + 1, line, 0);
    } else {
        nx_tile_text(cx, cy, r32(s) + 12u, 0);
        nx_copy(line, r32(s), 4); w8(line + 4u, 0);
        nx_tile_text(cx, cy + 1, line, 0);
    }
    nx_pop(24);
    return r;
}

/* 06026950: tell about the spell under the cursor. */
u32 nx_spell_look(u32 w)
{
    u32 t = nx_push(8);
    if (nx_spell_known(w, r32(w + ROW), t, t + 4u)) { w16(HOW, 5); w16(EXAMINED + 6u, r16u(t + 6u)); nx_redraw_add(0x10); }
    nx_pop(8);
    return 1;
}

/* 06026982 */
void nx_spells_close(u32 w) { nx_window_quit(w); nx_redraw_add(0x24); }

/* 06026A1C: a cell of the potions; the first collects them. */
void nx_potion_cell(u32 w, s32 x, s32 y, u32 at)
{
    if (!x && !y) nx_stock_list(r32(w + LIST), r32s(w + COLS) * r32s(w + ROWS) + 1, 2, 1);
    if (r16s((u32)(y * r32s(w + COLS) + x) * 8u + r32(w + LIST)) == 10) nx_copy(0x06079878u, at, 4);
    nx_stock_cell(w, x, y, at);
}

/* 0602730C: danger ends the rest. */
void nx_rest_disturbed(void)
{
    u32 m = r32(MENU);
    if (!r8u(PARTY + 0x31u)) return;
    w8(0x0608098cu, r8u(PARTY + 0x31u));
    nx_redraw_champions(0x40000);
    nx_wake();
    nx_submenu_close(m);
}

/* 06027416, 0602744C: name and description of an item. */
u32 nx_item_name(u32 number) { return (number & 0xffu) == 0xffu ? 0 : nx_text(0, r16s((u32)((s32)number * 0x28) + r32(ITEMS) + 0x18u)); }
u32 nx_item_about(u32 number) { return (number & 0xffu) == 0xffu ? 0 : nx_text(0, r16s((u32)((s32)number * 0x28) + r32(ITEMS) + 0x1au)); }

/* 0602766C: picture of an item on its ground; crossed when it has none. */
void nx_item_tile(u32 to, u32 p)
{
    u32 picture, was, i;
    if (r16s(p) == -1) return;
    nx_copy(to, 0x060799e8u, 0x100);
    picture = nx_push(0x100);
    if (nx_item_picture(p, picture)) {
        was = nx_target(0x0604a61cu);
        nx_blit_clear(to, picture, 16, 16);
        nx_target(was);
    } else for (i = 0; i < 16u; i++) { w8(to + i * 17u, 0); w8(to + i * 15u + 15u, 0); }
    nx_pop(0x100);
}

/* 06027702: draw it at a place. */
void nx_item_tile_at(u32 at, u32 p)
{
    u32 t;
    if (r16s(p) == -1) return;
    t = nx_push(0x100);
    nx_item_tile(t, p);
    nx_blit(nx_pixel(r16s(at), r16s(at + 2u)), t, 16, 16);
    nx_pop(0x100);
}

/* 060896A0: size of the picture of the view. */
void nx_view_scale(u32 x, u32 y)
{
    w32(0x060970ecu, x & 0xffffu); w32(0x060970f0u, y & 0xffffu);
    if (r32s(0x060970e0u) < 2) return;
    w32(0x060970f4u, (u32)fxdiv((s32)0xfc180000u, (s32)(x & 0xffffu) << 16));
    w32(0x060970f8u, (u32)fxdiv((s32)0xfc180000u, (s32)(y & 0xffffu) << 16));
}
