#include "dm1_modern_gl.h"
#include "dm1_modern_hdri.h"
#include <SDL3/SDL.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint64_t hash_file(const char *path){
 FILE *f=fopen(path,"rb");uint64_t h=UINT64_C(14695981039346656037);int c;
 if(!f)return 0;
 while((c=fgetc(f))!=EOF){h^=(unsigned char)c;h*=UINT64_C(1099511628211);}
 fclose(f);return h;
}
static int allocate(Dm1ModernFrame *f,int w,int h){
 size_t n=(size_t)w*h;f->width=w;f->height=h;
 f->hdrRgb=calloc(n*3,sizeof(float));f->depth=calloc(n,sizeof(float));
 f->normalXyz=calloc(n*3,sizeof(float));f->velocityXy=calloc(n*2,sizeof(float));
 f->materialId=calloc(n,sizeof(uint16_t));
 return f->hdrRgb&&f->depth&&f->normalXyz&&f->velocityXy&&f->materialId;
}
static void deallocate(Dm1ModernFrame *f){
 free(f->hdrRgb);free(f->depth);free(f->normalXyz);
 free(f->velocityXy);free(f->materialId);
}
int main(int argc,char **argv){
 enum {W=448,H=272,N=W*H,FRAMES=12};
 SDL_Window *window;SDL_GLContext context;Dm1ModernGl gl={0};
 Dm1ModernScene scene;Dm1ModernCamera camera={0};
 Dm1ModernFrame cpu={0},gpu={0};Dm1ModernHdri owner={0};
 Dm1ModernHdriAdmission admission={0};
 uint64_t start,uploadNs,renderNs=0,cpuNs=0;double sum=0,response=0;int samples=0,i;
 float *baseline;
 if(argc!=2)return 2;
 if(!SDL_Init(SDL_INIT_VIDEO)){
  SDL_Quit();SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"offscreen");
  if(!SDL_Init(SDL_INIT_VIDEO))return 77;
 }
 if(!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE))return 77;
 window=SDL_CreateWindow("Modern HDRI comparison",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
 if(!window)return 77;
 context=SDL_GL_CreateContext(window);if(!context)return 77;
 dm1_modern_scene_init(&scene);
 for(i=3;i<8;i++)if(!dm1_modern_scene_set_cell(&scene,8,i,1,0))return 3;
 scene.materials[0].metallic=1.0f;scene.materials[0].roughness=0.2f;
 camera.x=5.5f;camera.z=5.5f;camera.previousX=camera.x;
 camera.previousZ=camera.z;camera.fieldOfViewRadians=1.1f;
 admission.path=argv[1];admission.width=128;admission.height=64;
 admission.expectedFnv1a64=hash_file(argv[1]);admission.explicitOptIn=1;
 admission.provenance=DM1_MODERN_HDRI_PROVENANCE_AUTHORED_SYNTHETIC;
 if(!dm1_modern_hdri_load(&owner,&admission)||
    !dm1_modern_hdri_bind(&scene,&owner)||!allocate(&cpu,W,H)||!allocate(&gpu,W,H)||
    !dm1_modern_gl_create(&gl,W,H))return 4;
 baseline=(float *)malloc((size_t)N*3*sizeof(float));if(!baseline)return 9;
 /* Render with the fallback environment first, then admit the exact PFM. */
 scene.environment=(Dm1ModernEnvironment){0};
 if(!dm1_modern_gl_upload_materials(&gl,&scene)||
    !dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 10;
 memcpy(baseline,gpu.hdrRgb,(size_t)N*3*sizeof(float));
 if(!dm1_modern_hdri_bind(&scene,&owner))return 11;
 start=SDL_GetTicksNS();
 if(!dm1_modern_gl_upload_materials(&gl,&scene))return 5;
 uploadNs=SDL_GetTicksNS()-start;
 start=SDL_GetTicksNS();
 if(!dm1_modern_scene_render(&scene,&camera,&cpu))return 6;
 cpuNs=SDL_GetTicksNS()-start;
 for(i=0;i<FRAMES;i++){
  start=SDL_GetTicksNS();
  if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 7;
  renderNs+=SDL_GetTicksNS()-start;
 }
 for(i=0;i<N;i++)if(cpu.materialId[i]==gpu.materialId[i]&&cpu.depth[i]<30.0f){
  int c;for(c=0;c<3;c++){
   sum+=fabs((double)cpu.hdrRgb[i*3+c]-gpu.hdrRgb[i*3+c]);
   response+=fabs((double)gpu.hdrRgb[i*3+c]-baseline[i*3+c]);
  }
  samples+=3;
 }
 if(samples<N/2||response/samples<0.001)return 8;
 printf("HDRI CPU/GPU HDR MAE %.6f; GPU response %.6f (%d channels); CPU %.3f ms; GPU upload %.3f ms; frame+readback %.3f ms\n",
        sum/samples,response/samples,samples,cpuNs/1000000.0,
        uploadNs/1000000.0,renderNs/(FRAMES*1000000.0));
 free(baseline);deallocate(&cpu);deallocate(&gpu);dm1_modern_gl_destroy(&gl);
 dm1_modern_hdri_destroy(&owner);SDL_GL_DestroyContext(context);
 SDL_DestroyWindow(window);SDL_Quit();return 0;
}
