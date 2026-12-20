/* Nexus V1 Phase 6 — Save/Load and Champion/World Persistence
 * ===========================================================
 *
 * Implements:
 *   - Binary serialization of champion pool and world state
 *   - Slot-based save manager (8 slots)
 *   - Format probing with explicit diagnostics for unknown/unsupported variants
 *   - CRC-32 integrity checking
 *   - Platform-specific save directory
 *   - Atomic write (temp file + rename)
 *
 * Format: Firestaff native (NEXUS_SAVE_MAGIC = 'FNXS'), little-endian.
 *
 * Source-lock reference:
 *   ReDMCSB LOADSAVE.C: F0433/F0434 (DM1 save/load structure)
 *   ReDMCSB SAVEHEAD.C: F0429/F0430 (header checksums)
 *   DM Nexus (Saturn): 8 KB memory card blocks (proprietary, undocumented)
 *
 * Note: The original Saturn save format is not reverse-engineered.  The
 * Firestaff native format serializes the same state that would have been
 * stored on the Saturn memory cartridge.  No original save files can be
 * imported — only Firestaff-generated saves can be loaded.
 *
 * Unknown variant handling:
 *   nexus_v1_save_probe() reads the header and returns a reason string for
 *   any file that fails magic/version/CRC validation.  The probe is non-
 *   destructive — it only reads the first 48 bytes.
 */

#include "nexus_v1_save.h"
#include "nexus_v1_engine.h"
#include "nexus_v1_champions.h"
#include "nexus_v1_world.h"
#include "nexus_v1_game.h"
#include "nexus_v1_mechanics.h"
#include "nexus_v1_light_runtime.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <sys/stat.h>
#include <time.h>

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#define NEXUS_MKDIR(path) _mkdir(path)
#else
#define NEXUS_MKDIR(path) mkdir((path), 0755)
#endif

