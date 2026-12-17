/*
 * CSB V1 audio runtime boundary.
 *
 * This module mirrors ReDMCSB sound arbitration and decodes authenticated
 * original-platform payloads. PC34-named entry points remain reference ABI
 * only; CSB had no DOS/Windows release and production must not call them.
 */

#include "csb_v1_audio_runtime_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"

#include "csb_v1_amiga_graphics_dat.h"
#include "csb_v1_graphics_atari_st_loader_pc34_compat.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "asset_find_by_hash.h"

#include "memory_graphics_dat_header_pc34_compat.h"
#include "memory_graphics_dat_select_pc34_compat.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* ReDMCSB DATA.C:1260-1302, MEDIA719_I34E_I34M. The PC table is compiled
 * into the original executable and points at original GRAPHICS.DAT entries.
 * Keep this separate from CSBWin's 22-entry sound1772 table. */
static const CsbV1Pc34SoundSpec csb_v1_pc34_sound_specs[CSB_V1_SOUND_COUNT] = {
    {671u, 112u,  11u, 3u, 6u}, {672u, 112u,  15u, 0u, 3u},
    {673u, 112u,  72u, 3u, 6u}, {673u, 145u,  72u, 3u, 6u},
    {674u, 112u,  10u, 3u, 6u}, {675u, 112u,  99u, 3u, 7u},
    {675u, 112u,  98u, 0u, 4u}, {677u, 112u, 110u, 3u, 6u},
    {678u, 112u,   2u, 3u, 6u}, {679u, 112u,  80u, 3u, 6u},
    {680u, 112u,  82u, 3u, 6u}, {681u, 112u,  84u, 3u, 6u},
    {682u, 112u,  86u, 3u, 6u}, {684u, 112u,  40u, 2u, 4u},
    {685u, 112u,  70u, 1u, 4u}, {687u, 138u,  75u, 3u, 6u},
    {683u, 112u,  95u, 3u, 6u}, {707u, 138u, 106u, 0u, 4u},
    {704u, 138u, 105u, 0u, 4u}, {690u, 112u,  57u, 3u, 5u},
    {691u, 112u,  52u, 3u, 5u}, {692u, 112u,  50u, 3u, 5u},
    {693u, 112u,  96u, 2u, 4u}, {688u, 112u,  60u, 3u, 5u},
    {708u, 138u,  56u, 0u, 4u}, {689u, 112u,  55u, 3u, 5u},
    {709u, 112u,  58u, 0u, 4u}, {710u, 112u,  53u, 0u, 4u},
    {701u, 138u,  24u, 0u, 4u}, {702u, 138u,  21u, 0u, 4u},
    {703u, 138u,  23u, 0u, 4u}, {705u, 138u,  27u, 0u, 4u},
    {706u, 138u,  28u, 0u, 4u}, {711u, 138u,  29u, 0u, 4u},
    {712u, 150u,  22u, 0u, 4u}
};

/* ReDMCSB DATA.C MEDIA413_A20ED_A20E_A20F_A20G_A21E_A22E_A22G.
 * M513_SOUND_COUNT is 22 for these editions. DATA.C prints 12 additional
 * cross-platform rows only to identify them as "Atari ST: not present". */
static const CsbV1AtariStSoundSpec
csb_v1_atari_st_sound_specs[CSB_V1_ATARI_ST_SOUND_COUNT] = {
    {533u, 112u,  11u, 3u, 6u}, {534u, 112u,  15u, 0u, 3u},
    {535u, 112u,  72u, 3u, 6u}, {550u, 112u,  60u, 3u, 5u},
    {536u, 112u,  10u, 3u, 6u}, {537u, 112u,  99u, 3u, 7u},
    {539u, 112u, 110u, 3u, 6u}, {551u, 112u,  55u, 3u, 5u},
    {540u, 112u,   2u, 3u, 6u}, {541u, 112u,  80u, 3u, 6u},
    {542u, 112u,  82u, 3u, 6u}, {543u, 112u,  84u, 3u, 6u},
    {544u, 112u,  86u, 3u, 6u}, {545u, 112u,  95u, 3u, 6u},
    {552u, 112u,  57u, 3u, 5u}, {553u, 112u,  52u, 3u, 5u},
    {546u, 112u,  40u, 2u, 4u}, {547u, 112u,  70u, 1u, 4u},
    {549u, 138u,  75u, 3u, 6u}, {554u, 112u,  50u, 3u, 5u},
    {537u, 112u,  98u, 0u, 4u}, {555u, 112u,  96u, 2u, 4u}
};

/* ReDMCSB DATA.C:1264-1310 (MEDIA746 A31E/A31M/A33M/A35E/A35M).
 * F0709 uses ioa_Period = 72800 / period, not the IBM PC PIT route. */
static const CsbV1AmigaSoundSpec csb_v1_amiga_sound_specs[CSB_V1_SOUND_COUNT] = {
    {671u,112u,11u}, {672u,112u,15u}, {673u,112u,72u}, {673u,79u,72u},
    {674u,112u,10u}, {675u,112u,99u}, {675u,112u,98u}, {677u,112u,110u},
    {678u,112u, 2u}, {679u,112u,80u}, {680u,112u,82u}, {681u,112u,84u},
    {682u,112u,86u}, {684u,112u,40u}, {685u,112u,70u}, {687u,138u,75u},
    {683u,112u,95u}, {707u,120u,106u}, {704u,86u,105u}, {690u,112u,57u},
    {691u,112u,52u}, {692u,112u,50u}, {693u,112u,96u}, {688u,112u,60u},
    {708u,138u,56u}, {689u,112u,55u}, {709u,138u,58u}, {710u,112u,53u},
    {701u,138u,24u}, {702u,138u,21u}, {703u,138u,23u}, {705u,138u,27u},
    {706u,138u,28u}, {711u,138u,29u}, {712u,150u,22u}
};

