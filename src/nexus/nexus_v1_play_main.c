/* The game as a whole: start, one frame, levels (iwa/main.c, yam/gmc.c). */

#include "nexus_v1_play_internal.h"
#include "nexus_v1_play_platform.h"

enum { NEXT = 0x06064634, CLOCK = 0x0604b984, LAST = 0x0606456c, PLACE = 0x06064544, PLACE_AT = 0x06064564,
       BODY = 0x06064568, EYE = 0x0606455c, SCENE = 0x06064560, HAND = 0x060645c8, TOUCHED = 0x06064608, POINTER = 0x0604be28,
       TICKS = 0x0604be20, CAMERA = 0x0604be38, PAUSE = 0x06049b58, PAUSED = 0x06049b54, MUSIC_HELD = 0x06049b5c,
       TITLE = 0x06079e10, BUSY = 0x0607985c, REDRAW = 0x060798e0, PARTY = 0x06080090, STILL = 0x060800d4,
       LIGHT = 0x06049b10, FLASH_ON = 0x060644c0, FLASH = 0x060644c8 };

/* 0602E4A0: before a level is loaded. */
void nx_level_before(u32 why)
{
    u32 p;
    w16(0x0607988cu, 0xffff);
    nx_target_screen(); nx_panel_wipe();
    p = nx_pack_part(0x44475432u, 0, 1);             /* the picture shown while loading */
    nx_blit_bytes(nx_pixel(0xba, 0xbc), p + 0x206u, r16s(p + 2u), r16s(p + 4u));
    w32(0x06079e48u, 0); w32(TITLE, 0);
    nx_debug_layer();
    nx_sparks_clear();
    if (!why) { w32(0x06049b50u, 0); w32(PAUSED, 0); nx_hand_empty(); }
    nx_model_store_clear(); nx_creatures_clear();
}

/* 060332C6: no models. */
void nx_model_store_clear(void)
{
    nx_fill(0x0607a304u, 0, 0x280); w32(0x0607a300u, 0); w32(0x0607a2fcu, 0x318);
    nx_fill(0x0607a584u, 0, 0x4d80); w32(0x0607fb08u, 0); w32(0x0607fb04u, 0);
}

/* 060332F8: give back the models of the level. */
void nx_models_free(void)
{
    u32 i, m;
    for (i = 0, m = 0x0607a304u; (s32)i < r32s(0x0607a300u); i++, m += 0x28u) {
        if (r32(m + 8u)) { nx_high_give(r32(m + 8u)); nx_high_give(r32(m + 0x14u)); }
        nx_fill(m, 0, 0x28);
    }
    for (i = 0x318; (s32)i < r32s(0x0607a2fcu); i++) nx_texture_free(i);
    nx_model_store_clear();
}

/* 0602E598: a level is ready. */
void nx_level_ready(u32 why)
{
    u32 n = r8u(0x06064570u);
    if (!n) {
        nx_party_init(0);
        w32(TITLE, 1);
        nx_title_start();
        nx_events_stop();
        nx_light_from_items();
        return;
    }
    if (!why && n < 2u) nx_party_init(0);
    nx_map_load(n);
    w32(0x06079e14u, 1);
    nx_events_init(); nx_stock_view_back();
    nx_redraw_champions(0xffebeeffu);
    nx_panel_wipe();
    nx_light_from_items();
    nx_events_start();
}

static void empty_frame(void) { nx_frame_begin(1); nx_frame_end(); nx_frame_wait(); }

/* 06010EF6: close what the player has open. */
void nx_views_close(void)
{
    nx_stock_close(); nx_letters_close();
    w8(r32(BODY) + 3u, r8u(r32(BODY) + 3u) & 0x7fu);
}

