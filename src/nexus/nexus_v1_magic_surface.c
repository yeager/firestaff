#include "nexus_v1_magic_surface.h"
#include "nexus_v1_bpk_archive.h"

#include <string.h>

int nexus_v1_magic_surface_decode(const uint8_t *menu, size_t menu_size,
    unsigned selection, uint8_t *pixels, size_t capacity)
{
    /* Japanese MENU.BPK SHA-256 740ab2a864f04b89… . The runtime FNV
     * receipt follows nexus_v1_bpk_load_panel_base. Paired Ymir command 88
     * binds composer values 0..5 to PRS3 entries 107..112. See
     * docs/nexus/nexus_magic.md for the source and capture limits. */
    uint64_t hash = UINT64_C(14695981039346656037);
    uint8_t decoded[NEXUS_V1_MAGIC_SURFACE_BYTES];
    Nexus_V1_BpkSurfaceEntry surface;
    size_t i, written = 0;
    if (!menu || menu_size != 89060U || selection >= 6U || !pixels ||
        capacity < sizeof(decoded)) return 0;
    for (i = 0; i < menu_size; ++i) {
        hash ^= menu[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0x1168fc3639471580)) return 0;
    if (nexus_v1_bpk_archive_decode_surface(menu, menu_size, 107U + selection,
            decoded, sizeof(decoded), &surface, &written) != NEXUS_V1_BPK_DECODE_OK ||
        surface.width != NEXUS_V1_MAGIC_SURFACE_WIDTH ||
        surface.height != NEXUS_V1_MAGIC_SURFACE_HEIGHT ||
        surface.layout.surface_class != NEXUS_V1_BPK_SURFACE_INDEXED_8BPP ||
        written != sizeof(decoded)) return 0;
    memcpy(pixels, decoded, sizeof(decoded));
    return 1;
}