/* Keep the previous save intact if replacing it fails. */
static int replace_save_file(const char *temporary, const char *path)
{
#ifdef _WIN32
    return MoveFileExA(temporary, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return rename(temporary, path) == 0;
#endif
}

/* ── CRC-32 (zlib variant, used by many save formats including ReDMCSB) ── */

static uint32_t crc32_table[256];

static void crc32_init(void) {
    static int done = 0;
    if (done) return;
    done = 1;
    uint32_t poly = 0xEDB88320U;
    int i, j;
    for (i = 0; i < 256; i++) {
        uint32_t c = (uint32_t)i;
        for (j = 0; j < 8; j++)
            c = (c >> 1) ^ ((c & 1) ? poly : 0);
        crc32_table[i] = c;
    }
}

static uint32_t crc32_update(uint32_t crc, const uint8_t *data, size_t len) {
    size_t i;
    for (i = 0; i < len; i++)
        crc = crc32_table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
    return crc;
}

static uint32_t crc32_final(uint32_t crc) {
    return crc ^ 0xFFFFFFFFU;
}

/* ── Platform-specific paths ─────────────────────────────────────────── */

#ifndef _WIN32
#include <dirent.h>
#endif

static int make_dirs(const char *path) {
    char tmp[512];
    size_t i = 0;
    size_t len = strlen(path);
    if (len >= sizeof(tmp)) len = sizeof(tmp) - 1;
    memcpy(tmp, path, len);
    tmp[len] = '\0';

    for (i = 0; i < len; i++) {
        if (tmp[i] == '/' || tmp[i] == '\\') {
            tmp[i] = '\0';
            (void)NEXUS_MKDIR(tmp);
            tmp[i] = '/';
        }
    }
    (void)NEXUS_MKDIR(tmp);
    return 0;
}

static void slot_path(const char *save_dir, uint8_t slot, char *buf, size_t bufsz) {
    snprintf(buf, bufsz, "%s/nexus_save_%02u.dat", save_dir, slot);
}

/* ── Header helpers ──────────────────────────────────────────────────── */

static void header_make(Nexus_V1_SaveHeader *hdr,
                        int32_t level, int32_t px, int32_t py, int32_t pd,
                        uint32_t game_time, uint64_t state_hash,
                        const char *desc) {
    memset(hdr, 0, sizeof(*hdr));
    hdr->magic      = NEXUS_SAVE_MAGIC;
    hdr->version    = NEXUS_SAVE_VERSION;
    hdr->header_size = (uint16_t)sizeof(*hdr);
    hdr->current_level = level;
    hdr->party_x    = px;
    hdr->party_y    = py;
    hdr->party_dir  = pd;
    hdr->game_time  = game_time;
    hdr->state_hash = (uint32_t)state_hash; /* low 32 bits */
    if (desc) {
        size_t dlen = strlen(desc);
        if (dlen >= sizeof(hdr->description)) dlen = sizeof(hdr->description) - 1;
        memcpy(hdr->description, desc, dlen);
        hdr->description[dlen] = '\0';
    }
}

/* ── Error string mapping ────────────────────────────────────────────── */

static const char *g_err_strings[] = {
    [0 - NEXUS_SAVE_ERR_NULL]           = "null argument",
    [0 - NEXUS_SAVE_ERR_OPEN]           = "cannot open file",
    [0 - NEXUS_SAVE_ERR_MAGIC]          = "not a Nexus save file (bad magic)",
    [0 - NEXUS_SAVE_ERR_VERSION]         = "unsupported save version",
    [0 - NEXUS_SAVE_ERR_CRC]            = "data integrity check failed (CRC mismatch)",
    [0 - NEXUS_SAVE_ERR_READ]           = "read error",
    [0 - NEXUS_SAVE_ERR_WRITE]          = "write error",
    [0 - NEXUS_SAVE_ERR_DATA_DIR]       = "data directory unavailable",
    [0 - NEXUS_SAVE_ERR_SLOT_RANGE]     = "slot index out of range (must be 0-7)",
    [0 - NEXUS_SAVE_ERR_UNKNOWN_VARIANT]= "unknown save variant",
};

const char *nexus_v1_save_strerror(Nexus_SaveResult r) {
    int idx = 0 - (int)r;
    if (idx < 0 || idx >= (int)(sizeof(g_err_strings)/sizeof(g_err_strings[0])))
        return "unknown error";
    if (!g_err_strings[idx]) return "unknown error";
    return g_err_strings[idx];
}

/* ── Format probing — explicit diagnostics for unknown variants ─────── */

const char *nexus_v1_save_probe(const char *path,
                                 Nexus_V1_SaveHeader *out_header,
                                 size_t *out_file_size) {
    static char s_diagnostic[256];
    s_diagnostic[0] = '\0';

    if (!path) {
        snprintf(s_diagnostic, sizeof(s_diagnostic), "null path");
        goto fail;
    }

    FILE *f = fopen(path, "rb");
    if (!f) {
        snprintf(s_diagnostic, sizeof(s_diagnostic),
                 "file not found or cannot be opened");
        goto fail;
    }

    /* Get file size */
    fseek(f, 0, SEEK_END);
    long fsize = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (fsize < 0) {
        snprintf(s_diagnostic, sizeof(s_diagnostic), "cannot determine file size");
        fclose(f);
        goto fail;
    }
    if ((size_t)fsize < sizeof(Nexus_V1_SaveHeader)) {
        snprintf(s_diagnostic, sizeof(s_diagnostic),
                 "file too small (%ld bytes, expected at least %zu)",
                 fsize, sizeof(Nexus_V1_SaveHeader));
        fclose(f);
        goto fail;
    }

    /* Read header */
    Nexus_V1_SaveHeader hdr;
    if (fread(&hdr, sizeof(hdr), 1, f) != 1) {
        snprintf(s_diagnostic, sizeof(s_diagnostic), "cannot read header");
        fclose(f);
        goto fail;
    }

    /* Check magic */
    if (hdr.magic != NEXUS_SAVE_MAGIC) {
        /* Could be a foreign format */
        uint32_t m = hdr.magic;
        snprintf(s_diagnostic, sizeof(s_diagnostic),
                 "unknown magic: 0x%08X (expected 0x%08X for Firestaff Nexus)",
                 m, (uint32_t)NEXUS_SAVE_MAGIC);
        fclose(f);
        goto fail;
    }

    /* Check version */
    if (hdr.version != NEXUS_SAVE_VERSION) {
        snprintf(s_diagnostic, sizeof(s_diagnostic),
                 "unsupported version %u (supported: %u)",
                 (unsigned)hdr.version, (unsigned)NEXUS_SAVE_VERSION);
        fclose(f);
        goto fail;
    }

    /* A valid magic/version is not enough to admit a save.  Validate the
     * section arithmetic and the declared payload extent before exposing the
     * header to slot scanners or loaders.  Trailing bytes are allowed for
     * opt-in extensions such as NGLT, but the canonical champion/world
     * payload must be complete and internally consistent. */
    {
        uint64_t section_size = (uint64_t)hdr.champion_data_size +
                                (uint64_t)hdr.world_data_size;
        uint64_t minimum_file_size = (uint64_t)sizeof(Nexus_V1_SaveHeader) +
                                     section_size;
        if (hdr.header_size != (uint16_t)sizeof(Nexus_V1_SaveHeader)) {
            snprintf(s_diagnostic, sizeof(s_diagnostic),
                     "unsupported header size %u (expected %zu)",
                     (unsigned)hdr.header_size,
                     sizeof(Nexus_V1_SaveHeader));
            fclose(f);
            goto fail;
        }
        if ((uint64_t)hdr.data_size != section_size) {
            snprintf(s_diagnostic, sizeof(s_diagnostic),
                     "inconsistent section sizes (data=%u, sections=%llu)",
                     (unsigned)hdr.data_size,
                     (unsigned long long)section_size);
            fclose(f);
            goto fail;
        }
        if (fsize < 0 || (uint64_t)fsize < minimum_file_size) {
            snprintf(s_diagnostic, sizeof(s_diagnostic),
                     "truncated save payload (file=%ld, expected at least %llu)",
                     fsize, (unsigned long long)minimum_file_size);
            fclose(f);
            goto fail;
        }
    }

    /* Header looks valid — copy out if requested */
    if (out_header) *out_header = hdr;
    if (out_file_size) *out_file_size = (size_t)fsize;

    fclose(f);
    return "";  /* empty string = valid */

fail:
    if (out_header) memset(out_header, 0, sizeof(*out_header));
    if (out_file_size) *out_file_size = 0;
    return s_diagnostic;
}

/* ── Internal save/load helpers ─────────────────────────────────────── */

static Nexus_SaveResult do_save(const char *path,
                                 int32_t current_level,
                                 int32_t party_x, int32_t party_y, int32_t party_dir,
                                 uint32_t game_time, uint64_t state_hash,
                                 const void *champion_data, size_t champion_data_size,
                                 const void *world_data, size_t world_data_size) {
    if (!path) return NEXUS_SAVE_ERR_NULL;
    if (!champion_data && champion_data_size > 0) return NEXUS_SAVE_ERR_NULL;
    if (!world_data && world_data_size > 0) return NEXUS_SAVE_ERR_NULL;

    crc32_init();

    /* Write to temp file then rename for atomicity */
    char tmp_path[512];
    if (snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path) < 0 ||
        strlen(path) > sizeof(tmp_path) - sizeof(".tmp")) return NEXUS_SAVE_ERR_OPEN;

    FILE *f = fopen(tmp_path, "wb");
    if (!f) {
        /* Try creating the directory */
        char dir[512];
        strncpy(dir, path, sizeof(dir)-1);
        dir[sizeof(dir)-1] = '\0';
        { char *p = strrchr(dir, '/'); if (p) *p = '\0'; }
        make_dirs(dir);
        f = fopen(tmp_path, "wb");
        if (!f) return NEXUS_SAVE_ERR_OPEN;
    }

    /* Build and write header */
    Nexus_V1_SaveHeader hdr;
    header_make(&hdr, current_level, party_x, party_y, party_dir,
               game_time, state_hash, "Nexus V1 save");

    /* Calculate CRC over both data sections */
    uint32_t crc = crc32_update(0, (const uint8_t *)champion_data, champion_data_size);
    crc = crc32_update(crc, (const uint8_t *)world_data, world_data_size);
    hdr.crc32 = crc32_final(crc);
    hdr.data_size = (uint32_t)(champion_data_size + world_data_size);
    hdr.champion_data_size = (uint32_t)champion_data_size;
    hdr.world_data_size = (uint32_t)world_data_size;

    if (fwrite(&hdr, sizeof(hdr), 1, f) != 1) goto write_failed;

    /* Write champion data */
    if (champion_data_size > 0) {
        if (fwrite(champion_data, 1, champion_data_size, f) != champion_data_size) {
            goto write_failed;
        }
    }

    /* Write world data */
    if (world_data_size > 0) {
        if (fwrite(world_data, 1, world_data_size, f) != world_data_size) {
            goto write_failed;
        }
    }

    if (fclose(f) != 0 || !replace_save_file(tmp_path, path)) {
        remove(tmp_path);
        return NEXUS_SAVE_ERR_WRITE;
    }

    return NEXUS_SAVE_OK;

write_failed:
    fclose(f);
    remove(tmp_path);
    return NEXUS_SAVE_ERR_WRITE;
}

