/* G555 serves Foot Plate and both magical greaves. The CSB Bob model lies
 * flat in XZ, matching the long horizontal source presentation.
 * DUNGEON.C G0237 and DUNVIEW.C G0209 select the source graphic. */
#include "dm1_modern_item_mesh.h"
#include "dm1_modern_creature_transform.h"
#include "dm1_modern_item_normals.h"
#include "csb_v22_plate_greaves.h"
#include <math.h>
#include <string.h>

typedef struct { float p[3],n[3]; unsigned char mat; } BobItemPoint;
#include "dm1_modern_greave_strap.inc"

#define LEATHER {{0.23f,0.055f,0.012f},0.76f,0.02f,{0}}
static const DM1ModernCreatureMaterial finishes[3][3]={
    {{{0.60f,0.65f,0.70f},0.26f,0.88f,{0}},
     {{0.77f,0.80f,0.83f},0.22f,0.91f,{0}},LEATHER},
    {{{0.12f,0.15f,0.20f},0.39f,0.82f,{0}},
     {{0.29f,0.33f,0.40f},0.30f,0.86f,{0}},LEATHER},
    /* Match ordinary Torso Plate steel for both poses. */
    {{{0.34f,0.39f,0.46f},0.34f,0.85f,{0}},
     {{0.58f,0.63f,0.69f},0.27f,0.89f,{0}},LEATHER}
};
#undef LEATHER
static float raw[DM1_MODERN_CREATURE_MAX_VERTICES*8u];
static DM1ModernCreatureMesh mesh;
static DM1ModernCreatureSurface surfaces[3][DM1_MODERN_CREATURE_MAX_VERTICES];
static DM1ModernItemImport assets[3];

const DM1ModernItemImport *dm1_modern_plate_greaves_import(unsigned subtype)
{
    unsigned variant;
    if(subtype==46u)variant=0;
    else if(subtype==51u)variant=1;
    else if(subtype==41u)variant=2;
    else return NULL;
    if(assets[variant].surfaceCount)return &assets[variant];
    if(!mesh.indexCount){
        int count=0;
        float zlo=INFINITY,zhi=-INFINITY,ylo=INFINITY,yhi=-INFINITY;
        if(!csb_v22_plate_greaves_build(raw,sizeof(raw)/sizeof(raw[0]),&count) ||
           count<=0||count>(int)DM1_MODERN_CREATURE_MAX_VERTICES ||
           count>(int)DM1_MODERN_CREATURE_MAX_INDICES||count%3)return NULL;
        for(int i=0;i<count;i++){
            zlo=fminf(zlo,raw[8*i+2]);zhi=fmaxf(zhi,raw[8*i+2]);
            ylo=fminf(ylo,raw[8*i+1]);yhi=fmaxf(yhi,raw[8*i+1]);
        }
        if(!isfinite(zlo)||!isfinite(zhi)||!isfinite(ylo)||!isfinite(yhi)||
           zhi<=zlo||yhi<=ylo)return NULL;
        float sy=1.8f/(zhi-zlo);
        for(int i=0;i<count;i++){
            const float *p=raw+8*i;
            unsigned mat=(unsigned)(p[3]*4.0f);
            float nx=p[5],ny=-p[7]/sy,nz=p[6];
            float inv=1.0f/sqrtf(nx*nx+ny*ny+nz*nz);
            if(mat>=2||!isfinite(inv)){memset(&mesh,0,sizeof(mesh));return NULL;}
            nx*=inv;ny*=inv;nz*=inv;
            mesh.vertices[i]=(DM1ModernCreatureVertex){
                p[0],(zhi-p[2])*sy,p[1]-(ylo+yhi)*0.5f,nx,ny,nz,
                p[3],p[4],0.35f,(uint8_t)mat};
            mesh.indices[i]=(uint16_t)i;
        }
        mesh.vertexCount=mesh.indexCount=(unsigned)count;
        dm1_modern_item_smooth_normals(&mesh,0.82f);
    }
    for(unsigned i=0;i<mesh.vertexCount;i++){
        const DM1ModernCreatureVertex *v=mesh.vertices+i;
        const DM1ModernCreatureMaterial *m=&finishes[variant][v->material];
        surfaces[variant][i]=(DM1ModernCreatureSurface){v->u,v->v,m->roughness,m->metallic,
            {m->baseColor[0],m->baseColor[1],m->baseColor[2]},{v->nx,v->ny,v->nz}};
    }
    assets[variant]=(DM1ModernItemImport){&mesh,finishes[variant],surfaces[variant],
        mesh.indices,2,mesh.vertexCount};
    return &assets[variant];
}

