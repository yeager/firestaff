#include "nexus_v1_warning_layout.h"
#include "nexus_v1_warning_dgt2_resource_corpus.h"

#include <string.h>

static uint16_t be16(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8U) | p[1]);
}

int nexus_v1_warning_layout(const uint8_t *dm, size_t dm_size,
                            unsigned selector, Nexus_V1_WarningLayout *out)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    const uint8_t *record;
    Nexus_V1_WarningLayout result;
    size_t i;
    if (!dm || dm_size != 555144U || !out || selector >= 4U) return 0;
    for (i = 0; i < dm_size; ++i) {
        hash ^= dm[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0x8d82bb551f4c5b67)) return 0;
    /* DM.BIN maps at 0x06010000. FUN_060409e0 indexes the packed
     * x/y table at 0x0604bcf4 with selector << 2 at 0x06040a3a..0a56.
     * Its call at 0x06040a58 passes the coordinates to FUN_06023108. */
    record = dm + 0x3bcf4U + selector * 4U;
    result.x = be16(record);
    result.y = be16(record + 2U);
    *out = result;
    return 1;
}

int nexus_v1_warning_layout_present(const uint8_t *dm, size_t dm_size,
    const uint8_t *warning, size_t warning_size, unsigned selector,
    uint8_t *surface, size_t surface_size, uint8_t rgb6[256][3])
{
    Nexus_V1_WarningLayout layout;
    Nexus_V1_WarningDgt2ResourceM11Receipt receipt;
    uint8_t staging[320U * 200U], palette[256][3];
    size_t row;
    if (!surface || surface_size != sizeof(staging) || !rgb6 ||
        !nexus_v1_warning_layout(dm, dm_size, selector, &layout) ||
        !nexus_v1_warning_dgt2_resource_m11_present(warning, warning_size,
            selector, staging, sizeof(staging), palette, &receipt)) return 0;
    if ((size_t)layout.x + receipt.width > 320U ||
        (size_t)layout.y + receipt.height > 200U) return 0;
    for (row = 0; row < receipt.height; ++row)
        memcpy(surface + ((size_t)layout.y + row) * 320U + layout.x,
               staging + row * 320U, receipt.width);
    memcpy(rgb6, palette, sizeof(palette));
    return 1;
}
