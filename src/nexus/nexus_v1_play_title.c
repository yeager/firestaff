/* The title: the level walked through behind the logo, the menu and the
 * options (yam/title.c). */

#include "nexus_v1_play_internal.h"

enum { STATE = 0x06082d18, CHOICE = 0x06082d0c, CHOSEN = 0x06082d14, TIME = 0x06082d24, STEP = 0x06082d28,
       OPTION = 0x06082d2c, OPTIONS = 0x06082cfc, TEXTURES = 0x06082d22, SPARK = 0x06082d10, SPARK_TIME = 0x06082d12,
       ZOOM = 0x06082d38, MUSIC_DONE = 0x06082d54, MUSIC_TIME = 0x06082d58, WAIT = 0x06082d64, MAP = 0x06082d2e,
       ZOOMING = 0x06082d30, HAS_GAME = 0x06082d34, FADING = 0x06080af6, NEXT = 0x06064634, PLACE_AT = 0x06064564,
       PRESSED = 0x0604b990, DGT2 = 0x44475432, CNFD = 0x434e4644, TITL = 0x5449544c, MAPD = 0x4d415044,
       SLOT = 0x330, SHOWN = 0x06079e10,
       /* states */
       BEGIN = 0, WALK = 1, MAPS = 2, LOGO = 3, MENU = 4, GAMES = 5, GAMES_OPEN = 6, GAMES_CLOSE = 7,
       NEW_GAME = 8, OPTIONS_OPEN = 9, OPTIONS_FADE = 10, OPTIONS_CLOSE = 11, PRESS_START = 12 };

/* 0603F5E8 */
s32 nx_title_state(void) { return r32s(STATE); }

/* 0603F5EE: one of the maps that flash by. */
void nx_title_map(s32 n)
{
    u32 p = r32((u32)n * 4u + r32(0x06082d08u));
    nx_copy(0x25e5c000u, p + 4u, r16u(p) * r16u(p + 2u) * 4u);
}

static void picture(u32 p, s32 x, s32 y) { nx_blit(nx_pixel(x, y), p + 0x206u, r16s(p + 2u), r16s(p + 4u)); }

/* 0603F644: the picture behind it all. */
void nx_title_picture(void)
{
    u32 p = nx_pack_part(TITL, 0, 4);
    nx_layer_colours(0, p + 6u, 0, 0x100);
    picture(p, 8, 8);
}

/* 0603F690: ask the level program for a run from one point to another. */
void nx_title_scene(u32 from, u32 to)
{
    enum { R = 0x06082d3c };
    w32(R, from); w32(R + 4u, to); w32(R + 8u, NX_NONE); w32(R + 12u, NX_NONE); w32(R + 16u, 0); w32(R + 20u, 0);
    nx_level_service(0x15, R);
}

/* 0603F6B2: a picture as a texture; returns its colours. */
u32 nx_title_texture(u32 name, u32 n, u32 slot, u32 colours)
{
    u32 p = nx_pack_part(name, n, 4);
    if (r16u(p) != 0x7070u || (r16u(p + 2u) & 7u)) nx_failed();
    nx_texture_load(slot, 0x80, colours * 0x10u + 0x5200u, (u32)r16s(p + 2u), (u32)r16s(p + 4u), p + 0x26u);
    add16(TEXTURES, 1);
    return p + 6u;
}