/* These are fitted rigid transforms of the two authored parts, not
 * source metadata. See docs/parity/DM1_PC34_G555_SUPPORT_2026-12-27.md.
 * The rows map centered Bob coordinates to right, down, toward viewer. */
static const float support[2][3][4]={
    {{ 0.40521790f, 0.67080510f, 0.62114327f,-7.5f},
     {-0.08633650f, 0.70446647f,-0.70446647f,-4.23682684f},
     {-0.91013431f, 0.23183509f, 0.34337739f,-5.0f}},
    {{-0.49595266f,-0.65726650f, 0.56747837f, 7.5f},
     {-0.12697959f, 0.70138298f, 0.70138298f,-3.96805398f},
     {-0.85901521f, 0.27579459f,-0.43131219f, 5.0f}}
};
static DM1ModernCreatureMesh floorMesh;
static float floorHeight,floorDiameter;

static int build_floor_pose(void)
{
    int count=0;
    float height=0,radius=0;
    if(!csb_v22_plate_greaves_build(raw,sizeof(raw)/sizeof(raw[0]),&count)||
       count<=0||count%3||count>(int)DM1_MODERN_CREATURE_MAX_VERTICES||
       count>(int)DM1_MODERN_CREATURE_MAX_INDICES)return 0;
    for(int i=0;i<count;i++){
        const float *p=raw+8*i;
        const float unit=82.0f/0.9f;
        float side=p[2]>0?1.0f:-1.0f;
        float x=p[0]*unit+8*side+1.1f,y=p[2]*unit-5.5f*side,z=p[1]*unit-4;
        float q[3],n[3];
        for(int j=0;j<3;j++){
            const float *r=support[side<0][j];
            q[j]=r[0]*x+r[1]*y+r[2]*z+r[3];
            n[j]=r[0]*p[5]+r[1]*p[7]+r[2]*p[6];
        }
        if(q[1]>0.00001f||!(p[3]>=0&&p[3]<0.5f))return 0;
        if(fabsf(q[1])<0.00001f)q[1]=0;
        height=fmaxf(height,-q[1]);
        radius=fmaxf(radius,hypotf(q[0],q[2]));
        floorMesh.vertices[i]=(DM1ModernCreatureVertex){
            q[0],-q[1],q[2],n[0],-n[1],n[2],p[3],p[4],0.35f,(uint8_t)(p[3]*4)};
        floorMesh.indices[i]=(uint16_t)i;
    }
    if(!(height>0&&radius>0))return 0;
    floorMesh.vertexCount=floorMesh.indexCount=(unsigned)count;
    dm1_modern_item_smooth_normals(&floorMesh,0.82f);
    /* Only the DM1 floor image shows the brown leather. Keep the two
     * independent steel supports and apply one fit to the whole assembly. */
    const unsigned points=sizeof(greave_strap_vertices)/sizeof(greave_strap_vertices[0]);
    const unsigned corners=sizeof(greave_strap_indices)/sizeof(greave_strap_indices[0]);
    if(points>DM1_MODERN_CREATURE_MAX_VERTICES-count ||
       corners>DM1_MODERN_CREATURE_MAX_INDICES-count)goto fail;
    for(unsigned i=0;i<points;i++){
        const BobItemPoint *v=greave_strap_vertices+i;
        if(v->mat!=2||!(v->p[1]>0&&v->p[1]<height))goto fail;
        radius=fmaxf(radius,hypotf(v->p[0],v->p[2]));
        floorMesh.vertices[count+i]=(DM1ModernCreatureVertex){
            v->p[0],v->p[1],v->p[2],v->n[0],v->n[1],v->n[2],
            0,0,finishes[0][2].roughness,v->mat};
    }
    for(unsigned i=0;i<corners;i++){
        if(greave_strap_indices[i]>=points)goto fail;
        floorMesh.indices[count+i]=(uint16_t)(count+greave_strap_indices[i]);
    }
    floorMesh.vertexCount+=points;
    floorMesh.indexCount+=corners;
    /* Undo the renderer's vertical normalization for positions and
     * inverse-transposed normals. The resulting world scale is uniform. */
    for(unsigned i=0;i<floorMesh.vertexCount;i++){
        DM1ModernCreatureVertex *v=floorMesh.vertices+i;
        v->y*=1.8f/height;
        v->ny*=height/1.8f;
        float inv=1.0f/sqrtf(v->nx*v->nx+v->ny*v->ny+v->nz*v->nz);
        v->nx*=inv;v->ny*=inv;v->nz*=inv;
    }
    floorHeight=height;floorDiameter=2*radius;
    return 1;
fail:
    floorMesh.indexCount=floorMesh.vertexCount=0;
    return 0;
}

