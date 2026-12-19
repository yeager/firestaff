#ifndef THERON_V1_VDC_VRR_H
#define THERON_V1_VDC_VRR_H

#include "theron_v1_vdc_write_transport.h"

/* Buffered VRAM read state. Status/IRQ reads are outside this helper. */
typedef struct {
    uint16_t buffer;
    bool valid;
} Theron_V1_VdcVrr;

void theron_v1_vdc_vrr_init(Theron_V1_VdcVrr *vrr);
/* Call after writing the high byte of MARR ($01). Prefetch at the
 * current MARR without advancing it. PCE Fast vdc.cpp VDC_Write. */
void theron_v1_vdc_vrr_marr_loaded(Theron_V1_VdcVrr *vrr,
    Theron_V1_VdcWriteTransport *ports, const uint8_t vram[65536]);
/* Read port 2 or 3. A high-byte read with VWR/VRR selected advances
 * MARR using the live increment, then prefetches. PCE Fast vdc.h VDC_Read.
 * An invalid initial unmapped read is rejected. */
bool theron_v1_vdc_vrr_read(Theron_V1_VdcVrr *vrr,
    Theron_V1_VdcWriteTransport *ports, const uint8_t vram[65536],
    uint8_t port, uint8_t *value);

#endif
