#include "csb_v1_atari_st_animation_assets.h"
#include "csb_v1_atari_st_animation_discovery.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(condition, message) do { \
    if (condition) printf("PASS: %s\n", message); \
    else { printf("FAIL: %s\n", message); ++failures; } \
} while (0)

static uint8_t *read_file(const char *path, size_t *out_size)
{
    FILE *fp;
    long length;
    uint8_t *bytes;
    if (!path || !out_size || !(fp = fopen(path, "rb"))) return NULL;
    if (fseek(fp, 0L, SEEK_END) != 0 || (length = ftell(fp)) <= 0 ||
        fseek(fp, 0L, SEEK_SET) != 0 ||
        !(bytes = (uint8_t *)malloc((size_t)length)) ||
        fread(bytes, 1u, (size_t)length, fp) != (size_t)length) {
        fclose(fp);
        return NULL;
    }
    fclose(fp);
    *out_size = (size_t)length;
    return bytes;
}

static int test_atari_blit_bounds(const char *dat_path)
{
    uint8_t indexed[CSB_V1_ATARI_ST_ANIMATION_INDEXED_BYTES];
    uint8_t indexed_palette[16][3];
    /* ANIM.C F1798 case 6 uses a destination rectangle and a
     * separate source origin. Exercise both using authentic IMG1s. */
    static const uint8_t base_script[] = {
        0,3, 0,75, 0,3, 0,0, 0,5, 0,3, 0,0, 0,0,
        0,3, 0,7, 0,7, 0,1, 0,7, 0,7, 0,10, 0,1, 0,1
    };
    static const uint8_t source_script[] = {
        0,3, 0,36, 0,3, 0,0, 0,5, 0,3, 0,0, 0,0,
        0,3, 0,7, 0,7, 0,1, 0,7, 0,7, 0,10, 0,1, 0,1
    };
    static const uint8_t blit_script[] = {
        0,3, 0,75, 0,6, 0,0, 0,5, 0,6, 0,0, 0,0,
        0,3, 0,36, 0,3, 0,0, 0,3, 0,7, 0,7, 0,1,
        0,7, 0,7, 0,22, 0,4, 0,2, 0,2, 0,3, 0,3,
        0,22, 0,5, 0,10, 0,11, 0,20, 0,21,
        0,6, 0,3, 0,0, 0,4, 0,5, 0,10, 0,1, 0,1
    };
    uint8_t base[CSB_V1_ATARI_ST_ANIMATION_INDEXED_BYTES];
    uint8_t source[CSB_V1_ATARI_ST_ANIMATION_INDEXED_BYTES];
    int matches = csb_v1_atari_st_animation_decode_frame_at_vbl_indexed(
        dat_path, base_script, sizeof(base_script), 1u, base,
        indexed_palette, NULL) &&
        csb_v1_atari_st_animation_decode_frame_at_vbl_indexed(
        dat_path, source_script, sizeof(source_script), 1u, source,
        indexed_palette, NULL) &&
        csb_v1_atari_st_animation_decode_frame_at_vbl_indexed(
        dat_path, blit_script, sizeof(blit_script), 2u, indexed,
        indexed_palette, NULL);
    if (matches) {
        for (int row = 0; row < 2; ++row)
            memcpy(base + (20 + row) * 320 + 10,
                   source + (3 + row) * 320 + 2, 2u);
        matches = memcmp(base, indexed, sizeof(base)) == 0;
    }
    return matches;
}

