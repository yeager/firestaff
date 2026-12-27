#include "dm1_modern_mummy_mesh.h"

#include <math.h>
#include <string.h>

#define PI 3.14159265358979323846f

typedef struct Vec3 { float x, y, z; } Vec3;

static Vec3 add(Vec3 a, Vec3 b) { return (Vec3){a.x+b.x,a.y+b.y,a.z+b.z}; }
static Vec3 sub(Vec3 a, Vec3 b) { return (Vec3){a.x-b.x,a.y-b.y,a.z-b.z}; }
static Vec3 mul(Vec3 a, float s) { return (Vec3){a.x*s,a.y*s,a.z*s}; }
static float dot(Vec3 a, Vec3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
static Vec3 cross(Vec3 a, Vec3 b)
{
    return (Vec3){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
static Vec3 unit(Vec3 a)
{
    float length=sqrtf(dot(a,a));
    return length>0.000001f?mul(a,1.0f/length):(Vec3){0,1,0};
}

static int vertex(DM1ModernMummyMesh *mesh, Vec3 p, Vec3 n, float u, float v,
                  float roughness, uint8_t material, uint16_t *index)
{
    DM1ModernMummyVertex *out;
    if(mesh->vertexCount>=DM1_MODERN_MUMMY_MAX_VERTICES)return 0;
    *index=(uint16_t)mesh->vertexCount++;
    out=&mesh->vertices[*index];
    out->x=p.x;out->y=p.y;out->z=p.z;
    n=unit(n);out->nx=n.x;out->ny=n.y;out->nz=n.z;
    out->u=u;out->v=v;out->roughness=roughness;out->material=material;
    return 1;
}

static int triangle(DM1ModernMummyMesh *mesh, uint16_t a, uint16_t b,
                    uint16_t c)
{
    const DM1ModernMummyVertex *va=&mesh->vertices[a],*vb=&mesh->vertices[b],
        *vc=&mesh->vertices[c];
    Vec3 pa={va->x,va->y,va->z},pb={vb->x,vb->y,vb->z},pc={vc->x,vc->y,vc->z};
    Vec3 n={va->nx+vb->nx+vc->nx,va->ny+vb->ny+vc->ny,
        va->nz+vb->nz+vc->nz};
    float facing=dot(cross(sub(pb,pa),sub(pc,pa)),n);
    if(mesh->indexCount+3u>DM1_MODERN_MUMMY_MAX_INDICES||
       fabsf(facing)<0.00000001f)return 0;
    if(facing<0.0f){uint16_t swap=b;b=c;c=swap;}
    mesh->indices[mesh->indexCount++]=a;
    mesh->indices[mesh->indexCount++]=b;
    mesh->indices[mesh->indexCount++]=c;
    return 1;
}

static int ellipsoid(DM1ModernMummyMesh *mesh, Vec3 center,
                     float rx,float ry,float rz,int sides,int rings,
                     float roughness,uint8_t material)
{
    uint16_t bottom,top;
    unsigned first=mesh->vertexCount;
    if(!vertex(mesh,add(center,(Vec3){0,-ry,0}),(Vec3){0,-1,0},
               0.5f,1.0f,roughness,material,&bottom))return 0;
    for(int row=1;row<rings;row++) {
        float latitude=-PI*0.5f+PI*(float)row/(float)rings;
        float y=sinf(latitude),radius=cosf(latitude);
        for(int side=0;side<=sides;side++) {
            float longitude=2.0f*PI*(float)side/(float)sides;
            float x=cosf(longitude),z=sinf(longitude);
            Vec3 offset={rx*radius*x,ry*y,rz*radius*z};
            Vec3 normal={radius*x/rx,y/ry,radius*z/rz};
            uint16_t ignored;
            if(!vertex(mesh,add(center,offset),normal,
                (float)side/(float)sides,1.0f-(float)row/(float)rings,
                roughness,material,&ignored))return 0;
        }
    }
    if(!vertex(mesh,add(center,(Vec3){0,ry,0}),(Vec3){0,1,0},
               0.5f,0.0f,roughness,material,&top))return 0;
    for(int side=0;side<sides;side++) {
        uint16_t a=(uint16_t)(first+1u+(unsigned)side);
        if(!triangle(mesh,bottom,(uint16_t)(a+1u),a))return 0;
    }
    for(int row=0;row<rings-2;row++)for(int side=0;side<sides;side++) {
        uint16_t a=(uint16_t)(first+1u+(unsigned)row*(unsigned)(sides+1)+
            (unsigned)side);
        uint16_t b=(uint16_t)(a+(unsigned)(sides+1));
        if(!triangle(mesh,a,b,(uint16_t)(a+1u))||
           !triangle(mesh,(uint16_t)(a+1u),b,(uint16_t)(b+1u)))return 0;
    }
    for(int side=0;side<sides;side++) {
        uint16_t a=(uint16_t)(first+1u+(unsigned)(rings-2)*
            (unsigned)(sides+1)+(unsigned)side);
        if(!triangle(mesh,a,(uint16_t)(a+1u),top))return 0;
    }
    return 1;
}

static int axis(Vec3 a,Vec3 b,Vec3 *tangent,Vec3 *u,Vec3 *v,float *length)
{
    Vec3 delta=sub(b,a),reference;
    *length=sqrtf(dot(delta,delta));
    if(*length<0.05f)return 0;
    *tangent=mul(delta,1.0f/ *length);
    reference=fabsf(tangent->z)<0.85f?(Vec3){0,0,1}:(Vec3){1,0,0};
    *u=unit(cross(reference,*tangent));
    *v=unit(cross(*tangent,*u));
    return 1;
}

static int tapered_limb(DM1ModernMummyMesh *mesh,Vec3 a,Vec3 b,
                        float radiusA,float radiusB,int sides,int rings)
{
    Vec3 tangent,u,v;float length;
    unsigned first=mesh->vertexCount;
    if(!axis(a,b,&tangent,&u,&v,&length))return 0;
    for(int row=0;row<=rings;row++) {
        float t=(float)row/(float)rings;
        float radius=radiusA+(radiusB-radiusA)*t;
        Vec3 center=add(a,mul(tangent,length*t));
        for(int side=0;side<=sides;side++) {
            float angle=2.0f*PI*(float)side/(float)sides;
            Vec3 normal=add(mul(u,cosf(angle)),mul(v,sinf(angle)));
            uint16_t ignored;
            if(!vertex(mesh,add(center,mul(normal,radius)),normal,
                (float)side/(float)sides,t,0.82f,
                DM1_MODERN_MUMMY_BODY,&ignored))return 0;
        }
    }
    for(int row=0;row<rings;row++)for(int side=0;side<sides;side++) {
        uint16_t a0=(uint16_t)(first+(unsigned)row*(unsigned)(sides+1)+
            (unsigned)side);
        uint16_t b0=(uint16_t)(a0+(unsigned)(sides+1));
        if(!triangle(mesh,a0,b0,(uint16_t)(a0+1u))||
           !triangle(mesh,(uint16_t)(a0+1u),b0,(uint16_t)(b0+1u)))return 0;
    }
    return 1;
}

static int bandage(DM1ModernMummyMesh *mesh,Vec3 a,Vec3 b,
                   float radiusA,float radiusB,int turns,float width,
                   float phase)
{
    Vec3 tangent,u,v;float length,half;
    unsigned first=mesh->vertexCount;
    int steps=turns*18;
    if(!axis(a,b,&tangent,&u,&v,&length))return 0;
    half=width/(2.0f*length);
    if(half>=0.25f)return 0;
    for(int step=0;step<=steps;step++) {
        float t=half+(1.0f-2.0f*half)*(float)step/(float)steps;
        float angle=phase+2.0f*PI*(float)turns*t;
        Vec3 normal=add(mul(u,cosf(angle)),mul(v,sinf(angle)));
        float radius=radiusA+(radiusB-radiusA)*t+0.013f;
        for(int edge=0;edge<2;edge++) {
            float along=t+(edge?half:-half);
            Vec3 center=add(a,mul(tangent,length*along));
            uint16_t ignored;
            if(!vertex(mesh,add(center,mul(normal,radius)),normal,
                (float)turns*t,(float)edge,0.94f,
                DM1_MODERN_MUMMY_BANDAGE,&ignored))return 0;
        }
    }
    for(int step=0;step<steps;step++) {
        uint16_t a0=(uint16_t)(first+(unsigned)step*2u);
        if(!triangle(mesh,a0,(uint16_t)(a0+1u),(uint16_t)(a0+2u))||
           !triangle(mesh,(uint16_t)(a0+1u),(uint16_t)(a0+3u),
                     (uint16_t)(a0+2u)))return 0;
    }
    return 1;
}

int dm1_modern_mummy_mesh_build(DM1ModernMummyMesh *output)
{
    DM1ModernMummyMesh candidate;
    if(!output)return 0;
    memset(&candidate,0,sizeof(candidate));
    /* ReDMCSB DUNVIEW.C F0115:5319-5394 selects the original creature
     * aspect. This separate V2.2 anatomy is new art; no source pixels are
     * copied, and the original sprite remains the parity authority. */
    if(!ellipsoid(&candidate,(Vec3){0,1.05f,0},0.295f,0.43f,0.19f,
            16,10,0.82f,DM1_MODERN_MUMMY_BODY)||
       !ellipsoid(&candidate,(Vec3){0,1.59f,0},0.17f,0.21f,0.155f,
            16,10,0.82f,DM1_MODERN_MUMMY_BODY)||
       !bandage(&candidate,(Vec3){0,0.77f,0},(Vec3){0,1.37f,0},
            0.20f,0.27f,7,0.045f,0.2f)||
       !bandage(&candidate,(Vec3){0,1.43f,0},(Vec3){0,1.75f,0},
            0.145f,0.11f,3,0.035f,0.8f))return 0;
    for(int side=-1;side<=1;side+=2) {
        float sign=(float)side;
        Vec3 shoulder={sign*0.285f,1.34f,0};
        Vec3 elbow={sign*0.39f,1.02f,0.025f};
        Vec3 wrist={sign*0.35f,0.72f,0.07f};
        Vec3 hip={sign*0.14f,0.77f,0};
        Vec3 knee={sign*0.18f,0.43f,0.015f};
        Vec3 ankle={sign*0.18f,0.09f,0.035f};
        if(!tapered_limb(&candidate,shoulder,elbow,0.085f,0.07f,12,6)||
           !tapered_limb(&candidate,elbow,wrist,0.07f,0.048f,12,6)||
           !tapered_limb(&candidate,hip,knee,0.12f,0.10f,12,6)||
           !tapered_limb(&candidate,knee,ankle,0.10f,0.065f,12,6)||
           !bandage(&candidate,shoulder,elbow,0.085f,0.07f,3,0.025f,0.3f)||
           !bandage(&candidate,elbow,wrist,0.07f,0.048f,3,0.023f,1.0f)||
           !bandage(&candidate,hip,knee,0.12f,0.10f,3,0.030f,0.5f)||
           !bandage(&candidate,knee,ankle,0.10f,0.065f,3,0.025f,1.2f)||
           !ellipsoid(&candidate,(Vec3){sign*0.18f,0.075f,0.10f},
                0.09f,0.075f,0.16f,10,6,0.85f,DM1_MODERN_MUMMY_BODY)||
           !ellipsoid(&candidate,(Vec3){sign*0.35f,0.69f,0.07f},
                0.06f,0.09f,0.045f,10,6,0.85f,DM1_MODERN_MUMMY_BODY)||
           !ellipsoid(&candidate,(Vec3){sign*0.065f,1.61f,0.153f},
                0.028f,0.021f,0.010f,10,6,0.97f,
                DM1_MODERN_MUMMY_SHADOW))return 0;
    }
    *output=candidate;
    return 1;
}