static uint16_t csb_v1_audio_read_be16(const uint8_t* bytes)
{
    return (uint16_t)(((uint16_t)bytes[0] << 8) | bytes[1]);
}

static uint16_t csb_v1_audio_read_le16(const uint8_t* bytes)
{
    return (uint16_t)(bytes[0] | ((uint16_t)bytes[1] << 8));
}

static int csb_v1_audio_valid_index(int16_t soundIndex);

int csb_v1_audio_runtime_amiga_sound_payload_view(
    const uint8_t* decompressedRecord, size_t recordSize,
    CsbV1AmigaSoundPayloadView* outView)
{
    if (!decompressedRecord || !outView || recordSize < 2u) return 0;
    memset(outView, 0, sizeof(*outView));
    /* ReDMCSB SOUND.C F1051 lines 286-291: ByteCount is obtained from
     * F0494's graphics-table entry, then FirstSample is assigned buffer + 2.
     * Do not reinterpret the discarded bytes as a fabricated length field. */
    outView->samples = decompressedRecord + 2u;
    outView->byteCount = recordSize - 2u;
    return 1;
}

int csb_v1_audio_runtime_amiga_graphics_sound_view(
    const uint8_t* graphicsDat, size_t graphicsDatSize,
    uint16_t graphicIndex, CsbV1AmigaSoundPayloadView* outView)
{
    CSB_V1_AmigaGraphicsItem item;

    if (!outView) return 0;
    memset(outView, 0, sizeof(*outView));
    if (!csb_v1_amiga_graphics_item(graphicsDat, graphicsDatSize,
                                    graphicIndex, &item) ||
        item.compressedByteCount != item.decompressedByteCount ||
        item.decompressedByteCount < 2u ||
        (size_t)item.dataOffset + item.decompressedByteCount > graphicsDatSize) {
        return 0;
    }
    /* Amiga F0490 takes the direct F0474 load branch; F1051 subsequently
     * exposes buffer + 2 to F0709.  ReDMCSB MEMORY.C F0490 lines 2611-2639,
     * SOUND.C F1051 lines 286-291. */
    return csb_v1_audio_runtime_amiga_sound_payload_view(
        graphicsDat + item.dataOffset, item.decompressedByteCount, outView);
}

const CsbV1AmigaSoundSpec*
csb_v1_audio_runtime_amiga_sound_spec(int16_t soundIndex)
{
    if (!csb_v1_audio_valid_index(soundIndex)) return NULL;
    return &csb_v1_amiga_sound_specs[soundIndex];
}

int csb_v1_audio_runtime_amiga_spatial_volume(
    int16_t partyX, int16_t partyY, int16_t partyDirection,
    int16_t sourceX, int16_t sourceY,
    uint8_t* outLeftVolume, uint8_t* outRightVolume)
{
    DM1_SoundSystem listener;
    DM1_SoundVolume stereo;
    if (!outLeftVolume || !outRightVolume) return 0;
    DM1_Sound_Init(&listener);
    DM1_Sound_SetPartyPosition(&listener, partyX, partyY,
                               partyDirection, 0);
    if (!DM1_Sound_GetVolume(&listener, sourceX, sourceY, &stereo)) return 0;
    *outLeftVolume = stereo.left;
    *outRightVolume = stereo.right;
    return 1;
}

void csb_v1_audio_runtime_amiga_sound_payload_free(
    CsbV1AmigaSoundPayload* payload)
{
    if (!payload) return;
    free(payload->bytes);
    memset(payload, 0, sizeof(*payload));
}

int csb_v1_audio_runtime_load_amiga_sound_payload_bytes(
    const uint8_t* graphics, size_t graphicsSize, int16_t soundIndex,
    CsbV1AmigaSoundPayload* outPayload)
{
    const CsbV1AmigaSoundSpec* spec;
    CsbV1AmigaSoundPayloadView view;
    if (!outPayload) return 0;
    memset(outPayload, 0, sizeof(*outPayload));
    spec = csb_v1_audio_runtime_amiga_sound_spec(soundIndex);
    if (!spec || !csb_v1_audio_runtime_amiga_graphics_sound_view(
            graphics, graphicsSize, spec->graphicIndex, &view) ||
        !view.byteCount) return 0;
    outPayload->bytes = (uint8_t*)malloc(view.byteCount);
    if (!outPayload->bytes) return 0;
    memcpy(outPayload->bytes, view.samples, view.byteCount);
    outPayload->byteCount = view.byteCount;
    outPayload->spec = *spec;
    return 1;
}

int csb_v1_audio_runtime_load_amiga_sound_payload(
    const char* graphicsDatPath, int16_t soundIndex,
    CsbV1AmigaSoundPayload* outPayload)
{
    uint8_t* graphics = NULL;
    size_t graphicsSize = 0u;
    int result;
    if (!outPayload) return 0;
    memset(outPayload, 0, sizeof(*outPayload));
    if (!graphicsDatPath || !asset_read_path_alloc(
            graphicsDatPath, &graphics, &graphicsSize)) return 0;
    result = csb_v1_audio_runtime_load_amiga_sound_payload_bytes(
        graphics, graphicsSize, soundIndex, outPayload);
    free(graphics);
    return result;
}

void csb_v1_audio_runtime_fmtowns_sound_payload_free(
    CsbV1FmtownsSoundPayload* payload)
{
    if (!payload) return;
    free(payload->bytes);
    memset(payload, 0, sizeof(*payload));
}

/* ReDMCSB MEMORY.C F0467/F0474 and F0479 use the old count and
 * two size tables for F20. SOUND.C F0065 selects the same 22 graphic
 * indices as A20. TOWNSIO.C F0060 consumes a BE16 count and converts
 * each source byte directly to RF5C68 sign-magnitude PCM. */
