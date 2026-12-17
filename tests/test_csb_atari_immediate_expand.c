#include "csb_v1_atari_st_animation_assets.h"
#include <stdio.h>
#include <string.h>
int main(void)
{
    const char *path = "csb_atari_immediate_expand_fixture.dat";
    unsigned char fixture[2 + 32*4 + 32 + 14] = {0};
    static const unsigned char script[] = {
        0,3, 0,0, 0,10, 0,1,
        0,3, 0,30, 0,3, 0,0,
        0,3, 0,31, 0,4, 0,0,
        0,5, 0,3, 0,0, 0,0,
        0,7, 0,10, 0,14, 0,0, 0xff,0xff,
        0,5, 0,4, 0,0, 0,0, 0,10, 0,1, 0,1
    };
    unsigned char pixels[CSB_V1_ATARI_ST_ANIMATION_INDEXED_BYTES];
    unsigned char palette[16][3];
    int failures = 0;
    FILE *f;
    fixture[1] = 32;
    fixture[2 + 1] = 32;
    fixture[2 + 32*2 + 1] = 32;
    for (int i=30;i<=31;++i) {
        fixture[2+i*2+1] = 7;
        fixture[2+32*2+i*2+1] = 7;
        unsigned char image[] = {1,0x40,0,0xc8,(unsigned char)(0xc0+i-30),0xf9,0xff};
        memcpy(fixture+2+32*4+32+(i-30)*7,image,7);
    }
    f=fopen(path,"wb");
    if (!f || fwrite(fixture,1,sizeof(fixture),f)!=sizeof(fixture)) return 2;
    fclose(f);
    if (!csb_v1_atari_st_animation_decode_frame_at_vbl_indexed(path,
            script,sizeof(script),2,pixels,palette,NULL) || pixels[0]!=1 ||
        pixels[63999]!=1) ++failures;
    {
        /* A wait can overshoot the requested frame. The subsequent
         * immediate expansion must remain pending until its deadline. */
        static const unsigned char delayed[] = {
            0,3, 0,0, 0,10, 0,1,
            0,3, 0,30, 0,3, 0,0,
            0,3, 0,31, 0,4, 0,0,
            0,5, 0,3, 0,0, 0,0,
            0,7, 0,10, 0,10, 0,10,
            0,5, 0,4, 0,0, 0,0, 0,10, 0,1, 0,1
        };
        if (!csb_v1_atari_st_animation_decode_frame_at_vbl_indexed(path,
                delayed, sizeof(delayed), 3, pixels, palette, NULL) ||
            pixels[0] != 0 ||
            !csb_v1_atari_st_animation_decode_frame_at_vbl_indexed(path,
                delayed, sizeof(delayed), 1, pixels, palette, NULL) ||
            pixels[0] != 0 ||
            !csb_v1_atari_st_animation_decode_frame_at_vbl_indexed(path,
                delayed, sizeof(delayed), 11, pixels, palette, NULL) ||
            pixels[0] != 1 ||
            !csb_v1_atari_st_animation_decode_frame_at_vbl_indexed(path,
                delayed, sizeof(delayed), 12, pixels, palette, NULL) ||
            pixels[0] != 1) ++failures;
    }
    remove(path);
    printf("Atari immediate expand failures %d\n", failures);
    return failures != 0;
}
