#ifndef FIRESTAFF_CSB_V22_SOURCE_PROJECTION_H
#define FIRESTAFF_CSB_V22_SOURCE_PROJECTION_H

#include <string.h>
#include <math.h>

/* Fit a perspective projection to the F31 C696 D1C/D2C/D3C wall
 * rectangles. The original uses separately painted perspective bitmaps, so
 * a single pinhole cannot reproduce every distance exactly. Source square
 * dimensions are one world unit. The horizontal and vertical focal scales
 * are independent because the native 224x136 raster is not a square grid.
 *
 * ReDMCSB DUNVIEW.C F0100/F0791 and C696 zones 712,709,704 place
 * the F31 wall images. Their native sizes are 160x111, 106x74, 70x49.
 * w = a - b*z fits the three observed image scales. The virtual eye
 * and horizon fit their vertical centers. This is a Modern approximation.
 */
#define CSB_V22_PROJECTION_EYE_Z_NUM 71
#define CSB_V22_PROJECTION_EYE_Z_DEN 58
#define CSB_V22_PROJECTION_A 0.355f
#define CSB_V22_PROJECTION_B 0.29f
#define CSB_V22_PROJECTION_EYE_Y 0.74474295f
#define CSB_V22_PROJECTION_HORIZON 0.44577207f

/* Recover the pinhole from clip x=y=w=0. Orthographic or degenerate
 * projections have no finite eye and are rejected without changing output. */
static inline int csb_v22_projection_eye(const float p[16], float eye[3])
{
    double a[3], b[3], c[3], bc[3], ca[3], ab[3], result[3];
    double det, rhs[3];
    if (!p || !eye) return 0;
    for (int i=0; i<16; ++i) if (!isfinite(p[i])) return 0;
    for (int i=0; i<3; ++i) {
        a[i]=p[4*i]; b[i]=p[4*i+1]; c[i]=p[4*i+3];
    }
    for (int i=0; i<3; ++i) {
        int j=(i+1)%3, k=(i+2)%3;
        bc[i]=b[j]*c[k]-b[k]*c[j];
        ca[i]=c[j]*a[k]-c[k]*a[j];
        ab[i]=a[j]*b[k]-a[k]*b[j];
    }
    det=a[0]*bc[0]+a[1]*bc[1]+a[2]*bc[2];
    if (fabs(det)<1e-12) return 0;
    rhs[0]=-p[12]; rhs[1]=-p[13]; rhs[2]=-p[15];
    for (int i=0; i<3; ++i) {
        result[i]=(rhs[0]*bc[i]+rhs[1]*ca[i]+rhs[2]*ab[i])/det;
        if (!isfinite(result[i]) || fabs(result[i])>1e30) return 0;
    }
    for (int i=0; i<3; ++i) eye[i]=(float)result[i];
    return 1;
}

static inline int csb_v22_source_projection(int width, int height, float p[16])
{
    const float near_w = 0.05f;
    const float far_w = CSB_V22_PROJECTION_A + 10.0f*CSB_V22_PROJECTION_B;
    const float a = CSB_V22_PROJECTION_A, b = CSB_V22_PROJECTION_B;
    const float horizon = CSB_V22_PROJECTION_HORIZON;
    float alpha, beta;
    if (!p || width < 1 || height < 1) return 0;
    alpha = (far_w + near_w)/(far_w - near_w);
    beta = -2.0f*far_w*near_w/(far_w - near_w);
    memset(p, 0, 16u*sizeof(*p));
    p[0] = 160.0f*(float)height/(136.0f*(float)width);
    p[5] = 111.0f/136.0f;
    p[9] = -horizon*b;
    p[10] = -alpha*b;
    p[11] = -b;
    p[13] = -p[5]*CSB_V22_PROJECTION_EYE_Y + horizon*a;
    p[14] = alpha*a + beta;
    p[15] = a;
    return 1;
}

#endif
