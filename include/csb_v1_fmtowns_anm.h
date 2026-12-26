#ifndef CSB_V1_FMTOWNS_ANM_H
#define CSB_V1_FMTOWNS_ANM_H

#include <stddef.h>
#include <stdint.h>

/* F31 TOWNSIO.C F0060 converts each ANM source byte to the RF5C68
 * sign-magnitude representation using +0x80 and XOR 0x7f for the
 * positive half. Decode that representation for a linear host sample. */
static inline int csb_v1_fmtowns_anm_pcm_sample(uint8_t source)
{
    return source < 128u ? 127 - (int)source : 128 - (int)source;
}


#ifdef __cplusplus
extern "C" {
#endif

/*
 * CSB FM Towns ANM animation format parser.
 *
 * FM Towns animation files (TITLE.ANM, STORY.ANM, ENDING.ANM) use a
 * chunk-based format with the following structure:
 *
 *   "AN" header: 2-byte magic, version, flags, dimensions (320x200, 4bpp)
 *   Subchunks (2-byte ID + 2-byte BE16 size + data):
 *     "PL" — palette (16 colors, 4-bit RGB 0-15 per component)
 *     "SD" — sound data reference (CDDA track mapping)
 *     "EN" — encoded frame data
 *     "DL" — delta frame data
 *     "KD" — keyframe data (large compressed frame)
 *
 *   "BR" — wrapper/container (ENDING.ANM wraps multiple AN sections)
 *
 * ReDMCSB ANIM.C F2275 dispatches EN/DL chunks to ANIMIMG.C F8288.
 * The decoder below is a bounded, indexed-pixel rendition of that command
 * stream.  It has no host artwork or generated frame fallback: callers must
 * supply the original ANM bytes and a 320x200 source surface.
 */

#define CSB_FMTOWNS_ANM_MAGIC_AN     0x414Eu  /* "AN" */
#define CSB_FMTOWNS_ANM_MAGIC_BR     0x4252u  /* "BR" */
#define CSB_FMTOWNS_ANM_MAX_CHUNKS   256
#define CSB_FMTOWNS_ANM_PALETTE_SIZE 16
#define CSB_FMTOWNS_ANM_MAX_WIDTH    320u
#define CSB_FMTOWNS_ANM_MAX_HEIGHT   200u
#define CSB_FMTOWNS_ANM_FRAME_PIXELS \
    (CSB_FMTOWNS_ANM_MAX_WIDTH * CSB_FMTOWNS_ANM_MAX_HEIGHT)
#define CSB_FMTOWNS_ANM_MAX_LOOP_DEPTH 16u

/* Shared bounded implementation of ReDMCSB ANIMIMG.C F8288. The expected
 * dimensions are checked before decoding; malformed streams never write past
 * pixel_count. */
int csb_v1_fmtowns_anm_decode_f8288(const uint8_t *source,
                                    size_t source_size,
                                    uint8_t *pixels,
                                    size_t pixel_count,
                                    uint16_t expected_width,
                                    uint16_t expected_height);

typedef enum {
    CSB_FMTOWNS_ANM_CHUNK_UNKNOWN = 0,
    CSB_FMTOWNS_ANM_CHUNK_PL = 1,  /* palette */
    CSB_FMTOWNS_ANM_CHUNK_SD = 2,  /* sound data */
    CSB_FMTOWNS_ANM_CHUNK_EN = 3,  /* encoded frame */
    CSB_FMTOWNS_ANM_CHUNK_DL = 4,  /* delta frame */
    CSB_FMTOWNS_ANM_CHUNK_KD = 5,  /* keyframe data */
    CSB_FMTOWNS_ANM_CHUNK_BR = 6,  /* container wrapper */
    CSB_FMTOWNS_ANM_CHUNK_AN = 7,  /* animation header */
    CSB_FMTOWNS_ANM_CHUNK_FO = 8,  /* loop begin */
    CSB_FMTOWNS_ANM_CHUNK_NE = 9,  /* loop end */
    CSB_FMTOWNS_ANM_CHUNK_TD = 10, /* CD track table entry */
    CSB_FMTOWNS_ANM_CHUNK_TR = 11, /* play CD track table entry */
    CSB_FMTOWNS_ANM_CHUNK_SO = 12, /* play SD-indexed PCM record */
    CSB_FMTOWNS_ANM_CHUNK_MI = 13  /* fade CDDA */
} CSB_V1_FmtownsAnmChunkType;

typedef struct {
    CSB_V1_FmtownsAnmChunkType type;
    char     id[3];
    uint32_t offset;
    uint16_t size;
} CSB_V1_FmtownsAnmChunk;

typedef struct {
    uint8_t r, g, b;
} CSB_V1_FmtownsAnmColor;

/* Convert F31 F8292/F2261 ANM palette components to host RGB8. */
void csb_v1_fmtowns_anm_palette_rgb8(
    const CSB_V1_FmtownsAnmColor palette[CSB_FMTOWNS_ANM_PALETTE_SIZE],
    uint8_t rgb8[256][3]);

typedef struct {
    int      valid;
    uint16_t width;
    uint16_t height;
    uint8_t  bpp;
    uint8_t  version;
    uint8_t  flags;
    int      has_br_wrapper;
    int      chunk_count;
    int      palette_count;
    int      frame_count;
    int      keyframe_count;
    int      delta_count;
    CSB_V1_FmtownsAnmColor palette[CSB_FMTOWNS_ANM_PALETTE_SIZE];
    int      has_palette;
    uint32_t file_size;
} CSB_V1_FmtownsAnmReceipt;

typedef struct {
    int valid;
    uint16_t width;
    uint16_t height;
    uint32_t frame_index;
    uint32_t source_chunk_offset;
    uint32_t source_chunk_bytes;
    /* ReDMCSB ANIM.C F2275 stores the chunk attribute in G8204_ before
     * displaying EN/DL. FM Towns clamps it to five Timer-A ticks.  These are
     * source timer units, deliberately not host milliseconds. */
    uint16_t source_delay_ticks;
    uint16_t timer_a_ticks;
    /* ReDMCSB ANIM.C F2275 TD/TR: non-zero only when source commands before
     * this frame requested a specific physical CD-DA track. */
    uint16_t cdda_track;
    int cdda_track_requested;
    /* ReDMCSB ANIM.C F2275: SD retains an original PCM record and SO
     * selects it by its one-based source index.  F31's F0060 receives the
     * big-endian count word followed by exactly that many source bytes at
     * 5500 Hz and volume 100.  The offset is relative to the supplied ANM
     * buffer; it never points at copied or generated audio. */
    uint32_t pcm_source_offset;
    uint16_t pcm_source_bytes;
    uint16_t pcm_sample_rate_hz;
    uint16_t pcm_source_volume;
    uint32_t pcm_source_fnv1a;
    int pcm_requested;
    int source_was_delta;
    int palette_applied;
    CSB_V1_FmtownsAnmColor palette[CSB_FMTOWNS_ANM_PALETTE_SIZE];
    uint32_t pixel_fnv1a;
} CSB_V1_FmtownsAnmFrameReceipt;

/* F2262 source CDDA volume and fade latch, independent of F2275. */
typedef struct {
    int volume;
    int active;
} CSB_V1_FmtownsCddaFade;

/* Stateful F2275 interpreter. The caller supplies and retains the indexed
 * 320x200 work surface, matching the original animation player's retained
 * bitmap. It deliberately exposes Timer-A units rather than a guessed host
 * duration. */
typedef struct {
    const uint8_t *data;
    size_t size;
    size_t offset;
    uint16_t width;
    uint16_t height;
    uint16_t loop_count[CSB_FMTOWNS_ANM_MAX_LOOP_DEPTH];
    size_t loop_item_offset[CSB_FMTOWNS_ANM_MAX_LOOP_DEPTH];
    uint16_t cdda_track_table[32];
    uint32_t pcm_data_offset[32];
    uint16_t pcm_data_bytes[32];
    uint32_t presentation_frame_index;
    uint32_t chunks_visited;
    uint16_t loop_depth;
    uint16_t cdda_track_table_count;
    uint16_t pcm_data_count;
    uint16_t pending_cdda_track;
    int valid;
    int finished;
    int break_allowed;
    int key_pending; /* F0539 buffer, consumed only after BR1. */
    int cdda_track_pending;
    CSB_V1_FmtownsCddaFade cdda_fade;
    uint32_t pending_pcm_source_offset;
    uint16_t pending_pcm_source_bytes;
    uint32_t pending_pcm_source_fnv1a;
    int pcm_pending;
    int palette_seen;
    CSB_V1_FmtownsAnmColor palette[CSB_FMTOWNS_ANM_PALETTE_SIZE];
    /* MUSIC.C F0719 only changes the device and volume when music is on. */
    int cdda_enabled;
} CSB_V1_FmtownsAnmPlayback;

/* Probe whether a buffer looks like an FM Towns ANM file.
 * Checks for "AN" or "BR" magic at the start. */
int csb_v1_fmtowns_anm_probe(const uint8_t *data, size_t size);

/* Parse the ANM structure and extract palette and chunk inventory.
 * Returns 0 on success, -1 on error. */
int csb_v1_fmtowns_anm_parse(const uint8_t *data, size_t size,
                               CSB_V1_FmtownsAnmReceipt *out);

/* Decode frame_index (zero based) into one palette index per output pixel.
 * out_pixels must hold width*height bytes.  Earlier EN/DL chunks are applied
 * in source order, exactly as the F2275/F8288 animation path retains its
 * working bitmap.  Returns 0 on success and -1 on malformed or incomplete
 * source data. */
int csb_v1_fmtowns_anm_decode_frame(const uint8_t *data, size_t size,
                                    uint32_t frame_index,
                                    uint8_t *out_pixels,
                                    size_t out_pixel_capacity,
                                    CSB_V1_FmtownsAnmFrameReceipt *out);

/* Initialise and advance the original F2275 chunk stream. Step returns 1
 * when it has decoded one EN/DL frame, 2 when a queued key is consumed after
 * BR1, 0 at end of stream and -1 for malformed source data. Pixels must remain
 * allocated between calls. */
int csb_v1_fmtowns_anm_playback_init(const uint8_t *data, size_t size,
                                     CSB_V1_FmtownsAnmPlayback *out);
/* Advance the source F2262 music fade by one Timer-A tick. */
int csb_v1_fmtowns_cdda_fade_tick(CSB_V1_FmtownsCddaFade *fade);
int csb_v1_fmtowns_anm_playback_step(CSB_V1_FmtownsAnmPlayback *playback,
                                     uint8_t *pixels,
                                     size_t pixel_capacity,
                                     CSB_V1_FmtownsAnmFrameReceipt *out);

#ifdef __cplusplus
}
#endif

#endif /* CSB_V1_FMTOWNS_ANM_H */
