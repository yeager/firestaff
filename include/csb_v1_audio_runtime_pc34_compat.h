#ifndef FIRESTAFF_CSB_V1_AUDIO_RUNTIME_PC34_COMPAT_H
#define FIRESTAFF_CSB_V1_AUDIO_RUNTIME_PC34_COMPAT_H

/*
 * CSB V1 audio runtime boundary.
 *
 * Source anchors:
 *   ReDMCSB DEFS.H:135-138                  sound play modes
 *   ReDMCSB SOUND.C F0060:887-931,1164-1246 Atari ST sound playback
 *   ReDMCSB SOUND.C F0061:1144-1307         PSG loud-table amplitude writes
 *   ReDMCSB SOUND.C F0064:1632-1638         pending sound arbitration
 *   ReDMCSB SOUND.C F0065:1804-1865         one pending sound flushed per tick
 *   ReDMCSB GAMELOOP.C:114-115              flush before damage/time advance
 *   ReDMCSB LOADSAVE.C F0433:1530/F0435:2739 LastCreatureAttackTime save/load
 *   ReDMCSB PROJEXPL.C:5                    LastCreatureAttackTime initial -200
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CSB_V1_SOUND_NONE (-1)
#define CSB_V1_SOUND_COUNT 35
#define CSB_V1_ATARI_ST_SOUND_COUNT 22
/* SOUND.C may complete more than one immediate F0064 request before M11's
 * next host sync. Keep a bounded ordered history so the transport does not
 * collapse those source-owned writes into the last sound index. */
#define CSB_V1_AUDIO_COMPLETED_EVENT_CAPACITY 64u

#define CSB_V1_SOUND_METALLIC_THUD 0
#define CSB_V1_SOUND_SWITCH 1
#define CSB_V1_SOUND_DOOR_RATTLE 2
#define CSB_V1_SOUND_WOODEN_THUD_ATTACK_TROLIN_ANTMAN_STONE_GOLEM 4
#define CSB_V1_SOUND_STRONG_EXPLOSION 5
#define CSB_V1_SOUND_WEAK_EXPLOSION 6
#define CSB_V1_ATARI_ST_SOUND_WEAK_EXPLOSION 20
#define CSB_V1_SOUND_SCREAM 7
#define CSB_V1_SOUND_SWALLOW 8
#define CSB_V1_SOUND_COMBAT 13
#define CSB_V1_SOUND_BUZZ 14
#define CSB_V1_SOUND_PARTY_DAMAGED 15
#define CSB_V1_SOUND_SPELL 16
#define CSB_V1_SOUND_ATTACK_SCORPION 20
#define CSB_V1_SOUND_MOVE_ANIMATED_ARMOUR_DETH_KNIGHT 28
#define CSB_V1_SOUND_MOVE_COUATL_GIANT_WASP_MUNCHER 29
#define CSB_V1_SOUND_MOVE_MUMMY_TROLIN_ANTMAN_STONE_GOLEM_GIGGLER_VEXIRK_DEMON 30
#define CSB_V1_SOUND_MOVE_SCREAMER_ROCKPILE_WORM_PAIN_RAT_SCORPION_OITU 31
#define CSB_V1_SOUND_MOVE_SWAMP_SLIME_WATER_ELEMENTAL 32
#define CSB_V1_SOUND_MOVE_RED_DRAGON 33
#define CSB_V1_SOUND_MOVE_SKELETON 34

#define CSB_V1_MODE_DO_NOT_PLAY (-1)
#define CSB_V1_MODE_PLAY_IMMEDIATELY 0
#define CSB_V1_MODE_PLAY_IF_PRIORITIZED 1
#define CSB_V1_MODE_PLAY_ONE_TICK_LATER 2

typedef struct CsbV1AudioRequest {
    int16_t soundIndex;
    int16_t mapX;
    int16_t mapY;
    int16_t mode;
    int16_t volume;
    uint8_t priority;
} CsbV1AudioRequest;

typedef struct CsbV1AudioCompletedEvent {
    uint32_t sequence;
    int16_t soundIndex;
    /* PC3.4 SOUND.C F0064 resolves a three-step distance volume before
     * immediate playback or pending-sound arbitration. */
    int16_t volume;
    /* A31/A35 F0505/F0060 preserve the source's independent Paula channels. */
    uint8_t leftVolume;
    uint8_t rightVolume;
} CsbV1AudioCompletedEvent;

