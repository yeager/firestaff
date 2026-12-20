#ifndef NEXUS_V1_VDP2_NORMAL_MAPS_H
#define NEXUS_V1_VDP2_NORMAL_MAPS_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

static inline int nexus_v1_vdp2_normal_maps(
    const uint8_t *ram, size_t ram_size, int verified, unsigned layer,
    uint8_t *registers, size_t registers_size)
{
    const uint8_t *config;
    uint16_t bank;
    unsigned selection;
    uint8_t map;
    if (!ram || ram_size != 0x100000U || !verified || layer > 1U ||
        !registers || registers_size < 0x120U) return 0;
    config = ram + 0x80af8U + layer * 0x4cU;
    bank = (uint16_t)(((uint16_t)registers[0x3c] << 8U) | registers[0x3d]);
    if (layer == 0U) {
        bank &= 0xfff0U;
        map = 0;
    } else {
        /* Retail selects the second map bank for bitmap or a two-word
         * pattern with a nonzero character mode. */
        selection = config[6] == 1U ? 2U : config[1] != 0U ?
                    (config[2] == 1U ? 2U : 1U) : 0U;
        bank = (uint16_t)((bank & 0xff0fU) | (selection << 4U));
        map = config[6] == 1U ? 0U : config[2] == 1U ?
              (config[1] != 0U ? 0x38U : 0x2eU) :
              config[1] != 0U ? 0x1cU : 0x17U;
    }
    registers[0x3c] = (uint8_t)(bank >> 8U);
    registers[0x3d] = (uint8_t)bank;
    memset(registers + 0x40U + layer * 4U, map, 4U);
    return 1;
}

#endif
