#include "csb_v22_shared_creature.h"

#include <assert.h>
#include <math.h>
#include <stdlib.h>

int main(void)
{
    uint8_t *detail = malloc(CSB_V22_SHARED_TEXTURE_BYTES);
    int bark = 0, canopy = 0, attack = 0;
    assert(detail);
    assert(!csb_v22_screamer_detail(NULL, CSB_V22_SHARED_TEXTURE_BYTES));
    assert(!csb_v22_screamer_detail(detail, CSB_V22_SHARED_TEXTURE_BYTES - 1));
    assert(csb_v22_screamer_detail(detail, CSB_V22_SHARED_TEXTURE_BYTES));
    for (int y = 0; y < 384; ++y) for (int x = 0; x < 144; ++x) {
        const uint8_t *p = detail + 4*((size_t)y*576+x);
        for (int band = 0; band < 4; ++band) {
            const uint8_t *q = p + band*144*4;
            float nx = q[0]/127.5f-1, ny = q[1]/127.5f-1;
            float nz = q[2]/127.5f-1;
            assert(nz > 0.8f && fabsf(nx*nx+ny*ny+nz*nz-1) < 0.016f);
            if (band == 0) {
                assert(q[3] > 190 && q[3] < 225);
                bark += abs((int)q[0]-128) > 4;
            } else if (band == 1) {
                assert(q[3] > 115 && q[3] < 185);
                canopy += abs((int)q[1]-128) > 4;
            } else if (band == 2) {
                const uint8_t *front = p + 144*4;
                attack += abs((int)q[0]-front[0]) > 2 ||
                          abs((int)q[1]-front[1]) > 2;
            } else {
                assert(q[0] == 128 && q[1] == 128 && q[2] == 255);
            }
        }
    }
    assert(bark > 10000 && canopy > 10000 && attack > 100);
    free(detail);
    return 0;
}
