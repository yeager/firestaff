#include "nexus_v1_vdp2_scene_compositor.h"
#include "nexus_v1_vdp2_normal_maps.h"

#include <string.h>
#include <stdlib.h>

static uint16_t bus_word(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8U) | p[1]);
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
    /* 06085b04 replaces the selected priority nibble. */
    offset = 0xf8U + (layer ^ 1U);
    registers[offset] = (uint8_t)((registers[offset] & 0xf0U) |
                                  (priority & 0x0fU));
    return 1;
}

static void store_bus_word(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)(value >> 8U);
    p[1] = (uint8_t)value;
}

int nexus_v1_vdp2_scene_project_nbg0_format(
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
    character = (uint16_t)((bus_word(registers + 0x28U) & 0xff80U) |
        (config[1] & 1U) | ((config[6] & 1U) << 1U) |
        ((config[4] & 3U) << 2U) | ((config[5] & 7U) << 4U));
    pattern = (uint16_t)((bus_word(config + 10U) & 0x3fffU) |
        ((config[2] & 1U) << 15U) | ((config[8] & 1U) << 14U));
    plane = (uint16_t)((bus_word(registers + 0x3aU) & 0xfffcU) | (config[3] & 3U));
    store_bus_word(registers + 0x28U, character);
    store_bus_word(registers + 0x30U, pattern);
    store_bus_word(registers + 0x3aU, plane);
    return 1;
}

int nexus_v1_vdp2_scene_project_nbg1_format(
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
    character = (uint16_t)((bus_word(registers + 0x28U) & 0xc0ffU) |
        ((config[1] & 1U) << 8U) | ((config[6] & 1U) << 9U) |
        ((config[4] & 3U) << 10U) | ((config[5] & 3U) << 12U));
    pattern = (uint16_t)((bus_word(config + 10U) & 0x3fffU) |
        ((config[2] & 1U) << 15U) | ((config[8] & 1U) << 14U));
    plane = (uint16_t)((bus_word(registers + 0x3aU) & 0xfff3U) |
        ((config[3] & 3U) << 2U));
    store_bus_word(registers + 0x28U, character);
    store_bus_word(registers + 0x32U, pattern);
    store_bus_word(registers + 0x3aU, plane);
    return 1;
}

int nexus_v1_vdp2_scene_project_nbg2_format(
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
    character = (uint16_t)((bus_word(registers + 0x2aU) & 0xfffcU) |
        (config[1] & 1U) | ((config[5] & 1U) << 1U));
    pattern = (uint16_t)((bus_word(config + 10U) & 0x3fffU) |
        ((config[2] & 1U) << 15U) | ((config[8] & 1U) << 14U));
    plane = (uint16_t)((bus_word(registers + 0x3aU) & 0xffcfU) |
        ((config[3] & 3U) << 4U));
    bank = (uint16_t)((bus_word(registers + 0x3cU) & 0xf0ffU) |
        ((config[6] == 1U ? 3U : config[1] != 0U ? 1U : 0U) << 8U));
    map = config[6] == 1U ? 0U : config[2] == 1U ? 0x30U :
          config[1] != 0U ? 0x20U : 0x18U;
    store_bus_word(registers + 0x2aU, character);
    store_bus_word(registers + 0x34U, pattern);
    store_bus_word(registers + 0x3aU, plane);
    store_bus_word(registers + 0x3cU, bank);
    memset(registers + 0x48U, map, 4U);
    return 1;
}

int nexus_v1_vdp2_scene_project_nbg3_format(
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
    character = (uint16_t)((bus_word(registers + 0x2aU) & 0xffcfU) |
        ((config[1] & 1U) << 4U) | ((config[5] & 1U) << 5U));
    pattern = (uint16_t)((bus_word(config + 10U) & 0x3fffU) |
        ((config[2] & 1U) << 15U) | ((config[8] & 1U) << 14U));
    plane = (uint16_t)((bus_word(registers + 0x3aU) & 0xff3fU) |
        ((config[3] & 3U) << 6U));
    bank = (uint16_t)((bus_word(registers + 0x3cU) & 0x0fffU) |
        ((config[6] == 1U ? 3U : config[1] != 0U ? 1U : 0U) << 12U));
    map = config[6] == 1U ? 0x15U : config[2] == 1U ? 0x3eU :
          config[1] != 0U ? 0x3cU : 0x1fU;
    store_bus_word(registers + 0x2aU, character);
    store_bus_word(registers + 0x36U, pattern);
    store_bus_word(registers + 0x3aU, plane);
    store_bus_word(registers + 0x3cU, bank);
    memset(registers + 0x4cU, map, 4U);
    return 1;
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
