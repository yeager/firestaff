#include "theron_v1_cd_drive.h"
#include "theron_v1_native_cdda.h"
#include <string.h>

/* Reference PCE CD transfer model, expressed in the project's master ticks.
 * These are model deadlines, not measurements of physical drive latency. */
#define SECTOR_TICKS (UINT64_C(2048)*UINT64_C(236250000)/(UINT64_C(11)*126000u))
#define FIRST_TICKS (UINT64_C(3)*2048u*UINT64_C(236250000)/(UINT64_C(11)*126000u))
#define AUTO_ACK_TICKS UINT64_C(45)

static uint8_t signals(const TheronV1CdDrive *d)
{
    uint8_t s=d->phase==THERON_CD_BUS_FREE ? 0u : 0x80u;
    if (d->req) s|=0x40u;
    if (d->phase==THERON_CD_COMMAND || d->phase==THERON_CD_READ_WAIT) s|=0x10u;
    if (d->phase==THERON_CD_STATUS) s|=0x18u;
    if (d->phase==THERON_CD_MESSAGE) s|=0x38u;
    if (d->phase==THERON_CD_DATA_IN) s|=0x08u;
    return s;
}
static bool deadline(uint64_t now,uint64_t delta,uint64_t *out)
{
    if (delta>UINT64_MAX-now) return false;
    *out=now+delta; return true;
}
static bool settle(TheronV1CdDrive *d);
static uint8_t bcd(unsigned n)
{ return (uint8_t)(((n/10u)<<4)|(n%10u)); }
static bool msf(uint32_t lba,uint8_t out[3])
{
    uint64_t frame=(uint64_t)lba+150u;
    if (frame>=100u*60u*75u) return false;
    out[0]=bcd((unsigned)(frame/(60u*75u)));
    out[1]=bcd((unsigned)(frame/75u%60u));
    out[2]=bcd((unsigned)(frame%75u));
    return true;
}
/* PCE Fast CommandCCError: the condition survives until REQUEST SENSE.
 * A guest command error must not disable the host drive. */
