/* Bob exports in native pixel units. Center each XZ footprint and
 * normalize height for the common CPU and OpenGL item transform. */
#include "dm1_modern_item_mesh.h"
#include <math.h>
#include <string.h>

typedef struct { float p[3],n[3]; unsigned char mat; } BobItemPoint;
#include "dm1_modern_floor_rope_mesh.inc"
#include "dm1_modern_boulder_mesh.inc"
#include "dm1_modern_rabbit_foot_mesh.inc"
#include "dm1_modern_magnifier_mesh.inc"
#include "dm1_modern_corbamite_mesh.inc"
#include "dm1_modern_dawn_mirror_mesh.inc"
#include "dm1_modern_gem_icon_mesh.inc"
#include "dm1_modern_moonstone_mesh.inc"
#include "dm1_modern_pendant_mesh.inc"
#include "dm1_modern_leg_plate_mesh.inc"
#include "dm1_modern_elven_garment_mesh.inc"
#include "dm1_modern_silk_shirt_mesh.inc"
#include "dm1_modern_robe_skirt_mesh.inc"
#include "dm1_modern_blue_garment_mesh.inc"
#include "dm1_modern_leather_pants_mesh.inc"
#include "dm1_modern_floor_sandals_mesh.inc"
#include "dm1_modern_tall_boots_mesh.inc"
#include "dm1_modern_leg_mail_mesh.inc"
#include "dm1_modern_hosen_mesh.inc"
#include "dm1_modern_wall_ring_mesh.inc"

#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
static const DM1ModernItemImport *build_item(
    const BobItemPoint *vertices,unsigned points,const uint16_t *indices,unsigned count,
    const DM1ModernCreatureMaterial *finishes,unsigned materials,
    float dx,float dz,float height,
    DM1ModernCreatureMesh *mesh,DM1ModernCreatureSurface *surfaces,DM1ModernItemImport *asset)
{
    if(asset->rest)return asset;
    const float sy=1.8f/height;
    if(points>DM1_MODERN_CREATURE_MAX_VERTICES||
       count>DM1_MODERN_CREATURE_MAX_INDICES)return NULL;
    for(unsigned i=0;i<points;i++){
        const BobItemPoint *v=vertices+i;
        float nx=v->n[0],ny=v->n[1]/sy,nz=v->n[2];
        float len=sqrtf(nx*nx+ny*ny+nz*nz);
        if(v->mat>=materials||!(len>0.0f)||!isfinite(len))return NULL;
        nx/=len;ny/=len;nz/=len;
        const DM1ModernCreatureMaterial *m=finishes+v->mat;
        mesh->vertices[i]=(DM1ModernCreatureVertex){
            v->p[0]+dx,v->p[1]*sy,v->p[2]+dz,
            nx,ny,nz,0,0,m->roughness,v->mat};
        surfaces[i]=(DM1ModernCreatureSurface){0,0,m->roughness,m->metallic,
            {m->baseColor[0],m->baseColor[1],m->baseColor[2]},{nx,ny,nz}};
    }
    memcpy(mesh->indices,indices,count*sizeof(*indices));
    mesh->vertexCount=points;mesh->indexCount=count;
    DM1ModernItemImport candidate={mesh,finishes,surfaces,mesh->indices,materials,points};
    if(!dm1_modern_item_import_valid(&candidate))return NULL;
    *asset=candidate;
    return asset;
}

/* DUNGEON.C G0237:233. G575 and icon 128 show a grey boulder
 * with a dark base. Normalize the full 14-pixel rise for both views. */
const DM1ModernItemImport *dm1_modern_boulder_import(void)
{
    static const DM1ModernCreatureMaterial stone[]={
        {{0.29f,0.29f,0.29f},0.86f,0.0f,{0}}
    };
    static DM1ModernCreatureMesh mesh;
    static DM1ModernCreatureSurface surfaces[COUNT(boulder_vertices)];
    static DM1ModernItemImport asset;
    if(asset.rest)return &asset;
    if(!build_item(boulder_vertices,COUNT(boulder_vertices),boulder_indices,
        COUNT(boulder_indices),stone,1,0.0587025f,0.0834452f,14.0f,
        &mesh,surfaces,&asset))return NULL;
    for(unsigned i=0;i<mesh.vertexCount;i++){
        DM1ModernCreatureVertex *v=mesh.vertices+i;
        DM1ModernCreatureSurface *s=surfaces+i;
        float x=v->x,y=boulder_vertices[i].p[1],z=v->z;
        /* Use rest-space stone grain so coincident UV seams and
         * mirrored copies have the same finish. */
        float grain=sinf(1.34f*x+2.3f*z+0.87f*y)*cosf(3.13f*y-0.8f*z);
        float vein=sinf(1.2f*x+0.67f*z-0.85f*y+0.42f*grain);
        float seam=expf(-19.0f*vein*vein);
        float gain=(0.24f+0.88f*fminf(1.0f,y/9.0f))*
                   (1.0f+0.31f*grain-0.45f*seam);
        for(int k=0;k<3;k++)s->baseColor[k]*=gain;
        s->roughness+=0.075f*seam-0.06f*grain;
        unsigned axis=boulder_axis[i];
        s->u=v->u=0.5f+(axis==0?z:x)/24.0f;
        s->v=v->v=0.5f+(axis==1?z:y-7.0f)/18.0f;
    }
    return &asset;
}

