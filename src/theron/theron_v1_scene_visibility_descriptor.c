#include "theron_v1_scene_visibility_descriptor.h"
#include "theron_v1_scene_media_internal.h"

#define DESCRIPTOR_TAG UINT32_C(0x56445331)

static bool check(const uint8_t *track,size_t size,const char *md5,bool jp,
                  unsigned bank,unsigned pc,const uint8_t *bytes,size_t n)
{
    uint8_t actual[64];
    size_t off=(jp ? 0x81800u : 0x82000u)+(bank-0x68u)*8192u+(pc&8191u);
    return n<=sizeof actual && scene_media_copy_user(track,size,md5,off,actual,n)
        && !memcmp(actual,bytes,n);
}

bool theron_v1_scene_visibility_descriptor_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneVisibilityDescriptorSource *out)
{
    TheronV1SceneVisibilitySampleSource sample;
    TheronV1SceneGroundScanSource records;
    if (!out || !theron_v1_scene_visibility_sample_read(track,size,md5,&sample) ||
        !theron_v1_scene_ground_scan_read(track,size,md5,&records))
        return false;
    bool jp=scene_media_jp(md5);
    uint8_t index[]={0xa9,0x06,0x20,0xc5,0x51,0x60};
    uint8_t entry[]={0x20,0x2c,0x53,0xa8,0x20,0x91,0x5d};
    uint8_t record[]={0x48,0xda,0x20,0x42,0x51,0xfa,0x7a,0xb1,0x3a,0x60};
    uint8_t bridge[]={0x20,0xdd,0x45,0xc5,0xa9,0x60};
    uint8_t pointer[]={0x64,0x8a,0x98,0x0a,0x26,0x8a,0x48,0x18,0x69,
        0xff,0x85,0xbc,0xa9,0x60,0x65,0x8a,0x85,0xbd,0x68,0x0a,0x26,
        0x8a,0x0a,0x26,0x8a,0x18,0x65,0xbc,0x85,0xbc,0xa5,0xbd,
        0x65,0x8a,0x85,0xbd,0xa9,0x0e,0x20,0xe7,0x44,0x60};
    uint8_t facing[]={0xa5,0x37,0x2a,0x2a,0x2a,0x29,0x03,0x60};
    uint8_t mapping[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60};
    if (!jp) {
        index[3]=0xca; bridge[1]=0xe3; pointer[39]=0xed;
        entry[1]=0x31; entry[5]=0x93; record[3]=0x47;
    }
    if (!check(track,size,md5,jp,0x6e,0xc87b,entry,sizeof entry) ||
        !check(track,size,md5,jp,0x68,jp?0x51c5:0x51ca,record,sizeof record) ||
        !check(track,size,md5,jp,0x68,jp?0x532c:0x5331,index,sizeof index) ||
        !check(track,size,md5,jp,0x68,jp?0x5d91:0x5d93,bridge,sizeof bridge) ||
        !check(track,size,md5,jp,0x6d,0xc9c5,pointer,sizeof pointer) ||
        !check(track,size,md5,jp,0x68,jp?0x5104:0x5109,facing,sizeof facing) ||
        !check(track,size,md5,jp,0x68,jp?0x44e7:0x44ed,mapping,sizeof mapping))
        return false;
    *out=(TheronV1SceneVisibilityDescriptorSource){DESCRIPTOR_TAG,jp,records};
    return true;
}

TheronV1SceneVisibilityDescriptorRoute theron_v1_scene_visibility_descriptor(
    const TheronV1SceneVisibilityDescriptorSource *source,uint16_t handle,
    uint8_t record_byte6,uint8_t base,const uint8_t masks[4],uint8_t ad,
    uint8_t bb,uint8_t b9,uint8_t ba,uint8_t b8,
    TheronV1SceneGroundBankView view,void *context,
    TheronV1SceneVisibilityDescriptor *out)
{
    if (!source || source->tag!=DESCRIPTOR_TAG || !out || !masks || !view ||
        base!=0x68u || handle==0xfffeu || ((handle>>10u)&15u)!=14u)
        return THERON_VIS_DESC_INVALID;
    TheronV1SceneGroundBank bank;
    uint8_t mapped=(uint8_t)(base+0x0eu);
    if (!view(context,mapped,&bank) || bank.bank!=mapped || !bank.bytes ||
        bank.size>8192u || bank.size<=3u+10u*record_byte6)
        return THERON_VIS_DESC_INVALID;
    TheronV1SceneVisibilityDescriptor result={0};
    result.record_index=record_byte6;
    result.pointer=(uint16_t)(0x5fffu+10u*record_byte6);
    result.bank=mapped;
    result.descriptor_type=bank.bytes[3u+10u*record_byte6];
    if (result.descriptor_type==0x0eu) {
        *out=result;
        return THERON_VIS_DESC_FOLLOW_C8C0;
    }
    result.direction=(uint8_t)(handle>>14u);
    result.mask=masks[result.direction];
    if (!result.mask) {
        *out=result;
        return THERON_VIS_DESC_FOLLOW_C8C0;
    }
    result.scratch_8a=(uint8_t)(result.mask-1u);
    result.scratch_8c=bb; result.scratch_8d=b9;
    result.a=ad; result.x=ba; result.y=b8;
    *out=result;
    return THERON_VIS_DESC_TRAMPOLINE;
}

TheronV1SceneVisibilityDescriptorRoute theron_v1_scene_visibility_descriptor_resolve(
    const TheronV1SceneVisibilityDescriptorSource *source,uint16_t handle,
    uint8_t base,const uint8_t masks[4],uint8_t ad,uint8_t bb,uint8_t b9,
    uint8_t ba,uint8_t b8,TheronV1SceneGroundBankView view,void *context,
    TheronV1SceneVisibilityResolved *out)
{
    if (!source || source->tag!=DESCRIPTOR_TAG || !view || !out || !masks ||
        base!=0x68u || handle==0xfffeu || ((handle>>10u)&15u)!=14u)
        return THERON_VIS_DESC_INVALID;
    TheronV1SceneGroundBank tables,record;
    uint8_t table_bank=(uint8_t)(base+12u);
    unsigned table=source->jp ? 0x9e3u : 0x9b7u;
    unsigned type=(handle>>10u)&15u;
    if (!view(context,table_bank,&tables) || tables.bank!=table_bank ||
        !tables.bytes || tables.size>8192u || tables.size<=table+0x30u+type)
        return THERON_VIS_DESC_INVALID;
    uint8_t stride=tables.bytes[table+type];
    uint16_t start=(uint16_t)(tables.bytes[table+0x10u+type] |
        (unsigned)tables.bytes[table+0x20u+type]<<8u);
    uint16_t pointer=(uint16_t)(start+(uint32_t)(handle&0x3ffu)*stride);
    uint8_t bank=(uint8_t)(base+tables.bytes[table+0x30u+type]);
    if (pointer<0x6000u || pointer>0x7ff9u ||
        !view(context,bank,&record) || record.bank!=bank || !record.bytes ||
        record.size>8192u || (size_t)(pointer-0x6000u)+6u>=record.size)
        return THERON_VIS_DESC_INVALID;
    TheronV1SceneVisibilityResolved result={0};
    result.record_pointer=pointer;
    result.record_bank=bank;
    result.record_byte6=record.bytes[pointer-0x6000u+6u];
    TheronV1SceneVisibilityDescriptorRoute route=theron_v1_scene_visibility_descriptor(
        source,handle,result.record_byte6,base,masks,ad,bb,b9,ba,b8,view,context,
        &result.descriptor);
    if (route!=THERON_VIS_DESC_INVALID) *out=result;
    return route;
}
