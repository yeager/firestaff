#ifndef CSB_V1_ATARI_ST_CURSOR_H
#define CSB_V1_ATARI_ST_CURSOR_H
#include "csb_v1_graphics_atari_st_loader_pc34_compat.h"
#include <string.h>

/* ReDMCSB DATA.C G0042/G0043, IO.C F0073 (Atari branch).
 * GRAPHICS.DAT item 562 stores G0043 at byte 480 and G0042 at byte
 * 608. Both ST20/ST21 English game disks have the same verified file.
 * No cursor artwork is compiled into the program. */
enum { CSB_ST_CURSOR_BYTES = 128, CSB_ST_CURSOR_PIXELS = 256 };
typedef struct { unsigned char arrow[256], hand[256]; } CsbStCursor;
enum { CSB_ST_CURSOR_ARROW, CSB_ST_CURSOR_HAND, CSB_ST_CURSOR_OBJECT };

static inline int csb_st_cursor_decode(const unsigned char *item, size_t size,
                                      CsbStCursor *out)
{
    int which, y, x, plane;
    if (!item || !out || size != 1826u) return 0;
    for (which = 0; which < 2; ++which) {
        const unsigned char *src = item + (which ? 480 : 608);
        unsigned char *dst = which ? out->hand : out->arrow;
        for (y = 0; y < 16; ++y) for (x = 0; x < 16; ++x) {
            unsigned char color = 0;
            for (plane = 0; plane < 4; ++plane)
                color |= (unsigned char)(((src[y*8 + plane*2 + x/8] >>
                        (7 - x%8)) & 1u) << plane);
            dst[y*16+x] = color; /* 12 is transparent */
        }
    }
    return 1;
}

static inline int csb_st_cursor_load(const char *path, const unsigned char *bytes,
                                     size_t size, CsbStCursor *out)
{
    CSB_AtariStLoader loader;
    unsigned char item[1826];
    int ok = 0;
    csb_atari_st_graphics_loader_init(&loader);
    if (out && (bytes && size ? csb_atari_st_graphics_loader_open_bytes(
            &loader, bytes, size) : path && csb_atari_st_graphics_loader_open(
            &loader, path)) &&
        loader.item_count == 563u &&
        csb_atari_st_graphics_loader_read_item(&loader, 562u, item,
                                              sizeof(item)) == (int)sizeof(item))
        ok = csb_st_cursor_decode(item, sizeof(item), out);
    csb_atari_st_graphics_loader_close(&loader);
    return ok;
}

/* Source F0073 chooses the arrow over the message/right panels, the
 * inventory champion and champion names. The current F0069 selection
 * is used only for AUTOSELECT areas. */
static inline int csb_st_cursor_type(int x, int y, int count,
                                     int inventory_ordinal, int leader,
                                     int object_held)
{
    if (x < 0 || y < 0 || x >= 320 || y >= 200) return CSB_ST_CURSOR_ARROW;
    if (y >= 169 || x >= 274) return CSB_ST_CURSOR_ARROW;
    if (y <= 28) {
        int index = x / 69;
        if (index < count && x % 69 <= 42 &&
            (index + 1 == inventory_ordinal || y <= 6))
            return CSB_ST_CURSOR_ARROW;
    } else if (x >= 224) return CSB_ST_CURSOR_ARROW;
    return object_held ? CSB_ST_CURSOR_OBJECT :
           leader >= 0 ? CSB_ST_CURSOR_HAND : CSB_ST_CURSOR_ARROW;
}
#endif
