#include "csb_v22_amulet.h"

#include <math.h>
#include <stdio.h>

/* Each quad begins with its lower corner in the Bob torus grid. */
static const float *point(const float *mesh, int u, int v, int major, int minor)
{
    return mesh + ((u+major)%major*minor + (v+minor)%minor)*6*8;
}

static int perpendicular(const float *n, const float *a, const float *b)
{
    double x=a[0]-b[0], y=a[1]-b[1], z=a[2]-b[2];
    return fabs(n[0]*x+n[1]*y+n[2]*z) < 0.0001*sqrt(x*x+y*y+z*z);
}

int main(void)
{
    enum { LINKS = 22, GOLD = (LINKS*8*4+16*4)*6 };
    static const int corners[6][2] = {{0,0},{1,0},{1,1},{0,0},{1,1},{0,1}};
    float mesh[(GOLD+912)*8];
    int count = 0, index = 0;
    if (!csb_v22_amulet_build(mesh, sizeof(mesh)/sizeof(mesh[0]), &count) ||
        count != GOLD+912) return 1;
    for (int link = 0; link <= LINKS; ++link) {
        const float *grid = mesh + index*8;
        int major = link == LINKS ? 16 : 8, minor = 4;
        for (int a = 0; a < major; ++a) for (int b = 0; b < minor; ++b)
            for (int c = 0; c < 6; ++c, ++index) {
                int u = a+corners[c][0], v = b+corners[c][1];
                const float *p = mesh+index*8, *n = p+5;
                const float *q = point(grid,u,v,major,minor);
                const float *opposite = point(grid,u,v+minor/2,major,minor);
                double outward = 0;
                for (int k = 0; k < 3; ++k) {
                    if (p[k] != q[k]) return 1;
                    outward += n[k]*(p[k]-opposite[k]);
                }
                if (!(outward > 0) ||
                    !perpendicular(n, point(grid,u+1,v,major,minor),
                                      point(grid,u-1,v,major,minor)) ||
                    !perpendicular(n, point(grid,u,v+1,major,minor),
                                      point(grid,u,v-1,major,minor))) {
                    fprintf(stderr, "Invalid amulet normal at vertex %d\n", index);
                    return 1;
                }
            }
    }
    puts("Amulet chain and bezel normals face outward and follow both tangents.");
    return 0;
}
