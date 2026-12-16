#ifndef THERON_V1_VCE_PALETTE_PORTS_H
#define THERON_V1_VCE_PALETTE_PORTS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define THERON_V1_VCE_COLORS 512u
#define THERON_V1_VCE_PALETTE_BYTES 1024u

typedef struct {
    uint16_t address;
    uint16_t colors[THERON_V1_VCE_COLORS];
} TheronV1VcePalettePorts;

/* Clear the native state. This is a deterministic host initialization,
 * independent of the hardware's power-on palette. */
void theron_v1_vce_palette_init(TheronV1VcePalettePorts *ports);

/* HuC6260 palette ports $0402-$0405. The port argument is the low three
 * address bits. High data writes advance the 9-bit address immediately.
 * Other ports and null arguments return false without changing state. */
bool theron_v1_vce_palette_write(TheronV1VcePalettePorts *ports,
                                 uint8_t port, uint8_t value);
bool theron_v1_vce_palette_read(TheronV1VcePalettePorts *ports,
                                uint8_t port, uint8_t *value);

/* Export the 512 9-bit words as little-endian pairs for frame rendering. */
bool theron_v1_vce_palette_snapshot(const TheronV1VcePalettePorts *ports,
                                   uint8_t *bytes, size_t size);

#endif
