#include "theron_v1_scene_pose_owner.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define OWNER_TAG UINT32_C(0x504f5731)

static bool code_at(const uint8_t *track, size_t size, const char *md5,
    unsigned bank, unsigned address, const uint8_t *expected, size_t n)
{
    uint8_t actual[64];
    size_t off=(scene_media_jp(md5) ? 0x81800u : 0x82000u) +
        (bank-0x68u)*8192u + (address&0x1fffu);
    return n<=sizeof actual && scene_media_copy_user(track,size,md5,off,actual,n) &&
        !memcmp(actual,expected,n);
}

bool theron_v1_scene_pose_owner_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1ScenePoseOwnerSource *out)
{
    TheronV1ScenePoseOwnerSource r;
    if (!out || !theron_v1_scene_record_pose_source_read(track,size,md5,&r.pose))
        return false;
    bool jp=scene_media_jp(md5);
    uint8_t select[]={
        0x20,0x0c,0x51,0xaa,0xa9,0x0c,0x20,0xe7,0x44,0xda,0xbd,0xe3,0x69,
        0x85,0x16,0x64,0x17,0xa5,0x36,0x85,0x14,0xa5,0x37,0x29,0x03,
        0x85,0x15,0x20,0xb9,0x59,0xfa,0xbd,0xf3,0x69,0x18,0x65,0x1a,
        0x85,0x3a,0xbd,0x03,0x6a,0x65,0x1b,0x85,0x3b,0xbd,0x13,0x6a,
        0x85,0x3c,0x20,0xe7,0x44,0x60
    };
    uint8_t type[]={0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60};
    uint8_t party[]={0x20,0x4e,0xc1,0xa5,0xb4,0x8d,0xee,0x27,0xa5,0xb5,
        0x8d,0xef,0x27,0xa5,0xb0,0x8d,0xf0,0x27,0x20,0x04,0x51,0x8d,0xf1,0x27};
    static const uint8_t mapping[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60};
    uint8_t ground[]={0x44,0x03,0x4c,0x42,0x51,0x44,0x05,0x86,0x36,0x84,0x37,0x60};
    uint8_t caller[]={0xa6,0xb4,0xa4,0xb5,0x20,0x2f,0x50};
    static const uint8_t type_result[]={0xa5,0x37,0x2a,0x2a,0x2a,0x29,0x03,0x60};
    if (!jp) {
        select[1]=0x11; select[7]=0xed; select[11]=0xb7;
        select[28]=0xbb; select[32]=0xc7; select[40]=0xd7;
        select[41]=0x69; select[47]=0xe7; select[48]=0x69;
        select[52]=0xed;
        party[19]=0x09;
        ground[3]=0x47; caller[5]=0x34;
    }
    if (!code_at(track,size,md5,0x68,jp?0x44e7u:0x44edu,mapping,sizeof mapping) ||
        !code_at(track,size,md5,0x68,jp?0x502fu:0x5034u,ground,sizeof ground) ||
        !code_at(track,size,md5,0x6e,0xc254u,caller,sizeof caller) ||
        !code_at(track,size,md5,0x68,jp?0x5142u:0x5147u,select,sizeof select) ||
        !code_at(track,size,md5,0x68,jp?0x510cu:0x5111u,type,sizeof type) ||
        !code_at(track,size,md5,0x68,jp?0x5104u:0x5109u,type_result,sizeof type_result) ||
        !code_at(track,size,md5,0x6e,0xc48bu,party,sizeof party)) return false;
    r.tag=OWNER_TAG; r.jp=jp; *out=r;
    return true;
}

bool theron_v1_scene_pose_select(const TheronV1ScenePoseOwnerSource *source,
    uint8_t base, uint16_t handle, const TheronV1SceneRecordPoseState *before,
    TheronV1SceneGroundBankView view, void *context, TheronV1ScenePoseSelection *out)
{
    TheronV1SceneGroundBank tables, record;
    TheronV1ScenePoseSelection result;
    if (!source || source->tag!=OWNER_TAG || !before || !view || !out) return false;
    unsigned type=(handle>>10u)&15u;
    if (type>=4u || !view(context,(uint8_t)(base+12u),&tables) ||
        tables.bank!=(uint8_t)(base+12u) || !tables.bytes || tables.size>8192u)
        return false;
    unsigned table=(source->jp ? 0x9e3u : 0x9b7u);
    if (tables.size<=table+0x30u+type) return false;
    uint8_t stride=tables.bytes[table+type];
    uint16_t start=(uint16_t)(tables.bytes[table+0x10u+type] |
        (uint16_t)tables.bytes[table+0x20u+type]<<8u);
    uint16_t ptr=(uint16_t)(start+(uint32_t)(handle&0x3ffu)*stride);
    uint8_t bank=(uint8_t)(base+tables.bytes[table+0x30u+type]);
    if (ptr<0x6000u || ptr>0x7ffau || !view(context,bank,&record) ||
        record.bank!=bank || !record.bytes || record.size>8192u ||
        (size_t)(ptr-0x6000u)+6u>record.size) return false;
    result.handle_0036=handle; result.pointer_003a=ptr; result.mpr3=bank;
    if (!theron_v1_scene_record_pose_decode(&source->pose,record.bytes+ptr-0x6000u,
            6u,before,&result.pose)) return false;
    *out=result;
    return true;
}

bool theron_v1_scene_pose_party_store(const TheronV1ScenePoseOwnerSource *source,
    const TheronV1SceneRecordPoseState *live, uint8_t high, TheronV1ScenePartyFields *party)
{
    if (!source || source->tag!=OWNER_TAG || !live || !party) return false;
    *party=(TheronV1ScenePartyFields){live->x_00b4,live->y_00b5,
        live->value_00b0,(uint8_t)(high>>6u)};
    return true;
}
