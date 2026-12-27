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
    static const unsigned counts[]={2592,2592,2736,2736,1488};
    for(unsigned k=0;k<sizeof(types)/sizeof(types[0]);k++){
        const DM1ModernItemImport *a=dm1_modern_item_import(THING_TYPE_ARMOUR,types[k]);
        CHECK(a && dm1_modern_item_import_valid(a));
        CHECK(a->rest->vertexCount==counts[k] && a->rest->indexCount==counts[k]);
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
    CHECK(!dm1_modern_item_import(THING_TYPE_ARMOUR,5));
    return 0;
}