const DM1ModernItemImport *dm1_modern_floor_greaves_import(unsigned subtype)
{
    static DM1ModernCreatureSurface floorSurfaces[3][DM1_MODERN_CREATURE_MAX_VERTICES];
    static DM1ModernItemImport floorAssets[3];
    if(subtype!=41&&subtype!=46&&subtype!=51)return NULL;
    unsigned variant=subtype==41?2u:subtype==51;
    if(floorAssets[variant].surfaceCount)return &floorAssets[variant];
    if(!floorMesh.indexCount&&!build_floor_pose())return NULL;
    for(unsigned i=0;i<floorMesh.vertexCount;i++){
        const DM1ModernCreatureVertex *v=floorMesh.vertices+i;
        const DM1ModernCreatureMaterial *m=&finishes[variant][v->material];
        floorSurfaces[variant][i]=(DM1ModernCreatureSurface){v->u,v->v,m->roughness,m->metallic,
            {m->baseColor[0],m->baseColor[1],m->baseColor[2]},{v->nx,v->ny,v->nz}};
    }
    DM1ModernItemImport asset={&floorMesh,finishes[variant],floorSurfaces[variant],
        floorMesh.indices,3,floorMesh.vertexCount};
    if(!dm1_modern_item_import_valid(&asset))return NULL;
    floorAssets[variant]=asset;
    return &floorAssets[variant];
}

int dm1_modern_fit_floor_greaves(Dm1ModernPrimitive *p)
{
    if(!p||!p->sourceItemMesh||p->sourceItemGreavesFloor||p->sourceItemDisplayTilt||
       p->sourceItemType!=THING_TYPE_ARMOUR||p->sourceItemFacing>3||
       p->sprite.width<1||p->sprite.height<1||!(p->width>0&&p->height>0)||
       !dm1_modern_floor_greaves_import(p->sourceItemSubtype))return 0;
    float w=p->sprite.width,h=p->sprite.height;
    float left=p->sourceMaskX-112,top=p->sourceMaskY-101;
    float right=left+w,bottom=top+h;
    float lo=INFINITY,hi=-INFINITY,mn=INFINITY,mx=-INFINITY;
    /* Bound both plates together before perspective division. Separate
     * vertical fits would put their contacts on different planes. */
    for(unsigned i=0;i<floorMesh.vertexCount;i++){
        const DM1ModernCreatureVertex *v=floorMesh.vertices+i;
        float x=v->x,z=v->z,y=-v->y*floorHeight/1.8f;
        dm1_greaves_floor_yaw(p,&x,&z);
        z*=tanf(0.55f)/112.0f;
        lo=fminf(lo,x+left*z);hi=fmaxf(hi,x+right*z);
        mn=fminf(mn,y+top*z);mx=fmaxf(mx,y+bottom*z);
    }
    if(!(hi>lo&&mx>mn))return 0;
    float unit=p->width/w;
    float scale=unit*fminf(w/(hi-lo),h/(mx-mn));
    if(!isfinite(scale)||scale<=0)return 0;
    static const float rightX[4]={-1,0,1,0},rightZ[4]={0,-1,0,1};
    float shift=-0.5f*scale*(lo+hi);
    p->x+=rightX[p->sourceItemFacing]*shift;
    p->z+=rightZ[p->sourceItemFacing]*shift;
    p->y+=scale*(mx+0.5f*floorHeight)-0.5f*p->height;
    p->width=scale*floorDiameter;p->height=scale*floorHeight;
    p->previousX=p->x;p->previousY=p->y;p->previousZ=p->z;
    p->sourceItemGreavesFloor=1;
    return 1;
}