const DM1ModernItemImport *dm1_modern_wall_ring_import(void)
{
    static const DM1ModernCreatureMaterial finishes[]={
        {{0.22f,0.044f,0.013f},0.82f,0.0f,{0}},
        {{0.043f,0.040f,0.038f},0.34f,0.72f,{0}},
        {{0.40f,0.40f,0.43f},0.31f,0.70f,{0}},
        {{0.43f,0.006f,0.003f},0.78f,0.0f,{0}}
    };
    static DM1ModernCreatureMesh mesh;
    static DM1ModernCreatureSurface surfaces[COUNT(wall_ring_vertices)];
    static DM1ModernItemImport asset;
    if(asset.rest)return &asset;
    if(!build_item(wall_ring_vertices,COUNT(wall_ring_vertices),
        wall_ring_indices,COUNT(wall_ring_indices),finishes,COUNT(finishes),
        0.0f,0.0f,26.0f,&mesh,surfaces,&asset))return NULL;
    /* Bake darker grain into the recessed fibers. Ambient occlusion
     * is local to the board, immediately under the hoop and rivets. */
    for(unsigned i=0;i<mesh.vertexCount;i++){
        const BobItemPoint *v=wall_ring_vertices+i;
        if(v->mat || v->p[2]<1.52f)continue;
        float x=v->p[0],z=v->p[1];
        float ring=hypotf(x-0.36f,z-8.86f)-7.14f;
        float pin=hypotf(fabsf(x-0.5f)-10.5f,fabsf(z-15.0f)-5.0f);
        float value=1.14f+7.0f*(v->p[2]-1.581f);
        value*=1.0f-0.58f*expf(-0.42f*ring*ring);
        value*=1.0f-0.79f*expf(-0.56f*pin*pin);
        for(int c=0;c<3;c++)surfaces[i].baseColor[c]*=value;
    }
    return &asset;
}

/* PC34 G571 uses two browns (3 and 5) and dark grey shadows (12).
 * Shade the underside and the grooves between individual plies. */
const DM1ModernItemImport *dm1_modern_floor_rope_import(void)
{
    static const DM1ModernCreatureMaterial finishes[]={
        {{0.27f,0.074f,0.002f},0.82f,0,{0}},
        {{0.14f,0.024f,0.001f},0.91f,0,{0}},
        {{0.235f,0.066f,0.004f},0.86f,0,{0}}
    };
    static DM1ModernCreatureMesh mesh;
    static DM1ModernCreatureSurface surfaces[COUNT(floor_rope_vertices)];
    static DM1ModernItemImport asset;
    if(asset.rest)return &asset;
    if(!build_item(floor_rope_vertices,COUNT(floor_rope_vertices),
        floor_rope_indices,COUNT(floor_rope_indices),finishes,COUNT(finishes),
        0.077880f,-0.880217f,5.835779f,&mesh,surfaces,&asset))return NULL;
    for(unsigned i=0;i<mesh.vertexCount;i++){
        const BobItemPoint *v=floor_rope_vertices+i;
        float fibre=sinf(v->p[0]*2.2f+v->p[2]*1.3f+v->p[1]*3.7f);
        float gain=0.76f+0.33f*v->n[1]+0.12f*fibre;
        for(int c=0;c<3;c++)surfaces[i].baseColor[c]*=gain;
        mesh.vertices[i].roughness+=0.045f*fibre;
        surfaces[i].roughness=mesh.vertices[i].roughness;
    }
    return &asset;
}

const DM1ModernItemImport *dm1_modern_rabbit_foot_import(void)
{
    static const DM1ModernCreatureMaterial finishes[2]={
        {{0.86f,0.93f,1.00f},0.93f,0.0f,{0}},
        {{1.00f,0.85f,0.002f},0.32f,0.54f,{0}}
    };
    static DM1ModernCreatureMesh mesh;
    static DM1ModernCreatureSurface surfaces[COUNT(rabbit_foot_vertices)];
    static DM1ModernItemImport asset;
    if(asset.rest)return &asset;
    if(!build_item(rabbit_foot_vertices,COUNT(rabbit_foot_vertices),
        rabbit_foot_indices,COUNT(rabbit_foot_indices),finishes,COUNT(finishes),
        0.588179f,-1.156365f,4.997485f,&mesh,surfaces,&asset))return NULL;
    /* G572 uses light grey and white fur. Darken the underside and
     * vary the nap across the toes and arch. */
    for(unsigned i=0;i<mesh.vertexCount;i++){
        const BobItemPoint *v=rabbit_foot_vertices+i;
        if(v->mat)continue;
        float fibre=sinf(v->p[0]*12.0f+v->p[2]*10.0f+v->p[1]*3.6f);
        float gain=0.84f+0.10f*v->n[1]+0.06f*fibre;
        for(int c=0;c<3;c++)surfaces[i].baseColor[c]*=gain;
        surfaces[i].roughness=mesh.vertices[i].roughness=0.93f+0.05f*fibre;
    }
    return &asset;
}

/* PC34 G573 and F0033 icon 138. The cyan sparks are separate solids.
 * Use flat normals for the broken surface and a brown rim along
 * the base. Both red and yellow facets catch the torchlight. */
