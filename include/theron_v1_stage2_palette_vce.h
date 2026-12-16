#ifndef THERON_V1_STAGE2_PALETTE_VCE_H
#define THERON_V1_STAGE2_PALETTE_VCE_H

#include "theron_v1_vce_palette_ports.h"
#include "theron_v1_track02.h"

/* Apply the bounded stage-2 VCE routine using a receipt from
 * theron_v1_track02_read_stage2_vce_palette. The caller owns dispatch
 * and authentic media verification. */
bool theron_v1_stage2_palette_to_vce(TheronV1VcePalettePorts *ports,
                                    const Theron_Track02Stage2VcePalette *receipt);

#endif
