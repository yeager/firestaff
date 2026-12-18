#include "csb_v1_audio_runtime_pc34_compat.h"
#include "csb_v1_runtime_pc34_compat.h"
#include "asset_find_by_hash.h"
#include "csb_v1_fmtowns_graphics_dat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_pass = 0;
static int g_fail = 0;

#define CHECK(cond, name) do { \
    if (cond) { \
        ++g_pass; \
    } else { \
        ++g_fail; \
        fprintf(stderr, "FAIL %s (line %d)\n", name, __LINE__); \
    } \
} while (0)

static CsbV1AudioRequest req(int16_t soundIndex,
                             int16_t mode,
                             int16_t volume,
                             uint8_t priority)
{
    CsbV1AudioRequest request;
    memset(&request, 0, sizeof(request));
    request.soundIndex = soundIndex;
    request.mapX = 4;
    request.mapY = 7;
    request.mode = mode;
    request.volume = volume;
    request.priority = priority;
    return request;
}

static void test_init_contract(void)
{
    CsbV1AudioRuntime runtime;
    csb_v1_audio_runtime_init(&runtime);

    CHECK(runtime.pendingSoundIndex == CSB_V1_SOUND_NONE, "init has no pending sound");
    CHECK(runtime.pendingVolume == 0, "init pending volume zero");
    CHECK(runtime.pendingPriority == 0, "init pending priority zero");
    CHECK(runtime.lastPlayedSoundIndex == CSB_V1_SOUND_NONE, "init has no last played sound");
    CHECK(runtime.lastCreatureAttackTime == -200, "init last creature attack time source default");
    CHECK(CSB_V1_SOUND_COUNT == 35, "CSB PC/Amiga sound count is 35");
    CHECK(CSB_V1_MODE_PLAY_IF_PRIORITIZED == 1, "prioritized mode value matches source");
    CHECK(CSB_V1_MODE_PLAY_ONE_TICK_LATER == 2, "one-tick-later mode value matches source");
}

static void test_pc34_source_sound_table(void)
{
    const CsbV1Pc34SoundSpec* spec;
    const CsbV1AmigaSoundSpec* amiga;

    spec = csb_v1_audio_runtime_pc34_sound_spec(CSB_V1_SOUND_SWITCH);
    CHECK(spec != NULL, "PC3.4 switch source row exists");
    CHECK(spec && spec->graphicIndex == 672u, "switch points to graphic 672");
    CHECK(spec && spec->period == 112u && spec->priority == 15u,
          "switch period and priority match ReDMCSB DATA.C");
    CHECK(spec && spec->loudDistance == 0u && spec->softDistance == 3u,
          "switch distance envelope matches ReDMCSB DATA.C");

    spec = csb_v1_audio_runtime_pc34_sound_spec(CSB_V1_SOUND_DOOR_RATTLE);
    CHECK(spec && spec->graphicIndex == 673u && spec->period == 112u,
          "door rattle resolves the source graphic and period");
    spec = csb_v1_audio_runtime_pc34_sound_spec(CSB_V1_SOUND_MOVE_SKELETON);
    CHECK(spec && spec->graphicIndex == 712u && spec->period == 150u,
          "skeleton movement resolves the final source row");
    CHECK(csb_v1_audio_runtime_pc34_sound_spec(-1) == NULL,
          "negative source sound index is rejected");
    CHECK(csb_v1_audio_runtime_pc34_sound_spec(CSB_V1_SOUND_COUNT) == NULL,
          "out-of-range source sound index is rejected");

    amiga = csb_v1_audio_runtime_amiga_sound_spec(CSB_V1_SOUND_SWITCH);
    CHECK(amiga && amiga->graphicIndex == 672u && amiga->period == 112u &&
              amiga->priority == 15u,
          "Amiga switch source row includes its Paula period and F0064 priority");
    amiga = csb_v1_audio_runtime_amiga_sound_spec(3);
    CHECK(amiga && amiga->graphicIndex == 673u && amiga->period == 79u &&
              amiga->priority == 72u,
          "Amiga C03 source row uses its native period and priority");
    /* DATA.C MEDIA746 A31/A35, C25: the rock attack sample uses
     * period 112. Period 138 changes the Paula playback pitch. */
    amiga = csb_v1_audio_runtime_amiga_sound_spec(25);
    CHECK(amiga && amiga->graphicIndex == 689u && amiga->period == 112u &&
              amiga->priority == 55u,
          "Amiga C25 rock attack uses the native DATA.C period");
}

static void test_amiga_source_sound_record(void)
{
    const uint8_t record[] = { 0x00, 0x01, 0x80, 0x00, 0x7f, 0xff };
    CsbV1AmigaSoundPayloadView view;
    CHECK(csb_v1_audio_runtime_amiga_sound_payload_view(record, sizeof(record), &view) == 1,
          "Amiga F1051 sound record admits table-sized data");
    CHECK(view.byteCount == 4u && view.samples == record + 2u,
          "Amiga payload skips its two source header bytes");
    CHECK(csb_v1_audio_runtime_amiga_sound_payload_view(record, 1u, &view) == 0,
          "Amiga sound record rejects an absent source header");
}

