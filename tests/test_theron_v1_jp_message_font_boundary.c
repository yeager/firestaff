#include "theron_v1_scene_record_stream.h"
#include "theron_v1_scene_message_layout.h"
#include "theron_v1_scene_media_internal.h"
#include "theron_v1_compact_font.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    TheronV1SceneRecordStreams streams;
    TheronV1SceneMessageLayout layout;
    TheronV1CompactFont font;
    assert(theron_v1_scene_record_streams_read_jp(raw,(size_t)len,md5,&streams));
    assert(theron_v1_scene_message_layout_read(raw,(size_t)len,md5,&layout) && layout.jp);
    assert(theron_v1_compact_font_read(raw,(size_t)len,md5,&font));
    static const uint8_t wrapper[]={0x20,0x7d,0xa4,0xa9,0x10,0x85,0xa0,0x87,0xa3};
    static const uint8_t bios[]={0x0f,0xa3,0x27,0xc9,0x20,0xd0,0x04,0xa9,0x40};
    static const uint8_t lookup[]={0xa2,0x82,0x18,0x69,0x1f};
    static const uint8_t call[]={0x20,0x60,0xe0};
    uint8_t b[sizeof wrapper];
    const size_t bank68=0x81800u,bank71=bank68+9u*8192u;
    assert(scene_media_copy_user(raw,(size_t)len,md5,bank68+0x1ea8u,b,sizeof wrapper));
    assert(!memcmp(b,wrapper,sizeof wrapper));
    assert(scene_media_copy_user(raw,(size_t)len,md5,bank71+0x148u,b,sizeof bios));
    assert(!memcmp(b,bios,sizeof bios));
    assert(scene_media_copy_user(raw,(size_t)len,md5,bank71+0x16bu,b,sizeof lookup));
    assert(!memcmp(b,lookup,sizeof lookup));
    assert(scene_media_copy_user(raw,(size_t)len,md5,bank71+0x197u,b,sizeof call));
    assert(!memcmp(b,call,sizeof call));
    free(raw);
    bool all[65536]={0},bounded[65536]={0};
    unsigned plans=0;
    for (unsigned i=0;i<17u;++i) {
        assert(streams.valid[i]);
        TheronV1SceneMessagePlan plan;
        bool fit=theron_v1_scene_message_plan(&layout,&streams,i,&plan);
        assert(fit==(i==9u || (i>=12u && i<=16u)));
        if (fit) ++plans;
        for (unsigned j=0;j<streams.length[i];) {
            unsigned c=streams.bytes[i][j++];
            if (c==10u || c==13u) continue;
            if (c&0x80u) {
                assert(j<streams.length[i]);
                c=(c<<8u)|streams.bytes[i][j++];
            }
            all[c]=true;
            if (fit) bounded[c]=true;
        }
    }
    unsigned count=0,doubles=0,fit_count=0,fit_doubles=0;
    for (unsigned i=0;i<65536u;++i) {
        if (all[i]) { ++count; if (i>255u) ++doubles; }
        if (bounded[i]) { ++fit_count; if (i>255u) ++fit_doubles; }
    }
    assert(count==96u && doubles==71u && plans==6u);
    assert(fit_count==52u && fit_doubles==51u && bounded[0x20]);
    puts("PASS: authenticated JP message font boundary");
}
int main(int argc,char **argv)
{
    if (argc!=5) return 77;
    check(argv[1],argv[2]); check(argv[3],argv[4]); return 0;
}
