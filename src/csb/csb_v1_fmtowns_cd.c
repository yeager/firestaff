#include "csb_v1_fmtowns_cd.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define RAW   CSB_FMTOWNS_CD_RAW_SECTOR_SIZE
#define COOKED CSB_FMTOWNS_CD_COOKED_SECTOR_SIZE
#define DOFF  CSB_FMTOWNS_CD_SECTOR_DATA_OFFSET

static uint32_t rd32le(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static const uint8_t *sector_data(const uint8_t *bin, size_t bin_size,
                                   uint32_t lba, int is_raw) {
    size_t offset;
    if (is_raw) {
        offset = (size_t)lba * RAW + DOFF;
        if (offset + COOKED > bin_size) return NULL;
    } else {
        offset = (size_t)lba * COOKED;
        if (offset + COOKED > bin_size) return NULL;
    }
    return bin + offset;
}

static int stricmp_partial(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return 1;
        a++; b++;
    }
    return *a != *b;
}

int csb_v1_fmtowns_cd_probe(const uint8_t *bin_data, size_t bin_size) {
    const uint8_t *pvd;
    if (!bin_data || bin_size < (size_t)(CSB_FMTOWNS_CD_PVD_SECTOR + 1) * RAW)
        return 0;

    pvd = sector_data(bin_data, bin_size, CSB_FMTOWNS_CD_PVD_SECTOR, 1);
    if (!pvd) return 0;

    /* Check PVD signature: type 1, "CD001" */
    if (pvd[0] != 1 || memcmp(pvd + 1, "CD001", 5) != 0) return 0;

    /* Check volume ID contains "CHAOS" */
    {
        char vol[33];
        memcpy(vol, pvd + 40, 32);
        vol[32] = '\0';
        if (strstr(vol, "CHAOS") == NULL) return 0;
    }
    return 1;
}

static int parse_directory(const uint8_t *bin, size_t bin_size,
                           uint32_t dir_lba, uint32_t dir_size,
                           const char *parent_name,
                           CSB_V1_FmtownsCdLayout *layout) {
    uint32_t sectors_needed = (dir_size + COOKED - 1) / COOKED;
    uint32_t s;

    for (s = 0; s < sectors_needed && layout->file_count < CSB_FMTOWNS_CD_MAX_FILES; s++) {
        const uint8_t *sec = sector_data(bin, bin_size, dir_lba + s, layout->is_raw_2352);
        uint32_t pos = 0;
        uint32_t remaining = dir_size > (s + 1) * COOKED ?
                             COOKED : dir_size - s * COOKED;

        if (!sec) return -1;
        while (pos < remaining && pos < COOKED) {
            uint8_t rec_len = sec[pos];
            uint8_t name_len;
            uint32_t extent, size;
            uint8_t flags;
            char name[CSB_FMTOWNS_CD_MAX_NAME_LEN];
            int i;

            if (rec_len == 0) {
                pos = COOKED;
                break;
            }
            if (pos + rec_len > COOKED) break;

            name_len = sec[pos + 32];
            extent = rd32le(sec + pos + 2);
            size = rd32le(sec + pos + 10);
            flags = sec[pos + 25];

            if (name_len <= 1) {
                pos += rec_len;
                continue;
            }

            /* Copy name, strip version suffix ";1" */
            if (name_len >= CSB_FMTOWNS_CD_MAX_NAME_LEN)
                name_len = CSB_FMTOWNS_CD_MAX_NAME_LEN - 1;
            memcpy(name, sec + pos + 33, name_len);
            name[name_len] = '\0';
            for (i = 0; i < (int)name_len; i++) {
                if (name[i] == ';') { name[i] = '\0'; break; }
            }

            if (layout->file_count < CSB_FMTOWNS_CD_MAX_FILES) {
                CSB_V1_FmtownsCdFile *f = &layout->files[layout->file_count];
                memset(f, 0, sizeof(*f));
                strncpy(f->name, name, CSB_FMTOWNS_CD_MAX_NAME_LEN - 1);
                strncpy(f->parent, parent_name, CSB_FMTOWNS_CD_MAX_NAME_LEN - 1);
                f->lba = extent;
                f->size = size;
                f->is_directory = (flags & 2) ? 1 : 0;
                layout->file_count++;
            }

            /* Recurse into subdirectories */
            if ((flags & 2) && name[0] != '.') {
                if (parse_directory(bin, bin_size, extent, size,
                                   name, layout) < 0)
                    return -1;
            }

            pos += rec_len;
        }
    }
    return 0;
}