static void test_amiga_spatial_volume_vectors(void)
{
    static const int16_t rightX[4] = { 11, 10, 9, 10 };
    static const int16_t rightY[4] = { 10, 11, 10, 9 };
    static const int16_t leftX[4] = { 9, 10, 11, 10 };
    static const int16_t leftY[4] = { 10, 9, 10, 11 };
    int direction;
    uint8_t left = 0u, right = 0u;
    for (direction = 0; direction < 4; ++direction) {
        CHECK(csb_v1_audio_runtime_amiga_spatial_volume(
                  10, 10, (int16_t)direction, 10, 10, &left, &right) &&
                  left == right && left > 0u,
              "F0505 party-position source uses centered stereo volume");
        CHECK(csb_v1_audio_runtime_amiga_spatial_volume(
                  10, 10, (int16_t)direction, rightX[direction],
                  rightY[direction], &left, &right) && right > left,
              "F0505 rotates right-side panning with party direction");
        CHECK(csb_v1_audio_runtime_amiga_spatial_volume(
                  10, 10, (int16_t)direction, leftX[direction],
                  leftY[direction], &left, &right) && left > right,
              "F0505 rotates left-side panning with party direction");
    }
    CHECK(!csb_v1_audio_runtime_amiga_spatial_volume(
              10, 10, 0, 23, 10, &left, &right),
          "F0505 rejects sources beyond twelve map squares");
}

/* ReDMCSB SOUND.C G1028 and F0505. These FNV-1a receipts were computed
 * independently from the original 25×25 table, in world Y/X order,
 * with the left byte followed by the right byte for each position. */
static void test_amiga_spatial_volume_source_grid(void)
{
    static const uint32_t expected[4] = {
        UINT32_C(0x3271eb9f), UINT32_C(0x0dd38647),
        UINT32_C(0xb499be0b), UINT32_C(0xf4a7c84b)
    };
    for (int direction = 0; direction < 4; ++direction) {
        uint32_t hash = UINT32_C(2166136261);
        int valid = 1;
        for (int y = -12; y <= 12; ++y) {
            for (int x = -12; x <= 12; ++x) {
                uint8_t left = 0, right = 0;
                if (!csb_v1_audio_runtime_amiga_spatial_volume(
                        20, 20, (int16_t)direction, (int16_t)(20 + x),
                        (int16_t)(20 + y), &left, &right)) valid = 0;
                hash = (hash ^ left) * UINT32_C(16777619);
                hash = (hash ^ right) * UINT32_C(16777619);
            }
        }
        CHECK(valid && hash == expected[direction],
              "F0505 complete directional grid matches G1028");
    }
}

static void test_amiga_graphics_sound_view(void)
{
    uint8_t graphics[400000];
    const size_t headerSize = 4u + 749u * 8u;
    CsbV1AmigaSoundPayloadView view;

    memset(graphics, 0, sizeof(graphics));
    graphics[0] = 0x80;
    graphics[1] = 0x01;
    graphics[2] = 0x02;
    graphics[3] = 0xed;
    /* Item zero has six direct-loaded bytes. */
    graphics[4] = 0x00;
    graphics[5] = 0x06;
    graphics[4u + 749u * 2u] = 0x00;
    graphics[4u + 749u * 2u + 1u] = 0x06;
    graphics[headerSize + 0u] = 0x00;
    graphics[headerSize + 1u] = 0x01;
    graphics[headerSize + 2u] = 0x80;
    graphics[headerSize + 3u] = 0x00;
    graphics[headerSize + 4u] = 0x7f;
    graphics[headerSize + 5u] = 0xff;
    CHECK(csb_v1_audio_runtime_amiga_graphics_sound_view(
              graphics, sizeof(graphics), 0u, &view) == 1,
          "Amiga graphics item reaches F1051 sound view");
    CHECK(view.byteCount == 4u && view.samples == graphics + headerSize + 2u,
          "Amiga graphics sound view preserves source bytes");
    {
        CsbV1AmigaSoundPayload payload;
        /* SWITCH selects C672. The resident source must suffice without
         * reopening an archive or retaining a pointer into its container. */
        graphics[4u + 672u * 2u + 1u] = 6u;
        graphics[4u + 749u * 2u + 672u * 2u + 1u] = 6u;
        graphics[headerSize + 6u] = 0x12u;
        graphics[headerSize + 7u] = 0x34u;
        graphics[headerSize + 8u] = 0x56u;
        graphics[headerSize + 9u] = 0x78u;
        memset(&payload, 0, sizeof(payload));
        CHECK(csb_v1_audio_runtime_load_amiga_sound_payload_bytes(
                  graphics, sizeof(graphics), CSB_V1_SOUND_SWITCH, &payload) &&
              payload.byteCount == 4u && payload.spec.graphicIndex == 672u &&
              payload.bytes[0] == 0x56u && payload.bytes[1] == 0x78u,
              "Amiga resident graphics loads the selected sample without a path");
        graphics[headerSize + 8u] = 0u;
        CHECK(payload.bytes && payload.bytes[0] == 0x56u,
              "Amiga resident sample owns its bytes independently");
        csb_v1_audio_runtime_amiga_sound_payload_free(&payload);
        CHECK(!csb_v1_audio_runtime_load_amiga_sound_payload_bytes(
                  graphics, 8u, CSB_V1_SOUND_SWITCH, &payload),
              "Amiga truncated resident graphics fail closed");
    }
    graphics[4u + 749u * 2u + 1u] = 0x07;
    CHECK(csb_v1_audio_runtime_amiga_graphics_sound_view(
              graphics, sizeof(graphics), 0u, &view) == 0,
          "Amiga graphics sound view rejects non-direct source item");
}

