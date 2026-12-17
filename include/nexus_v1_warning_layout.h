#ifndef NEXUS_V1_WARNING_LAYOUT_H
#define NEXUS_V1_WARNING_LAYOUT_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint16_t x, y;
} Nexus_V1_WarningLayout;

/* Japanese retail selector geometry. The caller supplies the selector.
 * No game-state trigger or Saturn display timing is implied. */
int nexus_v1_warning_layout(const uint8_t *dm, size_t dm_size,
                            unsigned selector, Nexus_V1_WarningLayout *out);

/* Copy the selected authentic DGT2/PP plane to a 320x200 indexed M11
 * surface at its retail coordinates. Preserve all pixels outside the plane.
 * RGB6 follows the existing warning M11 conversion contract. */
int nexus_v1_warning_layout_present(const uint8_t *dm, size_t dm_size,
    const uint8_t *warning, size_t warning_size, unsigned selector,
    uint8_t *surface, size_t surface_size, uint8_t rgb6[256][3]);
#endif
