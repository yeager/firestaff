#include "m11_game_view.h"
#include "nexus_v1_champions.h"
#include "nexus_v1_engine.h"
#include "nexus_v1_gameplay_session.h"
#include "nexus_v1_title.h"
#include "nexus_v1_retail_title_menu_renderer.h"
#include "nexus_v1_title_capture_source.h"
#include "nexus_v1_title_host_binding.h"
#include "nexus_v1_title_session.h"
#include "nexus_v1_title_scene_initial.h"
#include "nexus_v1_viewport.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

unsigned short G2157_;
unsigned char* G2159_puc_Bitmap_Source;
unsigned char* G2160_puc_Bitmap_Destination;

static int title_configuration_rejects_bad_maps(const Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state)
{
    Nexus_TitleScreen staged_title;
    Nexus_V1_TitleHostBinding host;
    Nexus_V1_TitleSceneMenuInput maps;
    static uint8_t rgba[NEXUS_FB_W * NEXUS_FB_H * 4U], expected[sizeof(rgba)];
    if (!title || !title->scene_binding || !title->scene_binding->menu) return 0;
    staged_title = *title;
    host = *title->scene_binding;
    maps = *host.menu;
    if (!maps.source_nbg1_map || !maps.source_nbg2_map) return 0;
    host.menu = &maps;
    staged_title.scene_binding = &host;
    if (!nexus_v1_title_host_render_configuration(&staged_title, state, expected, sizeof(expected))) return 0;
    host = *title->scene_binding;
    maps.source_nbg1_map = maps.source_nbg2_map = NULL;
    maps.source_nbg1_map_size = maps.source_nbg2_map_size = 0;
    host.menu = &maps;
    if (!nexus_v1_title_host_render_configuration(&staged_title, state, rgba, sizeof(rgba)) ||
        memcmp(rgba, expected, sizeof(rgba))) return 0;
    host = *title->scene_binding;
    maps = *host.menu;
    host.menu = &maps;
    memset(rgba, 0x5a, sizeof(rgba));
    --maps.source_nbg1_map_size;
    if (nexus_v1_title_host_render_configuration(&staged_title, state, rgba, sizeof(rgba)) ||
        rgba[0] != 0x5a) return 0;
    ++maps.source_nbg1_map_size;
    --maps.source_nbg2_map_size;
    return !nexus_v1_title_host_render_configuration(&staged_title, state, rgba, sizeof(rgba)) &&
        rgba[0] == 0x5a;
}

static int title_prompt_reconstructs_maps(const Nexus_TitleScreen *title)
{
    Nexus_TitleScreen staged_title;
    Nexus_V1_TitleHostBinding host;
    Nexus_V1_TitleSceneRenderInput scene;
    Nexus_V1_Vdp2SceneInput display;
    static uint8_t rgba[NEXUS_FB_W * NEXUS_FB_H * 4U];
    if (!title || !title->scene_binding || !title->scene_binding->scene ||
        !title->scene_binding->scene->display) return 0;
    staged_title = *title;
    host = *title->scene_binding;
    scene = *host.scene;
    display = *scene.display;
    display.vram = display.cram = NULL;
    display.vram_size = display.cram_size = 0;
    scene.display = &display;
    host.scene = &scene;
    staged_title.scene_binding = &host;
    return nexus_v1_title_host_render(&staged_title, NEXUS_V1_TITLE_PRESENTATION_PROMPT,
        rgba, sizeof(rgba));
}

typedef struct {
    const uint8_t *dm;
    size_t dm_size;
    size_t count;
    int fail_transfer;
} TitleState0TestCalls;

/* Record the remaining calls without delivering hardware effects. */
static int title_state0_test_call(void *context,
    const Nexus_V1_TitleState0Event *event, uint8_t *ram, size_t size)
{
    static const uint32_t expected[] = {
        0x06023080, 0x0603f644, 0x0602075c
    };
    TitleState0TestCalls *calls = context;
    if (calls->count >= sizeof(expected) / sizeof(expected[0]) ||
        event->call != expected[calls->count++]) return 0;
    if (calls->fail_transfer && event->call == 0x0603f644) return 0;
    if (event->call == 0x0602075c) {
        static const uint8_t expected_packet[8] = {0,0,3,0x33,32,39,0xff,0xff};
        uint8_t packet[8];
        if (event->r4 != 21 || event->r5 != 0x06082d3c ||
            !nexus_v1_title_initial_sound_packet(calls->dm, calls->dm_size,
                ram, size, 1, packet, sizeof(packet)) ||
            memcmp(packet, expected_packet, sizeof(packet))) return 0;
    }
    return 1;
}

static int title_configuration_test_call(void *context,
    const Nexus_V1_TitleState0Event *event, uint8_t *ram, size_t size)
{
    int *count = context;
    (void)ram;
    if (size != 0x100000u || event->call != 0x06034eba ||
        (event->r4 != 0x0604b31c && event->r4 != 0x0604b37c)) return 0;
    ++*count;
    return 1;
}

static int title_state5_test_call(void *context,
    const Nexus_V1_TitleState0Event *event, uint8_t *ram, size_t size)
{
    static const uint32_t calls[] = {0x060289dc, 0x06027342};
    int *index = context;
    (void)ram;
    if (size != 0x100000u || *index >= 2 || event->call != calls[*index]) return 0;
    ++*index;
    return 1;
}

typedef struct { unsigned count; int fail; } TitleState12Calls;

typedef struct {
    const uint8_t *dm;
    size_t dm_size;
    unsigned count;
    int fail;
    const uint8_t *seed;
} TitleState2Calls;

static int title_state2_test_call(void *context,
    const Nexus_V1_TitleState0Event *event, uint8_t *ram, size_t size)
{
    TitleState2Calls *calls = context;
    Nexus_V1_TitleSoundTransfer transfer;
    uint32_t timer, expected;
    if (!calls->seed) return 0;
    timer = ((uint32_t)ram[0x82d64] << 24) | ((uint32_t)ram[0x82d65] << 16) |
        ((uint32_t)ram[0x82d66] << 8) | ram[0x82d67];
    expected = (((uint32_t)calls->seed[0x82d64] << 24) |
        ((uint32_t)calls->seed[0x82d65] << 16) |
        ((uint32_t)calls->seed[0x82d66] << 8) | calls->seed[0x82d67]) - 1U;
    if (size != 0x100000u || event->call != NEXUS_V1_TITLE_STATE2_SOUND ||
        event->arguments != 1 || event->r4 != 1 || timer != expected ||
        memcmp(ram + 0x82d28, calls->seed + 0x82d28, 4) ||
        !nexus_v1_title_sound_transfer(calls->dm, calls->dm_size, ram, size, 1, 1,
            &transfer) || transfer.size != 0x1c00u) return 0;
    ++calls->count;
    ram[0x79810] ^= 0x80;
    return !calls->fail;
}

static int title_state3_test_call(void *context,
    const Nexus_V1_TitleState0Event *event, uint8_t *ram, size_t size)
{
    TitleState2Calls *calls = context;
    if (size != 0x100000u || event->call != 0x06024084U || event->arguments != 3 ||
        event->r4 != 0x06046a64U || event->r5 != 0x2b3U) return 0;
    ++calls->count;
    ram[0x79810] ^= 0x80;
    return !calls->fail;
}

static int title_state12_test_call(void *context,
    const Nexus_V1_TitleState0Event *event, uint8_t *ram, size_t size)
{
    TitleState12Calls *calls = context;
    static const uint32_t expected[] = {0x0601ec24, 0x0601ebce};
    if (size != 0x100000u || calls->count >= 2 || event->call != expected[calls->count] ||
        ram[0x82d1b] != 4) return 0;
    ++calls->count;
    return !calls->fail || calls->count != 2;
}