/* 0602E60C: after a level. */
void nx_level_after(u32 why)
{
    nx_views_close();
    w32(0x06079e14u, 0);
    nx_events_stop();
    empty_frame(); empty_frame();
    nx_panel_wipe();
    if (r32(TITLE)) { w32(TITLE, 0); nx_title_end(); nx_panel_reset(); }
    w8(0x06079e4cu, why == 7u);
    if (why == 2u) nx_panel_reset();
    nx_panel_reset();
    nx_debug_layer();
    w32(PAUSED, 1);
    nx_creatures_end(); nx_poses_free(); nx_models_free(); nx_map_free();
}

/* 0602E492: leave for a kept game. */
void nx_go_kept(void) { w32(NEXT, 2); w32(PAUSE, 0); }

/* 060110AC: a level begins: 0 the first, 1 the next, 2 and 3 a kept game. */
void nx_level_start(u32 why)
{
    u32 kept = 0;
    w32(FLASH_ON, 0); w32(0x060644d0u, 0);
    nx_level_before(why);
    if (!why) {
        w16(PLACE, 0); w16(PLACE + 2u, 0x8000);
        w16(PLACE + 4u, 0x20); w16(PLACE + 6u, 0x27); w8(PLACE + 8u, 0);
        nx_fill(PLACE + 12u, 0, 8);
        w8(0x06082cfcu, 1);
        w8(0x06082cfdu, !(r32(0x06080ad8u) & 0x200u));
        w8(0x06082cfeu, 1); w8(0x06082cffu, 1); w8(0x06082d00u, 0); w8(0x06082d01u, 0);
        w32(0x06049b48u, 0);
    } else if (why == 2u || why == 3u) {
        nx_cursor_set(HAND, why == 2u ? 0 : r8s(HAND + 0x13u));
        nx_game_unpack(0x00204000u);
        kept = 1;
    }
    w32(0x06079224u, r16u(PLACE) != 0);
    nx_level_enter(PLACE, kept);
    nx_level_ready(why);
    if (!r32(0x060494d4u)) nx_events_stop();
    nx_build_scene(r16s(r32(PLACE_AT)), r16s(r32(PLACE_AT) + 2u), 5);
    nx_light_set(1, 0x0604be30u);
    nx_camera_set(1, r32(EYE), r32(EYE) + 12u, 0, 0);
    nx_fill(LIGHT + 12u, 0, 12); nx_fill(LIGHT + 4u, 0, 6);
    w32(PAUSE, 0); w32(PAUSED, 0);
}

/* 06011200: a level ends. */
void nx_level_end(u32 why)
{
    if (nx_track_playing() || r32(MUSIC_HELD) == 1u) { nx_track_stop(); w32(MUSIC_HELD, 0); }
    nx_sound_stop(1);
    nx_level_after(why);
    nx_level_keep();
    nx_level_unload();
    w8(0x06079e4cu, 0);
}

/* 060100AC: the party wants to move, more slowly after a spell. */
u32 nx_party_wants(u32 what, s32 speed)
{
    if (!r32(0x0604be1cu) && (what & 0x700u) == 0x100u) {
        s32 slow = r8s(0x060800a1u);
        if (slow & 4) return 0x100;
        speed = sdiv(speed, slow + 1);
    }
    return nx_body_request(r32(BODY), what, (u32)speed, r32(TICKS));
}

/* 06010074: turning gets faster while the key is held. */
static s32 turn_speed(u32 a, s32 more)
{
    s32 v = fxmul(r32s(a), r32s(a)) >> 16;
    if (v > 0x120) return 0x120;
    w32(a, r32(a) + (u32)more);
    return v;
}

static void pointer_moved(s32 dir)                   /* the pointer is measured from the middle */
{
    w32(HAND, r32(HAND) + (u32)(dir * 0xa00000));
    w32(HAND + 4u, r32(HAND + 4u) + (u32)(dir * 0x700000));
}

static void click(void)
{
    pointer_moved(-1);
    if (nx_click_view(HAND)) w32(TOUCHED, 1);
    pointer_moved(1);
}

static void look(u32 on) { u32 b = r32(BODY) + 3u; w8(b, on ? r8u(b) | 0x80u : r8u(b) & 0x7fu); }

