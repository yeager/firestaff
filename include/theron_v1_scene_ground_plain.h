#ifndef THERON_V1_SCENE_GROUND_PLAIN_H
#define THERON_V1_SCENE_GROUND_PLAIN_H

#include "theron_v1_vdc_device.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t tag;
} TheronV1SceneGroundPlainSource;

typedef struct {
    uint16_t next_pc;
    uint8_t x, y, a;
    unsigned vwr_writes;
} TheronV1SceneGroundPlainResult;

/* Authenticate the complete Track 02 image and the common JP/US instruction
 * spans at $C6EC and $C956. The source does not establish a caller. */
bool theron_v1_scene_ground_plain_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneGroundPlainSource *out);

/* Execute $C6EC through $C956, stopping before $C71A, only for the unmasked
 * branch ($92 zero and $9B bit 0 clear). zero_page is the live $2000 page and mapped_a000
 * is the first 256 bytes of the live $A000 mapping. They and the device must
 * be distinct storage. The $C4xx jump patches must already select zero rows.
 * cpu_status must have decimal mode clear. The caller
 * owns the source entry, memory mapping and device scheduling. This performs
 * VDC port writes and updates $99/$9A. It does not execute $C71A or model
 * CPU flags, interrupts or the masked branch. Failure changes nothing. */
bool theron_v1_scene_ground_plain_execute(
    const TheronV1SceneGroundPlainSource *source,
    uint8_t *zero_page, size_t zero_page_size,
    const uint8_t *mapped_a000, size_t mapped_size, uint8_t cpu_status,
    Theron_V1_VdcDevice *device, TheronV1SceneGroundPlainResult *out);

#endif
