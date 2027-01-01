/*
 * save_browser_m12.c — Save Game Browser for the Firestaff launcher.
 *
 * Scans a data directory for Firestaff save files plus known
 * original/CSBWin save basenames, reads their binary headers to extract
 * party metadata (champion names, dungeon level), and exposes a
 * navigable list with load/delete actions.
 *
 * Depends on: memory_savegame_pc34_compat.h (SaveGameHeader, F0786).
 */

#include "save_browser_m12.h"
#include "csb_v1_new_adventure_pc34_compat.h"
#include "csb_v1_csbwin_save_loader_boundary_pc34_compat.h"
#include "csb_v1_runtime_pc34_compat.h"
#include "csb_v1_save_load_pc34_compat.h"
#include "dm1_v1_original_save_pc34_handoff.h"
#include "dm1_v1_original_save_amiga_handoff.h"
#include "asset_find_by_hash.h"
#include "dm1_v1_save_load.h"
#include "dm2_v1_new_game.h"
#include "dm2_v1_party.h"
#include "memory_savegame_pc34_compat.h"
#include "memory_savegame_pc34_native_export_pc34_compat.h"
#include "memory_champion_state_pc34_compat.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include "memory_world_snapshot_pc34_compat.h"
#include "nexus_v1_save.h"
#include "theron_v1_save_load.h"
#include "theron_v1_srm_classifier.h"
#include "fs_portable_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>
#include <dirent.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif

static const char* path_basename(const char* path) {
    const char* slash;
    const char* backslash;
    if (!path) return "";
    slash = strrchr(path, '/');
    backslash = strrchr(path, '\\');
    if (backslash && (!slash || backslash > slash)) slash = backslash;
    return slash ? slash + 1 : path;
}

