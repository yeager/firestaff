#include "dm1_v1_original_save_classifier.h"
#include "dm1_v1_original_save_pc34_handoff.h"
#include "dm1_v1_save_load.h"

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>

#if defined(_WIN32) || defined(_WIN64)
#include <direct.h>
#include <process.h>
#define test_mkdir(p) _mkdir(p)
#define test_rmdir(p) _rmdir(p)
#define test_unlink(p) remove(p)
#define test_setenv(k, v) _putenv_s((k), (v))
#define test_unsetenv(k) _putenv_s((k), "")
#else
#include <unistd.h>
#define test_mkdir(p) mkdir((p), 0700)
#define test_rmdir(p) rmdir(p)
#define test_unlink(p) unlink(p)
#define test_setenv(k, v) setenv((k), (v), 1)
#define test_unsetenv(k) unsetenv((k))
#endif

static int g_pass = 0;
static int g_fail = 0;

static void check_int(const char *label, int got, int want) {
    if (got != want) {
        printf("FAIL %s: got %d want %d\n", label, got, want);
        g_fail++;
    } else {
        g_pass++;
    }
}

static void check_u16(const char *label, uint16_t got, uint16_t want) {
    if (got != want) {
        printf("FAIL %s: got 0x%04X want 0x%04X\n", label, got, want);
        g_fail++;
    } else {
        g_pass++;
    }
}

static void check_u32(const char *label, uint32_t got, uint32_t want) {
    if (got != want) {
        printf("FAIL %s: got 0x%08X want 0x%08X\n", label, got, want);
        g_fail++;
    } else {
        g_pass++;
    }
}

static void check_str_nonempty(const char *label, const char *value) {
    if (!value || !value[0]) {
        printf("FAIL %s: empty string\n", label);
        g_fail++;
    } else {
        g_pass++;
    }
}

static void wr16le(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v & 0xffu);
    p[1] = (uint8_t)((v >> 8) & 0xffu);
}

static void wr16be(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)((v >> 8) & 0xffu);
    p[1] = (uint8_t)(v & 0xffu);
}

static void wr32le(uint8_t *p, uint32_t v) {
    wr16le(p, (uint16_t)(v & 0xffffu));
    wr16le(p + 2, (uint16_t)((v >> 16) & 0xffffu));
}

static void wr32be(uint8_t *p, uint32_t v) {
    wr16be(p, (uint16_t)((v >> 16) & 0xffffu));
    wr16be(p + 2, (uint16_t)(v & 0xffffu));
}