static void test_amiga_original_graphics_sound_view(void)
{
    const char *path = getenv("FIRESTAFF_CSB_AMIGA_GRAPHICS_DAT");
    uint8_t *bytes;
    size_t byteCount = 0u;
    CsbV1AmigaSoundPayloadView view;
    CsbV1AmigaSoundPayload payload;

    if (!path || !*path) {
        CHECK(1, "Amiga original graphics test skipped without local original media");
        return;
    }
    /* The production boot profile retains ZIP -> ADF -> GRAPHICS.DAT as a
     * virtual source path.  Use the same in-memory reader here: fopen()
     * would silently make the real archive route untestable. */
    if (!asset_read_path_alloc(path, &bytes, &byteCount) || !bytes ||
        byteCount == 0u) {
        free(bytes);
        CHECK(0, "Amiga original graphics source opens through native asset reader");
        return;
    }
    CHECK(csb_v1_audio_runtime_amiga_graphics_sound_view(
              bytes, byteCount, 672u, &view) == 1,
          "original Amiga switch record reaches F1051 sound view");
    CHECK(view.byteCount == 130u,
          "original Amiga switch preserves F1051 table-derived byte count");
    CHECK(view.samples != NULL && view.samples[0] == 0x00u,
          "original Amiga switch begins after its two source bytes");
    memset(&payload, 0, sizeof(payload));
    CHECK(csb_v1_audio_runtime_load_amiga_sound_payload(path,
              CSB_V1_SOUND_SWITCH, &payload) == 1,
          "original Amiga switch loads through its source table");
    CHECK(payload.byteCount == 130u && payload.spec.graphicIndex == 672u &&
              payload.spec.period == 112u && payload.bytes != NULL,
          "original Amiga source table preserves record and period");
    {
        CsbV1AmigaSoundPayload resident;
        memset(&resident, 0, sizeof(resident));
        CHECK(csb_v1_audio_runtime_load_amiga_sound_payload_bytes(
                  bytes, byteCount, CSB_V1_SOUND_SWITCH, &resident) &&
              resident.byteCount == payload.byteCount &&
              resident.spec.period == payload.spec.period &&
              memcmp(resident.bytes, payload.bytes, payload.byteCount) == 0,
              "Original Amiga resident and path samples agree");
        csb_v1_audio_runtime_amiga_sound_payload_free(&resident);
    }
    csb_v1_audio_runtime_amiga_sound_payload_free(&payload);
    free(bytes);
    /* ReDMCSB DATA.C:1264-1310 and SOUND.C F1051:286-291 select every
     * A31/A35 sound through the same table and skip its two source bytes. */
    for (int index = 0; index < CSB_V1_SOUND_COUNT; ++index) {
        const CsbV1AmigaSoundSpec *spec =
            csb_v1_audio_runtime_amiga_sound_spec((int16_t)index);
        memset(&payload, 0, sizeof(payload));
        CHECK(spec != NULL && csb_v1_audio_runtime_load_amiga_sound_payload(
                  path, (int16_t)index, &payload) == 1,
              "original Amiga sound table row loads");
        CHECK(spec != NULL && payload.byteCount > 0u &&
                  payload.spec.graphicIndex == spec->graphicIndex &&
                  payload.spec.period == spec->period,
              "original Amiga sound row retains source index and period");
        csb_v1_audio_runtime_amiga_sound_payload_free(&payload);
    }
}

static void test_pc34_source_sound_payload(void)
{
    const char *path = getenv("FIRESTAFF_CSB_PC34_GRAPHICS_DAT");
    CsbV1Pc34SoundPayload payload;

    if (!path || !*path) {
        CHECK(1, "PC3.4 payload test skipped without local original media");
        return;
    }
    memset(&payload, 0, sizeof(payload));
    CHECK(csb_v1_audio_runtime_load_pc34_sound_payload(
              path, CSB_V1_SOUND_SWITCH, &payload) == 1,
          "original PC3.4 switch payload admits through F0060 framing");
    CHECK(payload.byteCount == 128u, "switch F0060 payload count is source-owned");
    CHECK(payload.spec.graphicIndex == 672u, "payload retains the DATA.C route");
    CHECK(payload.bytes != NULL && payload.bytes[0] == 0u,
          "payload begins after the original big-endian byte count");
    csb_v1_audio_runtime_pc34_sound_payload_free(&payload);
}