int csb_v1_fmtowns_cd_parse(const uint8_t *bin_data, size_t bin_size,
                             CSB_V1_FmtownsCdLayout *out) {
    const uint8_t *pvd;
    uint32_t root_lba, root_size;

    if (!out) return -1;
    memset(out, 0, sizeof(*out));

    if (!bin_data || bin_size < RAW * 17) return -1;

    /* Detect raw vs cooked */
    out->is_raw_2352 = 1;
    pvd = sector_data(bin_data, bin_size, CSB_FMTOWNS_CD_PVD_SECTOR, 1);
    if (!pvd || pvd[0] != 1 || memcmp(pvd + 1, "CD001", 5) != 0) {
        out->is_raw_2352 = 0;
        pvd = sector_data(bin_data, bin_size, CSB_FMTOWNS_CD_PVD_SECTOR, 0);
        if (!pvd || pvd[0] != 1 || memcmp(pvd + 1, "CD001", 5) != 0)
            return -1;
    }

    memcpy(out->volume_id, pvd + 40, 32);
    out->volume_id[32] = '\0';
    {
        int i;
        for (i = 31; i >= 0 && out->volume_id[i] == ' '; i--)
            out->volume_id[i] = '\0';
    }

    out->data_track_sectors = (uint32_t)(bin_size /
        (out->is_raw_2352 ? RAW : COOKED));

    /* Root directory record at PVD offset 156 */
    root_lba = rd32le(pvd + 156 + 2);
    root_size = rd32le(pvd + 156 + 10);

    return parse_directory(bin_data, bin_size, root_lba, root_size,
                          "", out);
}

int csb_v1_fmtowns_cd_extract(const uint8_t *bin_data, size_t bin_size,
                               const CSB_V1_FmtownsCdFile *entry,
                               uint8_t *out_buf, size_t out_buf_size) {
    size_t remaining, chunk;
    uint32_t lba;
    int is_raw;

    if (!bin_data || !entry || !out_buf || out_buf_size < entry->size)
        return -1;

    /* The directory entry's LBA does not identify the sector format.
     * Use the same volume descriptor signature as the directory parser. */
    {
        const uint8_t *pvd = sector_data(bin_data, bin_size,
                                         CSB_FMTOWNS_CD_PVD_SECTOR, 1);
        is_raw = pvd && pvd[0] == 1 && memcmp(pvd + 1, "CD001", 5) == 0;
        if (!is_raw) {
            pvd = sector_data(bin_data, bin_size, CSB_FMTOWNS_CD_PVD_SECTOR, 0);
            if (!pvd || pvd[0] != 1 || memcmp(pvd + 1, "CD001", 5) != 0)
                return -1;
        }
    }

    remaining = entry->size;
    lba = entry->lba;
    while (remaining > 0) {
        const uint8_t *sec = sector_data(bin_data, bin_size, lba, is_raw);
        if (!sec) return -1;
        chunk = remaining > COOKED ? COOKED : remaining;
        memcpy(out_buf, sec, chunk);
        out_buf += chunk;
        remaining -= chunk;
        lba++;
    }
    return 0;
}

static int read_sector_file(FILE *file, uint32_t lba, int is_raw,
                            uint8_t out[COOKED]) {
    long offset = (long)lba * (is_raw ? (long)RAW : (long)COOKED) +
                  (is_raw ? (long)DOFF : 0L);
    return file && offset >= 0L && fseek(file, offset, SEEK_SET) == 0 &&
           fread(out, 1U, COOKED, file) == COOKED ? 0 : -1;
}

