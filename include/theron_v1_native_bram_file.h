#ifndef THERON_V1_NATIVE_BRAM_FILE_H
#define THERON_V1_NATIVE_BRAM_FILE_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>

enum { THERON_NATIVE_BRAM_BYTES = 2048 };
/* Validate the physical HUBM directory without interpreting save payloads.
 * Empty is set only for a valid directory with no records. */
bool theron_v1_native_bram_formatted(const uint8_t bytes[THERON_NATIVE_BRAM_BYTES],
    bool *empty);
/* Validate the physical directory and any named Theron record. */
bool theron_v1_native_bram_game_valid(const uint8_t bytes[THERON_NATIVE_BRAM_BYTES]);
/* Resolve an existing POSIX save link before locking and replacing its
 * target. A dangling link is an error. Missing files keep their given path.
 * Call once at session open and retain the result for the session. */
bool theron_v1_native_bram_resolve(char *out,size_t size,const char *path);
/* Hold the returned stream open for the entire session. Closing releases the
 * nonblocking interprocess lock. The small lock file remains on disk. */
FILE *theron_v1_native_bram_lock(const char *path);
/* Raw physical backup RAM, one byte per address. Missing files leave the
 * supplied unformatted hardware backing unchanged. Other errors fail closed. */
bool theron_v1_native_bram_load(const char *path,
    uint8_t bytes[THERON_NATIVE_BRAM_BYTES], bool *exists);
/* Replace the destination atomically after writing the complete image. */
bool theron_v1_native_bram_store(const char *path,
    const uint8_t bytes[THERON_NATIVE_BRAM_BYTES]);
#endif
