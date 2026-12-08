/* Real-media check for the CSB Amiga ENDA.DAT SO cue stream. */

#include "asset_find_by_hash.h"
#include "csb_v1_amiga_enda_dat.h"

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