/* Exercise the owned session against the authenticated title capture.
 * The state-two counters are diagnostic inputs to the retail code path. */
static int verify_title_state2_session(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *menu)
{
    uint8_t *original = NULL, *seed = NULL;
    Nexus_V1_TitleState2Result result;
    int ok = 0, installed = 0;
    if (!title || !title->scene_binding || !title->scene_binding->scene ||
        title->scene_binding->scene->work_ram_size != 0x100000u) return 0;
    original = malloc(0x100000u);
    seed = malloc(0x100000u);
    if (!original || !seed) goto done;
    memcpy(original, title->scene_binding->scene->work_ram_high, 0x100000u);
    memcpy(seed, original, 0x100000u);
    memset(seed + 0x82d18, 0, 4);
    seed[0x82d1b] = 2;
    memset(seed + 0x82d64, 0, 4);
    memset(seed + 0x82d28, 0, 4);
    seed[0x82d2b] = 1;
    seed[0x82d2f] = 4;
    seed[0x80af6] = seed[0x80af7] = 0;
    /* Exercise an already active fade before the state-two transition. */
    {
        uint8_t *saved = malloc(0x100000u);
        if (!saved) goto done;
        memcpy(saved, seed, 0x100000u);
        {
            int processed = -1;
            const uint8_t *ram;
            Nexus_V1_RetailTitleMenuState scene_state = *menu;
            /* Diagnostic zoom inputs exercise the owned source transition. */
            scene_state.menu_active = 0;
            scene_state.configuration_active = 0;
            memset(seed + 0x82d18, 0, 4); seed[0x82d1b] = 1;
            memset(seed + 0x80af0, 0, 8);
            memset(seed + 0x80c6c, 0, 4);
            memset(seed + 0x80c5c, 0, 4);
            memset(seed + 0x82694, 0, 48);
            memset(seed + 0x82d18, 0, 4); seed[0x82d1b] = 1;
            seed[0x82d38] = 0; seed[0x82d39] = 1;
            seed[0x82d3a] = 0x82; seed[0x82d3b] = 0;
            if (!nexus_v1_title_session_update_from_work_ram(title, seed, 0x100000u, 1, &scene_state)) {
                free(saved);
                goto done;
            }
            installed = 1;
            {
                TitleState0TestCalls calls = {title->scene_binding->dm,
                    title->scene_binding->dm_size, 0, 1};
                const uint8_t *updated;
                Nexus_V1_TitleFrameResult frame_result;
                memset(seed + 0x82d18, 0, 4);
                seed[0x797ac] = 0x06; seed[0x797ad] = 0x08;
                seed[0x797ae] = 0x12; seed[0x797af] = 0x34;
                memset(seed + 0x79810, 0x55, 8);
                memset(seed + 0x7983c, 0x55, 4);
                if (!nexus_v1_title_session_update_from_work_ram(title, seed, 0x100000u,
                        1, &scene_state)) { free(saved); goto done; }
                if (nexus_v1_title_session_step_frame_with_calls(title, &scene_state,
                        1, 0, 0, 0, title_state0_test_call, &calls, &frame_result) ||
                    calls.count != 2 ||
                    memcmp(title->scene_binding->scene->work_ram_high, seed, 0x100000u)) {
                    fprintf(stderr, "Nexus state-zero failure changed RAM or callback count=%zu\n",
                        calls.count);
                    free(saved); goto done;
                }
                {
                    uint32_t address;
                    size_t pixel;
                    if (!nexus_v1_title_resource_lookup(seed, 0x100000u, 1,
                            UINT32_C(0x5449544c), 0, 4, &address) ||
                        address < 0x06000000u || address > 0x060ffde0u) {
                        free(saved); goto done;
                    }
                    pixel = address - 0x06000000u + 518u;
                    seed[pixel] ^= 1u;
                    calls.count = 0;
                    calls.fail_transfer = 0;
                    if (!nexus_v1_title_session_update_from_work_ram(title, seed, 0x100000u,
                            1, &scene_state) ||
                        nexus_v1_title_session_step_frame_with_calls(title, &scene_state,
                            1, 0, 0, 0, title_state0_test_call, &calls, &frame_result) ||
                        calls.count != 1 ||
                        memcmp(title->scene_binding->scene->work_ram_high, seed, 0x100000u)) {
                        fprintf(stderr, "Nexus accepted a changed live TITL record\n");
                        free(saved); goto done;
                    }
                    seed[pixel] ^= 1u;
                    if (!nexus_v1_title_session_update_from_work_ram(title, seed, 0x100000u,
                            1, &scene_state)) { free(saved); goto done; }
                }
                calls.count = 0;
                calls.fail_transfer = 0;
                processed = -1;
                if (!nexus_v1_title_session_step_frame_with_calls(title, &scene_state,
                        1, 0, 0, 0, title_state0_test_call, &calls, &frame_result) ||
                    frame_result.source_state || !frame_result.processed || calls.count != 3) {
                    fprintf(stderr, "Nexus state-zero session failed after %zu callbacks\n", calls.count);
                    free(saved); goto done;
                }
                updated = title->scene_binding->scene->work_ram_high;
                if (updated[0x82d1b] != 1 || updated[0x80af6] ||
                    updated[0x80af7] != 1 || updated[0x82d39] != 1 ||
                    updated[0x82d3a] != 0x82 ||
                    memcmp(updated + 0x797ac, (const uint8_t[8]){0}, 4) ||
                    memcmp(updated + 0x79810, (const uint8_t[8]){0}, 8) ||
                    memcmp(updated + 0x7983c, (const uint8_t[8]){0}, 4)) {
                    fprintf(stderr, "Nexus state-zero session stores differ\n");
                    free(saved); goto done;
                }
                {
                    uint8_t *config = malloc(0x100000u);
                    int count = 0, good = config != NULL;
                    if (good) {
                        memcpy(config, seed, 0x100000u);
                        memset(config + 0x82d18, 0, 4); config[0x82d1b] = 9;
                        memset(config + 0x82d28, 0, 4); config[0x82d2b] = 77;
                        memset(config + 0x82d14, 0, 4);
                        memset(config + 0x7983c, 0, 4);
                        memset(config + 0x4be24, 0, 4);
                        for (size_t i = 0; i < 64; ++i) config[0x79b50 + i * 8] = 0;
                        good = nexus_v1_title_session_update_from_work_ram(title, config,
                            0x100000u, 1, &scene_state) &&
                            nexus_v1_title_session_step_frame_with_input(title, &scene_state,
                                1, 0, 0, 0, 0, title_configuration_test_call, &count, &frame_result) &&
                            frame_result.source_state == 9 &&
                            title->scene_binding->scene->work_ram_high[0x82d1b] == 11;
                        for (int i = 0; good && i < 3; ++i)
                            good = nexus_v1_title_session_step_frame_with_input(title, &scene_state,
                                1, 0, 0, 0, 0, title_configuration_test_call, &count, &frame_result);
                        if (good) {
                            updated = title->scene_binding->scene->work_ram_high;
                            good = updated[0x79b50] == 0x85 && updated[0x79b58] == 0x83;
                            memcpy(config, updated, 0x100000u);
                            for (size_t i = 0; i < 64; ++i) config[0x79b50 + i * 8] = 0;
                            good = good && nexus_v1_title_session_update_from_work_ram(title,
                                config, 0x100000u, 1, &scene_state) &&
                                !nexus_v1_title_session_step_frame_with_input(title, &scene_state,
                                    1, 0, 0, 0, 0, NULL, NULL, &frame_result) &&
                                !memcmp(title->scene_binding->scene->work_ram_high,
                                    config, 0x100000u) &&
                                nexus_v1_title_session_step_frame_with_input(title, &scene_state,
                                    1, 0, 0, 0, 0, title_configuration_test_call, &count, &frame_result) &&
                                count == 1 && title->scene_binding->scene->work_ram_high[0x82d1b] == 4;
                            if (good) {
                                memset(config + 0x82d18, 0, 4); config[0x82d1b] = 10;
                                memset(config + 0x82d28, 0, 4); config[0x82d2b] = 1;
                                good = nexus_v1_title_session_update_from_work_ram(title,
                                    config, 0x100000u, 1, &scene_state);
                                if (!good) fprintf(stderr, "State 10 fixture binding failed\n");
                                good = good && !nexus_v1_title_session_step_frame_with_input(title,
                                        &scene_state, 1, 0, 0, 0, 0, NULL, NULL, &frame_result) &&
                                    !memcmp(title->scene_binding->scene->work_ram_high,
                                        config, 0x100000u) &&
                                    nexus_v1_title_session_step_frame_with_input(title,
                                        &scene_state, 1, 0, 0, 0, 0,
                                        title_configuration_test_call, &count, &frame_result) &&
                                    count == 2 &&
                                    title->scene_binding->scene->work_ram_high[0x82d1b] == 9 &&
                                    title->scene_binding->scene->work_ram_high[0x79b50] == 0x85;
                                if (!good) fprintf(stderr, "State 10 dispatch failed count=%d state=%u queue=%u\n",
                                    count, title->scene_binding->scene->work_ram_high[0x82d1b],
                                    title->scene_binding->scene->work_ram_high[0x79b50]);
                            }
                            if (good) {
                                int effects = 0;
                                memset(config + 0x82d18, 0, 4); config[0x82d1b] = 5;
                                memset(config + 0x80af6, 0, 2);
                                good = nexus_v1_title_session_update_from_work_ram(title,
                                    config, 0x100000u, 1, &scene_state) &&
                                    !nexus_v1_title_session_step_frame_with_input(title,
                                        &scene_state, 1, 0, 0, 0, 0, NULL, NULL, &frame_result) &&
                                    !memcmp(title->scene_binding->scene->work_ram_high,
                                        config, 0x100000u) &&
                                    nexus_v1_title_session_step_frame_with_input(title,
                                        &scene_state, 1, 0, 0, 0, 0,
                                        title_state5_test_call, &effects, &frame_result) &&
                                    effects == 2 &&
                                    title->scene_binding->scene->work_ram_high[0x82d1b] == 6 &&
                                    title->scene_binding->scene->work_ram_high[0x7983f] == 1;
                            }
                            if (good) {
                                /* State 6 must retain intermediate fade frames. */
                                updated = title->scene_binding->scene->work_ram_high;
                                good = updated[0x80af0] == 0xff && updated[0x80af1] == 4 &&
                                    nexus_v1_title_session_step_frame_with_input(title,
                                        &scene_state, 1, 0, 0, 0, 0, NULL, NULL, &frame_result);
                                if (good) {
                                    updated = title->scene_binding->scene->work_ram_high;
                                    good = updated[0x82d1b] == 6 && updated[0x80af1] == 8 &&
                                        updated[0x80af7] == 1;
                                    memcpy(config, updated, 0x100000u);
                                    config[0x80af0] = 0xff; config[0x80af1] = 0xfc;
                                    memset(config + 0x7987c, 0, 4); config[0x7987f] = 2;
                                    good = good && nexus_v1_title_session_update_from_work_ram(title,
                                        config, 0x100000u, 1, &scene_state) &&
                                        nexus_v1_title_session_step_frame_with_input(title,
                                            &scene_state, 1, 0, 0, 0, 0, NULL, NULL, &frame_result) &&
                                        title->scene_binding->scene->work_ram_high[0x82d1b] == 7 &&
                                        title->scene_binding->scene->work_ram_high[0x80af7] == 2;
                                }
                            }
                            if (good) {
                                /* The last mode-two step reaches its signed goal. */
                                memcpy(config, title->scene_binding->scene->work_ram_high, 0x100000u);
                                config[0x80af0] = 0xff; config[0x80af1] = 9;
                                for (size_t i = 0; i < 64; ++i) {
                                    config[0x792ec + i * 8] = 0xff;
                                    config[0x792ed + i * 8] = 0xff;
                                }
                                good = nexus_v1_title_session_update_from_work_ram(title,
                                    config, 0x100000u, 1, &scene_state) &&
                                    nexus_v1_title_session_step_frame_with_input(title,
                                        &scene_state, 1, 0, 0, 0, 0, NULL, NULL, &frame_result) &&
                                    title->scene_binding->scene->work_ram_high[0x82d1b] == 0 &&
                                    title->scene_binding->scene->work_ram_high[0x80af1] == 1 &&
                                    title->scene_binding->scene->work_ram_high[0x80af7] == 0;
                            }
                            if (good) {
                                memset(config + 0x82d18, 0, 4); config[0x82d1b] = 6;
                                memset(config + 0x7987c, 0, 4); config[0x7987f] = 2;
                                memset(config + 0x80af6, 0, 2);
                                good = nexus_v1_title_session_update_from_work_ram(title,
                                    config, 0x100000u, 1, &scene_state) &&
                                    nexus_v1_title_session_step_frame_with_input(title,
                                        &scene_state, 1, 0, 0, 0, 0, NULL, NULL, &frame_result) &&
                                    title->scene_binding->scene->work_ram_high[0x82d1b] == 7 &&
                                    title->scene_binding->scene->work_ram_high[0x80af7] == 2;
                            }
                            if (good) {
                                memset(config + 0x82d18, 0, 4); config[0x82d1b] = 7;
                                memset(config + 0x80af6, 0, 2);
                                for (size_t i = 0; i < 64; ++i) {
                                    config[0x792ec + i * 8] = 0xff;
                                    config[0x792ed + i * 8] = 0xff;
                                }
                                good = nexus_v1_title_session_update_from_work_ram(title,
                                    config, 0x100000u, 1, &scene_state) &&
                                    nexus_v1_title_session_step_frame_with_input(title,
                                        &scene_state, 1, 0, 0, 0, 0, NULL, NULL, &frame_result) &&
                                    title->scene_binding->scene->work_ram_high[0x82d1b] == 0 &&
                                    title->scene_binding->scene->work_ram_high[0x792f0] == 32 &&
                                    title->scene_binding->scene->work_ram_high[0x792f1] == 39;
                            }
                        }
                    }
                    free(config);
                    if (!good) {
                        fprintf(stderr, "Nexus configuration state dispatch failed\n");
                        free(saved); goto done;
                    }
                }
                seed[0x82d1b] = 1;
                if (!nexus_v1_title_session_update_from_work_ram(title, seed, 0x100000u,
                        1, &scene_state)) { free(saved); goto done; }
            }
            {
                size_t size = (size_t)NEXUS_FB_W * NEXUS_FB_H * 4U, colored = 0;
                uint8_t *frame = malloc(size);
                if (!frame) { free(saved); goto done; }
                memset(frame, 0x5a, size);
                if (nexus_v1_title_session_render_scene(title, frame, size - 1) ||
                    frame[0] != 0x5a ||
                    !nexus_v1_title_session_render_scene(title, frame, size)) {
                    free(frame);
                    free(saved);
                    goto done;
                }
                for (size_t i = 0; i < size; i += 4) {
                    if (frame[i+3] != 255) { free(frame); free(saved); goto done; }
                    if (frame[i] || frame[i+1] || frame[i+2]) ++colored;
                }
                free(frame);
                if (!colored) { free(saved); goto done; }
            }
            if (!nexus_v1_title_session_step_zoom(title, &scene_state, 1, 37, &processed) || processed ||
                !nexus_v1_title_session_step_zoom(title, &scene_state, 1, 36, &processed) || !processed) {
                free(saved);
                goto done;
            }
            ram = title->scene_binding->scene->work_ram_high;
            processed = -1;
            if (ram[0x82d1b] != 1 || ram[0x82d3a] != 0x81 || ram[0x82d3b] != 0xd0 ||
                nexus_v1_title_session_step_zoom(title, &scene_state, UINT32_MAX, 32, &processed) ||
                processed != -1 || title->scene_binding->scene->work_ram_high != ram) {
                free(saved);
                goto done;
            }
            {
                Nexus_V1_TitleFrameResult frame_result;
                if (!nexus_v1_title_session_step_frame_with_input(title, &scene_state,
                        1, 0, 37, 0, 0, NULL, NULL, &frame_result) ||
                    frame_result.source_state != 1 || frame_result.processed ||
                    frame_result.zoom_processed) {
                    fprintf(stderr, "Nexus input-gated frame dispatch failed\n");
                    free(saved);
                    goto done;
                }
                if (!nexus_v1_title_session_step_frame_with_input(title, &scene_state,
                        1, 0, 32, 0, 0, NULL, NULL, &frame_result) || !frame_result.zoom_processed ||
                    !frame_result.state2.processed || frame_result.source_state != 1) {
                    fprintf(stderr, "Nexus zoom-frame dispatch failed\n");
                    free(saved);
                    goto done;
                }
                if (!nexus_v1_title_session_step_frame_with_input(title, &scene_state,
                        1, 0, 37, 0, 0, NULL, NULL, &frame_result) || frame_result.zoom_processed ||
                    !frame_result.state2.processed || frame_result.source_state != 2 ||
                    title->scene_binding->scene->work_ram_high[0x82d67] != 9) {
                    fprintf(stderr, "Nexus skipped-zoom dispatch failed\n");
                    free(saved);
                    goto done;
                }
            }
            ram = title->scene_binding->scene->work_ram_high;
            if (ram[0x82d1b] != 2 || ram[0x82d2e] || ram[0x82d2f] ||
                ram[0x80af7] != 3) {
                free(saved);
                goto done;
            }
            memcpy(seed, saved, 0x100000u);
        }
        memset(seed + 0x80af0, 0, 8);
        seed[0x80af1] = 8; seed[0x80af4] = 0xff; seed[0x80af5] = 0xfc;
        seed[0x80af7] = 3;
        memset(seed + 0x80c6c, 0, 4);
        memset(seed + 0x80c5c, 0, 4);
        memset(seed + 0x82694, 0, 48);
        memset(seed + 0x82d64, 0, 4); seed[0x82d67] = 3;
        if (!nexus_v1_title_session_update_from_work_ram(title, seed, 0x100000u, 1, menu)) {
            free(saved);
            goto done;
        }
        installed = 1;
        if (!nexus_v1_title_session_step_state2(title, menu, 1, 1, &result) ||
            !result.processed || result.sound_pending ||
            title->scene_binding->scene->work_ram_high[0x80af1] != 4 ||
            title->scene_binding->scene->work_ram_high[0x82d67] != 2) {
            free(saved);
            goto done;
        }
        {
            Nexus_V1_TitleSoundTransfer transfer;
            const uint8_t *ram;
            uint32_t table, source;
            /* The initial VDP2 map permits the first NBG1 transition. */
            memcpy(seed, saved, 0x100000u);
            memset(seed + 0x82d28, 0, 8);
            {
                TitleState2Calls calls = {title->scene_binding->dm,
                    title->scene_binding->dm_size, 0, 1, seed};
                Nexus_V1_TitleFrameResult frame;
                if (!nexus_v1_title_session_update_from_work_ram(title, seed, 0x100000u, 1, menu) ||
                    nexus_v1_title_session_step_frame_with_calls(title, menu, 1, 1, 0, 0,
                        title_state2_test_call, &calls, &frame) || calls.count != 1 ||
                    memcmp(title->scene_binding->scene->work_ram_high, seed, 0x100000u)) {
                    free(saved);
                    goto done;
                }
                calls.count = 0;
                calls.fail = 0;
                if (!nexus_v1_title_session_step_frame_with_calls(title, menu, 1, 1, 0, 0,
                        title_state2_test_call, &calls, &frame) || calls.count != 1 ||
                    !frame.processed || frame.state2.sound_pending ||
                    title->scene_binding->scene->work_ram_high[0x79810] != (seed[0x79810] ^ 0x80) ||
                    !nexus_v1_title_session_update_from_work_ram(title, seed, 0x100000u, 1, menu)) {
                    free(saved);
                    goto done;
                }
            }
            if (!nexus_v1_title_session_update_from_work_ram(title, seed, 0x100000u, 1, menu) ||
                !nexus_v1_title_session_step_state2(title, menu, 1, 1, &result) ||
                !result.processed || !result.sound_pending || result.sound_command != 1) {
                free(saved);
                goto done;
            }
            ram = title->scene_binding->scene->work_ram_high;
            table = ((uint32_t)ram[0x82d08] << 24) | ((uint32_t)ram[0x82d09] << 16) |
                    ((uint32_t)ram[0x82d0a] << 8) | ram[0x82d0b];
            if (table < 0x06000000u || table > 0x060ffff8u) {
                free(saved);
                goto done;
            }
            table -= 0x06000000u;
            source = ((uint32_t)ram[table+4] << 24) | ((uint32_t)ram[table+5] << 16) |
                     ((uint32_t)ram[table+6] << 8) | ram[table+7];
            if (source < 0x06000000u || source > 0x060fe3fcu ||
                !nexus_v1_title_session_sound_transfer(title, result.sound_command, &transfer) ||
                transfer.size != 0x1c00u || transfer.destination != 0x25e5c000u ||
                transfer.bytes != ram + (source - 0x06000000u) + 4u ||
                nexus_v1_title_session_sound_transfer(title, 5, &transfer)) {
                free(saved);
                goto done;
            }
        }
        memcpy(seed, saved, 0x100000u);
        free(saved);
    }
    if (!nexus_v1_title_session_update_from_work_ram(title, seed, 0x100000u, 1, menu))
        goto done;
    installed = 1;
    if (!nexus_v1_title_session_step_state2(title, menu, 1, 1, &result) ||
        !result.processed || result.sound_pending) goto done;
    {
        const uint8_t *ram = title->scene_binding->scene->work_ram_high;
        if (ram[0x82d1b] != 3 || ram[0x80af1] != 7 || ram[0x80af7] != 4 ||
            ram[0x96197] || ram[0x96199] || ram[0x9619b]) goto done;
    }
    /* The confirmation transition is published through the same owned scene. */
    memcpy(seed, title->scene_binding->scene->work_ram_high, 0x100000u);
    memset(seed + 0x82d18, 0, 4); seed[0x82d1b] = 12;
    memset(seed + 0x82d24, 0, 4);
    memset(seed + 0x82d54, 0, 4);
    if (!nexus_v1_title_session_update_from_work_ram(title, seed, 0x100000u, 1, menu))
        goto done;
    {
        Nexus_V1_TitleState12Plan plan;
        Nexus_V1_TitleFrameResult frame_result;
        /* An unsupported active fade must not publish the confirmation. */
        uint8_t saved_step = seed[0x80af5];
        seed[0x80af5] = 9;
        if (!nexus_v1_title_session_update_from_work_ram(title, seed, 0x100000u, 1, menu))
            goto done;
        memset(&plan, 0x5a, sizeof(plan));
        memset(&frame_result, 0x5a, sizeof(frame_result));
        if (nexus_v1_title_session_step_frame(title, menu, 1, 0, 0x800, 1, &frame_result) ||
            title->scene_binding->scene->work_ram_high[0x82d1b] != 12 ||
            title->scene_binding->scene->work_ram_high[0x80af5] != 9 ||
            ((const unsigned char *)&frame_result)[0] != 0x5a) goto done;
        seed[0x80af5] = saved_step;
        if (!nexus_v1_title_session_update_from_work_ram(title, seed, 0x100000u, 1, menu))
            goto done;
        if (!nexus_v1_title_session_step_frame(title, menu, 1, 0, 0x800, 1, &frame_result))
            goto done;
        plan = frame_result.state12;
        if (frame_result.source_state != 12 || !frame_result.processed ||
            !plan.processed || plan.count != 4 ||
            plan.events[0].call != 0x0601ec24U || plan.events[1].call != 0x0601ebceU ||
            plan.events[2].call != 0x06024b44U || plan.events[2].r4 != 18 ||
            plan.events[3].call != 0x06024226U ||
            title->scene_binding->scene->work_ram_high[0x82d1b] != 4 ||
            title->scene_binding->scene->work_ram_high[0x80af1] != 15) goto done;
        {
            TitleState12Calls calls = {0, 1};
            memset(seed + 0x7985c, 0, 4);
            memset(seed + 0x4be24, 0, 4);
            memset(seed + 0x79818, 0, 4); seed[0x7981b] = 7;
            memset(seed + 0x79810, 0x5a, 8);
            if (!nexus_v1_title_session_update_from_work_ram(title, seed, 0x100000u, 1, menu) ||
                nexus_v1_title_session_step_frame_with_calls(title, menu, 1, 0, 0x800, 1,
                    title_state12_test_call, &calls, &frame_result) || calls.count != 2 ||
                memcmp(title->scene_binding->scene->work_ram_high, seed, 0x100000u)) goto done;
            calls.count = 0; calls.fail = 0;
            if (!nexus_v1_title_session_step_frame_with_calls(title, menu, 1, 0, 0x800, 1,
                    title_state12_test_call, &calls, &frame_result) || calls.count != 2 ||
                frame_result.state12.count ||
                title->scene_binding->scene->work_ram_high[0x7981f] != 7 ||
                title->scene_binding->scene->work_ram_high[0x7981b] != 18 ||
                title->scene_binding->scene->work_ram_high[0x7983f] != 1 ||
                memcmp(title->scene_binding->scene->work_ram_high + 0x79810,
                    (const uint8_t[8]){0}, 8)) goto done;
        }
    }
    {
        Nexus_V1_TitleFrameResult frame_result;
        const uint8_t *ram;
        if (!nexus_v1_title_session_step_frame(title, menu, 1800, 0, 0, 0, &frame_result) ||
            frame_result.source_state != 4 || !frame_result.processed) goto done;
        ram = title->scene_binding->scene->work_ram_high;
        if (ram[0x82d26] != 7 || ram[0x82d27] != 9 || ram[0x64637] != 8 ||
            ram[0x82d1b] != 4 || ram[0x80af1] != 23) goto done;
    }
    {
        Nexus_V1_TitleState3Plan remaining;
        const uint8_t *ram;
        memcpy(seed, title->scene_binding->scene->work_ram_high, 0x100000u);
        memset(seed + 0x82d18, 0, 4); seed[0x82d1b] = 3;
        memset(seed + 0x80af0, 0, 8);
        seed[0x80af1] = 8; seed[0x80af4] = 0xff; seed[0x80af5] = 0xfc;
        seed[0x80af7] = 3;
        memset(seed + 0x80c6c, 0, 4);
        memset(seed + 0x80c5c, 0, 4);
        memset(seed + 0x82694, 0, 48);
        if (!nexus_v1_title_session_update_from_work_ram(title, seed, 0x100000u, 1, menu))
            goto done;
        for (unsigned tick = 0; tick < 2; ++tick) {
            Nexus_V1_TitleFrameResult frame_result;
            if (!nexus_v1_title_session_step_frame(title, menu, 1, 0, 0, 0, &frame_result) ||
                frame_result.source_state != 3 || !frame_result.processed) goto done;
            remaining = frame_result.state3;
            if (!remaining.processed || remaining.count) goto done;
            ram = title->scene_binding->scene->work_ram_high;
            if (ram[0x82d1b] != 3 || ram[0x80af1] != 4 - 4*tick ||
                ram[0x80af7] != (tick ? 0 : 3)) goto done;
        }
        if (!nexus_v1_title_session_step_state3(title, menu, &remaining) ||
            !remaining.processed || remaining.count != 0) goto done;
        ram = title->scene_binding->scene->work_ram_high;
        if (ram[0x80af1] != 252 || ram[0x80af5] != 0xfc || ram[0x80af7] != 3 ||
            ram[0x82d1b] != 12 || ram[0x82d24] || ram[0x82d25] ||
            ram[0x82d26] || ram[0x82d27] || ram[0x952f1] != 1 ||
            ram[0x952f5] != 1 || (ram[0x95311] & 1) ||
            ram[0x97403] != 4) goto done;
        for (unsigned i = 0; i < 8; ++i) if (ram[0x952e8 + i]) goto done;
        memcpy(seed, ram, 0x100000u);
        memset(seed + 0x80c6c, 0, 4);
        memset(seed + 0x80c5c, 0, 4);
        memset(seed + 0x82694, 0, 48);
        {
            int processed = 0;
            if (!nexus_v1_title_session_update_from_work_ram(title, seed, 0x100000u, 1, menu) ||
                !nexus_v1_title_session_advance_fade(title, menu, &processed) || !processed)
                goto done;
            ram = title->scene_binding->scene->work_ram_high;
            if (ram[0x80af1] != 248 || ram[0x80af7] != 3) goto done;
        }
        memcpy(seed, ram, 0x100000u);
        memset(seed + 0x82d18, 0, 4); seed[0x82d1b] = 3;
        seed[0x80af6] = seed[0x80af7] = 0;
        for (unsigned i = 0; i < 64; ++i) {
            seed[0x792ec + 8*i] = 0;
            seed[0x792ed + 8*i] = 0;
        }
        if (!nexus_v1_title_session_update_from_work_ram(title, seed, 0x100000u, 1, menu) ||
            !nexus_v1_title_session_step_state3(title, menu, &remaining) ||
            remaining.count != 1 || remaining.events[0].call != 0x06024084U ||
            remaining.events[0].r4 != 0x06046a64U || remaining.events[0].r5 != 0x2b3U)
            goto done;
        {
            TitleState2Calls calls = {title->scene_binding->dm,
                title->scene_binding->dm_size, 0, 1, NULL};
            Nexus_V1_TitleFrameResult frame;
            if (!nexus_v1_title_session_update_from_work_ram(title, seed, 0x100000u, 1, menu) ||
                nexus_v1_title_session_step_frame_with_calls(title, menu, 1, 0, 0, 0,
                    title_state3_test_call, &calls, &frame) || calls.count != 1 ||
                memcmp(title->scene_binding->scene->work_ram_high, seed, 0x100000u)) goto done;
            calls.count = 0;
            calls.fail = 0;
            if (!nexus_v1_title_session_step_frame_with_calls(title, menu, 1, 0, 0, 0,
                    title_state3_test_call, &calls, &frame) || calls.count != 1 ||
                !frame.processed || frame.state3.count ||
                title->scene_binding->scene->work_ram_high[0x79810] != (seed[0x79810] ^ 0x80))
                goto done;
        }
        /* State three has published the source NBG1 map. Exercise the
         * state-two switch back to that layer with diagnostic counters. */
        ram = title->scene_binding->scene->work_ram_high;
        memcpy(seed, ram, 0x100000u);
        memset(seed + 0x82d18, 0, 4); seed[0x82d1b] = 2;
        memset(seed + 0x82d28, 0, 8);
        memset(seed + 0x82d64, 0, 4);
        seed[0x80af6] = seed[0x80af7] = 0;
        {
            Nexus_V1_TitleFrameResult frame_result;
            if (!nexus_v1_title_session_update_from_work_ram(title, seed, 0x100000u, 1, menu) ||
                !nexus_v1_title_session_step_frame(title, menu, 1, 1, 0, 0, &frame_result) ||
                frame_result.source_state != 2 || !frame_result.processed) goto done;
            result = frame_result.state2;
            if (!result.processed || !result.sound_pending || result.sound_command != 1)
                goto done;
        }
        ram = title->scene_binding->scene->work_ram_high;
        if (ram[0x95299] != 2 || ram[0x80af7] != 3) goto done;
        {
            uint8_t *rgba = malloc((size_t)NEXUS_FB_W * NEXUS_FB_H * 4U);
            if (!rgba) goto done;
            if (!nexus_v1_title_session_render_menu(title, menu, rgba,
                    (size_t)NEXUS_FB_W * NEXUS_FB_H * 4U)) {
                free(rgba);
                goto done;
            }
            /* The initialized map points at the cleared character.
             * The back screen receives the active white color offset. */
            for (size_t i = 0; i < (size_t)NEXUS_FB_W * NEXUS_FB_H; ++i) {
                if (rgba[4*i] != 255 || rgba[4*i+1] != 255 ||
                    rgba[4*i+2] != 255 || rgba[4*i+3] != 255) {
                    free(rgba);
                    goto done;
                }
            }
            /* Exercise the remaining normal-layer combinations with the
             * authenticated title resources and the current menu state. */
            memcpy(seed, ram, 0x100000u);
            for (unsigned mask = 0; mask <= 7; ++mask) {
                if (mask != 0 && mask != 4 && mask != 5 && mask != 6 && mask != 7) continue;
                seed[0x95299] = (uint8_t)mask;
                if (!nexus_v1_title_session_update_from_work_ram(title, seed, 0x100000u, 1, menu) ||
                    !nexus_v1_title_session_render_menu(title, menu, rgba,
                        (size_t)NEXUS_FB_W * NEXUS_FB_H * 4U)) {
                    free(rgba);
                    goto done;
                }
            }
            seed[0x95299] = 2;
            if (!nexus_v1_title_session_update_from_work_ram(title, seed, 0x100000u, 1, menu)) {
                free(rgba);
                goto done;
            }
            free(rgba);
        }
    }
    ok = 1;
done:
    if (installed && !nexus_v1_title_session_update_from_work_ram(
            title, original, 0x100000u, 1, menu)) ok = 0;
    free(seed);
    free(original);
    return ok;
}

