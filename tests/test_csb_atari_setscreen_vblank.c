#include "csb_v1_atari_st_animation_assets.h"
#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *path = "csb_atari_setscreen_fixture.dat";
    unsigned char fixture[2 + 32*4 + 32 + 14] = {0};
    static const unsigned char script[] = {
        0,3, 0,0, 0,10, 0,1,
        0,3, 0,30, 0,3, 0,0,
        0,3, 0,31, 0,4, 0,0,
        0,5, 0,3, 0,0, 0,0,
        0,5, 0,4, 0,1, 0,0,
        0,7, 0,10,
        0,14, 0,1, 0xff,0xff,
        0,10, 0,1,
        0,14, 0,0, 0xff,0xff,
        0,10, 0,1, 0,1
    };
    unsigned char pixels[CSB_V1_ATARI_ST_ANIMATION_INDEXED_BYTES];
    unsigned char palette[16][3];
    int failures = 0;
    FILE *f;
    fixture[1] = 32;
    fixture[2+1] = 32;
    fixture[2+32*2+1] = 32;
    for (int i=30;i<=31;++i) {
        unsigned char image[] = {1,0x40,0,0xc8,(unsigned char)(0xc0+i-30),0xf9,0xff};
        fixture[2+i*2+1] = 7;
        fixture[2+32*2+i*2+1] = 7;
        memcpy(fixture+2+32*4+32+(i-30)*7,image,7);
    }
    f = fopen(path,"wb");
    if (!f || fwrite(fixture,1,sizeof(fixture),f)!=sizeof(fixture)) return 2;
    fclose(f);
    for (unsigned vbl=1; vbl<=5; ++vbl) {
        const unsigned expected[] = {0,0,1,1,0};
        if (!csb_v1_atari_st_animation_decode_frame_at_vbl_indexed(path,
                script,sizeof(script),vbl,pixels,palette,NULL) ||
            pixels[0]!=expected[vbl-1] || pixels[63999]!=expected[vbl-1]) {
            printf("VBL %u expected %u got %u\n",vbl,expected[vbl-1],pixels[0]);
            ++failures;
        }
    }
    remove(path);
    printf("Atari Setscreen VBL failures %d\n",failures);
    return failures!=0;
}
