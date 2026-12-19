#include "nexus_v1_scene_pool_layout.h"
#include <limits.h>

static uint16_t pool_word(const uint8_t *p)
{
    return (uint16_t)(((unsigned)p[0] << 8) | p[1]);
}

static uint32_t pool_long(const uint8_t *p)
{
    return ((uint32_t)pool_word(p) << 16) | pool_word(p + 2);
}

int nexus_v1_scene_title_pool_header(const uint8_t *dm, size_t size,
    int source_verified, const uint8_t **header, size_t *header_size)
{
    const uint32_t load = UINT32_C(0x06010000);
    uint32_t address;
    if (!dm || !source_verified || !header || !header_size || size < 0x1748u ||
        pool_word(dm + 0x166e) != 0xd434u || pool_word(dm + 0x1670) != 0xd334u ||
        pool_word(dm + 0x1672) != 0x430bu || pool_word(dm + 0x1674) != 0x0009u ||
        pool_long(dm + 0x1744) != UINT32_C(0x060830a8)) return 0;
    address = pool_long(dm + 0x1740);
    if (address != UINT32_C(0x060494e8) || address < load ||
        (size_t)(address - load) > size || size - (address - load) < 36u) return 0;
    *header = dm + (address - load);
    *header_size = 36u;
    return 1;
}

int nexus_v1_scene_pool_layout(const uint8_t *header, size_t size,
    uint32_t base, Nexus_V1_ScenePoolLayout *out)
{
    Nexus_V1_ScenePoolLayout r = {0};
    uint32_t a, b, c, used, p;
    if (!header || size < 12 || !out || (base & 31u) ||
        base > UINT32_MAX - 0x80000u) return 0;
    a = (uint32_t)pool_word(header) + 4u;
    b = ((uint32_t)pool_word(header + 2) + 3u) & ~3u;
    c = pool_word(header + 4);
    if (a > UINT16_MAX || b > UINT16_MAX) return 0;
    r.words[0] = r.words[1] = (uint16_t)a;
    r.words[2] = (uint16_t)b;
    r.words[3] = (uint16_t)(b >> 2);
    r.words[4] = r.words[5] = (uint16_t)c;
    /* 060830f2..0608310a uses signed word loads and stores. Restrict
     * dimensions to the nonnegative signed range used by the loader. */
    if (a > INT16_MAX || b > INT16_MAX || c > INT16_MAX) return 0;
    used = 1u + 2u * ((uint32_t)r.words[3] + a) + c;
    if (used > 0x4000u) return 0;
    r.words[6] = (uint16_t)(0x4000u - used);
    p = base + 32u;
    r.pointers[0] = p;
    p += a * 32u; r.pointers[1] = p;
    p += (uint32_t)r.words[3] * 32u; r.pointers[2] = p;
    p += a * 32u; r.pointers[3] = p;
    p += (uint32_t)r.words[3] * 32u;
    p += c * 32u; r.free_head = p;
    *out = r;
    return 1;
}

int nexus_v1_scene_pool_initialize(const uint8_t *header, size_t header_size,
    uint8_t *vram, size_t vram_size, uint32_t *head)
{
    Nexus_V1_ScenePoolLayout layout;
    const uint32_t base = UINT32_C(0x25c00000);
    uint32_t offset;
    uint16_t blocks;
    if (!vram || vram_size != 0x80000u || !head ||
        !nexus_v1_scene_pool_layout(header, header_size, base, &layout)) return 0;
    blocks = layout.words[6];
    if (!blocks) {
        *head = 0;
        return 1;
    }
    if (layout.free_head < base || layout.free_head - base > vram_size - 6u)
        return 0;
    offset = layout.free_head - base;
    if ((uint32_t)blocks * 32u != vram_size - offset) return 0;
    /* SH-2 06083480..0608348c stores a null next pointer and the
     * pool's free block count at the node's word offset 4. */
    vram[offset] = vram[offset + 1u] = 0;
    vram[offset + 2u] = vram[offset + 3u] = 0;
    vram[offset + 4u] = (uint8_t)(blocks >> 8);
    vram[offset + 5u] = (uint8_t)blocks;
    *head = layout.free_head;
    return 1;
}
