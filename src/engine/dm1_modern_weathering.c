/* Worn surfaces for the authored DM1 items. The Bob and CSB models carry one
 * flat finish per material. This pass splits their triangles, rounds the
 * smooth ones and bakes wear into the corners, so that the CPU and OpenGL
 * renderers draw the same surface without another material path. */
#include "dm1_modern_item_mesh.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_V=DM1_MODERN_CREATURE_MAX_VERTICES, MAX_F=DM1_MODERN_CREATURE_MAX_INDICES/3,
       MAX_E=3*MAX_F, SLOTS=1<<15, CACHE=64 };

typedef struct { float p[3]; uint8_t material; } Point;
typedef struct { uint16_t v[3]; DM1ModernCreatureSurface s[3]; } Face;
typedef struct { uint16_t a,b,middle,uses; float shift[3]; } Edge;
typedef struct {
    Point points[MAX_V];
    Face faces[2][MAX_F];
    Edge edges[MAX_E];
    int slots[SLOTS];
    unsigned pointCount,faceCount,edgeCount;
    float rise;
} Work;

static float clampf(float x,float a,float b){return x<a?a:x>b?b:x;}
static float step_up(float a,float b,float x)
{
    float t=clampf((x-a)/(b-a),0,1);
    return t*t*(3-2*t);
}
static float dot3(const float *a,const float *b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
static int unit3(float *v)
{
    float n=sqrtf(dot3(v,v));
    if(!(n>1e-12f)||!isfinite(n))return 0;
    for(int k=0;k<3;k++)v[k]/=n;
    return 1;
}

static uint32_t hash3(int x,int y,int z)
{
    uint32_t h=(uint32_t)x*0x8da6b343u^(uint32_t)y*0xd8163841u^(uint32_t)z*0xcb1ab31fu;
    h=(h^(h>>13))*0x5bd1e995u;
    return h^(h>>15);
}

/* Value noise in [-1,1]. */
static float noise3(float x,float y,float z)
{
    float f[3]={x-floorf(x),y-floorf(y),z-floorf(z)},sum=0;
    int c[3]={(int)floorf(x),(int)floorf(y),(int)floorf(z)};
    for(int i=0;i<8;i++){
        float w=1;
        for(int k=0;k<3;k++){
            float t=f[k]*f[k]*(3-2*f[k]);
            w*=(i>>k)&1?t:1-t;
        }
        sum+=w*(hash3(c[0]+(i&1),c[1]+((i>>1)&1),c[2]+(i>>2))&0xffffu)/32767.5f;
    }
    return sum-1;
}
static float fractal(const float *p,float frequency)
{
    float a=noise3(p[0]*frequency,p[1]*frequency,p[2]*frequency);
    frequency*=2.13f;
    float b=noise3(p[0]*frequency+7,p[1]*frequency-3,p[2]*frequency+5);
    frequency*=2.07f;
    return 0.57f*a+0.29f*b+0.14f*noise3(p[0]*frequency-11,p[1]*frequency+2,p[2]*frequency);
}

static int edge_find(Work *w,unsigned a,unsigned b,int add)
{
    if(a>b){unsigned t=a;a=b;b=t;}
    unsigned h=(a*0x9e3779b1u^b*0x85ebca6bu)>>7;
    for(;;h++){
        int *slot=w->slots+(h&(SLOTS-1));
        if(*slot<0){
            if(!add||w->edgeCount>=MAX_E)return -1;
            w->edges[w->edgeCount]=(Edge){(uint16_t)a,(uint16_t)b,0,0,{0}};
            return *slot=(int)w->edgeCount++;
        }
        if(w->edges[*slot].a==a&&w->edges[*slot].b==b)return *slot;
    }
}

static DM1ModernCreatureSurface middle_surface(const DM1ModernCreatureSurface *a,
                                               const DM1ModernCreatureSurface *b)
{
    DM1ModernCreatureSurface s=*a;
    s.u=0.5f*(a->u+b->u);s.v=0.5f*(a->v+b->v);
    s.roughness=0.5f*(a->roughness+b->roughness);
    s.metallic=0.5f*(a->metallic+b->metallic);
    for(int k=0;k<3;k++){
        s.baseColor[k]=0.5f*(a->baseColor[k]+b->baseColor[k]);
        s.normal[k]=a->normal[k]+b->normal[k];
    }
    if(!unit3(s.normal))memcpy(s.normal,a->normal,sizeof(s.normal));
    return s;
}

/* Split every edge longer than limit once. Phong tessellation moves the new
 * point towards the tangent planes of its ends. Both sides of an edge share
 * the average, so hard edges stay closed. Returns -1 when over budget. */
static int split(Work *w,int from,float limit)
{
    unsigned marked=0,out=0;
    w->edgeCount=0;
    for(int i=0;i<SLOTS;i++)w->slots[i]=-1;
    for(unsigned f=0;f<w->faceCount;f++){
        const Face *t=w->faces[from]+f;
        for(int k=0;k<3;k++){
            const float *a=w->points[t->v[k]].p,*b=w->points[t->v[(k+1)%3]].p;
            float d[3]={b[0]-a[0],b[1]-a[1],b[2]-a[2]};
            if(dot3(d,d)<=limit*limit)continue;
            int e=edge_find(w,t->v[k],t->v[(k+1)%3],1);
            if(e<0)return -1;
            Edge *edge=w->edges+e;
            const float *na=t->s[k].normal,*nb=t->s[(k+1)%3].normal;
            float up=dot3(d,na),down=dot3(d,nb),shift[3];
            for(int c=0;c<3;c++)shift[c]=0.1875f*(down*nb[c]-up*na[c]);
            float most=0.12f*sqrtf(dot3(d,d)),length=sqrtf(dot3(shift,shift));
            for(int c=0;c<3;c++)edge->shift[c]+=length>most?shift[c]*most/length:shift[c];
            edge->uses++;
            marked++;
        }
    }
    if(!marked)return 0;
    if(w->pointCount+w->edgeCount>MAX_V)return -1;
    for(unsigned i=0;i<w->edgeCount;i++){
        Edge *e=w->edges+i;
        const Point *a=w->points+e->a,*b=w->points+e->b;
        Point *m=w->points+w->pointCount;
        *m=*a;
        for(int k=0;k<3;k++)m->p[k]=0.5f*(a->p[k]+b->p[k])+e->shift[k]/e->uses;
        e->middle=(uint16_t)w->pointCount++;
    }
    for(unsigned f=0;f<w->faceCount;f++){
        const Face *t=w->faces[from]+f;
        int m[3],n=0;
        DM1ModernCreatureSurface s[3];
        for(int k=0;k<3;k++){
            m[k]=edge_find(w,t->v[k],t->v[(k+1)%3],0);
            if(m[k]<0)continue;
            m[k]=w->edges[m[k]].middle;
            s[k]=middle_surface(&t->s[k],&t->s[(k+1)%3]);
            n++;
        }
        if(out+(unsigned)n+1>MAX_F)return -1;
        Face *o=w->faces[!from]+out;
        out+=(unsigned)n+1;
        if(!n){*o=*t;continue;}
        if(n==3){
            for(int k=0;k<3;k++){
                int j=(k+2)%3;
                o[k]=(Face){{t->v[k],(uint16_t)m[k],(uint16_t)m[j]},{t->s[k],s[k],s[j]}};
            }
            o[3]=(Face){{(uint16_t)m[0],(uint16_t)m[1],(uint16_t)m[2]},{s[0],s[1],s[2]}};
            continue;
        }
        int k=0;
        if(n==1)while(m[k]<0)k++;
        else while(m[k]<0||m[(k+1)%3]<0)k++;
        int q=(k+1)%3,r=(k+2)%3;
        if(n==1){
            o[0]=(Face){{t->v[k],(uint16_t)m[k],t->v[r]},{t->s[k],s[k],t->s[r]}};
            o[1]=(Face){{(uint16_t)m[k],t->v[q],t->v[r]},{s[k],t->s[q],t->s[r]}};
        }else{
            o[0]=(Face){{(uint16_t)m[k],t->v[q],(uint16_t)m[q]},{s[k],t->s[q],s[q]}};
            o[1]=(Face){{t->v[k],(uint16_t)m[k],(uint16_t)m[q]},{t->s[k],s[k],s[q]}};
            o[2]=(Face){{t->v[k],(uint16_t)m[q],t->v[r]},{t->s[k],s[q],t->s[r]}};
        }
    }
    w->faceCount=out;
    return 1;
}

static void smooth(Work *w);

/* Weld corners by position and material. Heights become true lengths. */
static int load(Work *w,const DM1ModernItemImport *a)
{
    const DM1ModernCreatureMesh *m=a->rest;
    static uint16_t map[MAX_V];
    const float near=1e-5f*w->rise;
    w->pointCount=0;w->faceCount=0;
    for(unsigned i=0;i<m->vertexCount;i++){
        const DM1ModernCreatureVertex *v=m->vertices+i;
        float p[3]={v->x,v->y*w->rise/1.8f,v->z};
        unsigned j=0;
        for(;j<w->pointCount;j++){
            const Point *q=w->points+j;
            if(q->material==v->material&&fabsf(q->p[0]-p[0])<near&&
               fabsf(q->p[1]-p[1])<near&&fabsf(q->p[2]-p[2])<near)break;
        }
        if(j==w->pointCount){
            w->points[j]=(Point){{p[0],p[1],p[2]},v->material};
            w->pointCount++;
        }
        map[i]=(uint16_t)j;
    }
    for(unsigned i=0;i<m->indexCount;i+=3){
        Face *f=w->faces[0]+w->faceCount;
        for(int k=0;k<3;k++){
            const DM1ModernCreatureVertex *v=m->vertices+m->indices[i+k];
            f->v[k]=map[m->indices[i+k]];
            f->s[k]=a->surfaces[a->corners[i+k]];
            float *n=f->s[k].normal;
            if(a->corners==m->indices||!(dot3(n,n)>0)){n[0]=v->nx;n[1]=v->ny;n[2]=v->nz;}
            /* Normals transform with the inverse of the stored height. */
            n[1]*=1.8f/w->rise;
            if(!unit3(n))return 0;
        }
        if(f->v[0]!=f->v[1]&&f->v[1]!=f->v[2]&&f->v[2]!=f->v[0])w->faceCount++;
    }
    smooth(w);
    return w->faceCount>0;
}

/* Round the coarse facets of steel caps and tubes. Corners join when their
 * normals agree to within about 45 degrees, so real edges stay sharp. */
static void smooth(Work *w)
{
    static int next[3*MAX_F],first[MAX_V];
    static float sum[3*MAX_F][3];
    for(unsigned i=0;i<w->pointCount;i++)first[i]=-1;
    for(int i=0;i<(int)(3*w->faceCount);i++){
        unsigned v=w->faces[0][i/3].v[i%3];
        next[i]=first[v];first[v]=i;
    }
    for(int i=0;i<(int)(3*w->faceCount);i++){
        const Face *f=w->faces[0]+i/3;
        int metal=f->s[i%3].metallic>0.5f;
        const float *n=f->s[i%3].normal;
        memset(sum[i],0,sizeof(sum[i]));
        for(int j=first[f->v[i%3]];j>=0;j=next[j]){
            const float *o=w->faces[0][j/3].s[j%3].normal;
            if(dot3(n,o)>(metal?0.70f:0.90f))for(int k=0;k<3;k++)sum[i][k]+=o[k];
        }
    }
    for(int i=0;i<(int)(3*w->faceCount);i++)
        if(unit3(sum[i]))memcpy(w->faces[0][i/3].s[i%3].normal,sum[i],sizeof(sum[i]));
}

/* Positive on worn convex edges and negative in creases. */
static void curvature(const Work *w,int side,float *bend)
{
    static float normal[MAX_V][3],weight[MAX_V];
    memset(normal,0,sizeof(normal));memset(weight,0,sizeof(weight));
    memset(bend,0,MAX_V*sizeof(*bend));
    for(int pass=0;pass<2;pass++){
        for(unsigned f=0;f<w->faceCount;f++){
            const Face *t=w->faces[side]+f;
            const float *a=w->points[t->v[0]].p,*b=w->points[t->v[1]].p,*c=w->points[t->v[2]].p;
            if(!pass){
                float u[3],v[3],n[3];
                for(int k=0;k<3;k++){u[k]=b[k]-a[k];v[k]=c[k]-a[k];}
                n[0]=u[1]*v[2]-u[2]*v[1];n[1]=u[2]*v[0]-u[0]*v[2];n[2]=u[0]*v[1]-u[1]*v[0];
                if(!unit3(n))continue;
                if(dot3(n,t->s[0].normal)<0)for(int k=0;k<3;k++)n[k]=-n[k];
                for(int i=0;i<3;i++)for(int k=0;k<3;k++)normal[t->v[i]][k]+=n[k];
                continue;
            }
            for(int i=0;i<3;i++)for(int j=1;j<3;j++){
                unsigned p=t->v[i],q=t->v[(i+j)%3];
                float d[3];
                for(int k=0;k<3;k++)d[k]=w->points[q].p[k]-w->points[p].p[k];
                if(!unit3(d))continue;
                bend[p]-=dot3(normal[p],d);weight[p]++;
            }
        }
        if(!pass)for(unsigned i=0;i<w->pointCount;i++)(void)unit3(normal[i]);
    }
    for(unsigned i=0;i<w->pointCount;i++)if(weight[i]>0)bend[i]/=weight[i];
}

/* Size is the width of the item, or more to coarsen the grain of small ones. */
static void wear(DM1ModernCreatureSurface *s,const float *p,float bend,float size,float ground)
{
    float q[3];
    for(int k=0;k<3;k++)q[k]=p[k]/size;
    int metal=s->metallic>0.5f;
    float broad=fractal(q,3.5f),fine=fractal(q,17.0f);
    float edge=step_up(0.10f,0.38f,bend),crease=step_up(0.05f,0.30f,-bend);
    /* Grime gathers in creases, near the floor and in the low noise. */
    float grime=clampf(0.75f*crease+0.45f*step_up(0.05f,0.55f,-broad)+
                       0.35f*(1-step_up(0,0.10f,ground)),0,1);
    /* Dents and grain tilt the light instead of moving the outline. */
    float slope[3],n[3];
    /* Lenses, wax and enamel stay polished. */
    const int polished=!metal&&s->roughness<0.35f;
    const float bump=metal?0.034f:polished?0.010f:0.020f,h=0.012f;
    for(int k=0;k<3;k++){
        float a[3]={q[0],q[1],q[2]},b[3]={q[0],q[1],q[2]};
        a[k]+=h;b[k]-=h;
        slope[k]=(0.55f*(fractal(a,6)-fractal(b,6))+
                  0.20f*(fractal(a,17)-fractal(b,17)))/(2*h);
    }
    float along=dot3(slope,s->normal);
    for(int k=0;k<3;k++)n[k]=s->normal[k]-bump*(slope[k]-along*s->normal[k]);
    if(unit3(n))memcpy(s->normal,n,sizeof(n));
    if(metal){
        float gain=(1+0.16f*broad+0.14f*fine)*(1-0.62f*grime);
        for(int k=0;k<3;k++){
            static const float dirt[3]={0.060f,0.042f,0.026f};
            float c=s->baseColor[k]*gain+dirt[k]*grime;
            s->baseColor[k]=clampf(c+edge*(0.35f*(1-c)*(0.4f+0.6f*s->baseColor[k])),0.01f,0.95f);
        }
        s->metallic*=1-0.45f*grime;
        s->roughness=clampf(s->roughness+0.30f*grime+0.13f*fine+0.07f*broad-0.08f*edge,0.16f,1);
    }else if(polished){
        float gain=(1+0.10f*broad)*(1-0.30f*grime);
        for(int k=0;k<3;k++)s->baseColor[k]=clampf(s->baseColor[k]*gain,0.002f,0.95f);
        s->roughness=clampf(s->roughness+0.10f*grime+0.05f*fine,0.08f,1);
    }else{
        float gain=(1+0.10f*broad+0.20f*fine)*(1-0.38f*grime)*(1+0.35f*edge);
        for(int k=0;k<3;k++)s->baseColor[k]=clampf(s->baseColor[k]*gain,0.005f,0.95f);
        s->roughness=clampf(s->roughness+0.10f*fine+0.10f*grime,0.16f,1);
    }
}

/* Fibres along x in [-1,1]. A unit is the length of the board. */
float dm1_modern_wood_grain(const float q[3])
{
    float bend=0.02f*noise3(q[0]*3,q[1]*5,q[2]*5);
    return 0.6f*noise3(q[0]*7,(q[1]+bend)*75,(q[2]+bend)*75)+
           0.4f*noise3(q[0]*15,(q[1]+bend)*31,(q[2]+bend)*31);
}

/* The chest scan has one colour per corner and a varnish without metal, so
 * its brass fades into the wood. Separate the two after the split. */
static void chest_finish(DM1ModernCreatureSurface *s,const float *p,float size)
{
    const float g=s->baseColor[1],q[3]={p[0]/size,p[1]/size,p[2]/size};
    const float brass=step_up(0.30f,0.38f,g+0.03f*fractal(q,11));
    const float grain=dm1_modern_wood_grain(q);
    /* The scan's own dark joints and shaded folds stay dark. */
    const float wood=clampf(s->baseColor[0]/0.28f,0.25f,1.1f)*(1+0.42f*grain);
    const float shine=clampf(g/0.50f,0.55f,1.1f);
    static const float walnut[3]={0.110f,0.040f,0.013f},metal[3]={0.52f,0.31f,0.095f};
    for(int k=0;k<3;k++)
        s->baseColor[k]=(1-brass)*wood*walnut[k]+brass*shine*metal[k];
    s->roughness=(1-brass)*(0.62f+0.10f*grain)+brass*0.38f;
    s->metallic=brass*0.85f;
}

/* Folded clothes. The scans are one flat dye, or a hide with streaks like
 * wood. Take only the folds from the scan and lay the colours of the floor
 * graphic over them: G506 has a brown binding, gold lacing and red beads,
 * G523 a turquoise hem and G568 a light blue one. */
typedef struct {
    uint16_t graphic;
    float deep[3],cloth[3],worn[3],hem[3],end[3]; /* The hem at the left and at the right. */
    float hemWidth,folds;
} Fabric;
static const Fabric *fabric_of(unsigned graphic)
{
    static const Fabric fabrics[]={
        {506,{0.004f,0.016f,0.005f},{0.017f,0.072f,0.017f},{0.050f,0.130f,0.036f},{0.050f,0.030f,0.010f},{0.120f,0.080f,0.018f},1.3f,1.0f},
        {522,{0.007f,0.003f,0.002f},{0.066f,0.023f,0.009f},{0.150f,0.062f,0.026f},{0.034f,0.013f,0.006f},{0.034f,0.013f,0.006f},1.3f,0.75f},
        {523,{0.030f,0.026f,0.022f},{0.300f,0.265f,0.210f},{0.430f,0.390f,0.320f},{0.055f,0.140f,0.135f},{0.030f,0.115f,0.115f},1.3f,1.0f},
        {568,{0.002f,0.004f,0.022f},{0.006f,0.022f,0.120f},{0.024f,0.066f,0.230f},{0.018f,0.066f,0.150f},{0.022f,0.085f,0.165f},1.3f,1.0f}
    };
    for(unsigned i=0;i<sizeof(fabrics)/sizeof(fabrics[0]);i++)
        if(fabrics[i].graphic==graphic)return fabrics+i;
    return NULL;
}

/* The outline seen from above, as the farthest point in each direction. */
enum { RIM=64 };
static int rim_find(const DM1ModernCreatureMesh *mesh,float rim[RIM][2])
{
    float most[RIM]={0};
    for(unsigned i=0;i<mesh->vertexCount;i++){
        const DM1ModernCreatureVertex *v=mesh->vertices+i;
        int at=(int)((atan2f(v->z,v->x)/6.2831853f+0.5f)*RIM)%RIM;
        float r=hypotf(v->x,v->z);
        if(r<=most[at])continue;
        most[at]=r;rim[at][0]=v->x;rim[at][1]=v->z;
    }
    /* A direction without a point takes its neighbour. */
    for(int i=0,from=-1;i<2*RIM;i++){
        if(most[i%RIM]>0){from=i%RIM;continue;}
        if(from>=0)memcpy(rim[i%RIM],rim[from],sizeof(rim[from]));
        else if(i>=RIM)return 0;
    }
    return 1;
}
static float rim_distance(float rim[RIM][2],float x,float z)
{
    float best=INFINITY;
    for(int i=0;i<RIM;i++){
        const float *a=rim[i],*b=rim[(i+1)%RIM];
        float d[2]={b[0]-a[0],b[1]-a[1]},length=d[0]*d[0]+d[1]*d[1];
        float t=length>0?clampf(((x-a[0])*d[0]+(z-a[1])*d[1])/length,0,1):0;
        best=fminf(best,hypotf(x-a[0]-t*d[0],z-a[1]-t*d[1]));
    }
    return best;
}

/* Boots, sandals and rolled mail keep the colours of their scans, which look
 * like new rubber. Darken the hide, scuff its raised edges and add dust. */
static int leather_finish(unsigned graphic,const DM1ModernCreatureMesh *mesh,
    DM1ModernCreatureSurface *surfaces)
{
    static const struct { uint16_t graphic; float gain[3],grey; } hides[]={
        {507,{0.80f,0.74f,0.68f},0.10f},{518,{0.80f,0.78f,0.74f},0.10f},{528,{0.36f,0.36f,0.33f},0.12f},
        {554,{0.78f,0.70f,0.62f},0.08f},{556,{0.50f,0.55f,0.48f},0.14f},{580,{0.74f,0.68f,0.56f},0.20f}
    };
    static float bend[MAX_V],count[MAX_V];
    unsigned row=0;
    float radius=0,rise=0;
    while(row<sizeof(hides)/sizeof(hides[0])&&hides[row].graphic!=graphic)row++;
    if(row==sizeof(hides)/sizeof(hides[0]))return 0;
    for(unsigned i=0;i<mesh->vertexCount;i++){
        bend[i]=count[i]=0;
        radius=fmaxf(radius,hypotf(mesh->vertices[i].x,mesh->vertices[i].z));
        rise=fmaxf(rise,mesh->vertices[i].y);
    }
    if(!(radius>0)||!(rise>0))return 1;
    for(unsigned i=0;i<mesh->indexCount;i++){
        unsigned a=mesh->indices[i],b=mesh->indices[i%3==2?i-2:i+1];
        const DM1ModernCreatureVertex *v=mesh->vertices+a,*w=mesh->vertices+b;
        /* Heights and widths differ in unit, which this scale evens out. */
        const float up=0.5f*radius/rise;
        float d[3]={w->x-v->x,(w->y-v->y)*up,w->z-v->z};
        if(!unit3(d))continue;
        bend[a]-=dot3(d,surfaces[a].normal);bend[b]+=dot3(d,surfaces[b].normal);
        count[a]++;count[b]++;
    }
    for(unsigned i=0;i<mesh->vertexCount;i++){
        const DM1ModernCreatureVertex *v=mesh->vertices+i;
        DM1ModernCreatureSurface *s=surfaces+i;
        const float q[3]={v->x/(2*radius),0.4f*v->y/rise,v->z/(2*radius)};
        const float broad=fractal(q,5),fine=fractal(q,21),turn=count[i]>0?bend[i]/count[i]:0;
        const float scuff=step_up(0.12f,0.40f,turn+0.10f*fine),crease=step_up(0.06f,0.30f,-turn);
        const float dust=0.35f*(1-step_up(0,0.30f,v->y/rise))*(0.7f+0.3f*broad);
        const float *c=s->baseColor;
        const float grey=0.3f*c[0]+0.6f*c[1]+0.1f*c[2];
        static const float earth[3]={0.055f,0.036f,0.022f};
        for(int k=0;k<3;k++){
            float x=(s->baseColor[k]+hides[row].grey*(grey-s->baseColor[k]))*hides[row].gain[k];
            x*=(1+0.22f*broad+0.16f*fine)*(1-0.55f*crease);
            x+=0.55f*scuff*x*(1-x)+0.02f*scuff;
            s->baseColor[k]=clampf(x+dust*(earth[k]-x),0.002f,0.90f);
        }
        s->roughness=clampf(s->roughness+0.10f*fine+0.10f*dust-0.06f*scuff,0.35f,1);
    }
    return 1;
}

void dm1_modern_fabric_finish(unsigned graphic,const DM1ModernCreatureMesh *mesh,
    DM1ModernCreatureSurface *surfaces)
{
    const Fabric *f=fabric_of(graphic);
    float rim[RIM][2],mean=0,radius=0;
    if(leather_finish(graphic,mesh,surfaces))return;
    if(!f||!mesh->vertexCount||!rim_find(mesh,rim))return;
    for(unsigned i=0;i<mesh->vertexCount;i++){
        const float *c=surfaces[i].baseColor;
        mean+=fmaxf(c[0],fmaxf(c[1],c[2]))/mesh->vertexCount;
        radius=fmaxf(radius,hypotf(mesh->vertices[i].x,mesh->vertices[i].z));
    }
    if(!(mean>0)||!(radius>0))return;
    /* Single black corners of the scan would show as holes. */
    static float folds[MAX_V],sum[MAX_V],count[MAX_V];
    for(unsigned i=0;i<mesh->vertexCount;i++){
        const float *c=surfaces[i].baseColor;
        folds[i]=fmaxf(c[0],fmaxf(c[1],c[2]));sum[i]=count[i]=0;
    }
    for(unsigned i=0;i<mesh->indexCount;i++){
        unsigned a=mesh->indices[i],b=mesh->indices[i%3==2?i-2:i+1];
        sum[a]+=folds[b];sum[b]+=folds[a];count[a]++;count[b]++;
    }
    for(unsigned i=0;i<mesh->vertexCount;i++)
        if(count[i]>0)folds[i]=0.4f*folds[i]+0.6f*sum[i]/count[i];
    for(unsigned i=0;i<mesh->vertexCount;i++){
        const DM1ModernCreatureVertex *v=mesh->vertices+i;
        DM1ModernCreatureSurface *s=surfaces+i;
        const float q[3]={v->x/(2*radius),v->y*0.12f,v->z/(2*radius)};
        const float broad=fractal(q,4),fine=fractal(q,19);
        float shade=folds[i]/mean;
        shade=1+f->folds*(shade-1)+0.10f*broad+0.05f*fine;
        const float lit=step_up(0.10f,1.05f,shade),worn=step_up(1.10f,1.75f,shade+0.20f*broad);
        /* Dust from the floor sits low on the cloth. */
        const float dust=0.30f*(1-step_up(0,0.35f,v->y))*(0.7f+0.3f*fine);
        const float hem=1-step_up(0.75f*f->hemWidth,1.25f*f->hemWidth,rim_distance(rim,v->x,v->z));
        const float right=step_up(0.12f,0.20f,q[0]);
        static const float earth[3]={0.055f,0.036f,0.022f};
        for(int k=0;k<3;k++){
            float body=f->cloth[k]+worn*(f->worn[k]-f->cloth[k]);
            const float edge=f->hem[k]+right*(f->end[k]-f->hem[k]);
            body+=hem*(edge*(0.8f+0.4f*worn)-body);
            body=f->deep[k]+lit*(body-f->deep[k]);
            s->baseColor[k]=clampf(body+dust*lit*(earth[k]-body),0.002f,0.90f);
        }
        s->roughness=clampf((graphic==522?0.66f:0.84f)+0.06f*fine-0.10f*worn,0.4f,1);
        s->metallic=0;
        /* One unit is 40 by 16 threads in the weave of both renderers. */
        s->u=0.5f+v->x*3/(2*radius);s->v=0.5f+v->z*7.5f/(2*radius);
    }
}

/* Threads that cross over and under, in [-1,1]. A unit is the item width. */
float dm1_modern_cloth_grain(const float q[3])
{
    return sinf(q[0]*565)*sinf((q[2]+0.5f*q[1])*565)+0.5f*noise3(q[0]*60,q[1]*60,q[2]*60);
}

/* The gems carry the few flat tones of their floor graphics, and the pendants
 * glow evenly. Cut stones are deep and clear instead: dark at the rim, bright
 * where a facet sends the light back, with a hard polish. */
static int jewel_colour(unsigned type,unsigned subtype,unsigned material,float deep[3],float bright[3])
{
    static const struct { uint8_t first,last,material; float deep[3],bright[3]; } stones[]={
        {26,26,0,{0.004f,0.016f,0.110f},{0.060f,0.340f,0.780f}},
        {27,27,0,{0.110f,0.010f,0.003f},{0.800f,0.260f,0.030f}},
        {28,28,0,{0.002f,0.050f,0.012f},{0.080f,0.620f,0.160f}},
        {39,39,2,{0.003f,0.070f,0.020f},{0.090f,0.560f,0.200f}},
        {40,41,2,{0.090f,0.003f,0.004f},{0.640f,0.040f,0.030f}}
    };
    if(type!=THING_TYPE_JUNK)return 0;
    for(unsigned i=0;i<sizeof(stones)/sizeof(stones[0]);i++)
        if(subtype>=stones[i].first&&subtype<=stones[i].last&&material==stones[i].material){
            memcpy(deep,stones[i].deep,3*sizeof(float));
            memcpy(bright,stones[i].bright,3*sizeof(float));
            return 1;
        }
    return 0;
}
static void jewel_finish(DM1ModernCreatureSurface *s,const float deep[3],const float bright[3],
    const float face[3],const float middle[3],float size)
{
    /* One tone per facet, and a soft drift through the stone. */
    const int at[3]={(int)floorf(face[0]*7+0.5f),(int)floorf(face[1]*7+0.5f),(int)floorf(face[2]*7+0.5f)};
    const float q[3]={middle[0]/size,middle[1]/size,middle[2]/size};
    float spark=(hash3(at[0],at[1],at[2])&255u)/255.0f;
    float light=clampf(0.12f+0.62f*spark*spark+0.25f*fractal(q,3),0,1);
    for(int k=0;k<3;k++)s->baseColor[k]=deep[k]+light*(bright[k]-deep[k]);
    s->roughness=0.09f+0.10f*spark;
    s->metallic=0.10f;
}

/* Drawn height over drawn width, and the native width that sets the grain.
 * The meshes store heights as 1.8 for the full rise. Floor marks models that
 * only lie on the floor. The others also serve the inventory. */
typedef struct { uint8_t type,first,last,floor; float ratio,pixels; } Finish;
static const Finish *item_finish(unsigned type,unsigned subtype,int floor)
{
    static const Finish finishes[]={
        {THING_TYPE_ARMOUR,4,4,0,0.9375f,68},{THING_TYPE_ARMOUR,15,15,0,0.9375f,45},
        {THING_TYPE_ARMOUR,16,16,0,0.9375f,64},{THING_TYPE_ARMOUR,18,18,0,0.9375f,68},
        {THING_TYPE_ARMOUR,25,27,0,20.0f/24.0f,34},{THING_TYPE_ARMOUR,36,36,0,20.0f/24.0f,34},
        {THING_TYPE_ARMOUR,28,28,0,5.87f/57.02f,57},{THING_TYPE_ARMOUR,30,30,0,5.87f/70.02f,70},
        {THING_TYPE_ARMOUR,38,38,0,20.0f/34.0f,34},
        {THING_TYPE_ARMOUR,39,39,0,0.9375f,59},{THING_TYPE_ARMOUR,44,44,0,0.9375f,59},
        {THING_TYPE_ARMOUR,49,49,0,0.9375f,59},{THING_TYPE_ARMOUR,56,56,0,0.9375f,45},
        {THING_TYPE_ARMOUR,41,41,0,0.9375f,42},{THING_TYPE_ARMOUR,46,46,0,0.9375f,42},
        {THING_TYPE_ARMOUR,51,51,0,0.9375f,42},
        {THING_TYPE_ARMOUR,41,41,1,9.527f/46.0f,55},{THING_TYPE_ARMOUR,46,46,1,9.527f/46.0f,55},
        {THING_TYPE_ARMOUR,51,51,1,9.527f/46.0f,55},
        {THING_TYPE_ARMOUR,57,57,0,DM1_MODERN_HALTER_HEIGHT_RATIO,42},
        {THING_TYPE_CONTAINER,0,0,0,27.0f/55.9f,47},
        {THING_TYPE_JUNK,0,0,0,2.9327929f/15.388f,16},{THING_TYPE_JUNK,6,8,0,0.9375f,16},
        {THING_TYPE_JUNK,9,24,1,1.0716f/14.6f,16},{THING_TYPE_JUNK,26,28,1,0.60f,16},{THING_TYPE_JUNK,32,32,0,0.9375f,24},
        {THING_TYPE_JUNK,39,39,1,8.0f/16.0f,36},{THING_TYPE_JUNK,40,41,1,7.0f/16.0f,36},
        {THING_TYPE_JUNK,44,44,1,14.0f/30.0f,30},{THING_TYPE_JUNK,50,50,1,5.3792f/31.55f,17}
    };
    /* Identities that share one catalog model. */
    if(type==THING_TYPE_ARMOUR){
        int shield=dm1_modern_shield_icon(subtype);
        if(shield>=0)subtype=shield<=107?28:30;
        else if(dm1_modern_closed_helmet_icon(subtype)>=0)subtype=38;
    }
    for(unsigned i=0;i<sizeof(finishes)/sizeof(finishes[0]);i++){
        const Finish *f=finishes+i;
        if(f->type==type&&subtype>=f->first&&subtype<=f->last&&f->floor==floor)return f;
    }
    return NULL;
}

static const DM1ModernItemImport *build(const DM1ModernItemImport *source,const Finish *finish,unsigned subtype)
{
    static float bend[MAX_V];
    Work *w=malloc(sizeof(*w));
    DM1ModernCreatureMesh *mesh=calloc(1,sizeof(*mesh));
    DM1ModernCreatureSurface *surfaces=NULL;
    uint16_t *corners=NULL;
    DM1ModernItemImport *out=malloc(sizeof(*out));
    DM1ModernCreatureMaterial *materials=NULL;
    int side=0;
    if(!w||!mesh||!out)goto fail;
    float radius=0;
    for(unsigned i=0;i<source->rest->vertexCount;i++)
        radius=fmaxf(radius,hypotf(source->rest->vertices[i].x,source->rest->vertices[i].z));
    if(!(radius>0))goto fail;
    const float rise=w->rise=2*radius*finish->ratio;
    /* Take the finest edge length that fits the mesh limits. */
    float lo=radius*0.004f,hi=radius*2;
    for(int i=0;i<=9;i++){
        float at=i<9?sqrtf(lo*hi):hi;
        if(!load(w,source))goto fail;
        side=0;
        int more=1;
        for(int pass=0;pass<8&&more>0;pass++){
            more=split(w,side,at);
            if(more>0)side=!side;
        }
        if(i==9){if(more<0)goto fail;break;}
        if(more<0)lo=at;else hi=at;
    }
    curvature(w,side,bend);
    surfaces=malloc(3*w->faceCount*sizeof(*surfaces));
    corners=malloc(3*w->faceCount*sizeof(*corners));
    if(!surfaces||!corners)goto fail;
    for(unsigned i=0;i<w->pointCount;i++){
        const float *p=w->points[i].p;
        float r=hypotf(p[0],p[2]),fit=r>radius?radius/r:1;
        mesh->vertices[i]=(DM1ModernCreatureVertex){p[0]*fit,clampf(p[1]*1.8f/rise,0,1.8f),p[2]*fit,
            0,0,0,0,0,0,w->points[i].material};
    }
    for(unsigned f=0;f<w->faceCount;f++)for(int k=0;k<3;k++){
        const Face *t=w->faces[side]+f;
        float deep[3],bright[3];
        unsigned at=3*f+(unsigned)k,v=t->v[k];
        DM1ModernCreatureSurface s=t->s[k];
        /* Full metal goes dark where a coin or key has nothing to reflect. */
        if(finish->pixels<18&&s.metallic>0.5f)s.metallic=0.51f;
        if(finish->type==THING_TYPE_CONTAINER)chest_finish(&s,w->points[v].p,2*radius);
        if(finish->type==THING_TYPE_JUNK&&subtype==32&&w->points[v].material==1){
            /* Old wax on the cheese is dull and darker than fresh paint. */
            static const float wax[3]={0.52f,1.6f,1.4f};
            for(int c=0;c<3;c++)s.baseColor[c]*=wax[c];
            s.roughness=0.50f;
        }
        if(finish->type==THING_TYPE_JUNK&&subtype==32&&w->points[v].material==0)
            for(int c=0;c<3;c++)s.baseColor[c]*=0.6f;
        if(finish->type==THING_TYPE_JUNK&&subtype==39&&w->points[v].material<2)
            for(int c=0;c<3;c++)s.baseColor[c]*=0.55f;
        /* The streak across the lens stays, on darker glass. */
        if(finish->type==THING_TYPE_JUNK&&subtype==50&&w->points[v].material==1){
            for(int c=0;c<3;c++)s.baseColor[c]*=0.40f;
            s.roughness=0.08f;
        }
        if(jewel_colour(finish->type,subtype,w->points[v].material,deep,bright)){
            float face[3]={0,0,0},middle[3]={0,0,0};
            for(int j=0;j<3;j++)for(int c=0;c<3;c++){
                face[c]+=t->s[j].normal[c]/3;
                middle[c]+=w->points[t->v[j]].p[c]/3;
            }
            jewel_finish(&s,deep,bright,face,middle,2*radius);
        }else wear(&s,w->points[v].p,bend[v],2*radius*fmaxf(1,36/finish->pixels),w->points[v].p[1]/rise);
        s.normal[1]*=rise/1.8f;
        if(!unit3(s.normal))goto fail;
        surfaces[at]=s;
        corners[at]=(uint16_t)at;
        mesh->indices[at]=(uint16_t)v;
        DM1ModernCreatureVertex *vertex=mesh->vertices+v;
        vertex->nx=s.normal[0];vertex->ny=s.normal[1];vertex->nz=s.normal[2];
        vertex->u=s.u;vertex->v=s.v;vertex->roughness=s.roughness;
    }
    mesh->vertexCount=w->pointCount;
    mesh->indexCount=3*w->faceCount;
    materials=malloc(source->materialCount*sizeof(*materials));
    if(!materials)goto fail;
    memcpy(materials,source->materials,source->materialCount*sizeof(*materials));
    /* Silver and stones reflect the torch. They do not shine by themselves. */
    if(finish->type==THING_TYPE_JUNK&&subtype>=39&&subtype<=41)
        for(unsigned i=0;i<(unsigned)source->materialCount;i++)
            for(int k=0;k<3;k++)materials[i].emissive[k]*=0.06f;
    *out=(DM1ModernItemImport){mesh,materials,surfaces,corners,
        source->materialCount,3*w->faceCount};
    if(!dm1_modern_item_import_valid(out))goto fail;
    free(w);
    return out;
fail:
    free(w);free(mesh);free(surfaces);free(corners);free(materials);free(out);
    return NULL;
}

/* The render thread owns the cache. A model that does not fit the mesh
 * limits keeps its authored surface. */
const DM1ModernItemImport *dm1_modern_worn_item(unsigned type,unsigned subtype,
    int floor,const DM1ModernItemImport *source)
{
    const Finish *finish=item_finish(type,subtype,floor);
    static struct { const DM1ModernItemImport *source,*worn; } cache[CACHE];
    static unsigned used;
    if(!source||!finish)return source;
    for(unsigned i=0;i<used;i++)if(cache[i].source==source)return cache[i].worn;
    if(used==CACHE)return source;
    const DM1ModernItemImport *worn=build(source,finish,subtype);
    cache[used].source=source;
    cache[used].worn=worn?worn:source;
    return cache[used++].worn;
}