static int file_exists(const char* path) {
    struct stat st;
    return path && stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

static int copy_file_bytes(const char* srcPath, const char* dstPath) {
    FILE* src;
    FILE* dst;
    unsigned char buf[8192];
    size_t n;
    int ok = 0;

    if (!srcPath || !dstPath || strcmp(srcPath, dstPath) == 0) return -1;
    src = fopen(srcPath, "rb");
    if (!src) return -1;
    dst = fopen(dstPath, "wb");
    if (!dst) {
        fclose(src);
        return -1;
    }
    while ((n = fread(buf, 1, sizeof(buf), src)) > 0) {
        if (fwrite(buf, 1, n, dst) != n) {
            ok = -1;
            break;
        }
    }
    if (ferror(src)) ok = -1;
    if (fclose(dst) != 0) ok = -1;
    fclose(src);
    return ok;
}

static int make_dir_if_missing(const char* path) {
    struct stat st;
    if (!path || !*path) return -1;
    if (stat(path, &st) == 0) {
        return S_ISDIR(st.st_mode) ? 0 : -1;
    }
#ifdef _WIN32
    if (_mkdir(path) == 0 || errno == EEXIST) return 0;
#else
    if (mkdir(path, 0755) == 0 || errno == EEXIST) return 0;
#endif
    return -1;
}

static uint32_t m12_dm1_pc34_corpus_hash_step(uint32_t hash,
                                              uint32_t value) {
    hash ^= value;
    hash *= 16777619u;
    return hash ? hash : 1u;
}

static void m12_dm1_pc34_corpus_receipt_init(
    M12_SaveBrowserDM1PC34CorpusReceipt* receipt,
    int operation) {
    if (!receipt) return;
    memset(receipt, 0, sizeof(*receipt));
    receipt->operation = operation;
    receipt->sourceLockedDm1PC34Corpus = 1;
    receipt->consumedF0429HeaderGate = 1;
    receipt->consumedF7057EnvelopeGate = 1;
    receipt->consumedRoundtripGate = 1;
    receipt->receiptHash = m12_dm1_pc34_corpus_hash_step(
        2166136261u, (uint32_t)operation);
    receipt->sourceEvidence =
        "DM1/ReDMCSB SAVEHEAD.C F0429/F0430 obfuscated PC34 header gate, "
        "CEDTINCD.C F7057 five-part save envelope gate, and Firestaff "
        "DM1 original-PC34 roundtrip receipt.";
}

static void m12_dm1_pc34_corpus_receipt_mix(
    M12_SaveBrowserDM1PC34CorpusReceipt* receipt,
    uint32_t value) {
    if (!receipt) return;
    receipt->receiptHash =
        m12_dm1_pc34_corpus_hash_step(receipt->receiptHash, value);
}

static void build_pc34_export_basename(const char* srcName,
                                       char* out,
                                       int outSize) {
    size_t len;
    if (!out || outSize <= 0) return;
    out[0] = '\0';
    if (!srcName || !*srcName) {
        snprintf(out, (size_t)outSize, "firestaff-dm1-pc34.sav");
        return;
    }
    len = strlen(srcName);
    if (len > 4u && strcmp(srcName + len - 4u, ".sav") == 0) {
        snprintf(out, (size_t)outSize, "%.*s-pc34.sav",
                 (int)(len - 4u), srcName);
    } else {
        snprintf(out, (size_t)outSize, "%s-pc34.sav", srcName);
    }
}

/* ------------------------------------------------------------------ */
/*  Internal helpers                                                   */
/* ------------------------------------------------------------------ */

static int ascii_lower(int c) {
    return (c >= 'A' && c <= 'Z') ? c + ('a' - 'A') : c;
}

static int ascii_equal_ci(const char* a, const char* b) {
    if (!a || !b) return 0;
    while (*a && *b) {
        if (ascii_lower((unsigned char)*a) !=
            ascii_lower((unsigned char)*b)) {
            return 0;
        }
        ++a;
        ++b;
    }
    return *a == '\0' && *b == '\0';
}

/* ReDMCSB FILENAME.C MEDIA733_I34M and F0745 (44-55,84-104) substitutes
 * DMSAVE~ with EN/FR/DE suffixes. The browser admits names only; the save
 * parser and original handoff still own validity. */
static int is_dm1_original_save_basename(const char* name) {
    static const char* const names[]={
        "DMGAME.DAT", "DMGAME.BAK", "DMGAMEF.DAT", "DMGAMEF.BAK",
        "DMGAMEG.DAT", "DMGAMEG.BAK",
        "DMSAVEF.DAT", "DMSAVEF.BAK", "DMSAVEG.DAT", "DMSAVEG.BAK"
    };
    size_t i;
    if (!name) return 0;
    for (i=0U; i<sizeof(names)/sizeof(names[0]); ++i)
        if (ascii_equal_ci(name,names[i])) return 1;
    return 0;
}

static int is_csb_original_save_basename(const char* name) {
    static const char* const names[] = {
        "MINI.DAT",
        "CSBGAME.DAT", "CSBGAME.BAK",
        "CSBGAME1.DAT", "CSBGAME1.BAK",
        "CSBGAME2.DAT", "CSBGAME2.BAK",
        "CSBGAME3.DAT", "CSBGAME3.BAK",
        "CSBGAME4.DAT", "CSBGAME4.BAK",
        "DMSAVE.DAT", "DMSAVE.BAK"
    };
    size_t i;
    if (!name) return 0;
    for (i = 0U; i < sizeof(names) / sizeof(names[0]); ++i) {
        if (ascii_equal_ci(name, names[i])) return 1;
    }
    return 0;
}

static int nexus_save_slot_from_basename(const char* name,
                                         unsigned char* outSlot) {
    int slot;
    if (!name ||
        ascii_lower((unsigned char)name[0]) != 'n' ||
        ascii_lower((unsigned char)name[1]) != 'e' ||
        ascii_lower((unsigned char)name[2]) != 'x' ||
        ascii_lower((unsigned char)name[3]) != 'u' ||
        ascii_lower((unsigned char)name[4]) != 's' ||
        name[5] != '_' ||
        ascii_lower((unsigned char)name[6]) != 's' ||
        ascii_lower((unsigned char)name[7]) != 'a' ||
        ascii_lower((unsigned char)name[8]) != 'v' ||
        ascii_lower((unsigned char)name[9]) != 'e' ||
        name[10] != '_' ||
        name[11] < '0' || name[11] > '9' ||
        name[12] < '0' || name[12] > '9' ||
        name[13] != '.' ||
        ascii_lower((unsigned char)name[14]) != 'd' ||
        ascii_lower((unsigned char)name[15]) != 'a' ||
        ascii_lower((unsigned char)name[16]) != 't' ||
        name[17] != '\0') {
        return 0;
    }
    slot = (name[11] - '0') * 10 + (name[12] - '0');
    if (slot < 0 || slot >= NEXUS_SAVE_MAX_SLOTS) {
        return 0;
    }
    if (outSlot) {
        *outSlot = (unsigned char)slot;
    }
    return 1;
}

#if !defined(FIRESTAFF_THERON_PRODUCTION)
static int theron_tqsv_slot_from_basename(const char* name,
                                          int* outSlot) {
    int slot;
    if (!name ||
        ascii_lower((unsigned char)name[0]) != 's' ||
        ascii_lower((unsigned char)name[1]) != 'l' ||
        ascii_lower((unsigned char)name[2]) != 'o' ||
        ascii_lower((unsigned char)name[3]) != 't' ||
        name[4] < '0' || name[4] > '9' ||
        name[5] != '.' ||
        ascii_lower((unsigned char)name[6]) != 't' ||
        ascii_lower((unsigned char)name[7]) != 'q' ||
        ascii_lower((unsigned char)name[8]) != 's' ||
        ascii_lower((unsigned char)name[9]) != 'v' ||
        name[10] != '\0') {
        return 0;
    }
    slot = name[4] - '0';
    if (slot < 0 || slot >= THERON_SAVE_SLOT_COUNT) {
        return 0;
    }
    if (outSlot) {
        *outSlot = slot;
    }
    return 1;
}

static int theron_srm_slot_from_basename(const char* name,
                                         int* outSlot) {
    int slot;
    if (!name ||
        ascii_lower((unsigned char)name[0]) != 's' ||
        ascii_lower((unsigned char)name[1]) != 'l' ||
        ascii_lower((unsigned char)name[2]) != 'o' ||
        ascii_lower((unsigned char)name[3]) != 't' ||
        name[4] < '0' ||
        name[4] >= (char)('0' + THERON_V1_SRM_DISK_SLOT_COUNT) ||
        name[5] != '.' ||
        ascii_lower((unsigned char)name[6]) != 's' ||
        ascii_lower((unsigned char)name[7]) != 'r' ||
        ascii_lower((unsigned char)name[8]) != 'm' ||
        name[9] != '\0') {
        return 0;
    }
    slot = name[4] - '0';
    if (slot < 0 || slot >= THERON_V1_SRM_DISK_SLOT_COUNT) {
        return 0;
    }
    if (outSlot) {
        *outSlot = slot;
    }
    return 1;
}
#endif

static int dm2_sksave_slot_from_basename(const char* name,
                                         unsigned char* outSlot,
                                         int* outLastSession) {
    int slot;
    if (outLastSession) {
        *outLastSession = 0;
    }
    if (ascii_equal_ci(name, "SKSave.dat") ||
        ascii_equal_ci(name, "SKSave.bak")) {
        if (outSlot) {
            *outSlot = 0u;
        }
        if (outLastSession) {
            *outLastSession = 1;
        }
        return 1;
    }
    if (!name ||
        ascii_lower((unsigned char)name[0]) != 's' ||
        ascii_lower((unsigned char)name[1]) != 'k' ||
        ascii_lower((unsigned char)name[2]) != 's' ||
        ascii_lower((unsigned char)name[3]) != 'a' ||
        ascii_lower((unsigned char)name[4]) != 'v' ||
        ascii_lower((unsigned char)name[5]) != 'e' ||
        name[6] < '0' || name[6] > '9') {
        return 0;
    }
    /* The game itself writes one digit: SKWINSPX v4 skfileop.cpp
     * READ_SAVEGAMES_FILENAMES opens SKSAVE<0..9>.DAT.  The two-digit
     * spelling comes from copies collected under another name. */
    slot = name[6] - '0';
    name += 7;
    if (*name >= '0' && *name <= '9') {
        slot = slot * 10 + (*name - '0');
        ++name;
    }
    if (!ascii_equal_ci(name, ".dat")) {
        return 0;
    }
    if (slot < 0 || slot >= DM2_SLOT_MAX) {
        return 0;
    }
    if (outSlot) {
        *outSlot = (unsigned char)slot;
    }
    return 1;
}

static int dm2_sksave_root_from_path(const char* path,
                                     char* outRoot,
                                     size_t outRootCap,
                                     unsigned char* outSlot,
                                     int* outLastSession) {
    const char* slash;
    const char* base;
    size_t len;

    if (!path || !outRoot || outRootCap == 0u) {
        return 0;
    }
    slash = strrchr(path, '/');
#ifdef _WIN32
    {
        const char* backslash = strrchr(path, '\\');
        if (!slash || (backslash && backslash > slash)) {
            slash = backslash;
        }
    }
#endif
    base = slash ? slash + 1 : path;
    if (!dm2_sksave_slot_from_basename(base, outSlot, outLastSession)) {
        return 0;
    }
    if (!slash) {
        if (outRootCap < 2u) {
            return 0;
        }
        outRoot[0] = '.';
        outRoot[1] = '\0';
        return 1;
    }
    len = (size_t)(slash - path);
    if (len == 0u || len >= outRootCap) {
        return 0;
    }
    memcpy(outRoot, path, len);
    outRoot[len] = '\0';
    return 1;
}

#if !defined(FIRESTAFF_THERON_PRODUCTION)
static int parent_root_from_path(const char* path,
                                 char* outRoot,
                                 size_t outRootCap) {
    const char* slash;
    size_t len;

    if (!path || !outRoot || outRootCap == 0u) {
        return 0;
    }
    slash = strrchr(path, '/');
#ifdef _WIN32
    {
        const char* backslash = strrchr(path, '\\');
        if (!slash || (backslash && backslash > slash)) {
            slash = backslash;
        }
    }
#endif
    if (!slash) {
        if (outRootCap < 2u) return 0;
        outRoot[0] = '.';
        outRoot[1] = '\0';
        return 1;
    }
    len = (size_t)(slash - path);
    if (len == 0u || len >= outRootCap) {
        return 0;
    }
    memcpy(outRoot, path, len);
    outRoot[len] = '\0';
    return 1;
}
#endif

static int validate_csb_original_save_import_path(const char* path) {
    CSB_V1_CSBWinSaveDiscoveryResult discovery;
    int rc;

    if (!path || !*path) return 0;

    /*
     * ReDMCSB CEDTINC8.C:101-118 and CSBWin CSBCode.cpp:421-422 route
     * user-visible CSB utility saves through the CSBGAME/DMSAVE namespace.
     * Keep M12 import on the explicit loader-boundary classifier so raw
     * DM1 saves, malformed CSBGAME bytes, and still-undecoded CSBWin
     * shapes are rejected before the launcher copies them into dataDir.
     */
    memset(&discovery, 0, sizeof(discovery));
    rc = csb_v1_csbwin_save_loader_boundary_classify_file(
        path, 0u, &discovery);
    if (!discovery.filename_candidate) {
        return 0;
    }
    /* The compact CSBGAME roster contract is a parser test boundary, not
     * an original resumable save. ReDMCSB LOADSAVE.C F0435 and CSBWin
     * SaveGame.cpp both require the complete GAMEBLOCK body before a save
     * may enter the launcher data root. */
    if (!discovery.xor512_body_valid) {
        return 0;
    }

    (void)rc;
    return 1;
}

/* An original SKSave body, as the game and Firestaff both write it: the
 * 42-byte slot header, then the dungeon and the SUPPRESS stream.  Only the
 * receipts are read; loading stays with DM2_GAME_LOAD's owner.
 *
 * SKProject SKULLWIN c_savegame.cpp:2169-2181 (header),
 * SKWINSPX/src/v5/sksvgame.cpp DM2_GAME_LOAD lines 1482-1525 (party). */
typedef struct {
    char label[35];
    DM2_V1_OriginalRawSaveStateReceipt state;
    DM2_V1_Hero heroes[DM2_MAX_HEROES];
} M12_Dm2RawSave;

static int read_dm2_raw_sksave(const char* path, M12_Dm2RawSave* out) {
    unsigned char* data = NULL;
    size_t size = 0u;
    DM2_V1_OriginalRawGameLoadPrefixReceipt prefix;
    int ok;
    int i;
    memset(out, 0, sizeof(*out));
    if (!asset_read_path_alloc(path, &data, &size)) return 0;
    memset(&prefix, 0, sizeof(prefix));
    ok = size > 42u && data[0] == 1u && data[1] == 0u &&
         dm2_v1_original_raw_sksave_game_load_prefix_receipt(
             data + 42u, size - 42u, &prefix) &&
         dm2_v1_original_raw_sksave_fixed_state_receipt(
             data + 42u, size - 42u, &out->state) &&
         dm2_v1_original_raw_sksave_materialize_heroes(
             data + 42u, size - 42u, &out->state, out->heroes,
             DM2_MAX_HEROES);
    if (ok) {
        for (i = 0; i < 34 && data[2 + i]; ++i) {
            const unsigned char ch = data[2 + i];
            out->label[i] = ch >= 32u && ch < 127u ? (char)ch : ' ';
        }
        while (i > 0 && out->label[i - 1] == ' ') out->label[--i] = '\0';
    }
    free(data);
    return ok;
}

static int validate_dm2_sksave_import_path(const char* path) {
    DM2_V1_SessionState session;
    char saveRoot[512];
    unsigned char slot = 0u;
    int lastSession = 0;
    int rc;

    if (!path || !*path) return 0;
    if (!dm2_sksave_root_from_path(path,
                                   saveRoot,
                                   sizeof(saveRoot),
                                   &slot,
                                   &lastSession)) {
        return 0;
    }

    /*
     * skproject SKWINSPX/src/v4/skfileop.cpp READ_SAVEGAMES_FILENAMES
     * gates visible SKSave slots on the 0xBEEF/0xDEAD slot header before
     * presenting them. Keep M12 import on Firestaff's DM2 session loader so
     * malformed SKSave-named bytes are rejected before they are copied into
     * the user's data/save root.
     */
    memset(&session, 0, sizeof(session));
    rc = lastSession
        ? dm2_v1_session_load_last_session(saveRoot, &session)
        : dm2_v1_session_load_slot(saveRoot, slot, &session);
    if (rc == 0 && dm2_v1_session_validate(&session)) return 1;
    {
        M12_Dm2RawSave raw;
        return read_dm2_raw_sksave(path, &raw);
    }
}

static int validate_nexus_fnxs_import_path(const char* path) {
    Nexus_V1_SaveHeader header;
    unsigned char* champion_buf = NULL;
    unsigned char* world_buf = NULL;
    size_t champion_read = 0u;
    size_t world_read = 0u;
    size_t champion_cap;
    size_t world_cap;
    char diagnostic[256];
    Nexus_SaveResult result;

    if (!path || !*path) return 0;
    champion_cap = nexus_v1_save_max_champion_pool_size();
    world_cap = nexus_v1_save_max_world_size();
    champion_buf = (unsigned char*)malloc(champion_cap);
    world_buf = (unsigned char*)malloc(world_cap);
    if (!champion_buf || !world_buf) {
        free(champion_buf);
        free(world_buf);
        return 0;
    }
    memset(&header, 0, sizeof(header));
    memset(diagnostic, 0, sizeof(diagnostic));
    result = nexus_v1_load_from_path(path,
                                     &header,
                                     champion_buf,
                                     champion_cap,
                                     &champion_read,
                                     world_buf,
                                     world_cap,
                                     &world_read,
                                     diagnostic,
                                     sizeof(diagnostic));
    free(champion_buf);
    free(world_buf);
    (void)champion_read;
    (void)world_read;
    return result == NEXUS_SAVE_OK;
}

#if !defined(FIRESTAFF_THERON_PRODUCTION)
static int validate_theron_tqsv_import_path(const char* path) {
    Theron_SaveSlot slotInfo;
    char saveRoot[512];
    int slot = -1;

    if (!path || !*path) return 0;
    if (!theron_tqsv_slot_from_basename(path_basename(path), &slot)) {
        return 0;
    }
    if (!parent_root_from_path(path, saveRoot, sizeof(saveRoot))) {
        return 0;
    }

    memset(&slotInfo, 0, sizeof(slotInfo));
    return theron_v1_save_load_from_slot(saveRoot,
                                         slot,
                                         NULL,
                                         0,
                                         NULL,
                                         0,
                                         &slotInfo) == 0 &&
           slotInfo.valid;
}

static int validate_theron_srm_import_path(const char* path) {
    Theron_V1SrmEnvelopeReceipt envelope;
    Theron_V1SrmEnvelopeKind kind;
    uint8_t scratch[THERON_V1_SRM_BODY_DECODE_MAX_BYTES];
    int slot = -1;

    if (!path || !*path) return 0;
    if (!theron_srm_slot_from_basename(path_basename(path), &slot)) {
        return 0;
    }
    memset(scratch, 0, sizeof(scratch));
    memset(&envelope, 0, sizeof(envelope));
    kind = theron_v1_srm_decode_path(path,
                                     slot,
                                     scratch,
                                     sizeof(scratch),
                                     &envelope);
    return (kind == THERON_V1_SRM_ENVELOPE_KIND_PROGRESSION ||
            kind == THERON_V1_SRM_ENVELOPE_KIND_PROGRESSION_PARTY) &&
           envelope.progression.restored;
}
#endif

/* Check if filename matches a launcher-visible save candidate. */
static int is_save_file(const char* name) {
    size_t len;
    if (!name) return 0;
    if (is_dm1_original_save_basename(name)) return 1;
    if (is_csb_original_save_basename(name)) return 1;
    if (nexus_save_slot_from_basename(name, NULL)) return 1;
#if !defined(FIRESTAFF_THERON_PRODUCTION)
    if (theron_tqsv_slot_from_basename(name, NULL)) return 1;
    if (theron_srm_slot_from_basename(name, NULL)) return 1;
#endif
    if (dm2_sksave_slot_from_basename(name, NULL, NULL)) return 1;
    len = strlen(name);
    if (len < 15) return 0; /* "firestaff-.sav" minimum */
    if (strncmp(name, "firestaff-", 10) != 0) return 0;
    if (strcmp(name + len - 4, ".sav") != 0) return 0;
    return 1;
}

/* Extract game ID from filename: firestaff-{id}-quicksave.sav → {id}
 * or firestaff-{id}.sav → {id}. */
static void extract_game_id(const char* filename, char* outId, int outSize) {
    const char* start;
    const char* end;
    int len;

    outId[0] = '\0';
    if (is_dm1_original_save_basename(filename)) {
        snprintf(outId,(size_t)outSize,"dm1");
        return;
    }
    if (is_csb_original_save_basename(filename)) {
        snprintf(outId, (size_t)outSize, "csb");
        return;
    }
    if (nexus_save_slot_from_basename(filename, NULL)) {
        snprintf(outId, (size_t)outSize, "nexus");
        return;
    }
#if !defined(FIRESTAFF_THERON_PRODUCTION)
    if (theron_tqsv_slot_from_basename(filename, NULL)) {
        snprintf(outId, (size_t)outSize, "theron");
        return;
    }
    if (theron_srm_slot_from_basename(filename, NULL)) {
        snprintf(outId, (size_t)outSize, "theron");
        return;
    }
#endif
    if (dm2_sksave_slot_from_basename(filename, NULL, NULL)) {
        snprintf(outId, (size_t)outSize, "dm2");
        return;
    }
    if (strncmp(filename, "firestaff-", 10) != 0) return;
    start = filename + 10;

    if (strncmp(start, "dm1-", 4) == 0 ||
        strncmp(start, "dm1.sav", 7) == 0) {
        snprintf(outId, (size_t)outSize, "dm1");
        return;
    }
    if (strncmp(start, "csb-", 4) == 0 ||
        strncmp(start, "csb.sav", 7) == 0) {
        snprintf(outId, (size_t)outSize, "csb");
        return;
    }
    if (strncmp(start, "dm2-", 4) == 0 ||
        strncmp(start, "dm2.sav", 7) == 0) {
        snprintf(outId, (size_t)outSize, "dm2");
        return;
    }

    /* Try stripping -quicksave.sav first, then .sav */
    end = strstr(start, "-quicksave.sav");
    if (!end) {
        end = strstr(start, ".sav");
    }
    if (!end) return;

    len = (int)(end - start);
    if (len <= 0 || len >= outSize) return;
    memcpy(outId, start, (size_t)len);
    outId[len] = '\0';
}

static uint16_t expected_game_code_for_id(const char* gameId) {
    if (!gameId) return 0;
    if (strcmp(gameId, "dm1") == 0) return SAVEGAME_PC34_GAME_CODE_DM1;
    if (strcmp(gameId, "csb") == 0) return SAVEGAME_PC34_GAME_CODE_CSB;
    if (strcmp(gameId, "dm2") == 0) return SAVEGAME_PC34_GAME_CODE_DM2;
    if (strcmp(gameId, "nexus") == 0) return SAVEGAME_PC34_GAME_CODE_NEXUS;
    if (strcmp(gameId, "theron") == 0) return SAVEGAME_PC34_GAME_CODE_THERON;
    return 0;
}

static void classify_pc34_manifest(M12_SaveBrowserEntry* entry) {
    FILE* fp;
    unsigned char* buf;
    size_t n;
    int rc;
    uint16_t version = 0;
    uint16_t gameCode = 0;

    entry->expectedGameCode = expected_game_code_for_id(entry->gameId);
    entry->manifestGameCode = 0;
    entry->manifestStatus = SAVE_BROWSER_MANIFEST_UNKNOWN;

    if (entry->fileSize <= 0 ||
        entry->fileSize > (long)SAVEGAME_PC34_MAX_FILE_SIZE) {
        return;
    }
    fp = fopen(entry->fullPath, "rb");
    if (!fp) return;
    buf = (unsigned char*)malloc((size_t)entry->fileSize);
    if (!buf) {
        fclose(fp);
        return;
    }
    n = fread(buf, 1, (size_t)entry->fileSize, fp);
    fclose(fp);
    if (n != (size_t)entry->fileSize) {
        free(buf);
        return;
    }

    /* LSV-02 lives in the PC 3.4 DM_SAVE_HEADER AdditionalData
     * area; F0799/F0800 own the ReDMCSB header obfuscation details. */
    rc = F0799_SAVEGAME_PC34PeekManifest_Compat(
        buf, (int)n, &version, &gameCode, NULL);
    if (rc == SAVEGAME_PC34_MANIFEST_OK) {
        entry->manifestGameCode = gameCode;
        entry->manifestStatus = SAVE_BROWSER_MANIFEST_PRESENT;
        if (entry->expectedGameCode != 0) {
            rc = F0800_SAVEGAME_PC34ValidateGameCode_Compat(
                buf, (int)n, entry->expectedGameCode, 1);
            entry->manifestStatus =
                (rc == SAVEGAME_PC34_MANIFEST_OK)
                    ? SAVE_BROWSER_MANIFEST_MATCH
                    : SAVE_BROWSER_MANIFEST_WRONG_GAME;
        }
    } else if (rc == SAVEGAME_PC34_MANIFEST_ERR_NOT_PRESENT) {
        entry->manifestStatus = SAVE_BROWSER_MANIFEST_NOT_PRESENT;
    } else if (rc == SAVEGAME_PC34_MANIFEST_ERR_BAD_VERSION ||
               rc == SAVEGAME_PC34_MANIFEST_ERR_BODY_TRUNCATED) {
        entry->manifestStatus = SAVE_BROWSER_MANIFEST_UNSUPPORTED;
    }
    (void)version;
    free(buf);
}

static void format_champion_name(const unsigned char packed[8],
                                 char* out, int outSize);
static void format_csb_champion_name(const char packed[16],
                                     char* out, int outSize);

static int attach_dm1_pc34_roundtrip_receipt(M12_SaveBrowserEntry* entry,
                                             const DM1OriginalSavePC34HandoffReport*
                                                 report,
                                             uint32_t gameID) {
    DM1OriginalSavePC34HandoffReport import_report;
    DM1OriginalSavePC34HandoffReport verify_report;
    struct DM1OriginalPC34RoundtripReceipt receipt;
    uint8_t* exported_bytes = NULL;
    size_t exported_size = 0u;
    int roundtrip_result = DM1_ORIGINAL_SAVE_PC34_HANDOFF_ERR_IMPORT;

    if (!entry || strcmp(entry->gameId, "dm1") != 0) {
        return 0;
    }
    if (!report ||
        report->part_checksum_ok_count != 5 ||
        report->importer_result != DM1_ORIGINAL_SAVE_PC34_HANDOFF_OK) {
        return 0;
    }
    memset(&receipt, 0, sizeof(receipt));
    memset(&import_report, 0, sizeof(import_report));
    memset(&verify_report, 0, sizeof(verify_report));
    /*
     * ReDMCSB SAVEHEAD.C F0429 lines ~30-54 accepts only the obfuscated
     * save header. CEDTINCD.C F7051/F7057 lines ~226-294 then proves the
     * real DM1 loader route by reading GLOBAL_DATA, ACTIVE_GROUP, PARTY,
     * EVENTS and TIMELINE as checksum-protected save parts.
     */
    exported_bytes = (uint8_t*)malloc(SAVEGAME_PC34_MAX_FILE_SIZE);
    if (exported_bytes) {
        roundtrip_result = dm1_v1_original_save_pc34_roundtrip_world_file(
            entry->fullPath,
            gameID,
            exported_bytes,
            SAVEGAME_PC34_MAX_FILE_SIZE,
            &exported_size,
            &import_report,
            &verify_report);
        free(exported_bytes);
    }
    (void)DM1_BuildOriginalPC34RoundtripReceipt(entry->fullPath,
                                                gameID,
                                                &receipt);

    entry->dm1PC34PartEnvelopeReady = 1;
    entry->dm1PC34PartEnvelopeOkCount =
        (uint16_t)report->part_checksum_ok_count;
    entry->dm1PC34PartEnvelopePayloadBytes = 0u;
    {
        int part_index;
        for (part_index = 0; part_index < 5; ++part_index) {
            entry->dm1PC34PartEnvelopePayloadBytes +=
                report->part_byte_counts[part_index];
        }
    }
    entry->dm1PC34RoundtripReady = 1;
    entry->dm1PC34CoreStateMatches =
        (roundtrip_result == DM1_ORIGINAL_SAVE_PC34_HANDOFF_OK)
            ? 1
            : receipt.coreStateMatches;
    entry->dm1PC34RoundtripBytes =
        exported_size > 0u ? (uint32_t)exported_size
                           : (uint32_t)entry->fileSize;
    entry->dm1PC34RoundtripGameTime = report->original_game_time;
    return 1;
}

static int try_parse_csbwin_boundary_entry(M12_SaveBrowserEntry* entry) {
    CSB_V1_CSBWinSaveDiscoveryResult discovery;

    if (!entry ||
        (entry->expectedGameCode != 0 &&
         entry->expectedGameCode != SAVEGAME_PC34_GAME_CODE_CSB)) {
        return 0;
    }
    memset(&discovery, 0, sizeof(discovery));
    if (csb_v1_csbwin_save_loader_boundary_classify_file(
            entry->fullPath, 0u, &discovery) != 0 ||
        !discovery.filename_candidate || !discovery.xor512_body_valid) {
        return 0;
    }
    snprintf(entry->gameId, sizeof(entry->gameId), "csb");
    entry->expectedGameCode = SAVEGAME_PC34_GAME_CODE_CSB;
    /* Valid body provenance is not yet a complete F0435 world restore.
     * Keep the entry visible for import/corpus discovery, but only make it
     * selectable when the M11 BOOT resume gate accepts it. */
    entry->valid = csb_v1_runtime_can_load_resume_path(entry->fullPath);
    entry->mapLevel = -1;
    entry->championCount = 0;
    entry->champions[0] = '\0';
    snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
             "%s (CSBWin save%s)", entry->gameId,
             entry->valid ? "" : "; import pending");
    return 1;
}

