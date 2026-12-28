#ifndef CSB_V1_FMTOWNS_CURSOR_H
#define CSB_V1_FMTOWNS_CURSOR_H

#include "asset_find_by_hash.h"
#include <string.h>

/* IO.C F0073/F0547 uses 18x18 packed 4bpp G0042/G0043.
 * The two retail executables contain these immutable bitmaps separated
 * by a two-byte alignment gap.
 * Color 1 is transparent in the F31 pointer sprite. */
static inline int csb_v1_fmtowns_cursor_decode(
    const uint8_t *exe, size_t size, int japanese,
    uint8_t arrow[18 * 18], uint8_t hand[18 * 18])
{
    const char *md5 = japanese ? "e84d203f0cb632615e3c3b71b0d98cde"
                               : "95007a493c1e868b63edbcc3008ebf85";
    size_t offset = japanese ? 173500u : 173028u;
    if (!exe || !arrow || !hand || offset + 326u > size ||
        !asset_memory_matches_md5(exe, size, md5)) return 0;
    for (size_t i = 0; i < 324u; ++i) {
        uint8_t a = exe[offset + i / 2u];
        uint8_t h = exe[offset + 164u + i / 2u];
        arrow[i] = (uint8_t)((i & 1u) ? a & 15u : a >> 4);
        hand[i] = (uint8_t)((i & 1u) ? h & 15u : h >> 4);
    }
    return 1;
}

/* F0073: status names and the inventory owner retain the arrow. */
static inline int csb_v1_fmtowns_cursor_is_hand(
    int x, int y, int count, int inventory, int use_hand)
{
    if (y >= 169 || x >= 274) return 0;
    if (y <= 28) {
        int index = x / 69;
        if (x < 0 || index >= count || x % 69 > 42) return use_hand;
        if (index + 1 == inventory || y <= 6) return 0;
    } else if (x >= 224) return 0;
    return use_hand;
}
#endif
