#ifndef FIRESTAFF_ASSET_LOADER_M11_H
#define FIRESTAFF_ASSET_LOADER_M11_H

#include <stddef.h>
#include "csb_v1_graphics_atari_st_loader_pc34_compat.h"

/*
 * asset_loader_m11 — M11 GRAPHICS.DAT asset loader and blitter.
 *
 * Opens GRAPHICS.DAT, loads compressed graphics by index, expands them
 * via the format-specific source decoder into unpacked 1-byte-per-pixel buffers
 * (each byte holds a 4-bit VGA palette index, values 0-15), and
 * provides blit operations onto the M11 framebuffer.
 *
 * The expanded pixel data is cached in a simple slot array so repeated
 * draws of the same graphic do not re-read the file.
 *
 * When GRAPHICS.DAT is unavailable the loader reports "not loaded" and
 * callers fall back to primitive rendering.
 *
 * IMPORTANT: the M10 IMG3 decompressor uses global state
 * (G2157_, G2159_puc_Bitmap_Source, G2160_puc_Bitmap_Destination).
 * The loader sets these up before each expand call and restores them
 * after, so concurrent use from multiple threads is NOT safe.
 */

#ifdef __cplusplus
extern "C" {
#endif

/* Maximum number of cached expanded graphics.
   Slots are allocated on first load.

   The public Load() contract returns cache-slot pointers that remain valid
   until Shutdown. Do not use a small evicting cache here: the game-view
   renderer keeps asset-slot pointers across additional loads during a draw.
   DM1 PC 3.4 has 713 GRAPHICS.DAT entries, followed at runtime by the
   source-owned F0675 creature-derived cache beginning at 762. Its recorded
   G0219 creature blocks extend beyond 768, so 1024 covers the media bank and
   original runtime address space while preserving pointer stability. */
#define M11_ASSET_CACHE_SLOTS 1024

typedef struct {
    int loaded;              /* 1 if pixels[] is valid */
    unsigned int graphicIndex;
    unsigned short width;    /* pixel width */
    unsigned short height;   /* pixel height */
    unsigned char* pixels;   /* width * height bytes, 1 byte per pixel, 4-bit value */
} M11_AssetSlot;

typedef struct {
    int initialized;
    char graphicsDatPath[512];

    /* M10 GRAPHICS.DAT runtime and file state */
    void* fileState;     /* MemoryGraphicsDatState_Compat* */
    void* runtimeState;  /* MemoryGraphicsDatRuntimeState_Compat* */
    /* Resident source for InitFromBuffer. The IMG3 file state keeps byte
     * pointers into it, so archive-backed media must remain RAM-resident. */
    unsigned char* ownedBuffer;
    size_t ownedBufferSize;

    unsigned short graphicCount; /* total graphics in file */

    /* DM1 legacy IMG2 source.  Kept separate from the ReDMCSB PC34 IMG3
     * state so a legacy record can never be misread as a PC record. */
    unsigned char *legacyData;
    long legacyDataSize;
    int legacyBigEndian;
    int legacyDm1;

    /* DM1 FM Towns uses EDM.EXP DECODEGRAPHIC from its picture library.
     * legacyDm1 remains set for shared classic-DM1 renderer behavior, while
     * this flag selects the platform-native packed-pixel decoder first. */
    unsigned char *dm1FmtownsData;
    long dm1FmtownsDataSize;
    int dm1Fmtowns;

    /* Explicit Apple IIGS GRAPHICS.GAME owner; its packed F0466 commands
     * never select the legacy FM Towns decoder through a shared LE header. */
    unsigned char *iigsData;
    long iigsDataSize;
    int iigsDm1;

    /* DM1 Amiga 3.6 reuses the PC 0x8001 table envelope, but its entries are
     * expanded by ReDMCSB EXPAND.C F0466 rather than the PC IMG3 decoder. */
    int dm1Amiga36;
    /* ReDMCSB MEMORY.C F0608 maps ten shared English graphic IDs to the
     * selected language bank of Amiga 3.6 and multilingual PC 3.4. 0/1/2 are English/French/German. */
    int dm1Language;

    /* DM1 Atari ST DMCSB1 source.  563-record container with Atari-LZW;
     * decoded items share the IMG1 pixel format with the Amiga path. */
    unsigned char *atariStData;
    long atariStDataSize;
    int atariStDm1;

    /* CSB Atari ST DMCSB1 source. This is the same outer table shape as
     * DM1's ST data, but its LZW/RLE stream is owned by the CSB decoder. */
    CSB_AtariStLoader csbAtariStGraphics;
    int csbAtariSt;

    /* CSB Amiga DMCSB2 source.  Its IMG1 records are intentionally separate
     * from both PC34 IMG3 and DM1's legacy IMG2 layout. */
    unsigned char *csbAmigaData;
    long csbAmigaDataSize;
    int csbAmiga;

    /* FM Towns CSB F31 uses the same 0x8001 table envelope as PC3.4 but
     * IMG2 byte commands, not the PC IMG3 expansion owner. Keep that source
     * bank separate so a native F31 session can never be decoded by F0479's
     * PC path just because the header marker happens to match. */
    unsigned char *csbFmtownsData;
    long csbFmtownsDataSize;
    int csbFmtowns;

    /* Cache */
    M11_AssetSlot cache[M11_ASSET_CACHE_SLOTS];
    int cacheUsed;
} M11_AssetLoader;

/* Initialize the loader from a GRAPHICS.DAT file path.
   Returns 1 on success, 0 on failure. */
int M11_AssetLoader_Init(M11_AssetLoader* loader, const char* graphicsDatPath);

/* Initialize an empty cache for a format-specific source decoder.  Callers
 * may install only authenticated decoded pixels; M11_AssetLoader_Load must
 * not be used to parse uncached records through the PC GRAPHICS.DAT reader. */
int M11_AssetLoader_InitDecodedOnly(M11_AssetLoader* loader,
                                    const char* sourcePath);

/* Initialize the loader from an in-memory GRAPHICS.DAT buffer.
   The loader retains an internal copy for its lifetime.
   Returns 1 on success, 0 on failure. */
int M11_AssetLoader_InitFromBuffer(M11_AssetLoader* loader,
                                   const unsigned char *data, long size);

/* Initialize from a DM1 legacy FM Towns (LE) or Amiga (BE) GRAPHICS.DAT.
 * The input is copied and therefore need not outlive the loader. */
int M11_AssetLoader_InitDm1LegacyFromBuffer(M11_AssetLoader* loader,
                                            const unsigned char *data,
                                            long size, int big_endian);
/* Initialize DM1 FM Towns GRAPHICS.DAT with the native EDM.EXP decoder. */
int M11_AssetLoader_InitDm1FmtownsFromBuffer(M11_AssetLoader* loader,
                                             const unsigned char *data,
                                             long size);
int M11_AssetLoader_InitDm1LegacyFromFile(M11_AssetLoader* loader,
                                          const char *graphicsDatPath,
                                          int big_endian);

/* Explicit native IIGS profile (575-record LE bank, GS F0466 bitmap
 * commands). Authenticates the original shared G20/G21 graphics bank and
 * retains a private copy capped at 1 MiB. Complete game/source-owner admission
 * remains the caller's responsibility; no generic LE-bank inference selects
 * this profile. Initialize a fresh or shut-down loader, as for the other
 * initialization APIs. */
int M11_AssetLoader_InitDm1IigsFromBuffer(M11_AssetLoader* loader,
                                         const unsigned char *data, long size);
int M11_AssetLoader_InitDm1IigsFromFile(M11_AssetLoader* loader,
                                       const char *graphicsDatPath);

/* Initialize from a DM1 Atari ST DMCSB1 GRAPHICS.DAT (563 records,
 * Atari-LZW compressed, big-endian IMG1 pixels). */
int M11_AssetLoader_InitDm1AtariStFromBuffer(M11_AssetLoader* loader,
                                             const unsigned char *data,
                                             long size);
int M11_AssetLoader_InitCsbAtariStFromFile(M11_AssetLoader* loader,
                                           const char *graphicsDatPath);
int M11_AssetLoader_InitDm1AtariStFromFile(M11_AssetLoader* loader,
                                           const char *graphicsDatPath);

/* Initialize from CSB Amiga DMCSB2 GRAPHICS.DAT (big-endian IMG1 records). */
int M11_AssetLoader_InitCsbAmigaFromFile(M11_AssetLoader* loader,
                                         const char *graphicsDatPath);

/* Initialize from CSB FM Towns F31 GRAPHICS.DAT (728 little-endian IMG2
 * records). The file is copied and every drawable record is subsequently
 * expanded by the F31-specific decoder. */
int M11_AssetLoader_InitCsbFmtownsFromFile(M11_AssetLoader* loader,
                                           const char *graphicsDatPath);
/* Archive-backed F31 media is already authenticated and held by the CSB
 * profile in memory.  Retain a private copy for the renderer lifetime; this
 * is not a materialization of game data to disk. */
int M11_AssetLoader_InitCsbFmtownsFromBuffer(M11_AssetLoader* loader,
                                             const unsigned char *data,
                                             long size,
                                             const char *sourcePath);

/* Shut down and free all cached data. */
void M11_AssetLoader_Shutdown(M11_AssetLoader* loader);

/* Check whether the loader is ready. */
int M11_AssetLoader_IsReady(const M11_AssetLoader* loader);

/* Select the localized G2004 graphics bank for an Amiga 3.6 or
 * multilingual PC 3.4 loader.
 * The selection is immutable once graphics have been cached. */
int M11_AssetLoader_SetDm1Language(M11_AssetLoader* loader,
                                         const char* languageCode);
unsigned int M11_AssetLoader_ResolveDm1LanguageGraphicIndex(
    unsigned int graphicIndex, int language);

/* Query the width and height of a graphic index without loading it.
   Returns 1 on success. */
int M11_AssetLoader_QuerySize(const M11_AssetLoader* loader,
                              unsigned int graphicIndex,
                              unsigned short* outWidth,
                              unsigned short* outHeight);

/* Load (and cache) a graphic by index. Returns a pointer to the
   cache slot, or NULL on failure. The slot remains valid until
   Shutdown is called. */
const M11_AssetSlot* M11_AssetLoader_Load(M11_AssetLoader* loader,
                                          unsigned int graphicIndex);

/* Install a caller-decoded original graphic into the normal cache. The
 * loader takes a private copy, replacing a prior slot for the same index.
 * This is for format-specific source decoders (such as CSB PC3.4 IMG3), not
 * for generated art or presentation substitutions. */
int M11_AssetLoader_InstallDecodedPixels(M11_AssetLoader* loader,
                                         unsigned int graphicIndex,
                                         const unsigned char* pixels,
                                         unsigned short width,
                                         unsigned short height);

/* Blit a loaded asset slot onto the M11 1-byte-per-pixel framebuffer.
   transparentColor: if >= 0, pixels matching this value are skipped.
   Clips to framebuffer bounds. */
void M11_AssetLoader_Blit(const M11_AssetSlot* slot,
                          unsigned char* framebuffer,
                          int fbWidth,
                          int fbHeight,
                          int dstX,
                          int dstY,
                          int transparentColor);

/* Blit a sub-rectangle of a loaded asset slot. */
void M11_AssetLoader_BlitRegion(const M11_AssetSlot* slot,
                                int srcX,
                                int srcY,
                                int srcW,
                                int srcH,
                                unsigned char* framebuffer,
                                int fbWidth,
                                int fbHeight,
                                int dstX,
                                int dstY,
                                int transparentColor);

/* Blit with scaling (nearest-neighbor). */
void M11_AssetLoader_BlitScaled(const M11_AssetSlot* slot,
                                unsigned char* framebuffer,
                                int fbWidth,
                                int fbHeight,
                                int dstX,
                                int dstY,
                                int dstW,
                                int dstH,
                                int transparentColor);

/* Blit with scaling and horizontal mirror (nearest-neighbor).
 * Draws the sprite flipped left-to-right. Used for creatures
 * in side viewport cells so they appear to face inward. */
void M11_AssetLoader_BlitScaledMirror(const M11_AssetSlot* slot,
                                      unsigned char* framebuffer,
                                      int fbWidth,
                                      int fbHeight,
                                      int dstX,
                                      int dstY,
                                      int dstW,
                                      int dstH,
                                      int transparentColor);

/* Blit with scaling and DM1 creature replacement colors.
 * Replaces pixel values matching replSrc9/replSrc10 (normally 9 and 10)
 * with replDst9/replDst10 during compositing.  Pass replSrc < 0 to
 * skip that replacement channel.  Used for creature types that share
 * the same graphic set but use different coloring.
 * Ref: ReDMCSB VIDEODRV.C VIDRV_12_SetCreatureReplacementColors. */
void M11_AssetLoader_BlitScaledReplace(const M11_AssetSlot* slot,
                                      unsigned char* framebuffer,
                                      int fbWidth,
                                      int fbHeight,
                                      int dstX,
                                      int dstY,
                                      int dstW,
                                      int dstH,
                                      int transparentColor,
                                      int replSrc9,
                                      int replDst9,
                                      int replSrc10,
                                      int replDst10);

/* Blit with scaling, mirror, AND replacement colors. */
void M11_AssetLoader_BlitScaledMirrorReplace(const M11_AssetSlot* slot,
                                             unsigned char* framebuffer,
                                             int fbWidth,
                                             int fbHeight,
                                             int dstX,
                                             int dstY,
                                             int dstW,
                                             int dstH,
                                             int transparentColor,
                                             int replSrc9,
                                             int replDst9,
                                             int replSrc10,
                                             int replDst10);

#ifdef __cplusplus
}
#endif

#endif /* FIRESTAFF_ASSET_LOADER_M11_H */

/* Blit a sub-rectangle from the source slot, scaled to destination.
 * srcX/srcY/srcW/srcH define the source region within the slot.
 * Used for sprite-sheet extraction (e.g., champion portrait sheet). */
void M11_AssetLoader_BlitSubRectScaled(const M11_AssetSlot* slot,
                                       unsigned char* framebuffer,
                                       int fbWidth,
                                       int fbHeight,
                                       int dstX,
                                       int dstY,
                                       int dstW,
                                       int dstH,
                                       int srcX,
                                       int srcY,
                                       int srcW,
                                       int srcH,
                                       int transparentColor);
