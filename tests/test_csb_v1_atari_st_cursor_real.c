#include "csb_v1_atari_st_cursor.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static uint64_t cursor_hash(const unsigned char pixels[256])
{
    uint64_t hash = UINT64_C(14695981039346656037);
    for (int i = 0; i < 256; ++i) {
        hash ^= pixels[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}

int main(void)
{
    const char *path = getenv("FIRESTAFF_CSB_ATARI_GRAPHICS");
    CsbStCursor cursor;
    if (!path || !*path) return 77;
    if (!csb_st_cursor_load(path, NULL, 0, &cursor)) {
        fprintf(stderr, "Could not decode the supplied CSB Atari graphics\n");
        return 1;
    }
    /* FNV-1a of the indexed G0042/G0043 pixels in ReDMCSB DATA.C.
     * ST20/ST21 share the verified GRAPHICS.DAT. No artwork is embedded. */
    if (cursor_hash(cursor.arrow) != UINT64_C(0x37079ed2fda62f69) ||
        cursor_hash(cursor.hand) != UINT64_C(0x63a1765450533b75)) {
        fprintf(stderr, "CSB Atari cursor pixels differ from the source\n");
        return 1;
    }
    puts("PASS original CSB Atari arrow and hand cursor pixels");
    return 0;
}
