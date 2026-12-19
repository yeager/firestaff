#include "csb_v1_f0169_native.h"
#include <stdio.h>

int main(void)
{
    /* Independent integer arithmetic vectors, using modulo 65536 for
     * each 16-bit intermediate and unlimited precision for F31. */
    static const struct {
        uint16_t a, b, seed;
        unsigned amiga, fmtowns;
    } cases[] = {
        {2000, 3000, 13, 17, 13},
        {2237, 3072, 13, 25, 9},
        {65535, 65535, 65535, 1, 1},
        {2000, 3000, 0, 14, 10},
        {1, 1, 1, 0, 0},
        {4174, 3840, 4660, 10, 24},
        {65534, 65533, 60000, 29, 25}
    };
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        for (int amiga = 0; amiga <= 1; ++amiga) {
            unsigned got = csb_v1_f0169_native_index(
                cases[i].a, cases[i].b, cases[i].seed, amiga);
            unsigned expected = amiga ? cases[i].amiga : cases[i].fmtowns;
            if (got != expected) {
                fprintf(stderr, "case %u amiga %d: %u != %u\n",
                        i, amiga, got, expected);
                return 1;
            }
        }
    }
    puts("CSB F0169 Amiga/F31 arithmetic vectors: ok");
    return 0;
}