static void test_fmtowns_source_sample_cap(void)
{
    size_t size = CSB_FMTOWNS_GRAPHICS_MIN_SIZE;
    size_t header = 4u + CSB_FMTOWNS_GRAPHICS_ITEM_COUNT * 8u;
    size_t index = 671u;
    uint8_t *graphics = calloc(size, 1u);
    CsbV1FmtownsSoundPayload payload = {0};
    CHECK(graphics != NULL, "allocate synthetic F31 container");
    if (!graphics) return;
    graphics[0] = 1u;
    graphics[1] = 0x80u;
    graphics[2] = (uint8_t)CSB_FMTOWNS_GRAPHICS_ITEM_COUNT;
    graphics[3] = (uint8_t)(CSB_FMTOWNS_GRAPHICS_ITEM_COUNT >> 8);
    /* All preceding records have zero size in this synthetic container. */
    graphics[4u + index * 2u] = (uint8_t)31938u;
    graphics[5u + index * 2u] = (uint8_t)(31938u >> 8);
    graphics[4u + CSB_FMTOWNS_GRAPHICS_ITEM_COUNT * 2u + index * 2u] =
        (uint8_t)31938u;
    graphics[5u + CSB_FMTOWNS_GRAPHICS_ITEM_COUNT * 2u + index * 2u] =
        (uint8_t)(31938u >> 8);
    graphics[header] = 32000u >> 8;
    graphics[header + 1u] = (uint8_t)32000u;
    graphics[header + 2u] = 0u;
    graphics[header + 3u] = 127u;
    graphics[header + 4u] = 128u;
    graphics[header + 5u] = 255u;
    graphics[header + 6u] = 1u;
    graphics[header + 7u] = 129u;
    CHECK(csb_v1_audio_runtime_load_fmtowns_sound_payload_bytes(
              graphics, size, CSB_V1_SOUND_METALLIC_THUD, &payload) &&
          payload.byteCount == 31936u && payload.bytes &&
          (int8_t)payload.bytes[0] == 127,
          "F0060 clamps before reading the F31 PCM payload");
    CHECK(payload.bytes && (int8_t)payload.bytes[1] == 0 &&
          (int8_t)payload.bytes[2] == 0 &&
          (int8_t)payload.bytes[3] == -127 &&
          (int8_t)payload.bytes[4] == 126 &&
          (int8_t)payload.bytes[5] == -1,
          "F31 RF5C68 sign-magnitude becomes signed linear host PCM");
    csb_v1_audio_runtime_fmtowns_sound_payload_free(&payload);
    /* A record shorter than the clamped count still fails admission. */
    graphics[4u + index * 2u] = 2u;
    graphics[5u + index * 2u] = 0u;
    graphics[4u + CSB_FMTOWNS_GRAPHICS_ITEM_COUNT * 2u + index * 2u] = 2u;
    graphics[5u + CSB_FMTOWNS_GRAPHICS_ITEM_COUNT * 2u + index * 2u] = 0u;
    CHECK(!csb_v1_audio_runtime_load_fmtowns_sound_payload_bytes(
              graphics, size, CSB_V1_SOUND_METALLIC_THUD, &payload),
          "F31 PCM count cannot read beyond its record");
    free(graphics);
}

static void test_rejections(void)
{
    CsbV1AudioRuntime runtime;
    CsbV1AudioRequest request;
    csb_v1_audio_runtime_init(&runtime);

    request = req(CSB_V1_SOUND_SWITCH, CSB_V1_MODE_DO_NOT_PLAY, 3, 90);
    CHECK(csb_v1_audio_runtime_request(&runtime, &request) == 0,
          "do-not-play request rejected");
    CHECK(runtime.totalRejectedRequests == 1, "do-not-play counted as rejected");

    request = req(CSB_V1_SOUND_COUNT, CSB_V1_MODE_PLAY_IF_PRIORITIZED, 3, 90);
    CHECK(csb_v1_audio_runtime_request(&runtime, &request) == 0,
          "out-of-range sound rejected");

    request = req(CSB_V1_SOUND_SWITCH, CSB_V1_MODE_PLAY_IF_PRIORITIZED, 0, 90);
    CHECK(csb_v1_audio_runtime_request(&runtime, &request) == 0,
          "zero-volume sound rejected");
    CHECK(runtime.pendingSoundIndex == CSB_V1_SOUND_NONE, "rejections leave pending empty");
}

