#include "firestaff_zip_extract.h"
#include "csb_v1_amiga_english_programs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The nested-member test must stay on its virtual archive path. Fail-closed
 * filesystem stubs keep this unit target independent of filesystem code. */
int FSP_ParentDir(char *out, size_t out_size, const char *path) {
    (void)out;
    (void)out_size;
    (void)path;
    return 0;
}

int FSP_FindUniqueFileIgnoreCase(const char *directory, const char *name,
                                 char *out, size_t out_size) {
    (void)directory;
    (void)name;
    (void)out;
    (void)out_size;
    return 0;
}

typedef struct {
    uint64_t lastCompleted;
    uint64_t totalBytes;
    unsigned int callbacks;
    int cancelOnFirst;
} ZipProgressProbe;

static int observe_zip_progress(uint64_t completedBytes,
                                uint64_t totalBytes,
                                void *userData) {
    ZipProgressProbe *probe = (ZipProgressProbe *)userData;
    if (!probe || totalBytes == 0U || completedBytes < probe->lastCompleted ||
        completedBytes > totalBytes ||
        (probe->totalBytes && probe->totalBytes != totalBytes)) {
        return 0;
    }
    probe->lastCompleted = completedBytes;
    probe->totalBytes = totalBytes;
    ++probe->callbacks;
    return !(probe->cancelOnFirst && probe->callbacks == 1U);
}

static int test_nonexistent_file(void) {
    uint8_t *data = NULL;
    size_t size = 0;
    int rc = firestaff_zip_extract_by_suffix("/nonexistent.zip", ".txt",
                                             &data, &size);
    if (rc == 0) {
        fprintf(stderr, "FAIL: expected failure for nonexistent file\n");
        free(data);
        return 1;
    }
    return 0;
}

static int test_null_args(void) {
    int rc = firestaff_zip_extract_by_suffix(NULL, ".txt", NULL, NULL);
    if (rc == 0) {
        fprintf(stderr, "FAIL: expected failure for NULL args\n");
        return 1;
    }
    return 0;
}

static int test_dm2_fmtowns_cue(void) {
    const char *zip = getenv("FIRESTAFF_DM2_FMTOWNS_ZIP");
    if (!zip || !zip[0]) {
        printf("SKIP: FIRESTAFF_DM2_FMTOWNS_ZIP not set\n");
        return 0;
    }
    uint8_t *data = NULL;
    size_t size = 0;
    int rc = firestaff_zip_extract_by_suffix(zip, ".cue", &data, &size);
    if (rc != 0) {
        fprintf(stderr, "FAIL: could not extract .cue from %s\n", zip);
        return 1;
    }
    if (size == 0 || !data) {
        fprintf(stderr, "FAIL: .cue extracted but empty\n");
        free(data);
        return 1;
    }
    printf("OK: extracted .cue (%zu bytes)\n", size);
    free(data);
    return 0;
}