const DM1ModernItemImport *dm1_modern_corbamite_import(void)
{
    static const DM1ModernCreatureMaterial finishes[]={
        {{0.93f,0.008f,0.002f},0.38f,0.02f,{0.25f,0,0}},
        {{0.005f,0.69f,0.69f},0.18f,0,{0,0.55f,0.55f}},
        {{0.98f,0.86f,0.002f},0.24f,0.02f,{0.48f,0.35f,0}},
        {{0.29f,0.067f,0.002f},0.61f,0,{0.04f,0.007f,0}}
    };
    static DM1ModernCreatureMesh mesh;
    static DM1ModernCreatureSurface surfaces[COUNT(corbamite_vertices)];
    static DM1ModernItemImport asset;
    if(asset.rest)return &asset;
    if(!build_item(corbamite_vertices,COUNT(corbamite_vertices),
        corbamite_indices,COUNT(corbamite_indices),finishes,COUNT(finishes),
        0,0,15.25f,&mesh,surfaces,&asset))return NULL;
    for(unsigned i=0;i<mesh.indexCount;i+=3){
        const uint16_t *tri=mesh.indices+i;
        const BobItemPoint *a=corbamite_vertices+tri[0];
        if(a->mat)continue;
        float y=(a->p[1]+corbamite_vertices[tri[1]].p[1]+corbamite_vertices[tri[2]].p[1])/3;
        /* A face keeps one color across all three corners. Vary the
         * inclusions along the loft without changing the gameplay RNG. */
        uint32_t h=(i/3u+1u)*2654435761u;
        unsigned band=((h^(h>>16))*2246822519u)>>28;
        unsigned mat=y<2.6f || a->n[1]<-0.64f ? 3u : band<6u ? 2u : 0u;
        for(int j=0;j<3;j++){
            DM1ModernCreatureSurface *s=surfaces+tri[j];
            mesh.vertices[tri[j]].material=(uint8_t)mat;
            mesh.vertices[tri[j]].roughness=s->roughness=finishes[mat].roughness;
            s->metallic=finishes[mat].metallic;
            memcpy(s->baseColor,finishes[mat].baseColor,sizeof(s->baseColor));
            if(!mat && band<9u)s->baseColor[1]=0.27f;
        }
    }
    return &asset;
}

const DM1ModernItemImport *dm1_modern_magnifier_import(void)
{
    /* G577 shows a solid blue lens with a bright reflection. */
    static const DM1ModernCreatureMaterial finishes[2]={
        {{0.60f,0.60f,0.60f},0.26f,0.82f,{0}},
        {{0.004f,0.02f,0.89f},0.14f,0.08f,{0}}
    };
    static DM1ModernCreatureMesh mesh;
    static DM1ModernCreatureSurface surfaces[COUNT(magnifier_vertices)];
    static DM1ModernItemImport asset;
    if(asset.rest)return &asset;
    if(!build_item(magnifier_vertices,COUNT(magnifier_vertices),
        magnifier_indices,COUNT(magnifier_indices),finishes,COUNT(finishes),
        5.034560f,-8.329729f,5.379200f,&mesh,surfaces,&asset))return NULL;
    /* The three cyan pixels on the native lens slope up to the right.
     * Tint the surface itself so the streak mirrors with the handle. */
    for(unsigned i=0;i<mesh.vertexCount;i++){
        const BobItemPoint *v=magnifier_vertices+i;
        if(!v->mat||v->n[1]<=0.0f)continue;
        float offset=v->p[0]+0.66f*v->p[2]-0.20f;
        float weight=fmaxf(0.0f,1.0f-fabsf(offset)/1.68f);
        weight*=fminf(1.0f,(3.90f-fabsf(v->p[2]))*0.68f);
        surfaces[i].baseColor[1]+=0.78f*weight;
        surfaces[i].baseColor[2]+=0.09f*weight;
    }
    return &asset;
}

const DM1ModernItemImport *dm1_modern_leg_plate_import(void)
{
    static const DM1ModernCreatureMaterial finishes[2]={
        {{0.43f,0.44f,0.47f},0.33f,0.82f,{0}},
        {{0.051f,0.014f,0.003f},0.78f,0.0f,{0}}
    };
    static DM1ModernCreatureMesh mesh;
    static DM1ModernCreatureSurface surfaces[COUNT(leg_plate_vertices)];
    static DM1ModernItemImport asset;
    if(asset.rest)return &asset;
    if(!build_item(leg_plate_vertices,COUNT(leg_plate_vertices),
        leg_plate_indices,COUNT(leg_plate_indices),finishes,COUNT(finishes),
        -0.517125f,-1.131508f,26.512917f,&mesh,surfaces,&asset))return NULL;
    /* G521 has pale highlights across the raised lames and dark iron
     * under the crossing. Give exposed steel a smoother finish, and
     * keep the loose brown loop distinct from the recessed lining. */
    for(unsigned i=0;i<mesh.vertexCount;i++){
        const BobItemPoint *v=leg_plate_vertices+i;
        float x=v->p[0],z=v->p[2],height=v->p[1];
        float polish=fmaxf(v->n[1],0.0f);
        float grain=sinf(1.63f*x+1.79f*z+height);
        float gain,rough;
        if(v->mat){
            gain=(x<-14.0f && z>15.0f ? 2.5f : 0.43f)+0.11f*grain;
            rough=0.78f+0.06f*grain;
        }else{
            float gap=x*0.682f+z*0.731f;
            float shade=height<11.0f ? 1.0f-0.65f*expf(-gap*gap/80.0f) : 1.0f;
            gain=shade*(0.41f+1.10f*polish+0.12f*grain);
            rough=0.58f-0.22f*polish+0.055f*grain;
        }
        surfaces[i].roughness=mesh.vertices[i].roughness=rough;
        for(int c=0;c<3;c++)surfaces[i].baseColor[c]*=gain;
    }
    return &asset;
}

