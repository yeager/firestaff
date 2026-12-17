#include "theron_v1_scene_visibility_descriptor.h"
#include "theron_v1_track02.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t bytes[24][8192];
    bool fail, short_view;
} Bank;

static bool view(void *context,uint8_t bank,TheronV1SceneGroundBank *out)
{
    Bank *b=context;
    if (b->fail || bank<0x68u || bank>0x7fu) return false;
    *out=(TheronV1SceneGroundBank){bank,b->bytes[bank-0x68u],b->short_view ? 3u : 8192u};
    return true;
}

static void check(const char *path,const char *md5,bool jp,bool iso)
{
    FILE *f=fopen(path,"rb");
    assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f);
    assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)length);
    assert(media && fread(media,1,(size_t)length,f)==(size_t)length);
    fclose(f);
    TheronV1SceneVisibilityDescriptorSource source={0};
    assert(!theron_v1_scene_visibility_descriptor_read(media,16,md5,&source));
    assert(!theron_v1_scene_visibility_descriptor_read(media,(size_t)length,"invalid",&source));
    assert(theron_v1_scene_visibility_descriptor_read(media,(size_t)length,md5,&source));
    assert(source.jp==jp);
    Bank b={0};
    for (unsigned bank=0;bank<24u;++bank) {
        size_t user=(jp ? 0x81800u : 0x82000u)+bank*8192u;
        for (size_t i=0;i<8192u;++i) {
            size_t pos=user+i;
            pos=iso ? pos-(jp ? 224u : 225u)*2048u :
                pos/2048u*2352u+16u+pos%2048u;
            assert(pos<(size_t)length);
            b.bytes[bank][i]=media[pos];
        }
    }
    uint8_t masks[4]={1,0,3,255};
    TheronV1SceneVisibilityDescriptor result={0},saved;
    for (unsigned index=0;index<256u;++index) for (unsigned d=0;d<4u;++d) {
        uint16_t handle=(uint16_t)((d<<14u)|0x3800u);
        uint8_t type=b.bytes[14][index*10u+3u];
        TheronV1SceneVisibilityDescriptorRoute route=
            theron_v1_scene_visibility_descriptor(&source,handle,(uint8_t)index,
                0x68,masks,0x12,0x34,0x56,0x78,0x9a,view,&b,&result);
        assert(route==((type==14u || !masks[d]) ?
            THERON_VIS_DESC_FOLLOW_C8C0 : THERON_VIS_DESC_TRAMPOLINE));
        assert(result.pointer==(uint16_t)(0x5fffu+10u*index));
        assert(result.bank==0x76u && result.descriptor_type==type);
        if (route==THERON_VIS_DESC_TRAMPOLINE) {
            assert(result.direction==d && result.mask==masks[d]);
            assert(result.scratch_8a==(uint8_t)(masks[d]-1u));
            assert(result.scratch_8c==0x34 && result.scratch_8d==0x56);
            assert(result.a==0x12 && result.x==0x78 && result.y==0x9a);
        }
    }
    unsigned t=jp ? 0x9e3u : 0x9b7u;
    for (unsigned index=0;index<1024u;++index) for (unsigned d=0;d<4u;++d) {
        uint16_t handle=(uint16_t)((d<<14u)|0x3800u|index);
        const uint8_t *table=b.bytes[12];
        uint16_t start=(uint16_t)(table[t+0x1eu] | (unsigned)table[t+0x2eu]<<8u);
        uint16_t ptr=(uint16_t)(start+index*table[t+14u]);
        uint8_t bank=(uint8_t)(0x68u+table[t+0x3eu]);
        bool valid=handle!=0xfffeu && ptr>=0x6000u && ptr<=0x7ff9u &&
                   bank>=0x68u && bank<=0x7fu;
        TheronV1SceneVisibilityResolved resolved={0};
        TheronV1SceneVisibilityDescriptorRoute route=
            theron_v1_scene_visibility_descriptor_resolve(&source,handle,0x68,
                masks,0x12,0x34,0x56,0x78,0x9a,view,&b,&resolved);
        if (!valid) { assert(route==THERON_VIS_DESC_INVALID); continue; }
        uint8_t byte=b.bytes[bank-0x68u][ptr-0x6000u+6u];
        assert(resolved.record_pointer==ptr && resolved.record_bank==bank &&
               resolved.record_byte6==byte);
        TheronV1SceneVisibilityDescriptor expected;
        assert(route==theron_v1_scene_visibility_descriptor(&source,handle,byte,
            0x68,masks,0x12,0x34,0x56,0x78,0x9a,view,&b,&expected));
        assert(resolved.descriptor.pointer==expected.pointer &&
               resolved.descriptor.bank==expected.bank &&
               resolved.descriptor.record_index==expected.record_index &&
               resolved.descriptor.descriptor_type==expected.descriptor_type &&
               resolved.descriptor.direction==expected.direction &&
               resolved.descriptor.mask==expected.mask &&
               resolved.descriptor.scratch_8a==expected.scratch_8a &&
               resolved.descriptor.scratch_8c==expected.scratch_8c &&
               resolved.descriptor.scratch_8d==expected.scratch_8d &&
               resolved.descriptor.a==expected.a &&
               resolved.descriptor.x==expected.x && resolved.descriptor.y==expected.y);
    }
    /* Exercise the $0E branch against a deliberately mutated live bank. */
    b.bytes[14][3]=14;
    assert(theron_v1_scene_visibility_descriptor(&source,0x3800,0,0x68,masks,
        0,0,0,0,0,view,&b,&result)==THERON_VIS_DESC_FOLLOW_C8C0);
    saved=result;
    b.short_view=true;
    assert(theron_v1_scene_visibility_descriptor(&source,0x3800,0,0x68,masks,
        0,0,0,0,0,view,&b,&result)==THERON_VIS_DESC_INVALID);
    assert(!memcmp(&result,&saved,sizeof result));
    b.short_view=false; b.fail=true;
    assert(theron_v1_scene_visibility_descriptor(&source,0x3800,0,0x68,masks,
        0,0,0,0,0,view,&b,&result)==THERON_VIS_DESC_INVALID);
    assert(!memcmp(&result,&saved,sizeof result));
    b.fail=false;
    assert(theron_v1_scene_visibility_descriptor(&source,0x0400,0,0x68,masks,
        0,0,0,0,0,view,&b,&result)==THERON_VIS_DESC_INVALID);
    assert(theron_v1_scene_visibility_descriptor(&source,0x3800,0,0x67,masks,
        0,0,0,0,0,view,&b,&result)==THERON_VIS_DESC_INVALID);
    free(media);
}

int main(void)
{
    const char *names[]={"FIRESTAFF_THERON_TRACK02_JP_RAW",
        "FIRESTAFF_THERON_TRACK02_JP_ISO","FIRESTAFF_THERON_TRACK02_RAW",
        "FIRESTAFF_THERON_TRACK02_US_ISO"};
    const char *md5[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned checked=0;
    for (unsigned i=0;i<4u;++i) if (getenv(names[i])) {
        check(getenv(names[i]),md5[i],i<2u,(i&1u)!=0u);
        ++checked;
    }
    if (!checked) return 77;
    puts("Theron visibility descriptor source checks passed");
    return 0;
}