typedef struct CsbV1AudioRuntime {
    int16_t pendingSoundIndex;
    int16_t pendingVolume;
    uint8_t pendingPriority;
    /* Amiga MEDIA413 F0064/F0065 owns two spatially ranked sound slots. */
    int16_t amigaPendingSoundIndex[2];
    uint8_t amigaPendingLeftVolume[2];
    uint8_t amigaPendingRightVolume[2];
    uint8_t amigaPendingPriority[2];
    /* F31 SOUND.C F0064/F0065 keeps one maximum volume per sound index. */
    int16_t fmtownsPendingVolume[CSB_V1_SOUND_COUNT];
    int16_t lastPlayedSoundIndex;
    int32_t lastCreatureAttackTime;
    uint32_t totalRequests;
    uint32_t totalImmediatePlays;
    uint32_t totalPendingFlushes;
    uint32_t totalRejectedRequests;
    uint32_t totalCompletedPlays;
    CsbV1AudioCompletedEvent
        completedEvents[CSB_V1_AUDIO_COMPLETED_EVENT_CAPACITY];
} CsbV1AudioRuntime;

typedef struct CsbV1AudioSaveSnapshot {
    int32_t lastCreatureAttackTime;
} CsbV1AudioSaveSnapshot;

/* PC 3.4 source-owned sound routing. ReDMCSB DATA.C keeps this table in the
 * executable; it is not encoded inside GRAPHICS.DAT graphic 562. */
typedef struct CsbV1Pc34SoundSpec {
    uint16_t graphicIndex;
    uint8_t period;
    uint8_t priority;
    uint8_t loudDistance;
    uint8_t softDistance;
} CsbV1Pc34SoundSpec;

/* A bounded, source-owned PC3.4 sound payload. DATA.C selects its graphic
 * index and IO.C F0060 passes exactly byteCount bytes beginning at bytes[2]
 * to the active PC sound driver. The caller owns no storage and must release
 * the payload with csb_v1_audio_runtime_pc34_sound_payload_free(). */
typedef struct CsbV1Pc34SoundPayload {
    uint8_t *bytes;
    size_t byteCount;
    CsbV1Pc34SoundSpec spec;
} CsbV1Pc34SoundPayload;

/* ReDMCSB DATA.C MEDIA413 (A20/A21/A22): the 22 sounds actually present in
 * Atari ST GRAPHICS.DAT. Later table rows explicitly name absent ST data and
 * must remain silent instead of addressing the following hidden-code items. */
typedef struct CsbV1AtariStSoundSpec {
    uint16_t graphicIndex;
    uint8_t period;
    uint8_t priority;
    uint8_t loudDistance;
    uint8_t softDistance;
} CsbV1AtariStSoundSpec;

typedef struct CsbV1AtariStSoundPayload {
    uint8_t *bytes;
    size_t byteCount;
    CsbV1AtariStSoundSpec spec;
} CsbV1AtariStSoundPayload;

/* ReDMCSB SOUND.C F0060 supplies a u16be output-count followed by packed
 * high-nibble-first amplitude commands. A zero command repeats initialLevel
 * or the previous nonzero command for a variable-length run. */
typedef struct CsbV1StSoundDecodeResult {
    size_t sampleCount;
    size_t encodedBytesConsumed;
} CsbV1StSoundDecodeResult;

/* ReDMCSB SOUND.C F1051 / F0709 (Amiga 3.1/3.3): F1051 allocates the
 * graphic's decompressed-byte-count and hands F0709 everything after the
 * leading two source bytes.  Those bytes are not a PCM length field: F1051
 * gets the playback length from the GRAPHICS.DAT item table. */
typedef struct CsbV1AmigaSoundPayloadView {
    const uint8_t* samples;
    size_t byteCount;
} CsbV1AmigaSoundPayloadView;

/* ReDMCSB DATA.C:1264-1310, A31E/A31M/A33M/A35E/A35M branch. The Amiga
 * hardware period differs from PC3.4's PIT divisor, so retain its own row. */
typedef struct CsbV1AmigaSoundSpec {
    uint16_t graphicIndex;
    uint8_t period;
    uint8_t priority;
} CsbV1AmigaSoundSpec;

typedef struct CsbV1AmigaSoundPayload {
    uint8_t *bytes;
    size_t byteCount;
    CsbV1AmigaSoundSpec spec;
} CsbV1AmigaSoundPayload;