static void test_completed_play_history(void)
{
    CsbV1AudioRuntime runtime;
    CsbV1AudioRequest first = req(CSB_V1_SOUND_SWITCH,
                                  CSB_V1_MODE_PLAY_IMMEDIATELY, 32, 1);
    CsbV1AudioRequest second = req(CSB_V1_SOUND_COMBAT,
                                   CSB_V1_MODE_PLAY_IMMEDIATELY, 32, 1);
    CsbV1AudioRequest pending = req(CSB_V1_SOUND_SPELL,
                                    CSB_V1_MODE_PLAY_ONE_TICK_LATER, 32, 1);
    int16_t sound = CSB_V1_SOUND_NONE;
    int16_t volume = 0;

    csb_v1_audio_runtime_init(&runtime);
    CHECK(csb_v1_audio_runtime_request(&runtime, &first) == 1,
          "first immediate sound completes");
    CHECK(csb_v1_audio_runtime_request(&runtime, &second) == 1,
          "second immediate sound completes");
    CHECK(csb_v1_audio_runtime_request(&runtime, &pending) == 1,
          "pending sound is accepted");
    CHECK(csb_v1_audio_runtime_flush_pending(&runtime) == 1,
          "pending sound completes on source tick");
    CHECK(runtime.totalCompletedPlays == 3u,
          "completed history counts every F0064/F0065 result");
    CHECK(csb_v1_audio_runtime_completed_play_details_at(
              &runtime, 1u, &sound, &volume) &&
              sound == CSB_V1_SOUND_SWITCH,
          "completed history retains first immediate source sound");
    CHECK(volume == 32,
          "completed history retains first immediate source volume");
    CHECK(csb_v1_audio_runtime_completed_play_at(&runtime, 2u, &sound) &&
              sound == CSB_V1_SOUND_COMBAT,
          "completed history retains second immediate source sound");
    CHECK(csb_v1_audio_runtime_completed_play_at(&runtime, 3u, &sound) &&
              sound == CSB_V1_SOUND_SPELL,
          "completed history retains F0065 pending flush sound");
    CHECK(!csb_v1_audio_runtime_completed_play_at(&runtime, 4u, &sound),
          "future completed-history sequence rejects");
    CHECK(!csb_v1_audio_runtime_completed_play_at(&runtime, 0u, &sound),
          "zero completed-history sequence rejects");
}

static void test_amiga_stereo_queue(void)
{
    CsbV1AudioRuntime runtime;
    int16_t sound = CSB_V1_SOUND_NONE;
    uint8_t left = 0u, right = 0u;
    csb_v1_audio_runtime_init(&runtime);
    CHECK(runtime.amigaPendingSoundIndex[0] == CSB_V1_SOUND_NONE &&
              runtime.amigaPendingSoundIndex[1] == CSB_V1_SOUND_NONE,
          "Amiga F0064 starts with two empty pending sound slots");
    CHECK(csb_v1_audio_runtime_request_amiga(&runtime, 1, 10u, 10u, 15u,
              CSB_V1_MODE_PLAY_IF_PRIORITIZED),
          "Amiga accepts first spatial stereo sound");
    CHECK(csb_v1_audio_runtime_request_amiga(&runtime, 2, 20u, 20u, 72u,
              CSB_V1_MODE_PLAY_IF_PRIORITIZED),
          "Amiga accepts second spatial stereo sound");
    CHECK(csb_v1_audio_runtime_request_amiga(&runtime, 3, 30u, 30u, 60u,
              CSB_V1_MODE_PLAY_IF_PRIORITIZED),
          "louder F0502 class replaces the weaker queued slot");
    CHECK(runtime.amigaPendingSoundIndex[0] == 3 &&
              runtime.amigaPendingSoundIndex[1] == 2,
          "F0064 retains the two strongest pending sound classes");
    CHECK(csb_v1_audio_runtime_flush_pending_amiga(&runtime) == 2,
          "F0065 completes both Amiga pending stereo sounds");
    CHECK(csb_v1_audio_runtime_completed_play_stereo_details_at(
              &runtime, 1u, &sound, &left, &right) && sound == 3 &&
              left == 30u && right == 30u,
          "first completed Amiga sound preserves its stereo volume pair");
    CHECK(csb_v1_audio_runtime_completed_play_stereo_details_at(
              &runtime, 2u, &sound, &left, &right) && sound == 2 &&
              left == 20u && right == 20u,
          "second completed Amiga sound preserves its stereo volume pair");

    csb_v1_audio_runtime_init(&runtime);
    CHECK(csb_v1_audio_runtime_request_amiga(&runtime, 1, 12u, 12u, 15u,
              CSB_V1_MODE_PLAY_IF_PRIORITIZED) &&
          csb_v1_audio_runtime_request_amiga(&runtime, 2, 12u, 12u, 72u,
              CSB_V1_MODE_PLAY_IF_PRIORITIZED),
          "equal-class Amiga requests enter both pending slots");
    CHECK(csb_v1_audio_runtime_request_amiga(&runtime, 3, 12u, 12u, 99u,
              CSB_V1_MODE_PLAY_IF_PRIORITIZED) &&
              runtime.amigaPendingSoundIndex[0] == 3,
          "F0502 equal-volume class tie uses higher source priority");
    CHECK(csb_v1_audio_runtime_request_amiga(&runtime, 4, 11u, 12u, 120u,
              CSB_V1_MODE_PLAY_IF_PRIORITIZED) &&
              runtime.amigaPendingSoundIndex[0] == 4 &&
              runtime.amigaPendingSoundIndex[1] == 2,
          "Amiga F0064 compares F0502 classes before priority across stereo pairs");
    CHECK(csb_v1_audio_runtime_request_amiga(&runtime, 4, 12u, 12u, 121u,
              CSB_V1_MODE_PLAY_IF_PRIORITIZED) &&
              runtime.amigaPendingSoundIndex[0] == 4,
          "F0064 replaces an identical stereo pair by priority");
    CHECK(csb_v1_audio_runtime_request_amiga(&runtime, 3, 64u, 64u, 99u,
              CSB_V1_MODE_PLAY_IMMEDIATELY) &&
          runtime.amigaPendingSoundIndex[0] == 4 &&
          runtime.amigaPendingSoundIndex[1] == 2,
          "immediate Amiga sound leaves both pending slots intact");
    CHECK(csb_v1_audio_runtime_request_amiga(&runtime, 5, 10u, 13u, 80u,
              CSB_V1_MODE_PLAY_IF_PRIORITIZED) &&
              runtime.amigaPendingSoundIndex[0] == 4 &&
              runtime.amigaPendingSoundIndex[1] == 5,
          "F0502 class tie can replace the second stereo pair by priority");
}