int main(int argc, char **argv)
{
    static M11_GameViewState view;
    static unsigned char pixels[320 * 224 * 4];
    M11_GameLaunchSpec spec = {0};
    const char *directory = getenv("FIRESTAFF_NEXUS_LAUNCHER_FIXTURE_DIR");
    const char *capture = getenv("FIRESTAFF_NEXUS_GAMEPLAY_CAPTURE_DIR");
    unsigned heading;
    int click_x = -1, click_y = -1;
    int frame;
    int title_only = argc == 2 && !strcmp(argv[1], "--title-session-only");
    int source_title_only = argc == 2 && !strcmp(argv[1], "--source-title-only");
    if (!directory || !*directory || (!title_only && !source_title_only && (!capture || !*capture))) return 77;
    if (title_only && !getenv("FIRESTAFF_NEXUS_TITLE_CAPTURE_DIR")) return 77;
    spec.title = "Dungeon Master Nexus";
    spec.gameId = "nexus";
    spec.dataDir = directory;
    spec.debugStartup = 1;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec)) {
        fprintf(stderr, "Nexus retail startup failed\n");
        return 1;
    }
    for (frame = 0; frame < 10000 &&
         !nexus_title_full_boot_start_ready(view.nexusState.title_frame); ++frame)
        M11_GameView_AdvanceIdleTick(&view);
    if (source_title_only) {
        if (!view.nexusEngine || !view.nexusEngine->startup_title_source_scene_ready ||
            view.nexusEngine->startup_title_vdp_capture_verified ||
            !view.nexusTitleScreen || !((Nexus_TitleScreen *)view.nexusTitleScreen)->owned_scene_session ||
            !nexus_v1_title_render_boot_rgba(view.nexusTitleScreen,
                view.nexusState.title_frame, pixels, sizeof(pixels))) {
            fprintf(stderr, "Nexus source bootstrap title failed\n");
            M11_GameView_Shutdown(&view);
            return 24;
        }
    }
    if (getenv("FIRESTAFF_NEXUS_TITLE_CAPTURE_DIR") &&
        !nexus_v1_title_render_boot_rgba(view.nexusTitleScreen,
            view.nexusState.title_frame, pixels, sizeof(pixels))) {
        fprintf(stderr, "Nexus source title prompt failed\n");
        M11_GameView_Shutdown(&view);
        return 13;
    }
    if (!nexus_title_full_boot_start_ready(view.nexusState.title_frame) ||
        M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACTION) != M11_GAME_INPUT_REDRAW ||
        !view.nexusState.retail_title_menu.menu_active ||
        view.nexusState.retail_title_menu.selection != NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME) {
        fprintf(stderr, "Nexus retail title menu did not open at frame %d\n", frame);
        M11_GameView_Shutdown(&view);
        return 2;
    }
    if (source_title_only) {
        int first = nexus_v1_retail_title_menu_render_native_rgba(view.nexusTitleScreen,
            &view.nexusState.retail_title_menu, 0, pixels, sizeof(pixels));
        static unsigned char previous[sizeof(pixels)];
        memcpy(previous, pixels, sizeof(previous));
        int input = M11_GameView_HandleInput(&view, M12_MENU_INPUT_DOWN);
        int second = nexus_v1_retail_title_menu_render_native_rgba(view.nexusTitleScreen,
            &view.nexusState.retail_title_menu, 0, pixels, sizeof(pixels));
        int ok = first && input == M11_GAME_INPUT_REDRAW && second &&
            memcmp(previous, pixels, sizeof(pixels)) != 0 &&
            M11_GameView_HandleInput(&view, M12_MENU_INPUT_DOWN) == M11_GAME_INPUT_REDRAW &&
            M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT) == M11_GAME_INPUT_REDRAW &&
            view.nexusState.retail_title_menu.configuration_active &&
            nexus_v1_retail_title_menu_render_native_rgba(view.nexusTitleScreen,
                &view.nexusState.retail_title_menu, 0, pixels, sizeof(pixels));
        if (!ok) fprintf(stderr, "Source menu first=%d input=%d second=%d\n", first, input, second);
        M11_GameView_Shutdown(&view);
        if (!ok) fprintf(stderr, "Nexus source title menu failed\n");
        return ok ? 0 : 25;
    }
    if (getenv("FIRESTAFF_NEXUS_INTERNAL_BKR") && getenv("FIRESTAFF_NEXUS_CARTRIDGE_BKR")) {
        static unsigned char indexed[320 * 224];
        int nonzero = 0;
        if (M11_GameView_HandleInput(&view, M12_MENU_INPUT_DOWN) != M11_GAME_INPUT_REDRAW ||
            M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT) != M11_GAME_INPUT_REDRAW ||
            !view.nexusBkrMenu) goto backup_failed;
        memset(indexed, 0, sizeof(indexed));
        M11_GameView_Draw(&view, indexed, 320, 224);
        for (size_t i = 0; i < sizeof(indexed); ++i) nonzero |= indexed[i];
        if (!nonzero ||
            M11_GameView_AdvanceIdleTick(&view) != M11_GAME_INPUT_REDRAW ||
            M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT) != M11_GAME_INPUT_REDRAW ||
            !view.nexusState.title_active ||
            M11_GameView_HandleInput(&view, M12_MENU_INPUT_BACK) != M11_GAME_INPUT_REDRAW ||
            M11_GameView_HandlePointerMove(&view, 300, 184) != M11_GAME_INPUT_REDRAW ||
            M11_GameView_HandlePointer(&view, 300, 184, 1) != M11_GAME_INPUT_REDRAW ||
            M11_GameView_HandlePointer(&view, 200, 80, 1) != M11_GAME_INPUT_REDRAW ||
            !view.nexusState.title_active ||
            M11_GameView_HandleInput(&view, M12_MENU_INPUT_BACK) != M11_GAME_INPUT_REDRAW ||
            M11_GameView_HandleInput(&view, M12_MENU_INPUT_BACK) != M11_GAME_INPUT_REDRAW ||
            view.nexusBkrMenu ||
            M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP) != M11_GAME_INPUT_REDRAW)
            goto backup_failed;
    }
    if (getenv("FIRESTAFF_NEXUS_TITLE_CAPTURE_DIR")) {
        static unsigned char previous[sizeof(pixels)];
        Nexus_TitleScreen *title = view.nexusTitleScreen;
        struct Nexus_V1_TitleSession *session = title ? title->owned_scene_session : NULL;
        if (!title || !title->owned_scene_session ||
            nexus_v1_title_capture_install(title, view.nexusEngine, "/nonexistent-nexus-capture") ||
            title->owned_scene_session != session ||
            !nexus_v1_retail_title_menu_render_native_rgba(title,
                &view.nexusState.retail_title_menu, 0, pixels, sizeof(pixels))) {
            fprintf(stderr, "Nexus source title menu failed\n");
            M11_GameView_Shutdown(&view);
            return 9;
        }
        if (!verify_title_state2_session(title, &view.nexusState.retail_title_menu)) {
            fprintf(stderr, "Nexus title state-two session update failed\n");
            M11_GameView_Shutdown(&view);
            return 23;
        }
        if (title_only) {
            puts("PASS: Nexus owned title session and live resource checks");
            M11_GameView_Shutdown(&view);
            return 0;
        }
        {
            Nexus_V1_RetailTitleMenuState same_frame = view.nexusState.retail_title_menu;
            static unsigned char reference[sizeof(pixels)];
            memcpy(previous, pixels, sizeof(previous));
            ++same_frame.marker_clock.timer;
            if (!nexus_v1_retail_title_menu_render_native_rgba(title, &same_frame,
                    0, pixels, sizeof(pixels)) ||
                memcmp(previous, pixels, sizeof(pixels)) ||
                !nexus_v1_title_host_render_menu(title, &same_frame,
                    reference, sizeof(reference)) ||
                memcmp(reference, pixels, sizeof(pixels))) {
                fprintf(stderr, "Nexus cached title differs from source rendering\n");
                M11_GameView_Shutdown(&view);
                return 20;
            }
            if (!nexus_v1_title_session_update_from_work_ram(title,
                    title->scene_binding->scene->work_ram_high,
                    title->scene_binding->scene->work_ram_size, 1, &same_frame) ||
                !nexus_v1_retail_title_menu_render_native_rgba(title, &same_frame,
                    0, pixels, sizeof(pixels)) ||
                !nexus_v1_title_host_render_menu(title, &same_frame,
                    reference, sizeof(reference)) ||
                memcmp(reference, pixels, sizeof(pixels))) {
                fprintf(stderr, "Nexus title cache failed after RAM publication\n");
                M11_GameView_Shutdown(&view);
                return 21;
            }
            {
                Nexus_V1_TitleHostBinding *host = title->scene_binding;
                Nexus_V1_SceneCamera input_camera, output_camera;
                Nexus_V1_SceneWindow output_window;
                Nexus_V1_TitleMenuPublication output_publication;
                if (!nexus_v1_title_session_update_from_work_ram(title,
                        host->scene->work_ram_high, host->scene->work_ram_size, 1, &same_frame)) {
                    M11_GameView_Shutdown(&view);
                    return 24;
                }
                {
                    static unsigned char indexed[320 * 200];
                    Nexus_V1_SceneWindow before_window = host->window;
                    Nexus_V1_TitleMenuPublication before_publication = host->native_publication;
                    input_camera = host->camera;
                    M11_GameView_Draw(&view, indexed, 320, 200);
                    if (memcmp(&input_camera, &host->camera, sizeof(input_camera)) ||
                        memcmp(&before_window, &host->window, sizeof(before_window)) ||
                        memcmp(&before_publication, &host->native_publication, sizeof(before_publication))) {
                        fprintf(stderr, "Indexed title draw advanced native presentation state\n");
                        M11_GameView_Shutdown(&view);
                        return 25;
                    }
                }
                if (!nexus_v1_retail_title_menu_render_native_rgba(title, &same_frame,
                        0, pixels, sizeof(pixels))) {
                    M11_GameView_Shutdown(&view);
                    return 24;
                }
                memcpy(previous, pixels, sizeof(previous));
                output_camera = host->camera;
                output_window = host->window;
                output_publication = host->native_publication;
                host->camera = input_camera;
                memset(&host->window, 0, sizeof(host->window));
                memset(&host->native_publication, 0, sizeof(host->native_publication));
                if (!nexus_v1_retail_title_menu_render_native_rgba(title, &same_frame,
                        0, pixels, sizeof(pixels)) ||
                    memcmp(previous, pixels, sizeof(pixels)) ||
                    memcmp(&output_camera, &host->camera, sizeof(output_camera)) ||
                    memcmp(&output_window, &host->window, sizeof(output_window)) ||
                    memcmp(&output_publication, &host->native_publication, sizeof(output_publication))) {
                    fprintf(stderr, "Nexus cached title output state differs\n");
                    M11_GameView_Shutdown(&view);
                    return 24;
                }
            }
            same_frame.menu_active = 0;
            memcpy(previous, pixels, sizeof(previous));
            if (nexus_v1_retail_title_menu_render_native_rgba(title, &same_frame,
                    0, pixels, sizeof(pixels)) ||
                memcmp(previous, pixels, sizeof(pixels))) {
                fprintf(stderr, "Nexus title cache accepted an inactive menu\n");
                M11_GameView_Shutdown(&view);
                return 22;
            }
        }
        memcpy(previous, pixels, sizeof(previous));
        if (M11_GameView_HandleInput(&view, M12_MENU_INPUT_DOWN) != M11_GAME_INPUT_REDRAW ||
            !nexus_v1_retail_title_menu_render_native_rgba(title,
                &view.nexusState.retail_title_menu, 0, pixels, sizeof(pixels)) ||
            !memcmp(previous, pixels, sizeof(previous)) ||
            M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP) != M11_GAME_INPUT_REDRAW ||
            view.nexusState.retail_title_menu.selection != NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME) {
            fprintf(stderr, "Nexus source title menu selection failed\n");
            M11_GameView_Shutdown(&view);
            return 10;
        }
        if (M11_GameView_HandleInput(&view, M12_MENU_INPUT_DOWN) != M11_GAME_INPUT_REDRAW ||
            M11_GameView_HandleInput(&view, M12_MENU_INPUT_DOWN) != M11_GAME_INPUT_REDRAW ||
            M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACTION) != M11_GAME_INPUT_REDRAW ||
            !view.nexusState.retail_title_menu.configuration_active ||
            !nexus_v1_retail_title_menu_render_native_rgba(title,
                &view.nexusState.retail_title_menu, 0, pixels, sizeof(pixels)) ||
            !title_configuration_rejects_bad_maps(title, &view.nexusState.retail_title_menu) ||
            !title_prompt_reconstructs_maps(title) ||
            M11_GameView_HandleInput(&view, M12_MENU_INPUT_BACK) != M11_GAME_INPUT_REDRAW ||
            view.nexusState.retail_title_menu.configuration_active ||
            M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP) != M11_GAME_INPUT_REDRAW ||
            M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP) != M11_GAME_INPUT_REDRAW) {
            fprintf(stderr, "Nexus source configuration menu failed\n");
            M11_GameView_Shutdown(&view);
            return 12;
        }
        if (title->retail_menu_layout_valid) {
            size_t i;
            for (i = 0; i < NEXUS_V1_TITLE_MENU_SPRITE_COUNT; ++i) {
                const Nexus_V1_TitleMenuLayoutSprite *sprite =
                    &title->retail_menu_layout[NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME][i];
                Nexus_V1_RetailTitleMenuState probe = view.nexusState.retail_title_menu;
                Nexus_V1_RetailTitleMenuResult result =
                    nexus_v1_retail_title_menu_select_layout_pointer(&probe,
                        title->retail_menu_layout[NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME],
                        NEXUS_V1_TITLE_MENU_SPRITE_COUNT, sprite->x + 1, sprite->y + 1);
                if ((result == NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNCHANGED ||
                     result == NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED) &&
                    probe.selection == NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME) {
                    click_x = sprite->x + 1; click_y = sprite->y + 1;
                    break;
                }
            }
        }
        if (click_x < 0) {
            fprintf(stderr, "Nexus source New Game hit target unavailable\n");
            M11_GameView_Shutdown(&view);
            return 11;
        }
    }
    {
        Nexus_V1_HudSceneInput hud = {0};
        if (!nexus_v1_engine_hud_bind_resources(view.nexusEngine, &hud)) {
            fprintf(stderr, "Nexus retail HUD resources unavailable. Use a complete "
                "retail directory with verified STABG.BIN and FACE.BIN.\n");
            M11_GameView_Shutdown(&view);
            return 24;
        }
    }
    if ((click_x >= 0 ? M11_GameView_HandlePointer(&view, click_x, click_y, 1) :
         M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACTION)) != M11_GAME_INPUT_REDRAW ||
        view.nexusState.title_active || !view.nexusEngine ||
        !view.nexusEngine->viewport ||
        !nexus_viewport_source_scene_ready(view.nexusEngine->viewport)) {
        fprintf(stderr, "Nexus retail New Game did not publish a ready scene\n");
        M11_GameView_Shutdown(&view);
        return 3;
    }
    memset(pixels, 0, sizeof(pixels));
    if (!nexus_viewport_compose_native_rgba(view.nexusEngine->viewport,
            &view.nexusEngine->ui, 0, -1, pixels, sizeof(pixels))) {
        fprintf(stderr, "Nexus native viewport presentation failed\n");
        M11_GameView_Shutdown(&view);
        return 4;
    }
    for (frame = 0; frame < (int)sizeof(pixels); ++frame)
        if (frame % 4 != 3 && pixels[frame]) break;
    if (frame == (int)sizeof(pixels)) {
        fprintf(stderr, "Nexus retail viewport was blank\n");
        M11_GameView_Shutdown(&view);
        return 4;
    }
    /* The source-capture New Game route can start before a host party is
     * selected. Camera input must reach the pose owner in this state too. */
    heading = view.nexusEngine->game.saturn_live_heading;
    if (view.nexusEngine->champions.party_count != 0 ||
        M11_GameView_HandleInput(&view, M12_MENU_INPUT_TURN_LEFT) != M11_GAME_INPUT_REDRAW ||
        view.nexusEngine->game.saturn_live_heading == heading) {
        fprintf(stderr, "Nexus source camera input before recruitment failed\n");
        M11_GameView_Shutdown(&view);
        return 5;
    }
    heading = view.nexusEngine->game.saturn_live_heading;
    if (view.nexusEngine->champions.party_count != 0 ||
        nexus_v1_champion_recruit(&view.nexusEngine->champions, 0) < 0 ||
        M11_GameView_HandleInput(&view, M12_MENU_INPUT_TURN_RIGHT) != M11_GAME_INPUT_REDRAW ||
        view.nexusEngine->game.saturn_live_heading == heading) {
        fprintf(stderr, "Nexus keyboard gameplay transition failed\n");
        M11_GameView_Shutdown(&view);
        return 5;
    }
    nexus_viewport_render(view.nexusEngine->viewport, view.nexusEngine);
    if (!nexus_viewport_source_scene_ready(view.nexusEngine->viewport)) {
        fprintf(stderr, "Nexus recruited party viewport failed\n");
        M11_GameView_Shutdown(&view);
        return 6;
    }
    if (view.nexusEngine->hud_hit_rect_count != NEXUS_HIT_RECT_COUNT) {
        fprintf(stderr, "Nexus retail movement pad is unavailable\n");
        M11_GameView_Shutdown(&view);
        return 7;
    } else {
        const Nexus_HitRect *pad = &view.nexusEngine->hud_hit_rects[NEXUS_HIT_MOVEMENT_PAD];
        int x = pad->x1 + (pad->x2 - pad->x1) * 5 / 6;
        int y = pad->y1 + (pad->y2 - pad->y1) / 4;
        heading = view.nexusEngine->game.saturn_live_heading;
        if (M11_GameView_HandlePointer(&view, x, y, 1) != M11_GAME_INPUT_REDRAW ||
            view.nexusEngine->game.saturn_live_heading == heading) {
            fprintf(stderr, "Nexus mouse movement failed\n");
            M11_GameView_Shutdown(&view);
            return 8;
        }
    }
    {
        static unsigned char previous[sizeof(pixels)];
        int slot;
        size_t i;
        for (slot = 1; slot < 4; ++slot) {
            if (nexus_v1_champion_recruit(&view.nexusEngine->champions, slot) != slot) {
                fprintf(stderr, "Nexus retail party recruitment fixture failed\n");
                M11_GameView_Shutdown(&view);
                return 14;
            }
        }
        nexus_viewport_render(view.nexusEngine->viewport, view.nexusEngine);
        if (!nexus_viewport_source_scene_ready(view.nexusEngine->viewport) ||
            !nexus_viewport_compose_native_rgba(view.nexusEngine->viewport,
                &view.nexusEngine->ui, 4, 0, pixels, sizeof(pixels))) {
            M11_GameView_Shutdown(&view);
            return 15;
        }
        for (slot = 1; slot <= 4; ++slot) {
            int changed = 0;
            memcpy(previous, pixels, sizeof(previous));
            if (M11_GameView_HandleInput(&view, M12_MENU_INPUT_CYCLE_CHAMPION) !=
                    M11_GAME_INPUT_REDRAW ||
                view.nexusEngine->champions.leader_index != slot % 4) {
                fprintf(stderr, "Nexus keyboard leader cycle failed at %d\n", slot);
                M11_GameView_Shutdown(&view);
                return 16;
            }
            nexus_viewport_render(view.nexusEngine->viewport, view.nexusEngine);
            if (!nexus_viewport_source_scene_ready(view.nexusEngine->viewport) ||
                !nexus_viewport_compose_native_rgba(view.nexusEngine->viewport,
                    &view.nexusEngine->ui, 4, slot % 4, pixels, sizeof(pixels))) {
                M11_GameView_Shutdown(&view);
                return 17;
            }
            for (i = 0; i < 320U * 224U; ++i) {
                size_t x = i % 320U, y = i / 320U;
                if (memcmp(previous + i * 4U, pixels + i * 4U, 4U)) {
                    if (y >= 48U || x < 8U || x >= 272U) {
                        fprintf(stderr, "Nexus leader cycle changed scene pixel %zu\n", i);
                        M11_GameView_Shutdown(&view);
                        return 18;
                    }
                    changed = 1;
                }
            }
            if (!changed) {
                fprintf(stderr, "Nexus leader cycle did not change HUD\n");
                M11_GameView_Shutdown(&view);
                return 19;
            }
        }
    }
    M11_GameView_Shutdown(&view);
    puts("Nexus retail debug title, menu and New Game viewport passed");
    return 0;
backup_failed:
    fprintf(stderr, "Nexus retail backup menu host integration failed\n");
    M11_GameView_Shutdown(&view);
    return 23;
}
