#include "nexus_v1_vdp2_scene_compositor.h"
#include "nexus_v1_vdp2_normal_maps.h"
#include "nexus_v1_vdp2_normal_format.h"
#include "nexus_v1_prs3_decode.h"
#include "nexus_v1_memory_arenas.h"
#include "nexus_v1_title_scene_initial.h"
#include "nexus_v1_scene_pool_layout.h"

#include <string.h>
#include <stdlib.h>

static uint16_t bus_word(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8U) | p[1]);
}

int nexus_v1_vdp2_scene_init_shadow(uint8_t *ram, size_t size, int verified)
{
    uint8_t *p;
    if (!ram || size != 0x100000U || !verified) return 0;
    /* 06085060 leaves the reserved words at 9527c and 95280 intact. */
    p = ram + 0x95274U;
    p[0] = 0x25; p[1] = 0xf8; p[2] = 0; p[3] = 0;
    p[4] = 0x80; p[5] = 0; p[6] = 0; p[7] = 0;
    p[10] = 0; p[11] = 0;
    p[16] = 0; p[17] = 0;
    p[18] = 0x20; p[19] = 0;
    memset(p + 0x14, 0xff, 0x10);
    memset(p + 0x24, 0, 0xc0);
    /* The two NBG zoom axes for each of NBG0 and NBG1 start at 1.0. */
    p[0x7d] = 1; p[0x81] = 1;
    p[0x8d] = 1; p[0x91] = 1;
    if (bus_word(ram + 0x97404U) == 0) {
        ram[0x97404U] = 0;
        ram[0x97405U] = 1;
    }
    return 1;
}

int nexus_v1_vdp2_scene_color_ram_control(uint8_t *ram, size_t size,
    int verified, uint8_t mode, uint8_t offset, uint8_t entry)
{
    uint16_t value;
    if (!ram || size != 0x100000U || !verified) return 0;
    /* 060858C8 updates three fields in the color RAM control shadow.
     * The SH-2 zero-extends each argument from a byte. */
    value = bus_word(ram + 0x96164U);
    value = (uint16_t)((value & 0xfff0U) | mode);
    value = (uint16_t)((value & 0xffdfU) | ((unsigned)offset << 5U));
    value = (uint16_t)((value & 0xffefU) | ((unsigned)entry << 4U));
    ram[0x96164U] = (uint8_t)(value >> 8U);
    ram[0x96165U] = (uint8_t)value;
    ram[0x961a4U] |= 0x80U;
    return 1;
}

int nexus_v1_vdp2_scene_clear_vram_mask(uint8_t *ram, size_t size,
    int verified, uint32_t mask)
{
    if (!ram || size != 0x100000U || !verified) return 0;
    /* 060859CC clears the mask in eight allocation words and the
     * following allocation accumulator. These are SH-2 longwords. */
    for (size_t i = 0x961acU; i <= 0x961ccU; i += 4U) {
        ram[i] &= (uint8_t)~(mask >> 24U);
        ram[i + 1U] &= (uint8_t)~(mask >> 16U);
        ram[i + 2U] &= (uint8_t)~(mask >> 8U);
        ram[i + 3U] &= (uint8_t)~mask;
    }
    return 1;
}

uint32_t nexus_v1_vdp2_scene_allocate_vram_bank(uint8_t *ram, size_t size,
    int verified, uint32_t mask)
{
    unsigned mode, count, stride;
    if (!ram || size != 0x100000U || !verified ||
        (mask != 0x4013cU &&
         (mask < 0x100U || mask > 0x8000U || (mask & (mask - 1U))))) return 0;
    mode = (bus_word(ram + 0x95286U) >> 12U) & 3U;
    if (mode == 3U) return 0;
    if (!nexus_v1_vdp2_scene_clear_vram_mask(ram, size, verified, mask) ||
        ram[0x961cc] || ram[0x961cd] || ram[0x961ce] || ram[0x961cf]) return 0;
    /* 060859F6 searches four or eight allocation slots. The platform
     * initializer requests one slot per call with a zero byte offset. */
    count = mode == 1U ? 8U : 4U;
    stride = mode == 2U ? 0x400U : 0x200U;
    for (unsigned i = 0; i < count; ++i) {
        uint8_t *slot = ram + 0x961acU + 4U * i;
        if (slot[0] || slot[1] || slot[2] || slot[3]) continue;
        slot[0] = (uint8_t)(mask >> 24U);
        slot[1] = (uint8_t)(mask >> 16U);
        slot[2] = (uint8_t)(mask >> 8U);
        slot[3] = (uint8_t)mask;
        /* 0608D904 publishes the selected bank in the affected shadows. */
        if (mask & 0x100U) {
            uint16_t control = bus_word(ram + 0x9616aU);
            control = (uint16_t)((control & 0xff0fU) | (i << 4U));
            ram[0x9616a] = (uint8_t)(control >> 8U);
            ram[0x9616b] = (uint8_t)control;
            ram[0x961a4] |= 0x80U;
        }
        if (mask == 0x4013cU) {
            uint16_t control;
            uint16_t flags = bus_word(ram + 0x95298U);
            control = (uint16_t)(i | (i << 4U) | (i << 8U) | (i << 12U));
            flags &= (uint16_t)~0x0f00U;
            ram[0x96168] = (uint8_t)(control >> 8U);
            ram[0x96169] = (uint8_t)control;
            ram[0x95298] = (uint8_t)(flags >> 8U);
            ram[0x95299] = (uint8_t)flags;
            ram[0x961a4] |= 0x80U;
            ram[0x961a8] = ram[0x961a9] = ram[0x961aa] = 0;
            ram[0x961ab] = (uint8_t)i;
        }
        return UINT32_C(0x25f00000) + i * stride;
    }
    return 0;
}

int nexus_v1_vdp2_scene_priority(uint8_t *ram, size_t size, int verified,
    uint32_t mask, uint8_t priority)
{
    static const struct {
        uint32_t bit;
        unsigned offset;
        uint16_t keep;
        unsigned shift;
        uint8_t dirty;
    } fields[] = {
        {0x100,0x96174,0xfff0,0,64}, {0x200,0x96174,0xf0ff,8,64},
        {0x400,0x96176,0xfff0,0,64}, {0x800,0x96176,0xf0ff,8,64},
        {0x1000,0x96178,0xfff0,0,64}, {0x2000,0x96178,0xf0ff,8,64},
        {0x4000,0x9617a,0xfff0,0,64}, {0x8000,0x9617a,0xf0ff,8,64},
        {4,0x9617c,0xff00,0,32}, {2,0x9617c,0xff00,0,32},
        {8,0x9617c,0x00ff,8,32}, {0x80,0x9617c,0x00ff,8,32},
        {0x10,0x9617e,0xff00,0,32}, {0x20,0x9617e,0x00ff,8,32},
        {1,0x96180,0x0000,0,32}
    };
    if (!ram || size != 0x100000U || !verified) return 0;
    /* Preserve the original order when multiple selectors overlap. */
    for (size_t i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i) {
        uint16_t word;
        if (!(mask & fields[i].bit)) continue;
        word = (uint16_t)((bus_word(ram + fields[i].offset) & fields[i].keep) |
                          ((unsigned)priority << fields[i].shift));
        ram[fields[i].offset] = (uint8_t)(word >> 8U);
        ram[fields[i].offset + 1U] = (uint8_t)word;
        ram[0x961a4] |= fields[i].dirty;
    }
    return 1;
}

int nexus_v1_vdp2_scene_init_sprite_priorities(uint8_t *ram, size_t size,
    int verified)
{
    static const uint8_t priorities[] = {2, 1, 0, 3, 4, 5, 6, 7};
    if (!ram || size != 0x100000U || !verified) return 0;
    for (unsigned i = 0; i < sizeof(priorities); ++i) {
        if (!nexus_v1_vdp2_scene_priority(ram, size, verified,
                0x100U << i, priorities[i])) return 0;
    }
    return 1;
}

int nexus_v1_vdp2_scene_init_platform_display(uint8_t *ram, size_t size,
    int verified)
{
    if (!ram || size != 0x100000U || !verified ||
        ((bus_word(ram + 0x95286U) >> 12U) & 3U) == 3U) return 0;
    /* 06037C30 ignores the allocation return value and continues with
     * the priority and color RAM setup. */
    (void)nexus_v1_vdp2_scene_allocate_vram_bank(ram, size, verified, 0x4013cU);
    return nexus_v1_vdp2_scene_init_sprite_priorities(ram, size, verified) &&
        nexus_v1_vdp2_scene_color_ram_control(ram, size, verified, 6, 1, 1);
}

int nexus_v1_vdp2_scene_set_display_mode(uint8_t *ram, size_t size,
    int verified, unsigned mode)
{
    uint16_t value;
    if (!ram || size != 0x100000U || !verified || mode > 2U) return 0;
    value = (uint16_t)((bus_word(ram + 0x95286U) & 0x0fffU) | (mode << 12U));
    ram[0x95286] = (uint8_t)(value >> 8U);
    ram[0x95287] = (uint8_t)value;
    if (!bus_word(ram + 0x97404U)) ram[0x97405] = 1;
    return 1;
}

int nexus_v1_vdp2_scene_init_platform_video(uint8_t *ram, size_t size,
    int verified)
{
    /* r14 is zero at 06037C2A, selecting display mode zero. */
    return nexus_v1_vdp2_scene_set_display_mode(ram, size, verified, 0) &&
        nexus_v1_vdp2_scene_init_platform_display(ram, size, verified);
}

static uint32_t bus_long(const uint8_t *p)
{
    return ((uint32_t)bus_word(p) << 16U) | bus_word(p + 2);
}

int nexus_v1_vdp2_init_platform_vram(const uint8_t *ram, size_t size,
    int verified, uint8_t *vram, size_t vram_size)
{
    static const uint32_t addresses[] = {0x25e00000U, 0x25e20000U, 0x25e64000U};
    static const uint32_t values[] = {0, 0x1000U, 0x3200U};
    static const struct { unsigned offset, length, value; } fills[] = {
        {0, 0x100, 0}, {0x20000, 64, 0}, {0x64000, 64, 0},
        {0x3f000, 0x1000, 0},
        {0x5c000, 0x4000, 0x1000}, {0x60000, 0x4000, 0x3200},
        {0x7e000, 32, 0}, {0x7c000, 0x1000, 0x0f000f00}
    };
    static const uint32_t tails[] = {0x25e3f000U, 0x25e5c000U, 0x25e60000U};
    if (!ram || size != 0x100000U || !verified || !vram || vram_size != 0x80000U)
        return 0;
    for (unsigned i = 0; i < 3; ++i) {
        if (bus_long(ram + 0x4b914U + 4U * i) != addresses[i] ||
            bus_long(ram + 0x4b940U + 4U * i) != values[i] ||
            bus_long(ram + 0x4b904U + 4U * i) != tails[i]) return 0;
    }
    for (unsigned i = 0; i < sizeof(fills) / sizeof(fills[0]); ++i) {
        uint8_t *p = vram + fills[i].offset;
        unsigned value = fills[i].value;
        for (unsigned j = 0; j < fills[i].length; j += 4) {
            p[j] = (uint8_t)(value >> 24);
            p[j + 1] = (uint8_t)(value >> 16);
            p[j + 2] = (uint8_t)(value >> 8);
            p[j + 3] = (uint8_t)value;
        }
    }
    return 1;
}

int nexus_v1_vdp2_scene_init_platform_system(uint8_t *ram, size_t size,
    int verified, uint16_t *system_control)
{
    if (!ram || size != 0x100000U || !verified || !system_control) return 0;
    /* 06086ECC(1) updates three system state fields and the hardware word. */
    ram[0x97424] = 0; ram[0x97425] = 0;
    memset(ram + 0x97428U, 0, 8);
    ram[0x9742b] = 1; ram[0x9742f] = 1;
    *system_control = bus_word(ram + 0x972beU);
    return 1;
}

