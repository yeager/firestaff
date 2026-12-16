#include "theron_v1_scene_jp_bios_glyph.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *read_file(const char *path,size_t *size)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
    uint8_t *p=malloc((size_t)n); assert(p);
    assert(fread(p,1,(size_t)n,f)==(size_t)n); fclose(f);
    *size=(size_t)n; return p;
}

static void check(const char *path,const char *md5,const uint8_t *card,size_t card_size,
                  bool dump)
{
    size_t size;
    uint8_t *track=read_file(path,&size), rows[32], before[32];
    TheronV1SceneJpBiosGlyphSource source;
    assert(theron_v1_scene_jp_bios_glyph_read(track,size,md5,card,card_size,&source));
    assert(!theron_v1_scene_jp_bios_glyph_read(track,size,"wrong",card,card_size,&source));
    uint8_t *bad=malloc(card_size); assert(bad); memcpy(bad,card,card_size);
    bad[card_size-1]^=1u;
    assert(!theron_v1_scene_jp_bios_glyph_read(track,size,md5,bad,card_size,&source));
    free(bad);
    memset(rows,0xa5,sizeof rows); memcpy(before,rows,sizeof rows);
    assert(!theron_v1_scene_jp_bios_glyph(&source,0x20,0,0,rows));
    assert(!theron_v1_scene_jp_bios_glyph(&source,0,0,1,rows));
    assert(!theron_v1_scene_jp_bios_glyph(&source,10,0,1,rows));
    assert(!theron_v1_scene_jp_bios_glyph(&source,0x80,0x40,0,rows));
    assert(!memcmp(rows,before,sizeof rows));
    assert(theron_v1_scene_jp_bios_glyph(&source,0x20,0,1,rows));
    assert(!memcmp(rows,card+512u+0x10000u,32));
    assert(theron_v1_scene_jp_bios_glyph(&source,0x41,0,1,rows));
    assert(!memcmp(rows,card+512u+0x10000u+0x76u*32u,32));
    assert(theron_v1_scene_jp_bios_glyph(&source,0x82,0x60,0,rows));
    assert(!memcmp(rows,card+512u+0x10000u+0x76u*32u,32));
    if (dump) {
        for (unsigned first=0x20;first<=0xff;++first) {
            unsigned count=first<0x80u?1u:256u;
            for (unsigned second=0;second<count;++second) {
                for (unsigned flag=0;flag<2u;++flag) {
                    bool ok=theron_v1_scene_jp_bios_glyph(&source,(uint8_t)first,
                                                         (uint8_t)second,(uint8_t)flag,rows);
                    printf("%02x%02x %u ",first,second,flag);
                    if (ok) for (unsigned i=0;i<32u;++i) printf("%02x",rows[i]);
                    else putchar('-');
                    putchar('\n');
                }
            }
        }
    }
    free(track);
}

int main(int argc,char **argv)
{
    if (argc!=4 && argc!=5) return 77;
    size_t card_size; uint8_t *card=read_file(argv[3],&card_size);
    check(argv[1],THERON_TRACK02_MD5_JP_BIN,card,card_size,argc==5);
    check(argv[2],THERON_TRACK02_MD5_JP_ISO,card,card_size,false);
    free(card);
    if (argc!=5) puts("PASS: authentic JP BIN/ISO and System Card glyph ownership");
    return 0;
}