/* ReDMCSB DUNGEON.C G0237:160. The folded G523 Silk Shirt has
 * white cloth and a cyan binding. Its upright icon 70 stays indexed. */
const DM1ModernItemImport *dm1_modern_silk_shirt_import(void)
{
    static const DM1ModernCreatureMaterial finishes[]={
        {{0.886f,0.941f,0.990f},0.41f,0.0f,{0}},
        {{0.002f,0.708f,0.708f},0.50f,0.0f,{0}}
    };
    static DM1ModernCreatureMesh mesh;
    static DM1ModernCreatureSurface surfaces[COUNT(silk_shirt_vertices)];
    static DM1ModernItemImport asset;
    if(asset.rest)return &asset;
    if(!build_item(silk_shirt_vertices,COUNT(silk_shirt_vertices),
        silk_shirt_indices,COUNT(silk_shirt_indices),finishes,COUNT(finishes),
        0.181224f,-1.400000f,6.484832f,&mesh,surfaces,&asset))return NULL;
    for(unsigned i=0;i<mesh.vertexCount;i++){
        DM1ModernCreatureVertex *v=mesh.vertices+i;
        surfaces[i].u=v->u=0.5f+v->x/64.0f;
        surfaces[i].v=v->v=0.5f+v->z/26.2f;
    }
    return &asset;
}

static void bias_weave(DM1ModernCreatureMesh *mesh,DM1ModernCreatureSurface *surfaces)
{
    for(unsigned i=0;i<mesh->vertexCount;i++){
        DM1ModernCreatureVertex *v=mesh->vertices+i;
        /* Bias the weave by 30 degrees. The 40 by 16 thread pattern
         * repeats at the same spacing along both fabric axes. */
        surfaces[i].u=v->u=0.5f+(0.8660254f*v->x+0.5f*v->z)/48.0f;
        surfaces[i].v=v->v=0.5f+(0.8660254f*v->z-0.5f*v->x)/19.2f;
    }
}

/* DUNGEON.C G0237:156,158,161,171-172. The two robe skirts, Tabard,
 * Ghi and Ghi Trousers share G523. All five icons remain indexed. */
const DM1ModernItemImport *dm1_modern_robe_skirt_import(void)
{
    static const DM1ModernCreatureMaterial finishes[]={
        {{0.812f,0.805f,0.784f},0.82f,0.0f,{0}},
        {{0.0f,0.708f,0.708f},0.65f,0.0f,{0}}
    };
    static DM1ModernCreatureMesh mesh;
    static DM1ModernCreatureSurface surfaces[COUNT(robe_skirt_vertices)];
    static DM1ModernItemImport asset;
    if(asset.rest)return &asset;
    if(!build_item(robe_skirt_vertices,COUNT(robe_skirt_vertices),
        robe_skirt_indices,COUNT(robe_skirt_indices),finishes,COUNT(finishes),
        -0.041121f,-0.834750f,7.817821f,&mesh,surfaces,&asset))return NULL;
    bias_weave(&mesh,surfaces);
    return &asset;
}

/* DUNVIEW.C G0209:1493 and F0115:4922-4933 select G568 for
 * the Kirtle, Gunna, Blue Pants and Tunic on the PC34 floor. */
const DM1ModernItemImport *dm1_modern_blue_garment_import(void)
{
    static const DM1ModernCreatureMaterial finishes[]={
        {{0.004f,0.046f,1.0f},0.76f,0.0f,{0}},
        {{0.0f,0.708f,0.708f},0.61f,0.0f,{0}},
        {{0.159f,0.154f,0.138f},0.47f,0.26f,{0}}
    };
    static DM1ModernCreatureMesh mesh;
    static DM1ModernCreatureSurface surfaces[COUNT(blue_garment_vertices)];
    static DM1ModernItemImport asset;
    if(asset.rest)return &asset;
    if(!build_item(blue_garment_vertices,COUNT(blue_garment_vertices),
        blue_garment_indices,COUNT(blue_garment_indices),finishes,COUNT(finishes),
        -0.076999f,-1.594250f,7.958515f,&mesh,surfaces,&asset))return NULL;
    bias_weave(&mesh,surfaces);
    return &asset;
}

/* ReDMCSB DUNGEON.C G0237:151-152,167. The Cloak of Night,
 * Barbarian Hide and Leather Pants share the folded G522 floor pose.
 * Keep the shared CSB jerkin for the torso-only subtype 16. */
const DM1ModernItemImport *dm1_modern_leather_pants_import(void)
{
    static const DM1ModernCreatureMaterial finishes[]={
        {{0.289f,0.079f,0.008f},0.75f,0.0f,{0}},
        {{0.054f,0.018f,0.008f},0.82f,0.0f,{0}},
        {{0.171f,0.15f,0.127f},0.56f,0.0f,{0}}
    };
    static DM1ModernCreatureMesh mesh;
    static DM1ModernCreatureSurface surfaces[COUNT(leather_pants_vertices)];
    static DM1ModernItemImport asset;
    return build_item(leather_pants_vertices,COUNT(leather_pants_vertices),
        leather_pants_indices,COUNT(leather_pants_indices),finishes,COUNT(finishes),
        0.125000f,-2.411641f,7.586392f,&mesh,surfaces,&asset);
}

