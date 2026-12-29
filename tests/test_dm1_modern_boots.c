/* Validate the shared Bob footwear meshes and DM1 material variants. */
#include "dm1_modern_item_mesh.h"
#include "dm1_modern_item_normals.h"
#include <math.h>
#include <stdio.h>

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "Footwear check failed at line %d: %s\n", __LINE__, #x); \
    return 1; \
} } while (0)

int main(void)
{
    {
        /* Coincident corners smooth across shallow angles and retain
         * material boundaries and sharp edges. */
        static DM1ModernCreatureMesh mesh;
        mesh.vertexCount=4;
        mesh.vertices[0].nx=1;
        mesh.vertices[1].nx=0.8f;mesh.vertices[1].ny=0.6f;
        mesh.vertices[2].nz=1;
        mesh.vertices[3].ny=1;mesh.vertices[3].material=1;
        dm1_modern_item_smooth_normals(&mesh,0.72f);
        CHECK(mesh.vertices[0].ny>0.2f && mesh.vertices[1].ny<0.6f);
        CHECK(mesh.vertices[2].nz==1 && mesh.vertices[3].ny==1);
    }
    static const unsigned types[]={4,18,15,56,3};
    static const unsigned counts[]={1692,1692,2736,2736,1324};
    static const unsigned indices[]={10032,10032,2736,2736,7752};
    /* A suede lookup first must also initialize the leather shading. */
    const DM1ModernItemImport *suede=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,18);
    const DM1ModernItemImport *dark=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,4);
    CHECK(suede&&dark&&dark->rest==suede->rest&&dark->surfaces!=suede->surfaces);
    CHECK(dm1_modern_floor_item_import_checked(THING_TYPE_ARMOUR,4)==dark);
    CHECK(dm1_modern_floor_item_import_checked(THING_TYPE_ARMOUR,18)==suede);
    unsigned lining=0,toeCaps=0;
    for(unsigned i=0;i<dark->surfaceCount;i++){
        const DM1ModernCreatureVertex *v=dark->rest->vertices+i;
        const DM1ModernCreatureSurface *s=dark->surfaces+i;
        const DM1ModernCreatureSurface *t=suede->surfaces+i;
        unsigned shoe=v->x>0?1u:2u;
        CHECK(s->metallic==0&&t->metallic==0&&t->roughness>s->roughness);
        if(v->material)continue;
        CHECK(s->baseColor[0]<0.08f&&t->baseColor[0]>s->baseColor[0]*4.0f);
        if(v->y>0.8f&&s->baseColor[0]<0.012f)lining|=shoe;
        if(v->y<0.45f&&fabsf(v->x)>12.5f)toeCaps|=shoe;
    }
    CHECK(lining==3&&toeCaps==3);
    for(unsigned k=0;k<sizeof(types)/sizeof(types[0]);k++){
        const DM1ModernItemImport *a=dm1_modern_item_import(THING_TYPE_ARMOUR,types[k]);
        CHECK(a && dm1_modern_item_import_valid(a));
        CHECK(a->rest->vertexCount==counts[k] && a->rest->indexCount==indices[k]);
        unsigned materials=0;
        for(unsigned i=0;i<a->rest->vertexCount;i++){
            const DM1ModernCreatureVertex *v=&a->rest->vertices[i];
            float length=v->nx*v->nx+v->ny*v->ny+v->nz*v->nz;
            CHECK(isfinite(length) && fabsf(length-1.0f)<0.001f);
            CHECK(v->material<3 && v->y>=-0.0001f && v->y<=1.8001f);
            materials|=1u<<v->material;
        }
        CHECK(materials==7);
        if(k==1||k==3) {
            const DM1ModernItemImport *base=dm1_modern_item_import(THING_TYPE_ARMOUR,types[k-1]);
            CHECK(a->rest==base->rest && a->materials!=base->materials);
        }
    }
    /* The two G554 soles flare in opposite directions from the heels.
     * Their X/Z covariances must have opposite signs. The inventory
     * pose brings the heels closer without the loose ties. */
    const DM1ModernItemImport *pair=dm1_modern_floor_item_import_checked(THING_TYPE_ARMOUR,3);
    CHECK(dm1_modern_item_import_valid(pair)&&pair->materialCount==3);
    const DM1ModernItemImport *icon=dm1_modern_item_import(THING_TYPE_ARMOUR,3);
    CHECK(pair->rest!=icon->rest);
    double heel=0,toe=0;
    unsigned heels=0,toes=0;
    for(unsigned i=0;i<icon->rest->vertexCount;i++){
        const DM1ModernCreatureVertex *v=icon->rest->vertices+i;
        CHECK(icon->surfaces[i].metallic==0);
        if(v->material)continue;
        if(v->z< -6.0f){heel+=fabsf(v->x);++heels;}
        if(v->z>6.0f){toe+=fabsf(v->x);++toes;}
    }
    CHECK(heels&&toes&&toe/toes>heel/heels+4.0);
    double x[2]={0},z[2]={0},xz[2]={0};
    unsigned samples[2]={0},grounded[2]={0};
    for(unsigned i=0;i<pair->rest->vertexCount;i++){
        const DM1ModernCreatureVertex *v=pair->rest->vertices+i;
        CHECK(v->y>=0&&v->y<=1.8001f);
        if(v->material)continue;
        int shoe=v->x>0;
        x[shoe]+=v->x;z[shoe]+=v->z;xz[shoe]+=v->x*v->z;
        ++samples[shoe];
        grounded[shoe]+=v->y==0;
    }
    CHECK(grounded[0]&&grounded[1]);
    CHECK(xz[0]*samples[0]<x[0]*z[0]&&xz[1]*samples[1]>x[1]*z[1]);
    CHECK(!dm1_modern_item_import(THING_TYPE_ARMOUR,6));
    return 0;
}
