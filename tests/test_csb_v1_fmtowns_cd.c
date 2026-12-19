#include "csb_v1_fmtowns_cd.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "firestaff_zip_extract.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_pass = 0, g_fail = 0;

#define ASSERT(cond, msg) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; printf("FAIL: %s (line %d)\n", msg, __LINE__); } \
} while (0)

static void test_probe_null(void) {
    ASSERT(csb_v1_fmtowns_cd_probe(NULL, 0) == 0, "probe rejects NULL");
}

static void test_sector_formats(void) {
    const size_t sectors = 32u;
    const size_t cooked = CSB_FMTOWNS_CD_COOKED_SECTOR_SIZE;
    const size_t raw = CSB_FMTOWNS_CD_RAW_SECTOR_SIZE;
    CSB_V1_FmtownsCdFile entry = {0};
    uint8_t expected[2051], actual[2051];
    for (size_t i = 0; i < sizeof(expected); ++i) expected[i] = (uint8_t)(i * 37u);
    entry.lba = 20u;
    entry.size = sizeof(expected);
    for (int is_raw = 0; is_raw <= 1; ++is_raw) {
        size_t sector_size = is_raw ? raw : cooked;
        size_t data_offset = is_raw ? CSB_FMTOWNS_CD_SECTOR_DATA_OFFSET : 0u;
        uint8_t *image = calloc(sectors, sector_size);
        ASSERT(image != NULL, "allocate sector-format fixture");
        if (!image) continue;
        {
            uint8_t *pvd = image + CSB_FMTOWNS_CD_PVD_SECTOR * sector_size + data_offset;
            pvd[0] = 1u;
            memcpy(pvd + 1u, "CD001", 5u);
        }
        memcpy(image + entry.lba * sector_size + data_offset, expected, cooked);
        memcpy(image + (entry.lba + 1u) * sector_size + data_offset,
               expected + cooked, sizeof(expected) - cooked);
        memset(actual, 0, sizeof(actual));
        ASSERT(csb_v1_fmtowns_cd_extract(image, sectors * sector_size, &entry,
                                         actual, sizeof(actual)) == 0 &&
               memcmp(actual, expected, sizeof(actual)) == 0,
               "extract across sector boundary in raw and cooked images");
        free(image);
    }
}

static void test_cue_index_one_without_zero_padding(void) {
    static const char cue[] =
        "FILE \"CHAOS.IMG\" BINARY\n"
        "  TRACK 1 MODE1/2352\n"
        "    INDEX 1 00:00:00\n"
        "  TRACK 2 AUDIO\n"
        "    INDEX 1 01:00:00\n"
        "  TRACK 3 AUDIO\n"
        "    INDEX 01 01:48:00\n";
    CSB_V1_FmtownsCddaLayout cdda;

    ASSERT(csb_v1_fmtowns_cdda_parse_cue(cue, sizeof(cue) - 1u, &cdda) == 0,
           "CUE parser accepts unpadded INDEX 1");
    ASSERT(cdda.track_count == 2, "CUE parser records both audio tracks");
    ASSERT(cdda.tracks[0].track_number == 2 &&
           cdda.tracks[0].start_sector == 4500u,
           "unpadded INDEX 1 preserves first CDDA start");
    ASSERT(cdda.tracks[1].track_number == 3 &&
           cdda.tracks[1].start_sector == 8100u,
           "zero-padded INDEX 01 remains accepted");
    ASSERT(cdda.tracks[0].sector_count == 3600u,
           "CUE parser derives the first CDDA duration");
}

static void test_file_cdda_ranges(void) {
    uint8_t image[4u * CSB_FMTOWNS_CD_RAW_SECTOR_SIZE];
    CSB_V1_FmtownsCddaTrack track = {0};
    char path[80];
    FILE *file = NULL;
    unsigned int attempt;
    for (size_t i = 0; i < sizeof(image); ++i) image[i] = (uint8_t)(i * 37u);
    /* Exclusive creation avoids replacing any existing file in the test directory. */
    for (attempt = 0; attempt < 100u && !file; ++attempt) {
        (void)snprintf(path, sizeof(path), "csb-cdda-range-test-%u.bin", attempt);
        file = fopen(path, "wbx");
    }
    ASSERT(file != NULL, "create private CDDA range fixture");
    if (!file) return;
    ASSERT(fwrite(image, 1u, sizeof(image), file) == sizeof(image), "write CDDA fixture");
    ASSERT(fclose(file) == 0, "close CDDA fixture");
    for (int last = 0; last < 2; ++last) {
        uint8_t *actual = NULL, *expected = NULL;
        size_t actual_size = 0u, expected_size = 0u;
        track.start_sector = last ? 3u : 1u;
        track.sector_count = last ? 0u : 2u;
        ASSERT(csb_v1_fmtowns_cdda_read_file_alloc(path, &track, &actual, &actual_size) == 0 &&
               csb_v1_fmtowns_cdda_read_alloc(image, sizeof(image), &track,
                                               &expected, &expected_size) == 0 &&
               actual_size == expected_size && !memcmp(actual, expected, actual_size),
               "file-backed CDDA matches memory-backed range");
        free(actual);
        free(expected);
    }
    {
        uint8_t *data = NULL;
        size_t size = 0u;
        track.start_sector = UINT32_MAX;
        track.sector_count = UINT32_MAX;
        ASSERT(csb_v1_fmtowns_cdda_read_file_alloc(path, &track, &data, &size) != 0 &&
               !data && size == 0u, "reject out-of-image CDDA ranges");
        free(data);
    }
    ASSERT(remove(path) == 0, "remove private CDDA range fixture");
}

