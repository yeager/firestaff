#include "dm1_modern_gl.h"
#include "dm1_modern_hdri.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>
#include <SDL3/SDL_opengl_glext.h>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

typedef void (APIENTRY GetFloatProc)(GLenum,GLfloat *);
typedef void (APIENTRY GetTexFloatProc)(GLenum,GLenum,GLfloat *);
typedef void (APIENTRY GetIntegerProc)(GLenum,GLint *);
typedef void (APIENTRY ActiveTextureProc)(GLenum);

static void check_material_anisotropy(Dm1ModernGl *backend,Dm1ModernScene *scene,
                                      const Dm1ModernCamera *camera,Dm1ModernFrame *frame)
{
 if(!SDL_GL_ExtensionSupported("GL_EXT_texture_filter_anisotropic") &&
    !SDL_GL_ExtensionSupported("GL_ARB_texture_filter_anisotropic"))return;
 GetFloatProc *get_float=(GetFloatProc *)SDL_GL_GetProcAddress("glGetFloatv");
 GetTexFloatProc *get_texture=(GetTexFloatProc *)SDL_GL_GetProcAddress("glGetTexParameterfv");
 GetIntegerProc *get_integer=(GetIntegerProc *)SDL_GL_GetProcAddress("glGetIntegerv");
 ActiveTextureProc *active=(ActiveTextureProc *)SDL_GL_GetProcAddress("glActiveTexture");
 GLfloat maximum=0.0f,value=0.0f;
 GLint previous=0;
 assert(get_float&&get_texture&&get_integer&&active);
 get_float(0x84ff,&maximum);
 get_integer(GL_ACTIVE_TEXTURE,&previous);
 for(int smooth=1;smooth>=0;smooth--){
  scene->sourceSmoothSurfaces=smooth;
  assert(dm1_modern_gl_render(backend,scene,camera,frame));
  for(int i=0;i<3;i++){
   active(GL_TEXTURE0+i);
   get_texture(GL_TEXTURE_2D_ARRAY,0x84fe,&value);
   assert(fabsf(value-(smooth?fminf(maximum,8.0f):1.0f))<0.01f);
  }
 }
 active((GLenum)previous);
 printf("Modern material anisotropy %.1fx (device maximum %.1fx)\n",
        fminf(maximum,8.0f),maximum);
}

/* The centre ray reaches a wall outside the lamp's radius. Only the
 * illuminated air before that hit can contribute to the difference.
 * A side wall between the light and ray must remove that contribution. */
static void check_air_shadow(Dm1ModernGl *backend,Dm1ModernFrame *frame)
{
 Dm1ModernScene *room=malloc(sizeof(*room));
 Dm1ModernCamera camera={0};
 int i=(frame->height/2)*frame->width+frame->width/2;
 float cpu[3],gpu[3];
 assert(room);
 dm1_modern_scene_init(room);
 camera.x=5.5f;camera.z=5.5f;camera.fieldOfViewRadians=1.1f;
 assert(dm1_modern_scene_set_cell(room,10,5,1,0));
 room->pointLightPosition[0]=6.5f;
 room->pointLightPosition[2]=7.5f;
 room->pointLightRadius=3.0f;
 room->pointLightColor[0]=1.0f;
 room->pointLightPhysical=1;
 room->atmosphere.density=0.15f;
 room->atmosphere.heightFalloff=1.2f;
 assert(dm1_modern_gl_upload_materials(backend,room));
 for(int pass=0;pass<3;pass++){
  if(pass==1)room->pointLightIntensity=4.0f;
  if(pass==2)for(int x=4;x<=10;x++)assert(dm1_modern_scene_set_cell(room,x,6,1,0));
  assert(dm1_modern_scene_render(room,&camera,frame));
  cpu[pass]=frame->hdrRgb[3*i];
  assert(frame->materialId[i]==0 && fabsf(frame->depth[i]-4.5f)<0.001f);
  assert(dm1_modern_gl_render(backend,room,&camera,frame));
  gpu[pass]=frame->hdrRgb[3*i];
  assert(frame->materialId[i]==0 && fabsf(frame->depth[i]-4.5f)<0.001f);
 }
 printf("Modern air, visible lamp CPU %.6f GL %.6f, occluded CPU %.6f GL %.6f\n",
        cpu[1]-cpu[0],gpu[1]-gpu[0],cpu[2]-cpu[0],gpu[2]-gpu[0]);
 assert(cpu[1]-cpu[0]>0.001f && gpu[1]-gpu[0]>0.001f);
 assert(fabsf((cpu[1]-cpu[0])-(gpu[1]-gpu[0]))<0.0005f);
 assert(fabsf(cpu[2]-cpu[0])<0.00001f && fabsf(gpu[2]-gpu[0])<0.00001f);
 free(room);
}

/* The camera looks along +X. The shaft enters on the +Z side, so a
 * blocker on row 6 shadows the air without touching the centre hit. */
static void check_sunlight(Dm1ModernGl *backend,Dm1ModernFrame *frame)
{
 Dm1ModernScene *room=malloc(sizeof(*room));
 Dm1ModernCamera camera={0};
 int i=(frame->height/2)*frame->width+frame->width/2;
 enum { SEALED,OPEN,HALF_CANOPY,WALL,REOPENED,BEHIND,CLOSED,DISABLED,COUNT };
 float cpu[COUNT],gpu[COUNT];
 assert(room);
 dm1_modern_scene_init(room);
 camera.x=5.5f;camera.z=5.5f;camera.fieldOfViewRadians=1.1f;
 assert(dm1_modern_scene_set_cell(room,10,5,1,0));
 room->lightDirection[0]=0.0f;
 room->lightDirection[1]=1.0f;
 room->lightDirection[2]=3.0f;
 room->lightIntensity=8.0f;
 room->atmosphere.density=0.15f;
 room->atmosphere.heightFalloff=1.2f;
 Dm1ModernSkyAperture *a=&room->skyAperture;
 assert(dm1_modern_gl_upload_materials(backend,room));
 for(int pass=0;pass<COUNT;pass++){
  /* Measure the medium alone. The closed control uses the same
   * aperture so even mapped wall normals receive no direct sun. */
  if(pass==SEALED || pass==OPEN){
   a->minX=6.5f;a->maxX=8.5f;
   a->minZ=6.5f;a->maxZ=7.5f;
   if(pass==OPEN)memset(a->transmission,255,sizeof(a->transmission));
  }
  if(pass==HALF_CANOPY)for(int z=0;z<8;z++)memset(a->transmission[z],0,4);
  if(pass==WALL || pass==REOPENED){
   memset(a->transmission,255,sizeof(a->transmission));
   for(int x=6;x<=8;x++)assert(dm1_modern_scene_set_cell(room,x,6,pass==WALL,0));
  }
  if(pass==BEHIND){a->minX=11.0f;a->maxX=12.0f;}
  if(pass==CLOSED){
   a->minX=6.5f;a->maxX=8.5f;
   memset(a->transmission,0,sizeof(a->transmission));
  }
  if(pass==DISABLED){
   memset(a->transmission,255,sizeof(a->transmission));
   room->lightIntensity=0.0f;
  }
  assert(dm1_modern_scene_render(room,&camera,frame));
  cpu[pass]=frame->hdrRgb[3*i];
  assert(frame->materialId[i]==0 && fabsf(frame->depth[i]-4.5f)<0.001f);
  assert(dm1_modern_gl_render(backend,room,&camera,frame));
  gpu[pass]=frame->hdrRgb[3*i];
  assert(frame->materialId[i]==0 && fabsf(frame->depth[i]-4.5f)<0.001f);
  float dc=cpu[pass]-cpu[SEALED],dg=gpu[pass]-gpu[SEALED];
  printf("Modern sun pass %d CPU %.6f GL %.6f\n",pass,dc,dg);
  assert(fabsf(dc-dg)<0.0005f);
  if(pass==OPEN || pass==REOPENED)assert(dc>0.02f && dg>0.02f);
  else if(pass==HALF_CANOPY){
   assert(fabsf(dc-0.5f*(cpu[OPEN]-cpu[SEALED]))<0.0001f);
   assert(fabsf(dg-0.5f*(gpu[OPEN]-gpu[SEALED]))<0.0005f);
  }else assert(dc==0.0f && dg==0.0f);
 }
 free(room);
}

/* With clear air, an authored opening still gates direct light on the
 * wall and floor. Keep the point source and environment powered so a
 * closed canopy must match the directional-light-off control. */
