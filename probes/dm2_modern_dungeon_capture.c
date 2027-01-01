/* Capture DM2 dungeon views through the game's own presenter.
 *
 * Usage: dm2_modern_dungeon_capture ARCHIVE[::SAVE] OUTPUT_DIR WIDTH HEIGHT CASE...
 * CASE is NAME:MAP:X:Y:DIR with DIR 0 north, 1 east, 2 south, 3 west.
 * WIDTHxHEIGHT is the display size. A NAME starting with "orig" uses the
 * Original presentation. An OUTPUT_DIR of "-" saves no pictures.
 * Other cases: "maps" prints every map, "light=N" sets the daylight from 0
 * (noon) to 5 (night), "list" prints the recorded pictures of each view,
 * "click=X:Y:MASK" presses a mouse button on the 320x200 page, where MASK 1
 * is right and 2 left,
 * "fly=THING:MAP:X:Y:DIR" lets the object THING (hexadecimal; ff80 is a
 * fireball) hang in flight on a square,
 * "cloud=TYPE:STRENGTH:MAP:X:Y" lays a cloud on a square for good,
 * "glide=MS" shows each later case MS milliseconds after the step or turn
 * from the case before it, or 0 for the finished view,
 * "speed=N" times N finished frames of each later case, standing still and
 * then turning at every sixth frame,
 * "find=KIND:FIRST:LAST" lists where a kind of picture is seen, and
 * "time=MAP:X:Y:DIR" measures how long the recording takes, and
 * "same=FIRST:LAST" checks that recording leaves Original frames unchanged.
 * Returns 77 without the archive or OpenGL.
 *
 * This places the party. It proves neither movement nor reachability.
 * Outputs contain derived game imagery. Keep them outside Git. */
#include "m11_game_view.h"
#include "dm2_modern_tap.h"
#include "m11_dm2_modern.h"
#include "dm2_modern_bodies.h"
#include "main_loop_m11.h"
#include "render_sdl_m11.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_startup_menu.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Put an object in the air, as DM2_SHOOT_ITEM leaves it: a DB14 record on the
 * square and its type 0x1d timer. The timer is far away, so it hangs there. */
static int let_fly(unsigned thing, int map, int x, int y, int dir)
{
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    DM2_V1_SkprojectAppendRecordReceipt added = {0};
    DM2_V1_SourceTimer timer = {0};
    uint8_t *record, *raw;
    int16_t handle;
    uint16_t slot = 0;
    if (!dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools, &loader)) return 0;
    handle = dm2_v1_record_pool_alloc_new_record((DM2_V1_RecordPoolSet *)pools, 14u);
    if (handle == DM2_V1_RECORD_HANDLE_NULL || handle == DM2_V1_RECORD_HANDLE_END) return 0;
    handle = (int16_t)(((uint16_t)handle & 0x3fffu) | ((unsigned)dir << 14));
    record = dm2_v1_record_pool_address_mut((DM2_V1_RecordPoolSet *)pools, handle);
    raw = (uint8_t *)(uintptr_t)dm2_v1_dungeon_get_thing_record(
        dungeon, (uint16_t)handle, NULL, NULL, NULL);
    if (!record || !raw) return 0;
    timer.ticks_and_map = ((uint32_t)map << 24) | (uint32_t)(dm2_v1_runtime_get_tick_count() + 5000);
    timer.type = 0x1d;
    timer.value_a = handle;
    timer.value_b = (int16_t)((unsigned)x | ((unsigned)y << 5) | ((unsigned)dir << 10) | (8u << 12));
    if (dm2_v1_runtime_allocate_source_timer(&timer, &slot) != DM2_V1_SOURCE_TIMER_OK) return 0;
    raw[0] = 0xfe; raw[1] = 0xff;
    raw[2] = (uint8_t)thing; raw[3] = (uint8_t)(thing >> 8);
    raw[4] = raw[5] = 0xe0;
    raw[6] = (uint8_t)slot; raw[7] = (uint8_t)(slot >> 8);
    if (!dm2_v1_skproject_append_record_to((DM2_V1_DungeonData *)dungeon, (uint16_t)handle,
                                           NULL, map, x, y, &added) || !added.valid) return 0;
    memcpy(record, raw, 8);
    return 1;
}

