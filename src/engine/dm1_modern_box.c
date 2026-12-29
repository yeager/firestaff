/* DM1 G562 and G578 magical boxes. DUNGEON.C G0237:250-251 and
 * DUNVIEW.C G0209:1423-1508 select the two floor graphics. */
#include "dm1_modern_item_mesh.h"
#include <math.h>

typedef struct { float p[3],n[3]; unsigned char mat; } BoxPoint;
#include "dm1_modern_box_mesh.inc"
#include "dm1_modern_floor_box_mesh.inc"

static const DM1ModernCreatureMaterial finishes[4]={
    {{0.018f,0.23f,0.055f},0.30f,0.32f,{0}},
    {{0.52f,0.37f,0.09f},0.32f,0.86f,{0}},
    {{0.055f,0.035f,0.015f},0.43f,0.75f,{0}},
    {{0.08f,0.65f,0.13f},0.19f,0.38f,{0.003f,0.022f,0.004f}}
};
/* PC34 C2500 slots 7/6 or 4/14 color the front and sides. The seam
 * is 12, the handle 8 or 0, and the two clasps use 11 and 15. */
static const DM1ModernCreatureMaterial floorFinishes[2][4]={
    {
        {{0.007f,0.92f,0.012f},0.36f,0.12f,{0}},
        {{0.085f,0.082f,0.082f},0.65f,0.48f,{0}},
        {{1.0f,0.88f,0.024f},0.27f,0.38f,{0}},
        {{0.11f,0.036f,0.006f},0.51f,0.31f,{0}}
    },{
        {{0.006f,0.82f,0.96f},0.36f,0.12f,{0}},
        {{0.085f,0.082f,0.082f},0.65f,0.48f,{0}},
        {{0.97f,0.97f,1.0f},0.24f,0.25f,{0}},
        {{0.012f,0.012f,0.013f},0.51f,0.31f,{0}}
    }
};

/* The darker enamel uses the same material slot as the front.
 * Its surface tint changes across the bevel. */
static const DM1ModernCreatureMaterial sideEnamel[2]={
    {{0.008f,0.26f,0.022f},0.39f,0.12f,{0}},
    {{0.006f,0.035f,0.66f},0.39f,0.12f,{0}}
};

#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
static const DM1ModernItemImport *build_box(unsigned variant)
{
    static DM1ModernCreatureMesh meshes[3];
    static DM1ModernCreatureSurface surfaces[3][DM1_MODERN_CREATURE_MAX_VERTICES];
    static DM1ModernItemImport assets[3];
    if(assets[variant].surfaceCount)return assets+variant;
    DM1ModernCreatureMesh *mesh=meshes+variant;
    int floor=variant!=0,blue=variant==2;
    const DM1ModernCreatureMaterial *materials=floor?floorFinishes[blue]:finishes;
    const BoxPoint *points=floor?floor_box_vertices:box_vertices;
    const unsigned short *faces=floor?floor_box_indices:box_indices;
    unsigned vertices=floor?COUNT(floor_box_vertices):COUNT(box_vertices);
    unsigned indices=floor?COUNT(floor_box_indices):COUNT(box_indices);
    if(indices%3||vertices>DM1_MODERN_CREATURE_MAX_VERTICES||indices>DM1_MODERN_CREATURE_MAX_INDICES)
        return NULL;
    /* Turn the case to expose the right side before F0115 reflection.
     * The green inventory model keeps its original display pose. */
    const float sx=floor?1.8f/11.16f:1.8f/1.04f;
    const float sy=floor?1.8f/11.77f:1.8f/0.9536f;
    const float cosine=floor?0.9396926f:1.0f,sine=floor?0.3420201f:0.0f;
    unsigned short map[DM1_MODERN_CREATURE_MAX_VERTICES];
    mesh->vertexCount=mesh->indexCount=0;
    for(unsigned i=0;i<vertices;i++){
        const BoxPoint *v=points+i;
        unsigned mat=v->mat;
        if(floor){
            /* The two clasps overlap in the editable assembly. Keep
             * only the one belonging to the authenticated object. */
            if(mat==(blue?2:3)){map[i]=UINT16_MAX;continue;}
            if(mat==4)mat=3; /* handle */
            else if(mat==3)mat=2; /* blue cross */
        }
        float nx=(cosine*v->n[0]-sine*v->n[2])/sx,ny=v->n[1]/sy;
        float nz=(sine*v->n[0]+cosine*v->n[2])/sx;
        float len=sqrtf(nx*nx+ny*ny+nz*nz);
        if(mat>=COUNT(finishes)||!(len>0.0f)||!isfinite(len))return NULL;
        nx/=len;ny/=len;nz/=len;
        const DM1ModernCreatureMaterial *m=floor&&mat==0&&v->n[2]<0.5f
            ? &sideEnamel[blue] : &materials[mat];
        float x=v->p[0],y=v->p[1]-(floor?0.04f:0.0f),z=v->p[2]-(floor?0.0f:0.00625f);
        unsigned j=map[i]=mesh->vertexCount++;
        mesh->vertices[j]=(DM1ModernCreatureVertex){
            (cosine*x-sine*z)*sx,y*sy,(sine*x+cosine*z)*sx,nx,ny,nz,0,0,m->roughness,mat};
        surfaces[variant][j]=(DM1ModernCreatureSurface){0,0,m->roughness,m->metallic,
            {m->baseColor[0],m->baseColor[1],m->baseColor[2]},{nx,ny,nz}};
    }
    for(unsigned i=0;i<indices;i+=3){
        if(faces[i]>=vertices||faces[i+1]>=vertices||faces[i+2]>=vertices)return NULL;
        unsigned short a=map[faces[i]],b=map[faces[i+1]],c=map[faces[i+2]];
        if(a==UINT16_MAX&&b==UINT16_MAX&&c==UINT16_MAX)continue;
        if(a==UINT16_MAX||b==UINT16_MAX||c==UINT16_MAX)return NULL;
        mesh->indices[mesh->indexCount++]=a;
        mesh->indices[mesh->indexCount++]=b;
        mesh->indices[mesh->indexCount++]=c;
    }
    DM1ModernItemImport asset={mesh,materials,surfaces[variant],mesh->indices,
                               COUNT(finishes),mesh->vertexCount};
    if(!dm1_modern_item_import_valid(&asset))return NULL;
    assets[variant]=asset;
    return assets+variant;
}

