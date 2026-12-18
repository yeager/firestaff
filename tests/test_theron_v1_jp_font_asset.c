#include "theron_v1_jp_font_asset.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void ordinal(uint8_t high,uint8_t low,uint16_t expected)
{
    uint16_t actual=UINT16_MAX;
    assert(theron_v1_jp_font_ordinal(high,low,&actual) && actual==expected);
}

int main(int argc,char **argv)
{
    /* Text output is consumed by the independent original-BIOS interpreter. */
    if (argc==2 && !strcmp(argv[1],"--dump-ordinals")) {
        for (unsigned high=0;high<256u;high++)
            for (unsigned low=0;low<256u;low++) {
                uint16_t value=UINT16_MAX;
                bool ok=theron_v1_jp_font_ordinal((uint8_t)high,(uint8_t)low,&value);
                printf("%d\n",ok ? (int)value : -1);
            }
        return ferror(stdout) ? 1 : 0;
    }
    if (argc!=1) return 1;
    ordinal(0x81,0x40,0);
    ordinal(0x81,0x7e,62);
    ordinal(0x81,0x80,63);
    ordinal(0x82,0x4f,108);
    ordinal(0x82,0xa0,171);
    ordinal(0x83,0x40,253);
    ordinal(0x88,0x9f,453);
    uint16_t value=123;
    assert(!theron_v1_jp_font_ordinal(0x81,0x7f,&value) && value==123);
    assert(!theron_v1_jp_font_ordinal(0x80,0x40,&value) && value==123);
    assert(!theron_v1_jp_font_ordinal(0x81,0x40,NULL));
    TheronV1JpFontAsset font={0};
    uint8_t rows[32]={0};
    assert(!theron_v1_jp_font_asset_bind(&font,NULL,0));
    assert(!theron_v1_jp_font_asset_glyph(&font,0,rows));
    const char *path=getenv("FIRESTAFF_THERON_SYSCARD3_RAW");
    if (path) {
        FILE *file=fopen(path,"rb"); assert(file);
        uint8_t *card=malloc(262656); assert(card);
        assert(fread(card,1,262656,file)==262656 && fgetc(file)==EOF);
        fclose(file);
        const uint8_t *bitmap=card+512+0x10000;
        assert(theron_v1_jp_font_asset_bind(&font,bitmap,THERON_V1_JP_FONT_BYTES));
        for (unsigned i=0;i<THERON_V1_JP_FONT_GLYPHS;i++) {
            assert(theron_v1_jp_font_asset_glyph(&font,(uint16_t)i,rows));
            assert(!memcmp(rows,bitmap+i*32u,32));
        }
        assert(!theron_v1_jp_font_asset_glyph(&font,THERON_V1_JP_FONT_GLYPHS,rows));
        uint8_t *changed=malloc(THERON_V1_JP_FONT_BYTES); assert(changed);
        memcpy(changed,bitmap,THERON_V1_JP_FONT_BYTES); changed[0]^=1;
        assert(!theron_v1_jp_font_asset_bind(&font,changed,THERON_V1_JP_FONT_BYTES));
        free(changed); free(card);
    }
    puts("PASS: JP font asset");
    return 0;
}