/* 0603F784: load the title. */
void nx_title_start(void)
{
    u32 at = r32(0x06075900u), i, slot = SLOT, p, size;
    w32(MUSIC_DONE, 0); w32(MUSIC_TIME, 0);
    w32(SHOWN, 1); w32(0x060494d4u, 1); w32(0x0604be1cu, 0); w32(0x0604be24u, 0); w16(TEXTURES, 0);
    nx_layer_tiles(0);
    w32(0x060797a8u, 1);
    nx_screen_clear(); nx_frames_flush(); nx_cycle_colours(0);
    for (i = 0; i < 3u; i++) nx_layer_off_now((s32)i);
    w32(HAS_GAME, r32(0x06079530u) || r32(0x06079570u));
    size = nx_file_size(0x06048e6cu);
    if (r32s(nx_file_load(0x06048e6cu, at)) < 0) nx_failed();
    nx_copy(0x25e24000u, at, size);
    nx_pack_load(0x06048e78u, 4, 1);
    for (i = 0; i < 22u; i++)
        nx_colours_set(0x100, (i + 1u) * 0x10u + 0x200u, 0x10, nx_title_texture(DGT2, i, slot++, i + 1u));
    for (i = 0; i < 33u; i++) {
        u32 colours = i == 32u ? 25u : 23u + (i & 1u);
        p = nx_title_texture(CNFD, i, slot++, colours);
        if (i == 2u || i == 3u || i == 32u) nx_colours_set(0x100, colours * 0x10u + 0x200u, 0x10, p);
    }
    p = nx_pack_part(MAPD, 0, 4);
    w32(0x06082d04u, p);
    w32(0x06082d08u, r32(p + 8u) + p);
    for (at = r32(0x06082d08u); r32(at); at += 4u) w32(at, (r32(0x06082d08u) & ~3u) + r32(at));
    nx_colours_set(8, 0x200, 0x10, r32(p + 0x10u) + p);
    for (i = 0; i < 3u; i++) nx_layer_off_now((s32)i);
}

/* 0603FA84: put the title away. */
void nx_title_end(void)
{
    enum { SPRITES = 0x06096164 };
    s32 i;
    w32(0x060797a8u, 0);
    for (i = SLOT; i < r16s(TEXTURES) + SLOT; i++) nx_texture_free((u32)i);
    nx_pack_free(4);
    nx_screen_clear(); nx_frames_flush();
    nx_mix(0x100, 0); nx_view_tint(0, 0, 0); nx_mix(0x104, 0);
    w8(0x060961a4u, r8u(0x060961a4u) | 0x80u);
    w16(SPRITES + 12u, (r16u(SPRITES + 12u) & ~0x103u) | 0x102u);
    w16(SPRITES + 14u, (r16u(SPRITES + 14u) & ~0xfu) | 4u);
    w32(0x060494d4u, 1);
    nx_layer_tiles(1);
    w16(0x060800f2u, r8u(OPTIONS + 2u) ? 1u : 0u);
    for (i = 0; i < 3; i++) nx_layer_on_now(i);
}

/* 0603FB68 */
void nx_title_sprite(s32 texture, u32 flip, u32 at) { nx_cmd_sprite(0x180, flip, 0x80, 0xffff, (u32)texture, at, 0xffff); }

/* 0603FBF0: the menu or the options. */
void nx_title_draw(s32 ticks)
{
    s32 i, spark;
    if (!r16u(0x06082d20u)) return;
    if (r32(STATE) == PRESS_START) {
        if (add32(0x06082d5cu, 1) & 8u) nx_title_sprite(0x345, 0, 0x0604bceeu);
        return;
    }
    w16(SPARK_TIME, r16u(SPARK_TIME) - (u32)ticks);
    if (r16s(SPARK_TIME) < 1) {
        add16(SPARK_TIME, 5);
        if (sx(add16(SPARK, 1)) == 15) w16(SPARK, 0);
    }
    spark = r16s(SPARK) + 0x336;
    if (r32(STATE) == OPTIONS_OPEN) {
        nx_title_sprite(0x366, 0, 0x0604bceau);
        for (i = 0; i < 5; i++) {
            u32 at = 0x0604bc86u + (u32)i * 0x14u;
            s32 t = 0x346 + i * 6;
            if (i == 4) nx_title_sprite(t + 1, 0, at + 8u);
            else {
                u32 on = r8u(OPTIONS + (u32)i) ^ (i == 1);
                nx_title_sprite(t + 1, 0, at + 8u);
                nx_title_sprite(t + (on ? 3 : 2), 0, at + 12u);
                nx_title_sprite(t + (on ? 4 : 5), 0, at + 16u);
            }
            if (i == r16s(OPTION)) { nx_title_sprite(spark, 0, at); nx_title_sprite(spark, 0x10, at + 4u); }
        }
        return;
    }
    for (i = 0; i < 3; i++) {
        u32 at = 0x0604bc50u + (u32)i * 18u;
        if (i == r32s(CHOICE)) { nx_title_sprite(spark, 0, at + 10u); nx_title_sprite(spark, 0x10, at + 14u); }
        nx_title_sprite(r16s(at) + (i == r32s(CHOICE)), 0, at + 2u);
    }
}

