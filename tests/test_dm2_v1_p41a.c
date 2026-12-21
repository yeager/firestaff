/* Data-free bounds and event regression for the P41A decoder. */
#include "dm2_v1_p41a.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
static void check(int ok, const char *what)
{
    if (!ok) { fprintf(stderr, "FAIL: %s\n", what); ++failures; }
}
static void put32(uint8_t *p, unsigned n)
{
    p[0] = (uint8_t)(n >> 24); p[1] = (uint8_t)(n >> 16);
    p[2] = (uint8_t)(n >> 8); p[3] = (uint8_t)n;
}
int main(void)
{
    /* Four channels share one synthetic track of 64 rows. */
    uint8_t input[289] = {0};
    uint8_t *out = NULL;
    size_t size = 0;
    memcpy(input, "P41A", 4);
    input[5] = 1;
    put32(input + 8, 28);  /* track data at 32 */
    put32(input + 12, 16); /* track table at 20 */
    put32(input + 16, 284); /* sample data at 288 */
    for (unsigned r = 0; r < 64; ++r) {
        input[32 + r * 4] = 2;
        input[33 + r * 4] = 0x18;
        input[34 + r * 4] = 0xff;
    }
    check(dm2_v1_p41a_depack(input, sizeof(input), &out, &size),
          "valid synthetic module");
    if (out) {
        check(size == 2108 && !memcmp(out + 1080, "M.K.", 4),
              "ProTracker header and pattern size");
        for (unsigned r = 0; r < 64; ++r)
            for (unsigned ch = 0; ch < 4; ++ch) {
                const uint8_t *e = out + 1084 + r * 16 + ch * 4;
                check(e[0] == 3 && e[1] == 0x58 &&
                      e[2] == 0x10 && e[3] == 0xff,
                      "decoded note and normalized effect");
            }
    }
    free(out); out = NULL;
    input[32] = 128; input[33] = 0; input[34] = 0xff; input[35] = 0xff;
    check(!dm2_v1_p41a_depack(input, sizeof(input), &out, &size) &&
          !out && !size, "reject out-of-range backreference");
    input[32] = 2;
    check(!dm2_v1_p41a_depack(input, 40, &out, &size) &&
          !out && !size, "reject truncated section");
    put32(input + 8, 0xffffffffu);
    check(!dm2_v1_p41a_depack(input, sizeof(input), &out, &size),
          "reject invalid offset");
    check(!dm2_v1_p41a_depack(NULL, 0, &out, &size), "reject null input");
    return failures ? 1 : 0;
}
