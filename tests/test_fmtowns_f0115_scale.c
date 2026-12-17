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
    return 0;
}
