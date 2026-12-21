#include "nexus_v1_scene_pool_layout.h"
#include <limits.h>
#include <string.h>

static uint16_t pool_word(const uint8_t *p)
{
    return (uint16_t)(((unsigned)p[0] << 8) | p[1]);
}

static uint32_t pool_long(const uint8_t *p)
{
    return ((uint32_t)pool_word(p) << 16) | pool_word(p + 2);
}

static void pool_store_word(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)(value >> 8);
    p[1] = (uint8_t)value;
}

static void pool_store_long(uint8_t *p, uint32_t value)
{
    pool_store_word(p, (uint16_t)(value >> 16));
    pool_store_word(p + 2, (uint16_t)value);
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

static int pool_layout_dimensions(uint32_t a, uint32_t b, uint32_t c,
    uint32_t base, Nexus_V1_ScenePoolLayout *out)
{
    Nexus_V1_ScenePoolLayout r = {0};
    uint32_t used, p;
    if (!out || (base & 31u) ||
        base > UINT32_MAX - 0x80000u) return 0;
    if (a > UINT16_MAX || b > UINT16_MAX || c > UINT16_MAX || (b & 3u)) return 0;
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

int nexus_v1_scene_pool_layout(const uint8_t *header, size_t size,
    uint32_t base, Nexus_V1_ScenePoolLayout *out)
{
    if (!header || size < 12) return 0;
    return pool_layout_dimensions((uint32_t)pool_word(header) + 4u,
        ((uint32_t)pool_word(header + 2) + 3u) & ~3u,
        pool_word(header + 4), base, out);
}

int nexus_v1_scene_title_pool_layout_initialize(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified)
{
    static const unsigned word_offsets[7] = {0, 2, 4, 6, 8, 10, 24};
    static const unsigned pointer_offsets[4] = {28, 36, 44, 52};
    const uint8_t *header;
    size_t header_size;
    Nexus_V1_ScenePoolLayout layout;
    uint32_t palette;
    uintptr_t source = (uintptr_t)dm, destination = (uintptr_t)ram;
    if (!verified || !dm || dm_size != 555144u || !ram || ram_size != 0x100000u ||
        (source <= destination && destination - source < dm_size) ||
        (destination < source && source - destination < ram_size) ||
        pool_long(ram + 0x95200) != UINT32_C(0x25c00000) ||
        !nexus_v1_scene_title_pool_header(dm, dm_size, verified, &header, &header_size) ||
        !nexus_v1_scene_pool_layout(header, header_size, UINT32_C(0x25c00000), &layout))
        return 0;
    palette = layout.pointers[3] + (uint32_t)layout.words[3] * 32u;
    /* SH-2 060830B6..06083208 stores the header values and pool
     * layout. The word following each pointer is a table index. */
    pool_store_long(ram + 0x951b4, pool_long(header + 12));
    pool_store_long(ram + 0x951b8, pool_word(header + 6));
    pool_store_long(ram + 0x951bc, pool_word(header + 8));
    pool_store_long(ram + 0x951c4, 0);
    pool_store_long(ram + 0x951d4, pool_long(header + 20));
    pool_store_long(ram + 0x951d8, pool_long(header + 16));
    pool_store_long(ram + 0x951e0, pool_long(header + 28));
    pool_store_long(ram + 0x951e4, pool_long(header + 24));
    pool_store_long(ram + 0x951f0, pool_word(header + 2));
    pool_store_long(ram + 0x951f4, pool_long(header + 32));
    pool_store_long(ram + 0x95208, UINT32_C(0x25c00000));
    for (size_t i = 0; i < 7; ++i)
        pool_store_word(ram + 0x9520c + word_offsets[i], layout.words[i]);
    for (size_t i = 0; i < 4; ++i)
        pool_store_long(ram + 0x9520c + pointer_offsets[i], layout.pointers[i]);
    pool_store_long(ram + 0x95218, palette);
    pool_store_long(ram + 0x95220, layout.free_head);
    {
        uint16_t index = 4;
        pool_store_word(ram + 0x9522c, index);
        index = (uint16_t)(index + layout.words[1] * 4u);
        pool_store_word(ram + 0x95234, index);
        index = (uint16_t)(index + layout.words[3] * 4u);
        pool_store_word(ram + 0x9523c, index);
        index = (uint16_t)(index + layout.words[1] * 4u);
        pool_store_word(ram + 0x95244, index);
    }
    return 1;
}

int nexus_v1_scene_pool_layout_from_work_ram(const uint8_t *ram, size_t size,
    int verified, Nexus_V1_ScenePoolLayout *out)
{
    static const unsigned word_offsets[7] = {0, 2, 4, 6, 8, 10, 24};
    static const unsigned pointer_offsets[4] = {28, 36, 44, 52};
    Nexus_V1_ScenePoolLayout layout;
    const uint8_t *pool;
    uint32_t base;
    size_t i;
    if (!verified || !ram || !out || size < 0x95248u) return 0;
    base = pool_long(ram + 0x95200u);
    if (base != UINT32_C(0x25c00000)) return 0;
    pool = ram + 0x9520cu;
    if (!pool_layout_dimensions(pool_word(pool), pool_word(pool + 4),
            pool_word(pool + 8), base, &layout)) return 0;
    if (pool_long(pool + 12) !=
        layout.pointers[3] + (uint32_t)layout.words[3] * 32u) return 0;
    for (i = 0; i < 7; ++i)
        if (pool_word(pool + word_offsets[i]) != layout.words[i]) return 0;
    for (i = 0; i < 4; ++i)
        if (pool_long(pool + pointer_offsets[i]) != layout.pointers[i]) return 0;
    *out = layout;
    return 1;
}

static int pool_initialize_layout(const Nexus_V1_ScenePoolLayout *layout,
    uint8_t *vram, size_t vram_size, uint32_t *head)
{
    const uint32_t base = UINT32_C(0x25c00000);
    uint32_t offset;
    uint16_t blocks;
    if (!layout || !vram || vram_size != 0x80000u || !head) return 0;
    blocks = layout->words[6];
    if (!blocks) {
        *head = 0;
        return 1;
    }
    if (layout->free_head < base || layout->free_head - base > vram_size - 6u)
        return 0;
    offset = layout->free_head - base;
    if ((uint32_t)blocks * 32u != vram_size - offset) return 0;
    /* SH-2 06083480..0608348c stores a null next pointer and the
     * pool's free block count at the node's word offset 4. */
    vram[offset] = vram[offset + 1u] = 0;
    vram[offset + 2u] = vram[offset + 3u] = 0;
    vram[offset + 4u] = (uint8_t)(blocks >> 8);
    vram[offset + 5u] = (uint8_t)blocks;
    *head = layout->free_head;
    return 1;
}

int nexus_v1_scene_pool_initialize(const uint8_t *header, size_t header_size,
    uint8_t *vram, size_t vram_size, uint32_t *head)
{
    Nexus_V1_ScenePoolLayout layout;
    return nexus_v1_scene_pool_layout(header, header_size,
        UINT32_C(0x25c00000), &layout) &&
        pool_initialize_layout(&layout, vram, vram_size, head);
}

static int pool_work_span(uint32_t address, size_t length, size_t *offset)
{
    if (address < UINT32_C(0x06000000) || address > UINT32_C(0x060fffff))
        return 0;
    *offset = (size_t)(address - UINT32_C(0x06000000));
    return length <= 0x100000u - *offset;
}

int nexus_v1_scene_title_pool_prepare_tables(uint8_t *ram, size_t ram_size,
    uint8_t *vram, size_t vram_size, int verified)
{
    Nexus_V1_ScenePoolLayout layout;
    size_t records, first, second;
    uint32_t head;
    if (!verified || !ram || ram_size != 0x100000u || !vram || vram_size != 0x80000u ||
        ((uintptr_t)ram <= (uintptr_t)vram &&
         (uintptr_t)vram - (uintptr_t)ram < ram_size) ||
        ((uintptr_t)vram < (uintptr_t)ram &&
         (uintptr_t)ram - (uintptr_t)vram < vram_size) ||
        !nexus_v1_scene_pool_layout_from_work_ram(ram, ram_size, verified, &layout))
        return 0;
    uint32_t count = pool_long(ram + 0x951b8);
    uint32_t fill_count = pool_long(ram + 0x951bc);
    if (count > 0x10000u || fill_count > 0x10000u ||
        !pool_work_span(pool_long(ram + 0x951b4), (size_t)count * 10u, &records) ||
        !pool_work_span(pool_long(ram + 0x951d4), (size_t)fill_count * 4u, &first) ||
        !pool_work_span(pool_long(ram + 0x951e0), (size_t)fill_count * 16u, &second))
        return 0;
    if (!pool_initialize_layout(&layout, vram, vram_size, &head)) return 0;
    /* 0608345A clears only the first word of each ten-byte record.
     * 060831E8 and 060831FA fill the two byte arrays with FF. */
    for (uint32_t i = 0; i < count; ++i)
        pool_store_word(ram + records + (size_t)i * 10u, 0);
    memset(ram + first, 0xff, (size_t)fill_count * 4u);
    memset(ram + second, 0xff, (size_t)fill_count * 16u);
    pool_store_long(ram + 0x95248, head);
    pool_store_word(ram + 0x951ec, pool_word(ram + 0x9521c));
    pool_store_long(ram + 0x95204, 0);
    return 1;
}

int nexus_v1_scene_pool_initialize_from_work_ram(const uint8_t *ram, size_t size,
    int verified, uint8_t *vram, size_t vram_size, uint32_t *head)
{
    Nexus_V1_ScenePoolLayout layout;
    return nexus_v1_scene_pool_layout_from_work_ram(ram, size, verified, &layout) &&
        pool_initialize_layout(&layout, vram, vram_size, head);
}