static int parse_directory_file(FILE *file, uint32_t dir_lba,
                                uint32_t dir_size, const char *parent_name,
                                CSB_V1_FmtownsCdLayout *layout) {
    uint32_t sectors_needed = (dir_size + COOKED - 1U) / COOKED;
    uint32_t sector_index;

    for (sector_index = 0U;
         sector_index < sectors_needed &&
         layout->file_count < CSB_FMTOWNS_CD_MAX_FILES;
         ++sector_index) {
        uint8_t sector[COOKED];
        uint32_t pos = 0U;
        uint32_t remaining = dir_size > (sector_index + 1U) * COOKED
            ? COOKED : dir_size - sector_index * COOKED;
        if (read_sector_file(file, dir_lba + sector_index,
                             layout->is_raw_2352, sector) != 0) return -1;
        while (pos < remaining && pos < COOKED) {
            uint8_t rec_len = sector[pos];
            uint8_t name_len;
            uint32_t extent, size;
            uint8_t flags;
            char name[CSB_FMTOWNS_CD_MAX_NAME_LEN];
            int i;
            if (rec_len == 0U) break;
            if (rec_len < 33U || pos + rec_len > COOKED) break;
            name_len = sector[pos + 32U];
            if (33U + name_len > rec_len) break;
            extent = rd32le(sector + pos + 2U);
            size = rd32le(sector + pos + 10U);
            flags = sector[pos + 25U];
            if (name_len <= 1U) { pos += rec_len; continue; }
            if (name_len >= CSB_FMTOWNS_CD_MAX_NAME_LEN)
                name_len = CSB_FMTOWNS_CD_MAX_NAME_LEN - 1U;
            memcpy(name, sector + pos + 33U, name_len);
            name[name_len] = '\0';
            for (i = 0; i < (int)name_len; ++i) {
                if (name[i] == ';') { name[i] = '\0'; break; }
            }
            {
                CSB_V1_FmtownsCdFile *entry =
                    &layout->files[layout->file_count++];
                memset(entry, 0, sizeof(*entry));
                strncpy(entry->name, name, CSB_FMTOWNS_CD_MAX_NAME_LEN - 1U);
                strncpy(entry->parent, parent_name,
                        CSB_FMTOWNS_CD_MAX_NAME_LEN - 1U);
                entry->lba = extent;
                entry->size = size;
                entry->is_directory = (flags & 2U) != 0U;
            }
            if ((flags & 2U) != 0U && name[0] != '.' &&
                parse_directory_file(file, extent, size, name, layout) != 0)
                return -1;
            pos += rec_len;
        }
    }
    return 0;
}

int csb_v1_fmtowns_cd_parse_file(const char *image_path,
                                 CSB_V1_FmtownsCdLayout *out) {
    FILE *file;
    uint8_t pvd[COOKED];
    long image_size;
    uint32_t root_lba, root_size;
    if (!image_path || !out || !(file = fopen(image_path, "rb"))) return -1;
    memset(out, 0, sizeof(*out));
    if (fseek(file, 0L, SEEK_END) != 0 || (image_size = ftell(file)) < 0L) {
        fclose(file); return -1;
    }
    out->is_raw_2352 = 1;
    if (read_sector_file(file, CSB_FMTOWNS_CD_PVD_SECTOR, 1, pvd) != 0 ||
        pvd[0] != 1U || memcmp(pvd + 1U, "CD001", 5U) != 0) {
        out->is_raw_2352 = 0;
        if (read_sector_file(file, CSB_FMTOWNS_CD_PVD_SECTOR, 0, pvd) != 0 ||
            pvd[0] != 1U || memcmp(pvd + 1U, "CD001", 5U) != 0) {
            fclose(file); return -1;
        }
    }
    memcpy(out->volume_id, pvd + 40U, 32U);
    out->volume_id[32] = '\0';
    for (int i = 31; i >= 0 && out->volume_id[i] == ' '; --i)
        out->volume_id[i] = '\0';
    out->data_track_sectors = (uint32_t)(image_size /
        (out->is_raw_2352 ? (long)RAW : (long)COOKED));
    root_lba = rd32le(pvd + 158U);
    root_size = rd32le(pvd + 166U);
    {
        int result = parse_directory_file(file, root_lba, root_size, "", out);
        fclose(file);
        return result;
    }
}

