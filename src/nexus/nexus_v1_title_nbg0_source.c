#include "nexus_v1_title_nbg0_source.h"

#include <string.h>

int nexus_v1_title_nbg0_copy_source(const uint8_t *title_bin, size_t title_size,
                                    uint8_t *vram, size_t vram_size)
{
    uint64_t fingerprint = UINT64_C(1469598103934665603);
    size_t i;
    if (!title_bin || !vram || title_size != 112216U || vram_size < 0x80000U)
        return 0;
    for (i = 0; i < title_size; ++i) {
        fingerprint ^= title_bin[i];
        fingerprint *= UINT64_C(1099511628211);
    }
    /* Same retail identity used by the title source loader. */
    if (fingerprint != UINT64_C(0x064414f722d0409c)) return 0;
    memmove(vram + 0xd404U, title_bin + 0xb8a2U, 921U);
    return 1;
}
