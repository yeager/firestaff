#ifndef FIRESTAFF_DM1_I34E_END_PLAYBACK_PC34_H
#define FIRESTAFF_DM1_I34E_END_PLAYBACK_PC34_H
#include "dm1_v1_i34e_end_anim_pc34.h"
#ifdef __cplusplus
extern "C" {
#endif

/* The caller authenticates and retains immutable END/GRAPHICS buffers.
 * Pump services host focus/quit and reports queued keyboard input only;
 * mouse clicks do not implement ANIM.C:2117's F0539 keyboard break. */
typedef struct {
    void *user;
    uint64_t (*ticks)(void *user);
    int (*pump)(void *user, int *keyboard_pending); /* 1 continue, 0 quit */
    void (*idle)(void *user);
    /* NULL palette preserves the prior screen palette during initial erase.
     * Other palettes are VGA RGB6, already curtain-masked. */
    int (*present)(void *user, const uint8_t *pixels,
                   const uint8_t (*palette)[3],
                   DM1_V1I34EEndEventKindPc34 operation, uint32_t frame);
    int (*sound)(void *user, const uint8_t *bytes, size_t count,
                 int signed_pcm, unsigned divisor, unsigned volume);
    int (*sound_done)(void *user); /* 1 done, 0 waiting, -1 error */
} DM1_V1I34EEndPlaybackHostPc34;

typedef struct {
    unsigned frames, sounds, resources, presents, erases;
    unsigned counter_waits, sound_waits;
    int completed, interrupted, host_quit;
} DM1_V1I34EEndPlaybackReceiptPc34;

/* Derive END only within the virtual installation owning admitted graphics.
 * Strip a DATA/EUDATA directory, preserve nested archive/package prefixes, and
 * never fall back to another package at the outer archive root. Loose
 * directory case/ambiguity resolution remains a frontend operation. */
int dm1_v1_pc34_end_virtual_path(const char *graphics_path, char *out, size_t capacity);

/* Synchronous source continuation with a responsive host pump. Returns 1
 * for natural EOF after cleanup, 2 for source-admitted keyboard interruption,
 * 3 for host quit, 0 for invalid data/backend failure. No file I/O or media
 * ownership. start/end erase follow ANIM -as/-ae; hold palette is -ah.
 * Initial pixels are the previous screen, never a generated replacement. */
int dm1_v1_i34e_end_playback_pc34_run(
    const uint8_t *script, size_t script_size,
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t *initial_pixels,
    int start_erase, int end_erase, int hold_palette,
    const DM1_V1I34EEndPlaybackHostPc34 *host,
    DM1_V1I34EEndPlaybackReceiptPc34 *receipt);
#ifdef __cplusplus
}
#endif
#endif
