#include "csb_v1_atari_st_animation_assets.h"
#include <stdio.h>
#include <string.h>
int main(void)
{
    const char *path = "csb_atari_animation_fade_fixture.dat";
    unsigned char fixture[2 + 31 * 4 + 32 * 2 + 7] = {0};
    static const unsigned char script[] = {
        0,3, 0,0, 0,10, 0,1, 0,3, 0,1, 0,11, 0,1,
        0,3, 0,30, 0,3, 0,0, 0,5, 0,3, 0,0, 0,0,
        0,7, 0,10, 0,8, 0,11, 0,1, 0,1
    };
    unsigned char pixels[CSB_V1_ATARI_ST_ANIMATION_INDEXED_BYTES];
    unsigned char palette[16][3];
    CSB_V1_AtariStAnimationTraceReceipt trace;
    int failures = 0;
    FILE *f;
    fixture[1] = 31;
    for (int i = 0; i < 2; ++i) {
        fixture[2 + i*2 + 1] = 32;
        fixture[2 + 31*2 + i*2 + 1] = 32;
    }
    fixture[2 + 30*2 + 1] = 7;
    fixture[2 + 31*2 + 30*2 + 1] = 7;
    fixture[2 + 31*4 + 1] = 0x07; /* red 0x0700 set below */
    fixture[2 + 31*4] = 0x07;
    fixture[2 + 31*4 + 1] = 0;
    fixture[2 + 31*4 + 32 + 1] = 0x70; /* green */
    { unsigned char image[] = {1, 0x40, 0, 0xc8, 0xc0, 0xf9, 0xff};
      memcpy(fixture + 2 + 31*4 + 64, image, sizeof(image)); }
    f = fopen(path, "wb");
    if (!f || fwrite(fixture, 1, sizeof(fixture), f) != sizeof(fixture)) return 2;
    fclose(f);
    if (!csb_v1_atari_st_animation_trace_script(path, script, sizeof(script), &trace) ||
        trace.waited_vbl_count != 9) { puts("FAIL: eight VBL fade duration"); ++failures; }
    for (unsigned step = 1; step <= 8; ++step) {
        unsigned expected = step * 255 / 7;
        unsigned level = step < 7 ? step : 7;
        expected = level * 255 / 7;
        if (!csb_v1_atari_st_animation_decode_frame_at_vbl_indexed(path,
                script, sizeof(script), 1 + step, pixels, palette, NULL) ||
            palette[0][0] != (7 - level) * 255 / 7 ||
            palette[0][1] != expected || pixels[0] != 0) {
            printf("FAIL: fade step %u\n", step); ++failures;
        }
    }
    remove(path);
    printf("Atari animation fade failures %d\n", failures);
    return failures != 0;
}