static Nexus_SaveResult do_load(const char *path,
                                 Nexus_V1_SaveHeader *out_header,
                                 void *champion_data, size_t champion_buf_size,
                                 size_t *out_champion_data_size,
                                 void *world_data, size_t world_buf_size,
                                 size_t *out_world_data_size,
                                 char *out_diagnostic, size_t diag_size) {
    if (!path) return NEXUS_SAVE_ERR_NULL;
    if (!out_header) return NEXUS_SAVE_ERR_NULL;

    if (out_diagnostic && diag_size > 0) out_diagnostic[0] = '\0';
    crc32_init();

    /* Probe first for diagnostic */
    const char *probe_reason = nexus_v1_save_probe(path, NULL, NULL);
    if (probe_reason && probe_reason[0] != '\0') {
        if (out_diagnostic && diag_size > 0) {
            size_t p_len = strlen(probe_reason);
            if (p_len >= diag_size) p_len = diag_size - 1;
            memcpy(out_diagnostic, probe_reason, p_len);
            out_diagnostic[p_len] = '\0';
        }
        if (strstr(probe_reason, "unknown magic"))
            return NEXUS_SAVE_ERR_UNKNOWN_VARIANT;
        return NEXUS_SAVE_ERR_MAGIC;
    }

    FILE *f = fopen(path, "rb");
    if (!f) return NEXUS_SAVE_ERR_OPEN;

    /* Read header */
    Nexus_V1_SaveHeader hdr;
    if (fread(&hdr, sizeof(hdr), 1, f) != 1) { fclose(f); return NEXUS_SAVE_ERR_READ; }

    /* Verify magic and version */
    if (hdr.magic != NEXUS_SAVE_MAGIC) {
        fclose(f);
        if (out_diagnostic) snprintf(out_diagnostic, diag_size, "bad magic");
        return NEXUS_SAVE_ERR_MAGIC;
    }
    if (hdr.version != NEXUS_SAVE_VERSION) {
        fclose(f);
        if (out_diagnostic) snprintf(out_diagnostic, diag_size,
                                      "unsupported version %u", (unsigned)hdr.version);
        return NEXUS_SAVE_ERR_VERSION;
    }

    /* Seek to end after the probe's structural validation, then back to the
     * data start. */
    fseek(f, 0, SEEK_END);
    long fsize = ftell(f);
    if (fsize < 0) {
        fclose(f);
        if (out_diagnostic && diag_size > 0)
            snprintf(out_diagnostic, diag_size, "cannot determine save size");
        return NEXUS_SAVE_ERR_READ;
    }
    fseek(f, sizeof(hdr), SEEK_SET);

    /* Use sizes from the v2+ header to split champion/world data.
     * For v1 saves (no individual sizes), fall back to assuming equal split
     * of the combined data_size — this is approximate but better than using
     * the caller's arbitrary buffer sizes. */
    size_t champ_size = (hdr.version >= 2) ? hdr.champion_data_size : (hdr.data_size / 2);
    size_t world_size = (hdr.version >= 2) ? hdr.world_data_size : (hdr.data_size - champ_size);

    /* Partial section reads are unsafe: they can leave a caller's state
     * half-populated and, for legacy CRC-less files, appear successful.
     * Require the caller to provide complete destinations instead. */
    if ((champ_size > 0 && (!champion_data || champion_buf_size < champ_size)) ||
        (world_size > 0 && (!world_data || world_buf_size < world_size))) {
        fclose(f);
        if (out_diagnostic && diag_size > 0)
            snprintf(out_diagnostic, diag_size,
                     "destination buffers too small for save sections");
        return NEXUS_SAVE_ERR_READ;
    }

    size_t read_champ = champ_size;
    size_t read_world = world_size;

    if (champion_data && read_champ > 0) {
        if (fread(champion_data, 1, read_champ, f) != read_champ) {
            fclose(f); return NEXUS_SAVE_ERR_READ;
        }
    }
    if (read_champ < champ_size) {
        fseek(f, (long)(champ_size - read_champ), SEEK_CUR);
    }
    if (world_data && read_world > 0) {
        if (fread(world_data, 1, read_world, f) != read_world) {
            fclose(f); return NEXUS_SAVE_ERR_READ;
        }
    }

    if (out_champion_data_size) *out_champion_data_size = read_champ;
    if (out_world_data_size) *out_world_data_size = read_world;

    /* Verify CRC */
    if (hdr.crc32 != 0) {
        uint32_t crc = crc32_update(0, (const uint8_t *)champion_data, read_champ);
        crc = crc32_update(crc, (const uint8_t *)world_data, read_world);
        crc = crc32_final(crc);
        if (crc != hdr.crc32) {
            fclose(f);
            if (out_diagnostic) snprintf(out_diagnostic, diag_size, "CRC mismatch");
            return NEXUS_SAVE_ERR_CRC;
        }
    }

    fclose(f);
    *out_header = hdr;
    return NEXUS_SAVE_OK;
}

/* ── Maximum serialized sizes ─────────────────────────────────────────── */

/* Conservative upper bound for the champion-pool data section.
 * The CHPN v2 record includes the PLRD source references. Header (24),
 * 24 records and four party slots fit within 8 KiB
 * so probe-then-load paths don't have to know the exact value. */
size_t nexus_v1_save_max_champion_pool_size(void) {
    return 8192;
}

/* Conservative upper bound for the world data section.
 * Source-lock: derived from NEXUS_MAX_OBJECTS (256) * 26 +
 * NEXUS_MAX_EVENTS (128) * 32 + NEXUS_MAX_TIMERS (32) * 24 +
 * header(32) + footer(32) + 2 * 4-byte count prefixes = 11592 bytes;
 * rounded up to 16 KiB for headroom. */
size_t nexus_v1_save_max_world_size(void) {
    return 16384;
}

/* ── Default save directory ─────────────────────────────────────────── */

void nexus_v1_save_default_dir(char *buf, size_t bufsz) {
    const char *home = getenv("HOME");
    const char *appdata = getenv("APPDATA");
    const char *base = appdata ? appdata : (home ? home : ".");
    const char *sub =
#if defined(_WIN32) || defined(_WIN64)
        "Firestaff\\nexus\\saves\\";
#else
        "Library/Application Support/Firestaff/nexus/saves/";
#endif
    snprintf(buf, bufsz, "%s/%s", base, sub);
}

/* ── Save manager ────────────────────────────────────────────────────── */

void nexus_v1_save_init(Nexus_V1_SaveManager *mgr, const char *save_dir) {
    if (!mgr) return;
    memset(mgr, 0, sizeof(*mgr));
    if (save_dir && save_dir[0]) {
        size_t len = strlen(save_dir);
        if (len >= sizeof(mgr->save_dir)) len = sizeof(mgr->save_dir) - 1;
        memcpy(mgr->save_dir, save_dir, len);
        mgr->save_dir[len] = '\0';
    } else {
        nexus_v1_save_default_dir(mgr->save_dir, sizeof(mgr->save_dir));
    }
    make_dirs(mgr->save_dir);
    mgr->initialized = 1;
    mgr->slot_count = NEXUS_SAVE_MAX_SLOTS;
}

