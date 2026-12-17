#ifndef NEXUS_V1_WARNING_VRAM_H
#define NEXUS_V1_WARNING_VRAM_H

#include <stddef.h>
#include <stdint.h>

/* Copy the selected Japanese retail PP index plane into a caller-mapped
 * VDP2 VRAM window. The caller supplies the live descriptor and bus window.
 * Does not update the palette or infer the warning trigger or display state.
 * Source and destination buffers must not overlap. Failure leaves VRAM intact. */
int nexus_v1_warning_vram_write(const uint8_t *dm, size_t dm_size,
    const uint8_t *warning, size_t warning_size, unsigned selector,
    const uint8_t descriptor[20], uint32_t vram_bus_base,
    uint8_t *vram, size_t vram_size);

#endif
