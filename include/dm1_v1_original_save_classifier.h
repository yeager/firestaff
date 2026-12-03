#ifndef DM1_V1_ORIGINAL_SAVE_CLASSIFIER_H
#define DM1_V1_ORIGINAL_SAVE_CLASSIFIER_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * DM1 V1 original-save classifier.
 *
 * This is a bounded readiness gate for original DMSAVE.DAT / DMSAVE.BAK
 * shaped bytes.  It validates only the ReDMCSB save-header envelope:
 * 512-byte DM_SAVE_HEADER, first-half checksum, second-half XOR
 * obfuscation, and the stable metadata fields needed before any importer
 * can be trusted.
 *
 * It deliberately does not load the save into GameWorld_Compat and does
 * not claim compatibility.  Full compatibility still requires real original
 * bytes to round-trip through the Firestaff runtime and writer.
 *
 * Source-lock:
 *   ReDMCSB DEFS.H:468-480   DM_SAVE_HEADER layout
 *   ReDMCSB DEFS.H:500-508   header key index + FormatID constants
 *   ReDMCSB SAVEHEAD.C:30-54 F0429 read/check/deobfuscate
 *   ReDMCSB SAVEHEAD.C:76-104 F0430 write/check/obfuscate
 *   ReDMCSB READWRIT.C:191-209 F0417 XOR/checksum pass
 *   ReDMCSB LOADSAVE.C:1590-1628 F0433 save header + parts
 *   ReDMCSB LOADSAVE.C:2665-2722 F0435 load header + global data
 */

#define DM1_ORIGINAL_SAVE_HEADER_BYTES 512u
#define DM1_ORIGINAL_SAVE_MIN_BYTES    512u
#define DM1_ORIGINAL_SAVE_PATH_MAX     512u
#define DM1_ORIGINAL_SAVE_DEFAULT_CANDIDATE_COUNT 4u
#define DM1_ORIGINAL_SAVE_CORPUS_CANDIDATE_CAP 32u

typedef enum {
    DM1_ORIGINAL_SAVE_SHAPE_ABSENT = 0,
    DM1_ORIGINAL_SAVE_SHAPE_FIRESTAFF_NATIVE = 1,
    DM1_ORIGINAL_SAVE_SHAPE_ORIGINAL_DM1 = 2,
    DM1_ORIGINAL_SAVE_SHAPE_ORIGINAL_COMPAT_FAMILY = 3,
    DM1_ORIGINAL_SAVE_SHAPE_REJECTED = 4,
    DM1_ORIGINAL_SAVE_SHAPE_ORIGINAL_DM1_PC34 = 5
} DM1OriginalSaveShape;

/* LOADSAVE.C F0435 platform and format IDs stored in original save headers.
 * These are authenticated save fields, not host OS IDs. */
enum {
    DM1_ORIGINAL_SAVE_FORMAT_ATARI_ST = 1,
    DM1_ORIGINAL_SAVE_FORMAT_AMIGA36_PC34 = 5,
    DM1_ORIGINAL_SAVE_PLATFORM_AMIGA = 3,
    DM1_ORIGINAL_SAVE_PLATFORM_PC = 9
};

typedef enum {
    DM1_ORIGINAL_SAVE_READY_ABSENT = 0,
    DM1_ORIGINAL_SAVE_READY_CLASSIFIED_HEADER_ONLY = 1,
    DM1_ORIGINAL_SAVE_READY_NOT_ORIGINAL = 2,
    DM1_ORIGINAL_SAVE_READY_REJECTED = 3
} DM1OriginalSaveReadiness;

typedef struct {
    DM1OriginalSaveShape shape;
    DM1OriginalSaveReadiness readiness;
    uint64_t size_bytes;
    uint16_t header_key;
    uint16_t format_id;
    uint16_t useless;
    uint32_t game_id;
    uint8_t save_and_play;
    uint16_t platform;
    uint16_t dungeon_id;
    uint16_t save_part_key_count_nonzero;
    uint16_t save_part_checksum_count_nonzero;
    uint16_t save_part_loader_envelope_ok_count;
    uint32_t save_part_loader_envelope_payload_bytes;
    /* CEDTINCD.C F7057 authenticates the five length-prefixed parts, while
     * LOADSAVE.C F0435 owns bytes after that envelope (portraits/tail). Keep
     * their exact boundary in corpus provenance without decoding the tail. */
    uint32_t save_part_loader_envelope_end_offset;
    uint32_t save_part_loader_trailing_byte_count;
    uint16_t header_expected_checksum;
    uint16_t header_actual_checksum;
    uint32_t prefix_checksum32;
    int header_checksum_ok;
    int import_blocked_until_roundtrip;
    int pc34_importer_candidate;
    int pc34_loader_part_envelope_candidate;
    /* ReDMCSB LOADSAVE.C F0435 probes the automatic backup only when the
     * primary save cannot be opened. This result was classified from that
     * sibling backup, never from a rejected primary payload. */
    int resume_uses_backup;
    char reason[96];
} DM1OriginalSaveClassifyResult;