/* One event of 060100FA. Returns a request to move, or 0. */
static u32 event(u32 type, u32 a, u32 b, s32 *speed, u32 *turned, u32 *leave)
{
    u32 body = r32(BODY), held = r32(STILL), t;
    s32 i;
    switch (type) {
    case 2:
        if (a == 0) {
            for (i = 0; i < 3; i++) if (r32(0x060644d4u)) nx_layer_off_now(i); else { if (!i) nx_debug_layer(); nx_layer_on_now(i); }
            w32(0x060644d4u, r32(0x060644d4u) ^ 1u);
        }
        break;
    case 3: case 4:
        if (held) break;
        if (r32(0x060644e0u) || a) *speed = 0x20000;
        if (b == 1u) nx_event_send(8, 0, 0);
        else if (b == 2u) nx_event_send(7, 0, 0);
        else if (b == 3u || b == 4u) {
            nx_party_wants(0x100, *speed);
            w16(body + 0x12u, (b == 3u ? 0u - 1u : 1u) * (type == 3u ? 0x2000u : 0x6000u));
            break;
        }
        return type == 3u ? 0x100 : 0x102;
    case 5: case 6:
        if (held) break;
        if (r32(0x060644e0u) || a) *speed = 0x20000;
        return type == 5u ? 0x103 : 0x101;
    case 7: case 8: if (!held) return (type == 7u ? 0x200u : 0x201u) + (a ? 2u : 0u); break;
    case 9: w32(0x060644e4u, 0); return a ? 0x301 : 0x300;
    case 0xc: nx_stock_open(nx_hand_store()); break;
    case 0xd: w16(0x06079886u, 1); if (a) nx_hand_mode_end(); nx_stock_close(); break;
    case 0xe: nx_stock_page(); break;
    case 0x11:
        if (a) { w32(0x060644e4u, 1); break; }
        w32(0x060644e4u, 0);
        nx_letters_close();
        nx_pointer_place(0xa0, 0x70);
        w32(POINTER, 2); w32(TOUCHED, 1);
        look(1);
        nx_hand_mode(0, 0x06048428u, 0);
        break;
    case 0x12: click(); break;
    case 0x13: nx_hand_mode_end(); w32(POINTER, 1); look(0); if (a) nx_event_send(0x15, 0, 0); break;
    case 0x14:
        if (!nx_pointer_in_view()) break;
        t = nx_push(8);
        if (nx_pointer_next(HAND, t, t + 4u)) nx_pointer_place(r32(t), r32(t + 4u));
        nx_pop(8);
        break;
    case 0x15:
        if (!r16u(PARTY)) break;
        if (r32(0x06079ae8u)) { nx_letters_close(); look(0); } else { nx_letters_open(); look(1); }
        break;
    case 0x1d: if (r16u(0x060800f2u) & 2u) nx_combo_best(); else nx_combo_strike(a); break;
    case 0x1e:
        if (nx_pointer_is_on() && nx_event_mode() == 7u && !r8s(HAND + 0x13u)) click();
        nx_hand_store();
        break;
    case 0x20: nx_cast(r32(PARTY + 12u)); break;      /* the one who leads, 06010822 */
    case 0x21:
        if (a == 0x10u) { if (!r32(BUSY)) { nx_letters_close(); nx_event_send(0x11, 0, 0); } }
        else if (a == 7u) { nx_play_sound(14, NX_NONE, NX_NONE, 0x7f); nx_letters_key(7); }
        else if (a == 6u || a == 9u) nx_letters_key((s32)a);
        break;
    case 0x23: nx_leader_next(a); break;
    case 0x27: nx_menu_key((s32)a); break;
    case 0x28: nx_window_key(a, b); break;
    case NX_EVENT_PICK: if (nx_title_picks()) nx_title_pick((s32)a, (s32)b); else nx_menu_pick((s32)a, (s32)b); break;
    case 0x29: nx_order_click(a); break;
    case 0x2a: nx_hand_mode_end(); break;
    case 0x2c: if (nx_slot_exchange(r32(PARTY + 12u), a)) nx_play_sound(15, NX_NONE, NX_NONE, 0x7f); break;
    case 0x2d:
        if ((s32)a < 0) { if (r32(nx_champion(-1 - (s32)a))) nx_hand_store(); }
        else if (r32(nx_champion((s32)a / 2))) nx_slot_exchange(a / 2u, a & 1u);
        break;
    case 0x2f: *leave = 1; break;
    case 0x30: w32(0x060644e0u, a); nx_redraw_add(0x400000); break;
    case 0x31: nx_message_end(); break;
    case 0x32:
        if (held) break;
        if (b) { i = (s32)b * 0x400; nx_party_wants(i < 0 ? 0x100 : 0x102, i < 0 ? -i : i); }
        if (a) { i = (s32)a * 2; nx_party_wants(i < 0 ? 0x200 : 0x201, i < 0 ? -i : i); }
        break;
    case 0x33:
        if (held) break;
        i = nx_atan2((s32)(a << 16), (s32)(b << 16));
        nx_party_wants(0x100, nx_sqrt(fxmul((s32)(a << 16), (s32)(a << 16)) + fxmul((s32)(b << 16), (s32)(b << 16))) >> 6);
        w16(body + 0x12u, (u32)i + 0x8000u);
        break;
    case 0x34: nx_event_send(0x27, ((0x9000u - (u32)nx_atan2((s32)(a << 16), (s32)(b << 16))) & 0xffffu) >> 13, 0); break;
    case 0x35:
        w32(0x060644e4u, 0);
        i = sx(b * 2u);
        nx_party_wants((s32)(b * 2u) < 1 ? 0x300 : 0x301, 0);
        add16(body + 6u, (u32)(i + ((s32)(b * 2u) < 1 ? 0x80 : -0x80)));
        break;
    case 0x36: w32(0x06080970u, r32(0x06080970u) ^ 1u); w32(REDRAW, r32(REDRAW) | 0x10u); break;
    case 0x38:
        if (a) nx_games_load(b >> 16, b & 0xffffu); else nx_games_save(b >> 16, b & 0xffffu);
        break;
    case 0x39: if (r32(0x060797a4u)) nx_call(r32(0x060797a4u), 0, 0, 0, 0); break;
    case 0x3a: nx_letters_toggle(); break;
    case 0x3b: nx_title_key((s32)a); break;
    case 0x3c: nx_options_key((s32)a); break;
    default: break;
    }
    (void)turned;
    return 0;
}