static void title_click(void) { nx_play_sound(14, NX_NONE, NX_NONE, 0x7f); }

/* 06040028: 0 choose, 1 up, 2 down in the menu. */
void nx_title_key(s32 key)
{
    title_click();
    w32(TIME, 0); w32(CHOSEN, 0);
    if (key == 0) { if (r32(CHOICE) != 1u || r32(HAS_GAME)) w32(CHOSEN, 1); }
    else if (key == 1) { if ((s32)add32(CHOICE, NX_NONE) < 0) w32(CHOICE, 2); }
    else if (key == 2) { if ((s32)add32(CHOICE, 1) > 2) w32(CHOICE, 0); }
}

/* 0604009A: 0 change, 1 up, 2 down, 3 and 4 left and right, 5 leave. */
void nx_options_key(s32 key)
{
    s32 row = r16s(OPTION);
    title_click();
    w32(CHOSEN, 0);
    switch (key) {
    case 0: w32(CHOSEN, 1); break;
    case 1: w16(OPTION, row < 1 ? 4u : (u32)(row - 1)); break;
    case 2: w16(OPTION, row > 3 ? 0u : (u32)(row + 1)); break;
    case 3: w8(OPTIONS + (u32)row, row != 1); break;
    case 4: w8(OPTIONS + (u32)row, row == 1); break;
    case 5: w16(OPTION, 4); w32(CHOSEN, 1); break;
    default: break;
    }
}

static void music_stop(void)
{
    if (r32(MUSIC_DONE)) return;
    if (nx_track_playing()) nx_track_stop();
    w32(MUSIC_DONE, 1);
}

static void title_begin(void)
{
    w16(ZOOMING, 0); w32(STEP, 0); w32(TIME, 0); w32(0x0606460cu, 0); w16(0x06082d20u, 1);
    nx_events_stop();
    nx_screen_clear(); nx_title_picture();
    w32(0x06049b58u, 0);
    nx_title_scene(0x20, 0x27);
    nx_flash(1, 2);
    nx_layer_on(0); nx_layer_on(1);
    w32(STATE, WALK); w32(CHOICE, 0); w16(SPARK, 0); w16(SPARK_TIME, 1); w32(0x06082d60u, 0x1a00);
    w32(ZOOM, 0x18200);
    nx_layer_zoom(0, 0x18200, 0x18200);
    nx_mix(0x104, 0x1f);
    w32(CHOSEN, 0);
}

static void title_logo(void)
{
    u32 at, p;
    if (r16s(FADING)) return;
    w32(STATE, PRESS_START);
    for (at = 0x0604bc30u; r16s(at); at += 8u) {
        p = nx_pack_part(TITL, (u32)r16s(at), 4);
        picture(p, r16s(at + 2u), r16s(at + 4u));
    }
    nx_title_scene(0x20, 0x1f);
    nx_sprites_on(); nx_layer_on(0); nx_layer_off(1);
    nx_layer_zoom(0, 0x10000, 0x10000); nx_layer_scroll(0, 0, 0);
    nx_layer_wipe(1);
    w32(TIME, 0);
    nx_mix(0x104, 0);
    nx_later_forget((u32)-0x7b);
    nx_flash(3, 4);
}

