#ifndef THERON_V1_SCENE_PALETTE_H
#define THERON_V1_SCENE_PALETTE_H

#include "theron_v1_vce_palette_ports.h"

/* Apply the bounded JP $D9BC/$D9C3 and US $D9F7/$D9FE background uploads. The caller
 * supplies the live $6BF7 and $6C57 words from the selected source bank.
 * This helper does not resolve or authenticate that bank. */
bool theron_v1_scene_background_palette_to_vce(TheronV1VcePalettePorts *ports,
    const uint8_t first[32], const uint8_t second[32]);

/* Upload a prepared 32-byte palette to VCE entry zero. The caller owns
 * the source's preparation and the VCE transfer timing. */
bool theron_v1_scene_base_palette_to_vce(TheronV1VcePalettePorts *ports,
    const uint8_t first[32]);

/* Project the six-entry selector and copy at JP $D9FF/$DA15
 * (US $DA3A/$DA50). mapped_bank is the caller-owned $6000..$7FFF CPU
 * window. The routine copies to $28BC and increments $2DFE (US $2DFF).
 * VCE transfer is separate. Failure leaves both outputs unchanged. */
bool theron_v1_scene_base_palette_select(
    uint8_t selector, const uint8_t *mapped_bank, size_t bank_size,
    uint8_t scratch[32], uint8_t *counter);

#endif
