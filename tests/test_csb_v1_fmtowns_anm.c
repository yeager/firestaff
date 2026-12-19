#include "csb_v1_fmtowns_anm.h"
#include "csb_v1_fmtowns_cd.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_pass = 0, g_fail = 0;

#define ASSERT(cond, msg) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; printf("FAIL: %s (line %d)\n", msg, __LINE__); } \
} while (0)

static uint8_t *load_file(const char *path, size_t *out_size) {
    FILE *f = fopen(path, "rb");
    uint8_t *buf;
    long sz;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    sz = ftell(f);
    if (sz <= 0) { fclose(f); return NULL; }
    fseek(f, 0, SEEK_SET);
    buf = (uint8_t *)malloc((size_t)sz);
    if (!buf) { fclose(f); return NULL; }
    if (fread(buf, 1, (size_t)sz, f) != (size_t)sz) {
        free(buf); fclose(f); return NULL;
    }
    fclose(f);
    *out_size = (size_t)sz;
    return buf;
}

static void test_probe_null(void) {
    ASSERT(csb_v1_fmtowns_anm_probe(NULL, 0) == 0, "probe rejects NULL");
    uint8_t small[4] = {0};
    ASSERT(csb_v1_fmtowns_anm_probe(small, 4) == 0, "probe rejects small");
}

static void test_timer_a_minimum(void) {
    /* One 2x1 source EN frame. 0x10 fills both pixels with palette index
     * zero. Its attribute is intentionally
     * zero: ReDMCSB ANIM.C F2275 raises that wait to five Timer-A ticks. */
    const uint8_t anm[] = {
        'A', 'N', 0, 0, 0, 0, 0, 2, 0, 1, 0, 4, 0, 0,
        'E', 'N', 0, 5, 0, 0, 0, 2, 0, 1, 0x10
    };
    uint8_t pixels[2];
    CSB_V1_FmtownsAnmFrameReceipt frame;

    ASSERT(csb_v1_fmtowns_anm_decode_frame(anm, sizeof(anm), 0u,
                                            pixels, sizeof(pixels),
                                            &frame) == 0,
           "decode accepts bounded zero-delay source frame");
    ASSERT(frame.source_delay_ticks == 0u && frame.timer_a_ticks == 5u,
           "F2275 clamps zero source delay to five Timer-A ticks");
}

static void test_f31_music_fade(void) {
    /* F2275 consumes TR and MI in order. F2258 resets the source volume,
     * F0814 arms the fade, and F2262 decrements once per Timer-A event. */
    const uint8_t fade[] = {
        'A','N',0,8,0,0,0,2,0,1,0,4,0,0,
        'T','D',0,0,0,3, 'T','R',0,0,0,1, 'M','I',0,0,0,0
    };
    const uint8_t cancel[] = {
        'A','N',0,8,0,0,0,2,0,1,0,4,0,0,
        'T','D',0,0,0,3, 'M','I',0,0,0,0, 'T','R',0,0,0,1
    };
    CSB_V1_FmtownsAnmPlayback playback;
    CSB_V1_FmtownsAnmFrameReceipt frame;
    uint8_t pixels[2] = {0};
    ASSERT(csb_v1_fmtowns_anm_playback_init(fade, sizeof(fade), &playback) == 0,
           "F31 fade fixture initializes");
    ASSERT(csb_v1_fmtowns_anm_playback_step(&playback, pixels, sizeof(pixels),
                                          &frame) == 0 &&
           playback.cdda_fade.active && playback.cdda_fade.volume == 100,
           "F31 MI arms the source fade after TR");
    for (int i = 99; i >= 0; --i) {
        ASSERT(csb_v1_fmtowns_cdda_fade_tick(&playback.cdda_fade) &&
               playback.cdda_fade.volume == i,
               "F31 F2262 lowers CDDA volume once per source tick");
    }
    ASSERT(!csb_v1_fmtowns_cdda_fade_tick(&playback.cdda_fade) &&
           !playback.cdda_fade.active && playback.cdda_fade.volume == 0,
           "F31 F2262 completes the fade without underflow");
    ASSERT(csb_v1_fmtowns_anm_playback_init(cancel, sizeof(cancel), &playback) == 0 &&
           csb_v1_fmtowns_anm_playback_step(&playback, pixels, sizeof(pixels),
                                          &frame) == 0 &&
           !playback.cdda_fade.active && playback.cdda_fade.volume == 100 &&
           !csb_v1_fmtowns_cdda_fade_tick(&playback.cdda_fade),
           "F31 F2258 cancels an earlier MI when a new track starts");
    ASSERT(csb_v1_fmtowns_anm_playback_init(cancel, sizeof(cancel), &playback) == 0,
           "F31 muted fade fixture initializes");
    playback.cdda_enabled = 0;
    ASSERT(csb_v1_fmtowns_anm_playback_step(&playback, pixels, sizeof(pixels),
                                          &frame) == 0 &&
           playback.cdda_fade.active && playback.cdda_fade.volume == 100 &&
           csb_v1_fmtowns_cdda_fade_tick(&playback.cdda_fade) &&
           playback.cdda_fade.volume == 99,
           "F31 muted F0719 leaves the preceding MI fade armed");
}