static void format_dm2_champion_name(const char packed[8],
                                     char* out, int outSize) {
    int i;
    int end;
    if (!out || outSize <= 0) return;
    end = 8;
    while (end > 0 &&
           (packed[end - 1] == ' ' || packed[end - 1] == '\0')) {
        --end;
    }
    if (end == 0 || end >= outSize) {
        out[0] = '\0';
        return;
    }
    for (i = 0; i < end; ++i) {
        out[i] = packed[i];
    }
    out[end] = '\0';
}

static int try_parse_dm2_raw_entry(M12_SaveBrowserEntry* entry) {
    M12_Dm2RawSave raw;
    char name[32];
    unsigned char slot = 0u;
    int lastSession = 0;
    int offset = 0;
    int i;
    if (!entry ||
        !dm2_sksave_slot_from_basename(path_basename(entry->fullPath),
                                       &slot, &lastSession) ||
        !read_dm2_raw_sksave(entry->fullPath, &raw)) {
        return 0;
    }
    snprintf(entry->gameId, sizeof(entry->gameId), "dm2");
    entry->expectedGameCode = SAVEGAME_PC34_GAME_CODE_DM2;
    entry->valid = 1;
    entry->mapLevel = (int)raw.state.party_map;
    entry->championCount = (int)raw.state.champion_count;
    entry->champions[0] = '\0';
    for (i = 0; i < entry->championCount && i < DM2_MAX_HEROES; ++i) {
        format_dm2_champion_name(raw.heroes[i].name1, name,
                                 (int)sizeof(name));
        if (name[0] == '\0') snprintf(name, sizeof(name), "CHAMPION %d", i + 1);
        offset += snprintf(entry->champions + offset,
                           sizeof(entry->champions) - (size_t)offset,
                           "%s%s", offset > 0 ? ", " : "", name);
    }
    /* The player's own name for the game comes first, as in the game. */
    snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
             "dm2  %s  L%d  [%s]", raw.label, entry->mapLevel,
             entry->champions);
    return 1;
}

