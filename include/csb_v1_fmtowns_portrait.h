#ifndef CSB_V1_FMTOWNS_PORTRAIT_H
#define CSB_V1_FMTOWNS_PORTRAIT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * CSB FM Towns champion portrait .CMP decoder.
 *
 * Each .CMP file is 508 bytes with a 44-byte header followed by
 * 464 bytes of Atari ST four-plane data (32x29 portrait).
 *
 * Header layout (all words are big-endian on the F31 media):
 *   0-1:   uint16 identifier (0x91A7 after C06's byte swap)
 *   2-3:   uint16 dungeon identifier
 *   4-5:   uint16 platform identifier
 *   6-7:   uint16 CMP format marker (must be 1)
 *   8-9:   uint16 CMP flags (bit 15 must be clear)
 *   10-15: 6 reserved/zero bytes
 *   16-23: Champion first name (8 bytes, null-padded ASCII)
 *   24-43: Champion title (20 bytes, null-padded ASCII)
 *   44-507: Atari ST 4-plane pixels (32x29 = 928 pixels, 464 bytes)
 *
 * ReDMCSB PORTRAIT.C F7251 converts the payload to the F31 chunky bitmap.
 */

#define CSB_FMTOWNS_PORTRAIT_FILE_SIZE     508u
#define CSB_FMTOWNS_PORTRAIT_HEADER_SIZE   44u
#define CSB_FMTOWNS_PORTRAIT_DATA_SIZE     464u
#define CSB_FMTOWNS_PORTRAIT_WIDTH         32u
#define CSB_FMTOWNS_PORTRAIT_HEIGHT        29u
#define CSB_FMTOWNS_PORTRAIT_PIXEL_COUNT   928u
#define CSB_FMTOWNS_PORTRAIT_NAME_LEN      8u
#define CSB_FMTOWNS_PORTRAIT_TITLE_LEN     20u
#define CSB_FMTOWNS_PORTRAIT_IDENTIFIER    0xA791u
#define CSB_FMTOWNS_PORTRAIT_COUNT         24u

typedef struct {
    int      valid;
    uint16_t identifier;
    char     name[CSB_FMTOWNS_PORTRAIT_NAME_LEN + 1];
    char     title[CSB_FMTOWNS_PORTRAIT_TITLE_LEN + 1];
    uint32_t pixel_fnv1a;
} CSB_V1_FmtownsPortraitReceipt;

/* Probe whether a buffer is a C06-admissible FM Towns CSB portrait .CMP
 * file.  F7002_ReadCMP rejects the record unless its byte-swapped magic is
 * 0x91A7, its format marker is one, and flag bit 15 is clear. */
int csb_v1_fmtowns_portrait_probe(const uint8_t *data, size_t size);

/* Decode a .CMP portrait to indexed 4bpp pixels (one byte per pixel) using
 * the F31 PORTRAIT.C F7251 planar conversion. indexed_pixels must have
 * capacity for at least 928 bytes.
 * Returns 1 on success, 0 on failure. */
int csb_v1_fmtowns_portrait_decode(const uint8_t *data, size_t size,
                                    uint8_t *indexed_pixels,
                                    size_t pixel_capacity,
                                    CSB_V1_FmtownsPortraitReceipt *receipt);

/* Decode the 464-byte planar payload of a .CMP record (PORTRAIT.C F7251).
 * Portraits inside MINI.DAT and CSBGAME.DAT are packed, not planar; use
 * csb_v1_fmtowns_portrait_decode_packed for those. */
int csb_v1_fmtowns_portrait_decode_planar(const uint8_t *planar_bytes,
                                           size_t planar_size,
                                           uint8_t *indexed_pixels,
                                           size_t pixel_capacity);

/* Inverse F7252 conversion. It emits the 464-byte Atari ST planar payload of
 * a .CMP record; callers supply the source-indexed colours. */
int csb_v1_fmtowns_portrait_encode_planar(const uint8_t *indexed_pixels,
                                           size_t pixel_count,
                                           uint8_t *planar_bytes,
                                           size_t planar_capacity);

/* Saved F31 games (MINI.DAT, CSBGAME.DAT) store each 32x29 portrait as F7251's
 * output: two pixels per byte with the left pixel in the low nibble. */
int csb_v1_fmtowns_portrait_decode_packed(const uint8_t *packed_bytes,
                                           size_t packed_size,
                                           uint8_t *indexed_pixels,
                                           size_t pixel_capacity);
int csb_v1_fmtowns_portrait_encode_packed(const uint8_t *indexed_pixels,
                                           size_t pixel_count,
                                           uint8_t *packed_bytes,
                                           size_t packed_capacity);

/* Convert one 464-byte portrait between the .CMP and saved-game layouts. */
int csb_v1_fmtowns_portrait_planar_to_packed(const uint8_t *planar_bytes,
                                              uint8_t *packed_bytes);
int csb_v1_fmtowns_portrait_packed_to_planar(const uint8_t *packed_bytes,
                                              uint8_t *planar_bytes);

#ifdef __cplusplus
}
#endif

#endif /* CSB_V1_FMTOWNS_PORTRAIT_H */
