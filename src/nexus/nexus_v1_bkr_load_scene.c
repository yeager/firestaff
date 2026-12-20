#include "nexus_v1_bkr_load_scene.h"

#include <stdlib.h>
#include <string.h>

int nexus_v1_bkr_compose_first_load_scene(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *display,
    const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *menu, size_t menu_size, const uint8_t *rlowfix, size_t rlowfix_size,
    const uint8_t *rhifix, size_t rhifix_size, unsigned animation_index,
    Nexus_V1_Vdp2SceneGameplayReceipt *receipt)
{
    struct Buffers {
        uint8_t plane[NEXUS_FB_W * NEXUS_FB_H];
        uint8_t vram[0x80000], cram[0x1000];
    } *buffers;
    Nexus_V1_Vdp2SceneInput bound;
    uint16_t palette[256];
    unsigned x, y;
    int ok = 0;
    if (receipt) memset(receipt, 0, sizeof(*receipt));
    if (!output || !receipt || !display || !display->display_state_verified ||
        !display->display || !display->vram || display->vram_size != 0x80000U ||
        !display->cram || display->cram_size != 0x1000U || !display->registers ||
        display->registers_size < 0x120U) return 0;
    /* The observed bitmap is at VRAM zero with zero scroll and color offset. */
    if (!(display->registers[0x21] & 1U) || (display->registers[0x2d] & 7U) ||
        (display->registers[0x3d] & 7U) || (display->registers[0xe5] & 7U) ||
        (display->registers[0x29] & 0x0cU)) return 0;
    for (x = 0x70U; x < 0x78U; ++x)
        if (display->registers[x]) return 0;
    buffers = malloc(sizeof(*buffers));
    if (!buffers) return 0;
    if (!nexus_v1_saturn_bkr_compose_first_load_slot_nbg0(entry, menu, menu_size,
            rlowfix, rlowfix_size, buffers->plane, sizeof(buffers->plane)) ||
        !nexus_v1_saturn_bkr_load_nbg0_palette(menu, menu_size, rhifix, rhifix_size,
            animation_index, palette, 256U)) goto done;
    memcpy(buffers->vram, display->vram, sizeof(buffers->vram));
    memcpy(buffers->cram, display->cram, sizeof(buffers->cram));
    for (y = 0; y < NEXUS_FB_H; ++y) {
        const uint8_t *row = buffers->plane + y * NEXUS_FB_W;
        memcpy(buffers->vram + y * 512U, row, NEXUS_FB_W);
        for (x = 0; x < NEXUS_FB_W; ++x) {
            unsigned index = row[x];
            if (!index) continue;
            buffers->cram[index * 2U] = (uint8_t)(palette[index] >> 8);
            buffers->cram[index * 2U + 1U] = (uint8_t)palette[index];
        }
    }
    bound = *display;
    bound.vram = buffers->vram;
    bound.cram = buffers->cram;
    ok = nexus_v1_vdp2_scene_compose_gameplay(output, &bound, receipt);
done:
    free(buffers);
    return ok;
}
