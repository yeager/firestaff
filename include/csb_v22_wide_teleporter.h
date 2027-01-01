#ifndef FIRESTAFF_CSB_V22_WIDE_TELEPORTER_H
#define FIRESTAFF_CSB_V22_WIDE_TELEPORTER_H

#include "csb_v22_wide_cells.h"
#include "csb_v22_scene_things_pc34.h"
#include <stddef.h>
#include <stdint.h>

#define CSB_V22_MAX_WIDE_TELEPORTERS 64
#define CSB_V22_TELEPORTER_RGBA_BYTES (32u * 32u * 4u)

typedef struct CSB_V22_TeleporterField {
    float position[4][3];
    int fluxcage; /* 0 is teleporter, 1 is fluxcage */
} CSB_V22_TeleporterField;

typedef struct CSB_V22_WideTeleporters {
    int count;
    CSB_V22_TeleporterField fields[CSB_V22_MAX_WIDE_TELEPORTERS];
} CSB_V22_WideTeleporters;

/* F0172/F0113 admit only open, visible teleporters through D3.
 * Modern uses a centered world plane, matching the existing scene mesh.
 * A square beside the party gets its side and its front instead.
 * Results are ordered far to near. D4 is outside the source field pass. */
int csb_v22_wide_teleporters_build(const CSB_V22_WideCells *cells,
                                   CSB_V22_WideTeleporters *output);
/* F0115 draws at most one C15 fluxcage per square, before its
 * teleporter field. Suppression follows G0077 during endgame. Reject
 * unsupported fluxcage terrain and malformed candidate associations. */
int csb_v22_wide_fields_build(const CSB_V22_WideCells *cells,
    const CSB_V22_WideThings *things, int fluxcages_suppressed,
    CSB_V22_WideTeleporters *output);
/* Decode F31 native field graphic 76. F0133 treats colors 0 and 10
 * as transparent in the final viewport. No game media is embedded. */
int csb_v22_teleporter_texture(const uint8_t *graphics, size_t graphics_size,
                               const uint8_t palette[16][3],
                               uint8_t output[CSB_V22_TELEPORTER_RGBA_BYTES]);
/* Same source transparency rules, using F31 native graphic 77. */
int csb_v22_fluxcage_texture(const uint8_t *graphics, size_t graphics_size,
                            const uint8_t palette[16][3],
                            uint8_t output[CSB_V22_TELEPORTER_RGBA_BYTES]);
#endif
