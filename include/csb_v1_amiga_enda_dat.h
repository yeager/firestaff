#ifndef CSB_V1_AMIGA_ENDA_DAT_H
#define CSB_V1_AMIGA_ENDA_DAT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Source-backed inventory for the CSB Amiga ENDA.DAT animation stream.
 * ReDMCSB ANIM.C F1184 stores SD records in encounter order. F1186 reads the
 * four SO_DATA bytes immediately after an SO header, even when ByteCount is
 * zero; those bytes can therefore overlap the following record header. */
#define CSB_V1_AMIGA_ENDA_MAX_SOUND_DATA 32u
#define CSB_V1_AMIGA_ENDA_MAX_SOUND_EVENTS 64u

typedef struct {
    uint32_t record_offset;
    uint32_t preceding_delta_count;
    uint32_t sample_offset;
    uint16_t sample_bytes;
    uint16_t sound_data_index;
    uint16_t left_volume;
    uint16_t right_volume;
    int16_t period;
} CSB_V1_AmigaEndaSoundEvent;

typedef struct {
    uint32_t record_count;
    uint32_t delta_count;
    uint16_t sound_data_count;
    uint16_t sound_event_count;
    uint16_t for_loop_count;
    uint16_t first_for_loop_attribute;
    uint32_t first_for_loop_offset;
    uint8_t ended_with_do;
    CSB_V1_AmigaEndaSoundEvent
        sound_events[CSB_V1_AMIGA_ENDA_MAX_SOUND_EVENTS];
} CSB_V1_AmigaEndaReceipt;

/* Walk the bounded big-endian ANIMSTEP stream and resolve every SO record
 * through the preceding SD table, matching ReDMCSB ANIM.C F1184/F1186/F1207.
 * This inventories source cues; it does not play audio or render ENDA. */
int csb_v1_amiga_enda_dat_decode(const uint8_t *data, size_t size,
                                 CSB_V1_AmigaEndaReceipt *out);

#ifdef __cplusplus
}
#endif

#endif