int csb_v1_fmtowns_cd_extract_file_to_path(
    const char *image_path, const CSB_V1_FmtownsCdLayout *layout,
    const CSB_V1_FmtownsCdFile *entry, const char *out_path) {
    FILE *image, *out;
    uint8_t sector[COOKED];
    uint32_t lba;
    size_t remaining;
    if (!image_path || !layout || !entry || entry->is_directory ||
        entry->size == 0U || !out_path || !(image = fopen(image_path, "rb")))
        return -1;
    if (!(out = fopen(out_path, "wb"))) { fclose(image); return -1; }
    lba = entry->lba;
    remaining = entry->size;
    while (remaining > 0U) {
        size_t count = remaining > COOKED ? COOKED : remaining;
        if (read_sector_file(image, lba++, layout->is_raw_2352, sector) != 0 ||
            fwrite(sector, 1U, count, out) != count) {
            fclose(out); fclose(image); remove(out_path); return -1;
        }
        remaining -= count;
    }
    if (fclose(out) != 0) { fclose(image); remove(out_path); return -1; }
    fclose(image);
    return 0;
}

int csb_v1_fmtowns_cd_extract_file_alloc(
    const char *image_path, const CSB_V1_FmtownsCdLayout *layout,
    const CSB_V1_FmtownsCdFile *entry, uint8_t **out_data, size_t *out_size) {
    FILE *image;
    uint8_t *data = NULL;
    uint8_t sector[COOKED];
    uint32_t lba;
    size_t remaining, written = 0U;
    if (out_data) *out_data = NULL;
    if (out_size) *out_size = 0U;
    if (!image_path || !layout || !entry || entry->is_directory ||
        entry->size == 0U || !out_data || !out_size ||
        !(data = (uint8_t *)malloc(entry->size)) ||
        !(image = fopen(image_path, "rb"))) {
        free(data); return -1;
    }
    lba = entry->lba;
    remaining = entry->size;
    while (remaining > 0U) {
        size_t count = remaining > COOKED ? COOKED : remaining;
        if (read_sector_file(image, lba++, layout->is_raw_2352, sector) != 0) {
            fclose(image); free(data); return -1;
        }
        memcpy(data + written, sector, count);
        written += count;
        remaining -= count;
    }
    fclose(image);
    *out_data = data;
    *out_size = written;
    return 0;
}

const CSB_V1_FmtownsCdFile *csb_v1_fmtowns_cd_find(
    const CSB_V1_FmtownsCdLayout *layout,
    const char *parent_dir,
    const char *filename) {
    int i;
    if (!layout || !filename) return NULL;

    for (i = 0; i < layout->file_count; i++) {
        const CSB_V1_FmtownsCdFile *f = &layout->files[i];
        if (stricmp_partial(f->name, filename) != 0) continue;
        if (parent_dir) {
            if (stricmp_partial(f->parent, parent_dir) != 0) continue;
        }
        return f;
    }
    return NULL;
}