/* Slot browsing must not advertise a structurally valid but damaged save.
 * The FNXS checksum covers the two canonical sections, excluding extensions. */
static int slot_payload_valid(const char *path, const Nexus_V1_SaveHeader *header)
{
    unsigned char buffer[4096];
    size_t remaining = header->data_size;
    uint32_t crc = 0;
    FILE *file;
    if (!header->crc32) return 1;
    file = fopen(path, "rb");
    if (!file) return 0;
    if (fseek(file, (long)sizeof(*header), SEEK_SET) != 0) {
        fclose(file);
        return 0;
    }
    crc32_init();
    while (remaining) {
        size_t count = remaining < sizeof(buffer) ? remaining : sizeof(buffer);
        if (fread(buffer, 1, count, file) != count) {
            fclose(file);
            return 0;
        }
        crc = crc32_update(crc, buffer, count);
        remaining -= count;
    }
    fclose(file);
    return crc32_final(crc) == header->crc32;
}

int nexus_v1_save_scan(Nexus_V1_SaveManager *mgr) {
    int i;
    if (!mgr || !mgr->initialized) return -1;

    for (i = 0; i < NEXUS_SAVE_MAX_SLOTS; i++) {
        char path[512];
        Nexus_V1_SaveHeader hdr;
        slot_path(mgr->save_dir, (uint8_t)i, path, sizeof(path));

        if (nexus_v1_save_probe(path, &hdr, NULL)[0] != '\0' ||
            !slot_payload_valid(path, &hdr)) {
            mgr->slots[i].occupied = 0;
            memset(&mgr->slots[i].header, 0, sizeof(mgr->slots[i].header));
            mgr->slots[i].label[0] = '\0';
            mgr->slots[i].timestamp = 0;
            continue;
        }

        mgr->slots[i].occupied = 1;
        mgr->slots[i].header = hdr;
        mgr->slots[i].slot_index = (uint8_t)i;

        struct stat st;
        if (stat(path, &st) == 0)
            mgr->slots[i].timestamp = (uint32_t)st.st_mtime;
        else
            mgr->slots[i].timestamp = 0;

        snprintf(mgr->slots[i].label, sizeof(mgr->slots[i].label),
                 "Level %d (%d,%d) — %.32s",
                 (int)hdr.current_level,
                 (int)hdr.party_x,
                 (int)hdr.party_y,
                 hdr.description[0] ? hdr.description : "Nexus V1 save");
    }
    return 0;
}

const Nexus_V1_SaveSlot *nexus_v1_save_get_slot(const Nexus_V1_SaveManager *mgr,
                                                 uint8_t slot) {
    if (!mgr || slot >= NEXUS_SAVE_MAX_SLOTS) return NULL;
    if (!mgr->slots[slot].occupied) return NULL;
    return &mgr->slots[slot];
}

/* ── Public save/load API ────────────────────────────────────────────── */

Nexus_SaveResult nexus_v1_save(Nexus_V1_SaveManager *mgr,
                                uint8_t slot,
                                int32_t current_level,
                                int32_t party_x, int32_t party_y, int32_t party_dir,
                                uint32_t game_time,
                                uint64_t state_hash,
                                const void *champion_data,
                                size_t champion_data_size,
                                const void *world_data,
                                size_t world_data_size) {
    if (!mgr || !mgr->initialized) return NEXUS_SAVE_ERR_DATA_DIR;
    if (slot >= NEXUS_SAVE_MAX_SLOTS) return NEXUS_SAVE_ERR_SLOT_RANGE;

    char path[512];
    slot_path(mgr->save_dir, slot, path, sizeof(path));

    Nexus_SaveResult r = do_save(path, current_level, party_x, party_y, party_dir,
                                  game_time, state_hash,
                                  champion_data, champion_data_size,
                                  world_data, world_data_size);
    if (r == NEXUS_SAVE_OK) {
        /* Update slot cache */
        mgr->slots[slot].occupied = 1;
        header_make(&mgr->slots[slot].header, current_level, party_x, party_y, party_dir,
                    game_time, state_hash, "Nexus V1 save");
        mgr->slots[slot].slot_index = slot;
        mgr->slots[slot].timestamp = (uint32_t)time(NULL);
        snprintf(mgr->slots[slot].label, sizeof(mgr->slots[slot].label),
                 "Level %d (%d,%d)", (int)current_level, (int)party_x, (int)party_y);
    }
    return r;
}

Nexus_SaveResult nexus_v1_load(Nexus_V1_SaveManager *mgr,
                                uint8_t slot,
                                Nexus_V1_SaveHeader *out_header,
                                void *champion_data, size_t champion_buf_size,
                                size_t *out_champion_data_size,
                                void *world_data, size_t world_buf_size,
                                size_t *out_world_data_size,
                                char *out_diagnostic, size_t diag_size) {
    if (!mgr || !mgr->initialized) return NEXUS_SAVE_ERR_DATA_DIR;
    if (slot >= NEXUS_SAVE_MAX_SLOTS) return NEXUS_SAVE_ERR_SLOT_RANGE;

    char path[512];
    slot_path(mgr->save_dir, slot, path, sizeof(path));
    return do_load(path, out_header,
                   champion_data, champion_buf_size, out_champion_data_size,
                   world_data, world_buf_size, out_world_data_size,
                   out_diagnostic, diag_size);
}

Nexus_SaveResult nexus_v1_save_delete(Nexus_V1_SaveManager *mgr, uint8_t slot) {
    if (!mgr || !mgr->initialized) return NEXUS_SAVE_ERR_DATA_DIR;
    if (slot >= NEXUS_SAVE_MAX_SLOTS) return NEXUS_SAVE_ERR_SLOT_RANGE;

    char path[512];
    slot_path(mgr->save_dir, slot, path, sizeof(path));

    if (remove(path) == 0) {
        mgr->slots[slot].occupied = 0;
        memset(&mgr->slots[slot].header, 0, sizeof(mgr->slots[slot].header));
        mgr->slots[slot].label[0] = '\0';
        mgr->slots[slot].timestamp = 0;
        return NEXUS_SAVE_OK;
    }
    return NEXUS_SAVE_ERR_OPEN;
}

/* ── Slot-free convenience API ───────────────────────────────────────── */

Nexus_SaveResult nexus_v1_save_to_path(const char *path,
                                        int32_t current_level,
                                        int32_t party_x, int32_t party_y, int32_t party_dir,
                                        uint32_t game_time,
                                        uint64_t state_hash,
                                        const void *champion_data,
                                        size_t champion_data_size,
                                        const void *world_data,
                                        size_t world_data_size) {
    return do_save(path, current_level, party_x, party_y, party_dir,
                   game_time, state_hash,
                   champion_data, champion_data_size,
                   world_data, world_data_size);
}