typedef struct CsbV1FmtownsSoundPayload {
    uint8_t *bytes;
    size_t byteCount;
    CsbV1Pc34SoundSpec spec;
} CsbV1FmtownsSoundPayload;

/* F0061 selects all three PSG amplitude registers from its loud table. */
typedef struct CsbV1PsgChannelAmplitudes {
    uint8_t channelA;
    uint8_t channelB;
    uint8_t channelC;
} CsbV1PsgChannelAmplitudes;

void csb_v1_audio_runtime_init(CsbV1AudioRuntime* runtime);
int csb_v1_audio_runtime_request(CsbV1AudioRuntime* runtime,
                                 const CsbV1AudioRequest* request);
int csb_v1_audio_runtime_request_amiga(CsbV1AudioRuntime* runtime,
                                       int16_t soundIndex,
                                       uint8_t leftVolume,
                                       uint8_t rightVolume,
                                       uint8_t priority,
                                       int16_t mode);
int csb_v1_audio_runtime_request_fmtowns(CsbV1AudioRuntime* runtime,
                                         const CsbV1AudioRequest* request);
int csb_v1_audio_runtime_flush_pending(CsbV1AudioRuntime* runtime);
int csb_v1_audio_runtime_flush_pending_amiga(CsbV1AudioRuntime* runtime);
int csb_v1_audio_runtime_flush_pending_fmtowns(CsbV1AudioRuntime* runtime);
/* Return the source-completed sound at a one-based sequence number. The
 * event is available only while it remains inside the bounded history. */
int csb_v1_audio_runtime_completed_play_at(
    const CsbV1AudioRuntime* runtime,
    uint32_t sequence,
    int16_t* outSoundIndex);
/* As above, retaining the source F0064 volume resolved before the event was
 * queued. outVolume may be NULL when a caller only needs the sound index. */
int csb_v1_audio_runtime_completed_play_details_at(
    const CsbV1AudioRuntime* runtime,
    uint32_t sequence,
    int16_t* outSoundIndex,
    int16_t* outVolume);
int csb_v1_audio_runtime_completed_play_stereo_details_at(
    const CsbV1AudioRuntime* runtime,
    uint32_t sequence,
    int16_t* outSoundIndex,
    uint8_t* outLeftVolume,
    uint8_t* outRightVolume);
void csb_v1_audio_runtime_record_creature_attack(CsbV1AudioRuntime* runtime,
                                                 int32_t gameTime);
void csb_v1_audio_runtime_save_snapshot(const CsbV1AudioRuntime* runtime,
                                        CsbV1AudioSaveSnapshot* outSnapshot);
void csb_v1_audio_runtime_load_snapshot(CsbV1AudioRuntime* runtime,
                                        const CsbV1AudioSaveSnapshot* snapshot);

/* Returns the immutable ReDMCSB DATA.C I34E/I34M table row for soundIndex,
 * or NULL when the index is outside the PC 3.4 sound domain. */
const CsbV1Pc34SoundSpec*
csb_v1_audio_runtime_pc34_sound_spec(int16_t soundIndex);

/* Load one original PC3.4 GRAPHICS.DAT sound record. This accepts only an
 * uncompressed source entry whose F0060 u16be byte count exactly consumes the
 * record apart from the original two-byte GRAPHICS.DAT tail. It returns 1 on
 * success, 0 for malformed/unavailable source data, and never fabricates
 * sample data. */
int csb_v1_audio_runtime_load_pc34_sound_payload(
    const char *graphicsDatPath,
    int16_t soundIndex,
    CsbV1Pc34SoundPayload *outPayload);
void csb_v1_audio_runtime_pc34_sound_payload_free(
    CsbV1Pc34SoundPayload *payload);

const CsbV1AtariStSoundSpec*
csb_v1_audio_runtime_atari_st_sound_spec(int16_t soundIndex);
/* Load one authentic Atari ST SND1 record from GRAPHICS.DAT. Archive-member
 * virtual paths are consumed in RAM by the native loader; nothing is
 * extracted to disk. Missing/malformed records fail closed. */
int csb_v1_audio_runtime_load_atari_st_sound_payload(
    const char *graphicsDatPath,
    int16_t soundIndex,
    CsbV1AtariStSoundPayload *outPayload);
void csb_v1_audio_runtime_atari_st_sound_payload_free(
    CsbV1AtariStSoundPayload *payload);