int csb_v1_fmtowns_cdda_parse_cue(const char *cue_text, size_t cue_len,
                                   CSB_V1_FmtownsCddaLayout *out) {
    const char *p, *end;
    int track_idx = 0;

    if (!out) return -1;
    memset(out, 0, sizeof(*out));
    if (!cue_text || cue_len == 0) return -1;

    p = cue_text;
    end = cue_text + cue_len;

    while (p < end) {
        const char *line = p;
        while (p < end && *p != '\n') p++;
        if (p < end) p++;

        /* Skip whitespace */
        while (line < p && (*line == ' ' || *line == '\t')) line++;

        if (strncmp(line, "TRACK ", 6) == 0) {
            int track_num = 0;
            const char *t = line + 6;
            while (*t >= '0' && *t <= '9') {
                track_num = track_num * 10 + (*t - '0');
                t++;
            }
            /* Only audio tracks */
            while (*t == ' ') t++;
            if (strncmp(t, "AUDIO", 5) == 0 &&
                track_idx < (int)CSB_FMTOWNS_CD_CDDA_TRACK_COUNT) {
                out->tracks[track_idx].track_number = (uint32_t)track_num;
                track_idx++;
            }
        } else if (strncmp(line, "INDEX", 5) == 0 && track_idx > 0) {
            const char *t = line + 5;
            int mm = 0, ss = 0, ff = 0;
            int index_number = 0;

            /* Red Book CUE accepts a decimal index number, so retail dumps
             * may write either "INDEX 01" or "INDEX 1".  The local CSB FM
             * Towns Victor disc uses the latter.  Requiring zero padding
             * silently lost every CDDA start offset and made the original
             * music timeline unusable. */
            while (*t == ' ' || *t == '\t') t++;
            while (*t >= '0' && *t <= '9') {
                index_number = index_number * 10 + (*t - '0');
                t++;
            }
            if (index_number != 1) continue;
            while (*t == ' ' || *t == '\t') t++;
            while (*t >= '0' && *t <= '9') { mm = mm*10 + (*t-'0'); t++; }
            if (*t == ':') t++;
            while (*t >= '0' && *t <= '9') { ss = ss*10 + (*t-'0'); t++; }
            if (*t == ':') t++;
            while (*t >= '0' && *t <= '9') { ff = ff*10 + (*t-'0'); t++; }

            {
                uint32_t sector = (uint32_t)(mm * 60 * 75 + ss * 75 + ff);
                CSB_V1_FmtownsCddaTrack *tr = &out->tracks[track_idx - 1];
                tr->start_sector = sector;
                tr->byte_offset = sector * RAW;
            }
        }
    }

    out->track_count = track_idx;

    /* Calculate sector counts from consecutive track starts */
    {
        int i;
        for (i = 0; i < track_idx - 1; i++) {
            out->tracks[i].sector_count =
                out->tracks[i + 1].start_sector - out->tracks[i].start_sector;
            out->tracks[i].byte_length = out->tracks[i].sector_count * RAW;
        }
    }
    out->valid = (track_idx >= 20) ? 1 : 0;
    return 0;
}

int csb_v1_fmtowns_cdda_extract(const uint8_t *bin_data, size_t bin_size,
                                 const CSB_V1_FmtownsCddaTrack *track,
                                 uint8_t *out_buf, size_t out_buf_size) {
    size_t start, length;
    uint64_t start_bytes;

    if (!bin_data || !track || !out_buf) return -1;

    start_bytes = (uint64_t)track->start_sector * RAW;
    if (start_bytes > SIZE_MAX) return -1;
    start = (size_t)start_bytes;
    if (start >= bin_size) return -1;
    if (track->sector_count == 0u) {
        /* A CUE only gives each track's INDEX 01.  The final audio track has
         * no following index from which to derive its duration, so its
         * parser record deliberately keeps sector_count at zero.  The retail
         * CSB FM Towns image is one raw 2352-byte stream; for that final
         * record, the authentic end marker is the physical image end, not a
         * guessed duration or a dropped track. */
        if ((bin_size % RAW) != 0u) return -1;
        length = bin_size - start;
    } else {
        if ((size_t)track->sector_count > (bin_size - start) / RAW)
            return -1;
        length = (size_t)track->sector_count * RAW;
    }

    if (length == 0 || start > bin_size || length > bin_size - start ||
        length > out_buf_size) return -1;

    memcpy(out_buf, bin_data + start, length);
    return (int)length;
}