static u32 running(void) { return !r32(PAUSED) && !r32(PAUSE); }

/* 060100FA: what the player does and what happens in the dungeon in a frame.
 * Returns 1 to leave. */
u32 nx_tick(void)
{
    u32 e = nx_push(12), leave = 0, turned = 0, want, changed, p, eye, body = r32(BODY);
    s32 speed = 0, ticks, step;
    ticks = r32(LAST) == NX_NONE ? 2 : r32s(CLOCK) - r32s(LAST);
    w32(LAST, r32(CLOCK));
    if ((u32)ticks > 60u) ticks = 60;
    w32(TICKS, (u32)ticks);
    step = ticks * 0x3000;
    if (r32(0x06079844u)) { nx_events_flush(); w32(0x06079844u, 0); nx_views_close(); }
    while (nx_event_next(e)) {
        speed = 0x10000;
        want = event(r32(e), r32(e + 4u), r32(e + 8u), &speed, &turned, &leave);
        if (!want || r32(BUSY)) continue;
        if ((want & 0xff00u) != 0x200u) nx_party_wants(want, speed);
        else if (want & 2u) nx_party_wants(want, 0x10000);
        else { nx_party_wants(want, turn_speed(0x060644ecu, step)); turned = 1; }
    }
    if (!turned) w32(0x060644ecu, 0xa0000);
    if (running() && r32(0x06080c90u) && r8u(0x06079e58u) == 2u) nx_message_end();
    if (running()) {
        if (r32(level(0x30))) nx_doors_move((u32)ticks);
        nx_creatures_run((s32)ticks);
        nx_sounds_run((u32)ticks); nx_light_run((u32)ticks); nx_animate((u32)ticks); nx_moving_objects((u32)ticks);
        changed = nx_bodies_move((u32)ticks);
        w32(NX_REDRAW, r32(NX_REDRAW) | changed);
        nx_timers_run((u32)ticks);
        if (r32(NX_REDRAW)) {
            nx_animations_unshown(); nx_doors_unshown();
            p = r32(PLACE_AT);
            nx_build_scene(r16s(p), r16s(p + 2u), 5);
            w32(NX_REDRAW, 0);
            if (r32(POINTER) == 2u) w32(TOUCHED, 1);
        }
        if (nx_pointer_in_view()) { pointer_moved(-1); nx_pointer_run(HAND, ticks); pointer_moved(1); }
    }
    nx_scene_position(r32(PLACE_AT), r32(EYE));
    eye = r32(EYE);
    w16(r32(SCENE) + 14u, r16u(body + 16u));
    nx_copy(CAMERA, eye, 12);
    add32(CAMERA + 4u, r32(r32(PLACE_AT) + 16u));
    w16(r32(SCENE) + 12u, r16u(body + 6u));
    add32(CAMERA + 4u, (u32)(r16s(body + 6u) * 8));
    nx_face_viewer();
    nx_camera_set(1, CAMERA, eye + 12u, 0, 0);
    if (running()) {
        add32(PARTY + 8u, (u32)ticks); add32(PARTY + 4u, 1);
        nx_party_live(ticks);
    }
    nx_pop(12);
    return leave;
}

