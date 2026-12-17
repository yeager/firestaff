#include "csb_v1_atari_st_animation_assets.h"
#include <stdio.h>
#include <string.h>
int main(void)
{
    const char *path = "csb_atari_black_palette_fixture.dat";
    unsigned char fixture[2 + 31 * 4 + 32 + 7] = {0};
    static const unsigned char script[] = {
        0,3, 0,2, 0,7, 0,1, 0,3, 0,30, 0,3, 0,0,
        0,5, 0,3, 0,0, 0,0, 0,7, 0,7,
        0,8, 0,2, 0,1, 0,14, 0,0, 0,2, 0,1
    };
    unsigned char pixels[CSB_V1_ATARI_ST_ANIMATION_INDEXED_BYTES];
    unsigned char palette[16][3];
    CSB_V1_AtariStAnimationTraceReceipt trace;
    int failures = 0;
    FILE *f;
    fixture[1] = 31;
    fixture[2 + 2*2 + 1] = 32;
    fixture[2 + 31*2 + 2*2 + 1] = 32;
    fixture[2 + 30*2 + 1] = 7;
    fixture[2 + 31*2 + 30*2 + 1] = 7;
    fixture[2 + 31*4] = 7; /* item 2 is red, unlike G3569 */
    { unsigned char image[] = {1, 0x40, 0, 0xc8, 0xc0, 0xf9, 0xff};
      memcpy(fixture + 2 + 31*4 + 32, image, sizeof(image)); }
    f = fopen(path, "wb");
    if (!f || fwrite(fixture, 1, sizeof(fixture), f) != sizeof(fixture)) return 2;
    fclose(f);
    if (!csb_v1_atari_st_animation_decode_frame_at_vbl_indexed(path,
            script, sizeof(script), 2, pixels, palette, NULL) ||
        palette[0][0] != 218 || palette[0][1] || palette[0][2]) ++failures;
    if (!csb_v1_atari_st_animation_decode_frame_at_vbl_indexed(path,
            script, sizeof(script), 9, pixels, palette, NULL) ||
        palette[0][0] || palette[0][1] || palette[0][2]) ++failures;
    if (!csb_v1_atari_st_animation_decode_presented_indexed(path,
            script, sizeof(script), 0, pixels, palette, &trace) ||
        palette[0][0] || palette[0][1] || palette[0][2]) ++failures;
    remove(path);
    printf("Atari black palette failures %d\n", failures);
    return failures != 0;
}
