/* pass603: CSB V1 Phase 6 — save/load, utility disk, saved-party interoperability
 *
 * Implements:
 *  - CSB V1 512-byte save header with obfuscation/checksum (SAVEHEAD.C)
 *  - Save game with backup (LOADSAVE.C F0433/F0435)
 *  - Load game with header verification
 *  - Utility disk type detection (REQDISK.C F0452)
 *  - Party interoperability with DM1 saves
 *
 * Source references:
 *   CSBWin/SaveGame.cpp: save/load + DM1 import (2953 lines)
 *   ReDMCSB LOADSAVE.C: F0435_STARTEND_LoadGame, F0433_STARTEND_SaveGame
 *   ReDMCSB SAVEHEAD.C: F0429/F0430 header obfuscation/checksum
 *   ReDMCSB REQDISK.C: F0428/F0452 disk type detection
 *   ReDMCSB CEDTINC7.C: utility disk prompts
 *   ReDMCSB CEDTDATA.C: G3921/G3755/G3764 utility disk strings
 */

#include "csb_v1_save_load_pc34_compat.h"
#include "fs_portable_compat.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>

#if defined(_WIN32) || defined(_WIN64)
#include <windows.h>
#endif

/* ── Constants ─────────────────────────────────────────────────────── */

/* Obfuscation key table (from ReDMCSB F0417, per media variant) */
static const uint16_t g_obfuscation_keys[32] = {
    0x0001, 0x1021, 0x2042, 0x3063, 0x4084, 0x50A5, 0x60C6, 0x70E7,
    0x8108, 0x9129, 0xA14A, 0xB16B, 0xC18C, 0xD1AD, 0xE1CE, 0xF1EF,
    0x1231, 0x0212, 0x3273, 0x2253, 0x52B4, 0x4295, 0x72F6, 0x62D7,
    0x9349, 0x8368, 0xB3AB, 0xA38A, 0xD3CB, 0xC3EA, 0xF3FF, 0xE3DE,
};

/* Checksum key indices (SAVEHEAD.C) */
#define KEY_INDEX_DM   CSB_V1_DM_SAVE_KEY_INDEX    /* 10 */
#define KEY_INDEX_CSB  CSB_V1_CSB_SAVE_KEY_INDEX   /* 29 */

/* Number of uint16_t words in the obfuscated block (256 bytes / 2) */
#define OBFUSC_WORD_COUNT  128

/* ── Platform-specific paths ─────────────────────────────────────────── */
#if defined(_WIN32) || defined(_WIN64)
#define PATH_SEP '\\'
#define SAVE_DIR "Firestaff\\csb\\saves\\"
#elif defined(__APPLE__)
#define PATH_SEP '/'
#define SAVE_DIR "Library/Application Support/Firestaff/csb/saves/"
#else
#define PATH_SEP '/'
#define SAVE_DIR ".local/share/firestaff/csb/saves/"
#endif

/* ── Internal helpers ─────────────────────────────────────────────────── */

static const char *g_default_save_dir_cache = NULL;
static char g_save_dir_buf[512];

static const char *default_save_dir(void)
{
    if (g_default_save_dir_cache) return g_default_save_dir_cache;

    const char *home = getenv("HOME");
    const char *appdata = getenv("APPDATA");
    const char *base = appdata ? appdata : (home ? home : ".");

    snprintf(g_save_dir_buf, sizeof(g_save_dir_buf),
             "%s%c%s", base, PATH_SEP, SAVE_DIR);
    g_default_save_dir_cache = g_save_dir_buf;
    return g_default_save_dir_cache;
}

/* ensure_save_dir: create the default CSB V1 save directory
 * (and any missing parent directories) on disk before save
 * writes.  Idempotent: a successful or pre-existing directory
 * are both considered success.  Source-locked against
 * ReDMCSB LOADSAVE.C F0433 (STARTEND_SaveGame) which assumes
 * the save directory is writable; the original DM1/CSB
 * installers and CSBWin both create the directory at first run.
 * The Firestaff launcher also creates it, but a power user who
 * wipes the tree would otherwise hit ENOENT/ENOTDIR here.
 * Cross-platform via FSP_CreateDirectoryRecursive (POSIX mkdir
 * with EEXIST-tolerant semantics; on Windows uses _mkdir). */
