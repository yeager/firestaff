#ifndef THERON_V1_ADPCM_DMA_H
#define THERON_V1_ADPCM_DMA_H
#include "theron_v1_adpcm_device.h"
#include "theron_v1_cd_drive.h"

/* PC Engine CD ADPCM bus. The caller owns the decoder and DMA-enable latch.
 * Time is measured in project master ticks from the common power-on epoch. */
#define THERON_V1_ADPCM_PCM_EVENTS 8192u
typedef struct { uint64_t tick; int16_t sample; } TheronV1AdpcmPcmEvent;
typedef struct TheronV1AdpcmDma {
    Theron_V1_AdpcmDevice *device;
    uint8_t *enabled;
    uint64_t write_due,read_due;
    uint16_t latch,write_address,read_address,length;
    uint8_t control,write_data,read_data;
    uint64_t sample_due,rate_epoch,mix_tick,mix_remainder;
    unsigned pcm_head,pcm_count;
    uint32_t host_rate;
    uint8_t divider,sample_byte;
    int16_t mix_sample;
    bool playing,low_nibble;
    TheronV1AdpcmPcmEvent pcm[THERON_V1_ADPCM_PCM_EVENTS];
    bool write_pending,read_pending,dma_ack_pending,half,end,bound;
} TheronV1AdpcmDma;

bool theron_v1_adpcm_dma_bind(TheronV1AdpcmDma *,Theron_V1_AdpcmDevice *,
    uint8_t *dma_enable,uint32_t host_rate);
bool theron_v1_adpcm_dma_read(TheronV1AdpcmDma *,uint8_t port,
    uint64_t now,uint8_t *);
bool theron_v1_adpcm_dma_write(TheronV1AdpcmDma *,uint8_t port,
    uint64_t now,uint8_t);
/* Run after the CD drive has reached now. Commit due RAM operations before
 * accepting a new SCSI byte. next_event permits the clock owner to split
 * advances at RAM deadlines and CD request/acknowledge edges. */
bool theron_v1_adpcm_dma_sync(TheronV1AdpcmDma *,TheronV1CdDrive *,uint64_t now);
uint64_t theron_v1_adpcm_dma_next_event(const TheronV1AdpcmDma *);
/* Consume native register-playback events at the host frame rate. */
void theron_v1_adpcm_dma_mix(TheronV1AdpcmDma *,uint32_t rate,int16_t *,size_t frames);
#endif