int csb_v1_audio_runtime_load_fmtowns_f20_sound_payload_bytes(
    const uint8_t* graphics, size_t graphicsSize, int16_t soundIndex,
    CsbV1FmtownsSoundPayload* outPayload)
{
    const CsbV1AtariStSoundSpec* spec;
    size_t count, offset, index;
    uint16_t stored, expanded, samples;
    if (!outPayload) return 0;
    memset(outPayload, 0, sizeof(*outPayload));
    spec = csb_v1_audio_runtime_atari_st_sound_spec(soundIndex);
    if (!graphics || graphicsSize < 2u || !spec) return 0;
    count = csb_v1_audio_read_le16(graphics);
    if ((count & 0x8000u) || count <= spec->graphicIndex) return 0;
    offset = 2u + count * 4u;
    if (offset > graphicsSize) return 0;
    for (index = 0u; index < spec->graphicIndex; ++index) {
        size_t length = csb_v1_audio_read_le16(graphics + 2u + index * 2u);
        if (length > graphicsSize - offset) return 0;
        offset += length;
    }
    stored = csb_v1_audio_read_le16(graphics + 2u + spec->graphicIndex * 2u);
    expanded = csb_v1_audio_read_le16(
        graphics + 2u + count * 2u + spec->graphicIndex * 2u);
    /* F20 F0479 reads records directly from disk, without LZW expansion. */
    if (stored < 2u || stored != expanded || stored > graphicsSize - offset)
        return 0;
    samples = csb_v1_audio_read_be16(graphics + offset);
    if (samples > 31936u) samples = 31936u;
    if (!samples || samples > (size_t)stored - 2u) return 0;
    outPayload->bytes = (uint8_t*)malloc(samples);
    if (!outPayload->bytes) return 0;
    for (index = 0u; index < samples; ++index) {
        uint8_t sample = graphics[offset + 2u + index];
        int magnitude;
        if (sample & 0x80u) sample ^= 0x7fu;
        magnitude = sample & 0x7fu;
        outPayload->bytes[index] =
            (uint8_t)(int8_t)((sample & 0x80u) ? magnitude : -magnitude);
    }
    outPayload->byteCount = samples;
    outPayload->spec.graphicIndex = spec->graphicIndex;
    outPayload->spec.period = spec->period;
    outPayload->spec.priority = spec->priority;
    outPayload->spec.loudDistance = spec->loudDistance;
    outPayload->spec.softDistance = spec->softDistance;
    return 1;
}

int csb_v1_audio_runtime_load_fmtowns_f20_sound_payload(
    const char* graphicsDatPath, int16_t soundIndex,
    CsbV1FmtownsSoundPayload* outPayload)
{
    uint8_t* graphics = NULL;
    size_t graphicsSize = 0u;
    int result;
    if (!graphicsDatPath || !outPayload) return 0;
    memset(outPayload, 0, sizeof(*outPayload));
    if (!asset_read_path_alloc(graphicsDatPath, &graphics, &graphicsSize))
        return 0;
    result = csb_v1_audio_runtime_load_fmtowns_f20_sound_payload_bytes(
        graphics, graphicsSize, soundIndex, outPayload);
    free(graphics);
    return result;
}

int csb_v1_audio_runtime_load_fmtowns_sound_payload(
    const char* graphicsDatPath, int16_t soundIndex,
    CsbV1FmtownsSoundPayload* outPayload)
{
    uint8_t* graphics = NULL;
    size_t graphicsSize = 0u;
    int result;

    if (!graphicsDatPath || !outPayload) return 0;
    memset(outPayload, 0, sizeof(*outPayload));
    if (!asset_read_path_alloc(graphicsDatPath, &graphics, &graphicsSize)) {
        return 0;
    }
    result = csb_v1_audio_runtime_load_fmtowns_sound_payload_bytes(
        graphics, graphicsSize, soundIndex, outPayload);
    free(graphics);
    return result;
}

int csb_v1_audio_runtime_load_fmtowns_sound_payload_bytes(
    const uint8_t* graphics, size_t graphicsSize, int16_t soundIndex,
    CsbV1FmtownsSoundPayload* outPayload)
{
    const CsbV1Pc34SoundSpec* spec;
    size_t dataOffset;
    size_t index;
    uint16_t storedBytes;
    uint16_t decodedBytes;
    uint16_t sampleBytes;
    int result = 0;

    if (!graphics || !outPayload) return 0;
    memset(outPayload, 0, sizeof(*outPayload));
    spec = csb_v1_audio_runtime_pc34_sound_spec(soundIndex);
    if (!spec || !csb_v1_fmtowns_graphics_probe(graphics, graphicsSize) ||
        spec->graphicIndex >= CSB_FMTOWNS_GRAPHICS_ITEM_COUNT) goto cleanup;

    storedBytes = csb_v1_audio_read_le16(
        graphics + 4u + (size_t)spec->graphicIndex * 2u);
    decodedBytes = csb_v1_audio_read_le16(
        graphics + 4u + CSB_FMTOWNS_GRAPHICS_ITEM_COUNT * 2u +
        (size_t)spec->graphicIndex * 2u);
    if (storedBytes < 2u || storedBytes != decodedBytes) goto cleanup;
    dataOffset = 4u + CSB_FMTOWNS_GRAPHICS_ITEM_COUNT * 8u;
    for (index = 0u; index < spec->graphicIndex; ++index) {
        dataOffset += csb_v1_audio_read_le16(graphics + 4u + index * 2u);
    }
    if (dataOffset > graphicsSize || storedBytes > graphicsSize - dataOffset) {
        goto cleanup;
    }
    sampleBytes = csb_v1_audio_read_be16(graphics + dataOffset);
    /* TOWNSIO.C F0709:79-83 passes precisely the BE16 sample count,
     * not the record's remaining length. Original F31 record 675 has one
     * tail byte; other records have two. Padding is not part of the PCM. */
    /* TOWNSIO.C F0060 clamps the count before copying to PLAY_BUF.
     * Only the clamped bytes are read, even when the source count is
     * larger than the fixed 31,936-byte PCM capacity. */
    if (sampleBytes > 31936u) sampleBytes = 31936u;
    if (!sampleBytes ||
        (size_t)sampleBytes > (size_t)storedBytes - 2u) goto cleanup;
    outPayload->bytes = (uint8_t*)malloc(sampleBytes);
    if (!outPayload->bytes) goto cleanup;
    /* TOWNSIO.C F0060 converts the source to RF5C68 sign-magnitude PCM.
     * The host consumes signed linear PCM, so decode the chip representation
     * after applying the original conversion. Bit 7 is positive and the
     * low seven bits are magnitude (RF5C68, as in MAME rf5c68.cpp).
     * Treating these bytes as two's complement turns both zero encodings
     * into different amplitudes and produces severe distortion. */
    for (index = 0u; index < sampleBytes; ++index) {
        uint8_t sample = (uint8_t)(graphics[dataOffset + 2u + index] + 0x80u);
        int magnitude;
        if (sample & 0x80u) sample ^= 0x7fu;
        magnitude = sample & 0x7fu;
        outPayload->bytes[index] =
            (uint8_t)(int8_t)((sample & 0x80u) ? magnitude : -magnitude);
    }
    outPayload->byteCount = sampleBytes;
    outPayload->spec = *spec;
    result = 1;
cleanup:
    if (!result) csb_v1_audio_runtime_fmtowns_sound_payload_free(outPayload);
    return result;
}

