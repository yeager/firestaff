#ifndef FIRESTAFF_ZIP_EXTRACT_H
#define FIRESTAFF_ZIP_EXTRACT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*FirestaffZipExtractProgressFn)(uint64_t completedBytes,
                                              uint64_t totalBytes,
                                              void* userData);

/* Extract a single entry from a ZIP archive by filename suffix match.
 * Scans the central directory for the first entry whose name ends with
 * the given suffix (case-insensitive).  Handles both stored (method 0)
 * and deflate (method 8) entries.
 *
 * On success, *out_data is malloc'd and *out_size is set.
 * Caller must free(*out_data).
 * Returns 0 on success, -1 on failure (no match, read error, inflate
 * error, or allocation failure). */
int firestaff_zip_extract_by_suffix(const char *zip_path,
                                    const char *suffix,
                                    uint8_t **out_data,
                                    size_t *out_size);

/* Extract a single entry from a ZIP archive by exact filename match
 * (case-insensitive, matches the basename after any directory components).
 * Same semantics as _by_suffix. */
int firestaff_zip_extract_by_name(const char *zip_path,
                                  const char *filename,
                                  uint8_t **out_data,
                                  size_t *out_size);

/* Verify unique case-insensitive basenames and exact uncompressed sizes from
 * a bounded ZIP32 central directory without extracting members. Returns
 * 0 on success and -1 for missing, duplicate, unsupported or invalid entries.
 * This verifies metadata only, never the contents of a member. */
typedef struct {
    const char *name;
    uint64_t size;
} FirestaffZipExpectedMember;
int firestaff_zip_verify_members(const char *zip_path,
    const FirestaffZipExpectedMember *expected,size_t count);

/* Resolve a sibling ZIP member by basename without extracting it.  The
 * returned member path preserves the spelling and directory from the ZIP's
 * central directory.  The requested member must share the reference
 * member's parent path (case-insensitive).  Returns 1 when found, 0 when no
 * such sibling exists, and -1 for invalid input or malformed ZIP metadata. */
int firestaff_zip_resolve_sibling_name(const char *zip_path,
                                       const char *reference_member,
                                       const char *sibling_basename,
                                       char *out_name,
                                       size_t out_name_size);

/* Extract one member to a temporary memory mapping. This is for large
 * original disc images whose bytes are consumed in place and then released;
 * it does not write game data to disk. Release the returned buffer with
 * firestaff_zip_free_mapped(). */
int firestaff_zip_extract_by_name_mapped(const char *zip_path,
                                         const char *filename,
                                         uint8_t **out_data,
                                         size_t *out_size);
/* Reject the central-directory size before allocating unless it equals
 * exact_size. Release successful output with firestaff_zip_free_mapped(). */
int firestaff_zip_extract_by_name_mapped_exact_size(const char *zip_path,
    const char *filename,size_t exact_size,uint8_t **out_data,size_t *out_size);
/* Mapped variant of _with_progress. A callback return of zero stops the
 * extraction and returns -2; the output mapping is released on cancellation. */
int firestaff_zip_extract_by_name_mapped_with_progress(
    const char *zip_path, const char *filename,
    uint8_t **out_data, size_t *out_size,
    FirestaffZipExtractProgressFn progressFn, void *userData);
void firestaff_zip_free_mapped(uint8_t *data, size_t size);

/* Same extraction as firestaff_zip_extract_by_name, with bounded progress
 * callbacks while stored/deflated member bytes are copied. A callback return
 * of zero stops extraction and returns -2; ordinary errors still return -1. */
int firestaff_zip_extract_by_name_with_progress(
    const char *zip_path, const char *filename,
    uint8_t **out_data, size_t *out_size,
    FirestaffZipExtractProgressFn progressFn, void *userData);

/* Read a bounded byte range from a stored (uncompressed) ZIP member without
 * allocating or reading the rest of that member. A requested size of zero
 * reads from offset to the member end. On success, *out_data is malloc'd and
 * *out_size is set. Returns 0 on success, 1 when the matching member is not
 * stored, and -1 for malformed archives, invalid ranges, or I/O errors. */
int firestaff_zip_extract_stored_range_by_name(
    const char *zip_path, const char *filename, uint64_t offset,
    size_t requested_size, uint8_t **out_data, size_t *out_size);

/* Read a bounded range of a stored or deflated ZIP32 member into a
 * malloc-owned buffer. A zero size reads through the member end. Deflate
 * streams from the beginning with bounded working buffers and stops once
 * the range is available. Deflated reads through the end check the CRC.
 * Stored and partial reads do not verify the member CRC.
 * Returns 0 on success and -1 on invalid input, unsupported data or I/O error. */
int firestaff_zip_extract_range_by_name(
    const char *zip_path, const char *filename, uint64_t offset,
    size_t requested_size, uint8_t **out_data, size_t *out_size);

/* Same bounded stored/deflate ZIP extraction, but from an already resident
 * byte buffer.  This is for nested game media and never creates a file. */
int firestaff_zip_extract_memory_by_suffix(const uint8_t *zip_data,
                                           size_t zip_size,
                                           const char *suffix,
                                           uint8_t **out_data,
                                           size_t *out_size);

/* Return the first non-directory member name ending in suffix from an
 * already-resident ZIP.  This is intentionally metadata-only: callers use
 * it to retain a nested media identity before reading the selected member. */
int firestaff_zip_find_memory_member_by_suffix(const uint8_t *zip_data,
                                               size_t zip_size,
                                               const char *suffix,
                                               char *out_name,
                                               size_t out_name_size);
/* Stream a suffix-matched entry directly to an ordinary file.  This is for
 * original disc images that are too large to materialize in one allocation. */
int firestaff_zip_extract_by_suffix_to_path(const char *zip_path,
                                            const char *suffix,
                                            const char *out_path);

#ifdef __cplusplus
}
#endif

#endif /* FIRESTAFF_ZIP_EXTRACT_H */
