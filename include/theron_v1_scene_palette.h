#ifndef THERON_V1_SCENE_PALETTE_H
#define THERON_V1_SCENE_PALETTE_H

#include "theron_v1_vce_palette_ports.h"

/* Apply the bounded JP $D9BC/$D9C3 and US $D9F7/$D9FE background uploads. The caller
 * supplies the live $6BF7 and $6C57 words from the selected source bank.
 * This helper does not resolve or authenticate that bank. */
bool theron_v1_scene_background_palette_to_vce(TheronV1VcePalettePorts *ports,
    const uint8_t first[32], const uint8_t second[32]);

/* Apply the separate JP $DA15 and US $DA50 upload of the selected 32-byte palette
 * to VCE entry zero. $DA00 patches the source operand from $DA20. */
bool theron_v1_scene_base_palette_to_vce(TheronV1VcePalettePorts *ports,
    const uint8_t first[32]);

#endif