static int csb_v1_audio_read_nibble(const uint8_t* encoded,
                                    size_t encodedSize,
                                    size_t* nibbleIndex,
                                    uint8_t* outNibble)
{
    size_t byteIndex;

    byteIndex = *nibbleIndex / 2u;
    if (byteIndex >= encodedSize) {
        return 0;
    }
    *outNibble = (uint8_t)((*nibbleIndex & 1u) ?
                               (encoded[byteIndex] & 0x0fu) :
                               (encoded[byteIndex] >> 4));
    ++*nibbleIndex;
    return 1;
}

static int csb_v1_audio_valid_index(int16_t soundIndex)
{
    return soundIndex >= 0 && soundIndex < CSB_V1_SOUND_COUNT;
}

static int csb_v1_audio_valid_mode(int16_t mode)
{
    return mode >= CSB_V1_MODE_DO_NOT_PLAY &&
           mode <= CSB_V1_MODE_PLAY_ONE_TICK_LATER;
}

const CsbV1Pc34SoundSpec*
csb_v1_audio_runtime_pc34_sound_spec(int16_t soundIndex)
{
    if (!csb_v1_audio_valid_index(soundIndex)) {
        return NULL;
    }
    return &csb_v1_pc34_sound_specs[soundIndex];
}

void csb_v1_audio_runtime_pc34_sound_payload_free(
    CsbV1Pc34SoundPayload *payload)
{
    if (!payload) {
        return;
    }
    free(payload->bytes);
    memset(payload, 0, sizeof(*payload));
}

int csb_v1_audio_runtime_load_pc34_sound_payload(
    const char *graphicsDatPath,
    int16_t soundIndex,
    CsbV1Pc34SoundPayload *outPayload)
{
    const CsbV1Pc34SoundSpec *spec;
    struct MemoryGraphicsDatState_Compat state;
    struct MemoryGraphicsDatHeader_Compat header;
    struct MemoryGraphicsDatSelection_Compat selection;
    uint8_t *record = NULL;
    uint16_t payloadBytes;
    int result = 0;

    if (!graphicsDatPath || !outPayload) {
        return 0;
    }
    memset(outPayload, 0, sizeof(*outPayload));
    memset(&state, 0, sizeof(state));
    memset(&header, 0, sizeof(header));
    spec = csb_v1_audio_runtime_pc34_sound_spec(soundIndex);
    if (!spec || !F0479_MEMORY_LoadGraphicsDatHeader_Compat(
                     graphicsDatPath, &state, &header) ||
        !F0490_MEMORY_SelectGraphicFromHeader_Compat(
            &header, spec->graphicIndex, &selection) ||
        selection.compressedByteCount != selection.decompressedByteCount ||
        selection.compressedByteCount < 4u) {
        goto cleanup;
    }

    record = (uint8_t *)malloc(selection.compressedByteCount);
    if (!record || !F0477_MEMORY_OpenGraphicsDat_CPSDF_Compat(
                       graphicsDatPath, &state) ||
        !F0474_MEMORY_LoadGraphic_CPSDF_Compat(
            selection.offset, selection.compressedByteCount, &state, record)) {
        goto cleanup;
    }
    (void)F0478_MEMORY_CloseGraphicsDat_CPSDF_Compat(&state);

    payloadBytes = csb_v1_audio_read_be16(record);
    /* ReDMCSB IO.C F0060 reads the count then supplies record + 2. The PC3.4
     * entries carry exactly two unused tail bytes after that source payload. */
    if ((size_t)payloadBytes + 4u != selection.compressedByteCount) {
        goto cleanup;
    }
    outPayload->bytes = (uint8_t *)malloc(payloadBytes);
    if (!outPayload->bytes) {
        goto cleanup;
    }
    memcpy(outPayload->bytes, record + 2u, payloadBytes);
    outPayload->byteCount = payloadBytes;
    outPayload->spec = *spec;
    result = 1;

cleanup:
    if (state.referenceCount > 0) {
        (void)F0478_MEMORY_CloseGraphicsDat_CPSDF_Compat(&state);
    }
    F0479_MEMORY_FreeGraphicsDatHeader_Compat(&header);
    free(record);
    if (!result) {
        csb_v1_audio_runtime_pc34_sound_payload_free(outPayload);
    }
    return result;
}

const CsbV1AtariStSoundSpec*
csb_v1_audio_runtime_atari_st_sound_spec(int16_t soundIndex)
{
    if (soundIndex < 0 || soundIndex >= CSB_V1_ATARI_ST_SOUND_COUNT) {
        return NULL;
    }
    return &csb_v1_atari_st_sound_specs[soundIndex];
}

