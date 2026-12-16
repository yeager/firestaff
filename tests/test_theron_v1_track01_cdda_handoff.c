#include "theron_v1_track02.h"
#include "asset_find_by_hash.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if !defined(_WIN32)
#include <unistd.h>
#endif

#if !defined(_WIN32)
static int test_authentic_cue_file(const char *cue_path, int japanese) {
    const char *track02_md5 = japanese ? THERON_TRACK02_MD5_JP_BIN
                                       : THERON_TRACK02_MD5_US_BIN;
    const char *audio_member = japanese
        ? "Dungeon Master - Theron's Quest (Japan) (Track 01).bin"
        : "Dungeon Master - Theron's Quest (USA) (Track 01).bin";
    const char *track02_member = japanese
        ? "Dungeon Master - Theron's Quest (Japan) (Track 02).bin"
        : "Dungeon Master - Theron's Quest (USA) (Track 02).bin";
    char audio_path[ASSET_PATH_MAX];
    char track02_path[ASSET_PATH_MAX];
    uint8_t *audio_bytes = NULL;
    size_t audio_size = 0u;
    Theron_Track01CddaHandoff handoff;
    Theron_Track01CddaStream memory_stream = {0};
    Theron_Track01CddaStream file_stream = {0};
    const char *slash;
    size_t parent_len;
    int ok = 0;

    if (!cue_path || !cue_path[0]) return 0;
    slash = strrchr(cue_path, '/');
    if (!slash) slash = strrchr(cue_path, '\\');
    parent_len = slash ? (size_t)(slash - cue_path + 1) : 0u;
    if (parent_len + strlen(audio_member) >= sizeof(audio_path) ||
        parent_len + strlen(track02_member) >= sizeof(track02_path)) return 0;
    if (parent_len) memcpy(audio_path, cue_path, parent_len);
    memcpy(audio_path + parent_len, audio_member, strlen(audio_member) + 1u);
    if (parent_len) memcpy(track02_path, cue_path, parent_len);
    memcpy(track02_path + parent_len, track02_member, strlen(track02_member) + 1u);

    if (theron_v1_track01_cdda_handoff_from_verified_media(
            cue_path, track02_md5, &handoff) != THERON_TRACK01_CDDA_AVAILABLE ||
        handoff.track02_variant != theron_v1_track02_variant_for_md5(track02_md5) ||
        handoff.track_number != 1u || !handoff.original_cdda ||
        !handoff.playback_handoff_ready || handoff.audio_is_vorbis ||
        handoff.audio_start_byte != 0u || handoff.audio_sector_count == 0u ||
        strcmp(handoff.cue_path, cue_path) != 0 ||
        strcmp(handoff.audio_path, audio_path) != 0 ||
        strcmp(handoff.track02_path, track02_path) != 0 ||
        handoff.audio_file_bytes == 0u ||
        !asset_read_path_alloc(audio_path, &audio_bytes, &audio_size) ||
        !audio_bytes || audio_size != handoff.audio_file_bytes) {
        fprintf(stderr, "authentic %s CUE CDDA failed production handoff/hash admission\n",
                japanese ? "JP" : "US");
        goto cleanup;
    }
    if (!theron_v1_track01_cdda_stream_start_memory(
            &handoff, audio_bytes, audio_size, &memory_stream) ||
        !theron_v1_track01_cdda_stream_pump(&memory_stream) ||
        !memory_stream.output_started || memory_stream.sectors_queued == 0u) {
        fprintf(stderr, "authentic %s in-memory raw CDDA stream failed to queue\n",
                japanese ? "JP" : "US");
        goto cleanup;
    }
    theron_v1_track01_cdda_stream_stop(&memory_stream);
    if (!theron_v1_track01_cdda_lifecycle_update(&handoff, 1, &file_stream) ||
        !file_stream.output_started || file_stream.sectors_queued == 0u) {
        fprintf(stderr, "authentic %s production CDDA stream failed to queue\n",
                japanese ? "JP" : "US");
        goto cleanup;
    }
    printf("PASS: authentic %s production raw CDDA handoff/stream passed (%zu sectors)\n",
           japanese ? "JP" : "US", handoff.audio_sector_count);
    ok = 1;
cleanup:
    theron_v1_track01_cdda_stream_stop(&memory_stream);
    theron_v1_track01_cdda_stream_stop(&file_stream);
    free(audio_bytes);
    return ok;
}
#endif

