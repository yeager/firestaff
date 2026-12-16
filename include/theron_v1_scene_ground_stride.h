#ifndef THERON_V1_SCENE_GROUND_STRIDE_H
#define THERON_V1_SCENE_GROUND_STRIDE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t tag;
} TheronV1SceneGroundStrideSource;

bool theron_v1_scene_ground_stride_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneGroundStrideSource *out);

/* Execute $C71A through the instruction before RTS when $92 is zero.
 * zero_page is the live $2000 page. Binary arithmetic is required.
 * Updates $20, $A0/$A1 and $21/$22 as the source does, and returns A.
 * CPU flags, stack/return ownership, IRQs and the $CA98 branch are external.
 * Failure leaves the page and output unchanged. */
bool theron_v1_scene_ground_stride_execute(
    const TheronV1SceneGroundStrideSource *source, uint8_t *zero_page,
    size_t size, uint8_t cpu_status, uint8_t *accumulator);

#endif