void csb_v1_audio_runtime_atari_st_sound_payload_free(
    CsbV1AtariStSoundPayload *payload)
{
    if (!payload) return;
    free(payload->bytes);
    memset(payload, 0, sizeof(*payload));
}

int csb_v1_audio_runtime_load_atari_st_sound_payload(
    const char *graphicsDatPath,
    int16_t soundIndex,
    CsbV1AtariStSoundPayload *outPayload)
{
    const CsbV1AtariStSoundSpec *spec;
    CSB_AtariStLoader loader;
    size_t byteCount;
    int loaded;

    if (!graphicsDatPath || !outPayload) return 0;
    memset(outPayload, 0, sizeof(*outPayload));
    csb_atari_st_graphics_loader_init(&loader);
    spec = csb_v1_audio_runtime_atari_st_sound_spec(soundIndex);
    if (!spec || !csb_atari_st_graphics_loader_open(&loader,
                                                     graphicsDatPath) ||
        spec->graphicIndex >= loader.item_count) {
        csb_atari_st_graphics_loader_close(&loader);
        return 0;
    }
    byteCount = loader.items[spec->graphicIndex].decompressed_size;
    if (byteCount < 2u) {
        csb_atari_st_graphics_loader_close(&loader);
        return 0;
    }
    outPayload->bytes = (uint8_t *)malloc(byteCount);
    if (!outPayload->bytes) {
        csb_atari_st_graphics_loader_close(&loader);
        return 0;
    }
    loaded = csb_atari_st_graphics_loader_read_item(
        &loader, spec->graphicIndex, outPayload->bytes, byteCount);
    csb_atari_st_graphics_loader_close(&loader);
    if (loaded != (int)byteCount) {
        csb_v1_audio_runtime_atari_st_sound_payload_free(outPayload);
        return 0;
    }
    outPayload->byteCount = byteCount;
    outPayload->spec = *spec;
    return 1;
}

CsbV1PsgChannelAmplitudes
csb_v1_audio_runtime_channel_amplitudes(int16_t amplitudeIndex)
{
    static const uint8_t channel_a_loud[16] = {
        0, 8, 10, 11, 12, 13, 13, 13,
        14, 14, 14, 14, 15, 14, 14, 14
    };
    static const uint8_t channel_b_loud[16] = {
        0, 5, 7, 9, 9, 5, 10, 12,
        8, 10, 12, 13, 11, 14, 14, 14
    };
    static const uint8_t channel_c_loud[16] = {
        0, 0, 0, 0, 0, 0, 6, 0,
        0, 10, 10, 10, 0, 11, 13, 14
    };
    CsbV1PsgChannelAmplitudes amplitudes;
    uint16_t index = (uint16_t)amplitudeIndex & 0x000fu;

    /* SOUND.C F0061 uses V0061004's three 16-entry loud tables. */
    amplitudes.channelA = channel_a_loud[index];
    amplitudes.channelB = channel_b_loud[index];
    amplitudes.channelC = channel_c_loud[index];
    return amplitudes;
}

CsbV1PsgChannelAmplitudes
csb_v1_audio_runtime_channel_amplitudes_soft(int16_t amplitudeIndex)
{
    static const uint8_t channel_a_soft[16] = {
        0, 5, 7, 8, 9, 9, 10, 10,
        11, 11, 11, 11, 12, 12, 12, 12
    };
    static const uint8_t channel_b_soft[16] = {
        0, 0, 1, 2, 2, 5, 2, 6,
        3, 6, 7, 8, 4, 6, 8, 9
    };
    static const uint8_t channel_c_soft[16] = {
        0, 0, 0, 0, 0, 2, 2, 1,
        1, 2, 4, 5, 1, 2, 0, 0
    };
    CsbV1PsgChannelAmplitudes amplitudes;
    uint16_t index = (uint16_t)amplitudeIndex & 0x000fu;

    amplitudes.channelA = channel_a_soft[index];
    amplitudes.channelB = channel_b_soft[index];
    amplitudes.channelC = channel_c_soft[index];
    return amplitudes;
}

static void csb_v1_audio_clear_pending(CsbV1AudioRuntime* runtime)
{
    runtime->pendingSoundIndex = CSB_V1_SOUND_NONE;
    runtime->pendingVolume = 0;
    runtime->pendingPriority = 0;
}

static void csb_v1_audio_record_completed_play(CsbV1AudioRuntime* runtime,
                                                int16_t soundIndex,
                                                int16_t volume,
                                                uint8_t leftVolume,
                                                uint8_t rightVolume)
{
    uint32_t sequence;
    CsbV1AudioCompletedEvent *event;

    if (!runtime || !csb_v1_audio_valid_index(soundIndex) || volume < 0) {
        return;
    }
    sequence = runtime->totalCompletedPlays + 1u;
    if (sequence == 0u) {
        /* Counter wrap would make source ordering ambiguous. Reset the
         * transient history rather than reusing an old sequence number. */
        memset(runtime->completedEvents, 0, sizeof(runtime->completedEvents));
        sequence = 1u;
    }
    event = &runtime->completedEvents[
        (sequence - 1u) % CSB_V1_AUDIO_COMPLETED_EVENT_CAPACITY];
    event->sequence = sequence;
    event->soundIndex = soundIndex;
    event->volume = volume;
    event->leftVolume = leftVolume;
    event->rightVolume = rightVolume;
    runtime->totalCompletedPlays = sequence;
    runtime->lastPlayedSoundIndex = soundIndex;
}

void csb_v1_audio_runtime_init(CsbV1AudioRuntime* runtime)
{
    if (!runtime) {
        return;
    }
    memset(runtime, 0, sizeof(*runtime));
    csb_v1_audio_clear_pending(runtime);
    runtime->amigaPendingSoundIndex[0] = CSB_V1_SOUND_NONE;
    runtime->amigaPendingSoundIndex[1] = CSB_V1_SOUND_NONE;
    runtime->lastPlayedSoundIndex = CSB_V1_SOUND_NONE;
    runtime->lastCreatureAttackTime = -200;
}