/* Resolves the three writes made by F0061_SOUND_SetChannelAmplitudes. The
 * original routine masks amplitudeIndex with 0x000f before indexing its loud
 * PSG table, so negative and oversized inputs wrap identically. */
CsbV1PsgChannelAmplitudes
csb_v1_audio_runtime_channel_amplitudes(int16_t amplitudeIndex);
CsbV1PsgChannelAmplitudes
csb_v1_audio_runtime_channel_amplitudes_soft(int16_t amplitudeIndex);

/* Expands F0060's Atari ST packed stream into the PSG amplitude indices that
 * its Timer-A handler would apply. Returns 0 on success, -1 for invalid
 * arguments, -2 for malformed/truncated data, and -3 for insufficient output
 * storage. On -2 the result describes the initialized output prefix.
 * initialLevel is the already-active PSG level (0..15). */
int csb_v1_audio_runtime_decode_st_sound(const uint8_t* encoded,
                                         size_t encodedSize,
                                         uint8_t initialLevel,
                                         uint8_t* outLevels,
                                         size_t outLevelCapacity,
                                         CsbV1StSoundDecodeResult* outResult);

int csb_v1_audio_runtime_amiga_sound_payload_view(
    const uint8_t* decompressedRecord, size_t recordSize,
    CsbV1AmigaSoundPayloadView* outView);

/* Resolve a raw CSB Amiga GRAPHICS.DAT item into F1051's signed 8-bit PCM
 * view.  The item must be direct-loadable, as it is in the original Amiga
 * releases; no synthetic decompression or sample data is accepted. */
int csb_v1_audio_runtime_amiga_graphics_sound_view(
    const uint8_t* graphicsDat, size_t graphicsDatSize,
    uint16_t graphicIndex, CsbV1AmigaSoundPayloadView* outView);

const CsbV1AmigaSoundSpec*
csb_v1_audio_runtime_amiga_sound_spec(int16_t soundIndex);
int csb_v1_audio_runtime_amiga_spatial_volume(
    int16_t partyX, int16_t partyY, int16_t partyDirection,
    int16_t sourceX, int16_t sourceY,
    uint8_t* outLeftVolume, uint8_t* outRightVolume);
/* Read an original Amiga GRAPHICS.DAT already owned by the boot profile.
 * The returned payload owns only the selected sample, never the container. */
int csb_v1_audio_runtime_load_amiga_sound_payload_bytes(
    const uint8_t* graphics, size_t graphicsSize, int16_t soundIndex,
    CsbV1AmigaSoundPayload* outPayload);
int csb_v1_audio_runtime_load_amiga_sound_payload(
    const char* graphicsDatPath, int16_t soundIndex,
    CsbV1AmigaSoundPayload* outPayload);
void csb_v1_audio_runtime_amiga_sound_payload_free(
    CsbV1AmigaSoundPayload* payload);

/* ReDMCSB TOWNSIO.C F0709/F0060: F31 records contain a BE16 sample count
 * followed by signed 8-bit PCM played at 5500 Hz. The GRAPHICS.DAT container
 * itself remains F31 little-endian. */
/* F20E/F20J use the earlier Towns container and unsigned source bytes. */
int csb_v1_audio_runtime_load_fmtowns_f20_sound_payload(
    const char* graphicsDatPath, int16_t soundIndex,
    CsbV1FmtownsSoundPayload* outPayload);
int csb_v1_audio_runtime_load_fmtowns_f20_sound_payload_bytes(
    const uint8_t* graphics, size_t graphicsSize, int16_t soundIndex,
    CsbV1FmtownsSoundPayload* outPayload);
int csb_v1_audio_runtime_load_fmtowns_sound_payload(
    const char* graphicsDatPath, int16_t soundIndex,
    CsbV1FmtownsSoundPayload* outPayload);
int csb_v1_audio_runtime_load_fmtowns_sound_payload_bytes(
    const uint8_t* graphicsDat, size_t graphicsDatSize, int16_t soundIndex,
    CsbV1FmtownsSoundPayload* outPayload);
void csb_v1_audio_runtime_fmtowns_sound_payload_free(
    CsbV1FmtownsSoundPayload* payload);

const char* csb_v1_audio_runtime_source_evidence(void);

#ifdef __cplusplus
}
#endif

#endif /* FIRESTAFF_CSB_V1_AUDIO_RUNTIME_PC34_COMPAT_H */