Nexus_SaveResult nexus_v1_load_from_path(const char *path,
                                          Nexus_V1_SaveHeader *out_header,
                                          void *champion_data,
                                          size_t champion_buf_size,
                                          size_t *out_champion_data_size,
                                          void *world_data,
                                          size_t world_buf_size,
                                          size_t *out_world_data_size,
                                          char *out_diagnostic,
                                          size_t diag_size) {
    return do_load(path, out_header,
                   champion_data, champion_buf_size, out_champion_data_size,
                   world_data, world_buf_size, out_world_data_size,
                   out_diagnostic, diag_size);
}

/* ── High-level save/load (automatic serialization) ─────────────────── */

/* Preserve the live session if either section is malformed. The world
 * includes loaded level data that the save does not serialize. */
static int decode_full_state(void *champion_pool, void *world,
                             const uint8_t *champ_buf, size_t champ_size,
                             const uint8_t *world_buf, size_t world_size)
{
    Nexus_V1_ChampionPool *pool = malloc(sizeof(*pool));
    Nexus_V1_World *decoded = malloc(sizeof(*decoded));
    int ok = 0;
    if (!pool || !decoded) goto done;
    memcpy(pool, champion_pool, sizeof(*pool));
    memcpy(decoded, world, sizeof(*decoded));
    if (nexus_v1_champion_pool_deserialize(pool, champ_buf, champ_size) != 0 ||
        nexus_v1_world_deserialize(decoded, world_buf, world_size) != 0)
        goto done;
    memcpy(champion_pool, pool, sizeof(*pool));
    memcpy(world, decoded, sizeof(*decoded));
    ok = 1;
done:
    free(pool);
    free(decoded);
    return ok;
}

Nexus_SaveResult nexus_v1_save_full(Nexus_V1_SaveManager *mgr, uint8_t slot,
                                     int32_t current_level,
                                     int32_t party_x, int32_t party_y, int32_t party_dir,
                                     uint32_t game_time,
                                     uint64_t state_hash,
                                     const void *champion_pool,
                                     const void *world) {
    if (!champion_pool || !world) return NEXUS_SAVE_ERR_NULL;

    /* Serialize champion pool */
    size_t champ_size = nexus_v1_champion_pool_serialize_size((const Nexus_V1_ChampionPool *)champion_pool);
    uint8_t *champ_buf = (uint8_t *)malloc(champ_size);
    if (!champ_buf) return NEXUS_SAVE_ERR_WRITE;
    if (!champ_size || nexus_v1_champion_pool_serialize(
            (const Nexus_V1_ChampionPool *)champion_pool, champ_buf, champ_size) != champ_size) {
        free(champ_buf);
        return NEXUS_SAVE_ERR_WRITE;
    }

    /* Serialize world */
    size_t world_size = nexus_v1_world_serialize_size((const Nexus_V1_World *)world);
    uint8_t *world_buf = (uint8_t *)malloc(world_size);
    if (!world_buf) { free(champ_buf); return NEXUS_SAVE_ERR_WRITE; }
    if (!world_size || nexus_v1_world_serialize(
            (const Nexus_V1_World *)world, world_buf, world_size) != world_size) {
        free(champ_buf);
        free(world_buf);
        return NEXUS_SAVE_ERR_WRITE;
    }

    Nexus_SaveResult r = nexus_v1_save(mgr, slot, current_level,
                                        party_x, party_y, party_dir,
                                        game_time, state_hash,
                                        champ_buf, champ_size,
                                        world_buf, world_size);
    free(champ_buf);
    free(world_buf);
    return r;
}

Nexus_SaveResult nexus_v1_load_full(Nexus_V1_SaveManager *mgr, uint8_t slot,
                                      Nexus_V1_SaveHeader *out_header,
                                      void *champion_pool,
                                      void *world,
                                      char *out_diagnostic, size_t diag_size) {
    if (!champion_pool || !world) return NEXUS_SAVE_ERR_NULL;
    if (!mgr || !mgr->initialized) return NEXUS_SAVE_ERR_DATA_DIR;
    if (slot >= NEXUS_SAVE_MAX_SLOTS) return NEXUS_SAVE_ERR_SLOT_RANGE;

    /* The destination pool/world have NOT been loaded yet at this
     * point — they still reflect whatever the caller init'd them
     * with (typically the empty/initial state from
     * nexus_v1_champions_init / nexus_v1_world_init). Asking those
     * fresh structures for their serialize_size would underestimate
     * the saved buffer we actually need. Use the conservative max
     * sizes so any FNXS save in the slot directory fits. */
    size_t champ_size_max = nexus_v1_save_max_champion_pool_size();
    size_t world_size_max = nexus_v1_save_max_world_size();

    uint8_t *champ_buf = (uint8_t *)malloc(champ_size_max);
    if (!champ_buf) return NEXUS_SAVE_ERR_READ;
    uint8_t *world_buf = (uint8_t *)malloc(world_size_max);
    if (!world_buf) { free(champ_buf); return NEXUS_SAVE_ERR_READ; }

    size_t champ_read = 0, world_read = 0;
    Nexus_SaveResult r = nexus_v1_load(mgr, slot, out_header,
                                        champ_buf, champ_size_max, &champ_read,
                                        world_buf, world_size_max, &world_read,
                                        out_diagnostic, diag_size);
    if (r != NEXUS_SAVE_OK) {
        free(champ_buf);
        free(world_buf);
        return r;
    }

    if (!decode_full_state(champion_pool, world, champ_buf, champ_read,
                           world_buf, world_read)) {
        free(champ_buf);
        free(world_buf);
        return NEXUS_SAVE_ERR_READ;
    }

    free(champ_buf);
    free(world_buf);
    return NEXUS_SAVE_OK;
}