static void test_palette_index_bounds(void) {
    uint8_t anm[] = {
        'A','N',0,0,0,0,0,2,0,1,0,4,0,0,
        'P','L',0,6,0,0,0,1,15,2,3,4
    };
    CSB_V1_FmtownsAnmReceipt receipt;
    ASSERT(csb_v1_fmtowns_anm_parse(anm, sizeof(anm), &receipt) == 0 &&
           receipt.has_palette && receipt.palette[15].r == 2 &&
           receipt.palette[15].g == 3 && receipt.palette[15].b == 4,
           "palette parser accepts last valid index");
    anm[22] = 16;
    ASSERT(csb_v1_fmtowns_anm_parse(anm, sizeof(anm), &receipt) != 0,
           "palette parser rejects first out-of-range index");
    anm[22] = 255;
    ASSERT(csb_v1_fmtowns_anm_parse(anm, sizeof(anm), &receipt) != 0,
           "palette parser rejects maximum out-of-range index");
}

static void test_f31_native_palette(void) {
    CSB_V1_FmtownsAnmColor palette[CSB_FMTOWNS_ANM_PALETTE_SIZE];
    uint8_t rgb8[256][3];
    for (unsigned i = 0; i < CSB_FMTOWNS_ANM_PALETTE_SIZE; ++i) {
        palette[i].r = (uint8_t)i;
        palette[i].g = (uint8_t)(15u - i);
        palette[i].b = (uint8_t)(i ^ 5u);
    }
    /* F8292 stores component << 2; ANIMTOWN F2261 outputs it << 2
     * again. The EGB byte is therefore nibble << 4, including 0xf0. */
    csb_v1_fmtowns_anm_palette_rgb8(palette, rgb8);
    for (unsigned i = 0; i < 256; ++i) {
        unsigned n = i & 15u;
        ASSERT(rgb8[i][0] == n * 16u &&
               rgb8[i][1] == (15u - n) * 16u &&
               rgb8[i][2] == (n ^ 5u) * 16u,
               "F31 F2261 preserves native EGB component values");
    }
}

