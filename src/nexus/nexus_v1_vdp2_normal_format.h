#ifndef NEXUS_V1_VDP2_NORMAL_FORMAT_H
#define NEXUS_V1_VDP2_NORMAL_FORMAT_H

#include <stddef.h>
#include <stdint.h>

static inline uint16_t nexus_v1_format_word(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8U) | p[1]);
}

static inline void nexus_v1_format_store(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v >> 8U);
    p[1] = (uint8_t)v;
}

static inline int nexus_v1_vdp2_normal_format_0(
    const uint8_t *ram, size_t ram_size, int verified,
    uint8_t *registers, size_t registers_size)
{
    const uint8_t *config;
    uint16_t character, pattern, plane;
    if (!ram || ram_size != 0x100000U || !verified ||
        !registers || registers_size < 0x120U) return 0;
    /* 06038794 selects the NBG0 configuration at 06080AF8.
     * 060846F2, selector 4, writes CHCTLA, PNCN0 and PLSZ. */
    config = ram + 0x80af8U;
    character = (uint16_t)((nexus_v1_format_word(registers + 0x28U) & 0xff80U) |
        (config[1] & 1U) | ((config[6] & 1U) << 1U) |
        ((config[4] & 3U) << 2U) | ((config[5] & 7U) << 4U));
    pattern = (uint16_t)((nexus_v1_format_word(config + 10U) & 0x3fffU) |
        ((config[2] & 1U) << 15U) | ((config[8] & 1U) << 14U));
    plane = (uint16_t)((nexus_v1_format_word(registers + 0x3aU) & 0xfffcU) | (config[3] & 3U));
    nexus_v1_format_store(registers + 0x28U, character);
    nexus_v1_format_store(registers + 0x30U, pattern);
    nexus_v1_format_store(registers + 0x3aU, plane);
    return 1;
}

static inline int nexus_v1_vdp2_normal_format_1(
    const uint8_t *ram, size_t ram_size, int verified,
    uint8_t *registers, size_t registers_size)
{
    const uint8_t *config;
    uint16_t character, pattern, plane;
    if (!ram || ram_size != 0x100000U || !verified ||
        !registers || registers_size < 0x120U) return 0;
    /* SH-2 060846f2, selector 4, NBG1 configuration at 06080b44.
     * The NBG1 character byte is the high byte of CHCTLA. */
    config = ram + 0x80b44U;
    character = (uint16_t)((nexus_v1_format_word(registers + 0x28U) & 0xc0ffU) |
        ((config[1] & 1U) << 8U) | ((config[6] & 1U) << 9U) |
        ((config[4] & 3U) << 10U) | ((config[5] & 3U) << 12U));
    pattern = (uint16_t)((nexus_v1_format_word(config + 10U) & 0x3fffU) |
        ((config[2] & 1U) << 15U) | ((config[8] & 1U) << 14U));
    plane = (uint16_t)((nexus_v1_format_word(registers + 0x3aU) & 0xfff3U) |
        ((config[3] & 3U) << 2U));
    nexus_v1_format_store(registers + 0x28U, character);
    nexus_v1_format_store(registers + 0x32U, pattern);
    nexus_v1_format_store(registers + 0x3aU, plane);
    return 1;
}

static inline int nexus_v1_vdp2_normal_format_2(
    const uint8_t *ram, size_t ram_size, int verified,
    uint8_t *registers, size_t registers_size)
{
    const uint8_t *config;
    uint16_t character, pattern, plane, bank;
    uint8_t map;
    if (!ram || ram_size != 0x100000U || !verified ||
        !registers || registers_size < 0x120U) return 0;
    /* 06038794 selects NBG2 and its configuration at 06080b90. */
    config = ram + 0x80b90U;
    character = (uint16_t)((nexus_v1_format_word(registers + 0x2aU) & 0xfffcU) |
        (config[1] & 1U) | ((config[5] & 1U) << 1U));
    pattern = (uint16_t)((nexus_v1_format_word(config + 10U) & 0x3fffU) |
        ((config[2] & 1U) << 15U) | ((config[8] & 1U) << 14U));
    plane = (uint16_t)((nexus_v1_format_word(registers + 0x3aU) & 0xffcfU) |
        ((config[3] & 3U) << 4U));
    bank = (uint16_t)((nexus_v1_format_word(registers + 0x3cU) & 0xf0ffU) |
        ((config[6] == 1U ? 3U : config[1] != 0U ? 1U : 0U) << 8U));
    map = config[6] == 1U ? 0U : config[2] == 1U ? 0x30U :
          config[1] != 0U ? 0x20U : 0x18U;
    nexus_v1_format_store(registers + 0x2aU, character);
    nexus_v1_format_store(registers + 0x34U, pattern);
    nexus_v1_format_store(registers + 0x3aU, plane);
    nexus_v1_format_store(registers + 0x3cU, bank);
    memset(registers + 0x48U, map, 4U);
    return 1;
}

static inline int nexus_v1_vdp2_normal_format_3(
    const uint8_t *ram, size_t ram_size, int verified,
    uint8_t *registers, size_t registers_size)
{
    const uint8_t *config;
    uint16_t character, pattern, plane, bank;
    uint8_t map;
    if (!ram || ram_size != 0x100000U || !verified ||
        !registers || registers_size < 0x120U) return 0;
    /* NBG3 uses the upper fields of the shared character and plane words. */
    config = ram + 0x80bdcU;
    character = (uint16_t)((nexus_v1_format_word(registers + 0x2aU) & 0xffcfU) |
        ((config[1] & 1U) << 4U) | ((config[5] & 1U) << 5U));
    pattern = (uint16_t)((nexus_v1_format_word(config + 10U) & 0x3fffU) |
        ((config[2] & 1U) << 15U) | ((config[8] & 1U) << 14U));
    plane = (uint16_t)((nexus_v1_format_word(registers + 0x3aU) & 0xff3fU) |
        ((config[3] & 3U) << 6U));
    bank = (uint16_t)((nexus_v1_format_word(registers + 0x3cU) & 0x0fffU) |
        ((config[6] == 1U ? 3U : config[1] != 0U ? 1U : 0U) << 12U));
    map = config[6] == 1U ? 0x15U : config[2] == 1U ? 0x3eU :
          config[1] != 0U ? 0x3cU : 0x1fU;
    nexus_v1_format_store(registers + 0x2aU, character);
    nexus_v1_format_store(registers + 0x36U, pattern);
    nexus_v1_format_store(registers + 0x3aU, plane);
    nexus_v1_format_store(registers + 0x3cU, bank);
    memset(registers + 0x4cU, map, 4U);
    return 1;
}

#endif
