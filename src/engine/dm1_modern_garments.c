/* ReDMCSB DUNGEON.C G0237:155,157,182,184. Icons 67/68 and 75/76
 * distinguish the chest garments sharing floor aspects G523 and G518.
 * The two pairs each share one rest mesh and separate surface samples. */
#include "dm1_modern_item_mesh.h"
#include <math.h>
#include <string.h>

typedef struct { float p[3],n[3]; unsigned char mat; } BobItemPoint;
#include "dm1_modern_woven_robe_mesh.inc"
#include "dm1_modern_mail_aketon_mesh.inc"

#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
#define LEATHER {{0.27f,0.073f,0.014f},0.68f,0.0f,{0}}
static const DM1ModernCreatureMaterial finishes[4][3]={
    {{{0.30f,0.29f,0.27f},0.84f,0.0f,{0}}, LEATHER,
     {{0.085f,0.080f,0.075f},0.79f,0.0f,{0}}},
    {{{0.69f,0.67f,0.62f},0.73f,0.0f,{0}}, LEATHER,
     {{0.96f,0.56f,0.047f},0.38f,0.67f,{0}}},
    {{{0.37f,0.39f,0.42f},0.55f,0.82f,{0}}, LEATHER,
     {{0.19f,0.21f,0.24f},0.44f,0.84f,{0}}},
    {{{0.72f,0.76f,0.81f},0.34f,0.90f,{0}}, LEATHER,
     {{0.42f,0.46f,0.51f},0.28f,0.91f,{0}}}
};

static const DM1ModernItemImport *garment(unsigned variant,DM1ModernCreatureMesh *mesh,
    DM1ModernCreatureSurface *surfaces,const BobItemPoint *points,unsigned count,
    const unsigned short *indices,unsigned indexCount,const unsigned char *axis)
{
    static DM1ModernItemImport assets[4];
    DM1ModernItemImport *asset=assets+variant;
    if(asset->rest)return asset;
    if(count>DM1_MODERN_CREATURE_MAX_VERTICES||indexCount>DM1_MODERN_CREATURE_MAX_INDICES)
        return NULL;
    if(!mesh->vertexCount){
        float low=INFINITY,high=-INFINITY;
        for(unsigned i=0;i<count;i++){
            low=fminf(low,-points[i].p[2]);
            high=fmaxf(high,-points[i].p[2]);
        }
        if(!(high>low))return NULL;
        const float sy=1.8f/(high-low);
        for(unsigned i=0;i<count;i++){
            const BobItemPoint *p=points+i;
            if(p->mat>=3)return NULL;
            /* Rotate the Bob top surface towards the display camera.
             * Project each face along its dominant axis before rotating.
             * Both renderers evaluate the weave in the full UV interval. */
            float nx=p->n[0],ny=-p->n[2]/sy,nz=p->n[1];
            float inv=1.0f/sqrtf(nx*nx+ny*ny+nz*nz);
            float u=0.5f+(axis[i]==0?p->p[2]:p->p[0])/60.0f;
            float v=0.5f+(axis[i]==1?p->p[2]:p->p[1]-2.0f)/24.0f;
            mesh->vertices[i]=(DM1ModernCreatureVertex){
                p->p[0],(-p->p[2]-low)*sy,p->p[1]-2.0f,
                nx*inv,ny*inv,nz*inv,u,v,finishes[variant&~1u][p->mat].roughness,p->mat};
        }
        memcpy(mesh->indices,indices,indexCount*sizeof(*indices));
        mesh->vertexCount=count;
        mesh->indexCount=indexCount;
    }
    for(unsigned i=0;i<count;i++){
        const DM1ModernCreatureVertex *v=mesh->vertices+i;
        const DM1ModernCreatureMaterial *m=&finishes[variant][v->material];
        float tone=1.0f,rough=m->roughness;
        if(!v->material){
            /* Darken the recessed V and the underside of turned sleeves.
             * Raised mail catches light above the darker interlinked rows. */
            float x=fabsf(v->x),y=-points[i].p[2];
            float opening=fminf(1.0f,fmaxf(0.0f,(y-2.55f)*1.3f-x));
            float recess=fmaxf(0.0f,-points[i].n[1]);
            tone-=0.82f*opening+0.12f*recess;
            if(variant<2){
                float crease=cosf(0.94f*x+0.21f*y);
                tone+=0.12f*crease;
                rough-=0.037f*crease;
            }
            if(x>15.0f){
                float thread=cosf(1.52f*x)*cosf(1.75f*y);
                tone+=variant>=2?0.23f*thread:0.13f;
                rough-=variant>=2?0.09f*thread:0.02f;
            }
        }
        surfaces[i]=(DM1ModernCreatureSurface){v->u,v->v,rough,m->metallic,
            {tone*m->baseColor[0],tone*m->baseColor[1],tone*m->baseColor[2]},
            {v->nx,v->ny,v->nz}};
    }
    *asset=(DM1ModernItemImport){mesh,finishes[variant],surfaces,mesh->indices,3,count};
    return asset;
}

const DM1ModernItemImport *dm1_modern_woven_robe_import(unsigned subtype)
{
    static DM1ModernCreatureMesh mesh;
    static DM1ModernCreatureSurface surfaces[2][COUNT(woven_robe_vertices)];
    if(subtype!=5u&&subtype!=7u)return NULL;
    return garment(subtype==7u,&mesh,surfaces[subtype==7u],woven_robe_vertices,
        COUNT(woven_robe_vertices),woven_robe_indices,COUNT(woven_robe_indices),woven_robe_axis);
}

const DM1ModernItemImport *dm1_modern_mail_aketon_import(unsigned subtype)
{
    static DM1ModernCreatureMesh mesh;
    static DM1ModernCreatureSurface surfaces[2][COUNT(mail_aketon_vertices)];
    if(subtype!=32u&&subtype!=34u)return NULL;
    return garment(2u+(subtype==34u),&mesh,surfaces[subtype==34u],mail_aketon_vertices,
        COUNT(mail_aketon_vertices),mail_aketon_indices,COUNT(mail_aketon_indices),mail_aketon_axis);
}
