#include "nexus_v1_scene_texture_upload.h"
#include <string.h>

static uint16_t word(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}
static uint32_t lng(const uint8_t *p)
{
    return ((uint32_t)word(p) << 16) | word(p + 2);
}
static void put(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
}

int nexus_v1_scene_texture_upload(const uint8_t *dgn, size_t size,
    int verified, uint16_t id, uint32_t image_offset, uint32_t palette_base,
    uint16_t palette_index_base, uint8_t *vram, size_t vram_size,
    uint8_t descriptor[10])
{
    size_t section, useful, cursor, table_bytes, image_rel, palette_rel = 0;
    size_t image_bytes, palette_offset = 0;
    uint16_t encoding, width, height, palette_id, slot = 0;
    uint8_t result[10];
    if (!verified || !dgn || size < 0x20 || !vram || !descriptor ||
        vram_size != 0x80000u || (image_offset & 31u) ||
        image_offset / 8u > UINT16_MAX) return 0;
    section = (size_t)word(dgn + 0x14) * 2048u;
    useful = lng(dgn + 0x18);
    if (!section || section > size || useful > size - section) return 0;
    cursor = 0;
    while (cursor + 20u <= useful && word(dgn + section + cursor) != 0xffffu) {
        if (word(dgn + section + cursor) != cursor / 20u) return 0;
        cursor += 20u;
    }
    if (cursor + 2u > useful || word(dgn + section + cursor) != 0xffffu)
        return 0;
    table_bytes = cursor;
    if ((size_t)id >= table_bytes / 20u) return 0;
    cursor = section + (size_t)id * 20u;
    encoding = word(dgn + cursor + 2u);
    palette_id = word(dgn + cursor + 4u);
    width = word(dgn + cursor + 6u);
    height = word(dgn + cursor + 8u);
    if (!width || (width & 7u) || width > 504u || !height || height > 255u ||
        (encoding != 8u && encoding != 40u) ||
        (encoding == 40u && palette_id != 0u)) return 0;
    image_bytes = (size_t)width * height;
    image_bytes = encoding == 8u ? image_bytes / 2u : image_bytes * 2u;
    image_rel = lng(dgn + cursor + 12u);
    if (image_rel < table_bytes + 2u || image_rel > useful ||
        image_bytes > useful - image_rel || image_offset > vram_size ||
        image_bytes > vram_size - image_offset) return 0;
    if (encoding == 8u) {
        size_t j = id;
        for (;;) {
            size_t p = section + j * 20u;
            if (word(dgn + p + 4u) == palette_id &&
                (palette_rel = lng(dgn + p + 16u)) != 0) break;
            if (!j) return 0;
            --j;
        }
        if (palette_rel < table_bytes + 2u || palette_rel > useful ||
            32u > useful - palette_rel ||
            palette_id > UINT16_MAX - palette_index_base) return 0;
        slot = (uint16_t)(palette_id + palette_index_base);
        if (palette_base > vram_size || (size_t)slot * 32u > vram_size - palette_base)
            return 0;
        palette_offset = palette_base + (size_t)slot * 32u;
        if (32u > vram_size - palette_offset ||
            (palette_offset < image_offset + image_bytes &&
             image_offset < palette_offset + 32u)) return 0;
    }
    /* 06083314 stores source/8, packed dimensions, encoding, palette slot,
     * and the allocation size in 32-byte blocks. 0608b7ae copies bus bytes. */
    put(result, (uint16_t)(image_offset / 8u));
    put(result + 2, (uint16_t)(((width / 8u) << 8) | height));
    put(result + 4, encoding);
    put(result + 6, slot);
    put(result + 8, (uint16_t)((image_bytes + 31u) / 32u));
    memcpy(vram + image_offset, dgn + section + image_rel, image_bytes);
    if (encoding == 8u) memcpy(vram + palette_offset, dgn + section + palette_rel, 32u);
    memcpy(descriptor, result, sizeof(result));
    return 1;
}
