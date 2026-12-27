#include "csb_v22_corbum.h"

#include <math.h>

typedef struct Point { float x,y,z; } Point;

static Point rotate(float x, float y, float z)
{
    /* Rest the long axis diagonally on the floor. */
    Point p={0.8660254f*x-0.5f*z,y,0.5f*x+0.8660254f*z};
    return p;
}

static void triangle(float *out, Point a, Point b, Point c)
{
    float ux=b.x-a.x, uy=b.y-a.y, uz=b.z-a.z;
    float vx=c.x-a.x, vy=c.y-a.y, vz=c.z-a.z;
    float nx=uy*vz-uz*vy, ny=uz*vx-ux*vz, nz=ux*vy-uy*vx;
    /* The solid is centered on the origin for the orientation test. */
    if (nx*(a.x+b.x+c.x)+ny*(a.y+b.y+c.y)+nz*(a.z+b.z+c.z)<0) {
        Point t=b; b=c; c=t;
        nx=-nx; ny=-ny; nz=-nz;
    }
    float inv=1.0f/sqrtf(nx*nx+ny*ny+nz*nz);
    Point points[3]={a,b,c};
    for (int i=0;i<3;++i) {
        out[i*8]=points[i].x; out[i*8+1]=points[i].y+0.026f;
        out[i*8+2]=points[i].z;
        out[i*8+3]=0.5f; out[i*8+4]=0.5f;
        out[i*8+5]=nx*inv; out[i*8+6]=ny*inv; out[i*8+7]=nz*inv;
    }
}

int csb_v22_corbum_build(float *vertices, size_t capacity, int *count)
{
    /* Four beveled octagonal rings, with two flat end faces. */
    static const float outline[8][2]={
        {-0.071f,-0.038f},{0.071f,-0.038f},{0.090f,-0.019f},{0.090f,0.019f},
        {0.071f,0.038f},{-0.071f,0.038f},{-0.090f,0.019f},{-0.090f,-0.019f}
    };
    static const float scale[4]={0.73f,1.0f,1.0f,0.73f};
    static const float y[4]={-0.026f,-0.012f,0.012f,0.026f};
    Point rings[4][8];
    const int needed=(3*8*2+2*8)*3;
    int n=0;
    if (!vertices || !count || capacity<(size_t)needed*8u) return 0;
    for (int r=0;r<4;++r) for (int i=0;i<8;++i)
        rings[r][i]=rotate(outline[i][0]*scale[r],y[r],outline[i][1]*scale[r]);
    for (int r=0;r<3;++r) for (int i=0;i<8;++i) {
        int j=(i+1)%8;
        triangle(vertices+(size_t)n*8,rings[r][i],rings[r][j],rings[r+1][j]); n+=3;
        triangle(vertices+(size_t)n*8,rings[r][i],rings[r+1][j],rings[r+1][i]); n+=3;
    }
    for (int i=0;i<8;++i) {
        int j=(i+1)%8;
        triangle(vertices+(size_t)n*8,rotate(0,y[0],0),rings[0][j],rings[0][i]); n+=3;
        triangle(vertices+(size_t)n*8,rotate(0,y[3],0),rings[3][i],rings[3][j]); n+=3;
    }
    *count=n;
    return 1;
}

int csb_v22_corbum_textures(const uint8_t palette[16][3], uint8_t *color,
                            uint8_t *detail, size_t bytes)
{
    /* F31 G572 uses register B for its yellow face and F for highlights.
     * Physical specular lighting supplies the highlights on the solid. */
    if (!palette || !color || !detail || color==detail || bytes<128u*64u*4u) return 0;
    for (int c=0;c<3;++c) if (palette[11][c]>63) return 0;
    for (size_t p=0;p<128u*64u;++p) {
        for (int c=0;c<3;++c) color[p*4u+c]=(uint8_t)((palette[11][c]*255u+31u)/63u);
        color[p*4u+3]=255;
        detail[p*4u]=detail[p*4u+1]=128;
        detail[p*4u+2]=255; detail[p*4u+3]=65;
    }
    return 1;
}