/* DUNGEON.C G0237:154,168. Icons 114 and 113 have the same boot
 * silhouette in dark leather and brown suede. Keep both appearances
 * on the existing G507 and G528 floor bindings. */
const DM1ModernItemImport *dm1_modern_tall_boots_import(unsigned subtype)
{
    static const DM1ModernCreatureMaterial finishes[2][3]={
        {{{0.052f,0.049f,0.047f},0.52f,0.0f,{0}},
         {{0.016f,0.013f,0.009f},0.82f,0.0f,{0}},
         {{0.13f,0.12f,0.11f},0.48f,0.0f,{0}}},
        {{{0.26f,0.067f,0.012f},0.86f,0.0f,{0}},
         {{0.033f,0.022f,0.016f},0.89f,0.0f,{0}},
         {{0.37f,0.12f,0.021f},0.74f,0.0f,{0}}}
    };
    static DM1ModernCreatureMesh mesh;
    static DM1ModernCreatureSurface samples[2][COUNT(tall_boots_vertices)];
    static DM1ModernItemImport assets[2];
    unsigned suede=subtype==18u;
    if(!suede&&subtype!=4u)return NULL;
    if(assets[suede].rest)return assets+suede;
    if(!build_item(tall_boots_vertices,COUNT(tall_boots_vertices),
        tall_boots_indices,COUNT(tall_boots_indices),finishes[0],3,
        0.0f,-0.004990f,15.72f,&mesh,samples[0],assets))return NULL;
    for(unsigned i=0;i<mesh.vertexCount;i++){
        const BobItemPoint *v=tall_boots_vertices+i;
        float x=v->p[0],y=v->p[1],z=v->p[2];
        float gain=1.0f,rough=0.0f;
        if(!v->mat){
            /* Inner wall normals face the centre of each shaft. Darken
             * the lining towards the ankle and catch light on the rim. */
            float outward=(x-copysignf(4.95f,x))*v->n[0]+(z+2.1f)*v->n[2];
            if(y>6.8f&&(outward<0||y<7.3f)){
                gain=0.07f+0.56f*fmaxf(0.0f,(y-12.0f)/3.7f);
                rough+=0.08f;
            }else{
                float exposed=fmaxf(v->n[1],0.0f);
                gain=0.79f+0.62f*exposed;
                rough-=0.09f*exposed;
            }
        }
        samples[1][i]=samples[0][i];
        for(unsigned j=0;j<2;j++){
            const DM1ModernCreatureMaterial *m=&finishes[j][v->mat];
            DM1ModernCreatureSurface *s=samples[j]+i;
            for(int k=0;k<3;k++)s->baseColor[k]=m->baseColor[k]*gain;
            s->roughness=m->roughness+rough;
        }
    }
    assets[1]=(DM1ModernItemImport){&mesh,finishes[1],samples[1],
        mesh.indices,3,mesh.vertexCount};
    return assets+suede;
}

/* DUNGEON.C G0237:153. Icon 112 has the heels together, short
 * dark straps and no loose trailing ties. Keep the 55 degree tilt. */
const DM1ModernItemImport *dm1_modern_display_sandals_import(void)
{
    static const DM1ModernCreatureMaterial finishes[]={
        {{0.045f,0.013f,0.006f},0.86f,0.0f,{0}},
        {{0.168f,0.039f,0.008f},0.79f,0.0f,{0}},
        {{0.325f,0.088f,0.012f},0.67f,0.0f,{0}}
    };
    static DM1ModernCreatureMesh mesh;
    static DM1ModernCreatureSurface surfaces[COUNT(display_sandals_vertices)];
    static DM1ModernItemImport asset;
    if(asset.rest)return &asset;
    if(!build_item(display_sandals_vertices,COUNT(display_sandals_vertices),
        display_sandals_indices,COUNT(display_sandals_indices),finishes,COUNT(finishes),
        0.0f,-0.044081f,5.783516f,&mesh,surfaces,&asset))return NULL;
    for(unsigned i=0;i<mesh.vertexCount;i++){
        const BobItemPoint *v=display_sandals_vertices+i;
        /* The outer strap edges catch more light than the inner hide. */
        float wear=fmaxf(v->n[1],0.0f);
        float gain=0.66f+0.46f*wear;
        for(int k=0;k<3;k++)surfaces[i].baseColor[k]*=gain;
        surfaces[i].roughness+=0.08f*(1.0f-wear);
    }
    return &asset;
}

/* DUNGEON.C G0237:153. PC34 G554 shows the pair splayed,
 * with one heel set back and loose ties between them. */
const DM1ModernItemImport *dm1_modern_floor_sandals_import(void)
{
    static const DM1ModernCreatureMaterial finishes[]={
        {{0.107f,0.025f,0.007f},0.82f,0.0f,{0}},
        {{0.356f,0.074f,0.008f},0.76f,0.0f,{0}},
        {{0.479f,0.15f,0.028f},0.68f,0.0f,{0}}
    };
    static DM1ModernCreatureMesh mesh;
    static DM1ModernCreatureSurface surfaces[COUNT(floor_sandals_vertices)];
    static DM1ModernItemImport asset;
    return build_item(floor_sandals_vertices,COUNT(floor_sandals_vertices),
        floor_sandals_indices,COUNT(floor_sandals_indices),finishes,COUNT(finishes),
        -0.346614f,0.495464f,5.94f,&mesh,surfaces,&asset);
}