static void print_maps(const DM2_V1_DungeonData *dungeon)
{
    static const char glyph[9] = "#.osDTw?";
    for (int map = 0; map < dungeon->level_count; ++map) {
        printf("map %d %dx%d outdoor=%d word_e=%04x doors=%d,%d\n", map,
               dungeon->level_widths[map], dungeon->level_heights[map],
               dm2_v1_dungeon_is_outdoor(dungeon, map),
               dungeon->map_header_word_e[map],
               dungeon->map_door_set0[map], dungeon->map_door_set1[map]);
        for (int y = 0; y < dungeon->level_heights[map]; ++y) {
            printf("%3d ", y);
            for (int x = 0; x < dungeon->level_widths[map]; ++x) {
                int raw = dm2_v1_dungeon_get_tile_raw(dungeon, map, x, y);
                putchar(raw < 0 ? ' ' : glyph[(raw >> 5) & 7]);
            }
            putchar('\n');
        }
        /* Squares with stairs (raw byte), creatures and loose objects. */
        for (int y = 0; y < dungeon->level_heights[map]; ++y)
            for (int x = 0; x < dungeon->level_widths[map]; ++x) {
                int raw = dm2_v1_dungeon_get_tile_raw(dungeon, map, x, y);
                int thing = dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
                if (raw >= 0 && (raw >> 5) == 3)
                    printf("stairs %d:%d:%d %02x\n", map, x, y, raw);
                for (int n = 0; n < 32 && thing >= 0 && (thing & 0xffff) != 0xfffe &&
                                (thing & 0xffff) != 0xffff; ++n) {
                    printf("%s %d:%d:%d type=%d\n",
                           ((thing >> 10) & 15) == 4 ? "creature" : "thing",
                           map, x, y, (thing >> 10) & 15);
                    thing = dm2_v1_dungeon_get_next_thing(dungeon, (uint16_t)thing);
                }
            }
    }
}

/* Lays a cloud of a type (0 fire, 7 poison) in the middle of a square. */
static int lay_cloud(int type, int strength, int map, int x, int y)
{
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    DM2_V1_SkprojectAppendRecordReceipt added = {0};
    uint8_t *record, *raw;
    int16_t handle;
    if (!dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools, &loader)) return 0;
    handle = dm2_v1_record_pool_alloc_new_record((DM2_V1_RecordPoolSet *)pools, 15u);
    if (handle == DM2_V1_RECORD_HANDLE_NULL || handle == DM2_V1_RECORD_HANDLE_END) return 0;
    record = dm2_v1_record_pool_address_mut((DM2_V1_RecordPoolSet *)pools, handle);
    raw = (uint8_t *)(uintptr_t)dm2_v1_dungeon_get_thing_record(
        dungeon, (uint16_t)handle, NULL, NULL, NULL);
    if (!record || !raw) return 0;
    raw[0] = 0xfe; raw[1] = 0xff;
    raw[2] = (uint8_t)(type | 0x80); raw[3] = (uint8_t)strength;
    if (!dm2_v1_skproject_append_record_to((DM2_V1_DungeonData *)dungeon, (uint16_t)handle,
                                           NULL, map, x, y, &added) || !added.valid) return 0;
    memcpy(record, raw, 4);
    /* The thing before it has its link in the dungeon only. */
    for (int at = dm2_v1_dungeon_get_first_thing(dungeon, map, x, y), guard = 0;
         guard < 256 && at != 0xfffe && at != 0xffff; ++guard) {
        uint8_t *link = dm2_v1_record_pool_address_mut((DM2_V1_RecordPoolSet *)pools, (int16_t)at);
        raw = (uint8_t *)(uintptr_t)dm2_v1_dungeon_get_thing_record(
            dungeon, (uint16_t)at, NULL, NULL, NULL);
        if (!link || !raw) break;
        memcpy(link, raw, 2);
        at = raw[0] | raw[1] << 8;
    }
    return 1;
}