static void test_real_bin(void) {
    const char *archive = getenv("FIRESTAFF_CSB_FMTOWNS_ARCHIVE");
    uint8_t *bin = NULL, *cue = NULL;
    size_t bin_size = 0u, cue_size = 0u;
    CSB_V1_FmtownsCdLayout layout;

    if (!archive || !archive[0]) {
        printf("SKIP: FIRESTAFF_CSB_FMTOWNS_ARCHIVE not set\n");
        return;
    }
    ASSERT(firestaff_zip_extract_by_suffix(archive, ".cue", &cue, &cue_size) == 0 && cue,
           "read source CUE from ZIP in memory");
    ASSERT(firestaff_zip_extract_by_suffix(archive, ".img", &bin, &bin_size) == 0 && bin,
           "read source IMG from ZIP in memory");
    if (!cue || !bin) { free(cue); free(bin); return; }
    printf("  Loaded IMG: %zu bytes (%.1f MB)\n", bin_size,
           (double)bin_size / (1024.0 * 1024.0));

    ASSERT(csb_v1_fmtowns_cd_probe(bin, bin_size) == 1,
           "probe accepts CSB FM Towns IMG");
    ASSERT(csb_v1_fmtowns_cd_parse(bin, bin_size, &layout) == 0,
           "parse succeeds");
    ASSERT(strcmp(layout.volume_id, "CHAOS") == 0,
           "volume ID is CHAOS");
    printf("  Volume: %s, %d files, %s sectors\n",
           layout.volume_id, layout.file_count,
           layout.is_raw_2352 ? "raw 2352" : "cooked 2048");

    /* List files */
    {
        int i;
        for (i = 0; i < layout.file_count; i++) {
            const CSB_V1_FmtownsCdFile *f = &layout.files[i];
            printf("    %s%s/%s  lba=%u size=%u\n",
                   f->is_directory ? "[D] " : "    ",
                   f->parent, f->name, f->lba, f->size);
        }
    }

    /* Find key files */
    {
        const CSB_V1_FmtownsCdFile *gfx_en = csb_v1_fmtowns_cd_find(
            &layout, "CDATA", "GRAPHICS.DAT");
        ASSERT(gfx_en != NULL, "find CDATA/GRAPHICS.DAT");
        if (gfx_en) {
            ASSERT(gfx_en->size == CSB_FMTOWNS_GRAPHICS_EN_EXPECTED_SIZE,
                   "EN GRAPHICS.DAT size matches");

            /* Extract and verify with graphics probe */
            uint8_t *gfx_data = NULL;
            size_t gfx_size = 0u;
            gfx_data = (uint8_t *)malloc(gfx_en->size);
            gfx_size = gfx_en->size;
            ASSERT(gfx_data != NULL &&
                   csb_v1_fmtowns_cd_extract(bin, bin_size, gfx_en,
                                              gfx_data, gfx_en->size) == 0,
                   "extract GRAPHICS.DAT succeeds");
            if (gfx_data && gfx_size == gfx_en->size) {
                ASSERT(csb_v1_fmtowns_graphics_probe(gfx_data, gfx_en->size) == 1,
                       "extracted GRAPHICS.DAT passes probe");
                free(gfx_data);
            }
        }

        const CSB_V1_FmtownsCdFile *dun_en = csb_v1_fmtowns_cd_find(
            &layout, "CDATA", "DUNGEON.DAT");
        ASSERT(dun_en != NULL, "find CDATA/DUNGEON.DAT");
        if (dun_en)
            ASSERT(dun_en->size == 2098, "EN DUNGEON.DAT size 2098");

        const CSB_V1_FmtownsCdFile *gfx_jp = csb_v1_fmtowns_cd_find(
            &layout, "CJDATA", "GRAPHICS.DAT");
        ASSERT(gfx_jp != NULL, "find CJDATA/GRAPHICS.DAT");
        if (gfx_jp)
            ASSERT(gfx_jp->size == CSB_FMTOWNS_GRAPHICS_JP_EXPECTED_SIZE,
                   "JP GRAPHICS.DAT size matches");

        const CSB_V1_FmtownsCdFile *portrait = csb_v1_fmtowns_cd_find(
            &layout, "PORTRAIT", "ALEX.CMP");
        ASSERT(portrait != NULL, "find PORTRAIT/ALEX.CMP");
        if (portrait)
            ASSERT(portrait->size == 508, "ALEX.CMP size 508");

        const CSB_V1_FmtownsCdFile *title_anm = csb_v1_fmtowns_cd_find(
            &layout, "", "TITLE.ANM");
        ASSERT(title_anm != NULL, "find TITLE.ANM");

        /* ReDMCSB Fujitsu FM-Towns/Source/MKFF.BAT links CHTWE.EXP and
         * CHTWJ.EXP as the two Game programs.  Keep the actual CD members,
         * which SWITCHTW reaches through AUTOEXEC.BAT, distinct from the
         * smaller Utility and Switch executables. */
        {
            const CSB_V1_FmtownsCdFile *game_en = csb_v1_fmtowns_cd_find(
                &layout, "", "CHTWE.EXP");
            const CSB_V1_FmtownsCdFile *game_ja = csb_v1_fmtowns_cd_find(
                &layout, "", "CHTWJ.EXP");
            const CSB_V1_FmtownsCdFile *utility_en = csb_v1_fmtowns_cd_find(
                &layout, "", "UTILE.EXP");
            const CSB_V1_FmtownsCdFile *utility_ja = csb_v1_fmtowns_cd_find(
                &layout, "", "UTILJ.EXP");
            const CSB_V1_FmtownsCdFile *switch_program = csb_v1_fmtowns_cd_find(
                &layout, "", "SWITCHTW.EXP");
            ASSERT(game_en != NULL && game_en->size == 283936u,
                   "find English Game executable with retail byte count");
            ASSERT(game_ja != NULL && game_ja->size == 284416u,
                   "find Japanese Game executable with retail byte count");
            ASSERT(utility_en != NULL && utility_en->size == 152387u,
                   "find English Utility executable with retail byte count");
            ASSERT(utility_ja != NULL && utility_ja->size == 152499u,
                   "find Japanese Utility executable with retail byte count");
            ASSERT(switch_program != NULL && switch_program->size == 90456u,
                   "find Switch executable with retail byte count");
        }
    }

    /* Parse CUE for CDDA tracks */
    {
        CSB_V1_FmtownsCddaLayout cdda;

        if (cue) {
            ASSERT(csb_v1_fmtowns_cdda_parse_cue((const char *)cue, cue_size, &cdda) == 0,
                   "source CUE parse succeeds");
            ASSERT(cdda.valid == 1, "CDDA layout valid");
            ASSERT(cdda.track_count == 30, "30 CDDA tracks");
            printf("  CDDA: %d tracks\n", cdda.track_count);

            /* Verify track 2 (first audio) */
            if (cdda.track_count > 0) {
                ASSERT(cdda.tracks[0].track_number == 2, "first audio is track 2");
                ASSERT(cdda.tracks[0].start_sector > 0, "track 2 starts after data");
                printf("    Track 02: sector=%u, %u sectors (%.1fs)\n",
                       cdda.tracks[0].start_sector,
                       cdda.tracks[0].sector_count,
                       (double)cdda.tracks[0].sector_count / 75.0);
            }
            if (cdda.track_count > 0) {
                const CSB_V1_FmtownsCddaTrack *last =
                    &cdda.tracks[cdda.track_count - 1];
                size_t last_capacity = bin_size - last->byte_offset;
                uint8_t *last_pcm = (uint8_t *)malloc(last_capacity);
                ASSERT(last_pcm != NULL, "allocates final CDDA track buffer");
                if (last_pcm) {
                    int extracted = csb_v1_fmtowns_cdda_extract(
                        bin, bin_size, last, last_pcm, last_capacity);
                    ASSERT(extracted > 0, "extracts final CUE track to image end");
                    ASSERT((size_t)extracted == last_capacity,
                           "final CUE track ends at real image boundary");
                    free(last_pcm);
                }
            }
        } else {
            printf("SKIP: CUE member not available\n");
        }
    }

    free(cue);
    free(bin);
}

int main(int argc, char **argv) {
    const char *archive = getenv("FIRESTAFF_CSB_FMTOWNS_ARCHIVE");
    test_sector_formats();
    if (g_fail) return 1;
    if (argc == 2 && strcmp(argv[1], "--sector-formats-only") == 0) {
        printf("%d passed, %d failed\n", g_pass, g_fail);
        return 0;
    }
    test_file_cdda_ranges();
    if (g_fail) return 1;
    if (argc == 2 && strcmp(argv[1], "--file-range-only") == 0) {
        printf("%d passed, %d failed\n", g_pass, g_fail);
        return 0;
    }
    if (!archive || !archive[0]) {
        puts("SKIP: FIRESTAFF_CSB_FMTOWNS_ARCHIVE not set");
        return 77;
    }
    test_probe_null();
    test_cue_index_one_without_zero_padding();
    test_real_bin();

    printf("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