int main(void)
{
    const uint8_t palette_bytes[32] = {
        0x00, 0x00, 0x07, 0x65, 0x04, 0x44, 0x00, 0x02
    };
    uint8_t palette[16][3];
    const char *dat_path = getenv("FIRESTAFF_CSB_ANIMATE_DAT");
    const char *script_path = getenv("FIRESTAFF_CSB_ANIMATE_SCR");
    const char *root = getenv("FIRESTAFF_CSB_ANIMATE_ROOT");
    const char *cache_root = getenv("FIRESTAFF_CSB_ANIMATE_CACHE");

    /* This binary also has a data-free unit-test registration. The real-media
     * registration supplies an explicit Utility Disk path; on CI machines
     * without the user's private media, report CTest's configured skip code
     * instead of turning absent input into a set of misleading failures. */
    if (root && root[0] && cache_root && cache_root[0]) {
        FILE *media = fopen(root, "rb");
        if (!media) {
            fprintf(stderr,
                    "SKIP: authentic Atari Utility Disk media is unavailable: %s\n",
                    root);
            return 77;
        }
        fclose(media);
    }

    CHECK(csb_v1_atari_st_animation_decode_p4b1_palette(palette_bytes,
              sizeof(palette_bytes), palette) && palette[0][0] == 0u &&
              palette[1][0] == 255u && palette[1][1] == 218u &&
              palette[1][2] == 182u,
          "P4B1 Atari ST palette words become RGB888");

    if (dat_path && script_path && dat_path[0] && script_path[0]) {
        size_t script_size = 0u;
        uint8_t *script = read_file(script_path, &script_size);
        uint8_t *rgba = (uint8_t *)malloc(CSB_V1_ATARI_ST_ANIMATION_RGBA_BYTES);
        uint8_t indexed[CSB_V1_ATARI_ST_ANIMATION_INDEXED_BYTES];
        uint8_t first_presented[
            CSB_V1_ATARI_ST_ANIMATION_INDEXED_BYTES];
        uint8_t indexed_palette[16][3];
        CSB_V1_AtariStAnimationAssetReceipt receipt;
        CSB_V1_AtariStAnimationTraceReceipt trace;
        CHECK(script != NULL, "real Atari ANIMATE.SCR is readable");
        if (script) {
            CHECK(csb_v1_atari_st_animation_validate_assets(dat_path, script,
                      script_size, &receipt) && receipt.valid &&
                      receipt.data_item_count == 87u &&
                      receipt.script_instruction_count == 288u &&
                      receipt.palette_load_count > 0u &&
                      receipt.image_load_count > 0u &&
                      receipt.sound_load_count == 4u,
                  "real script references only documented ANIMATE.DAT item families");
        CHECK(csb_v1_atari_st_animation_trace_script(dat_path, script,
                      script_size, &trace) && trace.valid &&
                      trace.executed_instruction_count > 288u &&
                      trace.fade_count > 0u && trace.expand_count > 0u &&
                      trace.blit_count > 0u && trace.present_count == 2u &&
                      trace.played_sound_count == 2u &&
                      trace.last_presented_image_item == 35u &&
                      trace.last_presented_palette_item == 0xffffu &&
                      trace.final_active_image_item == 75u &&
                      trace.final_palette_item == 21u &&
                      trace.presented_image_items[0] == 36u &&
                      trace.presented_palette_items[0] == 7u &&
                      trace.presented_image_items[1] == 35u &&
                      trace.presented_palette_items[1] == CSB_V1_ATARI_ST_ANIMATION_BLACK_PALETTE &&
                      trace.presented_vbls[1] >= trace.presented_vbls[0],
                  "real Atari script executes documented fades, loops, blits and presentation");
        CHECK(trace.played_sound_items[0] == 86u &&
                  trace.played_sound_items[1] == 85u &&
                  trace.played_sound_periods[0] == 112u &&
                  trace.played_sound_periods[1] == 112u &&
                  trace.played_sound_vbls[1] >= trace.played_sound_vbls[0],
              "real Atari script retains its SND1 items, periods and VBlank order");
        }
        CHECK(rgba != NULL && csb_v1_atari_st_animation_render_rgba(dat_path,
                  30u, 0u, rgba, CSB_V1_ATARI_ST_ANIMATION_RGBA_BYTES) &&
                  rgba[3] == 255u,
              "real Atari IMG1 title frame renders with its P4B1 palette");
        CHECK(rgba != NULL && csb_v1_atari_st_animation_render_final_rgba(
                  dat_path, script, script_size, rgba,
                  CSB_V1_ATARI_ST_ANIMATION_RGBA_BYTES, &trace) &&
                  trace.valid && trace.final_active_image_item == 75u &&
                  trace.final_palette_item == 21u && rgba[3] == 255u,
              "final Atari animation frame is selected by the original script state");
        CHECK(rgba != NULL && csb_v1_atari_st_animation_render_presented_rgba(
                  dat_path, script, script_size, 0u, rgba,
                  CSB_V1_ATARI_ST_ANIMATION_RGBA_BYTES, &trace) &&
                  trace.presented_image_items[0] == 36u &&
                  trace.presented_palette_items[0] == 7u && rgba[3] == 255u,
              "first Atari Set-screen frame is selected by original script state");
        CHECK(csb_v1_atari_st_animation_decode_presented_indexed(dat_path,
                  script, script_size, 0u, indexed, indexed_palette, &trace) &&
                  trace.presented_image_items[0] == 36u &&
                  trace.presented_palette_items[0] == 7u &&
                  (indexed_palette[1][0] != 0u || indexed_palette[1][1] != 0u ||
                   indexed_palette[1][2] != 0u),
              "first Atari presentation preserves original indexed pixels and palette");
        memcpy(first_presented, indexed, sizeof(first_presented));
        CHECK(csb_v1_atari_st_animation_decode_frame_at_vbl_indexed(dat_path,
                  script, script_size, trace.presented_vbls[0] + 1u, indexed,
                  indexed_palette, &trace) && trace.present_count == 2u &&
                  indexed_palette[1][0] != 0u &&
                  memcmp(first_presented, indexed, sizeof(first_presented)) == 0,
              "Atari player displays the first selected page on the following VBlank");
        CHECK(test_atari_blit_bounds(dat_path),
              "Atari blits honor destination bounds and source origin");
        {
            uint32_t vbl;
            int composed_blit_seen = 0;
            for (vbl = trace.presented_vbls[0] + 1u;
                 vbl < trace.presented_vbls[1]; ++vbl) {
                if (csb_v1_atari_st_animation_decode_frame_at_vbl_indexed(
                        dat_path, script, script_size, vbl, indexed,
                        indexed_palette, &trace) &&
                    memcmp(first_presented, indexed,
                           sizeof(first_presented)) != 0) {
                    composed_blit_seen = 1;
                    break;
                }
            }
            CHECK(composed_blit_seen,
                  "Atari player composites a source blit between the two Set-screen pages");
        }
        CHECK(csb_v1_atari_st_animation_decode_frame_at_vbl_indexed(dat_path,
                  script, script_size, trace.presented_vbls[1] + 1u, indexed,
                  indexed_palette, &trace) && trace.present_count == 2u &&
                  indexed_palette[1][0] != 0u,
              "Atari player displays the second selected page on the following VBlank");
        {
            int matches_final_page = rgba != NULL &&
                csb_v1_atari_st_animation_render_rgba(dat_path, 75u, 21u,
                    rgba, CSB_V1_ATARI_ST_ANIMATION_RGBA_BYTES) &&
                csb_v1_atari_st_animation_decode_frame_at_vbl_indexed(dat_path,
                    script, script_size, trace.presented_vbls[1] + 8u, indexed,
                    indexed_palette, &trace);
            if (matches_final_page) {
                for (size_t i = 0u; i < sizeof(indexed); ++i) {
                    if (memcmp(rgba + i * 4u, indexed_palette[indexed[i]], 3u) != 0) {
                        matches_final_page = 0;
                        break;
                    }
                }
            }
            CHECK(matches_final_page,
                  "Atari player displays the expanded final image after its fade");
        }
        free(script);
        free(rgba);
    }
    if (root && root[0] && cache_root && cache_root[0]) {
        /* ANIM.C F1798 opcode 9 sets L5285 to zero, so opcode 11
         * waits until the absolute VBlank count started by F1793:
         * 5, then until 12, then 3 more; the last wait is already over. */
        static const uint8_t relative_waits[] = {
            0,9, 0,10, 0,5, 0,11, 0,12, 0,9,
            0,10, 0,3, 0,11, 0,10, 0,1
        };
        CSB_V1_AtariStAnimationDiscoveryReceipt discovery;
        char script_path[ASSET_PATH_MAX], data_path[ASSET_PATH_MAX];
        CSB_V1_AtariStAnimationTraceReceipt timing;
        CHECK(csb_v1_atari_st_animation_discover(root, &discovery) &&
                  csb_v1_atari_st_animation_materialize(&discovery, cache_root,
                      script_path, data_path) &&
                  csb_v1_atari_st_animation_trace_script(data_path, relative_waits,
                      sizeof(relative_waits), &timing) && timing.valid &&
                  timing.waited_vbl_count == 15u,
              "Atari waits use the source absolute VBlank count");
        CHECK(test_atari_blit_bounds(data_path),
              "original Atari IMG1 blits honor destination bounds and source origin");
        {
            /* Setpalette queues the new palette for the following VBlank. */
            static const uint8_t replay_waits[] = {
                0,3, 0,36, 0,3, 0,0, 0,5, 0,3, 0,0, 0,0,
                0,3, 0,7, 0,7, 0,1, 0,7, 0,7,
                0,9, 0,10, 0,5, 0,9, 0,11, 0,10,
                0,3, 0,2, 0,2, 0,1, 0,7, 0,2, 0,10, 0,1, 0,1
            };
            uint8_t pixels[CSB_V1_ATARI_ST_ANIMATION_INDEXED_BYTES];
            uint8_t early_palette[16][3], late_palette[16][3];
            CHECK(csb_v1_atari_st_animation_decode_frame_at_vbl_indexed(
                      data_path, replay_waits, sizeof(replay_waits), 6u,
                      pixels, early_palette, &timing) && timing.waited_vbl_count == 12u &&
                      csb_v1_atari_st_animation_decode_frame_at_vbl_indexed(
                      data_path, replay_waits, sizeof(replay_waits), 12u,
                      pixels, late_palette, &timing) &&
                      memcmp(early_palette, late_palette, sizeof(early_palette)) != 0,
                  "Atari frame replay preserves the palette until the absolute deadline");
        }
        uint8_t *rgba = (uint8_t *)malloc(CSB_V1_ATARI_ST_ANIMATION_RGBA_BYTES);
        uint8_t indexed[CSB_V1_ATARI_ST_ANIMATION_INDEXED_BYTES];
        uint8_t indexed_palette[16][3];
        CSB_V1_AtariStAnimationTraceReceipt trace;
        CHECK(rgba != NULL &&
                  csb_v1_atari_st_animation_render_final_from_root_rgba(root,
                      cache_root, rgba, CSB_V1_ATARI_ST_ANIMATION_RGBA_BYTES,
                      &trace) && trace.valid &&
                  trace.final_active_image_item == 75u &&
                  trace.final_palette_item == 21u,
              "launcher route renders final Atari animation from one data root");
        CHECK(rgba != NULL &&
                  csb_v1_atari_st_animation_render_presented_from_root_rgba(
                      root, cache_root, 0u, rgba,
                      CSB_V1_ATARI_ST_ANIMATION_RGBA_BYTES, &trace) &&
                  trace.presented_image_items[0] == 36u &&
                  trace.presented_palette_items[0] == 7u,
              "launcher route renders first Atari presentation from one data root");
        CHECK(csb_v1_atari_st_animation_decode_presented_from_root_indexed(
                  root, cache_root, 0u, indexed, indexed_palette, &trace) &&
                  trace.presented_image_items[0] == 36u &&
                  trace.presented_palette_items[0] == 7u,
              "launcher route exposes indexed Atari presentation to host");
        CHECK(csb_v1_atari_st_animation_decode_frame_at_vbl_from_root_indexed(
                  root, cache_root, trace.presented_vbls[0], indexed,
                  indexed_palette, &trace) && trace.present_count == 2u,
              "launcher route replays the Atari framebuffer through a source VBlank");
        CHECK(csb_v1_atari_st_animation_trace_from_root(root, cache_root,
                  &trace) && trace.valid && trace.waited_vbl_count >
                  trace.presented_vbls[1],
                  "launcher route exposes ANIM.C's final VBlank for FTLCODE handoff");
        if (trace.valid) {
            printf("INFO: authentic Atari ANIMATE.SCR requires %u source VBlanks at 50 Hz\n",
                   (unsigned int)trace.waited_vbl_count);
            printf("FIRESTAFF_CSB_ANIMATE_WAITED_VBL=%u\n",
                   (unsigned int)trace.waited_vbl_count);
        }
        {
            uint8_t sound[4096];
            size_t sound_size = 0u;
            uint16_t period = 0u;
            uint32_t vbl = 0u;
            CHECK(csb_v1_atari_st_animation_copy_played_sound_from_root(
                      root, cache_root, 0u, sound, sizeof(sound), &sound_size,
                      &period, &vbl, &trace) && sound_size > 2u &&
                      period == 112u && vbl == trace.played_sound_vbls[0] &&
                      sound[0] == 0x0cu && sound[1] == 0x1fu,
                  "launcher route copies the first original SND1 stream");
            CHECK(csb_v1_atari_st_animation_copy_played_sound_from_root(
                      root, cache_root, 1u, sound, sizeof(sound), &sound_size,
                      &period, &vbl, &trace) && sound_size > 2u &&
                      period == 112u && vbl == trace.played_sound_vbls[1] &&
                      sound[0] == 0x0fu && sound[1] == 0x7fu,
                  "launcher route copies the second original SND1 stream");
        }
        free(rgba);
        {
            CSB_V1_AtariStAnimationSession *session = NULL;
            CSB_V1_AtariStAnimationTraceReceipt session_trace;
            uint8_t sound_bytes[CSB_V1_ATARI_ST_ANIMATION_MAX_PLAYED_SOUNDS][4096];
            size_t sound_sizes[CSB_V1_ATARI_ST_ANIMATION_MAX_PLAYED_SOUNDS];
            uint8_t session_pixels[CSB_V1_ATARI_ST_ANIMATION_INDEXED_BYTES];
            uint8_t session_palette[16][3];
            uint32_t vbl;
            int session_ok = csb_v1_atari_st_animation_session_open(root,
                &session, &session_trace, sound_bytes, sound_sizes) &&
                session_trace.valid && session_trace.played_sound_count == 2u &&
                sound_sizes[0] > 2u && sound_sizes[1] > 2u;
            for (vbl = 1u; session_ok && vbl <= 60u; ++vbl) {
                session_ok =
                    csb_v1_atari_st_animation_session_decode_frame_at_vbl_indexed(
                        session, vbl, session_pixels, session_palette);
            }
            CHECK(session_ok,
                  "one authenticated Atari startup session reuses its media for source VBlank frames and sounds");
            csb_v1_atari_st_animation_session_close(session);
        }
    }
    return failures == 0 ? 0 : 1;
}