const DM1ModernItemImport *dm1_modern_elven_garment_import(void)
{
    /* G506 uses green indices 6/7, dark binding, yellow thread and red studs. */
    static const DM1ModernCreatureMaterial finishes[]={
        {{0.002f,0.36f,0.002f},0.88f,0.0f,{0}},
        {{0.066f,0.066f,0.066f},0.89f,0.0f,{0}},
        {{1.0f,0.94f,0.002f},0.68f,0.0f,{0}},
        {{0.91f,0.004f,0.002f},0.40f,0.15f,{0}}
    };
    static DM1ModernCreatureMesh mesh;
    static DM1ModernCreatureSurface surfaces[COUNT(elven_garment_vertices)];
    static DM1ModernItemImport asset;
    if(asset.rest)return &asset;
    if(!build_item(elven_garment_vertices,COUNT(elven_garment_vertices),
        elven_garment_indices,COUNT(elven_garment_indices),finishes,COUNT(finishes),
        -0.365000f,-0.045968f,8.093309f,&mesh,surfaces,&asset))return NULL;
    bias_weave(&mesh,surfaces);
    for(unsigned i=0;i<mesh.vertexCount;i++){
        DM1ModernCreatureVertex *v=mesh.vertices+i;
        DM1ModernCreatureSurface *s=surfaces+i;
        if(!v->material){
            /* The two PC34 greens follow the gathers. Keep the low
             * return in shade and catch light on raised threads. */
            float ridge=0.5f+0.5f*sinf(0.58f*v->x+0.31f*v->z+v->y);
            float thread=0.5f+0.5f*cosf(1.47f*v->x-2.2f*v->y+1.57f*v->z);
            s->baseColor[1]=0.19f+0.145f*v->y+0.28f*ridge+0.13f*thread;
            s->roughness=v->roughness=0.97f-0.12f*ridge-0.10f*thread;
        }else if(v->material==1 && (v->x<-7.0f || (v->x<-3.0f && v->z<-6.0f))){
            /* G506 index 3 on the turned left edge is brown. */
            s->baseColor[0]=0.16f;s->baseColor[1]=0.02f;s->baseColor[2]=0;
        }
    }
    return &asset;
}

/* G518 has a bright diagonal fold between a darker gathered waist
 * and a shaded cuff. Vary the finish in rest space to keep lighting
 * consistent at the box-projected UV seams and through reflection. */
static void finish_leg_mail(DM1ModernCreatureSurface *s,
                            const DM1ModernCreatureVertex *v)
{
    float ridge=(v->x+0.38f*v->z+6.0f)/11.0f;
    float sheen=expf(-ridge*ridge);
    float exposed=fminf(1.0f,v->y*0.52f+0.18f);
    float gain=(0.44f+0.81f*sheen)*exposed;
    if(v->material)gain=v->z>10.0f?0.31f:0.87f;
    for(int k=0;k<3;k++)s->baseColor[k]*=gain;
    s->roughness+=0.18f*(1.0f-sheen)+0.08f*(1.0f-exposed);
}

/* G0237:187, icon 115. Preserve the checked silver highlights even
 * when the per-pixel ring relief fades beyond the near floor cell. */
static void finish_hosen(DM1ModernCreatureSurface *s,
                         const DM1ModernCreatureVertex *v)
{
    float rise=fminf(1.0f,0.22f+0.65f*v->y);
    float gain=0.72f;
    if(!v->material){
        float checks=cosf(1.5f*v->x)*cosf(1.6f*v->z);
        float ridge=(v->x+0.32f*v->z+3.0f)/10.0f;
        gain=0.84f+0.52f*expf(-ridge*ridge)+0.34f*checks;
        s->roughness+=0.12f*(1.0f-rise)-0.07f*checks;
    }
    for(int k=0;k<3;k++)s->baseColor[k]*=gain*rise;
}

