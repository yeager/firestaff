#include "theron_v1_scene_ground_write.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>

#define GROUND_WRITE_TAG UINT32_C(0x47575231)
#define GROUND_WRITE_US_TAG UINT32_C(0x47575232)

static bool check(const uint8_t *track, size_t size, const char *md5,
                  unsigned bank, unsigned address, const uint8_t *expected, size_t n)
{
    uint8_t bytes[64];
    size_t off=0x81800u+(bank-0x68u)*8192u+(address & 8191u);
    return n<=sizeof bytes && scene_media_copy_user(track,size,md5,off,bytes,n) &&
        !memcmp(bytes,expected,n);
}

bool theron_v1_scene_ground_write_read_jp(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneGroundWriteSource *out)
{
    static const uint8_t link[]={0xa5,0x36,0x91,0xb7,0xc8,0xa5,0x37,0x91,0xb7};
    static const uint8_t attr[]={0x20,0x0c,0x51,0xc9,0x03,0x90,0x0d,0x20,0x42,
        0x51,0xa0,0x02,0xb1,0x3a,0x29,0x80,0x91,0x3a};
    static const uint8_t type[]={0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60};
    static const uint8_t resolve[]={0x20,0x0c,0x51,0xaa,0xa9,0x0c,0x20,0xe7,
        0x44,0xda,0xbd,0xe3,0x69,0x85,0x16,0x64,0x17,0xa5,0x36};
    if (!out || !scene_media_jp(md5) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !check(track,size,md5,0x6e,0xcc54,link,sizeof link) ||
        !check(track,size,md5,0x6a,0xcddb,attr,sizeof attr) ||
        !check(track,size,md5,0x68,0x510c,type,sizeof type) ||
        !check(track,size,md5,0x68,0x5142,resolve,sizeof resolve)) return false;
    out->tag=GROUND_WRITE_TAG;
    return true;
}

/* US bank $68 uses table $69B7 rather than JP $69E3. */
static bool check_us(const uint8_t *track, size_t size, const char *md5,
    unsigned bank, unsigned address, size_t n, uint32_t hash)
{
    uint8_t bytes[64];
    size_t off=0x82000u+(bank-0x68u)*8192u+(address & 8191u);
    if (n>sizeof bytes || !scene_media_copy_user(track,size,md5,off,bytes,n))
        return false;
    uint32_t h=UINT32_C(2166136261);
    for (size_t i=0;i<n;++i) h=(h^bytes[i])*UINT32_C(16777619);
    return h==hash;
}