static void test_real_anm(void) {
    const char *home = getenv("HOME");
    const char *anm_dir = getenv("FIRESTAFF_CSB_FMTOWNS_ANM_DIR");
    char path[512];
    const char *files[] = {"TITLE.ANM", "STORY.ANM", "ENDING.ANM"};
    const uint32_t expected_playback_frames[] = {32u, 851u, 419u};
    const uint32_t expected_playback_ticks[] = {606u, 10823u, 5352u};
    const uint32_t expected_cdda_requests[] = {0u, 2u, 2u};
    const uint16_t expected_first_cdda_track[] = {0u, 3u, 18u};
    const uint32_t expected_pcm_requests[] = {0u, 16u, 3u};
    const uint16_t expected_first_pcm_bytes[] = {0u, 4003u, 3107u};
    const uint32_t expected_first_pcm_fnv1a[] = {
        0u, 0xe6ce787cu, 0xad9bde8cu
    };
    int i;

    if ((!anm_dir || anm_dir[0] == '\0') && !home) {
        printf("SKIP: HOME not set\n");
        return;
    }

    for (i = 0; i < 3; i++) {
        uint8_t *data;
        size_t size;
        CSB_V1_FmtownsAnmReceipt receipt;

        if (anm_dir && anm_dir[0] != '\0') {
            snprintf(path, sizeof(path), "%s/%s", anm_dir, files[i]);
        } else {
            snprintf(path, sizeof(path),
                     "%s/.firestaff/data/csb/fmtowns/%s", home, files[i]);
        }
        data = load_file(path, &size);
        if (!data) {
            printf("SKIP: %s not available\n", files[i]);
            continue;
        }

        ASSERT(csb_v1_fmtowns_anm_probe(data, size) == 1,
               "probe accepts ANM");
        ASSERT(csb_v1_fmtowns_anm_parse(data, size, &receipt) == 0,
               "parse succeeds");
        ASSERT(receipt.valid == 1, "receipt valid");
        ASSERT(receipt.width == 320, "width 320");
        ASSERT(receipt.height == 200, "height 200");
        ASSERT(receipt.bpp == 4, "bpp 4");
        ASSERT(receipt.chunk_count > 0, "has chunks");

        if (receipt.frame_count + receipt.delta_count > 0) {
            uint8_t pixels[CSB_FMTOWNS_ANM_FRAME_PIXELS];
            CSB_V1_FmtownsAnmFrameReceipt frame;
            CSB_V1_FmtownsAnmPlayback playback;
            uint16_t first_source_ticks;
            uint16_t first_timer_a_ticks;
            uint32_t playback_frames = 0u;
            uint32_t playback_ticks = 0u;
            uint32_t cdda_requests = 0u;
            uint16_t first_cdda_track = 0u;
            uint32_t pcm_requests = 0u;
            uint16_t first_pcm_bytes = 0u;
            uint32_t first_pcm_fnv1a = 0u;
            int step_result;
            uint32_t frame_index =
                (uint32_t)(receipt.frame_count + receipt.delta_count - 1);
            ASSERT(csb_v1_fmtowns_anm_decode_frame(
                       data, size, 0u, pixels, sizeof(pixels), &frame) == 0,
                   "first source animation frame decodes");
            ASSERT(frame.valid == 1 && frame.width == 320 && frame.height == 200,
                   "first decoded frame retains source dimensions");
            ASSERT(frame.pixel_fnv1a != 0u,
                   "first decoded frame has source-derived pixels");
            ASSERT(frame.timer_a_ticks >= 5u &&
                   frame.timer_a_ticks >= frame.source_delay_ticks,
                   "first decoded frame retains F2275 Timer-A timing");
            first_source_ticks = frame.source_delay_ticks;
            first_timer_a_ticks = frame.timer_a_ticks;
            ASSERT(csb_v1_fmtowns_anm_decode_frame(
                       data, size, frame_index, pixels, sizeof(pixels), &frame) == 0,
                   "last source animation frame decodes");
            ASSERT(frame.valid == 1 && frame.frame_index == frame_index &&
                   frame.pixel_fnv1a != 0u,
                   "last decoded frame is source-owned");
            ASSERT(frame.timer_a_ticks >= 5u &&
                   frame.timer_a_ticks >= frame.source_delay_ticks,
                   "last decoded frame retains F2275 Timer-A timing");
            printf("    Frame timing: first %u/%u, last %u/%u source/Timer-A ticks\n",
                   (unsigned int)first_source_ticks,
                   (unsigned int)first_timer_a_ticks,
                   (unsigned int)frame.source_delay_ticks,
                   (unsigned int)frame.timer_a_ticks);

            ASSERT(csb_v1_fmtowns_anm_playback_init(data, size, &playback) == 0,
                   "F2275 playback initialises from source stream");
            memset(pixels, 0, sizeof(pixels));
            while ((step_result = csb_v1_fmtowns_anm_playback_step(
                        &playback, pixels, sizeof(pixels), &frame)) == 1) {
                ASSERT(frame.valid == 1 && frame.pixel_fnv1a != 0u &&
                       frame.timer_a_ticks >= 5u,
                       "F2275 playback emits a source-owned timed frame");
                if (frame.cdda_track_requested) {
                    ASSERT(frame.cdda_track >= CSB_FMTOWNS_CD_CDDA_FIRST_TRACK &&
                           frame.cdda_track <= CSB_FMTOWNS_CD_CDDA_LAST_TRACK,
                           "F2275 TR resolves a physical CSB CD-DA track");
                    if (cdda_requests == 0u) first_cdda_track = frame.cdda_track;
                    ++cdda_requests;
                }
                if (frame.pcm_requested) {
                    ASSERT(frame.pcm_source_offset < size &&
                           frame.pcm_source_bytes > 0u &&
                           frame.pcm_source_bytes <=
                               size - frame.pcm_source_offset,
                           "F2275 SO stays inside the original ANM bytes");
                    ASSERT(frame.pcm_sample_rate_hz == 5500u &&
                           frame.pcm_source_volume == 100u,
                           "F31 SO dispatch retains native 5500 Hz / volume 100");
                    if (pcm_requests == 0u) {
                        first_pcm_bytes = frame.pcm_source_bytes;
                        first_pcm_fnv1a = frame.pcm_source_fnv1a;
                    }
                    ++pcm_requests;
                }
                ++playback_frames;
                playback_ticks += frame.timer_a_ticks;
            }
            ASSERT(step_result == 0 && playback.finished,
                   "F2275 playback reaches end of authentic stream");
            /* The BR wrapper in ENDING.ANM is not a BR1 command.
             * Only STORY.ANM enables keyboard interruption in F2275. */
            ASSERT(playback.break_allowed == (i == 1),
                   "Only the authentic STORY stream enables BR1");
            ASSERT(playback_frames >=
                   (uint32_t)(receipt.frame_count + receipt.delta_count) &&
                   playback_ticks > 0u,
                   "F2275 playback retains every source frame and timing");
            ASSERT(playback_frames == expected_playback_frames[i] &&
                   playback_ticks == expected_playback_ticks[i],
                   "F2275 playback matches the authenticated animation timeline");
            ASSERT(cdda_requests == expected_cdda_requests[i] &&
                   first_cdda_track == expected_first_cdda_track[i],
                   "F2275 TD/TR matches authenticated CD-DA requests");
            ASSERT(pcm_requests == expected_pcm_requests[i] &&
                   first_pcm_bytes == expected_first_pcm_bytes[i] &&
                   first_pcm_fnv1a == expected_first_pcm_fnv1a[i],
                   "F2275 SD/SO matches authenticated F31 PCM records");
            printf("    Playback: %u frames, %u Timer-A ticks\n",
                   (unsigned int)playback_frames,
                   (unsigned int)playback_ticks);
            if (cdda_requests != 0u) {
                printf("    CD-DA: %u TR requests, first physical track %u\n",
                       (unsigned int)cdda_requests,
                       (unsigned int)first_cdda_track);
            }
            if (pcm_requests != 0u) {
                printf("    PCM: %u SO requests, first %u source bytes\n",
                       (unsigned int)pcm_requests,
                       (unsigned int)first_pcm_bytes);
            }
        }

        printf("  %s: %ux%u %dbpp, %d chunks (%d frames, %d deltas, %d KF), "
               "palette=%s, BR=%s\n",
               files[i], receipt.width, receipt.height, receipt.bpp,
               receipt.chunk_count, receipt.frame_count,
               receipt.delta_count, receipt.keyframe_count,
               receipt.has_palette ? "yes" : "no",
               receipt.has_br_wrapper ? "yes" : "no");

        if (receipt.has_palette) {
            printf("    Palette[0]: R=%d G=%d B=%d\n",
                   receipt.palette[0].r, receipt.palette[0].g,
                   receipt.palette[0].b);
        }

        free(data);
    }
}

