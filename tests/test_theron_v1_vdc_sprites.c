#include "theron_v1_vdc_sprites.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint8_t vram[65536], sat[512];
static uint16_t line[1024];

static void sprite(unsigned index, unsigned y, unsigned x, unsigned pattern,
                   unsigned flags)
{
    uint8_t *p = sat + index * 8u;
    unsigned words[] = {y, x, pattern, flags};
    for (unsigned i = 0; i < 4; ++i) {
        p[2u * i] = (uint8_t)words[i];
        p[2u * i + 1u] = (uint8_t)(words[i] >> 8u);
    }
}

static void word(unsigned address, unsigned value)
{
    vram[2u * address] = (uint8_t)value;
    vram[2u * address + 1u] = (uint8_t)(value >> 8u);
}

static void clear(void)
{
    memset(vram, 0, sizeof(vram));
    memset(sat, 0, sizeof(sat));
    memset(line, 0, sizeof(line));
}

int main(void)
{
    clear();
    sprite(0, 64, 32, 0, 0x0082);
    word(0, 0x8001);
    word(16, 0x8000);
    assert(theron_v1_vdc_sprite_scanline(vram, sat, 0, 0, 32, line));
    assert(line[0] == 0x123 && line[15] == 0x121 && line[1] == 0);

    /* A lower-numbered sprite wins even when it is behind the background. */
    clear();
    sprite(0, 64, 32, 0, 1);
    sprite(1, 64, 32, 2, 0x0082);
    word(0, 0x8000);
    word(64, 0x8000);
    line[0] = 3;
    assert(theron_v1_vdc_sprite_scanline(vram, sat, 0, 0, 32, line));
    assert(line[0] == 3);
    line[0] = 0;
    assert(theron_v1_vdc_sprite_scanline(vram, sat, 0, 0, 32, line));
    assert(line[0] == 0x111);

    /* Horizontal and vertical flip, including a two-piece sprite. */
    clear();
    sprite(0, 64, 32, 0, 0x8980);
    word(15, 0x8000);
    word(64 + 15, 0x0001);
    assert(theron_v1_vdc_sprite_scanline(vram, sat, 0, 0, 32, line));
    assert(line[0] == 0x101 && line[31] == 0x101);

    /* MWR mode 5 selects the upper two planes. */
    clear();
    sprite(0, 64, 32, 1, 0x0080);
    word(32, 0x8000);
    word(48, 0x4000);
    assert(theron_v1_vdc_sprite_scanline(vram, sat, 4, 0, 32, line));
    assert(line[0] == 0x101 && line[1] == 0x102);

    /* Only the first sixteen pieces participate in a scanline. */
    clear();
    for (unsigned i = 0; i < 16; ++i) sprite(i, 64, 32, 0, 0);
    sprite(16, 64, 48, 2, 0x0080);
    word(64, 0x8000);
    assert(theron_v1_vdc_sprite_scanline(vram, sat, 0, 0, 32, line));
    assert(line[16] == 0);

    line[0] = 42;
    assert(!theron_v1_vdc_sprite_scanline(vram, sat, 0, 0, 1025, line));
    assert(!theron_v1_vdc_sprite_scanline(vram, sat, 0, 1024, 32, line));
    assert(!theron_v1_vdc_sprite_scanline(NULL, sat, 0, 0, 32, line));
    assert(line[0] == 42);
    puts("PASS: HuC6270 sprite scanlines");
    return 0;
}
