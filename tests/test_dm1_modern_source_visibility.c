#include "dm1_modern_source_visibility.h"
#include <stdio.h>

int main(void)
{
    /* Original PC34 map0 (5,9) changes 0x94 -> 0x93 -> 0x92 -> 0x91
     * -> 0x90. Its D1 panel exposes the D3C wall ornament at state 3. */
    const unsigned char partial[] = { 0x93u, 0x92u, 0x91u };
    unsigned i;
    if (!dm1_modern_source_square_blocks_view(0x00u) ||
        !dm1_modern_source_square_blocks_view(0x94u) ||
        !dm1_modern_source_square_blocks_view(0x9cu) ||
        dm1_modern_source_square_blocks_view(0x90u) ||
        dm1_modern_source_square_blocks_view(0x95u) ||
        dm1_modern_source_square_blocks_view(0x20u)) return 1;
    for (i = 0; i < sizeof(partial); ++i)
        if (dm1_modern_source_square_blocks_view(partial[i])) {
            fprintf(stderr, "partial door state %u hid source squares\n", i);
            return 1;
        }
    if (dm1_modern_source_door_blocks_view(0x94u, 1, 0, 248) ||
        !dm1_modern_source_door_blocks_view(0x94u, 0, 0, 248) ||
        !dm1_modern_source_door_blocks_view(0x94u, 1, 1, 248) ||
        !dm1_modern_source_door_blocks_view(0x94u, 1, 0, 249) ||
        !dm1_modern_source_door_blocks_view(0x9cu, 0, 0, 248) ||
        dm1_modern_source_door_blocks_view(0x90u, 1, 0, 248)) return 1;
    return 0;
}
