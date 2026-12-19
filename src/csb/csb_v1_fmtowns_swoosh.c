#include "csb_v1_fmtowns_swoosh.h"
#include "csb_v1_fmtowns_anm.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include <string.h>

/* ReDMCSB SWSHGDAT.C F31 G8187/G0746, linked in ANIMTW.EXP.
 * These are fingerprints and offsets only, never original game data. */
enum { LOGO_OFFSET = 53420, LOGO_BYTES = 2310, PCM_OFFSET = 55732 };
static uint32_t swoosh_hash(const uint8_t *p, size_t n)
{
    uint32_t h = 2166136261u;
    size_t i;
    for (i = 0; i < n; ++i) { h ^= p[i]; h *= 16777619u; }
    return h;
}

int csb_v1_fmtowns_swoosh_init(CSB_V1_FmtownsSwoosh *state,
    const uint8_t *executable, size_t executable_size,
    uint8_t *pixels, size_t pixel_capacity,
    const uint8_t **pcm, size_t *pcm_size)
{
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    if (state) memset(state, 0, sizeof(*state));
    if (pcm) *pcm = NULL;
    if (pcm_size) *pcm_size = 0;
    if (!state || !executable || !pixels || !pcm || !pcm_size ||
        executable_size < PCM_OFFSET + CSB_FMTOWNS_SWOOSH_PCM_BYTES ||
        pixel_capacity < CSB_FMTOWNS_SWOOSH_PIXELS ||
        swoosh_hash(executable + LOGO_OFFSET, LOGO_BYTES) != 0x0981d2c7u ||
        swoosh_hash(executable + PCM_OFFSET, CSB_FMTOWNS_SWOOSH_PCM_BYTES) !=
            0xf398067bu)
        return 0;
    if (!csb_v1_fmtowns_img2_decode_strided(executable + LOGO_OFFSET,
            LOGO_BYTES, 320, 200, 320, pixels, pixel_capacity, &receipt) ||
        receipt.stream_bytes_consumed != LOGO_BYTES)
        return 0;
    *pcm = executable + PCM_OFFSET;
    *pcm_size = CSB_FMTOWNS_SWOOSH_PCM_BYTES;
    return 1;
}

/* C16..C25, ANIMTOWN.C G8162..G8171. Entries persist between
 * palette writes. F0022 pre-decrements its argument on F31. */
static void apply_step(CSB_V1_FmtownsSwoosh *s, int step)
{
    uint8_t (*p)[3] = s->palette_rgb6;
    unsigned i;
    if (step <= 7) {
        memset(p[step], 63, 3);
    } else if (step == 8) {
        memset(p[8], 63, 3); memset(p[9], 63, 3);
        memset(p[10], 47, 3); memset(p[15], 63, 3);
    } else if (step == 9) {
        memset(p[8], 0, 3);
        for (i = 11; i <= 13; ++i) memset(p[i], 63 - 16 * (i - 11), 3);
    } else if (step == 10) {
        p[14][0] = p[14][1] = p[15][0] = p[15][1] = 63;
        p[14][2] = p[15][2] = 0;
    }
    s->palette_step = step;
}

int csb_v1_fmtowns_swoosh_vbl(CSB_V1_FmtownsSwoosh *s, int sound_complete)
{
    int event = 0;
    if (!s || s->finished) return 0;
    ++s->elapsed_vbl;
    /* F0022(20) waits 19 blanks. Steps 1..4 then have no
     * intervening wait; steps 5..8 each wait one blank. */
    if (!s->audio_started && s->elapsed_vbl >= 19u) {
        s->audio_started = 1;
        event |= CSB_FMTOWNS_SWOOSH_START_AUDIO;
        apply_step(s, 1); apply_step(s, 2);
        apply_step(s, 3); apply_step(s, 4); apply_step(s, 5);
    }
    if (s->audio_started && s->elapsed_vbl >= 20u && s->palette_step < 6)
        apply_step(s, 6);
    if (s->audio_started && s->elapsed_vbl >= 21u && s->palette_step < 7)
        apply_step(s, 7);
    if (s->audio_started && s->elapsed_vbl >= 22u && s->palette_step < 8)
        apply_step(s, 8);
    if (s->audio_started && s->elapsed_vbl >= 23u && s->palette_step < 10) {
        apply_step(s, 9); apply_step(s, 10);
    }
    /* F0710 waits for all PCM channels before ANIMTOWN's 120 blanks.
     * Hold the final palette while waiting for the host transport. */
    if (s->palette_step == 10 && sound_complete && !s->sound_wait_finished) {
        s->sound_wait_finished = 1;
        s->post_sound_vbl = 0u;
    } else if (s->sound_wait_finished) {
        ++s->post_sound_vbl;
    }
    if (s->sound_wait_finished && s->post_sound_vbl >= 120u) {
        s->finished = 1;
        event |= CSB_FMTOWNS_SWOOSH_START_TITLE;
    }
    return event;
}

int csb_v1_fmtowns_swoosh_signed_pcm(const uint8_t *source, size_t count,
    int8_t *destination, size_t capacity)
{
    size_t i;
    if (!source || !destination || count > capacity) return 0;
    for (i = 0; i < count; ++i)
        /* SWSH.C F2255 passes G0746 directly to the same F31
         * TOWNSIO.C F0060 converter used by ANM sounds. */
        destination[i] = (int8_t)csb_v1_fmtowns_anm_pcm_sample(source[i]);
    return 1;
}
