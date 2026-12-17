#ifndef CSB_V1_FMTOWNS_SWOOSH_H
#define CSB_V1_FMTOWNS_SWOOSH_H
#include <stddef.h>
#include <stdint.h>

enum {
    CSB_FMTOWNS_SWOOSH_PIXELS = 320 * 200,
    CSB_FMTOWNS_SWOOSH_PCM_BYTES = 4451,
    CSB_FMTOWNS_SWOOSH_PCM_RATE = 5500,
    CSB_FMTOWNS_SWOOSH_START_AUDIO = 1,
    CSB_FMTOWNS_SWOOSH_START_TITLE = 2
};

typedef struct {
    unsigned elapsed_vbl;
    unsigned post_sound_vbl;
    int sound_wait_finished;
    int audio_started;
    int palette_step;
    int finished;
    uint8_t palette_rgb6[16][3];
} CSB_V1_FmtownsSwoosh;

/* The executable remains owned by the caller. No original bytes are embedded.
 * Decode only the authenticated F31 ANIMTW.EXP logo and sound spans. */
int csb_v1_fmtowns_swoosh_init(CSB_V1_FmtownsSwoosh *state,
    const uint8_t *executable, size_t executable_size,
    uint8_t *pixels, size_t pixel_capacity,
    const uint8_t **pcm, size_t *pcm_size);

/* Advance by one native vertical blank. sound_complete must reflect the
 * transport's completion after START_AUDIO. Returns event flags once. */
int csb_v1_fmtowns_swoosh_vbl(CSB_V1_FmtownsSwoosh *state, int sound_complete);

/* F31 F0060 consumes unsigned, midpoint-biased PCM. Convert for a signed
 * host audio transport without modifying the original executable bytes. */
int csb_v1_fmtowns_swoosh_signed_pcm(const uint8_t *source, size_t count,
    int8_t *destination, size_t capacity);
#endif