static bool check_condition(TheronV1CdDrive *d,uint8_t key,uint8_t asc)
{
    d->sense_key=key; d->sense_asc=asc;
    d->sense_ascq=d->sense_fru=0;
    d->phase=THERON_CD_STATUS; d->db=1; d->req=true;
    return true;
}
static bool directory(TheronV1CdDrive *d)
{
    unsigned mode=d->command[1], track;
    /* Mednafen's PCE DoNEC_PCE_GETDIRINFO defaults unknown full-byte
     * modes to 0. The PC-FX command uses a different two-bit selector. */
    if (mode>2u) mode=0;
    if (mode==0u) {
        d->sector[0]=bcd(1); d->sector[1]=bcd(d->toc.count);
        d->sector_len=2;
    } else if (mode==1u) {
        if (!msf(d->toc.leadout,d->sector)) return false;
        d->sector_len=3;
    } else if (mode==2u) {
        uint8_t q=d->command[2];
        /* Leadout control is not supplied by this TOC. */
        if (q==0xaau) return false;
        /* PCE Fast uses BCD_to_U8, without validating each nibble.
         * Track entries beyond the last are zero-initialized in its TOC.
         * Values above 99 are an invalid parameter, except AA (leadout).
         * Leadout control is not supplied by our TOC, so retain the
         * explicit host limitation for AA. */
        track=(q>>4)*10u+(q&15u);
        if (!track) track=1;
        if (track>99u) return check_condition(d,5,0x22);
        if (track>d->toc.count) {
            if (!msf(0,d->sector)) return false;
            d->sector[3]=0;
        } else {
            if (!msf(d->toc.tracks[track-1u].start_lba,d->sector)) return false;
            d->sector[3]=d->toc.tracks[track-1u].control;
        }
        d->sector_len=4;
    } else return false;
    d->sector_pos=0; d->sectors_left=0; d->sector_pending=false;
    d->phase=THERON_CD_DATA_IN;
    return settle(d);
}
static bool dispatch(TheronV1CdDrive *d)
{
    if (d->command[0]==0x03u) {
        /* Beetle PCE scsicd.cpp MakeSense and DoREQUESTSENSE, pinned at
         * 974fe085a9842be2069afc95beaf469a90e9ae44. The PCE response
         * contains 18 bytes even when the allocation field is smaller. */
        memset(d->sector,0,18);
        d->sector[0]=0x70;
        d->sector[2]=d->sense_key;
        d->sector[7]=0x0a;
        d->sector[12]=d->sense_asc;
        d->sector[13]=d->sense_ascq;
        d->sector[14]=d->sense_fru;
        d->sector_pos=0; d->sector_len=18; d->sectors_left=0;
        d->sector_pending=false; d->phase=THERON_CD_DATA_IN;
        d->sense_key=d->sense_asc=d->sense_ascq=d->sense_fru=0;
        return settle(d);
    }
    if (d->command[0]==0u) {
        /* PCE TEST UNIT READY ignores the remaining CDB bytes when
         * a medium is bound. Mednafen DoTESTUNITREADY returns GOOD. */
        d->phase=THERON_CD_STATUS; d->db=0; d->req=true;
        return true;
    }
    if (d->command[0]==0xd8u || d->command[0]==0xd9u || d->command[0]==0xdau) {
        uint8_t status;
        bool completed;
        /* DoNEC_PCE_PAUSE reports ILLEGAL REQUEST / AUDIO NOT
         * PLAYING when the CDDA transport is stopped. */
        if (d->command[0]==0xdau && d->cdda && d->cdda->bound &&
            d->cdda->live.mode==THERON_CDDA_STOPPED) {
            d->sense_key=5; d->sense_asc=0x2c;
            d->sense_ascq=d->sense_fru=0;
            d->phase=THERON_CD_STATUS; d->db=1; d->req=true;
            return true;
        }
        if (!d->cdda || !theron_v1_native_cdda_command(d->cdda,&d->toc,d->now,
                d->command,&status,&completed)) goto unsupported;
        d->phase=THERON_CD_STATUS; d->db=status; d->req=true;
        if (completed) d->irq_flags|=0x20u;
        return true;
    }
    if (d->command[0]==0xddu) {
        if (!d->subchannel) goto unsupported;
        uint8_t mode=3u;
        if (d->cdda) {
            switch (d->cdda->live.mode) {
            case THERON_CDDA_SEEK_PLAY: case THERON_CDDA_PLAYING: mode=0; break;
            case THERON_CDDA_SEEK_PAUSE: case THERON_CDDA_PAUSED: mode=2; break;
            case THERON_CDDA_STOPPED: break;
            }
        }
        theron_v1_cd_subchannel_reply(d->subchannel,mode,d->sector);
        d->sector_len=10; d->sector_pos=0; d->sectors_left=0;
        d->sector_pending=false; d->phase=THERON_CD_DATA_IN;
        return settle(d);
    }
    if (d->command[0]==0xdeu) {
        if (!directory(d)) goto unsupported;
        return true;
    }
    if (d->command[0]!=0x08u) {
        /* PCE Fast PCECommandDefs contains only 00/03/08/D8/D9/DA/DD/DE.
         * Unknown opcodes return CHECK CONDITION / INVALID COMMAND (20h).
         * This is a guest-visible response, not an unavailable host medium. */
        d->sense_key=5; d->sense_asc=0x20;
        d->sense_ascq=d->sense_fru=0;
        d->phase=THERON_CD_STATUS; d->db=1; d->req=true;
        return true;
    }
    /* PCE Fast DoREAD6 masks the high three bits of CDB byte 1 and
     * does not inspect the control byte. */
    uint32_t lba=((uint32_t)(d->command[1]&31u)<<16)|
        ((uint32_t)d->command[2]<<8)|d->command[3];
    unsigned count=d->command[4] ? d->command[4] : 256u;
    uint32_t start=0;
    const TheronV1CdMedia *media=NULL;
    const TheronV1CdTocTrack *track=NULL;
    for (unsigned i=0;i<d->toc.count;i++) {
        uint32_t end=i+1u<d->toc.count ? d->toc.tracks[i+1u].start_lba : d->toc.leadout;
        if (lba>=d->toc.tracks[i].start_lba && lba<end) {
            track=&d->toc.tracks[i];
            start=track->start_lba;
            media=track->number==2u ? d->media :
                  track->number==19u ? d->track19 : NULL;
            break;
        }
    }
    /* PCE Fast rejects addresses strictly beyond the leadout immediately.
     * At leadout it starts the read and reports end-of-volume when the
     * first sector is due. A read crossing leadout delivers the preceding
     * sectors before the same timed error. */
    if (!track && lba!=d->toc.leadout) return check_condition(d,5,0x25);
    if (track && !(track->control&4u)) {
        /* Audio-sector raw EDC behavior requires raw audio sector bytes.
         * Retain the existing explicit audio-track rejection until bound. */
        return check_condition(d,3,0x1d);
    }
    size_t sectors=theron_v1_cd_media_sector_count(media);
    unsigned needed=count;
    if (lba==d->toc.leadout) needed=0;
    else if (track==&d->toc.tracks[d->toc.count-1u] &&
             count>d->toc.leadout-lba) needed=d->toc.leadout-lba;
    if ((needed && (!media || (uint64_t)(lba-start)+needed>sectors)) ||
        !deadline(d->now,FIRST_TICKS,&d->sector_due)) goto unsupported;
    if (d->cdda) {
        /* READ takes ownership of the same physical drive as CD-DA. */
        if (!theron_v1_native_cdda_stop(d->cdda,d->now)) goto unsupported;
    }
    d->active_media=media; d->active_start=start;
    d->next_lba=lba; d->sectors_left=count; d->sector_pos=2048; d->sector_len=2048;
    d->sector_pending=true; d->phase=THERON_CD_READ_WAIT;
    /* The command phase remains busy with REQ low until the first sector. */
    return true;
unsupported:
    d->unsupported=true; return false;
}
static bool settle(TheronV1CdDrive *d)
{
    if (d->req && d->ack) {
        if (d->phase==THERON_CD_COMMAND) {
            if (d->command_size>=sizeof d->command) return false;
            d->command[d->command_size++]=d->db;
        }
        d->req=false;
    }
    if (d->req || d->ack) return true;
    switch(d->phase) {
    case THERON_CD_BUS_FREE: case THERON_CD_READ_WAIT: return true;
    case THERON_CD_COMMAND: {
        /* CDB group lengths for the PCE CD command bus. */
        static const uint8_t lengths[16]={6,6,10,10,10,10,10,10,10,10,12,12,10,10,10,10};
        if (d->command_size &&
            d->command_size==lengths[d->command[0]>>4]) return dispatch(d);
        d->req=true; return true;
    }
    case THERON_CD_DATA_IN:
        if (d->sector_pos<d->sector_len) {
            d->db=d->sector[d->sector_pos++]; d->req=true;
        } else {
            d->irq_flags&=(uint8_t)~0x40u;
            if (!d->sectors_left && !d->sector_pending) {
                d->phase=THERON_CD_STATUS; d->db=0; d->req=true;
                /* PCE Fast DoSimpleDataIn and the final READ sector both
                 * set data_transfer_done. PHASE_DATA_IN raises the IRQ
                 * when the FIFO drains, before status/message. */
                d->irq_flags|=0x20u;
            }
        }
        return true;
    case THERON_CD_STATUS:
        d->phase=THERON_CD_MESSAGE; d->db=0; d->req=true; return true;
    case THERON_CD_MESSAGE:
        d->phase=THERON_CD_BUS_FREE;
        /* PCE Fast ChangePhase(PHASE_BUS_FREE) clears transfer done
         * after the message handshake, regardless of command opcode. */
        d->irq_flags&=(uint8_t)~0x20u;
        return true;
    }
    return false;
}
bool theron_v1_cd_drive_bind(TheronV1CdDrive *d,const TheronV1CdMedia *m,
    const TheronV1CdToc *toc)
{
    size_t sectors=theron_v1_cd_media_sector_count(m);
    if (!d || !m || theron_v1_cd_media_track(m)!=2u || !toc || !sectors || toc->count<2u ||
        toc->count>THERON_CD_DRIVE_TRACKS || toc->tracks[1].number!=2u ||
        !(toc->tracks[1].control&4u)) return false;
    for (unsigned i=0;i<toc->count;i++) {
        if (toc->tracks[i].number!=i+1u || toc->tracks[i].control>15u ||
            toc->tracks[i].start_lba>=toc->leadout ||
            (i && toc->tracks[i].start_lba<=toc->tracks[i-1].start_lba))
            return false;
    }
    uint32_t start=toc->tracks[1].start_lba;
    uint32_t end=toc->count>2u ? toc->tracks[2].start_lba : toc->leadout;
    if (end<start || sectors>(size_t)(end-start)) return false;
    *d=(TheronV1CdDrive){.media=m,.toc=*toc,.bound=true,.sector_pos=2048};
    return true;
}
bool theron_v1_cd_drive_bind_disc(TheronV1CdDrive *d,const TheronV1CdMedia *m,
    const TheronV1CdMedia *m19,const TheronV1CdToc *toc)
{
    TheronV1CdDrive temp;
    if (!d || !m19 || theron_v1_cd_media_track(m19)!=19u ||
        theron_v1_cd_media_region(m19)!=theron_v1_cd_media_region(m) ||
        !theron_v1_cd_drive_bind(&temp,m,toc) || toc->count<19u ||
        !(toc->tracks[18].control&4u)) return false;
    uint32_t start=toc->tracks[18].start_lba;
    uint32_t end=toc->count>19u ? toc->tracks[19].start_lba : toc->leadout;
    if (end<start || theron_v1_cd_media_sector_count(m19)>(size_t)(end-start))
        return false;
    temp.track19=m19; *d=temp; return true;
}
bool theron_v1_cd_drive_bind_subchannel(TheronV1CdDrive *d,TheronV1CdSubchannel *s)
{
    if (!d || !d->bound || d->now || d->subchannel || !s) return false;
    unsigned region=theron_v1_cd_media_region(d->media);
    if (!((region==2u && d->toc.leadout==177709u &&
           theron_v1_cd_subchannel_is_us_original(s)) ||
          (region==1u && theron_v1_cd_subchannel_matches_jp_original(s,&d->toc))))
        return false;
    d->subchannel=s; return true;
}
bool theron_v1_cd_drive_advance(TheronV1CdDrive *d,uint64_t ticks)
{
    uint64_t target;
    if (!d || !d->bound || d->unsupported || !deadline(d->now,ticks,&target))
        return false;
    while ((d->ack_pending && d->ack_due<=target) ||
           (d->sector_pending && d->sector_due<=target)) {
        bool ack_first=d->ack_pending && (!d->sector_pending || d->ack_due<=d->sector_due);
        d->now=ack_first ? d->ack_due : d->sector_due;
        if (ack_first) {
            d->ack_pending=false; d->ack=false;
            if (!settle(d)) return false;
        } else {
            if (d->sector_pos<d->sector_len) {
                /* A full FIFO postpones the next sector one period at a
                 * time. Skip equivalent retries up to the next ACK event. */
                uint64_t horizon=target;
                if (d->ack_pending && d->ack_due<=horizon) horizon=d->ack_due-1u;
                uint64_t delta=SECTOR_TICKS-((horizon-d->sector_due)%SECTOR_TICKS);
                if (!deadline(horizon,delta,&d->sector_due)) return false;
                continue;
            }
            if (d->next_lba>=d->toc.leadout) {
                d->sector_pending=false; d->sectors_left=0;
                d->irq_flags&=(uint8_t)~0x40u;
                check_condition(d,5,0x25);
                continue;
            }
            size_t relative=d->next_lba-d->active_start;
            if (!theron_v1_cd_media_read_sector(d->active_media,relative,d->sector)) {
                d->unsupported=true; return false;
            }
            theron_v1_cd_subchannel_observe(d->subchannel,d->next_lba,d->next_lba);
            theron_v1_native_cdda_data_head(d->cdda,d->next_lba+1u);
            ++d->next_lba; --d->sectors_left; d->sector_pos=0; d->sector_len=2048;
            d->sector_pending=d->sectors_left!=0;
            if (d->sector_pending &&
                !deadline(d->sector_due,SECTOR_TICKS,&d->sector_due)) return false;
            d->phase=THERON_CD_DATA_IN; d->irq_flags|=0x40u;
            if (!settle(d)) return false;
        }
    }
    if (d->cdda) {
        bool completed;
        if (!theron_v1_native_cdda_advance(d->cdda,target,&completed)) return false;
        if (completed) d->irq_flags|=0x20u;
    }
    d->now=target; return true;
}
/* PCE Fast StuffSubchannel: retain the oldest 16 symbols, drop new
 * symbols when full, but set the interrupt flag on every arrival. */
