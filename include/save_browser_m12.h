#ifndef FIRESTAFF_SAVE_BROWSER_M12_H
#define FIRESTAFF_SAVE_BROWSER_M12_H

/*
 * Save Game Browser — M12 launcher feature.
 *
 * Scans the data directory for Firestaff save files plus known
 * original/CSBWin save basenames, parses headers to extract metadata
 * (game ID, party level, champion names), and presents a navigable list
 * with load/delete actions.
 */

#include <stdint.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SAVE_BROWSER_MAX_ENTRIES  64
#define SAVE_BROWSER_FILENAME_MAX 256
#define SAVE_BROWSER_LABEL_MAX    128

#define SAVE_BROWSER_MANIFEST_UNKNOWN      0
#define SAVE_BROWSER_MANIFEST_NOT_PRESENT  1
#define SAVE_BROWSER_MANIFEST_PRESENT      2
#define SAVE_BROWSER_MANIFEST_MATCH        3
#define SAVE_BROWSER_MANIFEST_WRONG_GAME   4
#define SAVE_BROWSER_MANIFEST_UNSUPPORTED  5

typedef struct {
    char filename[SAVE_BROWSER_FILENAME_MAX];   /* basename only          */
    char fullPath[SAVE_BROWSER_FILENAME_MAX];   /* absolute path          */
    char gameId[32];                            /* extracted from filename */
    char label[SAVE_BROWSER_LABEL_MAX];         /* display label          */
    char champions[128];                        /* comma-separated names  */
    uint16_t expectedGameCode;                  /* SAVEGAME_PC34_GAME_CODE_* if known */
    uint16_t manifestGameCode;                  /* LSV-02 code, or 0      */
    int  manifestStatus;                        /* SAVE_BROWSER_MANIFEST_* */
    int  mapLevel;                              /* dungeon level (-1=unknown) */
    int  championCount;                         /* 0-4                    */
    int  valid;                                 /* header parsed OK       */
    int  dm1PC34RoundtripReady;                 /* original PC34 import/export proof */
    int  dm1PC34CoreStateMatches;               /* receipt core-state parity */
    int  dm1PC34PartEnvelopeReady;              /* ReDMCSB F7057 five-part proof */
    uint16_t dm1PC34PartEnvelopeOkCount;        /* validated save parts */
    uint32_t dm1PC34PartEnvelopePayloadBytes;   /* total save-part payload bytes */
    uint32_t dm1PC34RoundtripBytes;             /* exported PC34 byte count */
    uint32_t dm1PC34RoundtripGameTime;          /* original save game tick */
    int  csbNewAdventureReady;                  /* ST/Amiga prison party for MINI.DAT */
    time_t fileModTime;                         /* file modification time */
    long   fileSize;                            /* file size in bytes     */
} M12_SaveBrowserEntry;

typedef struct {
    M12_SaveBrowserEntry entries[SAVE_BROWSER_MAX_ENTRIES];
    int entryCount;
    int selectedIndex;
    int scrollOffset;
    int confirmDelete;      /* 1 = awaiting delete confirmation */
} M12_SaveBrowserState;

typedef struct {
    int valid;
    int operation;                 /* 1=export, 2=import */
    int sourceLockedDm1PC34Corpus;
    int consumedF0429HeaderGate;
    int consumedF7057EnvelopeGate;
    int consumedRoundtripGate;
    int sourceEntryCount;
    int dm1CandidateCount;
    int f7057ReadyCount;
    int exportedCount;
    int importedCount;
    int skippedCount;
    uint32_t receiptHash;
    const char* sourceEvidence;
} M12_SaveBrowserDM1PC34CorpusReceipt;

/* Scan dataDir for Firestaff saves and known original/CSBWin save
 * basenames, then populate state. Returns number of entries found. */
int M12_SaveBrowser_Scan(M12_SaveBrowserState* state, const char* dataDir);

/* Handle menu input within the save browser. Returns 1 if a load was
 * requested (caller should read entries[selectedIndex].fullPath). */
int M12_SaveBrowser_HandleInput(M12_SaveBrowserState* state, int input);

/* Delete the currently selected save file. Returns 0 on success. */
int M12_SaveBrowser_DeleteSelected(M12_SaveBrowserState* state);

/* Export the selected save file into exportDir using the same basename.
 * Returns 0 on success and optionally writes the destination path. */
int M12_SaveBrowser_ExportSelected(const M12_SaveBrowserState* state,
                                   const char* exportDir,
                                   char* outPath,
                                   int outPathSize);

/* Export the selected DM1 save as an original PC 3.4-shaped save file.
 * The source may be a Firestaff-native DM1 save or a loadable PC34 DM1 save.
 * Returns 0 on success and optionally writes the destination path. */
int M12_SaveBrowser_ExportSelectedAsDM1PC34(
    const M12_SaveBrowserState* state,
    const char* exportDir,
    char* outPath,
    int outPathSize);

/* Export every load-ready DM1 entry in the browser as original PC 3.4-shaped
 * save files. Entries that are not DM1, are not load-ready, or would overwrite
 * an existing destination are counted as skipped. Returns 0 when at least one
 * DM1 save was exported. */
int M12_SaveBrowser_ExportDM1PC34Corpus(
    const M12_SaveBrowserState* state,
    const char* exportDir,
    int* outExportedCount,
    int* outSkippedCount);

int M12_SaveBrowser_ExportDM1PC34CorpusReceipt(
    const M12_SaveBrowserState* state,
    const char* exportDir,
    M12_SaveBrowserDM1PC34CorpusReceipt* outReceipt);

/* Import a launcher-visible save into dataDir. Firestaff names are copied
 * by basename; known original/CSBWin CSB basenames first pass the CSBWin
 * loader-boundary classifier and then validate through the CSB runtime
 * loader. DM2 SKSave, Nexus FNXS, Theron TQSV, and Theron SRM basenames
 * validate through their game-owned startup/save loaders before copy.
 * Existing destination files are preserved.
 * Returns 0 on success and optionally writes the target path. */
int M12_SaveBrowser_ImportFile(const char* dataDir,
                               const char* importPath,
                               char* outPath,
                               int outPathSize);

/* Import arbitrary original DM1 PC34 save files from importDir recursively into
 * dataDir/saves/dm1. Only files that pass the DM1 F7057/roundtrip gates are
 * copied. Invalid files and destination collisions are counted as skipped. */
int M12_SaveBrowser_ImportDM1PC34Corpus(
    const char* dataDir,
    const char* importDir,
    int* outImportedCount,
    int* outSkippedCount);

int M12_SaveBrowser_ImportDM1PC34CorpusReceipt(
    const char* dataDir,
    const char* importDir,
    M12_SaveBrowserDM1PC34CorpusReceipt* outReceipt);

/* Get the currently selected entry, or NULL if none. */
const M12_SaveBrowserEntry* M12_SaveBrowser_GetSelected(
    const M12_SaveBrowserState* state);

/* Draw the save browser into a framebuffer (text-mode rendering).
 * fb may be NULL for headless / test usage. */
void M12_SaveBrowser_Draw(const M12_SaveBrowserState* state,
                          unsigned char* fb, int fbWidth, int fbHeight);

#ifdef __cplusplus
}
#endif

#endif /* FIRESTAFF_SAVE_BROWSER_M12_H */
