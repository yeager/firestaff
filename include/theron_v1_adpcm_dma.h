#ifndef THERON_V1_ADPCM_DMA_H
#define THERON_V1_ADPCM_DMA_H
#include "theron_v1_adpcm_device.h"
#include "theron_v1_cd_drive.h"

/* PC Engine CD ADPCM bus. The caller owns the decoder and DMA-enable latch.
 * Time is measured in project master ticks from the common power-on epoch. */
typedef struct {
    Theron_V1_AdpcmDevice *device;
    uint8_t *enabled;
    uint64_t write_due,read_due;
    uint16_t latch,write_address,read_address,length;
    uint8_t control,write_data,read_data;
    bool write_pending,read_pending,dma_ack_pending,half,end,bound;
} TheronV1AdpcmDma;

bool theron_v1_adpcm_dma_bind(TheronV1AdpcmDma *,Theron_V1_AdpcmDevice *,
    uint8_t *dma_enable);
bool theron_v1_adpcm_dma_read(TheronV1AdpcmDma *,uint8_t port,
    uint64_t now,uint8_t *);
bool theron_v1_adpcm_dma_write(TheronV1AdpcmDma *,uint8_t port,
    uint64_t now,uint8_t);
/* Run after the CD drive has reached now. Commit due RAM operations before
 * accepting a new SCSI byte. next_event permits the clock owner to split
 * advances at RAM deadlines and CD request/acknowledge edges. */
bool theron_v1_adpcm_dma_sync(TheronV1AdpcmDma *,TheronV1CdDrive *,uint64_t now);
uint64_t theron_v1_adpcm_dma_next_event(const TheronV1AdpcmDma *);
#endif