int csb_v1_audio_runtime_request(CsbV1AudioRuntime* runtime,
                                 const CsbV1AudioRequest* request)
{
    if (!runtime || !request || !csb_v1_audio_valid_index(request->soundIndex) ||
        request->volume <= 0 || !csb_v1_audio_valid_mode(request->mode)) {
        if (runtime) {
            runtime->totalRejectedRequests++;
        }
        return 0;
    }
    if (request->mode == CSB_V1_MODE_DO_NOT_PLAY) {
        runtime->totalRejectedRequests++;
        return 0;
    }

    runtime->totalRequests++;
    if (request->mode == CSB_V1_MODE_PLAY_IMMEDIATELY) {
        csb_v1_audio_record_completed_play(runtime, request->soundIndex,
                                           request->volume, 0u, 0u);
        runtime->totalImmediatePlays++;
        /* ReDMCSB F0064 immediately starts the sample. G0583/G0584
         * remain owned by F0065 until the next pending-sound flush. */
        return 1;
    }

    /*
     * ReDMCSB SOUND.C F0064 lines 1632-1638:
     * nonzero play modes update G0583_i_PendingSoundIndex only if the new
     * request is louder, or equally loud with a higher SOUND_DATA priority.
     */
    if (runtime->pendingSoundIndex == CSB_V1_SOUND_NONE ||
        request->volume > runtime->pendingVolume ||
        (request->volume == runtime->pendingVolume &&
         request->priority > runtime->pendingPriority)) {
        runtime->pendingSoundIndex = request->soundIndex;
        runtime->pendingVolume = request->volume;
        runtime->pendingPriority = request->priority;
        return 1;
    }
    return 0;
}

static int csb_v1_audio_volume_class(uint8_t left, uint8_t right)
{
    unsigned total = (unsigned)left + (unsigned)right;
    return total > 25u ? 2 : total < 15u ? 0 : 1;
}

static int16_t csb_v1_audio_stereo_volume(uint8_t left, uint8_t right)
{
    unsigned sum = (unsigned)left + right;
    /* A single unit in one channel must remain audible to the mono
     * bookkeeping path, which uses zero for a rejected sound. */
    return (int16_t)(sum == 1u ? 1u : sum / 2u);
}

int csb_v1_audio_runtime_request_amiga(CsbV1AudioRuntime* runtime,
                                       int16_t soundIndex,
                                       uint8_t leftVolume,
                                       uint8_t rightVolume,
                                       uint8_t priority,
                                       int16_t mode)
{
    int incomingClass;
    int firstClass;
    int secondClass;

    if (!runtime || !csb_v1_audio_valid_index(soundIndex) ||
        leftVolume > 64u || rightVolume > 64u ||
        !csb_v1_audio_valid_mode(mode) ||
        mode == CSB_V1_MODE_DO_NOT_PLAY) {
        if (runtime) ++runtime->totalRejectedRequests;
        return 0;
    }
    ++runtime->totalRequests;
    if (mode == CSB_V1_MODE_PLAY_IMMEDIATELY) {
        csb_v1_audio_record_completed_play(runtime, soundIndex,
            csb_v1_audio_stereo_volume(leftVolume, rightVolume),
            leftVolume, rightVolume);
        ++runtime->totalImmediatePlays;
        return 1;
    }

    if (runtime->amigaPendingSoundIndex[0] == CSB_V1_SOUND_NONE) {
        runtime->amigaPendingSoundIndex[0] = soundIndex;
        runtime->amigaPendingLeftVolume[0] = leftVolume;
        runtime->amigaPendingRightVolume[0] = rightVolume;
        runtime->amigaPendingPriority[0] = priority;
        return 1;
    }
    if (runtime->amigaPendingSoundIndex[1] == CSB_V1_SOUND_NONE) {
        runtime->amigaPendingSoundIndex[1] = soundIndex;
        runtime->amigaPendingLeftVolume[1] = leftVolume;
        runtime->amigaPendingRightVolume[1] = rightVolume;
        runtime->amigaPendingPriority[1] = priority;
        return 1;
    }

    incomingClass = csb_v1_audio_volume_class(leftVolume, rightVolume);
    firstClass = csb_v1_audio_volume_class(
        runtime->amigaPendingLeftVolume[0],
        runtime->amigaPendingRightVolume[0]);
    secondClass = csb_v1_audio_volume_class(
        runtime->amigaPendingLeftVolume[1],
        runtime->amigaPendingRightVolume[1]);
    /* ReDMCSB SOUND.C F0064 MEDIA413 ranks the two pending sounds by
     * F0502 volume class, replacing the weaker slot when the new sound is
     * louder than either. Equal classes use the sound table priority. */
    if (incomingClass > firstClass || incomingClass > secondClass) {
        int replace = firstClass > secondClass ? 1 : 0;
        runtime->amigaPendingSoundIndex[replace] = soundIndex;
        runtime->amigaPendingLeftVolume[replace] = leftVolume;
        runtime->amigaPendingRightVolume[replace] = rightVolume;
        runtime->amigaPendingPriority[replace] = priority;
        return 1;
    }
    if (incomingClass == firstClass &&
        priority > runtime->amigaPendingPriority[0]) {
        runtime->amigaPendingSoundIndex[0] = soundIndex;
        runtime->amigaPendingLeftVolume[0] = leftVolume;
        runtime->amigaPendingRightVolume[0] = rightVolume;
        runtime->amigaPendingPriority[0] = priority;
        return 1;
    }
    if (incomingClass == secondClass &&
        priority > runtime->amigaPendingPriority[1]) {
        runtime->amigaPendingSoundIndex[1] = soundIndex;
        runtime->amigaPendingLeftVolume[1] = leftVolume;
        runtime->amigaPendingRightVolume[1] = rightVolume;
        runtime->amigaPendingPriority[1] = priority;
        return 1;
    }
    return 0;
}