const DM1ModernItemImport *dm1_modern_floor_mail_import(unsigned subtype)
{
    /* Flamebain uses the G518 torso silhouette and keeps its own icon. */
    if(subtype==54u)return dm1_modern_item_import_checked(THING_TYPE_ARMOUR,32);
    if(subtype!=33u&&subtype!=35u&&subtype!=37u)return NULL;
    static const DM1ModernCreatureMaterial finishes[2][2]={
        {{{0.34f,0.38f,0.43f},0.55f,0.82f,{0}},
         {{0.13f,0.15f,0.18f},0.57f,0.78f,{0}}},
        {{{0.63f,0.68f,0.74f},0.34f,0.90f,{0}},
         {{0.26f,0.29f,0.32f},0.47f,0.84f,{0}}}
    };
    static DM1ModernCreatureMesh leggings,hosen;
    static DM1ModernCreatureSurface legSurfaces[2][COUNT(leg_mail_vertices)];
    static DM1ModernCreatureSurface footSurfaces[COUNT(hosen_vertices)];
    static DM1ModernItemImport assets[3];
    int foot=subtype==37u;
    unsigned variant=foot?2u:subtype==35u;
    if(assets[variant].rest)return &assets[variant];
    DM1ModernCreatureMesh *mesh=foot?&hosen:&leggings;
    DM1ModernCreatureSurface *surfaces=foot?footSurfaces:legSurfaces[0];
    DM1ModernItemImport *base=&assets[foot?2:0];
    if(!base->rest){
        if(foot){
            if(!build_item(hosen_vertices,COUNT(hosen_vertices),hosen_indices,
                COUNT(hosen_indices),finishes[0],2,1.177016f,0.256144f,6.816992f,
                mesh,surfaces,base))return NULL;
        }else if(!build_item(leg_mail_vertices,COUNT(leg_mail_vertices),leg_mail_indices,
            COUNT(leg_mail_indices),finishes[0],2,-0.150000f,-0.647000f,9.662140f,
            mesh,surfaces,base))return NULL;
        for(unsigned i=0;i<mesh->vertexCount;i++){
            DM1ModernCreatureVertex *v=mesh->vertices+i;
            /* Like the Aketon, choose the broadest projection per face
             * so the rings stay round on the sides of each fold. */
            unsigned axis=foot?hosen_axis[i]:leg_mail_axis[i];
            float height=(v->y/1.8f-0.5f)*21.0f*dm1_modern_lower_mail_height(subtype);
            surfaces[i].u=v->u=0.5f+(axis==0?v->z:v->x)/60.0f;
            surfaces[i].v=v->v=0.5f+(axis==1?v->z:height)/24.0f;
            if(foot)finish_hosen(surfaces+i,v);
            else finish_leg_mail(surfaces+i,v);
        }
    }
    if(variant!=1u)return base;
    /* Share the Leg Mail geometry. Match the Mithral Aketon finish. */
    for(unsigned i=0;i<mesh->vertexCount;i++){
        const DM1ModernCreatureMaterial *m=&finishes[1][mesh->vertices[i].material];
        DM1ModernCreatureSurface *s=&legSurfaces[1][i];
        *s=surfaces[i];
        s->roughness=m->roughness;s->metallic=m->metallic;
        memcpy(s->baseColor,m->baseColor,sizeof(s->baseColor));
        finish_leg_mail(s,mesh->vertices+i);
    }
    DM1ModernItemImport mithral=*base;
    mithral.surfaces=legSurfaces[1];
    mithral.materials=finishes[1];
    if(!dm1_modern_item_import_valid(&mithral))return NULL;
    assets[1]=mithral;
    return &assets[1];
}

/* G046 icons 129..131. A bright crown sits over a split pavilion.
 * The detached glints remain part of the native icon. */
const DM1ModernItemImport *dm1_modern_gem_icon(unsigned subtype)
{
    static const DM1ModernCreatureMaterial base={{1,1,1},0.16f,0,{0}};
    static const float pigment[3][3][3]={
        {{0,0.84f,0.91f},{0,0,1},{0,0.84f,0.91f}},
        {{1,0.38f,0},{1,0,0},{1,1,0}},
        {{0,0.91f,0},{0,0.27f,0},{0,0.91f,0}}
    };
    static DM1ModernCreatureMesh mesh;
    static DM1ModernItemImport assets[3];
    static DM1ModernCreatureSurface surfaces[3][COUNT(gem_icon_vertices)];
    if(subtype<26||subtype>28)return NULL;
    unsigned k=subtype-26;
    if(assets[k].rest)return assets+k;
    if(!assets[0].rest&&!build_item(gem_icon_vertices,COUNT(gem_icon_vertices),
        gem_icon_indices,COUNT(gem_icon_indices),&base,1,0,0,DM1_MODERN_GEM_ICON_RISE,
        &mesh,surfaces[0],assets))return NULL;
    for(unsigned j=0;j<3;j++){
        assets[j]=assets[0];
        assets[j].surfaces=surfaces[j];
        for(unsigned i=0;i<mesh.vertexCount;i++){
            const float *n=gem_icon_vertices[i].n;
            float up=0.5735764f*n[1]-0.8191520f*n[2];
            int band=up< -0.2f?(n[0]>0?1:0):2;
            int glint=up> -0.2f&&(n[0]< -0.15f||n[0]>0.54f||
                (up<0.2f&&n[0]<0));
            DM1ModernCreatureSurface *s=surfaces[j]+i;
            if(j)*s=surfaces[0][i];
            s->roughness=glint?0.12f:0.19f;
            for(int c=0;c<3;c++)s->baseColor[c]=glint?1.0f:pigment[j][band][c];
        }
    }
    return assets+k;
}

/* G563 shows blue enamel where icon 134 shows the reflective face.
 * Both retain the cyan inlay down the diagonal grip. */
const DM1ModernItemImport *dm1_modern_dawn_mirror_import(int icon)
{
    static const DM1ModernCreatureMaterial finishes[2][3]={
        {
            {{0.004f,0.038f,0.92f},0.28f,0.31f,{0}},
            {{0.009f,0.021f,0.82f},0.24f,0.24f,{0}},
            {{0,0.79f,0.79f},0.19f,0.16f,{0}}
        },{
            {{0.004f,0.038f,0.92f},0.28f,0.31f,{0}},
            {{0.91f,0.94f,1},0.12f,0.33f,{0}},
            {{0,0.79f,0.79f},0.19f,0.16f,{0}}
        }
    };
    static DM1ModernCreatureMesh mesh[2];
    static DM1ModernItemImport asset[2];
    static DM1ModernCreatureSurface floorSurface[COUNT(dawn_mirror_vertices)];
    static DM1ModernCreatureSurface iconSurface[COUNT(dawn_icon_vertices)];
    if(icon){
        if(asset[1].rest)return &asset[1];
        if(!build_item(dawn_icon_vertices,COUNT(dawn_icon_vertices),
            dawn_icon_indices,COUNT(dawn_icon_indices),finishes[1],3,
            0,0,4.59f,&mesh[1],iconSurface,&asset[1]))return NULL;
        /* Icon 134 has a diagonal grey band (13) across white (15).
         * Tint the curved pane only. Z increases towards the grip. */
        for(unsigned i=0;i<COUNT(dawn_icon_vertices);i++){
            const BobItemPoint *v=dawn_icon_vertices+i;
            if(v->mat!=1)continue;
            float d=v->p[0]+0.55f*v->p[2]+3.7f;
            float shade=1.17f-0.65f*expf(-0.74f*d*d);
            for(int c=0;c<3;c++)iconSurface[i].baseColor[c]*=shade;
        }
        return &asset[1];
    }
    return build_item(dawn_mirror_vertices,COUNT(dawn_mirror_vertices),
        dawn_mirror_indices,COUNT(dawn_mirror_indices),finishes[0],3,
        0,0,14.0f,&mesh[0],floorSurface,&asset[0]);
}

