#ifndef NEXUS_V1_MEMORY_ARENAS_H
#define NEXUS_V1_MEMORY_ARENAS_H

#include <stddef.h>
#include <stdint.h>

/* Apply the allocator setup prefix at 060281C2..060281DE.
 * The low image represents 00200000..002FFFFF and the high image
 * represents 06000000..060FFFFF, both in Saturn bus byte order.
 * Sizes are bytes. The original stores sizes in eight-byte units.
 * The later file loads and allocations remain the caller's responsibility.
 * Failure leaves both images unchanged. */
int nexus_v1_memory_arenas_initialize(uint8_t *low, size_t low_size,
    uint8_t *high, size_t high_size, uint32_t first_base, uint32_t first_bytes,
    uint32_t second_base, uint32_t second_bytes);

#endif
