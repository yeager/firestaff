#include "nexus_v1_magic_target.h"

static int target_matches(const uint8_t *p)
{
    return p[0] == 0 && p[1] == 10;
}

int nexus_v1_magic_target_find(const uint8_t *row, size_t row_size,
    uint32_t global_mode, const uint8_t *entries, size_t entries_size,
    Nexus_V1_MagicTarget *target)
{
    int i;
    if (!row || row_size < 0x116u || !target ||
        (global_mode && (!entries || entries_size < 512u * 4u)))
        return -1;
    /* 0602c4dc scans the global list in ascending order when enabled. */
    if (global_mode) {
        for (i = 0; i < 512; ++i) {
            size_t offset = (size_t)i * 4u;
            if (target_matches(entries + offset)) {
                *target = (Nexus_V1_MagicTarget){-1 - i, 1, offset};
                return 1;
            }
        }
    }
    /* 0602c502 checks the two champion entries in reverse order. */
    for (i = 1; i >= 0; --i) {
        size_t offset = 0x110u + (size_t)i * 4u;
        if (target_matches(row + offset)) {
            *target = (Nexus_V1_MagicTarget){i, 0, offset};
            return 1;
        }
    }
    return 0;
}
