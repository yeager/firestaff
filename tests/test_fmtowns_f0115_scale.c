#include "csb_v1_fmtowns_f0115_scale.h"
#include <stdio.h>

#ifdef BASELINE
/* The former materializer's dimension and sampling expressions. */
#define csb_v1_fmtowns_f0115_scaled_dimension(d, s) (((d) * (s) + 16) >> 5)
static int baseline_sample(int source, int destination, int index)
{
    return index * source / destination;
}
#define csb_v1_fmtowns_f0115_sample baseline_sample
#endif

int main(void)
{
    int width = csb_v1_fmtowns_f0115_scaled_dimension(112, 21);
    int height = csb_v1_fmtowns_f0115_scaled_dimension(84, 21);
    int x;
    static const int expected[] = {0, 2, 3, 5, 6, 8};
    if (width != 73 || height != 55) {
        fprintf(stderr, "dimensions %d x %d\n", width, height);
        return 1;
    }
    for (x = 0; x < 6; ++x) {
        int actual = csb_v1_fmtowns_f0115_sample(112, width, x);
        if (actual != expected[x]) {
            fprintf(stderr, "sample %d: %d\n", x, actual);
            return 2;
        }
    }
    if (csb_v1_fmtowns_f0115_scaled_dimension(112, 14) != 49)
        return 3;
#ifndef BASELINE
    /* BLTSHRNK.C F0129 MEDIA752, as in the Amiga 3.3 program GRF1.FTL: an
     * alcove of 96 pixels at two thirds, 63 wide, starts one source pixel
     * further in than on FM Towns. */
    if (csb_v1_amiga_f0129_sample(96, 63, 0) != 1 ||
        csb_v1_amiga_f0129_sample(96, 63, 62) != 95 ||
        csb_v1_fmtowns_f0115_sample(96, 63, 0) != 0 ||
        csb_v1_fmtowns_f0115_sample(96, 63, 62) != 94)
        return 4;
    for (x = 0; x < 42; ++x) {
        if (csb_v1_media720_f0129_sample(1, 96, 42, x) !=
                csb_v1_amiga_f0129_sample(96, 42, x) ||
            csb_v1_media720_f0129_sample(0, 96, 42, x) !=
                csb_v1_fmtowns_f0115_sample(96, 42, x) ||
            csb_v1_amiga_f0129_sample(64, 64, x) != x)
            return 5;
    }
#endif
    return 0;
}
