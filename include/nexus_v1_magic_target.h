#ifndef NEXUS_V1_MAGIC_TARGET_H
#define NEXUS_V1_MAGIC_TARGET_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    int index;
    int global;
    size_t offset;
} Nexus_V1_MagicTarget;

/* Resolve the target selected by 0602c4ca. The row and optional global
 * entries use Saturn bus byte order. The global list has 512 four-byte
 * entries. A global index is -1 minus its entry number. Return 1 for a
 * target, 0 for no target, or -1 for invalid input. Output changes on success. */
int nexus_v1_magic_target_find(const uint8_t *row, size_t row_size,
    uint32_t global_mode, const uint8_t *entries, size_t entries_size,
    Nexus_V1_MagicTarget *target);

#endif
