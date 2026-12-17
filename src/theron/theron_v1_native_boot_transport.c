#include "theron_v1_native_boot_transport.h"

/* The JP boot-exchange cold trace reads LBAs 4669..4671 from Track 02
 * beginning at LBA 3738. The authenticated bootstrap receipt covers
 * the same 3 sectors in JP and US. Relative offset 0x1d1800 / 2048 = 931.
 * See theron-jp-boot-exchange-cold-20261201, cd-data-port-read and
 * cd-ram-target-write. The full receipt is checked against the live stream. */
#define BOOT_TRACK_SECTOR (0x1d1800u/2048u)
#define CD_BASE 0x1ff800u
static bool rd(TheronV1CdDrive *d,unsigned reg,uint8_t *v)
{ return theron_v1_cd_drive_read(d,CD_BASE+reg,v); }
static bool wr(TheronV1CdDrive *d,unsigned reg,uint8_t v)
{ return theron_v1_cd_drive_write(d,CD_BASE+reg,v); }
static bool ack(TheronV1CdDrive *d)
{ return wr(d,2,0xe0) && wr(d,2,0x60); }
static bool mapping(const TheronV1SceneColdMappedBus *b)
{
    return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
        b->mpr[2]==0x80 && b->mpr[3]==0x81 && b->mpr[4]==0x82 &&
        b->mpr[5]==0x83 && b->mpr[6]==0x84 && b->mpr[7]==0;
}
bool theron_v1_native_boot_transport_begin(TheronV1NativeBootTransport *t,
    TheronV1CdDrive *d,TheronV1SceneColdMappedBus *b,const TheronV1SceneColdBootstrap *r)
{
    if (!t || !d || !d->bound || d->unsupported || d->phase!=THERON_CD_BUS_FREE ||
        d->req || d->ack || d->port4&2u || !mapping(b) || !r || !r->ready ||
        !d->media || !r->track02_md5[0] || d->toc.count<2 ||
        theron_v1_cd_media_sector_count(d->media)<BOOT_TRACK_SECTOR+3u)
        return false;
    uint32_t start=d->toc.tracks[1].start_lba;
    if (start>0x1fffffu-BOOT_TRACK_SECTOR) return false;
    uint32_t lba=start+BOOT_TRACK_SECTOR;
    uint8_t cmd[]={8,(uint8_t)(lba>>16),(uint8_t)(lba>>8),(uint8_t)lba,3,0};
    *t=(TheronV1NativeBootTransport){.drive=d,.bus=b,.receipt=r,.active=true};
    uint8_t v;
    if (!wr(d,1,0x81) || !wr(d,0,0)) goto fail;
    for (unsigned i=0;i<sizeof cmd;i++)
        if (!rd(d,0,&v) || v!=0xd0 || !wr(d,1,cmd[i]) || !ack(d)) goto fail;
    return true;
fail:
    t->failed=true; t->active=false; return false;
}
TheronV1NativeBootTransportResult theron_v1_native_boot_transport_step(
    TheronV1NativeBootTransport *t)
{
    if (!t || !t->active || t->failed) return THERON_BOOT_TRANSPORT_FAILED;
    if (!mapping(t->bus)) goto fail;
    TheronV1CdDrive *d=t->drive;
    uint8_t s,v;
    if (!rd(d,0,&s)) goto fail;
    if (s==0x90 || s==0x88 || s==0xc0) return THERON_BOOT_TRANSPORT_WAIT;
    if (s==0xc8) {
        if (t->written>=sizeof t->receipt->bytes || !rd(d,8,&v) ||
            v!=t->receipt->bytes[t->written] ||
            !theron_v1_scene_cold_bus_write(t->bus,(uint16_t)(0x4000u+t->written),v))
            goto fail;
        ++t->written; return THERON_BOOT_TRANSPORT_BYTE;
    }
    if (s==0xd8 && t->written==sizeof t->receipt->bytes) {
        if (!rd(d,1,&v) || v || !ack(d) || !rd(d,0,&s) || s!=0xf8 ||
            !rd(d,1,&v) || v || !ack(d) || !rd(d,0,&s) || s) goto fail;
        t->active=false; return THERON_BOOT_TRANSPORT_DONE;
    }
fail:
    t->failed=true; t->active=false; return THERON_BOOT_TRANSPORT_FAILED;
}
