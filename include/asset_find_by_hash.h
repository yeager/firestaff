#ifndef ASSET_FIND_BY_HASH_H
#define ASSET_FIND_BY_HASH_H

#include <stddef.h>
#include <stdint.h>

/*
 * Hash-based asset file discovery.
 *
 * Instead of hardcoding filenames, scan data directories recursively
 * and match files by their MD5 hash. This handles platform-specific
 * naming (DUNGEON.DAT vs Dungeon.DAT vs DM2DUNGEON.DAT) and
 * arbitrary directory layouts. Supported archive/disc containers are
 * scanned by entry hash and returned as virtual paths.
 */

#define ASSET_PATH_MAX 512

/* Verify one ordinary file or bounded virtual member against an expected
 * lowercase MD5 hex digest. Virtual members are read into RAM, never extracted. */
int asset_file_matches_md5(const char *path, const char *expectedMd5);

/* Verify the exact retained bytes consumed by a loader, without reopening a
 * path that could have changed after discovery or after the buffer read. */
int asset_memory_matches_md5(const uint8_t *bytes, size_t byte_count,
                             const char *expectedMd5);

/* Compute an ordinary file or bounded virtual member's lowercase MD5 identity.
 * Exposed alongside asset_file_matches_md5 so a user-selected package can be
 * pinned once and subsequently revalidated without trusting its filename. */
int asset_file_md5_hex(const char *path, char outHex[33]);

/* Publish a file that Firestaff built in memory from verified original media,
 * so that readers which take a path can open it.  `path` must contain "::".
 * `rulesMd5` is the hash of the original edition whose format it follows. */
int asset_publish_built_file(const char *path, const uint8_t *bytes,
                             size_t size, const char *rulesMd5);
void asset_withdraw_built_files(void);
/*
 * Search for a file matching the given MD5 hash.
 *
 * Scans `searchDir` and up to `maxDepth` levels of subdirectories.
 * On match, copies the full path to `outPath` and returns 1.
 * Returns 0 if no match found.
 *
 * Uses the same MD5 implementation as asset_status_m12.c.
 */
int asset_find_by_md5(const char *searchDir, const char *expectedMd5,
                      char *outPath, int outPathLen, int maxDepth);

/*
 * Search for a file matching ANY of the given MD5 hashes.
 *
 * `md5List` is a NULL-terminated array of MD5 hex strings.
 * On match, copies the path to `outPath` and the matched hash index
 * to `outMatchIndex` (if non-NULL). Returns 1 on match, 0 otherwise.
 */
int asset_find_by_md5_list(const char *searchDir, const char *const *md5List,
                           char *outPath, int outPathLen,
                           int *outMatchIndex, int maxDepth);

/*
 * Search for every MD5 hash in a NULL-terminated list with a single recursive
 * traversal. `outPaths` must contain `maxMatches` ASSET_PATH_MAX-sized rows.
 * `outMatched`, when non-NULL, receives 1 for each hash that was found and 0
 * otherwise. Returns the number of matched hashes.
 */
int asset_find_all_by_md5_list(const char *searchDir, const char *const *md5List,
                               char outPaths[][ASSET_PATH_MAX],
                               int *outMatched, int maxMatches,
                               int maxDepth);

/*
 * Like asset_find_all_by_md5_list(), but hashes ordinary files only.  This is
 * useful for a game-specific first pass: a verified loose-file package must
 * not cause unrelated archive containers to be opened.  Archive-only media
 * remains discoverable through asset_find_all_by_md5_list().
 */
int asset_find_all_files_by_md5_list(const char *searchDir,
                                     const char *const *md5List,
                                     char outPaths[][ASSET_PATH_MAX],
                                     int *outMatched, int maxMatches,
                                     int maxDepth);

/* Collect distinct ordinary-file path spellings for one hash, in strcmp
 * order. Capacity must be 1..256; depth has the same meaning as the batch
 * finder. Uses one extra repeated-hash slot to detect overflow. Returns the
 * complete count (0..capacity), -1 for invalid arguments/allocation, or -2
 * when more matching paths exist than capacity. No partial paths are published
 * on failure. Callers must check cancellation before/after this bounded scan;
 * this API does not invoke callbacks. Files are neither copied nor opened as
 * containers. Physical-file hash caching remains enabled. */
int asset_collect_files_by_md5(const char* searchDir, const char* expectedMd5,
                                char outPaths[][ASSET_PATH_MAX],
                                size_t capacity, int maxDepth);

