#include "nexus_v1_title_nbg0_source.h"

#include <string.h>

static int title_source_valid(const uint8_t *title_bin, size_t title_size)
{
    uint64_t fingerprint = UINT64_C(1469598103934665603);
    size_t i;
    if (!title_bin || title_size != 112216U) return 0;
    for (i = 0; i < title_size; ++i) {
        fingerprint ^= title_bin[i];
        fingerprint *= UINT64_C(1099511628211);
    }
    return fingerprint == UINT64_C(0x064414f722d0409c);
}

static int title_menu_source_valid(const uint8_t *title_bin, size_t title_size)
{
    uint64_t fingerprint = UINT64_C(1469598103934665603);
    size_t i;
    if (!title_bin || title_size != 112216U) return 0;
    for (i = 0; i < title_size; ++i) {
        fingerprint ^= title_bin[i];
        fingerprint *= UINT64_C(1099511628211);
    }
    return fingerprint == UINT64_C(0x064414f722d0409c) ||
           fingerprint == UINT64_C(0xf512153befe61770) ||
           fingerprint == UINT64_C(0xf65c7ba80016f715);
}

int nexus_v1_title_nbg0_source_valid(const uint8_t *title_bin, size_t title_size)
{
    return title_menu_source_valid(title_bin, title_size);
}

int nexus_v1_title_nbg0_copy_source(const uint8_t *title_bin, size_t title_size,
                                    uint8_t *vram, size_t vram_size)
{
    if (!vram || vram_size < 0x80000U ||
        !title_source_valid(title_bin, title_size)) return 0;
    memmove(vram + 0xd404U, title_bin + 0xb8a2U, 921U);
    return 1;
}

static unsigned title_be16(const uint8_t *p)
{
    return ((unsigned)p[0] << 8) | p[1];
}

static uint32_t title_be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
        ((uint32_t)p[2] << 8) | p[3];
}

typedef struct {
    size_t source, destination, width, height;
} TitleTitlTransfer;

static int title_resource_range(const uint8_t *data, size_t size, uint32_t tag,
    uint32_t index, uint32_t *start, uint32_t *end)
{
    size_t count, i;
    if (!data || size < 24u || memcmp(data, "RES*", 4)) return 0;
    count = title_be16(data + 8);
    if (count > (size - 24u) / 12u || memcmp(data + 12u + count * 12u, "LAST", 4))
        return 0;
    for (i = 0; i < count; ++i) {
        const uint8_t *entry = data + 12u + i * 12u;
        if (title_be32(entry) == tag && title_be32(entry + 4) == index) {
            uint32_t first = title_be32(entry + 8);
            uint32_t next = i + 1u < count ? title_be32(entry + 20) : (uint32_t)size;
            if (first < 12u + (count + 1u) * 12u || first >= next || next > size)
                return 0;
            *start = first;
            *end = next;
            return 1;
        }
    }
    return 0;
}

int nexus_v1_title_nbg0_titl_record_matches(const uint8_t *title_bin, size_t title_size,
    unsigned titl_id, const uint8_t *record, size_t available)
{
    uint32_t start, end;
    if (!record || titl_id >= 4u || !title_menu_source_valid(title_bin, title_size) ||
        !title_resource_range(title_bin, title_size, UINT32_C(0x5449544c),
            titl_id, &start, &end) || end - start > available) return 0;
    return !memcmp(record, title_bin + start, end - start);
}

static int title_titl_transfer(const uint8_t *title_bin, size_t title_size,
    unsigned titl_id, unsigned x, unsigned y, TitleTitlTransfer *transfer)
{
    static const unsigned widths[] = {304,160,304,256};
    static const unsigned heights[] = {104,28,22,16};
    const uint8_t *record;
    uint32_t offset, next;
    size_t width, height;
    if (titl_id >= 4) return 0;
    width = widths[titl_id];
    height = heights[titl_id];
    if (x > 512U - width || y > 256U - height) return 0;
    if (!title_resource_range(title_bin, title_size, UINT32_C(0x5449544c),
            titl_id, &offset, &next)) return 0;
    if (offset > title_size || next > title_size || next < offset ||
        next - offset != 14U + 512U + width * height + 2U) return 0;
    record = title_bin + offset;
    if (memcmp(record, "TITL", 4) || title_be32(record + 4) != titl_id ||
        memcmp(record + 8, "PP", 2) || title_be16(record + 10) != width ||
        title_be16(record + 12) != height) return 0;
    *transfer = (TitleTitlTransfer){offset + 526U, (size_t)y * 512U + x, width, height};
    return 1;
}