static void test_amiga_one_silent_channel(void)
{
    CsbV1AudioRuntime runtime;
    int16_t sound = CSB_V1_SOUND_NONE;
    uint8_t left = 0u, right = 0u;
    csb_v1_audio_runtime_init(&runtime);
    CHECK(csb_v1_audio_runtime_request_amiga(&runtime, 1, 0u, 1u, 15u,
              CSB_V1_MODE_PLAY_IF_PRIORITIZED) &&
          csb_v1_audio_runtime_request_amiga(&runtime, 2, 20u, 0u, 72u,
              CSB_V1_MODE_PLAY_IF_PRIORITIZED),
          "Amiga queues sounds with one silent channel");
    CHECK(csb_v1_audio_runtime_flush_pending_amiga(&runtime) == 2,
          "F0065 submits both one-sided Amiga sounds");
    CHECK(csb_v1_audio_runtime_completed_play_stereo_details_at(
              &runtime, 1u, &sound, &left, &right) &&
              sound == 1 && left == 0u && right == 1u,
          "first one-sided sound retains right channel");
    CHECK(csb_v1_audio_runtime_completed_play_stereo_details_at(
              &runtime, 2u, &sound, &left, &right) &&
              sound == 2 && left == 20u && right == 0u,
          "second one-sided sound retains left channel");
}

static void test_amiga_deferred_sound_request(void)
{
    CSB_V1_RuntimeProfile profile;
    CsbV1AudioRequest request;
    const struct DM1_Event_V1 *event;
    int event_index;
    memset(&request, 0, sizeof(request));
    csb_v1_runtime_init(&profile, NULL);
    profile.variant_id = CSB_V1_VARIANT_AMIGA31_EN;
    profile.current_level = 2;
    profile.game_time = 41u;
    profile.party_x = 10;
    profile.party_y = 10;
    profile.party_dir = 0;
    request.soundIndex = CSB_V1_SOUND_WOODEN_THUD_ATTACK_TROLIN_ANTMAN_STONE_GOLEM;
    request.mapX = 12;
    request.mapY = 10;
    request.mode = CSB_V1_MODE_PLAY_ONE_TICK_LATER;
    CHECK(csb_v1_runtime_request_source_sound(&profile, &request) == 1,
          "A31 F0064 accepts the one-tick-later sound request");
    CHECK(profile.timeline_queue.eventCount == 1,
          "A31 deferred sound stays in the source timeline until due");
    event_index = profile.timeline_queue.eventCount > 0
        ? profile.timeline_queue.timeline[0] : -1;
    event = event_index >= 0
        ? &profile.timeline_queue.events[event_index] : NULL;
    CHECK(event && event->type == DM1_EVENT_PLAY_SOUND &&
              event->map_time == DM1_MAP_TIME_MAKE(2, 42u) &&
              event->priority == 10u && event->c_cell == 0u &&
              event->c_effect == request.soundIndex &&
              event->b_mapX == 12u && event->b_mapY == 10u,
          "A31 delayed event retains due time, priority, sound index and source square");
    CHECK(profile.audio_runtime.totalCompletedPlays == 0u &&
              profile.audio_runtime.amigaPendingSoundIndex[0] ==
                  CSB_V1_SOUND_NONE,
          "A31 deferred request does not play or enter the current tick queue");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.audio_runtime.totalCompletedPlays == 0u,
          "A31 F0065 does not play a future F0261 sound early");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.timeline_queue.eventCount == 0 &&
              profile.audio_runtime.amigaPendingSoundIndex[0] ==
                  CSB_V1_SOUND_NONE &&
              profile.audio_runtime.totalCompletedPlays == 1u,
          "A31 due F0261 sound reaches F0065 in the same tick");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.audio_runtime.totalCompletedPlays == 1u &&
              profile.audio_runtime.amigaPendingSoundIndex[0] ==
                  CSB_V1_SOUND_NONE,
          "A31 following tick does not replay the deferred sound");
    {
        int16_t played_sound = CSB_V1_SOUND_NONE;
        uint8_t left = 0u, right = 0u;
        CHECK(csb_v1_audio_runtime_completed_play_stereo_details_at(
                  &profile.audio_runtime, 1u, &played_sound, &left, &right) &&
                  played_sound == request.soundIndex && left > 0u && right > 0u,
              "A31 deferred F0064 playback retains its stereo sound receipt");
    }
    csb_v1_runtime_cleanup(&profile);
}