static void test_f31_pcm_conversion(void)
{
    ASSERT(csb_v1_fmtowns_anm_pcm_sample(0) == 127, "F31 PCM positive peak");
    ASSERT(csb_v1_fmtowns_anm_pcm_sample(64) == 63, "F31 PCM positive slope");
    ASSERT(csb_v1_fmtowns_anm_pcm_sample(127) == 0, "F31 PCM positive zero");
    ASSERT(csb_v1_fmtowns_anm_pcm_sample(128) == 0, "F31 PCM negative zero");
    ASSERT(csb_v1_fmtowns_anm_pcm_sample(192) == -64, "F31 PCM negative slope");
    ASSERT(csb_v1_fmtowns_anm_pcm_sample(255) == -127, "F31 PCM negative peak");
}

static void test_buffered_break(void) {
    const uint8_t anm[] = {
        'A','N',0,8,0,0,0,2,0,1,0,4,0,0,
        'E','N',0,5,0,8,0,2,0,1,0x10,
        'B','R',0,0,0,1,
        'D','L',0,5,0,8,0,2,0,1,0x11
    };
    CSB_V1_FmtownsAnmPlayback playback;
    CSB_V1_FmtownsAnmFrameReceipt frame;
    uint8_t pixels[2] = {0};
    ASSERT(csb_v1_fmtowns_anm_playback_init(anm, sizeof(anm), &playback) == 0,
           "buffered break initializes");
    ASSERT(csb_v1_fmtowns_anm_playback_step(&playback, pixels, sizeof(pixels),
                                          &frame) == 1, "first frame");
    playback.key_pending = 1;
    ASSERT(!playback.break_allowed &&
           csb_v1_fmtowns_anm_playback_step(&playback, pixels, sizeof(pixels),
                                           &frame) == 2 &&
           playback.break_allowed && !playback.key_pending,
           "F2275 retains a key until BR1 and stops before the next image");
    ASSERT(csb_v1_fmtowns_anm_playback_init(anm, sizeof(anm), &playback) == 0 &&
           !playback.key_pending && !playback.break_allowed,
           "new F2248 playback clears buffered input");
}

int main(void) {
    test_buffered_break();
    test_f31_pcm_conversion();
    test_f31_music_fade();
    test_f31_native_palette();
    test_palette_index_bounds();
    test_probe_null();
    test_timer_a_minimum();
    test_real_anm();
    printf("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