static void check_sun_surfaces(Dm1ModernGl *backend,Dm1ModernFrame *frame)
{
 Dm1ModernScene *room=malloc(sizeof(*room));
 Dm1ModernCamera camera={0};
 int pixel[2]={(frame->height/2)*frame->width+frame->width/2,
               (frame->height-3)*frame->width+frame->width/2};
 enum { LOCAL,GLOBAL,OPEN,DIM,PATCH,BLOCKED,CLOSED,OUTSIDE,RESET,COUNT };
 float cpu[COUNT][2],gpu[COUNT][2];
 assert(room);
 dm1_modern_scene_init(room);
 room->atmosphere.density=0.0f;
 camera.x=5.5f;camera.z=5.5f;camera.fieldOfViewRadians=1.1f;
 assert(dm1_modern_scene_set_cell(room,10,5,1,0));
 room->lightDirection[0]=-0.75f;room->lightDirection[1]=1.0f;room->lightDirection[2]=3.0f;
 room->pointLightPosition[0]=6.0f;room->pointLightPosition[2]=5.6f;
 room->pointLightRadius=6.0f;room->pointLightColor[0]=1.0f;room->pointLightIntensity=0.25f;
 for(int m=0;m<2;m++){
  room->materials[m].normal=(Dm1ModernTexture){0};
  room->materials[m].albedo=(Dm1ModernTexture){0};
  room->materials[m].roughnessMap=(Dm1ModernTexture){0};
 }
 assert(dm1_modern_gl_upload_materials(backend,room));
 Dm1ModernSkyAperture *a=&room->skyAperture;
 for(int pass=0;pass<COUNT;pass++){
  room->lightIntensity=pass==LOCAL?0.0f:4.0f;
  if(pass==OPEN){
   a->minX=4.0f;a->maxX=10.0f;a->minZ=7.0f;a->maxZ=9.0f;
  }
  if(pass==OUTSIDE){a->minZ=10.0f;a->maxZ=12.0f;}
  if(pass==RESET)*a=(Dm1ModernSkyAperture){0};
  if(pass>=OPEN && pass<RESET)
   memset(a->transmission,pass==CLOSED?0:pass==DIM?128:255,sizeof(a->transmission));
  if(pass==PATCH){
   /* The wall projects to (7,0) while the floor projects farther south. */
   memset(a->transmission,0,sizeof(a->transmission));
   a->transmission[0][7]=255;
  }
  for(int x=4;x<=9;x++)assert(dm1_modern_scene_set_cell(room,x,6,pass==BLOCKED,0));
  assert(dm1_modern_scene_render(room,&camera,frame));
  for(int k=0;k<2;k++){
   assert(frame->materialId[pixel[k]]==k);
   cpu[pass][k]=frame->hdrRgb[3*pixel[k]];
  }
  assert(dm1_modern_gl_render(backend,room,&camera,frame));
  for(int k=0;k<2;k++){
   assert(frame->materialId[pixel[k]]==k);
   gpu[pass][k]=frame->hdrRgb[3*pixel[k]];
   float dc=cpu[pass][k]-cpu[LOCAL][k],dg=gpu[pass][k]-gpu[LOCAL][k];
   printf("Modern sun surface %d pass %d CPU %.6f GL %.6f\n",k,pass,dc,dg);
   assert(cpu[LOCAL][k]>0.0f && gpu[LOCAL][k]>0.0f);
   assert(fabsf(dc-dg)<0.004f);
   if(pass==GLOBAL || pass==OPEN || pass==RESET || (pass==PATCH && k==0)){
    assert(dc>0.02f && dg>0.02f);
    assert(cpu[pass][k]==cpu[GLOBAL][k] && gpu[pass][k]==gpu[GLOBAL][k]);
   }else if(pass==DIM){
    assert(fabsf(dc-(cpu[OPEN][k]-cpu[LOCAL][k])*128/255)<0.00001f);
    assert(fabsf(dg-(gpu[OPEN][k]-gpu[LOCAL][k])*128/255)<0.0005f);
   }else assert(dc==0.0f && dg==0.0f);
  }
 }
 free(room);
}

/* A side grate lies between the light and either the central wall or
 * the visible air. Only the light path crosses the panel. */
static void check_sun_grate(Dm1ModernGl *backend,Dm1ModernFrame *frame)
{
 Dm1ModernScene *room=malloc(sizeof(*room));
 Dm1ModernCamera camera={0};
 int i=(frame->height/2)*frame->width+frame->width/2;
 static uint8_t panel[96*88*4];
 enum { BARS,HOLES,SPLIT,UNVERIFIED,ORNAMENT,STALE_STATE,RESTORED,COUNT };
 assert(room);
 for(int volume=0;volume<2;volume++){
  float cpu[COUNT],gpu[COUNT];
  int x=volume?7:9;
  dm1_modern_scene_init(room);
  camera.x=5.5f;camera.z=volume?5.8f:5.94f;camera.fieldOfViewRadians=1.1f;
  assert(dm1_modern_scene_set_cell(room,10,5,1,0));
  assert(dm1_modern_scene_set_cell(room,x,6,1,0));
  room->sourceClass[6][x]=4;
  Dm1ModernSourceDoor door={1,0x9c,1,0,0,1,0,0,{248,247,246},15,0,4};
  assert(dm1_modern_scene_set_source_door(room,x,6,&door));
  room->materials[15].albedo=(Dm1ModernTexture){panel,96,88,384};
  room->materials[0].normal=(Dm1ModernTexture){0};
  room->lightDirection[0]=volume?0.0f:-1.6f;
  room->lightDirection[1]=1.0f;room->lightDirection[2]=volume?3.0f:2.4f;
  room->lightIntensity=8.0f;room->atmosphere.density=volume?0.15f:0.0f;
  Dm1ModernSkyAperture *a=&room->skyAperture;
  a->minX=volume?7.25f:9.0f;a->maxX=volume?7.75f:9.5f;
  a->minZ=6.5f;a->maxZ=7.6f;
  memset(a->transmission,255,sizeof(a->transmission));
  assert(dm1_modern_gl_upload_materials(backend,room));
  for(int pass=0;pass<COUNT;pass++){
   room->sourceDoor[6][x].frontGraphic[0]=pass==UNVERIFIED?249:248;
   room->sourceDoor[6][x].ornamentOrdinal=pass==ORNAMENT;
   room->sourceDoor[6][x].rawSquare=pass==STALE_STATE?0x9b:0x9c;
   for(int y=0;y<88;y++)for(int u=0;u<96;u++)
    panel[4*(96*y+u)+3]=pass==BARS||(pass==SPLIT&&u<48)?255:0;
   assert(dm1_modern_scene_render(room,&camera,frame));
   cpu[pass]=frame->hdrRgb[3*i];
   assert(frame->materialId[i]==0&&fabsf(frame->depth[i]-4.5f)<0.001f);
   assert(dm1_modern_gl_render(backend,room,&camera,frame));
   gpu[pass]=frame->hdrRgb[3*i];
   assert(frame->materialId[i]==0&&fabsf(frame->depth[i]-4.5f)<0.001f);
   float dc=cpu[pass]-cpu[BARS],dg=gpu[pass]-gpu[BARS];
   fprintf(stderr,"G248 sun volume=%d pass=%d CPU %.6f GL %.6f\n",volume,pass,dc,dg);
   assert(fabsf(dc-dg)<(volume?0.0005f:0.004f));
   if(pass==HOLES||pass==RESTORED)assert(dc>0.001f&&dg>0.001f);
   if(pass==UNVERIFIED||pass==ORNAMENT||pass==STALE_STATE||(pass==SPLIT&&!volume))assert(dc==0&&dg==0);
   if(pass==SPLIT&&volume){
    assert(fabsf(dc-0.5f*(cpu[HOLES]-cpu[BARS]))<0.0001f);
    assert(fabsf(dg-0.5f*(gpu[HOLES]-gpu[BARS]))<0.0005f);
   }
  }
 }
 free(room);
}