static uint16_t rd16le(const uint8_t *p) {
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint16_t rd16be(const uint8_t *p) {
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static void wr16(uint8_t *p, uint16_t v, int be) {
    if (be) wr16be(p, v);
    else wr16le(p, v);
}

static void wr32(uint8_t *p, uint32_t v, int be) {
    if (be) wr32be(p, v);
    else wr32le(p, v);
}

static uint16_t rd16(const uint8_t *p, int be) {
    return be ? rd16be(p) : rd16le(p);
}

static uint16_t checksum_first_half(const uint8_t *header, int be) {
    uint16_t acc = 0;
    for (size_t i = 0; i < 32u; i++) {
        acc = (uint16_t)(acc + rd16(header + (i * 8u) + 0u, be));
        acc = (uint16_t)(acc ^ rd16(header + (i * 8u) + 2u, be));
        acc = (uint16_t)(acc - rd16(header + (i * 8u) + 4u, be));
        acc = (uint16_t)(acc ^ rd16(header + (i * 8u) + 6u, be));
    }
    return acc;
}

static uint16_t checksum_second_half_plain(const uint8_t *header, int be) {
    uint16_t sum = 0;
    for (size_t i = 128u; i < 256u; i++) {
        sum = (uint16_t)(sum + rd16(header + (i * 2u), be));
    }
    return sum;
}

static void xor_obfuscate_second_half(uint8_t *header, uint16_t key, int be) {
    uint16_t rolling_key = key;
    for (size_t i = 128u; i < 256u; i++) {
        uint8_t *word = header + (i * 2u);
        uint16_t v = rd16(word, be);
        wr16(word, (uint16_t)(v ^ rolling_key), be);
        rolling_key = (uint16_t)(rolling_key + (uint16_t)(256u - i));
    }
}

static void build_original_header(uint8_t header[DM1_ORIGINAL_SAVE_HEADER_BYTES],
                                  uint8_t format_id,
                                  int big_endian,
                                  uint32_t game_id) {
    memset(header, 0, DM1_ORIGINAL_SAVE_HEADER_BYTES);

    for (size_t i = 0; i < 127u; i++) {
        wr16(header + (i * 2u),
             (uint16_t)(0x1111u + (uint16_t)(i * 37u)),
             big_endian);
    }
    wr16(header + (10u * 2u), 0x2468u, big_endian);

    header[298] = 1u;
    header[299] = format_id;
    wr32(header + 300u, 0x01020304u, big_endian);
    wr16(header + 304u, 1u, big_endian);
    wr32(header + 306u, game_id, big_endian);
    for (size_t i = 0; i < 16u; i++) {
        wr16(header + 310u + (i * 2u),
             (uint16_t)(0x2000u + i),
             big_endian);
        wr16(header + 342u + (i * 2u),
             (uint16_t)(0x3000u + (i * 3u)),
             big_endian);
    }
    wr16(header + 374u, 9u, big_endian);
    wr16(header + 376u, 10u, big_endian);
    memcpy(header + 378u, "firestaff-test-additional-data", 30u);

    {
        uint16_t second_sum = checksum_second_half_plain(header, big_endian);
        uint16_t first_before_last = checksum_first_half(header, big_endian);
        uint16_t last = (uint16_t)(rd16(header + 254u, big_endian) ^
                                   first_before_last ^
                                   second_sum);
        wr16(header + 254u, last, big_endian);
    }

    xor_obfuscate_second_half(header, rd16(header + (10u * 2u), big_endian), big_endian);
}

static void test_null_and_absent(void) {
    DM1OriginalSaveClassifyResult r;

    check_int("NULL result rejected",
              dm1_v1_original_save_classify_bytes(NULL, 0, NULL), 0);
    check_int("NULL bytes rejected",
              dm1_v1_original_save_classify_bytes(NULL, 7, &r), 0);
    check_int("empty bytes classify",
              dm1_v1_original_save_classify_bytes((const uint8_t *)"", 0, &r), 1);
    check_int("empty bytes absent shape", r.shape, DM1_ORIGINAL_SAVE_SHAPE_ABSENT);
    check_int("empty bytes absent readiness", r.readiness, DM1_ORIGINAL_SAVE_READY_ABSENT);
}

static void test_firestaff_native_rejected_as_original(void) {
    uint8_t bytes[64];
    DM1OriginalSaveClassifyResult r;
    memset(bytes, 0, sizeof(bytes));
    memcpy(bytes, DM1_SAVE_MAGIC, 8u);

    check_int("Firestaff native classify",
              dm1_v1_original_save_classify_bytes(bytes, sizeof(bytes), &r), 1);
    check_int("Firestaff native shape", r.shape, DM1_ORIGINAL_SAVE_SHAPE_FIRESTAFF_NATIVE);
    check_int("Firestaff native readiness", r.readiness, DM1_ORIGINAL_SAVE_READY_NOT_ORIGINAL);
    check_int("Firestaff native not import-blocked", r.import_blocked_until_roundtrip, 0);
}

static void test_original_dm1_little_endian(void) {
    uint8_t bytes[800];
    DM1OriginalSaveClassifyResult r;
    memset(bytes, 0x5a, sizeof(bytes));
    build_original_header(bytes, DM1_ORIGINAL_SAVE_FORMAT_ATARI_ST, 0,
                          0x12345678u);

    check_int("LE original classify",
              dm1_v1_original_save_classify_bytes(bytes, sizeof(bytes), &r), 1);
    check_int("LE original shape", r.shape, DM1_ORIGINAL_SAVE_SHAPE_ORIGINAL_DM1);
    check_int("LE original readiness", r.readiness, DM1_ORIGINAL_SAVE_READY_CLASSIFIED_HEADER_ONLY);
    check_int("LE header checksum ok", r.header_checksum_ok, 1);
    check_int("LE import blocked", r.import_blocked_until_roundtrip, 1);
    check_u16("LE format id", r.format_id,
              DM1_ORIGINAL_SAVE_FORMAT_ATARI_ST);
    check_u16("LE useless byte", r.useless, 1u);
    check_u32("LE game id", r.game_id, 0x12345678u);
    check_u16("LE platform", r.platform, 9u);
    check_u16("LE dungeon", r.dungeon_id, 10u);
    check_u16("LE keys nonzero", r.save_part_key_count_nonzero, 16u);
    check_u16("LE checksums nonzero", r.save_part_checksum_count_nonzero, 16u);
}

static void test_original_dm1_big_endian(void) {
    uint8_t bytes[800];
    DM1OriginalSaveClassifyResult r;
    memset(bytes, 0xa5, sizeof(bytes));
    build_original_header(bytes, DM1_ORIGINAL_SAVE_FORMAT_ATARI_ST, 1,
                          0x89abcdefu);

    check_int("BE original classify",
              dm1_v1_original_save_classify_bytes(bytes, sizeof(bytes), &r), 1);
    check_int("BE original shape", r.shape, DM1_ORIGINAL_SAVE_SHAPE_ORIGINAL_DM1);
    check_int("BE checksum ok", r.header_checksum_ok, 1);
    check_u32("BE game id", r.game_id, 0x89abcdefu);
}

static void test_original_dm1_pc34_importer_candidate(void) {
    uint8_t bytes[800];
    DM1OriginalSaveClassifyResult r;
    memset(bytes, 0x33, sizeof(bytes));
    build_original_header(bytes, 5u, 0, 0x34345043u);

    check_int("PC34 original classify",
              dm1_v1_original_save_classify_bytes(bytes, sizeof(bytes), &r), 1);
    check_int("PC34 original shape",
              r.shape, DM1_ORIGINAL_SAVE_SHAPE_ORIGINAL_DM1_PC34);
    check_int("PC34 readiness",
              r.readiness, DM1_ORIGINAL_SAVE_READY_CLASSIFIED_HEADER_ONLY);
    check_int("PC34 checksum ok", r.header_checksum_ok, 1);
    check_int("PC34 importer candidate", r.pc34_importer_candidate, 1);
    check_int("PC34 header-only not loader envelope",
              r.pc34_loader_part_envelope_candidate, 0);
    check_int("PC34 header-only part ok count",
              r.save_part_loader_envelope_ok_count, 0);
    check_int("PC34 still blocked until real roundtrip",
              r.import_blocked_until_roundtrip, 1);
    check_u16("PC34 format id", r.format_id, 5u);
    check_u16("PC34 platform", r.platform, 9u);
    check_u16("PC34 dungeon", r.dungeon_id, 10u);
}

static void test_rejects_mutated_header(void) {
    uint8_t bytes[800];
    DM1OriginalSaveClassifyResult r;
    memset(bytes, 0, sizeof(bytes));
    build_original_header(bytes, 1u, 0, 0x11112222u);
    bytes[257] ^= 0x40u;

    check_int("mutated original classify",
              dm1_v1_original_save_classify_bytes(bytes, sizeof(bytes), &r), 1);
    check_int("mutated original rejected", r.shape, DM1_ORIGINAL_SAVE_SHAPE_REJECTED);
    check_int("mutated original checksum bad", r.header_checksum_ok, 0);
}

static void test_compat_family_and_unknown_format(void) {
    uint8_t bytes[800];
    DM1OriginalSaveClassifyResult r;
    memset(bytes, 0, sizeof(bytes));
    build_original_header(bytes, 2u, 0, 0x01010101u);
    check_int("compat family classify",
              dm1_v1_original_save_classify_bytes(bytes, sizeof(bytes), &r), 1);
    check_int("compat family shape", r.shape, DM1_ORIGINAL_SAVE_SHAPE_ORIGINAL_COMPAT_FAMILY);
    check_int("compat family still header-only",
              r.readiness, DM1_ORIGINAL_SAVE_READY_CLASSIFIED_HEADER_ONLY);
    check_int("compat family not PC34 candidate", r.pc34_importer_candidate, 0);

    build_original_header(bytes, 99u, 0, 0x02020202u);
    check_int("unknown format classify",
              dm1_v1_original_save_classify_bytes(bytes, sizeof(bytes), &r), 1);
    check_int("unknown format rejected", r.shape, DM1_ORIGINAL_SAVE_SHAPE_REJECTED);
    check_int("unknown format readiness rejected", r.readiness, DM1_ORIGINAL_SAVE_READY_REJECTED);
}

static int make_temp_root(char out[DM1_ORIGINAL_SAVE_PATH_MAX]) {
#if defined(_WIN32) || defined(_WIN64)
    int pid = _getpid();
    for (int i = 0; i < 32; i++) {
        int n = snprintf(out, DM1_ORIGINAL_SAVE_PATH_MAX,
                         "dm1_original_save_classifier_%d_%d", pid, i);
        if (n <= 0 || n >= DM1_ORIGINAL_SAVE_PATH_MAX) return 0;
        if (test_mkdir(out) == 0) return 1;
    }
    return 0;
#else
    strncpy(out, "/tmp/dm1_original_save_classifier_XXXXXX",
            DM1_ORIGINAL_SAVE_PATH_MAX - 1u);
    out[DM1_ORIGINAL_SAVE_PATH_MAX - 1u] = '\0';
    return mkdtemp(out) != NULL;
#endif
}

static int write_file(const char *path, const uint8_t *bytes, size_t size) {
    FILE *fp = fopen(path, "wb");
    if (!fp) return 0;
    if (size > 0u && fwrite(bytes, 1, size, fp) != size) {
        fclose(fp);
        return 0;
    }
    return fclose(fp) == 0;
}

static void cleanup_root(const char *root) {
    char path[DM1_ORIGINAL_SAVE_PATH_MAX];
    if (!root || !root[0]) return;
    for (int i = 0; i < (int)DM1_ORIGINAL_SAVE_DEFAULT_CANDIDATE_COUNT; i++) {
        if (dm1_v1_original_save_candidate_path(root, i, path)) {
            test_unlink(path);
        }
    }
    snprintf(path, sizeof(path), "%s/slot-seven-real-save.bin", root);
    test_unlink(path);
    snprintf(path, sizeof(path), "%s/nested/saves/slot-eight-real-save.bin", root);
    test_unlink(path);
    snprintf(path, sizeof(path), "%s/nested/saves/readme.txt", root);
    test_unlink(path);
    snprintf(path, sizeof(path), "%s/nested/saves", root);
    test_rmdir(path);
    snprintf(path, sizeof(path), "%s/nested", root);
    test_rmdir(path);
    test_rmdir(root);
}

static void test_root_manifest(void) {
    char root[DM1_ORIGINAL_SAVE_PATH_MAX];
    char path[DM1_ORIGINAL_SAVE_PATH_MAX];
    uint8_t bytes[800];
    DM1OriginalSaveManifest manifest;

    if (!make_temp_root(root)) {
        printf("FAIL temp root\n");
        g_fail++;
        return;
    }

    memset(bytes, 0, sizeof(bytes));
    build_original_header(bytes, 5u, 0, 0x0badc0deu);
    check_int("candidate path 0",
              dm1_v1_original_save_candidate_path(root, 0, path), 1);
    check_int("write DMSAVE.DAT", write_file(path, bytes, sizeof(bytes)), 1);

    check_int("candidate path 1",
              dm1_v1_original_save_candidate_path(root, 1, path), 1);
    memset(bytes, 0, sizeof(bytes));
    memcpy(bytes, DM1_SAVE_MAGIC, 8u);
    check_int("write DMSAVE.BAK", write_file(path, bytes, sizeof(bytes)), 1);

    check_int("root manifest classify",
              dm1_v1_original_save_classify_root(root, &manifest), 1);
    check_int("manifest candidate count", manifest.candidate_count,
              (int)DM1_ORIGINAL_SAVE_DEFAULT_CANDIDATE_COUNT);
    check_int("manifest present count", manifest.present_count, 2);
    check_int("manifest classified count", manifest.classified_count, 1);
    check_int("manifest original dm1 count", manifest.original_dm1_count, 1);
    check_int("manifest original dm1 pc34 count",
              manifest.original_dm1_pc34_count, 1);
    check_int("manifest pc34 importer candidate count",
              manifest.pc34_importer_candidate_count, 1);
    check_int("manifest Firestaff native count", manifest.firestaff_native_count, 1);

    cleanup_root(root);
}

static int corpus_path_contains(const DM1OriginalSaveCorpusManifest *corpus,
                                const char *needle) {
    if (!corpus || !needle) return 0;
    for (int i = 0; i < corpus->present_count &&
                    i < (int)DM1_ORIGINAL_SAVE_CORPUS_CANDIDATE_CAP; ++i) {
        if (strstr(corpus->paths[i], needle) != NULL) return 1;
    }
    return 0;
}

static int corpus_loader_envelope_ok_count(
    const DM1OriginalSaveCorpusManifest *corpus) {
    int count = 0;
    if (!corpus) return 0;
    for (int i = 0; i < corpus->present_count &&
                    i < (int)DM1_ORIGINAL_SAVE_CORPUS_CANDIDATE_CAP; ++i) {
        if (corpus->results[i].pc34_loader_part_envelope_candidate &&
            corpus->results[i].save_part_loader_envelope_ok_count == 5) {
            ++count;
        }
    }
    return count;
}

static void test_corpus_manifest_finds_arbitrary_real_save_name(void) {
    char root[DM1_ORIGINAL_SAVE_PATH_MAX];
    char path[DM1_ORIGINAL_SAVE_PATH_MAX];
    char nested[DM1_ORIGINAL_SAVE_PATH_MAX];
    uint8_t bytes[4096];
    size_t bytes_written = 0u;
    DM1OriginalSavePC34FixtureSpec fixture;
    DM1OriginalSaveManifest fixed;
    DM1OriginalSaveCorpusManifest corpus;

    if (!make_temp_root(root)) {
        printf("FAIL temp root corpus\n");
        g_fail++;
        return;
    }

    memset(&fixture, 0, sizeof(fixture));
    fixture.champion_count = 2;
    fixture.map_index = 0;
    fixture.map_x = 4;
    fixture.map_y = 6;
    fixture.direction = 1;
    fixture.active_champion_index = 0;
    fixture.current_active_group_count = 1;
    fixture.maximum_active_group_count = 3;
    fixture.event_count = 3;
    fixture.event_maximum_count = 4;
    fixture.game_time = 1234u;
    fixture.game_id = 0x534c4f54u;
    check_int("build arbitrary original save fixture",
              dm1_v1_original_save_pc34_build_handoff_fixture_bytes(
                  &fixture, bytes, sizeof(bytes), &bytes_written),
              0);
    snprintf(path, sizeof(path), "%s/slot-seven-real-save.bin", root);
    check_int("write arbitrary original save name",
              write_file(path, bytes, bytes_written), 1);
    snprintf(nested, sizeof(nested), "%s/nested", root);
    check_int("create nested corpus dir", test_mkdir(nested) == 0, 1);
    snprintf(nested, sizeof(nested), "%s/nested/saves", root);
    check_int("create nested saves corpus dir", test_mkdir(nested) == 0, 1);
    snprintf(path, sizeof(path), "%s/nested/saves/slot-eight-real-save.bin",
             root);
    check_int("write nested arbitrary original save name",
              write_file(path, bytes, bytes_written), 1);
    snprintf(path, sizeof(path), "%s/nested/saves/readme.txt", root);
    check_int("write nested rejected corpus file",
              write_file(path, (const uint8_t *)"not-a-save", 10u), 1);

    check_int("fixed root manifest ignores arbitrary save filename",
              dm1_v1_original_save_classify_root(root, &fixed), 1);
    check_int("fixed manifest present count for arbitrary save",
              fixed.present_count, 0);

    check_int("corpus root manifest scans arbitrary save filename",
              dm1_v1_original_save_classify_corpus_root(root, &corpus), 1);
    check_int("corpus capacity",
              corpus.candidate_capacity,
              (int)DM1_ORIGINAL_SAVE_CORPUS_CANDIDATE_CAP);
    check_int("corpus scanned file count", corpus.scanned_file_count, 3);
    check_int("corpus retained header candidate count", corpus.present_count, 2);
    check_int("corpus classified count", corpus.classified_count, 2);
    check_int("corpus original dm1 pc34 count",
              corpus.original_dm1_pc34_count, 2);
    check_int("corpus pc34 importer candidate count",
              corpus.pc34_importer_candidate_count, 2);
    check_int("corpus pc34 loader envelope count",
              corpus.pc34_loader_part_envelope_count, 2);
    check_int("corpus result loader envelope candidates",
              corpus_loader_envelope_ok_count(&corpus), 2);
    check_int("corpus rejected nested text file",
              corpus.rejected_count, 1);
    check_int("corpus path records arbitrary filename",
              corpus_path_contains(&corpus, "slot-seven-real-save.bin"), 1);
    check_int("corpus path records nested arbitrary filename",
              corpus_path_contains(&corpus, "slot-eight-real-save.bin"), 1);

    cleanup_root(root);
}

static void test_configured_corpus_root_discovers_canonical_save_tree(void) {
    static const char *const env_names[] = {
        "FIRESTAFF_DM1_PC34_SAVE_CORPUS",
        "FIRESTAFF_DM1_ORIGINAL_SAVE_DIR",
        "FIRESTAFF_DM1_DATA_DIR",
        "FIRESTAFF_DM1_CANONICAL_DIR",
        "FIRESTAFF_DATA_DIR"
    };
    char root[DM1_ORIGINAL_SAVE_PATH_MAX];
    char canonical[DM1_ORIGINAL_SAVE_PATH_MAX];
    char saves[DM1_ORIGINAL_SAVE_PATH_MAX];
    char save_path[DM1_ORIGINAL_SAVE_PATH_MAX];
    char resolved[DM1_ORIGINAL_SAVE_PATH_MAX];
    char previous[sizeof(env_names) / sizeof(env_names[0])]
                 [DM1_ORIGINAL_SAVE_PATH_MAX];
    int had_previous[sizeof(env_names) / sizeof(env_names[0])];
    uint8_t bytes[800];

    if (!make_temp_root(root)) {
        printf("FAIL temp root configured corpus\n");
        g_fail++;
        return;
    }
    for (size_t i = 0u; i < sizeof(env_names) / sizeof(env_names[0]); ++i) {
        const char *value = getenv(env_names[i]);
        had_previous[i] = value && value[0];
        previous[i][0] = '\0';
        if (had_previous[i]) {
            strncpy(previous[i], value, sizeof(previous[i]) - 1u);
            previous[i][sizeof(previous[i]) - 1u] = '\0';
        }
        (void)test_unsetenv(env_names[i]);
    }

    snprintf(canonical, sizeof(canonical), "%s/canonical-dm1", root);
    snprintf(saves, sizeof(saves), "%s/saves", canonical);
    check_int("create canonical DM1 root", test_mkdir(canonical) == 0, 1);
    check_int("create canonical saves root", test_mkdir(saves) == 0, 1);
    memset(bytes, 0, sizeof(bytes));
    build_original_header(bytes, 5u, 0, 0x43414e4fu);
    snprintf(save_path, sizeof(save_path), "%s/DMSAVE.DAT", saves);
    check_int("write canonical PC34 DMSAVE",
              write_file(save_path, bytes, sizeof(bytes)), 1);
    check_int("configure canonical DM1 root",
              test_setenv("FIRESTAFF_DM1_CANONICAL_DIR", canonical) == 0, 1);
    check_int("resolve canonical save tree",
              dm1_v1_original_save_resolve_configured_corpus_root(resolved), 1);
    check_int("resolver selects canonical parent with qualifying DMSAVE",
              strcmp(resolved, canonical) == 0, 1);

    test_unlink(save_path);
    test_rmdir(saves);
    test_rmdir(canonical);
    test_rmdir(root);
    for (size_t i = 0u; i < sizeof(env_names) / sizeof(env_names[0]); ++i) {
        if (had_previous[i]) {
            (void)test_setenv(env_names[i], previous[i]);
        } else {
            (void)test_unsetenv(env_names[i]);
        }
    }
}

static void test_helpers(void) {
    char root[DM1_ORIGINAL_SAVE_PATH_MAX];
    char path[DM1_ORIGINAL_SAVE_PATH_MAX];
    check_int("default root resolves", dm1_v1_original_save_default_root(root), 1);
    check_int("default root non-empty", root[0] ? 1 : 0, 1);
    check_int("candidate 0 path",
              dm1_v1_original_save_candidate_path("/tmp/dm1", 0, path), 1);
    check_int("candidate suffix",
              strstr(path, "DMSAVE.DAT") != NULL ? 1 : 0, 1);
    check_int("bad candidate rejected",
              dm1_v1_original_save_candidate_path("/tmp/dm1", 99, path), 0);
    check_str_nonempty("shape name",
                       dm1_v1_original_save_shape_name(DM1_ORIGINAL_SAVE_SHAPE_ORIGINAL_DM1));
    check_str_nonempty("pc34 shape name",
                       dm1_v1_original_save_shape_name(DM1_ORIGINAL_SAVE_SHAPE_ORIGINAL_DM1_PC34));
    check_str_nonempty("readiness name",
                       dm1_v1_original_save_readiness_name(DM1_ORIGINAL_SAVE_READY_CLASSIFIED_HEADER_ONLY));
    check_str_nonempty("source evidence",
                       dm1_v1_original_save_source_evidence());
}

int main(void) {
    test_null_and_absent();
    test_firestaff_native_rejected_as_original();
    test_original_dm1_little_endian();
    test_original_dm1_big_endian();
    test_original_dm1_pc34_importer_candidate();
    test_rejects_mutated_header();
    test_compat_family_and_unknown_format();
    test_root_manifest();
    test_corpus_manifest_finds_arbitrary_real_save_name();
    test_configured_corpus_root_discovers_canonical_save_tree();
    test_helpers();

    printf("DM1 original save classifier: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