static void title_titl_copy(const uint8_t *title_bin, uint8_t *bitmap,
    const TitleTitlTransfer *transfer)
{
    size_t row;
    for (row = 0; row < transfer->height; ++row)
        memcpy(bitmap + transfer->destination + row * 512U,
               title_bin + transfer->source + row * transfer->width, transfer->width);
}

int nexus_v1_title_nbg0_copy_titl(const uint8_t *title_bin, size_t title_size,
    unsigned titl_id, unsigned x, unsigned y, uint8_t *bitmap, size_t bitmap_size)
{
    TitleTitlTransfer transfer;
    uintptr_t source = (uintptr_t)title_bin, destination = (uintptr_t)bitmap;
    if (!bitmap || bitmap_size < NEXUS_V1_TITLE_NBG0_BITMAP_BYTES ||
        !title_menu_source_valid(title_bin, title_size) ||
        (source <= destination && destination - source < title_size) ||
        (destination < source && source - destination < NEXUS_V1_TITLE_NBG0_BITMAP_BYTES) ||
        !title_titl_transfer(title_bin, title_size, titl_id, x, y, &transfer)) return 0;
    title_titl_copy(title_bin, bitmap, &transfer);
    return 1;
}

int nexus_v1_title_nbg0_build_bitmap(const uint8_t *title_bin, size_t title_size,
                                    uint8_t *bitmap, size_t bitmap_size)
{
    /* The first four transfers use the TITL directory and the source region
     * coordinates. The final span is the frame-7716 copy. */
    static const unsigned x[] = {8,80,8,32}, y[] = {8,123,104,192};
    TitleTitlTransfer transfers[4];
    uintptr_t source_address, destination_address;
    size_t i;
    if (!bitmap || bitmap_size < NEXUS_V1_TITLE_NBG0_BITMAP_BYTES ||
        !title_menu_source_valid(title_bin, title_size)) return 0;
    source_address = (uintptr_t)title_bin;
    destination_address = (uintptr_t)bitmap;
    if ((source_address <= destination_address &&
         destination_address - source_address < title_size) ||
        (destination_address < source_address &&
         source_address - destination_address < NEXUS_V1_TITLE_NBG0_BITMAP_BYTES))
        return 0;
    for (i = 0; i < 4; ++i)
        if (!title_titl_transfer(title_bin, title_size, (unsigned)i, x[i], y[i],
                &transfers[i])) return 0;
    memset(bitmap, 0, NEXUS_V1_TITLE_NBG0_BITMAP_BYTES);
    for (i = 0; i < 4; ++i) title_titl_copy(title_bin, bitmap, &transfers[i]);
    memcpy(bitmap + 0xd404U, title_bin + 0xb8a2U, 921U);
    return 1;
}

int nexus_v1_title_nbg0_build_palette(const uint8_t *title_bin, size_t title_size,
                                      uint8_t *palette, size_t palette_size)
{
    if (!palette || palette_size < NEXUS_V1_TITLE_NBG0_PALETTE_BYTES ||
        !title_menu_source_valid(title_bin, title_size)) return 0;
    memmove(palette, title_bin + 0x2326U, NEXUS_V1_TITLE_NBG0_PALETTE_BYTES);
    return 1;
}

int nexus_v1_title_build_back_table(const uint8_t *dm, size_t dm_size,
                                    uint8_t *vram, size_t vram_size)
{
    uint64_t fingerprint = UINT64_C(1469598103934665603);
    size_t i;
    if (!dm || dm_size != 555144U || !vram || vram_size < 0x80000U) return 0;
    for (i = 0; i < dm_size; ++i) {
        fingerprint ^= dm[i];
        fingerprint *= UINT64_C(1099511628211);
    }
    if (fingerprint != UINT64_C(0x8d82bb551f4c5b67)) return 0;
    /* SH-2 06038c02 clears 448 stack bytes and passes them to
     * 06084034 for the word copy to 25e7f000. */
    memset(vram + 0x7f000U, 0, 224U * 2U);
    return 1;
}
