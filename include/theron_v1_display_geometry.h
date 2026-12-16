#ifndef THERON_V1_DISPLAY_GEOMETRY_H
#define THERON_V1_DISPLAY_GEOMETRY_H

#include "theron_v1_vdc_device.h"

/* Relevant System Card RAM shadows for the $E29D wide-clock path. */
typedef struct {
    uint8_t mwr, mode, columns, rows, selected;
} Theron_V1_DisplayGeometryShadows;

/* Project $E069 ($E267) before the geometry call. The low three
 * argument bits select MWR bits 4-6. The caller owns the preceding wait. */
bool theron_v1_display_geometry_mode(Theron_V1_DisplayGeometryShadows *shadows,
    Theron_V1_VdcDevice *vdc, uint8_t mode);

/* Project the bounded $E29D path with mode bit 0 set. The caller supplies
 * A/X/Y, existing shadows and the VCE control byte. VDC writes are applied
 * in source order. The VCE control register is separate from palette RAM.
 * Unsupported inputs leave all arguments unchanged. This does not perform
 * the later game-specific HDR high-byte write or schedule a VBlank. */
bool theron_v1_display_geometry_apply(Theron_V1_DisplayGeometryShadows *shadows,
    Theron_V1_VdcDevice *vdc, uint8_t *vce_control,
    uint8_t mode, uint8_t columns, uint8_t rows);

/* Apply the two direct high-byte writes following $E29D in the
 * authenticated game RAM stub. BIOS shadows remain unchanged. */
bool theron_v1_display_geometry_game_finish(Theron_V1_VdcDevice *vdc);

#endif
