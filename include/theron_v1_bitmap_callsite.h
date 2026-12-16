#ifndef THERON_V1_BITMAP_CALLSITE_H
#define THERON_V1_BITMAP_CALLSITE_H

#include "theron_v1_bitmap_chain.h"
#include "theron_v1_bitmap_mapped_bus.h"
#include "theron_v1_vdc_device.h"

typedef struct {
    TheronV1BitmapMappedBus *mapping;
    TheronV1BitmapChain chain;
    uint8_t mpr[8], accumulator;
    uint16_t next_pc;
    unsigned tiles, tile_limit;
    bool done;
} TheronV1BitmapCallsite;

/* Enter an authenticated, observed $B920 call site after its caller has
 * prepared $07 and MPR5. return_address is the raw JSR return address.
 * The mapping and its physical memory must outlive the operation.
 * This boundary covers the five JP/US source sites listed in the evidence
 * document. It does not choose when the game calls them. */
bool theron_v1_bitmap_callsite_start(TheronV1BitmapCallsite *state,
    TheronV1BitmapMappedBus *mapping, uint16_t return_address, bool us,
    bool decimal_mode);

/* Execute at most one tile on the live VDC. DONE includes the $B985
 * restore and continuation. A false result can follow earlier successful
 * tiles, which remain committed. Do not retry after an external mapping
 * or memory change without restoring the source state. */
bool theron_v1_bitmap_callsite_step(TheronV1BitmapCallsite *state,
    Theron_V1_VdcDevice *device);

#endif
