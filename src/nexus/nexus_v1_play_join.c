/* A champion joins from a mirror, gets a new name, and the end of a party
 * (yam/plretc.c, yam/gameover.c). */

#include "nexus_v1_play_internal.h"

enum { ONE = 0x06080960, WHO = 0x06080968, DONE = 0x06080980, PARTY = 0x06080090, REDRAW = 0x060798e0,
       COUNT = 0x06080cc4, TEXT = 0x06080cc8, CODES = 0x06080cce, KEYS = 0x0604ba04, KEY_CODES = 0x0604ba9c,
       PLACE = 0x06048270, BITMAP = 0x25e00000, NAME = 0x2c, CHANGED = 0x54,
       COL = 0, ROW = 4, TOP_COL = 12, TOP_ROW = 16, COLS = 28, ROWS = 32, CELL_W = 36, CELL_H = 38, BOX = 40,
       WHERE = 52, FLAGS = 60, OLD_COL = 72, OLD_ROW = 76, MODE = 88, KEY = 100 };

static u32 key_at(s32 col, s32 row) { return KEYS + (((u32)row * 0x13u) & 0xffu) + (u32)col; }

/* For the mouse: the column of the letter at a place, -1 for a hole. The two
 * words in the last row are two cells wide; F0 and F1 only lead to them. */
s32 nx_name_pick(s32 col, s32 row)
{
    u32 key;
    if (row == 7 && col > 0 && !r8u(key_at(col, row))) col--;
    key = r8u(key_at(col, row));
    return !key || key == 0xf0u || key == 0xf1u ? -1 : col;
}

/* 0603B21C: a cell of the letters is drawn: nothing but its frame. */
void nx_name_cell(u32 w, s32 col, s32 row)
{
    u32 x = (u32)(sx((u32)(col - r16s(w + TOP_COL + 2u))) * r16s(w + CELL_W) + r16s(w + BOX));
    u32 y = (u32)(sx((u32)(row - r16s(w + TOP_ROW + 2u))) * r16s(w + CELL_H) + r16s(w + BOX + 2u));
    nx_frame((u32)sx(x) + (u32)sx(y) * 0x200u + BITMAP, 0x2a, r16s(w + CELL_W), r16s(w + CELL_H));
}

static void name_step(u32 w, u32 field, s32 by)
{
    s32 top = r32s(w + (field == COL ? COLS : ROWS)), v;
    do {
        v = r32s(w + field) + by;
        if (v < 0) v = top - 1; else if (by > 0 && v >= top) v = 0;
        w32(w + field, (u32)v);
    } while (!r8s(key_at(r32s(w + COL), r8s(w + ROW + 3u))));
}

/* 0603B27C: the cursor moves over the letters and skips the holes. */
void nx_name_moved(u32 w)
{
    u32 key;
    if (r32(w + FLAGS) & 8u) return;
    w32(w + COL, r32(w + OLD_COL)); w32(w + ROW, r32(w + OLD_ROW));
    switch (r32(w + KEY)) {
    case 0: name_step(w, ROW, -1); break;
    case 1: name_step(w, COL, 1); break;
    case 2: name_step(w, ROW, 1); break;
    case 3: name_step(w, COL, -1); break;
    default: break;
    }
    key = key_at(r32s(w + COL), r8s(w + ROW + 3u));
    if (r8u(key) == 0xf0u) { w32(w + COL, 0x11); w32(w + ROW, 7); }
    if (r8u(key_at(r32s(w + COL), r8s(w + ROW + 3u))) == 0xf1u) { w32(w + COL, 0xe); w32(w + ROW, 7); }
}

static void name_blank(void)
{ nx_fill_at((u32)(r16s(PLACE) + r32s(COUNT) * 12 + r16s(PLACE + 2u) * 0x200) + BITMAP, 0x2a, 12, 12); }

