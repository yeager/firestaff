#include "theron_v1_scene_draw_record.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(const char *path,const char *md5,bool jp,bool raw)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f); assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)length); assert(media);
    assert(fread(media,1,(size_t)length,f)==(size_t)length); fclose(f);
    uint8_t *page=malloc(8192u); assert(page);
    for (unsigned i=0;i<8192u;++i) {
        size_t off=(jp?0x81800u:0x82000u)+11u*8192u+i;
        size_t pos=raw ? off/2048u*2352u+16u+off%2048u : off-(jp?224u:225u)*2048u;
        assert(pos<(size_t)length); page[i]=media[pos];
    }
    TheronV1SceneDrawRecordSource source,unused;
    assert(theron_v1_scene_draw_record_read(media,(size_t)length,md5,&source));
    assert(!theron_v1_scene_draw_record_read(media,(size_t)length,"wrong",&unused));
    uint8_t scratch[256],saved_scratch[256];
    TheronV1SceneDrawRecordResult out,saved;
    unsigned ordinary=0,nonempty=0;
    for (unsigned selector=0;selector<THERON_SCENE_DRAW_DISPATCH_ENTRIES;++selector) {
        memset(scratch,0x55,sizeof scratch);
        memcpy(saved_scratch,scratch,sizeof scratch);
        memset(&out,0x55,sizeof out); saved=out;
        const uint8_t *record;
        size_t n;
        if (selector==0x40u) {
            assert(theron_v1_scene_draw_record_prepare(&source,(uint8_t)selector,page,8192,
                0x68,false,scratch,sizeof scratch,&out)==THERON_DRAW_RECORD_SPECIAL_40);
            assert(!memcmp(scratch,saved_scratch,sizeof scratch) && !memcmp(&out,&saved,sizeof out));
            continue;
        }
        assert(theron_v1_scene_draw_dispatch_record(&source.dispatch,(uint8_t)selector,&record,&n));
        assert(n<sizeof scratch);
        assert(theron_v1_scene_draw_record_prepare(&source,(uint8_t)selector,page,8192,
            0x68,false,scratch,sizeof scratch,&out)==THERON_DRAW_RECORD_RENDER);
        assert(out.source_8a==source.dispatch.pointers[selector] &&
            out.text_operand_5cb7==0x27f3 && out.mpr2==0x73 && out.surface_07==0x0c &&
            out.color_09==0x80 && out.renderer==(jp?0x5e93:0x5e60) && out.written==n+1u);
        assert(!memcmp(scratch,record,n+1u));
        for (size_t j=n+1u;j<sizeof scratch;++j) assert(scratch[j]==0x55);
        ++ordinary;
        if (n) {
            ++nonempty;
            memset(scratch,0x55,sizeof scratch); memset(&out,0x55,sizeof out); saved=out;
            assert(theron_v1_scene_draw_record_prepare(&source,(uint8_t)selector,page,8192,
                0x68,false,scratch,n,&out)==THERON_DRAW_RECORD_INVALID);
            assert(!memcmp(scratch,saved_scratch,sizeof scratch) && !memcmp(&out,&saved,sizeof out));
            unsigned offset=source.dispatch.pointers[selector]-0x8000u;
            page[offset]^=1u;
            assert(theron_v1_scene_draw_record_prepare(&source,(uint8_t)selector,page,8192,
                0x68,false,scratch,sizeof scratch,&out)==THERON_DRAW_RECORD_INVALID);
            page[offset]^=1u;
            assert(!memcmp(scratch,saved_scratch,sizeof scratch) && !memcmp(&out,&saved,sizeof out));
        }
    }
    assert(ordinary==THERON_SCENE_DRAW_DISPATCH_ENTRIES-1u && nonempty);
    assert(theron_v1_scene_draw_record_prepare(&source,0,page,8192,0x68,true,scratch,
        sizeof scratch,&out)==THERON_DRAW_RECORD_INVALID);
    free(page); free(media);
}

int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned tested=0;
    for (unsigned i=0;i<4u;++i) if (paths[i]) {
        check(paths[i],ids[i],i<2u,(i&1u)==0u);
        ++tested;
    }
    if (!tested) return 77;
    puts("PASS: authenticated draw record preparation");
    return 0;
}