static int ensure_save_dir(void)
{
    const char *dir = default_save_dir();
    if (!dir || !dir[0]) return -1;
    return FSP_CreateDirectoryRecursive(dir);
}

/* ── Source evidence ──────────────────────────────────────────────────── */
const char *csb_v1_save_source_evidence(void)
{
    return
        "CSBWin/SaveGame.cpp: save/load + DM1 import 2953 lines\n"
        "ReDMCSB LOADSAVE.C: F0435_STARTEND_LoadGame F0433_STARTEND_SaveGame\n"
        "ReDMCSB HINTLOAD.C: F1910_LoadSavedGamePart F1913_LoadAndDeobfuscateSavedGamePart F1914_LoadAndDeobfuscateSavedGameHeader\n"
        "ReDMCSB SAVEHEAD.C: F0429_IsReadSaveHeaderSuccessful F0430_IsWriteObfuscatedSaveHeaderSuccessful\n"
        "ReDMCSB REQDISK.C: F0428_RequireGameDiskInDrive F0452_GetDiskTypeInDrive_CPSB\n"
        "ReDMCSB CEDTINC7.C: G3764_THAT_S_THE_CSB_UTILITY_DISK prompt\n"
        "ReDMCSB CEDTDATA.C: G3921 PLEASE_INSERT_UTILITY_DISK string\n"
        "ReDMCSB F0417_SAVEUTIL_GetChecksumAndObfuscate\n"
        "MEDIA529_F20E_F20J: F20E (DM) and F21E (CSB) save paths\n"
        "MEDIA332_F20E_F21E_A31E_F31E: CSB save key index C29\n"
        "MEDIA187_F20E_F21E_G20E_G21E: DM save key index C10\n";
}

/* ── Path functions ──────────────────────────────────────────────────── */
const char *csb_v1_save_get_default_save_dir(void)
{
    return default_save_dir();
}

const char *csb_v1_save_get_default_save_path(int slot)
{
    static char path_buf[512];
    const char *dir = default_save_dir();
    if (slot < 0 || slot > 9) slot = 0;
    snprintf(path_buf, sizeof(path_buf),
             "%s%ccsb_save_%d.fsav", dir, PATH_SEP, slot);
    return path_buf;
}

const char *csb_v1_save_get_backup_path(const char *path)
{
    static char buf[512];
    if (!path) return NULL;
    /* Report truncation instead of silently returning the save path itself:
     * callers treat the result as the backup location, so aliasing it onto
     * the original made "restore backup" copy the file over itself while
     * reporting success. */
    if (snprintf(buf, sizeof(buf), "%s.backup", path) >= (int)sizeof(buf)) {
        return NULL;
    }
    return buf;
}

/* ── Obfuscation and checksum ───────────────────────────────────────── */

/* Obfuscation: XOR each uint16_t with the key derived from key_index.
 * Then computes checksum as the sum of all words.
 *
 * ReDMCSB F0417_SAVEUTIL_GetChecksumAndObfuscate:
 *   - Loops over word_count uint16_t values
 *   - data[i] ^= key_table[key_index + i]
 *   - sum += data[i]
 * After the loop, the last word is set to sum ^ checksum_key.
 */
void csb_v1_save_obfuscate(uint16_t *data, int word_count,
                             uint16_t key_index)
{
    uint16_t checksum = 0;
    int ki = (int)(key_index & 0x1F);
    int i;

    for (i = 0; i < word_count - 1; i++) {
        data[i] ^= g_obfuscation_keys[(ki + i) & 0x1F];
        checksum += data[i];
    }
    /* Last word: checksum ^ key */
    data[i] = checksum ^ g_obfuscation_keys[(ki + i) & 0x1F];
}