/* G557 and G045 icon 122 both use green 7 and 6 on a white chain.
 * The held pose opens the two loops and hangs the gem vertically. */
const DM1ModernItemImport *dm1_modern_moonstone_import(int icon)
{
    static const DM1ModernCreatureMaterial finishes[]={
        {{0.93f,0.93f,0.95f},0.24f,0.42f,{0}},
        {{0.76f,0.77f,0.81f},0.21f,0.52f,{0}},
        {{0.005f,0.63f,0.004f},0.16f,0.09f,{0}}
    };
    /* The tiny G557 chain has no black outline. Preserve a diffuse
     * white reflection and the green stone in the self-shadowed bends. */
    static const DM1ModernCreatureMaterial folded[]={
        {{0.93f,0.93f,0.95f},0.24f,0.42f,{0.40f,0.40f,0.41f}},
        {{0.76f,0.77f,0.81f},0.21f,0.52f,{0.31f,0.32f,0.34f}},
        {{0.005f,0.63f,0.004f},0.16f,0.09f,{0,0.28f,0}}
    };
    static DM1ModernCreatureMesh mesh[2];
    static DM1ModernItemImport asset[2];
    static DM1ModernCreatureSurface floorSurface[COUNT(moonstone_vertices)];
    static DM1ModernCreatureSurface iconSurface[COUNT(moonstone_icon_vertices)];
    if(icon)return build_item(moonstone_icon_vertices,COUNT(moonstone_icon_vertices),
        moonstone_icon_indices,COUNT(moonstone_icon_indices),finishes,COUNT(finishes),
        0,0,2.58f,&mesh[1],iconSurface,&asset[1]);
    return build_item(moonstone_vertices,COUNT(moonstone_vertices),
        moonstone_indices,COUNT(moonstone_indices),folded,COUNT(folded),
        0,0,8.2f,&mesh[0],floorSurface,&asset[0]);
}

/* G558 has a black cord and a single red stone for both necklaces.
 * F0033 selects different mount shapes and cord colors in G045. */
const DM1ModernItemImport *dm1_modern_pendant_import(unsigned icon)
{
    static const DM1ModernCreatureMaterial floorFinish[]={
        {{0.006f,0.004f,0.003f},0.81f,0,{0}},
        {{0.009f,0.009f,0.011f},0.35f,0.42f,{0}},
        {{0.97f,0.003f,0.001f},0.16f,0.05f,{0.32f,0,0}}
    };
    static const DM1ModernCreatureMaterial hellionFinish[]={
        {{0.005f,0.004f,0.003f},0.77f,0,{0}},
        {{0.52f,0.53f,0.55f},0.26f,0.49f,{0}},
        {{0.97f,0.003f,0.001f},0.16f,0.05f,{0}}
    };
    static const DM1ModernCreatureMaterial feralFinish[]={
        {{0.34f,0.34f,0.35f},0.45f,0.31f,{0}},
        {{0.009f,0.009f,0.011f},0.35f,0.42f,{0}},
        {{0.97f,0.003f,0.001f},0.16f,0.05f,{0.09f,0,0}}
    };
    static DM1ModernCreatureMesh mesh[3];
    static DM1ModernItemImport asset[3];
    static DM1ModernCreatureSurface floorSurface[COUNT(pendant_vertices)];
    static DM1ModernCreatureSurface hellionSurface[COUNT(hellion_vertices)];
    static DM1ModernCreatureSurface feralSurface[COUNT(feral_vertices)];
    if(icon==123)return build_item(hellion_vertices,COUNT(hellion_vertices),
        hellion_indices,COUNT(hellion_indices),hellionFinish,COUNT(hellionFinish),
        0,1.24f,2.07f,&mesh[1],hellionSurface,&asset[1]);
    if(icon==124)return build_item(feral_vertices,COUNT(feral_vertices),
        feral_indices,COUNT(feral_indices),feralFinish,COUNT(feralFinish),
        0,0,1.99f,&mesh[2],feralSurface,&asset[2]);
    if(icon)return NULL;
    /* Place the back of the cord on the source plane. Centering
     * its thickness there clips both low loops against the floor. */
    return build_item(pendant_vertices,COUNT(pendant_vertices),
        pendant_indices,COUNT(pendant_indices),floorFinish,COUNT(floorFinish),
        0,1.05f,7.36f,&mesh[0],floorSurface,&asset[0]);
}

#include "dm1_modern_bob_finds.inc"
