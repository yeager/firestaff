#include "theron_v1_vce_palette_ports.h"
#include <string.h>

void theron_v1_vce_palette_init(TheronV1VcePalettePorts *ports) {
    if (ports) memset(ports, 0, sizeof(*ports));
}

bool theron_v1_vce_palette_write(TheronV1VcePalettePorts *ports,
                                 uint8_t port, uint8_t value) {
    uint16_t *color;
    if (!ports || ports->address >= THERON_V1_VCE_COLORS) return false;
    color = &ports->colors[ports->address];
    switch (port) {
    case 2:
        ports->address = (uint16_t)((ports->address & 0x100u) | value);
        return true;
    case 3:
        ports->address = (uint16_t)((ports->address & 0xffu) |
                                    ((value & 1u) << 8u));
        return true;
    case 4:
        *color = (uint16_t)((*color & 0x100u) | value);
        return true;
    case 5:
        *color = (uint16_t)((*color & 0xffu) | ((value & 1u) << 8u));
        ports->address = (uint16_t)((ports->address + 1u) & 0x1ffu);
        return true;
    default:
        return false;
    }
}

bool theron_v1_vce_palette_read(TheronV1VcePalettePorts *ports,
                                uint8_t port, uint8_t *value) {
    uint16_t color;
    if (!ports || !value || ports->address >= THERON_V1_VCE_COLORS) return false;
    color = ports->colors[ports->address];
    if (port == 4) {
        *value = (uint8_t)color;
        return true;
    }
    if (port == 5) {
        *value = (uint8_t)(0xfeu | ((color >> 8u) & 1u));
        ports->address = (uint16_t)((ports->address + 1u) & 0x1ffu);
        return true;
    }
    return false;
}

bool theron_v1_vce_palette_snapshot(const TheronV1VcePalettePorts *ports,
                                   uint8_t *bytes, size_t size) {
    if (!ports || !bytes || size < THERON_V1_VCE_PALETTE_BYTES) return false;
    for (size_t i = 0; i < THERON_V1_VCE_COLORS; ++i) {
        bytes[2u * i] = (uint8_t)ports->colors[i];
        bytes[2u * i + 1u] = (uint8_t)((ports->colors[i] >> 8u) & 1u);
    }
    return true;
}