Nexus_SaveResult nexus_v1_save_movement_session_to_path(const char *path,
    const Nexus_V1_Engine *engine)
{
    Nexus_V1_World *snapshot;
    Nexus_SaveResult result;
    if (!path || !engine) return NEXUS_SAVE_ERR_NULL;
    if (engine->source == NEXUS_SRC_NONE || !engine->level_loaded ||
        !engine->game.saturn_live_pose_bound || engine->game.saturn_events.count ||
        nexus_v1_action_semantics_proven() || !engine->mechanics ||
        engine->mechanics->input_count || engine->mechanics->saturn_quarter_request ||
        engine->mechanics->pending_teleport ||
        engine->mechanics->pending_level_change >= 0 ||
        engine->mechanics->map_index != engine->game.current_level ||
        engine->mechanics->party_x != engine->game.party_x ||
        engine->mechanics->party_y != engine->game.party_y ||
        engine->mechanics->party_dir != engine->game.party_dir) return NEXUS_SAVE_ERR_WRITE;
    snapshot = calloc(1, sizeof(*snapshot));
    if (!snapshot) return NEXUS_SAVE_ERR_WRITE;
    nexus_v1_world_init(snapshot);
    nexus_v1_party_place(snapshot, engine->game.current_level, engine->game.party_x,
        engine->game.party_y, engine->game.party_dir);
    snapshot->world_tick = (uint32_t)engine->game.tick_count;
    if (!nexus_v1_world_bind_game_saturn_pose(snapshot, &engine->game)) {
        free(snapshot);
        return NEXUS_SAVE_ERR_WRITE;
    }
    snapshot->saturn_turn_speed = engine->mechanics->saturn_turn_speed;
    snapshot->saturn_dash = engine->mechanics->saturn_dash;
    snapshot->saturn_quarter_remaining = engine->mechanics->saturn_quarter_active
        ? engine->mechanics->saturn_quarter_remaining : 0;
    result = nexus_v1_save_full_to_path(path, engine->game.current_level,
        engine->game.party_x, engine->game.party_y, engine->game.party_dir,
        (uint32_t)engine->game.tick_count, nexus_v1_world_hash(snapshot),
        &engine->champions, snapshot);
    free(snapshot);
    return result;
}

Nexus_SaveResult nexus_v1_save_game_to_path(const char *path,
    const Nexus_V1_GameState *game, const void *champion_pool,
    const Nexus_V1_World *world, uint64_t state_hash)
{
    Nexus_V1_World *snapshot;
    Nexus_SaveResult result;
    if (!path || !game || !champion_pool || !world) return NEXUS_SAVE_ERR_NULL;
    snapshot = malloc(sizeof(*snapshot));
    if (!snapshot) return NEXUS_SAVE_ERR_WRITE;
    memcpy(snapshot, world, sizeof(*snapshot));
    if (!nexus_v1_world_bind_game_saturn_pose(snapshot, game)) {
        free(snapshot);
        return NEXUS_SAVE_ERR_WRITE;
    }
    result = nexus_v1_save_full_to_path(path, game->current_level, game->party_x,
        game->party_y, game->party_dir, (uint32_t)game->tick_count, state_hash,
        champion_pool, snapshot);
    free(snapshot);
    return result;
}

Nexus_SaveResult nexus_v1_save_full_to_path(const char *path,
                                             int32_t current_level,
                                             int32_t party_x, int32_t party_y, int32_t party_dir,
                                             uint32_t game_time,
                                             uint64_t state_hash,
                                             const void *champion_pool,
                                             const void *world) {
    if (!champion_pool || !world) return NEXUS_SAVE_ERR_NULL;

    size_t champ_size = nexus_v1_champion_pool_serialize_size((const Nexus_V1_ChampionPool *)champion_pool);
    uint8_t *champ_buf = (uint8_t *)malloc(champ_size);
    if (!champ_buf) return NEXUS_SAVE_ERR_WRITE;
    if (!champ_size || nexus_v1_champion_pool_serialize(
            (const Nexus_V1_ChampionPool *)champion_pool, champ_buf, champ_size) != champ_size) {
        free(champ_buf);
        return NEXUS_SAVE_ERR_WRITE;
    }

    size_t world_size = nexus_v1_world_serialize_size((const Nexus_V1_World *)world);
    uint8_t *world_buf = (uint8_t *)malloc(world_size);
    if (!world_buf) { free(champ_buf); return NEXUS_SAVE_ERR_WRITE; }
    if (!world_size || nexus_v1_world_serialize(
            (const Nexus_V1_World *)world, world_buf, world_size) != world_size) {
        free(champ_buf);
        free(world_buf);
        return NEXUS_SAVE_ERR_WRITE;
    }

    Nexus_SaveResult r = nexus_v1_save_to_path(path, current_level,
                                                party_x, party_y, party_dir,
                                                game_time, state_hash,
                                                champ_buf, champ_size,
                                                world_buf, world_size);
    free(champ_buf);
    free(world_buf);
    return r;
}

Nexus_SaveResult nexus_v1_load_full_from_path(const char *path,
                                                Nexus_V1_SaveHeader *out_header,
                                                void *champion_pool,
                                                void *world,
                                                char *out_diagnostic, size_t diag_size) {
    if (!champion_pool || !world) return NEXUS_SAVE_ERR_NULL;

    /* See nexus_v1_load_full() for the rationale: the destination
     * pool/world have not been loaded yet, so use the conservative
     * max-size helpers instead of the destinations' serialize_size. */
    size_t champ_size_max = nexus_v1_save_max_champion_pool_size();
    size_t world_size_max = nexus_v1_save_max_world_size();

    uint8_t *champ_buf = (uint8_t *)malloc(champ_size_max);
    if (!champ_buf) return NEXUS_SAVE_ERR_READ;
    uint8_t *world_buf = (uint8_t *)malloc(world_size_max);
    if (!world_buf) { free(champ_buf); return NEXUS_SAVE_ERR_READ; }

    size_t champ_read = 0, world_read = 0;
    Nexus_SaveResult r = nexus_v1_load_from_path(path, out_header,
                                                  champ_buf, champ_size_max, &champ_read,
                                                  world_buf, world_size_max, &world_read,
                                                  out_diagnostic, diag_size);
    if (r != NEXUS_SAVE_OK) {
        free(champ_buf);
        free(world_buf);
        return r;
    }

    if (!decode_full_state(champion_pool, world, champ_buf, champ_read,
                           world_buf, world_read)) {
        free(champ_buf);
        free(world_buf);
        return NEXUS_SAVE_ERR_READ;
    }

    free(champ_buf);
    free(world_buf);
    return NEXUS_SAVE_OK;
}

/* ── NGLT (Nexus_V1_LightRuntime) blob recognition ────────────────────
 *
 * Companion to include/nexus_v1_light_runtime.h. The NGLT blob lives
 * at the tail of the FNXS data section (champion_data + world_data +
 * NGLT_blob) — this is the documented embedded layout that
 * firestaff_nexus_v1_light_runtime_probe [8] uses for its synthetic
 * round-trip. The blob itself is opaque to the FNXS header; it is
 * only recognized by:
 *
 *   1. magic == 'NGLT' (NEXUS_V1_LIGHT_RUNTIME_MAGIC, little-endian)
 *   2. size  == NEXUS_V1_LIGHT_RUNTIME_BLOB_SIZE (1640 bytes)
 *
 * Both rules must hold. Anything else is treated as absent (the
 * loader falls back to the non-NGLT path; the loader NEVER throws
 * away champion/world data because of an unexpected tail).
 *
 * Source-lock:
 *   include/nexus_v1_light_runtime.h:49-83 (NGLT magic, slot layout)
 *   TODO.md 2026-06-29 entry (NGLT recognition follow-up).
 */

