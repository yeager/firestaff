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
 if(argc!=2&&argc!=3)return 2;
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
 camera.x=5.5f;camera.z=5.5f;camera.previousX=camera.x-0.04f;
 camera.previousZ=camera.z;camera.fieldOfViewRadians=1.1f;
 admission.path=argv[1];admission.width=128;admission.height=64;
 admission.expectedFnv1a64=hash_file(argv[1]);admission.explicitOptIn=1;
 admission.provenance=DM1_MODERN_HDRI_PROVENANCE_AUTHORED_SYNTHETIC;
 if(!dm1_modern_hdri_load(&owner,&admission)||
    !dm1_modern_hdri_bind(&scene,&owner)||!allocate(&cpu,W,H)||!allocate(&gpu,W,H)||
    !dm1_modern_gl_create(&gl,W,H))return 4;
 baseline=(float *)malloc((size_t)N*3*sizeof(float));if(!baseline)return 9;
 if(argc==3){
  typedef const unsigned char *(*GlGetStringProc)(unsigned int);
  GlGetStringProc getString=(GlGetStringProc)SDL_GL_GetProcAddress("glGetString");
  static uint8_t flatNormal[64*64*4];
  Dm1ModernTexture normalMap=scene.materials[1].normal;
  Dm1ModernSpecularEnvironment specular={0};
  Dm1ModernFrame legacy={0};
  int caseIndex=atoi(argv[2]),metal=(caseIndex>>2)&1;
  int roughStep=(caseIndex>>1)&1,normalStep=caseIndex&1;
  int badInput=0,badGpu=0,badWall=0,badDepth=0,badNormal=0,badVelocity=0;
  int pixel,channel,samples=0;
  double legacyError=0.0,filteredError=0.0;
  if(caseIndex<0||caseIndex>7||!allocate(&legacy,W,H))return 60;
  for(pixel=0;pixel<64*64;pixel++){
   flatNormal[pixel*4]=128;flatNormal[pixel*4+1]=128;
   flatNormal[pixel*4+2]=255;flatNormal[pixel*4+3]=255;
  }
  scene.materials[1].metallic=(float)metal;
  scene.materials[1].roughness=roughStep?0.9f:0.08f;
  scene.materials[1].roughnessMap=(Dm1ModernTexture){0};
  scene.materials[1].normal=normalStep?normalMap:
      (Dm1ModernTexture){flatNormal,64,64,64*4};
  for(pixel=0;pixel<scene.environment.width*scene.environment.height*3;pixel++)
   badInput+=!isfinite(scene.environment.linearRgb[pixel]);
  for(pixel=0;pixel<DM1_MODERN_MATERIAL_CAPACITY;pixel++){
   badInput+=!isfinite(scene.materials[pixel].roughness);
   badInput+=!isfinite(scene.materials[pixel].metallic);
   for(channel=0;channel<3;channel++)
    badInput+=!isfinite(scene.materials[pixel].baseColor[channel]);
  }
  for(channel=0;channel<3;channel++){
   badInput+=!isfinite(scene.environmentColor[channel]);
   badInput+=!isfinite(scene.lightDirection[channel]);
   badInput+=!isfinite(scene.lightColor[channel]);
   badInput+=!isfinite(scene.pointLightPosition[channel]);
   badInput+=!isfinite(scene.pointLightColor[channel]);
  }
  badInput+=!isfinite(scene.lightIntensity);
  badInput+=!isfinite(scene.pointLightRadius);
  badInput+=!isfinite(scene.pointLightIntensity);
  badInput+=!isfinite(camera.x)||!isfinite(camera.z)||
      !isfinite(camera.yawRadians)||!isfinite(camera.fieldOfViewRadians);
  fprintf(stderr,"specular fresh case=%d GL vendor=%s renderer=%s version=%s backend-linked=1 inputNonfinite=%d upload-order=scene-init,hdri-bind,backend-create,materials-upload,render\n",
      caseIndex,getString?(const char *)getString(0x1F00):"unavailable",
      getString?(const char *)getString(0x1F01):"unavailable",
      getString?(const char *)getString(0x1F02):"unavailable",badInput);
  if(badInput||!dm1_modern_gl_upload_materials(&gl,&scene)||
     !dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 61;
  for(pixel=0;pixel<N;pixel++){
   if(gpu.materialId[pixel]==1&&gpu.depth[pixel]<6.0f&&
      !isfinite(gpu.hdrRgb[pixel*3]))badGpu++;
   if(gpu.materialId[pixel]==0&&
      !isfinite(gpu.hdrRgb[pixel*3]))badWall++;
   badDepth+=!isfinite(gpu.depth[pixel]);
   for(channel=0;channel<3;channel++)
    badNormal+=!isfinite(gpu.normalXyz[pixel*3+channel]);
   for(channel=0;channel<2;channel++)
    badVelocity+=!isfinite(gpu.velocityXy[pixel*2+channel]);
  }
  fprintf(stderr,"specular fresh case=%d nonfinite GPU HDR floor/wall=%d/%d depth=%d normal=%d velocity=%d\n",
      caseIndex,badGpu,badWall,badDepth,badNormal,badVelocity);
  if(badGpu||badWall||badDepth||badNormal||badVelocity)return 62;
  scene.specularEnvironment=NULL;
  if(!dm1_modern_scene_render(&scene,&camera,&legacy)||
     !dm1_modern_specular_environment_build(&specular,
          &scene.environment,scene.environmentColor))return 63;
  scene.specularEnvironment=&specular;
  if(!dm1_modern_scene_render(&scene,&camera,&cpu))return 64;
  for(pixel=0;pixel<N;pixel++)if(gpu.materialId[pixel]==1&&
      cpu.materialId[pixel]==1&&gpu.depth[pixel]<6.0f){
   for(channel=0;channel<3;channel++){
    size_t index=(size_t)pixel*3+channel;
    legacyError+=fabs((double)legacy.hdrRgb[index]-gpu.hdrRgb[index]);
    filteredError+=fabs((double)cpu.hdrRgb[index]-gpu.hdrRgb[index]);
   }
   samples+=3;
  }
  if(samples<N/10||!isfinite(legacyError)||!isfinite(filteredError))return 65;
  printf("Specular fresh case %d %s rough %.2f normal %d HDR MAE legacy %.5f filtered %.5f\n",
      caseIndex,metal?"metal":"dielectric",scene.materials[1].roughness,
      normalStep,legacyError/samples,filteredError/samples);
  dm1_modern_specular_environment_destroy(&specular);
  deallocate(&legacy);free(baseline);deallocate(&cpu);deallocate(&gpu);
  dm1_modern_gl_destroy(&gl);dm1_modern_hdri_destroy(&owner);
  SDL_GL_DestroyContext(context);SDL_DestroyWindow(window);SDL_Quit();
  if(caseIndex<4&&filteredError/samples>=0.004)return 67;
  return filteredError<legacyError?0:66;
 }
 /* Render with the fallback environment first, then admit the exact PFM. */
 scene.environment=(Dm1ModernEnvironment){0};
 if(!dm1_modern_gl_upload_materials(&gl,&scene)||
    !dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 10;
 memcpy(baseline,gpu.hdrRgb,(size_t)N*3*sizeof(float));
 if(!dm1_modern_hdri_bind(&scene,&owner))return 11;
 {
  SDL_Window *other=SDL_CreateWindow("Other GL context",W,H,
      SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
  SDL_GLContext otherContext=other?SDL_GL_CreateContext(other):NULL;
  uint8_t *discard=malloc((size_t)N*4);
  if(!other||!otherContext||!discard||
     !SDL_GL_MakeCurrent(other,otherContext))return 36;
  if(dm1_modern_gl_upload_materials(&gl,&scene)||
     dm1_modern_gl_render(&gl,&scene,&camera,&gpu)||
     dm1_modern_gl_present_rgba8(&gl,discard,W*4,1.0f,0.0f,1.0f)||
     dm1_modern_gl_temporal_resolve(&gl,0.8f,0))return 37;
  if(!SDL_GL_MakeCurrent(window,context))return 38;
  SDL_GL_DestroyContext(otherContext);SDL_DestroyWindow(other);free(discard);
 }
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
 {
  Dm1ModernFrame reference=gpu;Dm1ModernPostFx post={0};
  uint8_t *cpuLdr=malloc((size_t)N*4),*gpuLdr=malloc((size_t)N*4);
  uint8_t *legacyLdr=malloc((size_t)N*4);
  float *copy=malloc((size_t)N*3*sizeof(float));
  float *scratch=malloc((size_t)N*3*sizeof(float));
  double ldrError=0,plainError=0;uint64_t total,cpuTotal;int run,pixel;
  if(!cpuLdr||!gpuLdr||!legacyLdr||!copy||!scratch)return 12;
  reference.hdrRgb=copy;post.bloomStrength=0.12f;post.bloomThreshold=0.8f;
  memcpy(copy,gpu.hdrRgb,(size_t)N*3*sizeof(float));
  if(!dm1_modern_postprocess(&reference,scratch,&post)||
     !dm1_modern_tonemap_rgba8(&reference,cpuLdr,W*4,1.2f)||
     !dm1_modern_gl_present_rgba8(&gl,gpuLdr,W*4,1.2f,0.12f,0.8f))return 13;
  for(pixel=0;pixel<N;pixel++){
   int channel;for(channel=0;channel<3;channel++)
    ldrError+=abs((int)cpuLdr[pixel*4+channel]-(int)gpuLdr[pixel*4+channel]);
  }
  if(!dm1_modern_tonemap_rgba8(&gpu,cpuLdr,W*4,1.2f)||
     !dm1_modern_gl_present_rgba8(&gl,gpuLdr,W*4,1.2f,0.0f,0.8f))return 16;
  for(pixel=0;pixel<N;pixel++){
   int channel;for(channel=0;channel<3;channel++)
    plainError+=abs((int)cpuLdr[pixel*4+channel]-(int)gpuLdr[pixel*4+channel]);
  }
  if(plainError/(N*3)>2.0||
     dm1_modern_gl_present_rgba8(&gl,gpuLdr,W*4,0.0f,0.0f,0.8f))return 17;
  start=SDL_GetTicksNS();
  for(run=0;run<30;run++){
   memcpy(copy,gpu.hdrRgb,(size_t)N*3*sizeof(float));
   if(!dm1_modern_postprocess(&reference,scratch,&post)||
      !dm1_modern_tonemap_rgba8(&reference,cpuLdr,W*4,1.2f))return 18;
  }
  cpuTotal=SDL_GetTicksNS()-start;
  start=SDL_GetTicksNS();
  for(run=0;run<30;run++)
   if(!dm1_modern_gl_present_rgba8(&gl,gpuLdr,W*4,1.2f,0.12f,0.8f))return 14;
  total=SDL_GetTicksNS()-start;
  printf("GPU tone map LDR MAE %.3f/255; bloom MAE %.3f/255; CPU post+tone %.3f ms; GPU present+readback %.3f ms\n",
   plainError/(N*3),ldrError/(N*3),cpuTotal/30000000.0,total/30000000.0);
  if(ldrError/(N*3)>2.0)return 15;
  {
   double gaussianError=0.0;uint64_t gaussianCpuNs,gaussianGpuNs;
   int bloomChanged=0;
   post.bloomThreshold=0.1f;
   if(!dm1_modern_gl_present_rgba8(&gl,legacyLdr,W*4,1.2f,
       post.bloomStrength,post.bloomThreshold))return 43;
   post.gaussianBloom=1;
   memcpy(copy,gpu.hdrRgb,(size_t)N*3*sizeof(float));
   if(!dm1_modern_postprocess(&reference,scratch,&post)||
      !dm1_modern_tonemap_rgba8(&reference,cpuLdr,W*4,1.2f)||
      !dm1_modern_gl_present_bloom_rgba8(&gl,gpuLdr,W*4,1.2f,
          post.bloomStrength,post.bloomThreshold,0.0f,0.0f,1))return 39;
   for(pixel=0;pixel<N;pixel++){
    int channel;for(channel=0;channel<3;channel++)
     gaussianError+=abs((int)cpuLdr[pixel*4+channel]-
                        (int)gpuLdr[pixel*4+channel]);
    if(memcmp(legacyLdr+pixel*4,gpuLdr+pixel*4,3)!=0)bloomChanged++;
   }
   if(gaussianError/(N*3)>2.0||bloomChanged==0)return 40;
   start=SDL_GetTicksNS();
   for(run=0;run<30;run++){
    memcpy(copy,gpu.hdrRgb,(size_t)N*3*sizeof(float));
    if(!dm1_modern_postprocess(&reference,scratch,&post)||
       !dm1_modern_tonemap_rgba8(&reference,cpuLdr,W*4,1.2f))return 41;
   }
   gaussianCpuNs=SDL_GetTicksNS()-start;
   start=SDL_GetTicksNS();
   for(run=0;run<30;run++)
    if(!dm1_modern_gl_present_bloom_rgba8(&gl,gpuLdr,W*4,1.2f,
        post.bloomStrength,post.bloomThreshold,0.0f,0.0f,1))return 42;
   gaussianGpuNs=SDL_GetTicksNS()-start;
   printf("Gaussian bloom 448x272 CPU/GPU LDR MAE %.3f/255; %d changed pixels; CPU post+tone %.3f ms; GPU present+readback %.3f ms\n",
       gaussianError/(N*3),bloomChanged,gaussianCpuNs/30000000.0,
       gaussianGpuNs/30000000.0);
   post.gaussianBloom=0;
   post.bloomThreshold=0.8f;
  }
  {
   double motionError=0,motionResponse=0;uint64_t motionNs;int moving=0;
   post.motionBlurStrength=0.8f;
   memcpy(copy,gpu.hdrRgb,(size_t)N*3*sizeof(float));
   if(!dm1_modern_postprocess(&reference,scratch,&post)||
      !dm1_modern_tonemap_rgba8(&reference,cpuLdr,W*4,1.2f)||
      !dm1_modern_gl_present_effects_rgba8(&gl,gpuLdr,W*4,1.2f,0.12f,0.8f,0.8f))return 19;
   for(pixel=0;pixel<N;pixel++){
    int channel;
    if(fabsf(gpu.velocityXy[pixel*2])>0.01f)moving++;
    for(channel=0;channel<3;channel++)
     motionError+=abs((int)cpuLdr[pixel*4+channel]-(int)gpuLdr[pixel*4+channel]);
   }
   if(moving<N/4||motionError/(N*3)>2.0)return 20;
   start=SDL_GetTicksNS();
   for(run=0;run<30;run++)
    if(!dm1_modern_gl_present_effects_rgba8(&gl,gpuLdr,W*4,1.2f,0.12f,0.8f,0.8f))return 21;
   motionNs=SDL_GetTicksNS()-start;
   if(!dm1_modern_gl_present_rgba8(&gl,cpuLdr,W*4,1.2f,0.12f,0.8f))return 22;
   for(pixel=0;pixel<N*3;pixel++)motionResponse+=abs((int)cpuLdr[(pixel/3)*4+pixel%3]-(int)gpuLdr[(pixel/3)*4+pixel%3]);
   printf("GPU velocity blur LDR MAE %.3f/255; response %.3f/255 (%d moving); present+readback %.3f ms\n",
    motionError/(N*3),motionResponse/(N*3),moving,motionNs/30000000.0);
   if(motionResponse/(N*3)<0.001)return 23;
  }
  free(cpuLdr);free(gpuLdr);free(legacyLdr);free(copy);free(scratch);
 }
 {
  Dm1ModernTemporalHistory history={0};
  float *scratch=calloc((size_t)N*3,sizeof(float));
  uint8_t *cpuLdr=malloc((size_t)N*4),*gpuLdr=malloc((size_t)N*4);
  uint8_t *rawLdr=malloc((size_t)N*4);
  int sequence,pixel;double error=0,response=0;uint64_t firstResolveNs=0;
  history.width=W;history.height=H;
  history.hdrRgb=calloc((size_t)N*3,sizeof(float));
  history.depth=calloc(N,sizeof(float));
  history.normalXyz=calloc((size_t)N*3,sizeof(float));
  if(!scratch||!cpuLdr||!gpuLdr||!rawLdr||!history.hdrRgb||
     !history.depth||!history.normalXyz)return 24;
  dm1_modern_gl_temporal_reset(&gl);
  for(sequence=0;sequence<3;sequence++){
   if(sequence==1){camera.previousX=camera.x;camera.x+=0.018f;}
   if(sequence==2){dm1_modern_temporal_reset(&history);
                    dm1_modern_gl_temporal_reset(&gl);}
   dm1_modern_camera_advance_jitter(&camera,(uint32_t)sequence);
   if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu)||
      !dm1_modern_tonemap_rgba8(&gpu,rawLdr,W*4,1.2f))return 25;
   start=SDL_GetTicksNS();
   if(!dm1_modern_gl_temporal_resolve(&gl,0.8f,sequence==2))return 25;
   if(sequence==0)firstResolveNs=SDL_GetTicksNS()-start;
   if(!dm1_modern_temporal_resolve(&gpu,&history,scratch,0.8f)||
      !dm1_modern_tonemap_rgba8(&gpu,cpuLdr,W*4,1.2f)||
      !dm1_modern_gl_present_rgba8(&gl,gpuLdr,W*4,1.2f,0.0f,0.8f))return 25;
   error=0;
   for(pixel=0;pixel<N;pixel++){
    int channel;for(channel=0;channel<3;channel++)
     error+=abs((int)cpuLdr[pixel*4+channel]-(int)gpuLdr[pixel*4+channel]);
   }
   if(sequence==1){
    for(pixel=0;pixel<N;pixel++){
     int channel;for(channel=0;channel<3;channel++)
      response+=abs((int)rawLdr[pixel*4+channel]-(int)gpuLdr[pixel*4+channel]);
    }
   }
   printf("GPU temporal frame %d LDR MAE %.3f/255\n",sequence,error/(N*3));
   if(error/(N*3)>3.0)return 26;
  }
  if(response/(N*3)<0.001)return 27;
  {
   uint64_t resolvePresentNs=0,presentNs=0;int run;
   for(run=0;run<30;run++){
    if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 28;
    start=SDL_GetTicksNS();
    if(!dm1_modern_gl_present_rgba8(&gl,gpuLdr,W*4,1.2f,0.0f,0.8f))return 30;
    presentNs+=SDL_GetTicksNS()-start;
    start=SDL_GetTicksNS();
    if(!dm1_modern_gl_temporal_resolve(&gl,0.8f,0)||
       !dm1_modern_gl_present_rgba8(&gl,gpuLdr,W*4,1.2f,0.0f,0.8f))return 29;
    resolvePresentNs+=SDL_GetTicksNS()-start;
   }
   printf("GPU temporal response %.3f/255; first resolve %.3f ms; warm present %.3f ms, resolve+present %.3f ms\n",
    response/(N*3),firstResolveNs/1000000.0,
    presentNs/30000000.0,resolvePresentNs/30000000.0);
  }
  free(history.hdrRgb);free(history.depth);free(history.normalXyz);
  free(scratch);free(cpuLdr);free(gpuLdr);free(rawLdr);
 }
 {
  Dm1ModernFrame reference=gpu;Dm1ModernPostFx post={0};
  float *copy=malloc((size_t)N*3*sizeof(float)),*scratch=malloc((size_t)N*3*sizeof(float));
  uint8_t *cpuLdr=malloc((size_t)N*4),*gpuLdr=malloc((size_t)N*4),*plain=malloc((size_t)N*4);
  double error=0,response=0;uint64_t total;int run,pixel,changed=0;
  if(!copy||!scratch||!cpuLdr||!gpuLdr||!plain)return 31;
  if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 35;
  reference.hdrRgb=copy;post.contactAoStrength=0.8f;
  memcpy(copy,gpu.hdrRgb,(size_t)N*3*sizeof(float));
  if(!dm1_modern_postprocess(&reference,scratch,&post)||
     !dm1_modern_tonemap_rgba8(&reference,cpuLdr,W*4,1.2f)||
     !dm1_modern_gl_present_full_rgba8(&gl,gpuLdr,W*4,1.2f,0.0f,0.8f,0.0f,0.8f)||
     !dm1_modern_gl_present_rgba8(&gl,plain,W*4,1.2f,0.0f,0.8f))return 32;
  for(pixel=0;pixel<N;pixel++){
   int channel,delta=0;
   for(channel=0;channel<3;channel++){
    error+=abs((int)cpuLdr[pixel*4+channel]-(int)gpuLdr[pixel*4+channel]);
    delta+=abs((int)plain[pixel*4+channel]-(int)gpuLdr[pixel*4+channel]);
   }
   if(delta){changed++;response+=delta;}
  }
  start=SDL_GetTicksNS();
  for(run=0;run<30;run++)
   if(!dm1_modern_gl_present_full_rgba8(&gl,gpuLdr,W*4,1.2f,0.0f,0.8f,0.0f,0.8f))return 33;
  total=SDL_GetTicksNS()-start;
  printf("GPU contact AO LDR MAE %.3f/255; response %.3f/255 (%d pixels); present+readback %.3f ms\n",
   error/(N*3),response/(N*3),changed,total/30000000.0);
  if(error/(N*3)>2.0||changed<10)return 34;
  free(copy);free(scratch);free(cpuLdr);free(gpuLdr);free(plain);
 }
 {
  static float bands[8*4*3]={0};
  double floorRed=0,floorBlue=0,ceilingRed=0,ceilingBlue=0;
  int floorCount=0,ceilingCount=0,pixel;
  for(pixel=0;pixel<8*4;pixel++){
   bands[pixel*3+(pixel/8<2?0:2)]=2.0f;
  }
  scene.environment=(Dm1ModernEnvironment){bands,8,4,8*3};
  scene.environmentColor[0]=scene.environmentColor[1]=
      scene.environmentColor[2]=0.0f;
  scene.lightIntensity=0.0f;scene.pointLightIntensity=0.0f;
  scene.materials[0].metallic=scene.materials[1].metallic=0.0f;
  scene.materials[0].roughness=scene.materials[1].roughness=1.0f;
  if(!dm1_modern_gl_upload_materials(&gl,&scene)||
     !dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 19;
  for(pixel=0;pixel<N;pixel++)if(gpu.depth[pixel]<6.0f){
   float ny=gpu.normalXyz[pixel*3+1];
   if(ny>0.9f){
    floorRed+=gpu.hdrRgb[pixel*3];floorBlue+=gpu.hdrRgb[pixel*3+2];
    floorCount++;
   }else if(ny< -0.9f){
    ceilingRed+=gpu.hdrRgb[pixel*3];ceilingBlue+=gpu.hdrRgb[pixel*3+2];
    ceilingCount++;
   }
  }
  if(floorCount<N/20||ceilingCount<N/20||
     floorRed<=floorBlue*1.5||ceilingBlue<=ceilingRed*1.5)return 20;
  printf("GPU cosine HDRI diffuse floor R/B %.3f/%.3f; ceiling R/B %.3f/%.3f\n",
         floorRed/floorCount,floorBlue/floorCount,
         ceilingRed/ceilingCount,ceilingBlue/ceilingCount);
  {
   double floorColors[2][2]={{0}};
   int sampleCounts[2]={0};
   int roughStep;
   scene.materials[0].metallic=scene.materials[1].metallic=1.0f;
   scene.materials[0].roughnessMap=scene.materials[1].roughnessMap=
       (Dm1ModernTexture){0};
   for(roughStep=0;roughStep<2;roughStep++){
    scene.materials[0].roughness=scene.materials[1].roughness=
        roughStep?0.9f:0.08f;
    if(!dm1_modern_gl_upload_materials(&gl,&scene)||
       !dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 21;
    for(pixel=0;pixel<N;pixel++)if(gpu.depth[pixel]<6.0f&&
        gpu.normalXyz[pixel*3+1]>0.9f){
     floorColors[roughStep][0]+=gpu.hdrRgb[pixel*3];
     floorColors[roughStep][1]+=gpu.hdrRgb[pixel*3+2];
     sampleCounts[roughStep]++;
    }
   }
   printf("GPU HDRI metal floor rough .08 R/B %.3f/%.3f; rough .9 R/B %.3f/%.3f\n",
          floorColors[0][0]/sampleCounts[0],floorColors[0][1]/sampleCounts[0],
          floorColors[1][0]/sampleCounts[1],floorColors[1][1]/sampleCounts[1]);
   if(sampleCounts[0]<N/20||sampleCounts[1]<N/20||
      floorColors[0][0]<floorColors[1][0]*2.0||
      floorColors[0][1]>=floorColors[1][1])return 22;
  }
 }
 {
  static uint8_t flat[64*64*4];int run,pixel,bad;
  Dm1ModernTexture original=scene.materials[1].normal;
  /* The synthetic band array above and the admitted PFM each retain storage
     across every upload. Rebind the authored fixture for varied PBR cases. */
  if(!dm1_modern_hdri_bind(&scene,&owner))return 50;
  for(pixel=0;pixel<64*64;pixel++){
   flat[pixel*4]=128;flat[pixel*4+1]=128;
   flat[pixel*4+2]=255;flat[pixel*4+3]=255;
  }
  for(run=0;run<8;run++){
   scene.materials[1].metallic=(run&4)?1.0f:0.0f;
   scene.materials[1].roughness=(run&2)?0.9f:0.08f;
   scene.materials[1].roughnessMap=(Dm1ModernTexture){0};
   scene.materials[1].normal=(run&1)?original:
       (Dm1ModernTexture){flat,64,64,64*4};
   if(!dm1_modern_gl_upload_materials(&gl,&scene)||
      !dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 50;
   bad=0;
   for(pixel=0;pixel<N*3;pixel++)bad+=!isfinite(gpu.hdrRgb[pixel]);
   if(bad)return 51;
  }
 }
 {
  Dm1ModernPrimitive object={0};
  float *cpuBaseline=malloc((size_t)N*3*sizeof(float));
  int pixel,channel,seen[8]={0};
  if(!cpuBaseline)return 70;
  scene.ceilingMaterialId=7;
  object.kind=DM1_MODERN_ITEM;object.materialId=5;
  object.x=object.previousX=6.5f;object.z=object.previousZ=5.5f;
  object.width=0.5f;object.height=0.8f;
  if(!dm1_modern_scene_add_primitive(&scene,&object)||
     !dm1_modern_scene_render(&scene,&camera,&cpu)||
     !dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 71;
  memcpy(cpuBaseline,cpu.hdrRgb,(size_t)N*3*sizeof(float));
  memcpy(baseline,gpu.hdrRgb,(size_t)N*3*sizeof(float));
  scene.sourceStaticHdrScale=0.05f;
  if(!dm1_modern_scene_render(&scene,&camera,&cpu)||
     !dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 72;
  for(pixel=0;pixel<N;pixel++){
   unsigned cpuId=cpu.materialId[pixel],gpuId=gpu.materialId[pixel];
   if(cpuId<8)seen[cpuId]++;
   if(gpuId<8)seen[gpuId]++;
   for(channel=0;channel<3;channel++){
    size_t at=(size_t)pixel*3+channel;
    float cpuScale=(cpuId==0||cpuId==1||cpuId==7)?0.05f:1.0f;
    float gpuScale=(gpuId==0||gpuId==1||gpuId==7)?0.05f:1.0f;
    if(fabsf(cpu.hdrRgb[at]-cpuBaseline[at]*cpuScale)>0.0001f||
       fabsf(gpu.hdrRgb[at]-baseline[at]*gpuScale)>0.002f)return 73;
   }
  }
  if(!seen[0]||!seen[1]||!seen[5]||!seen[7])return 74;
  printf("Static HDR scaling verified for wall, floor, ceiling and item\n");
  free(cpuBaseline);
 }
 {
  static uint8_t ownerPage[224u*136u],indices[224u*136u],detail[224u*136u];
  uint8_t palette[256][3];
  float *cpuBaseline=malloc((size_t)N*3*sizeof(float));
  int pixel,channel,changed=0;
  if(!cpuBaseline)return 75;
  for(int i=0;i<256;i++)palette[i][0]=palette[i][1]=palette[i][2]=(uint8_t)i;
  for(int y=0;y<136;y++)for(int x=0;x<224;x++){
   size_t at=(size_t)y*224u+x;
   ownerPage[at]=(uint8_t)((x/56)%4);
   indices[at]=(uint8_t)(40+((x+y)%128));
  }
  if(!dm1_modern_source_detail_build(detail,224,ownerPage,224,indices,224,palette))
   return 76;
  scene.sourceStaticHdrScale=1.0f;scene.ceilingMaterialId=0;
  scene.sourceSurfaceOwner=ownerPage;scene.sourceSurfaceOwnerStride=224;
  if(!dm1_modern_scene_render(&scene,&camera,&cpu)||
     !dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 77;
  memcpy(cpuBaseline,cpu.hdrRgb,(size_t)N*3*sizeof(float));
  memcpy(baseline,gpu.hdrRgb,(size_t)N*3*sizeof(float));
  scene.sourceSurfaceDetail=detail;
  if(!dm1_modern_scene_render(&scene,&camera,&cpu)||
     !dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 78;
  for(pixel=0;pixel<N;pixel++){
   size_t at=(size_t)((pixel/W)/2)*224u+(size_t)((pixel%W)/2);
   float scale=detail[at]/128.0f;
   unsigned cpuId=cpu.materialId[pixel],gpuId=gpu.materialId[pixel];
   float cs=(cpuId==0||cpuId==1||cpuId==7)?scale:1.0f;
   float gs=(gpuId==0||gpuId==1||gpuId==7)?scale:1.0f;
   changed+=cs!=1.0f;
   for(channel=0;channel<3;channel++){
    size_t i=(size_t)pixel*3+channel;
    if(fabsf(cpu.hdrRgb[i]-cpuBaseline[i]*cs)>0.0001f||
       fabsf(gpu.hdrRgb[i]-baseline[i]*gs)>0.005f)return 79;
   }
  }
  if(!changed)return 80;
  printf("Source detail scaling verified on %d CPU pixels and GL\n",changed);
  {
   uint8_t *raw=malloc((size_t)N*4u),*resolved=malloc((size_t)N*4u);
   int staticPixels=0,mismatch=0;
   if(!raw||!resolved)return 81;
   memset(ownerPage,1,sizeof(ownerPage));memset(detail,166,sizeof(detail));
   camera.previousX=camera.x;camera.previousZ=camera.z;
   camera.previousYawRadians=camera.yawRadians;
   camera.jitterX=camera.jitterY=camera.previousJitterX=camera.previousJitterY=0;
   dm1_modern_gl_temporal_reset(&gl);
   if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu)||
      !dm1_modern_gl_temporal_resolve(&gl,0.9f,1))return 82;
   memset(detail,90,sizeof(detail));
   if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu)||
      !dm1_modern_gl_present_rgba8(&gl,raw,W*4,1.0f,0.0f,1.0f)||
      !dm1_modern_gl_temporal_resolve(&gl,0.9f,0)||
      !dm1_modern_gl_present_rgba8(&gl,resolved,W*4,1.0f,0.0f,1.0f))return 83;
   for(int i=0;i<N;i++)if(gpu.materialId[i]==0||
       gpu.materialId[i]==1||gpu.materialId[i]==7){
    staticPixels++;
    for(int c=0;c<3;c++)
     mismatch+=abs((int)raw[i*4+c]-(int)resolved[i*4+c])>1;
   }
   if(staticPixels<1000||mismatch)return 84;
   printf("GL source detail change rejected %d static history pixels\n",staticPixels);
   {
    static uint8_t luminance[224u*136u];
    if(!dm1_modern_scene_render(&scene,&camera,&cpu)||
       !dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 85;
    memcpy(cpuBaseline,cpu.hdrRgb,(size_t)N*3*sizeof(float));
    memcpy(baseline,gpu.hdrRgb,(size_t)N*3*sizeof(float));
    scene.sourceSurfaceLuminance=luminance;
    memset(luminance,160,sizeof(luminance));
    dm1_modern_gl_temporal_reset(&gl);
    if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu)||
       !dm1_modern_gl_temporal_resolve(&gl,0.9f,1))return 85;
    memset(luminance,80,sizeof(luminance));
    if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu)||
       !dm1_modern_gl_present_rgba8(&gl,raw,W*4,1.0f,0.0f,1.0f)||
       !dm1_modern_gl_temporal_resolve(&gl,0.9f,0)||
       !dm1_modern_gl_present_rgba8(&gl,resolved,W*4,1.0f,0.0f,1.0f))return 86;
    for(int i=0;i<N;i++)if(gpu.materialId[i]==0||
        gpu.materialId[i]==1||gpu.materialId[i]==7)
     for(int c=0;c<3;c++)
      if(abs((int)raw[i*4+c]-(int)resolved[i*4+c])>1)return 87;
    if(!dm1_modern_scene_render(&scene,&camera,&cpu))return 88;
    for(int i=0;i<N;i++)if(cpu.materialId[i]==gpu.materialId[i]&&
       (cpu.materialId[i]==0||cpu.materialId[i]==1||cpu.materialId[i]==7)){
     float y=powf(80.0f/255.0f,2.2f),a=2.51f-2.43f*y,b=0.03f-0.59f*y;
     float target=(-b+sqrtf(b*b+4.0f*a*0.14f*y))/(2.0f*a);
     for(int backend=0;backend<2;backend++){
      float *base=backend?baseline:cpuBaseline;
      float *actual=backend?gpu.hdrRgb:cpu.hdrRgb;
      float luma=0.2126f*base[i*3]+0.7152f*base[i*3+1]+0.0722f*base[i*3+2];
      float gain=fminf(1.6f,fmaxf(0.6f,0.5f+0.5f*target/fmaxf(luma,0.00001f)));
      for(int c=0;c<3;c++)
       if(fabsf(actual[i*3+c]-base[i*3+c]*gain)>0.005f)return 89;
     }
    }
    scene.sourceSurfaceLuminance=NULL;
    puts("GL source luminance change rejected static history");
   }
   free(raw);free(resolved);
  }
  free(cpuBaseline);
 }
 free(baseline);deallocate(&cpu);deallocate(&gpu);dm1_modern_gl_destroy(&gl);
 {
  enum {IW=7,IH=7,IN=IW*IH};
  Dm1ModernGl impulseGl={0};Dm1ModernPostFx post={0};
  float hdr[IN*3]={0},depth[IN]={0},normal[IN*3]={0};
  float velocity[IN*2]={0},scratch[IN*3];uint16_t ids[IN]={0};
  uint8_t cpuLdr[IN*4],gpuLdr[IN*4],plain[IN*4];
  Dm1ModernFrame frame={IW,IH,hdr,depth,normal,velocity,ids};
  double error=0.0;int pixel,channel;
  for(channel=0;channel<3;channel++)hdr[(3*IW+3)*3+channel]=4.0f;
  post.bloomStrength=0.12f;post.bloomThreshold=1.0f;
  post.gaussianBloom=1;
  if(!dm1_modern_gl_create(&impulseGl,IW,IH)||
     !dm1_modern_gl_upload_reference_hdr(&impulseGl,&frame)||
     !dm1_modern_gl_present_bloom_rgba8(&impulseGl,plain,IW*4,1.0f,
          0.0f,post.bloomThreshold,0.0f,0.0f,1)||
     !dm1_modern_gl_present_bloom_rgba8(&impulseGl,gpuLdr,IW*4,1.0f,
          post.bloomStrength,post.bloomThreshold,0.0f,0.0f,1)||
     !dm1_modern_postprocess(&frame,scratch,&post)||
     !dm1_modern_tonemap_rgba8(&frame,cpuLdr,IW*4,1.0f))return 44;
  for(pixel=0;pixel<IN;pixel++)for(channel=0;channel<3;channel++)
   error+=abs((int)cpuLdr[pixel*4+channel]-(int)gpuLdr[pixel*4+channel]);
  if(error/(IN*3)>1.0||
     gpuLdr[(3*IW+2)*4]<=plain[(3*IW+2)*4]||
     gpuLdr[(2*IW+2)*4]<=plain[(2*IW+2)*4])return 45;
  printf("Gaussian GPU 7x7 impulse CPU/GPU LDR MAE %.3f/255; cardinal delta %d, diagonal delta %d\n",
      error/(IN*3),(int)gpuLdr[(3*IW+2)*4]-plain[(3*IW+2)*4],
      (int)gpuLdr[(2*IW+2)*4]-plain[(2*IW+2)*4]);
  dm1_modern_gl_destroy(&impulseGl);
 }
 {
  Dm1ModernGl lost={0};
  SDL_Window *other=SDL_CreateWindow("Destroy on other context",W,H,
      SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
  SDL_GLContext otherContext=other?SDL_GL_CreateContext(other):NULL;
  if(!other||!otherContext||!SDL_GL_MakeCurrent(window,context)||
     !dm1_modern_gl_create(&lost,W,H)||
     !SDL_GL_MakeCurrent(other,otherContext))return 39;
  dm1_modern_gl_destroy(&lost);
  if(lost.state||SDL_GL_GetCurrentContext()!=otherContext||
     !SDL_GL_MakeCurrent(window,context))return 40;
  SDL_GL_DestroyContext(otherContext);SDL_DestroyWindow(other);
 }
 dm1_modern_hdri_destroy(&owner);SDL_GL_DestroyContext(context);
 SDL_DestroyWindow(window);SDL_Quit();return 0;
}
