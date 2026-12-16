#ifndef CSB_V1_AMIGA_ENDA_PLAYBACK_H
#define CSB_V1_AMIGA_ENDA_PLAYBACK_H

#include "csb_v1_amiga_enda_dat.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CSB_V1_AMIGA_ENDA_LOOP_DEPTH 16u

typedef enum {
    CSB_V1_AMIGA_ENDA_EVENT_NONE = 0,
    CSB_V1_AMIGA_ENDA_EVENT_BREAK_CONTROL,
    CSB_V1_AMIGA_ENDA_EVENT_PALETTE,
    CSB_V1_AMIGA_ENDA_EVENT_BASE_FRAME,
    CSB_V1_AMIGA_ENDA_EVENT_DELTA_FRAME,
    CSB_V1_AMIGA_ENDA_EVENT_SOUND,
    CSB_V1_AMIGA_ENDA_EVENT_DONE
} CSB_V1_AmigaEndaEventKind;

typedef struct {
    CSB_V1_AmigaEndaEventKind kind;
    uint32_t record_offset;
    uint32_t payload_offset;
    uint16_t byte_count;
    uint16_t attribute;
    uint16_t duration_vbl;
    uint16_t sound_data_index;
    uint16_t sample_bytes;
    uint32_t sample_offset;
    uint8_t left_volume;
    uint8_t right_volume;
    int16_t period;
} CSB_V1_AmigaEndaEvent;

typedef struct {
    const uint8_t *data;
    size_t size;
    size_t next_offset;
    uint16_t wait_vbl;
    uint32_t pending_vbl;
    uint8_t clock_started;
    uint8_t loop_depth;
    uint8_t finished;
    struct {
        size_t branch_offset;
        uint16_t remaining;
    } loops[CSB_V1_AMIGA_ENDA_LOOP_DEPTH];
    CSB_V1_AmigaEndaReceipt inventory;
} CSB_V1_AmigaEndaPlayback;

/* Initialize only after the complete animation passes the bounded inventory
 * decoder. The source buffer must remain alive through playback. */
int csb_v1_amiga_enda_playback_init(CSB_V1_AmigaEndaPlayback *playback,
                                    const uint8_t *data, size_t size);

/* Advance by elapsed Amiga VBLs. Returns 1 with an event, 0 while waiting or
 * after DO, and -1 for malformed control flow. Each image event sets its own
 * post-frame wait from ANIMSTEP.Attribute, matching F1204/F1205. Excess
 * elapsed VBLs remain banked; call again with zero to drain due events. */
int csb_v1_amiga_enda_playback_advance(
    CSB_V1_AmigaEndaPlayback *playback, uint32_t elapsed_vbl,
    CSB_V1_AmigaEndaEvent *event);

#ifdef __cplusplus
}
#endif

#endif