static int try_parse_dm2_session_entry(M12_SaveBrowserEntry* entry) {
    DM2_V1_SessionState session;
    char saveRoot[512];
    char nameBuf[32];
    unsigned char slot = 0u;
    int lastSession = 0;
    int offset;
    int i;

    if (!entry ||
        (entry->expectedGameCode != 0 &&
         entry->expectedGameCode != SAVEGAME_PC34_GAME_CODE_DM2)) {
        return 0;
    }
    if (!dm2_sksave_root_from_path(entry->fullPath,
                                   saveRoot,
                                   sizeof(saveRoot),
                                   &slot,
                                   &lastSession)) {
        return 0;
    }

    /*
     * skproject SKWINSPX/src/v4/skfileop.cpp READ_SAVEGAMES_FILENAMES
     * treats SKSAVE digit slots as the launcher-visible save surface after
     * the 0xBEEF/0xDEAD header check.  This bounded Firestaff path reads
     * the modeled DM2_V1_SessionState payload; broader original SKSAVE
     * dungeon DB pools remain owned by the later full importer.
     */
    memset(&session, 0, sizeof(session));
    if ((lastSession
            ? dm2_v1_session_load_last_session(saveRoot, &session)
            : dm2_v1_session_load_slot(saveRoot, slot, &session)) != 0 ||
        !dm2_v1_session_validate(&session)) {
        return try_parse_dm2_raw_entry(entry);
    }

    snprintf(entry->gameId, sizeof(entry->gameId), "dm2");
    entry->expectedGameCode = SAVEGAME_PC34_GAME_CODE_DM2;
    entry->valid = 1;
    entry->mapLevel = (int)session.party_level;
    entry->championCount = (int)session.champion_count;
    entry->champions[0] = '\0';
    offset = 0;
    for (i = 0; i < session.champion_count && i < 4; ++i) {
        const DM2_ChampionRecord* rec =
            (const DM2_ChampionRecord*)session.champion_data[i];
        if (!rec || rec->max_hp == 0) {
            continue;
        }
        format_dm2_champion_name(rec->first_name,
                                 nameBuf,
                                 (int)sizeof(nameBuf));
        if (nameBuf[0] == '\0') {
            snprintf(nameBuf, sizeof(nameBuf), "CHAMPION %d", i + 1);
        }
        if (offset > 0) {
            offset += snprintf(entry->champions + offset,
                               sizeof(entry->champions) - (size_t)offset,
                               ", ");
        }
        offset += snprintf(entry->champions + offset,
                           sizeof(entry->champions) - (size_t)offset,
                           "%s", nameBuf);
    }

    if (entry->championCount > 0 && entry->champions[0] != '\0') {
        if (lastSession) {
            snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
                     "%s  L%d  [%s]  (DM2 last session)",
                     entry->gameId, entry->mapLevel, entry->champions);
        } else {
        snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
                 "%s  L%d  [%s]  (DM2 slot %u)",
                 entry->gameId, entry->mapLevel, entry->champions,
                 (unsigned)slot);
        }
    } else {
        if (lastSession) {
            snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
                     "%s  L%d  (DM2 last session)",
                     entry->gameId, entry->mapLevel);
        } else {
        snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
                 "%s  L%d  (DM2 slot %u)",
                 entry->gameId, entry->mapLevel, (unsigned)slot);
        }
    }
    return 1;
}

static int try_parse_csb_runtime_entry(M12_SaveBrowserEntry* entry) {
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_PartyState party;
    char nameBuf[32];
    int rc;
    int i;
    int offset;

    if (!entry ||
        (entry->expectedGameCode != 0 &&
         entry->expectedGameCode != SAVEGAME_PC34_GAME_CODE_CSB)) {
        return 0;
    }

    /* Keep Save Browser eligibility identical to M11's F0435 boot gate.
     * A CSBWin body may be parseable enough to expose names below, but it is
     * not a resumable campaign until its complete world conversion exists. */
    if (!csb_v1_runtime_can_load_resume_path(entry->fullPath)) {
        return 0;
    }

    csb_v1_runtime_init(&runtime, NULL);
    /*
     * ReDMCSB LOADSAVE.C F0435 and CSBWin SaveGame.cpp both restore CSB
     * through the CSB namespace, not the DM1 save loader.  Keep the M12
     * browser on the same unified runtime path as quick-resume/M11:
     * Firestaff-native saves, verified CSBWin GAMEBLOCK1/body saves, and
     * raw CSBGAME roster handoffs are classified by one loader.
     */
    rc = csb_v1_runtime_load_game_from_path(&runtime, entry->fullPath);
    if (rc != CSB_V1_LOAD_OK) {
        csb_v1_runtime_cleanup(&runtime);
        return 0;
    }

    if (entry->expectedGameCode == 0 || entry->gameId[0] == '\0') {
        snprintf(entry->gameId, sizeof(entry->gameId), "csb");
        entry->expectedGameCode = SAVEGAME_PC34_GAME_CODE_CSB;
    }
    memset(&party, 0, sizeof(party));
    (void)csb_v1_runtime_get_party_state(&runtime, &party);
    entry->valid = 1;
    entry->csbNewAdventureReady =
        csb_v1_new_adventure_source_ready_pc34(entry->fullPath);
    entry->mapLevel = runtime.current_level;
    entry->championCount = runtime.champion_count;
    if (entry->championCount <= 0 && party.ChampionCount > 0) {
        entry->championCount = party.ChampionCount;
    }
    entry->champions[0] = '\0';
    offset = 0;
    for (i = 0; i < party.ChampionCount && i < CSB_V1_MAX_CHAMPIONS; ++i) {
        format_csb_champion_name(party.Champions[i].Name,
                                 nameBuf, (int)sizeof(nameBuf));
        if (nameBuf[0] == '\0' &&
            party.Champions[i].MaximumHealth <= 0 &&
            party.Champions[i].CurrentHealth <= 0) {
            continue;
        }
        if (nameBuf[0] == '\0') {
            snprintf(nameBuf, sizeof(nameBuf), "CHAMPION %d", i + 1);
        }
        if (offset > 0) {
            offset += snprintf(entry->champions + offset,
                               sizeof(entry->champions) - (size_t)offset,
                               ", ");
        }
        offset += snprintf(entry->champions + offset,
                           sizeof(entry->champions) - (size_t)offset,
                           "%s", nameBuf);
    }

    if (entry->championCount > 0 && entry->champions[0] != '\0') {
        snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
                 "%s  L%d  [%s]  (CSB runtime save)",
                 entry->gameId, entry->mapLevel, entry->champions);
    } else {
        snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
                 "%s  L%d  (CSB runtime save)",
                 entry->gameId, entry->mapLevel);
    }

    csb_v1_runtime_cleanup(&runtime);
    return 1;
}

static int try_parse_nexus_fnxs_entry(M12_SaveBrowserEntry* entry) {
    Nexus_V1_SaveHeader header;
    unsigned char* champion_buf = NULL;
    unsigned char* world_buf = NULL;
    size_t champion_read = 0u;
    size_t world_read = 0u;
    size_t champion_cap;
    size_t world_cap;
    char diagnostic[256];
    Nexus_SaveResult result;

    if (!entry ||
        (entry->expectedGameCode != 0 &&
         entry->expectedGameCode != SAVEGAME_PC34_GAME_CODE_NEXUS)) {
        return 0;
    }

    champion_cap = nexus_v1_save_max_champion_pool_size();
    world_cap = nexus_v1_save_max_world_size();
    champion_buf = (unsigned char*)malloc(champion_cap);
    world_buf = (unsigned char*)malloc(world_cap);
    if (!champion_buf || !world_buf) {
        free(champion_buf);
        free(world_buf);
        return 0;
    }

    memset(&header, 0, sizeof(header));
    memset(diagnostic, 0, sizeof(diagnostic));
    /*
     * Firestaff Nexus saves are the FNXS container from
     * include/nexus_v1_save.h.  Validate the complete header/data/CRC
     * envelope here so M12 only offers saves that the M11 Nexus resume
     * path can hand to nexus_v1_load_full_from_path_with_runtime().
     * Original Saturn memory-card bytes remain intentionally out of
     * scope until that format is decoded.
     */
    result = nexus_v1_load_from_path(entry->fullPath,
                                     &header,
                                     champion_buf,
                                     champion_cap,
                                     &champion_read,
                                     world_buf,
                                     world_cap,
                                     &world_read,
                                     diagnostic,
                                     sizeof(diagnostic));
    free(champion_buf);
    free(world_buf);
    if (result != NEXUS_SAVE_OK) {
        return 0;
    }

    snprintf(entry->gameId, sizeof(entry->gameId), "nexus");
    entry->expectedGameCode = SAVEGAME_PC34_GAME_CODE_NEXUS;
    entry->valid = 1;
    entry->mapLevel = (int)header.current_level;
    entry->championCount = 0;
    entry->champions[0] = '\0';
    if (header.description[0] != '\0') {
        snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
                 "%s  L%d  X%d Y%d  (%.*s)",
                 entry->gameId,
                 entry->mapLevel,
                 (int)header.party_x,
                 (int)header.party_y,
                 (int)sizeof(header.description),
                 header.description);
    } else {
        snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
                 "%s  L%d  X%d Y%d  (FNXS save)",
                 entry->gameId,
                 entry->mapLevel,
                 (int)header.party_x,
                 (int)header.party_y);
    }
    (void)champion_read;
    (void)world_read;
    return 1;
}

