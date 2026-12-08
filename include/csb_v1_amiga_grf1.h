#ifndef CSB_V1_AMIGA_GRF1_H
#define CSB_V1_AMIGA_GRF1_H

#include <stddef.h>
#include <stdint.h>

#define CSB_V1_AMIGA_GRF1_WIDTH  320u
#define CSB_V1_AMIGA_GRF1_HEIGHT 200u

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint16_t width;
    uint16_t height;
    size_t source_bytes_consumed;
    size_t decoded_pixel_count;
} CSB_V1_AmigaGrf1FrameReceipt;

typedef struct {
    uint16_t width;
    uint16_t height;
    uint16_t duration_vbl;
    uint16_t delta_index;
    size_t source_bytes_consumed;
    size_t decoded_pixel_count;
} CSB_V1_AmigaGrf1DeltaReceipt;

/* ReDMCSB EXPAND.C F0466 decodes these graphic command streams for both
 * EN and DL records in the Amiga ANIM module. The input begins immediately
 * after ANIMSTEP.Attribute; pass the remaining FTL bytes because F0466 may
 * read through a declared record boundary before reaching 320x200 pixels. */
int csb_v1_amiga_grf1_decode_base(
    const uint8_t *stream, size_t stream_size,
    uint8_t *pixels, size_t pixel_capacity,
    CSB_V1_AmigaGrf1FrameReceipt *out);
int csb_v1_amiga_grf1_apply_delta(
    const uint8_t *stream, size_t stream_size,
    uint8_t *pixels, size_t pixel_capacity,
    CSB_V1_AmigaGrf1DeltaReceipt *out);

#ifdef __cplusplus
}
#endif

#endif