static void test_timeline_sound_party_map(void)
{
    CSB_V1_RuntimeProfile profile;
    struct DM1_Event_V1 event;
    csb_v1_runtime_init(&profile, NULL);
    profile.variant_id = CSB_V1_VARIANT_AMIGA31_EN;
    profile.current_level = 2;
    profile.party_x = 10;
    profile.party_y = 10;
    profile.party_dir = 0;
    memset(&event, 0, sizeof(event));
    event.type = DM1_EVENT_PLAY_SOUND;
    event.c_effect = CSB_V1_SOUND_SWITCH;
    event.b_mapX = 10;
    event.b_mapY = 10;
    event.map_time = DM1_MAP_TIME_MAKE(1, 0);
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0,
          "off-map C20 is scheduled");
    event.map_time = DM1_MAP_TIME_MAKE(2, 1);
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0,
          "party-map C20 is scheduled");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.audio_runtime.amigaPendingSoundIndex[0] ==
                  CSB_V1_SOUND_NONE,
          "F0064 rejects off-map C20 even at the party's coordinates");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.audio_runtime.amigaPendingSoundIndex[0] ==
                  CSB_V1_SOUND_NONE &&
              profile.audio_runtime.totalCompletedPlays == 1u,
          "F0065 plays the party-map C20 after F0261 in the same tick");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.audio_runtime.totalCompletedPlays == 1u,
          "only the party-map C20 plays once");
    csb_v1_runtime_cleanup(&profile);
}

static void test_immediate_preserves_pending(void)
{
    CsbV1AudioRuntime runtime;
    CsbV1AudioRequest request;
    csb_v1_audio_runtime_init(&runtime);

    request = req(CSB_V1_SOUND_MOVE_SKELETON, CSB_V1_MODE_PLAY_IF_PRIORITIZED, 2, 40);
    CHECK(csb_v1_audio_runtime_request(&runtime, &request) == 1,
          "movement sound queues pending");

    request = req(CSB_V1_SOUND_SCREAM, CSB_V1_MODE_PLAY_IMMEDIATELY, 3, 95);
    CHECK(csb_v1_audio_runtime_request(&runtime, &request) == 1,
          "immediate request plays");
    CHECK(runtime.lastPlayedSoundIndex == CSB_V1_SOUND_SCREAM,
          "immediate sound becomes last played");
    CHECK(runtime.pendingSoundIndex == CSB_V1_SOUND_MOVE_SKELETON &&
              runtime.pendingVolume == 2 && runtime.pendingPriority == 40,
          "F0064 immediate playback preserves the pending sound");
    CHECK(runtime.totalImmediatePlays == 1, "immediate play counted");
    CHECK(csb_v1_audio_runtime_flush_pending(&runtime) == 1 &&
              runtime.lastPlayedSoundIndex == CSB_V1_SOUND_MOVE_SKELETON,
          "F0065 subsequently plays the retained pending sound");
}

static void test_pending_priority_arbitration(void)
{
    CsbV1AudioRuntime runtime;
    CsbV1AudioRequest request;
    csb_v1_audio_runtime_init(&runtime);

    request = req(CSB_V1_SOUND_MOVE_SKELETON, CSB_V1_MODE_PLAY_IF_PRIORITIZED, 2, 40);
    CHECK(csb_v1_audio_runtime_request(&runtime, &request) == 1,
          "first prioritized request wins empty slot");
    CHECK(runtime.pendingSoundIndex == CSB_V1_SOUND_MOVE_SKELETON,
          "skeleton movement pending");

    request = req(CSB_V1_SOUND_SWITCH, CSB_V1_MODE_PLAY_IF_PRIORITIZED, 1, 90);
    CHECK(csb_v1_audio_runtime_request(&runtime, &request) == 0,
          "quieter higher-priority sound does not replace louder pending");
    CHECK(runtime.pendingSoundIndex == CSB_V1_SOUND_MOVE_SKELETON,
          "louder pending preserved");

    request = req(CSB_V1_SOUND_COMBAT, CSB_V1_MODE_PLAY_IF_PRIORITIZED, 2, 90);
    CHECK(csb_v1_audio_runtime_request(&runtime, &request) == 1,
          "same-volume higher-priority sound replaces");
    CHECK(runtime.pendingSoundIndex == CSB_V1_SOUND_COMBAT,
          "combat pending after priority replacement");

    request = req(CSB_V1_SOUND_ATTACK_SCORPION, CSB_V1_MODE_PLAY_IF_PRIORITIZED, 3, 80);
    CHECK(csb_v1_audio_runtime_request(&runtime, &request) == 1,
          "louder sound replaces regardless of priority");
    CHECK(runtime.pendingSoundIndex == CSB_V1_SOUND_ATTACK_SCORPION,
          "scorpion attack pending after louder replacement");
}

static void test_flush_contract(void)
{
    CsbV1AudioRuntime runtime;
    CsbV1AudioRequest request;
    csb_v1_audio_runtime_init(&runtime);

    CHECK(csb_v1_audio_runtime_flush_pending(&runtime) == 0,
          "empty flush is a no-op");

    request = req(CSB_V1_SOUND_PARTY_DAMAGED, CSB_V1_MODE_PLAY_ONE_TICK_LATER, 2, 85);
    CHECK(csb_v1_audio_runtime_request(&runtime, &request) == 1,
          "one-tick-later sound queues into pending slot");
    CHECK(csb_v1_audio_runtime_flush_pending(&runtime) == 1,
          "pending flush plays one sound");
    CHECK(runtime.lastPlayedSoundIndex == CSB_V1_SOUND_PARTY_DAMAGED,
          "flushed pending sound becomes last played");
    CHECK(runtime.pendingSoundIndex == CSB_V1_SOUND_NONE,
          "flush clears pending index");
    CHECK(runtime.pendingVolume == 0, "flush clears pending volume");
    CHECK(runtime.totalPendingFlushes == 1, "flush count increments once");
}

