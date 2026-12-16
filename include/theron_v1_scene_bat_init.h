#ifndef THERON_V1_SCENE_BAT_INIT_H
#define THERON_V1_SCENE_BAT_INIT_H

#include "theron_v1_vdc_device.h"

typedef struct {
    uint8_t entries[13][8]; /* tile word, destination, width, height, base */
} TheronV1SceneBatInitSource;

/* Authenticate the complete original Track 02 and retain the source table.
 * Output is unchanged on failure. */
bool theron_v1_scene_bat_init_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneBatInitSource *out);

/* $D868 JP / $D8A3 US writes entries 2..12. The caller owns the source
 * wait at $4526/$452C before starting the copy. */
bool theron_v1_scene_bat_init_main(Theron_V1_VdcDevice *device,
    const TheronV1SceneBatInitSource *source);

/* Program the source's forward 1600-word VRAM DMA after the first wait.
 * The caller runs DMA cycles and owns the second wait. */
bool theron_v1_scene_bat_init_start_copy(Theron_V1_VdcDevice *device);

/* After the DMA completes and the second wait, draw entry 0 shifted down
 * 25 rows. The caller owns wait timing and interrupt acknowledgement. */
bool theron_v1_scene_bat_init_finish(Theron_V1_VdcDevice *device,
    const TheronV1SceneBatInitSource *source);

#endif