/* Read-only SAVEHEAD.C F0429 envelope receipt. No body bytes are decoded. */
typedef struct {
    int header_size_ok;
    int decoded;
    int checksum_ok;
    uint16_t expected_checksum;
    uint16_t actual_checksum;
    uint16_t format_id;
    uint16_t platform;
    uint16_t dungeon_id;
} Dm1V1OriginalSavePc34HeaderDecodeReceipt;

int dm1_v1_original_save_pc34_decode_header_receipt(
    const uint8_t *bytes, size_t size,
    Dm1V1OriginalSavePc34HeaderDecodeReceipt *out_receipt);

typedef struct {
    char root[DM1_ORIGINAL_SAVE_PATH_MAX];
    int candidate_count;
    int present_count;
    int classified_count;
    int original_dm1_count;
    int original_dm1_pc34_count;
    int pc34_importer_candidate_count;
    int pc34_loader_part_envelope_count;
    int firestaff_native_count;
    DM1OriginalSaveClassifyResult results[DM1_ORIGINAL_SAVE_DEFAULT_CANDIDATE_COUNT];
    char paths[DM1_ORIGINAL_SAVE_DEFAULT_CANDIDATE_COUNT][DM1_ORIGINAL_SAVE_PATH_MAX];
} DM1OriginalSaveManifest;

typedef struct {
    char root[DM1_ORIGINAL_SAVE_PATH_MAX];
    int candidate_capacity;
    /* Every regular file seen below root. `present_count` below is only
     * header-qualified ReDMCSB save material retained for full inspection. */
    int scanned_file_count;
    int present_count;
    int classified_count;
    int original_dm1_count;
    int original_dm1_pc34_count;
    int pc34_importer_candidate_count;
    int pc34_loader_part_envelope_count;
    int firestaff_native_count;
    int rejected_count;
    int truncated_count;
    DM1OriginalSaveClassifyResult
        results[DM1_ORIGINAL_SAVE_CORPUS_CANDIDATE_CAP];
    char paths[DM1_ORIGINAL_SAVE_CORPUS_CANDIDATE_CAP]
              [DM1_ORIGINAL_SAVE_PATH_MAX];
} DM1OriginalSaveCorpusManifest;

int dm1_v1_original_save_default_root(char out_root[DM1_ORIGINAL_SAVE_PATH_MAX]);

/* Resolve the bounded set of configured DM1 save/data roots to a directory
 * that actually contains a classifier-qualified PC 3.4 save when one is
 * available. Explicit corpus/save roots remain authoritative. The resolver
 * never searches arbitrary host locations and never manufactures save data. */
int dm1_v1_original_save_resolve_configured_corpus_root(
    char out_root[DM1_ORIGINAL_SAVE_PATH_MAX]);

int dm1_v1_original_save_candidate_path(
    const char *root,
    int candidate_index,
    char out_path[DM1_ORIGINAL_SAVE_PATH_MAX]);

int dm1_v1_original_save_classify_bytes(
    const uint8_t *bytes,
    size_t size,
    DM1OriginalSaveClassifyResult *out_result);

/* Classify a resume source. When `path` is absent, this also classifies its
 * `.bak` sibling, matching the F0435 open-failure-only backup rule. */
int dm1_v1_original_save_classify_file(
    const char *path,
    DM1OriginalSaveClassifyResult *out_result);

int dm1_v1_original_save_classify_root(
    const char *root,
    DM1OriginalSaveManifest *out_manifest);

int dm1_v1_original_save_classify_corpus_root(
    const char *root,
    DM1OriginalSaveCorpusManifest *out_manifest);

const char *dm1_v1_original_save_shape_name(DM1OriginalSaveShape shape);
const char *dm1_v1_original_save_readiness_name(DM1OriginalSaveReadiness readiness);
const char *dm1_v1_original_save_source_evidence(void);

#ifdef __cplusplus
}
#endif

#endif /* DM1_V1_ORIGINAL_SAVE_CLASSIFIER_H */
