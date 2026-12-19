#ifndef CSB_V1_AMIGA_ENDA_RUNTIME_H
#define CSB_V1_AMIGA_ENDA_RUNTIME_H

#include "csb_v1_amiga_enda_playback.h"
#include "csb_v1_amiga_grf1.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CSB_V1_AMIGA_ENDA_FRAME_BYTES \
    (CSB_V1_AMIGA_GRF1_WIDTH * CSB_V1_AMIGA_GRF1_HEIGHT)
#define CSB_V1_AMIGA_ENDA_ZERO_DELAY_LIMIT 4096u

typedef struct {
    CSB_V1_AmigaEndaPlayback playback;
    uint8_t pixels[CSB_V1_AMIGA_ENDA_FRAME_BYTES];
    uint8_t palette_rgb4[16][3];
    uint8_t pending_palette_rgb4[16][3];
    uint32_t base_frame_count;
    uint32_t delta_frame_count;
    uint32_t palette_event_count;
    uint32_t sound_event_count;
    int palette_pending;
    int initialized;
    int breakable;
    int finished;
} CSB_V1_AmigaEndaRuntime;

typedef void (*CSB_V1_AmigaEndaSoundCallback)(
    void *context, const CSB_V1_AmigaEndaEvent *event);

/* Initialize from the original, authenticated ENDA stream. The stream must
 * remain alive while this runtime is active. */
int csb_v1_amiga_enda_runtime_init(CSB_V1_AmigaEndaRuntime *runtime,
                                   const uint8_t *data, size_t size);

/* Advance the source PAL VBlank clock. Return 1 when a decoded image frame
 * changes, 0 while waiting, 2 after DO, and -1 for malformed media. Control
 * records and SO events run in source order without consuming extra VBlanks. */
int csb_v1_amiga_enda_runtime_advance(
    CSB_V1_AmigaEndaRuntime *runtime, uint32_t elapsed_vbl,
    CSB_V1_AmigaEndaSoundCallback play_sound, void *sound_context);

#ifdef __cplusplus
}
#endif

#endif
