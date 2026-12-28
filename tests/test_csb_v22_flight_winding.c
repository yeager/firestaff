#include "csb_v22_sword.h"
#include "csb_v22_actor_packet.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int outward(const float *v, int n)
{
    for (int i = 0; i < n; i += 3) {
        const float *a = v + 8*i, *b = a+8, *c = a+16;
        float u[3], w[3], cross[3];
        for (int j = 0; j < 3; ++j) {
            u[j] = b[j]-a[j];
            w[j] = c[j]-a[j];
        }
        cross[0] = u[1]*w[2]-u[2]*w[1];
        cross[1] = u[2]*w[0]-u[0]*w[2];
        cross[2] = u[0]*w[1]-u[1]*w[0];
        if (!(cross[0]*a[5]+cross[1]*a[6]+cross[2]*a[7] > 0)) return 0;
    }
    return 1;
}

int main(void)
{
    int (*build[])(float *, size_t, int *) = {
        csb_v22_sword_build, csb_v22_axe_build,
        csb_v22_dagger_build, csb_v22_throwing_star_build, csb_v22_distant_sword_build,
        csb_v22_distant_throwing_star_build, csb_v22_distant_axe_build, csb_v22_distant_dagger_build
    };
    const int graphics[] = {511, 512, 516, 0, 511, 0, 512, 516};
    enum { capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8 };
    static float mesh[capacity], original[capacity];
    for (size_t k = 0; k < sizeof(graphics)/sizeof(graphics[0]); ++k) {
        int count = 0;
        if (!build[k](original, capacity, &count) || count % 3 ||
            !outward(original, count)) return 1;
        for (int direction = 0; direction < 4; ++direction) {
            memcpy(mesh, original, (size_t)count*8*sizeof(float));
            int ok = graphics[k] == 0 ?
                csb_v22_throwing_star_flight_transform(mesh, count, direction, 2, 3) :
                csb_v22_blade_flight_transform(mesh, count, graphics[k], direction, 2, 3);
            if (!ok || !outward(mesh, count)) {
                fprintf(stderr, "Inward flight winding for graphic %d direction %d\n",
                        graphics[k], direction);
                return 1;
            }
        }
        memcpy(mesh, original, (size_t)count*8*sizeof(float));
        int ok = graphics[k] == 0 ?
            csb_v22_throwing_star_flight_transform(mesh, count-1, 0, 0, 0) :
            csb_v22_blade_flight_transform(mesh, count-1, graphics[k], 0, 0, 0);
        if (ok || memcmp(mesh, original, (size_t)count*8*sizeof(float))) return 1;
    }
    puts("Blade and throwing-star flight winding is outward in all four directions.");
    return 0;
}