#if !defined(FIRESTAFF_THERON_PRODUCTION)
static int try_parse_theron_tqsv_entry(M12_SaveBrowserEntry* entry) {
    Theron_SaveSlot slotInfo;
    int slot = -1;
    char saveRoot[512];
    const char* slash;
    size_t len;

    if (!entry ||
        (entry->expectedGameCode != 0 &&
         entry->expectedGameCode != SAVEGAME_PC34_GAME_CODE_THERON)) {
        return 0;
    }
    if (!theron_tqsv_slot_from_basename(path_basename(entry->fullPath),
                                        &slot)) {
        return 0;
    }

    slash = strrchr(entry->fullPath, '/');
#ifdef _WIN32
    {
        const char* backslash = strrchr(entry->fullPath, '\\');
        if (!slash || (backslash && backslash > slash)) {
            slash = backslash;
        }
    }
#endif
    if (!slash || slash == entry->fullPath) {
        snprintf(saveRoot, sizeof(saveRoot), ".");
    } else {
        len = (size_t)(slash - entry->fullPath);
        if (len >= sizeof(saveRoot)) {
            return 0;
        }
        memcpy(saveRoot, entry->fullPath, len);
        saveRoot[len] = '\0';
    }

    memset(&slotInfo, 0, sizeof(slotInfo));
    /*
     * THQUEST.ASM T080 allows saves only between dungeons.  Keep M12 on
     * the same .tqsv validation path as M11's Theron startup Continue
     * row instead of accepting arbitrary .tqsv-named bytes.
     */
    if (theron_v1_save_load_from_slot(saveRoot,
                                      slot,
                                      NULL,
                                      0,
                                      NULL,
                                      0,
                                      &slotInfo) != 0 ||
        !slotInfo.valid) {
        return 0;
    }

    snprintf(entry->gameId, sizeof(entry->gameId), "theron");
    entry->expectedGameCode = SAVEGAME_PC34_GAME_CODE_THERON;
    entry->valid = 1;
    entry->mapLevel = (int)slotInfo.current_dungeon;
    entry->championCount = 0;
    entry->champions[0] = '\0';
    if (slotInfo.label[0] != '\0') {
        snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
                 "%s  D%d  [%s]  (Theron slot %d)",
                 entry->gameId,
                 (int)slotInfo.current_dungeon,
                 slotInfo.label,
                 slot);
    } else {
        snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
                 "%s  D%d  (Theron slot %d)",
                 entry->gameId,
                 (int)slotInfo.current_dungeon,
                 slot);
    }
    return 1;
}

static int try_parse_theron_srm_entry(M12_SaveBrowserEntry* entry) {
    Theron_V1SrmEnvelopeReceipt envelope;
    Theron_V1SrmEnvelopeKind kind;
    uint8_t scratch[THERON_V1_SRM_BODY_DECODE_MAX_BYTES];
    int slot = -1;

    if (!entry ||
        (entry->expectedGameCode != 0 &&
         entry->expectedGameCode != SAVEGAME_PC34_GAME_CODE_THERON)) {
        return 0;
    }
    if (!theron_srm_slot_from_basename(path_basename(entry->fullPath),
                                       &slot)) {
        return 0;
    }

    memset(scratch, 0, sizeof(scratch));
    memset(&envelope, 0, sizeof(envelope));
    /*
     * TQ Save Disk SRM files are launcher-visible only when the current
     * bounded body decoder can restore progression.  Unknown real
     * Sphenx/Greatstone bodies stay non-launchable until their body
     * format is decoded.
     */
    kind = theron_v1_srm_decode_path(entry->fullPath,
                                     slot,
                                     scratch,
                                     sizeof(scratch),
                                     &envelope);
    if ((kind != THERON_V1_SRM_ENVELOPE_KIND_PROGRESSION &&
         kind != THERON_V1_SRM_ENVELOPE_KIND_PROGRESSION_PARTY) ||
        !envelope.progression.restored) {
        return 0;
    }

    snprintf(entry->gameId, sizeof(entry->gameId), "theron");
    entry->expectedGameCode = SAVEGAME_PC34_GAME_CODE_THERON;
    entry->valid = 1;
    entry->mapLevel = (int)envelope.progression.current_dungeon;
    entry->championCount = envelope.party.restored ? 1 : 0;
    entry->champions[0] = '\0';
    if (envelope.party.restored) {
        snprintf(entry->champions,
                 sizeof(entry->champions),
                 "Theron");
    }
    snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
             "%s  D%d  Q%02x  (Theron SRM slot %d)",
             entry->gameId,
             (int)envelope.progression.current_dungeon,
             (unsigned int)envelope.progression.quest_items_bitmask,
             slot);
    return 1;
}
#endif

static int try_parse_dm1_pc34_vanilla_entry(M12_SaveBrowserEntry* entry) {
    FILE* fp;
    unsigned char* buf;
    size_t n;
    int rc;
    struct SaveGame_Compat sg;
    struct PartyState_Compat party;
    DM1OriginalSavePC34HandoffReport originalReport;
    char nameBuf[16];
    int offset;
    int i;

    if (!entry ||
        entry->manifestStatus != SAVE_BROWSER_MANIFEST_NOT_PRESENT ||
        entry->expectedGameCode != SAVEGAME_PC34_GAME_CODE_DM1 ||
        entry->fileSize <= 0 ||
        entry->fileSize > (long)SAVEGAME_PC34_MAX_FILE_SIZE) {
        return 0;
    }

    memset(&sg, 0, sizeof(sg));
    memset(&party, 0, sizeof(party));
    sg.party = &party;
    rc = dm1_v1_original_save_pc34_handoff_file(
        entry->fullPath, &sg, &originalReport);
    if (rc == DM1_ORIGINAL_SAVE_PC34_HANDOFF_OK) {
        (void)attach_dm1_pc34_roundtrip_receipt(
            entry, &originalReport, 0x44534d31u);
        entry->valid = 1;
        entry->mapLevel = sg.party ? sg.party->mapIndex : -1;
        entry->championCount = sg.party ? sg.party->championCount : 0;
        entry->champions[0] = '\0';
        offset = 0;
        for (i = 0; sg.party && i < sg.party->championCount &&
                    i < CHAMPION_MAX_PARTY; ++i) {
            if (!sg.party->champions[i].present) continue;
            format_champion_name(sg.party->champions[i].name,
                                 nameBuf, (int)sizeof(nameBuf));
            if (nameBuf[0] == '\0') continue;
            if (offset > 0) {
                offset += snprintf(entry->champions + offset,
                                   sizeof(entry->champions) - (size_t)offset,
                                   ", ");
            }
            offset += snprintf(entry->champions + offset,
                               sizeof(entry->champions) - (size_t)offset,
                               "%s", nameBuf);
        }
        if (entry->mapLevel >= 0 && entry->championCount > 0) {
            snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
                     "%s  L%d  [%s]  (original PC34 save)",
                     entry->gameId, entry->mapLevel, entry->champions);
        } else if (entry->mapLevel >= 0) {
            snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
                     "%s  L%d  (original PC34 save)",
                     entry->gameId, entry->mapLevel);
        } else {
            snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
                     "%s (original PC34 save)", entry->gameId);
        }
        return 1;
    }

    fp = fopen(entry->fullPath, "rb");
    if (!fp) return 0;
    buf = (unsigned char*)malloc((size_t)entry->fileSize);
    if (!buf) {
        fclose(fp);
        return 0;
    }
    n = fread(buf, 1, (size_t)entry->fileSize, fp);
    fclose(fp);
    if (n != (size_t)entry->fileSize) {
        free(buf);
        return 0;
    }

    rc = F0800_SAVEGAME_PC34ValidateGameCode_Compat(
        buf, (int)n, SAVEGAME_PC34_GAME_CODE_DM1,
        /* requireManifest = */ 0);
    if (rc != SAVEGAME_PC34_MANIFEST_OK) {
        free(buf);
        return 0;
    }

    memset(&sg, 0, sizeof(sg));
    memset(&party, 0, sizeof(party));
    sg.party = &party;
    rc = F0796_SAVEGAME_ImportPC34_Compat(buf, (int)n, &sg,
                                          /* strictChecksums = */ 0);
    free(buf);
    if (rc != SAVEGAME_PC34_OK) {
        return 0;
    }

    /*
     * ReDMCSB SAVEHEAD.C F0429 only proves the obfuscated DM_SAVE_HEADER.
     * CEDTINCD.C F7057 is the original load path for the five real save
     * parts. Header-only PC34 files may be inspected here, but M12 must not
     * present them as load-ready DM1 original saves.
     */
    entry->valid = 0;
    entry->mapLevel = sg.party ? sg.party->mapIndex : -1;
    entry->championCount = sg.party ? sg.party->championCount : 0;
    entry->champions[0] = '\0';
    if (entry->mapLevel >= 0) {
        snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
                 "%s  L%d  (PC34 header only)",
                 entry->gameId, entry->mapLevel);
    } else {
        snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
                 "%s (PC34 header only)", entry->gameId);
    }
    return 1;
}

static int try_parse_dm1_amiga_entry(M12_SaveBrowserEntry* entry) {
    const size_t maximumBytes=SAVEGAME_PC34_MAX_FILE_SIZE;
    unsigned char* bytes=NULL;
    size_t size=0U;
    Dm1V1AmigaSaveF0435Receipt receipt;
    int result;
    if (!entry || entry->expectedGameCode!=SAVEGAME_PC34_GAME_CODE_DM1 ||
        (entry->manifestStatus!=SAVE_BROWSER_MANIFEST_NOT_PRESENT &&
         entry->manifestStatus!=SAVE_BROWSER_MANIFEST_UNKNOWN) ||
        entry->fileSize<=0 || (unsigned long)entry->fileSize>maximumBytes) return 0;
    if (!asset_read_path_alloc(entry->fullPath,&bytes,&size)) return 0;
    memset(&receipt,0,sizeof(receipt));
    /* ReDMCSB LOADSAVE.C F0435:2665-2827 and READWRIT.C F0417/F0419:
     * accept only the existing authenticated Amiga format-5 body and tail.
     * A language filename alone does not establish A36 save compatibility. */
    result=size<=maximumBytes &&
        dm1_v1_original_save_amiga_f0435_receipt_bytes(bytes,size,&receipt)==DM1_V1_AMIGA_SAVE_F0435_OK &&
        receipt.header_authenticated && receipt.body_authenticated && receipt.tail_authenticated &&
        receipt.parts_authenticated==DM1_V1_AMIGA_SAVE_F0435_PART_COUNT;
    free(bytes);
    if (!result) return 0;
    entry->valid=1;
    entry->mapLevel=receipt.party_map_index;
    entry->championCount=(int)receipt.party_champion_count;
    entry->champions[0]='\0';
    snprintf(entry->label,SAVE_BROWSER_LABEL_MAX,"%s  L%d",entry->gameId,entry->mapLevel);
    return 1;
}