int nexus_v1_vdp2_scene_init_platform_tv_mode(uint8_t *ram, size_t size,
    int verified)
{
    if (!ram || size != 0x100000U || !verified ||
        ram[0x324] || ram[0x325] || ram[0x326] || ram[0x327]) return 0;
    /* 060840B4 with r4=r5=r6=0 and no installed callback. */
    ram[0x95279] = 0;
    ram[0x97406] = 1;
    ram[0x97407] = 0x40;
    ram[0x97408] = 0;
    ram[0x97409] = 0xe0;
    if (!bus_word(ram + 0x97404U)) ram[0x97405] = 1;
    return 1;
}

int nexus_v1_vdp2_scene_init_platform_layout(uint8_t *ram, size_t size,
    int verified)
{
    uint16_t mode;
    if (!ram || size != 0x100000U || !verified) return 0;
    /* 0608425C clears the configuration and 06037C20 sets bytes 8 and 9.
     * 06084274 then writes the two address pairs and VRSIZE fields. */
    mode = (uint16_t)((bus_word(ram + 0x95286U) & 0x7c00U) | 0x0300U);
    ram[0x95286] = (uint8_t)(mode >> 8U);
    ram[0x95287] = (uint8_t)mode;
    memset(ram + 0x96134U, 0, 0x10U);
    return 1;
}

int nexus_v1_vdp2_scene_init_platform_startup(uint8_t *ram, size_t size,
    int verified)
{
    return nexus_v1_vdp2_scene_init_platform_tv_mode(ram, size, verified) &&
        nexus_v1_vdp2_scene_init_platform_layout(ram, size, verified) &&
        nexus_v1_vdp2_scene_init_platform_video(ram, size, verified);
}

int nexus_v1_scene_init_platform(uint8_t *ram, size_t size, int verified,
    uint8_t *vram, size_t vram_size, uint16_t *system_control)
{
    if (!ram || size != 0x100000U || !verified || !vram || vram_size != 0x80000U ||
        !system_control || bus_long(ram + 0x324U)) return 0;
    /* 06037BEE writes the initial zero values after 06038108. */
    if (!nexus_v1_vdp2_init_platform_vram(ram, size, verified, vram, vram_size))
        return 0;
    memset(ram + 0x80c6cU, 0, 4);
    memset(ram + 0x79e14U, 0, 4);
    memset(ram + 0x80c50U, 0, 8);
    return nexus_v1_vdp2_scene_init_platform_system(ram, size, verified, system_control) &&
        nexus_v1_vdp2_scene_init_platform_startup(ram, size, verified);
}

int nexus_v1_vdp2_scene_init_platform_configs(uint8_t *ram, size_t size,
    int verified)
{
    uint16_t color;
    if (!ram || size != 0x100000U || !verified) return 0;
    /* 06037C76 selects the color mode and marks the shadow dirty. */
    color = (uint16_t)((bus_word(ram + 0x96164U) & 0x00ffU) | 0x1400U);
    ram[0x96164] = (uint8_t)(color >> 8);
    ram[0x96165] = (uint8_t)color;
    ram[0x961a4] |= 0x80U;
    /* 060846B4 clears four records while retaining byte 9. */
    for (unsigned i = 0; i < 4; ++i) {
        uint8_t *config = ram + 0x80af8U + i * 0x4cU;
        memset(config, 0, 9);
        memset(config + 10, 0, 0x4cU - 10);
    }
    uint8_t *config = ram + 0x80af8U;
    config[0] = config[1] = config[5] = config[6] = 1;
    config[2] = config[3] = config[4] = 0;
    for (unsigned i = 12; i < 28U; i += 4) {
        config[i] = 0x25; config[i + 1] = 0xe0;
        config[i + 2] = config[i + 3] = 0;
    }
    return 1;
}

int nexus_v1_vdp2_scene_init_platform_format0(uint8_t *ram, size_t size,
    int verified)
{
    uint8_t registers[0x120] = {0};
    static const uint8_t fields[] = {1, 1, 0, 0, 0, 1, 1};
    if (!ram || size != 0x100000U || !verified ||
        memcmp(ram + 0x80af8U, fields, sizeof(fields))) return 0;
    /* 060846F2 selects NBG0 and enables the bitmap configuration. */
    memcpy(registers + 0x28U, ram + 0x952a0U, 0x28U);
    if (!nexus_v1_vdp2_normal_format_0(ram, size, verified,
            registers, sizeof(registers)) ||
        !nexus_v1_vdp2_normal_maps(ram, size, verified, 0,
            registers, sizeof(registers))) return 0;
    memcpy(ram + 0x952a0U, registers + 0x28U, 0x28U);
    ram[0x95299] |= 1U;
    ram[0x82ea8] = ram[0x82ea9] = 0;
    ram[0x82eaa] = 4; ram[0x82eab] = 0x4e;
    if (!bus_word(ram + 0x97404U)) ram[0x97405] = 1;
    return 1;
}

int nexus_v1_scene_init_platform_first_background(uint8_t *ram, size_t size,
    int verified, uint8_t *vram, size_t vram_size)
{
    uint32_t priority;
    if (!ram || size != 0x100000U || !verified || !vram || vram_size != 0x80000U)
        return 0;
    priority = bus_long(ram + 0x4b94cU);
    if (priority > 7U ||
        !nexus_v1_vdp2_scene_init_platform_format0(ram, size, verified) ||
        !nexus_v1_vdp2_scene_priority(ram, size, verified, 4, (uint8_t)priority))
        return 0;
    /* 06037D88 calls the byte clear at 06041FB0. */
    memset(vram, 0, 0x20000U);
    return 1;
}

int nexus_v1_scene_init_platform_second_background(uint8_t *ram, size_t size,
    int verified, uint8_t *vram, size_t vram_size)
{
    uint8_t registers[0x120] = {0};
    uint8_t *config;
    uint32_t priority;
    if (!ram || size != 0x100000U || !verified || !vram || vram_size != 0x80000U)
        return 0;
    priority = bus_long(ram + 0x4b950U);
    if (priority > 7U) return 0;
    config = ram + 0x80b44U;
    memset(config, 0, 9);
    config[0] = config[5] = 1;
    config[10] = config[11] = 0;
    for (unsigned i = 12; i < 28; i += 4) {
        config[i] = 0x25; config[i + 1] = 0xe5;
        config[i + 2] = 0xc0; config[i + 3] = 0;
    }
    memcpy(registers + 0x28U, ram + 0x952a0U, 0x28U);
    if (!nexus_v1_vdp2_normal_format_1(ram, size, verified, registers, sizeof(registers)) ||
        !nexus_v1_vdp2_normal_maps(ram, size, verified, 1, registers, sizeof(registers)))
        return 0;
    memcpy(ram + 0x952a0U, registers + 0x28U, 0x28U);
    ram[0x95299] |= 2U;
    if (!bus_word(ram + 0x97404U)) ram[0x97405] = 1;
    if (!nexus_v1_vdp2_scene_priority(ram, size, verified, 8, (uint8_t)priority))
        return 0;
    memset(vram + 0x20000U, 0, 64);
    for (unsigned i = 0x5c000U; i < 0x60000U; i += 4) {
        vram[i] = vram[i + 1] = vram[i + 3] = 0;
        vram[i + 2] = 0x10;
    }
    return 1;
}

int nexus_v1_scene_init_platform_third_background(uint8_t *ram, size_t size,
    int verified, uint8_t *vram, size_t vram_size)
{
    uint8_t registers[0x120] = {0};
    uint8_t *config;
    uint32_t priority;
    if (!ram || size != 0x100000U || !verified || !vram || vram_size != 0x80000U)
        return 0;
    priority = bus_long(ram + 0x4b954U);
    if (priority > 7U) return 0;
    config = ram + 0x80b90U;
    memset(config, 0, 9);
    config[0] = config[5] = 1;
    config[10] = config[11] = 0;
    for (unsigned i = 12; i < 28; i += 4) {
        config[i] = 0x25; config[i + 1] = 0xe6;
        config[i + 2] = config[i + 3] = 0;
    }
    memcpy(registers + 0x28U, ram + 0x952a0U, 0x28U);
    if (!nexus_v1_vdp2_normal_format_2(ram, size, verified, registers, sizeof(registers)))
        return 0;
    memcpy(ram + 0x952a0U, registers + 0x28U, 0x28U);
    ram[0x95299] |= 4U;
    if (!bus_word(ram + 0x97404U)) ram[0x97405] = 1;
    if (!nexus_v1_vdp2_scene_priority(ram, size, verified, 16, (uint8_t)priority))
        return 0;
    memset(vram + 0x64000U, 0, 64);
    for (unsigned i = 0x60000U; i < 0x64000U; i += 4) {
        vram[i] = vram[i + 1] = 0;
        vram[i + 2] = 0x32; vram[i + 3] = 0;
    }
    return 1;
}

int nexus_v1_scene_init_platform_fourth_background(uint8_t *ram, size_t size,
    int verified, uint8_t *vram, size_t vram_size)
{
    uint8_t registers[0x120] = {0};
    uint8_t *config;
    uint32_t priority;
    uint16_t color;
    if (!ram || size != 0x100000U || !verified || !vram || vram_size != 0x80000U)
        return 0;
    priority = bus_long(ram + 0x4b958U);
    if (priority > 7U) return 0;
    config = ram + 0x80bdcU;
    memset(config, 0, 9);
    config[0] = config[2] = config[8] = 1;
    config[10] = 0; config[11] = 0x2c;
    for (unsigned i = 12; i < 28; i += 4) {
        config[i] = 0x25; config[i + 1] = 0xe7;
        config[i + 2] = 0xc0; config[i + 3] = 0;
    }
    memcpy(registers + 0x28U, ram + 0x952a0U, 0x28U);
    if (!nexus_v1_vdp2_normal_format_3(ram, size, verified, registers, sizeof(registers)))
        return 0;
    memcpy(ram + 0x952a0U, registers + 0x28U, 0x28U);
    ram[0x95299] |= 8U;
    if (!bus_word(ram + 0x97404U)) ram[0x97405] = 1;
    if (!nexus_v1_vdp2_scene_priority(ram, size, verified, 32, (uint8_t)priority))
        return 0;
    memset(vram + 0x7c000U, 0, 0x1000U);
    memset(vram + 0x7e000U, 0, 32);
    /* 06084FBC copies eight cycle-pattern words from the source table. */
    memcpy(ram + 0x95288U, ram + 0x4b8f4U, 16);
    color = (uint16_t)((bus_word(ram + 0x9616eU) & 0xffc0U) | 0x15U);
    ram[0x9616e] = (uint8_t)(color >> 8);
    ram[0x9616f] = (uint8_t)color;
    ram[0x961a4] |= 0x80U;
    return 1;
}

int nexus_v1_scene_begin_platform_palette(uint8_t *ram, size_t size, int verified)
{
    if (!ram || size != 0x100000U || !verified) return 0;
    /* 06038528 clears display enable and unconditionally marks the shadow
     * dirty before calling 06086F52. */
    ram[0x95278] &= 0x7fU;
    ram[0x97404] = 0;
    ram[0x97405] = 1;
    return 1;
}

int nexus_v1_scene_platform_palette_requests(const uint8_t *ram, size_t size,
    int verified, Nexus_V1_PlatformPaletteRequest *requests, size_t capacity)
{
    size_t count = 0;
    if (!ram || size != 0x100000U || !verified || !requests) return -1;
    for (unsigned i = 0; i < 16; ++i)
        if (bus_word(ram + 0x488d2U + i * 2U)) ++count;
    if (capacity < count) return -1;
    count = 0;
    for (unsigned i = 0; i < 16; ++i) {
        uint32_t offset = 0x488d2U + i * 2U;
        if (!bus_word(ram + offset)) continue;
        requests[count].source_address = 0x06000000U + offset;
        requests[count].color_index = (uint16_t)(0x1f0U + i);
        ++count;
    }
    return (int)count;
}

