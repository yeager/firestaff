#ifndef FIRESTAFF_SCREENSHOT_M11_H
#define FIRESTAFF_SCREENSHOT_M11_H

/*
 * screenshot_m11 — Engine-side screenshot capture.
 *
 * Writes a 24-bit BMP from an indexed VGA framebuffer + 256-entry
 * RGB palette.  Output filename is firestaff-YYYYMMDD-HHMMSS.bmp.
 *
 * Hotkeys (wired by main_loop_m11):
 *   F12        — capture immediately with HUD visible. DM1 V2.1 records
 *                the post-EPX presentation buffer, not its 320x200 source.
 *   Ctrl+F12   — enter "screenshot mode" (pause + hide HUD) until F12
 *                or Esc is pressed.
 *
 * Default outputDir is ~/.firestaff/screenshots/, overridable from
 * the launcher config (screenshotPath).
 */

#ifdef __cplusplus
extern "C" {
#endif

/* Capture a 24-bit BMP from an indexed framebuffer + 256-entry palette.
 *
 *   framebuffer : width*height bytes, each is a palette index (0..255).
 *   width/height: positive image dimensions.
 *   palette     : pointer to 256 * 3 bytes (R,G,B,R,G,B,...) in 0..255.
 *                 If NULL, a grayscale fallback is used.
 *   outputDir   : directory tree to write into (created if missing).  NULL =>
 *                 ~/.firestaff/screenshots/.
 *
 * Returns 1 on success, 0 on any error.  On success, writes the full
 * output path into `outPath` (if non-NULL, with capacity outPathCap).
 */
int M11_Screenshot_Capture(const unsigned char* framebuffer,
                           int width, int height,
                           const unsigned char* palette,
                           const char* outputDir,
                           char* outPath, int outPathCap);

/* Capture using the m11 indexed framebuffer + current VGA palette.
 * Convenience helper that calls M11_Screenshot_Capture for you. */
int M11_Screenshot_CaptureCurrent(const char* outputDir,
                                  char* outPath, int outPathCap);

/* Capture the most recent M11 RGBA presentation buffer. This is distinct
 * from CaptureCurrent(): it records the post-palette/post-filter pixels that
 * were uploaded by the last Present* call. */
int M11_Screenshot_CapturePresentedRGBA(const char* outputDir,
                                        char* outPath, int outPathCap);
/* Capture actual SDL output, including a GPU viewport overlay. Readback is
 * performed only for this explicit screenshot request. */
int M11_Screenshot_CaptureRendererRGBA(const char* outputDir,
                                       char* outPath, int outPathCap);

/* Capture a 24-bit BMP from a caller-supplied 32-bit RGBA buffer (0xAARRGGBG
 * layout, byte order R,G,B,A in memory).
 *
 *   rgba        : width*height*4 bytes; the alpha channel is dropped on write.
 *   width/height: positive image dimensions.
 *   outputDir   : directory tree to write into (created if missing).  NULL =>
 *                 ~/.firestaff/screenshots/.
 *
 * Returns 1 on success, 0 on any error.  On success, writes the full
 * output path into `outPath` (if non-NULL, with capacity outPathCap).
 *
 * Used by non-DM1 capture paths (Nexus V1 viewport, future raw framebuffer
 * pipelines) that already produced RGBA without going through the M11
 * presentation buffer.
 */
int M11_Screenshot_CaptureRGBA(const unsigned char* rgba,
                               int width, int height,
                               const char* outputDir,
                               char* outPath, int outPathCap);

/* Resolve the default output directory (~/.firestaff/screenshots).  The
 * directory is created if missing.  Returns a static buffer. */
const char* M11_Screenshot_DefaultDir(void);

/* Screenshot-mode runtime toggle (Ctrl+F12).  When active, HUD overlays
 * should hide themselves and the game treats itself as paused.  Modules
 * query this via the getter below. */
void M11_Screenshot_ToggleMode(void);
int  M11_Screenshot_IsModeActive(void);
void M11_Screenshot_ExitMode(void);

#ifdef __cplusplus
}
#endif

#endif /* FIRESTAFF_SCREENSHOT_M11_H */