/* Collect distinct ordinary and virtual path spellings for one hash, sorted
 * by strcmp, using the same bounded container readers and depth rules as the
 * batch finder. Capacity must be 1..256. Returns the complete count within
 * those reader limits, -1 for invalid arguments/allocation/path overflow, or
 * -2 for more distinct matches than capacity. No partial paths are published
 * on failure. Container inventory shortcuts are disabled; physical-file hash
 * caching remains enabled. Callers check cancellation before/after the scan.
 * Unsupported formats and absent/unreadable media follow finder semantics. */
int asset_collect_paths_by_md5(const char *searchDir, const char *expectedMd5,
                                char outPaths[][ASSET_PATH_MAX],
                                size_t capacity, int maxDepth);

/*
 * Materialize a virtual container path returned by asset_find_by_md5(), for
 * example "game-data.zip::dm2/GRAPHICS.DAT" or "disc.iso::DUNGEON.DAT".
 * Writes the uncompressed/extracted entry to outFilePath and returns 1 on
 * success. Returns 0 for non-virtual paths, unsupported compression methods,
 * missing entries, or write failures.
 */
int asset_extract_virtual_path(const char *virtualPath, const char *outFilePath);

/* Read a verified loose file or supported virtual container entry directly
 * into bounded memory. This is the production reader primitive: it never
 * creates a game-data file and never changes the container. The caller owns
 * *outBytes and releases it with free(). */
int asset_read_path_alloc(const char *path,
                          uint8_t **outBytes,
                          size_t *outSize);

/* Read a verified ISO entry or nested disk member (for example
 * disc.iso::DUNGEON.DAT or archive.zip::game.stx::DUNGEON.DAT) directly into
 * bounded RAM. This is the production path for packed media; it never writes
 * an extracted game-data file. */
int asset_read_virtual_path_alloc(const char *virtualPath,
                                  uint8_t **outBytes,
                                  size_t *outSize);

/*
 * Missing-extractor diagnostics.
 *
 * When the scan meets game media that needs a host extraction tool (.7z,
 * .rar, .cab, ...) and that tool is unavailable, the media is skipped
 * and recorded here so the launcher and --scan-data output can tell the
 * user which archives were skipped and which tool would unlock them. The
 * store is bounded (16 entries), deduplicated by archive path, and
 * process-global; clear it before a fresh multi-game scan pass.
 * *_path() / *_tools() return NULL for out-of-range indices. *_tools()
 * returns a static "preferred/fallback" tool list such as "7zz/7z/bsdtar"
 * or "unrar/7zz/7z/bsdtar". CHD is separately unsupported until Firestaff
 * has a native in-memory reader; it never appears as a host-tool request.
 */
void asset_scan_clear_missing_extractor_diagnostics(void);
int asset_scan_missing_extractor_count(void);
const char *asset_scan_missing_extractor_path(int index);
const char *asset_scan_missing_extractor_tools(int index);
/* Directories skipped because the host denied scanner access. This bounded,
 * process-global list is cleared at the start of each full asset scan. */
void asset_scan_clear_access_denied_directories(void);
int asset_scan_access_denied_directory_count(void);
const char *asset_scan_access_denied_directory_path(int index);
/* Keep only access-denied paths that are within the roots of the completed
 * scan. This drops stale or out-of-scope paths collected by nested probes. */
void asset_scan_filter_access_denied_directories(
    const char *const *roots, size_t rootCount);
/* Report whether this external archive type can be read by an installed
 * host extractor. This probes availability only; it does not opt scanning
 * into external tools or read the archive. */
int asset_external_archive_tool_available(const char *archivePath);

/*
 * Scoped scan-cache batching.
 *
 * asset_find_by_md5*() open and persist the on-disk scan cache around every
 * call. When a caller makes several searches in a row over related roots
 * (e.g. probing `<base>/dm2`, `<base>/data`, `<base>` for the same asset),
 * wrap the whole run in asset_scan_cache_batch_begin()/end() so the cache is
 * opened once, kept warm, and saved once. Nested begin() calls are safe;
 * only the outermost begin/end pair drives the persistence.
 */
void asset_scan_cache_batch_begin(void);
void asset_scan_cache_batch_end(void);

/* Read a previously verified virtual-member MD5 from the active scan cache.
 * The containing archive's current size, modification/change timestamps, and
 * file identity must still match the cache receipt. Returns zero when no
 * current receipt is available. */
int asset_scan_cache_lookup_virtual_md5(const char *virtualPath,
                                        char outMd5[33]);
/* Store a scanner receipt for a virtual member/derived media identity. The
 * key is bound to the current containing archive's size, modification/change
 * timestamps, and file identity, using the same freshness contract as
 * ordinary cached member digests. */
int asset_scan_cache_store_virtual_md5(const char *virtualPath,
                                       const char md5[33]);

#endif /* ASSET_FIND_BY_HASH_H */