int nexus_v1_scene_upload_platform_palette(const uint8_t *ram, size_t size,
    int verified, uint8_t *aperture, size_t aperture_size)
{
    Nexus_V1_PlatformPaletteRequest requests[16];
    int count;
    unsigned bank, mode, width;
    if (!ram || size != 0x100000U || !verified || !aperture || aperture_size != 0x3000U)
        return 0;
    count = nexus_v1_scene_platform_palette_requests(ram, size, verified, requests, 16);
    if (count < 0) return 0;
    /* 0608D848 with r4=32 extracts the high sprite palette bank bits. */
    bank = (bus_word(ram + 0x96168U) >> 12U) & 7U;
    mode = (bus_word(ram + 0x95286U) >> 12U) & 3U;
    width = mode == 2U ? 4U : 2U;
    /* SH-2 longword reads require alignment. Reject before changing output. */
    for (int i = 0; i < count; ++i) {
        size_t source = requests[i].source_address - 0x06000000U;
        size_t dest = bank * (width == 4U ? 0x400U : 0x200U) +
            requests[i].color_index * width;
        if ((source & (width - 1U)) || dest + width > aperture_size) return 0;
    }
    for (int i = 0; i < count; ++i) {
        size_t source = requests[i].source_address - 0x06000000U;
        size_t dest = bank * (width == 4U ? 0x400U : 0x200U) +
            requests[i].color_index * width;
        memcpy(aperture + dest, ram + source, width);
    }
    return 1;
}

int nexus_v1_scene_platform_framebuffer_interrupt(uint8_t *ram, size_t size,
    int verified, uint16_t edsr, Nexus_V1_PlatformFramebufferResult *result)
{
    Nexus_V1_PlatformFramebufferResult r = {0};
    if (!ram || size != 0x100000U || !verified || !result) return 0;
    int requested = bus_long(ram + 0x97434U) != 0;
    int pending = bus_long(ram + 0x97438U) != 0 && bus_long(ram + 0x967fcU) == 2U;
    if (!requested && !pending) return 0;
    if (bus_word(ram + 0x97424U) == 2U && (requested || pending)) {
        /* 06087042..060870F0 resumes the saved operation when the
         * VDP1 end flag arrives, including on a later interrupt. */
        if (bus_long(ram + 0x9747cU) && !(edsr & 2U)) {
            memset(ram + 0x97438U, 0, 4);
            ram[0x9743b] = 1;
            ram[0x967fc] = ram[0x967fd] = ram[0x967fe] = 0;
            ram[0x967ff] = 2;
        } else {
            memset(ram + 0x967fcU, 0, 4);
            memset(ram + 0x97438U, 0, 4);
            r.control_written = 1;
            r.control_word = (uint16_t)(bus_word(ram + 0x972beU) | 3U);
        }
        memset(ram + 0x97434U, 0, 4);
        *result = r;
        return 1;
    }
    if (bus_word(ram + 0x97424U) != 0 || !bus_long(ram + 0x97434U)) return 0;
    /* 0608700C selects operation 4 in mode zero. The pending operation
     * completes at 0608707E..060870F0. */
    memset(ram + 0x967fcU, 0, 4);
    if (bus_word(ram + 0x972c0U)) {
        r.control_written = 1;
        r.control_word = (uint16_t)(bus_word(ram + 0x972beU) |
            ((edsr & 2U) ? 0x0cU : 0x08U));
    } else {
        memset(ram + 0x97438U, 0, 4);
    }
    memset(ram + 0x97434U, 0, 4);
    *result = r;
    return 1;
}

int nexus_v1_scene_platform_advance(Nexus_V1_PlatformPhase *phase,
    uint8_t *ram, size_t size, int verified, uint8_t *vram, size_t vram_size,
    uint16_t *system_control, uint8_t *aperture, size_t aperture_size)
{
    int wait;
    if (!phase || !ram || size != 0x100000U || !verified || !vram ||
        vram_size != 0x80000U || !system_control || !aperture ||
        aperture_size != 0x3000U) return 0;
    for (;;) {
        switch (*phase) {
        case NEXUS_PLATFORM_START:
            /* Check all source priorities before changing the platform state. */
            for (unsigned i = 0; i < 4; ++i)
                if (bus_long(ram + 0x4b94cU + i * 4U) > 7U) return 0;
            if (!nexus_v1_scene_init_platform(ram, size, verified, vram, vram_size,
                    system_control) ||
                !nexus_v1_vdp2_scene_init_platform_configs(ram, size, verified) ||
                !nexus_v1_scene_init_platform_first_background(ram, size, verified,
                    vram, vram_size)) return 0;
            *phase = NEXUS_PLATFORM_WAIT_FIRST;
            wait = nexus_v1_scene_request_framebuffer(ram, size, verified);
            break;
        case NEXUS_PLATFORM_WAIT_FIRST:
            wait = nexus_v1_scene_poll_framebuffer(ram, size, verified);
            if (wait != 1) return wait;
            if (!nexus_v1_scene_init_platform_second_background(ram, size, verified,
                    vram, vram_size)) return 0;
            *phase = NEXUS_PLATFORM_WAIT_SECOND;
            wait = nexus_v1_scene_request_framebuffer(ram, size, verified);
            break;
        case NEXUS_PLATFORM_WAIT_SECOND:
            wait = nexus_v1_scene_poll_framebuffer(ram, size, verified);
            if (wait != 1) return wait;
            if (!nexus_v1_scene_init_platform_third_background(ram, size, verified,
                    vram, vram_size) ||
                !nexus_v1_scene_init_platform_fourth_background(ram, size, verified,
                    vram, vram_size) ||
                !nexus_v1_vdp2_scene_init_platform_color_selections(ram, size, verified) ||
                !nexus_v1_scene_init_platform_interrupts(ram, size, verified,
                    vram, vram_size) ||
                !nexus_v1_scene_begin_platform_palette(ram, size, verified)) return 0;
            *phase = NEXUS_PLATFORM_WAIT_PALETTE;
            wait = nexus_v1_scene_request_framebuffer(ram, size, verified);
            break;
        case NEXUS_PLATFORM_WAIT_PALETTE:
            wait = nexus_v1_scene_poll_framebuffer(ram, size, verified);
            if (wait != 1) return wait;
            if (!nexus_v1_scene_upload_platform_palette(ram, size, verified,
                    aperture, aperture_size)) return 0;
            if (!nexus_v1_scene_load_platform_command_texture(ram, size, verified,
                    vram, vram_size)) return 0;
            /* 060385F6 enables display and requests another framebuffer wait. */
            ram[0x95278] |= 0x80U;
            ram[0x97404] = 0; ram[0x97405] = 1;
            *phase = NEXUS_PLATFORM_WAIT_DISPLAY;
            wait = nexus_v1_scene_request_framebuffer(ram, size, verified);
            break;
        case NEXUS_PLATFORM_WAIT_DISPLAY:
            wait = nexus_v1_scene_poll_framebuffer(ram, size, verified);
            if (wait != 1) return wait;
            if (!nexus_v1_scene_init_platform_command_buffer(ram, size, verified,
                    vram, vram_size)) return 0;
            *phase = NEXUS_PLATFORM_COMMAND_BUFFER_READY;
            continue;
        case NEXUS_PLATFORM_COMMAND_BUFFER_READY:
            if (!nexus_v1_scene_prepare_platform_tail(ram, size, verified)) return 0;
            *phase = NEXUS_PLATFORM_WAIT_TAIL;
            wait = nexus_v1_scene_request_framebuffer(ram, size, verified);
            break;
        case NEXUS_PLATFORM_WAIT_TAIL:
            wait = nexus_v1_scene_poll_framebuffer(ram, size, verified);
            if (wait != 1) return wait;
            if (!nexus_v1_vdp2_scene_platform_tail_color(ram, size, verified)) return 0;
            *phase = NEXUS_PLATFORM_TAIL_COLOR_READY;
            return 1;
        case NEXUS_PLATFORM_TAIL_COLOR_READY:
            return 1;
        default:
            return 0;
        }
        if (wait != 1) return wait;
    }
}

int nexus_v1_scene_load_platform_command_texture(uint8_t *ram, size_t size,
    int verified, uint8_t *vram, size_t vram_size)
{
    Nexus_V1_Prs3Header header;
    Nexus_V1_Prs3DecodeResult decoded;
    uint8_t pixels[0x1000];
    uint64_t hash = UINT64_C(14695981039346656037);
    if (!ram || size != 0x100000U || !verified || !vram || vram_size != 0x80000U)
        return 0;
    /* 060488F4 is the embedded PRS3 resource used at 060385AE. */
    const uint8_t *source = ram + 0x488f4U;
    for (unsigned i = 0; i < 0x3f5U; ++i) {
        hash ^= source[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0x5cabad5f46fa2d3e) ||
        !nexus_v1_prs3_parse_header(source, 0x3f5, &header) ||
        header.uncompressed_size != sizeof(pixels)) return 0;
    decoded = nexus_v1_prs3_decompress(header.stream, (int)header.compressed_size,
        pixels, sizeof(pixels), sizeof(pixels));
    if (!decoded.success) return 0;
    /* 060385D8..060385F2 copies the decoded data, clears the back
     * screen area, then initializes the interrupt back table. */
    memcpy(vram + 0x7e000U, pixels, sizeof(pixels));
    memset(vram + 0x7c000U, 0, 0x1000U);
    for (unsigned i = 0x7c000U; i < 0x7d000U; i += 2U) {
        vram[i] = 0x0f;
        vram[i + 1U] = 0;
    }
    memset(ram + 0x7967cU, 0, 4);
    ram[0x79680] = ram[0x79681] = ram[0x79682] = 0;
    ram[0x79683] = 1;
    return 1;
}

int nexus_v1_scene_init_platform_command_buffer(uint8_t *ram, size_t size,
    int verified, uint8_t *vram, size_t vram_size)
{
    if (!ram || size != 0x100000U || !verified || !vram || vram_size != 0x80000U)
        return 0;
    /* 06084034 ignores a non-unit command count when it differs from
     * the configured count. 06038C02 supplies 0xE0 zeroed words. */
    if (bus_word(ram + 0x97408U) != 0xe0U) return 1;
    memset(vram + 0x7f000U, 0, 0x1c0U);
    /* The address shadow includes the VDP1 VRAM offset and its dirty bit. */
    ram[0x95324] = 0x80; ram[0x95325] = 0x03;
    ram[0x95326] = 0xf8; ram[0x95327] = 0x00;
    if (!bus_word(ram + 0x97404U)) ram[0x97405] = 1;
    return 1;
}

