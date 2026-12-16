#ifndef THERON_V1_SCENE_DRAW_DISPATCH_H
#define THERON_V1_SCENE_DRAW_DISPATCH_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define THERON_SCENE_DRAW_DISPATCH_ENTRIES 0x59u
#define THERON_SCENE_DRAW_RECORD_BYTES 1024u

typedef struct {
    uint16_t pointers[THERON_SCENE_DRAW_DISPATCH_ENTRIES];
    uint16_t first_address, byte_count;
    uint8_t bytes[THERON_SCENE_DRAW_RECORD_BYTES];
} TheronV1SceneDrawDispatchSource;

/* Read the indexed source pointers and their zero-terminated records used
 * by $68:5C8C. The caller verifies the media. */
bool theron_v1_scene_draw_dispatch_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneDrawDispatchSource *out);

/* Resolve the ordinary indexed path. Selector $40 takes a separate branch.
 * The returned view borrows the retained source record, excluding its zero
 * terminator. It remains valid for the lifetime of source. */
bool theron_v1_scene_draw_dispatch_record(
    const TheronV1SceneDrawDispatchSource *source, uint8_t selector,
    const uint8_t **record, size_t *length);


/* Copy the selected record and its terminator into the caller's $27F3
 * scratch buffer. Insufficient capacity leaves the buffer unchanged. */
bool theron_v1_scene_draw_dispatch_copy(
    const TheronV1SceneDrawDispatchSource *source, uint8_t selector,
    uint8_t *scratch, size_t capacity, size_t *written);

#endif