static void test_save_snapshot_is_runtime_bounded(void)
{
    CsbV1AudioRuntime runtime;
    CsbV1AudioRuntime restored;
    CsbV1AudioSaveSnapshot snapshot;
    CsbV1AudioRequest request;

    csb_v1_audio_runtime_init(&runtime);
    csb_v1_audio_runtime_record_creature_attack(&runtime, 12345);
    request = req(CSB_V1_SOUND_SPELL, CSB_V1_MODE_PLAY_IF_PRIORITIZED, 3, 80);
    CHECK(csb_v1_audio_runtime_request(&runtime, &request) == 1,
          "pre-save spell pending");

    memset(&snapshot, 0, sizeof(snapshot));
    csb_v1_audio_runtime_save_snapshot(&runtime, &snapshot);
    CHECK(snapshot.lastCreatureAttackTime == 12345,
          "save snapshot preserves LastCreatureAttackTime");

    csb_v1_audio_runtime_init(&restored);
    request = req(CSB_V1_SOUND_BUZZ, CSB_V1_MODE_PLAY_IF_PRIORITIZED, 1, 75);
    CHECK(csb_v1_audio_runtime_request(&restored, &request) == 1,
          "restored runtime starts with local pending candidate");
    CHECK(csb_v1_audio_runtime_request_amiga(&restored, 1, 12u, 13u, 15u,
              CSB_V1_MODE_PLAY_IF_PRIORITIZED) &&
          csb_v1_audio_runtime_request_amiga(&restored, 2, 20u, 21u, 72u,
              CSB_V1_MODE_PLAY_IF_PRIORITIZED),
          "pre-load Amiga requests occupy both transient slots");
    CHECK(csb_v1_audio_runtime_request_fmtowns(&restored, &request) == 1,
          "pre-load F31 request occupies its transient slot");
    csb_v1_audio_runtime_load_snapshot(&restored, &snapshot);

    CHECK(restored.amigaPendingSoundIndex[0] == CSB_V1_SOUND_NONE &&
          restored.amigaPendingSoundIndex[1] == CSB_V1_SOUND_NONE &&
          restored.amigaPendingLeftVolume[0] == 0u &&
          restored.amigaPendingRightVolume[1] == 0u &&
          restored.amigaPendingPriority[0] == 0u,
          "load drops both transient Amiga sound slots");
    CHECK(csb_v1_audio_runtime_flush_pending_fmtowns(&restored) == 0 &&
          csb_v1_audio_runtime_flush_pending_amiga(&restored) == 0,
          "load cannot replay pre-load F31 or Amiga sounds");
    CHECK(restored.lastCreatureAttackTime == 12345,
          "load restores LastCreatureAttackTime");
    CHECK(restored.pendingSoundIndex == CSB_V1_SOUND_NONE,
          "load drops transient pending audio");
    CHECK(restored.lastPlayedSoundIndex == CSB_V1_SOUND_NONE,
          "load does not invent played audio");
}

static void test_source_evidence(void)
{
    const char* evidence = csb_v1_audio_runtime_source_evidence();
    CHECK(evidence != NULL, "source evidence string exists");
    CHECK(strstr(evidence, "DEFS.H:135-138") != NULL, "mode evidence cited");
    CHECK(strstr(evidence, "SOUND.C:1632-1638") != NULL, "request evidence cited");
    CHECK(strstr(evidence, "SOUND.C:1804-1865") != NULL, "flush evidence cited");
    CHECK(strstr(evidence, "GAMELOOP.C:114-115") != NULL, "game-loop flush evidence cited");
    CHECK(strstr(evidence, "LOADSAVE.C:1530/2739") != NULL, "save/load evidence cited");
}

int main(void)
{
    test_init_contract();
    test_pc34_source_sound_table();
    test_amiga_source_sound_record();
    test_amiga_spatial_volume_vectors();
    test_amiga_spatial_volume_source_grid();
    test_amiga_graphics_sound_view();
    test_amiga_original_graphics_sound_view();
    test_pc34_source_sound_payload();
    test_fmtowns_source_sample_cap();
    test_rejections();
    test_completed_play_history();
    test_amiga_stereo_queue();
    test_amiga_one_silent_channel();
    test_amiga_deferred_sound_request();
    test_timeline_sound_party_map();
    test_immediate_preserves_pending();
    test_pending_priority_arbitration();
    test_flush_contract();
    test_save_snapshot_is_runtime_bounded();
    test_source_evidence();

    printf("test_csb_v1_audio_runtime_pc34_compat: %d passed, %d failed\n",
           g_pass, g_fail);
    return g_fail ? 1 : 0;
}
