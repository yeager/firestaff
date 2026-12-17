#include "theron_v1_adpcm_dma.h"

/* Ares PCE PCD::power uses 9,216,900 Hz. The pinned reference
 * estimates 20 PCD clocks for RAM read/write and SCSI ACK.
 * Master Hz / PCD Hz reduces to 37500 / 16093. */
static bool deadline(uint64_t now,uint64_t *due)
{
    uint64_t phase=((now%37500u)*16093u)%37500u;
    uint64_t ticks=(20u*37500u-phase+16092u)/16093u;
    if (ticks>UINT64_MAX-now) return false;
    *due=now+ticks;
    return true;
}
bool theron_v1_adpcm_dma_bind(TheronV1AdpcmDma *d,Theron_V1_AdpcmDevice *device,
    uint8_t *enabled)
{
    if (!d || !device || !enabled) return false;
    *d=(TheronV1AdpcmDma){.device=device,.enabled=enabled,.bound=true};
    return true;
}
bool theron_v1_adpcm_dma_read(TheronV1AdpcmDma *d,uint8_t port,uint64_t now,uint8_t *v)
{
    if (!d || !d->bound || !v) return false;
    switch (port) {
    case 0x0a:
        if (!deadline(now,&d->read_due)) return false;
        *v=d->read_data; d->read_pending=true; return true;
    case 0x0c:
        *v=(uint8_t)((d->end ? 1u : 0u)|(d->write_pending ? 4u : 0u)|
            (d->device->busy ? 8u : 0u)|(d->read_pending ? 0x80u : 0u));
        return true;
    case 0x0d:
        *v=(uint8_t)(d->control|(d->device->busy ? 0x20u : 0u)); return true;
    default: return false;
    }
}
bool theron_v1_adpcm_dma_write(TheronV1AdpcmDma *d,uint8_t port,uint64_t now,uint8_t v)
{
    if (!d || !d->bound) return false;
    switch (port) {
    case 8: d->latch=(uint16_t)((d->latch&0xff00u)|v); break;
    case 9: d->latch=(uint16_t)((d->latch&0x00ffu)|((uint16_t)v<<8)); break;
    case 0x0a:
        if (!deadline(now,&d->write_due)) return false;
        d->write_data=v; d->write_pending=true; return true;
    case 0x0d:
        if (v&0x80u) {
            Theron_V1_AdpcmDevice *device=d->device;
            uint8_t *enabled=d->enabled;
            bool ack_pending=d->dma_ack_pending;
            theron_v1_adpcm_stop(device);
            *d=(TheronV1AdpcmDma){.device=device,.enabled=enabled,
                .dma_ack_pending=ack_pending,.bound=true};
            return true;
        }
        /* Register-triggered playback needs a timed decoder clock. */
        if (v&0x20u) return false;
        theron_v1_adpcm_stop(d->device);
        if (!(d->control&2u) && (v&2u))
            d->write_address=(uint16_t)(d->latch-((v&1u) ? 0u : 1u));
        if (!(d->control&8u) && (v&8u))
            d->read_address=(uint16_t)(d->latch-((v&4u) ? 0u : 1u));
        d->control=v&0x5fu;
        if (v&0x10u) { d->length=d->latch; d->end=false; }
        return true;
    default: return false;
    }
    if (d->control&0x10u) d->length=d->latch;
    return true;
}
uint64_t theron_v1_adpcm_dma_next_event(const TheronV1AdpcmDma *d)
{
    uint64_t next=UINT64_MAX;
    if (!d || !d->bound) return next;
    if (d->write_pending) next=d->write_due;
    if (d->read_pending && d->read_due<next) next=d->read_due;
    return next;
}
bool theron_v1_adpcm_dma_sync(TheronV1AdpcmDma *d,TheronV1CdDrive *cd,uint64_t now)
{
    if (!d || !d->bound || !cd || !cd->bound || cd->now!=now) return false;
    if (d->dma_ack_pending && !cd->ack_pending) {
        /* SCSI clears DMA when ACK completes into a control phase. */
        if (cd->phase==THERON_CD_STATUS || cd->phase==THERON_CD_MESSAGE)
            *d->enabled&=(uint8_t)~3u;
        d->dma_ack_pending=false;
    }
    if (d->write_pending && d->write_due<=now) {
        d->half=d->length<0x8000u;
        if (!(d->control&0x10u) && d->length<0xffffu) ++d->length;
        if (!theron_v1_adpcm_write(d->device,d->write_address,&d->write_data,1)) return false;
        ++d->write_address; d->write_pending=false;
    }
    if (d->read_pending && d->read_due<=now) {
        if (!theron_v1_adpcm_read(d->device,d->read_address,&d->read_data,1)) return false;
        ++d->read_address; d->read_pending=false;
        d->half=d->length<0x8000u;
        if (!(d->control&0x10u)) {
            if (d->length) --d->length;
            else { d->half=false; d->end=true; }
        }
    }
    if ((*d->enabled&3u) && !d->write_pending && cd->phase==THERON_CD_DATA_IN &&
        cd->req && !cd->ack) {
        uint64_t due;
        uint8_t byte;
        if (!deadline(now,&due) || !theron_v1_cd_drive_read(cd,0x1ff808u,&byte) ||
            !cd->ack_pending) return false;
        /* The SCSI ACK and ADPCM RAM write share the reference's
         * 20-clock delay. CD ACK settles before the RAM commit. */
        cd->ack_due=due;
        d->dma_ack_pending=true;
        d->write_due=due; d->write_data=byte; d->write_pending=true;
    }
    return true;
}
