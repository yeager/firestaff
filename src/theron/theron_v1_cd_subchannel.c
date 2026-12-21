#include "theron_v1_cd_subchannel.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_jp_original_disc.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

/* US CloneCD .sub. Each record stores 12 bytes for each channel in
 * P,Q,... order. The reference Mednafen SCSICD GenSubQFromSubPW accepts
 * CRC-valid ADR=1 records into its time cache, and DoNEC_PCE_READSUBQ
 * returns status, zero, Q[1..5] and Q[7..9]. */
#define SUB_SECTORS 177709u
#define SUB_BYTES ((size_t)SUB_SECTORS*96u)
struct TheronV1CdSubchannel {
    uint8_t *records;
    TheronV1CdToc toc;
    uint8_t time_q[12];
    bool jp_original;
};
static bool valid_q(const uint8_t q[12])
{
    uint16_t crc=0;
    for (unsigned i=0;i<10;i++) {
        crc^=(uint16_t)q[i]<<8;
        for (unsigned bit=0;bit<8;bit++)
            crc=(uint16_t)((crc<<1)^((crc&0x8000u) ? 0x1021u : 0u));
    }
    return (uint16_t)(crc^0xffffu)==(uint16_t)(((uint16_t)q[10]<<8)|q[11]);
}
TheronV1CdSubchannel *theron_v1_cd_subchannel_open(const uint8_t *data,size_t size)
{
    if (!data || size!=SUB_BYTES || !theron_v1_track02_raw_bytes_match_md5(
            data,size,"0198f939a8b82dd03b75a93435f6d138")) return NULL;
    TheronV1CdSubchannel *s=calloc(1,sizeof *s);
    if (!s) return NULL;
    s->records=malloc(size);
    if (!s->records) { free(s); return NULL; }
    memcpy(s->records,data,size);
    return s;
}
TheronV1CdSubchannel *theron_v1_cd_subchannel_open_jp_original(const TheronV1CdToc *toc)
{
    if (!theron_v1_jp_original_toc_matches(toc)) return NULL;
    TheronV1CdSubchannel *s=calloc(1,sizeof *s);
    if (s) { s->jp_original=true; s->toc=*toc; }
    return s;
}
bool theron_v1_cd_subchannel_matches_jp_original(const TheronV1CdSubchannel *s,
    const TheronV1CdToc *toc)
{
    return s && s->jp_original && theron_v1_jp_original_toc_matches(toc);
}
bool theron_v1_cd_subchannel_is_us_original(const TheronV1CdSubchannel *s)
{ return s && s->records && !s->jp_original; }
static uint8_t bcd(uint32_t n)
{ return (uint8_t)(((n/10u)<<4)|(n%10u)); }
static void msf(uint32_t frames,uint8_t out[3])
{
    out[0]=bcd(frames/(75u*60u));
    out[1]=bcd((frames/75u)%60u);
    out[2]=bcd(frames%75u);
}
/* Mednafen CDAccess_Image::MakeSubPQ selects the next track during its
 * stored INDEX 00, counts down to INDEX 01, and uses LBA+150 for absolute
 * MSF. Its audio-to-data pregap control exception applies before -150. */
static bool jp_q(const TheronV1CdSubchannel *s,uint32_t lba,uint8_t q[12],
    bool *pause)
{
    static const uint32_t gap[19]={0,224,150,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,224};
    if (lba>=s->toc.leadout) return false;
    unsigned track=0;
    for (unsigned i=1;i<s->toc.count;i++) {
        if (lba<s->toc.tracks[i].start_lba-gap[i]) break;
        track=i;
    }
    const TheronV1CdTocTrack *t=&s->toc.tracks[track];
    uint32_t start=t->start_lba;
    uint8_t control=t->control;
    *pause=lba<start;
    if (*pause && start-lba>150u && (control&4u) && track &&
        !(s->toc.tracks[track-1u].control&4u))
        control=s->toc.tracks[track-1u].control;
    q[0]=(uint8_t)((control<<4)|1u);
    q[1]=bcd(t->number); q[2]=bcd(*pause ? 0u : 1u);
    msf(*pause ? start-1u-lba : lba-start,q+3);
    q[6]=0;
    msf(lba+150u,q+7);
    /* CDAccess_Image::MakeSubPQ calls subq_generate_checksum. */
    uint16_t crc=0;
    for (unsigned i=0;i<10u;i++) {
        crc^=(uint16_t)q[i]<<8;
        for (unsigned bit=0;bit<8u;bit++)
            crc=(uint16_t)((crc<<1)^((crc&0x8000u) ? 0x1021u : 0u));
    }
    crc^=0xffffu;
    q[10]=(uint8_t)(crc>>8); q[11]=(uint8_t)crc;
    return true;
}
bool theron_v1_cd_subchannel_symbol(const TheronV1CdSubchannel *s,uint32_t lba,
    unsigned index,uint8_t *value)
{
    if (!s || !value || index>=96u) return false;
    if (s->jp_original) {
        uint8_t q[12]; bool pause;
        if (!jp_q(s,lba,q,&pause)) return false;
        /* StuffSubchannel discards P (bit 7), except for the sync marker. */
        *value=(((q[index/8u]>>(7u-index%8u))&1u) ? 0x40u : 0u);
        return true;
    }
    if (!theron_v1_cd_subchannel_is_us_original(s) || lba>=SUB_SECTORS) return false;
    const uint8_t *record=s->records+(size_t)lba*96u;
    uint8_t symbol=0;
    for (unsigned ch=1;ch<8u;ch++)
        symbol|=(uint8_t)(((record[ch*12u+index/8u]>>(7u-index%8u))&1u) << (7u-ch));
    *value=symbol;
    return true;
}
static void observe_jp(TheronV1CdSubchannel *s,uint32_t lba)
{
    uint8_t q[12]; bool pause;
    if (jp_q(s,lba,q,&pause)) memcpy(s->time_q,q,sizeof q);
}
void theron_v1_cd_subchannel_close(TheronV1CdSubchannel *s)
{
    if (s) { free(s->records); free(s); }
}
void theron_v1_cd_subchannel_observe(TheronV1CdSubchannel *s,uint32_t first,uint32_t last)
{
    if (!s || first>last) return;
    if (s->jp_original) { observe_jp(s,last); return; }
    if (last>=SUB_SECTORS) return;
    /* A read may advance many sectors at once. The newest valid time
     * record is equivalent to processing those records in order. */
    for (uint32_t lba=last;;--lba) {
        const uint8_t *q=s->records+(size_t)lba*96u+12u;
        if ((q[0]&15u)==1u && valid_q(q)) {
            memcpy(s->time_q,q,12); return;
        }
        if (lba==first) return;
    }
}
void theron_v1_cd_subchannel_reply(const TheronV1CdSubchannel *s,uint8_t mode,uint8_t out[10])
{
    if (!s || !out) return;
    out[0]=mode; out[1]=0;
    memcpy(out+2,s->time_q+1,5);
    memcpy(out+7,s->time_q+7,3);
}
