#include "theron_v1_stage2_return.h"
#include "theron_v1_stage2_runtime_handoff.h"
#include <string.h>

TheronV1Stage2ReturnRoute theron_v1_stage2_return_from_media(
    const uint8_t *track,size_t size,const char *md5,uint32_t record,
    uint8_t status,uint8_t *ram,size_t ram_size,TheronV1Stage2ReturnRegisters *out)
{
    Theron_V1Stage2RuntimeHandoff h;
    if (!track || !md5 || !ram || ram_size<0x2000u || !out ||
        !theron_v1_stage2_runtime_handoff_from_original_media(track,size,md5,&h) ||
        !h.stage2_post_read_transfer_verified || !h.stage3_cd_read_record_proven ||
        !h.physical_stage3_entry_verified || h.stage3_cd_read_sector_count!=1u ||
        h.user_data_bytes!=2048u || h.stage3_cd_read_user_data_offset>size ||
        h.user_data_bytes>size-h.stage3_cd_read_user_data_offset)
        return THERON_STAGE2_RETURN_INVALID;
    if (status) return THERON_STAGE2_RETURN_RETRY;
    if (record!=h.stage3_cd_read_record) return THERON_STAGE2_RETURN_INVALID;
    /* The handoff authenticates the MODE1 user-data span and the exact
     * post-read instruction sequence for both supported raw regions. */
    const uint8_t *sector=track+h.stage3_cd_read_user_data_offset;
    uint32_t hash=2166136261u;
    for (size_t i=0;i<2048u;++i) hash=(hash^sector[i])*16777619u;
    if (hash!=h.user_data_hash || sector[0]!=0u || sector[1]!=0xffu)
        return THERON_STAGE2_RETURN_INVALID;
    TheronV1Stage2ReturnRegisters next={0};
    /* LDA $278A / LDX $278B / LDY $278C / INY precede the clear. */
    next.a=ram[0x78au]; next.x=ram[0x78bu];
    next.y=(uint8_t)(ram[0x78cu]+1u);
    next.pc=0x3800u; next.negative=(next.y&0x80u)!=0; next.zero=next.y==0;
    /* Completed CD_READ writes $3800..$3FFF. STZ $26FF followed by
     * TII $26FF,$2700,$1100 propagates the zero byte forward. */
    memcpy(ram+0x1800u,sector,2048u);
    memset(ram+0x06ffu,0,0x1101u);
    *out=next;
    return THERON_STAGE2_RETURN_STAGE3;
}