bool theron_v1_cd_drive_subcode(TheronV1CdDrive *d,uint32_t lba,int index)
{
    if (!d || !d->bound || d->unsupported ||
        !(theron_v1_cd_subchannel_is_us_original(d->subchannel) ||
          theron_v1_cd_subchannel_matches_jp_original(d->subchannel,&d->toc)) ||
        index< -2 || index>=96) return false;
    uint8_t symbol=0;
    if (index==-1) symbol=0x80u;
    else if (index>=0 &&
        !theron_v1_cd_subchannel_symbol(d->subchannel,lba,(unsigned)index,&symbol))
        return false;
    if (d->subcode_count<16u) {
        d->subcode_fifo[(d->subcode_head+d->subcode_count)%16u]=symbol;
        ++d->subcode_count;
    }
    d->irq_flags|=0x10u;
    return true;
}
bool theron_v1_cd_drive_read(void *ctx,uint32_t addr,uint8_t *v)
{
    TheronV1CdDrive *d=ctx;
    if (!d || !d->bound || d->unsupported || !v) return false;
    switch(addr) {
    /* CD interface identification registers, as decoded by the PC Engine
     * CD hardware. Pinned reference Mednafen pce_fast/pcecd.cpp PCECD_Read.
     * These are interface values independent of the current SCSI phase. */
    case 0x1ff8c1u: case 0x1ff8c5u: *v=0xaa; return true;
    case 0x1ff8c2u: case 0x1ff8c6u: *v=0x55; return true;
    case 0x1ff8c3u: *v=0; return true;
    case 0x1ff8c7u: *v=3; return true;
    case 0x1ff800u: *v=signals(d); return true;
    case 0x1ff801u: *v=d->db; return true;
    case 0x1ff802u: *v=d->port2; return true;
    case 0x1ff803u:
        *v=d->irq_flags|d->port3; d->port3^=2u; return true;
    case 0x1ff804u: *v=d->port4; return true;
    case 0x1ff807u:
        if (!(theron_v1_cd_subchannel_is_us_original(d->subchannel) ||
          theron_v1_cd_subchannel_matches_jp_original(d->subchannel,&d->toc))) return false;
        *v=0;
        if (d->subcode_count) {
            *v=d->subcode_fifo[d->subcode_head];
            d->subcode_head=(d->subcode_head+1u)%16u;
            --d->subcode_count;
        }
        if (!d->subcode_count) d->irq_flags&=(uint8_t)~0x10u;
        return true;
    case 0x1ff808u:
        *v=d->db;
        if (d->req && !d->ack && d->phase==THERON_CD_DATA_IN) {
            if (!deadline(d->now,AUTO_ACK_TICKS,&d->ack_due)) return false;
            d->ack=true; d->ack_pending=true;
            return settle(d);
        }
        return true;
    default: return false;
    }
}
bool theron_v1_cd_drive_write(void *ctx,uint32_t addr,uint8_t v)
{
    TheronV1CdDrive *d=ctx;
    if (!d || !d->bound || d->unsupported) return false;
    switch(addr) {
    case 0x1ff800u:
        d->irq_flags&=(uint8_t)~0x60u;
        if (d->phase==THERON_CD_BUS_FREE && !(d->port4&2u)) {
            d->phase=THERON_CD_COMMAND; d->command_size=0; d->req=true;
        }
        return true;
    case 0x1ff801u: d->db=v; return true;
    case 0x1ff802u:
        /* PCE Fast PCECD_Write changes ACK immediately, but does not
         * cancel ClearACKDelay. Its expiry can clear a subsequently
         * reasserted manual ACK, without changing the port latch. */
        d->port2=v; d->ack=(v&0x80u)!=0;
        return settle(d);
    case 0x1ff804u:
        /* PCE Fast PCECD_Drive_Run calls VirtualReset on the rising
         * reset edge. In addition to cancelling the data phase, this
         * stops CDDA immediately and clears its active transport. */
        if ((v&2u) && !(d->port4&2u) && d->cdda &&
            !theron_v1_native_cdda_stop(d->cdda,d->now)) return false;
        d->port4=v;
        if (v&2u) {
            d->phase=THERON_CD_BUS_FREE; d->req=false; d->ack=false;
            d->sector_pending=false; d->ack_pending=false; d->sectors_left=0;
            d->command_size=0; d->irq_flags&=(uint8_t)~0x70u;
        }
        return true;
    default: return false;
    }
}
bool theron_v1_cd_drive_irq_pending(const TheronV1CdDrive *d)
{ return d && d->bound && (d->port2&d->irq_flags&0x70u)!=0; }
