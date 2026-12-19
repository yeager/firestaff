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

int nexus_v1_title_nbg0_copy_source(const uint8_t *title_bin, size_t title_size,
                                    uint8_t *vram, size_t vram_size)
{
    if (!vram || vram_size < 0x80000U ||
        !title_source_valid(title_bin, title_size)) return 0;
    memmove(vram + 0xd404U, title_bin + 0xb8a2U, 921U);
    return 1;
}

typedef struct {
    size_t source, destination, width, height, source_stride, destination_stride;
} TitleBitmapTransfer;

int nexus_v1_title_nbg0_build_bitmap(const uint8_t *title_bin, size_t title_size,
                                    uint8_t *bitmap, size_t bitmap_size)
{
    /* The first four transfers correspond to the retained SH-2 copy calls
     * at frames 6893 and 7715. The final span is the frame-7716 copy. */
    static const TitleBitmapTransfer transfers[] = {
        {0x2526U, 0x1008U, 304U, 104U, 304U, 512U},
        {0xa2b6U, 0xf650U, 160U, 28U, 160U, 512U},
        {0xb646U, 0xd008U, 304U, 22U, 304U, 512U},
        {0xd276U, 0x18020U, 256U, 16U, 256U, 512U},
        {0xb8a2U, 0xd404U, 921U, 1U, 921U, 921U}
    };
    uintptr_t source_address, destination_address;
    size_t i, row;
    if (!bitmap || bitmap_size < NEXUS_V1_TITLE_NBG0_BITMAP_BYTES ||
        !title_menu_source_valid(title_bin, title_size)) return 0;
    source_address = (uintptr_t)title_bin;
    destination_address = (uintptr_t)bitmap;
    if ((source_address <= destination_address &&
         destination_address - source_address < title_size) ||
        (destination_address < source_address &&
         source_address - destination_address < NEXUS_V1_TITLE_NBG0_BITMAP_BYTES))
        return 0;
    memset(bitmap, 0, NEXUS_V1_TITLE_NBG0_BITMAP_BYTES);
    for (i = 0; i < sizeof(transfers) / sizeof(transfers[0]); ++i) {
        const TitleBitmapTransfer *t = &transfers[i];
        for (row = 0; row < t->height; ++row)
            memcpy(bitmap + t->destination + row * t->destination_stride,
                   title_bin + t->source + row * t->source_stride, t->width);
    }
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