/* 0603B406: a letter: FC done, FD back, FE and FF change the last one. */
void nx_name_chosen(u32 w)
{
    s32 n = r32s(COUNT);
    u32 key = r8u(KEYS + ((r32(w + ROW) & 0xffffu) * 0x13u & 0xffu) + r32(w + COL)), t;
    u32 code = r16u(KEY_CODES + r32(w + COL) * 2u + (u32)sx(r16u(w + ROW + 2u) * 0x26u));
    if (key == 0xfcu) {
        u32 m = r32(w + WHERE);
        if (!n) return;
        nx_event_mode_set(r32(w + MODE));
        nx_window_draw(w, 1);
        nx_window_close(w);
        w32(m + 0x28u, 2);
        nx_event_mode_set(0);
        nx_join_end(m);
        return;
    }
    if (key == 0xfdu) {
        if (!n) return;
        w32(COUNT, (u32)(n - 1));
        w8(TEXT + (u32)(n - 1), 0);
        name_blank();
        return;
    }
    if (key == 0xfeu) {
        key = r8u(TEXT + (u32)(n - 1)); code = r16u(CODES + (u32)(n - 1) * 2u);
        key = nx_letter_marked(key) & 0xffu;
        if (!key) return;
        code++;
        w32(COUNT, (u32)--n);
        w8(TEXT + (u32)n, key); w16(CODES + (u32)n * 2u, code);
        name_blank();
    } else if (key == 0xffu) {
        key = r8u(TEXT + (u32)(n - 1)); code = r16u(CODES + (u32)(n - 1) * 2u);
        if (key < 0xaau || key > 0xaeu) return;
        key += 0x28u; code += 2u;
        w32(COUNT, (u32)--n);
        w8(TEXT + (u32)n, key); w16(CODES + (u32)n * 2u, code);
        name_blank();
    } else if (n > 4) return;
    code &= 0xffffu;
    t = nx_push(8);
    if (code & 0xff00u) { w8(t + 4u, code >> 8); w8(t + 5u, code); w8(t + 6u, 0); }
    else { w8(t + 4u, code); w8(t + 5u, 0); }
    w16(t, r16u(PLACE) + (u32)n * 12u); w16(t + 2u, r16u(PLACE + 2u));
    nx_draw_text_at(t, t + 4u);
    nx_pop(8);
    w8(TEXT + (u32)n, key); w16(CODES + (u32)n * 2u, code);
    w32(COUNT, (u32)(n + 1));
}

/* 0603B664: no new name after all. */
void nx_name_closed(u32 w)
{
    w32(COUNT, 0); w8(TEXT, 0);
    nx_event_mode_set(r32(w + MODE));
    nx_window_draw(w, 1);
    nx_window_close(w);
    w32(r32(WHO) + CHANGED, 0xffffffffu);
    nx_redraw_champions(0x1000);
    nx_screen_kind(4);
    nx_redraw_add(0x24493);
}

/* 0603B6AC: the cursor; the two keys at the end are wide. */
void nx_name_cursor(u32 w, s32 x, s32 y)
{
    s32 wide = r16s(w + CELL_W);
    if (r32(w + ROW) == 7u && (r32(w + COL) == 0xeu || r32(w + COL) == 0x11u)) wide *= 2;
    nx_frame((u32)(y * 0x200 + x) + BITMAP, 0xffffff83u, wide, r16s(w + CELL_H));
}

/* 0603B730: the end of the page of a mirror: +28 is 0 stays there, 1 joins,
 * 2 joins with a new name and nothing learned. */
void nx_join_end(u32 m)
{
    u32 how = r32(m + 0x28u), c, i, k;
    nx_events_stop();
    nx_menu_close();
    nx_screen_kind(0); nx_event_mode_set(0);
    w32(REDRAW, 0xff5a177fu);
    if (!how) { w32(ONE + 4u, r32(ONE)); w32(REDRAW, r32(REDRAW) | 0x40000u); }
    else {
        u32 n = r16u(PARTY);
        c = nx_champion((s32)n);
        if (how == 2u) {
            nx_fill(c + 0x70u, 0, 0xa0);
            for (i = 0; i < 12u; i++) {
                k = c + 0x5au + (u32)smod(nx_random(), 7) * 3u;
                add8(k + 1u, 1); add8(k, 1);
            }
            nx_fill(c + NAME, 0x80, 5);
            for (i = 0; r8s(TEXT + i); i++) w8(c + NAME + i, r8u(TEXT + i));
            w8(c + NAME + 5u, 0);
        }
        nx_hall_items(n);
        add16(PARTY, 1);
        w32(c + CHANGED, r32(c + CHANGED) | 0x1000u);
        nx_weigh();
    }
    nx_party_limit();
    w32(ONE, 0);
    nx_redraw_champions(0xffebfeffu);
    nx_screen_kind(0); nx_event_mode_set(0);
    nx_events_start();
    if (r32(DONE)) nx_call(r32(DONE), how, 0, 0, 0);
}

