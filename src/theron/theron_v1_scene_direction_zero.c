#include "theron_v1_scene_direction_zero.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>

static uint32_t fingerprint(const uint8_t *p,size_t n)
{
    uint32_t h=UINT32_C(2166136261);
    while (n--) h=(h ^ *p++) * UINT32_C(16777619);
    return h;
}

bool theron_v1_scene_direction_zero_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneDirectionZeroSource *out)
{
    bool jp=scene_media_jp(md5);
    if (!track || !md5 || !out ||
        (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    size_t bank=(jp?0x81800u:0x82000u)+3u*8192u;
    unsigned code=jp?0xd26bu:0xd279u, row=jp?0xd616u:0xd624u;
    unsigned table=jp?0xd626u:0xd634u;
    uint8_t bytes[142], mapper[10];
    static const uint8_t map_code[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60};
    TheronV1SceneDirectionZeroSource s={0};
    if (!scene_media_copy_user(track,size,md5,bank-3u*8192u+(jp?0x4e7u:0x4edu),mapper,sizeof mapper) ||
        memcmp(mapper,map_code,sizeof mapper) ||
        !scene_media_copy_user(track,size,md5,bank+(code&8191u),bytes,sizeof bytes) ||
        fingerprint(bytes,sizeof bytes)!=(jp?UINT32_C(0x39ded82d):UINT32_C(0xb2258351)) ||
        !scene_media_copy_user(track,size,md5,bank+(row&8191u),s.rows,sizeof s.rows) ||
        fingerprint(s.rows,sizeof s.rows)!=UINT32_C(0x2b0759e7) ||
        !scene_media_copy_user(track,size,md5,bank+(table&8191u),s.table,sizeof s.table) ||
        fingerprint(s.table,sizeof s.table)!=(jp?UINT32_C(0x10b9ee7f):UINT32_C(0x76804ebf)))
        return false;
    s.ready=true; s.jp=jp; *out=s;
    return true;
}

TheronV1SceneDirectionZeroRoute theron_v1_scene_direction_zero_begin(
    const TheronV1SceneDirectionZeroSource *source,TheronV1SceneDirectionZeroState *state,
    bool decimal_mode)
{
    if (!source || !source->ready || !state || decimal_mode)
        return THERON_DIRECTION_ZERO_INVALID;
    TheronV1SceneDirectionZeroState s=*state;
    s.last_2911=0x50;
    uint8_t row=source->rows[s.input_28b8>>4u];
    if (row&0x80u) {
        s.step_2921=s.last_dirs_2912=s.phase_2920=0;
        *state=s;
        return THERON_DIRECTION_ZERO_RETURN;
    }
    uint8_t x=(uint8_t)((uint8_t)(row+s.phase_2920)<<1u);
    unsigned sum=(unsigned)source->table[x]+s.tmp_291e;
    s.tmp_291e=(uint8_t)sum;
    /* LDA/BPL/INY preserve carry from the previous ADC. */
    unsigned y=(source->table[x+1u]&0x80u)?1u:0u;
    sum=(unsigned)source->table[x+1u]+s.y_2e3a+(sum>>8u);
    s.y_2e3a=(uint8_t)sum;
    s.flags_2eba=(uint8_t)((y+s.flags_2eba+(sum>>8u))&1u);
    sum=(unsigned)source->table[64u+x]+s.tmp_291f;
    s.tmp_291f=(uint8_t)sum;
    sum=(unsigned)source->table[65u+x]+s.x_2e7a+(sum>>8u);
    s.x_2e7a=(uint8_t)sum;
    ++s.step_2921;
    if (s.step_2921>=7u) {
        s.step_2921=0;
        uint8_t phase=(uint8_t)(s.phase_2920+8u);
        if (phase<0x20u) s.phase_2920=phase;
    }
    /* Both the BCC at $D2D5 and the phase-update path reach $D2E7. */
    *state=s;
    return THERON_DIRECTION_ZERO_CALL_D5C1;
}
