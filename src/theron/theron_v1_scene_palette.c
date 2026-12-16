#include "theron_v1_scene_palette.h"
#include <string.h>

static bool upload(TheronV1VcePalettePorts *ports, unsigned address,
                   const uint8_t *bytes, unsigned count)
{
    if (!ports || !bytes || ports->address >= THERON_V1_VCE_COLORS)
        return false;
    theron_v1_vce_palette_write(ports, 2u, (uint8_t)address);
    theron_v1_vce_palette_write(ports, 3u, (uint8_t)(address >> 8u));
    for (unsigned i = 0; i < count; ++i) {
        uint8_t low = bytes[2u * i], high = bytes[2u * i + 1u];
        theron_v1_vce_palette_write(ports, 4u, low);
        theron_v1_vce_palette_write(ports, 5u, high);
    }
    return true;
}

bool theron_v1_scene_background_palette_to_vce(TheronV1VcePalettePorts *ports,
    const uint8_t first[32], const uint8_t second[32])
{
    if (!ports || !first || !second || ports->address >= THERON_V1_VCE_COLORS)
        return false;
    /* $D9BC copies $6BF7 and $6C57, then $D9CC/$D9D1 replace
     * scratch $28EC/$28ED. $D9D6 schedules 32 words at $010.
     * $D9EB/$D9F0 repeat the replacement before 16 at $030. */
    uint8_t scratch[64];
    for (unsigned i = 0; i < 32u; ++i) {
        scratch[i] = first[i];
        scratch[32u + i] = second[i];
    }
    scratch[48] = 0x82u;
    scratch[49] = 0u;
    return upload(ports, 0x10u, scratch, 32u) &&
           upload(ports, 0x30u, scratch + 32u, 16u);
}

bool theron_v1_scene_base_palette_to_vce(TheronV1VcePalettePorts *ports,
    const uint8_t first[32])
{
    return upload(ports, 0u, first, 16u);
}

bool theron_v1_scene_base_palette_select(
    uint8_t selector, const uint8_t *mapped_bank, size_t bank_size,
    uint8_t scratch[32], uint8_t *counter)
{
    /* $DA00 indexes the six words at $DA20 (US $DA5B). Both editions
     * use the same source addresses in the $6000 mapped window. */
    static const uint16_t addresses[] = {
        0x6bf7u, 0x6c17u, 0x6c37u, 0x6c57u, 0x6c77u, 0x6c97u
    };
    if (!scratch || !mapped_bank || !counter ||
        selector >= sizeof addresses / sizeof addresses[0]) return false;
    size_t offset = (size_t)addresses[selector] - 0x6000u;
    if (offset > bank_size || 32u > bank_size - offset)
        return false;
    memmove(scratch, mapped_bank + offset, 32u);
    *counter = (uint8_t)(*counter + 1u);
    return true;
}