uint16_t csb_v1_save_checksum(const uint16_t *data, int word_count)
{
    uint32_t sum = 0;
    int i;
    for (i = 0; i < word_count; i++) {
        sum += data[i];
    }
    return (uint16_t)(sum & 0xFFFF);
}

static uint16_t read_u16_le_save_header(const uint8_t *p);

/* Build obfuscated data block for writing.
 * F0430 flow: generate random obfuscation, compute checksum, then obfuscate. */
static void write_u16_le_save_header(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
}

static void build_obfusc_block(uint8_t *obf, int word_count,
                                uint16_t key_index)
{
    uint32_t sum;
    int i, ki;

    ki = (int)(key_index & 0x1F);
    /* Generate random words for positions 0..word_count-2 */
    for (i = 0; i < word_count - 1; i++) {
        /* Match ReDMCSB M006_RANDOM(65536) — LCG seeded by time */
        static uint32_t seed = 0;
        if (seed == 0) {
            seed = (uint32_t)time(NULL) ^ (uint32_t)(intptr_t)obf;
        }
        seed = seed * 0xC007 + 1;
        write_u16_le_save_header(obf + i * 2,
                                 (uint16_t)(seed >> 16));
    }

    /* Compute checksum over generated words */
    sum = 0;
    for (i = 0; i < word_count - 1; i++) {
        sum += read_u16_le_save_header(obf + i * 2);
    }

    /* Last word: sum ^ key */
    write_u16_le_save_header(obf + (word_count - 1) * 2,
                             (uint16_t)((sum & 0xFFFF) ^
                             g_obfuscation_keys[(ki + word_count - 1) & 0x1F]));

    /* Now obfuscate all words in place */
    for (i = 0; i < word_count - 1; i++) {
        uint16_t word = read_u16_le_save_header(obf + i * 2);
        write_u16_le_save_header(obf + i * 2,
                                 (uint16_t)(word ^ g_obfuscation_keys[(ki + i) & 0x1F]));
    }
    /* Last word is already checksummed, now obfuscate it too */
    {
        int last = word_count - 1;
        uint16_t word = read_u16_le_save_header(obf + last * 2);
        write_u16_le_save_header(obf + last * 2,
                                 (uint16_t)(word ^ g_obfuscation_keys[(ki + last) & 0x1F]));
    }
}

/* Deobfuscate a data block and compute checksum.
 * Returns the computed checksum (last word should match). */
static uint16_t deobfusc_and_checksum(uint8_t *data, int word_count,
                                        uint16_t key_index)
{
    uint16_t sum = 0;
    int ki = (int)(key_index & 0x1F);
    int i;

    /* Deobfuscate */
    for (i = 0; i < word_count; i++) {
        uint16_t word = read_u16_le_save_header(data + i * 2);
        write_u16_le_save_header(data + i * 2,
                                 (uint16_t)(word ^ g_obfuscation_keys[(ki + i) & 0x1F]));
    }

    /* Compute checksum over all words */
    for (i = 0; i < word_count; i++) {
        sum += read_u16_le_save_header(data + i * 2);
    }
    return (uint16_t)(sum & 0xFFFF);
}

