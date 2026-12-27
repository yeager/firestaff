#include "csb_v22_amulet.h"

#include <math.h>
#include <stdio.h>

int main(void)
{
    enum { LINKS = 24, MAJOR = 8, MINOR = 4, CHAIN = LINKS*MAJOR*MINOR*6 };
    static const int corners[6][2] = {{0,0},{1,1},{1,0},{0,0},{0,1},{1,1}};
    float mesh[(CHAIN+912)*8];
    int count = 0, index = 0;
    if (!csb_v22_amulet_build(mesh, sizeof(mesh)/sizeof(mesh[0]), &count) ||
        count != CHAIN+912) return 1;
    for (int link = 0; link < LINKS; ++link) {
        double t = 2*acos(-1.0)*link/LINKS;
        double tx = -13.8*sin(t), tz = 3.8*cos(t);
        double length = hypot(tx, tz);
        tx /= length; tz /= length;
        double sx = -tz, sz = tx;
        double tilt = (link & 1) ? 0.65 : -0.65;
        double ct = cos(tilt), st = sin(tilt);
        for (int a = 0; a < MAJOR; ++a) for (int b = 0; b < MINOR; ++b)
            for (int c = 0; c < 6; ++c, ++index) {
                double u = 2*acos(-1.0)*(a+corners[c][0])/MAJOR;
                double v = 2*acos(-1.0)*(b+corners[c][1])/MINOR;
                double nx = mesh[index*8+5], ny = mesh[index*8+6], nz = mesh[index*8+7];
                double along = nx*tx+nz*tz;
                double across = (nx*sx+nz*sz)*ct+ny*st;
                double rise = -(nx*sx+nz*sz)*st+ny*ct;
                double du = -along*(1.45+0.28*cos(v))*sin(u)
                            +across*(0.85+0.28*cos(v))*cos(u);
                double dv = -along*0.28*sin(v)*cos(u)
                            -across*0.28*sin(v)*sin(u)+rise*0.28*cos(v);
                if (fabs(du) > 0.00001 || fabs(dv) > 0.00001) {
                    fprintf(stderr, "Chain normal is not perpendicular at vertex %d\n", index);
                    return 1;
                }
            }
    }
    puts("Amulet chain normals are perpendicular to both surface tangents.");
    return 0;
}
