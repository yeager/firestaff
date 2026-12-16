#include "theron_v1_stage2_palette_vce.h"

bool theron_v1_stage2_palette_to_vce(TheronV1VcePalettePorts *ports,
                                    const Theron_Track02Stage2VcePalette *receipt) {
    if (!ports || !receipt || !receipt->dispatch_entry_verified ||
        !receipt->routine_verified || !receipt->payload_verified ||
        receipt->vce_palette_start_index != 0xe0u ||
        receipt->vce_palette_entry_count != 32u ||
        receipt->payload_byte_count != 64u ||
        (receipt->variant != THERON_TRACK02_VARIANT_JP_BIN &&
         receipt->variant != THERON_TRACK02_VARIANT_US_BIN) ||
        ports->address >= THERON_V1_VCE_COLORS)
        return false;
    /* LDA #$e0; STA $0402; LDA #$00; STA $0403; TIA payload,$0404,$40. */
    theron_v1_vce_palette_write(ports, 2u, 0xe0u);
    theron_v1_vce_palette_write(ports, 3u, 0u);
    for (size_t i = 0; i < 64u; ++i)
        theron_v1_vce_palette_write(ports, (uint8_t)(4u + (i & 1u)),
                                   receipt->payload[i]);
    return true;
}
