#include "firestaff_theron_media_classify.h"
#include "firestaff_zip_extract.h"
#include "fs_portable_compat.h"
#include "asset_find_by_hash.h"
#include "theron_v1_track02.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#if defined(_WIN32)
#include <io.h>
#else
#include <dirent.h>
#endif

#define THERON_PVD_2048_OFFSET (16UL * 2048UL)
#define THERON_PVD_2352_OFFSET (16UL * 2352UL + 16UL)
#define THERON_CUE_MAX_BYTES (1024UL * 1024UL)
#define THERON_SCAN_MAX_DEPTH 3
#define THERON_SCAN_MAX_FILES 160
#define THERON_RAW_SECTOR_BYTES 2352UL

static int th_char_lower(int c) {
    return (c >= 'A' && c <= 'Z') ? (c - 'A' + 'a') : c;
}

static int th_ieq(const char* a, const char* b) {
    if (!a || !b) {
        return 0;
    }
    while (*a && *b) {
        if (th_char_lower((unsigned char)*a) !=
            th_char_lower((unsigned char)*b)) {
            return 0;
        }
        ++a;
        ++b;
    }
    return *a == '\0' && *b == '\0';
}

static int th_starts_with_i(const char* s, const char* prefix) {
    if (!s || !prefix) {
        return 0;
    }
    while (*prefix) {
        if (th_char_lower((unsigned char)*s) !=
            th_char_lower((unsigned char)*prefix)) {
            return 0;
        }
        ++s;
        ++prefix;
    }
    return 1;
}

static const char* th_ltrim(const char* s) {
    while (s && (*s == ' ' || *s == '\t')) {
        ++s;
    }
    return s ? s : "";
}

static void th_rtrim(char* line, size_t* line_len) {
    size_t n;
    if (!line || !line_len) {
        return;
    }
    n = *line_len;
    while (n > 0U &&
           (line[n - 1U] == '\n' ||
            line[n - 1U] == '\r' ||
            line[n - 1U] == ' ' ||
            line[n - 1U] == '\t')) {
        line[--n] = '\0';
    }
    *line_len = n;
}

static const char* th_basename(const char* path) {
    const char* base = path ? path : "";
    const char* p;
    for (p = base; *p; ++p) {
        if (*p == '/' || *p == '\\') {
            base = p + 1;
        }
    }
    return base;
}

static const char* th_extension(const char* path) {
    const char* base = th_basename(path);
    const char* dot = strrchr(base, '.');
    return dot ? dot : "";
}

static int th_has_ext(const char* path, const char* ext) {
    return th_ieq(th_extension(path), ext);
}

static void th_copy(char* out, size_t out_size, const char* text) {
    if (!out || out_size == 0U) {
        return;
    }
    snprintf(out, out_size, "%s", text ? text : "");
}

static int th_parse_cue_file_line(const char* src, char* out, size_t out_size,
                                  int* out_binary) {
    const char* p;
    const char* end;
    const char* type;
    size_t n;
    if (!src || !out || out_size == 0U || !out_binary ||
        !th_starts_with_i(src, "FILE ")) {
        return 0;
    }
    *out_binary = 0;
    p = th_ltrim(src + 5);
    if (*p == '"') {
        ++p;
        end = strchr(p, '"');
        if (!end || end == p) return 0;
        type = th_ltrim(end + 1);
    } else {
        end = p;
        while (*end && *end != ' ' && *end != '\t' &&
               *end != '\r' && *end != '\n') {
            ++end;
        }
        if (end == p) return 0;
        type = th_ltrim(end);
    }
    if (*type == '\0') {
        return 0;
    }
    n = (size_t)(end - p);
    if (n >= out_size) return 0;
    memcpy(out, p, n);
    out[n] = '\0';
    *out_binary = th_starts_with_i(type, "BINARY") &&
        (type[6] == '\0' || type[6] == ' ' || type[6] == '\t');
    return 1;
}

static int th_parse_uint(const char** p) {
    int value = 0;
    const char* s;
    if (!p || !*p || **p < '0' || **p > '9') {
        return -1;
    }
    s = *p;
    while (*s >= '0' && *s <= '9') {
        value = value * 10 + (*s - '0');
        ++s;
    }
    *p = s;
    return value;
}

static int th_parse_msf_lba(const char* text, size_t* out_lba) {
    const char* p = text;
    int minute;
    int second;
    int frame;
    if (!text || !out_lba) return 0;
    minute = th_parse_uint(&p);
    if (minute < 0 || *p++ != ':') return 0;
    second = th_parse_uint(&p);
    if (second < 0 || second >= 60 || *p++ != ':') return 0;
    frame = th_parse_uint(&p);
    if (frame < 0 || frame >= 75) return 0;
    *out_lba = (size_t)minute * 60U * 75U + (size_t)second * 75U +
               (size_t)frame;
    return 1;
}

static int th_file_has_iso9660_pvd_at(const char* path, unsigned long offset) {
    unsigned char sig[6];
    FILE* fp;
    if (!path || path[0] == '\0') {
        return 0;
    }
    fp = fopen(path, "rb");
    if (!fp) {
        return 0;
    }
    if (fseek(fp, (long)offset, SEEK_SET) != 0) {
        fclose(fp);
        return 0;
    }
    if (fread(sig, 1U, sizeof(sig), fp) != sizeof(sig)) {
        fclose(fp);
        return 0;
    }
    fclose(fp);
    return sig[0] == 0x01 && memcmp(sig + 1U, "CD001", 5U) == 0;
}

static int th_file_has_iso9660_pvd(const char* path) {
    return th_file_has_iso9660_pvd_at(path, THERON_PVD_2048_OFFSET) ||
           th_file_has_iso9660_pvd_at(path, THERON_PVD_2352_OFFSET);
}

void FirestaffTheronMedia_Init(FirestaffTheronMediaStatus* status) {
    if (!status) {
        return;
    }
    memset(status, 0, sizeof(*status));
    status->layout = FIRESTAFF_THERON_MEDIA_LAYOUT_UNKNOWN;
    status->data_track_number = 0;
}

