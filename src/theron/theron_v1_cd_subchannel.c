#include "theron_v1_cd_subchannel.h"
#include "theron_v1_dungeon_handoff.h"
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
    uint8_t time_q[12];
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
void theron_v1_cd_subchannel_close(TheronV1CdSubchannel *s)
{
    if (s) { free(s->records); free(s); }
}
void theron_v1_cd_subchannel_observe(TheronV1CdSubchannel *s,uint32_t first,uint32_t last)
{
    if (!s || first>last || last>=SUB_SECTORS) return;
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
