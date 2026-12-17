#include "theron_v1_syscard_cdda_transaction.h"
#include <string.h>

/* System Card 3 $EE10/$EE26..$EE40/$EE60..$EEBE and $EF94,
 * $EFBF, $F379. Only the track-address mode used by Theron is admitted.
 * The source's $F327 copies three register bytes to the command buffer. */
enum { SELECT, SEND, STATUS, MESSAGE, FADE, FINISHED };
#define CDPORT UINT32_C(0x1ff800)
static bool ack(TheronV1CdDrive *d)
{
    return theron_v1_cd_drive_write(d,CDPORT+2u,0xe0u) &&
           theron_v1_cd_drive_write(d,CDPORT+2u,0x60u);
}
static bool bcd(uint8_t v)
{ return (v>>4)<=9u && (v&15u)<=9u && v!=0; }
bool theron_v1_syscard_cdda_begin(TheronV1SyscardCddaTransaction *s,
    TheronV1CdDrive *d,TheronV1AdpcmDma *dma,uint16_t vector,const uint8_t r[8])
{
    if (!s || !d || !d->bound || d->unsupported || !dma || !dma->bound || !r)
        return false;
    TheronV1SyscardCddaTransaction t={.drive=d,.dma=dma,.active=true};
    switch (vector) {
    case THERON_V1_AUDIO_CD_PLAY:
        if (r[3]!=0x80u || (r[7]&0xc0u)!=0x80u ||
            !bcd(r[0]) || !bcd(r[4]) || (r[7]&7u)>3u) return false;
        /* $EE29 sets D8; $F327 at Y=2 copies AL/AH/BL.
         * $EE60 sets D9; $F327 at Y=2 copies CL/CH/DL. */
        t.count=2; t.cdb[0][0]=0xd8; t.cdb[0][1]=0;
        t.cdb[0][2]=r[0]; t.cdb[0][3]=r[1]; t.cdb[0][4]=r[2];
        t.cdb[0][9]=r[3]&0xc0u;
        t.cdb[1][0]=0xd9; t.cdb[1][1]=r[7]&7u;
        t.cdb[1][2]=r[4]; t.cdb[1][3]=r[5]; t.cdb[1][4]=r[6];
        t.cdb[1][9]=r[7]&0xc0u;
        t.phase=SELECT; break;
    case THERON_V1_AUDIO_CD_PAUSE:
        t.count=1; t.cdb[0][0]=0xda; t.phase=SELECT; break;
    case THERON_V1_AUDIO_CD_FADE:
        /* $F379 masks A to four bits and writes $180F. */
        t.cdb[0][0]=r[0]&15u; t.phase=FADE; break;
    default: return false;
    }
    *s=t; return true;
}
TheronV1SyscardCddaResult theron_v1_syscard_cdda_step(TheronV1SyscardCddaTransaction *s)
{
    if (!s || !s->active || !s->drive || !s->dma) return THERON_SYSCARD_CDDA_INVALID;
    TheronV1CdDrive *d=s->drive;
    uint8_t signal,v;
    if (s->phase==FADE) {
        if (!theron_v1_adpcm_fade_write(s->dma,d->now,s->cdb[0][0]))
            return THERON_SYSCARD_CDDA_INVALID;
        s->phase=FINISHED; s->active=false; return THERON_SYSCARD_CDDA_DONE;
    }
    if (!theron_v1_cd_drive_read(d,CDPORT,&signal)) return THERON_SYSCARD_CDDA_INVALID;
    if (s->phase==SELECT) {
        if (signal!=0) return THERON_SYSCARD_CDDA_WAIT;
        if (!theron_v1_cd_drive_write(d,CDPORT,0)) return THERON_SYSCARD_CDDA_INVALID;
        s->byte=0; s->phase=SEND; return THERON_SYSCARD_CDDA_STEP;
    }
    if (!(signal&0x40u)) return THERON_SYSCARD_CDDA_WAIT;
    switch(s->phase) {
    case SEND:
        if (signal!=0xd0u || s->byte>=10u ||
            !theron_v1_cd_drive_write(d,CDPORT+1u,s->cdb[s->command][s->byte]) ||
            !ack(d)) return THERON_SYSCARD_CDDA_INVALID;
        if (++s->byte==10u) s->phase=STATUS;
        break;
    case STATUS:
        if (signal!=0xd8u || !theron_v1_cd_drive_read(d,CDPORT+1u,&v) || !ack(d))
            return THERON_SYSCARD_CDDA_INVALID;
        if (v>1u) return THERON_SYSCARD_CDDA_INVALID;
        /* Preserve the status until the mandatory message has been consumed. */
        s->byte=v; s->phase=MESSAGE; break;
    case MESSAGE: {
        if (signal!=0xf8u || !theron_v1_cd_drive_read(d,CDPORT+1u,&v) || v || !ack(d))
            return THERON_SYSCARD_CDDA_INVALID;
        bool check=s->byte!=0;
        if (check || ++s->command==s->count) {
            s->active=false; s->phase=FINISHED;
            return check ? THERON_SYSCARD_CDDA_CHECK : THERON_SYSCARD_CDDA_DONE;
        }
        s->phase=SELECT; break;
    }
    default: return THERON_SYSCARD_CDDA_INVALID;
    }
    return THERON_SYSCARD_CDDA_STEP;
}
