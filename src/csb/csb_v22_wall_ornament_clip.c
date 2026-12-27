#include "csb_v22_wall_ornament_clip.h"

#include <math.h>
#include <string.h>

#define EPS 0.00001
#define CAP 12

static double turn(const CSB_V22_WallClipVertex *a,
                   const CSB_V22_WallClipVertex *b,
                   const CSB_V22_WallClipVertex *c, int axis)
{
    return ((double)b->position[axis]-a->position[axis])*
           ((double)c->position[1]-a->position[1]) -
           ((double)b->position[1]-a->position[1])*
           ((double)c->position[axis]-a->position[axis]);
}

static int same(const CSB_V22_WallClipVertex *a,
                const CSB_V22_WallClipVertex *b)
{
    for (int k=0;k<3;++k)
        if (fabs((double)a->position[k]-b->position[k])>1e-7) return 0;
    return 1;
}

static CSB_V22_WallClipVertex intersection(
    const CSB_V22_WallClipVertex *a, const CSB_V22_WallClipVertex *b,
    int axis, double bound)
{
    CSB_V22_WallClipVertex v;
    double t=(bound-a->position[axis])/((double)b->position[axis]-a->position[axis]);
    double qa=(1-t)*a->q, qb=t*b->q, q=qa+qb;
    for (int k=0;k<3;++k)
        v.position[k]=(float)((1-t)*a->position[k]+t*b->position[k]);
    v.position[axis]=(float)bound;
    for (int k=0;k<2;++k)
        v.uv[k]=(float)((qa*a->uv[k]+qb*b->uv[k])/q);
    v.q=(float)q;
    return v;
}

static int append(CSB_V22_WallClipVertex *out, int *n,
                  const CSB_V22_WallClipVertex *v)
{
    if (*n && same(&out[*n-1],v)) return 1;
    if (*n>=CAP) return 0;
    out[(*n)++]=*v;
    return 1;
}

int csb_v22_wall_ornament_clip(
    const CSB_V22_WallOrnamentWorld *world, const CSB_V22_WideCell *cell,
    CSB_V22_WallOrnamentFace face, CSB_V22_WallClippedOrnament *output)
{
    CSB_V22_WallClipVertex buf[2][CAP];
    CSB_V22_WallClippedOrnament result={0};
    double lo,hi,plane,normal[3]={0,0,0};
    int axis,fixed,n=4,src=0,sign=0;
    if (!world || !cell || !output || cell->depth<1 || cell->depth>3 ||
        cell->lateral< -16 || cell->lateral>16) return 0;
    if (face==CSB_V22_WALL_ORNAMENT_FRONT) {
        axis=0; fixed=2; plane=0.5-cell->depth; normal[2]=1;
    } else if (face==CSB_V22_WALL_ORNAMENT_RIGHT) {
        axis=2; fixed=0; plane=cell->lateral+0.5; normal[0]=1;
    } else if (face==CSB_V22_WALL_ORNAMENT_LEFT) {
        axis=2; fixed=0; plane=cell->lateral-0.5; normal[0]=-1;
    } else return 0;
    lo=axis==0 ? cell->lateral-0.5 : -cell->depth-0.5;
    hi=lo+1;
    for (int k=0;k<3;++k) {
        if (!isfinite(world->normal[k]) || fabs(world->normal[k]-normal[k])>EPS)
            return 0;
        result.normal[k]=world->normal[k];
    }
    for (int i=0;i<4;++i) {
        CSB_V22_WallClipVertex *v=&buf[0][i];
        for (int k=0;k<3;++k) {
            if (!isfinite(world->position[i][k])) return 0;
            v->position[k]=world->position[i][k];
        }
        if (fabs(v->position[fixed]-plane)>EPS || !isfinite(world->q[i]) ||
            world->q[i]<=0) return 0;
        v->q=world->q[i];
        for (int k=0;k<2;++k) {
            if (!isfinite(world->uv[i][k])) return 0;
            v->uv[k]=world->uv[i][k];
        }
    }
    /* Reject nonconvex or degenerate input before clipping. */
    for (int i=0;i<4;++i) {
        double cross=turn(&buf[0][i],&buf[0][(i+1)%4],&buf[0][(i+2)%4],axis);
        int s=cross>1e-10 ? 1 : cross< -1e-10 ? -1 : 0;
        if (!s || (sign && s!=sign)) return 0;
        sign=s;
    }
    for (int edge=0;edge<4 && n;++edge) {
        int a=edge<2 ? axis : 1, lower=(edge%2)==0, dst=1-src, m=0;
        double bound=edge==0 ? lo : edge==1 ? hi : edge==2 ? 0 : 1;
        for (int i=0;i<n;++i) {
            const CSB_V22_WallClipVertex *prev=&buf[src][(i+n-1)%n], *cur=&buf[src][i];
            int pin=lower ? prev->position[a]>=bound : prev->position[a]<=bound;
            int cin=lower ? cur->position[a]>=bound : cur->position[a]<=bound;
            if (pin!=cin) {
                CSB_V22_WallClipVertex v=intersection(prev,cur,a,bound);
                if (!append(buf[dst],&m,&v)) return 0;
            }
            if (cin && !append(buf[dst],&m,cur)) return 0;
        }
        if (m>1 && same(&buf[dst][0],&buf[dst][m-1])) --m;
        n=m; src=dst;
    }
    if (n>=3) {
        double area=0;
        for (int i=1;i<n-1;++i)
            area+=turn(&buf[src][0],&buf[src][i],&buf[src][i+1],axis);
        if (fabs(area)>1e-10) {
            if (n>CSB_V22_WALL_CLIP_MAX_VERTICES) return 0;
            result.count=n;
            memcpy(result.vertex,buf[src],(size_t)n*sizeof(buf[src][0]));
        }
    }
    *output=result;
    return 1;
}