static void find_pictures(M11_GameViewState *view,
                          const DM2_V1_DungeonData *dungeon, int kind,
                          int first, int last)
{
    static uint8_t frame[320 * 200];
    view->presentationMode = M12_PRESENTATION_V22_MODERN;
    for (int map = first; map <= last && map < dungeon->level_count; ++map)
        for (int at = 0; at < dungeon->level_widths[map] *
                              dungeon->level_heights[map] * 4; ++at) {
            const int dir = at & 3, x = at / 4 % dungeon->level_widths[map];
            const int y = at / 4 / dungeon->level_widths[map];
            const int raw = dm2_v1_dungeon_get_tile_raw(dungeon, map, x, y);
            const DM2_ModernPictures *list;
            if (raw < 0 || ((raw >> 5) & 7) != 1) continue;
            dm2_v1_runtime_set_position(map, x, y, dir);
            M11_GameView_Draw(view, frame, 320, 200);
            list = dm2_modern_tap_pictures();
            for (int i = 0; list && i < list->count; ++i) {
                const DM2_ModernPicture *p = &list->pictures[i];
                if (p->kind == kind && p->forward == 1 && !p->side)
                    printf("find %d:%d:%d:%d set %d at %d,%d %dx%d index %d "
                           "image %u/%u/%u\n",
                           map, x, y, dir, list->graphicsset, p->x, p->y,
                           p->w, p->h, p->index, p->category, p->type, p->field);
            }
        }
}

/* Draws every open square of the maps in Original and with the recorder on.
 * The indexed frame must be the same. A frame that also differs between two
 * Original draws has random sparks and is only counted. */
static int compare_frames(M11_GameViewState *view,
                          const DM2_V1_DungeonData *dungeon, int first, int last)
{
    static uint8_t frames[3][320 * 200];
    int same = 0, random = 0, different = 0;
    for (int map = first; map <= last && map < dungeon->level_count; ++map)
        for (int at = 0; at < dungeon->level_widths[map] *
                              dungeon->level_heights[map] * 4; ++at) {
            const int x = at / 4 % dungeon->level_widths[map];
            const int y = at / 4 / dungeon->level_widths[map];
            const int raw = dm2_v1_dungeon_get_tile_raw(dungeon, map, x, y);
            if (raw < 0 || ((raw >> 5) & 7) != 1) continue;
            dm2_v1_runtime_set_position(map, x, y, at & 3);
            for (int i = 0; i < 3; ++i) {
                view->presentationMode = i == 1 ? M12_PRESENTATION_V22_MODERN
                                                : M12_PRESENTATION_V1_ORIGINAL;
                M11_GameView_Draw(view, frames[i], 320, 200);
                /* Once more with the views beside the party. */
                M11_Dm2Modern_SetSides(i == 1 ? DM2_MODERN_SIDE_MAX : 0);
                if (i == 1) M11_GameView_Draw(view, frames[i], 320, 200);
            }
            if (memcmp(frames[0], frames[2], sizeof(frames[0]))) ++random;
            else if (!memcmp(frames[0], frames[1], sizeof(frames[0]))) ++same;
            else if (++different < 5)
                printf("different %d:%d:%d:%d\n", map, x, y, at & 3);
        }
    printf("same=%d random=%d different=%d\n", same, random, different);
    return different == 0;
}