/* Fills in level, champions and label for a save that Firestaff wrote. */
static void describe_dm1_native_party(M12_SaveBrowserEntry* entry,
                                      const struct PartyState_Compat* party) {
    int i;
    int offset = 0;
    char nameBuf[16];

    entry->valid = 1;
    entry->mapLevel = party->mapIndex;
    entry->championCount = party->championCount;
    entry->champions[0] = '\0';
    for (i = 0; i < party->championCount && i < CHAMPION_MAX_PARTY; ++i) {
        if (!party->champions[i].present) continue;
        format_champion_name(party->champions[i].name,
                             nameBuf, (int)sizeof(nameBuf));
        if (nameBuf[0] == '\0') continue;
        if (offset > 0) {
            offset += snprintf(entry->champions + offset,
                               sizeof(entry->champions) - (size_t)offset,
                               ", ");
        }
        offset += snprintf(entry->champions + offset,
                           sizeof(entry->champions) - (size_t)offset,
                           "%s", nameBuf);
    }

    if (entry->championCount > 0 && entry->mapLevel >= 0) {
        snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
                 "%s  L%d  [%s]  (Firestaff native save)",
                 entry->gameId, entry->mapLevel, entry->champions);
    } else if (entry->mapLevel >= 0) {
        snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
                 "%s  L%d  (Firestaff native save)",
                 entry->gameId, entry->mapLevel);
    } else {
        snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
                 "%s (Firestaff native save)", entry->gameId);
    }
}

static int try_parse_dm1_native_entry(M12_SaveBrowserEntry* entry) {
    struct GameWorld_Compat world;
    struct DM1SaveHeader hdr;
    FILE* fp;
    unsigned char magic[8];
    int rc;

    if (!entry || entry->expectedGameCode != SAVEGAME_PC34_GAME_CODE_DM1) {
        return 0;
    }
    fp = fopen(entry->fullPath, "rb");
    if (!fp) return 0;
    if (fread(magic, 1, sizeof(magic), fp) != sizeof(magic)) {
        fclose(fp);
        return 0;
    }
    fclose(fp);
    if (WorldSnapshot_IsSnapshot(magic, sizeof(magic))) {
        struct PartyState_Compat party;
        uint8_t* bytes = NULL;
        size_t size = 0u;
        rc = asset_read_path_alloc(entry->fullPath, &bytes, &size) &&
            WorldSnapshot_ReadParty(bytes, size, &party) == WORLD_SNAPSHOT_OK;
        free(bytes);
        if (rc) describe_dm1_native_party(entry, &party);
        return rc;
    }
    if (memcmp(magic, DM1_SAVE_MAGIC, sizeof(magic)) != 0) {
        return 0;
    }

    memset(&world, 0, sizeof(world));
    memset(&hdr, 0, sizeof(hdr));
    rc = DM1_LoadGame(entry->fullPath, &world, &hdr);
    if (rc != DM1_SAVE_OK) {
        return 0;
    }
    describe_dm1_native_party(entry, &world.party);
    F0883_WORLD_Free_Compat(&world);
    (void)hdr;
    return 1;
}

/* Format a champion name from packed 8-byte field (may lack NUL). */
static void format_champion_name(const unsigned char packed[8],
                                 char* out, int outSize) {
    int i, end;
    if (outSize <= 0) return;

    /* Find last non-space, non-NUL character */
    end = 8;
    while (end > 0 && (packed[end - 1] == ' ' || packed[end - 1] == '\0'))
        end--;

    if (end == 0 || end >= outSize) {
        out[0] = '\0';
        return;
    }
    for (i = 0; i < end; i++)
        out[i] = (char)packed[i];
    out[end] = '\0';
}

static void format_csb_champion_name(const char packed[16],
                                     char* out, int outSize) {
    int i;
    int end;
    if (outSize <= 0) return;
    end = 16;
    while (end > 0 &&
           (packed[end - 1] == ' ' || packed[end - 1] == '\0')) {
        --end;
    }
    if (end == 0 || end >= outSize) {
        out[0] = '\0';
        return;
    }
    for (i = 0; i < end; ++i) {
        out[i] = packed[i];
    }
    out[end] = '\0';
}

/* Parse save file and fill entry metadata. Returns 1 on success. */
static int parse_save_entry(M12_SaveBrowserEntry* entry) {
    struct SaveGame_Compat sg;
    int rc, i;
    char nameBuf[16];
    int offset;

    classify_pc34_manifest(entry);

    if (entry->expectedGameCode == SAVEGAME_PC34_GAME_CODE_DM1 &&
        entry->manifestStatus == SAVE_BROWSER_MANIFEST_NOT_PRESENT &&
        try_parse_dm1_pc34_vanilla_entry(entry)) {
        return 1;
    }

    if (try_parse_dm1_amiga_entry(entry)) return 1;

    memset(&sg, 0, sizeof(sg));
    rc = F0786_SAVEGAME_LoadFromFile_Compat(entry->fullPath, &sg);
    if (rc != SAVEGAME_OK) {
        if (try_parse_dm2_session_entry(entry)) {
            return 1;
        }
        if (try_parse_csb_runtime_entry(entry)) {
            return 1;
        }
        if (try_parse_csbwin_boundary_entry(entry)) {
            return 1;
        }
        if (try_parse_nexus_fnxs_entry(entry)) {
            return 1;
        }
#if !defined(FIRESTAFF_THERON_PRODUCTION)
        if (try_parse_theron_tqsv_entry(entry)) {
            return 1;
        }
        if (try_parse_theron_srm_entry(entry)) {
            return 1;
        }
#endif
        if (try_parse_dm1_native_entry(entry)) {
            return 1;
        }
        if (try_parse_dm1_pc34_vanilla_entry(entry)) {
            return 1;
        }
        if (entry->manifestStatus == SAVE_BROWSER_MANIFEST_MATCH) {
            entry->valid = 1;
            entry->mapLevel = -1;
            entry->championCount = 0;
            entry->champions[0] = '\0';
            snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
                     "%s (PC34 %s save)", entry->gameId,
                     F0801_SAVEGAME_PC34GameCodeName_Compat(
                         entry->manifestGameCode));
            return 1;
        }
        if (entry->manifestStatus == SAVE_BROWSER_MANIFEST_WRONG_GAME) {
            entry->valid = 0;
            entry->mapLevel = -1;
            entry->championCount = 0;
            entry->champions[0] = '\0';
            snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
                     "%s (wrong-game save is %s)", entry->gameId,
                     F0801_SAVEGAME_PC34GameCodeName_Compat(
                         entry->manifestGameCode));
            return 0;
        }
        if (entry->manifestStatus == SAVE_BROWSER_MANIFEST_UNSUPPORTED) {
            entry->valid = 0;
            entry->mapLevel = -1;
            entry->championCount = 0;
            entry->champions[0] = '\0';
            snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
                     "%s (unsupported save manifest)", entry->gameId);
            return 0;
        }
        entry->valid = 0;
        entry->mapLevel = -1;
        entry->championCount = 0;
        entry->champions[0] = '\0';
        snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
                 "%s (corrupt/unreadable)", entry->gameId);
        return 0;
    }

    entry->valid = 1;

    /* Extract party info */
    if (sg.party) {
        entry->mapLevel = sg.party->mapIndex;
        entry->championCount = sg.party->championCount;

        /* Build champion name list */
        offset = 0;
        entry->champions[0] = '\0';
        for (i = 0; i < sg.party->championCount && i < CHAMPION_MAX_PARTY; i++) {
            if (!sg.party->champions[i].present) continue;
            format_champion_name(sg.party->champions[i].name,
                                 nameBuf, (int)sizeof(nameBuf));
            if (nameBuf[0] == '\0') continue;
            if (offset > 0) {
                offset += snprintf(entry->champions + offset,
                                   sizeof(entry->champions) - (size_t)offset,
                                   ", ");
            }
            offset += snprintf(entry->champions + offset,
                               sizeof(entry->champions) - (size_t)offset,
                               "%s", nameBuf);
        }
    } else {
        entry->mapLevel = -1;
        entry->championCount = 0;
        entry->champions[0] = '\0';
    }

    /* Build display label */
    if (entry->championCount > 0 && entry->mapLevel >= 0) {
        snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
                 "%s  L%d  [%s]", entry->gameId,
                 entry->mapLevel, entry->champions);
    } else if (entry->championCount > 0) {
        snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
                 "%s  [%s]", entry->gameId, entry->champions);
    } else {
        snprintf(entry->label, SAVE_BROWSER_LABEL_MAX,
                 "%s", entry->gameId);
    }

    /* Free allocated subsystem pointers (F0786 allocates them) */
    free(sg.party);
    free(sg.lastMovement);
    free(sg.pendingSensorEffects);
    free(sg.timeline);
    free(sg.combatScratch);
    free(sg.magic);
    free(sg.mutations);

    return 1;
}

/* Compare entries by modification time (newest first). */
static int compare_entries(const void* a, const void* b) {
    const M12_SaveBrowserEntry* ea = (const M12_SaveBrowserEntry*)a;
    const M12_SaveBrowserEntry* eb = (const M12_SaveBrowserEntry*)b;
    if (eb->fileModTime > ea->fileModTime) return 1;
    if (eb->fileModTime < ea->fileModTime) return -1;
    return strcmp(ea->filename, eb->filename);
}

static int save_browser_has_path(const M12_SaveBrowserState* state,
                                 const char* fullPath) {
    int i;
    if (!state || !fullPath) return 0;
    for (i = 0; i < state->entryCount; ++i) {
        if (strcmp(state->entries[i].fullPath, fullPath) == 0) {
            return 1;
        }
    }
    return 0;
}

