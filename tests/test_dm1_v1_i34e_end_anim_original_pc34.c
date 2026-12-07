/* Optional original-media control/resource test. This is no actual display,
 * PIT/audio backend, independent decoder or natural ending parity claim. */
#include "asset_find_by_hash.h"
#include "csb_v1_fmtowns_anm.h"
#include "dm1_v1_i34e_end_anim_pc34.h"
#include "firestaff_x68k_media_receipt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr)                                                            \
    do {                                                                       \
        if (!(expr)) {                                                         \
            fprintf(stderr, "FAIL line%d: %s\n", __LINE__, #expr);             \
            goto failed;                                                       \
        }                                                                      \
    } while (0)

static int known_end(const uint8_t *bytes, size_t size) {
    char digest[65];
    return size == 364196u &&
           firestaff_x68k_media_receipt_sha256_hex(bytes, size, digest,
                                                   sizeof(digest)) == 0 &&
           strcmp(digest, "b08c847af22f09617000f45f3699ac7b3e9090c8b4344eb3a3e4"
                          "984aa44b90d3") == 0;
}

int main(void) {
    const char *end_path = getenv("FIRESTAFF_DM1_I34E_END");
    const char *graphics_path = getenv("FIRESTAFF_DM1_I34E_GRAPHICS");
    const int has_end = end_path && end_path[0];
    const int has_graphics = graphics_path && graphics_path[0];
    uint8_t *script = NULL, *graphics = NULL;
    size_t script_size = 0, graphics_size = 0;
    DM1_V1I34EEndAnimPc34 state;
    DM1_V1I34EEndResourcesPc34 resources;
    DM1_V1I34EEndEventPc34 event;
    DM1_V1I34EEndPcmPc34 cached[7];
    unsigned registered = 0, frames = 0, sounds = 0, cues[7] = {0};
    unsigned events[DM1_V1_I34E_END_DONE + 1] = {0};
    static const unsigned expected_entries[7] = {685, 683, 673, 684,
                                                 709, 675, 702};
    static const size_t expected_counts[7] = {1506, 3107, 2267, 995,
                                              5953, 3970, 3009};
    static const unsigned expected_cues[7] = {7, 4, 10, 1, 4, 3, 14};
    uint8_t pixels[CSB_FMTOWNS_ANM_FRAME_PIXELS] = {0};
    char trace[900u * 32u + 2u], digest[65];
    size_t trace_size = 1u;
    int result;

    if (!has_end && !has_graphics) {
        puts("SKIP: set FIRESTAFF_DM1_I34E_END and FIRESTAFF_DM1_I34E_GRAPHICS"
             " to original loose files or archive::member paths");
        return 77;
    }
    if (!has_end || !has_graphics) {
        fputs("FAIL: configure both FIRESTAFF_DM1_I34E_END and "
              "FIRESTAFF_DM1_I34E_GRAPHICS\n", stderr);
        return 1;
    }
    /* Existing bounded virtual-member reader: no extraction or disk cache.
     * Authenticate the exact retained bytes, never a later reopened path. */
    CHECK(asset_read_path_alloc(end_path, &script, &script_size));
    CHECK(asset_read_path_alloc(graphics_path, &graphics, &graphics_size));
    CHECK(known_end(script, script_size));
    CHECK(graphics_size == 363417u &&
          asset_memory_matches_md5(graphics, graphics_size,
                                   "fa6b1aa29e191418713bf2cda93d962e"));
    CHECK(dm1_v1_i34e_end_resources_pc34_init(&resources, graphics,
                                              graphics_size));
    CHECK(dm1_v1_i34e_end_anim_pc34_init(&state, script, script_size, 100000u,
                                         1, 1, 0));
    trace[0] = '[';
    while ((result = dm1_v1_i34e_end_anim_pc34_next(&state, &event)) == 1) {
        CHECK(event.kind >= DM1_V1_I34E_END_RECORD &&
              event.kind <= DM1_V1_I34E_END_DONE);
        ++events[event.kind];
        if (event.kind == DM1_V1_I34E_END_RESOURCE) {
            CHECK(registered < 7u && event.resource_id == registered + 1u);
            CHECK(!event.signed_pcm && event.tag == 0x5444u &&
                  event.graphics_entry == expected_entries[registered]);
            CHECK(dm1_v1_i34e_end_resources_pc34_pcm(
                &resources, event.graphics_entry, &cached[registered]));
            CHECK(cached[registered].count == expected_counts[registered] &&
                  cached[registered].requested_rate == 5000u &&
                  cached[registered].timer_divisor == 238u &&
                  cached[registered].volume == 3u);
            ++registered;
        } else if (event.kind == DM1_V1_I34E_END_SOUND) {
            DM1_V1I34EEndPcmPc34 pcm;
            CHECK(event.resource_id >= 1u && event.resource_id <= registered);
            unsigned index = event.resource_id - 1u;
            CHECK(!event.signed_pcm &&
                  event.graphics_entry == expected_entries[index]);
            CHECK(dm1_v1_i34e_end_resources_pc34_pcm(
                &resources, event.graphics_entry, &pcm));
            CHECK(pcm.samples == cached[index].samples &&
                  pcm.count == cached[index].count &&
                  pcm.requested_rate == event.requested_rate &&
                  pcm.requested_rate == 5000u && pcm.timer_divisor == 238u &&
                  pcm.volume == event.volume && pcm.volume == 3u);
            ++cues[index];
            ++sounds;
        } else if (event.kind == DM1_V1_I34E_END_FRAME) {
            CHECK(frames < 900u && event.frame_index == frames + 1u);
            int written = snprintf(
                trace + trace_size, sizeof(trace) - trace_size, "%s[%zu, %u]",
                frames ? ", " : "", event.offset, (unsigned)event.attribute);
            CHECK(written > 0 && (size_t)written < sizeof(trace) - trace_size);
            trace_size += (size_t)written;
            CHECK(csb_v1_fmtowns_anm_decode_f8288(event.bytes, event.byte_count,
                                                  pixels, sizeof(pixels), 320u,
                                                  200u));
            for (size_t i = 0; i < sizeof(pixels); ++i)
                CHECK(pixels[i] < 16u);
            ++frames;
        }
    }
    CHECK(result == 0 && state.finished && !state.depth &&
          state.pending_jump == SIZE_MAX);
    CHECK(frames == 900u && sounds == 43u && registered == 7u &&
          state.transitions == 977u);
    for (unsigned i = 0; i < 7u; ++i)
        CHECK(cues[i] == expected_cues[i]);
    CHECK(events[DM1_V1_I34E_END_RECORD] == 977u &&
          events[DM1_V1_I34E_END_WAIT_COUNTER] == 900u &&
          events[DM1_V1_I34E_END_PALETTE_PL] == 3u &&
          events[DM1_V1_I34E_END_PALETTE_P8] == 3u &&
          events[DM1_V1_I34E_END_CURTAIN] == 908u &&
          events[DM1_V1_I34E_END_ERASE] == 2u &&
          events[DM1_V1_I34E_END_CLEAR] == 1u &&
          events[DM1_V1_I34E_END_DONE] == 1u);
    CHECK(trace_size < sizeof(trace));
    trace[trace_size++] = ']';
    CHECK(firestaff_x68k_media_receipt_sha256_hex(
              (const uint8_t *)trace, trace_size, digest, sizeof(digest)) == 0);
    CHECK(strcmp(digest, "d8b25f7f1f6da74c93350867396d156883c87a05738280234cd4e"
                         "dd136a9b427") == 0);
    CHECK(known_end(script, script_size));
    CHECK(asset_memory_matches_md5(graphics, graphics_size,
                                   "fa6b1aa29e191418713bf2cda93d962e"));
    free(graphics);
    free(script);
    puts("PASS original I34E END:900 frames/977 records/7 TD/43 SO; immutable"
         " retained media, exact frame trace, shared decoder, PCM divisor238");
    return 0;
failed:
    free(graphics);
    free(script);
    return 1;
}
