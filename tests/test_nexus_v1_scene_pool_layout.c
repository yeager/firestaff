#include "nexus_v1_scene_pool_layout.h"
#include "nexus_v1_scene_vram_pool.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    /* Header values reconstructed from the title pool words in the pinned
     * Ymir title-hud WRAM snapshot. The low two bits of header word 1 are
     * unobservable after rounding. */
    const uint8_t header[12] = {0x06,0x00,0x00,0x60,0x00,0xc0};
    const uint16_t words[7] = {0x604,0x604,0x60,0x18,0xc0,0xc0,0x3307};
    const uint32_t pointers[4] = {0x25c00020,0x25c0c0a0,0x25c0c3a0,0x25c18420};
    Nexus_V1_ScenePoolLayout layout, old;
    static uint8_t vram[0x80000];
    uint32_t head = 0, allocation = 0;
    size_t off;
    memset(&layout, 0, sizeof(layout));
    assert(nexus_v1_scene_pool_layout(header, sizeof(header), 0x25c00000, &layout));
    assert(!memcmp(layout.words, words, sizeof(words)));
    assert(!memcmp(layout.pointers, pointers, sizeof(pointers)));
    assert(layout.free_head == 0x25c19f20);
    old = layout;
    assert(!nexus_v1_scene_pool_layout(header, 5, 0x25c00000, &layout));
    assert(!memcmp(&old, &layout, sizeof(old)));
    memset(vram, 0xa5, sizeof(vram));
    assert(!nexus_v1_scene_pool_initialize(header, sizeof(header), vram,
        sizeof(vram) - 1u, &head) && head == 0 && vram[0] == 0xa5);
    assert(nexus_v1_scene_pool_initialize(header, sizeof(header), vram,
        sizeof(vram), &head) && head == 0x25c19f20);
    off = head - 0x25c00000u;
    assert(vram[off - 1] == 0xa5 && vram[off] == 0 &&
        vram[off + 1] == 0 && vram[off + 2] == 0 && vram[off + 3] == 0 &&
        vram[off + 4] == 0x33 && vram[off + 5] == 0x07 &&
        vram[off + 6] == 0xa5);
    assert(nexus_v1_scene_vram_allocate(vram, sizeof(vram), &head, 3, &allocation));
    assert(nexus_v1_scene_vram_release(vram, sizeof(vram), &head, allocation, 3));
    assert(head == 0x25c19f20 && vram[off + 4] == 0x33 && vram[off + 5] == 0x07);
    puts("PASS Nexus scene pool layout");
    return 0;
}
