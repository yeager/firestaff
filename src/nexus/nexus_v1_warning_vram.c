#include "nexus_v1_warning_vram.h"
#include "nexus_v1_warning_destination.h"
#include "nexus_v1_warning_layout.h"
#include "nexus_v1_warning_dgt2_resource_corpus.h"

#include <string.h>

int nexus_v1_warning_vram_write(const uint8_t *dm, size_t dm_size,
    const uint8_t *warning, size_t warning_size, unsigned selector,
    const uint8_t descriptor[20], uint32_t vram_bus_base,
    uint8_t *vram, size_t vram_size)
{
    Nexus_V1_WarningLayout layout;
    Nexus_V1_WarningDgt2SourceIdentity identity;
    Nexus_V1_WarningDgt2ResourceReceipt resource;
    uint32_t destination, pitch;
    size_t i;
    if (!warning || warning_size != NEXUS_V1_WARNING_BIN_BYTES ||
        !descriptor || !vram || vram_size > UINT32_MAX ||
        !nexus_v1_warning_layout(dm, dm_size, selector, &layout)) return 0;
    memset(&identity, 0, sizeof(identity));
    identity.canonical_fnv1a64_verified = 1;
    identity.source_fnv1a64 = NEXUS_V1_WARNING_BIN_FNV1A64_JA;
    if (!nexus_v1_warning_dgt2_resource_admit(warning, warning_size,
            &identity, selector, &resource)) return 0;
    pitch = ((uint32_t)descriptor[4] << 24) | ((uint32_t)descriptor[5] << 16) |
            ((uint32_t)descriptor[6] << 8) | descriptor[7];
    destination = nexus_v1_warning_destination(descriptor, layout.x, layout.y);
    /* 06023124..0602312e copies one byte per pixel. At 06023130..0602313a
     * the destination advances by pitch minus width after the inner loop.
     * Preflight every row before writing any bytes. */
    for (i = 0; i < resource.pp_height; ++i) {
        uint32_t address = destination + (uint32_t)i * pitch;
        uint32_t offset = address - vram_bus_base;
        if (address < vram_bus_base || offset > vram_size ||
            resource.pp_width > vram_size - offset ||
            resource.pp_width - 1u > UINT32_MAX - address) return 0;
    }
    for (i = 0; i < resource.pp_height; ++i) {
        uint32_t offset = destination + (uint32_t)i * pitch - vram_bus_base;
        memcpy(vram + offset, warning + resource.pixel_offset + i * resource.pp_width,
               resource.pp_width);
    }
    return 1;
}
