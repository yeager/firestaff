/* Real-media check for the CSB Amiga ENDA.DAT SO cue stream. */

#include "asset_find_by_hash.h"
#include "csb_v1_amiga_enda_dat.h"
#include "csb_v1_amiga_grf1.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
    uint8_t *mutated = NULL;
    uint8_t pixels[CSB_V1_AMIGA_GRF1_WIDTH * CSB_V1_AMIGA_GRF1_HEIGHT];
    uint32_t base_frames = 0u;
    uint32_t delta_frames = 0u;
    uint32_t distinct_adjacent_frames = 0u;
    uint64_t previous_frame_hash = 0u;
    size_t record_offset = 0u;
    size_t i;

    if (!path || !*path) {
        puts("skip: FIRESTAFF_CSB_AMIGA_ENDA is not set");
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
    puts("ok: CSB Amiga ENDA exposes three SO cues before its 8-play loop");
    return 0;
}