bool theron_v1_scene_ground_write_read_us(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneGroundWriteSource *out)
{
    if (!out || !md5 || (strcmp(md5,THERON_TRACK02_MD5_US_BIN) &&
        strcmp(md5,THERON_TRACK02_MD5_US_ISO)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !check_us(track,size,md5,0x6e,0xcc54,8,UINT32_C(0x848f38d1)) ||
        !check_us(track,size,md5,0x6a,0xcdee,17,UINT32_C(0xabd94a01)) ||
        !check_us(track,size,md5,0x68,0x5111,7,UINT32_C(0x702ea53c)) ||
        !check_us(track,size,md5,0x68,0x5147,18,UINT32_C(0x44a4c8bd)))
        return false;
    out->tag=GROUND_WRITE_US_TAG;
    return true;
}

/* $5142 selects the type-indexed stride/base/bank tables in the
 * $6000 window, multiplies the ten-bit index, then maps the target. */
static bool resolve(const TheronV1SceneGroundWriteSource *source, uint8_t base,
    uint16_t handle, const TheronV1SceneGroundTables *tables,
    const TheronV1SceneGroundBank *target, uint16_t *address)
{
    if (!source || (source->tag!=GROUND_WRITE_TAG && source->tag!=GROUND_WRITE_US_TAG) || ((handle>>10)&15u)!=3u ||
        !tables || !target || !tables->bytes || !target->bytes ||
        tables->bank!=(uint8_t)(base+12u) || tables->size<=0xa16u) return false;
    unsigned type=3u;
    unsigned delta=source->tag==GROUND_WRITE_US_TAG ? 0x2cu : 0u;
    uint8_t stride=tables->bytes[0x9e3u-delta+type];
    uint16_t start=(uint16_t)(tables->bytes[0x9f3u-delta+type] |
        ((uint16_t)tables->bytes[0xa03u-delta+type]<<8));
    uint16_t ptr=(uint16_t)(start+(uint32_t)(handle & 0x3ffu)*stride);
    uint8_t bank=(uint8_t)(base+tables->bytes[0xa13u-delta+type]);
    if (target->bank!=bank || ptr<0x6000u || ptr>0x7ffdu ||
        (size_t)(ptr-0x6000u)+2u>=target->size) return false;
    *address=ptr;
    return true;
}

bool theron_v1_scene_ground_link_write_jp(const TheronV1SceneGroundWriteSource *source,
    uint8_t base, uint16_t predecessor, uint16_t successor,
    const TheronV1SceneGroundTables *tables, TheronV1SceneGroundBank *target,
    uint8_t *mpr3, TheronV1SceneGroundWrite *result)
{
    uint16_t ptr;
    if (!source || source->tag!=GROUND_WRITE_TAG || !mpr3 || !result || !resolve(source,base,predecessor,tables,target,&ptr))
        return false;
    size_t off=ptr-0x6000u;
    TheronV1SceneGroundWrite r={ptr,target->bank,target->bytes[off],(uint8_t)successor};
    *mpr3=target->bank;
    target->bytes[off]=(uint8_t)successor;
    target->bytes[off+1u]=(uint8_t)(successor>>8);
    *result=r;
    return true;
}

bool theron_v1_scene_ground_attribute_write_jp(const TheronV1SceneGroundWriteSource *source,
    uint8_t base, uint16_t handle, const TheronV1SceneGroundTables *tables,
    TheronV1SceneGroundBank *target, uint8_t *mpr3, TheronV1SceneGroundWrite *result)
{
    uint16_t ptr;
    if (!source || source->tag!=GROUND_WRITE_TAG || !mpr3 || !result || !resolve(source,base,handle,tables,target,&ptr))
        return false;
    uint16_t addr=(uint16_t)(ptr+2u);
    size_t off=addr-0x6000u;
    uint8_t before=target->bytes[off], after=(uint8_t)(before&0x80u);
    *mpr3=target->bank;
    target->bytes[off]=after;
    *result=(TheronV1SceneGroundWrite){addr,target->bank,before,after};
    return true;
}

bool theron_v1_scene_ground_link_write_us(const TheronV1SceneGroundWriteSource *source,
    uint8_t base, uint16_t predecessor, uint16_t successor,
    const TheronV1SceneGroundTables *tables, TheronV1SceneGroundBank *target,
    uint8_t *mpr3, TheronV1SceneGroundWrite *result)
{
    uint16_t ptr;
    if (!source || source->tag!=GROUND_WRITE_US_TAG || !mpr3 || !result || !resolve(source,base,predecessor,tables,target,&ptr))
        return false;
    size_t off=ptr-0x6000u;
    TheronV1SceneGroundWrite r={ptr,target->bank,target->bytes[off],(uint8_t)successor};
    *mpr3=target->bank;
    target->bytes[off]=(uint8_t)successor;
    target->bytes[off+1u]=(uint8_t)(successor>>8);
    *result=r;
    return true;
}

bool theron_v1_scene_ground_attribute_write_us(const TheronV1SceneGroundWriteSource *source,
    uint8_t base, uint16_t handle, const TheronV1SceneGroundTables *tables,
    TheronV1SceneGroundBank *target, uint8_t *mpr3, TheronV1SceneGroundWrite *result)
{
    uint16_t ptr;
    if (!source || source->tag!=GROUND_WRITE_US_TAG || !mpr3 || !result || !resolve(source,base,handle,tables,target,&ptr))
        return false;
    uint16_t addr=(uint16_t)(ptr+2u);
    size_t off=addr-0x6000u;
    uint8_t before=target->bytes[off], after=(uint8_t)(before&0x80u);
    *mpr3=target->bank;
    target->bytes[off]=after;
    *result=(TheronV1SceneGroundWrite){addr,target->bank,before,after};
    return true;
}
