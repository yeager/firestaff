#ifndef THERON_V1_VDC_WRITE_TRANSPORT_H
#define THERON_V1_VDC_WRITE_TRANSPORT_H

#include <stdbool.h>
#include <stdint.h>

enum { THERON_V1_VDC_VRAM_WORDS = 32768, THERON_V1_VDC_VRAM_BYTES = 65536, THERON_V1_VDC_REGISTER_COUNT = 32 };

/* Write-port transport only. Display timing, reads, DMA and interrupts
 * are outside this state. Initialize with zeroes for a cleared shadow. */
typedef struct {
    uint16_t registers[THERON_V1_VDC_REGISTER_COUNT];
    uint8_t selected;
    uint8_t vwr_low;
} Theron_V1_VdcWriteTransport;

/* Apply a physical port's low two address bits and byte. Returns true
 * when a VWR high-byte write commits a word to caller-owned little-endian VRAM. The
 * optional address receives the mapped word address of that commit.
 * Unmapped MAWR writes advance the address without committing a word.
 * A null transport or VRAM pointer leaves state unchanged. */
bool theron_v1_vdc_write_port(Theron_V1_VdcWriteTransport *transport,
                              uint8_t vram[THERON_V1_VDC_VRAM_BYTES],
                              uint8_t port, uint8_t value,
                              uint16_t *committed_address);

#endif
