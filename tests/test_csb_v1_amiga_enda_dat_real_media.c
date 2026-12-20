/* Real-media check for the CSB Amiga ENDA.DAT SO cue stream. */

#include "csb_test_media_fixture.h"
#include "asset_find_by_hash.h"
#include "csb_v1_amiga_enda_dat.h"
#include "csb_v1_amiga_enda_playback.h"
#include "csb_v1_amiga_grf1.h"
#include "csb_v1_amiga_enda_runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint32_t count;
    int valid;
} CSB_V1_AmigaEndaRuntimeSoundCheck;

static void check_runtime_sound(void *context,
                                const CSB_V1_AmigaEndaEvent *event)
{
    static const uint32_t offsets[3] = {43156u, 76452u, 80706u};
    CSB_V1_AmigaEndaRuntimeSoundCheck *check =
        (CSB_V1_AmigaEndaRuntimeSoundCheck *)context;
    if (!check || !event || check->count >= 3u ||
        event->record_offset != offsets[check->count] ||
        event->sound_data_index != 1u || event->sample_offset != 4008u ||
        event->sample_bytes != 3107u || event->left_volume != 0x44u ||
        event->right_volume != 0x4cu) {
        if (check) check->valid = 0;
        return;
    }
    ++check->count;
}

int main(void)
{
    static const uint32_t expected_offsets[3] = {43156u, 76452u, 80706u};
    static const uint32_t expected_deltas[3] = {103u, 166u, 244u};
    static const int16_t expected_periods[3] = {282, 114, 370};
    const char *path = getenv("FIRESTAFF_CSB_AMIGA_ENDA");
    char md5[33];
    uint8_t *data = NULL;
    size_t size = 0u;
    CSB_V1_AmigaEndaReceipt receipt;
    CSB_V1_AmigaEndaPlayback playback;
    CSB_V1_AmigaEndaPlayback timing_playback;
    CSB_V1_AmigaEndaEvent event;
    CSB_V1_AmigaEndaRuntime runtime;
    CSB_V1_AmigaEndaRuntimeSoundCheck runtime_sounds = {0u, 1};
    uint8_t *mutated = NULL;
    uint8_t pixels[CSB_V1_AMIGA_GRF1_WIDTH * CSB_V1_AMIGA_GRF1_HEIGHT];
    uint32_t base_frames = 0u;
    uint32_t delta_frames = 0u;
    uint32_t distinct_adjacent_frames = 0u;
    uint64_t previous_frame_hash = 0u;
    uint32_t playback_base_frames = 0u;
    uint32_t playback_delta_frames = 0u;
    uint32_t playback_sound_events = 0u;
    uint32_t playback_palette_events = 0u;
    uint32_t playback_total_vbl = 0u;
    uint32_t playback_events = 0u;
    size_t record_offset = 0u;
    size_t i;

    if (!csb_test_media_container_present(path)) {
        puts("skip: FIRESTAFF_CSB_AMIGA_ENDA original media is unavailable");
        return 77;
    }
    if (!asset_file_md5_hex(path, md5) ||
        strcmp(md5, "9f2b73ff73ad0032810d79021c900ca9") != 0 ||
        !asset_read_path_alloc(path, &data, &size) ||
        csb_v1_amiga_enda_dat_decode(data, size, &receipt) != 0) {
        free(data);
        fputs("FAIL: cannot decode authenticated CSB Amiga ENDA.DAT\n", stderr);
        return 1;
    }
    if (size != 91420u || receipt.record_count != 301u ||
        receipt.delta_count != 285u || receipt.sound_data_count != 2u ||
        receipt.sound_event_count != 3u || receipt.for_loop_count != 1u ||
        receipt.first_for_loop_attribute != 8u ||
        receipt.first_for_loop_offset != 90912u || !receipt.ended_with_do) {
        free(data);
        fputs("FAIL: unexpected CSB Amiga ENDA.DAT record inventory\n", stderr);
        return 1;
    }
    for (i = 0u; i < 3u; ++i) {
        const CSB_V1_AmigaEndaSoundEvent *event =
            &receipt.sound_events[i];
        if (event->record_offset != expected_offsets[i] ||
            event->preceding_delta_count != expected_deltas[i] ||
            event->sound_data_index != 1u || event->sample_offset != 4008u ||
            event->sample_bytes != 3107u || event->left_volume != 0x44u ||
            event->right_volume != 0x4cu ||
            event->period != expected_periods[i] ||
            data[event->sample_offset] != 0x00u ||
            data[event->sample_offset + 1u] != 0x09u) {
            free(data);
            fputs("FAIL: unexpected CSB Amiga ENDA.DAT SO cue\n", stderr);
            return 1;
        }
    }

    /* F1204/F1205 use the same GRF1 pixel decoder for EN and DL steps.
     * Exercise every physical image record in file order; loop-expanded
     * scheduling and palette presentation are a separate runtime owner. */
    while (record_offset + 6u <= size) {
        const uint8_t *step = data + record_offset;
        const size_t byte_count =
            ((size_t)step[2] << 8u) | step[3];
        const size_t payload_offset = record_offset + 6u;
        CSB_V1_AmigaGrf1FrameReceipt frame;
        CSB_V1_AmigaGrf1DeltaReceipt delta;
        size_t pixel;
        uint64_t hash = UINT64_C(1469598103934665603);

        if (byte_count > size - payload_offset) {
            free(data);
            fputs("FAIL: truncated CSB Amiga ENDA.DAT image record\n", stderr);
            return 1;
        }
        if (step[0] == 'E' && step[1] == 'N') {
            if (byte_count < 4u || !csb_v1_amiga_grf1_decode_base(
                    data + payload_offset,
                    size - payload_offset, pixels, sizeof(pixels),
                    &frame) || frame.width != CSB_V1_AMIGA_GRF1_WIDTH ||
                frame.height != CSB_V1_AMIGA_GRF1_HEIGHT ||
                frame.decoded_pixel_count != sizeof(pixels)) {
                free(data);
                fputs("FAIL: cannot decode CSB Amiga ENDA.DAT EN image\n", stderr);
                return 1;
            }
            ++base_frames;
        } else if (step[0] == 'D' && step[1] == 'L') {
            if (base_frames == 0u || byte_count < 4u ||
                !csb_v1_amiga_grf1_apply_delta(
                    data + payload_offset,
                    size - payload_offset, pixels, sizeof(pixels),
                    &delta) || delta.width != CSB_V1_AMIGA_GRF1_WIDTH ||
                delta.height != CSB_V1_AMIGA_GRF1_HEIGHT ||
                delta.decoded_pixel_count != sizeof(pixels)) {
                free(data);
                fputs("FAIL: cannot decode CSB Amiga ENDA.DAT DL image\n", stderr);
                return 1;
            }
            ++delta_frames;
        }
        if ((step[0] == 'E' && step[1] == 'N') ||
            (step[0] == 'D' && step[1] == 'L')) {
            for (pixel = 0u; pixel < sizeof(pixels); ++pixel) {
                hash ^= pixels[pixel];
                hash *= UINT64_C(1099511628211);
            }
            if (distinct_adjacent_frames == 0u || hash != previous_frame_hash)
                ++distinct_adjacent_frames;
            previous_frame_hash = hash;
        }
        record_offset = payload_offset + byte_count;
        if (step[0] == 'D' && step[1] == 'O') break;
    }
    if (record_offset != size || base_frames != 2u || delta_frames != 285u ||
        distinct_adjacent_frames < 2u) {
        free(data);
        fputs("FAIL: unexpected CSB Amiga ENDA.DAT image sequence\n", stderr);
        return 1;
    }

    /* F1190/F1191/F1192 use the first FO child as a one-time step, then
     * branch from the second child. ENDA's attribute-8 loop consequently
     * expands to 424 DL executions and 5,408 displayed VBLs. */
    if (!csb_v1_amiga_enda_playback_init(&playback, data, size)) {
        free(data);
        fputs("FAIL: cannot initialize bounded ENDA playback\n", stderr);
        return 1;
    }
    while (playback_events++ < 1000u) {
        const int result = csb_v1_amiga_enda_playback_advance(
            &playback, UINT16_MAX, &event);
        if (result < 0) {
            free(data);
            fputs("FAIL: ENDA playback rejected typed step flow\n", stderr);
            return 1;
        }
        if (result == 0) break;
        if (event.kind == CSB_V1_AMIGA_ENDA_EVENT_BASE_FRAME) {
            ++playback_base_frames;
            playback_total_vbl += event.duration_vbl;
        } else if (event.kind == CSB_V1_AMIGA_ENDA_EVENT_DELTA_FRAME) {
            ++playback_delta_frames;
            playback_total_vbl += event.duration_vbl;
        } else if (event.kind == CSB_V1_AMIGA_ENDA_EVENT_PALETTE) {
            ++playback_palette_events;
        } else if (event.kind == CSB_V1_AMIGA_ENDA_EVENT_SOUND) {
            const uint32_t cue = playback_sound_events;
            if (cue >= 3u || event.record_offset != expected_offsets[cue] ||
                event.sound_data_index != 1u || event.sample_offset != 4008u ||
                event.sample_bytes != 3107u || event.left_volume != 0x44u ||
                event.right_volume != 0x4cu ||
                event.period != expected_periods[cue]) {
                free(data);
                fputs("FAIL: playback changed an ENDA SO cue\n", stderr);
                return 1;
            }
            ++playback_sound_events;
        } else if (event.kind == CSB_V1_AMIGA_ENDA_EVENT_DONE) {
            break;
        }
    }
    if (event.kind != CSB_V1_AMIGA_ENDA_EVENT_DONE ||
        playback_base_frames != 2u || playback_delta_frames != 424u ||
        playback_sound_events != 3u || playback_palette_events != 3u ||
        playback_total_vbl != 5408u || playback.loop_depth != 0u ||
        playback_events >= 1000u) {
        free(data);
        fputs("FAIL: unexpected ENDA loop-expanded playback schedule\n", stderr);
        return 1;
    }

    if (!csb_v1_amiga_enda_playback_init(&timing_playback, data, size)) {
        free(data);
        fputs("FAIL: cannot initialize ENDA timing playback\n", stderr);
        return 1;
    }
    do {
        if (csb_v1_amiga_enda_playback_advance(
                &timing_playback, 0u, &event) != 1) {
            free(data);
            fputs("FAIL: ENDA did not emit its initial image frame\n", stderr);
            return 1;
        }
    } while (event.kind != CSB_V1_AMIGA_ENDA_EVENT_BASE_FRAME);
    if (event.record_offset != 7190u || event.duration_vbl != 80u ||
        csb_v1_amiga_enda_playback_advance(
            &timing_playback, 79u, &event) != 0 ||
        csb_v1_amiga_enda_playback_advance(
            &timing_playback, 1u, &event) != 1 ||
        event.kind != CSB_V1_AMIGA_ENDA_EVENT_DELTA_FRAME ||
        event.record_offset != 12786u || event.duration_vbl != 8u ||
        csb_v1_amiga_enda_playback_advance(
            &timing_playback, 7u, &event) != 0 ||
        csb_v1_amiga_enda_playback_advance(
            &timing_playback, 1u, &event) != 1 ||
        event.kind != CSB_V1_AMIGA_ENDA_EVENT_DELTA_FRAME) {
        free(data);
        fputs("FAIL: ENDA frame waits do not follow VBL attributes\n", stderr);
        return 1;
    }

    /* A delayed host tick must retain the 20 VBLs past the first frame.
     * The next zero-time call can then present the following 8-VBL frame. */
    if (!csb_v1_amiga_enda_playback_init(&timing_playback, data, size)) {
        free(data);
        return 1;
    }
    do {
        if (csb_v1_amiga_enda_playback_advance(
                &timing_playback, 0u, &event) != 1) {
            free(data);
            return 1;
        }
    } while (event.kind != CSB_V1_AMIGA_ENDA_EVENT_BASE_FRAME);
    if (csb_v1_amiga_enda_playback_advance(
            &timing_playback, 100u, &event) != 1 ||
        event.kind != CSB_V1_AMIGA_ENDA_EVENT_DELTA_FRAME ||
        timing_playback.pending_vbl != 20u ||
        csb_v1_amiga_enda_playback_advance(
            &timing_playback, 0u, &event) != 1 ||
        event.kind != CSB_V1_AMIGA_ENDA_EVENT_DELTA_FRAME ||
        timing_playback.pending_vbl != 12u) {
        free(data);
        fputs("FAIL: ENDA lost elapsed VBLs across frame boundaries\n", stderr);
        return 1;
    }

    /* F1186 executes between F1204/F1205 calls. A sound immediately
     * following a displayed frame must start before its VBlank delay ends. */
    {
        uint32_t elapsed = 0u;
        uint32_t steps;
        int saw_immediate_sound = 0;
        if (!csb_v1_amiga_enda_playback_init(&timing_playback, data, size)) {
            free(data);
            return 1;
        }
        for (steps = 0u; steps < 2000u; ++steps) {
            int result = csb_v1_amiga_enda_playback_advance(
                &timing_playback, elapsed, &event);
            elapsed = 0u;
            if (result < 0) break;
            if (result == 0) {
                elapsed = timing_playback.wait_vbl;
                continue;
            }
            if (event.kind == CSB_V1_AMIGA_ENDA_EVENT_SOUND &&
                timing_playback.wait_vbl != 0u) {
                saw_immediate_sound = 1;
                break;
            }
            if (event.kind == CSB_V1_AMIGA_ENDA_EVENT_DONE) break;
        }
        if (!saw_immediate_sound) {
            free(data);
            fputs("FAIL: ENDA SO must run before the next frame deadline\n",
                  stderr);
            return 1;
        }
    }

    if (!csb_v1_amiga_enda_runtime_init(&runtime, data, size) ||
        csb_v1_amiga_enda_runtime_advance(
            &runtime, 1u, check_runtime_sound, &runtime_sounds) != 1 ||
        runtime.base_frame_count != 1u || runtime.delta_frame_count != 0u ||
        runtime.palette_event_count != 1u || runtime.pixels[0] > 15u) {
        free(data);
        fputs("FAIL: ENDA runtime did not apply its first palette and frame\n",
              stderr);
        return 1;
    }
    {
        uint32_t ticks;
        int result = 0;
        for (ticks = 0u; ticks < 6000u && result != 2; ++ticks) {
            uint32_t previous_sounds = runtime_sounds.count;
            result = csb_v1_amiga_enda_runtime_advance(
                &runtime, 1u, check_runtime_sound, &runtime_sounds);
            if (runtime_sounds.count != previous_sounds &&
                (result != 1 || runtime.playback.wait_vbl != 8u)) {
                free(data);
                fputs("FAIL: ENDA SO must start with its preceding frame\n",
                      stderr);
                return 1;
            }
            if (result < 0) {
                free(data);
                fputs("FAIL: ENDA runtime rejected authentic playback\n",
                      stderr);
                return 1;
            }
        }
        if (result != 2 || !runtime.finished || runtime.base_frame_count != 2u ||
            runtime.delta_frame_count != 424u ||
            runtime.palette_event_count != 3u ||
            runtime.sound_event_count != 3u || runtime_sounds.count != 3u ||
            !runtime_sounds.valid || runtime.playback.loop_depth != 0u ||
            runtime.breakable) {
            free(data);
            fputs("FAIL: ENDA runtime changed source frames, cues, or timing\n",
                  stderr);
            return 1;
        }
    }

    /* F1181/F1206 stage the next palette; F1227 publishes it with the
     * next screen swap after the preceding frame's VBlank wait. ENDA's
     * second PL (offset 36888) follows a 104-VBL delta. */
    {
        uint8_t visible_palette[16][3];
        uint32_t ticks;
        int result = 0;
        int saw_staged = 0;
        int saw_presented = 0;
        if (!csb_v1_amiga_enda_runtime_init(&runtime, data, size) ||
            csb_v1_amiga_enda_runtime_advance(&runtime, 0u, NULL, NULL) != 1) {
            free(data);
            return 1;
        }
        memcpy(visible_palette, runtime.palette_rgb4, sizeof(visible_palette));
        for (ticks = 0u; ticks < 6000u; ++ticks) {
            result = csb_v1_amiga_enda_runtime_advance(
                &runtime, 1u, NULL, NULL);
            if (result < 0 || result == 2) break;
            if (runtime.palette_event_count == 2u && !saw_staged) {
                if (result != 0 ||
                    memcmp(visible_palette, runtime.palette_rgb4,
                           sizeof(visible_palette)) != 0) break;
                saw_staged = 1;
            } else if (saw_staged && result == 1) {
                saw_presented = memcmp(visible_palette, runtime.palette_rgb4,
                                       sizeof(visible_palette)) != 0;
                break;
            }
        }
        if (!saw_staged || !saw_presented) {
            free(data);
            fputs("FAIL: ENDA palette must change with the next screen swap\n",
                  stderr);
            return 1;
        }
    }

    /* Reject a cue that asks for an SD record absent from the source table. */
    mutated = (uint8_t *)malloc(size);
    if (!mutated) {
        free(data);
        fputs("FAIL: cannot allocate negative media fixture\n", stderr);
        return 1;
    }
    memcpy(mutated, data, size);
    mutated[43160u] = 0u;
    mutated[43161u] = 3u;
    if (csb_v1_amiga_enda_dat_decode(mutated, size, &receipt) == 0) {
        free(mutated);
        free(data);
        fputs("FAIL: invalid ENDA SO sound index was accepted\n", stderr);
        return 1;
    }
    free(mutated);
    free(data);
    puts("ok: CSB Amiga ENDA expands typed steps to 426 frames over 5,408 VBLs");
    return 0;
}