/* 06011780: PAUSE in the middle of the view. */
static void pause_sign(void)
{
    u32 at = nx_push(4);
    w16(at, 0xffdcu); w16(at + 2u, 0xfff0u);
    nx_cmd_sprite(0, 0, 0x88, (u32)r16s(0x06073ac8u), (u32)r16s(0x06073ac6u), at, 0xffff);
    nx_pop(4);
}

/* 0601128E: the frames of a level, until something else comes next. */
u32 nx_level_run(void)
{
    s32 ticks;
    u32 since;
    w32(NEXT, 0); w32(TOUCHED, 0);
    while (!r32(NEXT)) {
        if (!r32(PAUSE)) {
            if (r32(PAUSED)) {
                w32(PAUSED, 0); w32(LAST, NX_NONE);
                if (r32(MUSIC_HELD)) {
                    nx_track_continue();
                    for (since = r32(CLOCK); r32s(CLOCK) - (s32)since < 20; ) nx_frame_wait();
                    w32(MUSIC_HELD, 0);
                }
            }
        } else if (!r32(PAUSED)) {
            w32(PAUSED, r32(PAUSE));
            if (nx_track_playing()) { nx_track_pause(); w32(MUSIC_HELD, 1); }
            nx_sound_stop(0);
        } else if (!r32(MUSIC_HELD) && nx_track_playing()) { nx_track_pause(); w32(MUSIC_HELD, 1); }
        ticks = r32(LAST) == NX_NONE ? 2 : r32s(CLOCK) - r32s(LAST);
        if (r32(FLASH)) {
            nx_colours_set(0x100, 0x160, 0x10, r32(FLASH));
            if (r8u(0x060645fdu)) nx_colours_set(0x100, 0x3e0, 0x10, r32(FLASH + 4u));
            w32(FLASH, 0);
        }
        if (r32(FLASH_ON)) { w32(FLASH, r32(FLASH_ON)); w32(FLASH + 4u, r32(FLASH_ON + 4u)); w32(FLASH_ON, 0); }
        nx_frame_begin(1);
        nx_cmd_user_clip(0, 0x06049afcu); nx_cmd_origin(0, 0x06049af8u);
        if (r32(TOUCHED) == 1u) { nx_areas_sort(HAND); w32(TOUCHED, 0); }
        if (nx_tick()) { nx_events_stop(); break; }
        w16(0x0604be32u, r16u(r32(BODY) + 16u) + r16u(0x060494e6u));
        nx_light_set(1, 0x0604be30u);
        if (r32(0x0606460cu)) nx_camera_set(1, 0x06049524u, 0x06049530u, 0, 0);
        if (r32(TOUCHED) == 1u) nx_areas_clear();
        nx_scene_draw(LIGHT);
        nx_frame_flush(); w16(0x06097058u, 1);
        if (r32(PAUSED) == 1u) pause_sign();
        nx_panel_draw(ticks);
        if (r32(TITLE)) nx_title_run(ticks);
        nx_frame_end();
        w32(0x060797a0u, 1);
        nx_frame_wait();
    }
    return r32(NEXT);
}

