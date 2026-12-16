#include "theron_v1_scene_message_layout.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    TheronV1SceneRecordStreams streams;
    TheronV1SceneMessageLayout layout,old;
    assert(jp ? theron_v1_scene_record_streams_read_jp(raw,(size_t)len,md5,&streams) :
                theron_v1_scene_record_streams_read_us(raw,(size_t)len,md5,&streams));
    assert(theron_v1_scene_message_layout_read(raw,(size_t)len,md5,&layout));
    memset(&old,0xa5,sizeof old); layout.ready=true;
    TheronV1SceneMessageLayout untouched=old;
    assert(!theron_v1_scene_message_layout_read(raw,(size_t)len,"invalid",&old));
    assert(!memcmp(&old,&untouched,sizeof old));
    free(raw);
    static const uint8_t xjp[]={0xa0,0x98,0x90,0x88,0x80,0x78,0x70,0x68};
    static const uint8_t yjp[]={0x58,0x4f,0x46,0x3d};
    static const uint8_t xus[]={0xa2,0x9f,0x9c,0x99,0x96,0x93,0x90,0x8d,
                               0x8a,0x87,0x84,0x81,0x7e,0x7b,0x78};
    static const uint8_t yus[]={0x58,0x55,0x51,0x4e,0x4a,0x47,0x43,0x40};
    assert(layout.x_count==(jp?8:15) && layout.y_count==(jp?4:8));
    assert(!memcmp(layout.x,jp?xjp:xus,layout.x_count));
    assert(!memcmp(layout.y,jp?yjp:yus,layout.y_count));
    unsigned accepted=0;
    for (unsigned i=0;i<17u;++i) {
        TheronV1SceneMessagePlan plan,before;
        memset(&plan,0xa5,sizeof plan); before=plan;
        bool ok=theron_v1_scene_message_plan(&layout,&streams,i,&plan);
        bool expected=i==9u || (i>=12u && i<=16u);
        assert(ok==expected);
        if (!ok) { assert(!memcmp(&plan,&before,sizeof plan)); continue; }
        ++accepted;
        unsigned n=streams.length[i], nl=0;
        for (unsigned k=0;k<n;++k) {
            if (streams.bytes[i][k]==10) { ++nl; assert(!plan.scratch[k]); }
            else assert(plan.scratch[k]==streams.bytes[i][k]);
        }
        assert(plan.bb_after==2u+nl);
        assert(plan.line_count==nl+(streams.bytes[i][n-1]!=10));
        unsigned offset=0;
        for (unsigned row=0;row<plan.line_count;++row) {
            const TheronV1SceneMessageLine *line=&plan.lines[row];
            assert(line->text_pointer==0x27f3u+offset);
            assert(line->x==(jp?xjp:xus)[line->glyphs]);
            assert(line->y==(uint8_t)((jp?yjp:yus)[plan.line_count]+
                                       row*(jp?0x12u:0x07u)));
            unsigned glyphs=0;
            while (offset<n && plan.scratch[offset]) {
                uint8_t c=plan.scratch[offset++];
                if (jp && (c&0x80)) { assert(offset<n && plan.scratch[offset]); ++offset; }
                ++glyphs;
            }
            assert(glyphs==line->glyphs); ++offset;
        }
    }
    assert(accepted==6);
    printf("PASS: %s source message layout, %u bounded records\n",jp?"JP":"US",accepted);
}
int main(int argc,char **argv)
{
    if (argc!=9) return 77;
    check(argv[1],argv[2],true); check(argv[3],argv[4],true);
    check(argv[5],argv[6],false); check(argv[7],argv[8],false);
    return 0;
}