int nexus_v1_save_data_section_has_nglt(const void *buf, size_t buf_size) {
    if (!buf) return 0;
    /* The blob is at most buf_size bytes; need exactly the canonical
     * blob size at the end, and the first 4 bytes must be 'NGLT'. */
    if (buf_size < NEXUS_V1_LIGHT_RUNTIME_BLOB_SIZE) return 0;
    const uint8_t *bytes = (const uint8_t *)buf;
    size_t offset = buf_size - NEXUS_V1_LIGHT_RUNTIME_BLOB_SIZE;
    /* NEXUS_V1_LIGHT_RUNTIME_MAGIC = 0x544C474E ('NGLT' little-endian
     * on a little-endian host). The probe is byte-pattern based so
     * the helper is portable. */
    static const uint8_t kNGLT[4] = { 'N', 'G', 'L', 'T' };
    if (memcmp(bytes + offset, kNGLT, 4) != 0) return 0;
    /* The 5th uint32 holds the slot_count. We require it to match the
     * documented EventMaximumCount base cap so a foreign blob (e.g.
     * future layout with extra fields) is rejected cleanly. */
    const uint8_t *slot_count_p = bytes + offset + 4 * 9;  /* 9 uint32s
                                                            * precede it */
    uint32_t slot_count = (uint32_t)slot_count_p[0]
                        | ((uint32_t)slot_count_p[1] << 8)
                        | ((uint32_t)slot_count_p[2] << 16)
                        | ((uint32_t)slot_count_p[3] << 24);
    return slot_count == (uint32_t)NEXUS_V1_LIGHT_TIMELINE_BASE_CAP;
}

Nexus_SaveResult nexus_v1_save_full_to_path_with_runtime(
    const char *path,
    int32_t current_level,
    int32_t party_x, int32_t party_y, int32_t party_dir,
    uint32_t game_time,
    uint64_t state_hash,
    const void *champion_pool,
    const void *world,
    const Nexus_V1_LightRuntime *runtime,
    size_t *out_data_size) {
    if (out_data_size) *out_data_size = 0;
    if (!champion_pool || !world) return NEXUS_SAVE_ERR_NULL;

    /* crc32_init() is idempotent (guarded by a static flag) but we
     * still need to call it here because the function might be the
     * first save path the process takes; without it the CRC table
     * is zero-initialized and every CRC collapses to 0xFFFFFFFF. */
    crc32_init();

    size_t champ_size = nexus_v1_champion_pool_serialize_size((const Nexus_V1_ChampionPool *)champion_pool);
    uint8_t *champ_buf = (uint8_t *)malloc(champ_size > 0 ? champ_size : 1);
    if (!champ_buf) return NEXUS_SAVE_ERR_WRITE;
    if (!champ_size || nexus_v1_champion_pool_serialize(
            (const Nexus_V1_ChampionPool *)champion_pool, champ_buf, champ_size) != champ_size) {
        free(champ_buf);
        return NEXUS_SAVE_ERR_WRITE;
    }

    size_t world_size = nexus_v1_world_serialize_size((const Nexus_V1_World *)world);
    uint8_t *world_buf = (uint8_t *)malloc(world_size > 0 ? world_size : 1);
    if (!world_buf) { free(champ_buf); return NEXUS_SAVE_ERR_WRITE; }
    if (!world_size || nexus_v1_world_serialize(
            (const Nexus_V1_World *)world, world_buf, world_size) != world_size) {
        free(champ_buf);
        free(world_buf);
        return NEXUS_SAVE_ERR_WRITE;
    }

    /* Optional NGLT tail. The runtime may be NULL (no tail) or non-NULL
     * but uninitialized (treated as no tail — we don't want a partial
     * blob to corrupt the FNXS layout). */
    size_t nglt_size = 0;
    uint8_t *nglt_buf = NULL;
    if (runtime && runtime->initialized) {
        nglt_size = nexus_v1_light_runtime_blob_size();
        nglt_buf = (uint8_t *)malloc(nglt_size);
        if (!nglt_buf) {
            free(champ_buf);
            free(world_buf);
            return NEXUS_SAVE_ERR_WRITE;
        }
        size_t written = nexus_v1_light_runtime_serialize(runtime, nglt_buf, nglt_size);
        if (written != nglt_size) {
            free(nglt_buf);
            free(champ_buf);
            free(world_buf);
            return NEXUS_SAVE_ERR_WRITE;
        }
    }

    /* Build the FNXS header using the existing header_make helper so
     * the format stays byte-compatible with the rest of the writer.
     * The header advertises the documented champion + world split,
     * and the data section size covers ONLY champion + world (not
     * the trailing NGLT). The NGLT blob is appended after the world
     * data and the loader learns about it by re-reading past the
     * champion + world regions. This keeps the FNXS header
     * invariant intact so legacy loaders (do_load / do_save) still
     * work on the champion + world section. */
    Nexus_V1_SaveHeader hdr;
    header_make(&hdr, current_level, party_x, party_y, party_dir,
                game_time, state_hash, "Nexus V1 save");
    hdr.data_size = (uint32_t)(champ_size + world_size);
    hdr.champion_data_size = (uint32_t)champ_size;
    hdr.world_data_size = (uint32_t)world_size;
    /* CRC covers only the champion + world data sections (the
     * documented FNXS contract). The NGLT tail has its own magic
     * + length and is integrity-checked by the runtime's deserialize
     * path. */
    uint32_t crc = crc32_update(0, (const uint8_t *)champ_buf, champ_size);
    crc = crc32_update(crc, (const uint8_t *)world_buf, world_size);
    hdr.crc32 = crc32_final(crc);

    /* Write the file. We can't use nexus_v1_save_to_path() because
     * the existing writer would only emit champion + world; we need
     * to also append the NGLT tail. Use a temp file + rename for
     * atomicity, mirroring do_save(). */
    char tmp_path[512];
    if (snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path) < 0 ||
        strlen(path) > sizeof(tmp_path) - sizeof(".tmp")) {
        free(champ_buf);
        free(world_buf);
        free(nglt_buf);
        return NEXUS_SAVE_ERR_OPEN;
    }
    FILE *f = fopen(tmp_path, "wb");
    if (!f) {
        char dir[512];
        strncpy(dir, path, sizeof(dir)-1);
        dir[sizeof(dir)-1] = '\0';
        { char *p = strrchr(dir, '/'); if (p) *p = '\0'; }
        make_dirs(dir);
        f = fopen(tmp_path, "wb");
        if (!f) {
            free(champ_buf);
            free(world_buf);
            free(nglt_buf);
            return NEXUS_SAVE_ERR_OPEN;
        }
    }
    int write_ok = 1;
    if (fwrite(&hdr, sizeof(hdr), 1, f) != 1) write_ok = 0;
    if (write_ok && champ_size > 0) {
        if (fwrite(champ_buf, 1, champ_size, f) != champ_size) write_ok = 0;
    }
    if (write_ok && world_size > 0) {
        if (fwrite(world_buf, 1, world_size, f) != world_size) write_ok = 0;
    }
    if (write_ok && nglt_size > 0) {
        if (fwrite(nglt_buf, 1, nglt_size, f) != nglt_size) write_ok = 0;
    }
    if (fclose(f) != 0) write_ok = 0;
    free(champ_buf);
    free(world_buf);
    free(nglt_buf);
    if (!write_ok) {
        remove(tmp_path);
        return NEXUS_SAVE_ERR_WRITE;
    }
    if (!replace_save_file(tmp_path, path)) {
        remove(tmp_path);
        return NEXUS_SAVE_ERR_WRITE;
    }

    if (out_data_size) *out_data_size = champ_size + world_size + nglt_size;
    return NEXUS_SAVE_OK;
}