static void title_walk(s32 ticks)
{
    s32 row, zoom;
    if ((r16u(PRESSED) & 0x800u) && r32s(STATE) < LOGO) {
        w32(STATE, LOGO);
        nx_flash(4, 8);
        music_stop();
        return;
    }
    nx_body_request(r32(PLACE_AT + 4u), 0x100, 0xc000, (u32)ticks);
    row = r16s(r32(PLACE_AT) + 2u);
    if (row <= 0x24) {
        if (!r16s(ZOOMING)) { nx_later(0x85, 0x180104, 0x1f, 0x18); w16(ZOOMING, 1); }
        zoom = r32s(ZOOM);
        nx_layer_zoom(0, zoom, zoom);
        nx_layer_scroll(0, fxdiv(zoom * 160 - 0xa00000, zoom), fxdiv(zoom * 60 - 0x3c0000, zoom));
        zoom -= ticks * 0x30;
        w32(ZOOM, (u32)(zoom < 0x10000 ? 0x10000 : zoom));
    }
    if (r16s(r32(PLACE_AT) + 2u) <= 0x20 && r32(STATE) == WALK) {
        w32(STATE, MAPS); w16(MAP, 0xffff); w32(WAIT, 0); w32(STEP, 0);
    }
    if (r32(STATE) != MAPS) return;
    w32(WAIT, r32(WAIT) - (u32)ticks);
    if (r32s(WAIT) > 0) return;
    if (r32(STEP) & 1u) {
        w32(WAIT, 30);
        if (r16s(MAP) == 4) { nx_flash(4, 8); w32(STATE, LOGO); return; }
        nx_sprites_on(); nx_layer_on(0); nx_layer_off(1);
    } else {
        nx_flash(3, 0x20);
        nx_sprites_off(); nx_layer_off(0); nx_layer_on(1);
        nx_title_map(sx(add16(MAP, 1)));
        w32(WAIT, 10);
    }
    w32(STEP, r32(STEP) ^ 1u);
}

/* Not in the original, which has no pointer here: the menu or the options are
 * open for a click. */
u32 nx_title_picks(void)
{
    s32 state = r32s(STATE);
    return r32(SHOWN) && r16u(0x06082d20u) && nx_events_running() && (state == MENU || state == OPTIONS_OPEN);
}

/* A click at x, y: the row there, chosen as the keys do. The places are those
 * the rows are drawn at. */
void nx_title_pick(s32 x, s32 y)
{
    s32 i;
    if (!nx_title_picks()) return;
    if (r32(STATE) == MENU) {
        for (i = 0; i < 3; i++) {
            u32 at = 0x0604bc50u + (u32)i * 18u;
            s32 top = r16s(at + 4u) - 2;
            if (y < top || y >= top + 12 || x < r16s(at + 10u) || x >= r16s(at + 14u) + 16) continue;
            w32(CHOICE, (u32)i);
            nx_title_key(0);
        }
        return;
    }
    for (i = 0; i < 5; i++) {
        s32 top = r16s(0x0604bc86u + (u32)i * 0x14u + 2u) - 2;
        if (y < top || y >= top + 20) continue;
        w16(OPTION, (u32)i);
        nx_options_key(0);
    }
}

static void title_menu(s32 ticks)
{
    if ((s32)add32(TIME, (u32)ticks) > 0x708) { w32(NEXT, 8); return; }
    if (!r32(CHOSEN)) return;
    if (!r32(CHOICE)) {
        w32(STATE, NEW_GAME); w16(0x06082d1cu, 0); w16(0x06082d1eu, 0);
        nx_later(0x86, 0x40104, 0, 4);
        nx_level_event(1, 0);
        nx_events_stop();
    }
    if (r32(CHOICE) == 1u) { w32(STATE, GAMES); nx_flash(2, 4); nx_events_stop(); }
    if (r32(CHOICE) != 2u) return;
    nx_later_forget((u32)-0x7d);
    nx_later(0x83, 4, 0, 2);
    nx_later(0x86, 0x10104, 0, 1);
    nx_events_stop();
    w32(STEP, 0); w32(STATE, OPTIONS_FADE);
}