int csb_v1_audio_runtime_request_fmtowns(CsbV1AudioRuntime* runtime,
                                         const CsbV1AudioRequest* request)
{
    int16_t *pending;

    if (!runtime || !request || !csb_v1_audio_valid_index(request->soundIndex) ||
        request->volume <= 0 || request->volume > 127 ||
        !csb_v1_audio_valid_mode(request->mode) ||
        request->mode == CSB_V1_MODE_DO_NOT_PLAY) {
        if (runtime) ++runtime->totalRejectedRequests;
        return 0;
    }
    ++runtime->totalRequests;
    if (request->mode == CSB_V1_MODE_PLAY_IMMEDIATELY) {
        /* ReDMCSB SOUND.C F0064:1617-1630: F31 immediate playback does
         * not clear the per-index delayed requests. */
        csb_v1_audio_record_completed_play(runtime, request->soundIndex,
                                           request->volume, 0u, 0u);
        ++runtime->totalImmediatePlays;
        return 1;
    }
    pending = &runtime->fmtownsPendingVolume[request->soundIndex];
    /* ReDMCSB SOUND.C F0064:1625-1629 retains the loudest request for
     * each F31 sound index, independently of other sounds' priorities. */
    if (request->volume <= *pending) return 0;
    *pending = request->volume;
    return 1;
}

int csb_v1_audio_runtime_flush_pending_fmtowns(CsbV1AudioRuntime* runtime)
{
    int index;
    int played = 0;
    if (!runtime) return 0;
    /* ReDMCSB SOUND.C F0065:1773-1789 visits all F31 indices in order,
     * playing and clearing each nonzero volume in the same game tick. */
    for (index = 0; index < CSB_V1_SOUND_COUNT; ++index) {
        int16_t volume = runtime->fmtownsPendingVolume[index];
        if (volume <= 0) continue;
        csb_v1_audio_record_completed_play(runtime, (int16_t)index, volume,
                                           0u, 0u);
        runtime->fmtownsPendingVolume[index] = 0;
        ++played;
    }
    if (played) ++runtime->totalPendingFlushes;
    return played;
}

int csb_v1_audio_runtime_flush_pending(CsbV1AudioRuntime* runtime)
{
    if (!runtime || runtime->pendingSoundIndex == CSB_V1_SOUND_NONE) {
        return 0;
    }

    /*
     * ReDMCSB SOUND.C F0065 lines 1804-1865 and GAMELOOP.C lines 114-115:
     * one pending sound is played during the game-loop tick and the pending
     * index/volume are reset before damage and time advance.
     */
    csb_v1_audio_record_completed_play(runtime, runtime->pendingSoundIndex,
                                       runtime->pendingVolume, 0u, 0u);
    runtime->totalPendingFlushes++;
    csb_v1_audio_clear_pending(runtime);
    return 1;
}

int csb_v1_audio_runtime_flush_pending_amiga(CsbV1AudioRuntime* runtime)
{
    int slot;
    int played = 0;
    if (!runtime) return 0;
    /* ReDMCSB SOUND.C F0065 MEDIA413 submits both queued Paula pairs. */
    for (slot = 0; slot < 2; ++slot) {
        int16_t index = runtime->amigaPendingSoundIndex[slot];
        uint8_t left = runtime->amigaPendingLeftVolume[slot];
        uint8_t right = runtime->amigaPendingRightVolume[slot];
        if (index == CSB_V1_SOUND_NONE) continue;
        runtime->amigaPendingSoundIndex[slot] = CSB_V1_SOUND_NONE;
        runtime->amigaPendingLeftVolume[slot] = 0u;
        runtime->amigaPendingRightVolume[slot] = 0u;
        runtime->amigaPendingPriority[slot] = 0u;
        /* SOUND.C F0065 MEDIA413 submits each queued Amiga pair even
         * when one channel is silent. The two-channel zero check belongs
         * to the Atari MEDIA351 branch above it. */
        csb_v1_audio_record_completed_play(runtime, index,
            csb_v1_audio_stereo_volume(left, right), left, right);
        ++played;
    }
    if (played) ++runtime->totalPendingFlushes;
    return played;
}

int csb_v1_audio_runtime_completed_play_at(
    const CsbV1AudioRuntime* runtime,
    uint32_t sequence,
    int16_t* outSoundIndex)
{
    return csb_v1_audio_runtime_completed_play_details_at(runtime, sequence,
                                                           outSoundIndex, NULL);
}

int csb_v1_audio_runtime_completed_play_details_at(
    const CsbV1AudioRuntime* runtime,
    uint32_t sequence,
    int16_t* outSoundIndex,
    int16_t* outVolume)
{
    const CsbV1AudioCompletedEvent *event;
    uint32_t first;

    if (!runtime || !outSoundIndex || sequence == 0u ||
        sequence > runtime->totalCompletedPlays) {
        return 0;
    }
    first = runtime->totalCompletedPlays >=
                CSB_V1_AUDIO_COMPLETED_EVENT_CAPACITY
        ? runtime->totalCompletedPlays -
              CSB_V1_AUDIO_COMPLETED_EVENT_CAPACITY + 1u
        : 1u;
    if (sequence < first) {
        return 0;
    }
    event = &runtime->completedEvents[
        (sequence - 1u) % CSB_V1_AUDIO_COMPLETED_EVENT_CAPACITY];
    if (event->sequence != sequence || !csb_v1_audio_valid_index(event->soundIndex) ||
        event->volume <= 0) {
        return 0;
    }
    *outSoundIndex = event->soundIndex;
    if (outVolume) {
        *outVolume = event->volume;
    }
    return 1;
}

