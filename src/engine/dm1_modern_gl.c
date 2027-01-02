#include "dm1_modern_source_edges.h"
#include "dm1_modern_item_mesh.h"
#include "dm1_modern_stage.h"
#include "dm1_modern_gl.h"
#include "dm1_modern_body_place.h"
#include "dm1_modern_door_bitmap.h"
#include "csb_v22_mummy_mesh.h"
#include "dm1_modern_mummy_mesh.h"
#include "dm1_modern_creature_transform.h"
#include "dm1_modern_longitude.h"
#include "dm1_modern_sunlight.h"
#include "dm1_modern_environment_sample.h"
#include "dm1_modern_contact_footprint.h"
#include "dm1_modern_skin_detail.h"
#include "dm1_modern_caban.h"
#include "dm1_modern_creature_skin.h"
#include "dm1_modern_fittings.h"
#include "dm1_modern_creature_sculpt.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>
#include <SDL3/SDL_opengl_glext.h>
#include <limits.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef void (APIENTRY GlGenTexturesProc)(GLsizei,GLuint *);
typedef void (APIENTRY GlBindTextureProc)(GLenum,GLuint);
typedef void (APIENTRY GlTexImage2DProc)(GLenum,GLint,GLint,GLsizei,GLsizei,GLint,GLenum,GLenum,const void *);
typedef void (APIENTRY GlTexSubImage2DProc)(GLenum,GLint,GLint,GLint,GLsizei,GLsizei,GLenum,GLenum,const void *);
typedef void (APIENTRY GlCopyTexSubImage2DProc)(GLenum,GLint,GLint,GLint,GLint,GLint,GLsizei,GLsizei);
typedef void (APIENTRY GlTexParameteriProc)(GLenum,GLenum,GLint);
typedef void (APIENTRY GlTexParameterfProc)(GLenum,GLenum,GLfloat);
typedef void (APIENTRY GlGetFloatvProc)(GLenum,GLfloat *);
typedef void (APIENTRY GlDeleteTexturesProc)(GLsizei,const GLuint *);
typedef void (APIENTRY GlReadPixelsProc)(GLint,GLint,GLsizei,GLsizei,GLenum,GLenum,void *);
typedef void (APIENTRY GlReadBufferProc)(GLenum);
typedef GLenum (APIENTRY GlGetErrorProc)(void);
typedef void (APIENTRY GlPixelStoreiProc)(GLenum,GLint);
typedef void (APIENTRY GlViewportProc)(GLint,GLint,GLsizei,GLsizei);
typedef void (APIENTRY GlEnableProc)(GLenum);
typedef void (APIENTRY GlDisableProc)(GLenum);
typedef void (APIENTRY GlDepthFuncProc)(GLenum);
typedef void (APIENTRY GlPolygonOffsetProc)(GLfloat,GLfloat);
typedef void (APIENTRY GlDrawArraysProc)(GLenum,GLint,GLsizei);

typedef struct GlApi {
 PFNGLCREATESHADERPROC CreateShader;
 PFNGLSHADERSOURCEPROC ShaderSource;
 PFNGLCOMPILESHADERPROC CompileShader;
 PFNGLGETSHADERIVPROC GetShaderiv;
 PFNGLGETSHADERINFOLOGPROC GetShaderInfoLog;
 PFNGLDELETESHADERPROC DeleteShader;
 PFNGLCREATEPROGRAMPROC CreateProgram;
 PFNGLATTACHSHADERPROC AttachShader;
 PFNGLLINKPROGRAMPROC LinkProgram;
 PFNGLGETPROGRAMIVPROC GetProgramiv;
 PFNGLGETPROGRAMINFOLOGPROC GetProgramInfoLog;
 PFNGLDELETEPROGRAMPROC DeleteProgram;
 PFNGLUSEPROGRAMPROC UseProgram;
 PFNGLGETUNIFORMLOCATIONPROC GetUniformLocation;
 PFNGLUNIFORM1FPROC Uniform1f;
 PFNGLUNIFORM1IPROC Uniform1i;
 PFNGLUNIFORM2FPROC Uniform2f;
 PFNGLUNIFORM3FPROC Uniform3f;
 PFNGLUNIFORM4FVPROC Uniform4fv;
 PFNGLGETUNIFORMFVPROC GetUniformfv;
 PFNGLGENVERTEXARRAYSPROC GenVertexArrays;
 PFNGLBINDVERTEXARRAYPROC BindVertexArray;
 PFNGLDELETEVERTEXARRAYSPROC DeleteVertexArrays;
 PFNGLGENBUFFERSPROC GenBuffers;
 PFNGLBINDBUFFERPROC BindBuffer;
 PFNGLBUFFERDATAPROC BufferData;
 PFNGLDELETEBUFFERSPROC DeleteBuffers;
 PFNGLENABLEVERTEXATTRIBARRAYPROC EnableVertexAttribArray;
 PFNGLVERTEXATTRIBPOINTERPROC VertexAttribPointer;
 PFNGLGENFRAMEBUFFERSPROC GenFramebuffers;
 PFNGLBINDFRAMEBUFFERPROC BindFramebuffer;
 PFNGLFRAMEBUFFERTEXTURE2DPROC FramebufferTexture2D;
 PFNGLFRAMEBUFFERTEXTURELAYERPROC FramebufferTextureLayer;
 PFNGLDRAWBUFFERSPROC DrawBuffers;
 void (APIENTRY *BlendFunc)(GLenum,GLenum);
 void (APIENTRY *DepthMask)(GLboolean);
 void (APIENTRY *EnableIndexed)(GLenum,GLuint);
 void (APIENTRY *DisableIndexed)(GLenum,GLuint);
 void (APIENTRY *ColorMaskIndexed)(GLuint,GLboolean,GLboolean,GLboolean,GLboolean);
 PFNGLCHECKFRAMEBUFFERSTATUSPROC CheckFramebufferStatus;
 PFNGLDELETEFRAMEBUFFERSPROC DeleteFramebuffers;
 GlGenTexturesProc *GenTextures;
 GlBindTextureProc *BindTexture;
 GlTexImage2DProc *TexImage2D;
 GlTexSubImage2DProc *TexSubImage2D;
 GlCopyTexSubImage2DProc *CopyTexSubImage2D;
 GlTexParameteriProc *TexParameteri;
 GlDeleteTexturesProc *DeleteTextures;
 PFNGLACTIVETEXTUREPROC ActiveTexture;
 PFNGLTEXIMAGE3DPROC TexImage3D;
 PFNGLTEXSUBIMAGE3DPROC TexSubImage3D;
 PFNGLGENERATEMIPMAPPROC GenerateMipmap;
 GlReadBufferProc *ReadBuffer;
 GlGetErrorProc *GetError;
 PFNGLCLEARBUFFERFVPROC ClearBufferfv;
 PFNGLCLEARBUFFERUIVPROC ClearBufferuiv;
 GlReadPixelsProc *ReadPixels;
 GlPixelStoreiProc *PixelStorei;
 GlViewportProc *Viewport;
 GlEnableProc *Enable;
 GlDisableProc *Disable;
 GlDepthFuncProc *DepthFunc;
 GlPolygonOffsetProc *PolygonOffset;
 GlDrawArraysProc *DrawArrays;
 void (APIENTRY *DrawElements)(GLenum,GLsizei,GLenum,const void *);
 GlViewportProc *Scissor;
 void (APIENTRY *Finish)(void);
} GlApi;

typedef struct GlVertex {
 float x,y,z,nx,ny,nz,r,g,b,roughness,metallic,material,u,v;
 float tint,spriteLayer,previousX,previousY,previousZ;
 float modelX,modelY,modelZ;
 float emissiveR,emissiveG,emissiveB;
} GlVertex;

/* ReDMCSB CHAMPION.H C001_CREATURE_TYPE_SWAMP_SLIME. This static study is
 * generated reproducibly from assets-v2/creatures/modern3d/.../swamp-slime.glb. */
#define DM1_SOURCE_SWAMP_SLIME 1
#include "dm1_modern_swamp_slime.inc"
/* Source pages can change in place. Compare their contents before replacing
 * a texture so a stationary view does not reallocate it every frame. */
typedef struct SourceTextureCache {
 size_t bytes;
 GLenum internal,format;
 int width,height;
 uint8_t pixels[224u*(136u+DM1_MODERN_SOURCE_MAX_SCALE)*4u];
} SourceTextureCache;

/* One kept picture of the dungeon, see dm1_modern_still_gl.inc. */
typedef struct StillView {
 GLuint fbo,color,normal,material,depth,shadowed;
 int shadowedReady;
 uint64_t base,key,used;
} StillView;

/* A slot holds the maps of one creature or of four floor items. A u of
 * ITEM_SKIN_U or more carries the slot of an item. */
enum { SKIN_SLOTS=5,SKIN_TINT=-30,SKIN_ITEMS=-2,ITEM_SKINS=64,ITEM_SKIN_U=8 };
typedef struct { unsigned graphic,corners; uint16_t *uv; int slot,part; uint64_t used; } ItemSkin;
typedef struct GlState {
 GlApi gl;
 GlTexParameterfProc *textureParameterf;
 GLfloat materialAnisotropy;
 int anisotropySmooth;
 GLuint program,presentProgram,temporalProgram,vao,vbo,fbo,presentFbo,presentTexture,displayHdr,hdr,material,normal,velocity,depth;
 GLuint temporalFbo[2],temporalColor[2],temporalMeta[2],temporalMaterial[2];
 GLuint contactFbo,contactTexture,contactGroundTexture;
 GLuint reflectionProgram,reflectionCompositeProgram,reflectionTraceFbo,reflectionTrace;
 GLuint reflectionFbo,reflectionTexture;
 GLuint planarFbo,planarColor,planarDepth;
 int reflectionApplied,geometryValid;
 GLuint sampleFbo,sampleColor,sampleDepth;
 GLuint flaskUnderlay;
 GLuint shadowFbo,shadowCube,shadowProgram;
 int meshShadows,shadowUnavailable;
 StillView still[8];
 GLuint stillProgram;
 GlVertex *listData;
 uint32_t *listIndex;
 int listCapacity;
 GLuint ibo;
 uint64_t stillBase,stillFrames;
 int keepStill,stillFailed,meshShadowsDrawn,stillAge;
 GLuint meshDepthProgram,wallDepthProgram,bodyDepthProgram,wallDepth,bodyDepthFbo;
 int stoneWallDepth;
 GLuint volumeProgram,plainProgram,stoneProgram; /* program is one of these two. */
 int supersample;
 int contactApplied;
 int temporalIndex,temporalValid,temporalResolved;
 int edgeTags;
 int stoneSide;
 int sourceDetailEnabled,temporalDetailEnabled,temporalReflectionEnabled;
 GLuint albedoArray,normalArray,roughnessArray,environment,brdfLut,creatureSkins,pointShadow,spriteArray,stoneMaps,panelPreview,sourceSurface,sourceOrnaments;
 SourceTextureCache sourceSurfaceCache,sourceOrnamentCache;
 uint32_t sourceTextHash[DM1_MODERN_TEXTS]; /* Of the pages below the ornaments. */
 int panelPreviewReady;
 uint64_t panelPreviewHash;
 int panelPreviewWidth,panelPreviewHeight;
 uint64_t spriteUploadHashes[DM1_MODERN_PRIMITIVE_CAPACITY];
 CSB_V22_MummyMesh *creatureVolumes[DM1_MODERN_PRIMITIVE_CAPACITY];
 uint64_t creatureVolumeHashes[DM1_MODERN_PRIMITIVE_CAPACITY];
 /* Built once from deterministic local geometry; no source media is retained. */
 DM1ModernMummyMesh *mummyAnatomy;
 /* Creature maps share the detail tile's texture array. Layer 0 repeats
  * the tile and each slot owns the two layers after it. */
 float diffuseSky[16*8][4];
 int skinTypes[SKIN_SLOTS];
 uint64_t skinFrame,skinUsed[SKIN_SLOTS];
 uint8_t skinMissing[DM1_MODERN_CREATURE_TYPES];
 ItemSkin itemSkins[ITEM_SKINS];
 int itemSkinCount,slotItems[SKIN_SLOTS][4]; /* Index into itemSkins plus one. */
 DM1ModernCreatureSculpt sculpts[DM1_MODERN_CREATURE_TYPES];
 uint8_t sculptTried[DM1_MODERN_CREATURE_TYPES];
 int environmentLevels;
 int width,height;
 SDL_GLContext ownerContext;
 int materialsReady,brdfReady,rendered;
 int contactCount,contactFloorMaterial,contactStoneFloor;
 float contactData[DM1_MODERN_PRIMITIVE_CAPACITY*4];
 float contactGround[DM1_MODERN_PRIMITIVE_CAPACITY*8];
 float contactCameraX,contactCameraZ,contactForwardX,contactForwardZ;
 float contactTanHalf,contactJitterX,contactJitterY;
 float motionJitterX,motionJitterY;
 int motionBlurQuality;
 /* Side views: only [bandOuter,bandInner) and its mirror are visible. */
 int bandOuter,bandInner;
 /* Optional FSR 1 presentation, see dm1_modern_fsr_gl.inc. */
 GLuint fsrProgram[2],fsrSource,fsrMask,fsrTarget[2],fsrFbo[2];
 int fsrSourceW,fsrSourceH,fsrW,fsrH,fsrFailed;
} GlState;

static void upload_source_texture(GlApi *g,SourceTextureCache *cache,
    GLenum internal,int width,int height,GLenum format,const void *pixels,size_t bytes)
{
 if(bytes>sizeof(cache->pixels)){
  g->TexImage2D(GL_TEXTURE_2D,0,internal,width,height,0,format,GL_UNSIGNED_BYTE,pixels);
  cache->bytes=0;
  return;
 }
 int sameLayout=cache->bytes==bytes&&cache->internal==internal&&cache->format==format&&
     cache->width==width&&cache->height==height;
 if(sameLayout){
  if(!memcmp(cache->pixels,pixels,bytes))return;
  g->TexSubImage2D(GL_TEXTURE_2D,0,0,0,width,height,format,GL_UNSIGNED_BYTE,pixels);
 }else{
  g->TexImage2D(GL_TEXTURE_2D,0,internal,width,height,0,format,GL_UNSIGNED_BYTE,pixels);
 }
 memcpy(cache->pixels,pixels,bytes);
 cache->bytes=bytes;cache->internal=internal;cache->format=format;
 cache->width=width;cache->height=height;
}

/* The ornaments of the source page with the text pages below them. */
static void upload_text_pages(GlState *state,const Dm1ModernScene *scene){
 enum { SOURCE=224*136*4, PAGE=224*DM1_MODERN_TEXT_H*4 };
 static uint8_t packed[SOURCE+DM1_MODERN_TEXTS*PAGE];
 SourceTextureCache *cache=&state->sourceOrnamentCache;
 const int count=scene->textCount<DM1_MODERN_TEXTS?scene->textCount:DM1_MODERN_TEXTS;
 const int height=136+count*DM1_MODERN_TEXT_H;
 int same=cache->bytes==SOURCE&&cache->height==height;
 if(scene->sourceWallOrnamentsRgba)memcpy(packed,scene->sourceWallOrnamentsRgba,SOURCE);
 else memset(packed,0,SOURCE);
 same=same&&!memcmp(cache->pixels,packed,SOURCE);
 for(int i=0;i<count;i++)same=same&&state->sourceTextHash[i]==scene->text[i].hash;
 if(same)return;
 memcpy(packed+SOURCE,scene->textPages,(size_t)count*PAGE);
 state->gl.TexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,224,height,0,GL_RGBA,GL_UNSIGNED_BYTE,packed);
 memcpy(cache->pixels,packed,SOURCE);
 cache->bytes=SOURCE;cache->internal=GL_RGBA8;cache->format=GL_RGBA;
 cache->width=224;cache->height=height;
 for(int i=0;i<count;i++)state->sourceTextHash[i]=scene->text[i].hash;
}

static int load_api(GlApi *g){
#define LOAD(field, symbol) do { g->field=(void *)SDL_GL_GetProcAddress(symbol); if(!g->field)return 0; } while(0)
 LOAD(CreateShader,"glCreateShader");LOAD(ShaderSource,"glShaderSource");
 LOAD(CompileShader,"glCompileShader");LOAD(GetShaderiv,"glGetShaderiv");
 LOAD(GetShaderInfoLog,"glGetShaderInfoLog");
 LOAD(DeleteShader,"glDeleteShader");LOAD(CreateProgram,"glCreateProgram");
 LOAD(AttachShader,"glAttachShader");LOAD(LinkProgram,"glLinkProgram");
 LOAD(GetProgramiv,"glGetProgramiv");LOAD(GetProgramInfoLog,"glGetProgramInfoLog");
 LOAD(DeleteProgram,"glDeleteProgram");
 LOAD(UseProgram,"glUseProgram");LOAD(GetUniformLocation,"glGetUniformLocation");
 LOAD(Uniform1f,"glUniform1f");LOAD(Uniform1i,"glUniform1i");
 LOAD(Uniform2f,"glUniform2f");
 LOAD(GetUniformfv,"glGetUniformfv");
 LOAD(Uniform3f,"glUniform3f");LOAD(Uniform4fv,"glUniform4fv");LOAD(GenVertexArrays,"glGenVertexArrays");
 LOAD(BindVertexArray,"glBindVertexArray");LOAD(DeleteVertexArrays,"glDeleteVertexArrays");
 LOAD(GenBuffers,"glGenBuffers");LOAD(BindBuffer,"glBindBuffer");
 LOAD(BufferData,"glBufferData");LOAD(DeleteBuffers,"glDeleteBuffers");
 LOAD(EnableVertexAttribArray,"glEnableVertexAttribArray");
 LOAD(VertexAttribPointer,"glVertexAttribPointer");
 LOAD(GenFramebuffers,"glGenFramebuffers");LOAD(BindFramebuffer,"glBindFramebuffer");
 LOAD(FramebufferTexture2D,"glFramebufferTexture2D");LOAD(FramebufferTextureLayer,"glFramebufferTextureLayer");
LOAD(DrawBuffers,"glDrawBuffers");LOAD(BlendFunc,"glBlendFunc");LOAD(DepthMask,"glDepthMask");
 LOAD(EnableIndexed,"glEnablei");LOAD(DisableIndexed,"glDisablei");LOAD(ColorMaskIndexed,"glColorMaski");
 LOAD(CheckFramebufferStatus,"glCheckFramebufferStatus");
 LOAD(DeleteFramebuffers,"glDeleteFramebuffers");
 LOAD(GenTextures,"glGenTextures");LOAD(BindTexture,"glBindTexture");
 LOAD(TexImage2D,"glTexImage2D");LOAD(TexSubImage2D,"glTexSubImage2D");LOAD(TexParameteri,"glTexParameteri");
 LOAD(CopyTexSubImage2D,"glCopyTexSubImage2D");
 LOAD(DeleteTextures,"glDeleteTextures");LOAD(ReadBuffer,"glReadBuffer");
 LOAD(ActiveTexture,"glActiveTexture");LOAD(TexImage3D,"glTexImage3D");
 LOAD(TexSubImage3D,"glTexSubImage3D");LOAD(GenerateMipmap,"glGenerateMipmap");
 LOAD(ClearBufferfv,"glClearBufferfv");LOAD(ClearBufferuiv,"glClearBufferuiv");
 LOAD(ReadPixels,"glReadPixels");LOAD(Viewport,"glViewport");
 LOAD(GetError,"glGetError");
 LOAD(PixelStorei,"glPixelStorei");
 LOAD(Enable,"glEnable");LOAD(Disable,"glDisable");
 LOAD(DepthFunc,"glDepthFunc");LOAD(PolygonOffset,"glPolygonOffset");LOAD(DrawArrays,"glDrawArrays");LOAD(DrawElements,"glDrawElements");
 LOAD(Scissor,"glScissor");LOAD(Finish,"glFinish");
#undef LOAD
 return 1;
}

static float radical_inverse(unsigned bits){
 float result=0.0f,scale=0.5f;
 while(bits){result+=(bits&1u)*scale;bits>>=1;scale*=0.5f;}
 return result;
}

static void ggx_half(float u,float v,float rough,float h[3]){
 float a=rough*rough,a2=a*a,phi=6.2831853f*u;
 float cosTheta=sqrtf((1.0f-v)/(1.0f+(a2-1.0f)*v));
 float sinTheta=sqrtf(fmaxf(0.0f,1.0f-cosTheta*cosTheta));
 h[0]=cosf(phi)*sinTheta;h[1]=sinf(phi)*sinTheta;h[2]=cosTheta;
}

static void prefilter_texel(const Dm1ModernEnvironment *env,const float fallback[3],
                           float u,float v,float rough,float out[3]){
 float normal[3],tangent[3],bitangent[3],weight=0.0f;
 int i,c;
 float phi=(u-0.5f)*6.2831853f,theta=v*3.14159265f;
 normal[0]=cosf(phi)*sinf(theta);normal[1]=cosf(theta);normal[2]=sinf(phi)*sinf(theta);
 tangent[0]=-sinf(phi);tangent[1]=0.0f;tangent[2]=cosf(phi);
 bitangent[0]=normal[1]*tangent[2];bitangent[1]=-sinf(theta);bitangent[2]=-normal[1]*tangent[0];
 out[0]=out[1]=out[2]=0.0f;
 for(i=0;i<64;i++){
  float h[3],worldH[3],direction[3],radiance[3],dotNH,dotNL;
  ggx_half((i+0.5f)/64.0f,radical_inverse((unsigned)i),rough,h);
  for(c=0;c<3;c++)worldH[c]=tangent[c]*h[0]+bitangent[c]*h[1]+normal[c]*h[2];
  dotNH=normal[0]*worldH[0]+normal[1]*worldH[1]+normal[2]*worldH[2];
  for(c=0;c<3;c++)direction[c]=2.0f*dotNH*worldH[c]-normal[c];
  dotNL=direction[0]*normal[0]+direction[1]*normal[1]+direction[2]*normal[2];
  if(dotNL<=0.0f)continue;
  dm1_modern_environment_sample(env,fallback,direction,radiance);
  for(c=0;c<3;c++)out[c]+=radiance[c]*dotNL;
  weight+=dotNL;
 }
 if(weight>0.0f)for(c=0;c<3;c++)out[c]/=weight;
}

static void diffuse_irradiance_texel(const Dm1ModernEnvironment *env,
                                    const float fallback[3],float u,float v,
                                    float out[3]){
 float normal[3],tangent[3],bitangent[3],theta=v*3.14159265f;
 int i,c;
 if(!env->linearRgb){memcpy(out,fallback,3*sizeof(float));return;}
 normal[0]=cosf((u-0.5f)*6.2831853f)*sinf(theta);
 normal[1]=cosf(theta);
 normal[2]=sinf((u-0.5f)*6.2831853f)*sinf(theta);
 tangent[0]=-normal[2];tangent[1]=0.0f;tangent[2]=normal[0];
 {float length=sqrtf(tangent[0]*tangent[0]+tangent[2]*tangent[2]);
  if(length<0.0001f){tangent[0]=1.0f;tangent[2]=0.0f;}
  else{tangent[0]/=length;tangent[2]/=length;}}
 bitangent[0]=normal[1]*tangent[2];
 bitangent[1]=normal[2]*tangent[0]-normal[0]*tangent[2];
 bitangent[2]=-normal[1]*tangent[0];
 out[0]=out[1]=out[2]=0.0f;
 for(i=0;i<32;i++){
  float radius=sqrtf((i+0.5f)/32.0f);
  float height=sqrtf(fmaxf(0.0f,1.0f-radius*radius));
  float angle=6.2831853f*radical_inverse((unsigned)i);
  float direction[3],radiance[3];
  for(c=0;c<3;c++)direction[c]=normal[c]*height+
      radius*(tangent[c]*cosf(angle)+bitangent[c]*sinf(angle));
  dm1_modern_environment_sample(env,fallback,direction,radiance);
  for(c=0;c<3;c++)out[c]+=radiance[c]/32.0f;
 }
}

static void integrate_brdf(float nv,float rough,float out[2]){
 float view[3]={sqrtf(fmaxf(0.0f,1.0f-nv*nv)),0.0f,nv};
 int i;
 out[0]=out[1]=0.0f;
 for(i=0;i<128;i++){
  float h[3],light[3],vl,nl,nh,g,visibility,fresnel;
  ggx_half((i+0.5f)/128.0f,radical_inverse((unsigned)i),rough,h);
  vl=fmaxf(view[0]*h[0]+view[2]*h[2],0.0f);
  light[0]=2.0f*vl*h[0]-view[0];light[1]=2.0f*vl*h[1];light[2]=2.0f*vl*h[2]-view[2];
  nl=light[2];nh=fmaxf(h[2],0.001f);if(nl<=0.0f)continue;
  {float k=rough*rough*0.5f;
   g=(nv/(nv*(1.0f-k)+k))*(nl/(nl*(1.0f-k)+k));}
  visibility=g*vl/(nh*nv+0.0001f);
  fresnel=powf(1.0f-vl,5.0f);
  out[0]+=(1.0f-fresnel)*visibility/128.0f;
  out[1]+=fresnel*visibility/128.0f;
 }
}

/* Both the scene and the kept dungeon of dm1_modern_still_gl.inc use these.
 * meshShadows is 2 while that file draws the dungeon wholly in shadow. */
#define DM1_MODERN_MESH_VISIBILITY \
 "float meshVisibility(vec3 d,float distanceToLight){\n" \
 " if(meshShadows==2)return 0.0;\n" \
 " float ref=(distanceToLight-0.003-0.002*distanceToLight)/64.0;\n" \
 " float center=texture(meshDepth,vec4(d,ref));\n" \
 " float radius=clamp(pointShadowSoftness*0.35,0.0,0.02);\n" \
 " if(radius==0.0)return center;\n" \
 " vec3 u=normalize(cross(d,abs(d.y)<0.95?vec3(0,1,0):vec3(1,0,0)))*radius;\n" \
 " vec3 w=cross(d,u);\n" \
 " return (center*2.0+texture(meshDepth,vec4(d+u,ref))+texture(meshDepth,vec4(d-u,ref))\n" \
 "  +texture(meshDepth,vec4(d+w,ref))+texture(meshDepth,vec4(d-w,ref)))/6.0;}\n"
/* Match previous_pixel's near-plane policy. Keep invalid history
 * outside the viewport with a finite RG16F value, even on a half turn. */
#define DM1_MODERN_MOTION_VELOCITY \
 " vec2 prevD=vPreviousPosition.xz-previousCameraXZ; float prevF=dot(prevD,previousCameraForward);\n" \
 " float prevR=dot(prevD,vec2(-previousCameraForward.y,previousCameraForward.x));\n" \
 " if(prevF<=0.01){motionVelocity=vec2(65504.0);return;}\n" \
 " vec2 prevPixel=vec2(0.5+prevR/(2.0*prevF*tanHalf),\n" \
 " 0.5+vPreviousPosition.y*aspect/(2.0*prevF*tanHalf))*viewportSize;\n" \
 " prevPixel+=previousJitter;\n" \
 " motionVelocity=clamp(gl_FragCoord.xy-prevPixel,-65504.0,65504.0);\n"

static const char vertex_shader[]=
 "#version 330 core\n"
 "layout(location=0) in vec3 position; layout(location=1) in vec3 surfaceNormal;\n"
 "layout(location=2) in vec3 baseColor; layout(location=3) in vec3 properties;\n"
 "layout(location=4) in vec2 uv;\n"
 "layout(location=5) in vec2 appearance; layout(location=6) in vec3 previousPosition;\n"
 "layout(location=7) in vec3 modelPosition;\n"
 "layout(location=8) in vec3 emission;\n"
 "uniform vec2 cameraXZ; uniform vec2 cameraForward; uniform float tanHalf; uniform float aspect;\n"
 "uniform vec2 jitterClip; uniform vec4 stoneWarp; uniform float itemBehind;\n"
 "uniform int planarPass;uniform float planarHeight;\n"
 "out vec3 vNormal; out vec3 vColor; out vec3 vProperties; out vec3 vWorldPosition; out vec2 vUv; out float vDepth;\n"
 "out vec3 vPreviousPosition; out vec3 vModelPosition; out vec3 vEmission; out float vTint; flat out float vSpriteLayer;\n"
 "invariant gl_Position;\n"
 "void main(){ vec2 d=position.xz-cameraXZ; float f=dot(d,cameraForward);\n"
 " float right=dot(d,vec2(-cameraForward.y,cameraForward.x));\n"
 " float projectedY=planarPass!=0?2.0*planarHeight-position.y:position.y;\n"
 /* Side bands with carved stone: show the dungeon from the stone camera
  * of dm1_modern_stone_shade_gl.inc. Items and creatures are already
  * placed for it. Clip distances stay those of the physical camera. */
 " if(stoneWarp.x>0.0&&properties.z!=6.0&&properties.z!=13.0){float z=f+stoneWarp.y,t=position.y+0.5;\n"
 "  f=z*stoneWarp.x;projectedY=mix(z*stoneWarp.z-0.518,z*stoneWarp.w+0.1965,t);}\n"
 " gl_Position=vec4(right/tanHalf+jitterClip.x*f,projectedY*aspect/tanHalf+jitterClip.y*f,\n"
 " f*1.001564-0.100078,f);\n"
 /* Only the depth test: see wall_depth_vertex_shader. */
 " if(itemBehind>0.0&&properties.z==13.0&&f>0.05)gl_Position.z=f*(1.001564-0.100078/(f+itemBehind*min(f,1.0)));\n"
 " vNormal=surfaceNormal; vColor=baseColor;\n"
 " vProperties=properties; vWorldPosition=position; vUv=uv; vDepth=f;\n"
 " vPreviousPosition=previousPosition;vModelPosition=modelPosition;vEmission=emission;vTint=appearance.x;vSpriteLayer=appearance.y; }\n";

/* The six projections use the OpenGL cube lookup orientation. Store
 * linear radial distance so filtered comparisons work across face seams. */
static const char shadow_vertex_shader[]=
 "#version 330 core\n"
 "layout(location=0) in vec3 position; uniform vec3 light; uniform int face;\n"
 "uniform vec3 grounding; out vec3 relative;\n"
 "void main(){vec3 eye=vec3(grounding.x,0.0,grounding.y);\n"
 " vec3 p=eye+(position-eye)*grounding.z-light;relative=p;\n"
 " vec3 q=face==0?vec3(-p.z,-p.y,p.x):face==1?vec3(p.z,-p.y,-p.x):\n"
 "  face==2?vec3(p.x,p.z,p.y):face==3?vec3(p.x,-p.z,-p.y):\n"
 "  face==4?vec3(p.x,-p.y,p.z):vec3(-p.x,-p.y,-p.z);\n"
 " gl_Position=vec4(q.xy,1.001564*q.z-0.100078,q.z);}\n";
static const char shadow_fragment_shader[]=
 "#version 330 core\n"
 "in vec3 relative;void main(){gl_FragDepth=length(relative)/64.0;}\n";

/* Depth of the dungeon as carved stone shows it. The scene is built for the
 * camera of the source page, where walls are wider and the ceiling lower than
 * in the picture, so they cut strips and heads off the creatures behind them.
 * Walls stand where the stone camera sees them, 0.9125 nearer as the bodies
 * that stand_on_stone places. Items stay 1.3125 nearer, so itemBehind moves
 * them back by the rest in the depth test, and by less within one square. Only
 * what lies in the party's own square or in an alcove, or flies there, stands
 * before the nearest walls. The wall straight ahead has its whole width here
 * (see narrow in build_vertices). Fittings already have their place in the
 * picture. The floor moves with the items, and the ceiling hides nothing.
 * The stone camera stands behind the party, so nothing beside or behind the
 * party may cover the view. */
static const char wall_depth_vertex_shader[]=
 "#version 330 core\n"
 "layout(location=0) in vec3 position; layout(location=1) in vec3 surfaceNormal;\n"
 "uniform vec2 cameraXZ,cameraForward,jitterClip; uniform float tanHalf,aspect;\n"
 "uniform vec4 stoneWarp; uniform int fitting; out float away,level;\n"
 "void main(){ vec2 d=position.xz-cameraXZ; float f=dot(d,cameraForward),f0=f,y=position.y;\n"
 " float right=dot(d,vec2(-cameraForward.y,cameraForward.x));away=f;level=fitting==0?surfaceNormal.y:0.0;\n"
 " if(fitting==0&&surfaceNormal.y<-0.5){gl_Position=vec4(2.0,2.0,2.0,1.0);return;}\n"
 " if(fitting!=0)away=f/stoneWarp.x-0.9125;\n"
 " else if(surfaceNormal.y<0.5){float z=f+stoneWarp.y;away=z-0.9125;f=z*stoneWarp.x;\n"
 "  if(f0<0.6&&dot(surfaceNormal.xz,cameraForward)<-0.5){away=0.7;if(abs(right)<0.4)right=sign(right)*0.5;}\n"
 "  y=mix(z*stoneWarp.z-0.518,z*stoneWarp.w+0.1965,y+0.5);}\n"
 " gl_Position=vec4(right/tanHalf+jitterClip.x*f,y*aspect/tanHalf+jitterClip.y*f,f*1.001564-0.100078,f);}\n";
static const char wall_depth_fragment_shader[]=
 "#version 330 core\n"
 "in float away,level;void main(){if(away<0.4)discard;\n"
 " float z=away+(level>0.5?0.4*min(away,1.0):0.0);\n"
 " gl_FragDepth=clamp(1.000782-0.050039/z,0.0,1.0);}\n";

/* The later passes know the dungeon by the depth of the source camera. Give
 * them that back, with the depth of the bodies over it. */
static const char body_depth_fragment_shader[]=
 "#version 330 core\n"
 "uniform usampler2D material;uniform sampler2D bodyDepth;uniform float itemBehind;\n"
 "void main(){ivec2 p=ivec2(gl_FragCoord.xy);uint id=texelFetch(material,p,0).r;\n"
 " if(id!=6u&&id!=13u)discard;float z=texelFetch(bodyDepth,p,0).r;\n"
 " if(id==13u){float away=0.050039/max(1e-6,1.000782-z);\n"
 "  z=1.000782-0.050039/max(0.0501,max(away/(1.0+itemBehind),away-itemBehind));}\n"
 " gl_FragDepth=clamp(z,0.0,1.0);}\n";

/* Depth of the visible creatures and items, with the discards that the scene
 * shader applies to them. */
#ifndef __APPLE__
static const char mesh_depth_fragment_shader[]=
 "#version 330 core\n"
 "in vec3 vModelPosition; in vec2 vUv; in float vTint; flat in float vSpriteLayer;\n"
 "uniform vec2 viewportSize; uniform sampler2DArray spriteMaps,creatureSkins;\n"
 "void main(){\n"
 " if(vSpriteLayer>=0.0){float mask;\n"
 "  if(vTint<0.0){ivec2 pixel=ivec2(gl_FragCoord.xy);\n"
 "   pixel.y=int(viewportSize.y)-1-pixel.y;pixel/=max(1,int(viewportSize.x)/224);\n"
 "   bool whole=(vTint> -5.4&&vTint< -4.8)||(vTint> -3.25&&vTint< -2.75);\n"
 "   int rectCode=whole?(224+256*136):int(vModelPosition.z+0.5);ivec2 size=ivec2(rectCode%256,rectCode/256);\n"
 "   ivec2 source=pixel-ivec2(vModelPosition.xy+vec2(0.5));\n"
 "   if(any(lessThan(source,ivec2(0)))||any(greaterThanEqual(source,size)))discard;\n"
 "   mask=texelFetch(spriteMaps,ivec3(source,int(vSpriteLayer)),0).a;}\n"
 "  else mask=texture(spriteMaps,vec3(vUv,vSpriteLayer)).a;\n"
 "  if(mask<0.5)discard;}\n"
 " if(vTint< -29.5&&texture(creatureSkins,vec3(vUv,2.0*floor(-vTint-29.5))).a<0.02)discard;}\n";
#endif

static const char fragment_shader[]=
 "in vec3 vNormal; in vec3 vColor; in vec3 vProperties; in vec3 vWorldPosition; in vec2 vUv; in float vDepth;\n"
 "in vec3 vPreviousPosition; in vec3 vModelPosition; in vec3 vEmission; in float vTint; flat in float vSpriteLayer;\n"
 "layout(location=0) out vec4 hdrColor; layout(location=1) out uint materialId;\n"
 "layout(location=2) out vec4 worldNormal; layout(location=3) out vec2 motionVelocity;\n"
 "uniform vec3 lightDirection; uniform vec3 lightColor; uniform float lightIntensity;\n"
 "uniform vec3 pointPosition; uniform vec3 pointColor; uniform float pointIntensity; uniform float pointRadius; uniform int pointPhysical;\n"
 "uniform vec3 environmentColor; uniform vec2 cameraXZ;\n"
 "uniform int canopyEnabled; uniform vec2 canopyOrigin; uniform float canopySize,canopyHeight;\n"
 "uniform vec3 atmosphereColor; uniform float atmosphereDensity;\n"
 "uniform float atmosphereHeightFalloff; uniform float atmosphereMaxOpacity;\n"
 "uniform vec2 previousCameraXZ; uniform vec2 previousCameraForward; uniform vec2 viewportSize;\n"
 "uniform vec2 previousJitter;\n"
 "uniform float tanHalf; uniform float aspect;\n"
 "uniform sampler2DArray albedoMaps; uniform sampler2DArray normalMaps; uniform sampler2DArray roughnessMaps;\n"
 "uniform sampler2D environmentMap;\n"
 "uniform sampler2D brdfMap; uniform float environmentMaxLod;\n"
 "uniform sampler2D pointShadowMap;\n"
 "uniform samplerCubeShadow meshDepth; uniform int meshShadows;\n"
 "uniform sampler2DArray spriteMaps;\n"
 "uniform sampler2D panelPreviewMap; uniform int panelPreviewReady;\n"
 "uniform float meshDetailStrength;\n"
 "uniform sampler2DArray creatureSkins; uniform vec4 diffuseSky[128];\n"
 "uniform sampler2D sourceSurfaceMap; uniform int sourceSurfaceActive,sourceDetailActive,sourceLuminanceActive,sourceStoneLight;\n"
 "uniform int sourceSmoothSurfaces,stoneReliefMask,stoneGrainMask,stoneFinishMask; uniform float sourceFloorRoughness;\n"
 "uniform sampler2D sourceOrnamentMap; uniform int sourceOrnamentActive;uniform vec4 sourcePaint[9];\n"
 "bool sourcePainted(ivec2 b){return (int(sourcePaint[b.y/2][(b.y%2)*2+b.x/14]+0.5)&(1<<(b.x%14)))!=0;}\n"
 "uniform vec3 sourceWallColor,sourceFloorColor,sourceCeilingColor;\n"
 "uniform float sourceCeilingBounce,sourceCeilingReference;\n"
 "uniform int sourceFramePaint;\n"
 "uniform float roomScale;\n"
 "uniform float sourceStaticHdrScale;\n"
 "uniform int sourceMummyLuminance; uniform int sourceWallLuminance,sourceWallTemporal; uniform int sourceDoorLuminance;\n"
 "uniform float pointShadowSoftness;\n"
 "uniform int planarPass,planarReady;uniform float planarHeight,viewHeight,waterTime,fountainGain;\n"
 "uniform vec2 puddleOrigin;uniform sampler2D planarColorMap;uniform vec4 planarRows[32];\n"
 "uniform int metallicMapMask;\n"
 /* The 64 x 64 detail tile repeats four times across the last albedo
  * layer. Sharing that array leaves one of the 16 guaranteed texture
  * units for the stone maps. */
 "vec4 meshDetailAt(vec2 uv){return textureLod(albedoMaps,vec3(uv*0.25,float(textureSize(albedoMaps,0).z-1)),0.0);}\n"
 "uniform sampler2DArray stoneMaps; uniform vec4 stoneLamp;\n"
 /* Scenes without carved stone use a program without its code. Software
  * renderers would otherwise pay for both on every pixel. */
 "#ifdef CARVED_STONE\n"
 "uniform int stoneMapsReady;\n"
 "#else\n"
 "const int stoneMapsReady=0;\n"
 "#endif\n"
#include "dm1_modern_stone_shade_gl.inc"
#include "dm1_modern_fountain_water_gl.inc"
 "float skinHash(ivec2 p){uint h=uint(p.x)*0x8da6b343u ^ uint(p.y)*0xd8163841u;\n"
 " h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;h^=h>>16;\n"
 " return float(h&0x00ffffffu)*(1.0/16777215.0);}\n"
 "float skinNoise(vec2 p,out vec2 slope){ivec2 i=ivec2(floor(p));vec2 u=fract(p);\n"
 " vec2 f=u*u*(3.0-2.0*u);float a=skinHash(i),b=skinHash(i+ivec2(1,0));\n"
 " float c=skinHash(i+ivec2(0,1)),d=skinHash(i+ivec2(1,1));\n"
 " float lo=mix(a,b,f.x),hi=mix(c,d,f.x);\n"
 " slope=12.0*u*(1.0-u)*vec2(mix(b-a,d-c,f.y),hi-lo);\n"
 " return 2.0*mix(lo,hi,f.y)-1.0;}\n"
 " vec4 cabanPixel(ivec2 p){return texelFetch(albedoMaps,\n"
 "  ivec3((p&ivec2(127))+ivec2(128,0),textureSize(albedoMaps,0).z-2),0);}\n"
 " vec4 cabanSample(vec2 uv){vec2 at=uv*vec2(1024,512)-0.5,f=fract(at);\n"
 "  ivec2 p=ivec2(floor(at));vec4 a=cabanPixel(p),b=cabanPixel(p+ivec2(1,0));\n"
 "  vec4 c=cabanPixel(p+ivec2(0,1)),d=cabanPixel(p+ivec2(1,1));\n"
 "  vec4 value=mix(mix(a,b,f.x),mix(c,d,f.x),f.y);\n"
 "  return vec4(value.ba,1.0-2.0*value.rg);}\n"
 " float woolFolds(vec2 uv,out vec2 slope){float a=6.28318530718*uv.x;\n"
 "  slope=vec2(0);if(uv.y<1.15||uv.y>1.80)return 0.0;\n"
 "  float side=sin(a);side*=side;side*=side;side=side*side*side;\n"
 "  if(side<0.001)return 0.0;\n"
 "  float s=(uv.y-(1.38+0.07*cos(3.0*a+0.6)+0.05*sin(a)))/0.045;\n"
 "  float t=(uv.y-(1.56+0.05*sin(2.0*a-0.8)))/0.032;\n"
 "  float h=exp(-s*s),j=exp(-t*t);\n"
 "  float dy=side*(-0.12*2.0*s*h-0.075*2.0*t*j);\n"
 "  slope=vec2(0.25*dy*sin(3.0*a+0.6),dy);return side*(h+0.6*j);}\n"
 " float silkDiffuse(float nl){return 0.44*max(nl,0.0)+0.16*max(-nl,0.0)+0.10;}\n"
 " float woolSheen(float nl,float nv,float nh){\n"
 "  float d=(2.0+1.0/0.75)*pow(max(0.0001,1.0-nh*nh),0.5/0.75)/(2.0*3.14159265);\n"
 "  return 0.12*d/(4.0*max(nl+nv-nl*nv,0.05));}\n"
 /* Weighted comparison filtering around the light-to-receiver direction. */
 DM1_MODERN_MESH_VISIBILITY
 /* Keep nearest ownership while reconstructing pigment within that owner. */
 "int sourceOwner(vec4 t){return int(t.r*255.0+0.5)&3;}\n"
 "vec4 smoothSource(sampler2D image,vec2 at,int owner,bool ornament,bool bevel){\n"
 " ivec2 base=ivec2(floor(at));vec2 f=fract(at);vec4 sum=vec4(0);float wsum=0;\n"
 " if(bevel)f=f*f*(3.0-2.0*f);\n"
 " for(int j=0;j<2;j++)for(int i=0;i<2;i++){\n"
 "  ivec2 p=clamp(base+ivec2(i,j),ivec2(0),ivec2(223,135));\n"
 "  float w=(i==0?1.0-f.x:f.x)*(j==0?1.0-f.y:f.y);\n"
 "  if(sourceOwner(texelFetch(sourceSurfaceMap,p,0))!=owner)continue;\n"
 "  vec4 v=texelFetch(image,p,0);if(ornament&&v.a<0.5)continue;\n"
 "  if(!ornament&&owner==2)v.r=float(int(v.r*255.0+0.5)>>2)/255.0;\n"
 "  sum+=w*v;wsum+=w;}\n"
 " return floor(clamp(sum/max(wsum,0.00001),0.0,1.0)*255.0+0.5)/255.0;}\n"
 "uniform float veilOpacity; uniform vec4 flaskRect; uniform sampler2D flaskUnderlay;\n"
 "uniform int samplePass; uniform sampler2D sampleColor;\n"
 "ivec2 sourcePixel(){ivec2 pixel=ivec2(gl_FragCoord.xy);\n"
 " pixel.y=int(viewportSize.y)-1-pixel.y;return pixel/max(1,int(viewportSize.x)/224);}\n"
 "vec2 stoneRelief(vec2 uv,vec3 n,vec3 view,float layer){\n"
 " vec2 gx=dFdx(uv),gy=dFdy(uv);float facing=max(0.25,dot(n,view));\n"
 " vec2 delta=vec2(abs(n.x)>0.5?view.z:view.x,abs(n.y)>0.5?view.z:view.y)*0.0175*(1.0-smoothstep(2.5,6.0,vDepth))/facing;\n"
 " float previousGap=0.0;\n"
 " for(int i=0;i<=8;i++){float d=float(i)/8.0;vec2 p=uv-delta*d;\n"
 "  float h=textureGrad(albedoMaps,vec3(p,layer),gx,gy).a;\n"
 "  float gap=d-(1.0-clamp((h-0.30)/0.40,0.0,1.0));\n"
 "  if(gap>=0.0){float t=i>0?clamp(-previousGap/(gap-previousGap+0.00001),0.0,1.0):0.0;\n"
 "   return uv-delta*(i>0?(float(i-1)+t)/8.0:0.0);}previousGap=gap;}\n"
 " return uv;}\n"
 /* GLSL atan(0,0) is undefined. Choose the central longitude for
  * vertical directions, including flat faces on creature meshes. */
 "float longitude(vec2 d){if(all(equal(d,vec2(0))))return 0.5;\n"
 " return atan(d.y,d.x)/6.2831853+0.5;}\n"
 "float canopyCell(ivec2 cell){int index=cell.y*32+cell.x;\n"
 " return texelFetch(pointShadowMap,ivec2(index%512,1+index/512),0).r;}\n"
 "float canopyVisibility(vec3 p){\n"
 " if(canopyEnabled==0)return 1.0;\n"
 " if(canopySize<=0.0||lightDirection.y<=0.0001)return 0.0;\n"
 " if(p.y>=canopyHeight)return 1.0;\n"
 " vec2 q=(p.xz+lightDirection.xz*(canopyHeight-p.y)/lightDirection.y-canopyOrigin)/canopySize;\n"
 " if(any(lessThan(q,vec2(0)))||any(greaterThanEqual(q,vec2(32))))return 0.0;\n"
 " q=clamp(q-vec2(0.5),vec2(0),vec2(31));ivec2 a=ivec2(q),b=min(a+ivec2(1),ivec2(31));\n"
 " vec2 f=q-vec2(a);return mix(mix(canopyCell(a),canopyCell(ivec2(b.x,a.y)),f.x),\n"
 " mix(canopyCell(ivec2(a.x,b.y)),canopyCell(b),f.x),f.y); }\n"
 "float sunlightScatter(float cap){\n"
 " if(canopyEnabled==0||lightIntensity<=0.0||atmosphereDensity<=0.0||cap<=0.0)return 0.0;\n"
 " vec3 eye=vec3(cameraXZ.x,viewHeight,cameraXZ.y),ray=vWorldPosition-eye;float len=length(ray);\n"
 " if(len<0.0001)return 0.0;ray/=len;vec3 light=normalize(lightDirection);\n"
 " float cosine=clamp(dot(ray,light),-1.0,1.0),g=0.65;\n"
 " float phase=(1.0-g*g)/(12.5663706*pow(max(1.0+g*g-2.0*g*cosine,0.001),1.5));\n"
 " float stepLength=min(len,16.0)*0.25,transmission=1.0,scatter=0.0;\n"
 " float density=clamp(atmosphereDensity,0.0,0.25),falloff=clamp(atmosphereHeightFalloff,0.0,4.0);\n"
 " for(int i=0;i<4;i++){vec3 p=eye+ray*(float(i)+0.5)*stepLength;\n"
 " float segmentT=exp(-density*exp(-falloff*clamp(p.y+0.5,0.0,1.5))*stepLength);\n"
 " scatter+=transmission*(1.0-segmentT)*0.72*phase*lightIntensity*canopyVisibility(p);\n"
 " transmission*=segmentT;}\n"
 " return scatter*min(1.0,cap/max(1.0-transmission,0.0001));}\n"
#include "dm1_modern_sunlight_gl.inc"
 /* A 16 by 8 table that wraps around the horizon. It lives in uniforms
  * because every guaranteed texture unit is taken. */
 "vec3 diffuseAt(vec2 uv){vec2 p=vec2(uv.x*16.0-0.5,clamp(uv.y*8.0-0.5,0.0,7.0));\n"
 " vec2 f=fract(p);int x=int(floor(p.x))&15,y=int(p.y),r=(x+1)&15,d=min(y+1,7);\n"
 " return mix(mix(diffuseSky[y*16+x].rgb,diffuseSky[y*16+r].rgb,f.x),\n"
 "  mix(diffuseSky[d*16+x].rgb,diffuseSky[d*16+r].rgb,f.x),f.y);}\n"
 "void main(){ if(planarPass!=0&&vWorldPosition.y<=planarHeight+0.001)discard;\n"
 " vec3 n=normalize(vNormal);\n"
 " float sourceMaterial=round(vProperties.z); vec2 uv=vUv; vec3 sourceColor=vColor;\n"
 " bool sourceFloor=false; vec2 floorSlope=vec2(0);float joint=0.0;\n"
 " float sourceDetail=1.0,sourceLuminance=-1.0;\n"
 " if(sourceSurfaceActive==1&&sourceMaterial<=1.0&&vSpriteLayer<0.0){\n"
 " ivec2 pixel=sourcePixel();\n"
 " vec4 surface=texelFetch(sourceSurfaceMap,pixel,0);\n"
 " int owner=sourceOwner(surface);\n"
 " vec2 sourceAt=vec2(gl_FragCoord.x,viewportSize.y-gl_FragCoord.y)*vec2(224.0,136.0)/viewportSize-vec2(0.5);\n"
 " if(owner!=0&&sourceDetailActive==1){\n"
 "  if(sourceSmoothSurfaces==1)surface.g=smoothSource(sourceSurfaceMap,sourceAt,owner,false,false).g;\n"
 "  sourceDetail=surface.g*(255.0/128.0);}\n"
 " if(owner!=0&&(sourceLuminanceActive==1||(owner==1&&sourceStoneLight==1)||(owner==2&&sourceFloorRoughness>0.0)||(owner==3&&sourceCeilingReference>0.0))){\n"
 "  if(sourceSmoothSurfaces==1)surface=smoothSource(sourceSurfaceMap,sourceAt,owner,false,owner==1||owner==2);\n"
 "  if(owner==2&&sourceFloorRoughness>0.0){sourceFloor=true;joint=surface.r*255.0;floorSlope=(surface.ga*255.0-128.0)/127.0;}\n"
 "  sourceLuminance=surface.b;}\n"
 " if(owner==1){sourceMaterial=0.0;sourceColor=sourceWallColor;\n"
 " if(abs(n.y)>0.5){vec2 d=cameraXZ-vWorldPosition.xz;\n"
 " n=abs(d.x)>abs(d.y)?vec3(sign(d.x),0,0):vec3(0,0,sign(d.y));\n"
 " uv=abs(n.x)>0.5?vec2(vWorldPosition.z,vWorldPosition.y+0.5):vec2(vWorldPosition.x,vWorldPosition.y+0.5);\n"
 /* F0104 can cover a horizontal face. The rows after the 136 source
  * rows select a jittered wall plane per output column. Sample pass 2
  * uses the left and right rays stored in the green and blue channels. */
 " if(sourceSmoothSurfaces==1){int col=int(gl_FragCoord.x),tap=0;\n"
 " if(samplePass==2){tap=1+(col&1);col/=2;}\n"
 " vec3 planes=texelFetch(sourceSurfaceMap,ivec2(col%224,136+col/224),0).rgb;\n"
 " int id=int(round(planes[tap]*255.0));bool axisX=id<64;float stepAxis=axisX?d.x:d.y;\n"
 " if(id!=0&&abs(stepAxis)>0.00001){float plane=float((id&63)-1);\n"
 " float t=((axisX?cameraXZ.x:cameraXZ.y)-plane)/stepAxis;\n"
 " if(t>=1.0&&t*vDepth<=64.0){n=axisX?vec3(sign(d.x),0,0):vec3(0,0,sign(d.y));\n"
 " uv=vec2(axisX?cameraXZ.y-t*d.y:cameraXZ.x-t*d.x,t*vWorldPosition.y+0.5);}}}}}\n"
 " else if(owner==2||owner==3){sourceMaterial=owner==2?1.0:7.0;\n"
 " sourceColor=owner==2?sourceFloorColor:sourceCeilingColor;\n"
 /* Match render_columns when the source plane covers a vertical face. */
 " uv=vWorldPosition.xz;float rise=owner==2?-vWorldPosition.y:vWorldPosition.y;\n"
 " if(sourceSmoothSurfaces==1&&abs(n.y)<0.5&&rise>=vDepth*(0.5/64.0))\n"
 "  uv=cameraXZ+(uv-cameraXZ)*(0.5/rise);\n"
 " n=vec3(0,owner==2?1.0:-1.0,0);}}\n"
 " vec4 ornamentSample=vec4(0);float bevel=255.0;\n"
 " if(sourceOrnamentActive==1&&vSpriteLayer<0.0&&(sourceMaterial<=2.0||sourceMaterial==7.0)){\n"
 " ivec2 pixel=sourcePixel();\n"
 " ornamentSample=texelFetch(sourceOrnamentMap,pixel,0);\n"
 " if(ornamentSample.a>0.5){\n"
 " if(sourceSmoothSurfaces==1){int owner=sourceOwner(texelFetch(sourceSurfaceMap,pixel,0));\n"
 "  vec2 at=vec2(gl_FragCoord.x,viewportSize.y-gl_FragCoord.y)*vec2(224.0,136.0)/viewportSize-vec2(0.5);\n"
 "  bevel=round(texelFetch(sourceSurfaceMap,pixel,0).a*255.0);\n"
 "  ornamentSample=smoothSource(sourceOrnamentMap,at,owner,true,false); }\n"
 " sourceMaterial=12.0;sourceColor=vec3(1);\n"
 " if(abs(n.y)>0.5){vec2 d=cameraXZ-vWorldPosition.xz;\n"
 " n=abs(d.x)>abs(d.y)?vec3(sign(d.x),0,0):vec3(0,0,sign(d.y));}\n"
 " if(sourceSmoothSurfaces==1)uv=abs(n.x)>0.5?vec2(vWorldPosition.z,vWorldPosition.y+0.5):vec2(vWorldPosition.x,vWorldPosition.y+0.5);}}\n"
 /* Material codes from m11_dm1_modern_progressive.c. A floor pit is part of
  * the carved floor, and its shaft follows the view ray. */
 " bool fixture=false;float fixtureSlope=0.0;\n"
 "#ifdef CARVED_STONE\n"
 " bool portrait=false;float fixtureHeight=0.0,fixtureHalo=0.0,mossy=0.0;vec2 fixtureRise=vec2(0);vec3 nail=vec3(0),plateEdge=vec3(0);float plateShade=0.0,plateGloss=0.0;\n"
 " vec2 voteAt=vec2(gl_FragCoord.x,viewportSize.y-gl_FragCoord.y)*vec2(224.0,136.0)/viewportSize-vec2(0.5);\n"
 /* A wall fitting can have its front graphic in a page of its own, which
  * lies on the wall in perspective. Neighbours are further apart where one
  * output pixel covers several of the page. */
 " bool turned=false;ivec2 origin=ivec2(0),limit=ivec2(223,135),stride=ivec2(1);float turnedCode=0.0;\n"
 /* The side bands have no source page. The grid gives their walls. */
 " bool band=stoneMapsReady==2&&vSpriteLayer== -1.0&&(sourceMaterial==0.0||sourceMaterial==1.0||sourceMaterial==7.0);\n"
 " if(sourceFramePaint==1&&(band||(stoneMapsReady==1&&vSpriteLayer<0.0&&sourceMaterial==0.0))&&ornamentSample.a<=0.5&&stoneTextCount>0){\n"
 "  vec2 screen=vec2(gl_FragCoord.x,viewportSize.y-gl_FragCoord.y),face,wide;StonePlace wall=stonePlace(screen,band?-1:0);int page=band&&wall.kind==1?stoneFloorFace(wall,face,wide):stoneFace(wall,screen,face,wide);\n"
 /* A door frame stands in front of the wall. */
 "  if(band&&abs(n.y)<0.5&&abs(fract(dot(vWorldPosition,abs(n)))-0.5)<0.25&&vDepth*tan(0.55)*stoneFocal/112.0<wall.far-0.2)page=-1;\n"
 "  if(page>=0&&stoneTexts[page].w>0.5){ivec2 from=ivec2(0,136+111*page);ivec2 apart=ivec2(clamp(ceil(wide*0.75),vec2(1),vec2(4)));face-=0.5;\n"
 "   for(int j=-1;j<=2;j++)for(int i=-1;i<=2;i++){ivec2 p=ivec2(floor(face))+ivec2(i,j)*apart;\n"
 "    if(all(greaterThanEqual(p,ivec2(0)))&&p.x<160&&p.y<111&&texelFetch(sourceOrnamentMap,from+p,0).a>0.5)turned=true;}\n"
 "   if(turned){voteAt=face;origin=from;limit=ivec2(159,110);stride=apart;turnedCode=stoneTexts[page].w;}}}\n"
 /* Only pixels near a painted fitting can change. */
 " if(sourceFramePaint==1&&vSpriteLayer<0.0&&!(ornamentSample.a>0.5&&bevel<200.0)&&\n"
 "    (turned||(stoneMapsReady==1&&sourcePainted(ivec2(clamp(voteAt/8.0,vec2(0),vec2(27.0,16.0))))))){\n"
 /* Smooth outlines. Neighbours vote on the material of each output pixel,
  * so a diagonal edge does not follow the squares of the source page. */
 "  vec2 at=voteAt;\n"
 "  ivec2 base=ivec2(floor(at));vec4 votes=vec4(0),tone[4],best=vec4(0),code=vec4(0);float open=0.0,most=0.0,missing=0.0;int beside=0;vec4 rise=vec4(0);vec3 mid=vec3(0);float height=0.0,halo=0.0;\n"
 "  vec4 slope=vec4(0),lean=vec4(0),spread=vec4(0.0001),hue[7];for(int k=0;k<4;k++)tone[k]=vec4(0);for(int h=0;h<7;h++)hue[h]=vec4(0);\n"
 "  for(int j=-1;j<=2;j++)for(int i=-1;i<=2;i++){ivec2 p=base+ivec2(i,j)*stride;\n"
 "   if(any(lessThan(p,ivec2(0)))||any(greaterThan(p,limit)))continue;\n"
 "   vec2 d=(vec2(p)-at)/vec2(stride);float w=exp(-1.1*dot(d,d));vec4 surface=turned?vec4(0):texelFetch(sourceSurfaceMap,p,0),paint=texelFetch(sourceOrnamentMap,origin+p,0);\n"
 "   float c=turned?turnedCode:round(surface.a*255.0);int owner=turned?1:sourceOwner(surface);\n"
 "   if(paint.a>0.5&&c>=200.0&&c<224.0){int k=c>=220.0?2:int(c-200.0)/4;votes[k]+=w;float s=k==2?exp(-3.0*dot(d,d)):w;tone[k]+=vec4(s*paint.rgb,s);\n"
 "    if(c==223.0){halo+=w*paint.b;paint.b=0.0;}\n"
 "    if(k==2)for(int h=0;h<7;h++)if(hue[h].a==0.0||distance(hue[h].rgb,paint.rgb)<0.02){hue[h]=vec4(paint.rgb,hue[h].a+w);break;}\n"
 "    if(k==2){float level=c==223.0?paint.a*2.0-1.0:sqrt(dot(paint.rgb,vec3(0.2126,0.7152,0.0722)));height+=w*level;rise+=w*vec4(d*level,d.x*d.x,1);mid+=w*vec3(d,level);}\n"
 "    lean[k]+=w*d.y;slope[k]+=w*d.y*paint.r;spread[k]+=w*d.y*d.y;if(w>best[k]){best[k]=w;code[k]=c;}}\n"
 "   else if(owner!=0||paint.a>0.5){open+=w;if(owner!=0&&w>most){most=w;beside=owner;}}\n"
 /* The place of a modelled fitting has no owner. It is still open beside a grate. */
 "   else missing+=w;}\n"
 "  int k=0;for(int i=1;i<4;i++)if(votes[i]>votes[k])k=i;\n"
 "  if(k==2&&code[2]<212.0)open+=missing;\n"
 /* Green on the floor or olive on a wall (progressive_olive) is moss. The grain of the stone makes
  * its edge uneven. */
 "  if(votes[2]>0.0&&k==2&&code[2]!=223.0){vec3 paint=tone[2].rgb/tone[2].a;\n"
 "   if(paint.g>0.1&&paint.g>2.5*paint.b&&(code[2]==221.0?paint.g>1.5*paint.r:paint.g>1.4*paint.r&&paint.g<1.9*paint.r)){StonePlace under=stonePlace(vec2(gl_FragCoord.x,viewportSize.y-gl_FragCoord.y),code[2]==221.0?1:band?-1:0);\n"
 "    vec2 p=under.uv*stoneTile*5.3,gx=under.gx*stoneTile*5.3,gy=under.gy*stoneTile*5.3;\n"
 "     float tuft=textureGrad(stoneMaps,vec3(p,6.0),gx,gy).a+0.5*textureGrad(stoneMaps,vec3(p*2.7,6.0),gx*2.7,gy*2.7).a-0.75;\n"
 "     mossy=votes[2]/max(open,0.001)*exp(9.0*tuft);open=votes[2]/max(mossy,0.001);mossy=clamp(0.5*log(max(mossy,1.0)),0.001,1.0);}}\n"
 /* A plate of metal on a wall stands out a little: its edge is round and it
  * darkens the stone right beside and below it. */
 "  if(turned&&turnedCode==220.0&&votes[2]>0.0&&open>0.0){vec3 paint=tone[2].rgb/tone[2].a;\n"
 "   if((paint.r>0.10&&paint.r>1.8*paint.b)||(paint.g>0.10&&min(paint.g,paint.b)>2.5*paint.r)||distance(paint,vec3(180,170,158)/255.0)<0.02){plateEdge=vec3(mid.xy/rise.w,smoothstep(0.0,0.5,min(open,rise.w)/(open+rise.w)));\n"
 "    if(votes[2]<open){plateShade=plateEdge.z*(0.45+0.50*(1.0-smoothstep(-0.9,0.5,plateEdge.y)));plateEdge=vec3(0);}}}\n"
 "  if(votes[k]>0.0&&votes[k]>=open){fixture=true;ornamentSample=vec4(tone[k].rgb/tone[k].a,1.0);bevel=code[k];sourceMaterial=12.0;sourceColor=vec3(1);\n"
 "   fixtureSlope=(slope[k]-lean[k]*ornamentSample.r)/spread[k];\n"
 /* Where iron meets wood: the way to the middle of the iron and how near the edge is. */
 "   if(votes[1]>0.0&&votes[2]>0.0&&!turned)nail=vec3(mid.xy/rise.w,clamp(2.0*min(votes[1],rise.w)/(votes[1]+rise.w),0.0,1.0));\n"
 /* The same vote between the colors of a fitting. Their edges become smooth
  * curves too, instead of the squares of the source page. */
  /* DUNVIEW.C F0107 puts the champion in a box of 32 by 29 pixels on the
  * mirror ahead. Faces need softer shades than locks do. */
 "   portrait=!turned&&bevel==222.0&&votes[2]>0.0&&all(greaterThan(voteAt,vec2(95.0,34.0)))&&all(lessThan(voteAt,vec2(128.0,64.0)));\n"
 "   if(k==2){vec4 sum=vec4(0);for(int h=0;h<7;h++){float share=pow(hue[h].a/votes[2],portrait?2.6:5.0);sum+=share*vec4(hue[h].rgb,1.0);}ornamentSample.rgb=sum.rgb/sum.a;}\n"
 "   if(k==2){fixtureHeight=height/rise.w;fixtureHalo=halo/rise.w;}\n"
 "   if(k==2)fixtureRise=(rise.xy-mid.xy*mid.z/rise.w)/max(rise.z,0.05);}\n"
 "  else if(ornamentSample.a>0.5&&beside!=0){ornamentSample=vec4(0);bevel=255.0;sourceMaterial=beside==1?0.0:beside==2?1.0:7.0;\n"
 "   sourceColor=beside==1?sourceWallColor:beside==2?sourceFloorColor:sourceCeilingColor;}\n"
 "  else fixture=ornamentSample.a>0.5&&bevel>=200.0;}\n"
 /* A plate, grate or fire pit is modelled, so its graphic gives way to the
  * floor. */
 " if(ornamentSample.a>0.5&&bevel==221.0&&stoneHearthPaint(stonePlace(vec2(gl_FragCoord.x,viewportSize.y-gl_FragCoord.y),1))){\n"
 "  fixture=false;ornamentSample=vec4(0);bevel=255.0;sourceMaterial=1.0;sourceColor=sourceFloorColor;n=vec3(0,1,0);}\n"
 "#endif\n"
 " float fixtureKind=fixture?floor((bevel-200.0)/4.0):-1.0;\n"
 " bool recess=fixtureKind==6.0;if(recess){ornamentSample=vec4(0);sourceMaterial=0.0;sourceColor=sourceWallColor;bevel=255.0;fixture=false;}\n"
 " if(fixtureKind==3.0){bool roof=bevel>213.5;ornamentSample=vec4(0);sourceMaterial=roof?7.0:1.0;\n"
 "  sourceColor=roof?sourceCeilingColor:sourceFloorColor;n=vec3(0,roof?-1:1,0);bevel=255.0;}\n"
 " vec3 v=normalize(vec3(cameraXZ.x-vWorldPosition.x,viewHeight-vWorldPosition.y,cameraXZ.y-vWorldPosition.z));\n"
 " float layer=(sourceMaterial==7.0||(sourceSmoothSurfaces==1&&ornamentSample.a>0.5))?0.0:sourceMaterial;\n"
 " if(vSpriteLayer== -1.0&&(int(sourceMaterial)==0||int(sourceMaterial)==1||int(sourceMaterial)==7)&&(stoneReliefMask&(1<<int(sourceMaterial)))!=0)uv*=0.5;\n"
 " vec2 scanUV=uv; sourceFloor=sourceFloor&&sourceMaterial==1.0;\n"
 /* Carved stone. Without a source page the lateral view decides from
  * the grid which surface each pixel shows. */
 " bool carved=stoneMapsReady!=0&&vSpriteLayer== -1.0&&ornamentSample.a<=0.5&&\n"
 "  (sourceMaterial==0.0||sourceMaterial==1.0||sourceMaterial==7.0);\n"
 " StonePlace place;vec2 stoneUv=vec2(0);float stoneLayer=0.0,stoneTop=1.0,stoneOpen=1.0,stoneFade=0.0;\n"
 " vec4 stoneSkin=vec4(0),stoneForm=vec4(0);\n"
 "#ifdef CARVED_STONE\n"
 " if(carved){sourceFloor=false;\n"
 "  int kind=stoneMapsReady==2?-1:sourceMaterial==0.0?0:sourceMaterial==1.0?1:2;\n"
 "  place=stonePlace(vec2(gl_FragCoord.x,viewportSize.y-gl_FragCoord.y),kind);\n"
 "  if(kind>=0&&place.kind!=0){sourceMaterial=place.kind==1?1.0:7.0;sourceColor=place.kind==1?sourceFloorColor:sourceCeilingColor;}\n"
 "  float plane=place.far;if(kind>=1)stonePit(place);\n"
 "  vec2 frag=vec2(gl_FragCoord.x,viewportSize.y-gl_FragCoord.y),lampAt=cameraXZ+cameraForward*stoneLamp.x+vec2(-cameraForward.y,cameraForward.x)*stoneLamp.y;\n"
 /* A niche or a flight of stairs decides for itself which pixels it covers.
  * The wall beside a flight reaches from the floor to the ceiling. */
 "  if((stoneRoomCount>0||stoneRail!=0)&&kind>=0){StonePlace inner=stonePlace(frag,-1);\n"
 "   if(stoneRoom(inner,frag,lampAt,stoneLamp.z)||recess||roomFace>=4){place=inner;sourceMaterial=place.kind==1?1.0:place.kind==2?7.0:0.0;\n"
 "    sourceColor=place.kind==1?sourceFloorColor:place.kind==2?sourceCeilingColor:sourceWallColor;}}\n"
 /* The original leaves everything more than three squares ahead black. Show
  * the walls there as well, until they fade, and the closed doors. */
 "  if(kind>=1&&plane>3.9&&roomPart<0){StonePlace beyond=stonePlace(frag,-1);\n"
 /* The source leaves some pixels beside a nearer front black. Look past it.
  * The side of a wall ends where the grid says. */
 "   bool front=abs(dot(beyond.n.xz,cameraForward))>0.5;\n"
 "   for(int i=2;i<=19&&front&&beyond.kind==0&&beyond.far<4.7;i++){stoneAside=float(i/2)*(i%2==0?1.2:-1.2);beyond=stonePlace(frag,-1);}stoneAside=0.0;\n"
 "   if(beyond.kind==0&&(beyond.far>4.7||!front)&&beyond.far<min(plane,9.0)){\n"
 "    bool door=stoneShutAt(ivec2(floor(beyond.at.xz-beyond.n.xz*0.05)));\n"
 "    if(!door||stoneFarDoor(beyond,frag)){place=beyond;sourceMaterial=0.0;sourceColor=sourceWallColor;}}}\n"
 "  if(kind<0){\n"
 "   stoneRoom(place,frag,lampAt,stoneLamp.z);\n"
 /* Door frames stand in front of the walls that the grid gives. */
 "   float height=vWorldPosition.y+0.5;vec3 side=abs(n.x)>0.5?vec3(0,0,1):vec3(1,0,0);\n"
 "   vec2 at=vec2(dot(vWorldPosition,side),height*0.75)/stoneTile,gx=dFdx(at),gy=dFdy(at);\n"
 "   float z=vDepth*tan(0.55)*stoneFocal/112.0;\n"
 "   bool slab=abs(fract(dot(vWorldPosition,abs(n)))-0.5)<0.25;\n"
 "   if(slab&&abs(n.y)<0.5&&z<place.far-0.2){roomPart=-1;place.kind=0;place.far=z;place.n=n;place.t=side;place.b=vec3(0,1,0);\n"
 "    place.at=vec3(vWorldPosition.x,mix(stoneGround,stoneRoof,height),vWorldPosition.z);place.uv=at;place.gx=gx;place.gy=gy;}\n"
 "   else if(place.kind>=1)stonePit(place);\n"
 "   sourceMaterial=place.kind==1?1.0:place.kind==2?7.0:0.0;\n"
 "   sourceColor=place.kind==1?sourceFloorColor:place.kind==2?sourceCeilingColor:sourceWallColor;}\n"
 "  if(stoneRails(place,frag,lampAt,stoneLamp.z)){sourceMaterial=0.0;sourceColor=sourceWallColor;}\n"
 "  hearth.part=0;hearth.iron=0.0;hearth.glow=vec3(0);if(place.kind==1&&roomPart<0)stoneFloorSet(place);\n"
 "  n=place.n;stoneLayer=float(place.kind*2);stoneFade=(roomPart>=3||hearth.part>0?0.0:1.0)*(1.0-smoothstep(4.0,8.0,place.far));\n"
 "  vec3 toward=-normalize(place.ray);\n"
 "  vec2 into=-vec2(dot(toward,place.t),dot(toward,place.b))*(stoneDepth/stoneTile*stoneFade*smoothstep(0.08,0.34,dot(toward,n)))/max(dot(toward,n),0.16);\n"
 "  stoneUv=stoneTrace(place.uv,into,stoneLayer,stoneLevel(place.gx,place.gy),stoneTop);\n"
 /* The relief must not look past the foot or the top of a wall, into a course
  * that is not there. The sides of a pit lie outside that range. */
 "  float past=0.0;if(place.kind==0&&roomPart<0&&farDoor==0&&place.uv.y>=0.0&&place.uv.y<=0.75/stoneTile){float y=clamp(stoneUv.y,0.002,0.75/stoneTile-0.006);past=abs(stoneUv.y-y);stoneUv.y=y;}\n"
 "  stoneSkin=textureGrad(stoneMaps,vec3(stoneUv,stoneLayer),place.gx,place.gy);\n"
 "  stoneForm=textureGrad(stoneMaps,vec3(stoneUv,stoneLayer+1.0),place.gx,place.gy);\n"
 "  stoneForm.xy=stoneForm.xy*2.0-1.0;stoneOpen=stoneForm.w;\n"
 "  if(past>0.0){past=smoothstep(0.0,0.008,past);stoneForm.xy*=1.0-past;stoneOpen*=1.0-0.5*past;stoneSkin.rgb*=1.0-0.40*past;}\n"
 "  if(roomPart==3){\n"
 "   vec2 slow=place.uv*vec2(0.5,0.12),fine=place.uv*vec2(3.8,0.2);float bend=textureGrad(stoneMaps,vec3(slow,6.0),place.gx*0.5,place.gy*0.5).a;\n"
 "   vec4 fibre=textureGrad(stoneMaps,vec3(fine,6.0),place.gx*3.8,place.gy*3.8);float ring=0.5+0.5*sin(60.0*place.uv.x+34.0*bend);\n"
 "   stoneSkin.rgb=mix(vec3(0.34,0.22,0.135),vec3(0.60,0.42,0.27),clamp(0.25+0.55*(1.0-ring*ring)+0.9*(fibre.a-0.5),0.0,1.0));\n"
 "   stoneForm=vec4(0.0,0.0,0.62,1.0);}\n"
 "  if(farDoor>0)stoneFarDoorSkin(place,stoneSkin,stoneForm,stoneOpen);\n"
 "  if(roomPart==7){stoneSkin.rgb=vec3(0.40,0.45,0.27);stoneForm=vec4(0.0,0.0,0.36,1.0);}\n"
 /* Close surfaces add the plain rock at a finer scale. One level is enough
  * for this grain and avoids two anisotropic lookups on most of the view. */
 "  float close=(1.0-smoothstep(1.4,3.4,place.far))*(place.kind==2?0.3:1.0);\n"
 "  if(close>0.0&&roomPart!=3&&roomPart<6){vec2 at=stoneUv.yx*5.0+vec2(0.37,0.11);\n"
 "   float fine=stoneLevel(place.gx*5.0,place.gy*5.0);\n"
 "   vec4 skin=textureLod(stoneMaps,vec3(at,6.0),fine);\n"
 "   vec4 form=textureLod(stoneMaps,vec3(at,7.0),fine);\n"
 "   stoneForm.xy+=(form.yx*2.0-1.0)*0.5*close;stoneOpen*=mix(1.0,form.w,0.5*close);\n"
 "   stoneSkin.rgb*=mix(vec3(1),clamp(skin.rgb/0.80,0.5,1.3),0.6*close);}\n"
 "  if(hearth.part>0){stoneSkin.rgb*=pow(hearth.base,vec3(0.4545));stoneOpen*=hearth.open;\n"
 "   if(hearth.part==3){stoneSkin.rgb=pow(hearth.base,vec3(0.4545));stoneForm=vec4(0,0,0.7,1);}\n"
 "   if(hearth.iron>0.0){stoneForm.z=mix(stoneForm.z,0.46,hearth.iron);}}\n"
 "  else if(roomPart>=0){stoneOpen*=roomHit.open;stoneSkin.rgb*=pow(max(roomHit.base,0.0),0.4545);}\n"
 "  else{vec2 cut=stoneText(place,vec2(gl_FragCoord.x,viewportSize.y-gl_FragCoord.y));\n"
 "   if(cut.x+cut.y>0.0){float deep=smoothstep(0.22,0.58,cut.x),lit=0.55*smoothstep(0.2,0.7,cut.y)*(1.0-deep);\n"
 "    stoneSkin.rgb*=pow((1.0-0.86*deep)*(1.0+0.9*lit),0.4545);stoneOpen*=1.0-0.6*deep;}}}\n"
 "#endif\n"
 "#ifdef CARVED_STONE\n"
 " if(carved&&plateShade>0.0&&place.kind==0){stoneOpen*=1.0-plateShade;stoneSkin.rgb*=1.0-0.6*plateShade;}\n"
 "#endif\n"
 /* Lintel and jambs of the door ahead. Dressed stone keeps the joints of
  * the ReDMCSB DUNVIEW.C F0124 graphics G091 and G087. Color marks metal. */
 " float fixtureStone=0.0,fixtureGloss=1.0,fixtureGlow=0.0,fixtureWet=0.0;\n"
 "#ifdef CARVED_STONE\n"
 " if(carved)fixtureGloss+=1.5*hearth.iron;\n"
 "#endif\n"
 " bool framed=stoneMapsReady!=0&&sourceFramePaint==1&&vSpriteLayer<0.0&&ornamentSample.a>0.5;\n"
 /* The torch replaces every other light on these pixels. */
 " bool torchOnly=stoneMapsReady!=0&&(carved||framed);\n"
 "#ifdef CARVED_STONE\n"
 " if(framed){vec2 at=(vec2(gl_FragCoord.x,viewportSize.y-gl_FragCoord.y)-stoneView.xy)/stoneView.z;\n"
 "  vec2 side=vec2(-cameraForward.y,cameraForward.x);float z=stoneBack+(fixture?mod(bevel,4.0)-0.2:0.8);z=max(z,1.0);\n"
 "  vec2 ground=cameraXZ+cameraForward*(z-stoneBack)+side*(at.x*z/stoneFocal);\n"
 "  place.kind=3;place.far=z;place.at=vec3(ground.x,(stoneFootRow-at.y)*z/stoneFocal,ground.y);\n"
 "  place.n=vec3(-cameraForward.x,0,-cameraForward.y);place.t=vec3(side.x,0,side.y);place.b=vec3(0,1,0);\n"
 "  place.ray=vec3(cameraForward.x,0,cameraForward.y)+place.t*at.x/stoneFocal+vec3(0,(stoneFootRow-at.y)/stoneFocal,0);\n"
 "  place.uv=vec2(at.x,-at.y)*z/stoneFocal*1.6;place.gx=vec2(z/(stoneFocal*stoneView.z)*1.6,0);place.gy=place.gx.yx;\n"
 "  stoneSkin=textureGrad(stoneMaps,vec3(place.uv,6.0),place.gx,place.gy);\n"
 "  stoneForm=textureGrad(stoneMaps,vec3(place.uv,7.0),place.gx,place.gy);\n"
 "  stoneForm.xy=stoneForm.xy*2.0-1.0;stoneOpen=stoneForm.w;\n"
 "  if(fixtureKind==5.0){vec2 frag=vec2(gl_FragCoord.x,viewportSize.y-gl_FragCoord.y);place=stonePlace(frag,bevel==221.0?1:0);z=place.far;}\n"
 "  if(bevel>=144.0)sourceColor=sourceWallColor;\n"
 /* A beam on a wooden door, as progressive_fixture_paint marks it. */
 "  float beam=0.0;vec2 along=vec2(0.0,1.0);\n"
 "  if(fixtureKind==1.0&&ornamentSample.r>0.01){float turn=ornamentSample.b/ornamentSample.r;beam=clamp(1.0-ornamentSample.g/ornamentSample.r,0.0,1.0);\n"
 "   if(beam>0.5)along=turn<0.25?vec2(1.0,0.0):vec2(0.83,turn<0.75?0.558:-0.558);ornamentSample.rgb=ornamentSample.rrr;}\n"
 "  float top=max(ornamentSample.r,max(ornamentSample.g,ornamentSample.b)),low=min(ornamentSample.r,min(ornamentSample.g,ornamentSample.b));\n"
 "  float paint=dot(ornamentSample.rgb,vec3(0.2126,0.7152,0.0722));\n"
 "  if(fixtureKind==1.0){vec2 p=vec2(at.x,-at.y)*z/stoneFocal;float px=z/(stoneFocal*stoneView.z);\n"
 /* Boards: slow bends, growth rings and fine fibres along the grain. */
 "   vec2 across=vec2(along.y,-along.x),gx=px*vec2(across.x,along.x),gy=px*vec2(across.y,along.y);p=vec2(dot(p,across),dot(p,along))+(beam>0.5?vec2(0.37,0.21)*(1.0+along.y):vec2(0.0));\n"
 "   vec2 slow=vec2(0.8,0.16),fine=vec2(6.0,0.32);\n"
 "   float bend=textureGrad(stoneMaps,vec3(p*slow,6.0),gx*slow,gy*slow).a;\n"
 "   vec4 fibre=textureGrad(stoneMaps,vec3(p*fine+vec2(0.3,0.1),6.0),gx*fine,gy*fine);\n"
 "   float phase=95.0*p.x+34.0*bend,sharp=1.0-smoothstep(0.25,1.6,95.0*px);\n"
 "   float ring=0.5+0.5*sin(phase)*sharp;ring*=ring;\n"
 "   float tone=clamp(0.25+0.55*(1.0-ring)+0.9*(fibre.a-0.5),0.0,1.0);\n"
 "   ornamentSample.rgb=mix(vec3(0.35,0.262,0.19),vec3(0.66,0.515,0.385),tone)*(0.85+0.15*mod(bevel,4.0))*mix(bevel>=206.0?0.70:0.42,1.05,smoothstep(0.02,0.50,paint));\n"
 "   stoneForm=vec4(-0.22*cos(phase)*sharp*ring+0.5*(fibre.a-0.5),0.0,0.58+0.2*ring,clamp(paint/0.3,0.2,1.0));\n"
 /* The edges of boards and beams catch the light beside a dark joint. */
 "   if(bevel<206.0)stoneForm.xy+=clamp(-2.2*vec2(fixtureRise.x,-fixtureRise.y),-0.6,0.6);\n"
 /* Beams are older and darker, with round edges and a soft shadow below. */
 "   if(along.x>0.1)stoneForm.xy=across*stoneForm.x+along*stoneForm.y;\n"
 /* Not beside a nail, which is no wood and has no beam. */
 "   if(fwidth(fixtureKind)==0.0)stoneForm.xy-=0.75*clamp(vec2(dFdx(beam),dFdy(beam))*stoneView.z,-1.0,1.0);\n"
 "   ornamentSample.rgb*=mix(vec3(1.0),vec3(0.80,0.74,0.68),beam);\n"
 "   {float under=0.6*nail.z*(1.0-smoothstep(-0.9,0.5,nail.y));stoneOpen*=1.0-under;ornamentSample.rgb*=1.0-0.6*under;}\n"
 "   if(beam<0.9){float shade=0.0;vec2 from=at+vec2(112.0,0.0)+vec2(1.0,-2.4)-0.5;ivec2 base=ivec2(floor(from));vec2 f=from-vec2(base);\n"
 "    for(int j=0;j<2;j++)for(int i=0;i<2;i++){vec4 by=texelFetch(sourceOrnamentMap,clamp(base+ivec2(i,j),ivec2(0),limit),0);\n"
 "     if(by.a>0.5&&by.r>0.05&&by.g<0.5*by.r)shade+=(i==0?1.0-f.x:f.x)*(j==0?1.0-f.y:f.y);}\n"
 "    ornamentSample.rgb*=1.0-0.42*shade*(1.0-beam);stoneOpen*=1.0-0.5*shade*(1.0-beam);stoneForm.w*=1.0-0.5*shade*(1.0-beam);}}\n"
 "  else if(fixtureKind==2.0||fixtureKind==5.0){vec2 p=vec2(at.x,-at.y)*z/stoneFocal*2.6,gx=vec2(z/(stoneFocal*stoneView.z)*2.6,0),gy=gx.yx;\n"
 /* The pits of a turned fitting follow its own wall. */
 "   if(turned){p=place.uv*stoneTile*2.6;gx=place.gx*stoneTile*2.6;gy=place.gy*stoneTile*2.6;}\n"
 /* Metal and painted fittings: relief from the drawing, fine pits. */
 "   vec4 skin=textureGrad(stoneMaps,vec3(p,6.0),gx,gy),form=textureGrad(stoneMaps,vec3(p,7.0),gx,gy);\n"
 "   if(portrait){skin.r=0.80;form=vec4(0.5,0.5,0.5,1.0);fixtureRise*=0.35;}\n"
 "   vec2 lift=clamp(-1.5*vec2(fixtureRise.x,-fixtureRise.y),-0.62,0.62);\n"
 "   stoneForm=vec4(lift+(form.xy*2.0-1.0)*0.30,0.40+0.12*form.w,clamp(0.35+1.6*paint,0.35,1.0));\n"
 /* The palette has a pure brown and a pure yellow. In warm light they turn
  * orange, so give them the colors of timber and gold. */
 /* Doors are of rolled steel: smoother than the rock, cool, with a faint grain along the
  * plates and a broad shine. */
 "   bool steel=fixtureKind==2.0&&!turned;\n"
 "   if(steel){vec2 roll=vec2(0.35,5.0);float streak=textureGrad(stoneMaps,vec3(p*roll,6.0),gx*roll,gy*roll).a-0.5;\n"
 "    stoneForm.xy=lift*1.25+(form.xy*2.0-1.0)*0.07;stoneForm.z=0.34+0.10*form.w;skin.r=0.80*(0.96+0.5*streak)*mix(1.0,skin.r/0.80,0.25);}\n"
 /* A nail is only two source pixels wide. Make it a round head. */
 "   if(nail.z>0.0)stoneForm.xy=mix(stoneForm.xy,clamp(1.1*vec2(-nail.x,nail.y),-0.8,0.8),nail.z);\n"
 "   if(plateEdge.z>0.0)stoneForm.xy=mix(stoneForm.xy,clamp(0.9*vec2(-plateEdge.x,plateEdge.y),-0.8,0.8),plateEdge.z);\n"
 "   vec3 parts=ornamentSample.rgb;float mirror=0.0;\n"
 "   if(bevel==222.0&&!portrait&&paint>0.15&&top-low<0.6*top){float glass=0.0,all=0.0;\n"
 "    for(int j=-3;j<=3;j++)for(int i=-3;i<=3;i++){ivec2 p=ivec2(floor(voteAt))+ivec2(i,j);if(any(lessThan(p,ivec2(0)))||any(greaterThan(p,limit)))continue;\n"
 "     vec4 by=texelFetch(sourceOrnamentMap,origin+p,0);float w=exp(-0.16*float(i*i+j*j));all+=w;if(by.a>0.5&&min(by.g,by.b)>0.25&&min(by.g,by.b)>1.5*by.r)glass+=w;}\n"
 "    mirror=(1.0-smoothstep(0.25,0.6,(top-low)/top))*smoothstep(0.05,0.2,glass/max(all,0.001))*smoothstep(0.15,0.3,paint);}\n"
 "   if(bevel!=221.0){float share=ornamentSample.g/max(ornamentSample.r,0.001),dull=1.0-smoothstep(0.35,0.6,ornamentSample.b/max(top,0.001));\n"
 "    float timber=dull*smoothstep(0.20,0.32,share)*(1.0-smoothstep(0.60,0.75,share)),gold=dull*smoothstep(0.70,0.90,share)*(1.0-smoothstep(1.1,1.3,share));\n"
 "    ornamentSample.rgb=mix(mix(ornamentSample.rgb,top*vec3(0.76,0.52,0.31)*(turned?1.0:1.0+0.8*clamp(z-1.9,0.0,0.9)-0.5*clamp(z-2.8,0.0,1.0)),timber),top*vec3(0.98,0.76,0.40),gold);\n"
 "    stoneForm.z=mix(mix(stoneForm.z,0.62,timber),0.36,gold);\n"
 "    if(turned&&bevel==220.0){vec2 worn=textureGrad(stoneMaps,vec3(p*0.55,7.0),gx*0.55,gy*0.55).xy*2.0-1.0;stoneForm.xy+=worn*0.14*(gold+timber);stoneForm.z=mix(stoneForm.z,mix(0.48,0.34,gold),max(gold,timber));plateGloss=0.9*gold+0.1*timber;}\n"
 /* The palette of a portrait has one red and one yellow, for lips, cloth,
  * hair and skin alike. Calmer paints suit a face by torchlight. */
 "    if(portrait){float red=(1.0-smoothstep(0.15,0.35,share))*dull*smoothstep(0.3,0.6,top);\n"
 "     ornamentSample.rgb=mix(mix(ornamentSample.rgb,top*vec3(0.52,0.115,0.075),red),top*vec3(0.88,0.62,0.36),dull*smoothstep(0.55,0.68,share)*(1.0-smoothstep(1.1,1.3,share)));stoneForm.z=0.55;}\n"
 /* Red shades a brown or yellow plate and its keyhole: use dark bronze there.
  * Other red stays red, as in the portraits of the Hall of Champions. */
 "    if(bevel!=222.0&&fixtureKind!=2.0&&share<0.15&&dull>0.9&&top>0.25){float plates=0.0;for(int k=0;k<8;k++){vec2 way=vec2(cos(float(k)*0.7854),sin(float(k)*0.7854))*(k%2==0?2.0:3.5);\n"
 "      vec4 by=texelFetch(sourceOrnamentMap,origin+clamp(ivec2(floor((turned?voteAt+0.5:at+vec2(112.0,0.0))+way)),ivec2(0),limit),0);\n"
 "      if(by.a>0.5&&by.r>0.35&&by.g>0.22*by.r&&by.b<0.5*by.r)plates+=1.0;}\n"
 "     ornamentSample.rgb=mix(ornamentSample.rgb,vec3(0.30,0.17,0.08),clamp(plates*0.5,0.0,1.0));}\n"
 /* The pure greens and blues are emerald, turquoise, and the glass of mirrors. */
 "    float cool=smoothstep(1.25,1.8,max(ornamentSample.g,ornamentSample.b)/max(ornamentSample.r,0.02))*smoothstep(0.3,0.5,top-low);\n"
 "    float green=smoothstep(1.3,1.8,ornamentSample.g/max(ornamentSample.b,0.02)),deep=1.0-smoothstep(0.25,0.6,ornamentSample.g/max(ornamentSample.b,0.02));\n"
 "    vec3 stone=mix(mix(bevel==222.0?vec3(0.40,0.55,0.60):vec3(0.26,0.58,0.54),bevel==222.0?vec3(0.11,0.18,0.23):vec3(0.13,0.21,0.40),deep),vec3(0.06,0.42,0.20),green)*top;\n"
 /* The stones on doors are two source pixels wide. In warm light only a
  * strong blue still looks blue. */
 "    if(fixtureKind==2.0&&green<0.5)stone=mix(vec3(0.16,0.80,1.50),vec3(0.05,0.28,2.20),deep)*top;\n"
 /* A lock of turquoise, or an inlay: polished, with thin brown veins. */
 "    if(turned&&bevel==220.0&&green<0.5){vec2 q=p*0.45,qx=gx*0.45,qy=gy*0.45;float web=abs(textureGrad(stoneMaps,vec3(q,6.0),qx,qy).a-0.5);\n"
 "     float cloud=textureGrad(stoneMaps,vec3(q*0.4+0.3,6.0),qx*0.4,qy*0.4).a-0.5;\n"
 "     stone=mix(vec3(0.07,0.46,0.58),vec3(0.06,0.17,0.46),deep)*top*(1.0+0.8*cloud);stone=mix(stone,vec3(0.13,0.09,0.06),0.6*(1.0-smoothstep(0.0,0.035,web)));\n"
 "     stoneForm.xy=mix(stoneForm.xy,0.35*lift,0.8*cool*(1.0-plateEdge.z));plateGloss=max(plateGloss,0.8*cool);}\n"
 "    ornamentSample.rgb=mix(ornamentSample.rgb,stone,0.97*cool);stoneForm.z=mix(stoneForm.z,0.24,cool);}\n"
 "   ornamentSample.rgb=mix(vec3(0.92,1.0,1.10)*sqrt(paint)*0.80,ornamentSample.rgb*vec3(1.0,1.04,1.10)*1.25,fixtureKind==5.0?0.85:0.55)*(bevel>=220.0&&bevel!=222.0&&!turned?1.0+0.35*clamp(z-1.9,0.0,2.0):1.0)*(bevel==221.0?1.25:1.0)*mix(1.0,clamp(skin.r/0.80,0.6,1.2),0.7);\n"
 /* The slab of a stone lock is plain rock (dm1_modern_stone_lock). */
 "   if(turned&&bevel==220.0&&distance(parts,vec3(180,170,158)/255.0)<0.02){ornamentSample.rgb=vec3(0.78,0.66,0.48)*(0.55+0.9*skin.a);\n"
 "    stoneForm.xy=mix((form.xy*2.0-1.0)*1.0,stoneForm.xy,plateEdge.z);stoneForm.z=0.62;stoneForm.w=form.w;fixtureStone=1.0;}\n"
 "   if(steel){float gray=1.0-smoothstep(0.12,0.35,(top-low)/max(top,0.001));ornamentSample.rgb*=mix(vec3(1),vec3(0.66,0.75,0.89),gray);fixtureGloss=mix(1.0,3.0,gray);}\n"
 /* Moss: small cushions, thin and dark at the edge. They are fewer and larger
  * far away, where small ones would melt into one flat green. */
 "   if(mossy>0.0){vec2 fine=vec2(mix(4.7,2.1,smoothstep(1.4,2.6,z)));vec4 knob=textureGrad(stoneMaps,vec3(p*fine,7.0),gx*fine,gy*fine);float hill=textureGrad(stoneMaps,vec3(p*fine,6.0),gx*fine,gy*fine).a;\n"
 "    ornamentSample.rgb=mix(vec3(0.13,0.15,0.045),vec3(0.30,0.36,0.10),clamp(0.5+7.0*(hill-0.5),0.0,1.0))*mix(0.6,1.0,mossy);sourceColor=vec3(1);\n"
 "    stoneForm=vec4((knob.xy*2.0-1.0)*2.4+(form.xy*2.0-1.0)*0.8,0.60,clamp(1.0-4.0*(1.0-knob.w),0.25,1.0)*mix(0.6,1.0,mossy));fixtureGloss=0.8;fixtureStone=1.0;}\n"
 "   else\n"
 /* The amalgam: veins of polished copper out of a black hole. Red marks
  * their folds, green the Power Gem, a ruby with a light inside. */
 "   if(bevel==223.0){float metal=smoothstep(0.05,0.35,fixtureHeight),gem=smoothstep(0.35,0.65,parts.g);\n"
 "    stoneForm=vec4(clamp(-5.0*vec2(fixtureRise.x,-fixtureRise.y),-0.85,0.85)+(form.xy*2.0-1.0)*0.35,0.30,mix(0.35,1.0,fixtureHeight));\n"
 "    ornamentSample.rgb=mix(vec3(0.010,0.008,0.007),mix(vec3(0.50,0.25,0.13),vec3(0.26,0.08,0.04),parts.r)*mix(0.55,1.0,fixtureHeight)*mix(1.0,skin.r/0.80,0.8),metal);\n"
 "    ornamentSample.rgb=mix(ornamentSample.rgb,vec3(0.42,0.004,0.002),gem);fixtureGloss=mix(1.0,mix(4.0,0.5,gem),metal);fixtureGlow=gem*(0.35+0.95*pow(fixtureHalo,3.0))+0.35*fixtureHalo*metal*(1.0-gem);fixtureStone=1.0;}\n"
 /* Colored marks in the floor. Blue is a puddle, green is slime, and brown is
  * the rusty iron of a grate over black holes. */
 "   else if(bevel==221.0&&top-low>0.2*top&&top>0.05){float most=max(parts.g,parts.b),wet=smoothstep(1.2,1.6,most/max(parts.r,0.02)),blue=wet*smoothstep(0.9,1.2,parts.b/max(parts.g,0.02));\n"
 "    vec3 rust=mix(vec3(0.20,0.155,0.13),vec3(0.36,0.235,0.155),smoothstep(0.35,0.75,skin.r))*mix(0.55,1.25,smoothstep(0.05,0.35,paint));\n"
 "    ornamentSample.rgb=mix(rust,mix(vec3(0.21,0.27,0.065)*mix(0.5,1.5,form.w),vec3(0.13,0.17,0.18)*(0.8+0.5*form.w),blue),wet)*(1.0+1.3*clamp(z-1.9,0.0,2.0));sourceColor=vec3(1);\n"
 "    stoneForm=mix(vec4(stoneForm.xy,0.50,stoneForm.w),vec4((form.xy*2.0-1.0)*mix(0.45,0.05,blue),mix(0.30,0.16,blue),1.0),wet);\n"
 "    fixtureGloss=mix(2.0,mix(3.0,6.0,blue),wet);fixtureWet=blue;fixtureStone=1.0;}\n"
 "   else\n"
 /* The gray streaks on the glass of a mirror are its shine, not stone. */
 "   if(mirror>0.0){vec3 shine=vec3(0.70,0.80,0.82);ornamentSample.rgb=mix(ornamentSample.rgb,shine,mirror);stoneForm=mix(stoneForm,vec4(0,0,0.24,1),mirror);}\n"
 "   else\n"
 /* Plates in the floor without a color of their own are stone slabs. */
 "   if(!steel&&top-low<=0.2*top&&!portrait){bool plate=bevel==221.0;stoneForm.z=form.z;if(plate)sourceColor=sourceFloorColor;\n"
 /* Gray fittings on a wall are of the same stone, with some iron among
  * them. The gray of the plain walls and floors is 0.71. */
 "    vec3 stone=textureLod(stoneMaps,vec3(place.uv,plate?2.0:0.0),12.0).rgb*mix(1.0,skin.r/0.80,plate?0.7:1.0);\n"
 /* Masks and heads are cut from the rock and take its grain. Black is lacquer,
  * but three squares away the graphics use it for the lines of a mask. */
 "    float close=plate?0.0:1.0-smoothstep(3.0,3.5,z),rock=close*smoothstep(0.10,0.35,paint),black=close*(1.0-smoothstep(0.005,0.05,paint));\n"
 "    stoneForm.xy+=close*clamp(-1.4*vec2(fixtureRise.x,-fixtureRise.y),-0.5,0.5);stoneForm.xy+=(form.xy*2.0-1.0)*0.45*rock;stoneForm.w*=mix(1.0,form.w,0.6*rock);\n"
 "    fixtureStone=plate?1.0:mix(0.7,0.88,rock);\n"
 "    ornamentSample.rgb=mix(ornamentSample.rgb,stone*clamp(plate?0.62+1.18*paint+0.10*clamp(z-1.9,0.0,3.0):1.45*paint-0.03,0.12,1.45),fixtureStone);\n"
 "    ornamentSample.rgb=mix(ornamentSample.rgb,vec3(0.05,0.055,0.065),black);fixtureGloss=1.0-0.75*black;\n"
 /* White beside a green stone with a black rim is its shine, and the black line around
  * it is the shadow of the hole it sits in. */
 "    if(!plate&&bevel!=222.0&&close>0.0&&(paint>0.8||paint<0.22)){float gem=0.0,dark=0.0,all=0.0;vec2 mid=voteAt;\n"
 "     for(int j=-3;j<=4;j++)for(int i=-3;i<=4;i++){ivec2 p=ivec2(floor(mid))+ivec2(i,j);if(any(lessThan(p,ivec2(0)))||any(greaterThan(p,limit)))continue;\n"
 "      vec2 d=vec2(p)-mid;float w=exp(-0.16*dot(d,d));vec4 by=texelFetch(sourceOrnamentMap,origin+p,0);all+=w;\n"
 "      if(by.a>0.5&&by.g>0.25&&by.g>1.5*max(by.r,by.b))gem+=w;if(by.a>0.5&&max(by.r,max(by.g,by.b))<0.05)dark+=w;}\n"
 "     float set=close*smoothstep(0.02,0.14,gem/all)*smoothstep(0.03,0.08,dark/all)*(paint>0.5?smoothstep(0.80,0.92,paint):1.0-smoothstep(0.08,0.22,paint));\n"
 "     if(set>0.0){\n"
 "      if(paint>0.5){ornamentSample.rgb=mix(ornamentSample.rgb,vec3(0.20,0.62,0.44),set);stoneForm=mix(stoneForm,vec4(-0.25,0.30,0.20,1.0),set);}\n"
 "      else{ornamentSample.rgb=max(ornamentSample.rgb,stone*0.34*set);stoneForm=mix(stoneForm,vec4(form.xy*2.0-1.0,0.6,0.9),set);}\n"
 "      fixtureGloss=mix(fixtureGloss,paint>0.5?1.5:0.3,set);fixtureStone=mix(fixtureStone,1.0,set);}}}}\n"
 "  else if(!fixture&&(bevel<144.0||top-low>0.15)){stoneForm=vec4(0,0,0.5,1);ornamentSample.rgb=pow(ornamentSample.rgb,vec3(0.8));}\n"
  /* The slot of the door the party stands in, G086, is a deep black groove in
  * the middle of the view. Its dressed stone keeps four blocks. */
 "  else{if(bevel==200.0&&abs(at.x)<17.0){float across=abs(at.x);\n"
 "    float slot=at.y<7.0?1.0:(1.0-smoothstep(2.9,3.5,across))*(1.0-smoothstep(120.6,121.4,at.y));\n"
 "    float joint=at.y<7.0?1.0:min(min(abs(at.y-35.5),abs(at.y-64.5)),min(abs(at.y-91.5),abs(across-3.9)));\n"
 "    joint=1.0-0.6*(1.0-smoothstep(0.15,0.55,joint));paint=0.43*joint*(1.0-0.97*slot);stoneOpen*=1.0-0.9*slot;fixtureGloss=1.0-slot;fixtureSlope=0.0;}\n"
 "   if(fixture)stoneForm.y+=clamp(1.6*fixtureSlope,-0.6,0.6);ornamentSample.rgb=stoneSkin.rgb*0.80*mix(vec3(1),vec3(clamp(paint/0.45,0.2,1.3)),0.85);}}\n"
 "#endif\n"
 " if(!carved&&!sourceFloor&&sourceSmoothSurfaces==1&&vDepth<6.0&&vSpriteLayer== -1.0&&(int(sourceMaterial)==0||int(sourceMaterial)==1||int(sourceMaterial)==7)){\n"
 "  if((stoneReliefMask&(1<<int(sourceMaterial)))!=0)uv=stoneRelief(uv,n,v,layer); }\n"
 /* Carved stone has its own maps, so it skips the lookups of the plain
  * material. A branch per pixel needs explicit derivatives. */
 "#ifdef CARVED_STONE\n"
 " vec2 uvAcross=dFdx(uv),uvDown=dFdy(uv);\n"
 "#define PLAIN_MAP(map,other) (carved?(other):textureGrad(map,vec3(uv,layer),uvAcross,uvDown))\n"
 "#else\n"
 "#define PLAIN_MAP(map,other) texture(map,vec3(uv,layer))\n"
 "#endif\n"
 " vec4 albedoSample=PLAIN_MAP(albedoMaps,vec4(1.0));\n"
 " if(ornamentSample.a>0.5)albedoSample=ornamentSample;\n"
 " if(vSpriteLayer< -1.1&&vSpriteLayer> -1.4&&panelPreviewReady==1)\n"
 "   albedoSample=texture(panelPreviewMap,vUv);\n"
 " if(vSpriteLayer< -1.1&&vSpriteLayer> -1.4&&albedoSample.a<0.5)discard;\n"
 " if(carved)albedoSample=vec4(stoneSkin.rgb,1);\n"
 " vec3 albedo=pow(albedoSample.rgb,vec3(2.2));\n"
 " bool rat=vTint> -5.4&&vTint< -4.8;\n"
 " bool linen=vTint> -3.25&&vTint< -2.75;\n"
 " vec4 sprite=vec4(1.0);\n"
 " if(vSpriteLayer>=0.0){\n"
 " if(vTint<0.0){ivec2 pixel=sourcePixel();\n"
 " int rectCode=(linen||rat)?(224+256*136):int(vModelPosition.z+0.5);ivec2 size=ivec2(rectCode%256,rectCode/256);\n"
 " ivec2 source=pixel-ivec2(vModelPosition.xy+vec2(0.5));\n"
 " if(any(lessThan(source,ivec2(0)))||any(greaterThanEqual(source,size)))discard;\n"
 " sprite=texelFetch(spriteMaps,ivec3(source,int(vSpriteLayer)),0);}\n"
 " else sprite=texture(spriteMaps,vec3(vUv,vSpriteLayer));\n"
 " if(sprite.a<0.5)discard;if(vTint> -1.5)albedo*=pow(sprite.rgb,vec3(2.2));}\n"
 " vec3 mapNormal=(vSpriteLayer< -1.5||vTint< -1.5)?vec3(0,0,1):PLAIN_MAP(normalMaps,vec4(0.5,0.5,1.0,1.0)).rgb*2.0-1.0;\n"
 " vec4 roughMap=(vSpriteLayer< -1.5||vTint< -1.5)?vec4(vProperties.x):PLAIN_MAP(roughnessMaps,vec4(1.0));\n"
 " if(sourceFloor){vec3 grain=roughMap.gba-vec3(0.5);\n"
 "  mapNormal=vec3(floorSlope+grain.xy*0.80,1.0);albedo=vec3(max(0.20,0.76+grain.z*0.90-0.020*joint));}\n"
 " bool masonry=sourceSmoothSurfaces==1&&vSpriteLayer== -1.0&&sourceMaterial==0.0&&abs(n.y)<0.5&&(stoneFinishMask&1)!=0;\n"
 " float stoneFinish=0.0;\n"
 " if(!carved&&sourceSmoothSurfaces==1&&vSpriteLayer== -1.0&&vDepth<6.0&&(stoneGrainMask&(1<<int(sourceMaterial)))!=0){\n"
 "  vec3 grain=texture(roughnessMaps,vec3(uv*2.0,layer)).gba-vec3(0.5);\n"
 "  float fade=1.0-smoothstep(2.0,6.0,vDepth);\n"
 "  mapNormal.xy+=grain.xy*1.3*fade;albedo*=1.0+grain.z*1.5*fade;\n"
 /* Match stone_scan_detail. The optional supersampled pass still
  * resolves to the same viewport and uses the same scan strength. */
 "  if(masonry||sourceFloor){\n"
 "   float width=samplePass==2?0.5*viewportSize.x:viewportSize.x;\n"
 "   float sy=max(0.0,-vWorldPosition.y/vDepth);\n"
 "   float spacing=width*sy*sy/(320.0*tanHalf);\n"
 "   float strength=masonry?7.0*(1.0-smoothstep(1.0,2.25,vDepth)):9.0*smoothstep(0.05,0.37,spacing);\n"
 "   mat2 rot=mat2(0.6,-0.8,0.8,0.6);\n"
 "   vec2 st=masonry?8.0*(rot*scanUV):5.0*scanUV;\n"
 "   vec3 scan=texture(roughnessMaps,vec3(st,layer)).gba-vec3(0.5);\n"
 "   vec3 pair=texture(roughnessMaps,vec3(-st.y,st.x,layer)).gba-vec3(0.5);\n"
 "   scan=(scan+vec3(pair.y,-pair.x,pair.z))*0.707107;\n"
 "   scan.xy=masonry?0.45*transpose(rot)*scan.xy:0.25*scan.xy;\n"
 "   albedo*=clamp(1.0+scan.z*strength,0.5,1.5);mapNormal.xy+=scan.xy*strength;}\n"
 "  if((stoneFinishMask&(1<<int(sourceMaterial)))!=0){\n"
 "   stoneFinish=(texture(normalMaps,vec3(uv*2.0,layer)).a-131.0/255.0)*0.45*fade;\n"
 "   if(masonry){\n"
 "    float relief=fade*smoothstep(0.415,0.520,albedoSample.a);\n"
 "    vec3 broad=roughMap.gba-vec3(0.5);\n"
 "    albedo*=1.0+relief*broad.z*3.2;mapNormal.xy+=broad.xy*5.5*relief;}}}\n"
 /* dm1_modern_lateral_mesh authenticates material 6 and 13 meshes
  * without a central writer mask. They still use the same surface
  * detail and atlas contrast as CPU draw_creature_mesh. */
 " bool skinned=vTint< -29.5;\n"
 " bool sourceMesh=vTint< -1.5&&(vSpriteLayer>=0.0||\n"
 "  (vSpriteLayer== -1.0&&(sourceMaterial==6.0||sourceMaterial==13.0)));\n"
 "#ifdef CARVED_STONE\n"
 " bool detailed=sourceMesh&&!skinned&&vUv.x>=8.0;\n"
 " bool fitted=stoneMapsReady!=0&&vTint< -2.28&&vTint> -2.34;\n"
 /* A grate, a barred window in a door and a door frame are painted on the source page
  * (F0111, F0109), in front of every fitting further away. */
 " if(fitted&&fixture&&stoneMapsReady==1&&bevel<212.0&&\n"
 "    stoneBack+mod(bevel,4.0)-0.2<dot(vModelPosition.xz-cameraXZ+cameraForward*stoneBack,cameraForward)-0.3)discard;\n"
 "#else\n"
 " const bool detailed=false;\n"
 "#endif\n"
 " bool meshDetail=sourceMesh&&!skinned&&!detailed&&meshDetailStrength>0.0;\n"
 " if(meshDetail){\n"
 " vec2 detail=texture(normalMaps,vec3(vUv*8.0,4.0)).rg*2.0-1.0;\n"
 " mapNormal=normalize(vec3(detail*meshDetailStrength,1.0));}\n"
 " bool streaks=vTint< -13.5&&vTint> -21.5&&sourceMesh;\n"
 " bool tree=vTint< -8.5&&vTint> -10.5&&sourceMesh;\n"
 " if(tree||vTint< -11.5)mapNormal=vec3(0,0,1);\n"
 " vec3 detail=vec3(0.5,0.5,0.5);\n"
 " if(vSpriteLayer< -1.5&&meshDetailStrength>0.0){\n"
 " vec3 w=abs(n);w/=max(w.x+w.y+w.z,0.0001);\n"
 " detail=meshDetailAt(vModelPosition.yz*12.0).rgb*w.x+\n"
 " meshDetailAt(vModelPosition.xz*12.0).rgb*w.y+\n"
 " meshDetailAt(vModelPosition.xy*12.0).rgb*w.z;\n"
 " mapNormal=normalize(vec3((detail.rg*2.0-1.0)*meshDetailStrength*0.25,1.0));}\n"
 /* Use posed UVs for skin, shells, bark and scales.
  * Match the primary slopes and secondary colour in screamer_detail. */
 " float surfaceVariation=0.0,fleck=0.0;\n"
 " if((tree||streaks||(vTint< -10.5&&vTint> -11.5))&&meshDetailStrength>0.0&&vDepth<3.8){\n"
 "  float dx,dy;\n"
 "  if(streaks&&vTint< -20.5){\n"
 "   float a=6.28318530718*vUv.x,w=vUv.y;\n"
 "   float waist=clamp((1.36-w)*12.5,0.0,1.0),bevor=clamp((w-1.95)*16.0,0.0,1.0);\n"
 "   float depth=(0.096+0.072*waist+0.136*bevor)*clamp((2.17-w)*16.0,0.0,1.0);\n"
 "   float flute=8.0*a,grain=193.0*w+1.4*sin(3.0*a+12.0*w);\n"
 "   float polish=0.55+0.45*cos(23.0*a+29.0*w);\n"
 "   dx=-depth*sin(flute);dy=polish*(0.055*cos(grain)+0.035*cos(1.7*grain));\n"
 "   surfaceVariation=0.62*depth*cos(flute)+0.033*polish*sin(grain);\n"
 "  }else if(streaks&&vTint< -19.5){\n"
 "   float a=6.28318530718*vUv.x,b=6.28318530718*vUv.y;\n"
 "   float h=a+0.65*sin(b),k=b+0.45*sin(2.0*a-b);\n"
 "   float ch=cos(h),ck=cos(k),bend=0.45*cos(2.0*a-b);\n"
 "   dx=0.19*ch+0.26*bend*ck;dy=0.13*(1.0-bend)*ck+0.1235*cos(b)*ch;\n"
 "   float wave=0.6*sin(h)+0.4*sin(k),crest=max(0.0,wave-0.60);\n"
 "   surfaceVariation=0.30*wave+1.35*crest*crest;\n"
 "  }else if(streaks&&vTint< -18.5){\n"
 "   float a=59.0*vUv.x+1.6*sin(31.0*vUv.y),b=44.0*vUv.y+1.4*cos(27.0*vUv.x);\n"
 "   float x=2.3*a+0.9*sin(4.0*b),y=2.8*b+1.2*sin(3.0*a);\n"
 "   float sx=sin(x),sy=sin(y),pore=max(0.0,sx*sy-0.38);\n"
 "   dx=0.25*pore*cos(x)*sy+0.145*cos(3.0*a+b);\n"
 "   dy=0.25*pore*sx*cos(y)+0.10*cos(a-b);\n"
 "   surfaceVariation=-0.07+0.17*sin(a)*cos(b)+0.07*sin(3.0*a+b)-0.58*pore*pore;\n"
 "  }else if(streaks&&vTint< -17.5){\n"
 "   vec2 q=vUv*vec2(20.0,10.0),pitch=vec2(1.0,1.7320508);\n"
 "   vec2 a=(fract(q+0.5)-0.5)*pitch,b=(fract(q)-0.5)*pitch;\n"
 "   if(dot(b,b)<dot(a,a))a=b;\n"
 "   dx=-0.65*a.x;dy=-0.65*a.y;surfaceVariation=0.20-1.5*dot(a,a);\n"
 "  }else if(streaks&&vTint< -16.5){\n"
 "   float angle=6.28318530718*vUv.x,fold=6.28318530718*vUv.y;\n"
 "   float gather=(0.62+0.38*cos(fold))*min(1.0,vUv.y*0.25);\n"
 "   float pleat=27.0*angle+1.6*sin(9.0*angle+fold);\n"
 "   float lip=3.0*fold+0.55*sin(13.0*angle+fold);\n"
 "   dx=0.21*gather*cos(pleat);dy=0.20*gather*cos(lip);\n"
 "   surfaceVariation=gather*(0.19*sin(pleat)+0.23*sin(lip));\n"
 "  }else if(streaks&&vTint< -15.5){\n"
 "   float a=6.28318530718*vUv.x,w=vUv.y,warp=2.0*a+11.0*w;\n"
 "   float ridge=13.0*a+1.4*sin(warp)+0.7*sin(31.0*w-a);\n"
 "   float fibre=2.0*ridge+0.8*sin(19.0*w+a);\n"
 "   dx=0.16*cos(ridge)+0.08*cos(fibre);dy=0.035*cos(warp)*cos(ridge);\n"
 "   surfaceVariation=0.13*sin(ridge)+0.07*sin(fibre);\n"
 "  }else if(streaks&&vTint< -14.5){\n"
 "   float a=vUv.x+17.0*vUv.y,b=0.85*vUv.x-20.0*vUv.y;\n"
 "   float ridge=3.0*a+1.3*sin(b);\n"
 "   float x=fract(0.54*b+0.19*sin(a)+0.5)-0.5,y=fract(0.70*a+0.29*cos(b)+0.5)-0.5;\n"
 "   float pit=max(0.0,1.0-24.0*(x*x+y*y));\n"
 "   float slope=0.14*cos(ridge),edge=2.3*pit;\n"
 "   dx=slope+edge*(x+y);dy=slope+edge*(y-x);\n"
 "   surfaceVariation=0.18*sin(ridge)+0.085*cos(2.0*ridge+b)-0.44*pit*pit;\n"
 "  }else if(streaks){\n"
 "   float u=vUv.x,w=vUv.y;\n"
 "    float a=1.77*u+2.6*sin(6.0*w+0.36*u),b=47.0*w+1.4*sin(0.9*u-19.0*w);\n"
 "    float sa=sin(a),cb=cos(b);\n"
 "    float row=30.0*w+0.21*sa,col=1.61*u+0.41*floor(row)+0.23*cb;\n"
 "    float x=fract(col)-0.5,y=fract(row)-0.5;\n"
 "    float pebble=max(0.0,1.0-4.0*(x*x+y*y));\n"
 "    dx=0.16*cos(a)*cb-0.85*x*pebble;dy=-0.16*sa*sin(b)-0.85*y*pebble;\n"
 "    surfaceVariation=0.26*sa*cb+0.11*sin(2.0*a+b)+0.28*(pebble*pebble-0.26);}\n"
 "  else if(!tree){\n"
 "   vec2 q=vUv*12.0,stepUv=vec2(1.0/64.0,0);\n"
 "   dx=meshDetailAt(q+stepUv).a-meshDetailAt(q-stepUv).a;\n"
 "   dy=meshDetailAt(q+stepUv.yx).a-meshDetailAt(q-stepUv.yx).a;\n"
 "  }else if(vTint< -9.5){\n"
 "   float a=vUv.x*6.28318530718;\n"
 "   float warp=sin(a*9.0+vUv.y*13.0);\n"
 "   float ridge=a*63.0+1.9*warp+0.6*sin(a*22.0-vUv.y*24.0);\n"
 "   float x=vUv.x*34.0+0.22*warp,y=vUv.y*8.0+0.5*floor(x);\n"
 "   float seed=(5.0*floor(x)+7.0*floor(y)+0.125)/17.0;\n"
 "   x=fract(x)-0.5;y=fract(y)-0.5;\n"
 "   if(fract(seed)<0.32)fleck=max(0.0,1.0-13.0*x*x-7.0*y*y)*clamp(5.0-10.0*abs(vUv.y-0.54),0.0,1.0);\n"
 "   dx=0.32*cos(ridge);dy=0.0;\n"
 "   surfaceVariation=0.26*sin(ridge)+0.14*sin(2.0*ridge+vUv.y*5.0);\n"
 "  }else{\n"
 "   float x=vUv.x*59.0+0.56*sin(vUv.y*61.0+vUv.x*14.0);\n"
 "   float y=vUv.y*45.0+0.52*sin(vUv.x*37.0-vUv.y*18.0);\n"
 "   x+=0.47*floor(y);float fold=fract(x)-0.5,tip=fract(y)+1.9*fold*fold;\n"
 "   float seed=floor(x)*0.7548777+floor(y)*0.5698403,offset=fract(y)-0.34;\n"
 "   if(fract(seed)<0.31)fleck=max(0.0,1.0-8.0*fold*fold-9.0*offset*offset);\n"
 "   dy=-0.23*sin(5.3*tip-1.6);dx=3.8*fold*dy;\n"
 "   float row=14.0*vUv.y+0.14*sin(31.0*vUv.x);\n"
 "   float col=15.0*vUv.x+0.47*floor(row)+0.19*sin(29.0*vUv.y);\n"
 "   vec2 q=fract(vec2(col,row))-0.5;\n"
 "   float radius=0.095+0.092*clamp((vTint+9.0)*4.0,0.0,1.0);\n"
 "   float spot=clamp(0.5+74.0*(radius*radius-dot(q,q)),0.0,1.0);\n"
 "   fleck*=1.0-spot;\n"
 "   surfaceVariation=mix(0.57*cos(5.3*tip-1.6)+0.19*sin(13.0*abs(fold)+tip),-0.99,spot);\n"
 "  }\n"
 "  vec2 ux=dFdx(vUv),uy=dFdy(vUv);float det=ux.x*uy.y-ux.y*uy.x;\n"
 "  if(abs(det)>0.00000001){\n"
 "   vec3 px=dFdx(vWorldPosition),py=dFdy(vWorldPosition);\n"
 "   vec3 t=(px*uy.y-py*ux.y)*sign(det);\n"
 "   vec3 b=(py*ux.x-px*uy.x)*sign(det);\n"
 "   t-=n*dot(n,t);b-=n*dot(n,b);\n"
 "   if(dot(t,t)>0.000000000001&&dot(b,b)>0.000000000001){\n"
 "    float gain=meshDetailStrength*(1.0-smoothstep(1.6,3.8,vDepth))*0.9;\n"
 "    n=normalize(n-normalize(t)*dx*gain-normalize(b)*dy*gain);}}}\n"
 /* Mail rings and woven cloth match the CPU surface detail functions. */
 " bool silk=sourceMaterial==13.0&&abs(vTint+12.75)<0.01;\n"
 " float mailHeight=0.0,mailGain=0.0,clothThread=0.0,woolRough=0.81;\n"
 " if(!streaks&&vTint< -11.5&&vTint> -21.5&&meshDetailStrength>0.0&&vDepth<3.8){\n"
 "  vec2 slope=vec2(0);\n"
 "  if(vTint< -13.125){vec4 wool=cabanSample(vUv);\n"
 "   vec2 foldSlope;float fold=woolFolds(vUv,foldSlope);\n"
 "   clothThread=2.0*wool.x-1.0-0.18*fold;woolRough=wool.y;slope=wool.zw+foldSlope;}\n"
 "  else if(vTint< -12.5){float a=251.3274123*vUv.x,b=100.5309649*vUv.y,sa=sin(a),sb=sin(b);\n"
 "   clothThread=sa*sb;slope=0.16*vec2(cos(a)*sb,sa*cos(b));}\n"
 "  else for(int j=0;j<2;j++){vec2 d=fract(vUv*vec2(28,10)+0.5*float(j)+0.5)-0.5;\n"
 "   float r=sqrt(d.x*d.x+1.35*d.y*d.y),z=(r-0.32)/0.09,h=exp(-z*z);\n"
 "   if(h>mailHeight){mailHeight=h;float s=r>0.00001?-2.0*z*h/0.09/r:0.0;\n"
 "    slope=s*vec2(d.x,1.35*d.y)*0.055;}}\n"
 "  mailGain=meshDetailStrength*(1.0-smoothstep(1.6,3.8,vDepth));if(silk)mailGain*=0.25;\n"
 "  vec2 ux=dFdx(vUv),uy=dFdy(vUv);float det=ux.x*uy.y-ux.y*uy.x;\n"
 "  if(abs(det)>0.00000001){vec3 px=dFdx(vWorldPosition),py=dFdy(vWorldPosition);\n"
 "   vec3 t=(px*uy.y-py*ux.y)*sign(det),b=(py*ux.x-px*uy.x)*sign(det);\n"
 "   t-=n*dot(n,t);b-=n*dot(n,b);\n"
 "   if(dot(t,t)>0.000000000001&&dot(b,b)>0.000000000001)\n"
 "    n=normalize(n-(normalize(t)*slope.x+normalize(b)*slope.y)*mailGain);}}\n"
 " float skinVariation=0.0,skinGain=0.0,skinTone=1.0;\n"
 " vec4 skinColor=vec4(1),skinRelief=vec4(0.5,0.5,1,0);\n"
 " if(skinned){float page=2.0*floor(-vTint-29.5);\n"
 "  skinColor=texture(creatureSkins,vec3(vUv,page));skinRelief=texture(creatureSkins,vec3(vUv,page+1.0));\n"
 "  if(skinColor.a<0.02)discard;skinColor.rgb=pow(skinColor.rgb,vec3(2.2));\n"
 "  vec2 slope=skinRelief.rg*2.0-254.0/255.0;\n"
 "  vec2 ux=dFdx(vUv),uy=dFdy(vUv);float det=ux.x*uy.y-ux.y*uy.x;\n"
 "  if(abs(det)>0.000000000001){vec3 px=dFdx(vWorldPosition),py=dFdy(vWorldPosition);\n"
 "   vec3 t=(px*uy.y-py*ux.y)*sign(det),b=(py*ux.x-px*uy.x)*sign(det);\n"
 "   t-=n*dot(n,t);b-=n*dot(n,b);\n"
 "   if(dot(t,t)>0.0&&dot(b,b)>0.0)\n"
 "    n=normalize(n*sqrt(max(0.04,1.0-dot(slope,slope)))+normalize(t)*slope.x+normalize(b)*slope.y);}}\n"
 /* The maps of a floor item correct its vertex colours. */
 " vec4 itemFine=vec4(1,1,1,0);vec3 waterTint=vec3(-1.0);\n"
 "#ifdef CARVED_STONE\n"
 " if(detailed){float page=2.0*floor((vUv.x-8.0)*0.5);vec2 at=vec2(vUv.x-8.0-page,vUv.y);\n"
 "  itemFine=texture(creatureSkins,vec3(at,page));\n"
 "  itemFine=vec4(4.0*itemFine.rgb*itemFine.rgb,itemFine.a-127.0/255.0);\n"
 "  vec2 slope=texture(creatureSkins,vec3(at,page+1.0)).rg*2.0-254.0/255.0;\n"
 "  vec2 ux=dFdx(at),uy=dFdy(at);float det=ux.x*uy.y-ux.y*uy.x;\n"
 "  if(abs(det)>0.000000000001){vec3 world=fitted?vModelPosition:vWorldPosition,px=dFdx(world),py=dFdy(world);\n"
 "   vec3 t=(px*uy.y-py*ux.y)*sign(det),b=(py*ux.x-px*uy.x)*sign(det);\n"
 "   t-=n*dot(n,t);b-=n*dot(n,b);\n"
 "   if(dot(t,t)>0.0&&dot(b,b)>0.0)\n"
 "    n=normalize(n*sqrt(max(0.04,1.0-dot(slope,slope)))+normalize(t)*slope.x+normalize(b)*slope.y);\n"
 /* A quarter of a page holds the maps of one model. Only water is so smooth. */
 "   if(fitted&&vProperties.x<0.1&&fountainWater(fract(2.0*at)))\n"
 "    waterTint=fountainWaterColor(fract(2.0*at),2.0*ux,2.0*uy,px,py,waterTime,n);}}\n"
 "#endif\n"
 " if(vTint< -21.5&&!skinned&&meshDetailStrength>0.0&&vDepth<3.8){\n"
 "  vec2 da,db,dc;float a=skinNoise(vUv*74.0,da);\n"
 "  float b=skinNoise(vUv*153.0+vec2(17,31),db);\n"
 "  float c=skinNoise(vUv*23.0+vec2(9,4),dc);\n"
 "  vec2 facePalm=textureLod(albedoMaps,vec3(clamp(vUv,0.004,0.996)*0.5,\n"
 "    float(textureSize(albedoMaps,0).z-2)),0.0).rg;\n"
 "  skinTone=(vTint< -22.25?facePalm.g:facePalm.r)*255.0/128.0;\n"
 "  skinVariation=0.35*a+0.15*b+0.30*c;vec2 slope=0.018*da+0.008*db;\n"
 "  skinGain=meshDetailStrength*(1.0-smoothstep(1.6,3.8,vDepth));\n"
 "  vec2 ux=dFdx(vUv),uy=dFdy(vUv);float det=ux.x*uy.y-ux.y*uy.x;\n"
 "  if(abs(det)>0.00000001){vec3 px=dFdx(vWorldPosition),py=dFdy(vWorldPosition);\n"
 "   vec3 t=(px*uy.y-py*ux.y)*sign(det),b=(py*ux.x-px*uy.x)*sign(det);\n"
 "   t-=n*dot(n,t);b-=n*dot(n,b);\n"
 "   if(dot(t,t)>0.000000000001&&dot(b,b)>0.000000000001)\n"
 "    n=normalize(n-(normalize(t)*slope.x+normalize(b)*slope.y)*skinGain);}}\n"
 " vec3 tangent=abs(n.y)>0.5?vec3(1,0,0):(abs(n.x)>0.5?vec3(0,0,1):vec3(1,0,0));\n"
 " if(bevel==253.0)n=vec3(0,1,0);\n"
 " else if(bevel<253.0){float code=bevel>=144.0?bevel-144.0:bevel,radix=bevel>=144.0?9.0:16.0;\n"
 " vec2 slope=(vec2(mod(code,radix),floor(code/radix))-4.0)*0.06;\n"
 " n=normalize(n+vec3(n.z*slope.x,slope.y,-n.x*slope.x));}\n"
 " else if(bevel==255.0){vec3 bitangent=masonry?vec3(0,1,0):cross(n,tangent);\n"
 "  n=normalize(tangent*mapNormal.x+bitangent*mapNormal.y+n*mapNormal.z);}\n"
 /* The lamp grazes the ceiling, where every pit would become a black speck. */
 " if(carved&&place.kind==2){stoneForm.xy*=0.5;stoneOpen=mix(1.0,stoneOpen,0.7);}\n"
 " if(carved||framed)n=normalize(place.t*stoneForm.x+place.b*stoneForm.y+place.n*sqrt(max(0.04,1.0-dot(stoneForm.xy,stoneForm.xy))));\n"
 " vec3 l=normalize(lightDirection);vec3 keyColor=lightColor;\n"
 /* Floor items in a carved room take the carried light of the stone around
  * them. The fixed world key left metal black whenever the party faced it. */
 "#ifdef CARVED_STONE\n"
 " if(stoneMapsReady!=0&&(sourceMaterial==13.0||skinned)){\n"
 "  vec2 ground=cameraXZ+cameraForward*stoneLamp.x+vec2(-cameraForward.y,cameraForward.x)*stoneLamp.y;\n"
 "  vec3 toLamp=vec3(ground.x,0.62,ground.y)-vWorldPosition;float reach=length(toLamp);l=toLamp/reach;\n"
 "  keyColor=vec3(1.0,0.74,0.48)*mix(1.25,0.7,smoothstep(0.8,3.5,reach));\n"
 /* Creatures stand in the room, so the torch falls off along them and
  * warms the bounce from the stone. */
 "  if(skinned)keyColor*=mix(2.3,1.5,smoothstep(0.8,3.5,reach));}\n"
 "#endif\n"
 " vec3 h=normalize(v+l);\n"
 " float rough=clamp(sourceFloor?sourceFloorRoughness:roughMap.r,0.04,1.0);\n"
 " rough=clamp(rough+stoneFinish,0.04,1.0);if(carved||framed)rough=stoneForm.z;\n"
 " if(meshDetail){\n"
 " float detail=texture(roughnessMaps,vec3(vUv*8.0,4.0)).r;\n"
 " rough=clamp(rough*(1.0+meshDetailStrength*(detail-0.82)/0.82),0.04,1.0);}\n"
 " if(vSpriteLayer< -1.5)rough=clamp(rough*(1.0+(detail.b*2.0-1.0)*meshDetailStrength*0.4),0.04,1.0);\n"
 " float normalVariance=carved||framed?0.0:max(0.0,1.0-dot(mapNormal,mapNormal));\n"
 " rough=pow(clamp(pow(rough,4.0)+normalVariance*0.25,0.00000256,1.0),0.25);\n"
 " float metal=clamp(vProperties.y,0.0,1.0);if(bevel<144.0){rough=0.52;metal=0.25;}\n"
 " else if(bevel<255.0){rough=bevel==253.0?0.26:0.82;metal=0.0;}\n"
 " if(!carved&&bevel==255.0&&(metallicMapMask&(1<<int(sourceMaterial)))!=0)\n"
 "  metal=texture(roughnessMaps,vec3(uv,sourceMaterial)).g;\n"
 " vec3 base=(vSpriteLayer< -1.5||vTint< -1.5)?vColor:sourceColor*albedo;\n"
 " if(waterTint.r>=0.0)base=waterTint*fountainGain;\n"
 " if(skinned){base=clamp(skinColor.rgb+vColor,0.0,1.0);rough=clamp(skinColor.a,0.04,1.0);}\n"
 " if(detailed){base=clamp(base*itemFine.rgb,0.0,0.95);rough=clamp(rough+itemFine.a,0.2,1.0);}\n"
 " base*=1.0+skinGain*((skinTone-1.0)+0.045*skinVariation);rough=clamp(rough+0.035*skinGain*skinVariation,0.04,1.0);\n"
 " bool waterSurface=false;vec2 waterRipple=vec2(0);\n"
 " if(planarReady!=0&&planarPass==0&&sourceMaterial==1.0&&vSpriteLayer<0.0&&\n"
 "    abs(vWorldPosition.y-planarHeight)<0.001&&vNormal.y>0.9){\n"
 "  ivec2 cell=sourceSurfaceActive==1?sourcePixel()-ivec2(puddleOrigin):ivec2(floor(vWorldPosition.xz));\n"
 "  waterSurface=all(greaterThanEqual(cell,ivec2(0)))&&all(lessThan(cell,ivec2(32)));\n"
 "  if(waterSurface)waterSurface=(int(planarRows[cell.y][cell.x/8])&(1<<(cell.x%8)))!=0;\n"
 "  if(waterSurface){vec2 p=vWorldPosition.xz;float t=waterTime;\n"
 "   waterRipple=vec2(sin(17.0*p.x+11.0*p.y+1.3*t)+0.4*sin(31.0*p.y-2.0*t),\n"
 "                    cos(13.0*p.y-7.0*p.x+1.1*t)+0.4*cos(27.0*p.x+1.7*t));\n"
 "   n=normalize(vec3(0.055*waterRipple.x,1.0,0.055*waterRipple.y));\n"
 "   base=vec3(0.018,0.055,0.052);rough=0.12;metal=0.0;}}\n"
 " if(vTint< -12.5){base*=1.0+mailGain*(-0.046+0.046*clothThread);\n"
 "  rough=clamp(rough+mailGain*(vTint< -13.125?0.20*(woolRough-0.81):0.045*clothThread),0.04,1.0); }\n"
 " else {base*=1.0+mailGain*(-0.46+0.46*mailHeight);\n"
 "  rough=clamp(rough+mailGain*(0.10-0.18*mailHeight),0.04,1.0); }\n"
 /* Match screamer_detail in the CPU renderer. */
 " if(streaks||(vTint< -7.5&&vTint> -11.5&&sourceMesh)){\n"
 "  if(meshDetailStrength>0.0&&vDepth<3.8){\n"
 "   float variation=(tree||streaks)?surfaceVariation:meshDetailAt(vUv*12.0).a*(255.0/128.0)-1.0;\n"
 "   float detailGain=meshDetailStrength*(1.0-smoothstep(1.6,3.8,vDepth));\n"
 "   float gain=detailGain*variation;base*=1.0+gain;\n"
 "   if(fleck>0.0)base=mix(base,vTint< -9.5?vec3(0.11):vec3(0,0.70,0.70),detailGain*fleck);\n"
 "   rough=clamp(rough-0.25*gain,0.04,1.0);}}\n"
 " else if(vTint< -6.5&&sourceMesh){\n"
 "  if(vTint> -7.5&&(stoneGrainMask&1)!=0&&meshDetailStrength>0.0){\n"
 "   vec4 grain=texture(roughnessMaps,vec3(vUv,0.0));float pigment=grain.a-0.5;\n"
 "   float brightness=1.0+meshDetailStrength*pigment;\n"
 "   if(vTint< -7.125&&vDepth<3.8){\n"
 "    float x=vUv.x,y=vUv.y,slope=grain.g-0.5;\n"
 "    float gain=meshDetailStrength*(1.0-smoothstep(1.6,3.8,vDepth));\n"
 "    float bed=sin(14.0*x+9.0*y+1.5*sin(9.0*y-5.0*x)+0.4*sin(42.0*x+28.0*y)+3.0*pigment);\n"
 "    float cut=max(0.0,1.0-9.0*abs(bed))*clamp(0.5+8.0*slope+0.5*sin(26.0*y-15.0*x),0.0,1.0);\n"
 "    brightness+=gain*(clamp(3.2*pigment+2.0*slope,-0.36,0.36)-0.62*cut);\n"
 "    rough=clamp(rough+gain*(0.14*cut-pigment),0.04,1.0);}\n"
 "   base*=brightness;}}\n"
 " else if(vTint< -2.5&&sourceMesh&&!skinned){\n"
 "  vec4 factor=texture(albedoMaps,vec3(vUv,float(textureSize(albedoMaps,0).z-3)));\n"
 "  float contrast=(vTint< -5.5?factor.a:vTint< -4.5?factor.b:vTint< -3.5?factor.g:factor.r)*255.0/128.0;\n"
 "  if(rat&&vTint< -5.1)contrast=1.0;\n"
 "  if(linen){float f=fract(vModelPosition.z);\n"
 "   float crease=max(0.0,1.0-abs(f-0.23)*7.5),lip=max(0.0,1.0-abs(f-0.54)*5.0);\n"
 "   contrast*=1.0+clamp((3.5-vDepth)/1.5,0.0,1.0)*(0.045-0.65*crease+0.21*lip); }\n"
 "  base=min(vec3(1),base*contrast);\n"
 "  if(rat&&vModelPosition.z>0.0){float ring=max(0.0,1.0-abs(fract(vModelPosition.z)-0.50)*4.0);\n"
 "   base*=1.0-0.88*ring*clamp((3.5-vDepth)/1.5,0.0,1.0);}}\n"
 /* Match draw_creature_mesh. Never fetch a neighboring owner through glass. */
 " vec3 transmitted=vec3(0);\n"
 " if(sourceMaterial==13.0&&vTint< -2.125&&vTint> -2.375&&sourceLuminanceActive==1){\n"
 "  vec4 floorSample=texelFetch(sourceSurfaceMap,sourcePixel(),0);\n"
 "  vec2 local=gl_FragCoord.xy-flaskRect.xy;bool stack=flaskRect.z>0.0;\n"
 "  if(sourceOwner(floorSample)==2&&(!stack||(all(greaterThanEqual(local,vec2(0)))&&all(lessThan(local,flaskRect.zw))))){\n"
 "   vec3 incoming;if(stack)incoming=texelFetch(flaskUnderlay,ivec2(local),0).rgb;else{\n"
 "   vec2 at=vec2(gl_FragCoord.x,viewportSize.y-gl_FragCoord.y)*vec2(224.0,136.0)/viewportSize-vec2(0.5);\n"
 "   float luma=sourceSmoothSurfaces==1?smoothSource(sourceSurfaceMap,at,2,false,true).b:floorSample.b;\n"
 "   float y=pow(luma,2.2),a=2.51-2.43*y,b=0.03-0.59*y;\n"
 "   float target=(-b+sqrt(b*b+4.0*a*0.14*y))/(2.0*a);\n"
 "   vec3 floorDiffuse=sourceFloorColor*sourceStaticHdrScale*roomScale*(max(normalize(lightDirection).y,0.0)*lightIntensity*lightColor*canopyVisibility(vWorldPosition)/3.14159265+environmentColor*0.55);\n"
 "   incoming=mix(vec3(min(target,1.0)),floorDiffuse,0.4);}\n"
 "   float pass=0.96*(1.0-pow(1.0-clamp(dot(normalize(vNormal),v),0.0,1.0),5.0));\n"
 "   float transmission=0.69*pass*pass*pass*pass;\n"
 "   base*=1.0-transmission;metal=0.0;transmitted=transmission*vec3(0.63,0.88,1.0)*incoming;}}\n"
 " float nl=max(dot(n,l),0.0),nv=max(dot(n,v),0.001),nh=max(dot(n,h),0.0),vh=max(dot(v,h),0.0);\n"
 " float a=rough*rough; float a2=a*a; float D=a2/(3.14159265*pow(nh*nh*(a2-1.0)+1.0,2.0));\n"
 " float G=2.0*nv/(nv+sqrt(a2+(1.0-a2)*nv*nv))*2.0*nl/(nl+sqrt(a2+(1.0-a2)*nl*nl)+0.0001);\n"
 " vec3 f0=mix(vec3(waterSurface?0.02:0.04),base,metal); vec3 F=f0+(1.0-f0)*pow(1.0-vh,5.0);\n"
 " vec3 spec=D*G*F/(4.0*nv*nl+0.0001);\n"
 " float directPower=0.0;if(!torchOnly){directPower=lightIntensity*canopyVisibility(vWorldPosition);if(sunReady!=0)directPower*=sunSurface(vWorldPosition);}\n"
 " vec3 linear=(base*(1.0-metal)/3.14159265+spec)*keyColor*directPower*nl;\n"
 " if(silk)linear+=base*(silkDiffuse(dot(n,l))-nl)*keyColor*directPower/3.14159265;\n"
 " bool wool=abs(vTint+13.25)<0.01;\n"
 " if(wool)linear+=base*woolSheen(nl,nv,nh)*keyColor*directPower*nl;\n"
 " bool skin=vTint< -21.5&&!skinned;vec3 scatter=vec3(0.35,0.12,0.06);\n"
 " if(skin){float wrap=max(0.0,(dot(n,l)+0.25)/1.25)-nl;\n"
 "  linear+=base*scatter*wrap*keyColor*directPower/3.14159265;}\n"
 " vec3 reflectDir=reflect(-v,n); vec2 envUv=vec2(longitude(reflectDir.xz),acos(clamp(reflectDir.y,-1.0,1.0))/3.14159265);\n"
 " vec3 envSpec=vec3(0),envDiffuse=vec3(0);vec2 brdf=vec2(0);\n"
 " if(!torchOnly){envSpec=textureLod(environmentMap,envUv,rough*environmentMaxLod).rgb;\n"
 " vec2 diffuseUv=vec2(longitude(n.xz),acos(clamp(n.y,-1.0,1.0))/3.14159265);\n"
 " envDiffuse=diffuseAt(diffuseUv);\n"
 "#ifdef CARVED_STONE\n"
 " if(skinned&&stoneMapsReady!=0){envDiffuse=dot(envDiffuse,vec3(0.3,0.5,0.2))*vec3(1.25,0.95,0.68);envSpec*=vec3(1.2,0.95,0.7);}\n"
 "#endif\n"
 " brdf=textureLod(brdfMap,vec2(nv,rough),0.0).rg;}\n"
 " linear+=skinRelief.b*(envDiffuse*base*(1.0-metal)*(linen||skinned?0.92:0.55)+envSpec*(f0*brdf.x+brdf.y));\n"
 " if(wool)linear+=envDiffuse*base*0.035*pow(1.0-nv,3.0);\n"
 /* A full flask. The torch light goes through the glass and gathers on the
  * far side of the liquid, so that side glows and the near one stays deep.
  * The glass adds a small sharp highlight, a second one from the stone floor
  * and a pale rim. The stone rooms have no lit background to refract. */
 "#ifdef CARVED_STONE\n"
 " if(stoneMapsReady!=0&&vTint< -2.40625&&vTint> -2.46875){\n"
 "  float clear=smoothstep(0.45,0.12,max(max(base.r,base.g),base.b)-min(min(base.r,base.g),base.b))*smoothstep(0.15,0.4,base.g);\n"
 "  base=mix(base,vec3(0.30,0.21,0.13),0.85*clear);\n"
 "  vec3 torch=keyColor*directPower,deep=mix(base*base*(1.0+0.6*(1.0-base)),0.45*base,clear);\n"
 "  float through=clamp(0.5-0.5*dot(n,normalize(l+0.35*v)),0.0,1.0),rim=pow(1.0-nv,3.0);\n"
 "  linear=torch*(deep*(0.07+mix(2.4*pow(through,4.0),0.9*through*through,clear)*nv+0.08*nl)+0.008*base);\n"
 "  linear*=1.0-mix(0.5,0.75,clear)*smoothstep(0.60,0.12,nv);\n"
 "  linear+=torch*(3.2*pow(nh,700.0)+0.10*pow(nh,40.0)+0.10*base*pow(max(dot(reflectDir,normalize(vec3(-l.x,-0.55,-l.z))),0.0),12.0));\n"
 "  linear+=torch*pow(rim,2.0)*(0.06*vec3(0.85,0.92,1.0)+0.15*base);}\n"
 "#endif\n"
 " float room=(sourceMaterial==0.0||sourceMaterial==1.0||vTint< -1.5||vSpriteLayer< -1.5||\n"
 "  (sourceMaterial==12.0&&sourceFramePaint==1)||(sourceMaterial==7.0&&sourceCeilingReference==0.0))?roomScale:1.0;\n"
 " linear*=room;\n"
 " if(sourceMaterial==7.0&&!carved)linear+=base*max(sourceCeilingBounce,0.0);\n"
 " vec3 pointVector=pointPosition-vWorldPosition; float pointDistance=length(pointVector);\n"
 " if(!torchOnly&&pointIntensity>0.0&&pointRadius>0.0&&pointDistance>0.0001&&pointDistance<pointRadius){\n"
 " float falloff=1.0-pointDistance/pointRadius;\n"
 " float attenuation=falloff*falloff;\n"
 " if(pointPhysical!=0){float ratio=pointDistance/pointRadius;\n"
 " float window=1.0-ratio*ratio*ratio*ratio;\n"
 " attenuation=window*window/max(pointDistance*pointDistance,0.0625);}\n"
 " vec2 radial=vWorldPosition.xz-pointPosition.xz;\n"
 " float angle=longitude(radial);\n"
 " float softness=clamp(pointShadowSoftness,0.0,0.12)/6.2831853;\n"
 " float visibility=0.0; float radialDistance=length(radial);\n"
 " if(softness>0.0){for(int tap=-1;tap<=1;tap++){\n"
 " float blocker=texture(pointShadowMap,vec2(angle+float(tap)*softness,1.0/6.0)).r;\n"
 " visibility+=radialDistance<=blocker+0.035?1.0:0.0;}visibility/=3.0;}\n"
 " else{float blocker=texture(pointShadowMap,vec2(angle,1.0/6.0)).r;\n"
 " visibility=radialDistance<=blocker+0.035?1.0:0.0;}\n"
 " vec3 pointDir=pointVector/pointDistance;vec3 pointHalf=normalize(v+pointDir);\n"
 " float pNl=max(dot(n,pointDir),0.0),pNh=max(dot(n,pointHalf),0.0);\n"
 /* Only static receivers, including doors and wall ornaments. A mesh
  * cannot darken its own face or an emissive sprite in the source layer. */
 " if(meshShadows!=0&&visibility>0.0&&pNl>0.0&&pointDistance<64.0&&\n"
 "    vSpriteLayer<0.0&&(sourceMaterial<=2.0||sourceMaterial==7.0||\n"
 "    sourceMaterial==12.0||sourceMaterial==15.0))\n"
 "  visibility*=meshVisibility(-pointDir,pointDistance);\n"
 " float pVh=max(dot(v,pointHalf),0.0);\n"
 " float pD=a2/(3.14159265*pow(pNh*pNh*(a2-1.0)+1.0,2.0));\n"
 " float pG=2.0*nv/(nv+sqrt(a2+(1.0-a2)*nv*nv))*\n"
 " 2.0*pNl/(pNl+sqrt(a2+(1.0-a2)*pNl*pNl)+0.0001);\n"
 " vec3 pF=f0+(1.0-f0)*pow(1.0-pVh,5.0);\n"
 " vec3 pSpec=pD*pG*pF/(4.0*nv*pNl+0.0001);\n"
 " linear+=(base*(1.0-metal)/3.14159265+pSpec)*pointColor*\n"
 " pointIntensity*attenuation*pNl*visibility;\n"
 " if(silk)linear+=base*(silkDiffuse(dot(n,pointDir))-pNl)*pointColor*pointIntensity*attenuation*visibility/3.14159265;\n"
 " if(skin){float wrap=max(0.0,(dot(n,pointDir)+0.25)/1.25)-pNl;\n"
 "  linear+=base*scatter*wrap*pointColor*pointIntensity*attenuation*visibility/3.14159265;}\n"
 " if(wool)linear+=base*woolSheen(pNl,nv,pNh)*pointColor*pointIntensity*attenuation*pNl*visibility; }\n"
 " linear+=skinned?skinRelief.a*(skinColor.rgb*1.6+vEmission):vEmission;linear+=transmitted; float fog=1.0-exp(-vDepth*0.025); vec3 shaded=mix(linear,environmentColor*room,fog);\n"
#include "dm1_modern_atmosphere_gl.inc"
 " if(!torchOnly)shaded+=sunlightScatter(clamp(atmosphereMaxOpacity,0.0,vProperties.z>=1.5?0.15:0.35))*lightColor*room;\n"
 " float shadowAway=1.0;\n"
 "#ifdef CARVED_STONE\n"
 " if(carved||framed){\n"
 /* The party carries one warm light. The active palette bank already holds
  * the torch and magic light of ReDMCSB PANEL.C F0337, so it alone sets
  * the strength. A faint cool fill keeps the far corridor readable. */
 "  vec2 side=vec2(-cameraForward.y,cameraForward.x);\n"
 /* The frame of the door the party stands in reaches out past the lamp, which
  * would leave its face black. It takes the light of the wall behind it. */
 "  bool ownDoor=framed&&bevel==200.0;\n"
 "  vec2 ground=cameraXZ+cameraForward*(ownDoor?place.far-stoneBack-0.40:stoneLamp.x)+side*stoneLamp.y;\n"
 "  vec3 toLamp=vec3(ground.x,stoneLamp.z,ground.y)-place.at;float reach=length(toLamp);toLamp/=reach;\n"
 "  vec3 eye=-normalize(place.ray),mid=normalize(eye+toLamp);\n"
 "  float facing=max(dot(n,toLamp),0.0),seen=1.0;\n"
 /* The source page can show a nearer wall than the mesh of the grid has
  * here. A creature behind that wall or a painted door casts no shadow on it. */
 "  if(meshShadows!=0&&pointIntensity>0.0&&(!framed||place.far-stoneBack>vDepth-0.8)){\n"
 /* Stone lies where the bodies meet it, as in wall_depth_vertex_shader. On
  * the mesh, which is wider, a shadow would break off at every corner. */
 "   if(!framed&&stoneMapsReady!=2)shadowAway=max(place.far-0.9125,0.1)/max(vDepth,0.05);\n"
 "   vec3 seat=vec3(cameraXZ.x,0.0,cameraXZ.y),d=seat+(vWorldPosition-seat)*shadowAway-pointPosition;float far=length(d);\n"
 "   if(far>0.001&&far<16.0)seen=mix(0.25,1.0,meshVisibility(d/far,far));}\n"
 "  if(facing>0.0&&stoneFade>0.0)seen*=mix(1.0,(place.kind==2?0.55:0.12)+(place.kind==2?0.45:0.88)*stoneShadow(stoneUv,stoneTop,\n"
 "   vec3(dot(toLamp,place.t),dot(toLamp,place.b),dot(toLamp,place.n)),stoneLayer,stoneLevel(place.gx,place.gy)),stoneFade*smoothstep(0.05,0.30,dot(toLamp,place.n)));\n"
 /* Along a side wall the view meets the end of the next stone deep in the
  * joint. The lamp would light it like a face. */
 "  if(carved&&place.kind==0&&roomPart<0){float deep=stoneFade*(1.0-smoothstep(0.18,0.50,stoneTop));deep*=mix(1.0,0.35,abs(dot(eye,place.n)));seen*=1.0-0.8*deep;stoneOpen*=1.0-0.5*deep;}\n"
 "  if(roomPart>=0)seen*=roomLit(roomKind,roomHit.at,roomLamp);\n"
 "  else if(carved){float shade=fittingShadow(place,toLamp);seen*=shade;stoneOpen*=0.4+0.6*shade;}\n"
 "  float level=stoneLamp.w/(reach*reach+0.22);\n"
 "  float gloss=pow(max(dot(n,mid),0.0),2.0/(rough*rough*rough*rough))*(0.5/(rough*rough*rough*rough)+0.25)*0.04*(fixtureGloss+plateGloss);\n"
 "  vec3 warm=vec3(1.0,0.60,0.29)*level,cool=vec3(0.060,0.068,0.085);\n"
 "  shaded=base*warm*seen*(facing*mix(0.55,1.0,stoneOpen)+0.10*stoneOpen)+warm*seen*facing*gloss;\n"
 "  shaded+=base*(cool+warm*0.05)*stoneOpen*(0.75+0.25*n.y);\n"
 "  shaded+=base*fireLight(place.at,n,stoneOpen);\n"
 "  if(carved)shaded+=hearth.part==3?hearth.glow:base*hearth.glow*stoneOpen;\n"
 "  float haze=1.0-exp(-max(place.far-1.8,0.0)*0.16),dark=smoothstep(4.6,9.0,place.far);\n"
 "  shaded=mix(shaded,vec3(0.0022,0.0030,0.0048),haze)*((1.0-dark)*stoneShaft);\n"
 "  if(fixtureKind==5.0)shaded+=base*(1.0-fixtureStone)*0.045*(1.0+1.5*clamp(place.far-1.9,0.0,2.0));\n"
 /* Water mirrors the lit walls, most at a flat angle. */
 "  if(fixtureWet>0.0){float swell=textureLod(stoneMaps,vec3(place.at.xz*0.55,6.0),3.0).a-0.5;\n"
 "   shaded+=vec3(1.0,0.68,0.40)*fixtureWet*level*pow(1.0-clamp(eye.y,0.0,1.0),3.0)*(0.012+0.05*smoothstep(0.0,0.16,swell));}\n"
 "  shaded+=vec3(0.55,0.030,0.012)*fixtureGlow;\n"
 "  if(roomPart>=0)shaded+=base*roomHit.fire*(1.0-haze)*(1.0-dark);\n"
 "  if(roomPart==6)shaded=mix(vec3(0.42,0.07,0.008),vec3(0.80,0.47,0.12),smoothstep(0.30,0.95,0.25*roomHit.row-roomHit.n.z*0.85));\n"
 "  shaded*=roomScale;}\n"
 /* A door leaf in a side band takes the same light. Its tint is dark. */
 " else if(stoneMapsReady==2&&sourceMaterial==2.0){\n"
 "  vec2 ground=cameraXZ+cameraForward*stoneLamp.x+vec2(-cameraForward.y,cameraForward.x)*stoneLamp.y;\n"
 "  vec3 toLamp=vec3(ground.x,stoneLamp.z,ground.y)-vec3(vWorldPosition.x,vWorldPosition.y*0.71-0.16,vWorldPosition.z);\n"
 "  float reach=length(toLamp),haze=exp(-max(reach-0.5,0.0)*0.16);\n"
 "  shaded=3.0*base*(vec3(1.0,0.60,0.29)*stoneLamp.w/(reach*reach+0.22)*(max(dot(n,toLamp/reach),0.0)+0.10)+vec3(0.060,0.068,0.085))*haze*roomScale;}\n"
 /* A modelled fitting hangs on the wall and takes the light of the wall. Its
  * place in the room travels in modelPosition, with the drawn place only
  * putting it in front of the stone. */
 " else if(fitted){vec3 at=vModelPosition;\n"
 "  vec2 side=vec2(-cameraForward.y,cameraForward.x),ground=cameraXZ+cameraForward*stoneLamp.x+side*stoneLamp.y;\n"
 "  vec2 back=cameraXZ-cameraForward*stoneBack;float away=dot(at.xz-back,cameraForward);\n"
 /* The picture can show a nearer wall where the mesh of the grid has none. */
 "  StonePlace wall=stonePlace(vec2(gl_FragCoord.x,viewportSize.y-gl_FragCoord.y),-1);if(wall.kind==0&&wall.far<away-0.3)discard;\n"
 "  vec3 toLamp=vec3(ground.x,stoneLamp.z,ground.y)-at;float reach=length(toLamp);toLamp/=reach;\n"
 "  vec3 eye=normalize(vec3(back.x,0.0,back.y)-at),mid=normalize(eye+toLamp);\n"
 "  float facing=max(dot(n,toLamp),0.0),level=stoneLamp.w/(reach*reach+0.22),seen=1.0,sheen=max(rough,0.45);\n"
 "  if(meshShadows!=0&&pointIntensity>0.0){vec3 d=vWorldPosition-pointPosition;float far=length(d);\n"
 "   if(far>0.001&&far<16.0)seen=mix(0.25,1.0,meshVisibility(d/far,far));}\n"
 "  float a=sheen*sheen*sheen*sheen,gloss=pow(max(dot(n,mid),0.0),2.0/a)*(0.35/a+0.25);\n"
 "  vec3 warm=vec3(1.0,0.60,0.29)*level,cool=vec3(0.060,0.068,0.085),shine=mix(vec3(0.04),max(base,vec3(0.16)),min(1.6*metal,1.0));\n"
 "  shaded=base*warm*seen*(facing+0.10)+warm*seen*facing*gloss*shine;\n"
 "  shaded+=base*(cool+warm*0.05)*(0.75+0.25*n.y);\n"
 "  shaded+=base*fireLight(at,n,1.0);\n"
 "  float haze=1.0-exp(-max(away-1.8,0.0)*0.16);\n"
 "  shaded=mix(shaded,vec3(0.0022,0.0030,0.0048),haze)*(1.0-smoothstep(4.6,9.0,away))*roomScale;}\n"
 "else\n"
 "#endif\n"
 " if(sourceMaterial==0.0||sourceMaterial==1.0||sourceMaterial==7.0){\n"
 "  shaded*=sourceStaticHdrScale*sourceDetail;\n"
 "  if(sourceLuminance>=0.0){float y=pow(sourceLuminance,2.2);\n"
 "   float a=2.51-2.43*y,b=0.03-0.59*y;\n"
 "   float target=(-b+sqrt(b*b+4.0*a*0.14*y))/(2.0*a);\n"
 "   float luma=dot(shaded,vec3(0.2126,0.7152,0.0722));\n"
 "   if(sourceMaterial==7.0&&sourceCeilingReference>0.0)\n"
 "    shaded*=target/max(0.5*(sourceCeilingReference+luma),0.00001);\n"
 "   else shaded*=clamp(0.5+0.5*target/max(luma,0.00001),0.6,1.6);\n"
 /* PC34 F0098 floor above the physical horizon has no plane
  * intersection. Match the CPU transition from D4 to the far clip. */
 "   if(sourceSmoothSurfaces==1&&sourceMaterial==1.0)\n"
 "    shaded=mix(vec3(target),shaded,smoothstep(0.5/64.0,0.5/4.0,-vWorldPosition.y/vDepth));}}\n"
 " if(sourceDoorLuminance!=0&&vSpriteLayer< -1.1&&vSpriteLayer> -1.4&&panelPreviewReady==1){\n"
 "  float displayY=floor(dot(albedoSample.rgb,vec3(54,183,19))*255.0/256.0+0.5)/255.0;\n"
 "  float y=pow(clamp(displayY,0.0,1.0),2.2);\n"
 "  float a=2.51-2.43*y,b=0.03-0.59*y;\n"
 "  float target=(-b+sqrt(b*b+4.0*a*0.14*y))/(2.0*a);\n"
 "  float luma=dot(shaded,vec3(0.2126,0.7152,0.0722));\n"
 "  shaded*=clamp(0.5+0.5*target/max(luma,0.00001),0.6,1.6); }\n"
 " if(sourceWallLuminance!=0&&!framed&&ornamentSample.a>0.5&&sourceMaterial==12.0){\n"
 "  float displayY=floor(dot(ornamentSample.rgb,vec3(54,183,19))*255.0/256.0+0.5)/255.0;\n"
 "  float y=pow(clamp(displayY,0.0,1.0),2.2);\n"
 "  float a=2.51-2.43*y,b=0.03-0.59*y;\n"
 "  float target=(-b+sqrt(b*b+4.0*a*0.14*y))/(2.0*a);\n"
 "  float luma=dot(shaded,vec3(0.2126,0.7152,0.0722));\n"
 "  shaded*=clamp(0.5+0.5*target/max(luma,0.00001),0.6,1.6); }\n"
 " if(((sourceMummyLuminance!=0&&vTint<0.0&&vTint> -1.5)||vTint>1.5)&&vSpriteLayer>=0.0){\n"
 "  float displayY=floor(dot(sprite.rgb,vec3(54,183,19))*255.0/256.0+0.5)/255.0;\n"
 "  float y=pow(clamp(displayY,0.0,1.0),2.2);\n"
 "  float a=2.51-2.43*y,b=0.03-0.59*y;\n"
 "  float target=(-b+sqrt(b*b+4.0*a*0.14*y))/(2.0*a);\n"
 "  float luma=dot(shaded,vec3(0.2126,0.7152,0.0722));\n"
 "  shaded*=clamp(0.5+0.5*target/max(luma,0.00001),0.6,1.6);}\n"
 " if(waterSurface){\n"
 "   vec2 uvp=gl_FragCoord.xy/viewportSize+waterRipple*0.003;\n"
 "   if(all(greaterThanEqual(uvp,vec2(0)))&&all(lessThanEqual(uvp,vec2(1)))){\n"
 "    vec3 reflected=texture(planarColorMap,uvp).rgb;\n"
 "    reflected=mix(reflected,airIncoming,airOpacity);\n"
 "    float fresnel=0.02+0.98*pow(1.0-max(dot(v,n),0.0),5.0);\n"
 "    shaded=mix(shaded,reflected,clamp(fresnel,0.02,0.98));}}\n"
 "#ifdef CARVED_STONE\n"
 " if(!torchOnly&&!fitted&&!waterSurface)shaded+=base*fireLight(vec3(vWorldPosition.x,vWorldPosition.y*0.7145-0.1608,vWorldPosition.z),n,1.0);\n"
 /* Things far ahead go into the dark with the stone around them. A door or
  * frame on the source page has its own distance, not that of the mesh behind it. */
 " if(!carved&&!framed)shaded*=1.0-smoothstep(4.6,9.0,stoneBack+dot(vWorldPosition.xz-cameraXZ,cameraForward));\n"
 "#endif\n"
 " hdrColor=vec4(shaded*(vTint< -1.5||(vTint>1.5&&vSpriteLayer>=0.0)?1.0:abs(vTint)),rough);\n"
 /* The floor reflection pass first removes environment light that the
  * carved stone never receives. Full roughness keeps it out. */
 " if(carved)hdrColor.a=1.0;\n"
 /* The kept picture in shadow also keeps where to look the shadow up. */
 " if(meshShadows==2)hdrColor.a=shadowAway;\n"
 " float detailMeta=(sourceMaterial==0.0||sourceMaterial==1.0||sourceMaterial==7.0)?(sourceLuminance>=0.0?sourceLuminance:sourceDetail):1.0;\n"
 " if(sourceWallTemporal!=0&&sourceMaterial==12.0&&ornamentSample.a>0.5)\n"
 "  detailMeta=floor(dot(ornamentSample.rgb,vec3(54,183,19))*255.0/256.0+0.5)/255.0;\n"
 " materialId=fixture&&stoneMapsReady==2?0u:uint(sourceMaterial+0.5); worldNormal=vec4(n,detailMeta);\n"
 /* The HD pass stores the small, exact material ID in half-float alpha.
  * The base raster remains authoritative even along thin geometry or a
  * projected source mask. Empty HD samples carry -1, distinct from walls. */
 " if(samplePass==2)hdrColor.a=float(materialId);\n"
 " if(samplePass==1){vec3 sum=vec3(0);float count=0.0;\n"
 "  ivec2 origin=2*ivec2(gl_FragCoord.xy);\n"
 "  for(int y=0;y<2;y++)for(int x=0;x<2;x++){\n"
 "   vec4 tap=texelFetch(sampleColor,origin+ivec2(x,y),0);\n"
 "   if(tap.a==float(materialId)){sum+=tap.rgb;count+=1.0;}}\n"
 "  if(count>0.0)hdrColor.rgb=sum/count;if(veilOpacity>0.0){hdrColor.a=count>0.0?1.0:0.5;return;}}\n"
 /* Thin cloth and wings are clearest where they face the camera. */
 " if(veilOpacity>0.0){float edge=1.0-abs(dot(n,normalize(v)));\n"
 "  if(vTint< -2.40625&&vTint> -2.46875){hdrColor.rgb*=1.25+2.2*edge*edge*edge;\n"
 "   hdrColor.a=clamp(mix(veilOpacity,0.80,edge*edge)+2.5*max(dot(hdrColor.rgb,vec3(0.3))-0.1,0.0),0.0,1.0);return;}\n"
 "  hdrColor.a=vProperties.x*max(mix(veilOpacity,0.9,edge*edge*edge),skinRelief.a);return;}\n"
 DM1_MODERN_MOTION_VELOCITY
 "}\n";

static const char *present_vertex_shader=
 "#version 330 core\n"
 "const vec2 p[3]=vec2[3](vec2(-1,-1),vec2(3,-1),vec2(-1,3));\n"
 "void main(){gl_Position=vec4(p[gl_VertexID],0,1);}\n";
/* Trace only the visible floor. The environment contribution is subtracted
 * before adding the screen hit, so a failed trace retains the original IBL. */
static const char reflection_fragment_shader[]=
 "#version 330 core\n"
 "uniform sampler2D hdrMap,normalMap,depthMap,environmentMap,brdfMap;\n"
 "uniform usampler2D materialMap;uniform int floorMaterial;uniform float tanHalf,environmentMaxLod,strength;\n"
 "uniform vec2 forward,jitter;uniform vec3 floorF0;out vec4 correction;\n"
 "float depthAt(ivec2 p){float d=texelFetch(depthMap,p,0).r;return 3.2/(64.0-d*63.95);}\n"
 "float longitude(vec2 d){return all(equal(d,vec2(0)))?0.5:atan(d.y,d.x)/6.2831853+0.5;}\n"
 "vec2 project(vec3 p,vec2 size){return (vec2(0.5)+vec2(p.x/tanHalf,p.y*size.x/size.y/tanHalf)/(2.0*p.z))*size+vec2(jitter.x,-jitter.y)-0.5;}\n"
 "void main(){ivec2 size=textureSize(depthMap,0);ivec2 p=min(2*ivec2(gl_FragCoord.xy)+ivec2(1),size-1);\n"
 " correction=vec4(0);if(texelFetch(materialMap,p,0).r!=uint(floorMaterial))return;\n"
 " vec3 nw=texelFetch(normalMap,p,0).xyz;if(nw.y<0.92)return;\n"
 " float rough=texelFetch(hdrMap,p,0).a;if(rough>0.98)return;\n"
 " float z=depthAt(p);if(z>20.0||z<0.06)return;vec2 sz=vec2(size);\n"
 " vec2 ndc=2.0*(vec2(p)+0.5-vec2(jitter.x,-jitter.y))/sz-1.0;\n"
 " vec3 pos=vec3(ndc.x*z*tanHalf,ndc.y*z*tanHalf*sz.y/sz.x,z);\n"
 " vec2 right=vec2(-forward.y,forward.x);\n"
 " vec3 n=normalize(vec3(dot(nw.xz,right),nw.y,dot(nw.xz,forward)));\n"
 " vec3 incident=normalize(pos),ray=reflect(incident,n),start=pos+n*0.035;\n"
 " float lastT=0.0,previousGap=-1.0,hitT=0.0;vec2 hit=vec2(-1);\n"
 " int steps=rough>0.65?16:24;for(int i=1;i<=24;i++){if(i>steps)break;float f=float(i)/float(steps),t=0.04+6.0*f*f;vec3 q=start+ray*t;\n"
 "  if(q.z<=0.06)break;vec2 pixel=project(q,sz);\n"
 "  if(any(lessThan(pixel,vec2(0)))||any(greaterThanEqual(pixel,sz)))break;\n"
 "  ivec2 ip=ivec2(pixel);float gap=q.z-depthAt(ip);\n"
 "  if(gap>=0.0&&previousGap<0.0&&texelFetch(materialMap,ip,0).r!=uint(floorMaterial)){\n"
 "   float lo=lastT,hi=t;vec2 candidate=pixel;float endGap=gap;\n"
 "   for(int j=0;j<4;j++){float mid=(lo+hi)*0.5;vec3 r=start+ray*mid;vec2 uv=project(r,sz);\n"
 "    ivec2 qi=clamp(ivec2(uv),ivec2(0),size-1);float g=r.z-depthAt(qi);\n"
 "    if(g>=0.0){hi=mid;candidate=uv;endGap=g;}else lo=mid;}\n"
 "   ivec2 qi=clamp(ivec2(candidate),ivec2(0),size-1);\n"
 "   if(endGap<0.08+0.015*q.z&&texelFetch(materialMap,qi,0).r!=uint(floorMaterial)){hit=candidate;hitT=hi;break;}\n"
 "  }previousGap=gap;lastT=t;\n"
 " }if(hit.x<0.0)return;\n"
 " float edge=min(min(hit.x,hit.y),min(sz.x-hit.x,sz.y-hit.y));\n"
 " float confidence=smoothstep(0.0,24.0,edge)*(1.0-smoothstep(4.5,6.0,hitT))*\n"
 "  (1.0-smoothstep(0.55,0.98,rough))*strength;\n"
 " vec3 world=vec3(right.x*ray.x+forward.x*ray.z,ray.y,right.y*ray.x+forward.y*ray.z);\n"
 " vec2 uv=vec2(longitude(world.xz),acos(clamp(world.y,-1.0,1.0))/3.14159265);\n"
 " vec3 env=textureLod(environmentMap,uv,rough*environmentMaxLod).rgb;\n"
 " float nv=max(dot(n,-incident),0.001);vec2 brdf=texture(brdfMap,vec2(nv,rough)).rg;\n"
 " vec3 weight=floorF0*brdf.x+brdf.y;\n"
 " ivec2 hp=clamp(ivec2(hit),ivec2(0),size-1);uint owner=texelFetch(materialMap,hp,0).r;\n"
 " vec3 reflected=texelFetch(hdrMap,hp,0).rgb;float count=1.0;\n"
 /* Rough surfaces integrate a small footprint. Do not mix across owners or
  * depth discontinuities at silhouettes. */
 " float radius=min(12.0,rough*rough*hitT*sz.x/(2.0*tanHalf*max(depthAt(hp),0.1))*0.35);\n"
 " if(radius>1.0){for(int k=0;k<4;k++){vec2 axis=k==0?vec2(1,0):k==1?vec2(-1,0):k==2?vec2(0,1):vec2(0,-1);\n"
 "  ivec2 q=clamp(hp+ivec2(round(axis*radius)),ivec2(0),size-1);\n"
 "  if(texelFetch(materialMap,q,0).r==owner&&abs(depthAt(q)-depthAt(hp))<0.08+0.03*depthAt(hp)){\n"
 "   reflected+=texelFetch(hdrMap,q,0).rgb;count+=1.0;}}}reflected/=count;\n"
 " correction=vec4((reflected-env)*weight*confidence,1);}\n";

static const char reflection_composite_shader[]=
 "#version 330 core\n"
 "uniform sampler2D hdrMap,normalMap,depthMap,traceMap;uniform usampler2D materialMap;\n"
 "uniform int floorMaterial;out vec4 result;\n"
 "float depthAt(ivec2 p){float d=texelFetch(depthMap,p,0).r;return 3.2/(64.0-d*63.95);}\n"
 "void main(){ivec2 p=ivec2(gl_FragCoord.xy),size=textureSize(hdrMap,0);result=texelFetch(hdrMap,p,0);\n"
 " if(texelFetch(materialMap,p,0).r!=uint(floorMaterial)||texelFetch(normalMap,p,0).y<0.92)return;\n"
 " float d=depthAt(p),sum=0.0;vec3 delta=vec3(0);vec2 at=(vec2(p)-1.0)*0.5;\n"
 " ivec2 base=ivec2(floor(at)),ts=textureSize(traceMap,0);vec2 f=fract(at);\n"
 " for(int y=0;y<2;y++)for(int x=0;x<2;x++){ivec2 q=clamp(base+ivec2(x,y),ivec2(0),ts-1);\n"
 "  ivec2 src=min(2*q+ivec2(1),size-1);float w=(x==0?1.0-f.x:f.x)*(y==0?1.0-f.y:f.y);\n"
 "  if(texelFetch(materialMap,src,0).r!=uint(floorMaterial)||texelFetch(normalMap,src,0).y<0.92||\n"
 "     abs(depthAt(src)-d)>0.08+0.025*d)continue;\n"
 "  delta+=w*texelFetch(traceMap,q,0).rgb;sum+=w;}\n"
 " if(sum>0.001)result.rgb=max(vec3(0),result.rgb+delta/sum);}\n";

static const char *present_fragment_shader=
 "#version 330 core\n"
 "uniform sampler2D hdrMap; uniform sampler2D velocityMap; uniform sampler2D normalMap; uniform sampler2D depthMap; uniform usampler2D materialMap; uniform float exposure;\n"
 "uniform float bloomStrength; uniform float bloomThreshold; uniform float motionBlurStrength; uniform float contactAoStrength; uniform int gaussianBloom;\n"
 "uniform int edgeTags; uniform float dofFocusDistance,dofAperture;\n"
 "uniform vec2 motionJitter;\n"
 "uniform int motionBlurQuality;\n"
 "uniform int contactCount; uniform int contactFloorMaterial; uniform int contactStoneFloor;\n"
 "uniform vec4 contactPrimitives[128]; uniform sampler2D contactGround; uniform vec2 contactCameraXZ,contactForward;\n"
 "uniform float contactTanHalf,contactJitterX,contactJitterY; uniform int linearOnly;\n"
 "layout(location=0) out vec4 outColor;layout(location=1) out vec4 displayHdr;\n"
 "uniform float displayHeadroom,displayBrightness;\n"
 "vec3 motionSample(vec2 pos,ivec2 center,ivec2 size,uint surface,float depth){\n"
 " ivec2 base=ivec2(floor(pos));vec2 f=pos-vec2(base);vec3 color=vec3(0);\n"
 " for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){\n"
 "  ivec2 q=clamp(base+ivec2(dx,dy),ivec2(0),size-ivec2(1));\n"
 "  float w=(dx==0?1.0-f.x:f.x)*(dy==0?1.0-f.y:f.y);\n"
 "  float d=texelFetch(depthMap,q,0).r;d=3.2/(64.0-d*63.95);\n"
 "  if(texelFetch(materialMap,q,0).r!=surface||abs(d-depth)>=0.1+depth*0.05)q=center;\n"
 "  color+=w*texelFetch(hdrMap,q,0).rgb;\n"
 " }return color;\n"
 "}\n"
 "void main(){\n"
 " ivec2 p=ivec2(gl_FragCoord.xy),size=textureSize(hdrMap,0);\n"
 " vec3 hdr=texelFetch(hdrMap,p,0).rgb,bloom=vec3(0);\n"
 " ivec2 d[4]=ivec2[4](ivec2(-1,0),ivec2(1,0),ivec2(0,-1),ivec2(0,1));\n"
 " if(bloomStrength>0.0&&gaussianBloom!=0){\n"
 "  for(int oy=-1;oy<=1;oy++)for(int ox=-1;ox<=1;ox++){\n"
 "   ivec2 q=p+ivec2(ox,oy);\n"
 "   if(all(greaterThanEqual(q,ivec2(0)))&&all(lessThan(q,size))){\n"
 "    vec3 v=texelFetch(hdrMap,q,0).rgb;\n"
 "    if(dot(v,vec3(0.2126,0.7152,0.0722))>bloomThreshold)\n"
 "     bloom+=v*(float((ox==0?2:1)*(oy==0?2:1))/16.0);\n"
 "   }\n"
 "  }\n"
 " }\n"
 " if(contactCount>0&&p.y<size.y/2&&\n"
 "    (texelFetch(materialMap,p,0).r==uint(contactFloorMaterial)||\n"
 "     (contactStoneFloor!=0&&texelFetch(materialMap,p,0).r==0u&&texelFetch(normalMap,p,0).g>0.35))){\n"
 /* A shelf is part of the wall. Only a thing that lies on it darkens it. */
 "  bool shelf=texelFetch(materialMap,p,0).r!=uint(contactFloorMaterial);\n"
 "  float ny=texelFetch(normalMap,p,0).g;\n"
 "  float d=texelFetch(depthMap,p,0).r;d=3.2/(64.0-d*63.95);\n"
 "  if(d<=20.0){\n"
 "   float sx=(2.0*(float(p.x)+0.5-contactJitterX)/float(size.x)-1.0)*contactTanHalf;\n"
 "   vec2 ray=vec2(contactForward.x-contactForward.y*sx,\n"
 "                 contactForward.y+contactForward.x*sx);\n"
 "   vec2 world=contactCameraXZ+ray*d;\n"
 "   for(int i=0;i<contactCount;i++){\n"
 "    vec4 object=contactPrimitives[i];\n"
 "    if(object.z==0.0||shelf!=(object.z<-1.5&&object.y>0.5))continue;\n"
 /* A rectangle around the part of an item that lies on carved stone. Each
  * floor pixel is darkened by how much of the item is drawn close to it. */
 "    if(object.z<-1.5){\n"
 "     vec4 lying=texelFetch(contactGround,ivec2(2*i,0),0);float reach=object.x;\n"
 "     if(ny>0.0&&float(p.x)>lying.x-reach&&float(p.x)<lying.z+reach&&\n"
 "        float(p.y)>lying.y-reach*(shelf?0.3:1.0)&&float(p.y)<lying.w+reach){\n"
 "      float turn=6.2831853*fract(52.9829189*fract(dot(vec2(p),vec2(0.06711056,0.00583715)))),near=0.0;\n"
 "      for(int k=0;k<24;k++){\n"
 "       float ring=sqrt((float(k)+0.5)/24.0),angle=turn+2.3999632*float(k);\n"
 "       ivec2 q=p+ivec2(round(reach*ring*vec2(cos(angle),0.55*sin(angle))));\n"
 "       if(float(q.y)<=lying.w&&all(greaterThanEqual(q,ivec2(0)))&&all(lessThan(q,size))&&\n"
 "          texelFetch(materialMap,q,0).r==13u)near+=1.4-ring;}\n"
 "      hdr*=1.0-object.w*(shelf?smoothstep(0.35,0.75,ny):1.0)*smoothstep(0.0,shelf?0.27:0.38,near/17.6);}\n"
 "     continue;}\n"
 "    if(object.z<0.0){\n"
 "     if(ny>0.0)for(int j=0;j<2;j++){\n"
 "      vec4 foot=texelFetch(contactGround,ivec2(2*i+j,0),0);\n"
 "      vec2 g=(vec2(p.x,size.y-1-p.y)+0.5-foot.xy)/foot.zw;float gd=dot(g,g);\n"
 "      if(gd<1.0)hdr*=1.0-object.w*0.72*(1.0-gd)*(1.0-gd);}\n"
 "     continue;}\n"
 "    vec4 ground=texelFetch(contactGround,ivec2(2*i,0),0);\n"
 "    float floorY=(float(p.y)+0.5-float(size.y)*0.5+contactJitterY)*\n"
 "                 (2.0*contactTanHalf/float(size.x))*d;\n"
 "    if(!(ny>=0.9||(ground.z>0.0&&contactStoneFloor!=0&&ny>0.0)))continue;\n"
 "    if(ground.z>0.0&&abs(floorY+0.5)>=0.05)continue;\n"
 "    vec2 delta=(world-object.xy)/object.z;float dist2=dot(delta,delta);\n"
 "    if(dist2<1.0){float factor=1.0-object.w*0.38*pow(1.0-dist2,2.0);\n"
 "     hdr*=factor;}\n"
 "    if(ground.z>0.0&&abs(floorY+0.5)<0.05){vec2 g=(world-ground.xy)/ground.zw;float gd=dot(g,g);\n"
 "     vec4 other=texelFetch(contactGround,ivec2(2*i+1,0),0);\n"
 "     if(other.z>0.0){g=(world-other.xy)/other.zw;gd=min(gd,dot(g,g));}\n"
 "     if(gd<1.0)hdr*=1.0-object.w*0.72*(1.0-gd)*(1.0-gd); }\n"
 "   }\n"
 "  }\n"
 " }\n"
 " if(linearOnly!=0){outColor=vec4(hdr,texelFetch(hdrMap,p,0).a);return;}\n"
 " float occlusion=0.0;\n"
 /* Cross bloom and contact AO sample the same four neighbors. Keep
  * their tap order and edge checks together and fetch normals only
  * when the depth gap can contribute occlusion. */
 " bool crossBloom=gaussianBloom==0&&bloomStrength>0.0;\n"
 " if(contactAoStrength>0.0||crossBloom){\n"
 "  float d0=texelFetch(depthMap,p,0).r;d0=3.2/(64.0-d0*63.95);\n"
 "  for(int k=0;k<4;k++){ivec2 q=p+d[k];\n"
 "   if(all(greaterThanEqual(q,ivec2(0)))&&all(lessThan(q,size))){\n"
 "    if(crossBloom){vec3 v=texelFetch(hdrMap,q,0).rgb;\n"
 "     if(dot(v,vec3(0.2126,0.7152,0.0722))>bloomThreshold)bloom+=v*0.25;}\n"
 "    if(contactAoStrength==0.0)continue;\n"
 "    float d1=texelFetch(depthMap,q,0).r;d1=3.2/(64.0-d1*63.95);\n"
 "    float gap=d0-d1;\n"
 "    if(gap>0.02&&gap<0.7){\n"
 "     vec3 n0=texelFetch(normalMap,p,0).rgb,n1=texelFetch(normalMap,q,0).rgb;\n"
 "     occlusion+=clamp(gap*1.5,0.0,1.0)*\n"
 "      (0.25+0.75*clamp(dot(n0,n1),0.0,1.0))*0.25;\n"
 "    }\n"
 "   }\n"
 "  }\n"
 " }\n"
 " if(motionBlurStrength>0.0){\n"
 /* As on the CPU, reject an invalid reprojection before clamping a
  * legitimate shutter segment. Temporal resolve still sees the sentinel. */
 "  vec2 raw=texelFetch(velocityMap,p,0).rg-motionJitter;\n"
 "  vec2 velocity=all(lessThanEqual(abs(raw),vec2(size)))?\n"
 "      clamp(raw*motionBlurStrength,-8.0,8.0):vec2(0);\n"
 /* A stationary pixel needs no shutter samples. Avoid depth and material
  * fetches until there is an actual blur segment to validate. */
 "  if(motionBlurQuality!=0){\n"
 "   if(max(abs(velocity.x),abs(velocity.y))>0.01){\n"
 "    uint surface=texelFetch(materialMap,p,0).r;\n"
 "    float centerDepth=texelFetch(depthMap,p,0).r;\n"
 "    centerDepth=3.2/(64.0-centerDepth*63.95);\n"
 "    hdr=vec3(0);\n"
 "    for(int k=-2;k<=2;k++){float w=abs(k)==2?0.125:0.25;\n"
 "     hdr+=w*motionSample(vec2(p)+velocity*float(k)*0.5,p,size,surface,centerDepth); }\n"
 "   }\n"
 "  }else{\n"
 "  uint surface=texelFetch(materialMap,p,0).r;\n"
 "  float centerDepth=texelFetch(depthMap,p,0).r;\n"
 "  centerDepth=3.2/(64.0-centerDepth*63.95);\n"
 "  hdr=vec3(0);\n"
 "  for(int k=-1;k<=1;k++){\n"
 "   ivec2 q=ivec2(floor(vec2(p)+velocity*float(k)+0.5));\n"
 "   q=clamp(q,ivec2(0),size-ivec2(1));\n"
 "   if(texelFetch(materialMap,q,0).r!=surface)q=p;\n"
 "   float sampleDepth=texelFetch(depthMap,q,0).r;\n"
 "   sampleDepth=3.2/(64.0-sampleDepth*63.95);\n"
 "   if(abs(sampleDepth-centerDepth)>0.1+centerDepth*0.05)q=p;\n"
 "   hdr+=texelFetch(hdrMap,q,0).rgb/3.0;\n"
 "  }\n"
 "  }\n"
 " }\n"
 " if(dofFocusDistance>0.0&&dofAperture>0.0){\n"
 "  float depth=texelFetch(depthMap,p,0).r;depth=3.2/(64.0-depth*63.95);\n"
 "  float radius=min(12.0,dofAperture*float(size.x)/448.0*max(0.0,1.0-dofFocusDistance/depth));\n"
 "  if(radius>0.0){\n"
 "   vec2 disk[8]=vec2[8](vec2(1,0),vec2(-1,0),vec2(0,1),vec2(0,-1),\n"
 "    vec2(.70710678,.70710678),vec2(-.70710678,.70710678),\n"
 "    vec2(.70710678,-.70710678),vec2(-.70710678,-.70710678));\n"
 "   float r=max(radius,1.0),weight=4.0;\n"
 "   vec3 color=4.0*texelFetch(hdrMap,p,0).rgb;\n"
 "   for(int k=0;k<8;k++){\n"
 "    ivec2 q=clamp(ivec2(floor(vec2(p)+disk[k]*r+0.5)),ivec2(0),size-ivec2(1));\n"
 "    float d=texelFetch(depthMap,q,0).r;d=3.2/(64.0-d*63.95);\n"
 "    if(texelFetch(materialMap,q,0).r!=texelFetch(materialMap,p,0).r)continue;\n"
 "    if(d+0.1+depth*0.05<depth)continue;\n"
 "    color+=texelFetch(hdrMap,q,0).rgb;weight+=1.0;\n"
 "   }\n"
 "   hdr=mix(hdr,color/weight,min(radius,1.0));\n"
 "  }\n"
 " }\n"
 " vec3 v=max(vec3(0),(hdr*(1.0-contactAoStrength*occlusion)+bloom*bloomStrength)*exposure);\n"
 /* Match dm1_modern_hdr_linear_rgb before the SDR curve clamps highlights. */
 " if(displayHeadroom>1.0){\n"
 "  vec3 c=v*displayBrightness;float peak=max(c.r,max(c.g,c.b));\n"
 "  if(peak>1.0){float r=displayHeadroom-1.0;c*=(1.0+r*((peak-1.0)/(peak-1.0+r)))/peak;}\n"
 "  displayHdr=vec4(c,1.0);\n"
 " }\n"
 " vec3 m=(v*(2.51*v+0.03))/(v*(2.43*v+0.59)+0.14);\n"
 " float tag=edgeTags!=0?float(texelFetch(materialMap,p,0).r)/255.0:1.0;\n"
 " outColor=vec4(pow(clamp(m,0,1),vec3(1.0/2.2)),tag);\n"
 "}\n";

static const char *temporal_fragment_shader=
 "#version 330 core\n"
 "uniform sampler2D hdrMap,velocityMap,normalMap,depthMap,historyColor,historyMeta;\n"
 "uniform usampler2D materialMap,historyMaterial;\n"
 "uniform float historyWeight,sourceDetailTolerance; uniform int historyValid,rejectSourceDetail;\n"
 "layout(location=0) out vec4 resolvedColor;\n"
 "layout(location=1) out vec4 resolvedMeta;\n"
 "layout(location=2) out uint resolvedMaterial;\n"
 "void main(){\n"
 " ivec2 p=ivec2(gl_FragCoord.xy),size=textureSize(hdrMap,0);\n"
 " vec3 current=texelFetch(hdrMap,p,0).rgb;\n"
 " uint material=texelFetch(materialMap,p,0).r;\n"
 " vec4 normalDetail=texelFetch(normalMap,p,0);vec3 normal=normalDetail.rgb;\n"
 " float depthSample=texelFetch(depthMap,p,0).r;\n"
 " float depth=3.2/(64.0-depthSample*63.95);\n"
 " vec2 velocity=texelFetch(velocityMap,p,0).rg;\n"
 " vec2 old=vec2(p)-velocity;\n"
 " float blend=0.0;vec3 prior=vec3(0);\n"
 " if(historyValid!=0&&all(greaterThanEqual(old,vec2(0)))&&all(lessThanEqual(old,vec2(size-1)))){\n"
 "  ivec2 base=ivec2(floor(old));vec2 fraction=old-vec2(base);float coverage=0.0;\n"
 "  for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){\n"
 /* The reprojected position is in bounds. Only a zero-weight
  * neighbour can cross the top or right edge at an integer centre.
  * Clamp its address to keep all four history taps defined. */
 "   ivec2 q=min(base+ivec2(dx,dy),size-1);\n"
 "   float w=(dx==0?1.0-fraction.x:fraction.x)*(dy==0?1.0-fraction.y:fraction.y);\n"
 "   vec4 meta=texelFetch(historyMeta,q,0);\n"
 "   vec4 oldColor=texelFetch(historyColor,q,0);\n"
 "   uint oldMaterial=texelFetch(historyMaterial,q,0).r;\n"
 "   if(oldMaterial==material&&w>0.0&&\n"
 "      (rejectSourceDetail==0||abs(normalDetail.a-oldColor.a)<=sourceDetailTolerance)&&\n"
 "      dot(normal,meta.rgb)>0.85&&abs(depth-meta.a)<0.1+depth*0.05){\n"
 "    coverage+=w;prior+=w*oldColor.rgb;\n"
 "   }\n"
 "  }\n"
 "  if(coverage>0.0){prior/=coverage;blend=historyWeight*coverage;}\n"
 " }\n"
 " vec3 lo=current,hi=current;\n"
 /* No history contributes after a cut or a rejected reprojection. */
 " if(blend>0.0){\n"
 /* Edge clamping only repeats values already in the neighbourhood.
  * The centre is in both extrema before the loop. */
 "  const ivec2 taps[8]=ivec2[8](ivec2(-1,-1),ivec2(0,-1),ivec2(1,-1),\n"
 "      ivec2(-1,0),ivec2(1,0),ivec2(-1,1),ivec2(0,1),ivec2(1,1));\n"
 "  for(int i=0;i<8;i++){\n"
 "   ivec2 q=clamp(p+taps[i],ivec2(0),size-1);\n"
 "   vec3 v=texelFetch(hdrMap,q,0).rgb;lo=min(lo,v);hi=max(hi,v);\n"
 "  }\n"
 " }\n"
 " resolvedColor=vec4(mix(current,clamp(prior,lo,hi),blend),normalDetail.a);\n"
 " resolvedMeta=vec4(normal,depth);\n"
 " resolvedMaterial=material;\n"
 "}\n";

static GLuint compile_shader_with(GlApi *g,GLenum kind,const char *prefix,const char *text){
 GLint ok=0;
 char message[1024];
 GLuint shader=g->CreateShader(kind);
 if(!shader)return 0;
 {const char *parts[2]={prefix,text};g->ShaderSource(shader,2,parts,NULL);}
 g->CompileShader(shader);
 g->GetShaderiv(shader,GL_COMPILE_STATUS,&ok);
 if(!ok){
  g->GetShaderInfoLog(shader,sizeof(message),NULL,message);
  SDL_SetError("DM1 modern GLSL compile: %s",message);
  g->DeleteShader(shader);return 0;
 }
 return shader;
}

static GLuint compile_shader(GlApi *g,GLenum kind,const char *text){
 return compile_shader_with(g,kind,"",text);
}

static GLuint link_program(GlApi *g,const char *vertexText,const char *prefix,const char *fragmentText){
 GLuint program=0,vertex=compile_shader(g,GL_VERTEX_SHADER,vertexText);
 GLuint fragment=compile_shader_with(g,GL_FRAGMENT_SHADER,prefix,fragmentText);
 GLint linked=0;
 if(vertex&&fragment&&(program=g->CreateProgram())){
  g->AttachShader(program,vertex);
  g->AttachShader(program,fragment);
  g->LinkProgram(program);
  g->GetProgramiv(program,GL_LINK_STATUS,&linked);
  if(!linked){
   char message[1024];
   g->GetProgramInfoLog(program,sizeof(message),NULL,message);
   SDL_SetError("DM1 modern GLSL link: %s",message);
   g->DeleteProgram(program);program=0;
  }
 }
 if(vertex)g->DeleteShader(vertex);
 if(fragment)g->DeleteShader(fragment);
 return program;
}

static GLuint scene_program(GlApi *g,int stone){
 return link_program(g,vertex_shader,stone?
     "#version 330 core\n#define CARVED_STONE 1\n":"#version 330 core\n",fragment_shader);
}

static GLuint make_texture(GlApi *g,int width,int height,GLint internal,
                            GLenum format,GLenum type){
 GLuint texture=0;
 g->GenTextures(1,&texture);
 if(!texture)return 0;
 g->BindTexture(GL_TEXTURE_2D,texture);
 g->TexImage2D(GL_TEXTURE_2D,0,internal,width,height,0,format,type,NULL);
 g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
 g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 g->BindTexture(GL_TEXTURE_2D,0);
 return texture;
}

/* Preserve stone detail at grazing angles where trilinear filtering alone
 * selects an unnecessarily coarse mip. Extension support is optional. */
static void material_anisotropy_init(GlState *state){
 enum { MAX_ANISOTROPY=0x84ff };
 GlGetFloatvProc *get_float;
 GLfloat maximum=1.0f;
 if(!SDL_GL_ExtensionSupported("GL_EXT_texture_filter_anisotropic") &&
    !SDL_GL_ExtensionSupported("GL_ARB_texture_filter_anisotropic"))return;
 get_float=(GlGetFloatvProc *)SDL_GL_GetProcAddress("glGetFloatv");
 state->textureParameterf=(GlTexParameterfProc *)SDL_GL_GetProcAddress("glTexParameterf");
 if(!get_float||!state->textureParameterf)return;
 get_float(MAX_ANISOTROPY,&maximum);
 if(!isfinite(maximum)||maximum<1.0f)return;
 state->materialAnisotropy=fminf(maximum,8.0f);
}

static GLuint make_texture_array(GlApi *g,int layers,int side){
 GLuint texture=0;
 g->GenTextures(1,&texture);
 if(!texture)return 0;
 g->BindTexture(GL_TEXTURE_2D_ARRAY,texture);
 g->TexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGBA8,side,side,
               layers,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
 g->TexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
 g->TexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 g->TexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_REPEAT);
 g->TexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_REPEAT);
 g->BindTexture(GL_TEXTURE_2D_ARRAY,0);
 return texture;
}

static unsigned detail_hash(int x,int y){
 unsigned value=(unsigned)((x&63)*73856093u)^((unsigned)(y&63)*19349663u);
 value^=value>>13;value*=1274126177u;return value^(value>>16);
}

static void make_mesh_detail(uint8_t *tile,int side){
 enum { SIZE=64 };
 _Static_assert(SIZE==DM1_MODERN_DRAGON_SCALE_SIZE,"Dragon detail texture mismatch");
 float height[SIZE*SIZE];
 uint8_t rgba[SIZE*SIZE*4];
 int x,y;
 for(y=0;y<SIZE;y++)for(x=0;x<SIZE;x++){
  float center=(detail_hash(x,y)&255u)/255.0f;
  float side=((detail_hash(x-1,y)&255u)+(detail_hash(x+1,y)&255u)+
              (detail_hash(x,y-1)&255u)+(detail_hash(x,y+1)&255u))/1020.0f;
  height[y*SIZE+x]=0.5f*center+0.5f*side;
 }
 for(y=0;y<SIZE;y++)for(x=0;x<SIZE;x++){
  float dx=height[y*SIZE+((x+1)&63)]-height[y*SIZE+((x-1)&63)];
  float dy=height[((y+1)&63)*SIZE+x]-height[((y-1)&63)*SIZE+x];
  int index=(y*SIZE+x)*4;
  rgba[index]=(uint8_t)fmaxf(0.0f,fminf(255.0f,128.0f-dx*100.0f));
  rgba[index+1]=(uint8_t)fmaxf(0.0f,fminf(255.0f,128.0f-dy*100.0f));
  rgba[index+2]=(uint8_t)fmaxf(0.0f,fminf(255.0f,128.0f+(height[y*SIZE+x]-0.5f)*180.0f));
  rgba[index+3]=dm1_modern_dragon_scales[y*SIZE+x];
 }
 for(y=0;y<side;y++)for(x=0;x<side;x++)
  memcpy(tile+((size_t)y*side+x)*4,rgba+((y%SIZE)*SIZE+x%SIZE)*4,4);
}

static void fsr_release(GlState *s);
static void still_free_targets(GlState *s);
static void still_forget(GlState *s);
static int skin_array(GlState *state){
 GlApi *g=&state->gl;
 g->ActiveTexture(GL_TEXTURE8);
 if(!state->creatureSkins){
  g->GenTextures(1,&state->creatureSkins);
  if(!state->creatureSkins)return 0;
  g->BindTexture(GL_TEXTURE_2D_ARRAY,state->creatureSkins);
  g->TexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGBA8,DM1_MODERN_SKIN_SIZE,DM1_MODERN_SKIN_SIZE,
                2*SKIN_SLOTS,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
  g->TexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
  g->TexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  g->TexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_REPEAT);
  g->TexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_REPEAT);
  for(int i=0;i<SKIN_SLOTS;i++)state->skinTypes[i]=-1;
  if(state->materialAnisotropy>1.0f){
   enum { TEXTURE_ANISOTROPY=0x84fe };
   state->textureParameterf(GL_TEXTURE_2D_ARRAY,TEXTURE_ANISOTROPY,state->materialAnisotropy);
  }
 }
 g->BindTexture(GL_TEXTURE_2D_ARRAY,state->creatureSkins);
 g->PixelStorei(GL_UNPACK_ALIGNMENT,1);
 return 1;
}

/* Return the slot that holds the maps of a creature type, loading them on
 * first sight, or -1 to keep the baked vertex colours. The least recently
 * drawn creature makes room, but never one that is part of this frame. */
static int creature_skin(GlState *state,int type){
 GlApi *g=&state->gl;
 int slot=-1;
 uint8_t *loaded;
 if(type<0||type>=DM1_MODERN_CREATURE_TYPES||state->skinMissing[type])return -1;
 if(state->creatureSkins)for(int i=0;i<SKIN_SLOTS;i++)
  if(state->skinTypes[i]==type){state->skinUsed[i]=state->skinFrame;return i;}
 for(int i=0;i<SKIN_SLOTS;i++)
  if(state->skinUsed[i]<state->skinFrame&&
     (slot<0||state->skinUsed[i]<state->skinUsed[slot]))slot=i;
 if(slot<0)return -1;
 if(!(loaded=dm1_modern_creature_skin_load(type))){state->skinMissing[type]=1;return -1;}
 if(!skin_array(state)){free(loaded);return -1;}
 g->TexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,2*slot,DM1_MODERN_SKIN_SIZE,
                  DM1_MODERN_SKIN_SIZE,2,GL_RGBA,GL_UNSIGNED_BYTE,loaded);
 g->GenerateMipmap(GL_TEXTURE_2D_ARRAY);
 free(loaded);
 state->skinTypes[slot]=type;state->skinUsed[slot]=state->skinFrame;
 return slot;
}

/* Return the maps of a scanned floor item, or NULL to keep its vertex
 * colours. A slot for items counts as drawn while any of its four is. */
static const ItemSkin *item_skin(GlState *state,unsigned graphic,unsigned corners){
 enum { SIDE=DM1_MODERN_ITEM_SKIN_SIZE };
 GlApi *g=&state->gl;
 ItemSkin *skin=NULL;
 uint8_t *loaded;
 int slot=-1,part=0,fresh=0;
 uint64_t oldest=state->skinFrame;
 if(!graphic)return NULL;
 for(int i=0;i<state->itemSkinCount&&!skin;i++)
  if(state->itemSkins[i].graphic==graphic)skin=state->itemSkins+i;
 if(!skin){
  if(state->itemSkinCount==ITEM_SKINS)return NULL;
  skin=state->itemSkins+state->itemSkinCount++;
  *skin=(ItemSkin){.graphic=graphic,.corners=corners,
                   .uv=dm1_modern_item_skin_corners(graphic,corners)};
 }
 if(!skin->uv||skin->corners!=corners||!skin_array(state))return NULL;
 const int id=(int)(skin-state->itemSkins)+1;
 if(state->skinTypes[skin->slot]==SKIN_ITEMS&&state->slotItems[skin->slot][skin->part]==id){
  skin->used=state->skinUsed[skin->slot]=state->skinFrame;
  return skin;
 }
 /* A free or old place among the items comes first, then the oldest slot. */
 for(int i=0;i<SKIN_SLOTS;i++)if(state->skinTypes[i]==SKIN_ITEMS)for(int k=0;k<4;k++){
  const int other=state->slotItems[i][k];
  const uint64_t used=other?state->itemSkins[other-1].used:0;
  if(used<oldest){oldest=used;slot=i;part=k;}
 }
 if(slot<0||oldest){
  int empty=-1;
  for(int i=0;i<SKIN_SLOTS;i++)
   if(state->skinTypes[i]==-1||(slot<0&&state->skinUsed[i]<state->skinFrame&&
      (empty<0||(state->skinTypes[empty]!=-1&&state->skinUsed[i]<state->skinUsed[empty]))))empty=i;
  if(empty>=0){slot=empty;part=0;fresh=1;}
 }
 if(slot<0)return NULL;
 if(!(loaded=dm1_modern_item_skin_load(graphic))){free(skin->uv);skin->uv=NULL;return NULL;}
 if(fresh)for(int k=0;k<4;k++)state->slotItems[slot][k]=0;
 g->TexSubImage3D(GL_TEXTURE_2D_ARRAY,0,part%2*SIDE,part/2*SIDE,2*slot,SIDE,SIDE,2,
                  GL_RGBA,GL_UNSIGNED_BYTE,loaded);
 g->GenerateMipmap(GL_TEXTURE_2D_ARRAY);
 free(loaded);
 state->skinTypes[slot]=SKIN_ITEMS;state->slotItems[slot][part]=id;
 state->skinUsed[slot]=skin->used=state->skinFrame;
 skin->slot=slot;skin->part=part;
 return skin;
}

void dm1_modern_gl_destroy(Dm1ModernGl *backend){
 GlState *state;
 if(!backend||!backend->state)return;
 state=(GlState *)backend->state;
 for(int i=0;i<state->itemSkinCount;i++)free(state->itemSkins[i].uv);
 for(int i=0;i<DM1_MODERN_PRIMITIVE_CAPACITY;i++){
  free(state->creatureVolumes[i]);
 }
 free(state->mummyAnatomy);free(state->listData);free(state->listIndex);
 for(int i=0;i<DM1_MODERN_CREATURE_TYPES;i++){
  dm1_modern_creature_sculpt_free(&state->sculpts[i]);
 }
 /* Context loss makes GL names invalid; release CPU ownership without issuing
  * GL calls in an unrelated context. The adapter normally binds the owner. */
 if(SDL_GL_GetCurrentContext()!=state->ownerContext){
  free(state);backend->state=NULL;return;
 }
 if(state->gl.DeleteTextures){
  if(state->gl.DeleteFramebuffers)still_free_targets(state);
  if(state->shadowCube)state->gl.DeleteTextures(1,&state->shadowCube);
  if(state->sampleColor)state->gl.DeleteTextures(1,&state->sampleColor);
  if(state->flaskUnderlay)state->gl.DeleteTextures(1,&state->flaskUnderlay);
  if(state->sampleDepth)state->gl.DeleteTextures(1,&state->sampleDepth);
  if(state->hdr)state->gl.DeleteTextures(1,&state->hdr);
  if(state->presentTexture)state->gl.DeleteTextures(1,&state->presentTexture);
  if(state->displayHdr)state->gl.DeleteTextures(1,&state->displayHdr);
  if(state->contactTexture)state->gl.DeleteTextures(1,&state->contactTexture);
  if(state->reflectionTrace)state->gl.DeleteTextures(1,&state->reflectionTrace);
  if(state->reflectionTexture)state->gl.DeleteTextures(1,&state->reflectionTexture);
  if(state->contactGroundTexture)state->gl.DeleteTextures(1,&state->contactGroundTexture);
  if(state->temporalColor[0])state->gl.DeleteTextures(1,&state->temporalColor[0]);
  if(state->temporalColor[1])state->gl.DeleteTextures(1,&state->temporalColor[1]);
  if(state->temporalMeta[0])state->gl.DeleteTextures(1,&state->temporalMeta[0]);
  if(state->temporalMeta[1])state->gl.DeleteTextures(1,&state->temporalMeta[1]);
  if(state->temporalMaterial[0])state->gl.DeleteTextures(1,&state->temporalMaterial[0]);
  if(state->temporalMaterial[1])state->gl.DeleteTextures(1,&state->temporalMaterial[1]);
  if(state->material)state->gl.DeleteTextures(1,&state->material);
  if(state->normal)state->gl.DeleteTextures(1,&state->normal);
  if(state->velocity)state->gl.DeleteTextures(1,&state->velocity);
  if(state->depth)state->gl.DeleteTextures(1,&state->depth);
  if(state->wallDepth)state->gl.DeleteTextures(1,&state->wallDepth);
  if(state->bodyDepthFbo)state->gl.DeleteFramebuffers(1,&state->bodyDepthFbo);
  if(state->albedoArray)state->gl.DeleteTextures(1,&state->albedoArray);
  if(state->normalArray)state->gl.DeleteTextures(1,&state->normalArray);
  if(state->roughnessArray)state->gl.DeleteTextures(1,&state->roughnessArray);
  if(state->environment)state->gl.DeleteTextures(1,&state->environment);
  if(state->creatureSkins)state->gl.DeleteTextures(1,&state->creatureSkins);
  if(state->brdfLut)state->gl.DeleteTextures(1,&state->brdfLut);
  if(state->pointShadow)state->gl.DeleteTextures(1,&state->pointShadow);
  if(state->spriteArray)state->gl.DeleteTextures(1,&state->spriteArray);
  if(state->stoneMaps)state->gl.DeleteTextures(1,&state->stoneMaps);
  if(state->panelPreview)state->gl.DeleteTextures(1,&state->panelPreview);
 if(state->sourceSurface)state->gl.DeleteTextures(1,&state->sourceSurface);
 if(state->sourceOrnaments)state->gl.DeleteTextures(1,&state->sourceOrnaments);
 }
 if(state->shadowFbo)state->gl.DeleteFramebuffers(1,&state->shadowFbo);
 if(state->shadowProgram)state->gl.DeleteProgram(state->shadowProgram);
 if(state->stillProgram)state->gl.DeleteProgram(state->stillProgram);
 if(state->sampleFbo)state->gl.DeleteFramebuffers(1,&state->sampleFbo);
 if(state->fbo)state->gl.DeleteFramebuffers(1,&state->fbo);
 if(state->presentFbo)state->gl.DeleteFramebuffers(1,&state->presentFbo);
 if(state->contactFbo)state->gl.DeleteFramebuffers(1,&state->contactFbo);
 if(state->reflectionTraceFbo)state->gl.DeleteFramebuffers(1,&state->reflectionTraceFbo);
 if(state->reflectionFbo)state->gl.DeleteFramebuffers(1,&state->reflectionFbo);
 if(state->temporalFbo[0])state->gl.DeleteFramebuffers(1,&state->temporalFbo[0]);
 if(state->temporalFbo[1])state->gl.DeleteFramebuffers(1,&state->temporalFbo[1]);
 if(state->vao)state->gl.DeleteVertexArrays(1,&state->vao);
 if(state->vbo)state->gl.DeleteBuffers(1,&state->vbo);
 if(state->ibo)state->gl.DeleteBuffers(1,&state->ibo);
 if(state->plainProgram)state->gl.DeleteProgram(state->plainProgram);
 if(state->stoneProgram)state->gl.DeleteProgram(state->stoneProgram);
 if(state->meshDepthProgram)state->gl.DeleteProgram(state->meshDepthProgram);
 if(state->wallDepthProgram)state->gl.DeleteProgram(state->wallDepthProgram);
 if(state->bodyDepthProgram)state->gl.DeleteProgram(state->bodyDepthProgram);
 if(state->volumeProgram)state->gl.DeleteProgram(state->volumeProgram);
 if(state->presentProgram)state->gl.DeleteProgram(state->presentProgram);
 if(state->temporalProgram)state->gl.DeleteProgram(state->temporalProgram);
 if(state->reflectionProgram)state->gl.DeleteProgram(state->reflectionProgram);
 if(state->reflectionCompositeProgram)state->gl.DeleteProgram(state->reflectionCompositeProgram);
 fsr_release(state);
 free(state);backend->state=NULL;
}

static int allocate_viewport_targets(GlState *s,int width,int height);
static GLuint reflection_program(GlApi *g,const char *fragmentSource);
static void uniform_integer(const GlApi *g,GLuint program,const char *name,int value);
static void uniform1(GlApi *g,GLuint program,const char *name,float value);
static void uniform2(GlApi *g,GLuint program,const char *name,float a,float b);
static void uniform3(GlApi *g,GLuint program,const char *name,const float v[3]);

int dm1_modern_gl_create(Dm1ModernGl *backend,int width,int height){
 GlState *s;
 GLuint vertex,fragment;
 GLint linked=0;
 if(!backend||backend->state||width<1||height<1||
    !SDL_GL_GetCurrentContext())return 0;
 s=(GlState *)calloc(1,sizeof(*s));
 if(!s)return 0;
 backend->state=s;s->width=width;s->height=height;
 s->ownerContext=SDL_GL_GetCurrentContext();
 if(!load_api(&s->gl))goto fail;
 s->program=s->plainProgram=scene_program(&s->gl,0);
 if(!s->program)goto fail;
 vertex=compile_shader(&s->gl,GL_VERTEX_SHADER,present_vertex_shader);
 fragment=compile_shader(&s->gl,GL_FRAGMENT_SHADER,present_fragment_shader);
 if(!vertex||!fragment){
  if(vertex)s->gl.DeleteShader(vertex);
  if(fragment)s->gl.DeleteShader(fragment);
  goto fail;
 }
 s->presentProgram=s->gl.CreateProgram();
 s->gl.AttachShader(s->presentProgram,vertex);
 s->gl.AttachShader(s->presentProgram,fragment);
 s->gl.LinkProgram(s->presentProgram);
 s->gl.GetProgramiv(s->presentProgram,GL_LINK_STATUS,&linked);
 s->gl.DeleteShader(vertex);s->gl.DeleteShader(fragment);
 if(!linked)goto fail;
 s->gl.GenVertexArrays(1,&s->vao);
 s->gl.GenBuffers(1,&s->vbo);s->gl.GenBuffers(1,&s->ibo);
 s->contactGroundTexture=make_texture(&s->gl,DM1_MODERN_PRIMITIVE_CAPACITY*2,1,
                                     GL_RGBA32F,GL_RGBA,GL_FLOAT);
 if(!allocate_viewport_targets(s,width,height))goto fail;
 s->albedoArray=make_texture_array(&s->gl,DM1_MODERN_MATERIAL_CAPACITY+3,DM1_MODERN_SURFACE_TILE_SIZE);
 s->normalArray=make_texture_array(&s->gl,DM1_MODERN_MATERIAL_CAPACITY,DM1_MODERN_SURFACE_TILE_SIZE);
 s->roughnessArray=make_texture_array(&s->gl,DM1_MODERN_MATERIAL_CAPACITY,DM1_MODERN_SURFACE_TILE_SIZE);
 material_anisotropy_init(s);
 s->spriteArray=make_texture_array(&s->gl,DM1_MODERN_PRIMITIVE_CAPACITY,256);
 s->gl.BindTexture(GL_TEXTURE_2D_ARRAY,s->spriteArray);
 s->gl.TexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
 s->gl.TexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 s->gl.GenTextures(1,&s->environment);
 s->gl.GenTextures(1,&s->brdfLut);
 s->gl.GenTextures(1,&s->pointShadow);
 s->gl.GenTextures(1,&s->panelPreview);
 s->gl.GenTextures(1,&s->sourceSurface);
 s->gl.GenTextures(1,&s->sourceOrnaments);
 if(!s->contactGroundTexture||!s->vao||!s->vbo||!s->ibo||!s->hdr||!s->presentTexture||!s->material||!s->normal||!s->velocity||!s->depth||
    !s->albedoArray||!s->normalArray||!s->roughnessArray||!s->spriteArray||
    !s->environment||!s->brdfLut||!s->pointShadow||
    !s->panelPreview||!s->sourceSurface||!s->sourceOrnaments)goto fail;
 s->gl.BindFramebuffer(GL_FRAMEBUFFER,0);
 return 1;
fail:
 if(s->gl.BindFramebuffer)s->gl.BindFramebuffer(GL_FRAMEBUFFER,0);
 dm1_modern_gl_destroy(backend);
 return 0;
}

/* The render targets are the only resources tied to the viewport size.
 * Keep the shader programs, material arrays, HDR environment and geometry
 * cache in the owner context when dynamic resolution changes. */
static void release_viewport_targets(GlState *s){
 GlApi *g=&s->gl;
 still_free_targets(s);
 GLuint textures[]={s->hdr,s->presentTexture,s->displayHdr,s->material,s->normal,s->velocity,s->depth,
                    s->sampleColor,s->sampleDepth,s->contactTexture,s->reflectionTrace,s->reflectionTexture,
                    s->planarColor,s->planarDepth,
                    s->temporalColor[0],s->temporalColor[1],
                    s->temporalMeta[0],s->temporalMeta[1],
                    s->temporalMaterial[0],s->temporalMaterial[1]};
 GLuint fbos[]={s->fbo,s->presentFbo,s->sampleFbo,s->contactFbo,
                s->temporalFbo[0],s->temporalFbo[1],s->reflectionTraceFbo,s->reflectionFbo,s->planarFbo};
 for(size_t i=0;i<sizeof(textures)/sizeof(textures[0]);i++)
  if(textures[i])g->DeleteTextures(1,&textures[i]);
 for(size_t i=0;i<sizeof(fbos)/sizeof(fbos[0]);i++)
  if(fbos[i])g->DeleteFramebuffers(1,&fbos[i]);
 s->hdr=s->presentTexture=s->displayHdr=s->material=s->normal=s->velocity=s->depth=0;
 if(s->wallDepth)g->DeleteTextures(1,&s->wallDepth);
 if(s->bodyDepthFbo)g->DeleteFramebuffers(1,&s->bodyDepthFbo);
 s->wallDepth=s->bodyDepthFbo=0;
 s->sampleColor=s->sampleDepth=s->sampleFbo=s->contactTexture=s->contactFbo=0;
 s->fbo=s->presentFbo=0;
 s->reflectionTrace=s->reflectionTexture=s->reflectionTraceFbo=s->reflectionFbo=0;
 s->planarColor=s->planarDepth=s->planarFbo=0;
 s->reflectionApplied=s->geometryValid=0;
 memset(s->temporalColor,0,sizeof(s->temporalColor));
 memset(s->temporalMeta,0,sizeof(s->temporalMeta));
 memset(s->temporalMaterial,0,sizeof(s->temporalMaterial));
 memset(s->temporalFbo,0,sizeof(s->temporalFbo));
}

static int allocate_viewport_targets(GlState *s,int width,int height){
 GlApi *g=&s->gl;
 GLenum attachments[4]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1,
                        GL_COLOR_ATTACHMENT2,GL_COLOR_ATTACHMENT3};
 s->hdr=make_texture(g,width,height,GL_RGBA16F,GL_RGBA,GL_FLOAT);
 s->presentTexture=make_texture(g,width,height,GL_RGBA8,GL_RGBA,GL_UNSIGNED_BYTE);
 s->material=make_texture(g,width,height,GL_R16UI,GL_RED_INTEGER,GL_UNSIGNED_SHORT);
 s->normal=make_texture(g,width,height,GL_RGBA16F,GL_RGBA,GL_FLOAT);
 s->velocity=make_texture(g,width,height,GL_RG16F,GL_RG,GL_FLOAT);
 s->depth=make_texture(g,width,height,GL_DEPTH_COMPONENT32F,GL_DEPTH_COMPONENT,GL_FLOAT);
 if(!s->hdr||!s->presentTexture||!s->material||!s->normal||!s->velocity||!s->depth)
  return 0;
 g->GenFramebuffers(1,&s->fbo);
 if(!s->fbo)return 0;
 g->BindFramebuffer(GL_FRAMEBUFFER,s->fbo);
 g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,s->hdr,0);
 g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT1,GL_TEXTURE_2D,s->material,0);
 g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT2,GL_TEXTURE_2D,s->normal,0);
 g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT3,GL_TEXTURE_2D,s->velocity,0);
 g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,s->depth,0);
 g->DrawBuffers(4,attachments);
 if(g->CheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)return 0;
 g->GenFramebuffers(1,&s->presentFbo);
 if(!s->presentFbo)return 0;
 g->BindFramebuffer(GL_FRAMEBUFFER,s->presentFbo);
 g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,s->presentTexture,0);
 g->DrawBuffers(1,attachments);
 return g->CheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
}

int dm1_modern_gl_resize(Dm1ModernGl *backend,int width,int height){
 GlState *s;
 GlState next={0};
 if(!backend||!backend->state||width<1||height<1||
    width>INT_MAX/2||height>INT_MAX/2)return 0;
 s=(GlState *)backend->state;
 if(SDL_GL_GetCurrentContext()!=s->ownerContext)return 0;
 if(width==s->width&&height==s->height)return 1;
 next.gl=s->gl;
 if(!allocate_viewport_targets(&next,width,height)){
  s->gl.BindFramebuffer(GL_FRAMEBUFFER,0);
  release_viewport_targets(&next);
  return 0;
 }
 s->gl.BindFramebuffer(GL_FRAMEBUFFER,0);
 release_viewport_targets(s);
 s->hdr=next.hdr;s->presentTexture=next.presentTexture;s->material=next.material;
 s->normal=next.normal;s->velocity=next.velocity;s->depth=next.depth;
 s->fbo=next.fbo;s->presentFbo=next.presentFbo;
 s->width=width;s->height=height;
 s->supersample=0;s->rendered=0;s->contactApplied=0;s->contactCount=0;
 s->temporalValid=0;s->temporalResolved=0;s->temporalIndex=0;
 s->edgeTags=0;s->sourceDetailEnabled=0;s->temporalDetailEnabled=0;
 return 1;
}

int dm1_modern_gl_set_supersampling(Dm1ModernGl *backend,int factor){
 GlState *s;
 GlApi *g;
 if(!backend||!backend->state||(factor!=1&&factor!=2))return 0;
 s=(GlState *)backend->state;g=&s->gl;
 if(SDL_GL_GetCurrentContext()!=s->ownerContext)return 0;
 if(factor==2&&!s->sampleFbo){
  GLuint fbo=0,color,depth;
  GLenum attachment=GL_COLOR_ATTACHMENT0;
  if(s->width>INT_MAX/2||s->height>INT_MAX/2)return 0;
  color=make_texture(g,2*s->width,2*s->height,GL_RGBA16F,GL_RGBA,GL_FLOAT);
  depth=make_texture(g,2*s->width,2*s->height,GL_DEPTH_COMPONENT32F,GL_DEPTH_COMPONENT,GL_FLOAT);
  g->GenFramebuffers(1,&fbo);
  if(fbo&&color&&depth){
   g->BindFramebuffer(GL_FRAMEBUFFER,fbo);
   g->FramebufferTexture2D(GL_FRAMEBUFFER,attachment,GL_TEXTURE_2D,color,0);
   g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,depth,0);
   g->DrawBuffers(1,&attachment);
   if(g->CheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE){
    s->sampleFbo=fbo;s->sampleColor=color;s->sampleDepth=depth;
   }
   g->BindFramebuffer(GL_FRAMEBUFFER,0);
  }
  if(!s->sampleFbo){
   g->DeleteFramebuffers(1,&fbo);
   g->DeleteTextures(1,&color);g->DeleteTextures(1,&depth);
   return 0;
  }
 }
 if(s->supersample!=(factor==2))dm1_modern_gl_temporal_reset(backend);
 s->supersample=factor==2;
 return 1;
}

/* Check the base viewport. The optional HDR pass doubles its scale. */
static int source_viewport(const GlState *s){
 return dm1_modern_source_pixel_scale(s->width,s->height)!=0;
}

static const char stone_bake_shader[]=
 "#version 330 core\n"
#include "dm1_modern_stone_gl.inc"
 ;

enum { STONE_KINDS=4, STONE_BANDS=16 };

/* Draw one tile in bands. A single large draw could exceed the time limit
 * that some drivers put on one command. */
static void stone_bands(GlApi *g,int side){
 for(int i=0;i<STONE_BANDS;i++){
  g->Viewport(0,side*i/STONE_BANDS,side,side/STONE_BANDS);
  g->DrawArrays(GL_TRIANGLES,0,3);
 }
}

/* Carve the wall, floor, ceiling and close-up rock on the GPU. Each kind
 * takes two layers: pigment with height, then slopes, roughness and
 * occlusion. The first pass writes the raw height fields and the second
 * derives everything else from them. */
int dm1_modern_gl_set_stone_maps(Dm1ModernGl *backend,int side){
 GlState *s;
 GlApi *g;
 GLuint maps=0,raw=0,fbo=0,program=0;
 const GLenum targets[2]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};
 int ok=0;
 if(!backend||!backend->state||side<0||side>4096||(side&(side-1))||
    (side&&side<256)||!SDL_GL_GetCurrentContext())return 0;
 s=(GlState *)backend->state;g=&s->gl;
 if(SDL_GL_GetCurrentContext()!=s->ownerContext)return 0;
 if(side==s->stoneSide)return 1;
 still_forget(s);
 if(!side){
  g->DeleteTextures(1,&s->stoneMaps);
  s->stoneMaps=0;s->stoneSide=0;
  return 1;
 }
 while(g->GetError()!=GL_NO_ERROR){}
 program=reflection_program(g,stone_bake_shader);
 if(!program)goto done;
 g->GenTextures(1,&maps);g->GenTextures(1,&raw);g->GenFramebuffers(1,&fbo);
 if(!maps||!raw||!fbo)goto done;
 g->ActiveTexture(GL_TEXTURE0);
 g->BindTexture(GL_TEXTURE_2D_ARRAY,raw);
 g->TexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGBA16F,side,side,2,0,GL_RGBA,GL_FLOAT,NULL);
 g->TexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
 g->TexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 g->BindTexture(GL_TEXTURE_2D_ARRAY,maps);
 g->TexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGBA8,side,side,2*STONE_KINDS,0,
               GL_RGBA,GL_UNSIGNED_BYTE,NULL);
 g->BindFramebuffer(GL_FRAMEBUFFER,fbo);
 g->DrawBuffers(2,targets);
 g->Disable(GL_DEPTH_TEST);
 g->BindVertexArray(s->vao);
 g->UseProgram(program);
 uniform_integer(g,program,"raw",0);
 uniform_integer(g,program,"side",side);
 for(int kind=0;kind<STONE_KINDS;kind++){
  uniform_integer(g,program,"kind",kind);
  for(int pass=0;pass<2;pass++){
   GLuint target=pass?maps:raw;
   g->BindTexture(GL_TEXTURE_2D_ARRAY,pass?raw:0);
   for(int i=0;i<2;i++)g->FramebufferTextureLayer(GL_FRAMEBUFFER,targets[i],
       target,0,pass?2*kind+i:i);
   if(g->CheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)goto done;
   uniform_integer(g,program,"derive",pass);
   stone_bands(g,side);
   if(!pass){
    g->BindTexture(GL_TEXTURE_2D_ARRAY,raw);
    g->GenerateMipmap(GL_TEXTURE_2D_ARRAY);
   }
  }
 }
 g->BindTexture(GL_TEXTURE_2D_ARRAY,maps);
 g->GenerateMipmap(GL_TEXTURE_2D_ARRAY);
 g->TexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
 g->TexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 if(s->materialAnisotropy>1.0f)
  s->textureParameterf(GL_TEXTURE_2D_ARRAY,0x84fe,s->materialAnisotropy);
 ok=g->GetError()==GL_NO_ERROR;
done:
 g->BindFramebuffer(GL_FRAMEBUFFER,0);
 g->UseProgram(0);
 g->BindTexture(GL_TEXTURE_2D_ARRAY,0);
 if(fbo)g->DeleteFramebuffers(1,&fbo);
 if(raw)g->DeleteTextures(1,&raw);
 if(program)g->DeleteProgram(program);
 if(ok){
  if(s->stoneMaps)g->DeleteTextures(1,&s->stoneMaps);
  s->stoneMaps=maps;s->stoneSide=side;
 }else if(maps)g->DeleteTextures(1,&maps);
 return ok;
}

/* The carved stone replaces the built-in tiles only. Custom maps and source
 * detail studies keep their own surfaces. */
static int stone_maps_active(const GlState *s,const Dm1ModernScene *scene){
 return s->stoneMaps&&scene->carvedStone&&scene->sourceSmoothSurfaces&&!scene->sourceSurfaceDetail&&
     scene->materials[0].albedo.rgba8==scene->proceduralAlbedo[0]&&
     scene->materials[1].albedo.rgba8==scene->proceduralAlbedo[1]&&
     scene->materials[7].albedo.rgba8==scene->proceduralAlbedo[0];
}

/* The bands beside the source view have no source page. */
static int stone_side_view(const GlState *s,const Dm1ModernScene *scene){
 return stone_maps_active(s,scene)&&!scene->sourceSurfaceOwner&&scene->worldBoundaryWalls;
}

static void stone_view(const GlState *s,const Dm1ModernCamera *camera,int samples){
 /* Source pixels are measured from the middle column and the top row of
  * the 224 x 136 view. Lateral images carry their offset in the jitter. */
 float scale=s->width*tanf(1.10f*0.5f)/(224.0f*tanf(camera->fieldOfViewRadians*0.5f));
 float value[4]={(0.5f*s->width+camera->jitterX)*samples,
     (0.5f*s->height+camera->jitterY-68.0f*scale)*samples,scale*samples,0.0f};
 s->gl.Uniform4fv(s->gl.GetUniformLocation(s->program,"stoneView"),1,value);
}

/* The side bands show the dungeon from the stone camera. */
static void stone_warp(const GlState *s,GLuint program,int on){
 const float focal=112.0f/tanf(1.10f*0.5f);
 const float side[4]={focal/290.0f,1.3125f,(68.0f-37.1f)/290.0f,(68.0f-40.4f)/290.0f},none[4]={0};
 s->gl.Uniform4fv(s->gl.GetUniformLocation(program,"stoneWarp"),1,on?side:none);
}
static void stone_warp_uniform(const GlState *s,const Dm1ModernScene *scene,GLuint program){
 stone_warp(s,program,stone_side_view(s,scene));
}

/* The eight nearest fittings darken the wall behind them. */
static void fitting_shadow_uniforms(const GlState *s,const Dm1ModernScene *scene,const Dm1ModernCamera *camera){
 enum { MOST=8 };
 float face[MOST][4]={{0}},box[MOST][4]={{0}},far2[MOST];
 int count=0;
 for(int i=0;i<scene->fittingCount&&i<DM1_MODERN_FITTINGS;i++){
  const Dm1ModernFittingMesh *mesh=dm1_modern_fitting_mesh(scene->fitting[i].kind);
  const float dx=scene->fitting[i].x+0.5f-camera->x,dz=scene->fitting[i].z+0.5f-camera->z;
  const float distance=dx*dx+dz*dz;
  int at=count<MOST?count:MOST;
  if(!mesh)continue;
  while(at>0&&far2[at-1]>distance)at--;
  if(at==MOST)continue;
  if(count<MOST)count++;
  for(int k=count-1;k>at;k--){
   memcpy(face[k],face[k-1],sizeof(face[k]));memcpy(box[k],box[k-1],sizeof(box[k]));far2[k]=far2[k-1];
  }
  far2[at]=distance;
  face[at][0]=scene->fitting[i].x;face[at][1]=scene->fitting[i].z;
  face[at][2]=scene->fitting[i].face;face[at][3]=scene->fitting[i].kind;
  const float center=scene->fitting[i].top+0.5f*scene->fitting[i].height;
  box[at][0]=(scene->fitting[i].left+0.5f*scene->fitting[i].width-112.0f)/160.0f;
  box[at][1]=(40.4f-3.3f*fminf(fmaxf((center-9.0f)/111.0f,0.0f),1.0f)-center)/160.0f;
  box[at][2]=scene->fitting[i].height/160.0f;box[at][3]=mesh->depth;
 }
 uniform_integer(&s->gl,s->program,"stoneFittingCount",count);
 if(!count)return;
 s->gl.Uniform4fv(s->gl.GetUniformLocation(s->program,"stoneFittings"),MOST,&face[0][0]);
 s->gl.Uniform4fv(s->gl.GetUniformLocation(s->program,"stoneFittingBox"),MOST,&box[0][0]);
}

/* A closed door too far away for a graphic of its own. The side bands draw
 * theirs afterwards. */
static int far_door(const GlState *s,const Dm1ModernScene *scene,int x,int z){
 return scene->sourceClass[z][x]==4&&scene->floorSet[z][x]&&!stone_side_view(s,scene);
}

static void stone_uniforms(const GlState *s,const Dm1ModernScene *scene,const Dm1ModernCamera *camera){
 const GlApi *g=&s->gl;
 float cells[DM1_MODERN_GRID_SIZE][4]={{0}},pits[DM1_MODERN_GRID_SIZE][4]={{0}},
       floors[DM1_MODERN_GRID_SIZE][4]={{0}};
 /* Ahead, right, height above the eye and strength of the party's light. */
 float lamp[4]={0.10f,0.26f,0.06f,0.65f};
 /* A door square shows its own panel and frame. The stone continues to
  * the walls behind it. Beyond three squares the shader makes the door. */
 for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++)
  if((scene->solid[z][x]&&scene->sourceClass[z][x]!=4)||far_door(s,scene,x,z)||(scene->roomCount&&scene->sourceClass[z][x]==3))
   cells[z][x/8]+=(float)(1<<(x%8));
 if(scene->roomCount>0){
  float rooms[DM1_MODERN_ROOMS][4]={{0}};
  for(int i=0;i<scene->roomCount&&i<DM1_MODERN_ROOMS;i++){
   rooms[i][0]=scene->room[i].x;rooms[i][1]=scene->room[i].z;
   rooms[i][2]=scene->room[i].face;rooms[i][3]=scene->room[i].kind;
  }
  g->Uniform4fv(g->GetUniformLocation(s->program,"stoneRooms"),DM1_MODERN_ROOMS,&rooms[0][0]);
 }
 uniform_integer(g,s->program,"stoneRoomCount",scene->roomCount);
 const int texts=scene->textPages?
     scene->textCount<DM1_MODERN_TEXTS?scene->textCount:DM1_MODERN_TEXTS:0;
 if(texts>0){
  float faces[DM1_MODERN_TEXTS][4]={{0}};
  for(int i=0;i<texts;i++){
   faces[i][0]=scene->text[i].x;faces[i][1]=scene->text[i].z;faces[i][2]=scene->text[i].face;faces[i][3]=scene->text[i].code;
  }
  g->Uniform4fv(g->GetUniformLocation(s->program,"stoneTexts"),DM1_MODERN_TEXTS,&faces[0][0]);
 }
 uniform_integer(g,s->program,"stoneTextCount",texts);
 fitting_shadow_uniforms(s,scene,camera);
 uniform_integer(g,s->program,"stoneRail",scene->stairRail);
 uniform_integer(g,s->program,"stoneMapsReady",!stone_maps_active(s,scene)?0:
     scene->sourceSurfaceOwner?1:scene->worldBoundaryWalls?2:0);
 if(stone_side_view(s,scene)){
  for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++)
   if(!scene->solid[z][x]&&scene->sourceClass[z][x]==2)pits[z][x/8]+=(float)(1<<(x%8));
 }else if(scene->sourceSurfaceOwner){
  /* The progressive presenter marks the open pits of the main view as 5. */
  for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++)
   if(!scene->solid[z][x]&&scene->sourceClass[z][x]==5)pits[z][x/8]+=(float)(1<<(x%8));
 }
 for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++)
  if(!scene->solid[z][x]&&scene->ceilingPit[z]>>x&1u)pits[z][x/8]+=(float)(256<<(x%8));
 for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++)
  if(far_door(s,scene,x,z))pits[z][x/8]+=(float)(65536<<(x%8));
 for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++)
  if(far_door(s,scene,x,z)||(!scene->solid[z][x]&&scene->sourceClass[z][x]!=4))floors[z][x/8]+=(float)((scene->floorSet[z][x]&7)<<(3*(x%8)));
 stone_warp_uniform(s,scene,s->program);
 g->Uniform4fv(g->GetUniformLocation(s->program,"stonePits"),DM1_MODERN_GRID_SIZE,&pits[0][0]);
 g->Uniform4fv(g->GetUniformLocation(s->program,"stoneFloors"),DM1_MODERN_GRID_SIZE,&floors[0][0]);
 g->Uniform4fv(g->GetUniformLocation(s->program,"stoneCells"),DM1_MODERN_GRID_SIZE,&cells[0][0]);
 g->Uniform4fv(g->GetUniformLocation(s->program,"stoneLamp"),1,lamp);
 const FireLights fires=fire_lights(scene,camera,stone_side_view(s,scene));
 uniform_integer(g,s->program,"fireCount",fires.count);
 g->Uniform4fv(g->GetUniformLocation(s->program,"fireAt"),FIRES,&fires.at[0][0]);
 g->Uniform4fv(g->GetUniformLocation(s->program,"fireColor"),FIRES,&fires.color[0][0]);
 stone_view(s,camera,1);
}

int dm1_modern_gl_upload_materials(Dm1ModernGl *backend,
                                    const Dm1ModernScene *scene){
 GlState *state;
 GlApi *g;
 GLuint arrays[3];
 enum { SIDE=DM1_MODERN_SURFACE_TILE_SIZE };
 uint8_t *surface;
 int kind,id,x,y,c;
 if(!backend||!backend->state||!scene||!SDL_GL_GetCurrentContext())return 0;
 state=(GlState *)backend->state;g=&state->gl;
 if(SDL_GL_GetCurrentContext()!=state->ownerContext)return 0;
 still_forget(state);
 if(scene->primitiveCount<0||
    scene->primitiveCount>DM1_MODERN_PRIMITIVE_CAPACITY)return 0;
 for(int i=0;i<scene->primitiveCount;i++)
  if((scene->primitives[i].sourceMummyExtrusion||
      scene->primitives[i].sourceCreatureVolume||
      scene->primitives[i].sourceCreatureMesh||
      scene->primitives[i].sourceItemMesh)&&!source_viewport(state)&&
     !dm1_modern_lateral_mesh(scene,&scene->primitives[i],state->width,state->height))return 0;
 /* Keep the upload scratch tile off small application stacks. */
 surface=(uint8_t *)malloc(SIDE*SIDE*4);
 if(!surface)return 0;
 arrays[0]=state->albedoArray;arrays[1]=state->normalArray;
 arrays[2]=state->roughnessArray;
 g->PixelStorei(GL_UNPACK_ALIGNMENT,1);
 for(kind=0;kind<3;kind++){
  g->ActiveTexture(GL_TEXTURE0+kind);
  g->BindTexture(GL_TEXTURE_2D_ARRAY,arrays[kind]);
  for(id=0;id<DM1_MODERN_MATERIAL_CAPACITY;id++){
   const Dm1ModernMaterial *m=&scene->materials[id];
   const Dm1ModernTexture *source=kind==0?&m->albedo:
       (kind==1?&m->normal:&m->roughnessMap);
   int valid=source->rgba8&&source->width>0&&source->height>0&&
       source->strideBytes>=source->width*4;
   const Dm1ModernTexture *metal=&m->metallicMap;
   int mappedMetal=kind==2&&metal->rgba8&&metal->width>0&&metal->height>0&&
       metal->strideBytes>=metal->width*4;
   if(valid&&!mappedMetal&&source->width==SIDE&&source->height==SIDE&&source->strideBytes==SIDE*4){
    g->TexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,id,SIDE,SIDE,1,
                     GL_RGBA,GL_UNSIGNED_BYTE,source->rgba8);
    continue;
   }
   int rough=(int)(m->roughness*255.0f+0.5f);
   if(rough<0)rough=0;
   if(rough>255)rough=255;
   for(y=0;y<SIDE;y++)for(x=0;x<SIDE;x++){
    uint8_t *pixel=surface+(y*SIDE+x)*4;
    if(valid){
     int sx=x*source->width/SIDE,sy=y*source->height/SIDE;
     const uint8_t *sample=source->rgba8+(size_t)sy*source->strideBytes+sx*4;
     for(c=0;c<4;c++)pixel[c]=sample[c];
    }else{
     pixel[0]=kind==0?255:(kind==1?128:(uint8_t)rough);
     pixel[1]=kind==0?255:(kind==1?128:(uint8_t)rough);
     pixel[2]=kind==0?255:(kind==1?255:(uint8_t)rough);
     pixel[3]=255;
    }
    if(mappedMetal){
     int mx=x*metal->width/SIDE,my=y*metal->height/SIDE;
     pixel[1]=metal->rgba8[(size_t)my*metal->strideBytes+mx*4];
    }
   }
   g->TexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,id,SIDE,SIDE,1,
                    GL_RGBA,GL_UNSIGNED_BYTE,surface);
  }
  /* The first extra albedo layer packs scalar atlas contrast into separate
   * channels, independent of the source material and sprite ID ranges. */
  _Static_assert(SIDE==DM1_MODERN_CREATURE_ATLAS_SIZE,"Creature atlas size mismatch");
  if(kind==0){
   for(int i=0;i<SIDE*SIDE;i++){
    surface[4*i]=dm1_modern_mummy_cloth[i];
    surface[4*i+1]=dm1_modern_giggler_detail[i];
    surface[4*i+2]=dm1_modern_pain_rat_detail[i];
    surface[4*i+3]=dm1_modern_wizard_iris[i];
   }
   g->TexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,DM1_MODERN_MATERIAL_CAPACITY,
                    SIDE,SIDE,1,GL_RGBA,GL_UNSIGNED_BYTE,surface);
   /* The first R/G quadrant holds skin contrast. The remaining quadrants
    * hold Caban normals. B/A carry Caban pigment and roughness throughout. */
   _Static_assert(SIDE==256,"Vexirk skin atlas dimensions");
   for(y=0;y<SIDE;y++)for(x=0;x<SIDE;x++){
    int i=(y&127)*128+(x&127);
    uint8_t *pixel=surface+4*(y*SIDE+x);
    uint32_t caban=dm1_caban_tile[i];
    pixel[0]=(x<128&&y<128)?dm1_vexirk_face[i]:(uint8_t)caban;
    pixel[1]=(x<128&&y<128)?dm1_vexirk_palm[i]:(uint8_t)(caban>>8);
    pixel[2]=(uint8_t)(caban>>16);
    pixel[3]=(uint8_t)(caban>>24);
   }
   g->TexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,DM1_MODERN_MATERIAL_CAPACITY+1,
                    SIDE,SIDE,1,GL_RGBA,GL_UNSIGNED_BYTE,surface);
   make_mesh_detail(surface,SIDE);
   g->TexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,DM1_MODERN_MATERIAL_CAPACITY+2,
                    SIDE,SIDE,1,GL_RGBA,GL_UNSIGNED_BYTE,surface);
  }
  /* Filter material detail over its screen footprint to prevent distant
   * stone and normal maps from shimmering as the camera moves. Sprite
   * ownership textures remain discrete and are uploaded separately. */
  g->GenerateMipmap(GL_TEXTURE_2D_ARRAY);
  g->TexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
 }
 free(surface);
 {
  const Dm1ModernEnvironment *environment=&scene->environment;
  int width=128,height=64,level,levels=7,x,c;
  float fallback[3]={scene->environmentColor[0],scene->environmentColor[1],
                     scene->environmentColor[2]};
  float *packed=(float *)malloc((size_t)width*height*3*sizeof(float));
  if(!packed)return 0;
  g->ActiveTexture(GL_TEXTURE3);
  g->BindTexture(GL_TEXTURE_2D,state->environment);
  for(level=0;level<levels;level++){
   int w=width>>level,h=height>>level;
   float rough=(float)level/(levels-1);
   for(y=0;y<h;y++)for(x=0;x<w;x++){
    float color[3];
    prefilter_texel(environment,fallback,(x+0.5f)/w,(y+0.5f)/h,
                   fmaxf(0.04f,rough),color);
    for(c=0;c<3;c++)packed[((size_t)y*w+x)*3+c]=color[c];
   }
   g->TexImage2D(GL_TEXTURE_2D,level,GL_RGB16F,w,h,0,GL_RGB,GL_FLOAT,packed);
  }
  state->environmentLevels=levels;
  g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_BASE_LEVEL,0);
  g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,levels-1);
  g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
  g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
  g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  {
   enum { DIFFUSE_W=16, DIFFUSE_H=8 };
   int iy,ix;
   for(iy=0;iy<DIFFUSE_H;iy++)for(ix=0;ix<DIFFUSE_W;ix++){
    float color[3];
    diffuse_irradiance_texel(environment,fallback,
        (ix+0.5f)/DIFFUSE_W,(iy+0.5f)/DIFFUSE_H,color);
    for(c=0;c<3;c++)state->diffuseSky[iy*DIFFUSE_W+ix][c]=color[c];
   }
  }
  free(packed);
  if(!state->brdfReady){
   enum { LUT=64 };
   float lut[LUT*LUT*2];
   for(y=0;y<LUT;y++)for(x=0;x<LUT;x++)
    integrate_brdf((x+0.5f)/LUT,fmaxf(0.04f,(y+0.5f)/LUT),
                   &lut[((size_t)y*LUT+x)*2]);
   g->ActiveTexture(GL_TEXTURE4);
   g->BindTexture(GL_TEXTURE_2D,state->brdfLut);
   g->TexImage2D(GL_TEXTURE_2D,0,GL_RG16F,LUT,LUT,0,GL_RG,GL_FLOAT,lut);
   g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
   g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
   g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
   g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
   state->brdfReady=1;
  }
 }
 state->materialsReady=1;
 return 1;
}

typedef struct MeshCaster {
 int start,count;
 unsigned faces;
 float reach; /* Moves the caster along the camera rays onto the floor. */
} MeshCaster;

/* Every range below counts indices, three for each triangle. */
/* Triangles that let the scene behind them through. */
typedef struct Veil {
 int start,count;
 float opacity;
} Veil;

/* The triangles of one creature or item, in list order. */
typedef struct MeshRange { int start,count; } MeshRange;

typedef struct VertexList {
 GlVertex *data;
 uint32_t *index;
 int vertexCount;
 int count;
 int capacity; /* Of both arrays. */
 int panelOverlayStart,panelOverlayCount;
 int flaskStart,primitiveStart,bodyStart;
 Dm1ModernFlaskRect flask;
 MeshCaster casters[DM1_MODERN_PRIMITIVE_CAPACITY];
 int casterCount;
 MeshRange meshes[DM1_MODERN_PRIMITIVE_CAPACITY+DM1_MODERN_FITTINGS];
 int meshCount;
 Veil veils[DM1_MODERN_PRIMITIVE_CAPACITY];
 int veilCount;
} VertexList;

static GlVertex vertex(const Dm1ModernScene *scene,unsigned id,
                        float x,float y,float z,float nx,float ny,float nz){
 GlVertex v={0};
 const Dm1ModernMaterial *m=&scene->materials[id];
 v.x=x;v.y=y;v.z=z;v.nx=nx;v.ny=ny;v.nz=nz;
 v.r=m->baseColor[0];v.g=m->baseColor[1];v.b=m->baseColor[2];
 v.roughness=m->roughness;v.metallic=m->metallic;v.material=(float)id;
 v.u=ny!=0.0f?x:(nx!=0.0f?z:x);
 v.v=ny!=0.0f?z:y+0.5f;
 v.tint=1.0f;v.spriteLayer=-1.0f;
 v.previousX=x;v.previousY=y;v.previousZ=z;
 v.modelX=x;v.modelY=y;v.modelZ=z;
 return v;
}

static void emit(VertexList *list,GlVertex v){
 list->index[list->count++]=(uint32_t)list->vertexCount;
 list->data[list->vertexCount++]=v;
}

static int quad(VertexList *list,GlVertex a,GlVertex b,GlVertex c,GlVertex d){
 if(list->count+6>list->capacity)return 0;
 emit(list,a);emit(list,b);emit(list,c);emit(list,a);emit(list,c);emit(list,d);
 return 1;
}

static int door_quad(VertexList *list,const Dm1ModernScene *scene,
                     int cellX,int cellZ,int axis,float sign,unsigned material,
                     float u0,float u1,float y0,float y1,float tint,float advance){
 GlVertex a,b,c,d;
 float nx=axis==0?sign:0.0f,nz=axis==1?sign:0.0f;
 float plane=(axis==0?cellX:cellZ)+0.5f+sign*advance;
 float x0=axis==0?plane:cellX+u0;
 float x1=axis==0?plane:cellX+u1;
 float z0=axis==1?plane:cellZ+u0;
 float z1=axis==1?plane:cellZ+u1;
 a=vertex(scene,material,x0,y0,z0,nx,0.0f,nz);
 b=vertex(scene,material,x1,y0,z1,nx,0.0f,nz);
 c=vertex(scene,material,x1,y1,z1,nx,0.0f,nz);
 d=vertex(scene,material,x0,y1,z0,nx,0.0f,nz);
 if(scene->sourceDoor[cellZ][cellX].panelPreviewMaterialId==material&&material){
  /* The decoded IMG3 bitmap starts at its top-left. OpenGL row zero is
   * texture v=0, so top geometry samples v=0 and bottom samples v=1. */
  a.u=d.u=0.0f;b.u=c.u=1.0f;
  a.v=b.v=1.0f;c.v=d.v=0.0f;
  a.spriteLayer=b.spriteLayer=c.spriteLayer=d.spriteLayer=-1.25f;
 }
 a.tint=b.tint=c.tint=d.tint=tint;
 return quad(list,a,b,c,d);
}

/* Authenticated PC34 C696/F0635 panel slices. The live host binds this only
 * for the verified map0 D1 vertical partial pose under a separate opt-in. */
static int door_preview_slices(VertexList *list,const Dm1ModernScene *scene,
    int x,int z,int axis,float sign,unsigned material){
 const Dm1ModernSourceDoor *source=&scene->sourceDoor[z][x];
 Dm1ModernDoorZoneBlit blits[2],closed[2];
 int count,i;
 int panelW=scene->materials[material].albedo.width;
 int panelH=scene->materials[material].albedo.height;
 if(dm1_modern_door_pc34_zone_blits(source->panelPreviewDepthIndex,
        4,source->vertical,panelW,panelH,closed)!=1)return 0;
 count=dm1_modern_door_pc34_zone_blits(
        source->panelPreviewDepthIndex,source->panelPreviewDoorState,
        source->vertical,panelW,panelH,blits);
 if(count<0)return 0;
 for(i=0;i<count;i++){
  const Dm1ModernDoorZoneBlit *b=&blits[i],*c=&closed[0];
  /* 2x projection of authenticated C696 D1/D2/D3 closed parents at
   * one/two/three cells, 448x272 and FOV 1.1. F0635 slices use the same
   * parent coordinates. Only D1 has a live opt-in gate. */
  static const float panelLeft[3]={0.2375f,0.1500f,0.1387f};
  static const float panelWidth[3]={0.5250f,0.7006f,0.7225f};
  static const float panelTop[3]={0.2845f,0.4822f,0.6246f};
  static const float panelHeight[3]={0.4705f,0.6464f,0.6246f};
  int depth=source->panelPreviewDepthIndex;
  int flipU=(axis==0&&sign>0.0f)||(axis==1&&sign<0.0f);
  if(depth<0||depth>2)return 0;
  const float x0=(float)(b->dstX-c->dstX)/c->width;
  const float x1=(float)(b->dstX+b->width-c->dstX)/c->width;
  const float left=panelLeft[depth]+panelWidth[depth]*(flipU?1.0f-x1:x0);
  const float right=panelLeft[depth]+panelWidth[depth]*(flipU?1.0f-x0:x1);
  const float top=panelTop[depth]-panelHeight[depth]*(b->dstY-c->dstY)/(float)c->height;
  const float bottom=panelTop[depth]-panelHeight[depth]*(b->dstY+b->height-c->dstY)/(float)c->height;
  const float u0=(float)b->srcX/panelW;
  const float u1=(float)(b->srcX+b->width)/panelW;
  /* Match source left-to-right when the geometric u axis reverses in
   * screen space: west-facing X slabs and south-facing Z slabs. */
  const float screenU0=flipU?u1:u0;
  const float screenU1=flipU?u0:u1;
  const float v0=(float)b->srcY/panelH;
  const float v1=(float)(b->srcY+b->height)/panelH;
  GlVertex *v;
  if(b->width<=0||b->height<=0||b->srcX<0||b->srcY<0||
     b->srcX+b->width>panelW||
     b->srcY+b->height>panelH)return 0;
  if(!door_quad(list,scene,x,z,axis,sign,material,left,right,bottom,top,
                1.0f,0.001f))return 0;
  v=&list->data[list->vertexCount-6];
  v[0].u=v[3].u=v[5].u=screenU0;
  v[1].u=v[2].u=v[4].u=screenU1;
  v[0].v=v[1].v=v[3].v=v1;
  v[2].v=v[4].v=v[5].v=v0;
 }
 return 1;
}

/* The leaf of a door in a side band at the height, or width, of its state.
 * DUNGEON.C F0172 passes door states 1 to 3 on as quarters. DUNVIEW.C
 * F0111:4308-4324 lets a vertical door hang from its lintel and draws the
 * two halves of a horizontal door from the jambs. */
static int side_door_leaf(VertexList *list,const Dm1ModernScene *scene,
                          int x,int z,int axis,float sign){
 static const float part[8][6]={ /* u0,u1,y0,y1,tint,advance when closed */
  {0.12f,0.88f,-0.5f,0.467f,0.12f,0.0f},
  {0.488f,0.512f,-0.5f,0.467f,0.035f,0.006f},
  {0.12f,0.132f,-0.5f,0.467f,0.07f,0.006f},
  {0.868f,0.88f,-0.5f,0.467f,0.07f,0.006f},
  {0.13f,0.87f,0.206f,0.234f,0.20f,0.008f},
  {0.13f,0.87f,-0.214f,-0.186f,0.20f,0.008f},
  {0.412f,0.448f,-0.026f,0.026f,0.72f,0.010f},
  {0.552f,0.588f,-0.026f,0.026f,0.72f,0.010f}};
 const Dm1ModernSourceDoor *door=&scene->sourceDoor[z][x];
 const int state=door->rawSquare&7;
 const float gone=1.0f-0.25f*state;
 if(state<1 || state>4 || door->seeThrough)return 1;
 for(int i=0;i<8;i++)for(int half=0;half<(door->vertical||state==4?1:2);half++){
  float u0=part[i][0],u1=part[i][1],y0=part[i][2],y1=part[i][3];
  if(door->vertical){
   y0+=0.967f*gone;y1=fminf(y1+0.967f*gone,0.467f);
  }else if(state<4){
   const float slide=(half?0.38f:-0.38f)*gone;
   if(half)u0=fmaxf(u0,0.5f);
   else u1=fminf(u1,0.5f);
   if(u0>=u1)continue;
   u0=fmaxf(u0+slide,0.12f);u1=fminf(u1+slide,0.88f);
  }
  if(u0>=u1 || y0>=y1)continue;
  if(!door_quad(list,scene,x,z,axis,sign,2,u0,u1,y0,y1,part[i][4],part[i][5]))return 0;
 }
 return 1;
}

static int door_geometry(VertexList *list,const Dm1ModernScene *scene,
                         const Dm1ModernCamera *camera,int x,int z){
 float dx=camera->x-(x+0.5f),dz=camera->z-(z+0.5f);
 int axis=fabsf(dx)>=fabsf(dz)?0:1;
 /* A door far out to the side still faces the view (F0172). */
 if(scene->lateralWorld)
  axis=fabsf(cosf(camera->yawRadians))>=fabsf(sinf(camera->yawRadians))?0:1;
 float sign=(axis==0?dx:dz)>=0.0f?1.0f:-1.0f;
 float entryDistance=fmaxf(0.5f,fabsf(axis==0?dx:dz)-0.5f);
 float side=axis==0?camera->z-z:camera->x-x;
 float leftWing=fmaxf(0.0f,fminf(1.0f,side))*0.5f/entryDistance;
 float rightWing=fmaxf(0.0f,fminf(1.0f,1.0f-side))*0.5f/entryDistance;
 unsigned panelMaterial=scene->sourceDoor[z][x].panelPreviewMaterialId;
#define DQ(id,u0,u1,y0,y1,tint,advance) \
 if(!door_quad(list,scene,x,z,axis,sign,id,u0,u1,y0,y1,tint,advance))return 0
 /* The opening of a D1 door frame is 96 pixels wide and reaches the floor
  * (DUNVIEW.C G0186). dm1_modern_side_doors_draw fills the same opening. */
 if(scene->lateralWorld && scene->sourceDoor[z][x].present){
  DQ(0,-leftWing,0.12f,-0.5f,0.5f,1.0f,0.0f);
  DQ(0,0.88f,1.0f+rightWing,-0.5f,0.5f,1.0f,0.0f);
  DQ(0,0.12f,0.88f,0.467f,0.5f,1.0f,0.0f);
  return side_door_leaf(list,scene,x,z,axis,sign);
 }
 /* Keep the stone frame on the slab plane. Moving it toward the camera
  * widens its projected edge across an adjacent near side wall. */
 DQ(0,0.0f,0.13f,-0.5f,0.5f,1.0f,0.0f);
 DQ(0,0.87f,1.0f,-0.5f,0.5f,1.0f,0.0f);
 /* The CPU marcher advances an oblique door hit to the cell center. Its
  * stone jamb therefore extends beyond the source cell in screen space. */
 DQ(0,-leftWing,0.0f,-0.5f,0.5f,1.0f,0.0f);
 DQ(0,1.0f,1.0f+rightWing,-0.5f,0.5f,1.0f,0.0f);
 DQ(0,0.13f,0.87f,0.34f,0.5f,1.0f,0.0f);
 DQ(0,0.13f,0.87f,-0.5f,-0.43f,1.0f,0.0f);
 if(scene->sourceDoor[z][x].present && !panelMaterial &&
    dm1_modern_source_beyond_d3(scene,camera->x,camera->z,x,z)){
  DQ(0,0.13f,0.87f,-0.43f,0.34f,1.0f,0.0f);
  return 1;
 }
 if(panelMaterial){
  int start=list->count;
  if(!door_preview_slices(list,scene,x,z,axis,sign,panelMaterial))return 0;
  /* F0118/F0111 blits D3C panel pixels after its indexed door frame.
   * Re-submit only the authenticated fixture slice after the geometric
   * ceiling, writing its depth and material. Live host never binds D3. */
  if(scene->sourceDoor[z][x].panelPreviewDepthIndex==2){
   list->panelOverlayStart=start;
   list->panelOverlayCount=list->count-start;
  }
  return 1;
 }
 DQ(2,0.13f,0.87f,-0.43f,0.34f,0.12f,0.0f);
 DQ(2,0.488f,0.512f,-0.43f,0.34f,0.035f,0.006f);
 DQ(2,0.13f,0.142f,-0.43f,0.34f,0.07f,0.006f);
 DQ(2,0.858f,0.87f,-0.43f,0.34f,0.07f,0.006f);
 DQ(2,0.13f,0.87f,0.206f,0.234f,0.20f,0.008f);
 DQ(2,0.13f,0.87f,-0.214f,-0.186f,0.20f,0.008f);
 DQ(2,0.412f,0.448f,-0.026f,0.026f,0.72f,0.010f);
 DQ(2,0.552f,0.588f,-0.026f,0.026f,0.72f,0.010f);
#undef DQ
 return 1;
}

static int append_swamp_slime(const Dm1ModernScene *scene,
                              const Dm1ModernCamera *camera,
                              const Dm1ModernPrimitive *p,VertexList *list){
 const size_t count=sizeof(swampSlimeIndices)/sizeof(swampSlimeIndices[0]);
 float forwardX=cosf(camera->yawRadians),forwardZ=sinf(camera->yawRadians);
 float rightX=-forwardZ,rightZ=forwardX;
 float previousForwardX=cosf(camera->previousYawRadians);
 float previousForwardZ=sinf(camera->previousYawRadians);
 float previousRightX=-previousForwardZ,previousRightZ=previousForwardX;
 size_t i;
 if(list->count+(int)count>list->capacity)return 0;
 for(i=0;i<count;i++){
  const Dm1StudyVertex *source=&swampSlimeVertices[swampSlimeIndices[i]];
  float localX=source->x/32767.0f*p->width*0.5f;
  float localY=source->y/32767.0f*p->height*0.5f;
  float localZ=source->z/32767.0f*p->width*0.5f;
  float normalX=source->nx/32767.0f,normalZ=source->nz/32767.0f;
  GlVertex v=vertex(scene,p->materialId,
      p->x+rightX*localX+forwardX*localZ,p->y+localY,
      p->z+rightZ*localX+forwardZ*localZ,
      rightX*normalX+forwardX*normalZ,source->ny/32767.0f,
      rightZ*normalX+forwardZ*normalZ);
  v.r=source->r/255.0f;v.g=source->g/255.0f;v.b=source->b/255.0f;
  v.roughness=source->roughness/255.0f;v.metallic=0.0f;
  v.spriteLayer=-2.0f;
  v.modelX=source->x/32767.0f;
  v.modelY=source->y/32767.0f;
  v.modelZ=source->z/32767.0f;
  v.previousX=p->previousX+previousRightX*localX+previousForwardX*localZ;
  v.previousY=p->previousY+localY;
  v.previousZ=p->previousZ+previousRightZ*localX+previousForwardZ*localZ;
  emit(list,v);
 }
 return 1;
}

/* F0115 G613 supplies the exact source front mask. CSB's reviewed silhouette
 * extrusion adds shallow sides behind that plane; screen-space alpha keeps
 * the authenticated front ownership even where side quads overlap gaps. */
static int append_source_mummy_mesh(const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera, const Dm1ModernPrimitive *p,
    float layer, VertexList *list,GlState *state){
 CSB_V22_MummyMesh legacyMesh;
 const CSB_V22_MummyMesh *mesh=&legacyMesh;
 static const float faceX[4]={0.0f,1.0f,0.0f,-1.0f};
 static const float faceZ[4]={-1.0f,0.0f,1.0f,0.0f};
 float forwardX,forwardZ,rightX,rightZ;
 float oldForwardX,oldForwardZ,oldRightX,oldRightZ;
 float sourceWidth,widthScale,heightScale,uScale,vScale;
 if(!p->sprite.rgba8||p->sprite.width<1||p->sprite.height<1||
    p->sprite.width>224||p->sprite.height>136||
    p->sourceMummyFacing>3u||p->sourceMaskX<0||p->sourceMaskY<33||
    p->sourceMaskX+p->sprite.width>224||
    p->sourceMaskY+p->sprite.height>169||
    p->materialId!=6u||
    p->sprite.strideBytes!=p->sprite.width*4||layer<0.0f||
    layer>=DM1_MODERN_PRIMITIVE_CAPACITY)return 0;
 if(p->sourceCreatureVolume){
  int slot=(int)layer;
  uint64_t hash=UINT64_C(1469598103934665603);
  hash=(hash^(unsigned)p->sprite.width)*UINT64_C(1099511628211);
  hash=(hash^(unsigned)p->sprite.height)*UINT64_C(1099511628211);
  for(size_t k=3;k<(size_t)p->sprite.width*p->sprite.height*4u;k+=4)
   hash=(hash^p->sprite.rgba8[k])*UINT64_C(1099511628211);
  if(!state->creatureVolumes[slot]){
   state->creatureVolumes[slot]=malloc(sizeof(*mesh));
   if(!state->creatureVolumes[slot])return 0;
  }
  if(state->creatureVolumeHashes[slot]!=hash){
   if(!csb_v22_creature_volume_mesh_build(p->sprite.rgba8,
       (size_t)p->sprite.width*p->sprite.height*4u,p->sprite.width,
       p->sprite.height,state->creatureVolumes[slot]))return 0;
   state->creatureVolumeHashes[slot]=hash;
  }
  mesh=state->creatureVolumes[slot];
 }else if(!csb_v22_mummy_mesh_build(p->sprite.rgba8,
       (size_t)p->sprite.width*p->sprite.height*4u,p->sprite.width,
       p->sprite.height,&legacyMesh))return 0;
 sourceWidth=0.9f*p->sprite.width/p->sprite.height;
 widthScale=p->width/sourceWidth;heightScale=p->height/0.9f;
 uScale=p->sprite.width/256.0f;vScale=p->sprite.height/256.0f;
 forwardX=-faceX[p->sourceMummyFacing];
 forwardZ=-faceZ[p->sourceMummyFacing];
 rightX=-forwardZ;rightZ=forwardX;
 oldForwardX=forwardX;oldForwardZ=forwardZ;
 oldRightX=rightX;oldRightZ=rightZ;
 for(int i=0;i<mesh->quad_count;i++){
  const CSB_V22_MummyMeshQuad *source=&mesh->quads[i];
  GlVertex v[4];
  for(int j=0;j<4;j++){
   const CSB_V22_MummyMeshVertex *point=&source->vertices[j];
   float side=point->x*widthScale;
   float depth=(0.06f-point->z)*widthScale;
   float height=(point->y-0.45f)*heightScale;
   float nx=rightX*source->normal[0]-forwardX*source->normal[2];
   float nz=rightZ*source->normal[0]-forwardZ*source->normal[2];
   v[j]=vertex(scene,p->materialId,
       p->x+rightX*side+forwardX*depth,p->y+height,
       p->z+rightZ*side+forwardZ*depth,
       nx,source->normal[1],nz);
   v[j].u=point->u*uScale;v[j].v=point->v*vScale;
   v[j].spriteLayer=layer;
   v[j].tint=-1.0f;
   v[j].modelX=(float)p->sourceMaskX;
   v[j].modelY=(float)(p->sourceMaskY-33);
   v[j].modelZ=(float)(p->sprite.width+256*p->sprite.height);
   v[j].previousX=p->previousX+oldRightX*side+oldForwardX*depth;
   v[j].previousY=p->previousY+height;
   v[j].previousZ=p->previousZ+oldRightZ*side+oldForwardZ*depth;
  }
  if(!quad(list,v[0],v[1],v[2],v[3]))return 0;
 }
 /* The anatomical surface sits in front of the authenticated silhouette.
  * Its fragments still use the same screen-space G613 alpha test, so the
  * source cutout remains the final ownership boundary. */
 {
  const char *anatomy=getenv("FIRESTAFF_DM1_MODERN_T447_ANATOMY_MESH");
  if(p->sourceMummyExtrusion&&anatomy&&strcmp(anatomy,"1")==0){
   const DM1ModernMummyMesh *body=state->mummyAnatomy;
   if(!body){
    DM1ModernMummyMesh *created=malloc(sizeof(*created));
    if(!created)return 0;
    if(!dm1_modern_mummy_mesh_build(created)){free(created);return 0;}
    state->mummyAnatomy=created;
    body=created;
   }
   if(body->indexCount>list->capacity-list->count)return 0;
   for(unsigned k=0;k<body->indexCount;k++){
    const DM1ModernMummyVertex *point=&body->vertices[body->indices[k]];
    float side=point->x*widthScale;
    float depth=(0.08f-point->z)*widthScale;
    float height=(point->y-0.9f)*heightScale;
    float nx=rightX*point->nx-forwardX*point->nz;
    float nz=rightZ*point->nx-forwardZ*point->nz;
    GlVertex v=vertex(scene,p->materialId,
        p->x+rightX*side+forwardX*depth,p->y+height,
        p->z+rightZ*side+forwardZ*depth,nx,point->ny,nz);
    float shade=point->material==DM1_MODERN_MUMMY_SHADOW?0.35f:
        point->material==DM1_MODERN_MUMMY_BODY?0.78f:1.0f;
    v.r*=shade;v.g*=shade;v.b*=shade;
    v.roughness=point->roughness;v.metallic=0.0f;
    v.u=point->u;v.v=point->v;
    v.spriteLayer=layer;v.tint=-1.0f;
    v.previousX=p->previousX+oldRightX*side+oldForwardX*depth;
    v.previousY=p->previousY+height;
    v.previousZ=p->previousZ+oldRightZ*side+oldForwardZ*depth;
    emit(list,v);
   }
  }
 }
 return 1;
}

/* The detailed body of a creature, or NULL to draw the shared mesh. */
static const DM1ModernCreatureSculpt *creature_sculpt(GlState *state,const Dm1ModernPrimitive *p){
 int type=p->sourceCreatureType;
 if(p->kind!=DM1_MODERN_CREATURE||!p->sourceCreatureMesh||p->sourceItemMesh||type<0||
    type>=DM1_MODERN_CREATURE_TYPES)return NULL;
 if(!state->sculptTried[type]){
  state->sculptTried[type]=1;
  dm1_modern_creature_sculpt_load(type,&state->sculpts[type]);
 }
 return state->sculpts[type].vertices?&state->sculpts[type]:NULL;
}

static void place_sculpt(float x,float y,float z,float height,float scale,unsigned facing,
                         const float in[6],float position[3],float normal[3]){
 static const float ahead[4][2]={{0,-1},{1,0},{0,1},{-1,0}};
 const float fx=ahead[facing&3u][0],fz=ahead[facing&3u][1];
 position[0]=x+scale*(fz*in[0]+fx*in[2]);
 position[1]=y-0.5f*height+scale*in[1];
 position[2]=z+scale*(fz*in[2]-fx*in[0]);
 normal[0]=fz*in[3]+fx*in[5];normal[1]=in[4];normal[2]=fz*in[5]-fx*in[3];
}


/* Width of a square at this depth in the stone camera, in units of this one. */
static float stone_square(const Dm1ModernCamera *camera,float depth){
 return 290.0f*depth/(112.0f/tanf(camera->fieldOfViewRadians*0.5f)*(depth+0.9125f));
}

/* A long body seen from the side can be longer than its square. Slide it off
 * the side walls of the stone camera, and shorten it when it still does not
 * fit. Two of them then lie beside each other, one nearer than the other.
 * The model's z becomes fit[0]*z+fit[1]. */
static void keep_off_walls(const Dm1ModernCamera *camera,const DM1ModernCreatureSculpt *body,
                           Dm1ModernPrimitive *p,float square,float fit[2]){
 static const float ahead[4][2]={{0,-1},{1,0},{0,1},{-1,0}};
 const float *way=ahead[p->sourceCreatureFacing&3u],scale=p->width*body->span;
 const float ch=cosf(camera->yawRadians),sh=sinf(camera->yawRadians);
 const float side=(p->z-camera->z)*ch-(p->x-camera->x)*sh,sign=way[1]*ch-way[0]*sh;
 float back=scale*body->back,front=scale*body->front,length=front-back,low,high,room;
 float depth=(p->x-camera->x)*ch+(p->z-camera->z)*sh;
 if(fabsf(sign)<0.7f||!(depth>0.05f)||!(length>0.0f))return;
 room=stone_square(camera,depth);
 if(length>0.7f*room){
  const float lane=0.7f*(square-side/room);
  p->x+=lane*ch;p->z+=lane*sh;p->previousX+=lane*ch;p->previousZ+=lane*sh;
  depth+=lane;room=stone_square(camera,depth);
 }
 low=(square-0.45f)*room-side;
 high=(square+0.45f)*room-side;
 if(sign<0.0f){float swap=low;low=-high;high=-swap;}
 if(length>high-low)fit[0]=fmaxf(0.6f,(high-low)/length);
 back*=fit[0];front*=fit[0];
 fit[1]=(back<low?low-back:front>high?high-front:0.0f)/scale;
}

/* The same for a body that faces along the view, such as a worm with its tail
 * to the side. Returns how far the model's x moves, so that no part of this
 * pose stands outside the side walls of its square. */
static float keep_sides_off_walls(const Dm1ModernCamera *camera,const DM1ModernCreatureSculpt *body,
    const Dm1ModernPrimitive *p,float square,const float (*pose)[6],const float fit[2]){
 static const float ahead[4][2]={{0,-1},{1,0},{0,1},{-1,0}};
 const float *way=ahead[p->sourceCreatureFacing&3u],scale=p->width*body->span;
 const float ch=cosf(camera->yawRadians),sh=sinf(camera->yawRadians);
 const float along=way[0]*ch+way[1]*sh,side=(p->z-camera->z)*ch-(p->x-camera->x)*sh;
 const float depth=(p->x-camera->x)*ch+(p->z-camera->z)*sh;
 float left=-1e6f,right=-1e6f;
 if(fabsf(along)<0.7f||!(depth>0.05f)||!(scale>0.0f))return 0.0f;
 for(unsigned i=0;i<body->vertexCount;i++){
  const float across=side-scale*along*pose[i][0];
  const float room=stone_square(camera,fmaxf(0.3f,depth+scale*along*(fit[0]*pose[i][2]+fit[1])));
  left=fmaxf(left,(square-0.48f)*room-across);
  right=fmaxf(right,across-(square+0.48f)*room);
 }
 if(left<=0.0f&&right<=0.0f)return 0.0f;
 const float move=left+right>0.0f?0.5f*(left-right):left>0.0f?left:-right;
 return -move/(scale*along);
}

/* The sculpt keeps one size in every pose and stands on the sprite's floor. */
static int append_sculpt(const GlState *state,const Dm1ModernScene *scene,
                         const Dm1ModernCamera *camera,const Dm1ModernPrimitive *p,float layer,
                         VertexList *list,const DM1ModernCreatureSculpt *body,int skin){
 Dm1ModernPrimitive placed=*p;
 take_body(body->frame,&placed);
 float fit[2]={1.0f,0.0f},aside=0.0f,lane=0.0f;
 const int walls=stone_maps_active(state,scene)&&!stone_side_view(state,scene)&&!p->stonePlaced;
 if(walls){
  /* In squares of the stone camera. The nearest square beside the party
   * stands less than half a unit off the axis of this one. */
  const float ch=cosf(camera->yawRadians),sh=sinf(camera->yawRadians);
  const float depth=(p->x-camera->x)*ch+(p->z-camera->z)*sh;
  lane=((p->z-camera->z)*ch-(p->x-camera->x)*sh)/
                   fmaxf(0.1f,stone_square(camera,depth));
  /* PC34 draws the squares D1L and D1R 0.64 wide of the axis. Keep a body
   * there where the player sees it. */
  if(fabsf(lane-roundf(lane))<=0.3f)lane=roundf(lane);
  stand_on_stone(camera,body->frame,&placed);
  keep_off_walls(camera,body,&placed,lane,fit);
 }
 p=&placed;
 int ok=0,moved=p->hasPreviousCreaturePose&&p->previousCreatureFacing<=3u&&
     p->previousCreatureWidth>0.0f&&p->previousCreatureHeight>0.0f;
 if(body->indexCount>(unsigned)(list->capacity-list->count)||
    body->vertexCount>(unsigned)(list->capacity-list->vertexCount))return 0;
 float (*now)[6]=malloc(2u*(size_t)body->vertexCount*sizeof(*now));
 GlVertex *vertices=list->data+list->vertexCount;
 float (*before)[6]=now?now+body->vertexCount:NULL;
 if(!now||
    !dm1_modern_creature_sculpt_pose(body,p->creaturePhase,p->creatureAttack,now))goto done;
 if(moved)moved=dm1_modern_creature_sculpt_pose(body,p->previousCreaturePhase,
                                                p->previousCreatureAttack,before);
 if(walls)aside=keep_sides_off_walls(camera,body,p,lane,(const float (*)[6])now,fit);
 for(unsigned i=0;i<body->vertexCount;i++){
  float position[3],normal[3],ignored[3];
  now[i][0]+=aside;
  if(moved)before[i][0]+=aside;
  now[i][2]=fit[0]*now[i][2]+fit[1];
  if(moved)before[i][2]=fit[0]*before[i][2]+fit[1];
  place_sculpt(p->x,p->y,p->z,p->height,p->width*body->span,p->sourceCreatureFacing,
               now[i],position,normal);
  GlVertex v=vertex(scene,p->materialId,position[0],position[1],position[2],
                    normal[0],normal[1],normal[2]);
  v.r=v.g=v.b=0.0f;v.emissiveR=v.emissiveG=v.emissiveB=0.0f;
  v.roughness=dm1_modern_creature_sculpt_fade(body,body->vertices[i].position[1]);v.metallic=0.0f;
  v.u=body->vertices[i].uv[0];v.v=body->vertices[i].uv[1];
  v.spriteLayer=layer;v.tint=(float)(SKIN_TINT-skin);
  v.modelX=0.0f;v.modelY=0.0f;v.modelZ=(float)(224+256*136);
  if(moved)place_sculpt(p->previousX,p->previousY,p->previousZ,p->previousCreatureHeight,
                        p->previousCreatureWidth*body->span,p->previousCreatureFacing,
                        before[i],position,ignored);
  else{
   position[0]+=p->previousX-p->x;position[1]+=p->previousY-p->y;position[2]+=p->previousZ-p->z;
  }
  v.previousX=position[0];v.previousY=position[1];v.previousZ=position[2];
  vertices[i]=v;
 }
 if(body->solid<body->indexCount)
  list->veils[list->veilCount++]=(Veil){list->count+(int)body->solid,
                                         (int)(body->indexCount-body->solid),body->opacity};
 for(unsigned i=0;i<body->indexCount;i++)
  list->index[list->count++]=(uint32_t)list->vertexCount+body->indices[i];
 list->vertexCount+=(int)body->vertexCount;
 ok=1;
done:
 free(now);
 return ok;
}

/* Authored geometry owns the silhouette. The independent full-screen
 * visibility mask only excludes later source writers. */
static int append_creature_mesh(const Dm1ModernScene *scene,const Dm1ModernCamera *camera,
    const Dm1ModernPrimitive *p, float layer, VertexList *list,GlState *state)
{
 const DM1ModernCreatureMesh *mesh,*prior=NULL;
 Dm1ModernPrimitive previous;
 float previousScale=0.0f;
 int articulated=0;
 GlVertex *vertices=NULL;
 DM1ModernCreatureMaterial materials[DM1_MODERN_CREATURE_MATERIALS];
 float scale;
 int ok=0;
 if(!dm1_modern_lateral_mesh(scene,p,state->width,state->height) &&
    (!p->sprite.rgba8||
    (p->sourceVisibility.rgba8&&
     (p->sourceVisibility.width!=224||p->sourceVisibility.height!=136||
      p->sourceVisibility.strideBytes<224*4))||p->sourceCreatureFacing>3u||
    p->sourceMaskX<0||p->sourceMaskY<33||
    p->sourceMaskX+p->sprite.width>224||
    p->sourceMaskY+p->sprite.height>169||
    p->sprite.width>224||p->sprite.height>136))return 0;
 int stack=dm1_modern_flask_rect(scene,p,state->width/224,&list->flask);
 if(stack)list->flaskStart=list->count;
 const DM1ModernCreatureSculpt *body=creature_sculpt(state,p);
 if(body){
  int maps=creature_skin(state,p->sourceCreatureType);
  if(maps>=0)return append_sculpt(state,scene,camera,p,layer,list,body,maps);
 }
 Dm1ModernPrimitive itemPose;
 const DM1ModernCreatureImport *asset;
 if(p->sourceItemMesh){
  if(p->kind!=DM1_MODERN_ITEM||p->sourceCreatureMesh||p->sourceItemFacing>3u)return 0;
  asset=dm1_modern_item_drawn_pose(p);
  if(!asset)return 0;
  itemPose=*p;itemPose.sourceCreatureFacing=p->sourceItemFacing;
  itemPose.hasPreviousCreaturePose=0;p=&itemPose;
  mesh=asset->rest;
 }else{
  asset=dm1_modern_creature_import(p->sourceCreatureType);
  mesh=dm1_creature_draw_mesh(p,p->creaturePhase,p->creatureAttack);
 }
 if(!mesh||mesh->indexCount>(unsigned)(list->capacity-list->count))return 0;
 /* Reused item primitives can carry an unrelated creature ID. */
 scale=p->sourceItemMesh?dm1_creature_horizontal_scale(mesh,p->width):
       dm1_creature_pose_horizontal_scale(mesh,p->width,p->height,p->sourceCreatureType);
 if(scale<=0.0f)goto done;
 articulated=dm1_creature_previous_pose(p,mesh,&previous,&prior,&previousScale);
 if(p->sourceItemMesh){
  memset(materials,0,sizeof(materials));
  memcpy(materials,asset->materials,asset->materialCount*sizeof(materials[0]));
 }else for(unsigned i=0;i<DM1_MODERN_CREATURE_MATERIALS;i++)
  if(!dm1_creature_pose_material(p,(int)i,&materials[i]))goto done;
 const DM1ModernCreatureFinish *finish=asset?NULL:
    dm1_modern_creature_finish(p->sourceCreatureType,mesh->vertexCount);
 /* An empty flask (F0115 graphic of potion 20) shows what is behind it. Its
  * glass comes after its stopper and is blended over the finished scene. */
 const int clear=p->sourceItemMesh&&p->sourceItemType==THING_TYPE_POTION&&
     p->sourceItemSubtype==20&&stone_maps_active(state,scene)&&
     list->veilCount<DM1_MODERN_PRIMITIVE_CAPACITY;
 vertices=malloc((size_t)mesh->vertexCount*sizeof(*vertices));
 if(!vertices)goto done;
 /* Transform each indexed vertex once before expanding the triangle stream. */
 for(unsigned i=0;i<mesh->vertexCount;i++){
  const DM1ModernCreatureVertex *point=&mesh->vertices[i];
  DM1ModernCreatureMaterial material;
  float position[3],normal[3];
  GlVertex v;
  if(point->material>=DM1_MODERN_CREATURE_MATERIALS)goto done;
  material=dm1_creature_vertex_material(p,materials,point,finish,i);
  dm1_creature_transform(p,point,scale,position,normal);
  v=vertex(scene,p->materialId,position[0],position[1],position[2],
           normal[0],normal[1],normal[2]);
  v.r=material.baseColor[0];v.g=material.baseColor[1];v.b=material.baseColor[2];
  v.emissiveR=material.emissive[0];v.emissiveG=material.emissive[1];
  v.emissiveB=material.emissive[2];
  v.roughness=material.roughness;v.metallic=material.metallic;
  v.u=point->u;v.v=point->v;v.spriteLayer=layer;
  /* -2 uses mesh color, -3 through -6 select RGBA atlas contrast,
   * -7 uses stone grain in the built-in wall roughness map, and
   * -8 reads Dragon scales, -9 and -10 select Screamer foliage and bark,
   * -11 reads Couatl scales, -12.75 silk, -13 selects cloth, -13.25 robe wool, -14 Trolin skin,
   * -15 chitin, -16 Demon hide, -17 Magenta Worm hide, -18 Wasp eyes,
   * -19 Skeleton bone, -20 Water Elemental currents and -21 fluted steel. */
  v.tint=p->sourceItemMesh?-2.0f:p->sourceCreatureType==10?-3.0f:
         /* Encode the sweep within the leaf tint range [-9,-8.75]. */
         p->sourceCreatureType==6&&point->material!=3?
          (point->material==0?-10.0f:-9.0f+0.25f*fminf(1.0f,fmaxf(0.0f,p->creatureAttack))):
         p->sourceCreatureType==12&&point->material==0?-19.0f:
         (p->sourceCreatureType==14||p->sourceCreatureType==25||p->sourceCreatureType==26)&&point->material==0?-13.25f:
         p->sourceCreatureType==15&&i<DM1_MODERN_WORM_HIDE_VERTICES?-17.0f:
         dm1_modern_wasp_eye(p->sourceCreatureType,i)?-18.0f:
         p->sourceCreatureType==16&&point->material==0?-14.0f:
         (p->sourceCreatureType==21&&point->material==0)||
         (p->kind==DM1_MODERN_CREATURE&&
          (dm1_modern_scorpion_shell(p->sourceCreatureType,i)||
           dm1_modern_ruster_chitin(p->sourceCreatureType,i)))?-15.0f:
         dm1_modern_fluted_plate(p->sourceCreatureType,i)?-21.0f:
         p->sourceCreatureType==20&&point->material<3?-20.0f:
         p->sourceCreatureType==22&&point->material==0?-16.0f:
         p->sourceCreatureType==24&&point->material==0?-8.0f:
         p->sourceCreatureType==13&&point->material==0?-11.0f:
         dm1_creature_stone_surface(p,point->material)?(p->sourceCreatureType==9?-7.25f:-7.0f):
         p->sourceCreatureType==2?-4.0f:
         p->sourceCreatureType==3&&point->material==0?-6.0f:
         p->sourceCreatureType==4&&point->material==0?-5.0f:-2.0f;
  if(p->sourceItemMesh&&p->sourceItemType==THING_TYPE_ARMOUR&&
     dm1_modern_woven_surface(p->sourceItemSubtype,point->material))
    v.tint=p->sourceItemSubtype==10 && p->materialId==13 ? -12.75f : -13.0f;
  if(p->sourceItemMesh&&p->sourceItemType==THING_TYPE_ARMOUR&&
     dm1_modern_mail_surface(p->sourceItemSubtype,point->material))v.tint=-12.0f;
  if(!p->sourceItemMesh&&dm1_modern_vexirk_skin(p->sourceCreatureType,
      mesh->vertexCount,i,point->material))v.tint=point->material==1?-22.5f:-22.0f;
  /* -2.25 keeps plain mesh shading and marks authorized clear glass. */
  if(!clear && p->sourceItemMesh && p->materialId==13 && p->sourceVisibility.rgba8 &&
     (scene->primitiveCount==1 || stack) && scene->sourceSurfaceLuminance &&
     dm1_modern_item_glass(p->sourceItemType,p->sourceItemSubtype,point->material))
   v.tint=-2.25f;
  /* -2.4375 is the glass of a flask in a stone room. Material 1 is its stopper. */
  else if(p->sourceItemMesh&&p->sourceItemType==THING_TYPE_POTION&&point->material!=1&&
          stone_maps_active(state,scene))v.tint=-2.4375f;
  /* Meshes sample the full-screen writer mask, independently of the
   * original sprite rectangle and alpha. */
  v.modelX=0.0f;v.modelY=0.0f;v.modelZ=(float)(224+256*136);
  /* Mummy and Pain Rat use a fixed full-screen writer mask. Its
   * spare rectangle code carries the turn on the undeformed mesh. */
  if(v.tint==-5.0f && asset)
   v.modelZ=dm1_rat_tail_turn(&asset->rest->vertices[i]);
  if(v.tint==-3.0f && asset)
   v.modelZ=dm1_mummy_linen_turn(&asset->rest->vertices[i]);
  if(articulated){
   float oldPosition[3],ignored[3];
   dm1_creature_transform(&previous,&prior->vertices[i],previousScale,
                          oldPosition,ignored);
   v.previousX=oldPosition[0];v.previousY=oldPosition[1];v.previousZ=oldPosition[2];
  }else{
   v.previousX=position[0]+p->previousX-p->x;
   v.previousY=position[1]+p->previousY-p->y;
   v.previousZ=position[2]+p->previousZ-p->z;
  }
  vertices[i]=v;
 }
 if(mesh->indexCount%3u)goto done;
 const ItemSkin *fine=p->sourceItemMesh&&stone_maps_active(state,scene)&&
     p->sourceItemType!=THING_TYPE_POTION?
     item_skin(state,dm1_modern_scan_graphic(asset),mesh->indexCount):NULL;
 int glassStart=list->count;
 for(unsigned half=0;half<(clear?2u:1u);half++)
 for(unsigned i=0;i<mesh->indexCount;i+=3){
  if(clear){
   if(mesh->indices[i]>=mesh->vertexCount)goto done;
   if((vertices[mesh->indices[i]].tint==-2.4375f)!=(half==1u))continue;
  }
  if(!half)glassStart=list->count+3;
  GlVertex triangle[3];float lo=1.0f,hi=0.0f;
  for(unsigned k=0;k<3;k++){
   unsigned index=mesh->indices[i+k];
   if(index>=mesh->vertexCount)goto done;
   triangle[k]=vertices[index];
   if(asset){
    unsigned sample=asset->corners[i+k];
    if(sample>=asset->surfaceCount)goto done;
    const DM1ModernCreatureSurface *surface=asset->surfaces+sample;
    float normal[3]={triangle[k].nx,triangle[k].ny,triangle[k].nz};
    /* Only independent corner samples can replace the posed normal. */
    if(asset->corners!=asset->rest->indices)
     dm1_creature_surface_normal(p,mesh,surface,scale,normal);
    triangle[k].nx=normal[0];triangle[k].ny=normal[1];triangle[k].nz=normal[2];
    float color[3];
    dm1_creature_surface_color(p,asset->rest->vertices+index,surface,color);
    if(p->kind==DM1_MODERN_CREATURE && p->sourceCreatureType==2)
     dm1_giggler_arm(asset->rest->vertices+index,camera,triangle[k].x,triangle[k].y,
                     triangle[k].z,normal,color);
    triangle[k].r=color[0];triangle[k].g=color[1];triangle[k].b=color[2];
    triangle[k].u=surface->u;triangle[k].v=surface->v;
    triangle[k].roughness=surface->roughness;triangle[k].metallic=surface->metallic;
    if(fine&&asset->rest->vertices[index].material==0){
     const uint16_t *at=fine->uv+2u*(i+k);
     triangle[k].u=ITEM_SKIN_U+2.0f*fine->slot+0.5f*(fine->part%2)+at[0]/131070.0f;
     triangle[k].v=0.5f*(fine->part/2)+at[1]/131070.0f;
     triangle[k].tint=-2.0f;
    }
   }
   lo=fminf(lo,triangle[k].u);hi=fmaxf(hi,triangle[k].u);
  }
  float face[3];
  if(asset && dm1_rockpile_facet(p,mesh,i,scale,face)){
   for(int k=0;k<3;k++){
    float normal[3]={triangle[k].nx,triangle[k].ny,triangle[k].nz};
    dm1_rockpile_normal(face,normal);
    triangle[k].nx=normal[0];triangle[k].ny=normal[1];triangle[k].nz=normal[2];
   }
  }
  if(triangle[0].tint==-11.0f&&!asset&&hi-lo>0.5f)
   for(unsigned k=0;k<3;k++)if(triangle[k].u<0.5f)triangle[k].u+=1.0f;
  if(((triangle[0].tint<=-4.0f&&triangle[0].tint>=-6.0f)||
      triangle[0].tint==-11.0f)&&
     !dm1_creature_uv_continuous(p->sourceCreatureType,
      triangle[0].u,triangle[0].v,triangle[1].u,triangle[1].v,triangle[2].u,triangle[2].v))
   /* Keep tail rings across UV seams without sampling unrelated fur. */
   for(unsigned k=0;k<3;k++)triangle[k].tint=triangle[k].tint==-5.0f?-5.25f:-2.0f;
  for(unsigned k=0;k<3;k++){
   if(!asset&&triangle[k].tint!=-7.25f&&triangle[k].tint!=-14.0f&&triangle[k].tint!=-15.0f&&
      triangle[k].tint!=-19.0f&&triangle[k].tint!=-20.0f&&
      hi-lo>0.5f&&triangle[k].u<0.5f)triangle[k].u+=1.0f;
   if(triangle[k].tint==-11.0f&&mesh->indices[i]<DM1_MODERN_COUATL_COIL){
    triangle[k].u*=DM1_MODERN_COUATL_UV_GAIN;
    triangle[k].v*=DM1_MODERN_COUATL_UV_GAIN;
   }
   emit(list,triangle[k]);
  }
 }
 if(clear&&list->count>glassStart)
  list->veils[list->veilCount++]=(Veil){glassStart,list->count-glassStart,0.22f};
 ok=1;
done:
 free(vertices);
 return ok;
}

/* PC34 rectangles place a floor object by its drawn edge, which can lie above
 * the world floor. Its shadow then falls apart from it. Scaling the caster
 * about the camera keeps its outline and rests the lowest point on the floor.
 * Creatures keep their place, since some of them fly. */
static float caster_reach(const VertexList *list,int start,
                          const Dm1ModernPrimitive *p,const Dm1ModernCamera *camera){
 float ground[4],low=0;
 if(!p->sourceItemMesh||!dm1_contact_ground_footprint(p,camera,ground))return 1;
 for(int i=start;i<list->vertexCount;i++)low=fminf(low,list->data[i].y);
 return low<-0.125f&&low>-0.5f?-0.5f/low:1;
}

/* A face may only contain a point if its signed major axis reaches at
 * least the nearest absolute coordinate on both other axes. Bound the
 * actual posed triangles so wings, weapons and strike poses remain valid. */
static void add_caster(const GlState *s,const Dm1ModernScene *scene,
                       VertexList *list,int start,int firstVertex,
                       const Dm1ModernPrimitive *primitive,
                       const Dm1ModernCamera *camera){
 float lo[3]={64,64,64},hi[3]={-64,-64,-64};
 float nearAxis=0.05f,distance2=0,reach;
 unsigned faces=0;
 if(!s->meshShadows||s->shadowUnavailable||start>=list->count||
    !(scene->pointLightIntensity>0)||!(scene->pointLightRadius>0))return;
 /* The mesh of a thing in an alcove stands in front of the flat wall, while
  * the shader carves the shelf. Its shadow would fall below the alcove. */
 if(primitive->sourceItemShelf&&stone_maps_active(s,scene))return;
 reach=caster_reach(list,firstVertex,primitive,camera);
 if(primitive->sourceItemMesh&&stone_maps_active(s,scene)&&!stone_side_view(s,scene)){
  /* Things stand 0.4 nearer than the stone and the bodies, see
   * wall_depth_vertex_shader. */
  const float depth=(primitive->x-camera->x)*cosf(camera->yawRadians)+
                    (primitive->z-camera->z)*sinf(camera->yawRadians);
  reach=depth>0.05f?1.0f+0.4f/depth:1.0f;
 }
 for(int i=firstVertex;i<list->vertexCount;i++){
  const GlVertex *v=&list->data[i];
  const float p[3]={camera->x+(v->x-camera->x)*reach,v->y*reach,
                    camera->z+(v->z-camera->z)*reach};
  for(int axis=0;axis<3;axis++){
   float d=p[axis]-scene->pointLightPosition[axis];
   if(d<lo[axis])lo[axis]=d;
   if(d>hi[axis])hi[axis]=d;
  }
 }
 for(int axis=0;axis<3;axis++){
  float nearest=fmaxf(0,fmaxf(lo[axis],-hi[axis]));
  distance2+=nearest*nearest;
  nearAxis=fmaxf(nearAxis,nearest);
 }
 if(distance2>=scene->pointLightRadius*scene->pointLightRadius)return;
 for(int axis=0;axis<3;axis++){
  if(hi[axis]>=nearAxis)faces|=1u<<(2*axis);
  if(-lo[axis]>=nearAxis)faces|=2u<<(2*axis);
 }
 /* Thin surfaces leave no shadow. */
 int solid=list->count-start;
 if(list->veilCount&&list->veils[list->veilCount-1].start>=start)
  solid=list->veils[list->veilCount-1].start-start;
 if(faces&&solid>0)list->casters[list->casterCount++]=(MeshCaster){start,solid,faces,reach};
}

#include "dm1_modern_creature_volume_gl.inc"

/* The stone camera of dm1_modern_stone_shade_gl.inc. */
#define STONE_BACK 1.3125f
#define STONE_FOCAL 290.0f

/* How far ahead of the physical camera the first wall is for a point that it
 * shows side units to the right of the axis at one unit ahead. */
static float wall_ahead(const Dm1ModernScene *scene,const Dm1ModernCamera *camera,float side,float back){
 const float fx=cosf(camera->yawRadians),fz=sinf(camera->yawRadians);
 const float dx=fx-fz*side,dz=fz+fx*side;
 /* The corridor behind the party is open. */
 const float from=back>0.5f?fminf((back-0.5f)*1.001f,0.4995f/fmaxf(fabsf(side),1.0e-4f)):0.0f;
 const float ox=camera->x-back*fx+from*dx,oz=camera->z-back*fz+from*dz;
 int x=(int)floorf(ox),z=(int)floorf(oz);
 const float stepX=fabsf(dx)>1.0e-5f?fabsf(1.0f/dx):1.0e30f,stepZ=fabsf(dz)>1.0e-5f?fabsf(1.0f/dz):1.0e30f;
 float edgeX=(dx>0.0f?x+1.0f-ox:ox-x)*stepX,edgeZ=(dz>0.0f?z+1.0f-oz:oz-z)*stepZ;
 for(int step=0;step<2*DM1_MODERN_GRID_SIZE;step++){
  const float at=fminf(edgeX,edgeZ);
  if(edgeX<edgeZ){x+=dx>0.0f?1:-1;edgeX+=stepX;}
  else{z+=dz>0.0f?1:-1;edgeZ+=stepZ;}
  if(x<0||z<0||x>=DM1_MODERN_GRID_SIZE||z>=DM1_MODERN_GRID_SIZE||
     (scene->solid[z][x]&&scene->sourceClass[z][x]!=4))return from+at;
 }
 return 64.0f;
}

/* A modelled fitting on a wall face. The stone camera decides where each of
 * its points shows. Its depth is that of the wall behind the point, less the
 * share that the point stands out, so that it covers the wall and nothing
 * that stands in front of the wall. */
static int append_fitting(GlState *state,const Dm1ModernScene *scene,
                          const Dm1ModernCamera *camera,int number,VertexList *list){
 static const float normalX[4]={0,1,0,-1},normalZ[4]={-1,0,1,0};
 const Dm1ModernFittingMesh *mesh=dm1_modern_fitting_mesh(scene->fitting[number].kind);
 const float fx=cosf(camera->yawRadians),fz=sinf(camera->yawRadians);
 const float focal=112.0f/tanf(1.10f*0.5f);
 const int face=scene->fitting[number].face&3,flat=stone_side_view(state,scene);
 const float outX=normalX[face],outZ=normalZ[face],alongX=-normalX[(face+1)&3],alongZ=-normalZ[(face+1)&3];
 const float middle=scene->fitting[number].left+0.5f*scene->fitting[number].width-112.0f;
 const float center=scene->fitting[number].top+0.5f*scene->fitting[number].height;
 const float size=scene->fitting[number].height/160.0f;
 const float baseX=scene->fitting[number].x+0.5f+0.5f*outX+alongX*middle/160.0f-camera->x;
 const float baseZ=scene->fitting[number].z+0.5f+0.5f*outZ+alongZ*middle/160.0f-camera->z;
 const float facing=-(outX*fx+outZ*fz);
 const float wallAhead=baseX*fx+baseZ*fz,wallSide=baseZ*fx-baseX*fz;
 if(!mesh)return 0;
 if(mesh->indexCount>(unsigned)(list->capacity-list->count)||
    mesh->indexCount>(unsigned)(list->capacity-list->vertexCount))return 0;
 if(wallAhead+STONE_BACK<0.35f)return 1;
 GlVertex *points=malloc(mesh->vertexCount*sizeof(*points));
 if(!points)return 0;
 const float turn=mesh->upsideDown?-1.0f:1.0f,gain=mesh->gain;
 for(unsigned i=0;i<mesh->vertexCount;i++){
  const Dm1ModernFittingVertex *from=mesh->vertices+i;
  const float unit=size/DM1_MODERN_FITTING_UNIT;
  const float along=from->position[0]*turn*unit,up=from->position[1]*turn*unit,out=from->position[2]*unit;
  const float x=baseX+alongX*along+outX*out,z=baseZ+alongZ*along+outZ*out;
  const float ahead=fmaxf(x*fx+z*fz+STONE_BACK,0.2f),side=z*fx-x*fz;
  /* The top and the foot of a wall converge to rows 40.4 and 37.1. */
  const float row=center-160.0f*up,part=fminf(fmaxf((row-9.0f)/111.0f,0.0f),1.0f);
  const float horizon=40.4f-3.3f*part;
  const float column=STONE_FOCAL*side/ahead;
  const float shown=horizon+(row-horizon)*1.8125f/ahead;
  /* Where the same ray meets the plane of the wall. */
  float wall=facing>0.5f?wallAhead+STONE_BACK:
             fabsf(side)>0.01f?ahead*fabsf(wallSide/side):ahead;
  const float share=fminf(fmaxf(ahead/fmaxf(wall,0.2f),0.4f),1.05f);
  wall*=focal/STONE_FOCAL;
  /* A nearer wall in the picture hides the point. Elsewhere the walls of
   * this camera may stand nearer than in the picture. */
  if(!flat&&wall_ahead(scene,camera,column/STONE_FOCAL,STONE_BACK)>ahead-0.4f)
   wall=fminf(wall,wall_ahead(scene,camera,column/focal,0.0f));
  const float depth=wall*share*0.985f;
  const float nx=from->normal[0]*turn/127.0f,ny=from->normal[1]*turn/127.0f,nz=from->normal[2]/127.0f;
  const float right=column*depth/focal;
  GlVertex v=vertex(scene,6,camera->x+fx*depth-fz*right,(68.0f-shown)*depth/focal,
                    camera->z+fz*depth+fx*right,
                    alongX*nx+outX*nz,ny,alongZ*nx+outZ*nz);
  v.r=gain*from->color[0]*from->color[0]/65025.0f;
  v.g=gain*from->color[1]*from->color[1]/65025.0f;
  v.b=gain*from->color[2]*from->color[2]/65025.0f;
  v.roughness=from->roughness/255.0f;
  v.metallic=from->metallic/255.0f;
  v.emissiveR=v.emissiveG=v.emissiveB=0.0f;
  /* -2.3125 takes the light of the stone at its place in the room. */
  v.tint=-2.3125f;v.u=v.v=0.0f;
  v.modelX=camera->x+x;v.modelY=up+(horizon-center)/160.0f;v.modelZ=camera->z+z;
  points[i]=v;
 }
 const ItemSkin *fine=item_skin(state,mesh->skin,mesh->indexCount);
 const int start=list->count;
 for(unsigned i=0;i<mesh->indexCount;i++){
  GlVertex v=points[mesh->indices[i]];
  if(fine){
   v.u=ITEM_SKIN_U+2.0f*fine->slot+0.5f*(fine->part%2)+fine->uv[2u*i]/131070.0f;
   v.v=0.5f*(fine->part/2)+fine->uv[2u*i+1u]/131070.0f;
  }
  emit(list,v);
 }
 free(points);
 list->meshes[list->meshCount++]=(MeshRange){start,list->count-start};
 return 1;
}

static int build_primitives(const Dm1ModernScene *scene,
                            const Dm1ModernCamera *camera,VertexList *list,
                            GlState *state){
 float forwardX=cosf(camera->yawRadians),forwardZ=sinf(camera->yawRadians);
 float rightX=-forwardZ,rightZ=forwardX;
 float previousRightX=-sinf(camera->previousYawRadians);
 float previousRightZ=cosf(camera->previousYawRadians);
 int i;
 if(scene->primitiveCount<0||scene->primitiveCount>DM1_MODERN_PRIMITIVE_CAPACITY)return 0;
 if(stone_maps_active(state,scene))for(i=0;i<scene->fittingCount&&i<DM1_MODERN_FITTINGS;i++)
  if(!append_fitting(state,scene,camera,i,list))return 0;
 list->bodyStart=list->count;
 for(i=0;i<scene->primitiveCount;i++){
  const Dm1ModernPrimitive *p=&scene->primitives[i];
  int start=list->count,firstVertex=list->vertexCount;
  float halfWidth=p->width*0.5f,halfHeight=p->height*0.5f;
  float nx=-forwardX,nz=-forwardZ;
  GlVertex a,b,c,d;
  float layer=p->sprite.rgba8&&p->sprite.width>0&&p->sprite.height>0&&
              p->sprite.strideBytes>=p->sprite.width*4?(float)i:-1.0f;
  if(p->materialId>=DM1_MODERN_MATERIAL_CAPACITY||p->width<=0.0f||p->height<=0.0f)
   return 0;
  if(p->sourceCreatureMesh||p->sourceItemMesh){
   layer=p->sourceVisibility.rgba8?(float)i:-1.0f;
   if(creature_volume(p)>=0&&stone_maps_active(state,scene))continue;
   if((p->sourceCreatureMesh&&p->kind!=DM1_MODERN_CREATURE)||
      !append_creature_mesh(scene,camera,p,layer,list,state))return 0;
   list->meshes[list->meshCount++]=(MeshRange){start,list->count-start};
   add_caster(state,scene,list,start,firstVertex,p,camera);
   continue;
  }
  if(p->kind==DM1_MODERN_CREATURE&&p->sourceCreatureType==DM1_SOURCE_SWAMP_SLIME){
   if(!append_swamp_slime(scene,camera,p,list))return 0;
   list->meshes[list->meshCount++]=(MeshRange){start,list->count-start};
   add_caster(state,scene,list,start,firstVertex,p,camera);
   continue;
  }
  if(p->sourceMummyExtrusion||p->sourceCreatureVolume){
   if(p->kind!=DM1_MODERN_CREATURE||
      (!p->sourceCreatureVolume&&p->sourceCreatureType!=10u)||
      !append_source_mummy_mesh(scene,camera,p,layer,list,state))return 0;
   list->meshes[list->meshCount++]=(MeshRange){start,list->count-start};
   add_caster(state,scene,list,start,firstVertex,p,camera);
   continue;
  }
#define PV(side,height) vertex(scene,p->materialId,p->x+rightX*(side)*halfWidth, \
 p->y+(height)*halfHeight,p->z+rightZ*(side)*halfWidth,nx,0.0f,nz)
  a=PV(-1,-1);b=PV(1,-1);c=PV(1,1);d=PV(-1,1);
#undef PV
  a.u=0.0f;a.v=1.0f;b.u=1.0f;b.v=1.0f;
  c.u=1.0f;c.v=0.0f;d.u=0.0f;d.v=0.0f;
  if(layer>=0.0f){
   int native=p->sprite.width<=256&&p->sprite.height<=256;
   float u=native?p->sprite.width/256.0f:0.25f;
   float v=native?p->sprite.height/256.0f:0.25f;
   b.u=c.u=u;a.v=b.v=v;
  }
  a.spriteLayer=b.spriteLayer=c.spriteLayer=d.spriteLayer=layer;
  /* A sprite tint above one marks source luminance calibration. The shader
   * decodes it as unit tint after applying the bounded correction. */
  if(p->sourceSpriteLuminance==1u)
   a.tint=b.tint=c.tint=d.tint=2.0f;
  a.previousX=p->previousX-previousRightX*halfWidth;
  b.previousX=c.previousX=p->previousX+previousRightX*halfWidth;
  d.previousX=a.previousX;
  a.previousY=b.previousY=p->previousY-halfHeight;
  c.previousY=d.previousY=p->previousY+halfHeight;
  a.previousZ=p->previousZ-previousRightZ*halfWidth;
  b.previousZ=c.previousZ=p->previousZ+previousRightZ*halfWidth;
  d.previousZ=a.previousZ;
  if(!quad(list,a,b,c,d))return 0;
 }
 return 1;
}

static void upload_sprites(GlState *state,const Dm1ModernScene *scene){
 uint8_t surface[256*256*4];
 int i,x,y,c;
 GlApi *g=&state->gl;
 g->ActiveTexture(GL_TEXTURE6);g->BindTexture(GL_TEXTURE_2D_ARRAY,state->spriteArray);
 g->PixelStorei(GL_UNPACK_ALIGNMENT,1);
 for(i=0;i<scene->primitiveCount;i++){
  const Dm1ModernPrimitive *p=&scene->primitives[i];
  const Dm1ModernTexture *sprite=
      (p->sourceCreatureMesh||p->sourceItemMesh)?&p->sourceVisibility:&p->sprite;
  if(!sprite->rgba8||sprite->width<1||sprite->height<1||
     sprite->strideBytes<sprite->width*4)continue;
  uint64_t hash=UINT64_C(1469598103934665603);
  hash=(hash^(unsigned)sprite->width)*UINT64_C(1099511628211);
  hash=(hash^(unsigned)sprite->height)*UINT64_C(1099511628211);
  for(y=0;y<sprite->height;y++)
   for(x=0;x<sprite->width*4;x++)
    hash=(hash^sprite->rgba8[(size_t)y*sprite->strideBytes+x])*UINT64_C(1099511628211);
  if(hash && state->spriteUploadHashes[i]==hash)continue;
  memset(surface,0,sizeof(surface));
  if(sprite->width<=256&&sprite->height<=256){
   for(y=0;y<sprite->height;y++)
    memcpy(surface+(size_t)y*256u*4u,
           sprite->rgba8+(size_t)y*sprite->strideBytes,
           (size_t)sprite->width*4u);
  }else{
   for(y=0;y<64;y++)for(x=0;x<64;x++){
    const uint8_t *source=sprite->rgba8+
        (size_t)(y*sprite->height/64)*sprite->strideBytes+
        (x*sprite->width/64)*4;
    for(c=0;c<4;c++)surface[(y*256+x)*4+c]=source[c];
   }
  }
  g->TexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,i,256,256,1,
                   GL_RGBA,GL_UNSIGNED_BYTE,surface);
  state->spriteUploadHashes[i]=hash;
 }
}

static int narrow_wall(const Dm1ModernScene *scene,int x,int z){
 return scene->narrowWallX==x+1&&scene->narrowWallZ==z;
}

/* A radial depth map is sufficient for the full-height static wall/door cells. */
static float radial_occluder(const Dm1ModernScene *scene,float px,float pz,
                             float dx,float dz,float radius){
 int x=(int)floorf(px),z=(int)floorf(pz),stepX=dx>=0.0f?1:-1,stepZ=dz>=0.0f?1:-1;
 float nextX=fabsf(dx)>0.00001f?((stepX>0?x+1.0f:(float)x)-px)/dx:1.0e30f;
 float nextZ=fabsf(dz)>0.00001f?((stepZ>0?z+1.0f:(float)z)-pz)/dz:1.0e30f;
 float deltaX=fabsf(dx)>0.00001f?fabsf(1.0f/dx):1.0e30f;
 float deltaZ=fabsf(dz)>0.00001f?fabsf(1.0f/dz):1.0e30f;
 float distance=0.0f;
 int step;
 for(step=0;step<DM1_MODERN_GRID_SIZE*2+2;step++){
  if(x<0||z<0||x>=DM1_MODERN_GRID_SIZE||z>=DM1_MODERN_GRID_SIZE)return radius;
  if(scene->solid[z][x]&&!narrow_wall(scene,x,z))return distance;
  if(nextX<nextZ){distance=nextX;x+=stepX;nextX+=deltaX;}
  else{distance=nextZ;z+=stepZ;nextZ+=deltaZ;}
  if(distance>=radius)return radius;
 }
 return radius;
}

static void upload_point_shadow(GlState *state,const Dm1ModernScene *scene){
 enum { BINS=DM1_MODERN_POINT_SHADOW_BINS };
 float depth[BINS*3]={0},radius=fmaxf(0.1f,scene->pointLightRadius);
 _Static_assert(BINS==512&&DM1_MODERN_GRID_SIZE==32,"Canopy texture layout");
 int i;
 GlApi *g=&state->gl;
 for(i=0;i<BINS;i++){
  float angle=((i+0.5f)/BINS-0.5f)*6.2831853f;
  depth[i]=radial_occluder(scene,scene->pointLightPosition[0],
                           scene->pointLightPosition[2],cosf(angle),sinf(angle),radius);
 }
 if(scene->canopy.enabled)
  for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++)
   depth[BINS+z*DM1_MODERN_GRID_SIZE+x]=scene->canopy.transmission[z][x]/255.0f;
 g->ActiveTexture(GL_TEXTURE5);g->BindTexture(GL_TEXTURE_2D,state->pointShadow);
 g->TexImage2D(GL_TEXTURE_2D,0,GL_R32F,BINS,3,0,GL_RED,GL_FLOAT,depth);
 g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
 g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
 g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
}

static int build_vertices(const Dm1ModernScene *scene,
                          const Dm1ModernCamera *camera,VertexList *list,
                          GlState *state){
 /* On a centered, cardinal PC34 view, traverse the grid near to far
  * so the depth test can reject hidden stone before material shading.
  * Keep the existing order for free cameras and all primitive draws. */
 const float fx=cosf(camera->yawRadians),fz=sinf(camera->yawRadians);
 const int axial=scene->sourceSurfaceOwner && camera->fieldOfViewRadians<=1.6f &&
     fabsf(camera->jitterX)<=1.0f && fabsf(camera->jitterY)<=1.0f &&
     camera->x==floorf(camera->x)+0.5f && camera->z==floorf(camera->z)+0.5f &&
     (fabsf(fx)<0.00001f || fabsf(fz)<0.00001f);
 const int westEast=fabsf(fx)>=fabsf(fz);
 const int alongX=axial && fabsf(fx)>0.5f;
 const int reverse=axial && (alongX?fx:fz)<0.0f;
 const int flat=stone_side_view(state,scene);
 /* The stone shader traces its own floor. A raised stair floor has no riser
  * and would leave the clear color in front of the step. */
 const int level=stone_maps_active(state,scene);
#define V(id,x,y,z,nx,ny,nz) vertex(scene,id,x,y,z,nx,ny,nz)
 for(int row=0;row<DM1_MODERN_GRID_SIZE;row++)for(int col=0;col<DM1_MODERN_GRID_SIZE;col++){
  int depth=reverse?DM1_MODERN_GRID_SIZE-1-row:row;
  int x=alongX?depth:col,z=alongX?col:depth;
  unsigned id=scene->materialId[z][x];
  float left=(float)x,right=x+1.0f,front=(float)z,back=z+1.0f;
  float bottom=-0.5f,top=0.5f;
  if(id>=DM1_MODERN_MATERIAL_CAPACITY)id=0;
  const int narrow=axial&&scene->solid[z][x]&&narrow_wall(scene,x,z);
  if(narrow){
   /* DUNVIEW.C draws D1C 160 pixels wide. The models stand where the source
    * page shows them, and the camera of this pass sees the whole square wider
    * than that. The stone shader still paints each pixel from its own ray. */
   const float half=0.5f*(80.0f/112.0f)*tanf(camera->fieldOfViewRadians*0.5f);
   const float px=camera->x+fx*0.5f,pz=camera->z+fz*0.5f,rx=-fz*half,rz=fx*half;
   if(!quad(list,V(id,px+rx,bottom,pz+rz,-fx,0,-fz),V(id,px-rx,bottom,pz-rz,-fx,0,-fz),
      V(id,px-rx,top,pz-rz,-fx,0,-fz),V(id,px+rx,top,pz+rz,-fx,0,-fz)))return 0;
  }
  if(scene->solid[z][x]&&!narrow){
   /* The CPU marcher starts at the next cell boundary even when the party
    * stands in a solid source cell. Do not shade that cell's exit face. */
   if(x==(int)floorf(camera->x)&&z==(int)floorf(camera->z))continue;
   if(scene->sourceClass[z][x]==4){
    unsigned floorId=scene->floorMaterialId,ceilingId=scene->ceilingMaterialId;
    int side=dm1_modern_source_door_side(scene,x,z,westEast);
    /* ReDMCSB DUNGEON.C F0172 maps the matching orientation to DOOR_SIDE;
     * DUNVIEW.C draws its corridor aspect without a front slab. */
    if(!side&&!door_geometry(list,scene,camera,x,z))return 0;
    /* A recessed door leaves half a cell of visible floor and ceiling in
     * front of its slab. The CPU DDA floor hit can land inside that cell. */
    if(floorId>=DM1_MODERN_MATERIAL_CAPACITY)floorId=0;
    if(ceilingId>=DM1_MODERN_MATERIAL_CAPACITY)ceilingId=0;
    if(!quad(list,V(floorId,left,bottom,front,0,1,0),
       V(floorId,left,bottom,back,0,1,0),V(floorId,right,bottom,back,0,1,0),
       V(floorId,right,bottom,front,0,1,0)))return 0;
    if(!quad(list,V(ceilingId,right,top,front,0,-1,0),
       V(ceilingId,right,top,back,0,-1,0),V(ceilingId,left,top,back,0,-1,0),
       V(ceilingId,left,top,front,0,-1,0)))return 0;
    continue;
   }
   /* From a cell center the first wall face is beyond the near
    * plane. A full-height solid hides its own far faces. Doors above
    * have openings and retain their complete geometry. */
   if((!axial || camera->x<left) && !quad(list,V(id,left,bottom,front,-1,0,0),
      V(id,left,bottom,back,-1,0,0),V(id,left,top,back,-1,0,0),
      V(id,left,top,front,-1,0,0)))return 0;
   if((!axial || camera->x>right) && !quad(list,V(id,right,bottom,back,1,0,0),
      V(id,right,bottom,front,1,0,0),V(id,right,top,front,1,0,0),
      V(id,right,top,back,1,0,0)))return 0;
   if((!axial || camera->z<front) && !quad(list,V(id,right,bottom,front,0,0,-1),
      V(id,left,bottom,front,0,0,-1),V(id,left,top,front,0,0,-1),
      V(id,right,top,front,0,0,-1)))return 0;
   if((!axial || camera->z>back) && !quad(list,V(id,left,bottom,back,0,0,1),
      V(id,right,bottom,back,0,0,1),V(id,right,top,back,0,0,1),
      V(id,left,top,back,0,0,1)))return 0;
  }else{
   unsigned floorId=scene->floorMaterialId,ceilingId=scene->ceilingMaterialId;
   if(floorId>=DM1_MODERN_MATERIAL_CAPACITY)floorId=0;
   if(ceilingId>=DM1_MODERN_MATERIAL_CAPACITY)ceilingId=0;
   /* The stone shader follows its own rays down a pit. */
   if(!level && scene->sourceClass[z][x]==2)bottom=-1.25f;
   if(!level && scene->sourceClass[z][x]==3 &&
      !dm1_modern_source_beyond_d3(scene,camera->x,camera->z,x,z))bottom=-0.36f;
   if(!quad(list,V(floorId,left,bottom,front,0,1,0),
      V(floorId,left,bottom,back,0,1,0),V(floorId,right,bottom,back,0,1,0),
      V(floorId,right,bottom,front,0,1,0)))return 0;
   if(!quad(list,V(ceilingId,right,top,front,0,-1,0),
      V(ceilingId,right,top,back,0,-1,0),V(ceilingId,left,top,back,0,-1,0),
      V(ceilingId,left,top,front,0,-1,0)))return 0;
  }
 }
 /* F0151 returns a virtual wall outside the source dungeon when an
  * adjacent boundary square is a corridor. The CPU source-page compositor
  * can shade that wall even when the ray leaves the grid. Supply the same
  * boundary to the GL depth pass for source-backed views. */
 if(flat||(axial&&scene->narrowWallX)){
  /* Give the stone shader every pixel that the grid leaves empty. The warp
   * of the side bands shrinks heights this far away to a third. */
  float x=camera->x+fx*40.0f,z=camera->z+fz*40.0f,rx=-fz*80.0f,rz=fx*80.0f;
  if(!quad(list,V(0,x-rx,-400.0f,z-rz,-fx,0,-fz),V(0,x+rx,-400.0f,z+rz,-fx,0,-fz),
     V(0,x+rx,400.0f,z+rz,-fx,0,-fz),V(0,x-rx,400.0f,z-rz,-fx,0,-fz)))return 0;
 }
 /* With the edge of the grid at its back, that camera stands outside. The
  * walls beside it there are no cells, but they hide doors and things too. */
 if(flat){
  const int dx=(int)lroundf(fx),dz=(int)lroundf(fz);
  const int x=(int)floorf(camera->x)-dx,z=(int)floorf(camera->z)-dz;
  if(x<0||z<0||x>=DM1_MODERN_GRID_SIZE||z>=DM1_MODERN_GRID_SIZE)for(int side=-1;side<=1;side+=2){
   /* The normal looks back at the camera. A quad runs along up x normal. */
   const float nx=(float)(dz*side),nz=(float)(-dx*side);
   const float mx=x+0.5f-0.5f*nx,mz=z+0.5f-0.5f*nz,ax=nz,az=-nx;
   if(!quad(list,V(0,mx-0.5f*ax,-0.5f,mz-0.5f*az,nx,0,nz),V(0,mx+0.5f*ax,-0.5f,mz+0.5f*az,nx,0,nz),
      V(0,mx+0.5f*ax,0.5f,mz+0.5f*az,nx,0,nz),V(0,mx-0.5f*ax,0.5f,mz-0.5f*az,nx,0,nz)))return 0;
  }
 }
 /* The stone camera stands behind the party. The grid edge at its back
  * must not cover the view. */
 if(scene->sourceSurfaceOwner||scene->worldBoundaryWalls)for(int edge=0;edge<DM1_MODERN_GRID_SIZE;edge++){
  float end=edge+1.0f, begin=(float)edge, limit=(float)DM1_MODERN_GRID_SIZE;
  if(!(flat&&fx>0.5f)&&dm1_modern_open_boundary_cell(scene,0,edge,westEast)&&
     !quad(list,V(0,0,-0.5f,begin,1,0,0),V(0,0,-0.5f,end,1,0,0),
       V(0,0,0.5f,end,1,0,0),V(0,0,0.5f,begin,1,0,0)))return 0;
  if(!(flat&&fx<-0.5f)&&dm1_modern_open_boundary_cell(scene,DM1_MODERN_GRID_SIZE-1,edge,westEast)&&
     !quad(list,V(0,limit,-0.5f,end,-1,0,0),V(0,limit,-0.5f,begin,-1,0,0),
       V(0,limit,0.5f,begin,-1,0,0),V(0,limit,0.5f,end,-1,0,0)))return 0;
  if(!(flat&&fz>0.5f)&&dm1_modern_open_boundary_cell(scene,edge,0,westEast)&&
     !quad(list,V(0,end,-0.5f,0,0,0,1),V(0,begin,-0.5f,0,0,0,1),
       V(0,begin,0.5f,0,0,0,1),V(0,end,0.5f,0,0,0,1)))return 0;
  if(!(flat&&fz<-0.5f)&&dm1_modern_open_boundary_cell(scene,edge,DM1_MODERN_GRID_SIZE-1,westEast)&&
     !quad(list,V(0,begin,-0.5f,limit,0,0,-1),V(0,end,-0.5f,limit,0,0,-1),
       V(0,end,0.5f,limit,0,0,-1),V(0,begin,0.5f,limit,0,0,-1)))return 0;
 }
#undef V
 list->primitiveStart=list->count;
 return build_primitives(scene,camera,list,state);
}

static void uniform1(GlApi *g,GLuint program,const char *name,float value){
 GLint location=g->GetUniformLocation(program,name);
 if(location>=0)g->Uniform1f(location,value);
}
static void uniform_integer(const GlApi *g,GLuint program,const char *name,int value){
 GLint location=g->GetUniformLocation(program,name);
 if(location>=0)g->Uniform1i(location,value);
}
static void uniform2(GlApi *g,GLuint program,const char *name,float a,float b){
 GLint location=g->GetUniformLocation(program,name);
 if(location>=0)g->Uniform2f(location,a,b);
}
static void uniform3(GlApi *g,GLuint program,const char *name,const float v[3]){
 GLint location=g->GetUniformLocation(program,name);
 if(location>=0)g->Uniform3f(location,v[0],v[1],v[2]);
}

static void sunlight_uniforms(GlApi *g,GLuint program,const Dm1ModernScene *s)
{
 float slope[2];
 /* Zero preserves global lighting. Negative means an authored
  * aperture with the light below the horizon or outside the slope bound. */
 int active=!dm1_modern_sun_authored(s)?0:dm1_modern_sun_direction(s,slope)?1:-1;
 uniform_integer(g,program,"sunReady",active);
 if(active<=0)return;
 const Dm1ModernSkyAperture *a=&s->skyAperture;
 GLfloat bounds[]={a->minX,a->minZ,a->maxX,a->maxZ};
 GLfloat canopy[64],grid[32*4]={0},grate[4]={-1,-1,0,0};
 for(int z=0;z<8;z++)for(int x=0;x<8;x++)
  canopy[z*8+x]=a->transmission[z][x]/255.0f;
 for(int z=0;z<32;z++)for(int x=0;x<32;x++)
  if(s->solid[z][x]){
   grid[z*4+x/8]+=(float)(1<<(x%8));
   /* GL admits a single panelPreviewMap per scene. */
   if(dm1_modern_sun_grate(s,x,z)){
    grate[0]=(float)x;grate[1]=(float)z;grate[2]=(s->sourceDoor[z][x].rawSquare&8)?1.0f:0.0f;
    grate[3]=(float)dm1_modern_sun_grate_lift(&s->sourceDoor[z][x]);
   }
  }
 g->Uniform4fv(g->GetUniformLocation(program,"sunGrate"),1,grate);
 uniform2(g,program,"sunSlope",slope[0],slope[1]);
 g->Uniform4fv(g->GetUniformLocation(program,"sunBounds"),1,bounds);
 g->Uniform4fv(g->GetUniformLocation(program,"sunCanopy[0]"),16,canopy);
 g->Uniform4fv(g->GetUniformLocation(program,"sunGrid[0]"),32,grid);
}

int dm1_modern_gl_read_material_region(Dm1ModernGl *backend,Dm1ModernMaterialRegion *region){
 GlState *s=backend?(GlState *)backend->state:NULL;
 if(!region)return 0;
 region->valid=0;
 int w=region->width,h=region->height;
 if(!s||!s->geometryValid||SDL_GL_GetCurrentContext()!=s->ownerContext||
    !region->ids||w<=0||h<=0||region->x<0||region->y<0||
    region->x>s->width-w||region->y>s->height-h||
    (size_t)h>region->capacity/(size_t)w)return 0;
 GlApi *g=&s->gl;
 g->BindFramebuffer(GL_READ_FRAMEBUFFER,s->fbo);
 g->PixelStorei(GL_PACK_ALIGNMENT,1);
 g->PixelStorei(GL_PACK_ROW_LENGTH,0);
 g->PixelStorei(GL_PACK_SKIP_ROWS,0);
 g->PixelStorei(GL_PACK_SKIP_PIXELS,0);
 g->ReadBuffer(GL_COLOR_ATTACHMENT1);
 g->ReadPixels(region->x,s->height-region->y-h,w,h,GL_RED_INTEGER,GL_UNSIGNED_SHORT,region->ids);
 if(region->depth)
  g->ReadPixels(region->x,s->height-region->y-h,w,h,GL_DEPTH_COMPONENT,GL_FLOAT,region->depth);
 g->BindFramebuffer(GL_READ_FRAMEBUFFER,0);
 if(g->GetError()!=GL_NO_ERROR)return 0;
 for(int y=0;y<h/2;y++){
  uint16_t *a=region->ids+(size_t)y*w,*b=region->ids+(size_t)(h-1-y)*w;
  for(int x=0;x<w;x++){
   uint16_t tmp=a[x];a[x]=b[x];b[x]=tmp;
  }
 }
 if(region->depth){
  for(int y=0;y<h/2;y++){
   float *a=region->depth+(size_t)y*w,*b=region->depth+(size_t)(h-1-y)*w;
   for(int x=0;x<w;x++){float tmp=a[x];a[x]=b[x];b[x]=tmp;}
  }
  /* The same planes as in readback_frame. */
  for(size_t i=0;i<(size_t)w*h;i++)region->depth[i]=3.2f/(64.0f-region->depth[i]*63.95f);
 }
 region->valid=1;
 return 1;
}

static int readback_frame(GlState *state,Dm1ModernFrame *frame){
 GlApi *g=&state->gl;
 size_t pixels=(size_t)state->width*state->height;
 if(!frame->hdrRgb&&!frame->depth){
  uint16_t *material=(uint16_t *)malloc(pixels*sizeof(uint16_t));
  int x,y;
  if(!material)return 0;
  g->PixelStorei(GL_PACK_ALIGNMENT,1);
  g->ReadBuffer(GL_COLOR_ATTACHMENT1);
  g->ReadPixels(0,0,state->width,state->height,GL_RED_INTEGER,GL_UNSIGNED_SHORT,material);
  for(y=0;y<state->height;y++)for(x=0;x<state->width;x++)
   frame->materialId[(size_t)y*state->width+x]=
       material[(size_t)(state->height-1-y)*state->width+x];
  free(material);
  return 1;
 }
 float *hdr=(float *)malloc(pixels*4*sizeof(float));
 float *depth=(float *)malloc(pixels*sizeof(float));
 float *normal=frame->normalXyz?(float *)malloc(pixels*4*sizeof(float)):NULL;
 float *velocity=frame->velocityXy?(float *)malloc(pixels*2*sizeof(float)):NULL;
 uint16_t *material=(uint16_t *)malloc(pixels*sizeof(uint16_t));
 int x,y;
 if(!hdr||!depth||!material||(frame->normalXyz&&!normal)||
    (frame->velocityXy&&!velocity)){
  free(hdr);free(depth);free(normal);free(velocity);free(material);return 0;
 }
 g->PixelStorei(GL_PACK_ALIGNMENT,1);
 g->ReadBuffer(GL_COLOR_ATTACHMENT0);
 g->ReadPixels(0,0,state->width,state->height,GL_RGBA,GL_FLOAT,hdr);
 g->ReadBuffer(GL_COLOR_ATTACHMENT1);
 g->ReadPixels(0,0,state->width,state->height,GL_RED_INTEGER,GL_UNSIGNED_SHORT,material);
 if(normal){
  g->ReadBuffer(GL_COLOR_ATTACHMENT2);
  g->ReadPixels(0,0,state->width,state->height,GL_RGBA,GL_FLOAT,normal);
 }
 if(velocity){
  g->ReadBuffer(GL_COLOR_ATTACHMENT3);
  g->ReadPixels(0,0,state->width,state->height,GL_RG,GL_FLOAT,velocity);
 }
 g->ReadPixels(0,0,state->width,state->height,GL_DEPTH_COMPONENT,GL_FLOAT,depth);
 for(y=0;y<state->height;y++)for(x=0;x<state->width;x++){
  size_t source=(size_t)(state->height-1-y)*state->width+x;
  size_t target=(size_t)y*state->width+x;
  int c;
  for(c=0;c<3;c++)frame->hdrRgb[target*3+c]=hdr[source*4+c];
  frame->depth[target]=3.2f/(64.0f-depth[source]*63.95f);
  frame->materialId[target]=material[source];
  if(normal)for(c=0;c<3;c++)frame->normalXyz[target*3+c]=normal[source*4+c];
  if(velocity){
   frame->velocityXy[target*2]=velocity[source*2];
   frame->velocityXy[target*2+1]=-velocity[source*2+1];
  }
 }
 free(hdr);free(depth);free(normal);free(velocity);free(material);
 return 1;
}

void dm1_modern_gl_set_mesh_shadows(Dm1ModernGl *backend,int enabled){
 if(backend&&backend->state){
  GlState *s=(GlState *)backend->state;
  if(s->meshShadows!=(enabled!=0))dm1_modern_gl_temporal_reset(backend);
  s->meshShadows=enabled!=0;
 }
}

void dm1_modern_gl_set_keep_still(Dm1ModernGl *backend,int enabled){
 if(backend&&backend->state)((GlState *)backend->state)->keepStill=enabled!=0;
}

uint64_t dm1_modern_gl_still_frames(const Dm1ModernGl *backend){
 return backend&&backend->state?((const GlState *)backend->state)->stillFrames:0;
}

enum { MESH_SHADOW_SIDE=256 };
static int ensure_shadow_cube(GlState *s){
 GlApi *g=&s->gl;
 GLint linked=0;
 GLuint vs,fs;
 if(s->shadowUnavailable)return 0;
 if(s->shadowFbo)return 1;
 vs=compile_shader(g,GL_VERTEX_SHADER,shadow_vertex_shader);
 fs=compile_shader(g,GL_FRAGMENT_SHADER,shadow_fragment_shader);
 if(vs&&fs){
  s->shadowProgram=g->CreateProgram();
  g->AttachShader(s->shadowProgram,vs);g->AttachShader(s->shadowProgram,fs);
  g->LinkProgram(s->shadowProgram);
  g->GetProgramiv(s->shadowProgram,GL_LINK_STATUS,&linked);
 }
 if(vs)g->DeleteShader(vs);
 if(fs)g->DeleteShader(fs);
 if(!linked)return 0;
 g->GenTextures(1,&s->shadowCube);
 g->GenFramebuffers(1,&s->shadowFbo);
 if(!s->shadowCube||!s->shadowFbo)return 0;
 g->BindTexture(GL_TEXTURE_CUBE_MAP,s->shadowCube);
 for(int face=0;face<6;face++)
  g->TexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X+face,0,GL_DEPTH_COMPONENT24,
                MESH_SHADOW_SIDE,MESH_SHADOW_SIDE,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,NULL);
 g->TexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
 g->TexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 g->TexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
 g->TexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 g->TexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_WRAP_R,GL_CLAMP_TO_EDGE);
 g->TexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);
 g->TexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL);
 g->BindFramebuffer(GL_FRAMEBUFFER,s->shadowFbo);
 g->DrawBuffers(0,NULL);g->ReadBuffer(GL_NONE);
 for(int face=0;face<6;face++){
  g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,
                           GL_TEXTURE_CUBE_MAP_POSITIVE_X+face,s->shadowCube,0);
  if(g->CheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)return 0;
 }
 return 1;
}

/* Draw a range of the frame's index list. */
static void draw_triangles(const GlApi *g,int start,int count){
 g->DrawElements(GL_TRIANGLES,count,GL_UNSIGNED_INT,(const void *)((size_t)start*sizeof(uint32_t)));
}

/* The caster pass reuses the already uploaded, posed vertex buffer. Grid
 * blockers remain in the radial shadow map. Exclude billboard rectangles. */
static void render_mesh_shadows(GlState *s,const VertexList *list,
                                const Dm1ModernScene *scene,const Dm1ModernCamera *camera){
 GlApi *g=&s->gl;
 int active=0;
 g->ActiveTexture(GL_TEXTURE0+13);
 if(list->casterCount){
  if(ensure_shadow_cube(s)){
   float clear=1;
   g->BindFramebuffer(GL_FRAMEBUFFER,s->shadowFbo);
   g->Viewport(0,0,MESH_SHADOW_SIDE,MESH_SHADOW_SIDE);
   g->UseProgram(s->shadowProgram);
   uniform3(g,s->shadowProgram,"light",scene->pointLightPosition);
   for(int face=0;face<6;face++){
    g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,
                             GL_TEXTURE_CUBE_MAP_POSITIVE_X+face,s->shadowCube,0);
    g->ClearBufferfv(GL_DEPTH,0,&clear);
    uniform_integer(g,s->shadowProgram,"face",face);
    for(int i=0;i<list->casterCount;i++){
     const MeshCaster *caster=&list->casters[i];
     float grounding[3]={camera->x,camera->z,caster->reach};
     if(!(caster->faces&(1u<<face)))continue;
     uniform3(g,s->shadowProgram,"grounding",grounding);
     draw_triangles(g,caster->start,caster->count);
    }
   }
   active=1;
  }else s->shadowUnavailable=1;
  g->BindFramebuffer(GL_FRAMEBUFFER,s->fbo);
  g->Viewport(0,0,s->width,s->height);
  g->UseProgram(s->program);
 }
 g->BindTexture(GL_TEXTURE_CUBE_MAP,active?s->shadowCube:0);
 uniform_integer(g,s->program,"meshDepth",13);
 uniform_integer(g,s->program,"meshShadows",active);
 s->meshShadowsDrawn=active;
}

/* Charge finished graphics work to the step that submitted it. */
static void gl_stage(const GlState *s,const char *name){
 if(!dm1_modern_stage_enabled)return;
 s->gl.Finish();
 dm1_modern_stage_add(name);
}

void dm1_modern_gl_stage(const Dm1ModernGl *backend,const char *name){
 if(backend&&backend->state)gl_stage((const GlState *)backend->state,name);
}

/* The original canvas covers the middle of a side view, and narrower
 * displays crop its outer edges. Set the depth of those columns. */
static void hidden_columns_depth(GlState *s,float depth){
 GlApi *g=&s->gl;
 if(!s->bandInner)return;
 g->Enable(GL_SCISSOR_TEST);
 if(s->bandOuter){
  g->Scissor(0,0,s->bandOuter,s->height);g->ClearBufferfv(GL_DEPTH,0,&depth);
  g->Scissor(s->width-s->bandOuter,0,s->bandOuter,s->height);
  g->ClearBufferfv(GL_DEPTH,0,&depth);
 }
 g->Scissor(s->bandInner,0,s->width-2*s->bandInner,s->height);
 g->ClearBufferfv(GL_DEPTH,0,&depth);
 g->Disable(GL_SCISSOR_TEST);
}

/* A full-screen pass over the visible columns. Neighbour samples may read
 * a hidden column, so give those defined contents first. */
static void draw_screen(GlState *s,int divisor){
 GlApi *g=&s->gl;
 if(!s->bandInner){g->DrawArrays(GL_TRIANGLES,0,3);return;}
 const float black[4]={0,0,0,0};
 int left=s->bandOuter/divisor,width=(s->bandInner-s->bandOuter+divisor-1)/divisor;
 int height=(s->height+divisor-1)/divisor,full=(s->width+divisor-1)/divisor;
 g->ClearBufferfv(GL_COLOR,0,black);
 g->Enable(GL_SCISSOR_TEST);
 g->Scissor(left,0,width,height);g->DrawArrays(GL_TRIANGLES,0,3);
 g->Scissor(full-left-width,0,width,height);g->DrawArrays(GL_TRIANGLES,0,3);
 g->Disable(GL_SCISSOR_TEST);
}

/* Read the visible columns into a full-width image. */
static void read_screen(GlState *s,GLenum type,int pixelBytes,void *pixels){
 GlApi *g=&s->gl;
 if(!s->bandInner){g->ReadPixels(0,0,s->width,s->height,GL_RGBA,type,pixels);return;}
 int width=s->bandInner-s->bandOuter,right=s->width-s->bandInner;
 uint8_t *bytes=(uint8_t *)pixels;
 g->PixelStorei(GL_PACK_ROW_LENGTH,s->width);
 g->ReadPixels(s->bandOuter,0,width,s->height,GL_RGBA,type,bytes+(size_t)s->bandOuter*pixelBytes);
 g->ReadPixels(right,0,width,s->height,GL_RGBA,type,bytes+(size_t)right*pixelBytes);
 g->PixelStorei(GL_PACK_ROW_LENGTH,0);
}

#include "dm1_modern_still_gl.inc"

/* The solid triangles of a range. Veils lie in list order. */
static void draw_solid(GlApi *g,const VertexList *list,int start,int count){
 const int end=start+count;
 for(int i=0;i<list->veilCount;i++){
  const Veil *v=&list->veils[i];
  if(v->start<start||v->start>=end)continue;
  if(v->start>start)draw_triangles(g,start,v->start-start);
  start=v->start+v->count;
 }
 if(end>start)draw_triangles(g,start,end-start);
}

/* Draw a range with its creatures and items. Their bodies, limbs and fur
 * overlap, so the scene shader would color many pixels that are covered
 * later. Find their depth first and color only the surface that shows. Two
 * programs may round the same vertex differently, so the first depth lies a
 * little behind the surface, and the usual test follows. */
static void draw_meshes(GlState *s,const VertexList *list,const Dm1ModernCamera *camera,
                        int factor,int start,int count){
 GlApi *g=&s->gl;
#ifdef __APPLE__
 /* Apple's graphics chips find the visible surface themselves, and macOS
  * drew nothing after a depth pass from another program. */
 (void)camera;(void)factor;
 draw_solid(g,list,start,count);
#else
 const int end=start+count;
 int first=0,last;
 while(first<list->meshCount&&list->meshes[first].start<start)first++;
 for(last=first;last<list->meshCount&&list->meshes[last].start<end;last++){}
 if(last>first&&!s->meshDepthProgram)
  s->meshDepthProgram=link_program(g,vertex_shader,"",mesh_depth_fragment_shader);
 if(last==first||!s->meshDepthProgram){draw_solid(g,list,start,count);return;}
 /* The dungeon comes first, so that it keeps the pixels where a creature
  * touches it, as in the frames that reuse the finished dungeon. */
 if(list->meshes[first].start>start){
  draw_solid(g,list,start,list->meshes[first].start-start);
  start=list->meshes[first].start;
 }
 const GLuint program=s->meshDepthProgram;
 GLfloat warp[4],behind=0.0f;
 g->GetUniformfv(s->program,g->GetUniformLocation(s->program,"itemBehind"),&behind);
 g->GetUniformfv(s->program,g->GetUniformLocation(s->program,"stoneWarp"),warp);
 g->UseProgram(program);
 g->Uniform4fv(g->GetUniformLocation(program,"stoneWarp"),1,warp);
 uniform1(g,program,"itemBehind",behind);
 uniform2(g,program,"cameraXZ",camera->x,camera->z);
 uniform2(g,program,"cameraForward",cosf(camera->yawRadians),sinf(camera->yawRadians));
 uniform2(g,program,"viewportSize",(float)factor*s->width,(float)factor*s->height);
 uniform2(g,program,"jitterClip",2.0f*camera->jitterX/s->width,-2.0f*camera->jitterY/s->height);
 uniform1(g,program,"tanHalf",tanf(camera->fieldOfViewRadians*0.5f));
 uniform1(g,program,"aspect",(float)s->width/s->height);
 uniform_integer(g,program,"spriteMaps",6);
 uniform_integer(g,program,"creatureSkins",8);
 for(GLuint i=0;i<4;i++)g->ColorMaskIndexed(i,GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
 g->Enable(GL_POLYGON_OFFSET_FILL);g->PolygonOffset(1.0f,4.0f);
 for(int i=first;i<last;i++)draw_solid(g,list,list->meshes[i].start,list->meshes[i].count);
 g->Disable(GL_POLYGON_OFFSET_FILL);
 for(GLuint i=0;i<4;i++)g->ColorMaskIndexed(i,GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
 g->UseProgram(s->program);
 for(int i=first;i<last;i++){
  const MeshRange *m=&list->meshes[i];
  if(m->start>start)draw_solid(g,list,start,m->start-start);
  draw_solid(g,list,m->start,m->count);
  start=m->start+m->count;
 }
 if(end>start)draw_solid(g,list,start,end-start);
#endif
}

/* Blend each veil over the finished scene. The first pass sets its depth,
 * identity and motion, so that only the nearest layer of cloth shows. */
static void draw_veils(GlState *s,const VertexList *list,int factor){
 GlApi *g=&s->gl;
 if(!list->veilCount)return;
 const GLint location=g->GetUniformLocation(s->program,"veilOpacity");
 const GLenum targets[4]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1,
                          GL_COLOR_ATTACHMENT2,GL_COLOR_ATTACHMENT3};
 const int all=factor==2?1:4; /* The HD pass has colour alone. */
 g->BlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
 for(int i=0;i<list->veilCount;i++){
  const Veil *v=&list->veils[i];
  g->ColorMaskIndexed(0,GL_FALSE,GL_FALSE,GL_FALSE,GL_TRUE);
  draw_triangles(g,v->start,v->count);
  g->ColorMaskIndexed(0,GL_TRUE,GL_TRUE,GL_TRUE,GL_FALSE);
  g->DrawBuffers(1,targets);
  g->EnableIndexed(GL_BLEND,0);g->DepthFunc(GL_EQUAL);
  g->Uniform1f(location,fmaxf(0.01f,v->opacity));
  draw_triangles(g,v->start,v->count);
  g->Uniform1f(location,0.0f);
  g->DisableIndexed(GL_BLEND,0);g->DepthFunc(GL_LESS);
  g->DrawBuffers(all,targets);
  g->ColorMaskIndexed(0,GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
 }
}

/* Squares that the depth test puts items behind their place. */
static const float ITEM_BEHIND=0.4f;

/* Replace the depth of the finished dungeon before the bodies are drawn. */
static void draw_wall_depth(GlState *s,const VertexList *list,const Dm1ModernCamera *camera,int factor){
 GlApi *g=&s->gl;
 const float farthest=1.0f;
 const GLuint program=s->wallDepthProgram;
 g->UseProgram(program);
 stone_warp(s,program,1);
 uniform2(g,program,"cameraXZ",camera->x,camera->z);
 uniform2(g,program,"cameraForward",cosf(camera->yawRadians),sinf(camera->yawRadians));
 uniform2(g,program,"jitterClip",2.0f*camera->jitterX/s->width,-2.0f*camera->jitterY/s->height);
 uniform1(g,program,"tanHalf",tanf(camera->fieldOfViewRadians*0.5f));
 uniform1(g,program,"aspect",(float)s->width/s->height);
 if(factor==1)g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,s->wallDepth,0);
 g->ClearBufferfv(GL_DEPTH,0,&farthest);
 for(GLuint i=0;i<4;i++)g->ColorMaskIndexed(i,GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
 uniform_integer(g,program,"fitting",0);
 draw_triangles(g,0,list->primitiveStart);
 uniform_integer(g,program,"fitting",1);
 if(list->bodyStart>list->primitiveStart)
  draw_triangles(g,list->primitiveStart,list->bodyStart-list->primitiveStart);
 for(GLuint i=0;i<4;i++)g->ColorMaskIndexed(i,GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
 g->UseProgram(s->program);
}

/* Depth targets of the two passes around the bodies. */
static int wall_depth_targets(GlState *s){
 GlApi *g=&s->gl;
 if(s->bodyDepthFbo)return 1;
 if(!s->wallDepthProgram)
  s->wallDepthProgram=link_program(g,wall_depth_vertex_shader,"",wall_depth_fragment_shader);
 if(!s->bodyDepthProgram)
  s->bodyDepthProgram=link_program(g,present_vertex_shader,"",body_depth_fragment_shader);
 if(!s->wallDepthProgram||!s->bodyDepthProgram)return 0;
 g->ActiveTexture(GL_TEXTURE0+12);
 if(!s->wallDepth)s->wallDepth=make_texture(g,s->width,s->height,GL_DEPTH_COMPONENT32F,GL_DEPTH_COMPONENT,GL_FLOAT);
 g->BindTexture(GL_TEXTURE_2D,0);
 if(!s->wallDepth)return 0;
 const GLenum none=GL_NONE;
 g->GenFramebuffers(1,&s->bodyDepthFbo);
 g->BindFramebuffer(GL_FRAMEBUFFER,s->bodyDepthFbo);
 g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,s->depth,0);
 g->DrawBuffers(1,&none);g->ReadBuffer(GL_NONE);
 const int complete=g->CheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
 g->BindFramebuffer(GL_FRAMEBUFFER,s->fbo);
 if(!complete){g->DeleteFramebuffers(1,&s->bodyDepthFbo);s->bodyDepthFbo=0;}
 return complete;
}

static void restore_wall_depth(GlState *s){
 GlApi *g=&s->gl;
 const GLuint program=s->bodyDepthProgram;
 g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,s->depth,0);
 g->BindFramebuffer(GL_FRAMEBUFFER,s->bodyDepthFbo);
 g->UseProgram(program);
 g->ActiveTexture(GL_TEXTURE0+12);g->BindTexture(GL_TEXTURE_2D,s->material);
 g->ActiveTexture(GL_TEXTURE0+15);g->BindTexture(GL_TEXTURE_2D,s->wallDepth);
 uniform_integer(g,program,"material",12);uniform_integer(g,program,"bodyDepth",15);
 uniform1(g,program,"itemBehind",ITEM_BEHIND);
 g->DepthFunc(GL_ALWAYS);
 g->DrawArrays(GL_TRIANGLES,0,3);
 g->DepthFunc(GL_LESS);
 g->BindTexture(GL_TEXTURE_2D,0);
 g->ActiveTexture(GL_TEXTURE0+12);g->BindTexture(GL_TEXTURE_2D,0);
 g->BindFramebuffer(GL_FRAMEBUFFER,s->fbo);
 g->UseProgram(s->program);
}

static void draw_geometry(GlState *state,const VertexList *list,const Dm1ModernCamera *camera,
                          int factor,int start){
 GlApi *g=&state->gl;
 if(state->stoneWallDepth&&list->primitiveStart>0&&list->count>list->bodyStart){
  if(start<list->bodyStart)draw_meshes(state,list,camera,factor,start,list->bodyStart-start);
  start=list->bodyStart;
  draw_wall_depth(state,list,camera,factor);
  state->stoneWallDepth=2;
  uniform1(g,state->program,"itemBehind",ITEM_BEHIND);
 }
 if(list->flask.w){
  /* The split preserves depth and all MRTs. Freeze only the small
   * same-pixel HDR underlay before the last item, including at 2x. */
  const Dm1ModernFlaskRect *r=&list->flask;
  int x=r->x*factor,y=(state->height-r->y-r->h)*factor;
  int w=r->w*factor,h=r->h*factor;
  const GLfloat box[4]={x,y,w,h};
  draw_meshes(state,list,camera,factor,start,list->flaskStart-start);
  g->ActiveTexture(GL_TEXTURE0+14);
  g->BindTexture(GL_TEXTURE_2D,state->flaskUnderlay);
  g->ReadBuffer(GL_COLOR_ATTACHMENT0);
  g->CopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,x,y,w,h);
  GLint location=g->GetUniformLocation(state->program,"flaskRect");
  g->Uniform4fv(location,1,box);
  draw_meshes(state,list,camera,factor,list->flaskStart,list->count-list->flaskStart);
  const GLfloat empty[4]={0};
  g->Uniform4fv(location,1,empty);
  g->ActiveTexture(GL_TEXTURE0+12);
 }else draw_meshes(state,list,camera,factor,start,list->count-start);
 draw_veils(state,list,factor);
 if(list->panelOverlayCount>0){
  g->DepthFunc(GL_ALWAYS);
  draw_triangles(g,list->panelOverlayStart,list->panelOverlayCount);
  g->DepthFunc(GL_LESS);
 }
 uniform1(g,state->program,"itemBehind",0.0f);
}

/* Render the scene reflected across the authored floor plane. The mirrored
 * projection retains off-screen geometry, unlike the screen-space trace.
 * The ordinary dungeon has no horizontal water cells unless explicitly
 * authored. Source-page projection cannot be reused in the reflected view. */
static int render_planar_water(GlState *s,const Dm1ModernScene *scene,
                               const VertexList *list){
 GlApi *g=&s->gl;
 GLfloat rows[32*4]={0};
 int enabled=0;
 if((scene->sourceSurfaceOwner!=NULL)!=(scene->sourcePuddle!=0)||scene->floorMaterialId!=1)return 0;
 for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++){
  int wet=scene->planarWater[z][x]&&(scene->sourcePuddle?
      scene->sourceSurfaceOwner[(z+DM1_PUDDLE_Y)*scene->sourceSurfaceOwnerStride+x+DM1_PUDDLE_X]==2:
      !scene->solid[z][x]&&scene->sourceClass[z][x]!=2&&scene->sourceClass[z][x]!=3);
  if(wet)rows[z*4+x/8]+=(float)(1<<(x%8));
  enabled|=wet;
 }
 if(!enabled)return 0;
 if(scene->sourcePuddle)
  g->Uniform2f(g->GetUniformLocation(s->program,"puddleOrigin"),DM1_PUDDLE_X,DM1_PUDDLE_Y);
 {GLint location=g->GetUniformLocation(s->program,"planarRows[0]");
  if(location>=0)g->Uniform4fv(location,32,rows);}
 if(!s->planarFbo){
  g->ActiveTexture(GL_TEXTURE0+15);
  s->planarColor=make_texture(g,s->width,s->height,GL_RGBA16F,GL_RGBA,GL_FLOAT);
  s->planarDepth=make_texture(g,s->width,s->height,GL_DEPTH_COMPONENT32F,GL_DEPTH_COMPONENT,GL_FLOAT);
  if(!s->planarColor||!s->planarDepth)goto fail;
  g->BindTexture(GL_TEXTURE_2D,s->planarColor);
  g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
  g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
  g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  g->GenFramebuffers(1,&s->planarFbo);
  if(!s->planarFbo)goto fail;
  g->BindFramebuffer(GL_FRAMEBUFFER,s->planarFbo);
  g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,s->planarColor,0);
  g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,s->planarDepth,0);
  {GLenum attachment=GL_COLOR_ATTACHMENT0;g->DrawBuffers(1,&attachment);}
  if(g->CheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)goto fail;
 }
 g->ActiveTexture(GL_TEXTURE0+15);g->BindTexture(GL_TEXTURE_2D,0);
 g->BindFramebuffer(GL_FRAMEBUFFER,s->planarFbo);
 g->Viewport(0,0,s->width,s->height);
 {const GLfloat black[4]={0,0,0,1},depth=1.0f;
  g->ClearBufferfv(GL_COLOR,0,black);g->ClearBufferfv(GL_DEPTH,0,&depth);}
 uniform_integer(g,s->program,"planarPass",1);
 uniform1(g,s->program,"viewHeight",-1.0f);
 uniform_integer(g,s->program,"sourceSurfaceActive",0);
 uniform_integer(g,s->program,"sourceOrnamentActive",0);
 uniform_integer(g,s->program,"sourceLuminanceActive",0);
 uniform_integer(g,s->program,"samplePass",0);
 draw_triangles(g,0,list->count);
 uniform_integer(g,s->program,"planarPass",0);
 uniform1(g,s->program,"viewHeight",0.0f);
 g->BindFramebuffer(GL_FRAMEBUFFER,s->fbo);
 g->ActiveTexture(GL_TEXTURE0+15);g->BindTexture(GL_TEXTURE_2D,s->planarColor);
 return 1;
fail:
 if(s->planarFbo)g->DeleteFramebuffers(1,&s->planarFbo);
 if(s->planarColor)g->DeleteTextures(1,&s->planarColor);
 if(s->planarDepth)g->DeleteTextures(1,&s->planarDepth);
 s->planarFbo=s->planarColor=s->planarDepth=0;
 g->BindFramebuffer(GL_FRAMEBUFFER,s->fbo);
 return 0;
}

int dm1_modern_gl_render(Dm1ModernGl *backend,const Dm1ModernScene *scene,
                          const Dm1ModernCamera *camera,Dm1ModernFrame *readback){
 GlState *state;
 GlApi *g;
 VertexList list={0};
 float clearColor[4],clearDepth=1.0f;
 float clearGeometry[4]={0.0f,0.0f,0.0f,0.0f};
 GLuint clearMaterial[4]={0,0,0,0};
 int result=0;
 if(!backend||!backend->state||!scene||!camera||
    camera->fieldOfViewRadians<=0.1f||camera->fieldOfViewRadians>=3.0f||
    !SDL_GL_GetCurrentContext())return 0;
 state=(GlState *)backend->state;
 for(int i=0;i<scene->primitiveCount&&i<DM1_MODERN_PRIMITIVE_CAPACITY;i++)
  if((scene->primitives[i].sourceMummyExtrusion||
      scene->primitives[i].sourceCreatureVolume||
      scene->primitives[i].sourceCreatureMesh||
      scene->primitives[i].sourceItemMesh)&&!source_viewport(state)&&
     !dm1_modern_lateral_mesh(scene,&scene->primitives[i],state->width,state->height))return 0;
 if(scene->sourceSurfaceOwner&&
    (scene->sourceSurfaceOwnerStride<224u||!readback||!source_viewport(state)))return 0;
 if((scene->sourceWallOrnamentsRgba||scene->sourceSurfaceDetail||scene->sourceSurfaceLuminance||
     scene->sourcePlaneLuminance)&&
    !scene->sourceSurfaceOwner)return 0;
 if(scene->sourceSurfaceOwner)for(int row=0;row<136;row++)
  for(int col=0;col<224;col++)
   if(scene->sourceSurfaceOwner[(size_t)row*
       scene->sourceSurfaceOwnerStride+col]>3u)return 0;
 state=(GlState *)backend->state;g=&state->gl;
 if(SDL_GL_GetCurrentContext()!=state->ownerContext)return 0;
 int floorRelief=dm1_modern_source_floor_active(scene);
 state->skinFrame++;
 state->rendered=0;state->temporalResolved=0;state->contactApplied=0;
 state->reflectionApplied=0;state->geometryValid=0;
 /* A side view keeps the material of each pixel for its wall fittings. */
 state->edgeTags=scene->lateralWorld&&scene->carvedStone?2:
     scene->sourceSurfaceOwner&&state->width>=4*224&&dm1_modern_source_stone_active(scene);
 state->sourceDetailEnabled=scene->sourceWallTemporal&&scene->sourceWallOrnamentsRgba&&
     scene->sourceSurfaceLuminance?3:scene->sourceSurfaceLuminance?2:scene->sourceSurfaceDetail!=NULL;
 if(readback&&(readback->width!=state->width||readback->height!=state->height||
    (!readback->materialId&&(readback->hdrRgb||readback->depth||
                            readback->normalXyz||readback->velocityXy))||
    ((!readback->hdrRgb||!readback->depth)&&
     (readback->hdrRgb||readback->depth||readback->normalXyz||readback->velocityXy))))
  return 0;
 if(!state->materialsReady&&!dm1_modern_gl_upload_materials(backend,scene))return 0;
 /* A live door may change state or palette between two scene revisions.
  * Upload the caller-owned native panel while this context is current. */
 state->panelPreviewReady=0;
 for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++){
  unsigned id=scene->sourceDoor[z][x].panelPreviewMaterialId;
  const Dm1ModernTexture *panel;
  if(!id)continue;
  if(id>=DM1_MODERN_MATERIAL_CAPACITY||state->panelPreviewReady)return 0;
  panel=&scene->materials[id].albedo;
  if(!panel->rgba8||panel->width<1||panel->height<1||
     panel->width>512||panel->height>512||
     panel->strideBytes!=panel->width*4)return 0;
  uint64_t hash=UINT64_C(1469598103934665603);
  size_t bytes=(size_t)panel->width*panel->height*4;
  for(size_t i=0;i<bytes;i++)
   hash=(hash^panel->rgba8[i])*UINT64_C(1099511628211);
  if(state->panelPreviewWidth!=panel->width||
     state->panelPreviewHeight!=panel->height||
     state->panelPreviewHash!=hash){
   g->ActiveTexture(GL_TEXTURE9);
   g->BindTexture(GL_TEXTURE_2D,state->panelPreview);
   if(state->panelPreviewWidth!=panel->width||
      state->panelPreviewHeight!=panel->height){
    g->TexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,panel->width,panel->height,0,
                  GL_RGBA,GL_UNSIGNED_BYTE,panel->rgba8);
    g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
   }else g->TexSubImage2D(GL_TEXTURE_2D,0,0,0,panel->width,panel->height,
                         GL_RGBA,GL_UNSIGNED_BYTE,panel->rgba8);
   state->panelPreviewWidth=panel->width;
   state->panelPreviewHeight=panel->height;
   state->panelPreviewHash=hash;
  }
  state->panelPreviewReady=1;
 }
 list.capacity=65536;
 for(int i=0;i<scene->primitiveCount;i++){
  const Dm1ModernPrimitive *p=&scene->primitives[i];
  const DM1ModernCreatureMesh *mesh=NULL;
  if(p->sourceCreatureMesh){
   const DM1ModernCreatureSculpt *body=creature_sculpt(state,p);
   if(body)list.capacity+=(int)body->indexCount;
   mesh=dm1_creature_draw_mesh(p,p->creaturePhase,p->creatureAttack);
  }else if(p->sourceItemMesh){
   const DM1ModernItemImport *asset=dm1_modern_item_drawn_pose(p);
   if(asset)mesh=asset->rest;
  }else continue;
  unsigned limit=dm1_modern_creature_index_limit(p->sourceCreatureMesh?p->sourceCreatureType:-1);
  if(!mesh||mesh->indexCount>limit)return 0;
  /* Imported floor items also expand to triangle streams. Reserve their
   * indices before building the frame, including repeated food items. */
  list.capacity+=(int)mesh->indexCount;
 }
 for(int i=0;i<scene->fittingCount&&i<DM1_MODERN_FITTINGS;i++){
  const Dm1ModernFittingMesh *mesh=dm1_modern_fitting_mesh(scene->fitting[i].kind);
  if(mesh)list.capacity+=(int)mesh->indexCount;
 }
 /* Keep the storage between frames. Fresh pages cost more than filling them. */
 if(state->listCapacity<list.capacity){
  free(state->listData);free(state->listIndex);
  state->listData=malloc((size_t)list.capacity*sizeof(*list.data));
  state->listIndex=malloc((size_t)list.capacity*sizeof(*list.index));
  state->listCapacity=state->listData&&state->listIndex?list.capacity:0;
  if(!state->listCapacity)return 0;
 }
 list.data=state->listData;list.index=state->listIndex;
 gl_stage(state,"gl setup");
 if(!build_vertices(scene,camera,&list,state))goto finish;
 gl_stage(state,"vertices");
 if(list.flask.w && !state->flaskUnderlay){
  int side=20*DM1_MODERN_SOURCE_MAX_SCALE*2;
  g->ActiveTexture(GL_TEXTURE0+14);
  state->flaskUnderlay=make_texture(g,side,side,GL_RGBA16F,GL_RGBA,GL_FLOAT);
  if(!state->flaskUnderlay)goto finish;
 }
 if(scene->primitiveCount>0)upload_sprites(state,scene);
 gl_stage(state,"sprites");
 if(scene->sourceSurfaceOwner){
  g->ActiveTexture(GL_TEXTURE0+10);
  g->BindTexture(GL_TEXTURE_2D,state->sourceSurface);
  g->PixelStorei(GL_UNPACK_ALIGNMENT,1);
  if(scene->sourceSurfaceLuminance||scene->sourceWallBevel||scene->sourceSmoothSurfaces){
   uint8_t packed[224u*(136u+DM1_MODERN_SOURCE_MAX_SCALE)*4u];
   for(int row=0;row<136;row++)for(int col=0;col<224;col++){
    size_t at=(size_t)row*scene->sourceSurfaceOwnerStride+col;
    size_t dst=((size_t)row*224u+col)*4u;
    packed[dst]=scene->sourceSurfaceOwner[at];
    packed[dst+1u]=scene->sourceSurfaceDetail?scene->sourceSurfaceDetail[at]:128u;
    packed[dst+2u]=scene->sourceSurfaceLuminance?scene->sourceSurfaceLuminance[at]:0u;
    packed[dst+3u]=scene->sourceWallBevel?scene->sourceWallBevel[dst/4u]:255u;
    /* Owner uses only the low two bits. Floor can store joint depth
     * above them and slopes in the unused detail and bevel channels. */
    if(floorRelief&&packed[dst]==2u&&
       /* A plate in the floor keeps its material code there. */
       !(scene->sourceFramePaint&&scene->sourceWallBevel&&scene->sourceWallOrnamentsRgba&&
         scene->sourceWallOrnamentsRgba[dst+3u]>127u)){
     const uint8_t *relief=scene->sourceFloorRelief+(dst/4u)*3u;
     packed[dst]|=(uint8_t)(relief[2]<<2);
     packed[dst+1u]=relief[0];
     packed[dst+3u]=relief[1];
    }
    if(!scene->sourceSurfaceLuminance&&scene->sourcePlaneLuminance&&
       (scene->sourceStoneLight||(packed[dst]&3u)>=2u))packed[dst+2u]=scene->sourcePlaneLuminance[at];
   }
   int rows=136;
   if(scene->sourceSmoothSurfaces){
    const size_t offset=224u*136u*4u;
    if(!dm1_modern_source_wall_columns(scene,camera,state->width,state->supersample,
        packed+offset,sizeof(packed)-offset))goto finish;
    rows+=state->width/224;
   }
   upload_source_texture(g,&state->sourceSurfaceCache,GL_RGBA8,224,rows,GL_RGBA,
       packed,(size_t)224*rows*4u);
  }else if(scene->sourceSurfaceDetail){
   uint8_t packed[224u*136u*2u];
   for(int row=0;row<136;row++)for(int col=0;col<224;col++){
    size_t at=(size_t)row*scene->sourceSurfaceOwnerStride+col;
    size_t dst=((size_t)row*224u+col)*2u;
    packed[dst]=scene->sourceSurfaceOwner[at];
    packed[dst+1u]=scene->sourceSurfaceDetail[at];
   }
   upload_source_texture(g,&state->sourceSurfaceCache,GL_RG8,224,136,GL_RG,
       packed,sizeof(packed));
  }else{
   uint8_t packed[224u*136u];
   for(int row=0;row<136;row++)
    memcpy(packed+(size_t)row*224u,
           scene->sourceSurfaceOwner+(size_t)row*scene->sourceSurfaceOwnerStride,224u);
   upload_source_texture(g,&state->sourceSurfaceCache,GL_R8,224,136,GL_RED,
       packed,sizeof(packed));
  }
  g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
  g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 }
 /* Blocks of 8 x 8 source pixels with paint in or near them. Each float holds
  * one row of 28 blocks in two halves of 14, which a float keeps exactly. */
 GLfloat paint[36];
 for(int i=0;i<36;i++)paint[i]=16383.0f;
 const int textPages=scene->textCount>0&&scene->textPages;
 if(scene->sourceWallOrnamentsRgba||textPages){
  if(scene->sourceFramePaint&&scene->sourceWallOrnamentsRgba){
   unsigned blocks[17]={0};
   for(int y=0;y<136;y++)for(int x=0;x<224;x++)if(scene->sourceWallOrnamentsRgba[(y*224+x)*4+3]>127u){
    /* The votes reach two pixels. Keep some room around them. */
    const int left=(x<4?0:x-4)/8,right=(x>219?223:x+4)/8;
    for(int row=(y<4?0:y-4)/8;row<=(y>131?135:y+4)/8;row++)
     for(int col=left;col<=right;col++)blocks[row]|=1u<<col;
   }
   for(int row=0;row<17;row++){
    paint[row*2]=(GLfloat)(blocks[row]&16383u);
    paint[row*2+1]=(GLfloat)(blocks[row]>>14);
   }
  }
  g->ActiveTexture(GL_TEXTURE0+11);
  g->BindTexture(GL_TEXTURE_2D,state->sourceOrnaments);
  g->PixelStorei(GL_UNPACK_ALIGNMENT,1);
  if(textPages)upload_text_pages(state,scene);
  else upload_source_texture(g,&state->sourceOrnamentCache,GL_RGBA8,224,136,GL_RGBA,
       scene->sourceWallOrnamentsRgba,224u*136u*4u);
  g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
  g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 }
 if(scene->canopy.enabled||(scene->pointLightRadius>0.0f&&scene->pointLightIntensity>0.0f))
  upload_point_shadow(state,scene);
 float roomScale=scene->srgbToLinear[scene->sourceRoomWhite];
 for(int c=0;c<3;c++)
  clearColor[c]=scene->environmentColor[c]*scene->sourceStaticHdrScale*roomScale;
 clearColor[3]=1.0f;
 g->BindFramebuffer(GL_FRAMEBUFFER,state->fbo);
 g->Viewport(0,0,state->width,state->height);
 g->ClearBufferfv(GL_COLOR,0,clearColor);
 g->ClearBufferuiv(GL_COLOR,1,clearMaterial);
 clearGeometry[3]=1.0f;
 g->ClearBufferfv(GL_COLOR,2,clearGeometry);
 clearGeometry[3]=0.0f;
 g->ClearBufferfv(GL_COLOR,3,clearGeometry);
 g->ClearBufferfv(GL_DEPTH,0,&clearDepth);
 state->bandOuter=state->bandInner=0;
 if(scene->lateralWorld && scene->lateralInner>scene->lateralOuter &&
    state->height%200==0 && state->width==712*(state->height/200) && scene->lateralInner<356){
  state->bandOuter=scene->lateralOuter*(state->height/200);
  state->bandInner=scene->lateralInner*(state->height/200);
 }
 g->Enable(GL_DEPTH_TEST);g->DepthFunc(GL_LESS);g->Disable(GL_CULL_FACE);
 state->program=state->plainProgram;
 if(stone_maps_active(state,scene)){
  if(!state->stoneProgram)state->stoneProgram=scene_program(g,1);
  if(!state->stoneProgram)goto finish;
  state->program=state->stoneProgram;
 }
 g->UseProgram(state->program);
 uniform2(g,state->program,"cameraXZ",camera->x,camera->z);
 uniform2(g,state->program,"cameraForward",cosf(camera->yawRadians),sinf(camera->yawRadians));
 uniform2(g,state->program,"previousCameraXZ",camera->previousX,camera->previousZ);
 uniform2(g,state->program,"previousCameraForward",cosf(camera->previousYawRadians),sinf(camera->previousYawRadians));
 uniform2(g,state->program,"viewportSize",(float)state->width,(float)state->height);
 uniform2(g,state->program,"jitterClip",2.0f*camera->jitterX/state->width,
          -2.0f*camera->jitterY/state->height);
 uniform2(g,state->program,"previousJitter",camera->previousJitterX,
          -camera->previousJitterY);
 uniform1(g,state->program,"tanHalf",tanf(camera->fieldOfViewRadians*0.5f));
 uniform1(g,state->program,"aspect",(float)state->width/state->height);
 uniform3(g,state->program,"lightDirection",scene->lightDirection);
 uniform3(g,state->program,"lightColor",scene->lightColor);
 uniform1(g,state->program,"lightIntensity",scene->lightIntensity);
 uniform3(g,state->program,"pointPosition",scene->pointLightPosition);
 uniform3(g,state->program,"pointColor",scene->pointLightColor);
 uniform1(g,state->program,"pointIntensity",scene->pointLightIntensity);
 uniform_integer(g,state->program,"pointPhysical",scene->pointLightPhysical!=0);
 uniform1(g,state->program,"pointRadius",scene->pointLightRadius);
 uniform1(g,state->program,"pointShadowSoftness",scene->pointShadowSoftnessRadians);
 uniform3(g,state->program,"environmentColor",scene->environmentColor);
 uniform3(g,state->program,"atmosphereColor",scene->atmosphere.color);
 uniform_integer(g,state->program,"canopyEnabled",scene->canopy.enabled!=0);
 uniform2(g,state->program,"canopyOrigin",scene->canopy.originX,scene->canopy.originZ);
 uniform1(g,state->program,"canopySize",scene->canopy.cellSize);
 uniform1(g,state->program,"canopyHeight",scene->canopy.height);
 uniform1(g,state->program,"atmosphereDensity",scene->atmosphere.density);
 uniform1(g,state->program,"atmosphereHeightFalloff",scene->atmosphere.heightFalloff);
 uniform1(g,state->program,"atmosphereMaxOpacity",scene->atmosphere.maxOpacity);
 sunlight_uniforms(g,state->program,scene);
 uniform_integer(g,state->program,"albedoMaps",0);
 uniform_integer(g,state->program,"normalMaps",1);
 uniform_integer(g,state->program,"roughnessMaps",2);
 {
  int mask=0;
  for(int id=0;id<DM1_MODERN_MATERIAL_CAPACITY;id++){
   const Dm1ModernTexture *m=&scene->materials[id].metallicMap;
   if(m->rgba8&&m->width>0&&m->height>0&&m->strideBytes>=m->width*4)mask|=1<<id;
  }
  uniform_integer(g,state->program,"metallicMapMask",mask);
 }
 uniform_integer(g,state->program,"environmentMap",3);
 uniform_integer(g,state->program,"creatureSkins",8);
 g->Uniform4fv(g->GetUniformLocation(state->program,"diffuseSky[0]"),16*8,&state->diffuseSky[0][0]);
 uniform_integer(g,state->program,"brdfMap",4);
 uniform_integer(g,state->program,"pointShadowMap",5);
 uniform_integer(g,state->program,"spriteMaps",6);
 uniform_integer(g,state->program,"panelPreviewMap",9);
 uniform_integer(g,state->program,"panelPreviewReady",state->panelPreviewReady);
 uniform_integer(g,state->program,"sourceSurfaceMap",10);
 uniform_integer(g,state->program,"sourceSurfaceActive",scene->sourceSurfaceOwner!=NULL);
 uniform_integer(g,state->program,"sourceDetailActive",scene->sourceSurfaceDetail!=NULL);
 uniform1(g,state->program,"sourceFloorRoughness",floorRelief?
          fmaxf(0.04f,scene->materials[1].roughness):0.0f);
 uniform_integer(g,state->program,"sourceSmoothSurfaces",scene->sourceSmoothSurfaces!=0);
 {
  const int surfaces[]={0,1,7};
  int relief=0,grain=0,finish=0;
  for(int i=0;i<3;i++){
   int id=surfaces[i],tile=id==1?1:0;
   const Dm1ModernMaterial *m=&scene->materials[id];
   if(!m->albedo.rgba8||m->albedo.rgba8!=scene->proceduralAlbedo[tile])continue;
   relief|=1<<id;
   if(m->roughnessMap.rgba8==scene->proceduralSurfaceRoughness[tile]){
    grain|=1<<id;
    if(m->normal.rgba8==scene->proceduralNormal[tile])finish|=1<<id;
   }
  }
  uniform_integer(g,state->program,"stoneReliefMask",relief);
  uniform_integer(g,state->program,"stoneGrainMask",grain);
  uniform_integer(g,state->program,"stoneFinishMask",finish);
 }
 uniform_integer(g,state->program,"sourceStoneLight",scene->sourceStoneLight);
 uniform_integer(g,state->program,"sourceLuminanceActive",scene->sourceSurfaceLuminance!=NULL);
 uniform_integer(g,state->program,"sourceMummyLuminance",scene->sourceMummyLuminance);
 uniform_integer(g,state->program,"sourceWallLuminance",scene->sourceWallLuminance);
 uniform_integer(g,state->program,"sourceWallTemporal",scene->sourceWallTemporal&&
                 scene->sourceSurfaceLuminance!=NULL);
 uniform_integer(g,state->program,"sourceDoorLuminance",scene->sourceDoorLuminance);
 uniform_integer(g,state->program,"sourceOrnamentMap",11);
 uniform_integer(g,state->program,"sourceOrnamentActive",scene->sourceWallOrnamentsRgba!=NULL);
 uniform3(g,state->program,"sourceWallColor",scene->materials[0].baseColor);
 uniform3(g,state->program,"sourceFloorColor",scene->materials[1].baseColor);
 uniform3(g,state->program,"sourceCeilingColor",scene->materials[7].baseColor);
 uniform1(g,state->program,"sourceCeilingBounce",scene->sourceCeilingLight?1.0f:scene->sourceCeilingBounce);
 uniform1(g,state->program,"sourceCeilingReference",dm1_modern_ceiling_reference(scene));
 uniform_integer(g,state->program,"sourceFramePaint",scene->sourceFramePaint);
 if(scene->sourceFramePaint&&scene->sourceWallOrnamentsRgba){
  g->Uniform4fv(g->GetUniformLocation(state->program,"sourcePaint"),9,paint);
 }
 uniform1(g,state->program,"roomScale",roomScale);
 uniform1(g,state->program,"sourceStaticHdrScale",scene->sourceStaticHdrScale);
 uniform_integer(g,state->program,"stoneMaps",7);
 stone_uniforms(state,scene,camera);
 uniform1(g,state->program,"meshDetailStrength",
          fmaxf(0.0f,fminf(1.0f,scene->creatureMeshDetailStrength)));
 uniform1(g,state->program,"environmentMaxLod",(float)(state->environmentLevels-1));
 GLenum materialFilter=scene->sourceSmoothSurfaces?GL_LINEAR_MIPMAP_LINEAR:GL_LINEAR;
 g->ActiveTexture(GL_TEXTURE0);g->BindTexture(GL_TEXTURE_2D_ARRAY,state->albedoArray);
 g->TexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,materialFilter);
 g->ActiveTexture(GL_TEXTURE1);g->BindTexture(GL_TEXTURE_2D_ARRAY,state->normalArray);
 g->TexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,materialFilter);
 g->ActiveTexture(GL_TEXTURE2);g->BindTexture(GL_TEXTURE_2D_ARRAY,state->roughnessArray);
 g->TexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,materialFilter);
 if(state->materialAnisotropy>1.0f &&
    state->anisotropySmooth!=!!scene->sourceSmoothSurfaces){
  enum { TEXTURE_ANISOTROPY=0x84fe };
  GLfloat value=scene->sourceSmoothSurfaces?state->materialAnisotropy:1.0f;
  const GLuint arrays[3]={state->albedoArray,state->normalArray,state->roughnessArray};
  for(int i=0;i<3;i++){
   g->ActiveTexture(GL_TEXTURE0+i);
   g->BindTexture(GL_TEXTURE_2D_ARRAY,arrays[i]);
   state->textureParameterf(GL_TEXTURE_2D_ARRAY,TEXTURE_ANISOTROPY,value);
  }
  state->anisotropySmooth=!!scene->sourceSmoothSurfaces;
 }
 g->ActiveTexture(GL_TEXTURE3);g->BindTexture(GL_TEXTURE_2D,state->environment);
 g->ActiveTexture(GL_TEXTURE4);g->BindTexture(GL_TEXTURE_2D,state->brdfLut);
 g->ActiveTexture(GL_TEXTURE5);g->BindTexture(GL_TEXTURE_2D,state->pointShadow);
 g->ActiveTexture(GL_TEXTURE6);g->BindTexture(GL_TEXTURE_2D_ARRAY,state->spriteArray);
 g->ActiveTexture(GL_TEXTURE7);g->BindTexture(GL_TEXTURE_2D_ARRAY,state->stoneMaps);
 g->ActiveTexture(GL_TEXTURE8);g->BindTexture(GL_TEXTURE_2D_ARRAY,
     state->creatureSkins?state->creatureSkins:state->albedoArray);
 g->ActiveTexture(GL_TEXTURE9);g->BindTexture(GL_TEXTURE_2D,state->panelPreview);
 g->ActiveTexture(GL_TEXTURE0+10);g->BindTexture(GL_TEXTURE_2D,state->sourceSurface);
 g->ActiveTexture(GL_TEXTURE0+11);g->BindTexture(GL_TEXTURE_2D,state->sourceOrnaments);
 g->BindVertexArray(state->vao);g->BindBuffer(GL_ARRAY_BUFFER,state->vbo);
 g->BufferData(GL_ARRAY_BUFFER,(ptrdiff_t)list.vertexCount*sizeof(GlVertex),list.data,GL_STREAM_DRAW);
 g->BindBuffer(GL_ELEMENT_ARRAY_BUFFER,state->ibo);
 g->BufferData(GL_ELEMENT_ARRAY_BUFFER,(ptrdiff_t)list.count*sizeof(*list.index),list.index,GL_STREAM_DRAW);
 g->EnableVertexAttribArray(0);g->VertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(GlVertex),(void *)0);
 g->EnableVertexAttribArray(1);g->VertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(GlVertex),(void *)(3*sizeof(float)));
 g->EnableVertexAttribArray(2);g->VertexAttribPointer(2,3,GL_FLOAT,GL_FALSE,sizeof(GlVertex),(void *)(6*sizeof(float)));
 g->EnableVertexAttribArray(3);g->VertexAttribPointer(3,3,GL_FLOAT,GL_FALSE,sizeof(GlVertex),(void *)(9*sizeof(float)));
 g->EnableVertexAttribArray(4);g->VertexAttribPointer(4,2,GL_FLOAT,GL_FALSE,sizeof(GlVertex),(void *)(12*sizeof(float)));
 g->EnableVertexAttribArray(5);g->VertexAttribPointer(5,2,GL_FLOAT,GL_FALSE,sizeof(GlVertex),(void *)(14*sizeof(float)));
 g->EnableVertexAttribArray(6);g->VertexAttribPointer(6,3,GL_FLOAT,GL_FALSE,sizeof(GlVertex),(void *)(16*sizeof(float)));
 g->EnableVertexAttribArray(7);g->VertexAttribPointer(7,3,GL_FLOAT,GL_FALSE,sizeof(GlVertex),(void *)(19*sizeof(float)));
 g->EnableVertexAttribArray(8);g->VertexAttribPointer(8,3,GL_FLOAT,GL_FALSE,sizeof(GlVertex),(void *)(22*sizeof(float)));
 gl_stage(state,"uniforms and vertex upload");
 render_mesh_shadows(state,&list,scene,camera);
 gl_stage(state,"mesh shadows");
 uniform_integer(g,state->program,"planarColorMap",15);
 uniform_integer(g,state->program,"planarPass",0);
 uniform_integer(g,state->program,"planarReady",0);
 uniform1(g,state->program,"planarHeight",-0.5f);
 uniform1(g,state->program,"viewHeight",0.0f);
 uniform1(g,state->program,"waterTime",isfinite(scene->waterTimeSeconds)?scene->waterTimeSeconds:0.0f);
 uniform1(g,state->program,"fountainGain",dm1_modern_fitting_mesh(DM1_FITTING_MEDUSA)->gain);
 const int planar=render_planar_water(state,scene,&list);
 if(planar){
  uniform_integer(g,state->program,"planarReady",1);
  uniform_integer(g,state->program,"sourceSurfaceActive",scene->sourceSurfaceOwner!=NULL);
  uniform_integer(g,state->program,"sourceOrnamentActive",scene->sourceWallOrnamentsRgba!=NULL);
  uniform_integer(g,state->program,"sourceLuminanceActive",scene->sourceSurfaceLuminance!=NULL);
 }
 /* Reuse the camera (including jitter in clip space), VBO and overlay order.
  * Only linear color is supersampled. The base draw produces all readback
  * IDs, normals, depth and motion for contacts, temporal resolve and the HUD. */
 uniform_integer(g,state->program,"flaskUnderlay",14);
 uniform_integer(g,state->program,"sampleColor",12);
 g->ActiveTexture(GL_TEXTURE0+12);g->BindTexture(GL_TEXTURE_2D,0);
 state->stoneWallDepth=stone_maps_active(state,scene)&&!stone_side_view(state,scene)&&wall_depth_targets(state);
 if(state->supersample){
  g->BindFramebuffer(GL_FRAMEBUFFER,state->sampleFbo);
  g->Viewport(0,0,2*state->width,2*state->height);
  clearColor[3]=-1.0f;
  g->ClearBufferfv(GL_COLOR,0,clearColor);
  g->ClearBufferfv(GL_DEPTH,0,&clearDepth);
  uniform2(g,state->program,"viewportSize",2.0f*state->width,2.0f*state->height);
  uniform_integer(g,state->program,"samplePass",2);
  stone_view(state,camera,2);
  draw_geometry(state,&list,camera,2,0);
  g->BindFramebuffer(GL_FRAMEBUFFER,state->fbo);
  g->Viewport(0,0,state->width,state->height);
  uniform2(g,state->program,"viewportSize",(float)state->width,(float)state->height);
  g->BindTexture(GL_TEXTURE_2D,state->sampleColor);
 }
 if(state->supersample)stone_view(state,camera,1);
 uniform_integer(g,state->program,"samplePass",state->supersample);
 if(state->stoneWallDepth)state->stoneWallDepth=1;
 const StillView *still=planar?NULL:still_view(state,scene,camera,&list);
 const int start=still&&still_restore(state,still,scene,camera)?list.primitiveStart:0;
 gl_stage(state,"kept stone");
 hidden_columns_depth(state,0.0f);
 draw_geometry(state,&list,camera,1,start);
 hidden_columns_depth(state,1.0f);
 gl_stage(state,"scene draw");
 const int volumes=draw_volumes(state,scene,camera);
 if(state->stoneWallDepth==2)restore_wall_depth(state);
 if(!volumes)goto finish;
 gl_stage(state,"volume flames");
 result=!readback||!readback->materialId||readback_frame(state,readback);
 if(result&&readback&&readback->hdrRgb)
  result=dm1_modern_contact_shadows(scene,camera,readback);
 if(result){
  state->motionJitterX=camera->jitterX-camera->previousJitterX;
  state->motionJitterY=-(camera->jitterY-camera->previousJitterY);
  state->rendered=1;state->geometryValid=1;
 }
 g->BindFramebuffer(GL_FRAMEBUFFER,0);
finish:
 return result;
}

void dm1_modern_gl_set_motion_blur_quality(Dm1ModernGl *backend,int quality){
 if(backend&&backend->state)((GlState *)backend->state)->motionBlurQuality=quality!=0;
}

int dm1_modern_gl_upload_reference_hdr(Dm1ModernGl *backend,
                                       const Dm1ModernFrame *frame){
 GlState *s;GlApi *g;float *rgba;size_t count;int x,y;
 if(!backend||!backend->state||!frame||!frame->hdrRgb||
    !SDL_GL_GetCurrentContext())return 0;
 s=(GlState *)backend->state;g=&s->gl;
 if(SDL_GL_GetCurrentContext()!=s->ownerContext||
    frame->width!=s->width||frame->height!=s->height||
    s->width<=0||s->height<=0)return 0;
 count=(size_t)s->width*s->height;
 if(count>SIZE_MAX/(4*sizeof(float)))return 0;
 rgba=(float *)malloc(count*4*sizeof(float));if(!rgba)return 0;
 for(y=0;y<s->height;y++)for(x=0;x<s->width;x++){
  size_t dst=((size_t)y*s->width+x)*4;
  size_t src=((size_t)(s->height-1-y)*s->width+x)*3;
  rgba[dst]=frame->hdrRgb[src];rgba[dst+1]=frame->hdrRgb[src+1];
  rgba[dst+2]=frame->hdrRgb[src+2];rgba[dst+3]=1.0f;
 }
 g->BindTexture(GL_TEXTURE_2D,s->hdr);
 g->PixelStorei(GL_UNPACK_ALIGNMENT,1);
 g->TexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,s->width,s->height,0,
               GL_RGBA,GL_FLOAT,rgba);
 free(rgba);
 s->rendered=1;s->contactApplied=0;s->temporalValid=0;
 s->reflectionApplied=0;s->geometryValid=0;
 s->edgeTags=0;s->sourceDetailEnabled=0;s->temporalDetailEnabled=0;
 s->motionJitterX=s->motionJitterY=0.0f;
 s->temporalResolved=0;s->contactCount=0;
 return 1;
}

int dm1_modern_gl_present_dof_dual(Dm1ModernGl *backend,uint8_t *rgba8,
                                 int strideBytes,float exposure,
                                 float bloomStrength,float bloomThreshold,
                                 float motionBlurStrength,float contactAoStrength,
                                 int gaussianBloom,float focusDistance,float aperture,Dm1ModernHdrPlane *output){
 GlState *s;GlApi *g;uint8_t *raw;int y;
 if(output)output->valid=0;
 if(!backend||!backend->state||!rgba8||!SDL_GL_GetCurrentContext()||
    !isfinite(exposure)||exposure<=0.0f||!isfinite(bloomStrength)||
    !isfinite(bloomThreshold)||!isfinite(motionBlurStrength)||
    !isfinite(contactAoStrength)||!isfinite(focusDistance)||!isfinite(aperture))return 0;
 s=(GlState *)backend->state;g=&s->gl;
 if(SDL_GL_GetCurrentContext()!=s->ownerContext)return 0;
 if(!s->rendered||strideBytes<s->width*4)return 0;
 raw=(uint8_t *)(s->bandInner?calloc((size_t)s->width*s->height,4):malloc((size_t)s->width*s->height*4));
 if(!raw)return 0;
 g->BindFramebuffer(GL_FRAMEBUFFER,s->presentFbo);
 int dual=output&&output->pixels&&output->width==s->width&&output->height==s->height&&
          output->capacity>=(size_t)s->width*s->height&&output->brightness>=50&&
          output->brightness<=150&&isfinite(output->headroom)&&output->headroom>1.0f;
 const GLenum buffers[2]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};
 if(dual){
  if(!s->displayHdr)s->displayHdr=make_texture(g,s->width,s->height,GL_RGBA16F,GL_RGBA,GL_FLOAT);
  g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT1,GL_TEXTURE_2D,s->displayHdr,0);
  g->DrawBuffers(2,buffers);
  GLenum status=g->CheckFramebufferStatus(GL_FRAMEBUFFER);
  GLenum error=g->GetError();
  if(!s->displayHdr||status!=GL_FRAMEBUFFER_COMPLETE||error!=GL_NO_ERROR){
   g->DrawBuffers(1,buffers);
   g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT1,GL_TEXTURE_2D,0,0);
   if(s->displayHdr)g->DeleteTextures(1,&s->displayHdr);
   s->displayHdr=0;dual=0;
  }
 }
 g->Viewport(0,0,s->width,s->height);
 g->Disable(GL_DEPTH_TEST);
 g->UseProgram(s->presentProgram);
 uniform_integer(g,s->presentProgram,"hdrMap",0);
 uniform_integer(g,s->presentProgram,"velocityMap",1);
 uniform_integer(g,s->presentProgram,"normalMap",2);
 uniform_integer(g,s->presentProgram,"depthMap",3);
 uniform_integer(g,s->presentProgram,"materialMap",4);
 uniform_integer(g,s->presentProgram,"contactGround",5);
 uniform_integer(g,s->presentProgram,"contactCount",s->contactCount);
 uniform_integer(g,s->presentProgram,"linearOnly",0);
 uniform1(g,s->presentProgram,"displayHeadroom",dual?output->headroom:0.0f);
 uniform1(g,s->presentProgram,"displayBrightness",dual?output->brightness*0.01f:1.0f);
 uniform_integer(g,s->presentProgram,"contactFloorMaterial",s->contactFloorMaterial);
 uniform_integer(g,s->presentProgram,"contactStoneFloor",s->contactStoneFloor);
 uniform2(g,s->presentProgram,"contactCameraXZ",s->contactCameraX,s->contactCameraZ);
 uniform2(g,s->presentProgram,"contactForward",s->contactForwardX,s->contactForwardZ);
 uniform1(g,s->presentProgram,"contactTanHalf",s->contactTanHalf);
 uniform1(g,s->presentProgram,"contactJitterX",s->contactJitterX);
 uniform1(g,s->presentProgram,"contactJitterY",s->contactJitterY);
 if(s->contactCount>0){
  GLint location=g->GetUniformLocation(s->presentProgram,"contactPrimitives[0]");
  if(location>=0)g->Uniform4fv(location,s->contactCount,s->contactData);

 }
 uniform1(g,s->presentProgram,"exposure",exposure);
 uniform1(g,s->presentProgram,"bloomStrength",fmaxf(0.0f,fminf(1.0f,bloomStrength)));
 uniform1(g,s->presentProgram,"bloomThreshold",fmaxf(0.0f,bloomThreshold));
 uniform_integer(g,s->presentProgram,"gaussianBloom",gaussianBloom!=0);
 uniform1(g,s->presentProgram,"motionBlurStrength",fmaxf(0.0f,fminf(1.0f,motionBlurStrength)));
 uniform2(g,s->presentProgram,"motionJitter",s->motionJitterX,s->motionJitterY);
 uniform_integer(g,s->presentProgram,"motionBlurQuality",s->motionBlurQuality);
 int edges=s->edgeTags==1&&s->sourceSurfaceCache.format==GL_RGBA&&
     s->sourceSurfaceCache.bytes>=224u*136u*4u;
 uniform_integer(g,s->presentProgram,"edgeTags",edges||s->edgeTags==2);
 uniform1(g,s->presentProgram,"dofFocusDistance",fmaxf(0.0f,focusDistance));
 uniform1(g,s->presentProgram,"dofAperture",fmaxf(0.0f,aperture));
 uniform1(g,s->presentProgram,"contactAoStrength",fmaxf(0.0f,fminf(1.0f,contactAoStrength)));
 g->ActiveTexture(GL_TEXTURE0);g->BindTexture(GL_TEXTURE_2D,
    s->temporalResolved?s->temporalColor[s->temporalIndex]:
    s->reflectionApplied?s->reflectionTexture:s->contactApplied?s->contactTexture:s->hdr);
 g->ActiveTexture(GL_TEXTURE1);g->BindTexture(GL_TEXTURE_2D,s->velocity);
 g->ActiveTexture(GL_TEXTURE2);g->BindTexture(GL_TEXTURE_2D,s->normal);
 g->ActiveTexture(GL_TEXTURE3);g->BindTexture(GL_TEXTURE_2D,s->depth);
 g->ActiveTexture(GL_TEXTURE4);g->BindTexture(GL_TEXTURE_2D,s->material);
 g->ActiveTexture(GL_TEXTURE5);g->BindTexture(GL_TEXTURE_2D,s->contactGroundTexture);
 g->BindVertexArray(s->vao);
 draw_screen(s,1);
 gl_stage(s,"tone map and bloom");
 g->ReadBuffer(GL_COLOR_ATTACHMENT0);
 g->PixelStorei(GL_PACK_ALIGNMENT,1);
 read_screen(s,GL_UNSIGNED_BYTE,4,raw);
 if(dual){
  g->ReadBuffer(GL_COLOR_ATTACHMENT1);
  read_screen(s,GL_HALF_FLOAT,8,output->pixels);
  g->ReadBuffer(GL_COLOR_ATTACHMENT0);
  g->DrawBuffers(1,buffers);
  g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT1,GL_TEXTURE_2D,0,0);
  output->valid=g->GetError()==GL_NO_ERROR;
 }
 gl_stage(s,"readback");
 /* Carry final material IDs in the private SDR readback. Resolved
  * edge pixels also select the SDR sample on the optional HDR page. */
 if(edges){
  /* Snapshot the bound so byte stores to the output cannot force
   * a width reload per pixel and inhibit vectorization. */
  const int width=s->width;
  dm1_modern_resolve_source_edges_hdr(s->sourceSurfaceCache.pixels,NULL,raw,width,s->height,
                                     dual&&output->valid?output->pixels:NULL);
  const uint8_t alpha[4]={0,0,0,255};
  uint32_t mask;
  memcpy(&mask,alpha,sizeof(mask));
  for(y=0;y<s->height;y++){
   uint8_t *dst=rgba8+(size_t)y*strideBytes;
   const uint8_t *src=raw+(size_t)(s->height-1-y)*width*4;
   for(int x=0;x<width;x++){
    uint32_t pixel;
    memcpy(&pixel,src+4*x,sizeof(pixel));
    pixel|=mask;
    memcpy(dst+4*x,&pixel,sizeof(pixel));
   }
  }
 }else for(y=0;y<s->height;y++)
  memcpy(rgba8+(size_t)y*strideBytes,
         raw+(size_t)(s->height-1-y)*s->width*4,(size_t)s->width*4);
 g->BindFramebuffer(GL_FRAMEBUFFER,0);
 free(raw);dm1_modern_stage("edges and flip");return 1;
}

int dm1_modern_gl_present_dof_rgba8(Dm1ModernGl *backend,uint8_t *rgba8,
                                 int strideBytes,float exposure,
                                 float bloomStrength,float bloomThreshold,
                                 float motionBlurStrength,float contactAoStrength,
                                 int gaussianBloom,float focusDistance,float aperture){
 return dm1_modern_gl_present_dof_dual(backend,rgba8,strideBytes,exposure,
         bloomStrength,bloomThreshold,motionBlurStrength,contactAoStrength,
         gaussianBloom,focusDistance,aperture,NULL);
}

int dm1_modern_gl_present_bloom_rgba8(Dm1ModernGl *backend,uint8_t *rgba8,
                                 int strideBytes,float exposure,
                                 float bloomStrength,float bloomThreshold,
                                 float motionBlurStrength,float contactAoStrength,
                                 int gaussianBloom){
 return dm1_modern_gl_present_dof_rgba8(backend,rgba8,strideBytes,exposure,
          bloomStrength,bloomThreshold,motionBlurStrength,contactAoStrength,
          gaussianBloom,0.0f,0.0f);
}

int dm1_modern_gl_present_full_rgba8(Dm1ModernGl *backend,uint8_t *rgba8,
                                 int strideBytes,float exposure,
                                 float bloomStrength,float bloomThreshold,
                                 float motionBlurStrength,float contactAoStrength){
 return dm1_modern_gl_present_bloom_rgba8(backend,rgba8,strideBytes,exposure,
     bloomStrength,bloomThreshold,motionBlurStrength,contactAoStrength,0);
}

int dm1_modern_gl_present_rgba8(Dm1ModernGl *backend,uint8_t *rgba8,
                                 int strideBytes,float exposure,
                                 float bloomStrength,float bloomThreshold){
 return dm1_modern_gl_present_full_rgba8(backend,rgba8,strideBytes,exposure,
                                           bloomStrength,bloomThreshold,0.0f,0.0f);
}

static int ensure_temporal_targets(GlState *s){
 GlApi *g=&s->gl;int pass;
 if(!s->temporalProgram){
  GLuint vertex=compile_shader(g,GL_VERTEX_SHADER,present_vertex_shader);
  GLuint fragment=compile_shader(g,GL_FRAGMENT_SHADER,temporal_fragment_shader);
  GLint linked=0;
  if(!vertex||!fragment){
   if(vertex)g->DeleteShader(vertex);
   if(fragment)g->DeleteShader(fragment);
   return 0;
  }
  s->temporalProgram=g->CreateProgram();
  if(!s->temporalProgram){g->DeleteShader(vertex);g->DeleteShader(fragment);return 0;}
  g->AttachShader(s->temporalProgram,vertex);
  g->AttachShader(s->temporalProgram,fragment);
  g->LinkProgram(s->temporalProgram);
  g->GetProgramiv(s->temporalProgram,GL_LINK_STATUS,&linked);
  g->DeleteShader(vertex);g->DeleteShader(fragment);
  if(!linked){g->DeleteProgram(s->temporalProgram);s->temporalProgram=0;return 0;}
 }
 if(s->temporalFbo[0]&&s->temporalFbo[1])return 1;
 for(pass=0;pass<2;pass++){
  GLenum attachments[3]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1,
                         GL_COLOR_ATTACHMENT2};
  if(s->temporalFbo[pass])continue;
  if(!s->temporalColor[pass])
   s->temporalColor[pass]=make_texture(g,s->width,s->height,GL_RGBA16F,GL_RGBA,GL_FLOAT);
  if(!s->temporalMeta[pass])
   s->temporalMeta[pass]=make_texture(g,s->width,s->height,GL_RGBA16F,GL_RGBA,GL_FLOAT);
  /* Normal XYZ and depth fill the float metadata target; keep exact material
   * identity in a small integer target so same-depth swaps reject history. */
  if(!s->temporalMaterial[pass])
   s->temporalMaterial[pass]=make_texture(g,s->width,s->height,
                                       GL_R16UI,GL_RED_INTEGER,GL_UNSIGNED_SHORT);
  if(!s->temporalColor[pass]||!s->temporalMeta[pass]||
     !s->temporalMaterial[pass])goto fail;
  g->GenFramebuffers(1,&s->temporalFbo[pass]);
  if(!s->temporalFbo[pass])goto fail;
  g->BindFramebuffer(GL_FRAMEBUFFER,s->temporalFbo[pass]);
  g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,
                           s->temporalColor[pass],0);
  g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT1,GL_TEXTURE_2D,
                           s->temporalMeta[pass],0);
  g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT2,GL_TEXTURE_2D,
                           s->temporalMaterial[pass],0);
  g->DrawBuffers(3,attachments);
  if(g->CheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){
   g->DeleteFramebuffers(1,&s->temporalFbo[pass]);
   s->temporalFbo[pass]=0;
   goto fail;
  }
 }
 g->BindFramebuffer(GL_FRAMEBUFFER,0);
 return 1;
fail:
 g->BindFramebuffer(GL_FRAMEBUFFER,0);
 return 0;
}

void dm1_modern_gl_temporal_reset(Dm1ModernGl *backend){
 GlState *s;
 if(!backend||!backend->state)return;
 s=(GlState *)backend->state;
 s->temporalValid=0;s->temporalResolved=0;s->temporalDetailEnabled=0;
}

int dm1_modern_gl_temporal_resolve(Dm1ModernGl *backend,float historyWeight,
                                    int cameraCut){
 GlState *s;GlApi *g;int next;
 if(!backend||!backend->state||!SDL_GL_GetCurrentContext()||
    !isfinite(historyWeight))return 0;
 s=(GlState *)backend->state;g=&s->gl;
 if(SDL_GL_GetCurrentContext()!=s->ownerContext)return 0;
 if(!s->rendered||s->temporalResolved||!ensure_temporal_targets(s))return 0;
 if(cameraCut)s->temporalValid=0;
 next=1-s->temporalIndex;
 g->BindFramebuffer(GL_FRAMEBUFFER,s->temporalFbo[next]);
 g->Viewport(0,0,s->width,s->height);
 g->Disable(GL_DEPTH_TEST);
 g->UseProgram(s->temporalProgram);
 uniform_integer(g,s->temporalProgram,"hdrMap",0);
 uniform_integer(g,s->temporalProgram,"velocityMap",1);
 uniform_integer(g,s->temporalProgram,"normalMap",2);
 uniform_integer(g,s->temporalProgram,"depthMap",3);
 uniform_integer(g,s->temporalProgram,"historyColor",4);
 uniform_integer(g,s->temporalProgram,"historyMeta",5);
 uniform_integer(g,s->temporalProgram,"materialMap",6);
 uniform_integer(g,s->temporalProgram,"historyMaterial",7);
 uniform1(g,s->temporalProgram,"historyWeight",fmaxf(0.0f,fminf(0.98f,historyWeight)));
 uniform_integer(g,s->temporalProgram,"historyValid",
                 s->temporalValid&&s->sourceDetailEnabled==s->temporalDetailEnabled&&
                 s->reflectionApplied==s->temporalReflectionEnabled);
 uniform1(g,s->temporalProgram,"sourceDetailTolerance",
          s->sourceDetailEnabled>=2?12.0f/255.0f:12.0f/128.0f);
 uniform_integer(g,s->temporalProgram,"rejectSourceDetail",
                 s->sourceDetailEnabled||s->temporalDetailEnabled);
 g->ActiveTexture(GL_TEXTURE0);g->BindTexture(GL_TEXTURE_2D,
    s->reflectionApplied?s->reflectionTexture:s->contactApplied?s->contactTexture:s->hdr);
 g->ActiveTexture(GL_TEXTURE1);g->BindTexture(GL_TEXTURE_2D,s->velocity);
 g->ActiveTexture(GL_TEXTURE2);g->BindTexture(GL_TEXTURE_2D,s->normal);
 g->ActiveTexture(GL_TEXTURE3);g->BindTexture(GL_TEXTURE_2D,s->depth);
 g->ActiveTexture(GL_TEXTURE4);g->BindTexture(GL_TEXTURE_2D,s->temporalColor[s->temporalIndex]);
 g->ActiveTexture(GL_TEXTURE5);g->BindTexture(GL_TEXTURE_2D,s->temporalMeta[s->temporalIndex]);
 g->ActiveTexture(GL_TEXTURE6);g->BindTexture(GL_TEXTURE_2D,s->material);
 g->ActiveTexture(GL_TEXTURE7);g->BindTexture(GL_TEXTURE_2D,s->temporalMaterial[s->temporalIndex]);
 g->BindVertexArray(s->vao);g->DrawArrays(GL_TRIANGLES,0,3);
 g->BindFramebuffer(GL_FRAMEBUFFER,0);
 s->temporalIndex=next;s->temporalValid=1;s->temporalResolved=1;
 s->temporalDetailEnabled=s->sourceDetailEnabled;
 s->temporalReflectionEnabled=s->reflectionApplied;
 return 1;
}

int dm1_modern_gl_present_effects_rgba8(Dm1ModernGl *backend,uint8_t *rgba8,
                                 int strideBytes,float exposure,
                                 float bloomStrength,float bloomThreshold,
                                 float motionBlurStrength){
 return dm1_modern_gl_present_full_rgba8(backend,rgba8,strideBytes,exposure,
                 bloomStrength,bloomThreshold,motionBlurStrength,0.0f);
}

/* The pixels where the lowest part of an item is drawn: left, bottom, right
 * and top, counted from the lower left corner. Its thickness tells how far the
 * shadow reaches. */
static float stone_item_footprint(const GlState *s,const Dm1ModernCamera *camera,
                                  const Dm1ModernPrimitive *p,int side,float rect[4]){
 const DM1ModernItemImport *asset=dm1_modern_item_pose(p);
 const float unit=0.5f*s->width/tanf(camera->fieldOfViewRadians*0.5f);
 const float ch=cosf(camera->yawRadians),sh=sinf(camera->yawRadians);
 Dm1ModernPrimitive posed=*p;
 float depth,scale,low=1.0e30f;
 if(!asset||p->sourceWallRing||p->sourceItemFlight||p->sourceItemFacing>3u)return 0;
 scale=dm1_creature_horizontal_scale(asset->rest,p->width);
 depth=(p->x-camera->x)*ch+(p->z-camera->z)*sh;
 if(!isfinite(scale)||scale<=0.0f||!(depth>0.1f))return 0;
 /* A thing in the air casts none. The stone camera stands 1.3125 squares
  * back with a focal length of 290. The side bands use its own distances. */
 const float focal=112.0f/tanf(1.10f*0.5f);
 const float away=side?depth*290.0f/focal:depth+1.3125f;
 if(!p->sourceItemShelf&&p->y-0.5f*p->height>depth*(68.0f-37.1f-0.518f*290.0f/away)/focal+0.12f)return 0;
 posed.sourceCreatureFacing=p->sourceItemFacing;
 rect[0]=rect[1]=1.0e30f;rect[2]=rect[3]=-1.0e30f;
 for(int pass=0;pass<2;pass++)for(unsigned i=0;i<asset->rest->vertexCount;i++){
  const DM1ModernCreatureVertex *v=asset->rest->vertices+i;
  float at[3],normal[3];
  if(!pass){low=fminf(low,v->y);continue;}
  dm1_creature_transform(&posed,v,scale,at,normal);
  const float ahead=(at[0]-camera->x)*ch+(at[2]-camera->z)*sh;
  const float across=(at[2]-camera->z)*ch-(at[0]-camera->x)*sh;
  if(!(ahead>0.1f))return 0;
  const float x=0.5f*s->width+camera->jitterX+unit*across/ahead;
  const float y=0.5f*s->height-camera->jitterY+unit*at[1]/ahead;
  rect[0]=fminf(rect[0],x);rect[2]=fmaxf(rect[2],x);
  if(v->y<=low+0.45f){rect[1]=fminf(rect[1],y);rect[3]=fmaxf(rect[3],y);}
 }
 /* Close to the camera a small thing would spread its shadow too thin. */
 return fminf(0.060f*unit/depth,0.8f*(rect[2]-rect[0]));
}

static void prepare_contact_uniforms(GlState *s,const Dm1ModernScene *scene,
                                      const Dm1ModernCamera *camera,float strength){
 int i;
 s->contactCount=strength>0.0f?scene->primitiveCount:0;
 s->contactFloorMaterial=scene->floorMaterialId;
 s->contactStoneFloor=dm1_contact_stone_floor(scene);
 s->contactCameraX=camera->x;s->contactCameraZ=camera->z;
 s->contactForwardX=cosf(camera->yawRadians);
 s->contactForwardZ=sinf(camera->yawRadians);
 s->contactTanHalf=tanf(camera->fieldOfViewRadians*0.5f);
 s->contactJitterX=camera->jitterX;
 s->contactJitterY=camera->jitterY;
 for(i=0;i<s->contactCount;i++){
  const Dm1ModernPrimitive *object=&scene->primitives[i];
  float ground[4];
  if(object->sourceItemMesh&&stone_maps_active(s,scene)){
   memset(s->contactGround+i*8,0,8u*sizeof(float));
   /* The light comes from above and in front, so a shelf gets more of it. */
   const float reach=(object->sourceItemShelf?1.3f:1.0f)*
       stone_item_footprint(s,camera,object,stone_side_view(s,scene),s->contactGround+i*8);
   s->contactData[i*4]=reach;s->contactData[i*4+1]=object->sourceItemShelf?1.0f:0.0f;
   s->contactData[i*4+2]=reach>0.0f?-2.0f:0.0f;s->contactData[i*4+3]=fminf(1.0f,1.25f*strength)*
       (object->sourceItemType==THING_TYPE_POTION&&object->sourceItemSubtype==20?0.45f:1.0f);
   continue;
  }
  if(dm1_contact_mummy_floor(scene,camera,s->width,s->height,s->contactGround+i*8)){
   /* Negative radius marks two raster-space soles. Zero still disables
    * a caster, positive radii retain the world-space floor test. */
   s->contactData[i*4]=s->contactData[i*4+1]=0.0f;
   s->contactData[i*4+2]=-1.0f;s->contactData[i*4+3]=strength;
   continue;
  }
  int hasGround=dm1_contact_ground_footprints(object,camera,ground,s->contactGround+i*8);
  /* Fire and sparks cast no shadow on the floor. */
  if((creature_volume(object)>=0&&stone_maps_active(s,scene))||
     ((object->sourceCreatureMesh||object->sourceItemMesh)&&!hasGround)){
   memset(s->contactData+i*4,0,4u*sizeof(float));continue;
  }
  float cx=object->x,cz=object->z;
  float radius=fmaxf(0.10f,fminf(0.75f,object->width*0.65f));
  float height=fmaxf(0.0f,fminf(1.5f,object->height));
  float lx=scene->lightDirection[0],lz=scene->lightDirection[2];
  float ly=scene->lightDirection[1];
  if(scene->pointLightIntensity>0.0f&&scene->pointLightRadius>0.0f){
   lx=scene->pointLightPosition[0]-cx;
   lz=scene->pointLightPosition[2]-cz;
   ly=scene->pointLightPosition[1]-object->y;
  }
  if(hasGround){
   cx=ground[0];cz=ground[1];
   radius=fmaxf(radius,1.4f*fmaxf(ground[2],ground[3]));
  }else if(ly>0.05f){float shift=fminf(0.6f,height*0.28f/ly);
   cx-=lx*shift;cz-=lz*shift;}
  if(cx<0.0f||cz<0.0f||cx>=DM1_MODERN_GRID_SIZE||
     cz>=DM1_MODERN_GRID_SIZE||
     scene->solid[(int)floorf(cz)][(int)floorf(cx)]){
   s->contactData[i*4]=cx;s->contactData[i*4+1]=cz;
   s->contactData[i*4+2]=0.0f;s->contactData[i*4+3]=0.0f;
   continue;
  }
  s->contactData[i*4]=cx;s->contactData[i*4+1]=cz;
  s->contactData[i*4+2]=radius;s->contactData[i*4+3]=strength;
 }
 if(s->contactCount>0){
  GlApi *g=&s->gl;
  g->ActiveTexture(GL_TEXTURE5);g->BindTexture(GL_TEXTURE_2D,s->contactGroundTexture);
  g->TexSubImage2D(GL_TEXTURE_2D,0,0,0,s->contactCount*2,1,GL_RGBA,GL_FLOAT,
                   s->contactGround);
 }
}

static int ensure_contact_target(GlState *s){
 GlApi *g=&s->gl;
 if(s->contactFbo)return 1;
 s->contactTexture=make_texture(g,s->width,s->height,GL_RGBA16F,GL_RGBA,GL_FLOAT);
 if(!s->contactTexture)return 0;
 g->GenFramebuffers(1,&s->contactFbo);
 if(!s->contactFbo)return 0;
 g->BindFramebuffer(GL_FRAMEBUFFER,s->contactFbo);
 g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,
                         s->contactTexture,0);
 if(g->CheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){
  g->BindFramebuffer(GL_FRAMEBUFFER,0);
  g->DeleteFramebuffers(1,&s->contactFbo);s->contactFbo=0;return 0;
 }
 g->BindFramebuffer(GL_FRAMEBUFFER,0);return 1;
}

static GLuint reflection_program(GlApi *g,const char *fragmentSource){
 GLuint vertex=compile_shader(g,GL_VERTEX_SHADER,present_vertex_shader);
 GLuint fragment=compile_shader(g,GL_FRAGMENT_SHADER,fragmentSource),program=0;
 GLint linked=0;
 if(vertex&&fragment){
  program=g->CreateProgram();
  if(program){
   g->AttachShader(program,vertex);g->AttachShader(program,fragment);g->LinkProgram(program);
   g->GetProgramiv(program,GL_LINK_STATUS,&linked);
   if(!linked){g->DeleteProgram(program);program=0;}
  }
 }
 if(vertex)g->DeleteShader(vertex);
 if(fragment)g->DeleteShader(fragment);
 return program;
}

static int reflection_target(GlState *s,int width,int height,GLuint *texture,GLuint *fbo){
 GlApi *g=&s->gl;
 if(*fbo)return 1;
 if(!*texture)*texture=make_texture(g,width,height,GL_RGBA16F,GL_RGBA,GL_FLOAT);
 if(!*texture)return 0;
 g->GenFramebuffers(1,fbo);if(!*fbo)return 0;
 g->BindFramebuffer(GL_FRAMEBUFFER,*fbo);
 g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,*texture,0);
 if(g->CheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){
  g->DeleteFramebuffers(1,fbo);*fbo=0;g->BindFramebuffer(GL_FRAMEBUFFER,0);return 0;
 }
 g->BindFramebuffer(GL_FRAMEBUFFER,0);return 1;
}

#include "dm1_modern_fsr_gl.inc"

/* Screen-space hits are optional. Missing geometry, unsupported targets and
 * off-screen rays leave the original environment-lit HDR target intact. */
int dm1_modern_gl_apply_reflections_hdr(Dm1ModernGl *backend,
                                        const Dm1ModernScene *scene,
                                        const Dm1ModernCamera *camera,float strength){
 GlState *s;GlApi *g;int halfW,halfH;GLuint input;
 if(!backend||!backend->state||!scene||!camera||!isfinite(strength)||
    scene->floorMaterialId>=DM1_MODERN_MATERIAL_CAPACITY||
    !isfinite(camera->fieldOfViewRadians)||camera->fieldOfViewRadians<=0.1f||
    camera->fieldOfViewRadians>=3.0f)return 0;
 s=(GlState *)backend->state;g=&s->gl;
 if(SDL_GL_GetCurrentContext()!=s->ownerContext||!s->rendered||!s->geometryValid||
    s->reflectionApplied||s->temporalResolved)return 0;
 if(strength<=0.0f)return 1;
 halfW=(s->width+1)/2;halfH=(s->height+1)/2;
 if(!s->reflectionProgram)s->reflectionProgram=reflection_program(g,reflection_fragment_shader);
 if(!s->reflectionCompositeProgram)
  s->reflectionCompositeProgram=reflection_program(g,reflection_composite_shader);
 if(!s->reflectionProgram||!s->reflectionCompositeProgram||
    !reflection_target(s,halfW,halfH,&s->reflectionTrace,&s->reflectionTraceFbo)||
    !reflection_target(s,s->width,s->height,&s->reflectionTexture,&s->reflectionFbo))return 0;
 input=s->contactApplied?s->contactTexture:s->hdr;
 g->BindFramebuffer(GL_FRAMEBUFFER,s->reflectionTraceFbo);
 g->Viewport(0,0,halfW,halfH);g->Disable(GL_DEPTH_TEST);
 g->UseProgram(s->reflectionProgram);
 uniform_integer(g,s->reflectionProgram,"hdrMap",0);
 uniform_integer(g,s->reflectionProgram,"normalMap",1);
 uniform_integer(g,s->reflectionProgram,"depthMap",2);
 uniform_integer(g,s->reflectionProgram,"materialMap",3);
 uniform_integer(g,s->reflectionProgram,"environmentMap",4);
 uniform_integer(g,s->reflectionProgram,"brdfMap",5);
 uniform_integer(g,s->reflectionProgram,"floorMaterial",scene->floorMaterialId);
 uniform1(g,s->reflectionProgram,"tanHalf",tanf(camera->fieldOfViewRadians*0.5f));
 uniform1(g,s->reflectionProgram,"environmentMaxLod",(float)(s->environmentLevels-1));
 uniform1(g,s->reflectionProgram,"strength",fminf(strength,1.0f));
 {
  const Dm1ModernMaterial *floor=&scene->materials[scene->floorMaterialId];
  float metal=fmaxf(0.0f,fminf(1.0f,floor->metallic)),f0[3];
  for(int c=0;c<3;c++)f0[c]=0.04f*(1.0f-metal)+floor->baseColor[c]*metal;
  uniform3(g,s->reflectionProgram,"floorF0",f0);
 }
 uniform2(g,s->reflectionProgram,"forward",cosf(camera->yawRadians),sinf(camera->yawRadians));
 uniform2(g,s->reflectionProgram,"jitter",camera->jitterX,camera->jitterY);
 g->ActiveTexture(GL_TEXTURE0);g->BindTexture(GL_TEXTURE_2D,input);
 g->ActiveTexture(GL_TEXTURE1);g->BindTexture(GL_TEXTURE_2D,s->normal);
 g->ActiveTexture(GL_TEXTURE2);g->BindTexture(GL_TEXTURE_2D,s->depth);
 g->ActiveTexture(GL_TEXTURE3);g->BindTexture(GL_TEXTURE_2D,s->material);
 g->ActiveTexture(GL_TEXTURE4);g->BindTexture(GL_TEXTURE_2D,s->environment);
 g->ActiveTexture(GL_TEXTURE5);g->BindTexture(GL_TEXTURE_2D,s->brdfLut);
 g->BindVertexArray(s->vao);draw_screen(s,2);
 g->BindFramebuffer(GL_FRAMEBUFFER,s->reflectionFbo);
 g->Viewport(0,0,s->width,s->height);g->UseProgram(s->reflectionCompositeProgram);
 uniform_integer(g,s->reflectionCompositeProgram,"hdrMap",0);
 uniform_integer(g,s->reflectionCompositeProgram,"normalMap",1);
 uniform_integer(g,s->reflectionCompositeProgram,"depthMap",2);
 uniform_integer(g,s->reflectionCompositeProgram,"materialMap",3);
 uniform_integer(g,s->reflectionCompositeProgram,"traceMap",4);
 uniform_integer(g,s->reflectionCompositeProgram,"floorMaterial",scene->floorMaterialId);
 g->ActiveTexture(GL_TEXTURE4);g->BindTexture(GL_TEXTURE_2D,s->reflectionTrace);
 draw_screen(s,1);g->BindFramebuffer(GL_FRAMEBUFFER,0);
 s->reflectionApplied=1;return 1;
}

int dm1_modern_gl_apply_contacts_hdr(Dm1ModernGl *backend,
                                      const Dm1ModernScene *scene,
                                      const Dm1ModernCamera *camera){
 GlState *s;GlApi *g;float strength;GLint location;
 if(!backend||!backend->state||!scene||!camera||
    !isfinite(scene->primitiveContactShadowStrength)||
    scene->primitiveCount<0||scene->primitiveCount>DM1_MODERN_PRIMITIVE_CAPACITY||
    camera->fieldOfViewRadians<=0.1f||camera->fieldOfViewRadians>=3.0f)return 0;
 s=(GlState *)backend->state;g=&s->gl;
 if(SDL_GL_GetCurrentContext()!=s->ownerContext||!s->rendered||
    s->contactApplied||s->reflectionApplied||s->temporalResolved)return 0;
 strength=fmaxf(0.0f,fminf(1.0f,scene->primitiveContactShadowStrength));
 if(strength<=0.0f||scene->primitiveCount==0)return 1;
 if(!ensure_contact_target(s))return 0;
 prepare_contact_uniforms(s,scene,camera,strength);
 g->BindFramebuffer(GL_FRAMEBUFFER,s->contactFbo);
 g->Viewport(0,0,s->width,s->height);g->Disable(GL_DEPTH_TEST);
 g->UseProgram(s->presentProgram);
 uniform_integer(g,s->presentProgram,"hdrMap",0);
 uniform_integer(g,s->presentProgram,"normalMap",2);
 uniform_integer(g,s->presentProgram,"depthMap",3);
 uniform_integer(g,s->presentProgram,"materialMap",4);
 uniform_integer(g,s->presentProgram,"contactGround",5);
 uniform_integer(g,s->presentProgram,"contactCount",s->contactCount);
 uniform_integer(g,s->presentProgram,"contactFloorMaterial",s->contactFloorMaterial);
 uniform_integer(g,s->presentProgram,"contactStoneFloor",s->contactStoneFloor);
 uniform_integer(g,s->presentProgram,"linearOnly",1);
 uniform2(g,s->presentProgram,"contactCameraXZ",s->contactCameraX,s->contactCameraZ);
 uniform2(g,s->presentProgram,"contactForward",s->contactForwardX,s->contactForwardZ);
 uniform1(g,s->presentProgram,"contactTanHalf",s->contactTanHalf);
 uniform1(g,s->presentProgram,"contactJitterX",s->contactJitterX);
 uniform1(g,s->presentProgram,"contactJitterY",s->contactJitterY);
 location=g->GetUniformLocation(s->presentProgram,"contactPrimitives[0]");
 if(location>=0)g->Uniform4fv(location,s->contactCount,s->contactData);

 g->ActiveTexture(GL_TEXTURE0);g->BindTexture(GL_TEXTURE_2D,s->hdr);
 g->ActiveTexture(GL_TEXTURE2);g->BindTexture(GL_TEXTURE_2D,s->normal);
 g->ActiveTexture(GL_TEXTURE3);g->BindTexture(GL_TEXTURE_2D,s->depth);
 g->ActiveTexture(GL_TEXTURE4);g->BindTexture(GL_TEXTURE_2D,s->material);
 g->ActiveTexture(GL_TEXTURE5);g->BindTexture(GL_TEXTURE_2D,s->contactGroundTexture);
 g->BindVertexArray(s->vao);draw_screen(s,1);
 g->BindFramebuffer(GL_FRAMEBUFFER,0);
 s->contactCount=0;s->contactApplied=1;return 1;
}

int dm1_modern_gl_present_scene_rgba8(Dm1ModernGl *backend,
                                       const Dm1ModernScene *scene,
                                       const Dm1ModernCamera *camera,
                                       uint8_t *rgba8,int strideBytes,
                                       float exposure,float contactAoStrength){
 GlState *s;int ok;float strength;
 if(!backend||!backend->state||!scene||!camera||
    camera->fieldOfViewRadians<=0.1f||camera->fieldOfViewRadians>=3.0f||
    scene->primitiveCount<0||scene->primitiveCount>DM1_MODERN_PRIMITIVE_CAPACITY)return 0;
 s=(GlState *)backend->state;
 if(!isfinite(scene->primitiveContactShadowStrength))return 0;
 strength=fmaxf(0.0f,fminf(1.0f,scene->primitiveContactShadowStrength));
 /* This bounded path matches CPU contact-before-post only with bloom, blur,
  * and temporal history disabled. Call the ordinary API for other effects. */
 if((s->temporalResolved||s->contactApplied)&&strength>0.0f&&scene->primitiveCount>0)return 0;
 prepare_contact_uniforms(s,scene,camera,strength);
 ok=dm1_modern_gl_present_full_rgba8(backend,rgba8,strideBytes,exposure,
                                       0.0f,0.0f,0.0f,contactAoStrength);
 s->contactCount=0;
 return ok;
}