int save_browser_scan_dir(M12_SaveBrowserState* state,
                                 const char* dirPath) {
    DIR* dir;
    struct dirent* ent;
    struct stat st;
    M12_SaveBrowserEntry* entry;
    char fullPath[512];
    int added = 0;
    int n;

    if (!state || !dirPath || dirPath[0] == '\0') return 0;
    dir = opendir(dirPath);
    if (!dir) return 0;

    while ((ent = readdir(dir)) != NULL) {
        if (state->entryCount >= SAVE_BROWSER_MAX_ENTRIES) break;
        if (!is_save_file(ent->d_name)) continue;

        n = snprintf(fullPath, sizeof(fullPath), "%s/%s",
                     dirPath, ent->d_name);
        if (n <= 0 || n >= (int)sizeof(fullPath)) continue;
        if ((size_t)n >= SAVE_BROWSER_FILENAME_MAX) continue;
        if (save_browser_has_path(state, fullPath)) continue;

        entry = &state->entries[state->entryCount];
        snprintf(entry->filename, SAVE_BROWSER_FILENAME_MAX,
                 "%s", ent->d_name);
        snprintf(entry->fullPath, SAVE_BROWSER_FILENAME_MAX,
                 "%s", fullPath);

        extract_game_id(ent->d_name, entry->gameId,
                        (int)sizeof(entry->gameId));

        if (stat(fullPath, &st) == 0) {
            entry->fileModTime = st.st_mtime;
            entry->fileSize = (long)st.st_size;
        } else {
            entry->fileModTime = 0;
            entry->fileSize = 0;
        }

        parse_save_entry(entry);
        ++state->entryCount;
        ++added;
    }
    closedir(dir);
    return added;
}

/* ------------------------------------------------------------------ */
/*  Public API                                                         */
/* ------------------------------------------------------------------ */

/* Firestaff keeps DM2 games in one folder for each edition, because the
 * dungeons differ: m11_game_view.c m11_dm2_user_save_root(). */
static void save_browser_scan_dm2_editions(M12_SaveBrowserState* state,
                                           const char* dm2Dir) {
    static const char* const editions[] = {
        "pc-en", "pc-fr", "pc-jewel", "mac-en", "mac-fr", "amiga-en",
        "fmtowns-ja"
    };
    char dir[512];
    size_t i;
    for (i = 0u; i < sizeof(editions) / sizeof(editions[0]); ++i) {
        const int n = snprintf(dir, sizeof(dir), "%s/%s", dm2Dir, editions[i]);
        if (n > 0 && n < (int)sizeof(dir)) {
            (void)save_browser_scan_dir(state, dir);
        }
    }
}

int M12_SaveBrowser_Scan(M12_SaveBrowserState* state, const char* dataDir) {
    static const char* const games[] = {
        "dm1", "csb", "dm2", "nexus", "theron"
    };
    char saveDir[512];
    char userDataDir[512];
    int i;
    int n;

    if (!state || !dataDir) return 0;

    memset(state, 0, sizeof(*state));
    state->selectedIndex = 0;
    state->scrollOffset = 0;
    state->confirmDelete = 0;

    (void)save_browser_scan_dir(state, dataDir);

    /*
     * Runtime saves are not game data.  The launcher still receives the
     * data root, so bridge the common Firestaff layout where saves live
     * beside the data tree: ~/.firestaff/data/../saves/{game}/.  Also
     * accept an embedded data-root saves/{game}/ directory for imported
     * portable bundles.
     */
    for (i = 0; i < (int)(sizeof(games) / sizeof(games[0])); ++i) {
        if (state->entryCount >= SAVE_BROWSER_MAX_ENTRIES) break;
        n = snprintf(saveDir, sizeof(saveDir), "%s/../saves/%s",
                     dataDir, games[i]);
        if (n > 0 && n < (int)sizeof(saveDir)) {
            (void)save_browser_scan_dir(state, saveDir);
            if (strcmp(games[i], "dm2") == 0) {
                save_browser_scan_dm2_editions(state, saveDir);
            }
        }
        if (state->entryCount >= SAVE_BROWSER_MAX_ENTRIES) break;
        n = snprintf(saveDir, sizeof(saveDir), "%s/saves/%s",
                     dataDir, games[i]);
        if (n > 0 && n < (int)sizeof(saveDir)) {
            (void)save_browser_scan_dir(state, saveDir);
            if (strcmp(games[i], "dm2") == 0) {
                save_browser_scan_dm2_editions(state, saveDir);
            }
        }
    }

    /* Game data and writable saves deliberately have separate roots.  In
     * particular, a macOS launcher may use an external/.firestaff data root
     * while normal sessions write to Application Support/Firestaff/saves.
     * ReDMCSB CEDTINC7.C selects a real DM1 save through the utility flow;
     * do not make that choice disappear merely because its game data lives
     * elsewhere.  Duplicate paths remain harmless through
     * save_browser_has_path(). */
    if (FSP_GetUserDataDir(userDataDir, sizeof(userDataDir))) {
        for (i = 0; i < (int)(sizeof(games) / sizeof(games[0])); ++i) {
            if (state->entryCount >= SAVE_BROWSER_MAX_ENTRIES) break;
            n = snprintf(saveDir, sizeof(saveDir), "%s/saves/%s",
                         userDataDir, games[i]);
            if (n > 0 && n < (int)sizeof(saveDir)) {
                (void)save_browser_scan_dir(state, saveDir);
                if (strcmp(games[i], "dm2") == 0) {
                    save_browser_scan_dm2_editions(state, saveDir);
                }
            }
        }
    }

    /* Sort by modification time (newest first) */
    if (state->entryCount > 1) {
        qsort(state->entries, (size_t)state->entryCount,
              sizeof(M12_SaveBrowserEntry), compare_entries);
    }

    return state->entryCount;
}

int M12_SaveBrowser_HandleInput(M12_SaveBrowserState* state, int input) {
    if (!state || state->entryCount == 0) return 0;

    /* Cancel delete confirmation on any non-accept input */
    if (state->confirmDelete && input != 5 /* ACCEPT */) {
        state->confirmDelete = 0;
        return 0;
    }

    switch (input) {
    case 1: /* UP */
        if (state->selectedIndex > 0) {
            state->selectedIndex--;
            if (state->selectedIndex < state->scrollOffset)
                state->scrollOffset = state->selectedIndex;
        }
        break;

    case 2: /* DOWN */
        if (state->selectedIndex < state->entryCount - 1) {
            state->selectedIndex++;
            /* Scroll if needed (assume ~8 visible rows) */
            if (state->selectedIndex >= state->scrollOffset + 8)
                state->scrollOffset = state->selectedIndex - 7;
        }
        break;

    case 5: /* ACCEPT — load selected save */
        if (state->confirmDelete) {
            /* Confirm delete */
            M12_SaveBrowser_DeleteSelected(state);
            state->confirmDelete = 0;
            return 0;
        }
        return state->entries[state->selectedIndex].valid ? 1 : 0;

    case 7: /* ACTION — initiate delete */
        state->confirmDelete = 1;
        break;

    default:
        break;
    }

    return 0;
}

int M12_SaveBrowser_DeleteSelected(M12_SaveBrowserState* state) {
    int idx, i;

    if (!state || state->entryCount == 0) return -1;
    idx = state->selectedIndex;
    if (idx < 0 || idx >= state->entryCount) return -1;

    /* Delete the file */
    if (remove(state->entries[idx].fullPath) != 0) {
        return -1;
    }

    /* Shift remaining entries down */
    for (i = idx; i < state->entryCount - 1; i++) {
        state->entries[i] = state->entries[i + 1];
    }
    state->entryCount--;

    /* Adjust selection */
    if (state->selectedIndex >= state->entryCount && state->entryCount > 0) {
        state->selectedIndex = state->entryCount - 1;
    }
    if (state->entryCount == 0) {
        state->selectedIndex = 0;
    }

    return 0;
}

int M12_SaveBrowser_ExportSelected(const M12_SaveBrowserState* state,
                                   const char* exportDir,
                                   char* outPath,
                                   int outPathSize) {
    const M12_SaveBrowserEntry* entry;
    char dst[512];
    if (outPath && outPathSize > 0) outPath[0] = '\0';
    entry = M12_SaveBrowser_GetSelected(state);
    if (!entry || !exportDir || !*exportDir || !file_exists(entry->fullPath)) {
        return -1;
    }
    snprintf(dst, sizeof(dst), "%s/%s", exportDir, entry->filename);
    if (copy_file_bytes(entry->fullPath, dst) != 0) {
        return -1;
    }
    if (outPath && outPathSize > 0) {
        snprintf(outPath, (size_t)outPathSize, "%s", dst);
    }
    return 0;
}

int M12_SaveBrowser_ExportSelectedAsDM1PC34(
    const M12_SaveBrowserState* state,
    const char* exportDir,
    char* outPath,
    int outPathSize) {
    const M12_SaveBrowserEntry* entry;
    struct GameWorld_Compat world;
    struct DM1SaveHeader hdr;
    struct DM1OriginalPC34RoundtripReceipt receipt;
    char base[SAVE_BROWSER_FILENAME_MAX];
    char dst[512];
    uint32_t gameID;
    int rc;

    if (outPath && outPathSize > 0) outPath[0] = '\0';
    entry = M12_SaveBrowser_GetSelected(state);
    if (!entry || !exportDir || !*exportDir || !file_exists(entry->fullPath)) {
        return -1;
    }
    if (strcmp(entry->gameId, "dm1") != 0 || !entry->valid) {
        return -1;
    }

    memset(&world, 0, sizeof(world));
    memset(&hdr, 0, sizeof(hdr));
    rc = DM1_LoadGame(entry->fullPath, &world, &hdr);
    if (rc != DM1_SAVE_OK) {
        return -1;
    }

    build_pc34_export_basename(entry->filename, base, (int)sizeof(base));
    snprintf(dst, sizeof(dst), "%s/%s", exportDir, base);
    if (file_exists(dst)) {
        F0883_WORLD_Free_Compat(&world);
        return -1;
    }

    /*
     * ReDMCSB LOADSAVE.C F0433 writes the original GLOBAL_DATA,
     * ACTIVE_GROUP, PARTY, EVENTS, and TIMELINE save parts; F0435 reads
     * the same parts back. DM1_SaveGamePC34 owns that PC 3.4-shaped
     * write-back from Firestaff's bounded GameWorld_Compat state.
     */
    gameID = hdr.gameID != 0u ? hdr.gameID : 0x44534D31u;
    rc = DM1_SaveGamePC34(&world, dst, gameID);
    F0883_WORLD_Free_Compat(&world);
    if (rc != DM1_SAVE_OK) {
        remove(dst);
        return -1;
    }
    memset(&receipt, 0, sizeof(receipt));
    if (!DM1_BuildOriginalPC34RoundtripReceipt(dst, gameID, &receipt) ||
        !receipt.roundtripSucceeded ||
        !receipt.coreStateMatches) {
        struct SaveGame_Compat imported;
        struct PartyState_Compat importedParty;
        struct TimelineQueue_Compat importedTimeline;
        DM1OriginalSavePC34HandoffReport handoff;

        memset(&imported, 0, sizeof(imported));
        memset(&importedParty, 0, sizeof(importedParty));
        memset(&importedTimeline, 0, sizeof(importedTimeline));
        memset(&handoff, 0, sizeof(handoff));
        imported.party = &importedParty;
        imported.timeline = &importedTimeline;
        if (dm1_v1_original_save_pc34_handoff_file(dst, &imported,
                                                   &handoff) !=
                DM1_ORIGINAL_SAVE_PC34_HANDOFF_OK ||
            handoff.importer_result != DM1_ORIGINAL_SAVE_PC34_HANDOFF_OK ||
            handoff.part_checksum_ok_count != 5) {
            remove(dst);
            return -1;
        }
    }

    if (outPath && outPathSize > 0) {
        snprintf(outPath, (size_t)outPathSize, "%s", dst);
    }
    return 0;
}