int csb_v1_audio_runtime_completed_play_stereo_details_at(
    const CsbV1AudioRuntime* runtime,
    uint32_t sequence,
    int16_t* outSoundIndex,
    uint8_t* outLeftVolume,
    uint8_t* outRightVolume)
{
    const CsbV1AudioCompletedEvent *event;
    uint32_t first;
    if (!runtime || !outSoundIndex || !outLeftVolume || !outRightVolume ||
        sequence == 0u || sequence > runtime->totalCompletedPlays) return 0;
    first = runtime->totalCompletedPlays >=
                CSB_V1_AUDIO_COMPLETED_EVENT_CAPACITY
        ? runtime->totalCompletedPlays -
              CSB_V1_AUDIO_COMPLETED_EVENT_CAPACITY + 1u
        : 1u;
    if (sequence < first) return 0;
    event = &runtime->completedEvents[
        (sequence - 1u) % CSB_V1_AUDIO_COMPLETED_EVENT_CAPACITY];
    if (event->sequence != sequence ||
        !csb_v1_audio_valid_index(event->soundIndex)) return 0;
    *outSoundIndex = event->soundIndex;
    *outLeftVolume = event->leftVolume;
    *outRightVolume = event->rightVolume;
    return 1;
}

void csb_v1_audio_runtime_record_creature_attack(CsbV1AudioRuntime* runtime,
                                                 int32_t gameTime)
{
    if (!runtime) {
        return;
    }
    runtime->lastCreatureAttackTime = gameTime;
}

void csb_v1_audio_runtime_save_snapshot(const CsbV1AudioRuntime* runtime,
                                        CsbV1AudioSaveSnapshot* outSnapshot)
{
    if (!runtime || !outSnapshot) {
        return;
    }
    outSnapshot->lastCreatureAttackTime = runtime->lastCreatureAttackTime;
}

void csb_v1_audio_runtime_load_snapshot(CsbV1AudioRuntime* runtime,
                                        const CsbV1AudioSaveSnapshot* snapshot)
{
    if (!runtime || !snapshot) {
        return;
    }
    runtime->lastCreatureAttackTime = snapshot->lastCreatureAttackTime;
    /* F0435 saves the creature-attack timestamp, not the F0064 pending
     * sound queues. Drop transient requests for every platform on load. */
    csb_v1_audio_clear_pending(runtime);
    for (int slot = 0; slot < 2; ++slot) {
        runtime->amigaPendingSoundIndex[slot] = CSB_V1_SOUND_NONE;
        runtime->amigaPendingLeftVolume[slot] = 0u;
        runtime->amigaPendingRightVolume[slot] = 0u;
        runtime->amigaPendingPriority[slot] = 0u;
    }
    memset(runtime->fmtownsPendingVolume, 0,
           sizeof(runtime->fmtownsPendingVolume));
}

static int csb_v1_audio_runtime_decode_st_sound_internal(
    const uint8_t* encoded, size_t encodedSize, uint8_t initialLevel,
    uint8_t* outLevels, size_t outLevelCapacity,
    CsbV1StSoundDecodeResult* outResult)
{
    size_t declaredSamples;
    size_t emitted = 0;
    size_t nibbleIndex = 0;
    size_t repeatsRemaining = 0;
    uint8_t currentLevel;

    if (!encoded || !outLevels || !outResult || encodedSize < 2u ||
        initialLevel > 15u) {
        return -1;
    }

    outResult->sampleCount = 0u;
    outResult->encodedBytesConsumed = 0u;
    declaredSamples = csb_v1_audio_read_be16(encoded);
    if (outLevelCapacity < declaredSamples) {
        return -3;
    }

    currentLevel = initialLevel;
    while (emitted < declaredSamples) {
        uint8_t nibble;

        if (repeatsRemaining != 0u) {
            --repeatsRemaining;
        } else {
            size_t repeatValue = 0;

            if (!csb_v1_audio_read_nibble(encoded + 2u, encodedSize - 2u,
                                          &nibbleIndex, &nibble)) {
                goto truncated;
            }
            if (nibble != 0u) {
                currentLevel = nibble;
            } else {
                do {
                    if (!csb_v1_audio_read_nibble(encoded + 2u,
                                                  encodedSize - 2u,
                                                  &nibbleIndex, &nibble)) {
                        goto truncated;
                    }
                    if (repeatValue > (SIZE_MAX >> 3u)) {
                        goto truncated;
                    }
                    repeatValue = (repeatValue << 3u) | (nibble & 0x07u);
                } while ((nibble & 0x08u) != 0u);

                if (repeatValue > SIZE_MAX - 2u) {
                    goto truncated;
                }
                repeatsRemaining = repeatValue + 2u;
            }
        }

        outLevels[emitted++] = currentLevel;
    }

    outResult->sampleCount = emitted;
    outResult->encodedBytesConsumed = 2u + ((nibbleIndex + 1u) / 2u);
    return 0;

truncated:
    /* Report the initialized prefix without relaxing the strict status.
     * The Atari renderer can safely play it when only the final sample
     * is missing in an original SND1 record. */
    outResult->sampleCount = emitted;
    outResult->encodedBytesConsumed = 2u + ((nibbleIndex + 1u) / 2u);
    return -2;
}

int csb_v1_audio_runtime_decode_st_sound(const uint8_t* encoded,
                                         size_t encodedSize,
                                         uint8_t initialLevel,
                                         uint8_t* outLevels,
                                         size_t outLevelCapacity,
                                         CsbV1StSoundDecodeResult* outResult)
{
    return csb_v1_audio_runtime_decode_st_sound_internal(
        encoded, encodedSize, initialLevel, outLevels, outLevelCapacity,
        outResult);
}

const char* csb_v1_audio_runtime_source_evidence(void)
{
    return "DEFS.H:135-138; SOUND.C F0060:887-931,1164-1246; "
           "SOUND.C F0061:1144-1307; "
           "SOUND.C:1632-1638; SOUND.C:1804-1865; "
           "GAMELOOP.C:114-115; LOADSAVE.C:1530/2739; PROJEXPL.C:5";
}