/* 06010F44: the whole game. Returns the film that comes before the title. */
u32 nx_play(void)
{
    u32 next = 0, between;
    nx_boot();
    for (;;) {
        nx_level_start(next);
        next = nx_level_run();
        between = next == 3u;
        if (between) next = 1u;
        nx_level_end(next);
        if (next == 4u) next = nx_game_over();
        if (next == 5u) return NX_FILM_ENDING;
        if (next == 8u) return NX_FILM_OPENING;
        /* The original writes the game to memory, starts SWTCHR.BIN for the
         * film and reads the game back. Here it simply stays in memory. */
        if (between) nx_platform_film(NX_FILM_MIDDLE);
    }
}

/* 060115C0, 06010F44: all that is set up once. */
void nx_boot(void)
{
    u32 t, c = HAND, limits = 0x06097450u;
    nx_video_setup();
    nx_memory_init();
    nx_games_scan(0x5000);
    w32(0x0604be2cu, 1);
    w32(0x06080ad4u, NX_NONE); w32(0x06080ad8u, NX_NONE);           /* no control pads yet */
    t = nx_push(8);
    nx_reserve(0, 0xffff, 0x28000, t + 4u);
    nx_reserve(1, 0xffff, 0x48000, t);
    nx_heaps_init(r32(t), 0x48000, r32(t + 4u), 0x28000);
    nx_pop(8);
    nx_layers_init();
    nx_text_init(); nx_sound_init();
    nx_layer_on_now(3);
    nx_layer_off_now(0); nx_layer_off_now(1); nx_layer_off_now(2);
    nx_view_tint(0, 0, 0);
    nx_lists_setup();
    w32(CLOCK, 0);
    nx_swap_mode(0xffff);                            /* a new picture when one is ready */
    w32(0x0604be1cu, 0); w32(0x0604be24u, 0);
    nx_layer_off_now(3);
    nx_layer_off_now(0);
    w32(PAUSED, 0); w32(0x060644e0u, 0); w32(0x060644ecu, 0xa0000); w32(0x060644f0u, 0); w32(0x06079844u, 0);
    nx_items_load(); nx_kept_clear(); nx_panel_init(); nx_party_boot(); nx_model_store_clear(); nx_films_init();
    nx_view_setup();
    nx_events_init();
    w32(0x060494d4u, 0); w32(0x060494d8u, 0);
    nx_layer_on_now(0); nx_layer_on_now(1); nx_layer_on_now(2);
    w32(NX_REDRAW, 0);
    nx_debug_layer();
    w16(c + 8u, r16u(limits + 2u)); w16(c + 10u, r16u(limits + 10u));
    w16(c + 12u, r16u(limits + 6u) - 6u); w16(c + 14u, r16u(limits + 14u) - 6u);
    w32(c, (u32)((r16s(c + 8u) + r16s(c + 12u)) >> 1) << 16); w32(c + 4u, (u32)((r16s(c + 10u) + r16s(c + 14u)) >> 1) << 16);
    w8(c + 0x34u, 0xff); w8(c + 0x37u, 0);
    nx_cursor_set(c, 0);
    w32(POINTER, 1); w32(0x060494d4u, 1);
}