/* 0603B8FE: 2 joins, 4 stays, 6 a new name. */
void nx_join_choose(u32 m, s32 what)
{
    u32 t, w;
    if (what == 2) { w32(m + 0x28u, 1); nx_join_end(m); }
    else if (what == 4) nx_join_end(m);
    else if (what == 6) {
        nx_fill(TEXT, 0, 6);
        t = nx_push(4);
        w16(t, 12); w16(t + 2u, 12);
        w = nx_window_open(0x060482a0u, t, 13);
        nx_pop(4);
        w32(w + 0x30u, 1);
        w32(w + 0x6cu, 0x0603b21cu); w32(w + 0x74u, 0x0603b27cu); w32(w + 0x70u, 0x0603b406u);
        w32(w + 0x78u, 0x0603b664u); w32(w + 0x7cu, 0x0603b6acu);
        w32(w + FLAGS, r32(w + FLAGS) | 0x16u);
        w32(w + WHERE, m);
        nx_screen_kind(5);
        w32(REDRAW, 0x20423);
    }
}

/* 0603B9D0: the page of a mirror; done is called with what was chosen. */
void nx_join_open(u32 who, u32 done)
{
    u32 n = r16u(PARTY), p, m;
    w32(COUNT, 0);
    nx_fill(TEXT, 0, 6);
    if (n == 4u) return;
    nx_screen_kind(4);
    nx_pause_end();
    nx_hall_champion(n, who);
    w32(ONE, n + 1u);
    w32(WHO, nx_champion((s32)n));
    w32(ONE + 4u, 0); w32(ONE + 12u, nx_event_mode());
    w32(DONE, done); w32(ONE + 16u, 2);
    p = nx_pack_part(0x504c5244u, 0, 1);
    if (!p) nx_failed();
    p += (u32)(r8s(r32(WHO) + 0x32u) * 0x40);
    nx_copy(ONE + 20u, p + 0x34u, 12);
    nx_redraw_add(0x4000);
    m = nx_menu_open(0x0604b800u, 0, 0x0603b8feu, 13);
    w32(m + 0x60u, 0x0603b730u); w32(m + 0x24u, 0x0604bbccu);
    nx_screen_kind(4);
    nx_redraw_add(0x493);
}

/* ---- game over ---- */

/* 060316E4 */
void nx_over_sprite(u32 texture, u32 at) { nx_cmd_sprite(1, 0, 0xa0, 0x5000, texture, at, 0xffff); }

/* 0603170C: the pictures. */
void nx_over_load(void)
{
    enum { DGT2 = 0x44475432 };
    u32 i, p;
    nx_pack_load(0x06047684u, 3, 1);
    for (i = 0; i < 5u; i++) {
        p = nx_pack_part(DGT2, i + 1u, 3);
        if (r16u(p + 2u) & 7u) nx_failed();
        nx_texture_load(0x330u + i, 0xa0, 0x6000, (u32)r16s(p + 2u), (u32)r16s(p + 4u), p + 0x206u);
    }
    p = nx_pack_part(DGT2, 0, 3);
    nx_layer_colours(0, p + 6u, 0, 0x100);
    nx_blit(nx_pixel(0, 0), p + 0x206u, r16s(p + 2u), r16s(p + 4u));
}

/* 06031930 */
void nx_over_end(void)
{
    u32 i;
    for (i = 0x330; i <= 0x334u; i++) nx_texture_free(i);
    nx_pack_free(3);
    nx_screen_clear(); nx_frames_flush(); nx_mix(0x100, 0); nx_view_tint(0, 0, 0);
}