static void title_options(void)
{
    if (nx_later_any((u32)-0x7b)) return;
    if (!r32(STEP)) { w32(STEP, 1); nx_events_start(); return; }
    if (!nx_events_running()) {
        if (nx_later_any((u32)-0x7a)) return;
        w32(STEP, 3); w32(STATE, OPTIONS_CLOSE);
        return;
    }
    if (!r32(CHOSEN)) return;
    if (r16s(OPTION) == 4) { nx_later(0x86, 0x10104, 0, 1); nx_events_stop(); }
    else { u32 a = OPTIONS + (u32)r16s(OPTION); w8(a, r8u(a) ^ 1u); }
    w32(CHOSEN, 0);
}

/* 06040150: a frame of the title. */
void nx_title_run(s32 ticks)
{
    s32 state;
    if ((s32)add32(MUSIC_TIME, (u32)ticks) >= 0x528) music_stop();
    state = r32s(STATE);
    if (state == GAMES_CLOSE) {
        if (r16s(FADING)) return;
        w32(0x0606460cu, 0); w32(STATE, BEGIN);
        nx_title_scene(0x20, 0x27);
        return;
    }
    if (state == GAMES_OPEN) {
        if ((r32s(0x0607987cu) < 2 && r32(NEXT) != 2u) || r16s(FADING) || r32s(0x0607987cu) < 2) return;
        nx_events_stop(); nx_cycle_colours(0);
        w32(STATE, GAMES_CLOSE); w32(0x06049b58u, 0);
        w32(0x06079888u, 0);                         /* the original forgets this, and START is dead on the title */
        nx_flash(2, 8);
        return;
    }
    nx_cmd_user_clip(0x180, 0x0604b95cu); nx_cmd_origin(0x180, 0x0604b95cu);
    if (state >= MENU) nx_title_draw(ticks);
    switch (state) {
    case BEGIN: title_begin(); break;
    case WALK: case MAPS: title_walk(ticks); break;
    case LOGO: title_logo(); break;
    case MENU: title_menu(ticks); break;
    case GAMES:
        if (r16s(FADING)) break;
        nx_panel_reset();
        nx_games_show();
        w32(STATE, GAMES_OPEN);
        nx_events_start();
        nx_sprites_on(); nx_layer_on(0); nx_layer_on(1); nx_layer_on(2);
        nx_flash(1, 4);
        nx_redraw_set(0x00a304a7);
        break;
    case OPTIONS_FADE:
        if (nx_later_any((u32)-0x7a)) break;
        w16(OPTION, 0);
        nx_priority(4, 0);
        w32(STATE, OPTIONS_OPEN);
        nx_later(0x85, 0x10104, 0x1f, 1);
        w32(CHOSEN, 0);
        nx_event_mode_set(0x13);
        w32(STEP, 0);
        break;
    case OPTIONS_OPEN: title_options(); break;
    case OPTIONS_CLOSE:
        if (r32(STEP)) {
            if (add32(STEP, NX_NONE)) break;
            nx_priority(4, 4);
            nx_later(0x85, 0x10104, 0x1f, 1);
            nx_later(0x83, 7, 2, 2);
            break;
        }
        if (nx_later_any((u32)-0x7b)) break;
        w32(STATE, MENU); w32(TIME, 0);
        nx_event_mode_set(0x12);
        nx_events_start();
        break;
    case PRESS_START:
        if ((s32)add32(TIME, (u32)ticks) > 0x708) { w32(NEXT, 8); break; }
        if (!(r16u(PRESSED) & 0x800u)) break;
        w32(STATE, MENU);
        music_stop();
        nx_event_mode_set(0x12);
        nx_events_start();
        break;
    default: break;
    }
}
