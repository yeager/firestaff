#include "theron_v1_vdc_background.h"
#include "theron_v1_vdc_write_transport.h"
#include "theron_v1_palette.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint8_t vram[65536];

static void compare_bat_pixels(void) {
    for (unsigned address = 0u; address < 32768u; ++address) {
        unsigned bat = vram[2u * address] | ((unsigned)vram[2u * address + 1u] << 8u);
        uint16_t actual;
        uint8_t decoded[64];
        if (bat & 0x0800u) {
            assert(!theron_v1_vdc_background_pixel(vram, (uint16_t)address, 0u, 0u, &actual));
            continue;
        }
        tqr_decode_tile(decoded, vram + (bat & 0x07ffu) * 32u, 4);
        for (unsigned y = 0u; y < 8u; ++y) {
            for (unsigned x = 0u; x < 8u; ++x) {
                unsigned pixel = decoded[y * 8u + x];
                unsigned expected = pixel ? ((bat >> 12u) << 4u) | pixel : 0u;
                assert(theron_v1_vdc_background_pixel(vram, (uint16_t)address, x, y, &actual));
                assert(actual == expected);
            }
        }
    }
}

int main(int argc, char **argv) {
    uint16_t result = 0u;
    /* BAT is away from the test pattern. Exercise every plane value,
     * pixel position and palette group against the source bit layout. */
    for (unsigned group = 0u; group < 16u; ++group) {
        vram[2] = 0x23u;
        vram[3] = (uint8_t)((group << 4u) | 1u);
        for (unsigned color = 0u; color < 16u; ++color) {
            for (unsigned y = 0u; y < 8u; ++y) {
                unsigned base = 0x123u * 32u + y * 2u;
                vram[base] = (color & 1u) ? 0xffu : 0u;
                vram[base + 1u] = (color & 2u) ? 0xffu : 0u;
                vram[base + 16u] = (color & 4u) ? 0xffu : 0u;
                vram[base + 17u] = (color & 8u) ? 0xffu : 0u;
                for (unsigned x = 0u; x < 8u; ++x) {
                    assert(theron_v1_vdc_background_pixel(vram, 1u, x, y, &result));
                    assert(result == (color ? group * 16u + color : 0u));
                }
            }
        }
    }
    memset(vram, 0, sizeof(vram));
    vram[2] = 0x23u;
    vram[3] = 1u;
    vram[0x123u * 32u] = 0x81u;
    vram[0x123u * 32u + 17u] = 0x40u;
    assert(theron_v1_vdc_background_pixel(vram, 1u, 0u, 0u, &result) && result == 1u);
    assert(theron_v1_vdc_background_pixel(vram, 1u, 1u, 0u, &result) && result == 8u);
    assert(theron_v1_vdc_background_pixel(vram, 1u, 7u, 0u, &result) && result == 1u);
    vram[3] |= 8u;
    result = 123u;
    assert(!theron_v1_vdc_background_pixel(vram, 1u, 0u, 0u, &result) && result == 123u);
    assert(!theron_v1_vdc_background_pixel(vram, 32768u, 0u, 0u, &result));
    assert(!theron_v1_vdc_background_pixel(vram, 1u, 8u, 0u, &result));
    assert(!theron_v1_vdc_background_pixel(NULL, 1u, 0u, 0u, &result));
    /* Register writes and the background decoder share the same VRAM. */
    {
        Theron_V1_VdcWriteTransport transport = {{0}, 0u, 0u};
        memset(vram, 0, sizeof(vram));
        assert(!theron_v1_vdc_write_port(&transport, vram, 0u, 0u, NULL));
        assert(!theron_v1_vdc_write_port(&transport, vram, 2u, 0u, NULL));
        assert(!theron_v1_vdc_write_port(&transport, vram, 3u, 0u, NULL));
        assert(!theron_v1_vdc_write_port(&transport, vram, 0u, 2u, NULL));
        assert(!theron_v1_vdc_write_port(&transport, vram, 2u, 1u, NULL));
        assert(theron_v1_vdc_write_port(&transport, vram, 3u, 0x30u, NULL));
        assert(!theron_v1_vdc_write_port(&transport, vram, 0u, 0u, NULL));
        assert(!theron_v1_vdc_write_port(&transport, vram, 2u, 16u, NULL));
        assert(!theron_v1_vdc_write_port(&transport, vram, 3u, 0u, NULL));
        assert(!theron_v1_vdc_write_port(&transport, vram, 0u, 2u, NULL));
        assert(!theron_v1_vdc_write_port(&transport, vram, 2u, 0x80u, NULL));
        assert(theron_v1_vdc_write_port(&transport, vram, 3u, 0u, NULL));
        assert(theron_v1_vdc_background_pixel(vram, 0u, 0u, 0u, &result));
        assert(result == 49u);
    }
    if (argc == 2) {
        FILE *file = fopen(argv[1], "rb");
        assert(file);
        assert(fread(vram, 1u, sizeof(vram), file) == sizeof(vram));
        assert(fgetc(file) == EOF && !ferror(file));
        fclose(file);
        compare_bat_pixels();
        puts("PASS: VRAM background pixels match tile decoder");
    } else {
        assert(argc == 1);
        for (unsigned i = 0u; i < sizeof(vram); ++i)
            vram[i] = (uint8_t)((i * 73u) ^ (i >> 5u) ^ (i >> 9u));
        compare_bat_pixels();
    }
    puts("PASS: theron_v1_vdc_background");
    return 0;
}