static uint64_t fixed_resource_hash(const uint8_t *data, size_t size)
{
    uint64_t hash = UINT64_C(14695981039346656037);
    for (size_t i = 0; i < size; ++i) {
        hash ^= data[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}

static int separate_ranges(const uint8_t *a, size_t an, const uint8_t *b, size_t bn)
{
    uintptr_t x = (uintptr_t)a, y = (uintptr_t)b;
    return a && b && (x <= y ? y - x >= an : x - y >= bn);
}

int nexus_v1_scene_load_fixed_resources(uint8_t *high, size_t high_size,
    uint8_t *low, size_t low_size, uint32_t high_address, uint32_t low_address,
    const uint8_t *rhi, size_t rhi_size, const uint8_t *rlow, size_t rlow_size,
    int verified)
{
    if (!verified || high_size != 0x100000U || low_size != 0x100000U ||
        rhi_size != 5448U || rlow_size != 72332U ||
        high_address < 0x06000000U || high_address > 0x06100000U - rhi_size ||
        low_address < 0x00200000U || low_address > 0x00300000U - rlow_size ||
        ((high_address | low_address) & 3U) ||
        !separate_ranges(high, high_size, low, low_size) ||
        !separate_ranges(rhi, rhi_size, high, high_size) ||
        !separate_ranges(rhi, rhi_size, low, low_size) ||
        !separate_ranges(rlow, rlow_size, high, high_size) ||
        !separate_ranges(rlow, rlow_size, low, low_size) ||
        fixed_resource_hash(rhi, rhi_size) != UINT64_C(0xa5df99c72356897a) ||
        fixed_resource_hash(rlow, rlow_size) != UINT64_C(0x502ca7bf4563457b)) return 0;
    size_t hi = high_address - 0x06000000U, lo = low_address - 0x00200000U;
    /* The high allocation must not overwrite the resource directory slots. */
    if (hi < 0x798dcU && hi + rhi_size > 0x798c4U) return 0;
    memcpy(high + hi, rhi, rhi_size);
    memcpy(low + lo, rlow, rlow_size);
    /* 0602854E stores the allocation flag in the RES* header. */
    high[hi + 11U] = 1;
    const uint32_t addresses[2] = {high_address, low_address};
    for (unsigned i = 0; i < 2; ++i) {
        uint8_t *p = high + 0x798c4U + i * 4U;
        p[0] = (uint8_t)(addresses[i] >> 24);
        p[1] = (uint8_t)(addresses[i] >> 16);
        p[2] = (uint8_t)(addresses[i] >> 8);
        p[3] = (uint8_t)addresses[i];
    }
    return 1;
}

int nexus_v1_scene_allocate_fixed_resources(uint8_t *high, size_t high_size,
    uint8_t *low, size_t low_size, const uint8_t *rhi, size_t rhi_size,
    const uint8_t *rlow, size_t rlow_size, int verified)
{
    if (!verified || high_size != 0x100000U || low_size != 0x100000U ||
        !separate_ranges(high, high_size, low, low_size) ||
        !separate_ranges(rhi, rhi_size, high, high_size) ||
        !separate_ranges(rhi, rhi_size, low, low_size) ||
        !separate_ranges(rlow, rlow_size, high, high_size) ||
        !separate_ranges(rlow, rlow_size, low, low_size) ||
        rhi_size != 5448U || rlow_size != 72332U) return 0;
    uint8_t *staged = malloc(high_size + low_size);
    if (!staged) return 0;
    uint8_t *sh = staged, *sl = staged + high_size;
    memcpy(sh, high, high_size);
    memcpy(sl, low, low_size);
    /* 06028420 selects arena one for RHIFIX. 06028394 selects arena
     * zero for RLOWFIX. Each allocator includes its own eight-byte header. */
    uint32_t ha = nexus_v1_memory_arena_allocate(sl, low_size, sh, high_size, 1, (uint32_t)rhi_size);
    uint32_t la = nexus_v1_memory_arena_allocate(sl, low_size, sh, high_size, 0, (uint32_t)rlow_size);
    int ok = ha && la && nexus_v1_scene_load_fixed_resources(sh, high_size, sl, low_size,
        ha, la, rhi, rhi_size, rlow, rlow_size, verified);
    if (ok) {
        memcpy(high, sh, high_size);
        memcpy(low, sl, low_size);
    }
    free(staged);
    return ok;
}

int nexus_v1_scene_bootstrap_begin(uint8_t *high, size_t high_size,
    uint8_t *low, size_t low_size, uint32_t low_arena_base,
    const uint8_t *dm, size_t dm_size, const uint8_t *rhi, size_t rhi_size,
    const uint8_t *rlow, size_t rlow_size)
{
    if (high_size != 0x100000U || low_size != 0x100000U ||
        !separate_ranges(high, high_size, low, low_size) ||
        !separate_ranges(dm, dm_size, high, high_size) ||
        !separate_ranges(dm, dm_size, low, low_size) ||
        !separate_ranges(rhi, rhi_size, high, high_size) ||
        !separate_ranges(rhi, rhi_size, low, low_size) ||
        !separate_ranges(rlow, rlow_size, high, high_size) ||
        !separate_ranges(rlow, rlow_size, low, low_size)) return 0;
    uint8_t *staged = malloc(high_size + low_size);
    if (!staged) return 0;
    uint8_t *sh = staged, *sl = staged + high_size;
    memcpy(sh, high, high_size);
    memcpy(sl, low, low_size);
    /* 06011620 supplies the two arena sizes to 060281C2. */
    int ok = nexus_v1_title_initial_boot_program(dm, dm_size, sh, high_size) &&
        nexus_v1_vdp2_scene_init_shadow(sh, high_size, 1) &&
        nexus_v1_memory_arenas_initialize(sl, low_size, sh, high_size,
            low_arena_base, 0x48000U, 0x060a0000U, 0x28000U) &&
        nexus_v1_scene_allocate_fixed_resources(sh, high_size, sl, low_size,
            rhi, rhi_size, rlow, rlow_size, 1);
    if (ok) {
        memcpy(high, sh, high_size);
        memcpy(low, sl, low_size);
    }
    free(staged);
    return ok;
}

int nexus_v1_scene_bootstrap_advance(Nexus_V1_PlatformPhase *phase,
    uint8_t *high, size_t high_size, const uint8_t *low, size_t low_size,
    uint8_t *vram, size_t vram_size, uint16_t *system_control,
    uint8_t *aperture, size_t aperture_size)
{
    if (!phase || high_size != 0x100000U || low_size != 0x100000U ||
        !separate_ranges(high, high_size, low, low_size)) return 0;
    if (*phase == NEXUS_PLATFORM_BOOTSTRAP_READY) return 1;
    if (*phase == NEXUS_PLATFORM_WAIT_CD_STATUS) return 3;
    if (*phase == NEXUS_PLATFORM_WAIT_TITLE_POOL) return 4;
    if (*phase == NEXUS_PLATFORM_WAIT_TITLE_VBLANK) return 5;
    if (*phase == NEXUS_PLATFORM_TITLE_VBLANK_READY) return 6;
    if (*phase == NEXUS_PLATFORM_WAIT_TITLE_VIDEO) {
        int wait = nexus_v1_scene_poll_framebuffer(high, high_size, 1);
        if (wait != 1) return wait;
        *phase = NEXUS_PLATFORM_BOOTSTRAP_READY;
        return 1;
    }
    if (*phase == NEXUS_PLATFORM_WAIT_NBG3) {
        int wait = nexus_v1_scene_poll_framebuffer(high, high_size, 1);
        if (wait != 1) return wait;
        if (!nexus_v1_scene_bind_platform_text_tables(high, high_size, low, low_size, 1))
            return 0;
        *phase = NEXUS_PLATFORM_WAIT_CD_STATUS;
        return 3;
    }
    if (*phase >= NEXUS_PLATFORM_WAIT_NBG0_DISABLED &&
        *phase <= NEXUS_PLATFORM_WAIT_NBG2_DISABLED) {
        int wait = nexus_v1_scene_poll_framebuffer(high, high_size, 1);
        if (wait != 1) return wait;
        if (*phase == NEXUS_PLATFORM_WAIT_NBG2_DISABLED) {
            if (!nexus_v1_scene_reset_platform_sprite_window(high, high_size, 1)) return 0;
            *phase = NEXUS_PLATFORM_WAIT_TITLE_POOL;
            return 4;
        }
        unsigned next = *phase == NEXUS_PLATFORM_WAIT_NBG0_DISABLED ? 1U : 2U;
        if (!nexus_v1_scene_disable_platform_background(high, high_size, 1, next)) return 0;
        *phase = next == 1U ? NEXUS_PLATFORM_WAIT_NBG1_DISABLED : NEXUS_PLATFORM_WAIT_NBG2_DISABLED;
        return nexus_v1_scene_request_framebuffer(high, high_size, 1);
    }
    if (*phase == NEXUS_PLATFORM_PALETTES_BOUND) return 0;
    int result = nexus_v1_scene_platform_advance(phase, high, high_size, 1,
        vram, vram_size, system_control, aperture, aperture_size);
    if (result != 1) return result;
    if (*phase != NEXUS_PLATFORM_TAIL_COLOR_READY ||
        !nexus_v1_scene_bind_platform_palettes(high, high_size, low, low_size, 1)) return 0;
    *phase = NEXUS_PLATFORM_PALETTES_BOUND;
    if (!nexus_v1_scene_disable_platform_nbg3(high, high_size, 1)) return 0;
    *phase = NEXUS_PLATFORM_WAIT_NBG3;
    return nexus_v1_scene_request_framebuffer(high, high_size, 1);
}

int nexus_v1_scene_resource_lookup(const uint8_t *high, size_t high_size,
    const uint8_t *low, size_t low_size, unsigned table_index, uint32_t tag,
    uint32_t entry_index, uint32_t *address)
{
    if (!high || !low || high_size != 0x100000U || low_size != 0x100000U ||
        table_index >= 6U || !address) return 0;
    uint32_t base = bus_long(high + 0x798c4U + table_index * 4U);
    uint32_t bank;
    const uint8_t *memory;
    if (base >= 0x06000000U && base <= 0x060ffffcU) {
        bank = 0x06000000U; memory = high;
    } else if (base >= 0x00200000U && base <= 0x002ffffcU) {
        bank = 0x00200000U; memory = low;
    } else return 0;
    if (base & 3U) return 0;
    size_t cursor = (size_t)(base - bank) + 12U;
    while (cursor <= 0x100000U - 12U) {
        uint32_t current = bus_long(memory + cursor);
        if (current == UINT32_C(0x4c415354)) return 0;
        if (current == tag && bus_long(memory + cursor + 4U) == entry_index) {
            uint32_t relative = bus_long(memory + cursor + 8U);
            size_t remaining = 0x100000U - (base - bank);
            if (relative > remaining || remaining - relative < 8U) return 0;
            *address = base + relative + 8U;
            return 1;
        }
        cursor += 12U;
    }
    return 0;
}

int nexus_v1_scene_bootstrap_title_pool(Nexus_V1_PlatformPhase *phase,
    uint8_t *high, size_t size, const uint8_t *dm, size_t dm_size,
    uint8_t *vdp1, size_t vdp1_size, uint8_t *registers, size_t registers_size)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    if (!phase || *phase != NEXUS_PLATFORM_WAIT_TITLE_POOL || !high ||
        size != 0x100000U || !dm || dm_size != 555144U || !vdp1 ||
        vdp1_size != 0x80000U || !registers || registers_size < 12U ||
        !separate_ranges(high, size, registers, 12) ||
        !separate_ranges(vdp1, vdp1_size, registers, 12) ||
        !separate_ranges(dm, dm_size, registers, 12) ||
        !separate_ranges(dm, dm_size, high, size) ||
        !separate_ranges(dm, dm_size, vdp1, vdp1_size) ||
        !separate_ranges(high, size, vdp1, vdp1_size)) return 0;
    for (size_t i = 0; i < dm_size; ++i) {
        hash ^= dm[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0x8d82bb551f4c5b67)) return 0;
    /* 0601166E calls the pool initializer with the VDP1 bus base. */
    uint8_t previous[4];
    memcpy(previous, high + 0x95200, sizeof(previous));
    high[0x95200] = 0x25; high[0x95201] = 0xc0;
    high[0x95202] = high[0x95203] = 0;
    if (!nexus_v1_scene_title_pool_layout_initialize(dm, dm_size, high, size, 1)) {
        memcpy(high + 0x95200, previous, sizeof(previous));
        return 0;
    }
    if (!nexus_v1_scene_title_pool_prepare_tables(high, size, vdp1, vdp1_size, 1) ||
        !nexus_v1_scene_title_pool_video_initialize(high, size, vdp1, vdp1_size,
            registers, registers_size))
        return 0;
    /* 06011676 clears the counter and waits for the interrupt handler. */
    memset(high + 0x4b984U, 0, 4);
    *phase = NEXUS_PLATFORM_WAIT_TITLE_VBLANK;
    return 1;
}

int nexus_v1_scene_bootstrap_title_vblank(Nexus_V1_PlatformPhase *phase,
    uint8_t *high, size_t size, uint32_t counter)
{
    if (!phase || *phase != NEXUS_PLATFORM_WAIT_TITLE_VBLANK ||
        !high || size != 0x100000U) return 0;
    if (!counter) return 5;
    high[0x4b984] = (uint8_t)(counter >> 24);
    high[0x4b985] = (uint8_t)(counter >> 16);
    high[0x4b986] = (uint8_t)(counter >> 8);
    high[0x4b987] = (uint8_t)counter;
    *phase = NEXUS_PLATFORM_TITLE_VBLANK_READY;
    return 1;
}

static void title_framebuffer_bounds(uint8_t *high, uint8_t *registers, uint16_t erase)
{
    uint16_t last = (uint16_t)(bus_word(high + 0x972b6U) - 1U);
    uint16_t tail = (uint16_t)(bus_word(high + 0x972baU) - 1U);
    uint16_t width = (uint16_t)(((uint32_t)((uint16_t)(last + 1U) >> 3U) << 9U) + tail);
    memset(high + 0x97480U, 0, 14);
    high[0x97482] = registers[10] = (uint8_t)(width >> 8);
    high[0x97483] = registers[11] = (uint8_t)width;
    high[0x97484] = registers[6] = (uint8_t)(erase >> 8);
    high[0x97485] = registers[7] = (uint8_t)erase;
    registers[8] = registers[9] = 0;
    high[0x9748a] = (uint8_t)(last >> 8); high[0x9748b] = (uint8_t)last;
    high[0x9748c] = (uint8_t)(tail >> 8); high[0x9748d] = (uint8_t)tail;
}

int nexus_v1_scene_title_pool_video_initialize(uint8_t *high, size_t size,
    uint8_t *vdp1, size_t vdp1_size, uint8_t *registers, size_t registers_size)
{
    uint16_t tvmr;
    if (!high || size != 0x100000U || !vdp1 || vdp1_size != 0x80000U ||
        !registers || registers_size < 12U || !separate_ranges(high, size, vdp1, vdp1_size) ||
        !separate_ranges(high, size, registers, 12) ||
        !separate_ranges(vdp1, vdp1_size, registers, 12)) return 0;
    /* 060830A8 invokes 0608D388 and later 0608329C(8000). */
    high[0x972be] = high[0x972bf] = 0;
    if (!nexus_v1_scene_platform_tvmr(high, size, 1, 0, 0, 0, &tvmr)) return 0;
    registers[0] = 0; registers[1] = (uint8_t)tvmr;
    registers[2] = registers[3] = 0;
    registers[4] = 0; registers[5] = 2;
    title_framebuffer_bounds(high, registers, 0x8000U);
    vdp1[0] = 0x80; vdp1[1] = 0;
    memcpy(high + 0x951c0U, high + 0x951d4U, 4);
    high[0x9524c] = 0x80; high[0x9524d] = 0;
    high[0x9747c] = high[0x9747d] = high[0x9747e] = 0;
    high[0x9747f] = 1;
    return 1;
}

int nexus_v1_scene_bootstrap_title_video(Nexus_V1_PlatformPhase *phase,
    uint8_t *high, size_t size, uint8_t *registers, size_t registers_size)
{
    uint16_t tvmr, framebuffer;
    if (!phase || *phase != NEXUS_PLATFORM_TITLE_VBLANK_READY || !high ||
        size != 0x100000U || !registers || registers_size < 12U ||
        !separate_ranges(high, size, registers, 12)) return 0;
    /* 06011682 calls 06083282, 0608329C(0), then 06083288(-1). */
    if (!nexus_v1_scene_platform_tvmr(high, size, 1, 0, 0, 0, &tvmr)) return 0;
    registers[0] = 0; registers[1] = (uint8_t)tvmr;
    title_framebuffer_bounds(high, registers, 0);
    high[0x9524c] = high[0x9524d] = 0;
    high[0x9524e] = high[0x9524f] = 0xff;
    high[0x97424] = 0; high[0x97425] = 2;
    memset(high + 0x97428U, 0, 4);
    high[0x9742c] = high[0x9742d] = 0;
    high[0x9742e] = high[0x9742f] = 0xff;
    framebuffer = bus_word(high + 0x972beU) | 3U;
    registers[2] = (uint8_t)(framebuffer >> 8);
    registers[3] = (uint8_t)framebuffer;
    memset(high + 0x4be1cU, 0, 4);
    memset(high + 0x4be24U, 0, 4);
    if (!nexus_v1_scene_disable_platform_nbg3(high, size, 1)) return 0;
    *phase = NEXUS_PLATFORM_WAIT_TITLE_VIDEO;
    return nexus_v1_scene_request_framebuffer(high, size, 1);
}

int nexus_v1_scene_platform_tvmr(uint8_t *high, size_t size, int verified,
    uint16_t mode, uint16_t clock_index, uint16_t double_clock,
    uint16_t *tvmr_write)
{
    if (!high || size != 0x100000U || !verified || !tvmr_write) return 0;
    unsigned index = clock_index <= 7U ? clock_index : 0U;
    uint16_t first = bus_word(high + 0x97490U + index * 4U);
    uint16_t second = bus_word(high + 0x97492U + index * 4U);
    uint32_t first_long = (first & 0x8000U) ? 0xffff0000U | first : first;
    uint32_t second_long = (second & 0x8000U) ? 0xffff0000U | second : second;
    if (double_clock == 1U) second_long <<= 1U;
    *tvmr_write = mode & 7U;
    high[0x972bc] = 0; high[0x972bd] = (uint8_t)*tvmr_write;
    for (unsigned i = 0; i < 4; ++i) {
        high[0x972b4U + i] = (uint8_t)(first_long >> (24U - i * 8U));
        high[0x972b8U + i] = (uint8_t)(second_long >> (24U - i * 8U));
    }
    high[0x9748e] = 0;
    high[0x9748f] = mode == 1U || mode == 3U;
    high[0x972c0] = 0; high[0x972c1] = double_clock ? 8 : 0;
    high[0x972c2] = high[0x972c3] = 0;
    return 1;
}

int nexus_v1_scene_reset_platform_sprite_window(uint8_t *high, size_t size, int verified)
{
    if (!high || size != 0x100000U || !verified) return 0;
    /* 06011664 calls 06038A24(0,0,0). Its 06087138 mask is 011C,
     * setting the control bits, clearing their paired fields and
     * marking the sprite shadow dirty. */
    high[0x96193] |= 0x47U;
    high[0x96195] &= (uint8_t)~0x47U;
    memset(high + 0x96196U, 0, 6);
    high[0x961a4] |= 4U;
    return 1;
}

int nexus_v1_scene_bootstrap_cd_complete(Nexus_V1_PlatformPhase *phase,
    uint8_t *high, size_t size, int32_t first_status, int32_t second_status,
    Nexus_V1_PlatformCdStatus *result)
{
    if (!phase || *phase != NEXUS_PLATFORM_WAIT_CD_STATUS || !high ||
        size != 0x100000U || !result || bus_long(high + 0x4b958U) > 7U) return 0;
    if (!nexus_v1_scene_platform_cd_status(high, size, 1, first_status, second_status, result) ||
        !nexus_v1_scene_enable_platform_nbg3(high, size, 1) ||
        !nexus_v1_scene_disable_platform_background(high, size, 1, 0)) return 0;
    *phase = NEXUS_PLATFORM_WAIT_NBG0_DISABLED;
    return nexus_v1_scene_request_framebuffer(high, size, 1);
}

int nexus_v1_scene_platform_cd_status(uint8_t *high, size_t size, int verified,
    int32_t first_status, int32_t second_status, Nexus_V1_PlatformCdStatus *result)
{
    if (!high || size != 0x100000U || !verified || !result) return 0;
    /* 0601E780 reports the first error and classifies the second status.
     * CD driver commands and their hardware effects belong to the caller. */
    result->first_status_error = first_status != 0;
    result->retry_required = second_status != 6 && second_status != 7 && second_status != 10;
    high[0x79210] = high[0x79211] = 0xff;
    high[0x79217] = 0x14;
    high[0x7921c] = high[0x7921d] = high[0x7921e] = 0;
    high[0x7921f] = (uint8_t)result->retry_required;
    return 1;
}

int nexus_v1_scene_bind_platform_text_tables(uint8_t *high, size_t high_size,
    const uint8_t *low, size_t low_size, int verified)
{
    uint32_t text[5], table;
    if (!verified || !high || !low || high_size != 0x100000U || low_size != 0x100000U ||
        !separate_ranges(high, high_size, low, low_size)) return 0;
    for (unsigned i = 0; i < 5; ++i)
        if (!nexus_v1_scene_resource_lookup(high, high_size, low, low_size, 1,
                UINT32_C(0x54455854), i, &text[i])) return 0;
    if (!nexus_v1_scene_resource_lookup(high, high_size, low, low_size, 1,
            UINT32_C(0x5441424c), 0, &table)) return 0;
    for (unsigned i = 0; i < 5; ++i) {
        uint8_t *p = high + 0x80c98U + i * 4U;
        p[0] = (uint8_t)(text[i] >> 24); p[1] = (uint8_t)(text[i] >> 16);
        p[2] = (uint8_t)(text[i] >> 8); p[3] = (uint8_t)text[i];
    }
    uint8_t *p = high + 0x80cc0U;
    p[0] = (uint8_t)(table >> 24); p[1] = (uint8_t)(table >> 16);
    p[2] = (uint8_t)(table >> 8); p[3] = (uint8_t)table;
    high[0x80cbc] = 0x06; high[0x80cbd] = 0x08;
    high[0x80cbe] = 0x0c; high[0x80cbf] = 0xac;
    /* 06039738 initializes the text display descriptor. Preserve its
     * unrelated word at offset six. */
    memset(high + 0x80cacU, 0, 6);
    memset(high + 0x80cb4U, 0, 4);
    high[0x80cb1] = 12;
    high[0x80cb8] = 1; high[0x80cb9] = 0x3f;
    high[0x80cba] = 0; high[0x80cbb] = 0xdf;
    return 1;
}

int nexus_v1_scene_bind_platform_palettes(uint8_t *high, size_t high_size,
    const uint8_t *low, size_t low_size, int verified)
{
    uint32_t first, second;
    if (!verified || !nexus_v1_scene_resource_lookup(high, high_size, low, low_size,
            1, UINT32_C(0x50414c54), 0, &first) ||
        !nexus_v1_scene_resource_lookup(high, high_size, low, low_size,
            0, UINT32_C(0x50414c54), 1, &second)) return 0;
    /* 06037FD8..06038012 stores the resolved records and clears
     * the 12-byte work area before returning. */
    const uint32_t addresses[2] = {first, second};
    for (unsigned i = 0; i < 2; ++i) {
        uint8_t *p = high + 0x80c78U + 4U * i;
        p[0] = (uint8_t)(addresses[i] >> 24);
        p[1] = (uint8_t)(addresses[i] >> 16);
        p[2] = (uint8_t)(addresses[i] >> 8);
        p[3] = (uint8_t)addresses[i];
    }
    memset(high + 0x80ae4U, 0, 12);
    return 1;
}

int nexus_v1_scene_disable_platform_nbg3(uint8_t *ram, size_t size, int verified)
{
    uint8_t registers[0x120] = {0};
    if (!ram || size != 0x100000U || !verified) return 0;
    /* 060387F4 disables the existing NBG3 configuration and sets its
     * priority to zero. 060388A0 then requests the framebuffer wait. */
    ram[0x80bdc] = 0;
    memcpy(registers + 0x28U, ram + 0x952a0U, 0x28U);
    if (!nexus_v1_vdp2_normal_format_3(ram, size, verified, registers, sizeof(registers)))
        return 0;
    memcpy(ram + 0x952a0U, registers + 0x28U, 0x28U);
    ram[0x95299] &= (uint8_t)~8U;
    if (!nexus_v1_vdp2_scene_priority(ram, size, verified, 0x20U, 0)) return 0;
    ram[0x97404] = 0; ram[0x97405] = 1;
    return 1;
}

int nexus_v1_scene_disable_platform_background(uint8_t *ram, size_t size,
    int verified, unsigned layer)
{
    uint8_t registers[0x120] = {0};
    static const unsigned masks[] = {4, 8, 16};
    if (!ram || size != 0x100000U || !verified || layer > 2U) return 0;
    ram[0x80af8U + layer * 0x4cU] = 0;
    memcpy(registers + 0x28U, ram + 0x952a0U, 0x28U);
    int ok = layer == 0 ? nexus_v1_vdp2_normal_format_0(ram, size, verified, registers, sizeof(registers)) :
             layer == 1 ? nexus_v1_vdp2_normal_format_1(ram, size, verified, registers, sizeof(registers)) :
                          nexus_v1_vdp2_normal_format_2(ram, size, verified, registers, sizeof(registers));
    if (!ok || (layer < 2 && !nexus_v1_vdp2_normal_maps(ram, size, verified,
            layer, registers, sizeof(registers)))) return 0;
    memcpy(ram + 0x952a0U, registers + 0x28U, 0x28U);
    ram[0x95299] &= (uint8_t)~(1U << layer);
    if (layer == 0) {
        ram[0x82ea8] = ram[0x82ea9] = 0;
        ram[0x82eaa] = 4; ram[0x82eab] = 0x4e;
    }
    if (!nexus_v1_vdp2_scene_priority(ram, size, verified, masks[layer], 0)) return 0;
    ram[0x97404] = 0; ram[0x97405] = 1;
    return 1;
}

int nexus_v1_scene_enable_platform_nbg3(uint8_t *ram, size_t size, int verified)
{
    uint8_t registers[0x120] = {0};
    uint32_t priority;
    if (!ram || size != 0x100000U || !verified) return 0;
    priority = bus_long(ram + 0x4b958U);
    if (priority > 7U) return 0;
    ram[0x80bdc] = 1;
    memcpy(registers + 0x28U, ram + 0x952a0U, 0x28U);
    if (!nexus_v1_vdp2_normal_format_3(ram, size, verified, registers, sizeof(registers)))
        return 0;
    memcpy(ram + 0x952a0U, registers + 0x28U, 0x28U);
    ram[0x95299] |= 8U;
    if (!bus_word(ram + 0x97404U)) ram[0x97405] = 1;
    return nexus_v1_vdp2_scene_priority(ram, size, verified, 0x20U, (uint8_t)priority);
}

int nexus_v1_scene_prepare_platform_tail(uint8_t *ram, size_t size, int verified)
{
    if (!ram || size != 0x100000U || !verified) return 0;
    /* 06087138(0, 0x8011C, 0xFF01, 0xFF01) updates the register shadow. */
    uint16_t a = (uint16_t)(bus_word(ram + 0x96192U) | 0x0067U);
    uint16_t b = (uint16_t)(bus_word(ram + 0x96194U) & 0xff98U);
    ram[0x96192] = (uint8_t)(a >> 8); ram[0x96193] = (uint8_t)a;
    ram[0x96194] = (uint8_t)(b >> 8); ram[0x96195] = (uint8_t)b;
    ram[0x96196] = ram[0x96198] = 0xffU;
    ram[0x96197] = ram[0x96199] = 1;
    ram[0x9619a] = 0xffU; ram[0x9619b] = 1;
    ram[0x961a4] |= 4U;
    memset(ram + 0x80c5cU, 0, 16);
    memset(ram + 0x80c6cU, 0, 4);
    ram[0x95278] |= 0x80U;
    ram[0x97404] = 0; ram[0x97405] = 1;
    return 1;
}

int nexus_v1_vdp2_scene_platform_tail_color(uint8_t *ram, size_t size, int verified)
{
    uint16_t color, control;
    if (!ram || size != 0x100000U || !verified) return 0;
    color = (uint16_t)((bus_word(ram + 0x96172U) & 0xfff3U) | 4U);
    ram[0x96172] = (uint8_t)(color >> 8);
    ram[0x96173] = (uint8_t)color;
    /* 06085E94(8,16), followed by the two sprite color selections. */
    control = (uint16_t)((bus_word(ram + 0x96170U) & 0xfcbfU) | 0x0142U);
    ram[0x96170] = (uint8_t)(control >> 8);
    ram[0x96171] = (uint8_t)control;
    ram[0x9618a] = 16;
    ram[0x961a4] |= 0x88U;
    return 1;
}

int nexus_v1_vdp2_scene_init_platform_color_selections(uint8_t *ram, size_t size,
    int verified)
{
    if (!ram || size != 0x100000U || !verified) return 0;
    /* 06085C94(5,16) selects the color mode. The four 06085E94
     * calls select the calculation modes and their ratio bytes. */
    ram[0x96164] = 5;
    uint16_t control = (uint16_t)((bus_word(ram + 0x96170U) & 0xfcbfU) | 0x0040U);
    ram[0x96170] = (uint8_t)(control >> 8);
    ram[0x96171] = (uint8_t)control;
    ram[0x96182] = 16;
    ram[0x96183] = 0;
    ram[0x96184] = ram[0x96185] = 16;
    ram[0x961a4] |= 0x90U;
    return 1;
}

int nexus_v1_scene_init_platform_interrupts(uint8_t *ram, size_t size,
    int verified, uint8_t *vram, size_t vram_size)
{
    if (!ram || size != 0x100000U || !verified || !vram || vram_size != 0x80000U)
        return 0;
    /* 06023BF2 and 06023E52 initialize the interrupt bookkeeping. */
    memset(ram + 0x79678U, 0, 0x14U);
    ram[0x7967b] = 1;
    ram[0x7968b] = 6;
    memset(ram + 0x79794U, 0, 8);
    ram[0x7979b] = 28;
    ram[0x79683] = 1;
    for (unsigned i = 0x7c000U; i < 0x7d000U; i += 2) {
        vram[i] = 0x0f; vram[i + 1] = 0;
    }
    return 1;
}

int nexus_v1_scene_request_framebuffer(uint8_t *ram, size_t size, int verified)
{
    if (!ram || size != 0x100000U || !verified) return 0;
    /* 06086F52 returns immediately when the system is disabled. */
    if (!bus_long(ram + 0x9742cU)) return 1;
    ram[0x97434] = ram[0x97435] = ram[0x97436] = 0;
    ram[0x97437] = 1;
    return 2;
}

int nexus_v1_scene_poll_framebuffer(const uint8_t *ram, size_t size, int verified)
{
    if (!ram || size != 0x100000U || !verified) return 0;
    return bus_long(ram + 0x97434U) || bus_long(ram + 0x97438U) ? 2 : 1;
}

int nexus_v1_vdp2_scene_registers_from_shadow(
    const uint8_t *ram, size_t ram_size, int scene_verified,
    uint8_t *registers, size_t registers_size)
{
    uint8_t staged[0x120];
    if (!ram || ram_size != 0x100000U || !scene_verified || !registers ||
        registers_size < sizeof(staged) ||
        ram[0x95274] != 0x25U || ram[0x95275] != 0xf8U ||
        ram[0x95276] != 0 || ram[0x95277] != 0 ||
        ram[0x9740c] != 0x25U || ram[0x9740d] != 0xf8U ||
        ram[0x9740e] != 0 || ram[0x9740f] != 0xe0U ||
        ram[0x97418] != 0x25U || ram[0x97419] != 0xf8U ||
        ram[0x9741a] != 1U || ram[0x9741b] != 0) return 0;
    memcpy(staged, registers, sizeof(staged));
    /* SH-2 060855f0..06085624 transfers the first register bank.
     * 06085770..060857f0 transfers the second bank. */
    memcpy(staged, ram + 0x95278U, 0x04U);
    memcpy(staged + 0x0eU, ram + 0x95286U, 0xd2U);
    memcpy(staged + 0xe0U, ram + 0x96164U, 0x1eU);
    memcpy(staged + 0x100U, ram + 0x96182U, 0x20U);
    memcpy(registers, staged, sizeof(staged));
    return 1;
}

int nexus_v1_vdp2_scene_registers_match_shadow(const uint8_t *ram, size_t ram_size,
    int verified, const uint8_t *registers, size_t registers_size)
{
    uint8_t expected[0x120];
    if (!registers || registers_size < sizeof(expected)) return 0;
    memcpy(expected, registers, sizeof(expected));
    return nexus_v1_vdp2_scene_registers_from_shadow(ram, ram_size, verified,
               expected, sizeof(expected)) && !memcmp(expected, registers, sizeof(expected));
}

int nexus_v1_vdp2_scene_project_normal_display(
    const uint8_t *ram, size_t ram_size, int verified, unsigned layer,
    int enabled, uint8_t *registers, size_t registers_size)
{
    uint32_t priority;
    uint16_t bgon;
    unsigned offset;
    const uint8_t *p;
    if (!ram || ram_size != 0x100000U || !verified || layer >= 4U ||
        (enabled != 0 && enabled != 1) || !registers || registers_size < 0x120U)
        return 0;
    /* 06038794 reads the configured priority at 0604b94c + 4*layer.
     * 060387f4 supplies zero to 06085b04 instead. */
    p = ram + 0x4b94cU + layer * 4U;
    priority = ((uint32_t)p[0] << 24U) | ((uint32_t)p[1] << 16U) |
               ((uint32_t)p[2] << 8U) | p[3];
    if (priority > 7U) return 0;
    if (!enabled) priority = 0;
    bgon = bus_word(registers + 0x20U);
    if (enabled) bgon |= (uint16_t)(1U << layer);
    else bgon &= (uint16_t)~(1U << layer);
    registers[0x20] = (uint8_t)(bgon >> 8U);
    registers[0x21] = (uint8_t)bgon;
    /* 06085b04 replaces the selected priority byte. */
    offset = 0xf8U + (layer ^ 1U);
    registers[offset] = (uint8_t)priority;
    return 1;
}

int nexus_v1_vdp2_scene_project_nbg0_format(
    const uint8_t *ram, size_t ram_size, int verified,
    uint8_t *registers, size_t registers_size)
{
    return nexus_v1_vdp2_normal_format_0(ram, ram_size, verified, registers, registers_size);
}

int nexus_v1_vdp2_scene_project_nbg1_format(
    const uint8_t *ram, size_t ram_size, int verified,
    uint8_t *registers, size_t registers_size)
{
    return nexus_v1_vdp2_normal_format_1(ram, ram_size, verified, registers, registers_size);
}

int nexus_v1_vdp2_scene_project_nbg2_format(
    const uint8_t *ram, size_t ram_size, int verified,
    uint8_t *registers, size_t registers_size)
{
    return nexus_v1_vdp2_normal_format_2(ram, ram_size, verified, registers, registers_size);
}

int nexus_v1_vdp2_scene_project_nbg3_format(
    const uint8_t *ram, size_t ram_size, int verified,
    uint8_t *registers, size_t registers_size)
{
    return nexus_v1_vdp2_normal_format_3(ram, ram_size, verified, registers, registers_size);
}

int nexus_v1_vdp2_scene_project_nbg01_maps(
    const uint8_t *ram, size_t ram_size, int verified, unsigned layer,
    uint8_t *registers, size_t registers_size)
{
    return nexus_v1_vdp2_normal_maps(ram, ram_size, verified, layer,
                                     registers, registers_size);
}

static uint32_t rgb555(uint16_t word)
{
    return UINT32_C(0xff000000) | ((uint32_t)(word & 31U) << 19U) |
        ((uint32_t)((word >> 5U) & 31U) << 11U) |
        ((uint32_t)((word >> 10U) & 31U) << 3U);
}

/* Ymir's normal color calculation operates on the expanded RGB channels. */
static uint32_t blend(uint16_t top, uint32_t below, unsigned ratio)
{
    uint32_t color = rgb555(top), result = UINT32_C(0xff000000);
    unsigned shift;
    for (shift = 0; shift <= 16U; shift += 8U) {
        unsigned a = (color >> shift) & 255U, b = (below >> shift) & 255U;
        result |= ((a * ratio + b * (32U - ratio)) >> 5U) << shift;
    }
    return result;
}

static uint32_t title_color_offset(uint32_t color, const uint8_t *registers, unsigned layer_bit)
{
    unsigned channel, base;
    uint32_t result = UINT32_C(0xff000000);
    if (!(bus_word(registers + 0x110U) & (1U << layer_bit))) return color;
    base = (bus_word(registers + 0x112U) & (1U << layer_bit)) ? 0x11aU : 0x114U;
    for (channel = 0; channel < 3U; ++channel) {
        unsigned raw = bus_word(registers + base + channel * 2U) & 0x1ffU;
        unsigned shift = 16U - channel * 8U;
        int value = (int)((color >> shift) & 255U) +
            ((raw & 0x100U) ? (int)raw - 512 : (int)raw);
        if (value < 0) value = 0;
        if (value > 255) value = 255;
        result |= (uint32_t)value << shift;
    }
    return result;
}

int nexus_v1_vdp2_scene_build_normal_rows(
    Nexus_V1_Vdp2YmirNbg0RowState *rows, size_t capacity,
    const uint8_t *line_registers, size_t register_stride, size_t line_count,
    unsigned layer)
{
    Nexus_V1_Vdp2YmirNbg0RowState pending[NEXUS_FB_H];
    uint32_t fraction_y = 0U;
    size_t y;
    unsigned start, bit;
    if (layer > 1U) return 0;
    start = layer ? 0x80U : 0x70U;
    bit = 1U << layer;
    if (!rows || !line_registers || capacity < NEXUS_FB_H ||
        line_count != NEXUS_FB_H || register_stride < 0x9cU ||
        register_stride > SIZE_MAX / line_count) return 0;
    for (y = 0U; y < line_count; ++y) {
        const uint8_t *r = line_registers + y * register_stride;
        Nexus_V1_Vdp2YmirNbg0RowState *row = &pending[y];
        uint16_t inc_h, inc_v;
        if (bus_word(r) != 0x8000U || !(bus_word(r + 0x20U) & bit) ||
            (bus_word(r + 0x22U) & bit) || (bus_word(r + 0x98U) & (0x000fU << (layer * 8U))))
            return 0;
        inc_h = ((bus_word(r + start + 8U) & 7U) << 8U) |
                (bus_word(r + start + 10U) >> 8U);
        inc_v = ((bus_word(r + start + 12U) & 7U) << 8U) |
                (bus_word(r + start + 14U) >> 8U);
        if (!inc_h || !inc_v) return 0;
        row->first_output_row = (unsigned)y; row->row_count = 1U;
        row->scroll_h_11_8 = ((uint32_t)(bus_word(r + start) & 0x07ffU) << 8U) |
                              (bus_word(r + start + 2U) >> 8U);
        row->scroll_v_11_8 = ((uint32_t)(bus_word(r + start + 4U) & 0x07ffU) << 8U) |
                              (bus_word(r + start + 6U) >> 8U);
        row->increment_h_8_8 = inc_h; row->increment_v_8_8 = inc_v;
        row->fractional_scroll_x_11_8 = 0U;
        row->fractional_scroll_y_11_8 = fraction_y;
        /* Ymir VDP2FinishLine advances using this line's vertical increment. */
        fraction_y += inc_v;
    }
    memcpy(rows, pending, sizeof(pending));
    return 1;
}

int nexus_v1_vdp2_scene_build_startup_rows(
    Nexus_V1_Vdp2YmirNbg0RowState *rows, size_t capacity,
    const uint8_t *line_registers, size_t register_stride, size_t line_count)
{
    return nexus_v1_vdp2_scene_build_normal_rows(rows, capacity, line_registers,
                                                register_stride, line_count, 0U);
}

int nexus_v1_vdp2_scene_build_nbg2_lines(Nexus_V1_Vdp2Nbg2LineState *lines,
    size_t capacity, const uint8_t *registers, size_t stride, size_t count)
{
    Nexus_V1_Vdp2Nbg2LineState pending[NEXUS_FB_H];
    size_t y;
    if (!lines || !registers || capacity < NEXUS_FB_H || count != NEXUS_FB_H ||
        stride < 0x94U || stride > SIZE_MAX / count) return 0;
    for (y = 0; y < count; ++y) {
        const uint8_t *r = registers + y * stride;
        uint16_t x = bus_word(r + 0x90U), v = bus_word(r + 0x92U);
        if (bus_word(r) != 0x8000U || !(bus_word(r + 0x20U) & 4U) ||
            (bus_word(r + 0x22U) & 4U) || (x & 0xf800U) || (v & 0xf800U)) return 0;
        pending[y].scroll_x = x;
        pending[y].scroll_y = v;
    }
    memcpy(lines, pending, sizeof(pending));
    return 1;
}

static int gameplay_fixed_registers_match(const uint8_t *frame, const uint8_t *line)
{
    unsigned offset;
    /* Scroll registers 0x70..0x93 are represented by the three line lanes.
     * Exclude counters and status registers before the rendering controls. */
    if (bus_word(frame) != bus_word(line) ||
        bus_word(frame + 0x0eU) != bus_word(line + 0x0eU)) return 0;
    for (offset = 0x20U; offset < 0x70U; offset += 2U)
        if (bus_word(frame + offset) != bus_word(line + offset)) return 0;
    for (offset = 0x98U; offset < 0x120U; offset += 2U)
        if (bus_word(frame + offset) != bus_word(line + offset)) return 0;
    return 1;
}

int nexus_v1_vdp2_scene_build_gameplay_scanlines(
    Nexus_V1_Vdp2YmirNbg0RowState *nbg0,
    Nexus_V1_Vdp2YmirNbg0RowState *nbg1,
    Nexus_V1_Vdp2Nbg2LineState *nbg2, size_t capacity,
    const uint8_t *frame_registers, size_t frame_registers_size,
    const uint8_t *line_registers, size_t register_stride, size_t line_count)
{
    Nexus_V1_Vdp2YmirNbg0RowState pending0[NEXUS_FB_H], pending1[NEXUS_FB_H];
    Nexus_V1_Vdp2Nbg2LineState pending2[NEXUS_FB_H];
    size_t y;
    if (!nbg0 || !nbg1 || !nbg2 || nbg0 == nbg1 || !frame_registers ||
        !line_registers || capacity < NEXUS_FB_H || frame_registers_size < 0x120U ||
        register_stride < 0x120U || line_count != NEXUS_FB_H ||
        register_stride > SIZE_MAX / line_count) return 0;
    for (y = 0; y < line_count; ++y)
        if (!gameplay_fixed_registers_match(frame_registers,
                line_registers + y * register_stride)) return 0;
    {
        unsigned enabled = bus_word(frame_registers + 0x20U);
        if (enabled & ~7U) return 0;
        memset(pending0, 0, sizeof(pending0));
        memset(pending1, 0, sizeof(pending1));
        memset(pending2, 0, sizeof(pending2));
        if ((enabled & 1U) && !nexus_v1_vdp2_scene_build_normal_rows(
                pending0, NEXUS_FB_H, line_registers, register_stride, line_count, 0U))
            return 0;
        if ((enabled & 2U) && !nexus_v1_vdp2_scene_build_normal_rows(
                pending1, NEXUS_FB_H, line_registers, register_stride, line_count, 1U))
            return 0;
        if ((enabled & 4U) && !nexus_v1_vdp2_scene_build_nbg2_lines(
                pending2, NEXUS_FB_H, line_registers, register_stride, line_count))
            return 0;
        for (y = 0; y < line_count; ++y) {
            if (!(enabled & 1U)) {
                pending0[y].first_output_row = (unsigned)y;
                pending0[y].row_count = 1U;
                pending0[y].increment_h_8_8 = pending0[y].increment_v_8_8 = 0x100U;
            }
            if (!(enabled & 2U)) {
                pending1[y].first_output_row = (unsigned)y;
                pending1[y].row_count = 1U;
                pending1[y].increment_h_8_8 = pending1[y].increment_v_8_8 = 0x100U;
            }
        }
    }
    memcpy(nbg0, pending0, sizeof(pending0));
    memcpy(nbg1, pending1, sizeof(pending1));
    memcpy(nbg2, pending2, sizeof(pending2));
    return 1;
}

int nexus_v1_vdp2_scene_compose_title(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    Nexus_V1_Vdp2SceneReceipt *receipt)
{
    Nexus_V1_Vdp2SceneReceipt result = {0};
    const uint8_t *r;
    size_t x, y;
    uint32_t back;
    unsigned ratio, increment_x, increment_y, scroll_x, scroll_y;
    if (!receipt) return 0;
    *receipt = result;
    if (!output || !input || !input->display || !input->display_state_verified ||
        !input->vram || input->vram_size != 0x80000U ||
        !input->cram || input->cram_size != 0x1000U ||
        !input->registers || input->registers_size < 0x120U) return 0;
    r = input->registers;
#define REG(offset) bus_word(r + (offset))
    if (REG(0x00) != 0x8000U || REG(0x0e) != 0x0300U ||
        REG(0x20) != 1U || REG(0x28) != 0x0013U || REG(0x2c) != 0U ||
        REG(0x3c) != 0U || REG(0xe4) != 0U || REG(0xe6) != 0U ||
        REG(0xe8) != 0U || REG(0xea) != 0x0015U || REG(0xe0) != 0x1536U || REG(0xec) != 0x0043U ||
        REG(0xf0) != 0x0102U || REG(0xf2) != 0x0300U ||
        REG(0xf4) != 0x0504U || REG(0xf6) != 0x0706U ||
        REG(0x100) != 0x1000U ||
        (REG(0x70) & ~0x07ffU) || (REG(0x74) & ~0x07ffU) ||
        (REG(0x78) & ~7U) || (REG(0x7c) & ~7U) ||
        REG(0xac) != 0x8003U || REG(0xae) != 0xf800U) return 0;
    /* VDP2 uses the integer three bits and the upper eight fractional
     * bits of each zoom register, as in the Ymir NBG0 row decoder. */
    increment_x = ((REG(0x78) & 7U) << 8U) | (REG(0x7a) >> 8U);
    increment_y = ((REG(0x7c) & 7U) << 8U) | (REG(0x7e) >> 8U);
    if (!increment_x || !increment_y) return 0;
    scroll_x = (REG(0x70) << 8U) | (REG(0x72) >> 8U);
    scroll_y = (REG(0x74) << 8U) | (REG(0x76) >> 8U);
    /* Preflight the back screen so a rejected state leaves output intact. */
    for (y = 0; y < NEXUS_FB_H; ++y) {
        if (bus_word(input->vram + 0x7f000U + y * 2U) != 0U) return 0;
    }
    ratio = 31U - (REG(0x108) & 31U);
    /* SFPRMD selects per-character priority. BMPNA supplies bit zero. */
    unsigned nbg_priority = (REG(0xf8) & 6U) | ((REG(0x2c) >> 5U) & 1U);
    for (y = 0; y < NEXUS_FB_H; ++y) {
        for (x = 0; x < NEXUS_FB_W; ++x) {
            size_t p = y * NEXUS_FB_W + x;
            uint16_t sprite = input->display->words[p];
            size_t source_x = ((scroll_x + x * increment_x) >> 8U) & 511U;
            size_t source_y = ((scroll_y + y * increment_y) >> 8U) & 255U;
            uint8_t nbg = nbg_priority ? input->vram[source_y * 512U + source_x] : 0;
            unsigned layer_bit = 5U, shadow_priority = 0U;
            int shadow = 0;
            uint32_t composed;
            if (sprite && !(sprite & 0x8000U) && (sprite & 0x03ffU) == 0x03feU) {
                unsigned index = (sprite >> 12U) & 7U;
                shadow_priority = (REG(0xf0U + 2U * (index / 2U)) >> (8U * (index & 1U))) & 7U;
                shadow = 1;
                sprite = 0;
            }
            if (sprite && !(sprite & 0x8000U)) {
                unsigned priority_index = (sprite >> 12U) & 7U;
                unsigned priority_word = REG(0xf0U + 2U * (priority_index / 2U));
                unsigned priority = (priority_word >> (8U * (priority_index & 1U))) & 7U;
                uint16_t color = bus_word(input->cram + (sprite & 0x03ffU) * 2U);
                unsigned index = (sprite >> 10U) & 3U;
                unsigned ratio_word = REG(0x100U + 2U * (index / 2U));
                unsigned sprite_ratio = 31U - ((ratio_word >> (8U * (index & 1U))) & 31U);
                /* Sprite priority wins ties. SPCTL selects color calculation
                 * only at priority 5 in this fixed title profile. */
                if (priority && (!nbg || priority >= nbg_priority)) {
                    back = nbg ? rgb555(bus_word(input->cram + (size_t)nbg * 2U)) :
                                 UINT32_C(0xff000000);
                    composed = priority == 5U ? blend(color, back, sprite_ratio) : rgb555(color);
                    layer_bit = 6U;
                    ++result.palette_pixels;
                } else {
                    back = priority ? rgb555(color) : UINT32_C(0xff000000);
                    if (nbg) {
                        composed = blend(bus_word(input->cram + (size_t)nbg * 2U), back, ratio);
                        layer_bit = 0U;
                        ++result.nbg0_pixels;
                    } else composed = back;
                    ++result.direct_pixels;
                }
            } else {
                back = (sprite & 0x8000U) && sprite != 0x8000U ? rgb555(sprite) : UINT32_C(0xff000000);
                if (nbg) {
                    composed = blend(bus_word(input->cram + (size_t)nbg * 2U), back, ratio);
                    layer_bit = 0U;
                    ++result.nbg0_pixels;
                } else {
                    composed = back;
                    if ((sprite & 0x8000U) && sprite != 0x8000U) layer_bit = 6U;
                }
                ++result.direct_pixels;
            }
            if (shadow && shadow_priority >= (nbg ? nbg_priority : 0U) &&
                (REG(0xe2U) & (1U << layer_bit)))
                composed = UINT32_C(0xff000000) | ((composed >> 1U) & UINT32_C(0x007f7f7f));
            output->rgba[p] = title_color_offset(composed, r, layer_bit);
        }
    }
#undef REG
    result.valid = 1;
    *receipt = result;
    return 1;
}

int nexus_v1_vdp2_scene_rgba_bytes(const Nexus_V1_Vdp2SceneFrame *frame,
                                  uint8_t *rgba, size_t capacity)
{
    size_t i;
    const size_t count = NEXUS_FB_W * NEXUS_FB_H;
    if (!frame || !rgba || capacity < count * 4U) return 0;
    for (i = 0; i < count; ++i) {
        uint32_t color = frame->rgba[i];
        rgba[i * 4U] = (uint8_t)(color >> 16U);
        rgba[i * 4U + 1U] = (uint8_t)(color >> 8U);
        rgba[i * 4U + 2U] = (uint8_t)color;
        rgba[i * 4U + 3U] = (uint8_t)(color >> 24U);
    }
    return 1;
}

int nexus_v1_vdp2_scene_indexed(const Nexus_V1_Vdp2SceneFrame *frame,
    uint8_t *indices, size_t capacity, uint8_t rgb[256][3], unsigned *color_count)
{
    const size_t count = NEXUS_FB_W * NEXUS_FB_H;
    uint32_t colors[256];
    int table[512];
    uint8_t *staged;
    unsigned used = 0;
    if (!frame || !indices || capacity < count || !rgb || !color_count) return 0;
    staged = malloc(count);
    if (!staged) return 0;
    for (unsigned i = 0; i < 512U; ++i) table[i] = -1;
    for (size_t i = 0; i < count; ++i) {
        uint32_t color = frame->rgba[i];
        unsigned slot = ((color ^ (color >> 11U) ^ (color >> 19U)) * 2654435761U) >> 23U;
        if ((color >> 24U) != 255U) goto failed;
        while (table[slot] >= 0 && colors[table[slot]] != color) slot = (slot + 1U) & 511U;
        if (table[slot] < 0) {
            if (used == 256U) goto failed;
            colors[used] = color;
            table[slot] = (int)used++;
        }
        staged[i] = (uint8_t)table[slot];
    }
    memset(rgb, 0, 256U * 3U);
    for (unsigned i = 0; i < used; ++i) {
        rgb[i][0] = (uint8_t)(colors[i] >> 16U);
        rgb[i][1] = (uint8_t)(colors[i] >> 8U);
        rgb[i][2] = (uint8_t)colors[i];
    }
    memcpy(indices, staged, count);
    *color_count = used;
    free(staged);
    return 1;
failed:
    free(staged);
    return 0;
}

struct Nexus_V1_PlatformBootstrap {
    Nexus_V1_PlatformPhase phase;
    int waiting, failed;
    uint16_t control;
    uint8_t *dm;
    size_t dm_size;
    uint8_t high[0x100000], low[0x100000];
    uint8_t vdp1[0x80000], vdp2[0x80000], aperture[0x3000], registers[12];
};

Nexus_V1_PlatformBootstrap *nexus_v1_platform_bootstrap_create(
    const uint8_t *dm, size_t dm_size, const uint8_t *rhi, size_t rhi_size,
    const uint8_t *rlow, size_t rlow_size, uint32_t low_arena_base)
{
    Nexus_V1_PlatformBootstrap *boot;
    if (!dm || dm_size != 555144U || !rhi || !rlow) return NULL;
    boot = calloc(1, sizeof(*boot));
    if (!boot) return NULL;
    boot->dm = malloc(dm_size);
    if (!boot->dm) {
        free(boot);
        return NULL;
    }
    memcpy(boot->dm, dm, dm_size);
    boot->dm_size = dm_size;
    boot->phase = NEXUS_PLATFORM_START;
    if (!nexus_v1_scene_bootstrap_begin(boot->high, sizeof(boot->high),
            boot->low, sizeof(boot->low), low_arena_base, boot->dm, dm_size,
            rhi, rhi_size, rlow, rlow_size)) {
        nexus_v1_platform_bootstrap_destroy(boot);
        return NULL;
    }
    return boot;
}

void nexus_v1_platform_bootstrap_destroy(Nexus_V1_PlatformBootstrap *boot)
{
    if (!boot) return;
    free(boot->dm);
    free(boot);
}

int nexus_v1_platform_bootstrap_advance(Nexus_V1_PlatformBootstrap *boot)
{
    if (!boot || boot->failed) return 0;
    if (boot->waiting) return boot->waiting;
    for (unsigned step = 0; step < 4U; ++step) {
        int result = nexus_v1_scene_bootstrap_advance(&boot->phase,
            boot->high, sizeof(boot->high), boot->low, sizeof(boot->low),
            boot->vdp2, sizeof(boot->vdp2), &boot->control,
            boot->aperture, sizeof(boot->aperture));
        if (result == 4) {
            if (!nexus_v1_scene_bootstrap_title_pool(&boot->phase,
                    boot->high, sizeof(boot->high), boot->dm, boot->dm_size,
                    boot->vdp1, sizeof(boot->vdp1), boot->registers,
                    sizeof(boot->registers))) break;
            continue;
        }
        if (result == 6) {
            if (nexus_v1_scene_bootstrap_title_video(&boot->phase, boot->high,
                    sizeof(boot->high), boot->registers, sizeof(boot->registers)) != 2) break;
            continue;
        }
        if (result == 2 || result == 3 || result == 5) boot->waiting = result;
        if (result == 1 || boot->waiting) return result;
        break;
    }
    boot->failed = 1;
    return 0;
}

int nexus_v1_platform_bootstrap_framebuffer(Nexus_V1_PlatformBootstrap *boot, uint16_t edsr)
{
    Nexus_V1_PlatformFramebufferResult result;
    if (!boot || boot->failed || boot->waiting != 2 ||
        !nexus_v1_scene_platform_framebuffer_interrupt(boot->high, sizeof(boot->high),
            1, edsr, &result)) return 0;
    if (result.control_written) {
        boot->registers[2] = (uint8_t)(result.control_word >> 8);
        boot->registers[3] = (uint8_t)result.control_word;
    }
    boot->waiting = 0;
    return 1;
}

int nexus_v1_platform_bootstrap_cd(Nexus_V1_PlatformBootstrap *boot,
    int32_t first_status, int32_t second_status, Nexus_V1_PlatformCdStatus *result)
{
    if (!boot || boot->failed || boot->waiting != 3 ||
        nexus_v1_scene_bootstrap_cd_complete(&boot->phase, boot->high, sizeof(boot->high),
            first_status, second_status, result) != 2) return 0;
    boot->waiting = 0;
    return 1;
}

int nexus_v1_platform_bootstrap_vblank(Nexus_V1_PlatformBootstrap *boot, uint32_t counter)
{
    if (!boot || boot->failed || boot->waiting != 5 ||
        nexus_v1_scene_bootstrap_title_vblank(&boot->phase, boot->high,
            sizeof(boot->high), counter) != 1) return 0;
    boot->waiting = 0;
    return 1;
}

Nexus_V1_PlatformBootstrap *nexus_v1_platform_bootstrap_create_ready(
    const uint8_t *dm, size_t dm_size, const uint8_t *rhi, size_t rhi_size,
    const uint8_t *rlow, size_t rlow_size, uint32_t low_arena_base)
{
    Nexus_V1_PlatformBootstrap *boot = nexus_v1_platform_bootstrap_create(
        dm, dm_size, rhi, rhi_size, rlow, rlow_size, low_arena_base);
    Nexus_V1_PlatformBootstrapView view;
    if (!boot) return NULL;
    /* A synchronous software renderer has completed drawing at each wait.
     * The authenticated local media is available immediately to the CD
     * status check. Advance one software VBlank at the title wait. */
    for (unsigned step = 0; step < 32U; ++step) {
        Nexus_V1_PlatformCdStatus cd;
        int result = nexus_v1_platform_bootstrap_advance(boot);
        if (result == 1 && nexus_v1_platform_bootstrap_view(boot, &view)) return boot;
        if (result == 2 && nexus_v1_platform_bootstrap_framebuffer(boot, 2)) continue;
        if (result == 3 && nexus_v1_platform_bootstrap_cd(boot, 0, 7, &cd) &&
            !cd.retry_required) continue;
        if (result == 5 && nexus_v1_platform_bootstrap_vblank(boot, 1)) continue;
        break;
    }
    nexus_v1_platform_bootstrap_destroy(boot);
    return NULL;
}

int nexus_v1_platform_bootstrap_view(const Nexus_V1_PlatformBootstrap *boot,
    Nexus_V1_PlatformBootstrapView *view)
{
    if (!boot || !view || boot->failed || boot->phase != NEXUS_PLATFORM_BOOTSTRAP_READY)
        return 0;
    view->high = boot->high;
    view->low = boot->low;
    view->vdp1 = boot->vdp1;
    view->vdp2 = boot->vdp2;
    view->aperture = boot->aperture;
    view->vdp1_registers = boot->registers;
    view->system_control = boot->control;
    return 1;
}