const DM1ModernItemImport *dm1_modern_box_import(void)
{
    return build_box(0);
}

const DM1ModernItemImport *dm1_modern_floor_box_import(unsigned subtype)
{
    return subtype==42?build_box(2):subtype==43?build_box(1):NULL;
}

const DM1ModernItemImport *dm1_modern_blue_box_display_import(void)
{
    static DM1ModernItemImport display;
    static DM1ModernCreatureMaterial materials[COUNT(floorFinishes[1])];
    static DM1ModernCreatureSurface surfaces[COUNT(floor_box_vertices)];
    if(display.surfaceCount)return &display;
    const DM1ModernItemImport *floor=build_box(2);
    if(!floor)return NULL;

    /* PC34 icon 132 uses 14 on the clasp face and 0 at the lid joint.
     * Keep G578's white cross and black handle. */
    for(unsigned i=0;i<COUNT(materials);i++)materials[i]=floor->materials[i];
    materials[0]=sideEnamel[1];
    materials[1]=(DM1ModernCreatureMaterial){{0.012f,0.012f,0.013f},0.65f,0.48f,{0}};

    unsigned j=0;
    for(unsigned i=0;i<COUNT(floor_box_vertices);i++){
        const BoxPoint *v=floor_box_vertices+i;
        if(v->mat==2)continue; /* Same omitted green clasp as build_box(2). */
        if(j>=floor->surfaceCount)return NULL;
        surfaces[j]=floor->surfaces[j];
        if(v->mat<=1){
            const DM1ModernCreatureMaterial *m=&materials[v->mat];
            /* In Bob's unrotated export +Z faces the clasp. Only the
             * upward lid cap is cyan (4), with white (15) side walls. */
            if(v->mat==0){
                if(v->p[1]>=9.79f&&v->n[1]>0.5f)m=&floorFinishes[1][0];
                else if(fabsf(v->n[0])>fabsf(v->n[2]))m=&materials[2];
            }
            for(unsigned k=0;k<3;k++)surfaces[j].baseColor[k]=m->baseColor[k];
        }
        j++;
    }
    if(j!=floor->surfaceCount)return NULL;
    DM1ModernItemImport asset=*floor;
    asset.materials=materials;
    asset.surfaces=surfaces;
    if(!dm1_modern_item_import_valid(&asset))return NULL;
    display=asset;
    return &display;
}