#if !defined(_WIN32)
#include <unistd.h>
#endif

static int write_file(const char *path, const void *contents, size_t length) {
    FILE *file = fopen(path, "wb");
    if (!file) return 0;
    if (length && fwrite(contents, 1u, length, file) != length) {
        fclose(file);
        return 0;
    }
    fclose(file);
    return 1;
}

static int cue_declares_raw_track02(const char *path) {
    char line[2048];
    FILE *cue = path ? fopen(path, "rb") : NULL;
    int raw = 0;
    if (!cue) return 0;
    while (fgets(line, sizeof(line), cue)) {
        if (strstr(line, "TRACK 02 MODE1/2352")) {
            raw = 1;
            break;
        }
        if (strstr(line, "TRACK 02 MODE1/2048")) break;
    }
    fclose(cue);
    return raw;
}

int main(int argc, char **argv) {
#if defined(_WIN32)
    (void)argc;
    (void)argv;
    printf("test_theron_v1_track01_cdda_handoff: SKIP (fixture path)\n");
    return 0;
#else
    char directory[] = "firestaff_theron_track01_XXXXXX";
    char cue[512];
    char audio[512];
    char data[512];
    unsigned char sectors[THERON_TRACK01_CDDA_SECTOR_BYTES * 3u] = {0};
    Theron_Track01CddaHandoff handoff;
    Theron_Track01CddaStream stream = {0};
    int failed = 0;

    if (argc == 4 && strcmp(argv[1], "--authentic-only") == 0) {
        if (!test_authentic_cue_file(argv[2], 0) ||
            !test_authentic_cue_file(argv[3], 1)) {
            return 1;
        }
        printf("test_theron_v1_track01_cdda_handoff: PASS (authentic US/JP production paths only)\n");
        return 0;
    }
    if (argc != 1) {
        fprintf(stderr, "usage: %s [--authentic-only <us-cue> <jp-cue>]\n", argv[0]);
        return 2;
    }
    if (!mkdtemp(directory)) return 1;
    snprintf(cue, sizeof(cue), "%s/original.cue", directory);
    snprintf(audio, sizeof(audio), "%s/track01.bin", directory);
    snprintf(data, sizeof(data), "%s/track02.bin", directory);
    sectors[0] = 0x34u;
    sectors[THERON_TRACK01_CDDA_SECTOR_BYTES] = 0x56u;
    sectors[THERON_TRACK01_CDDA_SECTOR_BYTES * 2u] = 0x78u;
    failed |= !write_file(audio, sectors, sizeof(sectors));
    failed |= !write_file(data, "fixture verified data bytes", strlen("fixture verified data bytes"));
    failed |= !write_file(cue,
        "FILE \"track01.bin\" BINARY\n"
        "  TRACK 01 AUDIO\n"
        "    INDEX 01 00:00:01\n"
        "FILE \"track02.bin\" BINARY\n"
        "  TRACK 02 MODE1/2352\n"
        "    INDEX 01 00:00:00\n",
        strlen("FILE \"track01.bin\" BINARY\n"
               "  TRACK 01 AUDIO\n"
               "    INDEX 01 00:00:01\n"
               "FILE \"track02.bin\" BINARY\n"
               "  TRACK 02 MODE1/2352\n"
               "    INDEX 01 00:00:00\n"));
    if (!failed && theron_v1_track01_cdda_handoff_from_verified_media(
            cue, THERON_TRACK02_MD5_US_BIN, &handoff) != THERON_TRACK01_CDDA_AVAILABLE) {
        failed = 1;
    }
    if (!failed && (!handoff.playback_handoff_ready || !handoff.original_cdda ||
                    handoff.index_lba != 1u || handoff.audio_sector_count != 2u ||
                    handoff.audio_start_byte != THERON_TRACK01_CDDA_SECTOR_BYTES ||
                    strcmp(handoff.audio_path, audio) != 0 ||
                    strcmp(handoff.track02_path, data) != 0)) {
        failed = 1;
    }
    /* The two-sector fixture is shorter than the bounded queue.  Filling the
     * queue must wrap only to its CUE-derived Track 01 start, never beyond it.
     * The queue bound is THERON_TRACK01_CDDA_MAX_QUEUED_SECTORS (16 since
     * 2026-07-14): 2 initial sectors + 7 wrap loops of 2 = 16 queued. */
    if (!failed && (!theron_v1_track01_cdda_lifecycle_update(&handoff, 1, &stream) ||
                    stream.sectors_read != 2u ||
                    stream.sectors_queued != THERON_TRACK01_CDDA_MAX_QUEUED_SECTORS ||
                    stream.loop_count != (THERON_TRACK01_CDDA_MAX_QUEUED_SECTORS - 2u) / 2u)) {
        failed = 1;
    }
    /* A failed pump must release the old stream and permit a fresh start on
     * the following update. Invalidate the stream receipt to force failure. */
    if (!failed) {
        stream.audio_sector_count = 0u;
        if (theron_v1_track01_cdda_lifecycle_update(&handoff, 1, &stream) ||
            stream.output_started || stream.audio_file || stream.sdl_stream ||
            !theron_v1_track01_cdda_lifecycle_update(&handoff, 1, &stream) ||
            !stream.output_started || !stream.sectors_queued) {
            failed = 1;
        }
    }
    if (!failed && (!stream.output_started ||
                    !theron_v1_track01_cdda_lifecycle_update(&handoff, 0, &stream) ||
                    stream.output_started || stream.audio_file || stream.sdl_stream)) {
        failed = 1;
    }
    if (!failed && !write_file(audio, sectors, THERON_TRACK01_CDDA_SECTOR_BYTES - 1u)) {
        failed = 1;
    }
    if (!failed && theron_v1_track01_cdda_handoff_from_verified_media(
            cue, THERON_TRACK02_MD5_US_BIN, &handoff) != THERON_TRACK01_CDDA_UNAVAILABLE) {
        failed = 1;
    }
    if (!failed && theron_v1_track01_cdda_handoff_from_verified_media(
            data, THERON_TRACK02_MD5_US_BIN, &handoff) != THERON_TRACK01_CDDA_UNAVAILABLE) {
        failed = 1;
    }
    if (!failed && theron_v1_track01_cdda_handoff_from_verified_media(
            cue, "00000000000000000000000000000000", &handoff) != THERON_TRACK01_CDDA_UNVERIFIED) {
        failed = 1;
    }
    if (!failed && (theron_v1_track01_cdda_lifecycle_update(&handoff, 1, &stream) ||
                    stream.output_started || stream.audio_file || stream.sdl_stream)) {
        failed = 1;
    }
    {
        const char *real_cue = getenv("FIRESTAFF_THERON_CUE");
        int real_is_jp = real_cue &&
            (strstr(real_cue, "TQJP") != NULL ||
             strstr(real_cue, "Japan") != NULL);
        int real_raw_track = cue_declares_raw_track02(real_cue);
        const char *real_md5 = real_raw_track
            ? (real_is_jp ? THERON_TRACK02_MD5_JP_BIN
                          : THERON_TRACK02_MD5_US_BIN)
            : (real_is_jp ? THERON_TRACK02_MD5_JP_REV1_ISO
                          : THERON_TRACK02_MD5_US_ISO);
        const char *real_track02_marker = real_raw_track ? ".bin"
            : (real_is_jp ? "TQJP02" : "TQUS02");
        size_t real_pcm_offset = 0u;
        size_t real_pcm_bytes = 0u;
        if (real_cue && real_cue[0] &&
            (theron_v1_track01_cdda_handoff_from_verified_media(
                 real_cue, real_md5, &handoff) !=
                 THERON_TRACK01_CDDA_AVAILABLE ||
             !handoff.playback_handoff_ready || !handoff.original_cdda ||
             (real_raw_track
                 ? (handoff.audio_is_vorbis ||
                    handoff.audio_sector_count == 0u ||
                    strstr(handoff.audio_path, ".bin") == NULL)
                 : (strstr(handoff.audio_path, ".wav")
                     ? (handoff.audio_is_vorbis ||
                        !theron_v1_track02_pcm_wave_data_span(
                            handoff.audio_path, &real_pcm_offset, &real_pcm_bytes) ||
                        handoff.audio_start_byte != real_pcm_offset ||
                        handoff.audio_data_bytes != real_pcm_bytes ||
                        handoff.audio_start_byte == 0u ||
                        handoff.audio_sector_count == 0u ||
                        handoff.audio_start_byte > handoff.audio_file_bytes ||
                        real_pcm_bytes > handoff.audio_file_bytes - handoff.audio_start_byte ||
                        handoff.audio_sector_count !=
                            real_pcm_bytes / THERON_TRACK01_CDDA_SECTOR_BYTES +
                            (real_pcm_bytes % THERON_TRACK01_CDDA_SECTOR_BYTES != 0u))
                     : (!handoff.audio_is_vorbis ||
                        strstr(handoff.audio_path, ".ogg") == NULL))) ||
             strstr(handoff.track02_path, real_track02_marker) == NULL)) {
            fprintf(stderr, "real Track 01 CDDA handoff rejected: %s\n",
                    handoff.unavailable_reason);
            fprintf(stderr, "status=%d ready=%d cdda=%d vorbis=%d audio=%s track02=%s\n",
                    handoff.status, handoff.playback_handoff_ready,
                    handoff.original_cdda, handoff.audio_is_vorbis,
                    handoff.audio_path, handoff.track02_path);
            failed = 1;
        } else if (real_cue && real_cue[0]) {
            unsigned int track;
            for (track = 3u; track <= 18u && !failed; ++track) {
                Theron_Track01CddaHandoff selected;
                Theron_CddaStream selected_stream = {0};
                if (theron_v1_cdda_handoff_from_verified_media(
                        real_cue, real_md5, track, &selected) !=
                        THERON_TRACK01_CDDA_AVAILABLE ||
                    selected.track_number != track ||
                    !selected.original_cdda ||
                    !selected.playback_handoff_ready ||
                    !selected.audio_path[0] ||
                    !selected.audio_file_bytes) {
                    fprintf(stderr,
                            "real Theron CDDA track %u handoff rejected: %s\n",
                            track, selected.unavailable_reason);
                    failed = 1;
                    continue;
                }
                if (!theron_v1_cdda_stream_start(
                        &selected, &selected_stream) ||
                    !theron_v1_cdda_stream_pump(&selected_stream) ||
                    !selected_stream.output_started ||
                    selected_stream.sectors_queued == 0u) {
                    fprintf(stderr,
                            "real Theron CDDA track %u did not decode and queue\n",
                            track);
                    failed = 1;
                }
                theron_v1_cdda_stream_stop(&selected_stream);
            }
            Theron_Track01CddaStream real_stream = {0};
            if (!theron_v1_track01_cdda_lifecycle_update(
                    &handoff, 1, &real_stream) ||
                !real_stream.output_started || real_stream.sectors_queued == 0u) {
                fprintf(stderr, "real Track 01 CDDA stream did not start\n");
                failed = 1;
            }
            theron_v1_track01_cdda_stream_stop(&real_stream);
            if (!failed && handoff.audio_is_vorbis) {
                FILE *audio_file = fopen(handoff.audio_path, "rb");
                uint8_t *audio_bytes = NULL;
                Theron_Track01CddaStream memory_stream = {0};
                if (!audio_file || handoff.audio_file_bytes == 0u ||
                    fseek(audio_file, 0L, SEEK_END) != 0 ||
                    ftell(audio_file) < 0L ||
                    (size_t)ftell(audio_file) != handoff.audio_file_bytes ||
                    fseek(audio_file, 0L, SEEK_SET) != 0 ||
                    !(audio_bytes = (uint8_t *)malloc(handoff.audio_file_bytes)) ||
                    fread(audio_bytes, 1u, handoff.audio_file_bytes, audio_file) !=
                        handoff.audio_file_bytes) {
                    fprintf(stderr, "could not load authentic OGG into test memory\n");
                    failed = 1;
                } else if (!theron_v1_track01_cdda_stream_start_memory(
                               &handoff, audio_bytes,
                               handoff.audio_file_bytes, &memory_stream) ||
                           !theron_v1_track01_cdda_stream_pump(&memory_stream) ||
                           memory_stream.sectors_queued == 0u) {
                    fprintf(stderr, "authentic in-memory OGG stream did not start\n");
                    failed = 1;
                }
                theron_v1_track01_cdda_stream_stop(&memory_stream);
                free(audio_bytes);
                if (audio_file) fclose(audio_file);
            }
        }
    }
    remove(cue);
    remove(audio);
    remove(data);
    rmdir(directory);
    printf("test_theron_v1_track01_cdda_handoff: %s\n", failed ? "FAIL" : "PASS");
    return failed;
#endif
}
