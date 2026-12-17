#include "../src/csb/csb_v1_atari_st_animation_assets.c"
#include <stdio.h>
int main(void)
{
    /* Load palette 0 into slot 5, then try loading palette 1 into
     * the same slot. F1798 keeps the first allocation. */
    const uint8_t script[] = {
        0,3, 0,0, 0,5, 0,1,
        0,3, 0,1, 0,5, 0,1,
        0,8, 0,5, 0,1,
        0,1
    };
    CSB_AtariStLoader loader;
    CSB_V1_AtariStAnimationTraceReceipt trace;
    memset(&loader, 0, sizeof(loader));
    loader.loaded = 1;
    loader.item_count = 87;
    if (!csb_v1_atari_st_animation_trace_loaded(&loader, script,
            sizeof(script), &trace) || !trace.valid) return 2;
    printf("Final palette %u (expected 0)\n", trace.final_palette_item);
    return trace.final_palette_item != 0u;
}