/* 06031C84: what is pressed while a kept game is chosen after the end. */
void nx_over_events(void)
{
    u32 e = nx_push(12), a, b;
    while (nx_event_next(e)) {
        a = r32(e + 4u); b = r32(e + 8u);
        switch (r32(e)) {
        case NX_EVENT_PICK: nx_menu_pick((s32)a, (s32)b); break;
        case 0x26: break;
        case 0x27: nx_menu_key(a); break;
        case 0x28: nx_window_key(a, b); break;
        case 0x31: nx_message_end(); break;
        case 0x34: nx_event_send(0x27, ((0x9000u - (u32)nx_atan2((s32)(a << 16), (s32)(b << 16))) & 0xffffu) >> 13, 0); break;
        case 0x38:
            if (a) nx_games_load(b >> 16, b & 0xffffu); else nx_games_save(b >> 16, b & 0xffffu);
            break;
        case 0x39: if (r32(0x060797a4u)) nx_call(r32(0x060797a4u), 0, 0, 0, 0); break;
        default: break;
        }
    }
    nx_pop(12);
}

/* 06031DD6: choose a kept game after the end. Returns 2 for a kept game, 8
 * for the title. */
u32 nx_over_games(void)
{
    enum { NEXT = 0x06064634, STEP = 0x0607987c };
    u32 done = 0;
    nx_panel_reset(); nx_games_show(); nx_events_start();
    while (!done) {
        nx_frame_begin(1);
        nx_cmd_system_clip(1, 0x0604b63cu);
        nx_over_events();
        nx_panel_draw(1);
        if (r32(STEP) == 3u) done = !r16s(0x06080af6u);
        else if (r32(STEP) == 2u || r32(NEXT) == 2u) { nx_flash(2, 1); w32(STEP, 3); }
        nx_frame_end();
        w32(0x060797a0u, 1);
        nx_frame_wait();
    }
    nx_events_stop(); nx_screen_clear(); nx_frames_flush(); nx_view_tint(0, 0, 0); nx_panel_reset();
    w32(0x06049b58u, 0); w32(0x06079888u, 0);
    if (r32(NEXT) == 2u) return 2;
    w32(NEXT, 8);
    return 8;
}

/* 060319A0: the party is dead. Returns what comes next: 8 back to the title,
 * 2 a kept game. */
u32 nx_game_over(void)
{
    s32 state = 0, count = 0, light = 0x1f;
    u32 pressed, other = 0, answer = 2, games = r32(0x06079530u) || r32(0x06079570u);
    nx_hand_empty(); nx_cycle_colours(0); nx_frame_wait();
    nx_layer_off_now(0);
    nx_target_screen(); nx_over_load();
    nx_view_tint(-0xff, -0xff, -0xff); nx_mix(0x100, 0x1f);
    nx_layer_on_now(0);
    nx_event_mode_set(6);
    nx_flash(1, 1);
    w32(0x0604b98cu, 0); w32(0x060797a8u, 1);
    for (;;) {
        pressed = r16u(0x0604b992u) & 0xf00u;
        count++;
        if (state == 0) { if (count > 0x3c) { count = 0; state = 1; } }
        else if (state == 1) {
            if (count > 6) { nx_mix(0x100, (u32)light--); count = 0; if (light < 0) state = 2; }
        } else if (state == 2) {
            if (count > 0x258) state = 4;
            if (pressed) { if (games) { count = 0; state = 3; } else state = 4; }
        } else if (state == 3) {                     /* another try or the title */
            if (count > 0x258) { answer = 2; state = 4; }
            if (pressed) { state = 4; answer = other + 1u; }
            if (r16u(0x0604b992u) & 0x3000u) { other ^= 1u; count = 0; }
        }
        else if (state == 4) { nx_flash(2, 2); state = 5; }
        else if (!r16s(0x06080af6u)) state = 6;
        if (state < 2 && pressed) { nx_flash(0, 0); nx_mix(0x100, 0); count = 0; state = 2; }
        nx_frame_begin(1);
        nx_cmd_system_clip(1, 0x0604b960u); nx_cmd_user_clip(1, 0x0604b95cu); nx_cmd_origin(1, 0x0604b95cu);
        nx_over_sprite(0x330, 0x0604b620u);
        if (state > 2 && games) {
            nx_over_sprite(other ? 0x332u : 0x331u, 0x0604b630u);
            nx_over_sprite(other ? 0x333u : 0x334u, 0x0604b634u);
        }
        nx_frame_end();
        nx_frame_wait();
        if (state > 5) break;
    }
    nx_over_end();
    w32(0x060797a8u, 0);
    if (answer != 2u) return nx_over_games();
    w32(0x06064634u, 8);
    return 8;
}
