#ifndef THERON_V1_SCENE_NEIGHBORS_H
#define THERON_V1_SCENE_NEIGHBORS_H

#include "theron_v1_vdc_device.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint8_t x[6], width[6]; /* $4958 indices 5..10 */
    uint8_t initial_flags[6]; /* third bytes of the $46D4 records */
} TheronV1SceneNeighborSource;

/* Read the six drawing descriptors and initial record flags from caller-
 * verified JP or US Track 02. */
bool theron_v1_scene_neighbors_read(const uint8_t *track, size_t size,
    const char *md5_hex, TheronV1SceneNeighborSource *source);

/* Execute $C772..$C7C1 using the live $BB and $B7..$BA after $C710's
 * preceding calls. flags contains the mutable third bytes of the six
 * $46D4 records. Each selected record has bit 7 cleared before its draw.
 * Other scratch state and bank mapping remain caller-owned. Invalid input
 * leaves both flags and device unchanged. */
bool theron_v1_scene_neighbors_to_vdc(Theron_V1_VdcDevice *device,
    uint8_t stage, const uint8_t visibility[4], uint8_t flags[6],
    const uint8_t (*surfaces)[8], size_t surface_count,
    const TheronV1SceneNeighborSource *source);

#endif