Nexus_SaveResult nexus_v1_load_full_from_path_with_runtime(
    const char *path,
    Nexus_V1_SaveHeader *out_header,
    void *champion_pool,
    void *world,
    Nexus_V1_LightRuntime *runtime,
    int *out_nglt_decoded,
    char *out_nglt_diagnostic, size_t nglt_diag_size,
    char *out_diagnostic, size_t diag_size) {
    /* Note: out_nglt_decoded and out_nglt_diagnostic are only
     * touched when runtime != NULL. When runtime == NULL the
     * NGLT branch is skipped entirely (the loader behaves like
     * the legacy non-runtime path), so caller-supplied sentinels
     * stay intact. */
    if (!champion_pool || !world) return NEXUS_SAVE_ERR_NULL;

    /* See nexus_v1_load_full_from_path() for the rationale: the
     * destination pool/world have not been loaded yet, so use the
     * conservative max-size helpers. */
    size_t champ_size_max = nexus_v1_save_max_champion_pool_size();
    size_t world_size_max = nexus_v1_save_max_world_size();

    /* Use the standard two-field read path first. It validates the
     * FNXS header + CRC, reads champion + world, and reports
     * per-section sizes. After it succeeds, the file pointer is
     * already past the champion + world data; any trailing bytes
     * are a candidate NGLT blob. We then re-open the file to read
     * the trailing region. */
    uint8_t *champ_buf = (uint8_t *)malloc(champ_size_max);
    if (!champ_buf) return NEXUS_SAVE_ERR_READ;
    uint8_t *world_buf = (uint8_t *)malloc(world_size_max);
    if (!world_buf) { free(champ_buf); return NEXUS_SAVE_ERR_READ; }

    size_t champ_read = 0, world_read = 0;
    Nexus_SaveResult r = nexus_v1_load_from_path(path, out_header,
                                                  champ_buf, champ_size_max, &champ_read,
                                                  world_buf, world_size_max, &world_read,
                                                  out_diagnostic, diag_size);
    if (r != NEXUS_SAVE_OK) {
        free(champ_buf);
        free(world_buf);
        return r;
    }

    if (!decode_full_state(champion_pool, world, champ_buf, champ_read,
                           world_buf, world_read)) {
        free(champ_buf);
        free(world_buf);
        return NEXUS_SAVE_ERR_READ;
    }

    /* NGLT recognition is opt-in via runtime != NULL. After the
     * standard read, the file pointer sits just past the world
     * section. Any remaining bytes are a candidate NGLT tail. We
     * re-open the file to read the tail (the original FILE* was
     * closed by the standard read path) and validate via the
     * documented predicate. The NGLT blob total size is fixed
     * (NEXUS_V1_LIGHT_RUNTIME_BLOB_SIZE). */
    if (runtime) {
        /* We entered the NGLT branch — initialize the output
         * parameters to their no-NGLT / no-error defaults so the
         * caller sees a clean verdict even if we hit a sub-error. */
        if (out_nglt_decoded) *out_nglt_decoded = 0;
        if (out_nglt_diagnostic && nglt_diag_size > 0)
            out_nglt_diagnostic[0] = '\0';
        if (!runtime->initialized) {
            if (out_nglt_diagnostic && nglt_diag_size > 0) {
                snprintf(out_nglt_diagnostic, nglt_diag_size,
                         "runtime not init()'d; cannot decode embedded NGLT");
            }
        } else {
            /* The NGLT tail (when present) sits at the end of the
             * file, right after the world data. We need to seek to
             * the start of the tail before reading. */
            FILE *fp = fopen(path, "rb");
            if (fp) {
                uint8_t nglt_buf[NEXUS_V1_LIGHT_RUNTIME_BLOB_SIZE];
                /* Seek past the header + champion + world. */
                long tail_off = (long)(sizeof(Nexus_V1_SaveHeader)
                                     + champ_read + world_read);
                if (fseek(fp, tail_off, SEEK_SET) == 0) {
                    size_t got = fread(nglt_buf, 1, sizeof(nglt_buf), fp);
                    if (got == NEXUS_V1_LIGHT_RUNTIME_BLOB_SIZE
                        && nexus_v1_save_data_section_has_nglt(
                               nglt_buf, NEXUS_V1_LIGHT_RUNTIME_BLOB_SIZE)) {
                    int drok = nexus_v1_light_runtime_deserialize(
                        runtime, nglt_buf, sizeof(nglt_buf));
                    if (drok == 1) {
                        if (out_nglt_decoded) *out_nglt_decoded = 1;
                    } else {
                        if (out_nglt_diagnostic && nglt_diag_size > 0) {
                            snprintf(out_nglt_diagnostic, nglt_diag_size,
                                     "embedded NGLT detected but decode failed "
                                     "(mode mismatch / corrupt tail)");
                        }
                    }
                } else if (got == NEXUS_V1_LIGHT_RUNTIME_BLOB_SIZE) {
                    /* Trailing bytes are present but don't match the
                     * NGLT predicate — surface a clean diagnostic
                     * so the caller knows there was tail content. */
                    if (out_nglt_diagnostic && nglt_diag_size > 0) {
                        snprintf(out_nglt_diagnostic, nglt_diag_size,
                                 "data tail %zu bytes is not a recognizable NGLT blob",
                                 got);
                    }
                }
                /* If got < NEXUS_V1_LIGHT_RUNTIME_BLOB_SIZE the file
                 * has no NGLT tail — the file is a clean non-NGLT
                 * save. The runtime stays at its caller-supplied
                 * init state. */
                }
                fclose(fp);
            }
        }
    }

    free(champ_buf);
    free(world_buf);
    return NEXUS_SAVE_OK;
}