static void th_finalize(FirestaffTheronMediaStatus* status) {
    if (!status) {
        return;
    }
    status->launch_candidate = status->has_cue
        ? status->has_valid_track02_mode1 : status->has_track02_data;
    if (status->has_cue) {
        if (status->iso_file_count > 0 &&
            (status->ogg_file_count > 0 || status->wav_file_count > 0)) {
            status->layout = FIRESTAFF_THERON_MEDIA_LAYOUT_ISO_OGG_CUE;
        } else if (status->bin_file_count > 0) {
            status->layout = FIRESTAFF_THERON_MEDIA_LAYOUT_BIN_CUE;
        } else if (status->iso_file_count > 0) {
            status->layout = FIRESTAFF_THERON_MEDIA_LAYOUT_ISO;
        } else if (status->ogg_file_count > 0) {
            status->layout = FIRESTAFF_THERON_MEDIA_LAYOUT_OGG_ONLY;
            status->launch_candidate = 0;
        }
    } else if (status->layout == FIRESTAFF_THERON_MEDIA_LAYOUT_UNKNOWN) {
        if (status->iso_file_count > 0) {
            status->layout = FIRESTAFF_THERON_MEDIA_LAYOUT_ISO;
        } else if (status->bin_file_count > 0) {
            status->layout = FIRESTAFF_THERON_MEDIA_LAYOUT_RAW_BIN;
        } else if (status->ogg_file_count > 0) {
            status->layout = FIRESTAFF_THERON_MEDIA_LAYOUT_OGG_ONLY;
        }
    }
}

int FirestaffTheronMedia_ParseCue(const char* cue_text,
                                  size_t cue_len,
                                  FirestaffTheronMediaStatus* status) {
    char line[1024];
    char current_file[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
    int current_file_binary = 0;
    int current_track = 0;
    int saw_track = 0;
    int track01_audio_count = 0;
    int track01_index_count = 0;
    int track02_mode1_count = 0;
    int track02_mode1_sector_bytes = 0;
    int track02_index_count = 0;
    size_t pos = 0U;

    if (!cue_text || !status) {
        return -1;
    }
    FirestaffTheronMedia_Init(status);
    status->has_cue = 1;
    current_file[0] = '\0';

    while (pos < cue_len) {
        size_t i = 0U;
        size_t line_len;
        const char* p;
        while (pos < cue_len && cue_text[pos] != '\n' && i + 1U < sizeof(line)) {
            line[i++] = cue_text[pos++];
        }
        if (pos < cue_len && cue_text[pos] == '\n') {
            ++pos;
        }
        line[i] = '\0';
        line_len = i;
        th_rtrim(line, &line_len);
        p = th_ltrim(line);
        if (*p == '\0' || *p == ';' || *p == '#') {
            continue;
        }
        if (th_starts_with_i(p, "REM ") ||
            th_starts_with_i(p, "TITLE ") ||
            th_starts_with_i(p, "PERFORMER ") ||
            th_starts_with_i(p, "CATALOG ") ||
            th_starts_with_i(p, "FLAGS ") ||
            th_starts_with_i(p, "ISRC ")) {
            continue;
        }
        if (th_starts_with_i(p, "FILE ")) {
            if (!th_parse_cue_file_line(p, current_file, sizeof(current_file),
                                        &current_file_binary)) {
                return -1;
            }
            if (status->candidate_path[0] == '\0') {
                th_copy(status->candidate_path,
                        sizeof(status->candidate_path),
                        current_file);
            }
            if (th_has_ext(current_file, ".bin")) {
                ++status->bin_file_count;
            } else if (th_has_ext(current_file, ".iso")) {
                ++status->iso_file_count;
            } else if (th_has_ext(current_file, ".ogg")) {
                ++status->ogg_file_count;
            } else if (th_has_ext(current_file, ".wav")) {
                ++status->wav_file_count;
            }
            continue;
        }
        if (th_starts_with_i(p, "TRACK ")) {
            const char* q = th_ltrim(p + 6);
            int track = th_parse_uint(&q);
            if (track < 1 || track > 99 || current_file[0] == '\0') {
                return -1;
            }
            current_track = track;
            saw_track = 1;
            q = th_ltrim(q);
            if (th_starts_with_i(q, "AUDIO")) {
                ++status->audio_track_count;
                if (track == 1) {
                    ++track01_audio_count;
                    th_copy(status->track01_path,
                            sizeof(status->track01_path),
                            current_file);
                }
            } else if (th_starts_with_i(q, "MODE1/") ||
                       th_starts_with_i(q, "MODE2/")) {
                if (track == 2) {
                    if (!current_file_binary) {
                        return -1;
                    }
                    status->has_track02_data = 1;
                    status->data_track_number = track;
                    th_copy(status->candidate_path,
                            sizeof(status->candidate_path),
                            current_file);
                    th_copy(status->track02_path,
                            sizeof(status->track02_path),
                            current_file);
                    if (th_starts_with_i(q, "MODE1/2352")) {
                        ++track02_mode1_count;
                        track02_mode1_sector_bytes = 2352;
                    } else if (th_starts_with_i(q, "MODE1/2048")) {
                        ++track02_mode1_count;
                        track02_mode1_sector_bytes = 2048;
                    }
                }
            }
            if (track == 3) {
                th_copy(status->track03_path, sizeof(status->track03_path),
                        current_file);
            }
            continue;
        }
        if (th_starts_with_i(p, "INDEX ") ||
            th_starts_with_i(p, "PREGAP ") ||
            th_starts_with_i(p, "POSTGAP ")) {
            if (!saw_track || current_track <= 0) {
                return -1;
            }
            /* df88dbda4 accidentally dropped this counting, leaving
             * has_track01_audio/has_valid_track02_mode1/
             * paired_track01_track02 permanently 0. */
            if (th_starts_with_i(p, "INDEX 01")) {
                const char* index_time = th_ltrim(p + 8);
                if (current_track == 1) {
                    ++track01_index_count;
                } else if (current_track == 2) {
                    ++track02_index_count;
                    if (!th_parse_msf_lba(index_time,
                                          &status->track02_index_lba)) {
                        return -1;
                    }
                    status->has_track02_index_lba = 1;
                } else if (current_track == 3) {
                    if (!th_parse_msf_lba(index_time,
                                          &status->track03_index_lba)) {
                        return -1;
                    }
                    status->has_track03_index_lba = 1;
                }
            }
            continue;
        }
    }
    if (!saw_track) {
        FirestaffTheronMedia_Init(status);
        return -1;
    }
    status->has_track01_audio = track01_audio_count == 1 &&
        track01_index_count == 1;
    status->track02_mode1_sector_bytes =
        track02_mode1_count == 1 ? track02_mode1_sector_bytes : 0;
    status->has_valid_track02_mode1 =
        track02_mode1_count == 1 && track02_index_count == 1;
    status->paired_track01_track02 = status->has_track01_audio &&
        track02_mode1_count == 1 && track02_index_count == 1;
    th_finalize(status);
    return 0;
}

static int th_read_file_to_buffer(const char* path, char** out, size_t* out_len) {
    FILE* fp;
    long size;
    char* data;
    size_t got;
    if (!path || !out || !out_len) {
        return 0;
    }
    *out = NULL;
    *out_len = 0U;
    fp = fopen(path, "rb");
    if (!fp) {
        return 0;
    }
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return 0;
    }
    size = ftell(fp);
    if (size < 0 || (unsigned long)size > THERON_CUE_MAX_BYTES) {
        fclose(fp);
        return 0;
    }
    if (fseek(fp, 0, SEEK_SET) != 0) {
        fclose(fp);
        return 0;
    }
    data = (char*)malloc((size_t)size + 1U);
    if (!data) {
        fclose(fp);
        return 0;
    }
    got = fread(data, 1U, (size_t)size, fp);
    fclose(fp);
    if (got != (size_t)size) {
        free(data);
        return 0;
    }
    data[size] = '\0';
    *out = data;
    *out_len = (size_t)size;
    return 1;
}