static uint16_t read_u16_le_save_header(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

/* ── Key index lookup ────────────────────────────────────────────────── */
int csb_v1_save_header_get_key_index(uint32_t magic)
{
    switch (magic) {
        case CSB_V1_SAVE_MAGIC_DM:   return KEY_INDEX_DM;
        case CSB_V1_SAVE_MAGIC_CSB:  return KEY_INDEX_CSB;
        default:                      return KEY_INDEX_CSB;
    }
}

/* ── Header build ────────────────────────────────────────────────────── */
/* F0430_STARTEND_IsWriteObfuscatedSaveHeaderSuccessful */
int csb_v1_save_header_build(CSB_V1_SaveHeader *hdr,
                               uint32_t magic,
                               uint16_t game_id,
                               uint32_t dungeon_seed,
                               int party_x, int party_y, int party_z,
                               int party_dir,
                               int champ_count,
                               uint32_t game_time,
                               uint32_t play_time_ms)
{
    uint8_t *obf;
    uint16_t key_index;

    if (!hdr) return -1;
    memset(hdr, 0, sizeof(*hdr));

    hdr->Magic = magic;
    hdr->HeaderVersion = 1;
    hdr->GameID = game_id;
    hdr->DungeonSeed = dungeon_seed;
    hdr->PartyMapX = (int16_t)party_x;
    hdr->PartyMapY = (int16_t)party_y;
    hdr->PartyMapZ = (int16_t)party_z;
    hdr->PartyDirection = (uint16_t)(party_dir & 0xFFFF);
    hdr->ChampionCount = (uint16_t)(champ_count & 0xFFFF);
    hdr->GameTimeLow = (uint16_t)(game_time & 0xFFFF);
    hdr->GameTimeHigh = (uint16_t)((game_time >> 16) & 0xFFFF);
    hdr->PlayTimeMs = play_time_ms;

    key_index = (uint16_t)csb_v1_save_header_get_key_index(magic);

    /* Build the obfuscated block (bytes 256-383, i.e. uint16_t[0-63]) */
    obf = (uint8_t *)hdr + 256;
    build_obfusc_block(obf, OBFUSC_WORD_COUNT, key_index);
    /* The last word of the obfuscated block is the checksum^key.
     * After build_obfusc_block finishes, word 127 holds sum^key. */
    (void)obf;

    return 0;
}

/* ── Header verification ──────────────────────────────────────────────── */
/* F0429_STARTEND_IsReadSaveHeaderSuccessful */
int csb_v1_save_header_read(CSB_V1_SaveHeader *hdr,
                              const uint8_t *raw_512)
{
    uint8_t *obf;
    uint16_t key_index;

    if (!hdr || !raw_512) return -1;

    /* Copy raw header */
    memcpy(hdr, raw_512, sizeof(CSB_V1_SaveHeader));
    if (csb_v1_save_header_verify(hdr, raw_512) != 0) {
        return -1;
    }

    key_index = (uint16_t)csb_v1_save_header_get_key_index(hdr->Magic);

    /* Verify checksum over first 256 bytes (plain text) */
    /* CSB_V1_SaveHeader is packed. Keep the on-disk little-endian block byte
     * addressed so strict-alignment hosts never dereference a packed member. */
    obf = (uint8_t *)hdr + 256;

    /* The raw block was verified above. Deobfuscate it only for callers that
     * need the decoded header representation. */
    (void)deobfusc_and_checksum(obf, OBFUSC_WORD_COUNT, key_index);

    return 0; /* valid header */
}

uint16_t csb_v1_save_header_compute_checksum(const uint8_t *raw_512)
{
    uint16_t sum = 0;
    int i;
    for (i = 0; i < 128; i++) {
        sum += read_u16_le_save_header(raw_512 + 256 + i * 2);
    }
    return (uint16_t)(sum & 0xFFFF);
}

int csb_v1_save_header_verify(const CSB_V1_SaveHeader *hdr,
                                const uint8_t *raw_512)
{
    uint16_t stored;
    uint16_t computed;
    uint16_t key_index;
    int i;
    if (!hdr || !raw_512) return -1;
    if (hdr->Magic != CSB_V1_SAVE_MAGIC_DM &&
        hdr->Magic != CSB_V1_SAVE_MAGIC_CSB) {
        return -1;
    }
    /* ReDMCSB SAVEHEAD.C F0429 lines ~13-95 validates the second
     * 256-byte save-header block by deobfuscating words 0..126 with the
     * game-specific key and comparing their sum against word 127. */
    key_index = (uint16_t)csb_v1_save_header_get_key_index(hdr->Magic);
    computed = 0;
    for (i = 0; i < OBFUSC_WORD_COUNT - 1; ++i) {
        uint16_t word = read_u16_le_save_header(raw_512 + 256 + (i * 2));
        computed = (uint16_t)(computed +
            (uint16_t)(word ^
                       g_obfuscation_keys[((int)key_index + i) & 0x1F]));
    }
    stored = read_u16_le_save_header(raw_512 + 256 +
                                     ((OBFUSC_WORD_COUNT - 1) * 2));
    if (computed != stored) {
        return -1;
    }
    return 0;
}

/* ── HINTLOAD.C save-part load wrappers ─────────────────────────────── */
/* F1910_LoadSavedGamePart: exact bounded part read. */
int csb_v1_f1910_load_saved_game_part(const char *path,
                                       long offset,
                                       void *out_part,
                                       uint32_t part_size)
{
    FILE *f;
    size_t n;

    if (!path || offset < 0) return CSB_V1_LOAD_ERR_UNREADABLE;
    if (part_size > 0 && !out_part) return CSB_V1_LOAD_ERR_UNREADABLE;

    f = fopen(path, "rb");
    if (!f) return CSB_V1_LOAD_ERR_NOT_FOUND;
    if (fseek(f, offset, SEEK_SET) != 0) {
        fclose(f);
        return CSB_V1_LOAD_ERR_UNREADABLE;
    }
    n = part_size ? fread(out_part, 1, (size_t)part_size, f) : 0u;
    fclose(f);

    if (n != (size_t)part_size) return CSB_V1_LOAD_ERR_UNREADABLE;
    return CSB_V1_LOAD_OK;
}

/* F1913_LoadAndDeobfuscateSavedGamePart: F1910 plus SAVEHEAD key XOR.
 * Firestaff uses this only for even-sized save parts because the original
 * deobfuscation table is word-indexed. */
int csb_v1_f1913_load_and_deobfuscate_saved_game_part(
    const char *path,
    long offset,
    void *out_part,
    uint32_t part_size,
    uint16_t key_index)
{
    uint8_t *bytes = (uint8_t *)out_part;
    int rc;
    uint32_t i;

    if ((part_size & 1u) != 0u) return CSB_V1_LOAD_ERR_UNREADABLE;
    rc = csb_v1_f1910_load_saved_game_part(path, offset, out_part, part_size);
    if (rc != CSB_V1_LOAD_OK) return rc;

    for (i = 0; i < part_size; i += 2u) {
        uint16_t word = read_u16_le_save_header(bytes + i);
        uint16_t key = g_obfuscation_keys[
            (((int)key_index + (int)(i / 2u)) & 0x1F)];
        word = (uint16_t)(word ^ key);
        bytes[i] = (uint8_t)(word & 0xFFu);
        bytes[i + 1u] = (uint8_t)((word >> 8) & 0xFFu);
    }
    return CSB_V1_LOAD_OK;
}

/* F1914_LoadAndDeobfuscateSavedGameHeader: header read/verification through
 * the same SAVEHEAD.C F0429 checksum relation used by native load. */
int csb_v1_f1914_load_and_deobfuscate_saved_game_header(
    const char *path,
    CSB_V1_SaveHeader *out_header)
{
    uint8_t raw[CSB_V1_SAVE_HEADER_SIZE];
    int rc;

    if (!out_header) return CSB_V1_LOAD_ERR_UNREADABLE;
    rc = csb_v1_f1910_load_saved_game_part(
        path, 0L, raw, (uint32_t)sizeof(raw));
    if (rc != CSB_V1_LOAD_OK) return rc;
    memcpy(out_header, raw, sizeof(*out_header));
    if (csb_v1_save_header_verify(out_header, raw) != 0) {
        return CSB_V1_LOAD_ERR_DAMAGED;
    }
    return CSB_V1_LOAD_OK;
}

/* ── Disk type detection ─────────────────────────────────────────────── */
/* F0452_FLOPPY_GetDiskTypeInDrive_CPSB
 *
 * On real hardware, reads the boot sector and checks the serial number.
 * On simulated platforms, returns a simulated disk type.
 *
 * Serial numbers:
 *   Game disk:   0x433042xx (CSB game disk magic)
 *   Utility disk: 0x433042yy (different serial)
 *   Save disk:    no serial (formatted as save disk)
 *   Blank:        no valid data
 *
 * In Firestaff desktop builds, simulates with file-based disk images.
 */
int csb_v1_save_disk_type(const char *drive_path)
{
    FILE *f;
    uint8_t boot[512];
    uint32_t serial;
    char path_buf[512];

    if (!drive_path) return CSB_V1_DISK_TYPE_NONE;

    snprintf(path_buf, sizeof(path_buf), "%s", drive_path);
    f = fopen(path_buf, "rb");
    if (!f) return CSB_V1_DISK_TYPE_NONE;

    if (fread(boot, 1, 512, f) != 512) {
        fclose(f);
        return CSB_V1_DISK_TYPE_UNREADABLE;
    }
    fclose(f);

    serial = (uint32_t)(boot[0x18]) |
            ((uint32_t)boot[0x19] << 8) |
            ((uint32_t)boot[0x1A] << 16) |
            ((uint32_t)boot[0x1B] << 24);

    /* Check for CSB game disk magic: 'CB0' in bytes 0x18-0x1B */
    if ((serial & 0xFFFFFF00u) == 0x43304200u) {
        /* If the low byte is 0x00 it's the game disk,
         * 0x01 is the utility disk, other values may be other disks */
        uint8_t sub = (uint8_t)(serial & 0xFF);
        if (sub == 0x01) {
            return CSB_V1_DISK_TYPE_UTILITY_DISK;
        }
        return CSB_V1_DISK_TYPE_GAME_DISK;
    }

    /* Check for DM game disk magic (different serial) */
    if ((serial & 0xFFFFFF00u) == 0x444D0200u) {
        return CSB_V1_DISK_TYPE_GAME_DISK;
    }

    /* Check if it looks like a save disk (has valid header) */
    if (boot[0] == 'D' && boot[1] == 'M') {
        return CSB_V1_DISK_TYPE_SAVE_DISK;
    }
    if (boot[0] == 'C' && boot[1] == 'S' && boot[2] == 'B') {
        return CSB_V1_DISK_TYPE_SAVE_DISK;
    }

    return CSB_V1_DISK_TYPE_UNKNOWN;
}

/* ── Save game ──────────────────────────────────────────────────────── */
int csb_v1_save_game(const char *path,
                      const void *state, int state_size,
                      const CSB_V1_SaveHeader *header)
{
    FILE *f;
    const uint8_t *buf = (const uint8_t *)state;
    char temporary_path[1024];
    int write_ok, path_length;

    if (!path || !state || state_size <= 0) return -1;

    /* Ensure the parent directory of the save path exists.
     * The default save directory is created by ensure_save_dir();
     * a custom save path may live in a user-chosen directory that
     * we also need to create.  Both cases are idempotent and
     * tolerate pre-existing directories. */
    {
        char parent[1024];
        if (FSP_ParentDir(parent, sizeof(parent), path)) {
            FSP_CreateDirectoryRecursive(parent);
        }
    }
    ensure_save_dir();

    /* F0433 publishes a complete save. Write beside the destination first;
     * a failed flush or backup must leave the active save untouched. */
    path_length = snprintf(temporary_path, sizeof(temporary_path),
                           "%s.firestaff-writing", path);
    if (path_length < 0 || path_length >= (int)sizeof(temporary_path)) {
        return CSB_V1_SAVE_ERR_CANT_CREATE;
    }
    f = fopen(temporary_path, "wb");
    if (!f) return CSB_V1_SAVE_ERR_CANT_CREATE;
    write_ok = !header || fwrite(header, 1, sizeof(*header), f) == sizeof(*header);
    if (write_ok) write_ok = fwrite(buf, 1, (size_t)state_size, f) == (size_t)state_size;
    if (fclose(f) != 0) write_ok = 0;
    if (!write_ok) {
        remove(temporary_path);
        return CSB_V1_SAVE_ERR_UNREADABLE;
    }
    if (FSP_PathExists(path) &&
        (!FSP_FileExists(path) || !csb_v1_save_get_backup_path(path) ||
         csb_v1_save_backup(path) != 0)) {
        remove(temporary_path);
        return CSB_V1_SAVE_ERR_UNREADABLE;
    }
    if (!FSP_ReplaceFile(temporary_path, path)) {
        remove(temporary_path);
        return CSB_V1_SAVE_ERR_CANT_CREATE;
    }
    return CSB_V1_SAVE_OK;
}

int csb_v1_save_game_auto(int slot,
                            const void *state, int state_size,
                            const CSB_V1_SaveHeader *header)
{
    const char *path = csb_v1_save_get_default_save_path(slot);
    return csb_v1_save_game(path, state, state_size, header);
}

/* ── Load game ──────────────────────────────────────────────────────── */
int csb_v1_load_game(const char *path,
                      void *state, int max_size,
                      CSB_V1_SaveHeader *out_header)
{
    uint8_t *buf = (uint8_t *)state;
    uint8_t *candidate_state = NULL;
    CSB_V1_SaveHeader tmp_hdr;
    int result;

    if (!path || max_size < 0) return -1;
    if (!state && max_size != 0) return -1;
    if (state && max_size == 0) return -1;

    result = csb_v1_f1914_load_and_deobfuscate_saved_game_header(
        path, &tmp_hdr);
    if (result != CSB_V1_LOAD_OK) return result;

    /* ReDMCSB HINTLOAD.C F1914 validates the header before F1910 reads save
     * parts, and LOADSAVE.C F0435 publishes them only after validation. Keep
     * the Firestaff bounded-prefix boundary equally transactional: a short or
     * failed read must not leave a partly replaced caller state behind. */
    if (max_size > 0) {
        candidate_state = (uint8_t *)malloc((size_t)max_size);
        if (!candidate_state) {
            return CSB_V1_LOAD_ERR_UNREADABLE;
        }
        result = csb_v1_f1910_load_saved_game_part(
            path, (long)sizeof(CSB_V1_SaveHeader), candidate_state,
            (uint32_t)max_size);
        if (result != CSB_V1_LOAD_OK) {
            free(candidate_state);
            return result;
        }
    }

    if (max_size > 0) {
        memcpy(buf, candidate_state, (size_t)max_size);
        free(candidate_state);
    }
    if (out_header) {
        memcpy(out_header, &tmp_hdr, sizeof(*out_header));
    }

    return CSB_V1_LOAD_OK;
}

int csb_v1_load_game_auto(int slot,
                            void *state, int max_size,
                            CSB_V1_SaveHeader *out_header)
{
    const char *path = csb_v1_save_get_default_save_path(slot);
    return csb_v1_load_game(path, state, max_size, out_header);
}

/* ── Backup / safety ─────────────────────────────────────────────────── */
int csb_v1_save_backup(const char *path)
{
    FILE *src, *dst;
    uint8_t buf[4096];
    size_t n;
    char backup_path[512];

    int failed;

    if (!path) return -1;
    /* Truncation here used to be silent: for a path >= 504 bytes the
     * ".backup" suffix was dropped and backup_path stayed byte-identical to
     * path, so the fopen(..., "wb") below truncated the live save it was
     * supposed to be protecting. Fail instead of aliasing onto the source. */
    if (snprintf(backup_path, sizeof(backup_path), "%s.backup", path) >=
        (int)sizeof(backup_path)) {
        return -1;
    }
    if (strcmp(backup_path, path) == 0) return -1;

    src = fopen(path, "rb");
    if (!src) return -1;

    dst = fopen(backup_path, "wb");
    if (!dst) {
        fclose(src);
        return -1;
    }

    /* Every write must be checked. This used to ignore fwrite, ferror and
     * fclose and unconditionally report success, so a disk-full backup was
     * silently truncated -- and the caller then reopened the original for
     * writing, losing both copies. */
    failed = 0;
    while ((n = fread(buf, 1, sizeof(buf), src)) > 0) {
        if (fwrite(buf, 1, n, dst) != n) {
            failed = 1;
            break;
        }
    }
    if (ferror(src)) failed = 1;
    fclose(src);
    if (fclose(dst) != 0) failed = 1;
    if (failed) {
        remove(backup_path);
        return -1;
    }
    return 0;
}

int csb_v1_save_restore_backup(const char *path)
{
    char backup_path[512];
    char restore_path[544];
    CSB_V1_SaveHeader restored_header;
    FILE *src;
    FILE *dst;
    uint8_t buf[4096];
    size_t n;
    int failed = 0;
    int flush_failed;
    int close_failed;

    if (!path || path[0] == '\0') return CSB_V1_LOAD_ERR_NO_BACKUP;
    if (!csb_v1_save_get_backup_path(path)) return CSB_V1_LOAD_ERR_NO_BACKUP;
    snprintf(backup_path, sizeof(backup_path), "%s",
             csb_v1_save_get_backup_path(path));
    if (snprintf(restore_path, sizeof(restore_path), "%s.restore", path)
            >= (int)sizeof(restore_path)) {
        return CSB_V1_LOAD_ERR_UNREADABLE;
    }

    src = fopen(backup_path, "rb");
    if (!src) return CSB_V1_LOAD_ERR_NO_BACKUP;
    dst = fopen(restore_path, "wb");
    if (!dst) {
        fclose(src);
        return CSB_V1_LOAD_ERR_UNREADABLE;
    }

    while ((n = fread(buf, 1, sizeof(buf), src)) > 0u) {
        if (fwrite(buf, 1, n, dst) != n) {
            failed = 1;
            break;
        }
    }
    flush_failed = (fflush(dst) != 0);
    close_failed = (fclose(dst) != 0);
    if (ferror(src) || flush_failed || close_failed) {
        failed = 1;
    }
    fclose(src);
    if (failed) {
        remove(restore_path);
        return CSB_V1_LOAD_ERR_UNREADABLE;
    }

    /* LOADSAVE publishes a restored native save only after SAVEHEAD has
     * accepted its original 512-byte checksum relation.  Keep the existing
     * active save in place when a damaged backup cannot be resumed. */
    if (csb_v1_f1914_load_and_deobfuscate_saved_game_header(
            restore_path, &restored_header) != CSB_V1_LOAD_OK) {
        remove(restore_path);
        return CSB_V1_LOAD_ERR_DAMAGED;
    }
#if defined(_WIN32) || defined(_WIN64)
    if (!MoveFileExA(restore_path, path, MOVEFILE_REPLACE_EXISTING)) {
#else
    if (rename(restore_path, path) != 0) {
#endif
        remove(restore_path);
        return CSB_V1_LOAD_ERR_UNREADABLE;
    }
    return CSB_V1_LOAD_OK;
}

/* ── Save compatibility check ─────────────────────────────────────────── */
int csb_v1_save_verify_compatible(const char *path,
                                    uint32_t expected_magic,
                                    uint16_t expected_game_id)
{
    CSB_V1_SaveHeader hdr;
    int result;

    result = csb_v1_load_game(path, NULL, 0, &hdr);
    if (result != CSB_V1_LOAD_OK) return result;

    if (hdr.Magic != expected_magic) {
        return CSB_V1_LOAD_ERR_DIFFERENT_GAME;
    }
    if (hdr.GameID != expected_game_id) {
        return CSB_V1_LOAD_ERR_DIFFERENT_GAME;
    }
    return CSB_V1_LOAD_OK;
}
