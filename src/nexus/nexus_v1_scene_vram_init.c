#include "nexus_v1_scene_vram_init.h"
static uint16_t read_word(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}
static uint32_t read_long(const uint8_t *p)
{
    return ((uint32_t)read_word(p) << 16) | read_word(p+2);
}
int nexus_v1_scene_vram_init(uint8_t *vram, size_t size,
    const uint8_t *config, size_t config_size, uint32_t *head)
{
    const uint32_t base = UINT32_C(0x25c00000);
    uint32_t address, offset;
    uint16_t blocks;
    if (!vram || size != 0x80000 || !config || config_size < 26 || !head)
        return 0;
    address = read_long(config+20);
    blocks = read_word(config+24);
    if (!blocks) {
        *head = 0;
        return 1;
    }
    if (address < base || address-base >= size || ((address-base)&31u))
        return 0;
    offset = address-base;
    if ((uint32_t)blocks*32u > size-offset)
        return 0;
    vram[offset] = vram[offset+1] = vram[offset+2] = vram[offset+3] = 0;
    vram[offset+4] = (uint8_t)(blocks >> 8);
    vram[offset+5] = (uint8_t)blocks;
    *head = address;
    return 1;
}
