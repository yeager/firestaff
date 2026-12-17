#include "csb_v1_atari_st_animation_assets.h"
#include <stdio.h>
#include <string.h>
int main(void)
{
    const char *path = "csb_atari_setpalette_fixture.dat";
    unsigned char fixture[2 + 31*4 + 64 + 7] = {0};
    static const unsigned char script[] = {
        0,3, 0,0, 0,10, 0,1, 0,3, 0,1, 0,11, 0,1,
        0,3, 0,30, 0,3, 0,0, 0,5, 0,3, 0,0, 0,0,
        0,7, 0,10, 0,10, 0,1,
        0,14, 0,0, 0,11, 0,10, 0,1, 0,1
    };
    static const unsigned char set_only[] = {
        0,3, 0,0, 0,10, 0,1, 0,3, 0,1, 0,11, 0,1,
        0,3, 0,30, 0,3, 0,0, 0,5, 0,3, 0,0, 0,0,
        0,7, 0,10, 0,10, 0,1, 0,7, 0,11, 0,10, 0,1, 0,1
    };
    unsigned char pixels[CSB_V1_ATARI_ST_ANIMATION_INDEXED_BYTES];
    unsigned char palette[16][3];
    int failures = 0;
    FILE *f;
    fixture[1]=31;
    for(int i=0;i<2;++i) {
        fixture[2+i*2+1]=32;
        fixture[2+31*2+i*2+1]=32;
    }
    fixture[2+30*2+1]=7;
    fixture[2+31*2+30*2+1]=7;
    fixture[2+31*4]=7; /* red */
    fixture[2+31*4+32+1]=0x70; /* green */
    { unsigned char image[]={1,0x40,0,0xc8,0xc0,0xf9,0xff};
      memcpy(fixture+2+31*4+64,image,sizeof(image)); }
    f=fopen(path,"wb");
    if(!f || fwrite(fixture,1,sizeof(fixture),f)!=sizeof(fixture)) return 2;
    fclose(f);
    if(!csb_v1_atari_st_animation_decode_frame_at_vbl_indexed(path,
            script,sizeof(script),3,pixels,palette,NULL) ||
        palette[0][0]!=255 || palette[0][1]!=0) ++failures;
    if(!csb_v1_atari_st_animation_decode_frame_at_vbl_indexed(path,
            script,sizeof(script),4,pixels,palette,NULL) ||
        palette[0][0]!=0 || palette[0][1]!=255) ++failures;
    if (!csb_v1_atari_st_animation_decode_frame_at_vbl_indexed(path,
            set_only,sizeof(set_only),3,pixels,palette,NULL) ||
        palette[0][0]!=255 || palette[0][1]!=0) ++failures;
    if (!csb_v1_atari_st_animation_decode_frame_at_vbl_indexed(path,
            set_only,sizeof(set_only),4,pixels,palette,NULL) ||
        palette[0][0]!=0 || palette[0][1]!=255) ++failures;
    remove(path);
    printf("Atari Setpalette VBL failures %d\n",failures);
    return failures!=0;
}