int main(void){
 enum { W=96,H=64,N=W*H };
 SDL_Window *window;
 SDL_GLContext context;
 Dm1ModernGl backend={0};
 Dm1ModernScene scene;
 Dm1ModernCamera camera={0};
 Dm1ModernFrame frame={0};
 Dm1ModernTemporalHistory history={0};
 float *scratch;
 int i,sawFloor=0,sawWall=0,sawVelocity=0,sawNormal=0;
 float before,withAlbedo;
 float beforePoint;
 static const uint8_t albedo[4]={70,40,30,255};
 static const uint8_t normal[4]={130,127,255,255};
 static const uint8_t roughness[4]={80,80,80,255};
 static const float environment[3]={4.0f,0.2f,0.2f};
 static float patternedEnvironment[16*8*3];
 static const uint8_t smooth[4]={8,8,8,255},matte[4]={250,250,250,255};
 if(!SDL_Init(SDL_INIT_VIDEO)){
  SDL_Quit();
  SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"offscreen");
  if(!SDL_Init(SDL_INIT_VIDEO))return 77;
 }
 if(!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE))return 77;
 window=SDL_CreateWindow("DM1 modern GPU smoke",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
 if(!window)return 77;
 context=SDL_GL_CreateContext(window);
 if(!context)return 77;
 dm1_modern_scene_init(&scene);
 for(i=3;i<8;i++)assert(dm1_modern_scene_set_cell(&scene,8,i,1,0));
 camera.x=5.5f;camera.z=5.5f;camera.previousX=5.4f;
 camera.previousZ=5.5f;camera.fieldOfViewRadians=1.1f;
 frame.width=W;frame.height=H;
 frame.hdrRgb=calloc(N*3,sizeof(float));frame.depth=calloc(N,sizeof(float));
 frame.normalXyz=calloc(N*3,sizeof(float));frame.velocityXy=calloc(N*2,sizeof(float));
 frame.materialId=calloc(N,sizeof(unsigned short));
 assert(frame.hdrRgb&&frame.depth&&frame.normalXyz&&frame.velocityXy&&frame.materialId);
 if(!dm1_modern_gl_create(&backend,W,H))return 77;
 assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
 {
  Dm1ModernMaterial original=scene.materials[0];
  uint8_t metalPixel[4]={0,0,0,255};
  float gpuBefore[N*3],cpuBefore[N*3],cpuRgb[N*3],cpuDepth[N],cpuNormal[N*3],cpuVelocity[N*2];
  uint16_t cpuIds[N];
  Dm1ModernFrame cpu={W,H,cpuRgb,cpuDepth,cpuNormal,cpuVelocity,cpuIds};
  int gpuChanged=0,cpuChanged=0;
  scene.materials[0].metallic=0.0f;
  scene.materials[0].metallicMap=(Dm1ModernTexture){metalPixel,1,1,4};
  assert(dm1_modern_gl_upload_materials(&backend,&scene));
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  assert(dm1_modern_scene_render(&scene,&camera,&cpu));
  memcpy(gpuBefore,frame.hdrRgb,sizeof(gpuBefore));memcpy(cpuBefore,cpuRgb,sizeof(cpuBefore));
  metalPixel[0]=255;
  assert(dm1_modern_gl_upload_materials(&backend,&scene));
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  assert(dm1_modern_scene_render(&scene,&camera,&cpu));
  for(int p=0;p<N;p++)if(frame.materialId[p]==0){
   float gd=0,cd=0;
   for(int c=0;c<3;c++){
    gd+=fabsf(frame.hdrRgb[p*3+c]-gpuBefore[p*3+c]);
    cd+=fabsf(cpuRgb[p*3+c]-cpuBefore[p*3+c]);
   }
   gpuChanged+=gd>0.0001f;cpuChanged+=cd>0.0001f;
  }
  assert(gpuChanged>10&&cpuChanged>10);
  scene.materials[0]=original;
  assert(dm1_modern_gl_upload_materials(&backend,&scene));
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
 }
 {
  float baseline[N*3],first[N*3],cpuRgb[N*3],cpuDepth[N],cpuNormal[N*3],cpuVelocity[N*2];
  uint16_t cpuIds[N];
  Dm1ModernFrame cpu={W,H,cpuRgb,cpuDepth,cpuNormal,cpuVelocity,cpuIds};
  int changed=0,other=0,animated=0,cpuChanged=0;
  assert(dm1_modern_scene_render(&scene,&camera,&cpu));
  float cpuBaseline[N*3];memcpy(cpuBaseline,cpuRgb,sizeof(cpuBaseline));
  memcpy(baseline,frame.hdrRgb,sizeof(baseline));
  for(int z=3;z<8;z++)for(int x=5;x<8;x++)scene.planarWater[z][x]=1;
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  assert(dm1_modern_scene_render(&scene,&camera,&cpu));
  for(int p=0;p<N;p++){
   float delta=0;
   for(int c=0;c<3;c++)delta+=fabsf(cpuRgb[3*p+c]-cpuBaseline[3*p+c]);
   if(delta>0.0001f){assert(cpuIds[p]==scene.floorMaterialId);cpuChanged++;}
  }
  memcpy(first,frame.hdrRgb,sizeof(first));
  for(int p=0;p<N;p++){
   float delta=0;
   for(int c=0;c<3;c++)delta+=fabsf(first[3*p+c]-baseline[3*p+c]);
   if(delta>0.0001f){if(frame.materialId[p]==scene.floorMaterialId)changed++;else other++;}
  }
  scene.waterTimeSeconds=1.0f;
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  for(int p=0;p<N*3;p++)animated+=fabsf(frame.hdrRgb[p]-first[p])>0.0001f;
  {
   Dm1ModernMaterial wall=scene.materials[0];
   float waterBefore[N*3];int reflectedWall=0;
   memcpy(waterBefore,frame.hdrRgb,sizeof(waterBefore));
   scene.materials[0].baseColor[0]*=4.0f;
   assert(dm1_modern_gl_upload_materials(&backend,&scene));
   assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
   for(int p=0;p<N;p++)if(frame.materialId[p]==scene.floorMaterialId){
    float delta=0;
    for(int c=0;c<3;c++)delta+=fabsf(frame.hdrRgb[3*p+c]-waterBefore[3*p+c]);
    reflectedWall+=delta>0.0001f;
   }
   assert(reflectedWall>10);
   scene.materials[0]=wall;
   assert(dm1_modern_gl_upload_materials(&backend,&scene));
  }
  printf("Planar water changed %d floor, %d other, %d animated channels\n",changed,other,animated);
  assert(changed>10&&other==0&&animated>10&&cpuChanged>10);
  memset(scene.planarWater,0,sizeof(scene.planarWater));
  scene.waterTimeSeconds=0.0f;
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
 }
 check_material_anisotropy(&backend,&scene,&camera,&frame);
 {
  /* A smooth floor can reflect the visible wall. Pixels belonging to the
   * wall remain untouched, and a reference upload cannot reuse stale depth. */
  Dm1ModernMaterial floor=scene.materials[1],wall=scene.materials[0];
  uint8_t beforeReflection[N*4],afterReflection[N*4];
  int floorChanged=0,otherChanged=0;
  scene.materials[1].roughness=0.15f;
  scene.materials[1].roughnessMap=(Dm1ModernTexture){0};
  scene.materials[0].baseColor[0]=1.0f;
  scene.materials[0].baseColor[1]=0.1f;
  assert(dm1_modern_gl_upload_materials(&backend,&scene));
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  assert(dm1_modern_gl_present_rgba8(&backend,beforeReflection,W*4,1,0,1));
  assert(dm1_modern_gl_apply_reflections_hdr(&backend,&scene,&camera,0.0f));
  assert(dm1_modern_gl_present_rgba8(&backend,afterReflection,W*4,1,0,1));
  assert(memcmp(beforeReflection,afterReflection,sizeof(beforeReflection))==0);
  assert(dm1_modern_gl_apply_reflections_hdr(&backend,&scene,&camera,0.8f));
  assert(dm1_modern_gl_present_rgba8(&backend,afterReflection,W*4,1,0,1));
  for(int pixel=0;pixel<N;pixel++){
   int changed=0;
   for(int c=0;c<3;c++)changed|=abs((int)beforeReflection[pixel*4+c]-
                                      afterReflection[pixel*4+c])>1;
   if(frame.materialId[pixel]==scene.floorMaterialId)floorChanged+=changed;
   else otherChanged+=changed;
  }
  printf("Modern SSR changed floor %d, other %d pixels\n",floorChanged,otherChanged);
  assert(floorChanged>10&&otherChanged==0);
  assert(!dm1_modern_gl_apply_reflections_hdr(&backend,&scene,&camera,0.8f));
  assert(dm1_modern_gl_temporal_resolve(&backend,0.8f,1));
  assert(dm1_modern_gl_present_rgba8(&backend,afterReflection,W*4,1,0,1));
  assert(dm1_modern_gl_upload_reference_hdr(&backend,&frame));
  assert(!dm1_modern_gl_apply_reflections_hdr(&backend,&scene,&camera,0.8f));
  scene.materials[1]=floor;scene.materials[0]=wall;
  assert(dm1_modern_gl_upload_materials(&backend,&scene));
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
 }
 {
  /* No shutter segment exists for geometry behind the previous camera.
   * The same rejection applies to offscreen motion larger than a frame. */
  Dm1ModernCamera turn=camera;
  uint8_t sharp[N*4],blurred[N*4];
  for(int mode=0;mode<3;mode++){
   turn.previousYawRadians=mode?0.0f:3.14159265f;
   turn.previousZ=mode==2?5000.0f:mode==1?15.0f:camera.z;
   assert(dm1_modern_gl_render(&backend,&scene,&turn,&frame));
   assert(dm1_modern_gl_present_effects_rgba8(&backend,sharp,W*4,1,0,100,0));
   int invalid=0,nonfinite=0;
   for(i=0;i<N;i++){
    float vx=frame.velocityXy[i*2],vy=frame.velocityXy[i*2+1];
    if(!isfinite(vx)||!isfinite(vy))nonfinite++;
    if(fabsf(vx)>W||fabsf(vy)>H)invalid++;
   }
   for(int quality=0;quality<=1;quality++){
    dm1_modern_gl_set_motion_blur_quality(&backend,quality);
    assert(dm1_modern_gl_present_effects_rgba8(&backend,blurred,W*4,1,0,100,0.8f));
    int changed=0;
    for(i=0;i<N*4;i++)changed+=abs((int)sharp[i]-blurred[i])>1;
    fprintf(stderr,"Mode %d quality %d invalid=%d nonfinite=%d changes=%d\n",
            mode,quality,invalid,nonfinite,changed);
    assert(invalid==N && !nonfinite && !changed);
   }
  }
  dm1_modern_gl_set_motion_blur_quality(&backend,0);
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
 }
 {
  uint16_t ids[N];
  uint8_t full[N*4],partial[N*4];
  Dm1ModernFrame mask={W,H,NULL,NULL,NULL,NULL,ids};
  assert(dm1_modern_gl_present_bloom_rgba8(&backend,full,W*4,1.0f,
                                             0.12f,1.0f,0.0f,0.0f,1));
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&mask));
  assert(memcmp(ids,frame.materialId,sizeof(ids))==0);
  /* Odd row length, origin at the top, both far edges included. */
  uint16_t patch[11*13];
  Dm1ModernMaterialRegion region={0,0,11,13,patch,11*13,0};
  for(int j=0;j<3;j++){
   region.x=j==2?W-11:j==1?W/2-5:0;
   region.y=j==2?H-13:j==1?H/2-3:0;
   assert(dm1_modern_gl_read_material_region(&backend,&region)&&region.valid);
   for(int y=0;y<13;y++)
    assert(!memcmp(patch+y*11,ids+(y+region.y)*W+region.x,11*sizeof(*ids)));
  }
  for(int test=0;test<7;test++){
   Dm1ModernMaterialRegion bad=region;
   if(test==0)bad.x++;
   if(test==1)bad.y++;
   if(test==2)bad.capacity--;
   if(test==3)bad.x=-1;
   if(test==4)bad.width=0;
   if(test==5)bad.height=-1;
   if(test==6)bad.ids=NULL;
   assert(!dm1_modern_gl_read_material_region(&backend,&bad)&&!bad.valid);
  }
  assert(!dm1_modern_gl_read_material_region(NULL,&region)&&!region.valid);
  assert(!dm1_modern_gl_read_material_region(&backend,NULL));
  assert(dm1_modern_gl_present_bloom_rgba8(&backend,partial,W*4,1.0f,
                                             0.12f,1.0f,0.0f,0.0f,1));
  assert(memcmp(full,partial,sizeof(full))==0);
  mask.depth=frame.depth;
  assert(!dm1_modern_gl_render(&backend,&scene,&camera,&mask));
 }
 {
  static float pixels[DM1_MODERN_ATRIUM_FLOATS];
  Dm1ModernEnvironment oldEnvironment=scene.environment;
  const Dm1ModernSpecularEnvironment *oldSpecular=scene.specularEnvironment;
  Dm1ModernSpecularEnvironment specular={0};
  Dm1ModernFrame reference={W,H,calloc(N*3,sizeof(float)),calloc(N,sizeof(float)),
      calloc(N*3,sizeof(float)),calloc(N*2,sizeof(float)),calloc(N,sizeof(uint16_t))};
  double error=0.0;int samples=0;
  assert(reference.hdrRgb&&reference.depth&&reference.normalXyz&&
         reference.velocityXy&&reference.materialId);
  assert(dm1_modern_hdri_make_cellar(pixels,DM1_MODERN_ATRIUM_FLOATS,&scene.environment));
  assert(dm1_modern_specular_environment_build(&specular,&scene.environment,
                                                scene.environmentColor));
  scene.specularEnvironment=&specular;
  assert(dm1_modern_gl_upload_materials(&backend,&scene));
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  assert(dm1_modern_scene_render(&scene,&camera,&reference));
  for(int pixel=0;pixel<N;pixel++){
   if(frame.materialId[pixel]!=reference.materialId[pixel])continue;
   ++samples;
   for(int c=0;c<3;c++)
    error+=fabs((double)frame.hdrRgb[pixel*3+c]-reference.hdrRgb[pixel*3+c]);
  }
  printf("Built-in cellar CPU/GPU HDR MAE %.4f over %d pixels\n",error/(samples*3),samples);
  assert(samples>N/2&&error/(samples*3)<0.1);
  scene.environment=oldEnvironment;scene.specularEnvironment=oldSpecular;
  dm1_modern_specular_environment_destroy(&specular);
  free(reference.hdrRgb);free(reference.depth);free(reference.normalXyz);
  free(reference.velocityXy);free(reference.materialId);
  assert(dm1_modern_gl_upload_materials(&backend,&scene));
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
 }
 {
  Dm1ModernCamera saved=camera;
  uint8_t plain[N*4],blur[N*4];
  int jitterPixels=0,maxError=0;
  camera.previousX=camera.x;camera.previousZ=camera.z;
  camera.previousYawRadians=camera.yawRadians;
  camera.previousJitterX=camera.previousJitterY=0.0f;
  camera.jitterX=2.0f;camera.jitterY=-1.0f;
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  for(int pixel=0;pixel<N;pixel++)
   jitterPixels+=fabsf(frame.velocityXy[pixel*2]-2.0f)<0.02f;
  assert(dm1_modern_gl_present_rgba8(&backend,plain,W*4,1.0f,0.0f,1.0f));
  assert(dm1_modern_gl_present_effects_rgba8(&backend,blur,W*4,1.0f,0.0f,1.0f,1.0f));
  for(int i=0;i<N*4;i++){
   int error=abs((int)plain[i]-(int)blur[i]);
   if(error>maxError)maxError=error;
  }
  printf("Static camera jitter blur max error %d, jitter pixels %d\n",maxError,jitterPixels);
  assert(jitterPixels>N/2&&maxError<=1);
  camera=saved;
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
 }
 {
  float *beforeHdr=malloc(N*3*sizeof(float));
  uint16_t *beforeMaterial=malloc(N*sizeof(uint16_t));
  uint64_t start=SDL_GetTicksNS();
  int repeat;
  assert(beforeHdr&&beforeMaterial);
  memcpy(beforeHdr,frame.hdrRgb,N*3*sizeof(float));
  memcpy(beforeMaterial,frame.materialId,N*sizeof(uint16_t));
  for(repeat=0;repeat<4;repeat++)
   assert(dm1_modern_gl_upload_materials(&backend,&scene));
  printf("Modern material upload warm %.3f ms/upload\n",
         (SDL_GetTicksNS()-start)/4e6);
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  assert(!memcmp(beforeHdr,frame.hdrRgb,N*3*sizeof(float)));
  assert(!memcmp(beforeMaterial,frame.materialId,N*sizeof(uint16_t)));
  free(beforeHdr);free(beforeMaterial);
 }
 {
  uint8_t raw[N*4],resolved[N*4];
  int changed=0,boundary=0;
  camera.previousX=camera.x;camera.previousZ=camera.z;
  camera.previousYawRadians=camera.yawRadians;
  dm1_modern_gl_temporal_reset(&backend);
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  assert(dm1_modern_gl_temporal_resolve(&backend,0.9f,1));
  assert(dm1_modern_scene_set_cell(&scene,8,5,1,2));
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  assert(dm1_modern_gl_present_rgba8(&backend,raw,W*4,1.0f,0.0f,1.0f));
  assert(dm1_modern_gl_temporal_resolve(&backend,0.9f,0));
  assert(dm1_modern_gl_present_rgba8(&backend,resolved,W*4,1.0f,0.0f,1.0f));
  for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){
   size_t pixel=(size_t)y*W+x;
   if(frame.materialId[pixel]!=2)continue;
   changed++;
   if(frame.materialId[pixel-1]==0||frame.materialId[pixel+1]==0)boundary++;
   assert(!memcmp(raw+pixel*4,resolved+pixel*4,4));
  }
  assert(changed>100&&boundary>10);
  printf("Modern TAA material swap %d current pixels, %d edge pixels: stale history rejected\n",
         changed,boundary);
  assert(dm1_modern_scene_set_cell(&scene,8,5,1,0));
  dm1_modern_gl_temporal_reset(&backend);
  camera.previousX=5.4f;
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
 }
 {
  Dm1ModernCamera savedCamera=camera;
  Dm1ModernTemporalHistory history={0};
  float *scratch=calloc(N*3,sizeof(float));
  uint8_t cpu[N*4],gpu[N*4];
  int fractional=0;
  double error=0.0,edgeError=0.0;
  history.width=W;history.height=H;
  history.hdrRgb=calloc(N*3,sizeof(float));
  history.depth=calloc(N,sizeof(float));
  history.normalXyz=calloc(N*3,sizeof(float));
  history.materialId=calloc(N,sizeof(uint16_t));
  assert(scratch&&history.hdrRgb&&history.depth&&history.normalXyz&&history.materialId);
  dm1_modern_gl_temporal_reset(&backend);
  camera.previousX=camera.x;camera.previousZ=camera.z;
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  assert(dm1_modern_gl_temporal_resolve(&backend,0.8f,1));
  assert(dm1_modern_temporal_resolve(&frame,&history,scratch,0.8f));
  camera.previousX=camera.x;camera.x+=0.0125f;
  camera.previousJitterY=camera.jitterY;camera.jitterY+=0.25f;
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  for(int pixel=0;pixel<N;pixel++)
   if(fabsf(frame.velocityXy[pixel*2])>0.05f&&
      fabsf(frame.velocityXy[pixel*2])<0.45f)fractional++;
  assert(dm1_modern_gl_temporal_resolve(&backend,0.8f,0));
  assert(dm1_modern_gl_present_rgba8(&backend,gpu,W*4,1.0f,0.0f,1.0f));
  assert(dm1_modern_temporal_resolve(&frame,&history,scratch,0.8f));
  assert(dm1_modern_tonemap_rgba8(&frame,cpu,W*4,1.0f));
  /* The GPU clamps neighbour addresses while the CPU skips out-of-bounds
   * samples. Compare the perimeter separately, including the corners. */
  for(int pixel=0;pixel<N;pixel++)for(int channel=0;channel<3;channel++){
   double delta=fabs((double)cpu[pixel*4+channel]-gpu[pixel*4+channel]);
   error+=delta;
   if(pixel<W||pixel>=N-W||pixel%W==0||pixel%W==W-1)edgeError+=delta;
  }
  error/=N*3;
  edgeError/=(2*W+2*H-4)*3;
  printf("Modern subpixel TAA GPU/CPU LDR MAE %.3f, edge MAE %.3f, fractional pixels %d\n",
         error,edgeError,fractional);
  assert(fractional>100&&error<2.0&&edgeError<2.0);
  free(scratch);free(history.hdrRgb);free(history.depth);
  free(history.normalXyz);free(history.materialId);
  dm1_modern_gl_temporal_reset(&backend);
  camera=savedCamera;
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
 }
 {
  Dm1ModernFrame reference={0};
  int mismatch=0,compared=0;
  float error=0.0f,colorError=0.0f;
  reference.width=W;reference.height=H;
  reference.hdrRgb=calloc(N*3,sizeof(float));reference.depth=calloc(N,sizeof(float));
  reference.normalXyz=calloc(N*3,sizeof(float));
  reference.velocityXy=calloc(N*2,sizeof(float));
  reference.materialId=calloc(N,sizeof(uint16_t));
  assert(reference.hdrRgb&&reference.depth&&reference.normalXyz&&
         reference.velocityXy&&reference.materialId);
  assert(dm1_modern_scene_render(&scene,&camera,&reference));
  for(i=0;i<N;i++){
   mismatch+=reference.materialId[i]!=frame.materialId[i];
   if(reference.materialId[i]==frame.materialId[i]&&reference.depth[i]<30.0f){
    error+=fabsf(reference.depth[i]-frame.depth[i]);compared++;
    colorError+=fabsf(reference.hdrRgb[i*3]-frame.hdrRgb[i*3]);
    colorError+=fabsf(reference.hdrRgb[i*3+1]-frame.hdrRgb[i*3+1]);
    colorError+=fabsf(reference.hdrRgb[i*3+2]-frame.hdrRgb[i*3+2]);
   }
  }
  assert(mismatch<N/100&&compared>N/2&&error/compared<0.03f);
  assert(colorError/(compared*3)<0.012f);
  free(reference.hdrRgb);free(reference.depth);free(reference.normalXyz);
  free(reference.velocityXy);free(reference.materialId);
 }
 {
  Dm1ModernFrame reference={0};
  size_t center=(H/2)*W+W/2;
  reference.width=W;reference.height=H;
  reference.hdrRgb=calloc(N*3,sizeof(float));reference.depth=calloc(N,sizeof(float));
  reference.normalXyz=calloc(N*3,sizeof(float));
  reference.velocityXy=calloc(N*2,sizeof(float));
  reference.materialId=calloc(N,sizeof(uint16_t));
  assert(reference.hdrRgb&&reference.depth&&reference.normalXyz&&
         reference.velocityXy&&reference.materialId);
  assert(dm1_modern_scene_set_cell(&scene,1,3,1,0));
  assert(dm1_modern_scene_set_cell(&scene,2,3,1,0));
  camera.x=1.5f;camera.z=3.5f;
  assert(dm1_modern_scene_render(&scene,&camera,&reference));
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  assert(fabsf(reference.depth[center]-0.5f)<0.01f);
  assert(fabsf(reference.depth[center]-frame.depth[center])<0.01f);
  assert(fabsf(reference.hdrRgb[center*3]-frame.hdrRgb[center*3])<0.01f);
  assert(reference.normalXyz[center*3]<-0.8f&&frame.normalXyz[center*3]<-0.8f);
  assert(dm1_modern_scene_set_cell(&scene,1,3,0,0));
  assert(dm1_modern_scene_set_cell(&scene,2,3,0,0));
  camera.x=5.5f;camera.z=5.5f;
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  free(reference.hdrRgb);free(reference.depth);free(reference.normalXyz);
  free(reference.velocityXy);free(reference.materialId);
 }
 for(i=0;i<N;i++){
  assert(isfinite(frame.hdrRgb[i*3])&&isfinite(frame.depth[i]));
  sawWall|=frame.materialId[i]==0&&frame.depth[i]<30.0f;
  sawFloor|=frame.materialId[i]==1&&frame.depth[i]<30.0f;
  sawVelocity|=fabsf(frame.velocityXy[i*2])>0.01f&&frame.depth[i]<30.0f;
  sawNormal|=fabsf(frame.normalXyz[i*3])+fabsf(frame.normalXyz[i*3+1])+
             fabsf(frame.normalXyz[i*3+2])>0.5f;
 }
 assert(sawWall&&sawFloor&&sawVelocity&&sawNormal);
 {
  Dm1ModernFrame reference={0};
  float error=0.0f;
  reference.width=W;reference.height=H;
  reference.hdrRgb=calloc(N*3,sizeof(float));reference.depth=calloc(N,sizeof(float));
  reference.normalXyz=calloc(N*3,sizeof(float));
  reference.velocityXy=calloc(N*2,sizeof(float));
  reference.materialId=calloc(N,sizeof(uint16_t));
  assert(reference.hdrRgb&&reference.depth&&reference.normalXyz&&
         reference.velocityXy&&reference.materialId);
  scene.atmosphere.density=0.12f;
  scene.atmosphere.heightFalloff=1.3f;
  scene.atmosphere.maxOpacity=1.0f; /* Renderer caps to preserve clues. */
  scene.atmosphere.color[0]=0.22f;
  scene.atmosphere.color[1]=0.26f;
  scene.atmosphere.color[2]=0.31f;
  assert(dm1_modern_scene_render(&scene,&camera,&reference));
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  for(i=0;i<N*3;i++)error+=fabsf(reference.hdrRgb[i]-frame.hdrRgb[i]);
  assert(error/(N*3)<0.015f);
  scene.atmosphere.density=0.0f;
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  free(reference.hdrRgb);free(reference.depth);free(reference.normalXyz);
  free(reference.velocityXy);free(reference.materialId);
 }
 {
  Dm1ModernExposure exposure={0};
  Dm1ModernExposureSettings exposureSettings={0.18f,0.25f,4.0f,4.0f};
  unsigned char ldr[N*4];
  assert(dm1_modern_exposure_update(&frame,&exposure,&exposureSettings,1.0f/60.0f));
  assert(exposure.valid&&isfinite(exposure.value));
  assert(dm1_modern_tonemap_rgba8(&frame,ldr,W*4,exposure.value));
  dm1_modern_exposure_reset(&exposure);
  assert(!exposure.valid);
 }
 history.width=W;history.height=H;
 history.hdrRgb=calloc(N*3,sizeof(float));history.depth=calloc(N,sizeof(float));
 history.normalXyz=calloc(N*3,sizeof(float));scratch=calloc(N*3,sizeof(float));
 assert(history.hdrRgb&&history.depth&&history.normalXyz&&scratch);
 assert(dm1_modern_temporal_resolve(&frame,&history,scratch,0.8f));
 camera.previousX=camera.x;camera.x+=0.02f;
 assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
 assert(dm1_modern_temporal_resolve(&frame,&history,scratch,0.8f));
 assert(history.valid);
 assert(frame.materialId[(H/2)*W+W/2]==0);
 before=frame.hdrRgb[((H/2)*W+W/2)*3];
 scene.materials[0].albedo=(Dm1ModernTexture){albedo,1,1,4};
 scene.materials[0].normal=(Dm1ModernTexture){normal,1,1,4};
 scene.materials[0].roughnessMap=(Dm1ModernTexture){roughness,1,1,4};
 assert(dm1_modern_gl_upload_materials(&backend,&scene));
 assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
 withAlbedo=frame.hdrRgb[((H/2)*W+W/2)*3];
 assert(fabsf(withAlbedo-before)>0.001f);
 scene.environment=(Dm1ModernEnvironment){environment,1,1,3};
 assert(dm1_modern_gl_upload_materials(&backend,&scene));
 assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
 assert(fabsf(frame.hdrRgb[((H/2)*W+W/2)*3]-withAlbedo)>0.001f);
 {
  float smoothSum=0.0f,matteSum=0.0f;
  for(i=0;i<16*8;i++)patternedEnvironment[i*3]=i%16<8?8.0f:0.1f;
  scene.environment=(Dm1ModernEnvironment){patternedEnvironment,16,8,16*3};
  scene.materials[0].metallic=1.0f;
  scene.materials[0].roughnessMap=(Dm1ModernTexture){smooth,1,1,4};
  assert(dm1_modern_gl_upload_materials(&backend,&scene));
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  for(i=0;i<N;i++)if(frame.materialId[i]==0)smoothSum+=frame.hdrRgb[i*3];
  scene.materials[0].roughnessMap=(Dm1ModernTexture){matte,1,1,4};
  assert(dm1_modern_gl_upload_materials(&backend,&scene));
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  for(i=0;i<N;i++)if(frame.materialId[i]==0)matteSum+=frame.hdrRgb[i*3];
  assert(fabsf(smoothSum-matteSum)>0.1f);
  scene.materials[0].metallic=0.0f;
 }
 beforePoint=frame.hdrRgb[((H/2)*W+W/2)*3];
 scene.pointLightPosition[0]=7.0f;
 scene.pointLightPosition[1]=0.0f;
 scene.pointLightPosition[2]=5.5f;
 scene.pointLightColor[0]=1.0f;
 scene.pointLightRadius=4.0f;
 scene.pointLightIntensity=20.0f;
 assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
 assert(frame.hdrRgb[((H/2)*W+W/2)*3]>beforePoint);
 {
  Dm1ModernFrame reference={0};
  float cpuBefore,gpuBefore,cpuAfter,gpuAfter;
  size_t pixel=(H/2)*W+W/2;
  reference.width=W;reference.height=H;
  reference.hdrRgb=calloc(N*3,sizeof(float));
  reference.depth=calloc(N,sizeof(float));
  reference.normalXyz=calloc(N*3,sizeof(float));
  reference.velocityXy=calloc(N*2,sizeof(float));
  reference.materialId=calloc(N,sizeof(uint16_t));
  assert(reference.hdrRgb&&reference.depth&&reference.normalXyz&&
         reference.velocityXy&&reference.materialId);
  scene.lightIntensity=0.0f;
  scene.materials[0].metallic=1.0f;
  assert(dm1_modern_scene_render(&scene,&camera,&reference));
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  cpuAfter=reference.hdrRgb[pixel*3];gpuAfter=frame.hdrRgb[pixel*3];
  scene.pointLightIntensity=0.0f;
  assert(dm1_modern_scene_render(&scene,&camera,&reference));
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  cpuBefore=reference.hdrRgb[pixel*3];gpuBefore=frame.hdrRgb[pixel*3];
  assert(cpuAfter>cpuBefore+0.001f&&gpuAfter>gpuBefore+0.001f);
  assert(fabsf((cpuAfter-cpuBefore)-(gpuAfter-gpuBefore))<0.03f);
  printf("Modern metallic point specular CPU %.4f GPU %.4f HDR gain\n",
         cpuAfter-cpuBefore,gpuAfter-gpuBefore);
  {
   static const uint8_t dark[4]={40,40,40,255};
   scene.materials[0].albedo=(Dm1ModernTexture){dark,1,1,4};
   assert(dm1_modern_gl_upload_materials(&backend,&scene));
   scene.pointLightIntensity=20.0f;
   assert(dm1_modern_scene_render(&scene,&camera,&reference));
   assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
   cpuAfter=reference.hdrRgb[pixel*3];gpuAfter=frame.hdrRgb[pixel*3];
   scene.pointLightIntensity=0.0f;
   assert(dm1_modern_scene_render(&scene,&camera,&reference));
   assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
   cpuBefore=reference.hdrRgb[pixel*3];gpuBefore=frame.hdrRgb[pixel*3];
   assert(cpuAfter>cpuBefore+0.001f&&gpuAfter>gpuBefore+0.001f);
   assert(fabsf((cpuAfter-cpuBefore)-(gpuAfter-gpuBefore))<0.03f);
   scene.materials[0].albedo=(Dm1ModernTexture){albedo,1,1,4};
   assert(dm1_modern_gl_upload_materials(&backend,&scene));
  }
  scene.materials[0].metallic=0.0f;
  scene.lightIntensity=3.0f;
  scene.pointLightIntensity=20.0f;
  free(reference.hdrRgb);free(reference.depth);free(reference.normalXyz);
  free(reference.velocityXy);free(reference.materialId);
 }
 {
  float shadowed[N],shadowDepth[N],litGain=0.0f;
  unsigned short shadowMaterial[N];
  scene.pointLightPosition[0]=8.5f;
  scene.pointLightPosition[2]=5.5f;
  scene.pointLightIntensity=35.0f;
  scene.pointLightRadius=7.0f;
  assert(dm1_modern_scene_set_cell(&scene,8,5,0,0));
  assert(dm1_modern_scene_set_cell(&scene,7,5,1,0));
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  for(i=0;i<N;i++){
   shadowed[i]=frame.hdrRgb[i*3];
   shadowDepth[i]=frame.depth[i];
   shadowMaterial[i]=frame.materialId[i];
  }
  assert(dm1_modern_scene_set_cell(&scene,7,5,0,0));
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  for(i=0;i<N;i++)if(frame.materialId[i]==1&&shadowMaterial[i]==1&&
                        fabsf(frame.depth[i]-shadowDepth[i])<0.001f)
   litGain+=fmaxf(0.0f,frame.hdrRgb[i*3]-shadowed[i]);
  assert(litGain>1.0f);
 }
 camera.previousX=camera.x;camera.previousZ=camera.z;
 camera.previousYawRadians=camera.yawRadians;
 camera.jitterX=0.25f;camera.jitterY=-0.25f;
 camera.previousJitterX=0.0f;camera.previousJitterY=0.0f;
 assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
 assert(fabsf(frame.velocityXy[((H/2)*W+W/2)*2]-0.25f)<0.06f);
 assert(fabsf(frame.velocityXy[((H/2)*W+W/2)*2+1]+0.25f)<0.06f);
 {
  Dm1ModernPostFx post={0};
  float *original=malloc((size_t)N*3*sizeof(float));
  enum { CUT,TURN,STILL };
  double velocity[3]={0},blur[3]={0};
  int pass,pixel;
  assert(original);
  post.motionBlurStrength=0.2f;
  camera.jitterX=camera.jitterY=0.0f;
  camera.previousJitterX=camera.previousJitterY=0.0f;
  for(pass=CUT;pass<=STILL;pass++){
   camera.previousYawRadians=camera.yawRadians+
       (pass==CUT?1.57079633f:pass==TURN?0.12f:0.0f);
   assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
   memcpy(original,frame.hdrRgb,(size_t)N*3*sizeof(float));
   for(pixel=0;pixel<N;pixel++)if(frame.depth[pixel]<6.0f){
    double magnitude=fabs(frame.velocityXy[pixel*2])+fabs(frame.velocityXy[pixel*2+1]);
    velocity[pass]=fmax(velocity[pass],magnitude);
   }
   assert(dm1_modern_postprocess(&frame,scratch,&post));
   for(pixel=0;pixel<N*3;pixel++)
    blur[pass]+=fabs(frame.hdrRgb[pixel]-original[pixel]);
  }
  /* A previous projection outside the view must not smear a camera cut.
   * In-frustum movement still needs a visible shutter response. */
  assert(velocity[CUT]>W&&velocity[STILL]<0.1&&velocity[TURN]>1.0);
  assert(fabs(blur[CUT]-blur[STILL])<0.01&&blur[TURN]>blur[STILL]+0.1);
  free(original);
 }
 {
  /* Use exact half-float values on the live depth and normal buffers.
   * Include the four corners to check the clipped bloom taps. */
  static uint8_t cpu[N*4],gpu[N*4];
  for(int mode=0;mode<4;mode++){
   Dm1ModernPostFx post={0};
   post.contactAoStrength=mode==0?0.0f:0.5f;
   post.bloomStrength=mode==1?0.0f:0.25f;
   post.bloomThreshold=1.0f;
   post.gaussianBloom=mode==3;
   for(int y=0;y<H;y++)for(int x=0;x<W;x++){
    int bright=(x==0 || x==W-1) && (y==0 || y==H-1);
    for(int c=0;c<3;c++)frame.hdrRgb[(y*W+x)*3+c]=
        (bright || (x+y)%11==0)?2.0f:0.125f;
   }
   assert(dm1_modern_gl_upload_reference_hdr(&backend,&frame));
   assert(dm1_modern_gl_present_bloom_rgba8(&backend,gpu,W*4,1.0f,
       post.bloomStrength,post.bloomThreshold,0.0f,post.contactAoStrength,
       post.gaussianBloom));
   assert(dm1_modern_postprocess(&frame,scratch,&post));
   assert(dm1_modern_tonemap_rgba8(&frame,cpu,W*4,1.0f));
   for(int k=0;k<N*4;k++)assert(abs((int)gpu[k]-cpu[k])<=1);
  }
  /* Keep the live depth attachment and replace only HDR color. */
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  Dm1ModernPostFx dof={0};
  dof.dofFocusDistance=0.25f;dof.dofAperture=12.0f;
  for(int y=0;y<H;y++)for(int x=0;x<W;x++)for(int c=0;c<3;c++)
   frame.hdrRgb[(y*W+x)*3+c]=((x/3+y/3)&1)?1.0f:0.125f;
  assert(dm1_modern_gl_upload_reference_hdr(&backend,&frame));
  assert(dm1_modern_gl_present_dof_rgba8(&backend,gpu,W*4,1.0f,
      0.0f,1.0f,0.0f,0.0f,0,dof.dofFocusDistance,dof.dofAperture));
  assert(dm1_modern_postprocess(&frame,scratch,&dof));
  assert(dm1_modern_tonemap_rgba8(&frame,cpu,W*4,1.0f));
  for(int k=0;k<N*4;k++)assert(abs((int)gpu[k]-cpu[k])<=2);
 }
 {
  Dm1ModernFrame reference={0};
  Dm1ModernPrimitive p={0};
  static const uint8_t sprite[4]={180,80,40,255};
  static const uint8_t transparent[4]={180,80,40,0};
  size_t center=(H/2)*W+W/2;
  float opaqueColor,opaqueVelocity;
  reference.width=W;reference.height=H;
  reference.hdrRgb=calloc(N*3,sizeof(float));reference.depth=calloc(N,sizeof(float));
  reference.normalXyz=calloc(N*3,sizeof(float));
  reference.velocityXy=calloc(N*2,sizeof(float));
  reference.materialId=calloc(N,sizeof(uint16_t));
  assert(reference.hdrRgb&&reference.depth&&reference.normalXyz&&
         reference.velocityXy&&reference.materialId);
  dm1_modern_scene_init(&scene);
  assert(dm1_modern_scene_set_cell(&scene,8,5,1,2));
  scene.sourceClass[5][8]=4;
  camera=(Dm1ModernCamera){0};camera.x=5.5f;camera.z=5.5f;
  camera.previousX=5.5f;camera.previousZ=5.5f;
  camera.fieldOfViewRadians=1.1f;
  assert(dm1_modern_scene_render(&scene,&camera,&reference));
  assert(dm1_modern_gl_upload_materials(&backend,&scene));
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  assert(reference.materialId[center]==2&&frame.materialId[center]==2);
  assert(fabsf(reference.depth[center]-frame.depth[center])<0.03f);
  {
   int mismatches=0,shared=0;
   float depthError=0.0f;
   for(i=0;i<N;i++){
    mismatches+=reference.materialId[i]!=frame.materialId[i];
    if(reference.materialId[i]==frame.materialId[i]&&reference.depth[i]<30.0f&&
       frame.depth[i]<30.0f){
     depthError+=fabsf(reference.depth[i]-frame.depth[i]);shared++;
    }
   }
   assert(mismatches<N/50&&shared>N/2&&depthError/shared<0.03f);
  }
  dm1_modern_scene_init(&scene);
  assert(dm1_modern_scene_set_cell(&scene,1,2,1,2));
  scene.sourceClass[2][1]=4;
  camera.x=1.5f;camera.z=3.5f;camera.yawRadians=-1.57079633f;
  camera.previousX=camera.x;camera.previousZ=camera.z;
  camera.previousYawRadians=camera.yawRadians;
  assert(dm1_modern_scene_render(&scene,&camera,&reference));
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  {
   int mismatches=0,shared=0;
   float depthError=0.0f;
   for(i=0;i<N;i++){
    mismatches+=reference.materialId[i]!=frame.materialId[i];
    if(reference.materialId[i]==frame.materialId[i]&&reference.depth[i]<30.0f&&
       frame.depth[i]<30.0f){
     depthError+=fabsf(reference.depth[i]-frame.depth[i]);shared++;
    }
   }
   assert(mismatches<N/100&&shared>N/2&&depthError/shared<0.03f);
  }
  /* PC34 map0 party (1,3,N): inactive teleporter under the party, door at
   * (1,2), and adjacent solid side walls. Near wall depth must win over the
   * door slab where the ray crosses the side cell before the door center. */
  dm1_modern_scene_init(&scene);
  for(int z=1;z<=4;z++)for(int x=0;x<=3;x++){
   int open=x==1&&z>=3;
   if(!dm1_modern_scene_set_cell(&scene,x,z,!open,
                                 x==1&&z==2?3:0))return 52;
   scene.sourceClass[z][x]=(uint8_t)(x==1&&z==2?4:open?1:0);
  }
  if(!dm1_modern_scene_render(&scene,&camera,&reference))return 53;
  if(!dm1_modern_gl_render(&backend,&scene,&camera,&frame))return 55;
  {
   int mismatches=0,shared=0;double depthError=0.0;
   for(i=0;i<N;i++){
    mismatches+=reference.materialId[i]!=frame.materialId[i];
    if(reference.materialId[i]==frame.materialId[i]&&reference.depth[i]<30.0f&&
       frame.depth[i]<30.0f){
     depthError+=fabsf(reference.depth[i]-frame.depth[i]);shared++;
    }
   }
   printf("PC34 near door depth shared %d, mean %.4f, material mismatches %d/%d\n",
          shared,shared?depthError/shared:0.0,mismatches,N);
   if(shared<N/2||depthError/shared>0.04||mismatches>N/20)return 54;
  }
  dm1_modern_scene_init(&scene);
  assert(dm1_modern_scene_set_cell(&scene,8,5,1,2));
  scene.sourceClass[5][8]=4;
  camera.x=5.5f;camera.z=5.5f;camera.yawRadians=0.0f;
  camera.previousX=camera.x;camera.previousZ=camera.z;
  camera.previousYawRadians=camera.yawRadians;
  p.kind=DM1_MODERN_CREATURE;p.x=6.5f;p.z=5.5f;
  p.previousX=6.5f;p.previousZ=5.6f;
  p.width=0.5f;p.height=0.8f;p.materialId=3;
  p.sprite=(Dm1ModernTexture){sprite,1,1,4};
  assert(dm1_modern_scene_add_primitive(&scene,&p));
  assert(dm1_modern_scene_render(&scene,&camera,&reference));
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  assert(reference.materialId[center]==3&&frame.materialId[center]==3);
  assert(fabsf(reference.depth[center]-frame.depth[center])<0.03f);
  assert(frame.normalXyz[center*3]<-0.8f);
  opaqueColor=frame.hdrRgb[center*3];
  opaqueVelocity=frame.velocityXy[center*2];
  assert(opaqueVelocity<0.0f&&reference.velocityXy[center*2]<0.0f);
  {
   uint8_t mutableSprite[4];
   memcpy(mutableSprite,sprite,sizeof(mutableSprite));
   scene.primitives[0].sprite=(Dm1ModernTexture){mutableSprite,1,1,4};
   assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
   assert(frame.materialId[center]==3);
   assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
   assert(frame.materialId[center]==3);
   mutableSprite[3]=0;
   assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
   assert(frame.materialId[center]==2);
   mutableSprite[3]=255;
   assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
   assert(frame.materialId[center]==3);
   scene.primitives[0].sprite=(Dm1ModernTexture){sprite,1,1,4};
  }
  scene.primitives[0].sourceCreatureType=1; /* ReDMCSB swamp slime. */
  {
   int meshPixels=0;
   float nearest=30.0f,farthest=0.0f,lowNormal=1.0f,highNormal=-1.0f;
   float normalBefore[N*3],hdrBefore[N*3],depthBefore[N];
   uint16_t materialBefore[N];
   float normalDelta=0.0f,hdrDelta=0.0f;
   assert(scene.creatureMeshDetailStrength==0.0f);
   assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
   memcpy(normalBefore,frame.normalXyz,sizeof(normalBefore));
   memcpy(hdrBefore,frame.hdrRgb,sizeof(hdrBefore));
   memcpy(depthBefore,frame.depth,sizeof(depthBefore));
   memcpy(materialBefore,frame.materialId,sizeof(materialBefore));
   for(i=0;i<N;i++)if(frame.materialId[i]==3){
    meshPixels++;
    nearest=fminf(nearest,frame.depth[i]);farthest=fmaxf(farthest,frame.depth[i]);
    lowNormal=fminf(lowNormal,frame.normalXyz[i*3]);
    highNormal=fmaxf(highNormal,frame.normalXyz[i*3]);
   }
   assert(meshPixels>20&&nearest<1.0f&&farthest>nearest+0.01f);
   assert(highNormal-lowNormal>0.1f);
   scene.creatureMeshDetailStrength=0.8f;
   assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
   for(i=0;i<N;i++){
    assert(materialBefore[i]==frame.materialId[i]);
    assert(fabsf(depthBefore[i]-frame.depth[i])<0.0001f);
    if(frame.materialId[i]==3){
     normalDelta+=fabsf(normalBefore[i*3]-frame.normalXyz[i*3]);
     hdrDelta+=fabsf(hdrBefore[i*3]-frame.hdrRgb[i*3]);
    }
   }
   assert(normalDelta/meshPixels>0.001f&&hdrDelta/meshPixels>0.00001f);
   scene.creatureMeshDetailStrength=0.0f;
  }
  scene.primitives[0].sourceCreatureType=0; /* Other types retain billboard fallback. */
  scene.primitives[0].sprite=(Dm1ModernTexture){transparent,1,1,4};
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  assert(frame.materialId[center]==2&&fabsf(frame.hdrRgb[center*3]-opaqueColor)>0.0001f);
  for(i=DM1_MODERN_ITEM;i<=DM1_MODERN_PROJECTILE;i++){
   scene.primitives[0].kind=(Dm1ModernPrimitiveKind)i;
   scene.primitives[0].materialId=(uint8_t)(i+2);
   scene.primitives[0].sprite=(Dm1ModernTexture){sprite,1,1,4};
   assert(dm1_modern_scene_render(&scene,&camera,&reference));
   assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
   assert(reference.materialId[center]==i+2&&frame.materialId[center]==i+2);
   assert(fabsf(reference.depth[center]-frame.depth[center])<0.03f);
  }
  {
   static const uint8_t blackSprite[4]={0,0,0,255};
   scene.primitives[0].kind=DM1_MODERN_ITEM;
   scene.primitives[0].materialId=6;
   scene.primitives[0].sprite=(Dm1ModernTexture){blackSprite,1,1,4};
   assert(dm1_modern_scene_render(&scene,&camera,&reference));
   assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
   assert(reference.materialId[center]==6&&frame.materialId[center]==6);
   /* A black dielectric sprite still reflects its environment. */
   assert(reference.hdrRgb[center*3]>0.0001f);
   assert(frame.hdrRgb[center*3]>0.0001f);
   assert(fabsf(reference.hdrRgb[center*3]-frame.hdrRgb[center*3])<0.02f);
   {
    clock_t start;
    int warm;
    for(warm=0;warm<4;warm++)assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
    start=clock();
    for(warm=0;warm<30;warm++)assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
    printf("Modern sprite PBR GPU warm render/readback %.3f ms\n",
           (double)(clock()-start)*1000.0/(CLOCKS_PER_SEC*30.0));
   }
  }
  {
   int matched=0;
   double error=0.0,minimum=1e9,maximum=-1e9;
   uint64_t start;
   camera.previousYawRadians=0.12f;
   scene.primitives[0].previousX=6.4f;
   scene.primitives[0].previousZ=5.6f;
   scene.primitives[0].sprite=(Dm1ModernTexture){sprite,1,1,4};
   for(i=DM1_MODERN_CREATURE;i<=DM1_MODERN_PROJECTILE+1;i++){
    int classMatched=0;
    double classError=0.0;
    int material=i+2;
    scene.primitives[0].kind=i<=DM1_MODERN_PROJECTILE?
        (Dm1ModernPrimitiveKind)i:DM1_MODERN_ITEM;
    scene.primitives[0].materialId=(uint8_t)material;
    assert(dm1_modern_scene_render(&scene,&camera,&reference));
    assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
    for(size_t pixel=0;pixel<N;pixel++)
     if(frame.materialId[pixel]==material&&reference.materialId[pixel]==material){
      float vx=reference.velocityXy[pixel*2];
      double delta=fabsf(vx-frame.velocityXy[pixel*2])+
          fabsf(reference.velocityXy[pixel*2+1]-frame.velocityXy[pixel*2+1]);
      error+=delta;classError+=delta;
      if(vx<minimum)minimum=vx;
      if(vx>maximum)maximum=vx;
      matched++;classMatched++;
     }
    assert(classMatched>20&&classError/(classMatched*2)<0.15);
   }
   assert(matched>60&&maximum-minimum>0.5&&error/(matched*2)<0.15);
   printf("Modern turning sprite velocity CPU/GPU MAE %.4f px, span %.2f px over %d samples\n",
          error/(matched*2),maximum-minimum,matched);
   start=SDL_GetTicksNS();
   for(i=0;i<30;i++)assert(dm1_modern_scene_render(&scene,&camera,&reference));
   printf("Modern moving sprite CPU warm render %.3f ms/frame\n",
          (SDL_GetTicksNS()-start)/30e6);
   start=SDL_GetTicksNS();
   for(i=0;i<30;i++)assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
   printf("Modern moving sprite GPU warm render/readback %.3f ms/frame\n",
          (SDL_GetTicksNS()-start)/30e6);
   {
    Dm1ModernPostFx post={0};
    uint8_t cpuLdr[N*4],gpuLdr[N*4];
    double ldrError=0.0,depthEdgeError=0.0;
    int depthEdges=0;
    post.motionBlurStrength=0.8f;post.bloomThreshold=100.0f;
    assert(dm1_modern_scene_render(&scene,&camera,&reference));
    assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
    assert(dm1_modern_postprocess(&reference,scratch,&post));
    assert(dm1_modern_tonemap_rgba8(&reference,cpuLdr,W*4,1.0f));
    assert(dm1_modern_gl_present_effects_rgba8(&backend,gpuLdr,W*4,
                                               1.0f,0.0f,100.0f,0.8f));
    for(size_t channel=0;channel<N*4;channel++)
     ldrError+=abs((int)cpuLdr[channel]-(int)gpuLdr[channel]);
    for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){
     size_t pixel=(size_t)y*W+x,neighbor=pixel+1;
     if(frame.materialId[pixel]!=frame.materialId[neighbor]||
        fabsf(frame.depth[pixel]-frame.depth[neighbor])<0.5f)continue;
     depthEdges++;
     for(int channel=0;channel<3;channel++)
      depthEdgeError+=abs((int)cpuLdr[pixel*4+channel]-
                          (int)gpuLdr[pixel*4+channel]);
    }
    assert(ldrError/(N*4)<8.0);
    assert(depthEdges>20&&depthEdgeError/(depthEdges*3)<3.0);
    printf("Modern moving sprite blur CPU/GPU LDR MAE %.3f/255\n",
           ldrError/(N*4));
    printf("Modern same-material depth edges %d blur LDR MAE %.3f/255\n",
           depthEdges,depthEdgeError/(depthEdges*3));
    post.motionBlurQuality=1;
    dm1_modern_gl_set_motion_blur_quality(&backend,1);
    assert(dm1_modern_scene_render(&scene,&camera,&reference));
    assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
    assert(dm1_modern_postprocess(&reference,scratch,&post));
    assert(dm1_modern_tonemap_rgba8(&reference,cpuLdr,W*4,1.0f));
    assert(dm1_modern_gl_present_effects_rgba8(&backend,gpuLdr,W*4,
                                               1.0f,0.0f,100.0f,0.8f));
    ldrError=0.0;
    for(size_t channel=0;channel<N*4;channel++)
     ldrError+=abs((int)cpuLdr[channel]-(int)gpuLdr[channel]);
    printf("Modern moving sprite subpixel blur CPU/GPU LDR MAE %.3f/255\n",
           ldrError/(N*4));
    assert(ldrError/(N*4)<8.0);
    dm1_modern_gl_set_motion_blur_quality(&backend,0);
    start=SDL_GetTicksNS();
    for(i=0;i<30;i++)assert(dm1_modern_gl_present_effects_rgba8(
        &backend,gpuLdr,W*4,1.0f,0.0f,100.0f,0.8f));
    printf("Modern moving sprite GPU blur warm %.3f ms/frame\n",
           (SDL_GetTicksNS()-start)/30e6);
   }
  }
  free(reference.hdrRgb);free(reference.depth);free(reference.normalXyz);
  free(reference.velocityXy);free(reference.materialId);
 }
 check_air_shadow(&backend,&frame);
 {
  /* Exercise the packed canopy grid even when the point light is off. */
  Dm1ModernCanopy saved=scene.canopy;
  float closed=0.0f,opened=0.0f;
  scene.pointLightIntensity=0.0f;
  scene.canopy.enabled=1;scene.canopy.originX=-32.0f;scene.canopy.originZ=-32.0f;
  scene.canopy.cellSize=4.0f;scene.canopy.height=2.0f;
  memset(scene.canopy.transmission,0,sizeof(scene.canopy.transmission));
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  for(int pixel=0;pixel<N*3;pixel++)closed+=frame.hdrRgb[pixel];
  memset(scene.canopy.transmission,255,sizeof(scene.canopy.transmission));
  assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
  for(int pixel=0;pixel<N*3;pixel++)opened+=frame.hdrRgb[pixel];
  assert(opened>closed+1.0f);
  scene.canopy=saved;
 }
 check_sunlight(&backend,&frame);
 check_sun_surfaces(&backend,&frame);
 check_sun_grate(&backend,&frame);
 dm1_modern_gl_destroy(&backend);
 free(history.hdrRgb);free(history.depth);free(history.normalXyz);free(scratch);
 free(frame.hdrRgb);free(frame.depth);free(frame.normalXyz);
 free(frame.velocityXy);free(frame.materialId);
 SDL_GL_DestroyContext(context);SDL_DestroyWindow(window);SDL_Quit();
 return 0;
}