int csb_v1_fmtowns_cdda_read_alloc(const uint8_t *bin_data, size_t bin_size,
                                   const CSB_V1_FmtownsCddaTrack *track,
                                   uint8_t **out_data, size_t *out_size) {
    size_t start, length;
    uint64_t start_bytes;
    uint8_t *data;

    if (!out_data || !out_size) return -1;
    *out_data = NULL;
    *out_size = 0U;
    if (!bin_data || !track || bin_size == 0U ||
        bin_size % RAW != 0U) return -1;
    start_bytes = (uint64_t)track->start_sector * RAW;
    if (start_bytes > SIZE_MAX) return -1;
    start = (size_t)start_bytes;
    if (start >= bin_size) return -1;
    if (track->sector_count == 0U) {
        length = bin_size - start;
    } else {
        if ((size_t)track->sector_count > (bin_size - start) / RAW) return -1;
        length = (size_t)track->sector_count * RAW;
    }
    if (length == 0U || length > bin_size - start ||
        !(data = (uint8_t *)malloc(length))) return -1;
    memcpy(data, bin_data + start, length);
    *out_data = data;
    *out_size = length;
    return 0;
}

int csb_v1_fmtowns_cdda_extract_file_to_path(
    const char *image_path, const CSB_V1_FmtownsCddaTrack *track,
    const char *out_path) {
    FILE *image = NULL;
    FILE *out = NULL;
    long image_size;
    size_t start, length, remaining;
    uint8_t buffer[32768];

    if (!image_path || !track || !out_path ||
        !(image = fopen(image_path, "rb"))) return -1;
    if (fseek(image, 0L, SEEK_END) != 0 || (image_size = ftell(image)) < 0L ||
        (size_t)image_size % RAW != 0U) {
        fclose(image);
        return -1;
    }
    start = (size_t)track->start_sector * RAW;
    if (start >= (size_t)image_size) {
        fclose(image);
        return -1;
    }
    length = track->sector_count == 0U
        ? (size_t)image_size - start
        : (size_t)track->sector_count * RAW;
    if (length == 0U || length > (size_t)image_size - start ||
        fseek(image, (long)start, SEEK_SET) != 0 ||
        !(out = fopen(out_path, "wb"))) {
        if (out) fclose(out);
        fclose(image);
        return -1;
    }
    remaining = length;
    while (remaining > 0U) {
        size_t count = remaining > sizeof(buffer) ? sizeof(buffer) : remaining;
        if (fread(buffer, 1U, count, image) != count ||
            fwrite(buffer, 1U, count, out) != count) {
            fclose(out);
            fclose(image);
            remove(out_path);
            return -1;
        }
        remaining -= count;
    }
    if (fclose(out) != 0) {
        fclose(image);
        remove(out_path);
        return -1;
    }
    fclose(image);
    return 0;
}

int csb_v1_fmtowns_cdda_read_file_alloc(
    const char *image_path, const CSB_V1_FmtownsCddaTrack *track,
    uint8_t **out_data, size_t *out_size) {
    FILE *image;
    long image_size;
    size_t start, length;
    uint64_t start_bytes;
    uint8_t *data = NULL;

    if (!out_data || !out_size) return -1;
    *out_data = NULL;
    *out_size = 0U;
    if (!image_path || !track || !(image = fopen(image_path, "rb"))) return -1;
    if (fseek(image, 0L, SEEK_END) != 0 || (image_size = ftell(image)) < 0L ||
        (size_t)image_size % RAW != 0U) {
        fclose(image);
        return -1;
    }
    start_bytes = (uint64_t)track->start_sector * RAW;
    if (start_bytes > SIZE_MAX) { fclose(image); return -1; }
    start = (size_t)start_bytes;
    if (start >= (size_t)image_size) { fclose(image); return -1; }
    if (track->sector_count != 0u &&
        (size_t)track->sector_count > ((size_t)image_size - start) / RAW) {
        fclose(image);
        return -1;
    }
    length = track->sector_count == 0U
        ? (size_t)image_size - start
        : (size_t)track->sector_count * RAW;
    if (length == 0U || length > (size_t)image_size - start ||
        fseek(image, (long)start, SEEK_SET) != 0 || !(data = (uint8_t *)malloc(length)) ||
        fread(data, 1U, length, image) != length) {
        free(data);
        fclose(image);
        return -1;
    }
    fclose(image);
    *out_data = data;
    *out_size = length;
    return 0;
}