static int test_csb_fmtowns_zip_progress(void) {
    const char *zip = getenv("FIRESTAFF_CSB_FMTOWNS_ZIP");
    static const char *const imageNames[] = {
        "Chaos Strikes Back for FM-Towns.bin",
        "Dungeon Master Chaos Strikes Back (1990)(Victor)(Jp-En).img"
    };
    const char *imageName = NULL;
    FILE *fp = NULL;
    uint8_t *data = NULL;
    size_t size = 0U;
    ZipProgressProbe probe;
    int rc;

    if (!zip || !zip[0] || !(fp = fopen(zip, "rb"))) {
        if (fp) fclose(fp);
        printf("SKIP: authentic CSB FM Towns ZIP is not installed\n");
        return 0;
    }
    fclose(fp);
    for (size_t i = 0U; i < sizeof(imageNames) / sizeof(imageNames[0]); ++i) {
        memset(&probe, 0, sizeof(probe));
        rc = firestaff_zip_extract_by_name_with_progress(
            zip, imageNames[i], &data, &size, observe_zip_progress, &probe);
        if (rc == 0 && data && size > 0U) {
            imageName = imageNames[i];
            break;
        }
        free(data);
        data = NULL;
        size = 0U;
    }
    if (!imageName || rc != 0 || !data || size == 0U || probe.callbacks < 2U ||
        probe.lastCompleted != size || probe.totalBytes != size) {
        fprintf(stderr,
                "FAIL: CSB original IMG progress receipt rc=%d size=%zu "
                "completed=%llu total=%llu callbacks=%u\n",
                rc, size, (unsigned long long)probe.lastCompleted,
                (unsigned long long)probe.totalBytes, probe.callbacks);
        free(data);
        return 1;
    }

    {
        uint8_t *range = NULL;
        size_t range_size = 0U;
        const size_t sample_size = 4096U;
        int range_rc = firestaff_zip_extract_stored_range_by_name(
            zip, imageName, 12345U, sample_size, &range, &range_size);
        if (range_rc == 1) {
            printf("SKIP: authentic CSB FM Towns IMG is compressed, not stored\n");
        } else if (range_rc != 0 || !range || range_size != sample_size ||
                   memcmp(range, data + 12345U, sample_size) != 0) {
            fprintf(stderr,
                    "FAIL: stored-range extraction differs from authentic IMG "
                    "rc=%d size=%zu\n", range_rc, range_size);
            free(range);
            free(data);
            return 1;
        }
        if (range_rc == 0) {
            printf("OK: authentic CSB FM Towns IMG range matches full member\n");
            free(range);
            range = NULL;
            range_size = 0U;
            range_rc = firestaff_zip_extract_stored_range_by_name(
                zip, imageName, (uint64_t)size - sample_size, 0U,
                &range, &range_size);
            if (range_rc != 0 || !range || range_size != sample_size ||
                memcmp(range, data + size - sample_size, sample_size) != 0) {
                fprintf(stderr,
                        "FAIL: stored-range to-member-end differs from "
                        "authentic IMG rc=%d size=%zu\n",
                        range_rc, range_size);
                free(range);
                free(data);
                return 1;
            }
            printf("OK: authentic CSB FM Towns IMG end-range matches full member\n");
        }
        free(range);
    }
    free(data);
    printf("OK: authentic CSB FM Towns IMG reported %u monotonic progress callbacks\n",
           probe.callbacks);

    memset(&probe, 0, sizeof(probe));
    probe.cancelOnFirst = 1;
    data = NULL;
    size = 0U;
    rc = firestaff_zip_extract_by_name_with_progress(
        zip, imageName, &data, &size, observe_zip_progress, &probe);
    if (rc != -2 || data != NULL || size != 0U || probe.callbacks != 1U) {
        fprintf(stderr,
                "FAIL: CSB ZIP cancellation rc=%d data=%p size=%zu callbacks=%u\n",
                rc, (void *)data, size, probe.callbacks);
        free(data);
        return 1;
    }
    printf("OK: authentic CSB FM Towns IMG extraction stops on progress cancellation\n");
    return 0;
}

static int test_csb_amiga_zip_sibling_case(void) {
    const char *zip = getenv("FIRESTAFF_CSB_AMIGA_ZIP");
    char resolved[512];
    uint8_t *dungeon = NULL;
    size_t dungeon_size = 0u;
    int result;

    if (!zip || !zip[0]) {
        printf("SKIP: FIRESTAFF_CSB_AMIGA_ZIP not set\n");
        return 0;
    }
    result = firestaff_zip_resolve_sibling_name(
        zip, "Graphics.DAT", "DUNGEON.DAT", resolved, sizeof(resolved));
    if (result != 1 || strcmp(resolved, "Dungeon.DAT") != 0 ||
        firestaff_zip_extract_by_name(zip, resolved, &dungeon,
                                      &dungeon_size) != 0 ||
        dungeon_size != 2098u) {
        fprintf(stderr,
                "FAIL: CSB Amiga ZIP sibling spelling was not retained "
                "(result=%d member=%s size=%zu)\n",
                result, resolved, dungeon_size);
        free(dungeon);
        return 1;
    }
    free(dungeon);
    printf("OK: authentic CSB Amiga ZIP resolved sibling as %s\n", resolved);
    return 0;
}

static int test_nested_zip_companion_path(void) {
    const char *graphics = "outer.zip::inner.zip::Data/Graphics.DAT";
    const char *expected = "outer.zip::inner.zip::Data/DUNGEON.DAT";
    char companion[512] = {0};

    if (!csb_v1_amiga_selected_companion(graphics, "DUNGEON.DAT",
                                         companion, sizeof(companion)) ||
        strcmp(companion, expected) != 0) {
        fprintf(stderr,
                "FAIL: nested CSB Amiga ZIP companion path changed (%s)\n",
                companion);
        return 1;
    }
    puts("OK: nested CSB Amiga ZIP companion path retained");
    return 0;
}

int main(void) {
    int fails = 0;
    fails += test_null_args();
    fails += test_nonexistent_file();
    fails += test_dm2_fmtowns_cue();
    fails += test_csb_fmtowns_zip_progress();
    fails += test_csb_amiga_zip_sibling_case();
    fails += test_nested_zip_companion_path();
    return fails ? 1 : 0;
}
