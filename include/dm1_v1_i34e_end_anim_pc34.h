#ifndef DM1_V1_I34E_END_ANIM_PC34_H
#define DM1_V1_I34E_END_ANIM_PC34_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DM1_V1_I34E_END_ANIM_MAX_BYTES (1024u * 1024u)
#define DM1_V1_I34E_END_ANIM_MAX_LOOPS 16u
#define DM1_V1_I34E_END_ANIM_MAX_RESOURCES 32u
#define DM1_V1_I34E_END_ANIM_MAX_TRANSITIONS 1000000u
#define DM1_V1_I34E_END_GRAPHICS_MAX_BYTES (4u * 1024u * 1024u)
#define DM1_V1_I34E_END_GRAPHICS_MAX_ENTRIES 4096u

/* Selected PC34 ANIM.C main:1970-2135 control operations. These are source
 * commands, not acknowledgements that a renderer/audio backend ran them. */
typedef enum {
    DM1_V1_I34E_END_RECORD = 1,
    DM1_V1_I34E_END_FRAME,
    DM1_V1_I34E_END_RESOURCE,
    DM1_V1_I34E_END_SOUND,
    DM1_V1_I34E_END_WAIT_COUNTER,
    DM1_V1_I34E_END_WAIT_SOUND,
    DM1_V1_I34E_END_PALETTE_P8,
    DM1_V1_I34E_END_PALETTE_PL,
    DM1_V1_I34E_END_CURTAIN,
    DM1_V1_I34E_END_ERASE,
    DM1_V1_I34E_END_CLEAR,
    DM1_V1_I34E_END_BREAK_POLICY,
    DM1_V1_I34E_END_DONE
} DM1_V1I34EEndEventKindPc34;

typedef struct {
    DM1_V1I34EEndEventKindPc34 kind;
    uint16_t tag; /* Big-endian ASCII pair, e.g. EN=0x454e. */
    uint16_t attribute;
    size_t offset;        /* Original script record offset. */
    const uint8_t *bytes; /* Borrowed frame/palette/SD payload. */
    size_t byte_count;
    uint32_t frame_index;    /* One-based expanded frame number. */
    uint16_t resource_id;    /* One-based script resource slot. */
    uint16_t graphics_entry; /* TD GRAPHICS.DAT entry, otherwise 0. */
    uint16_t sample_count;   /* SD count; TD resolution is separate. */
    uint16_t requested_rate; /* SO requests 5000, not exact output Hz. */
    uint16_t volume;         /* SO source volume 3. */
    int signed_pcm;          /* SD bytes need +128 into separate output. */
    int curtain_visible;
} DM1_V1I34EEndEventPc34;

typedef struct {
    uint16_t tag, attribute, sample_count;
    const uint8_t *samples;
    size_t byte_count;
} DM1_V1I34EEndResourcePc34;

typedef struct {
    uint16_t remaining;
    size_t target;
} DM1_V1I34EEndLoopPc34;

/* Single-writer parser state; fields are private to the API. The caller
 * retains immutable script bytes for this entire state lifetime. No heap,
 * decoder, device, timer, file, pixel or external resource ownership. */
typedef struct {
    const uint8_t *data;
    size_t size, offset, pending_jump;
    uint32_t transitions, budget, frames;
    unsigned depth, resource_count, queued, cursor;
    int valid, finishing, finished, break_allowed;
    int start_erase, end_erase, hold_palette;
    uint8_t palette_cache[64];
    DM1_V1I34EEndLoopPc34 loops[DM1_V1_I34E_END_ANIM_MAX_LOOPS];
    DM1_V1I34EEndResourcePc34 resources[DM1_V1_I34E_END_ANIM_MAX_RESOURCES];
    DM1_V1I34EEndEventPc34 events[6];
} DM1_V1I34EEndAnimPc34;

/* Explicit I34E source policy (MEDIA707 also names I34M), not edition
 * authentication. The owner must admit the actual source/data revision.
 * AN 320x200x4 and all physical record bounds are checked. Budget is 1..MAX.
 * start_erase/end_erase/hold_palette correspond to -as/-ae/-ah. No implicit
 * ANIM -ab looping, -ad wait bypass or key interruption is implemented. */
int dm1_v1_i34e_end_anim_pc34_init(DM1_V1I34EEndAnimPc34 *state,
                                   const uint8_t *data, size_t size,
                                   uint32_t transition_budget, int start_erase,
                                   int end_erase, int hold_palette);

/* Return 1 for an event, 0 after DONE, -1 for invalid data/budget exhaustion.
 * The consumer completes each operation before asking for the next event.
 * FRAME assigns G8204=attribute BEFORE decode/presentation. WAIT_COUNTER
 * waits that same counter, not a second reset/delay. CURTAIN follows FRAME.
 * P8 is the original F8294 command (a no-op in the selected VGA driver).
 * PL emits 64 raw index/R/G/B nibble bytes on an actual G8212 cache change.
 * DO and BN are default-skip records, not EOF opcodes. BR reports policy;
 * caller-controlled cancellation must not be mistaken for completed EOF.
 * Error/completion leaves out_event unchanged. See ANIM.C:1970-2135. */
int dm1_v1_i34e_end_anim_pc34_next(DM1_V1I34EEndAnimPc34 *state,
                                   DM1_V1I34EEndEventPc34 *out_event);

/* ANIM.C:2117-2121: admit a pending keyboard break only after all
 * operations/waits of a record. On success subsequent next calls execute
 * the ordinary end erase/curtain/DONE cleanup; the owner records interruption
 * separately from natural EOF. A refused request leaves the VM unchanged. */
int dm1_v1_i34e_end_anim_pc34_request_break(DM1_V1I34EEndAnimPc34 *state);

/* Borrowed immutable PC34 GRAPHICS.DAT directory. The caller retains its
 * bytes through every returned PCM view. No decompression/extraction/cache. */
typedef struct {
    const uint8_t *bytes;
    size_t size;
    uint16_t count;
} DM1_V1I34EEndResourcesPc34;

typedef struct {
    const uint8_t *samples; /* Borrowed unsigned TD PCM. */
    size_t count;
    unsigned requested_rate;
    unsigned timer_divisor;
    unsigned volume;
} DM1_V1I34EEndPcmPc34;

/* ANIM.C F8304:1710-1752: LE 8001 directory with four tables; every stored
 * range is validated against the immutable buffer. Maximum 4 MiB / 4096 rows.
 */
int dm1_v1_i34e_end_resources_pc34_init(
    DM1_V1I34EEndResourcesPc34 *out_resources, const uint8_t *bytes,
    size_t size);

/* ANIM.C F8306:1774-1807 reads stored bytes directly; never LZW-decodes.
 * F8302: BE16 count followed by unsigned PCM, volume 3/requested_rate 5000.
 * IBMIO.C F8120:1966 truncates its source constant 1193180/5000 to divisor
 * 238. This reports the programmed divisor, not measured output cadence.
 * No audio playback.
 * The whole directory is revalidated; failure clears the output view. */
int dm1_v1_i34e_end_resources_pc34_pcm(
    const DM1_V1I34EEndResourcesPc34 *resources, unsigned index,
    DM1_V1I34EEndPcmPc34 *out_pcm);

#ifdef __cplusplus
}
#endif
#endif
