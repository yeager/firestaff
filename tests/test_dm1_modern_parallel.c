/* Parallel CPU shading must match the single-worker fallback exactly. */
#include "dm1_modern_scene.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Dm1ModernScene scene;
static uint8_t owner[224*136],luminance[224*136];

static int allocate_frame(Dm1ModernFrame *f)
{
    size_t n=(size_t)896*544;
    *f=(Dm1ModernFrame){896,544,NULL,NULL,NULL,NULL,NULL};
    f->hdrRgb=calloc(n*3,sizeof(float));
    f->depth=calloc(n,sizeof(float));
    f->normalXyz=calloc(n*3,sizeof(float));
    f->velocityXy=calloc(n*2,sizeof(float));
    f->materialId=calloc(n,sizeof(uint16_t));
    return f->hdrRgb && f->depth && f->normalXyz && f->velocityXy && f->materialId;
}

static void free_frame(Dm1ModernFrame *f)
{
    free(f->hdrRgb);free(f->depth);free(f->normalXyz);
    free(f->velocityXy);free(f->materialId);
}

int main(void)
{
    Dm1ModernFrame serial={0},parallel={0};
    Dm1ModernCamera camera={0};
    size_t n=(size_t)896*544;
    int ok=0;
    if(!allocate_frame(&serial)||!allocate_frame(&parallel))goto done;
    dm1_modern_scene_init(&scene);
    if(!dm1_modern_scene_set_cell(&scene,6,6,1,0))goto done;
    memset(owner,1,sizeof(owner));memset(luminance,128,sizeof(luminance));
    scene.sourceSurfaceOwner=owner;scene.sourceSurfaceOwnerStride=224;
    scene.sourceSurfaceLuminance=luminance;scene.sourceWallLuminance=1;
    scene.pointLightPosition[0]=5.5f;scene.pointLightPosition[1]=0.2f;
    scene.pointLightPosition[2]=6.5f;
    scene.pointLightIntensity=0.15f;scene.pointLightRadius=4.0f;
    camera.x=camera.previousX=5.5f;camera.z=camera.previousZ=6.5f;
    camera.fieldOfViewRadians=1.1f;
    if(SDL_setenv_unsafe("FIRESTAFF_DM1_CPU_WORKERS","1",1)<0 ||
       !dm1_modern_scene_render(&scene,&camera,&serial) ||
       SDL_setenv_unsafe("FIRESTAFF_DM1_CPU_WORKERS","8",1)<0 ||
       !dm1_modern_scene_render(&scene,&camera,&parallel))goto done;
    ok=!memcmp(serial.hdrRgb,parallel.hdrRgb,n*3*sizeof(float)) &&
       !memcmp(serial.depth,parallel.depth,n*sizeof(float)) &&
       !memcmp(serial.normalXyz,parallel.normalXyz,n*3*sizeof(float)) &&
       !memcmp(serial.velocityXy,parallel.velocityXy,n*2*sizeof(float)) &&
       !memcmp(serial.materialId,parallel.materialId,n*sizeof(uint16_t));
done:
    free_frame(&serial);free_frame(&parallel);
    if(!ok)fprintf(stderr,"Parallel DM1 shading differs from serial output\n");
    return ok?0:1;
}