int main(int argc, char **argv)
{
    static M11_GameViewState view;
    Uint64 clock = 0;
    int glide = 0, speed = 0;
    static uint8_t frame[320 * 200];
    M11_GameLaunchSpec spec;
    const DM2_V1_BootProfile *profile;
    const DM2_V1_DungeonData *dungeon;
    int width, height, daylight = -1, listing = 0, failed = 0;
    if (argc < 6) {
        fprintf(stderr, "Usage: %s ARCHIVE OUTPUT_DIR WIDTH HEIGHT NAME:MAP:X:Y:DIR...\n",
                argv[0]);
        return 2;
    }
    if (!strstr(argv[1], "::")) {
        FILE *archive = fopen(argv[1], "rb");
        if (!archive) {
            fprintf(stderr, "SKIP: no DM2 archive\n");
            return 77;
        }
        fclose(archive);
    }
    width = atoi(argv[3]);
    height = atoi(argv[4]);
    memset(&spec, 0, sizeof(spec));
    spec.title = "DUNGEON MASTER II";
    spec.gameId = spec.sourceId = "dm2";
    spec.dataDir = argv[1];
    spec.presentationWidth = 1280;
    spec.presentationHeight = 800;
    spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
    spec.presentationMode = M12_PRESENTATION_V22_MODERN;
    spec.launcherOptionsBound = 1;
    M11_Dm2Modern_SetRenderer(dm2_modern_gl_render);
    M11_Dm2Modern_SetBodies(dm2_modern_body_known);
    M11_GameView_Init(&view);
    if (M11_Render_Init(width, height, M11_SCALE_FIT) != M11_RENDER_OK) return 77;
    /* A wide display shows the side views. */
    if (width * 9 >= height * 20)
        (void)M11_Render_SetDisplayAspectMode(width * 9 >= height * 28
            ? M11_DISPLAY_ASPECT_32_9 : M11_DISPLAY_ASPECT_21_9);
    if (!M11_GameView_Start(&view, &spec)) {
        fprintf(stderr, "Original media rejected\n");
        return 1;
    }
    M11_GameView_SetBootProbeMode(&view, 1);
    if (!strstr(argv[1], "sksave")) {
        for (int i = 0; i < 400 && !view.dm2DosMveIntroComplete; ++i)
            M11_GameView_Draw(&view, frame, 320, 200);
        M11_GameView_Draw(&view, frame, 320, 200);
        M11_GameView_SetBootProbeMode(&view, 0);
        /* The Amiga plays its titles in game ticks. */
        for (int i = 0; i < 4000 && !view.dm2State.startup_menu_active; ++i)
            (void)M11_GameView_AdvanceIdleTick(&view);
        for (int i = 0; i < 40 && view.dm2State.startup_menu_active; ++i) {
            DM2_V1_StartupMenuPointerLayout menu;
            /* Macintosh and Amiga have the word New on the sign. */
            int x = 117, y = 64;
            M11_GameView_Draw(&view, frame, 320, 200);
            if (view.dm2BootProfile && dm2_v1_boot_startup_menu_pointer_layout(
                    (const DM2_V1_BootProfile *)view.dm2BootProfile, &menu)) {
                x = menu.new_game.x + menu.new_game.w / 2;
                y = menu.new_game.y + menu.new_game.h / 2;
            }
            (void)M11_GameView_HandlePointerButton(&view, x, y, DM1_V1_MOUSE_MASK_LEFT_PC34);
            (void)M11_GameView_HandlePointerButtonRelease(&view, x, y,
                                                          DM1_V1_MOUSE_MASK_LEFT_PC34);
            for (int tick = 0; tick < 100 && view.dm2State.startup_menu_active; ++tick)
                (void)M11_GameView_AdvanceIdleTick(&view);
        }
        M11_GameView_SetBootProbeMode(&view, 1);
        if (view.dm2State.startup_menu_active) {
            fprintf(stderr, "New Game was not reached\n");
            return 1;
        }
    }
    profile = (const DM2_V1_BootProfile *)view.dm2BootProfile;
    dungeon = profile ? (const DM2_V1_DungeonData *)profile->dungeon_data : NULL;
    if (!dungeon) return 1;
    for (int i = 5; i < argc; ++i) {
        char name[64], path[1024];
        int map, x, y, dir, shown = 0;
        SDL_Surface *shot;
        if (!strcmp(argv[i], "maps")) {
            print_maps(dungeon);
            continue;
        }
        if (!strncmp(argv[i], "same=", 5)) {
            int first = 0, last = 99;
            (void)sscanf(argv[i] + 5, "%d:%d", &first, &last);
            if (!compare_frames(&view, dungeon, first, last)) failed = 1;
            continue;
        }
        /* The time of 100 draws of one view, without and with the sides. */
        if (sscanf(argv[i], "time=%d:%d:%d:%d", &map, &x, &y, &dir) == 4) {
            view.presentationMode = M12_PRESENTATION_V22_MODERN;
            dm2_v1_runtime_set_position(map, x, y, dir);
            for (int sides = 0; sides <= DM2_MODERN_SIDE_MAX; sides += 2) {
                const Uint64 start = SDL_GetTicksNS();
                M11_Dm2Modern_SetSides(sides);
                for (int n = 0; n < 100; ++n) M11_GameView_Draw(&view, frame, 320, 200);
                printf("sides %d: %.2f ms\n", sides,
                       (double)(SDL_GetTicksNS() - start) * 1e-8);
            }
            continue;
        }
        if (!strcmp(argv[i], "list")) {
            listing = 1;
            continue;
        }
        if (!strncmp(argv[i], "click=", 6)) {
            int left = 0, top = 0, button = 1;
            (void)sscanf(argv[i] + 6, "%d:%d:%d", &left, &top, &button);
            (void)M11_GameView_HandlePointerButton(&view, left, top, button);
            continue;
        }
        /* find=KIND:FIRST:LAST lists every place on those maps that looks
         * straight at a picture of this kind. */
        if (!strncmp(argv[i], "find=", 5)) {
            int kind = 0, first = 0, last = 99;
            (void)sscanf(argv[i] + 5, "%d:%d:%d", &kind, &first, &last);
            find_pictures(&view, dungeon, kind, first, last);
            continue;
        }
        if (!strncmp(argv[i], "fly=", 4)) {
            unsigned thing = 0;
            if (sscanf(argv[i] + 4, "%x:%d:%d:%d:%d", &thing, &map, &x, &y, &dir) != 5 ||
                !let_fly(thing, map, x, y, dir & 3)) {
                fprintf(stderr, "Nothing flies: %s\n", argv[i]);
                failed = 1;
            }
            continue;
        }
        if (!strncmp(argv[i], "cloud=", 6)) {
            int type = 0, strength = 0;
            if (sscanf(argv[i] + 6, "%d:%d:%d:%d:%d", &type, &strength, &map, &x, &y) != 5 ||
                !lay_cloud(type & 0x7f, strength & 0xff, map, x, y)) {
                fprintf(stderr, "No cloud: %s\n", argv[i]);
                failed = 1;
            }
            continue;
        }
        if (!strncmp(argv[i], "light=", 6)) {
            daylight = atoi(argv[i] + 6);
            continue;
        }
        if (!strncmp(argv[i], "speed=", 6)) {
            speed = atoi(argv[i] + 6);
            clock += 1000;
            M11_Dm2Modern_SetClock(clock);
            continue;
        }
        if (!strncmp(argv[i], "glide=", 6)) {
            glide = atoi(argv[i] + 6);
            clock += 1000;
            M11_Dm2Modern_SetClock(clock);
            continue;
        }
        if (sscanf(argv[i], "%63[^:]:%d:%d:%d:%d", name, &map, &x, &y, &dir) != 5 ||
            map < 0 || map >= dungeon->level_count) {
            fprintf(stderr, "Bad case %s\n", argv[i]);
            failed = 1;
            continue;
        }
        view.presentationMode = strncmp(name, "orig", 4)
            ? M12_PRESENTATION_V22_MODERN : M12_PRESENTATION_V1_ORIGINAL;
        dm2_v1_runtime_set_position(map, x, y, dir);
        if (daylight >= 0) {
            DM2_V1_UpdateWeatherState weather;
            /* The light is worked out in the game tick. */
            if (dm2_v1_runtime_weather_chain_snapshot(&weather)) {
                weather.day_word = (int16_t)daylight;
                (void)dm2_v1_runtime_set_weather_chain_state_for_test(&weather);
            }
            dm2_v1_runtime_tick();
        }
        for (int n = 0; n < 3; ++n) {
            Uint64 start;
            if (clock) M11_Dm2Modern_SetClock(clock += !n ? 1000 : !glide ? 500 :
                                              n == 1 ? (Uint64)glide : 1);
            M11_GameView_Draw(&view, M11_Render_GetFramebuffer(), 320, 200);
            start = SDL_GetTicksNS();
            shown = M11_MainLoop_TestPresentDm1ModernGameFrame(&view, 160, 100);
            if (clock) printf("  frame %d took %.1f ms, gliding %d\n", n,
                              (double)(SDL_GetTicksNS() - start) * 1e-6, M11_Dm2Modern_Gliding());
        }
        for (int turning = 0; turning < 2 && speed > 0; ++turning) {
            double total = 0, worst = 0;
            for (int n = 0; n < speed; ++n) {
                Uint64 start;
                double took;
                if (turning && n % 6 == 0)
                    dm2_v1_runtime_set_position(map, x, y, (dir + n / 6 + 1) & 3);
                M11_Dm2Modern_SetClock(clock += 33);
                start = SDL_GetTicksNS();
                M11_GameView_Draw(&view, M11_Render_GetFramebuffer(), 320, 200);
                shown &= M11_MainLoop_TestPresentDm1ModernGameFrame(&view, 160, 100);
                took = (double)(SDL_GetTicksNS() - start) * 1e-6;
                total += took;
                if (took > worst) worst = took;
            }
            printf("%s %s: %.1f ms a frame, %.1f ms at worst\n", name,
                   turning ? "turning" : "still", total / speed, worst);
        }
        if (listing && dm2_modern_tap_pictures()) {
            const DM2_ModernPictures *list = dm2_modern_tap_pictures();
            for (int n = 0; n < list->count; ++n) {
                const DM2_ModernPicture *p = &list->pictures[n];
                printf("  kind %d square %d,%d at %d,%d %dx%d index %d\n", p->kind,
                       p->forward, p->side, p->x, p->y, p->w, p->h, p->index);
                if (p->category)
                    printf("    image %d/%d/%02x of %dx%d flip %d heading %d "
                           "spot %d command %02x object %04x\n", p->category,
                           p->type, p->field, p->source_w, p->source_h, p->flip,
                           p->heading, p->spot, p->command, p->object);
            }
        }
        shot = SDL_RenderReadPixels(M11_Render_GetRenderer(), NULL);
        snprintf(path, sizeof(path), "%s/%s.png", argv[2], name);
        if (!shown || !shot ||
            (strcmp(argv[2], "-") && !SDL_SavePNG(shot, path))) {
            fprintf(stderr, "%s: presented=%d %s\n", name, shown, SDL_GetError());
            failed = 1;
        } else {
            printf("%s: accepted=%d %dx%d\n", name,
                   view.dm2LastRuntimeFrameAccepted, shot->w, shot->h);
        }
        SDL_DestroySurface(shot);
    }
    M11_Dm2Modern_SetRenderer(NULL);
    dm2_modern_gl_close();
    M11_GameView_Shutdown(&view);
    M11_Render_Shutdown();
    return failed;
}