int M12_SaveBrowser_ExportDM1PC34Corpus(
    const M12_SaveBrowserState* state,
    const char* exportDir,
    int* outExportedCount,
    int* outSkippedCount) {
    M12_SaveBrowserDM1PC34CorpusReceipt receipt;

    if (outExportedCount) *outExportedCount = 0;
    if (outSkippedCount) *outSkippedCount = 0;
    if (M12_SaveBrowser_ExportDM1PC34CorpusReceipt(state, exportDir,
                                                   &receipt) != 0) {
        if (outSkippedCount) *outSkippedCount = receipt.skippedCount;
        return -1;
    }
    if (outExportedCount) *outExportedCount = receipt.exportedCount;
    if (outSkippedCount) *outSkippedCount = receipt.skippedCount;
    return 0;
}

int M12_SaveBrowser_ExportDM1PC34CorpusReceipt(
    const M12_SaveBrowserState* state,
    const char* exportDir,
    M12_SaveBrowserDM1PC34CorpusReceipt* outReceipt) {
    M12_SaveBrowserDM1PC34CorpusReceipt receipt;
    M12_SaveBrowserState one;
    int i;

    if (!outReceipt) {
        return -1;
    }
    m12_dm1_pc34_corpus_receipt_init(&receipt, 1);
    if (!state || !exportDir || !*exportDir) {
        *outReceipt = receipt;
        return -1;
    }
    receipt.sourceEntryCount = state->entryCount;
    for (i = 0; i < state->entryCount; ++i) {
        const M12_SaveBrowserEntry* entry = &state->entries[i];
        if (strcmp(entry->gameId, "dm1") != 0) {
            ++receipt.skippedCount;
            continue;
        }
        ++receipt.dm1CandidateCount;
        if (entry->dm1PC34PartEnvelopeReady) {
            ++receipt.f7057ReadyCount;
        }
        memset(&one, 0, sizeof(one));
        one.entries[0] = *entry;
        one.entryCount = 1;
        one.selectedIndex = 0;
        if (entry->valid &&
            M12_SaveBrowser_ExportSelectedAsDM1PC34(&one, exportDir,
                                                    NULL, 0) == 0) {
            ++receipt.exportedCount;
            m12_dm1_pc34_corpus_receipt_mix(&receipt,
                                            entry->dm1PC34RoundtripBytes);
            m12_dm1_pc34_corpus_receipt_mix(&receipt,
                                            entry->dm1PC34RoundtripGameTime);
        } else {
            ++receipt.skippedCount;
        }
    }
    receipt.valid = receipt.exportedCount > 0;
    m12_dm1_pc34_corpus_receipt_mix(&receipt,
                                    (uint32_t)receipt.exportedCount);
    m12_dm1_pc34_corpus_receipt_mix(&receipt,
                                    (uint32_t)receipt.skippedCount);
    *outReceipt = receipt;
    return receipt.valid ? 0 : -1;
}

int M12_SaveBrowser_ImportFile(const char* dataDir,
                               const char* importPath,
                               char* outPath,
                               int outPathSize) {
    const char* base;
    char dst[512];
    if (outPath && outPathSize > 0) outPath[0] = '\0';
    if (!dataDir || !*dataDir || !importPath || !file_exists(importPath)) {
        return -1;
    }
    base = path_basename(importPath);
    if (!is_save_file(base)) {
        return -1;
    }
    if (is_csb_original_save_basename(base) &&
        !validate_csb_original_save_import_path(importPath)) {
        return -1;
    }
    if (dm2_sksave_slot_from_basename(base, NULL, NULL) &&
        !validate_dm2_sksave_import_path(importPath)) {
        return -1;
    }
    if (nexus_save_slot_from_basename(base, NULL) &&
        !validate_nexus_fnxs_import_path(importPath)) {
        return -1;
    }
#if !defined(FIRESTAFF_THERON_PRODUCTION)
    if (theron_tqsv_slot_from_basename(base, NULL) &&
        !validate_theron_tqsv_import_path(importPath)) {
        return -1;
    }
    if (theron_srm_slot_from_basename(base, NULL) &&
        !validate_theron_srm_import_path(importPath)) {
        return -1;
    }
#endif
    snprintf(dst, sizeof(dst), "%s/%s", dataDir, base);
    if (file_exists(dst)) {
        return -1;
    }
    if (copy_file_bytes(importPath, dst) != 0) {
        return -1;
    }
    if (outPath && outPathSize > 0) {
        snprintf(outPath, (size_t)outPathSize, "%s", dst);
    }
    return 0;
}

int M12_SaveBrowser_ImportDM1PC34Corpus(
    const char* dataDir,
    const char* importDir,
    int* outImportedCount,
    int* outSkippedCount) {
    M12_SaveBrowserDM1PC34CorpusReceipt receipt;

    if (outImportedCount) *outImportedCount = 0;
    if (outSkippedCount) *outSkippedCount = 0;
    if (M12_SaveBrowser_ImportDM1PC34CorpusReceipt(dataDir, importDir,
                                                   &receipt) != 0) {
        if (outSkippedCount) *outSkippedCount = receipt.skippedCount;
        return -1;
    }
    if (outImportedCount) *outImportedCount = receipt.importedCount;
    if (outSkippedCount) *outSkippedCount = receipt.skippedCount;
    return 0;
}

int M12_SaveBrowser_ImportDM1PC34CorpusReceipt(
    const char* dataDir,
    const char* importDir,
    M12_SaveBrowserDM1PC34CorpusReceipt* outReceipt) {
    M12_SaveBrowserDM1PC34CorpusReceipt receipt;
    DM1OriginalSavePC34CorpusRoundtripReport report;
    char saveRoot[512];
    int i;
    int n;

    if (!outReceipt) {
        return -1;
    }
    m12_dm1_pc34_corpus_receipt_init(&receipt, 2);
    if (!dataDir || !*dataDir || !importDir || !*importDir) {
        *outReceipt = receipt;
        return -1;
    }
    memset(&report, 0, sizeof(report));
    if (dm1_v1_original_save_pc34_roundtrip_corpus_root(importDir,
                                                        &report) !=
        DM1_ORIGINAL_SAVE_PC34_HANDOFF_OK ||
        !report.scan_succeeded) {
        receipt.skippedCount = report.rejected_count + report.truncated_count;
        *outReceipt = receipt;
        return -1;
    }
    receipt.sourceEntryCount = report.scanned_file_count;
    receipt.dm1CandidateCount = report.pc34_candidate_count;
    receipt.f7057ReadyCount = report.roundtrip_attempted_count;
    receipt.skippedCount =
        report.rejected_count + report.truncated_count +
        report.nonoriginal_envelope_rejected_count +
        report.firestaff_manifest_rejected_count +
        report.roundtrip_failed_count;
    m12_dm1_pc34_corpus_receipt_mix(&receipt, report.provenance_fingerprint);

    n = snprintf(saveRoot, sizeof(saveRoot), "%s/saves", dataDir);
    if (n <= 0 || n >= (int)sizeof(saveRoot) ||
        make_dir_if_missing(saveRoot) != 0) {
        *outReceipt = receipt;
        return -1;
    }
    n = snprintf(saveRoot, sizeof(saveRoot), "%s/saves/dm1", dataDir);
    if (n <= 0 || n >= (int)sizeof(saveRoot) ||
        make_dir_if_missing(saveRoot) != 0) {
        *outReceipt = receipt;
        return -1;
    }

    for (i = 0; i < report.receipt_count; ++i) {
        const DM1OriginalSavePC34CorpusReceipt* source = &report.receipts[i];
        const char* base;
        char dst[512];
        if (source->source_handoff_result !=
                DM1_ORIGINAL_SAVE_PC34_HANDOFF_OK ||
            source->source_importer_result !=
                DM1_ORIGINAL_SAVE_PC34_HANDOFF_OK ||
            source->source_part_checksum_ok_count != 5) {
            continue;
        }
        base = path_basename(source->path);
        n = snprintf(dst, sizeof(dst), "%s/%s", saveRoot, base);
        if (n <= 0 || n >= (int)sizeof(dst) || file_exists(dst) ||
            copy_file_bytes(source->path, dst) != 0) {
            ++receipt.skippedCount;
            continue;
        }
        ++receipt.importedCount;
        m12_dm1_pc34_corpus_receipt_mix(
            &receipt, (uint32_t)source->source_byte_count);
        m12_dm1_pc34_corpus_receipt_mix(
            &receipt, source->source_f7057_envelope_end_offset);
    }

    receipt.valid = receipt.importedCount > 0;
    m12_dm1_pc34_corpus_receipt_mix(&receipt,
                                    (uint32_t)receipt.importedCount);
    m12_dm1_pc34_corpus_receipt_mix(&receipt,
                                    (uint32_t)receipt.skippedCount);
    *outReceipt = receipt;
    return receipt.valid ? 0 : -1;
}

const M12_SaveBrowserEntry* M12_SaveBrowser_GetSelected(
    const M12_SaveBrowserState* state) {
    if (!state || state->entryCount == 0) return NULL;
    if (state->selectedIndex < 0 ||
        state->selectedIndex >= state->entryCount) return NULL;
    return &state->entries[state->selectedIndex];
}

void M12_SaveBrowser_Draw(const M12_SaveBrowserState* state,
                          unsigned char* fb, int fbWidth, int fbHeight) {
    int i, visible, yPos;
    const M12_SaveBrowserEntry* e;
    char timeBuf[32];
    struct tm* tm;

    (void)fb;
    (void)fbWidth;
    (void)fbHeight;

    if (!state) return;

    /* This is a text-mode rendering stub. The modern renderer
     * (menu_startup_render_modern_m12.c) will implement the actual
     * visual layout. For now, we just validate the data is accessible. */

    visible = 8; /* max visible rows */
    yPos = 0;

    for (i = state->scrollOffset;
         i < state->entryCount && yPos < visible; i++, yPos++) {
        e = &state->entries[i];
        tm = localtime(&e->fileModTime);
        if (tm) {
            strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%d %H:%M", tm);
        } else {
            snprintf(timeBuf, sizeof(timeBuf), "unknown");
        }

        /* In a real renderer, we'd draw:
         *   [>] label    date    size
         * with highlight on selectedIndex.
         * For now this function exists to satisfy the API contract. */
        (void)e;
        (void)timeBuf;
    }
}