static int th_path_is_readable(const char* path) {
    FILE* fp;
    if (!path || path[0] == '\0') {
        return 0;
    }
    fp = fopen(path, "rb");
    if (!fp) {
        return 0;
    }
    fclose(fp);
    return 1;
}

static int th_resolve_cue_member_path(
    const char* cue_path,
    char path[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY]) {
    char parent[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
    char resolved[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
    if (!cue_path || !path || path[0] == '\0') {
        return 0;
    }
    if (!FSP_ParentDir(parent, sizeof(parent), cue_path)) {
        return 0;
    }
    if (!FSP_JoinPath(resolved, sizeof(resolved), parent, path)) {
        return 0;
    }
    th_copy(path, FIRESTAFF_THERON_MEDIA_PATH_CAPACITY, resolved);
    return 1;
}

static int th_resolve_track02_member_path(
    const char* cue_path,
    char path[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY]) {
    if (!cue_path || !path || path[0] == '\0') return 0;
    if (!th_resolve_cue_member_path(cue_path, path)) return 0;
    return th_path_is_readable(path);
}

static int th_resolve_cue_candidate_path(const char* cue_path,
                                         FirestaffTheronMediaStatus* status) {
    char track03[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
    struct stat st;
    if (!cue_path || !status || status->track02_path[0] == '\0') {
        return 0;
    }
    if (!th_resolve_track02_member_path(cue_path, status->track02_path)) {
        return 0;
    }
    /* A conventional single-BIN CUE names the same file for every track.
     * Expose exactly Track 02 as a virtual slice.  Otherwise the whole CD
     * image would be hashed as if it were the data track.  Split-track CUEs
     * retain their standalone Track 02 file: its pregap is source data. */
    if (status->track02_mode1_sector_bytes == 2352 &&
        status->has_track02_index_lba && status->has_track03_index_lba &&
        status->track03_index_lba > status->track02_index_lba &&
        status->track03_path[0]) {
        th_copy(track03, sizeof(track03), status->track03_path);
        if (th_resolve_cue_member_path(cue_path, track03) &&
            strcmp(track03, status->track02_path) == 0 &&
            stat(status->track02_path, &st) == 0) {
            size_t offset = status->track02_index_lba * 2352U;
            size_t bytes = (status->track03_index_lba -
                            status->track02_index_lba) * 2352U;
            if (offset <= (size_t)st.st_size &&
                bytes <= (size_t)st.st_size - offset) {
                (void)snprintf(status->track02_path,
                               sizeof(status->track02_path),
                               "%s::slice@%zu:%zu", track03, offset, bytes);
            }
        }
    }
    th_copy(status->candidate_path, sizeof(status->candidate_path),
            status->track02_path);
    if (status->track01_path[0] != '\0') {
        (void)th_resolve_cue_member_path(cue_path, status->track01_path);
    }
    th_copy(status->cue_path, sizeof(status->cue_path), cue_path);
    if (status->layout == FIRESTAFF_THERON_MEDIA_LAYOUT_ISO ||
        status->layout == FIRESTAFF_THERON_MEDIA_LAYOUT_ISO_OGG_CUE) {
        status->has_iso9660_pvd = th_file_has_iso9660_pvd(status->candidate_path);
    }
    if (!th_path_is_readable(status->track01_path)) {
        status->paired_track01_track02 = 0;
    }
    return 1;
}

static int th_classify_path_for_track02(const char *path,
                                        const char *verified_track02_md5,
                                        FirestaffTheronMediaStatus *status) {
    if (!path || !status) {
        return -1;
    }
    FirestaffTheronMedia_Init(status);
    if (th_has_ext(path, ".rar")) {
        static const struct {
            const char *cue_member;
            const char *track02_member;
            const char *track19_member;
            const char *track02_tail_member;
            const char *track02_md5;
        } editions[] = {
            {"TQUS.cue", "TQUS02.iso", "TQUS19.iso", "TQUS02End.iso",
             THERON_TRACK02_MD5_US_ISO},
            {"TQJP.cue", "TQJP02.iso", "TQJP19.iso", "TQJP02End.iso",
             THERON_TRACK02_MD5_JP_ISO}
        };
        size_t edition_index;

        /* The combined preservation RAR stores each regional Track 02 as
         * two ISO extents. Admit only the CUE whose exact composition hashes
         * to a known Track 02 identity; do not pick a region by archive order. */
        for (edition_index = 0U;
             edition_index < sizeof(editions) / sizeof(editions[0]);
             ++edition_index) {
            char cue_path[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
            char virtual_track02[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
            uint8_t *cue_bytes = NULL;
            size_t cue_size = 0U;
            FirestaffTheronMediaStatus parsed_media;
            int parsed;

            if (verified_track02_md5 &&
                strcmp(verified_track02_md5,
                       editions[edition_index].track02_md5) != 0) {
                continue;
            }

            if (snprintf(cue_path, sizeof(cue_path), "%s::%s", path,
                         editions[edition_index].cue_member) >=
                    (int)sizeof(cue_path) ||
                !asset_read_path_alloc(cue_path, &cue_bytes, &cue_size) ||
                !cue_bytes || cue_size == 0U ||
                cue_size > THERON_CUE_MAX_BYTES) {
                free(cue_bytes);
                continue;
            }
            parsed = FirestaffTheronMedia_ParseCue((const char *)cue_bytes,
                                                    cue_size, &parsed_media);
            free(cue_bytes);
            if (parsed != 0 || !parsed_media.has_valid_track02_mode1 ||
                parsed_media.track02_mode1_sector_bytes != 2048 ||
                !th_ieq(parsed_media.track02_path,
                        editions[edition_index].track02_member) ||
                snprintf(virtual_track02, sizeof(virtual_track02),
                         "%s::@concat(%s,%s)", path,
                         editions[edition_index].track19_member,
                         editions[edition_index].track02_tail_member) >=
                    (int)sizeof(virtual_track02) ||
                !asset_file_matches_md5(virtual_track02,
                                        editions[edition_index].track02_md5)) {
                continue;
            }
            *status = parsed_media;
            status->layout = FIRESTAFF_THERON_MEDIA_LAYOUT_ISO;
            status->has_cue = 1;
            status->has_track02_data = 1;
            status->data_track_number = 2;
            status->track02_mode1_sector_bytes = 2048;
            status->has_valid_track02_mode1 = 1;
            status->iso_file_count = 1;
            status->launch_candidate = 1;
            status->has_iso9660_pvd = 0;
            th_copy(status->cue_path, sizeof(status->cue_path), cue_path);
            th_copy(status->track02_path, sizeof(status->track02_path),
                    virtual_track02);
            th_copy(status->candidate_path, sizeof(status->candidate_path),
                    virtual_track02);
            return 0;
        }
        FirestaffTheronMedia_Init(status);
        return -1;
    }
    if (th_has_ext(path, ".zip")) {
        return FirestaffTheronMedia_ClassifyZip(path, status);
    }
    if (th_has_ext(path, ".cue")) {
        char* cue = NULL;
        size_t cue_len = 0U;
        int rc;
        if (!th_read_file_to_buffer(path, &cue, &cue_len)) {
            return -1;
        }
        rc = FirestaffTheronMedia_ParseCue(cue, cue_len, status);
        free(cue);
        if (rc != 0) {
            return -1;
        }
        (void)th_resolve_cue_candidate_path(path, status);
        return 0;
    }
    if (th_has_ext(path, ".iso")) {
        status->layout = FIRESTAFF_THERON_MEDIA_LAYOUT_ISO;
        status->iso_file_count = 1;
        status->has_track02_data = 1;
        status->data_track_number = 2;
        status->launch_candidate = 1;
        status->has_iso9660_pvd = th_file_has_iso9660_pvd(path);
        th_copy(status->candidate_path, sizeof(status->candidate_path), path);
        return 0;
    }
    if (th_has_ext(path, ".bin")) {
        status->layout = FIRESTAFF_THERON_MEDIA_LAYOUT_RAW_BIN;
        status->bin_file_count = 1;
        status->has_track02_data = 1;
        status->data_track_number = 2;
        status->launch_candidate = 1;
        status->has_iso9660_pvd = th_file_has_iso9660_pvd(path);
        th_copy(status->candidate_path, sizeof(status->candidate_path), path);
        return 0;
    }
    if (th_has_ext(path, ".ogg")) {
        status->layout = FIRESTAFF_THERON_MEDIA_LAYOUT_OGG_ONLY;
        status->ogg_file_count = 1;
        status->audio_track_count = 1;
        th_copy(status->candidate_path, sizeof(status->candidate_path), path);
        return 0;
    }
    return -1;
}

int FirestaffTheronMedia_ClassifyPath(const char *path,
                                      FirestaffTheronMediaStatus *status) {
    return th_classify_path_for_track02(path, NULL, status);
}

int FirestaffTheronMedia_ClassifyPathForTrack02(
    const char *path,
    const char *verified_track02_md5,
    FirestaffTheronMediaStatus *status) {
    if (!verified_track02_md5 ||
        (strcmp(verified_track02_md5, THERON_TRACK02_MD5_US_ISO) != 0 &&
         strcmp(verified_track02_md5, THERON_TRACK02_MD5_JP_ISO) != 0)) {
        if (status) FirestaffTheronMedia_Init(status);
        return -1;
    }
    return th_classify_path_for_track02(path, verified_track02_md5, status);
}

int FirestaffTheronMedia_ClassifyZip(const char* zip_path,
                                     FirestaffTheronMediaStatus* status) {
    uint8_t* cue = NULL;
    uint8_t* member = NULL;
    size_t cue_size = 0U;
    size_t member_size = 0U;
    char track01[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
    char track02[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
    int rc;

    if (!zip_path || !status || !th_has_ext(zip_path, ".zip")) {
        return -1;
    }
    if (firestaff_zip_extract_by_suffix(zip_path, ".cue", &cue, &cue_size) != 0 ||
        !cue || cue_size == 0U) {
        /* CloneCD keeps the TOC in a .ccd sidecar and the physical sectors
         * in one .img member.  It has no CUE to parse, but its Point 02/03
         * entries define the exact Track 02 range. */
        char* line;
        unsigned long track02_lba = 0UL;
        unsigned long track03_lba = 0UL;
        unsigned long point = 0UL;
        unsigned long control = 0UL;
        uint8_t* ccd = NULL;
        uint8_t* image = NULL;
        char* ccd_text = NULL;
        size_t ccd_size = 0U;
        size_t image_size = 0U;
        if (firestaff_zip_extract_by_suffix(zip_path, ".ccd", &ccd, &ccd_size) != 0 ||
            !ccd || ccd_size == 0U || ccd_size > THERON_CUE_MAX_BYTES) {
            free(ccd);
            return -1;
        }
        ccd_text = (char*)malloc(ccd_size + 1U);
        if (!ccd_text) {
            free(ccd);
            return -1;
        }
        memcpy(ccd_text, ccd, ccd_size);
        ccd_text[ccd_size] = '\0';
        line = strtok(ccd_text, "\r\n");
        while (line) {
            unsigned long value;
            if (sscanf(line, "Point=0x%lx", &value) == 1) point = value;
            else if (sscanf(line, "Control=0x%lx", &value) == 1) control = value;
            else if (sscanf(line, "PLBA=%lu", &value) == 1) {
                if (point == 2UL && control == 4UL) track02_lba = value;
                else if (point == 3UL) track03_lba = value;
            }
            line = strtok(NULL, "\r\n");
        }
        free(ccd_text);
        free(ccd);
        /* The original US package has a known, large image. Keep its
         * classification in a bounded anonymous mapping as in native launch. */
        char member_name[512];
        int original = firestaff_zip_resolve_sibling_name(zip_path,
            "Dungeon Master - Theron's Quest (USA).ccd",
            "Dungeon Master - Theron's Quest (USA).img",
            member_name, sizeof member_name);
        int image_rc = original == 1
            ? firestaff_zip_extract_by_name_mapped_exact_size(zip_path,
                "Dungeon Master - Theron's Quest (USA).img", 417971568u,
                &image, &image_size)
            : firestaff_zip_extract_by_suffix(zip_path, ".img", &image, &image_size);
        if (track02_lba == 0UL || track03_lba <= track02_lba ||
            track03_lba - track02_lba > SIZE_MAX / THERON_RAW_SECTOR_BYTES ||
            image_rc != 0 || !image ||
            track02_lba > image_size / THERON_RAW_SECTOR_BYTES ||
            track03_lba - track02_lba >
                image_size / THERON_RAW_SECTOR_BYTES - track02_lba) {
            if (original == 1) firestaff_zip_free_mapped(image, image_size);
            else free(image);
            return -1;
        }
        if (original == 1) firestaff_zip_free_mapped(image, image_size);
        else free(image);
        FirestaffTheronMedia_Init(status);
        status->layout = FIRESTAFF_THERON_MEDIA_LAYOUT_BIN_CUE;
        status->has_cue = 1;
        status->has_track02_data = 1;
        status->data_track_number = 2;
        status->track02_mode1_sector_bytes = (int)THERON_RAW_SECTOR_BYTES;
        status->has_valid_track02_mode1 = 1;
        status->launch_candidate = 1;
        status->audio_track_count = 1;
        status->has_track01_audio = 1;
        status->paired_track01_track02 = 1;
        snprintf(status->cue_path, sizeof(status->cue_path), "%s::@suffix=.ccd", zip_path);
        snprintf(status->track01_path, sizeof(status->track01_path), "%s::@suffix=.img", zip_path);
        snprintf(track02, sizeof(track02), "%s::@suffix=.img::slice@%lu:%lu",
                 zip_path,
                 track02_lba * THERON_RAW_SECTOR_BYTES,
                 (track03_lba - track02_lba) * THERON_RAW_SECTOR_BYTES);
        th_copy(status->track02_path, sizeof(status->track02_path), track02);
        th_copy(status->candidate_path, sizeof(status->candidate_path), track02);
        return 0;
    }
    rc = FirestaffTheronMedia_ParseCue((const char*)cue, cue_size, status);
    free(cue);
    if (rc != 0 || !status->has_valid_track02_mode1 ||
        !status->track02_path[0]) {
        return -1;
    }
    snprintf(track02, sizeof(track02), "%s::%s", zip_path,
             th_basename(status->track02_path));
    if (firestaff_zip_extract_by_name(zip_path, th_basename(status->track02_path),
                                      &member, &member_size) != 0 ||
        !member || member_size == 0U) {
        free(member);
        return -1;
    }
    free(member);
    member = NULL;
    th_copy(status->track02_path, sizeof(status->track02_path), track02);
    th_copy(status->candidate_path, sizeof(status->candidate_path), track02);
    /* The archive itself is the immutable package manifest.  The exact CUE
     * member name is not required after parsing; keep a virtual provenance
     * path while all payload reads target their explicit member. */
    snprintf(status->cue_path, sizeof(status->cue_path), "%s::.cue", zip_path);
    if (status->track01_path[0]) {
        snprintf(track01, sizeof(track01), "%s::%s", zip_path,
                 th_basename(status->track01_path));
        if (firestaff_zip_extract_by_name(zip_path,
                                          th_basename(status->track01_path),
                                          &member, &member_size) == 0 &&
            member && member_size > 0U) {
            th_copy(status->track01_path, sizeof(status->track01_path), track01);
        } else {
            status->paired_track01_track02 = 0;
        }
        free(member);
    }
    return 0;
}

static int th_status_rank(const FirestaffTheronMediaStatus* status) {
    if (!status) {
        return 0;
    }
    if (status->layout == FIRESTAFF_THERON_MEDIA_LAYOUT_BIN_CUE) {
        return 60;
    }
    if (status->layout == FIRESTAFF_THERON_MEDIA_LAYOUT_ISO_OGG_CUE) {
        return 55;
    }
    if (status->layout == FIRESTAFF_THERON_MEDIA_LAYOUT_ISO) {
        return status->has_iso9660_pvd ? 50 : 45;
    }
    if (status->layout == FIRESTAFF_THERON_MEDIA_LAYOUT_RAW_BIN) {
        return 40;
    }
    if (status->layout == FIRESTAFF_THERON_MEDIA_LAYOUT_OGG_ONLY) {
        return 10;
    }
    return 0;
}

static int th_consider_path(const char* path,
                            FirestaffTheronMediaStatus* best,
                            int* best_rank) {
    FirestaffTheronMediaStatus candidate;
    int rank;
    if (!path || !best || !best_rank) {
        return 0;
    }
    if (FirestaffTheronMedia_ClassifyPath(path, &candidate) != 0) {
        return 0;
    }
    rank = th_status_rank(&candidate);
    if (rank > *best_rank) {
        *best = candidate;
        *best_rank = rank;
    }
    return 1;
}

static int th_scan_dir(const char* root,
                       int depth,
                       int* visited,
                       FirestaffTheronMediaStatus* best,
                       int* best_rank) {
#if defined(_WIN32)
    char pattern[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
    intptr_t handle;
    struct _finddata_t ent;
#else
    DIR* dir;
    struct dirent* ent;
#endif
    if (!root || !visited || !best || !best_rank ||
        depth > THERON_SCAN_MAX_DEPTH || *visited >= THERON_SCAN_MAX_FILES) {
        return 0;
    }
#if defined(_WIN32)
    if (!FSP_JoinPath(pattern, sizeof(pattern), root, "*")) {
        return 0;
    }
    handle = _findfirst(pattern, &ent);
    if (handle == -1) {
        return 0;
    }
    do {
        char child[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
        const char* name = ent.name;
        if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) {
            continue;
        }
        if (!FSP_JoinPath(child, sizeof(child), root, name)) {
            continue;
        }
        if (ent.attrib & _A_SUBDIR) {
            th_scan_dir(child, depth + 1, visited, best, best_rank);
        } else {
            ++(*visited);
            (void)th_consider_path(child, best, best_rank);
        }
    } while (*visited < THERON_SCAN_MAX_FILES && _findnext(handle, &ent) == 0);
    _findclose(handle);
#else
    dir = opendir(root);
    if (!dir) {
        return 0;
    }
    while (*visited < THERON_SCAN_MAX_FILES && (ent = readdir(dir)) != NULL) {
        char child[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
        const char* name = ent->d_name;
        if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) {
            continue;
        }
        if (!FSP_JoinPath(child, sizeof(child), root, name)) {
            continue;
        }
        if (FSP_DirExists(child)) {
            th_scan_dir(child, depth + 1, visited, best, best_rank);
        } else {
            ++(*visited);
            (void)th_consider_path(child, best, best_rank);
        }
    }
    closedir(dir);
#endif
    return *best_rank > 0 ? 1 : 0;
}

/* df88dbda4 clobbered the 76b9b2858 cue-pair provenance scan; restored
 * here so the launcher can pair a hash-verified Track 02 payload with the
 * strict CUE that declares it. */
static int th_find_cue_pair_dir(const char* root,
                                int depth,
                                int* visited,
                                const char* verified_track02_path,
                                FirestaffTheronMediaStatus* status) {
#if defined(_WIN32)
    char pattern[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
    intptr_t handle;
    struct _finddata_t ent;
#else
    DIR* dir;
    struct dirent* ent;
#endif
    if (!root || !visited || !verified_track02_path || !status ||
        depth > THERON_SCAN_MAX_DEPTH || *visited >= THERON_SCAN_MAX_FILES) {
        return 0;
    }
#if defined(_WIN32)
    if (!FSP_JoinPath(pattern, sizeof(pattern), root, "*")) return 0;
    handle = _findfirst(pattern, &ent);
    if (handle == -1) return 0;
    do {
        char child[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
        if (strcmp(ent.name, ".") == 0 || strcmp(ent.name, "..") == 0 ||
            !FSP_JoinPath(child, sizeof(child), root, ent.name)) continue;
        if (ent.attrib & _A_SUBDIR) {
            if (th_find_cue_pair_dir(child, depth + 1, visited,
                                     verified_track02_path, status)) break;
        } else if (th_has_ext(child, ".cue")) {
            FirestaffTheronMediaStatus candidate;
            ++(*visited);
            if (FirestaffTheronMedia_ClassifyPath(child, &candidate) == 0 &&
                candidate.paired_track01_track02 &&
                strcmp(candidate.track02_path, verified_track02_path) == 0) {
                *status = candidate;
                break;
            }
        }
    } while (*visited < THERON_SCAN_MAX_FILES && _findnext(handle, &ent) == 0);
    _findclose(handle);
#else
    dir = opendir(root);
    if (!dir) return 0;
    while (*visited < THERON_SCAN_MAX_FILES && (ent = readdir(dir)) != NULL) {
        char child[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0 ||
            !FSP_JoinPath(child, sizeof(child), root, ent->d_name)) continue;
        if (FSP_DirExists(child)) {
            if (th_find_cue_pair_dir(child, depth + 1, visited,
                                     verified_track02_path, status)) break;
        } else if (th_has_ext(child, ".cue")) {
            FirestaffTheronMediaStatus candidate;
            ++(*visited);
            if (FirestaffTheronMedia_ClassifyPath(child, &candidate) == 0 &&
                candidate.paired_track01_track02 &&
                strcmp(candidate.track02_path, verified_track02_path) == 0) {
                *status = candidate;
                break;
            }
        }
    }
    closedir(dir);
#endif
    return status->paired_track01_track02 &&
        strcmp(status->track02_path, verified_track02_path) == 0;
}

int FirestaffTheronMedia_ClassifyDirectory(const char* root,
                                           FirestaffTheronMediaStatus* status) {
    int visited = 0;
    int best_rank = 0;
    if (!root || !status) {
        return -1;
    }
    FirestaffTheronMedia_Init(status);
    if (!FSP_DirExists(root)) {
        return -1;
    }
    return th_scan_dir(root, 0, &visited, status, &best_rank) && best_rank > 0 ? 0 : -1;
}

static void th_collect_cue_paths_dir(
    const char* root,
    int depth,
    int* visited,
    char cuePaths[][FIRESTAFF_THERON_MEDIA_PATH_CAPACITY],
    int maxCuePaths,
    int* cueCount) {
#if defined(_WIN32)
    char pattern[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
    intptr_t handle;
    struct _finddata_t ent;
#else
    DIR* dir;
    struct dirent* ent;
#endif
    if (!root || !visited || !cueCount || depth > THERON_SCAN_MAX_DEPTH ||
        *visited >= THERON_SCAN_MAX_FILES || *cueCount >= maxCuePaths) return;
#if defined(_WIN32)
    if (!FSP_JoinPath(pattern, sizeof(pattern), root, "*")) return;
    handle = _findfirst(pattern, &ent);
    if (handle == -1) return;
    do {
        char child[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
        if (strcmp(ent.name, ".") == 0 || strcmp(ent.name, "..") == 0 ||
            !FSP_JoinPath(child, sizeof(child), root, ent.name)) continue;
        if (ent.attrib & _A_SUBDIR) {
            th_collect_cue_paths_dir(child, depth + 1, visited, cuePaths,
                                     maxCuePaths, cueCount);
        } else {
            ++(*visited);
            if (th_has_ext(child, ".cue")) {
                FirestaffTheronMediaStatus candidate;
                if (FirestaffTheronMedia_ClassifyPath(child, &candidate) == 0 &&
                    candidate.has_valid_track02_mode1 &&
                    candidate.track02_path[0] != '\0') {
                    snprintf(cuePaths[*cueCount],
                             FIRESTAFF_THERON_MEDIA_PATH_CAPACITY, "%s", child);
                    ++(*cueCount);
                }
            }
        }
    } while (*visited < THERON_SCAN_MAX_FILES &&
             *cueCount < maxCuePaths && _findnext(handle, &ent) == 0);
    _findclose(handle);
#else
    dir = opendir(root);
    if (!dir) return;
    while (*visited < THERON_SCAN_MAX_FILES && *cueCount < maxCuePaths &&
           (ent = readdir(dir)) != NULL) {
        char child[FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0 ||
            !FSP_JoinPath(child, sizeof(child), root, ent->d_name)) continue;
        if (FSP_DirExists(child)) {
            th_collect_cue_paths_dir(child, depth + 1, visited, cuePaths,
                                     maxCuePaths, cueCount);
        } else {
            ++(*visited);
            if (th_has_ext(child, ".cue")) {
                FirestaffTheronMediaStatus candidate;
                if (FirestaffTheronMedia_ClassifyPath(child, &candidate) == 0 &&
                    candidate.has_valid_track02_mode1 &&
                    candidate.track02_path[0] != '\0') {
                    snprintf(cuePaths[*cueCount],
                             FIRESTAFF_THERON_MEDIA_PATH_CAPACITY, "%s", child);
                    ++(*cueCount);
                }
            }
        }
    }
    closedir(dir);
#endif
}

int FirestaffTheronMedia_CollectCuePaths(
    const char* root,
    char cuePaths[][FIRESTAFF_THERON_MEDIA_PATH_CAPACITY],
    int maxCuePaths) {
    int visited = 0;
    int cueCount = 0;
    if (!root || !cuePaths || maxCuePaths <= 0 || !FSP_DirExists(root)) return 0;
    th_collect_cue_paths_dir(root, 0, &visited, cuePaths, maxCuePaths, &cueCount);
    return cueCount;
}

int FirestaffTheronMedia_FindCuePairForTrack02(
    const char* root,
    const char* verified_track02_path,
    FirestaffTheronMediaStatus* status) {
    int visited = 0;
    if (!root || !verified_track02_path || !status || !FSP_DirExists(root) ||
        !th_path_is_readable(verified_track02_path)) {
        return -1;
    }
    FirestaffTheronMedia_Init(status);
    return th_find_cue_pair_dir(root, 0, &visited, verified_track02_path, status)
        ? 0 : -1;
}

int FirestaffTheronMedia_FindCuePackageByTrack02Md5(
    const char* root,
    const char* expected_track02_md5,
    FirestaffTheronMediaStatus* status) {
    char cue_paths[FIRESTAFF_THERON_MEDIA_MAX_CUE_PATHS]
                  [FIRESTAFF_THERON_MEDIA_PATH_CAPACITY];
    FirestaffTheronMediaStatus selected;
    int cue_count;
    int i;
    int found = 0;

    if (!root || !expected_track02_md5 || strlen(expected_track02_md5) != 32U ||
        !status) {
        if (status) FirestaffTheronMedia_Init(status);
        return -1;
    }
    cue_count = FirestaffTheronMedia_CollectCuePaths(
        root, cue_paths, FIRESTAFF_THERON_MEDIA_MAX_CUE_PATHS);
    for (i = 0; i < cue_count; ++i) {
        FirestaffTheronMediaStatus candidate;
        if (FirestaffTheronMedia_ClassifyPath(cue_paths[i], &candidate) != 0 ||
            !candidate.has_cue || !candidate.has_valid_track02_mode1 ||
            !candidate.paired_track01_track02 || !candidate.track01_path[0] ||
            !candidate.track02_path[0] ||
            !asset_file_matches_md5(candidate.track02_path,
                                    expected_track02_md5)) {
            continue;
        }
        if (found &&
            (strcmp(selected.track01_path, candidate.track01_path) != 0 ||
             strcmp(selected.track02_path, candidate.track02_path) != 0)) {
            /* Do not choose arbitrarily between distinct original audio/data
             * pairings that claim the same edition identity. */
            FirestaffTheronMedia_Init(status);
            return -1;
        }
        selected = candidate;
        found = 1;
    }
    if (!found) {
        FirestaffTheronMedia_Init(status);
        return -1;
    }
    *status = selected;
    return 0;
}

const char* FirestaffTheronMedia_LayoutId(FirestaffTheronMediaLayout layout) {
    switch (layout) {
        case FIRESTAFF_THERON_MEDIA_LAYOUT_RAW_BIN: return "raw-bin";
        case FIRESTAFF_THERON_MEDIA_LAYOUT_ISO: return "iso";
        case FIRESTAFF_THERON_MEDIA_LAYOUT_BIN_CUE: return "bin-cue";
        case FIRESTAFF_THERON_MEDIA_LAYOUT_ISO_OGG_CUE: return "iso-ogg-cue";
        case FIRESTAFF_THERON_MEDIA_LAYOUT_OGG_ONLY: return "ogg-only";
        case FIRESTAFF_THERON_MEDIA_LAYOUT_UNKNOWN:
        default: return "unknown";
    }
}

const char* FirestaffTheronMedia_LayoutLabel(FirestaffTheronMediaLayout layout) {
    switch (layout) {
        case FIRESTAFF_THERON_MEDIA_LAYOUT_RAW_BIN: return "raw Track 02 BIN";
        case FIRESTAFF_THERON_MEDIA_LAYOUT_ISO: return "Track 02 ISO";
        case FIRESTAFF_THERON_MEDIA_LAYOUT_BIN_CUE: return "BIN/CUE Track 02";
        case FIRESTAFF_THERON_MEDIA_LAYOUT_ISO_OGG_CUE: return "ISO/audio CUE";
        case FIRESTAFF_THERON_MEDIA_LAYOUT_OGG_ONLY: return "OGG audio only";
        case FIRESTAFF_THERON_MEDIA_LAYOUT_UNKNOWN:
        default: return "unknown";
    }
}

static int th_check(int condition, int* failures) {
    if (!condition && failures) {
        ++(*failures);
    }
    return condition;
}

int FirestaffTheronMedia_SelfTest(void) {
    int failures = 0;
    FirestaffTheronMediaStatus s;
    const char* bin_cue =
        "FILE \"Track01.ogg\" OGG\n"
        "  TRACK 01 AUDIO\n"
        "    INDEX 01 00:00:00\n"
        "FILE \"track02.bin\" BINARY\n"
        "  TRACK 02 MODE1/2352\n"
        "    INDEX 01 00:00:00\n";
    const char* iso_ogg_cue =
        "REM Firestaff Theron ISO/OGG parser fixture\n"
        "FILE \"Track01.ogg\" OGG\n"
        "  TRACK 01 AUDIO\n"
        "    INDEX 01 00:00:00\n"
        "FILE \"TQUS02.iso\" BINARY\n"
        "  TRACK 02 MODE1/2048\n"
        "    INDEX 01 00:00:00\n"
        "FILE \"Track03.ogg\" OGG\n"
        "  TRACK 03 AUDIO\n"
        "    INDEX 01 00:00:00\n";
    const char* ogg_only =
        "FILE \"Track01.ogg\" OGG\n"
        "  TRACK 01 AUDIO\n"
        "    INDEX 01 00:00:00\n";
    const char* unquoted_iso_cue =
        "FILE TQUS01.wav WAVE\n"
        "  TRACK 01 AUDIO\n"
        "    INDEX 01 00:00:00\n"
        "FILE TQUS02.iso BINARY\n"
        "  TRACK 02 MODE1/2048\n"
        "    INDEX 01 00:00:00\n";
    const char* nonbinary_track02_cue =
        "FILE track01.wav WAVE\n"
        "  TRACK 01 AUDIO\n"
        "    INDEX 01 00:00:00\n"
        "FILE track02.iso WAVE\n"
        "  TRACK 02 MODE1/2048\n"
        "    INDEX 01 00:00:00\n";

    th_check(FirestaffTheronMedia_ParseCue(bin_cue, strlen(bin_cue), &s) == 0, &failures);
    th_check(s.layout == FIRESTAFF_THERON_MEDIA_LAYOUT_BIN_CUE, &failures);
    th_check(s.has_track02_data == 1 && s.launch_candidate == 1, &failures);
    th_check(s.bin_file_count == 1 && s.ogg_file_count == 1, &failures);
    th_check(s.paired_track01_track02 == 1 &&
             s.track02_mode1_sector_bytes == 2352,
             &failures);

    th_check(FirestaffTheronMedia_ParseCue(iso_ogg_cue, strlen(iso_ogg_cue), &s) == 0, &failures);
    th_check(s.layout == FIRESTAFF_THERON_MEDIA_LAYOUT_ISO_OGG_CUE, &failures);
    th_check(s.iso_file_count == 1 && s.ogg_file_count == 2, &failures);
    th_check(strcmp(s.candidate_path, "TQUS02.iso") == 0, &failures);
    th_check(s.paired_track01_track02 == 1 &&
             s.track02_mode1_sector_bytes == 2048,
             &failures);

    th_check(FirestaffTheronMedia_ParseCue(unquoted_iso_cue,
                                           strlen(unquoted_iso_cue), &s) == 0,
             &failures);
    th_check(s.has_valid_track02_mode1 == 1 &&
             strcmp(s.track02_path, "TQUS02.iso") == 0 &&
             s.layout == FIRESTAFF_THERON_MEDIA_LAYOUT_ISO_OGG_CUE &&
             s.wav_file_count == 1,
             &failures);
    th_check(FirestaffTheronMedia_ParseCue(nonbinary_track02_cue,
                                           strlen(nonbinary_track02_cue), &s) != 0,
             &failures);

    th_check(FirestaffTheronMedia_ParseCue(ogg_only, strlen(ogg_only), &s) == 0, &failures);
    th_check(s.layout == FIRESTAFF_THERON_MEDIA_LAYOUT_OGG_ONLY, &failures);
    th_check(s.launch_candidate == 0, &failures);

    th_check(FirestaffTheronMedia_ParseCue("TRACK 02 MODE1/2048\n",
                                           strlen("TRACK 02 MODE1/2048\n"),
                                           &s) != 0,
             &failures);
    th_check(strcmp(FirestaffTheronMedia_LayoutId(FIRESTAFF_THERON_MEDIA_LAYOUT_ISO_OGG_CUE),
                    "iso-ogg-cue") == 0,
             &failures);
    return failures == 0 ? 0 : -1;
}
