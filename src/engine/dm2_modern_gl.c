/* OpenGL 3.3 renderer of the DM2 Modern dungeon view. It owns a hidden
 * window and context, like dm1_modern_gl_adapter.c, and shares the carved
 * stone of DM1 (docs/dm1/modern_carved_stone.md). */
#include "dm2_modern_scene.h"
#include "dm2_modern_bodies.h"
#include "dm1_modern_creature_sculpt.h"
#include "dm1_modern_creature_skin.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>
#include <SDL3/SDL_opengl_glext.h>
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

/* GL 1.1 entry points have no PFNGL names. */
typedef void (APIENTRY Dm2Gl1ii)(GLsizei, GLuint *);
typedef void (APIENTRY Dm2Gl1ci)(GLsizei, const GLuint *);
typedef void (APIENTRY Dm2Gl1eu)(GLenum, GLuint);
typedef void (APIENTRY Dm2Gl1e)(GLenum);
typedef void (APIENTRY Dm2Gl1ee)(GLenum, GLenum);
typedef void (APIENTRY Dm2Gl1b)(GLboolean);
typedef void (APIENTRY Dm2Gl1eei)(GLenum, GLenum, GLint);
typedef void (APIENTRY Dm2Gl1ei)(GLenum, GLint);
typedef void (APIENTRY Dm2Gl1vp)(GLint, GLint, GLsizei, GLsizei);
typedef void (APIENTRY Dm2Gl1da)(GLenum, GLint, GLsizei);
typedef void (APIENTRY Dm2Gl1rp)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *);
typedef void (APIENTRY Dm2Gl1ti)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint,
                                 GLenum, GLenum, const void *);
typedef GLenum (APIENTRY Dm2Gl1ge)(void);

#define DM2_GL_FUNCTIONS(F) \
    F(Dm2Gl1ii *, GenTextures) F(Dm2Gl1ci *, DeleteTextures) \
    F(Dm2Gl1eu *, BindTexture) F(Dm2Gl1ti *, TexImage2D) \
    F(Dm2Gl1eei *, TexParameteri) F(Dm2Gl1ei *, PixelStorei) \
    F(Dm2Gl1e *, Enable) F(Dm2Gl1e *, Disable) F(Dm2Gl1e *, DepthFunc) \
    F(Dm2Gl1ee *, BlendFunc) F(Dm2Gl1b *, DepthMask) \
    F(Dm2Gl1vp *, Viewport) F(Dm2Gl1vp *, Scissor) F(Dm2Gl1da *, DrawArrays) \
    F(Dm2Gl1rp *, ReadPixels) F(Dm2Gl1ge *, GetError) \
    F(PFNGLACTIVETEXTUREPROC, ActiveTexture) \
    F(PFNGLTEXIMAGE3DPROC, TexImage3D) \
    F(PFNGLGENERATEMIPMAPPROC, GenerateMipmap) \
    F(PFNGLCREATESHADERPROC, CreateShader) \
    F(PFNGLSHADERSOURCEPROC, ShaderSource) \
    F(PFNGLCOMPILESHADERPROC, CompileShader) \
    F(PFNGLGETSHADERIVPROC, GetShaderiv) \
    F(PFNGLGETSHADERINFOLOGPROC, GetShaderInfoLog) \
    F(PFNGLDELETESHADERPROC, DeleteShader) \
    F(PFNGLCREATEPROGRAMPROC, CreateProgram) \
    F(PFNGLATTACHSHADERPROC, AttachShader) \
    F(PFNGLLINKPROGRAMPROC, LinkProgram) \
    F(PFNGLGETPROGRAMIVPROC, GetProgramiv) \
    F(PFNGLGETPROGRAMINFOLOGPROC, GetProgramInfoLog) \
    F(PFNGLDELETEPROGRAMPROC, DeleteProgram) \
    F(PFNGLUSEPROGRAMPROC, UseProgram) \
    F(PFNGLGETUNIFORMLOCATIONPROC, GetUniformLocation) \
    F(PFNGLUNIFORM1IPROC, Uniform1i) F(PFNGLUNIFORM1FPROC, Uniform1f) \
    F(PFNGLUNIFORM1IVPROC, Uniform1iv) \
    F(PFNGLUNIFORM3FVPROC, Uniform3fv) F(PFNGLUNIFORM4FVPROC, Uniform4fv) \
    F(PFNGLGENVERTEXARRAYSPROC, GenVertexArrays) \
    F(PFNGLBINDVERTEXARRAYPROC, BindVertexArray) \
    F(PFNGLDELETEVERTEXARRAYSPROC, DeleteVertexArrays) \
    F(PFNGLGENBUFFERSPROC, GenBuffers) F(PFNGLBINDBUFFERPROC, BindBuffer) \
    F(PFNGLBUFFERDATAPROC, BufferData) F(PFNGLDELETEBUFFERSPROC, DeleteBuffers) \
    F(PFNGLENABLEVERTEXATTRIBARRAYPROC, EnableVertexAttribArray) \
    F(PFNGLDISABLEVERTEXATTRIBARRAYPROC, DisableVertexAttribArray) \
    F(PFNGLUNIFORM2FPROC, Uniform2f) \
    F(PFNGLVERTEXATTRIBPOINTERPROC, VertexAttribPointer) \
    F(PFNGLGENFRAMEBUFFERSPROC, GenFramebuffers) \
    F(PFNGLBINDFRAMEBUFFERPROC, BindFramebuffer) \
    F(PFNGLDELETEFRAMEBUFFERSPROC, DeleteFramebuffers) \
    F(PFNGLFRAMEBUFFERTEXTURELAYERPROC, FramebufferTextureLayer) \
    F(PFNGLCHECKFRAMEBUFFERSTATUSPROC, CheckFramebufferStatus) \
    F(PFNGLDRAWBUFFERSPROC, DrawBuffers) \
    F(PFNGLGENRENDERBUFFERSPROC, GenRenderbuffers) \
    F(PFNGLBINDRENDERBUFFERPROC, BindRenderbuffer) \
    F(PFNGLDELETERENDERBUFFERSPROC, DeleteRenderbuffers) \
    F(PFNGLRENDERBUFFERSTORAGEMULTISAMPLEPROC, RenderbufferStorageMultisample) \
    F(PFNGLFRAMEBUFFERRENDERBUFFERPROC, FramebufferRenderbuffer) \
    F(PFNGLBLITFRAMEBUFFERPROC, BlitFramebuffer) \
    F(PFNGLCLEARBUFFERFVPROC, ClearBufferfv)

typedef struct Dm2Gl {
#define DM2_GL_MEMBER(type, name) type name;
    DM2_GL_FUNCTIONS(DM2_GL_MEMBER)
#undef DM2_GL_MEMBER
} Dm2Gl;

typedef struct Dm2Vertex {
    float at[3], flat[3], normal[3], across[3], along[3];
    float uv[2], local[2], corners[4];
    float kind;
    uint8_t paint[4]; /* half its own color, then 0 for none or 255 for metal */
} Dm2Vertex;

enum { DM2_SKINS_KEPT = 10, DM2_ITEM_SKINS_KEPT = 16, DM2_MASKS = 96 };
enum { DM2_STONE_SIDE = 1024, DM2_STONE_KINDS = 4, DM2_STONE_BANDS = 16,
       DM2_TEXTURES = 384, DM2_VERTEX_LIMIT = 500000 };

typedef struct Dm2Texture {
    GLuint name;
    uint64_t key;
    uint32_t used;
} Dm2Texture;

static struct {
    SDL_Window *window;
    SDL_GLContext context;
    int unavailable;
    Dm2Gl gl;
    GLuint stone, stoneProgram, spriteProgram, meshProgram, vao, vbo, meshVbo;
    GLuint craftVbo, rainProgram, rainVao, shadeProgram, voidProgram;
    GLuint skins[DM2_BODY_FILES][2];
    uint32_t skin_used[DM2_BODY_FILES], skin_clock;
    GLuint itemSkins[DM2_ITEM_FILES][2];
    uint32_t item_used[DM2_ITEM_FILES];
    DM2_ModernMeshVertex *mesh;
    GLuint sampleFbo, sampleColor, sampleDepth, fbo, color;
    int width, height;
    /* The targets of the other picture, the view or its sides. */
    struct { GLuint names[5]; int size[2], sides; } spare;
    /* The stone and the still figures of a view that has not changed, and a
     * smaller picture for a view on its way. See keep_still and draw_scene. */
    struct { GLuint fbo, color, depth, rough, rough_color; int width, height;
             uint64_t seen, held; } still;
    int sixteen; /* the scene's, for the geometry */
    DM2_ModernBody masks[DM2_MASKS]; /* on the battlements */
    int mask_count;
    uint32_t built; /* counts the calls of build_geometry */
    int style; /* style of the baked stone, plus one */
    uint32_t frame;
    Dm2Texture textures[DM2_TEXTURES];
    Dm2Vertex *vertices;
    int count, capacity, limit, failed;
} s_dm2gl;

/* ---- Shaders ---- */

static const char s_bakeVertex[] =
    "#version 330 core\n"
    "void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);"
    "gl_Position=vec4(p*2.0-1.0,0,1);}\n";

static const char s_bakeFragment[] =
    "#version 330 core\n#define carve dm1Carve\n#define main dm1Main\n"
#include "dm1_modern_stone_gl.inc"
    "#undef carve\n#undef main\n"
#include "dm2_modern_stone_gl.inc"
    ;

/* Squares are numbered from the left and from two rows behind. */
#define DM2_LIGHT_GLSL \
    "bool open(ivec2 c){if(c.x<0||c.x>20||c.y<0||c.y>7)return false;\n" \
    " return (grid[c.y]&(1<<c.x))!=0;}\n" \
    "float seen(vec2 from,vec2 to){vec2 p=from+vec2(10.5,2.5),d=to-from;\n" \
    " ivec2 c=ivec2(floor(p)),way=ivec2(d.x<0.0?-1:1,d.y<0.0?-1:1);\n" \
    " vec2 inv=1.0/max(abs(d),vec2(0.00001));\n" \
    " vec2 next=vec2(way.x>0?float(c.x+1)-p.x:p.x-float(c.x),\n" \
    "  way.y>0?float(c.y+1)-p.y:p.y-float(c.y))*inv;\n" \
    " for(int i=0;i<28;i++){if(min(next.x,next.y)>=1.0)return 1.0;\n" \
    "  if(next.x<next.y){next.x+=inv.x;c.x+=way.x;}else{next.y+=inv.y;c.y+=way.y;}\n" \
    "  if(!open(c))return 0.0;}\n" \
    " return 1.0;}\n" \
    "vec3 tone(vec3 c){c=c*(2.51*c+0.03)/(c*(2.43*c+0.59)+0.14);return pow(clamp(c,0.0,1.0),vec3(1.0/2.2));}\n" \
    "const vec3 zenith=vec3(0.80,0.92,1.10);\n" \
    "uniform vec4 lamps[8];uniform vec3 lampTones[8];uniform int lampCount;\n" \
    /* A fire reaches two and a half squares, but not through walls. */ \
    "vec3 lamplight(vec3 at,vec3 n,vec2 ground){vec3 sum=vec3(0);\n" \
    " for(int i=0;i<lampCount;i++){vec3 to=lamps[i].xyz-at;float d2=dot(to,to);\n" \
    "  if(d2>6.25)continue;float reach=1.0-d2/6.25,wrap=clamp((dot(n,to)/sqrt(d2)+0.15)/1.15,0.0,1.0);\n" \
    /* The bowl and the stem under a fire glow evenly. */ \
    "  if(to.y>0.0)wrap=mix(0.20,wrap,smoothstep(0.16,0.30,length(to.xz)));\n" \
    "  if(wrap>0.0)sum+=lampTones[i]*(lamps[i].w*wrap*reach*reach/(0.10+1.6*d2)*seen(lamps[i].xz,ground));}\n" \
    " return sum;}\n"

/* cam is the place of the party in the scene and the sine and cosine of its
 * turn to the right. It is 0, 0, 0, 1 except on the way between two squares. */
#define DM2_CAMERA_GLSL \
    "uniform vec4 cam;uniform float mist,whole;\n" \
    /* Haze takes the color of the distance. Mist hides all that is five \
     * squares away, and first what is low. */ \
    "vec3 distant(vec3 c,vec3 fog,float far,float high,float thin){\n" \
    " c=mix(c,fog,0.6*(1.0-exp(-max(far-2.0,0.0)*thin)));\n" \
    " return mix(c,fog,mist*smoothstep(2.0,5.6,far+0.7*(1.0-smoothstep(-0.5,0.15,high))));}\n" \
    "vec3 seen_from(vec3 at){vec2 p=at.xz-cam.xy;\n" \
    " return vec3(p.x*cam.w-p.y*cam.z,at.y,p.x*cam.z+p.y*cam.w);}\n" \
    "vec3 carried(vec3 p){return vec3(cam.x+p.x*cam.w+p.z*cam.z,p.y,cam.y+p.z*cam.w-p.x*cam.z);}\n" \
    /* The eye is behind the party. While it swings round it can be in the rock
     * or in the next room, so leave out all that is nearer than the party's
     * own square. What stands out from the walls is inside the square, so the
     * more the eye has swung, the smaller the square for that. */ \
    "bool hidden(vec3 at,float back,float out_of){if(whole>0.0||cam.xz==vec2(0))return false;\n" \
    " float half_=0.5-out_of*smoothstep(0.0,0.45,abs(cam.z));\n" \
    " vec2 e=carried(vec3(0,0,-back)).xz,d=at.xz-e;d+=vec2(equal(d,vec2(0)))*1e-5;\n" \
    " vec2 a=(cam.xy-half_-e)/d,b=(cam.xy+half_-e)/d,lo=min(a,b),hi=max(a,b);\n" \
    " float in_=max(lo.x,lo.y),out_=min(hi.x,hi.y);\n" \
    " if(in_>out_)in_=dot(cam.xy-e,d)/dot(d,d);return in_>0.998;}\n"

static const char s_stoneVertex[] =
    "#version 330 core\n"
    "layout(location=0) in vec3 at;layout(location=1) in vec3 normal;\n"
    "layout(location=2) in vec3 across;layout(location=3) in vec3 along;\n"
    "layout(location=4) in vec2 uv;layout(location=5) in vec2 local;\n"
    "layout(location=6) in vec4 corners;layout(location=7) in float kind;\n"
    "layout(location=8) in vec3 level;layout(location=9) in vec4 paint;\n"
    "uniform vec4 lens,frame;uniform float eye;\n"
    DM2_CAMERA_GLSL
    "out vec3 vAt,vLevel,vNormal,vAcross,vAlong;out vec2 vUv,vLocal;\n"
    "flat out vec4 vCorners,vPaint;flat out int vKind;\n"
    "void main(){vAt=at;vLevel=level;vUv=uv;vLocal=local;vNormal=normal;vAcross=across;\n"
    " vAlong=along;vCorners=corners;vKind=int(kind+0.5);vPaint=paint;\n"
    " vec3 p=seen_from(at);float z=p.z+eye;\n"
    /* lens: focal length, centre column, horizon row, near plane. */
    " gl_Position=vec4((lens.x*p.x+(lens.y-frame.x)*z)/frame.z,\n"
    "  (lens.x*p.y-(lens.z-frame.y)*z)/frame.w,z-2.0*lens.w,z);}\n";

static const char s_stoneFragment[] =
    "#version 330 core\n"
    "in vec3 vAt,vLevel,vNormal,vAcross,vAlong;in vec2 vUv,vLocal;\n"
    "flat in vec4 vCorners,vPaint;flat in int vKind;\n"
    "out vec4 color;\n"
    "uniform sampler2DArray stoneMaps;uniform vec2 cameraXZ;\n"
    "uniform float eye,light,sky,hedge,roof,old,loose;uniform vec3 tint[3];uniform vec3 fog;\n"
    "uniform int grid[8];uniform vec4 blobs[48];uniform int blobCount;\n"
#include "dm1_modern_stone_shade_gl.inc"
    DM2_LIGHT_GLSL
    DM2_CAMERA_GLSL
    /* As stoneTrace, with more steps where the relief is close. */
    "vec2 trace(vec2 uv,vec2 into,float layer,float level,float far,out float top){\n"
    " int steps=far<1.8?28:far<3.0?16:9;float before=0.0,last=0.0;\n"
    " for(int i=0;i<=steps;i++){float d=float(i)/float(steps);\n"
    "  float gap=d-(1.0-stoneHeight(uv+into*d,layer,level));\n"
    "  if(gap>=0.0){if(i>0)d=mix(last,d,clamp(-before/(gap-before+0.00001),0.0,1.0));\n"
    "   top=1.0-d;return uv+into*d;}\n"
    "  before=gap;last=d;}\n"
    " top=0.0;return uv+into;}\n"
    "float corner(float d,float solid){return max(0.0,1.0-max(solid,0.0)*0.55*exp(-d*7.0));}\n"
    /* Leaves and blades: an outline, a rib and light that shines through. */
    "void foliage(){float x=abs(vLocal.x),y=vLocal.y,shape=vKind==5?sin(3.1416*pow(y,0.75)):1.0-y;\n"
    " if(x>shape)discard;float far=seen_from(vAt).z+eye;vec3 n=normalize(vNormal),toward=normalize(carried(vec3(0,0,-eye))-vAt);\n"
    " if(dot(n,toward)<0.0)n=-n;\n"
    " vec3 base=(vPaint.a>0.5?vPaint.rgb*2.0:tint[vKind==5?0:1])*(vKind==5?0.22:0.12)*mix(0.55,1.35,vCorners.x);\n"
    " base*=mix(vec3(0.85,1.0,0.8),vec3(1.25,1.08,0.7),fract(vCorners.x*5.3));\n"
    " if(vKind==5)base*=1.0+0.55*(1.0-smoothstep(0.0,0.14,x))-0.25*smoothstep(0.3,1.0,x/max(shape,0.01));\n"
    /* In the mist the young leaves are yellow and the old ones behind green. */
    /* The Amiga and FM Towns editions have bright green leaves with blue in them. */
    " if(vKind==5&&old>0.0)base*=mist>0.0&&vCorners.z>-0.5?vec3(0.26,1.25,1.65):vec3(0.45,1.45,1.25);else if(vKind==5&&mist>0.0)base*=mix(vec3(0.30,0.95,0.55),vec3(1.0),smoothstep(0.08,0.30,vCorners.y));\n"
    /* The clover of those editions has more blue than the hedges, and on the PC
     * the undergrowth has pale dead leaves. */
    " if(vKind==5&&vCorners.w<-0.5)base*=old<0.5?vec3(0.62,0.66,2.2):mist>0.0?vec3(0.45,1.05,0.95):vec3(1.0,2.5,3.2);\n"
    /* Leaves in those editions are a dark blue-green at night. */
    " if(vKind==5&&old>0.0&&sky>0.0&&vCorners.w>-0.5)base*=mix(vCorners.z<-0.5?vec3(0.30,0.42,0.75):vec3(0.45,0.85,1.40),vec3(1.0),smoothstep(0.05,0.11,sky));\n"
    " if(vKind!=5)base*=0.45+0.9*y;\n"
    " vec3 to=carried(vec3(0.16,0.02,0.10))-vAt;float d2=dot(to,to);vec3 l=to/sqrt(d2);\n"
    " float lit=seen(carried(vec3(0.16,0.02,0.10)).xz,vLevel.xz)*(0.35+0.65*max(dot(n,l),0.0))/(0.45+0.80*d2);\n"
    " vec3 c=base*vec3(1.0,0.72,0.47)*1.2*light*lit*vCorners.y+base*0.05*light;\n"
    " c+=base*zenith*sky*(0.55+0.60*max(n.y,0.0)+0.35*max(-n.z,0.0))*vCorners.y*2.2;\n"
    " if(old>0.0&&vKind==5&&vPaint.a>0.5)c*=mist>0.0?vec3(1.0):vec3(1.3,1.85,0.95);\n"
    " else c*=vCorners.z<-0.5&&old>0.0?mix(1.0,1.6,smoothstep(1.4,3.6,far)):mix(1.0,0.28,(1.0-mist)*smoothstep(1.9,5.2,far));\n"
    /* The ground under the mist is a deep green. */
    " if(vKind==6&&mist>0.0)c*=vec3(0.50,0.50,0.30);c=distant(c,fog,far,vAt.y,0.13);color=vec4(tone(c),1);}\n"
    "void main(){if(vAt.y>-0.49&&hidden(vAt,eye,vKind==2?0.0:vPaint.a>0.0?0.25:0.14))discard;if(vKind>=5){foliage();return;}\n"
    " float layer=float(vKind*2),far=seen_from(vAt).z+eye;vec3 toward=normalize(carried(vec3(0,0,-eye))-vAt);\n"
    " vec3 level=normalize(vNormal);vec3 side=normalize(vAcross-level*dot(vAcross,level));\n"
    " vec3 up=cross(level,side);if(dot(up,vAlong)<0.0)up=-up;\n"
    " vec2 at=vUv;if(vKind==4){at=vUv*vec2(0.35,3.0);layer=6.0;}\n"
    " vec2 gx=dFdx(at),gy=dFdy(at);\n"
    " float facing=dot(toward,level),fade=1.0-smoothstep(4.0,8.0,far),top=1.0;\n"
    " vec2 into=-vec2(dot(toward,side),dot(toward,up))*\n"
    "  (0.75*stoneDepth/stoneTile*fade*smoothstep(0.08,0.34,facing))/max(facing,0.16);\n"
    " bool metal=vPaint.a>0.9,worn=vPaint.a>0.3&&vPaint.a<0.4;\n"
    " bool cloth=vPaint.a>0.41&&vPaint.a<0.47,mail=vPaint.a>0.53&&vPaint.a<0.6;\n"
    /* The rest is too smooth to shade itself. */
    " bool even=vKind==4||metal||worn||cloth||mail;\n"
    " vec2 uv=even?at:trace(at,into,layer,stoneLevel(gx,gy),far,top);\n"
    " vec4 skin=textureGrad(stoneMaps,vec3(uv,layer),gx,gy);\n"
    " vec4 form=textureGrad(stoneMaps,vec3(uv,layer+1.0),gx,gy);\n"
    " form.xy=form.xy*2.0-1.0;\n"
    " float close=1.0-smoothstep(1.4,3.4,far);\n"
    " if(close>0.0){vec2 q=uv.yx*5.0+vec2(0.37,0.11);\n"
    "  vec4 a=textureGrad(stoneMaps,vec3(q,6.0),gx.yx*5.0,gy.yx*5.0);\n"
    "  vec4 b=textureGrad(stoneMaps,vec3(q,7.0),gx.yx*5.0,gy.yx*5.0);\n"
    "  form.xy+=(b.yx*2.0-1.0)*0.5*close;form.w*=mix(1.0,b.w,0.5*close);\n"
    "  skin.rgb*=mix(vec3(1),clamp(a.rgb/0.80,0.5,1.3),0.6*close);}\n"
    /* Metal and water are smoother than any stone. */
    " if(metal){form.xy*=0.22;form.zw=vec2(0.3,mix(1.0,form.w,0.3));skin.rgb=mix(vec3(0.86),skin.rgb,0.35);}\n"
    " if(worn){form.xy*=0.35;form.z=max(form.z,0.72);form.w=mix(1.0,form.w,0.4);skin.rgb=mix(vec3(0.94),skin.rgb,0.45);}\n"
    /* Threads that go over and under, and rows of linked rings. */
    " if(cloth){vec2 q=vUv*vec2(900.0);vec2 w=sin(q);float over=sign(w.x*w.y),fine=1.0-smoothstep(1.4,2.4,far);\n"
    "  form=vec4(form.xy*0.25+fine*0.16*vec2(cos(q.x),cos(q.y))*vec2(over>0.0?1.0:0.2,over>0.0?0.2:1.0),1.0,1.0-0.25*fine*(1.0-abs(w.x*w.y)));\n"
    "  skin.rgb=mix(vec3(0.9),skin.rgb,0.35);}\n"
    " if(mail){vec2 q=vUv*vec2(105.0,120.0);q.x+=0.5*mod(floor(q.y),2.0);vec2 c=fract(q)-0.5;float r=length(c);\n"
    "  float wire=1.0-smoothstep(0.10,0.20,abs(r-0.36)),fine=1.0-smoothstep(2.2,4.5,far);\n"
    "  form=vec4(fine*0.75*c/max(r,0.05)*clamp((r-0.36)*6.0,-1.0,1.0),0.35,mix(0.62,0.16+0.84*wire,fine));skin.rgb=vec3(mix(0.62,0.12+0.80*wire,fine));}\n"
    " vec3 n=normalize(side*form.x+up*form.y+level*sqrt(max(0.05,1.0-dot(form.xy,form.xy))));\n"
    " vec3 albedo=pow(skin.rgb,vec3(2.2))*(vPaint.a>0.0?vPaint.rgb*2.0:vKind==4?(old>0.0?vec3(0.95,0.24,0.065):vec3(2.3,1.0,0.26)):tint[vKind==3?0:vKind]*(vKind==3?1.25:hedge>0.0&&vKind==0?0.22:1.0));\n"
    " if(vKind==1&&hedge>0.0&&mist>0.0)albedo*=vec3(0.45,0.45,0.27);\n"
    /* The night of those editions is blue: brown turns purple and stone blue-gray. */
    " if(old>0.0&&sky>0.0&&(hedge>0.0||mist>0.0))albedo*=mix(vec3(0.46,0.50,0.95),vec3(1.0),smoothstep(0.05,0.11,sky));\n"
    /* Boulders redden with the rock of the cave as the light sinks. */
    " if(old>0.0&&vKind==3&&vCorners.x>-0.5&&vPaint.a>0.0&&vPaint.g<0.5*vPaint.r&&vPaint.b<0.1*vPaint.r){\n"
    "  float fall=1.0-min(1.0,light/0.55);albedo.g*=1.0+fall*(1.3-2.0*fall);albedo.b*=1.0-0.66*fall*fall;}\n"
    /* Dark where surfaces meet. */
    " float ao=corner(vLocal.x,vCorners.x)*corner(1.0-vLocal.x,vCorners.y)*\n"
    "  corner(vLocal.y,min(vCorners.z,1.0))*corner(1.0-vLocal.y,vCorners.w);\n"
    " if(vKind==1)for(int i=0;i<blobCount;i++){\n"
    "  float d=length((vAt.xz-blobs[i].xy)*vec2(1.0,1.5))/blobs[i].z;\n"
    "  ao*=1.0-blobs[i].w*exp(-d*d*2.2);}\n"
    " ao*=form.w;if(worn)ao*=0.35+0.65*facing;\n"
    /* The torch is held up at the party's right. */
    " vec3 lamp=carried(vec3(0.16,0.02,0.10)),to=lamp-vAt;float d2=dot(to,to);vec3 l=to/sqrt(d2);\n"
    " float lit=0.0;for(int i=0;i<4;i++){float a=float(i)*1.5708+0.6;\n"
    "  lit+=0.25*seen(lamp.xz+vec2(cos(a),sin(a))*0.05,vLevel.xz);}\n"
    /* A ball that floats in the party's own square is between the eye and the
     * torch, so its light comes from a little behind. */
    " if(loose>0.0&&vAt.y>-0.25&&seen_from(vAt).z<0.25){\n"
    "  to=carried(vec3(0.16,0.10,-0.45))-vAt;d2=dot(to,to);l=to/sqrt(d2);}\n"
    " vec3 local=vec3(dot(l,side),dot(l,up),dot(l,level));\n"
    " if(!even&&local.z>0.0&&fade>0.0)lit*=mix(1.0,0.15+0.85*stoneShadow(uv,top,local,layer,stoneLevel(gx,gy)),fade);\n"
    " float falloff=1.0/(0.45+0.80*d2);\n"
    " vec3 h=normalize(l+toward);float rough=form.z,gloss=mix(60.0,8.0,rough);\n"
    " float spec=pow(max(dot(n,h),0.0),gloss)*(1.0-rough)*0.35;\n"
    " vec3 shine=vec3(1);if(metal){shine=vPaint.rgb*2.0;spec=pow(max(dot(n,h),0.0),28.0)*3.0;\n"
    /* Metal mirrors the lit floor and the dark above it. */
    "  vec3 r=reflect(-toward,n);albedo*=0.35+0.9*smoothstep(0.35,-0.6,r.y);}\n"
    " float wrap=clamp((dot(n,l)+0.12)/1.12,0.0,1.0);\n"
    " vec3 fire=vec3(1.0,0.72,0.47)*0.80*light;\n"
    " vec3 result=albedo*fire*wrap*lit*falloff+fire*shine*spec*lit*falloff*0.4;\n"
    /* Light that has bounced once, and a cold rest from nowhere. */
    " result+=albedo*fire*0.11*ao/(1.0+0.30*d2);\n"
    " result+=albedo*(vec3(0.022,0.026,0.032)*(0.6+0.4*light)+zenith*sky*(0.45+0.65*max(n.y,0.0)+0.35*max(-n.z,0.0)))*ao;\n"
    " result+=albedo*lamplight(vAt,n,vLevel.xz);\n"
    " result*=mix(0.55,1.0,ao);\n"
    " if(vPaint.a>0.2&&vPaint.a<0.3)result+=vPaint.rgb*0.9*min(0.12+1.7*light,1.0)*mix(1.0,0.16,smoothstep(1.7,4.9,seen_from(vAt).z+eye));\n"
    /* Little light gets into an alcove. */
    " result*=mix(1.0,0.62,smoothstep(1.05,1.4,vCorners.y))*mix(1.0,0.14,smoothstep(1.5,2.1,vCorners.y));\n"
    /* A door out of doors is half as bright two squares away. */
    " if(vCorners.z>1.2){float ahead=seen_from(vAt).z;\n"
    "  result*=ahead<2.0?mix(1.0,0.50,clamp(ahead-1.0,0.0,1.0)):mix(0.50,0.16,clamp(ahead-2.0,0.0,1.0));}\n"
    /* Shafts above and below fade into the dark. */
    " result*=exp(-7.0*max(0.0,max(vLevel.y-0.18,-0.50-vLevel.y)));\n"
    /* The battlements are lost in the dark, though there is a sky. */
    " result*=mix(1.0,vPaint.a>0.0?max(roof,0.35):roof,smoothstep(1.0,4.2,far));\n"
    /* On the PC the walls of the battlements are bright when they are near. */
    " if(old<0.5&&roof<1.0&&sky>0.0&&(vKind==0||vKind==3))result*=mix(1.75,1.15,smoothstep(1.7,2.8,far));\n"
    /* The vines sink into the dark behind the near ones. */
    " if(old>0.0&&hedge>0.0&&vKind==3&&vPaint.a>0.0)result*=mix(1.0,0.42,smoothstep(1.6,4.5,far));\n"
    /* In sixteen colors only the walls grow dark with distance, not what
     * stands before them, and the mist does not cover it either. */
    " if(vCorners.x<-0.5)result*=mix(1.0,sky>0.0?2.6:mix(0.5,2.6,smoothstep(0.12,0.40,light)),smoothstep(1.4,3.6,far));\n"
    " result=mix(result,distant(result,fog,far,vAt.y,0.16),vCorners.x<-0.5?0.45:1.0);\n"
    " color=vec4(tone(result),1.0);}\n";

/* Creatures and items stand in the same light as the stone. */
static const char s_meshVertex[] =
    "#version 330 core\n"
    "layout(location=0) in vec3 at;layout(location=1) in vec3 normal;\n"
    "layout(location=2) in vec2 uv;layout(location=3) in vec3 color;\n"
    "layout(location=4) in vec3 surface;\n"
    "uniform vec4 lens,frame;uniform float eye;\n"
    DM2_CAMERA_GLSL
    "out vec3 vAt,vNormal,vColor,vSurface;out vec2 vUv;\n"
    "void main(){vAt=at;vNormal=normal;vUv=uv;vColor=color;vSurface=surface;\n"
    " vec3 p=seen_from(at);float z=p.z+eye;\n"
    " gl_Position=vec4((lens.x*p.x+(lens.y-frame.x)*z)/frame.z,\n"
    "  (lens.x*p.y-(lens.z-frame.y)*z)/frame.w,z-2.0*lens.w,z);}\n";

static const char s_meshFragment[] =
    "#version 330 core\n"
    "in vec3 vAt,vNormal,vColor,vSurface;in vec2 vUv;out vec4 color;\n"
    "uniform float eye,light,sky,gone,roof,old,asleep;uniform vec3 fog;uniform int grid[8],skinned;\n"
    "uniform vec2 stand;uniform sampler2D skin,form;uniform vec3 tint,bounce;\n"
    DM2_LIGHT_GLSL
    DM2_CAMERA_GLSL
    /* Turns a normal by the slopes of a relief map. */
    "vec3 carve(vec3 n,vec2 slopes){vec3 px=dFdx(vAt),py=dFdy(vAt);vec2 ux=dFdx(vUv),uy=dFdy(vUv);\n"
    " float det=ux.x*uy.y-ux.y*uy.x;if(abs(det)<1e-14)return n;\n"
    " vec3 t=(px*uy.y-py*ux.y)/det,b=(py*ux.x-px*uy.x)/det;t-=n*dot(n,t);if(dot(t,t)<1e-12)return n;\n"
    " t=normalize(t);vec3 e=cross(n,t);if(dot(e,b)<0.0)e=-e;\n"
    " vec2 s=slopes*2.0-254.0/255.0;return normalize(t*s.x+e*s.y+n*sqrt(max(0.04,1.0-dot(s,s))));}\n"
    "void main(){if(hidden(vAt,eye,0.0))discard;vec3 toward=normalize(carried(vec3(0,0,-eye))-vAt),n=normalize(vNormal);\n"
    " vec3 albedo=vColor;float rough=clamp(vSurface.x,0.08,1.0),metal=vSurface.y,glow=vSurface.z,ao=1.0;\n"
    /* A creature that appears out of nothing comes in specks. */
    " if(gone>0.0){vec2 speck=floor(vUv*300.0);\n"
    "  if(fract(sin(dot(speck,vec2(12.9898,78.233)))*43758.5453)<gone)discard;}\n"
    " if(skinned==1){vec4 c=texture(skin,vUv),d=texture(form,vUv);if(c.a<0.02)discard;\n"
    "  albedo=pow(c.rgb,vec3(2.2));rough=max(c.a,0.12);metal=0.0;ao=d.b;glow=d.a*1.6;n=carve(n,d.rg);\n"
    "  if(asleep>0.0){albedo*=1.0-0.93*asleep*min(2.0*glow,1.0);glow*=1.0-asleep;}}\n"
    /* The maps of an item correct the colors of its corners. */
    " if(skinned==2){if(dot(n,toward)<0.0)n=-n;vec4 c=texture(skin,vUv);\n"
    "  albedo*=4.0*c.rgb*c.rgb;rough=clamp(rough+c.a-127.0/255.0,0.2,1.0);n=carve(n,texture(form,vUv).rg);}\n"
    " if(dot(n,toward)<0.0&&skinned!=1)n=-n;\n"
    /* A negative tint makes a statue of the creature. */
    " if(tint.x<0.0){albedo=-tint*(0.22+0.95*sqrt(dot(albedo,vec3(0.3,0.5,0.2))));rough=1.0;glow=0.0;}else albedo*=tint;\n"
    " vec3 lamp=carried(vec3(0.16,0.02,0.10)),to=lamp-vAt;float d2=dot(to,to);vec3 l=to/sqrt(d2);\n"
    /* The square where the body stands is lit or not as a whole. */
    " float lit=0.0;for(int i=0;i<4;i++){float a=float(i)*1.5708+0.6;\n"
    "  lit+=0.25*seen(lamp.xz+vec2(cos(a),sin(a))*0.05,mix(vAt.xz,stand,0.5));}\n"
    " float falloff=1.0/(0.45+0.80*d2);vec3 h=normalize(l+toward);\n"
    " float nl=max(dot(n,l),0.0),nv=max(dot(n,toward),0.05),nh=max(dot(n,h),0.0);\n"
    " float a2=rough*rough;a2*=a2;float q=nh*nh*(a2-1.0)+1.0;\n"
    " float k=0.5*rough*rough,shape=min(a2/(4.0*q*q),12.0)/((nl*(1.0-k)+k)*(nv*(1.0-k)+k)+0.02);\n"
    " vec3 f0=mix(vec3(0.04),albedo,metal);\n"
    " vec3 f=f0+(1.0-f0)*pow(1.0-max(dot(h,toward),0.0),5.0);\n"
    " vec3 fire=vec3(1.0,0.72,0.47)*light;\n"
    " float wrap=clamp((dot(n,l)+0.18)/1.18,0.0,1.0);\n"
    " vec3 result=(albedo*(1.0-metal)*wrap*1.15+f*shape*nl*0.8)*fire*lit*falloff;\n"
    " vec3 r=reflect(-toward,n);float floorward=smoothstep(0.5,-0.6,r.y);\n"
    " vec3 around=albedo*(1.0-metal)+f0*mix(0.6,2.2,floorward)*(1.0-0.6*rough);\n"
    " result+=around*bounce*fire*0.14*ao/(1.0+0.30*d2)*mix(0.7,1.2,n.y*0.5+0.5);\n"
    /* The daylight on bodies is stronger than on the ground, or they are
     * dark shapes in the distance. */
    " result+=around*(bounce*vec3(0.022,0.026,0.032)*(0.6+0.4*light)+1.9*zenith*sky*(0.45+0.65*max(n.y,0.0)+0.35*max(-n.z,0.0)))*ao;\n"
    " result+=around*lamplight(vAt,n,mix(vAt.xz,stand,0.5));\n"
    " result*=mix(0.6,1.0,ao);\n"
    /* The weak glow of a drink is light that it gathers, so it needs some. */
    " result+=albedo*glow*(skinned!=1&&glow<0.11?min(1.2*light,1.0):1.0);\n"
    " float far=seen_from(vAt).z+eye;result*=mix(1.0,roof,smoothstep(1.0,4.2,far))*(old>0.0?mix(1.0,2.6,smoothstep(1.4,3.6,far)):1.0);result=distant(result,fog,far*(old>0.0?0.45:1.0),vAt.y,0.16);\n"
    " color=vec4(tone(result),1.0);}\n";

/* Rain falls through the squares ahead. Every fifth drop is a splash instead. */
static const char s_rainVertex[] =
    "#version 330 core\n"
    "uniform vec4 lens,frame;uniform float eye,seconds,slant,wide,ground;\n"
    "out vec2 vAt;flat out float vSplash,vFade;\n"
    "float hash(float n){return fract(sin(n*12.9898)*43758.5453);}\n"
    "void main(){int drop=gl_VertexID/6,c=gl_VertexID%6;\n"
    " vec2 p=vec2(c==1||c==2||c==4?1.0:0.0,c==2||c==4||c==5?1.0:0.0);\n"
    " float n=float(drop),speed=2.9+0.8*hash(n+0.3),tall=1.6;\n"
    " float fall=hash(n+0.7)+seconds*speed/tall,turn=floor(fall);fall-=turn;\n"
    " float a=hash(n+turn*0.37),b=hash(n*1.7+turn*0.61+0.5);\n"
    /* More of them close by, so it also rains in front of a near hedge. */
    " float z=-1.05+7.0*pow(b,1.5),x=(a*2.0-1.0)*wide*(z+eye);vec3 at;\n"
    " vSplash=drop%5==4?1.0:0.0;vAt=p*2.0-1.0;\n"
    " if(vSplash>0.0){float size=0.006+0.028*fall;vFade=1.0-fall;\n"
    "  at=vec3(x+vAt.x*size,ground+0.003,z+vAt.y*size);}\n"
    " else{vec3 way=vec3(slant*0.30,-1.0,0.0);float size=0.0024+0.0011*(z+eye);\n"
    "  vFade=0.55+0.45*hash(n+0.9);\n"
    "  at=vec3(x,ground+tall,z)+way*(fall*tall+p.y*0.075)+vec3(slant*-0.24+vAt.x*size,0,0);\n"
    "  if(at.y<ground)vFade=0.0;}\n"
    " float w=at.z+eye;\n"
    " gl_Position=vec4((lens.x*at.x+(lens.y-frame.x)*w)/frame.z,\n"
    "  (lens.x*at.y-(lens.z-frame.y)*w)/frame.w,w-2.0*lens.w,w);}\n";

static const char s_rainFragment[] =
    "#version 330 core\n"
    "in vec2 vAt;flat in float vSplash,vFade;uniform vec3 tone;out vec4 color;\n"
    "void main(){float r=length(vAt),a=vSplash>0.0\n"
    "  ?smoothstep(1.0,0.85,r)*smoothstep(0.55,0.80,r)*0.85\n"
    "  :(1.0-abs(vAt.x))*(1.0-vAt.y*vAt.y)*0.95;\n"
    " color=vec4(tone,a*vFade);if(color.a<0.01)discard;}\n";

/* The shadow under a creature, as the blobs of the stone. The ground of the
 * caves goes up and down, so it lies a little nearer to the eye. */
static const char s_shadeVertex[] =
    "#version 330 core\n"
    "uniform vec4 lens,frame,shades[32];uniform float eye,ground;\n"
    DM2_CAMERA_GLSL
    "out vec2 vAt;flat out float vStrength;\n"
    "void main(){vec4 s=shades[gl_VertexID/6];int c=gl_VertexID%6;\n"
    " vAt=1.6*(2.0*vec2(c==1||c==2||c==4?1.0:0.0,c==2||c==4||c==5?1.0:0.0)-1.0);\n"
    " vStrength=s.w;\n"
    " vec3 p=seen_from(vec3(s.x+vAt.x*s.z,ground,s.y+vAt.y*s.z/1.5));float z=p.z+eye;\n"
    " gl_Position=vec4((lens.x*p.x+(lens.y-frame.x)*z)/frame.z,\n"
    "  (lens.x*p.y-(lens.z-frame.y)*z)/frame.w,z-2.0*lens.w,z);\n"
    " float closer=max(z-0.06,lens.w);gl_Position.z=(closer-2.0*lens.w)/closer*z;}\n";

static const char s_shadeFragment[] =
    "#version 330 core\n"
    "in vec2 vAt;flat in float vStrength;out vec4 color;\n"
    "void main(){float a=vStrength*exp(-dot(vAt,vAt)*2.2);\n"
    /* The stone is lit in linear light, and here it is finished. */
    " color=vec4(0,0,0,1.0-pow(1.0-0.50*a,1.0/2.2));}\n";

#include "dm2_modern_sky_gl.inc"
#include "dm2_modern_outland_gl.inc"
#include "dm2_modern_void_gl.inc"

static const char s_spriteVertex[] =
    "#version 330 core\n"
    "uniform vec4 place,lens,frame,part;uniform float z,eye,pan;uniform int flip,lies;uniform vec2 side;\n"
    DM2_CAMERA_GLSL
    "noperspective out vec2 uv;out vec3 vStands;\n"
    "void main(){vec2 p=vec2(gl_VertexID&1,gl_VertexID>>1);\n"
    /* 24 strips follow the perspective of a picture that lies down. */
    " if(lies==1)p=vec2(float(gl_VertexID>>1)/24.0,gl_VertexID&1);\n"
    " if(lies==2)p=vec2(gl_VertexID&1,float(gl_VertexID>>1)/24.0);uv=part.xy+part.zw*p;\n"
    " if((flip&1)!=0)uv.x=1.0-uv.x;if((flip&2)!=0)uv.y=1.0-uv.y;\n"
    " vec2 at=place.xy+place.zw*p;float w=max(z+eye,lens.w*1.01);\n"
    /* side: how far right the eye of the picture was, and its wall. */
    " if(lies==1)w=clamp(lens.x*(side.y-side.x)/(at.x-lens.y),lens.w*1.01,60.0);\n"
    " if(lies==2)w=clamp(lens.x*0.518/max(at.y-lens.z,0.01),lens.w*1.01,60.0);\n"
    " if(lies!=0)at.x+=lens.x*side.x/w;\n"
    /* The sky is so far away that it only turns. */
    " vStands=vec3((at.x-lens.y)*w/lens.x,0.0,w-eye);\n"
    " if(pan!=0.0){at.x+=pan;vStands=vec3(0,0,60);}\n"
    " else if(cam!=vec4(0,0,0,1)){vec3 p=seen_from(vec3(vStands.x,(lens.z-at.y)*w/lens.x,vStands.z));\n"
    "  w=p.z+eye;gl_Position=vec4((lens.x*p.x+(lens.y-frame.x)*w)/frame.z,\n"
    "   (lens.x*p.y-(lens.z-frame.y)*w)/frame.w,w*(lies==0?1.0:0.99)-2.0*lens.w,w);return;}\n"
    " gl_Position=vec4((at.x-frame.x)/frame.z*w,(frame.y-at.y)/frame.w*w,w*(lies==0?1.0:0.99)-2.0*lens.w,w);}\n";

static const char s_spriteFragment[] =
    "#version 330 core\n"
    "noperspective in vec2 uv;in vec3 vStands;out vec4 color;\n"
    "uniform sampler2D picture;uniform float relight,shade,seconds,eye,old;uniform vec3 fog;\n"
    DM2_CAMERA_GLSL
    "uniform int effect;uniform vec4 puffTone,place,lens;\n"
    "float pick(vec2 p){p=fract(p*vec2(0.1031,0.1030));p+=dot(p,p.yx+33.33);return fract((p.x+p.y)*p.x);}\n"
    "float cloud(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.0-2.0*f);\n"
    " return mix(mix(pick(i),pick(i+vec2(1,0)),f.x),mix(pick(i+vec2(0,1)),pick(i+vec2(1,1)),f.x),f.y);}\n"
    "float smoke(vec2 p){return 0.55*cloud(p)+0.30*cloud(p*2.1+7.3)+0.15*cloud(p*4.3+3.1);}\n"
    /* Tongues that rise, bend and tear off. */
    "vec4 flames(){float x=2.0*uv.x-1.0,y=1.0-uv.y;\n"
    " x+=(smoke(vec2(3.0*uv.x+9.0,2.5*y-1.7*seconds))-0.5)*0.9*y;\n"
    " float n=smoke(vec2(4.2*uv.x+31.0,2.4*y-2.6*seconds));\n"
    " float tongue=smoothstep(0.32,0.68,smoke(vec2(9.0*uv.x+0.5*seconds,0.8*y-1.5*seconds+5.0)));\n"
    " float heat=1.35*n+0.70-1.0*y*(2.7-2.2*tongue)-0.95*x*x;heat*=smoothstep(0.0,0.14,y)*smoothstep(1.0,0.80,y+0.25*abs(n-0.5))*smoothstep(1.0,0.62,abs(2.0*uv.x-1.0));\n"
    " float a=smoothstep(0.18,0.42,heat);\n"
    " vec3 c=mix(vec3(0.75,0.10,0.01),vec3(1.0,0.45,0.04),smoothstep(0.2,0.5,heat));\n"
    " c=mix(c,vec3(1.0,0.85,0.30),smoothstep(0.35,0.70,heat));\n"
    " c=mix(c,vec3(1.0,0.98,0.80),smoothstep(0.80,1.15,heat));\n"
    " vec2 cell=vec2(uv.x*9.0+0.6*sin(3.0*y+seconds),y*7.0-1.9*seconds),q=fract(cell)-0.5;\n"
    " float spark=pick(floor(cell))>0.86?smoothstep(0.12,0.02,length(q))*(1.0-y):0.0;\n"
    " return vec4(mix(c,vec3(1.0,0.6,0.15),spark*(1.0-a)),max(a,spark));}\n"
    /* Blood or water that is thrown up from a spike and falls as single drops. */
    "vec4 drizzle(vec3 pale,vec3 deep){vec2 p=vec2(2.0*uv.x-1.0,1.0-uv.y);float a=0.0,tone=0.0;\n"
    " for(int i=0;i<90;i++){float k=float(i),w=2.0*pick(vec2(k,3.0))-1.0,t=fract(0.55*seconds+pick(vec2(k,17.0)));\n"
    "  float v=1.45+0.75*pick(vec2(k,29.0)),r=0.007+0.009*pick(vec2(k,41.0));\n"
    "  vec2 q=p-vec2(0.96*w*t,0.56+v*t-(v+0.56)*t*t);q.y*=1.14;\n"
    "  float c=smoothstep(r,0.45*r,length(q*vec2(1.0,0.75)));if(c>a){a=c;tone=pick(vec2(k,53.0));}}\n"
    " float jet=smoothstep(0.035,0.012,abs(p.x+0.02*sin(30.0*p.y-9.0*seconds)))*smoothstep(0.54,0.58,p.y)*smoothstep(0.90,0.62,p.y);\n"
    " a=max(a,jet);return vec4(mix(pale,deep,tone),a);}\n"
    /* A boiling ball with a shine around it. */
    "vec4 ball(vec3 rim,vec3 mid,vec3 core){vec2 p=2.0*uv-1.0;float r=length(p);\n"
    " vec2 q=p*(1.0+0.6*r);float n=smoke(q*2.6+vec2(1.3*seconds,7.0))*0.6+smoke(q*5.5-vec2(3.0,2.1*seconds))*0.4;\n"
    " float heat=1.32-2.15*r+1.1*(n-0.5),a=smoothstep(0.05,0.35,heat);\n"
    " vec3 c=mix(rim,mid,smoothstep(0.10,0.55,heat));c=mix(c,core,smoothstep(0.55,1.15,heat));\n"
    " float shine=0.42*exp(-3.2*r*r)*smoothstep(1.0,0.70,r);\n"
    " return vec4(mix(mid,c,a),max(a,shine));}\n"
    /* A funnel of wind: torn streaks of dust that climb as they run round it,
     * first those on its back and then those in front, with leaves in them. */
    "vec4 whirl(){float h=1.0-uv.y,c=0.5+0.07*sin(4.5*h-2.6*seconds)*(1.2-h);\n"
    " float r=mix(0.035,0.40,pow(h,1.2))*(0.80+0.45*smoke(vec2(5.0*h-1.7*seconds,3.0))),u=(uv.x-c)/r;vec4 sum=vec4(0);\n"
    " if(abs(u)<1.0)for(int side=0;side<2;side++){float a=side==0?3.14159-asin(u):asin(u);\n"
    "  float turn=a/6.28318-seconds*(1.3-0.55*h),climb=h+0.16*r*cos(a)-0.075*a/6.28318;\n"
    "  float fine=smoke(vec2(turn*9.0,climb*46.0)),wide=smoke(vec2(turn*3.5+5.0,climb*13.0-0.6*seconds));\n"
    "  float streak=smoothstep(0.42,0.66,fine*0.62+wide*0.46),dust=0.20+0.45*smoothstep(0.25,0.75,wide);\n"
    "  vec3 tone=mix(vec3(0.34,0.37,0.34),vec3(0.86,0.90,0.84),smoothstep(0.35,0.80,fine));\n"
    "  tone=mix(tone,vec3(0.20,0.46,0.22),0.65*smoothstep(0.62,0.74,cloud(vec2(turn*4.0+19.0,climb*9.0))));\n"
    "  vec2 cell=vec2(turn*13.0,climb*15.0),q=fract(cell)-0.5;float lot=pick(floor(cell)+17.0),tip=lot*90.0+5.0*seconds;\n"
    "  q=mat2(cos(tip),sin(tip),-sin(tip),cos(tip))*q*vec2(1.0,1.15);\n"
    "  float leaf=lot>0.72?smoothstep(0.14,0.08,abs(q.y)+1.1*q.x*q.x-0.02*sin(tip)):0.0;\n"
    "  tone=mix(tone,(lot>0.92?vec3(0.50,0.36,0.08):vec3(0.13,0.40,0.10))*(0.75+0.5*sin(tip)*sin(tip)),leaf);\n"
    /* Flecks of chaff catch the light, yellow and green where it turns. */
    "  vec2 chaff=vec2(turn*34.0,climb*42.0);float fleck=pick(floor(chaff)+5.0),edge=smoothstep(0.55,0.9,abs(u));\n"
    "  float spark=step(mix(0.80,0.58,edge),fleck)*step(abs(fract(chaff.y)-0.5),0.30);\n"
    "  tone=mix(tone,pick(floor(chaff)+41.0)<0.55*edge?(fleck>0.8?vec3(0.95,0.82,0.20):vec3(0.15,0.75,0.30)):vec3(0.96,0.97,0.94),spark);leaf=max(leaf,spark);\n"
    "  float rim=smoothstep(1.0,0.72,abs(u)),ends=smoothstep(1.0,0.80,h+0.10*(fine-0.5))*smoothstep(0.0,0.05,h);\n"
    "  float cover=max(max(streak*0.85,dust)*rim,leaf*smoothstep(1.0,0.94,abs(u)))*ends*(side==0?0.60:1.0);tone*=side==0?0.55:1.0;\n"
    "  sum=vec4(mix(sum.rgb,tone,cover/max(cover+sum.a*(1.0-cover),0.001)),cover+sum.a*(1.0-cover));}\n"
    /* What it has thrown out flies round it. */
    " for(int i=0;i<14;i++){float k=float(i),b=6.28318*pick(vec2(k,61.0))+seconds*(3.0+2.0*pick(vec2(k,67.0)));\n"
    "  float up=fract(pick(vec2(k,71.0))+0.13*seconds);vec2 q=uv-vec2(0.5+(0.12+0.34*up)*(1.05+0.25*pick(vec2(k,73.0)))*cos(b),1.0-up);\n"
    "  float fleck=smoothstep(0.016,0.007,length(q*vec2(1.0,2.4+0.9*sin(3.0*b))))*smoothstep(0.0,0.1,up)*smoothstep(1.0,0.85,up);\n"
    "  sum=mix(sum,vec4(i%3==0?vec3(0.75,0.78,0.72):vec3(0.16,0.38,0.12),1.0),fleck);}\n"
    " return sum;}\n"
    /* The living fire: a flame with two arms and, from in front, a grin. */
    "vec4 blaze(bool grin){float h=1.0-uv.y,x=2.0*uv.x-1.0;\n"
    " float n=smoke(vec2(6.0*uv.x+11.0,3.2*uv.y+2.4*seconds)),lick=smoke(vec2(11.0*uv.x+3.0,4.5*uv.y+3.6*seconds));\n"
    " float sway=(n-0.5)*0.9*h*h+0.05*sin(3.0*seconds)*h;\n"
    " float b=x+sway,wide=0.47*sqrt(smoothstep(-0.02,0.30,h))*pow(max(1.0-h,0.0),0.75)*1.35;\n"
    " float body=1.0-abs(b)/max(wide,0.001)+(lick-0.5)*(0.35+2.3*smoothstep(0.15,0.8,h))+0.25*(n-0.5);\n"
    " float t=clamp((abs(x)-0.36)/0.50,0.0,1.0),s=sign(x),wave=0.05*sin(3.3*seconds+1.7*s);\n"
    " float path=0.36-0.20*sin(3.14*t)+(0.12+wave)*t*t,arm=1.0-abs(h-path)/(0.055-0.022*t);\n"
    " arm*=step(0.30,abs(x))*step(abs(x),0.86);vec2 palm=vec2(abs(x)-0.87,1.4*(h-path));\n"
    " float hand=1.0-length(palm)/0.065;for(int i=0;i<4;i++){float a=float(i)*0.55-0.55;vec2 way=vec2(cos(a),sin(a));\n"
    "  float along=clamp(dot(palm,way),0.0,0.115);hand=max(hand,1.0-length(palm-way*along)/(0.026-0.10*along));}\n"
    " float limb=max(arm,hand),heat=max(body*0.95+0.9*(lick-0.5),limb*0.55+0.4*(lick-0.5));\n"
    " float a=max(smoothstep(0.0,0.22,body),smoothstep(0.0,0.5,limb));\n"
    " vec3 c=mix(vec3(0.55,0.03,0.0),vec3(1.0,0.34,0.02),smoothstep(0.0,0.30,heat));\n"
    " c=mix(c,vec3(1.0,0.78,0.12),smoothstep(0.30,0.85,heat+0.7*(n-0.5)));\n"
    " c=mix(c,vec3(1.0,0.97,0.62),smoothstep(0.90,1.40,heat+0.6*(n-0.5)));\n"
    " if(grin){float ax=abs(x),eye_=1.0-length(vec2((ax-0.15)/0.10,(h-0.40-0.35*(ax-0.15))/0.045));\n"
    "  float mouth=1.0-abs(h-0.19-1.5*x*x)/(0.045*(1.0-ax/0.27)+0.001);mouth*=step(ax,0.26);\n"
    "  mouth*=0.6+0.4*step(0.3,abs(fract(x*11.0)-0.5)*2.0);\n"
    "  c=mix(c,vec3(0.50,0.05,0.0),0.85*smoothstep(0.0,0.5,max(eye_,mouth)+0.5*(lick-0.5)));}\n"
    " return vec4(c,a);}\n"
    /* A cloud of gas or dust, lighter at its top. */
    "vec4 puff(){vec2 p=2.0*uv-1.0;vec2 q=p*1.5+vec2(0.15*seconds,0.10*seconds);\n"
    " vec2 bend=vec2(smoke(q*1.3+4.0),smoke(q*1.3+19.0))-0.5;float n=smoke(q*1.7+1.6*bend+vec2(0.0,0.2*seconds));\n"
    " float a=smoothstep(0.0,0.55,0.86-length(p)+1.3*(n-0.5));\n"
    " vec3 c=puffTone.rgb*mix(0.55,1.55,clamp(0.5+1.5*(n-0.5)-0.35*p.y,0.0,1.0));\n"
    " return vec4(c,a*puffTone.a*smoothstep(1.0,0.85,max(abs(p.x),abs(p.y))));}\n"
    /* The same from within: it fills the view and drifts past the party. */
    "vec4 veil(){vec2 p=uv*vec2(16.0,4.0);float t=seconds;\n"
    " vec2 bend=vec2(smoke(p*0.9+vec2(0.10*t,5.0)),smoke(p*0.9+vec2(17.0,0.13*t)))-0.5;\n"
    " if(effect==13){float n=smoke(p*1.3+2.2*bend+vec2(0.16*t,0.05*t)),m=smoke(p*2.9-1.5*bend-vec2(0.22*t,0.04*t));\n"
    "  float a=clamp(puffTone.a*(0.92+1.9*(0.6*n+0.4*m-0.5)),0.15,0.94);\n"
    "  return vec4(puffTone.rgb*mix(0.50,1.60,clamp(0.5+2.0*(0.5*n+0.5*m-0.5),0.0,1.0)),a);}\n"
    " if(effect==14){float n=smoke(p*vec2(1.9,1.2)+1.8*bend+vec2(0.0,1.7*t)),m=smoke(p*vec2(4.3,2.3)+bend+vec2(0.3*t,3.1*t));\n"
    "  float heat=0.5+2.3*(0.6*n+0.4*m-0.5);vec3 c=mix(puffTone.rgb*vec3(0.75,0.30,0.20),puffTone.rgb*1.35,smoothstep(0.10,0.60,heat));\n"
    "  c=mix(c,vec3(1.0,0.93,0.62),smoothstep(0.70,1.10,heat));\n"
    "  return vec4(c,clamp(puffTone.a*(0.25+0.95*heat),0.08,0.93));}\n"
    /* Thin arcs run along the level lines of a noise that jumps. */
    " float jump=floor(t*9.0)*3.7,arc=0.0,glow=0.0;for(int i=0;i<3;i++){float k=float(i);vec2 q=p*(1.5+0.7*k)+0.9*bend+vec2(jump+11.0*k,2.0*jump);\n"
    "  float n=smoke(q),e=0.02;vec2 slope=vec2(smoke(q+vec2(e,0.0))-n,smoke(q+vec2(0.0,e))-n)/e;\n"
    "  float away=abs(n-0.5)/max(length(slope),0.35),lit=smoothstep(0.38,0.55,cloud(q*0.8+31.0));\n"
    "  arc=max(arc,lit*smoothstep(0.030,0.008,away));glow=max(glow,lit*exp(-9.0*away));}\n"
    " return vec4(mix(puffTone.rgb*(0.9+0.5*glow),vec3(0.93,0.97,1.0),0.85*arc),clamp(puffTone.a*(0.26+0.25*bend.x)+0.38*glow+0.8*arc,0.0,0.95));}\n"
    /* Lightning leaps in zigzags from side to side, higher in the middle. */
    "vec4 sparks(){vec3 c=vec3(0.0);float a=0.0;float x=uv.x,t=floor(seconds*11.0);\n"
    " for(int i=0;i<3;i++){float k=float(i),n=9.0+3.0*k,s=x*n+5.3*k+0.5*t,g=floor(s),f=s-g;\n"
    "  vec2 r=fract(sin(vec2(g,g+1.0)*12.9898+t*7.13+k*31.7)*43758.5453)-0.5;\n"
    "  float y=0.30+1.25*x*(1.0-x)+(0.55-0.11*k)*mix(r.x,r.y,f)*smoothstep(0.0,0.14,min(x,1.0-x));\n"
    "  float slope=(0.55-0.11*k)*(r.y-r.x)*n,d=abs(1.0-uv.y-y)/sqrt(1.0+0.25*slope*slope);\n"
    "  float core=smoothstep(0.028,0.008,d),halo=exp(-13.0*d)*0.6;c+=mix(puffTone.rgb,vec3(0.85,1.0,0.95),0.45*core)*(core+halo);a=max(a,core+halo);}\n"
    " a*=smoothstep(0.0,0.04,min(x,1.0-x));return vec4(min(c,vec3(1.3)),min(a,1.0)*puffTone.a);}\n"
    DM2_SKY_GLSL
    DM2_OUTLAND_GLSL
    /* Loose earth over the burrowing tusk plant: a spout (26), a pile (27) and a
     * low spray (28) of clods that are thrown up and roll down. */
    "vec4 earth(){float h=1.0-uv.y,x=2.0*uv.x-1.0,t=seconds;int form=effect-26;\n"
    " float wide=form==0?mix(0.42,0.92,smoothstep(0.0,0.6,h))*sqrt(max(1.0-h*h,0.0)):form==1?0.95*pow(max(1.0-h,0.0),0.62)+0.05:0.98*sqrt(max(1.0-h*h,0.0));\n"
    " float edge=wide-abs(x)+0.34*(smoke(vec2(x*4.0+3.0,h*5.0-1.6*t))-0.5),a=0.0;vec3 c=vec3(0);\n"
    " for(int i=0;i<3;i++){float k=float(i),n=11.0+9.0*k;vec2 g=vec2(x*n*0.8+0.6*sin(2.0*t+h*5.0+k),h*n*(form==2?0.45:0.8)-(0.5+0.35*k)*t*(x*x<0.2?1.6:-0.9)),f=fract(g)-0.5,m=floor(g)+31.0*k;\n"
    "  f-=0.34*vec2(pick(m+5.0)-0.5,pick(m+9.0)-0.5);float size=0.30+0.24*pick(m),d=length(f*vec2(1.0,1.2))+0.34*(smoke(g*2.3+7.0)-0.5);\n"
    "  float on=smoothstep(size,size-0.10,d)*step(0.10*k,edge+0.20*(pick(m+13.0)-0.3));\n"
    "  vec3 tone=mix(vec3(0.15,0.080,0.025),vec3(0.42,0.24,0.085),pick(m+3.0))*(0.60+0.6*clamp(0.45-f.y*1.3-f.x*0.5,0.0,1.0))*(0.55+0.9*smoke(g*5.0));\n"
    "  c=mix(c,tone,on);a=max(a,on);}\n"
    " float body=smoothstep(0.02,0.14,edge);vec3 soil=vec3(0.17,0.082,0.02)*(0.5+1.1*smoke(vec2(x*9.0,h*11.0-t)));\n"
    " c=mix(soil,c,a);a=max(a,body)*smoothstep(0.0,0.05,h);return vec4(c,a);}\n"
    /* The living fire of the editions with sixteen colors: a ball that turns in
     * itself, with tongues on top, two claws and angry eyes. */
    "float to_bone(vec2 p,vec2 a,vec2 b){vec2 d=b-a;return length(p-a-d*clamp(dot(p-a,d)/dot(d,d),0.0,1.0));}\n"
    "vec4 ember(bool face,bool blow){float h=1.0-uv.y,x=2.0*uv.x-1.0,t=seconds,ax=abs(x);\n"
    " vec2 p=vec2(1.25*x,2.0*(h-0.42));float r=length(p),a=atan(p.y,p.x)+1.1*r-0.5*t+1.6*(smoke(2.6*p+vec2(4.0,-1.1*t))-0.5),up=smoothstep(-0.25,0.75,p.y);\n"
    " float lick=smoke(vec2(11.0*uv.x+3.0+0.8*sin(4.0*h-2.0*t),2.2*h-2.0*t)),n=0.6*smoke(vec2(2.4*cos(a)+9.0,2.4*sin(a)+9.0)+vec2(1.6*r-0.7*t,0.0))+0.4*smoke(vec2(7.0*p.x+20.0,4.0*p.y-2.6*t));\n"
    " float body=1.0-r/(0.62+up*min(1.9*lick-0.72,0.52))+0.22*(n-0.5);\n"
    " vec2 q=vec2(1.25*ax,2.0*h+0.05*sin(3.1*t+2.0*sign(x)));vec2 k0=blow?vec2(0.50,1.00):vec2(0.45,0.72),k1=blow?vec2(0.86,1.42):vec2(0.88,0.66);\n"
    " vec2 k2=blow?vec2(1.14,1.30):vec2(1.06,0.46),k3=blow?vec2(1.06,0.98):vec2(0.92,0.26);\n"
    " float limb=max(1.0-to_bone(q,k0,k1)/0.125,max(1.0-to_bone(q,k1,k2)/0.105,1.0-to_bone(q,k2,k3)/mix(0.085,0.02,clamp((k2.y-q.y)/(k2.y-k3.y),0.0,1.0))));\n"
    " limb=max(limb,1.0-to_bone(q,mix(k1,k2,0.55),k3+vec2(-0.13,0.05))/0.05)+0.5*(lick-0.5);\n"
    " float heat=max(body*1.05,limb*0.45)+1.9*(n-0.5)+0.5*(lick-0.5),cover_=max(smoothstep(0.0,0.14,body),smoothstep(0.0,0.35,limb));\n"
    " vec3 c=mix(vec3(0.38,0.015,0.0),vec3(0.95,0.13,0.01),smoothstep(-0.25,0.20,heat));\n"
    " c=mix(c,vec3(1.0,0.60,0.05),smoothstep(0.25,0.62,heat));c=mix(c,vec3(1.0,0.95,0.55),smoothstep(0.75,1.15,heat));\n"
    " if(face){vec2 e=vec2((ax-0.20)/0.155,(h-0.405-0.42*(ax-0.20))/0.062);float lid=1.0-max(length(e),0.0),dim_=smoothstep(0.0,0.30,lid+0.25*(lick-0.5));\n"
    "  if(blow)dim_=max(dim_,smoothstep(0.0,0.3,1.0-length(vec2(x/0.30,(h-0.265+0.5*x*x)/0.070))+1.1*(smoke(vec2(16.0*uv.x,5.0*h-2.0*t))-0.5)));\n"
    "  c=mix(c,mix(vec3(0.10,0.02,0.01),vec3(1.0,0.75,0.25),smoothstep(0.55,0.95,1.0-length(vec2((ax-0.17)/0.035,(h-0.395)/0.03)))),0.94*dim_);}\n"
    " return vec4(c,cover_*smoothstep(1.0,0.96,max(ax,abs(2.0*h-1.0))));}\n"
    /* What is left of some creatures there is a star that flies apart. */
    "vec4 flash(int step_){vec2 p=2.0*uv-1.0;float r=length(p),k=float(step_),ray=max(exp(-38.0*abs(p.x))*exp(-2.6*abs(p.y)),exp(-38.0*abs(p.y))*exp(-2.6*abs(p.x)));\n"
    " float bits=0.0;vec2 g=p*(1.0-0.13*k)*13.0,m=floor(g);bits=step(0.50+0.09*k,pick(m+3.0))*smoothstep(0.42,0.12,length(fract(g)-0.5-0.5*vec2(pick(m+11.0)-0.5,pick(m+17.0)-0.5)));\n"
    " float core=exp(-9.0*abs(p.x*p.y)*4.0-3.2*r),light_=max((ray*1.4+core*1.3)*max(1.0-0.36*k,0.0)*smoothstep(0.10*k-0.02,0.10*k+0.10,r+0.02),bits*smoothstep(0.95,0.25,r)*(k>0.0?0.9:0.35)*smoothstep(0.10*k-0.05,0.10*k+0.10,r));\n"
    " return vec4(mix(vec3(1.0,0.72,0.10),vec3(1.0,1.0,0.85),smoothstep(0.35,0.9,light_)),clamp(light_*1.6,0.0,1.0)*smoothstep(1.0,0.85,r));}\n"
    /* The burst of spell 3: splinters, blue at their tips, that fly out
     * of a pale middle. */
    "vec4 frost(){vec2 p=2.0*uv-1.0;float r=length(p),a=atan(p.y,p.x)/6.28318+0.5;vec4 sum=vec4(0.10,0.35,1.0,0.34*exp(-3.6*r*r)*smoothstep(1.0,0.7,r));\n"
    " for(int i=0;i<6;i++){float k=float(i),n=23.0+9.0*k,g=a*n+2.7*k,m=mod(floor(g),n),f=fract(g)-0.5;\n"
    "  float h=pick(vec2(m+1.0,k+5.0)),go=fract(h*7.0+0.55*seconds),low=0.05+(0.50+0.24*pick(vec2(m,k+41.0)))*go,tall=0.08+0.20*pick(vec2(m,k+23.0));\n"
    "  float t=(r-low)/tall,thick=0.012*(1.0-0.75*clamp(t,0.0,1.0));\n"
    "  float on=step(0.0,t)*step(t,1.0)*smoothstep(thick,0.35*thick,abs(f+0.5-0.3-0.4*h)*6.28318*r/n)*smoothstep(1.0,0.75,go+0.25*t);\n"
    "  vec3 c=mix(vec3(0.95,1.0,0.86),vec3(0.35,0.90,0.95),smoothstep(0.10,0.45,r));c=mix(c,vec3(0.08,0.24,0.95),smoothstep(0.45,0.80,r+0.25*(h-0.5)));\n"
    "  c=mix(c,vec3(0.95,0.90,0.25),step(0.80,pick(vec2(m+9.0,k))));sum=vec4(mix(sum.rgb,c,on),max(sum.a,on));}\n"
    " float core=smoothstep(0.24,0.02,r+0.16*(smoke(5.0*p+seconds)-0.5));return vec4(mix(sum.rgb,vec3(0.95,1.0,0.90),core),max(sum.a,0.9*core));}\n"
    "vec4 special(){if(effect==36)return frost();if(effect>31)return flash(effect-32);if(effect>28)return ember(effect>29,effect==31);if(effect>25)return earth();if(effect>16)return effect==17?heavens():effect==18?horizon():effect==19?battlement():effect==20?castle():effect==21?bolt():effect==22?ring():effect==23?outland():outlook();\n"
    " if(effect==1)return flames();if(effect==12)return puff();if(effect==16)return sparks();if(effect>12)return veil();\n"
    " if(effect==4)return ball(vec3(0.62,0.07,0.01),vec3(1.0,0.42,0.05),vec3(1.0,0.95,0.70));\n"
    " if(effect==5)return ball(vec3(0.03,0.12,0.55),vec3(0.10,0.55,1.0),vec3(0.88,1.0,1.0));\n"
    " if(effect==6)return ball(vec3(0.01,0.12,0.03),vec3(0.06,0.42,0.10),vec3(0.32,0.80,0.28));\n"
    " if(effect==8){vec2 p=2.0*uv-1.0;float r=length(p),a=atan(p.y,p.x);\n"
    "  float n=smoke(vec2(3.0*cos(a)+9.0,3.0*sin(a)+9.0)+vec2(2.6*r-0.9*seconds,0.5*seconds));\n"
    "  float arm=smoke(vec2(5.0*cos(a+2.4*r)+4.0,5.0*sin(a+2.4*r)+20.0)-vec2(0.0,0.6*seconds));\n"
    "  float hole=smoothstep(0.42,0.36,r+0.10*(n-0.5)),heat=1.5-1.9*r+1.5*(arm-0.5)+0.5*(n-0.5);\n"
    "  vec3 c=mix(vec3(0.02,0.05,0.65),vec3(0.05,0.75,0.95),smoothstep(0.25,0.75,heat));\n"
    "  c=mix(c,vec3(0.75,1.0,1.0),smoothstep(0.75,1.0,heat+0.35*smoothstep(0.55,0.40,r)));\n"
    "  return vec4(c*(1.0-hole),max(hole,smoothstep(0.12,0.45,heat)*smoothstep(1.0,0.8,r)));}\n"
    " if(effect==9)return whirl();if(effect>=10)return blaze(effect==10);\n"
    " if(effect==7){float r=length(2.0*uv-1.0);return vec4(0.45,0.80,1.0,0.5*exp(-4.0*r*r)*smoothstep(1.0,0.6,r));}\n"
    " return effect==3?drizzle(vec3(0.95,0.02,0.02),vec3(0.50,0.0,0.01)):drizzle(vec3(0.45,0.85,1.0),vec3(0.05,0.45,0.95));}\n"
    /* Rain that falls through an opening: three sheets of short streaks, the
     * far ones finer. */
    "float rainfall(){float a=0.0;for(int i=0;i<3;i++){float k=float(i),n=22.0+11.0*k;\n"
    "  float x=(uv.x+puffTone.x*0.55*uv.y)*n+5.3*k,g=floor(x),y=uv.y*(4.5+k)-seconds*(4.2+1.3*pick(vec2(g,k+3.0)))+9.0*pick(vec2(g,k+7.0));\n"
    "  vec2 f=vec2(x-g-0.2-0.6*pick(vec2(g,floor(y)+19.0)),fract(y));float wide=max(0.13,0.75*fwidth(x));\n"
    "  a=max(a,step(pick(vec2(g+31.0*k,floor(y))),puffTone.y)*smoothstep(wide,0.3*wide,abs(f.x))*min(1.0,0.16/wide)\n"
    "   *smoothstep(0.0,0.10,f.y)*smoothstep(0.36,0.26,f.y)*(0.95-0.22*k));}return a;}\n"
    "void main(){if((effect<13||effect>16)&&vStands.z<50.0&&hidden(vStands,eye,0.0))discard;if(effect!=0&&effect!=25){color=special();\n"
    " color.rgb*=shade;if(color.a<0.004)discard;\n"
    /* The whirlwind and the thrown earth have no light of their own. */
    " if(effect==9||(effect>25&&effect<29)){float far=seen_from(vStands).z+eye;color.rgb=mix(color.rgb*mix(1.0,old>0.0?0.9:0.55,smoothstep(1.2,4.2,far)),fog,(effect!=9?0.85:old>0.0?0.15:0.5)*mist*smoothstep(1.6,5.0,far));}return;}\n"
    " vec4 c=texture(picture,uv);if(c.a<0.004)discard;\n"
    /* The torch warms the painted colors a little. */
    " c.rgb=mix(c.rgb,c.rgb*vec3(1.07,0.98,0.84),relight);\n"
    " c.rgb*=shade;if(effect==25)c.rgb=mix(c.rgb,vec3(0.80,0.84,0.90),rainfall());\n"
    /* Only the sky is beyond the mist. */
    " if(mist>0.0&&vStands.z<20.0)c.rgb=mix(c.rgb,fog,mist*smoothstep(2.0,5.6,seen_from(vStands).z+eye+0.3));\n"
    " color=c;}\n";

static GLuint compile_stage(const Dm2Gl *g, GLenum type, const char *source)
{
    GLuint shader = g->CreateShader(type);
    GLint ok = 0;
    g->ShaderSource(shader, 1, &source, NULL);
    g->CompileShader(shader);
    g->GetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024] = "";
        g->GetShaderInfoLog(shader, sizeof(log), NULL, log);
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "DM2 Modern shader: %s", log);
        g->DeleteShader(shader);
        return 0;
    }
    return shader;
}

static GLuint link_program(const Dm2Gl *g, const char *vertex, const char *fragment)
{
    GLuint a = compile_stage(g, GL_VERTEX_SHADER, vertex);
    GLuint b = a ? compile_stage(g, GL_FRAGMENT_SHADER, fragment) : 0;
    GLuint program = 0;
    GLint ok = 0;
    if (a && b) {
        program = g->CreateProgram();
        g->AttachShader(program, a);
        g->AttachShader(program, b);
        g->LinkProgram(program);
        g->GetProgramiv(program, GL_LINK_STATUS, &ok);
        if (!ok) {
            char log[1024] = "";
            g->GetProgramInfoLog(program, sizeof(log), NULL, log);
            SDL_LogError(SDL_LOG_CATEGORY_RENDER, "DM2 Modern program: %s", log);
            g->DeleteProgram(program);
            program = 0;
        }
    }
    if (a) g->DeleteShader(a);
    if (b) g->DeleteShader(b);
    return program;
}

static GLint uniform(GLuint program, const char *name)
{
    return s_dm2gl.gl.GetUniformLocation(program, name);
}

/* ---- Resources ---- */

/* As dm1_modern_gl_set_stone_maps: raw height fields, then pigment, slopes,
 * roughness and occlusion, drawn in bands to keep single commands short. */
static int bake_stone(int style)
{
    const Dm2Gl *g = &s_dm2gl.gl;
    const GLenum targets[2] = { GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1 };
    const int side = DM2_STONE_SIDE;
    GLuint raw = 0, fbo = 0, program;
    int ok = 0;
    if (s_dm2gl.style == style + 1) return 1;
    if (s_dm2gl.stone) g->DeleteTextures(1, &s_dm2gl.stone);
    s_dm2gl.stone = 0;
    s_dm2gl.style = 0;
    program = link_program(g, s_bakeVertex, s_bakeFragment);
    if (!program) return 0;
    g->GenTextures(1, &raw);
    g->GenTextures(1, &s_dm2gl.stone);
    g->GenFramebuffers(1, &fbo);
    g->ActiveTexture(GL_TEXTURE0);
    g->BindTexture(GL_TEXTURE_2D_ARRAY, raw);
    g->TexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA16F, side, side, 2, 0,
                  GL_RGBA, GL_FLOAT, NULL);
    g->TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    g->TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    g->BindTexture(GL_TEXTURE_2D_ARRAY, s_dm2gl.stone);
    g->TexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, side, side,
                  2 * DM2_STONE_KINDS, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    g->TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    g->TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    g->BindFramebuffer(GL_FRAMEBUFFER, fbo);
    g->DrawBuffers(2, targets);
    g->Disable(GL_DEPTH_TEST);
    g->Disable(GL_BLEND);
    g->BindVertexArray(s_dm2gl.vao);
    g->UseProgram(program);
    g->Uniform1i(uniform(program, "raw"), 0);
    g->Uniform1i(uniform(program, "side"), side);
    g->Uniform1i(uniform(program, "style"), style);
    for (int kind = 0; kind < DM2_STONE_KINDS; ++kind) {
        g->Uniform1i(uniform(program, "kind"), kind);
        for (int pass = 0; pass < 2; ++pass) {
            g->BindTexture(GL_TEXTURE_2D_ARRAY, pass ? raw : 0);
            for (int i = 0; i < 2; ++i)
                g->FramebufferTextureLayer(GL_FRAMEBUFFER, targets[i],
                    pass ? s_dm2gl.stone : raw, 0, pass ? 2 * kind + i : i);
            if (g->CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                goto done;
            g->Uniform1i(uniform(program, "derive"), pass);
            for (int band = 0; band < DM2_STONE_BANDS; ++band) {
                g->Viewport(0, side * band / DM2_STONE_BANDS, side,
                            side / DM2_STONE_BANDS);
                g->DrawArrays(GL_TRIANGLES, 0, 3);
            }
            if (!pass) {
                g->BindTexture(GL_TEXTURE_2D_ARRAY, raw);
                g->GenerateMipmap(GL_TEXTURE_2D_ARRAY);
            }
        }
    }
    g->BindTexture(GL_TEXTURE_2D_ARRAY, s_dm2gl.stone);
    g->GenerateMipmap(GL_TEXTURE_2D_ARRAY);
    /* Anisotropy is optional. An unknown enum only sets an error. */
    if (SDL_GL_ExtensionSupported("GL_EXT_texture_filter_anisotropic"))
        g->TexParameteri(GL_TEXTURE_2D_ARRAY, 0x84fe, 8);
    ok = g->GetError() == GL_NO_ERROR;
    if (ok) s_dm2gl.style = style + 1;
done:
    g->BindFramebuffer(GL_FRAMEBUFFER, 0);
    g->DeleteFramebuffers(1, &fbo);
    g->DeleteTextures(1, &raw);
    g->DeleteProgram(program);
    return ok;
}

static void drop_targets(void)
{
    const Dm2Gl *g = &s_dm2gl.gl;
    if (s_dm2gl.sampleFbo) g->DeleteFramebuffers(1, &s_dm2gl.sampleFbo);
    if (s_dm2gl.fbo) g->DeleteFramebuffers(1, &s_dm2gl.fbo);
    if (s_dm2gl.sampleColor) g->DeleteRenderbuffers(1, &s_dm2gl.sampleColor);
    if (s_dm2gl.sampleDepth) g->DeleteRenderbuffers(1, &s_dm2gl.sampleDepth);
    if (s_dm2gl.color) g->DeleteRenderbuffers(1, &s_dm2gl.color);
    s_dm2gl.sampleFbo = s_dm2gl.fbo = 0;
    s_dm2gl.sampleColor = s_dm2gl.sampleDepth = s_dm2gl.color = 0;
    s_dm2gl.width = s_dm2gl.height = 0;
}

static GLuint buffer(GLenum format, int samples, int width, int height, GLenum attachment)
{
    const Dm2Gl *g = &s_dm2gl.gl;
    GLuint name = 0;
    g->GenRenderbuffers(1, &name);
    g->BindRenderbuffer(GL_RENDERBUFFER, name);
    g->RenderbufferStorageMultisample(GL_RENDERBUFFER, samples, format, width, height);
    g->FramebufferRenderbuffer(GL_FRAMEBUFFER, attachment, GL_RENDERBUFFER, name);
    return name;
}

static int make_targets(int width, int height, int sides)
{
    const Dm2Gl *g = &s_dm2gl.gl;
    if (s_dm2gl.spare.sides == sides) {
        /* The view and its sides take turns. Keep both sets. */
        GLuint *own[5] = { &s_dm2gl.sampleFbo, &s_dm2gl.sampleColor,
                           &s_dm2gl.sampleDepth, &s_dm2gl.fbo, &s_dm2gl.color };
        int *size[2] = { &s_dm2gl.width, &s_dm2gl.height };
        for (int i = 0; i < 5; ++i) {
            const GLuint name = *own[i];
            *own[i] = s_dm2gl.spare.names[i];
            s_dm2gl.spare.names[i] = name;
        }
        for (int i = 0; i < 2; ++i) {
            const int value = *size[i];
            *size[i] = s_dm2gl.spare.size[i];
            s_dm2gl.spare.size[i] = value;
        }
        s_dm2gl.spare.sides = !sides;
    }
    if (s_dm2gl.width == width && s_dm2gl.height == height) return 1;
    drop_targets();
    g->GenFramebuffers(1, &s_dm2gl.fbo);
    g->BindFramebuffer(GL_FRAMEBUFFER, s_dm2gl.fbo);
    s_dm2gl.color = buffer(GL_RGBA8, 0, width, height, GL_COLOR_ATTACHMENT0);
    if (g->CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) return 0;
    g->GenFramebuffers(1, &s_dm2gl.sampleFbo);
    g->BindFramebuffer(GL_FRAMEBUFFER, s_dm2gl.sampleFbo);
    /* GL 3.3 guarantees four samples for these formats. */
    s_dm2gl.sampleColor = buffer(GL_RGBA8, 4, width, height, GL_COLOR_ATTACHMENT0);
    s_dm2gl.sampleDepth = buffer(GL_DEPTH_COMPONENT24, 4, width, height, GL_DEPTH_ATTACHMENT);
    if (g->CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) return 0;
    s_dm2gl.width = width;
    s_dm2gl.height = height;
    return g->GetError() == GL_NO_ERROR;
}

static int open_context(void)
{
    Dm2Gl *g = &s_dm2gl.gl;
    int major = 0, minor = 0, profile = 0, ok = 0;
    if (!SDL_WasInit(SDL_INIT_VIDEO)) return 0;
    SDL_GL_GetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, &major);
    SDL_GL_GetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, &minor);
    SDL_GL_GetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, &profile);
    if (SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3) &&
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3) &&
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE) &&
        (s_dm2gl.window = SDL_CreateWindow("Modern DM2 offscreen", 64, 64,
             SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN)) != NULL &&
        (s_dm2gl.context = SDL_GL_CreateContext(s_dm2gl.window)) != NULL &&
        SDL_GL_MakeCurrent(s_dm2gl.window, s_dm2gl.context)) {
        ok = 1;
#define DM2_GL_LOAD(type, name) \
        g->name = (type)SDL_GL_GetProcAddress("gl" #name); \
        if (!g->name) ok = 0;
        DM2_GL_FUNCTIONS(DM2_GL_LOAD)
#undef DM2_GL_LOAD
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, major);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, minor);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, profile);
    if (!ok) return 0;
    g->GenVertexArrays(1, &s_dm2gl.vao);
    g->GenBuffers(1, &s_dm2gl.vbo);
    s_dm2gl.stoneProgram = link_program(g, s_stoneVertex, s_stoneFragment);
    s_dm2gl.spriteProgram = link_program(g, s_spriteVertex, s_spriteFragment);
    s_dm2gl.spare.sides = 1;
    s_dm2gl.meshProgram = link_program(g, s_meshVertex, s_meshFragment);
    g->GenBuffers(1, &s_dm2gl.meshVbo);
    s_dm2gl.rainProgram = link_program(g, s_rainVertex, s_rainFragment);
    s_dm2gl.shadeProgram = link_program(g, s_shadeVertex, s_shadeFragment);
    s_dm2gl.voidProgram = link_program(g, s_voidVertex, s_voidFragment);
    g->GenVertexArrays(1, &s_dm2gl.rainVao);
    g->GenBuffers(1, &s_dm2gl.craftVbo);
    return s_dm2gl.stoneProgram && s_dm2gl.spriteProgram && s_dm2gl.meshProgram &&
        s_dm2gl.rainProgram && s_dm2gl.shadeProgram && s_dm2gl.voidProgram;
}

static void free_crafts(void);

void dm2_modern_gl_close(void)
{
    SDL_Window *window = SDL_GL_GetCurrentWindow();
    SDL_GLContext context = SDL_GL_GetCurrentContext();
    if (context == s_dm2gl.context) { window = NULL; context = NULL; }
    free(s_dm2gl.vertices);
    free(s_dm2gl.mesh);
    free_crafts();
    dm2_modern_bodies_free();
    /* The context owns every object, so destroying it frees them all. */
    if (s_dm2gl.context) SDL_GL_DestroyContext(s_dm2gl.context);
    if (s_dm2gl.window) SDL_DestroyWindow(s_dm2gl.window);
    memset(&s_dm2gl, 0, sizeof(s_dm2gl));
    if (context) SDL_GL_MakeCurrent(window, context);
}

/* ---- Geometry ---- */

static int is_open(const DM2_ModernScene *scene, int row, int column)
{
    return row >= 0 && row < DM2_SCENE_ROWS && column >= 0 &&
        column < DM2_SCENE_COLUMNS && scene->cells[row][column] != DM2_SCENE_SOLID;
}

/* Can one see from a square into its neighbour? Side 0 is the far edge, then
 * right, near and left. Stairs are open at their entrance only. */
static int joins(const DM2_ModernScene *scene, int row, int column, int side)
{
    static const int down[4] = { 1, 0, -1, 0 }, over[4] = { 0, 1, 0, -1 };
    int other;
    if (!is_open(scene, row + down[side], column + over[side])) return 0;
    other = scene->cells[row + down[side]][column + over[side]];
    return !(other & DM2_SCENE_STAIRS) ||
        ((other >> DM2_SCENE_ENTRANCE_SHIFT) & 3) == ((side + 2) & 3);
}

typedef struct Dm2Face {
    float corner[3], u[3], v[3], normal[3]; /* u and v span the face */
    float corners[4];
    int kind;
} Dm2Face;

static void world_axes(int direction, float right[2], float ahead[2])
{
    static const float dx[4] = { 0, 1, 0, -1 }, dy[4] = { -1, 0, 1, 0 };
    ahead[0] = dx[direction & 3]; ahead[1] = dy[direction & 3];
    right[0] = dx[(direction + 1) & 3]; right[1] = dy[(direction + 1) & 3];
}

static Dm2Vertex *more_vertices(int count)
{
    if (s_dm2gl.count + count > s_dm2gl.capacity) {
        const int capacity = 2 * s_dm2gl.capacity + count + 4096;
        Dm2Vertex *grown = realloc(s_dm2gl.vertices,
                                   (size_t)capacity * sizeof(*grown));
        if (!grown) { s_dm2gl.failed = 1; return NULL; }
        s_dm2gl.vertices = grown;
        s_dm2gl.capacity = capacity;
    }
    s_dm2gl.count += count;
    return s_dm2gl.vertices + s_dm2gl.count - count;
}

static float hash3(int x, int y, int z, int salt)
{
    uint32_t h = (uint32_t)x * 0x8da6b343u ^ (uint32_t)y * 0xd8163841u ^
        (uint32_t)z * 0xcb1ab31fu ^ (uint32_t)salt * 0x9e3779b9u;
    h ^= h >> 16; h *= 0x7feb352du;
    h ^= h >> 15; h *= 0x846ca68bu;
    h ^= h >> 16;
    return (float)(h >> 8) / 16777215.0f;
}

static float noise3(const float p[3], float scale, float rise, int salt)
{
    const float q[3] = { p[0] * scale, p[1] * rise, p[2] * scale };
    int c[3];
    float f[3], sum = 0;
    for (int i = 0; i < 3; ++i) {
        c[i] = (int)floorf(q[i]);
        f[i] = q[i] - (float)c[i];
        f[i] = f[i] * f[i] * (3.0f - 2.0f * f[i]);
    }
    for (int k = 0; k < 8; ++k)
        sum += hash3(c[0] + (k & 1), c[1] + ((k >> 1) & 1), c[2] + (k >> 2), salt) *
            ((k & 1) ? f[0] : 1 - f[0]) * ((k & 2) ? f[1] : 1 - f[1]) *
            ((k & 4) ? f[2] : 1 - f[2]);
    return sum * 2.0f - 1.0f;
}

typedef struct Dm2Frame { /* from the view to the map */
    float right[2], ahead[2], x, y;
    int cave, vines; /* rock walls, and hedges of thick vines */
} Dm2Frame;

/* Cave rock leaves the flat faces. The shift depends on the place in the map
 * alone, so faces that meet stay joined and a turn does not change them. */
static void shift_rock(const Dm2Frame *frame, const float at[3], float out[3])
{
    const float map[3] = { frame->x + at[0] * frame->right[0] + at[2] * frame->ahead[0],
        at[1], frame->y + at[0] * frame->right[1] + at[2] * frame->ahead[1] };
    float d[3], height;
    memcpy(out, at, 3 * sizeof(float));
    if (!frame->cave) return;
    for (int i = 0; i < 3; ++i)
        d[i] = 0.075f * noise3(map, 3.1f, 1.7f, 11 + i) +
               0.034f * noise3(map, 8.3f, 3.6f, 21 + i);
    /* The floor stays level enough for what stands on it. */
    height = (at[1] + DM2_SCENE_GROUND) / 0.25f;
    d[1] *= height > 1.0f ? 1.0f : 0.25f + 0.75f * height;
    out[0] += d[0] * frame->right[0] + d[2] * frame->right[1];
    out[1] += d[1];
    out[2] += d[0] * frame->ahead[0] + d[2] * frame->ahead[1];
}

static void cross3(const float a[3], const float b[3], float out[3])
{
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}

static void normalize3(float v[3])
{
    const float length = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    for (int i = 0; i < 3; ++i) v[i] /= length > 1e-6f ? length : 1.0f;
}

static void put_vertex(const Dm2Frame *frame, const Dm2Face *face, float a, float b,
                       Dm2Vertex *v)
{
    const float step = 0.02f, height = DM2_SCENE_ROOF + DM2_SCENE_GROUND;
    float wx, wy, u[3], w[3], n[3], base[3], more[3];
    for (int i = 0; i < 3; ++i)
        v->flat[i] = face->corner[i] + face->u[i] * a + face->v[i] * b;
    shift_rock(frame, v->flat, v->at);
    memcpy(v->normal, face->normal, sizeof(v->normal));
    if (frame->cave) {
        memcpy(base, v->at, sizeof(base));
        for (int i = 0; i < 3; ++i) more[i] = v->flat[i] + face->u[i] * step;
        shift_rock(frame, more, u);
        for (int i = 0; i < 3; ++i) more[i] = v->flat[i] + face->v[i] * step;
        shift_rock(frame, more, w);
        for (int i = 0; i < 3; ++i) { u[i] -= base[i]; w[i] -= base[i]; }
        cross3(u, w, n);
        normalize3(n);
        if (n[0] * face->normal[0] + n[1] * face->normal[1] + n[2] * face->normal[2] < 0)
            for (int i = 0; i < 3; ++i) n[i] = -n[i];
        memcpy(v->normal, n, sizeof(n));
    }
    wx = frame->x + v->flat[0] * frame->right[0] + v->flat[2] * frame->ahead[0];
    wy = frame->y + v->flat[0] * frame->right[1] + v->flat[2] * frame->ahead[1];
    if (face->kind == 4) {
        /* Wood grain runs along u. */
        const float length = sqrtf(face->u[0] * face->u[0] + face->u[1] * face->u[1] +
                                   face->u[2] * face->u[2]);
        const float width = sqrtf(face->v[0] * face->v[0] + face->v[1] * face->v[1] +
                                  face->v[2] * face->v[2]);
        for (int i = 0; i < 3; ++i) {
            v->across[i] = face->u[i] / length;
            v->along[i] = face->v[i] / width;
        }
        v->uv[0] = a * length;
        v->uv[1] = b * width;
    } else if (face->kind == 0 || (face->kind == 3 && fabsf(face->normal[1]) < 0.5f)) {
        /* The course runs along the map axis that lies in the wall. */
        const float ux = face->u[0] * frame->right[0] + face->u[2] * frame->ahead[0];
        const float uy = face->u[0] * frame->right[1] + face->u[2] * frame->ahead[1];
        const float sign = ux + uy < 0 ? -1.0f : 1.0f;
        for (int i = 0; i < 3; ++i) {
            v->across[i] = face->u[i] * sign / (fabsf(ux) + fabsf(uy));
            v->along[i] = i == 1;
        }
        v->uv[0] = (fabsf(ux) > fabsf(uy) ? wx : wy) / 1.5f;
        v->uv[1] = (v->flat[1] + DM2_SCENE_GROUND) * 0.75f / height / 1.5f;
    } else {
        v->across[0] = frame->right[0]; v->across[1] = 0; v->across[2] = frame->ahead[0];
        v->along[0] = frame->right[1]; v->along[1] = 0; v->along[2] = frame->ahead[1];
        v->uv[0] = wx / 1.5f;
        v->uv[1] = wy / 1.5f;
    }
    /* A little off the wall, so that light is never asked about a point
     * exactly between two squares. */
    for (int i = 0; i < 3; ++i) v->flat[i] += 0.02f * face->normal[i];
    v->local[0] = a;
    v->local[1] = b;
    memcpy(v->corners, face->corners, sizeof(v->corners));
    v->kind = (float)face->kind;
    memset(v->paint, 0, sizeof(v->paint));
}

static void add_face(const Dm2Frame *frame, const Dm2Face *face)
{
    static const uint8_t spots[6][2] = { {0,0}, {1,0}, {1,1}, {0,0}, {1,1}, {0,1} };
    const int steps = !frame->cave ? 1 : s_dm2gl.count > s_dm2gl.limit / 2 ? 6 : 14;
    Dm2Vertex grid[15][15], *v;
    /* Six vertices are never too many. Without them the wall is a hole. */
    if (steps > 1 && s_dm2gl.count > s_dm2gl.limit) return;
    v = more_vertices(6 * steps * steps);
    if (!v) return;
    for (int j = 0; j <= steps; ++j)
        for (int i = 0; i <= steps; ++i)
            put_vertex(frame, face, (float)i / (float)steps, (float)j / (float)steps, &grid[j][i]);
    for (int j = 0; j < steps; ++j)
        for (int i = 0; i < steps; ++i)
            for (int k = 0; k < 6; ++k) *v++ = grid[j + spots[k][1]][i + spots[k][0]];
}

/* A stalactite, or a stalagmite when it points up. */
static void add_spike(const Dm2Frame *frame, const float root[3], float length,
                      float radius, float seed)
{
    enum { SIDES = 9, RINGS = 5 };
    Dm2Vertex grid[RINGS + 1][SIDES + 1], *v;
    float base[3];
    shift_rock(frame, root, base);
    for (int ring = 0; ring <= RINGS; ++ring) {
        const float t = (float)ring / RINGS;
        const float wide = radius * powf(1.0f - t, 1.6f) *
            (1.0f + 0.18f * sinf(t * 17.0f + seed * 40.0f)) + 0.0015f;
        for (int side = 0; side <= SIDES; ++side) {
            Dm2Vertex *p = &grid[ring][side];
            const float turn = 6.2831853f * (float)side / SIDES;
            memset(p, 0, sizeof(*p));
            p->at[0] = base[0] + cosf(turn) * wide;
            p->at[1] = base[1] + length * (t - 0.12f);
            p->at[2] = base[2] + sinf(turn) * wide;
            memcpy(p->flat, root, sizeof(p->flat));
            p->normal[0] = cosf(turn); p->normal[2] = sinf(turn);
            p->normal[1] = length > 0 ? 0.25f : -0.25f;
            normalize3(p->normal);
            p->across[0] = -sinf(turn); p->across[2] = cosf(turn);
            p->along[1] = 1;
            p->uv[0] = seed + turn * radius / 1.5f;
            p->uv[1] = seed * 3.0f + p->at[1] / 1.5f;
            p->local[0] = 0.5f; p->local[1] = t;
            p->corners[2] = 1;
        }
    }
    v = more_vertices(6 * SIDES * RINGS);
    if (!v) return;
    for (int ring = 0; ring < RINGS; ++ring)
        for (int side = 0; side < SIDES; ++side) {
            *v++ = grid[ring][side]; *v++ = grid[ring][side + 1]; *v++ = grid[ring + 1][side + 1];
            *v++ = grid[ring][side]; *v++ = grid[ring + 1][side + 1]; *v++ = grid[ring + 1][side];
        }
}

/* Along the edges of a square only: the middle belongs to what stands there. */
static void add_spikes(const Dm2Frame *frame, float x, float z, int sky)
{
    const int mx = (int)floorf(frame->x + x * frame->right[0] + z * frame->ahead[0] + 0.5f);
    const int my = (int)floorf(frame->y + x * frame->right[1] + z * frame->ahead[1] + 0.5f);
    for (int i = 0; i < 9; ++i) {
        const float pick = hash3(mx, my, i, 61), size = hash3(mx, my, i, 62);
        const float along = hash3(mx, my, i, 63) - 0.5f;
        const float out = (0.36f + 0.12f * hash3(mx, my, i, 64)) * (i & 1 ? 1.0f : -1.0f);
        const float wx = i & 2 ? along : out, wy = i & 2 ? out : along;
        const int up = pick > 0.70f;
        /* The transpose of the frame's rotation leads back to the view. */
        const float root[3] = { x + wx * frame->right[0] + wy * frame->right[1],
            up ? -DM2_SCENE_GROUND : DM2_SCENE_ROOF,
            z + wx * frame->ahead[0] + wy * frame->ahead[1] };
        if (up || !sky)
            add_spike(frame, root, up ? 0.05f + 0.09f * size : -(0.06f + 0.20f * size * size),
                      0.022f + 0.030f * size, pick + size);
    }
}

/* One flight in a square. The coordinates (across, up, in) start at the
 * middle of the entrance's threshold and lead into the stairs. */
typedef struct Dm2Flight {
    const Dm2Frame *frame;
    float x, z, right[2], in[2];
} Dm2Flight;

static void flight_point(const Dm2Flight *f, float across, float in, float out[2])
{
    out[0] = f->x + across * f->right[0] + in * f->in[0];
    out[1] = f->z + across * f->right[1] + in * f->in[1];
}

static void flight_face(const Dm2Flight *f, const float at[3], const float u[3],
    const float v[3], const float normal[3], const float corners[4], int kind)
{
    Dm2Face face = { {0}, {0}, {0}, {0}, {0}, kind };
    float p[2];
    flight_point(f, at[0], at[2], p);
    face.corner[0] = p[0]; face.corner[1] = at[1]; face.corner[2] = p[1];
    for (int i = 0; i < 2; ++i) {
        const int k = i * 2;
        face.u[k] = u[0] * f->right[i] + u[2] * f->in[i];
        face.v[k] = v[0] * f->right[i] + v[2] * f->in[i];
        face.normal[k] = normal[0] * f->right[i] + normal[2] * f->in[i];
    }
    face.u[1] = u[1]; face.v[1] = v[1]; face.normal[1] = normal[1];
    memcpy(face.corners, corners, sizeof(face.corners));
    add_face(f->frame, &face);
}

/* A square beam that rises evenly from one end to the other. */
static void flight_beam(const Dm2Flight *f, float across, float y, float in,
                        float rise, float length, float half)
{
    static const float none[4] = { 0, 0, 0, 0 };
    const float slope = sqrtf(rise * rise + length * length);
    const float up[3] = { 0, length / slope, -rise / slope };
    for (int side = -1; side <= 1; side += 2) {
        flight_face(f, (float[3]){ across + (float)side * half, y - half * up[1], in - half * up[2] },
            (float[3]){ 0, rise, length }, (float[3]){ 0, 2 * half * up[1], 2 * half * up[2] },
            (float[3]){ (float)side, 0, 0 }, none, 4);
        flight_face(f, (float[3]){ across - half, y + (float)side * half * up[1],
                                   in + (float)side * half * up[2] },
            (float[3]){ 0, rise, length }, (float[3]){ 2 * half, 0, 0 },
            (float[3]){ 0, (float)side * up[1], (float)side * up[2] }, none, 4);
    }
    flight_face(f, (float[3]){ across - half, y - half * up[1], in - half * up[2] },
        (float[3]){ 2 * half, 0, 0 }, (float[3]){ 0, 2 * half * up[1], 2 * half * up[2] },
        (float[3]){ 0, 0, -1 }, none, 4);
}

static void add_stairs(const Dm2Frame *frame, float x, float z, int entrance, int up)
{
    enum { STEPS = 7 };
    static const float aside[4] = { 0, 1, 0, -1 }, ahead[4] = { 1, 0, -1, 0 };
    static const float none[4] = { 0, 0, 0, 0 }, wall[4] = { 0, 1, 0, 0 };
    const float ground = -DM2_SCENE_GROUND, roof = DM2_SCENE_ROOF;
    const float way = up ? 1.0f : -1.0f, tread = 0.13f, rise = 0.1f;
    const float low = up ? ground : ground - STEPS * rise;
    const float high = up ? roof + 0.6f : roof;
    Dm2Frame straight = *frame;
    Dm2Flight f = { &straight, x + 0.5f * aside[entrance], z + 0.5f * ahead[entrance],
        { -ahead[entrance], aside[entrance] }, { -aside[entrance], -ahead[entrance] } };
    straight.cave = 0; /* cut stone, also in a cave */
    for (int side = -1; side <= 1; side += 2)
        flight_face(&f, (float[3]){ 0.5f * (float)side, low, 0 }, (float[3]){ 0, 0, 1 },
            (float[3]){ 0, high - low, 0 }, (float[3]){ -(float)side, 0, 0 }, wall, 0);
    flight_face(&f, (float[3]){ -0.5f, low, 1 }, (float[3]){ 1, 0, 0 },
        (float[3]){ 0, high - low, 0 }, (float[3]){ 0, 0, -1 },
        (float[4]){ 1, 1, 0, 0 }, 0);
    flight_face(&f, (float[3]){ -0.5f, ground, 0 }, (float[3]){ 1, 0, 0 },
        (float[3]){ 0, 0, 0.09f }, (float[3]){ 0, 1, 0 }, none, 3);
    for (int i = 0; i < STEPS; ++i) {
        const float in = 0.09f + (float)i * tread;
        const float from = ground + way * rise * (float)i;
        /* Going up, the riser comes before its tread. */
        flight_face(&f, (float[3]){ -0.5f, up ? from : from - rise, in },
            (float[3]){ 1, 0, 0 }, (float[3]){ 0, rise, 0 }, (float[3]){ 0, 0, -way },
            (float[4]){ 0, 0, 1, 0 }, 3);
        flight_face(&f, (float[3]){ -0.5f, from + way * rise, in }, (float[3]){ 1, 0, 0 },
            (float[3]){ 0, 0, tread }, (float[3]){ 0, 1, 0 },
            (float[4]){ 0, 0, up ? 0.0f : 1.0f, up ? 1.0f : 0.0f }, 3);
    }
    if (up) {
        /* The lintel, seen from below, and its back. */
        flight_face(&f, (float[3]){ -0.5f, roof, 0 }, (float[3]){ 1, 0, 0 },
            (float[3]){ 0, 0, 0.12f }, (float[3]){ 0, -1, 0 }, none, 3);
        flight_face(&f, (float[3]){ -0.5f, roof, 0.12f }, (float[3]){ 1, 0, 0 },
            (float[3]){ 0, 0.6f, 0 }, (float[3]){ 0, 0, 1 }, none, 0);
    } else {
        /* The vault follows the steps down. */
        flight_face(&f, (float[3]){ -0.5f, roof, 0 }, (float[3]){ 1, 0, 0 },
            (float[3]){ 0, -0.72f, 1 }, (float[3]){ 0, -0.81f, -0.58f }, none, 0);
    }
    for (int side = -1; side <= 1; side += 2) {
        const float across = 0.42f * (float)side;
        flight_beam(&f, across, ground + 0.27f, 0.06f, way * 0.72f, 0.94f, 0.022f);
        /* The end block that holds the rail to the wall. */
        flight_beam(&f, across + 0.012f * (float)side, ground + 0.265f, 0.0f,
                    0.0f, 0.10f, 0.036f);
    }
}

/* The opening above or below a ladder, beside the ladder's wall. Those are
 * painted into WALL_GFX 60, 121 and 125 (roof) and 59, 61 and 122 (floor). */
static int find_hatch(const DM2_ModernScene *scene, float x, float z, int above, float hole[4])
{
    for (int i = 0; i < scene->fixture_count; ++i) {
        const DM2_ModernFixture *f = &scene->fixtures[i];
        const int up = f->type == 60 || f->type == 121 || f->type == 125;
        const int down = f->type == 33 || f->type == 59 || f->type == 61 || f->type == 122;
        const float middle_x = f->x + (f->wall == 2 ? -0.5f : f->wall == 3 ? 0.5f : 0.0f);
        const float middle_z = f->z - (f->wall == 1 ? 0.5f : 0.0f);
        /* The pole in a cave stands in a round hole. */
        const int round = f->type == 33;
        const float edge = (round ? 0.45f : 0.3f) * f->out + (above ? 0.012f : 0.0f);
        const float depth = round ? 0.66f : 0.44f, half = round ? 0.33f : 0.23f;
        if (!(above ? up : down) || f->wall < 1 || f->wall > 3 ||
            fabsf(middle_x - x - 0.5f) > 0.1f || fabsf(middle_z - z - 0.5f) > 0.1f) continue;
        hole[0] = f->wall == 3 ? edge : f->wall == 2 ? 1 - edge - depth : 0.5f - half;
        hole[1] = f->wall == 3 ? edge + depth : f->wall == 2 ? 1 - edge : 0.5f + half;
        hole[2] = f->wall == 1 ? 1 - edge - depth : 0.5f - half;
        hole[3] = f->wall == 1 ? 1 - edge : 0.5f + half;
        return 1;
    }
    return 0;
}

/* A floor or roof square with a shaft in it. `hole` is the opening within the
 * square: left, right, near and far. `end` is where the shaft stops. */
static void add_shaft(const Dm2Frame *frame, float x, float z, const float hole[4],
                      float level, float end, int kind)
{
    const float up = kind == 1 ? 1.0f : -1.0f;
    const float a = x + hole[0], b = x + hole[1], c = z + hole[2], d = z + hole[3];
    const float wide = b - a, deep = d - c, drop = end - level;
    /* A narrow hatch is dark from its edge on. */
    const int narrow = wide < 0.6f;
    const float none[4] = { 0, 0, 0, 0 }, foot[4] = { narrow ? 1.3f : 1, narrow ? 1.3f : 1,
                                                      narrow ? 1.5f : 0, narrow ? 1.5f : 1 };
    const float strips[4][4] = { {x, z, 1, hole[2]}, {x, d, 1, 1 - hole[3]},
                                 {x, c, hole[0], deep}, {b, c, 1 - hole[1], deep} };
    const float sides[4][6] = { {a, c, wide, 0, 0, 1}, {a, d, wide, 0, 0, -1},
                                {a, c, 0, deep, 1, 0}, {b, c, 0, deep, -1, 0} };
    for (int i = 0; i < 4; ++i) {
        Dm2Face rimFace = { {strips[i][0], level, strips[i][1]}, {strips[i][2],0,0},
            {0,0,strips[i][3]}, {0,up,0}, {0}, kind };
        Dm2Face side = { {sides[i][0], level, sides[i][1]},
            {sides[i][2],0,sides[i][3]}, {0,drop,0}, {sides[i][4],0,sides[i][5]}, {0}, 0 };
        memcpy(rimFace.corners, none, sizeof(none));
        memcpy(side.corners, foot, sizeof(foot));
        add_face(frame, &rimFace);
        add_face(frame, &side);
    }
    {
        Dm2Face bottom = { {a, end, c}, {wide,0,0}, {0,0,deep}, {0,up,0}, {1,1,1,1}, kind };
        add_face(frame, &bottom);
    }
}

/* A pit in a cave, or the hole above one: a round shaft with an uneven rim.
 * Out of doors it is a hole in brown earth. */
static void add_cave_shaft(const Dm2Frame *frame, float x, float z, float level, float end, int kind, int earth,
                           const float *hole)
{
    enum { ROUND = 48, RINGS = 5, DOWN = 8, ROWS = RINGS + DOWN };
    const float up = kind == 1 ? 1.0f : -1.0f;
    const Dm2Face floor = { {x, level, z}, {1,0,0}, {0,0,1}, {0,up,0}, {0}, kind };
    const Dm2Face bottom = { {x, end, z}, {1,0,0}, {0,0,1}, {0,up,0}, {1,hole || earth ? 1 : 2.2f,1,1}, kind };
    const int mx = (int)floorf(frame->x + (x + 0.5f) * frame->right[0] + (z + 0.5f) * frame->ahead[0] + 0.5f);
    const int my = (int)floorf(frame->y + (x + 0.5f) * frame->right[1] + (z + 0.5f) * frame->ahead[1] + 0.5f);
    const float first = 6.2831853f * hash3(mx, my, kind, 171), second = 6.2831853f * hash3(mx, my, kind, 172);
    const float cx = hole ? 0.5f * (hole[0] + hole[1]) : 0.5f, cz = hole ? 0.5f * (hole[2] + hole[3]) : 0.5f;
    const float size = hole ? (hole[1] - hole[0]) / 0.87f : 1.0f;
    /* The light of the cave reaches only the rim: the original's pits are black. */
    const float dark = hole ? 1.0f : 0.0f;
    const int black = !hole && !earth;
    Dm2Vertex (*grid)[ROUND + 1], *v;
    if (s_dm2gl.count > s_dm2gl.limit) return;
    grid = malloc((ROWS + 2) * sizeof(*grid));
    v = grid ? more_vertices(6 * ROUND * ROWS) : NULL;
    if (!v) { free(grid); return; }
    for (int i = 0; i <= ROUND; ++i) {
        /* Every eighth of a turn meets a corner of the square. */
        const float even = 6.2831853f * (float)i / ROUND, reach = 0.5f / fmaxf(fabsf(cosf(even)), fabsf(sinf(even)));
        const float turn = atan2f(0.5f + reach * sinf(even) - cz, 0.5f + reach * cosf(even) - cx);
        const float c = cosf(turn), q = sinf(turn);
        /* The shape belongs to the map, so that a turn does not change it. */
        const float way = atan2f(c * frame->right[1] + q * frame->ahead[1], c * frame->right[0] + q * frame->ahead[0]);
        const float rim = size * (0.435f + 0.015f * sinf(3 * way + first) + 0.010f * sinf(7 * way + second));
        const float edge = hypotf(0.5f + reach * cosf(even) - cx, 0.5f + reach * sinf(even) - cz);
        const Dm2Face side = { {x + cx + rim * c, level, z + cz + rim * q}, {-q,0,c}, {0,end - level,0},
                               {-c,0,-q}, {dark,dark,dark,black ? 3.0f : 1.0f}, 0 };
        for (int j = 0; j <= RINGS; ++j) {
            const float r = edge + (rim - edge) * (float)j / RINGS;
            put_vertex(frame, &floor, cx + r * c, cz + r * q, &grid[j][i]);
        }
        for (int j = 0; j <= DOWN; ++j) {
            Dm2Vertex *p = &grid[RINGS + 1 + j][i];
            put_vertex(frame, &side, 0, (float)j / DOWN, p);
            p->across[0] = -q; p->across[1] = 0; p->across[2] = c;
            p->uv[0] = even * 0.405f / 1.5f;
            p->local[0] = 0.5f;
            if (black) p->local[1] = 0.74f + 0.26f * fminf(1.0f, 4.0f * (float)j / DOWN);
            if (earth) {
                static const uint8_t soil[4] = { 92, 52, 34, 128 };
                p->kind = 3;
                memcpy(p->paint, soil, sizeof(soil));
            }
        }
    }
    for (int j = 0; j < ROWS + 1; ++j) {
        static const int spots[6][2] = { {0,0}, {1,0}, {1,1}, {0,0}, {1,1}, {0,1} };
        if (j == RINGS) continue; /* from the floor to the shaft */
        for (int i = 0; i < ROUND; ++i)
            for (int k = 0; k < 6; ++k) *v++ = grid[j + spots[k][1]][i + spots[k][0]];
    }
    free(grid);
    add_face(frame, &bottom);
}

/* One leaf or blade: a card with its own outline in the shader. */
static void add_card(const float root[3], const float u[3], const float v[3],
                     const float normal[3], float tone, float shade, int kind)
{
    static const float spots[6][2] = { {-1,0}, {1,0}, {1,1}, {-1,0}, {1,1}, {-1,1} };
    Dm2Vertex *p = more_vertices(6);
    if (!p) return;
    for (int k = 0; k < 6; ++k, ++p) {
        memset(p, 0, sizeof(*p));
        for (int i = 0; i < 3; ++i) {
            p->at[i] = root[i] + u[i] * spots[k][0] + v[i] * spots[k][1];
            p->flat[i] = root[i];
            p->normal[i] = normal[i];
            p->across[i] = u[i];
            p->along[i] = v[i];
        }
        p->local[0] = spots[k][0];
        p->local[1] = spots[k][1];
        p->corners[0] = tone;
        p->corners[1] = shade;
        p->kind = (float)kind;
    }
}

/* A color of its own. NULL stands for the pigment of the walls. metal 1 is
 * smooth and mirrors the light, 2 shines by itself, 3 is
 * worn smooth, 4 is cloth and 5 is mail. */
typedef struct Dm2Paint { float color[3]; int metal; } Dm2Paint;

static void add_twig(const float from[3], const float to[3], float r0, float r1, const Dm2Paint *paint);
static void add_branch(const float (*knots)[4], int count, int fine, int sides, const Dm2Paint *paint);

/* The hedges in the mist are thick vines: they grip the ground with roots,
 * wind up over each other and curl at the end. a runs along the wall, b up.
 * The distance changes only how finely they are drawn, never their way. */
enum { VINE_KNOTS = 15 };
/* The Amiga and FM Towns editions have red-brown vines in every hedge. */
static const Dm2Paint s_redBark = { {1.10f, 0.50f, 0.21f}, 3 };

static void vine_knot(const Dm2Face *face, int turned, float a, float b, float out, float thick, float knot[4])
{
    for (int k = 0; k < 3; ++k)
        knot[k] = face->corner[k] + face->u[k] * (turned ? 1.0f - a : a) + face->v[k] * b + face->normal[k] * out;
    knot[3] = thick;
}

static void add_vine(const Dm2Face *face, int mx, int my, int id, int turned, int fine, int sides,
                     float a, float b, float way, float length, float thick, float out)
{
    static const Dm2Paint bark[2] = { { {0.60f, 0.47f, 0.29f}, 3 }, { {0.42f, 0.33f, 0.22f}, 3 } };
    const float wind = hash3(mx, my, id, 181) < 0.5f ? -1.0f : 1.0f, step = length / (float)(VINE_KNOTS - 1);
    const int high = b > 0.3f; /* it starts among the leaves, so its foot shows */
    float knots[VINE_KNOTS][4];
    for (int n = 0; n < VINE_KNOTS; ++n) {
        const float t = (float)n / (float)(VINE_KNOTS - 1);
        vine_knot(face, turned, a, b, out, thick * (n + 1 == VINE_KNOTS || (high && !n) ? 0.06f : 1.0f - 0.78f * t), knots[n]);
        way += 1.5f * (hash3(mx, my, 64 * id + n, 182) - 0.5f) + wind * (0.10f + 1.3f * t * t * t);
        /* What sinks turns up again, and nothing leaves the wall. */
        if (b < 0.10f && n > 3 && sinf(way) < 0.2f) way += cosf(way) < 0 ? -0.7f : 0.7f;
        if ((a < 0.05f && cosf(way) < 0) || (a > 0.95f && cosf(way) > 0)) way = 3.1415927f - way;
        a += step * cosf(way);
        b += step * sinf(way) * (b > 0.98f ? 0.55f : 1.0f);
        out += (0.055f + 0.05f * hash3(mx, my, 64 * id + n, 183) - out) * 0.35f;
    }
    add_branch(knots, VINE_KNOTS, fine, sides, s_dm2gl.sixteen ? &s_redBark : &bark[id & 1]);
}

static void add_vines(const Dm2Face *face, int mx, int my, int turned, float distance)
{
    const int close = distance < 2.2f, middle = distance < 3.6f;
    const int fine = close ? 2 : 1, sides = close ? 8 : middle ? 6 : 4;
    for (int i = 0; i < 7; ++i) {
        static const Dm2Paint bark = { {0.55f, 0.43f, 0.27f}, 3 };
        const float a = ((float)i + 0.2f + 0.6f * hash3(mx, my, i, 184)) / 7.0f;
        const float thick = 0.018f + 0.020f * hash3(mx, my, i, 185);
        add_vine(face, mx, my, i, turned, fine, sides, a, 0.05f, 1.5708f + 1.3f * (hash3(mx, my, i, 186) - 0.5f),
                 0.75f + 0.75f * hash3(mx, my, i, 187), thick, 0.10f);
        /* Roots on the ground. */
        for (int k = 0; k < 4; ++k) {
            static const float low[4] = { 0.085f, 0.045f, 0.012f, -0.012f };
            const float fan = ((float)k - 1.5f + 0.7f * (hash3(mx, my, 8 * i + k, 188) - 0.5f)) * 0.75f;
            const float reach = 0.07f + 0.08f * hash3(mx, my, 8 * i + k, 189);
            float knots[4][4];
            for (int n = 0; n < 4; ++n) {
                const float t = (float)n / 3.0f;
                vine_knot(face, turned, a + sinf(fan) * reach * 1.5f * t, low[n], 0.10f + cosf(fan) * reach * t,
                          thick * (1.0f - 0.25f * (float)n), knots[n]);
            }
            add_branch(knots, 4, 1, middle ? 6 : 4, s_dm2gl.sixteen ? &s_redBark : &bark);
        }
    }
    /* Thin ones that stand up above the leaves. */
    for (int i = 0; middle && i < 10; ++i)
        add_vine(face, mx, my, 20 + i, turned, 1, 4, hash3(mx, my, i, 190), 0.72f + 0.2f * hash3(mx, my, i, 191),
                 1.5708f + 1.6f * (hash3(mx, my, i, 192) - 0.5f), 0.20f + 0.20f * hash3(mx, my, i, 193), 0.008f, 0.08f);
}

/* Crooked stems at the foot of a hedge wall. Leaves are few down there. */
static void add_stems(const Dm2Face *face, int mx, int my, float distance)
{
    static const Dm2Paint bark = { {0.62f, 0.50f, 0.42f}, 0 };
    const int count = distance < 2.2f ? 17 : 11, parts = distance < 2.2f ? 7 : distance < 3.6f ? 5 : 3;
    for (int i = 0; i < count; ++i) {
        float a = ((float)i + 0.8f * hash3(mx, my, i, 171)) / (float)count, b = -0.01f;
        float out = 0.065f + 0.045f * hash3(mx, my, i, 172), at[2][3];
        float lean = 0.7f * (hash3(mx, my, i, 173) - 0.5f);
        const float thick = 0.010f + 0.012f * hash3(mx, my, i, 174);
        const float tall = 0.24f + 0.34f * hash3(mx, my, i, 175);
        for (int n = 0; n <= parts; ++n) {
            const float t = (float)n / (float)parts;
            for (int k = 0; k < 3; ++k)
                at[1][k] = face->corner[k] + face->u[k] * a + face->v[k] * b + face->normal[k] * out;
            if (n) add_twig(at[0], at[1], thick * (1.25f - t), thick * (1.0f - t) + 0.003f, &bark);
            memcpy(at[0], at[1], sizeof(at[0]));
            lean = 0.6f * lean + 2.2f * (hash3(mx, my, 16 * i + n, 176) - 0.5f);
            a += lean * tall / (float)parts;
            b += tall / (float)parts;
            out += 0.03f * (hash3(mx, my, 16 * i + n, 177) - 0.6f);
        }
    }
}

/* Leaves in front of a hedge wall. The place in the map picks each leaf. */
static void add_leaves(const Dm2Frame *frame, const Dm2Face *face, float distance)
{
    const float mid[2] = { face->corner[0] + 0.5f * face->u[0], face->corner[2] + 0.5f * face->u[2] };
    const int mx = (int)lroundf(2.0f * (frame->x + mid[0] * frame->right[0] + mid[1] * frame->ahead[0]));
    const int my = (int)lroundf(2.0f * (frame->y + mid[0] * frame->right[1] + mid[1] * frame->ahead[1]));
    const float ux = face->u[0] * frame->right[0] + face->u[2] * frame->ahead[0];
    const float uy = face->u[0] * frame->right[1] + face->u[2] * frame->ahead[1];
    const int turned = ux + uy < 0;
    const int count = distance < 2.2f ? 1900 : distance < 3.6f ? 1150 : 650;
    const float grow = distance < 2.2f ? 1.0f : distance < 3.6f ? 1.25f : 1.6f;
    if (s_dm2gl.count > s_dm2gl.limit) return;
    if (frame->vines || s_dm2gl.sixteen) add_vines(face, mx, my, turned, distance);
    else add_stems(face, mx, my, distance);
    for (int i = 0; i < count; ++i) {
        float a = hash3(mx, my, i, 71) * 1.12f - 0.06f, b = hash3(mx, my, i, 72);
        const float out = hash3(mx, my, i, 73), turn = (hash3(mx, my, i, 74) - 0.5f) * 2.4f;
        const float lean = 0.25f + 0.75f * hash3(mx, my, i, 75);
        const float size = (0.015f + 0.021f * hash3(mx, my, i, 76)) * grow;
        const float bulge = 0.5f + 0.5f * noise3((float[3]){ 0.5f * (float)mx + a, b * 1.5f,
                                                 0.5f * (float)my }, 4.0f, 4.0f, 77);
        const float deep = 0.62f * (0.02f + 0.13f * out) * (0.45f + 0.75f * bulge);
        float root[3], u[3], v[3], n[3];
        /* The foot is open and dark. */
        if (hash3(mx, my, i, 79) > (frame->vines ? 0.20f + 1.05f * b : 0.16f + 3.2f * b)) continue;
        if (turned) a = 1.0f - a;
        b = b * 1.02f - 0.01f + 0.05f * bulge * (b > 0.9f);
        for (int k = 0; k < 3; ++k) {
            root[k] = face->corner[k] + face->u[k] * a + face->v[k] * b + face->normal[k] * deep;
            /* The leaf hangs down and away from the hedge. */
            n[k] = face->normal[k] * (1.0f - 0.5f * lean) + (k == 1 ? 0.75f * lean : 0.0f) +
                face->u[k] * 0.45f * turn;
        }
        normalize3(n);
        for (int k = 0; k < 3; ++k)
            v[k] = face->u[k] * sinf(turn) - (k == 1 ? cosf(turn) : 0.0f) + face->normal[k] * 0.45f * lean;
        normalize3(v);
        cross3(n, v, u);
        normalize3(u);
        for (int k = 0; k < 3; ++k) { v[k] *= size * 2.1f; u[k] *= size * 0.62f; }
        add_card(root, u, v, n, hash3(mx, my, i, 78), 0.08f + 1.05f * out * out * (0.25f + 0.75f * bulge), 5);
    }
}

/* Loose items press the grass down, or the nearest blades would hide them. */
enum { DM2_LAID = 24 };

/* The place and half the width of each item that lies on the ground. */
static void find_laid(const DM2_ModernScene *scene, float laid[DM2_LAID][3])
{
    int count = 0;
    memset(laid, 0, DM2_LAID * sizeof(*laid));
    for (int i = 0; i < scene->body_count && count < DM2_LAID; ++i) {
        const DM2_ModernBody *b = &scene->bodies[i];
        if ((!b->kind && b->model <= 200) || b->y > 0.07f - DM2_SCENE_GROUND) continue;
        laid[count][0] = b->x;
        laid[count][1] = b->z;
        laid[count++][2] = 0.02f + 0.5f / 125.4f * (b->kind ? fabsf(b->width) * (b->part > 0 ? b->part : 1.0f)
                                                            : b->size);
    }
}

/* The Amiga and FM Towns editions have crooked roots all over the grass. */
static void add_roots(const Dm2Frame *frame, const float laid[DM2_LAID][3], int mx, int my,
                      float x, float z, float distance)
{
    for (int i = 0; i < 9; ++i) {
        float wx = 0.8f * (hash3(mx, my, i, 201) - 0.5f), wy = 0.8f * (hash3(mx, my, i, 202) - 0.5f);
        float way = 6.2832f * hash3(mx, my, i, 203), knots[6][4];
        const float thick = 0.010f + 0.008f * hash3(mx, my, i, 204), step = 0.035f + 0.025f * hash3(mx, my, i, 205);
        const float wind = hash3(mx, my, i, 206) < 0.5f ? -0.55f : 0.55f;
        int hides = 0;
        for (int n = 0; n < 6; ++n) {
            const float t = (float)n / 5.0f;
            knots[n][0] = x + wx * frame->right[0] + wy * frame->right[1];
            knots[n][1] = -DM2_SCENE_GROUND - 0.012f + 0.050f * sinf(3.1416f * t);
            knots[n][2] = z + wx * frame->ahead[0] + wy * frame->ahead[1];
            knots[n][3] = thick * (n < 5 ? 1.0f - 0.7f * t : 0.06f);
            way += wind + 0.8f * (hash3(mx, my, 16 * i + n, 207) - 0.5f);
            wx += step * cosf(way);
            wy += step * sinf(way);
            /* None lies over an item. */
            for (int k = 0; k < DM2_LAID && laid[k][2] > 0; ++k)
                hides |= hypotf(knots[n][0] - laid[k][0], knots[n][2] - laid[k][1]) < laid[k][2] + thick;
        }
        if (!hides) add_branch(knots, 6, distance < 2.5f ? 2 : 1, distance < 2.5f ? 6 : 4, &s_redBark);
    }
}

static void add_grass(const Dm2Frame *frame, const float laid[DM2_LAID][3], float x, float z)
{
    const float distance = z + DM2_SCENE_EYE;
    const int mx = (int)lroundf(frame->x + x * frame->right[0] + z * frame->ahead[0]);
    const int my = (int)lroundf(frame->y + x * frame->right[1] + z * frame->ahead[1]);
    const int count = distance < 2.0f ? 3200 : distance < 3.0f ? 2200 : distance < 4.2f ? 1000 : 0;
    if (s_dm2gl.count > s_dm2gl.limit) return;
    if (s_dm2gl.sixteen && count) add_roots(frame, laid, mx, my, x, z, distance);
    for (int i = 0; i < count; ++i) {
        const float wx = hash3(mx, my, i, 81) - 0.5f, wy = hash3(mx, my, i, 82) - 0.5f;
        float tall = (0.022f + 0.040f * hash3(mx, my, i, 83)) *
            (0.6f + 0.5f * noise3((float[3]){ (float)mx + wx, 0, (float)my + wy }, 3.0f, 1.0f, 84));
        const float bend = (hash3(mx, my, i, 85) - 0.5f) * 0.9f;
        const float root[3] = { x + wx * frame->right[0] + wy * frame->right[1], -DM2_SCENE_GROUND,
                                z + wx * frame->ahead[0] + wy * frame->ahead[1] };
        for (int k = 0; k < DM2_LAID && laid[k][2] > 0; ++k)
            if (fabsf(root[0] - laid[k][0]) < laid[k][2] && root[2] < laid[k][1] + 0.05f &&
                root[2] > laid[k][1] - 0.16f) { tall *= 0.3f; break; }
        const float u[3] = { distance < 2.0f ? 0.0040f : 0.0062f, 0, 0 };
        const float v[3] = { bend * tall, tall, 0.35f * bend * tall };
        add_card(root, u, v, (float[3]){ 0.3f * bend, 0.85f, -0.45f }, hash3(mx, my, i, 86), 1.0f, 6);
    }
}

/* Part of a wall, from (a, b) to (c, d) in shares of its width and height. */
static void add_part(const Dm2Frame *frame, const Dm2Face *wall, float a, float b,
                     float c, float d)
{
    const int first = s_dm2gl.count;
    Dm2Face part = *wall;
    for (int i = 0; i < 3; ++i) {
        part.corner[i] += wall->u[i] * a + wall->v[i] * b;
        part.u[i] *= c - a;
        part.v[i] *= d - b;
    }
    add_face(frame, &part);
    /* The dark corners belong to the whole wall. */
    for (int i = first; i < s_dm2gl.count; ++i) {
        Dm2Vertex *v = &s_dm2gl.vertices[i];
        v->local[0] = a + (c - a) * v->local[0];
        v->local[1] = b + (d - b) * v->local[1];
    }
}

/* Cave rock is bent in every direction. Around an opening it stays level with
 * what belongs to the hole, which stands out 0.14 (add_view). `off` is the
 * normal by which put_vertex has moved `flat`. */
static void hold_opening(const Dm2Face *wall, const DM2_ModernNiche *niche, float middle, int start,
                         const float off[3])
{
    const int front = off == wall->normal;
    /* At its edges the wall still meets the rock around it. */
    const float aside = fmaxf(0.02f, fminf(0.22f, 0.5f - fabsf(middle - 0.5f) - niche->half));
    const float over = fmaxf(0.02f, fminf(0.22f, wall->corner[1] + wall->v[1] - niche->high));
    const float under = fmaxf(0.02f, fminf(0.22f, niche->low - wall->corner[1]));
    for (int i = start; i < s_dm2gl.count; ++i) {
        Dm2Vertex *v = &s_dm2gl.vertices[i];
        float along = -middle, away;
        for (int k = 0; k < 3; k += 2) along += (v->flat[k] - wall->corner[k]) * wall->u[k];
        away = hypotf(fmaxf(0, fabsf(along) - niche->half) / aside,
                      fmaxf(0, fmaxf((v->flat[1] - niche->high) / over, (niche->low - v->flat[1]) / under)));
        if (away >= 1) continue;
        away = 1 - away * away * (3 - 2 * away);
        for (int k = 0; k < 3; ++k) {
            v->at[k] += away * (v->flat[k] - 0.02f * off[k] + 0.135f * wall->normal[k] - v->at[k]);
            if (front) v->normal[k] += 0.7f * away * (wall->normal[k] - v->normal[k]);
        }
    }
}

/* A wall with an alcove: eight pieces around the opening and a box in it. */
static void add_niche(const Dm2Frame *frame, const Dm2Face *wall,
                      const DM2_ModernNiche *niche, int shallow)
{
    const int rock = niche->kind == 1 || niche->kind == 2;
    const float deep = shallow ? 0.21f : rock ? 0.38f : 0.34f;
    /* The right of a wall, as wall_at has it. */
    const float right = niche->side == 0 ? wall->u[0] : niche->side == 1 ? -wall->u[2] : wall->u[2];
    const float middle = 0.5f + (right < 0 ? -niche->across : niche->across);
    const float across[4] = { 0, middle - niche->half, middle + niche->half, 1 };
    const float height = wall->v[1];
    const float up[4] = { 0, (niche->low - wall->corner[1]) / height,
                          (niche->high - wall->corner[1]) / height, 1 };
    /* The back is a little smaller, as in the pictures. */
    const float draw = rock ? 0.05f : 0.015f;
    const int start = s_dm2gl.count, round = niche->kind == 2 && frame->cave;
    float at[2][2][2][3], in[3];
    int first;
    for (int j = 0; j < 3 && !round; ++j)
        for (int i = 0; i < 3; ++i)
            if (i != 1 || j != 1)
                add_part(frame, wall, across[i], up[j], across[i + 1], up[j + 1]);
    if (round) add_face(frame, wall);
    if (niche->kind == 3) {
        /* The wall goes on around the arch of wall_drum. */
        static const float edge[3][2] = { {0, 58}, {42, 47}, {19, 30} };
        for (int i = 0; i < 2; ++i)
            for (int n = 0; n < 2; ++n) {
                Dm2Vertex *v = more_vertices(3);
                if (!v) break;
                for (int k = 0; k < 3; ++k) {
                    const float x = k ? edge[n + k - 1][0] / 160 : 0;
                    const float wide = x > 0 ? x : niche->half;
                    const float y = k ? (DM2_SCENE_HORIZON - edge[n + k - 1][1]) / 160 : niche->high;
                    put_vertex(frame, wall, middle + (i ? wide : -wide), (fminf(y, niche->high) + 0.003f - wall->corner[1]) / height, &v[k]);
                }
            }
    }
    if (frame->cave) hold_opening(wall, niche, middle, start, wall->normal);
    if (round) {
        /* A worn hole has no corners. Triangles inside it go, and those on its
         * edge are drawn back to it. Its rim is in wall_cave_hole. */
        const float mid = 0.5f * (niche->low + niche->high), tall = 0.5f * (niche->high - niche->low);
        int kept = start;
        for (int n = start; n + 2 < s_dm2gl.count; n += 3) {
            Dm2Vertex *v = &s_dm2gl.vertices[n];
            float back[3];
            int inside = 0;
            for (int k = 0; k < 3; ++k) {
                const float x = (v[k].flat[0] - wall->corner[0]) * wall->u[0] +
                    (v[k].flat[2] - wall->corner[2]) * wall->u[2] - middle;
                const float share = powf(fabsf(x) / niche->half, 3) + powf(fabsf(v[k].flat[1] - mid) / tall, 3);
                back[k] = share < 1 ? powf(fmaxf(share, 1e-3f), -1.0f / 3.0f) - 1 : 0;
                inside += share < 1;
            }
            if (inside == 3) continue;
            for (int k = 0; k < 3; ++k) {
                const float x = (v[k].flat[0] - wall->corner[0]) * wall->u[0] +
                    (v[k].flat[2] - wall->corner[2]) * wall->u[2] - middle;
                const float y = back[k] * (v[k].flat[1] - mid);
                v[k].at[1] += y;
                v[k].flat[1] += y;
                for (int i = 0; i < 3; i += 2) {
                    v[k].at[i] += back[k] * x * wall->u[i];
                    v[k].flat[i] += back[k] * x * wall->u[i];
                }
            }
            if (kept != n) memmove(&s_dm2gl.vertices[kept], v, 3 * sizeof(*v));
            kept += 3;
        }
        s_dm2gl.count = kept;
    }
    for (int i = 0; i < 3; ++i) in[i] = -wall->normal[i];
    for (int back = 0; back < 2; ++back)
        for (int j = 0; j < 2; ++j)
            for (int i = 0; i < 2; ++i)
                for (int k = 0; k < 3; ++k)
                    at[back][j][i][k] = wall->corner[k] +
                        wall->u[k] * (across[i + 1] + (float)back * draw * (i ? -1.0f : 1.0f)) +
                        wall->v[k] * up[j + 1] + in[k] * (back ? deep : round ? 0.05f : 0.0f) -
                        (k == 1 ? (float)(back * j) * draw : 0.0f);
    first = s_dm2gl.count;
    for (int side = 0; side < 5; ++side) {
        /* Back, sill, lintel and the two cheeks, by corner and two edges. */
        const float *c = side == 0 ? at[1][0][0] : side == 1 ? at[0][0][0]
                       : side == 2 ? at[0][1][0] : side == 3 ? at[0][0][0] : at[0][0][1];
        const float *u = side == 0 ? at[1][0][1] : side == 1 ? at[0][0][1]
                       : side == 2 ? at[0][1][1] : side == 3 ? at[1][0][0] : at[1][0][1];
        const float *v = side == 0 ? at[1][1][0] : side == 1 ? at[1][0][0]
                       : side == 2 ? at[1][1][0] : side == 3 ? at[0][1][0] : at[0][1][1];
        Dm2Face face = { .kind = rock ? 0 : 3 };
        for (int k = 0; k < 3; ++k) {
            face.corner[k] = c[k];
            face.u[k] = u[k] - c[k];
            face.v[k] = v[k] - c[k];
            face.normal[k] = side == 0 ? wall->normal[k]
                : side == 1 ? (float)(k == 1) : side == 2 ? -(float)(k == 1)
                : wall->u[k] * (side == 3 ? 1.0f : -1.0f);
        }
        if (rock && (side == 1 || side == 2)) face.kind = side == 1 ? 1 : 2;
        /* Above 1.2 it is dark inside, which a wide hollow in a cave is not. */
        for (int k = 0; k < 4; ++k) face.corners[k] = rock && niche->half > 0.25f ? 0.9f : k == 1 && (round || niche->kind == 3) ? (round ? 2.1f : 1.75f) : s_dm2gl.sixteen && !rock ? 1.0f : 1.45f;
        /* Only the edges at the back are corners. */
        if (side == 1 || side == 2) face.corners[2] = 0;
        if (side > 2) face.corners[0] = 0;
        {
            const int begun = s_dm2gl.count;
            add_face(frame, &face);
            if (frame->cave) hold_opening(wall, niche, middle, begun, face.normal);
        }
    }
    /* Light arrives through the opening, so ask for it at the wall. */
    for (int i = first; i < s_dm2gl.count; ++i) {
        float *flat = s_dm2gl.vertices[i].flat, depth = 0;
        for (int k = 0; k < 3; ++k)
            depth += (flat[k] - wall->corner[k]) * wall->normal[k];
        for (int k = 0; k < 3; ++k) flat[k] += wall->normal[k] * (0.02f - depth);
    }
}

/* Whether something hangs on a side of this block. */
static int has_fixture(const DM2_ModernScene *scene, int row, int column, int side)
{
    for (int i = 0; i < scene->fixture_count; ++i) {
        const DM2_ModernFixture *f = &scene->fixtures[i];
        const int wall = side == 0 ? 1 : side == 1 ? 2 : 3;
        if (f->wall != wall) continue;
        if ((int)lroundf(f->z - (wall == 1 ? 0.5f : 0)) + DM2_SCENE_BEHIND == row &&
            (int)lroundf(f->x + (wall == 2 ? -0.5f : wall == 3 ? 0.5f : 0)) + DM2_SCENE_ASIDE == column) return 1;
    }
    return 0;
}

static void wall_parapet(const DM2_ModernFixture *f);

/* The hedge gives way to the stone posts of a door in the middle of it. */
static void clear_posts(const DM2_ModernScene *scene, const Dm2Face *face, int first, int row, int column)
{
    for (int i = 0; i < scene->fixture_count; ++i) {
        const DM2_ModernFixture *f = &scene->fixtures[i];
        if (f->wall != 7 || (int)lroundf(f->z) != row - DM2_SCENE_BEHIND ||
            (int)lroundf(f->x) != column - DM2_SCENE_ASIDE) continue;
        for (int n = first; n < s_dm2gl.count; ++n) {
            Dm2Vertex *v = &s_dm2gl.vertices[n];
            float along = -0.5f, out = 0, share;
            for (int k = 0; k < 3; k += 2) {
                along += (v->at[k] - face->corner[k]) * face->u[k];
                out += (v->at[k] - face->corner[k]) * face->normal[k];
            }
            share = fminf(1.0f, fmaxf(0.0f, (fabsf(along) - 0.09f) / 0.20f));
            share = 0.10f + 0.90f * share * share * (3 - 2 * share);
            for (int k = 0; k < 3; k += 2) v->at[k] -= face->normal[k] * out * (1 - share);
        }
        return;
    }
}

/* No leaves hang in front of a hollow in the hedge. */
static void clear_hollow(const Dm2Face *face, const DM2_ModernNiche *niche, int first)
{
    const float right = niche->side == 0 ? face->u[0] : niche->side == 1 ? -face->u[2] : face->u[2];
    const float middle = right < 0 ? -niche->across : niche->across;
    int kept = first;
    for (int n = first; n + 2 < s_dm2gl.count; n += 3) {
        const Dm2Vertex *v = &s_dm2gl.vertices[n];
        float across = -0.5f - middle, up = -0.5f * (niche->low + niche->high);
        for (int k = 0; k < 3; ++k) {
            up += v[k].at[1] / 3.0f;
            across += ((v[k].at[0] - face->corner[0]) * face->u[0] + (v[k].at[2] - face->corner[2]) * face->u[2]) / 3.0f;
        }
        across /= niche->half * 1.12f;
        /* Some hang down over its upper edge. */
        up /= (up > 0 ? 0.44f : 0.56f) * (niche->high - niche->low);
        if (across * across + up * up < 1) continue;
        if (kept != n) memmove(&s_dm2gl.vertices[kept], v, 3 * sizeof(*v));
        kept += 3;
    }
    s_dm2gl.count = kept;
}

static void add_wall(const DM2_ModernScene *scene, const Dm2Frame *frame, const Dm2Face *face,
                     int row, int column, int side)
{
    const float mx = face->corner[0] + 0.5f * face->u[0], mz = face->corner[2] + 0.5f * face->u[2];
    const DM2_ModernNiche *niche = NULL;
    for (int i = 0; i < scene->niche_count; ++i)
        if (scene->niches[i].row == row && scene->niches[i].column == column &&
            scene->niches[i].side == side) niche = &scene->niches[i];
    if (niche) {
        /* Alcoves on two sides of one block must not meet inside it. */
        static const int8_t down[4] = { 1, 0, -1, 0 }, over[4] = { 0, 1, 0, -1 };
        int shallow = 0;
        for (int i = 0; i < scene->niche_count; ++i) {
            const DM2_ModernNiche *other = &scene->niches[i];
            shallow |= other->side != side &&
                other->row + down[other->side] == row + down[side] &&
                other->column + over[other->side] == column + over[side];
        }
        add_niche(frame, face, niche, shallow);
    }
    else {
        /* Nothing floats before a hollow in the rock. */
        static const DM2_ModernNiche behind = { 0, 0, 0, 1, 0.10f, -0.30f, 0.08f, 0 };
        const int first = s_dm2gl.count;
        add_face(frame, face);
        if (frame->cave && has_fixture(scene, row, column, side))
            hold_opening(face, &behind, 0.5f, first, face->normal);
    }
    /* The party sees the walls behind it too while it walks. */
    if (scene->style == 2 && mz > -1.3f) {
        const int first = s_dm2gl.count;
        add_leaves(frame, face, sqrtf(mx * mx + (mz + DM2_SCENE_EYE) * (mz + DM2_SCENE_EYE)));
        clear_posts(scene, face, first, row, column);
        if (niche) clear_hollow(face, niche, first);
    }
    if (scene->sky && scene->top < 0)
        wall_parapet(&(DM2_ModernFixture){ .wall = side == 0 ? 1 : side == 1 ? 2 : 3,
                                           .x = mx, .z = mz });
}

#include "dm2_modern_fixtures.inc"
/* Whether something lies in an alcove in the wall that faces the party. */
static int in_alcove(const DM2_ModernScene *scene, const DM2_ModernBody *body)
{
    const int row = (int)lroundf(body->z) + DM2_SCENE_BEHIND;
    const int column = (int)lroundf(body->x) + DM2_SCENE_ASIDE;
    if (body->z > roundf(body->z) - 0.39f && body->z < roundf(body->z) + 0.5f) return 0;
    for (int i = 0; i < scene->niche_count; ++i)
        if (!scene->niches[i].side && scene->niches[i].row == row - 1 &&
            scene->niches[i].column == column) return 1;
    return 0;
}

#include "dm2_modern_crafts.inc"

/* What the geometry depends on. Turning a light on does not rebuild it. */
typedef struct Dm2Plan {
    uint8_t cells[DM2_SCENE_ROWS][DM2_SCENE_COLUMNS];
    DM2_ModernNiche niches[DM2_SCENE_NICHE_MAX];
    DM2_ModernFixture fixtures[DM2_SCENE_FIXTURE_MAX];
    int fixture_count, x, y, direction, style, sky, niche_count;
    float top, reach, camera[3];
    float laid[DM2_LAID][3];
} Dm2Plan;

static int geometry_changed(const DM2_ModernScene *scene)
{
    static Dm2Plan last;
    Dm2Plan now;
    memset(&now, 0, sizeof(now));
    memcpy(now.cells, scene->cells, sizeof(now.cells));
    now.x = scene->party_x;
    now.y = scene->party_y;
    now.direction = scene->direction;
    now.style = scene->style;
    now.sky = scene->sky | scene->hollow << 1 | scene->sixteen << 2;
    now.niche_count = scene->niche_count;
    memcpy(now.niches, scene->niches, sizeof(now.niches));
    now.fixture_count = scene->fixture_count;
    memcpy(now.fixtures, scene->fixtures, sizeof(now.fixtures));
    now.top = scene->top;
    now.reach = scene->reach;
    if (scene->style == 2) find_laid(scene, now.laid);
    memcpy(now.camera, scene->start, sizeof(now.camera));
    /* What was built for a party on its way does for one that has arrived. */
    if (!now.camera[0] && !now.camera[1] && !now.camera[2])
        memcpy(now.camera, last.camera, sizeof(now.camera));
    if (s_dm2gl.count > 0 && !memcmp(&now, &last, sizeof(now))) return 0;
    memcpy(now.camera, scene->start, sizeof(now.camera));
    last = now;
    return 1;
}

/* Leaves and rock are costly, so skip squares beside the picture. */
static int in_view(const DM2_ModernScene *scene, float x, float z)
{
    const float wide = scene->reach > 0 ? scene->reach : DM2_SCENE_CENTER_X;
    /* Also all that is seen on the way from where the party comes. */
    const int poses = scene->start[2] ? 5 : scene->start[0] || scene->start[1] ? 2 : 1;
    for (int i = 0; i < poses; ++i) {
        const float part = poses > 1 ? (float)i / (float)(poses - 1) : 0;
        const float turn = scene->start[2] * part;
        const float px = x - scene->start[0] * part, pz = z - scene->start[1] * part;
        const float across = px * cosf(turn) - pz * sinf(turn);
        const float reach = px * sinf(turn) + pz * cosf(turn) +
            (turn ? 0.71f : 0.5f) + DM2_SCENE_EYE;
        if (fabsf(across) - (turn ? 0.71f : 0.5f) < reach * wide / DM2_SCENE_FOCAL + 0.15f)
            return 1;
    }
    return 0;
}

/* 10/5 and 10/58 cover the ground of their square. */
static int is_brush(const DM2_ModernFixture *f)
{
    return f->wall == 5 && (f->type == 5 || f->type == 58);
}

/* Marks the squares that the eye can see between the rock, now and on its way
 * here. Hedges and rock reach above the eye, so what is behind them is never
 * seen. Rays fan out from the eye. To be on the safe side the rock is a little
 * smaller here, each ray is a little wide, and rock near the eye does not
 * count, because `hidden` in the shader leaves out some of it. */
static void find_seen(const DM2_ModernScene *scene, uint8_t seen[DM2_SCENE_ROWS][DM2_SCENE_COLUMNS])
{
    const float wide = (scene->reach > 0 ? scene->reach : DM2_SCENE_CENTER_X) / DM2_SCENE_FOCAL + 0.12f;
    const float stride = 0.10f, thick = 0.12f, shrink = 0.08f, blind = 2.05f;
    const float way = 1.4f * fabsf(scene->start[2]) + fabsf(scene->start[0]) + fabsf(scene->start[1]);
    const int poses = 1 + (int)ceilf(way / 0.12f);
    const float far_ = hypotf(DM2_SCENE_ROWS + 1.0f, DM2_SCENE_COLUMNS * 0.5f + 1.0f);
    const int rays = 1 + (int)ceilf(2.0f * atanf(wide) * far_ / stride);
    if (scene->sky && scene->top < 0.05f) { /* low walls hide little */
        memset(seen, 1, DM2_SCENE_ROWS * sizeof(seen[0]));
        return;
    }
    memset(seen, 0, DM2_SCENE_ROWS * sizeof(seen[0]));
    for (int i = 0; i < poses; ++i) {
        const float part = poses > 1 ? (float)i / (float)(poses - 1) : 0;
        const float turn = scene->start[2] * part;
        const float ex = scene->start[0] * part - DM2_SCENE_EYE * sinf(turn);
        const float ez = scene->start[1] * part - DM2_SCENE_EYE * cosf(turn);
        for (int r = 0; r < rays; ++r) {
            const float a = turn + atanf(wide) * (2.0f * (float)r / (float)(rays - 1) - 1.0f);
            const float dx = sinf(a), dz = cosf(a);
            for (float d = 0; d < far_ + 2.0f; d += stride) {
                /* In squares from the corner of the grid. */
                const float x = ex + dx * d + DM2_SCENE_ASIDE + 0.5f, z = ez + dz * d + DM2_SCENE_BEHIND + 0.5f;
                const int column = (int)floorf(x), row = (int)floorf(z);
                if (d > blind) {
                    const float u = x - (float)column, v = z - (float)row;
                    if (row >= DM2_SCENE_ROWS || column < 0 || column >= DM2_SCENE_COLUMNS) break;
                    if (!is_open(scene, row, column) && row >= 0 &&
                        u > shrink && u < 1 - shrink && v > shrink && v < 1 - shrink) break;
                }
                for (int k = 0; k < 4; ++k) {
                    const int c = (int)floorf(x + (k & 1 ? thick : -thick));
                    const int w = (int)floorf(z + (k & 2 ? thick : -thick));
                    if (w >= 0 && w < DM2_SCENE_ROWS && c >= 0 && c < DM2_SCENE_COLUMNS) seen[w][c] = 1;
                }
            }
        }
    }
}

static int under_brush(const DM2_ModernScene *scene, float x, float z)
{
    for (int i = 0; i < scene->fixture_count; ++i)
        if (is_brush(&scene->fixtures[i]) && fabsf(scene->fixtures[i].x - x) < 0.5f &&
            fabsf(scene->fixtures[i].z - z) < 0.5f) return 1;
    return 0;
}

static int build_geometry(const DM2_ModernScene *scene)
{
    const float roof = DM2_SCENE_ROOF, ground = -DM2_SCENE_GROUND;
    const float top = scene->sky ? scene->top : roof;
    const float open = (float)!scene->sky;
    float laid[DM2_LAID][3];
    uint8_t seen[DM2_SCENE_ROWS][DM2_SCENE_COLUMNS];
    Dm2Frame frame;
    find_laid(scene, laid);
    find_seen(scene, seen);
    s_dm2gl.count = 0;
    s_dm2gl.mask_count = 0;
    s_dm2gl.failed = 0;
    s_dm2gl.limit = scene->reach > DM2_SCENE_CENTER_X ? DM2_VERTEX_LIMIT * 9 / 5
                                                      : DM2_VERTEX_LIMIT;
    /* The Amiga and FM Towns editions have roots and vines besides. */
    if (scene->sixteen) s_dm2gl.limit += s_dm2gl.limit / 5;
    world_axes(scene->direction, frame.right, frame.ahead);
    frame.x = (float)(scene->party_x & 63);
    frame.y = (float)(scene->party_y & 63);
    frame.cave = scene->style == 1;
    frame.vines = scene->mist > 0;
    /* Brush comes first, because grass and hedges may use all vertices. */
    for (int i = 0; i < scene->fixture_count; ++i)
        if (is_brush(&scene->fixtures[i])) add_fixture(&frame, &scene->fixtures[i]);
    for (int row = 0; row < DM2_SCENE_ROWS; ++row)
        for (int column = 0; column < DM2_SCENE_COLUMNS; ++column) {
            const float x = (float)(column - DM2_SCENE_ASIDE) - 0.5f;
            const float z = (float)(row - DM2_SCENE_BEHIND) - 0.5f;
            const float left = (float)!joins(scene, row, column, 3);
            const float right = (float)!joins(scene, row, column, 1);
            static const float pit[4] = { 0.09f, 0.91f, 0.09f, 0.91f };
            float hatch[4];
            const float nearEnd = (float)!joins(scene, row, column, 2);
            const float farEnd = (float)!joins(scene, row, column, 0);
            if (scene->hollow || !is_open(scene, row, column) || !seen[row][column] ||
                !in_view(scene, x + 0.5f, z + 0.5f)) continue;
            if (scene->cells[row][column] & DM2_SCENE_STAIRS) {
                add_stairs(&frame, x + 0.5f, z + 0.5f,
                    (scene->cells[row][column] >> DM2_SCENE_ENTRANCE_SHIFT) & 3,
                    (scene->cells[row][column] & DM2_SCENE_STAIRS_UP) != 0);
                continue;
            }
            if (scene->style && (scene->cells[row][column] & DM2_SCENE_PIT))
                add_cave_shaft(&frame, x, z, ground, ground - 0.95f, 1, scene->style == 2, NULL);
            else if (scene->cells[row][column] & DM2_SCENE_PIT)
                add_shaft(&frame, x, z, pit, ground, ground - 0.95f, 1);
            else if (frame.cave && find_hatch(scene, x, z, 0, hatch) && hatch[1] - hatch[0] > 0.5f)
                add_cave_shaft(&frame, x, z, ground, ground - 0.95f, 1, 0, hatch);
            else if (find_hatch(scene, x, z, 0, hatch))
                add_shaft(&frame, x, z, hatch, ground, ground - 0.95f, 1);
            else
                add_face(&frame, &(Dm2Face){ {x, ground, z}, {1,0,0}, {0,0,1},
                    {0,1,0}, {left, right, nearEnd, farEnd}, 1 });
            if (frame.cave && (scene->cells[row][column] & DM2_SCENE_HOLE))
                add_cave_shaft(&frame, x, z, roof, roof + 0.60f, 2, 0, NULL);
            else if (scene->cells[row][column] & DM2_SCENE_HOLE)
                add_shaft(&frame, x, z, pit, roof, roof + 0.60f, 2);
            else if (!scene->sky && find_hatch(scene, x, z, 1, hatch))
                add_shaft(&frame, x, z, hatch, roof, roof + 0.60f, 2);
            else if (!scene->sky)
                add_face(&frame, &(Dm2Face){ {x, roof, z}, {1,0,0}, {0,0,1},
                    {0,-1,0}, {left, right, nearEnd, farEnd}, 2 });
            if (farEnd > 0)
                add_wall(scene, &frame, &(Dm2Face){ {x, ground, z + 1}, {1,0,0},
                    {0, top - ground, 0}, {0,0,-1}, {left, right, 1, open}, 0 }, row, column, 0);
            if (left > 0)
                add_wall(scene, &frame, &(Dm2Face){ {x, ground, z}, {0,0,1},
                    {0, top - ground, 0}, {1,0,0}, {nearEnd, farEnd, 1, open}, 0 }, row, column, 3);
            if (right > 0)
                add_wall(scene, &frame, &(Dm2Face){ {x + 1, ground, z}, {0,0,1},
                    {0, top - ground, 0}, {-1,0,0}, {nearEnd, farEnd, 1, open}, 0 }, row, column, 1);
            if (scene->style == 2 && row >= DM2_SCENE_BEHIND - 1 &&
                !(scene->cells[row][column] & DM2_SCENE_PIT) && !under_brush(scene, x + 0.5f, z + 0.5f))
                add_grass(&frame, laid, x + 0.5f, z + 0.5f);
            if (frame.cave && row >= DM2_SCENE_BEHIND - 1 &&
                !find_hatch(scene, x, z, 0, hatch) && !find_hatch(scene, x, z, 1, hatch))
                add_spikes(&frame, x + 0.5f, z + 0.5f, scene->sky);
        }
    /* The crowns of trees have room of their own, or they vanish where grass
     * and hedges have used all vertices, which a turn of the party does. */
    if (s_dm2gl.limit < s_dm2gl.count) s_dm2gl.limit = s_dm2gl.count;
    s_dm2gl.limit += DM2_VERTEX_LIMIT / 2;
    for (int i = 0; i < scene->fixture_count; ++i) {
        const DM2_ModernFixture *f = &scene->fixtures[i];
        const int first = s_dm2gl.count;
        if (is_brush(f)) continue;
        add_fixture(&frame, f);
        /* Columns and boulders grow dark with distance, as walls do. Leaves
         * keep their shade. */
        if (!scene->sixteen || (!f->wall && ((f->type >= 5 && f->type <= 8) || f->type == 39))) continue;
        for (int k = first; k < s_dm2gl.count; ++k)
            if (s_dm2gl.vertices[k].kind < 4.5f) s_dm2gl.vertices[k].corners[0] = -1;
    }
    /* No geometry at all means a failure, so the void has a square behind the eye. */
    if (scene->hollow)
        add_face(&frame, &(Dm2Face){ {0, ground, -4}, {1,0,0}, {0,0,1}, {0,1,0}, {0, 0, 0, 0}, 1 });
    return s_dm2gl.failed ? 0 : s_dm2gl.count;
}

/* ---- Drawing ---- */

static void set_camera(GLuint program, const DM2_ModernScene *scene)
{
    s_dm2gl.gl.Uniform4fv(uniform(program, "cam"), 1, (const float[4]){
        scene->camera[0], scene->camera[1], sinf(scene->camera[2]), cosf(scene->camera[2]) });
    s_dm2gl.gl.Uniform1f(uniform(program, "mist"), scene->mist);
    /* The views beside the main one show what is nearer than the party. */
    s_dm2gl.gl.Uniform1f(uniform(program, "whole"), scene->gap[1] > scene->gap[0] ? 1.0f : 0.0f);
}

static GLuint picture_texture(const DM2_ModernQuad *quad)
{
    const Dm2Gl *g = &s_dm2gl.gl;
    Dm2Texture *slot = &s_dm2gl.textures[0];
    for (int i = 0; i < DM2_TEXTURES; ++i) {
        Dm2Texture *t = &s_dm2gl.textures[i];
        if (t->name && t->key == quad->key) {
            t->used = s_dm2gl.frame;
            g->BindTexture(GL_TEXTURE_2D, t->name);
            return t->name;
        }
        if (slot->name && (!t->name || t->used < slot->used)) slot = t;
    }
    if (!quad->rgba) return 0;
    if (!slot->name) g->GenTextures(1, &slot->name);
    slot->key = quad->key;
    slot->used = s_dm2gl.frame;
    g->BindTexture(GL_TEXTURE_2D, slot->name);
    g->PixelStorei(GL_UNPACK_ALIGNMENT, 4);
    g->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, quad->texture_w, quad->texture_h, 0,
                  GL_RGBA, GL_UNSIGNED_BYTE, quad->rgba);
    g->GenerateMipmap(GL_TEXTURE_2D);
    g->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    g->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    g->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    g->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    return slot->name;
}

static void grid_rows(const DM2_ModernScene *scene, GLint grid[DM2_SCENE_ROWS])
{
    for (int row = 0; row < DM2_SCENE_ROWS; ++row) {
        grid[row] = 0;
        for (int column = 0; column < DM2_SCENE_COLUMNS; ++column)
            grid[row] |= is_open(scene, row, column) << column;
    }
}

/* A skin takes 43 MB on the card. The one unused for longest makes room. */
static void spare_skin(void)
{
    const Dm2Gl *g = &s_dm2gl.gl;
    int kept = 0, oldest = -1;
    for (int i = 0; i < DM2_BODY_FILES; ++i) {
        if (!s_dm2gl.skins[i][0]) continue;
        ++kept;
        if (oldest < 0 || s_dm2gl.skin_used[i] < s_dm2gl.skin_used[oldest]) oldest = i;
    }
    if (kept < DM2_SKINS_KEPT) return;
    g->DeleteTextures(2, s_dm2gl.skins[oldest]);
    memset(s_dm2gl.skins[oldest], 0, sizeof(s_dm2gl.skins[oldest]));
}

/* Sends two pages to two textures and binds them, or only binds. */
static void bind_pages(const GLuint names[2], const uint8_t *pages, int side)
{
    const Dm2Gl *g = &s_dm2gl.gl;
    for (int i = 0; i < 2; ++i) {
        g->ActiveTexture((GLenum)(GL_TEXTURE0 + i));
        g->BindTexture(GL_TEXTURE_2D, names[i]);
        if (!pages) continue;
        g->PixelStorei(GL_UNPACK_ALIGNMENT, 4);
        g->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, side, side, 0, GL_RGBA, GL_UNSIGNED_BYTE,
            pages + (size_t)i * (size_t)side * (size_t)side * 4u);
        g->GenerateMipmap(GL_TEXTURE_2D);
        g->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        g->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }
    g->ActiveTexture(GL_TEXTURE0);
}

/* Binds the maps of an item. They take 11 MB on the card. Returns 0 while
 * there are none, or when all that are kept belong to this picture. */
static int bind_item_skin(int graphic, int wait, uint32_t since)
{
    const Dm2Gl *g = &s_dm2gl.gl;
    GLuint *names = s_dm2gl.itemSkins[graphic];
    const uint8_t *pages = NULL;
    if (!names[0]) {
        int kept = 0, oldest = 0;
        for (int i = 1; i < DM2_ITEM_FILES; ++i) {
            if (!s_dm2gl.itemSkins[i][0]) continue;
            ++kept;
            if (!oldest || s_dm2gl.item_used[i] < s_dm2gl.item_used[oldest]) oldest = i;
        }
        if (kept >= DM2_ITEM_SKINS_KEPT && s_dm2gl.item_used[oldest] > since) return 0;
        pages = dm2_modern_item_skin(graphic, wait);
        if (!pages) return 0;
        if (kept >= DM2_ITEM_SKINS_KEPT) {
            g->DeleteTextures(2, s_dm2gl.itemSkins[oldest]);
            memset(s_dm2gl.itemSkins[oldest], 0, sizeof(s_dm2gl.itemSkins[oldest]));
        }
        g->GenTextures(2, names);
    }
    s_dm2gl.item_used[graphic] = ++s_dm2gl.skin_clock;
    bind_pages(names, pages, DM1_MODERN_ITEM_SKIN_SIZE);
    if (pages) dm2_modern_item_drop_skin(graphic);
    return 1;
}

static int bind_skin(int file)
{
    const Dm2Gl *g = &s_dm2gl.gl;
    GLuint *names = s_dm2gl.skins[file];
    const uint8_t *pages = names[0] ? NULL : dm2_modern_body_skin(file);
    if (!names[0] && !pages) return 0;
    if (!names[0]) {
        spare_skin();
        g->GenTextures(2, names);
    }
    s_dm2gl.skin_used[file] = ++s_dm2gl.skin_clock;
    bind_pages(names, pages, DM1_MODERN_SKIN_SIZE);
    if (pages) dm2_modern_body_drop_skin(file);
    return 1;
}

/* A skin takes about a tenth of a second to read and a few hundredths to send
 * to the card. So creatures near the party are read on another thread before
 * they are seen, and sent while the view stands still. */
static void fetch_skins(const DM2_ModernScene *scene, int held)
{
    int shown = 0;
    for (int i = 0; i < scene->body_count; ++i) shown += !scene->bodies[i].kind;
    /* Never take the place of a skin that is on show. */
    if (shown + DM2_SCENE_EXPECTED_MAX > DM2_SKINS_KEPT) return;
    for (int i = 0; i < DM2_SCENE_EXPECTED_MAX; ++i) {
        const int file = scene->expected[i];
        int ready;
        if (file < 1 || file >= DM2_BODY_FILES || s_dm2gl.skins[file][0]) continue;
        ready = dm2_modern_body_expect(file);
        if (ready < 0) continue;
        if (ready && held) (void)bind_skin(file);
        return;
    }
}

static void set_lamps(GLuint program, const DM2_ModernScene *scene)
{
    const Dm2Gl *g = &s_dm2gl.gl;
    g->Uniform1i(uniform(program, "lampCount"), scene->lamp_count);
    if (!scene->lamp_count) return;
    g->Uniform4fv(uniform(program, "lamps"), scene->lamp_count, scene->lamps[0]);
    g->Uniform3fv(uniform(program, "lampTones"), scene->lamp_count, scene->lamp_tones[0]);
}

/* Still figures on walls and trees, see s_figures in m11_dm2_modern.c. */
static int still_body(const DM2_ModernBody *body)
{
    return !body->kind && body->model >= 210 && body->model < 300;
}

static void draw_bodies(const DM2_ModernScene *scene, const float lens[4],
                        const float frame[4], int still)
{
    static const struct { int size; size_t at; } fields[] = {
        { 3, offsetof(DM2_ModernMeshVertex, at) },
        { 3, offsetof(DM2_ModernMeshVertex, normal) },
        { 2, offsetof(DM2_ModernMeshVertex, uv) },
        { 3, offsetof(DM2_ModernMeshVertex, color) },
        { 3, offsetof(DM2_ModernMeshVertex, surface) } };
    const Dm2Gl *g = &s_dm2gl.gl;
    const GLuint program = s_dm2gl.meshProgram;
    GLint grid[DM2_SCENE_ROWS];
    static const float plain[3] = { 1, 1, 1 }; /* items carry theirs */
    const uint32_t since = s_dm2gl.skin_clock;
    float bounce[3];
    int any = 0;
    for (int i = 0; i < scene->body_count; ++i)
        any += still_body(&scene->bodies[i]) == still;
    if (still) any += s_dm2gl.mask_count;
    if (!any) return;
    if (!s_dm2gl.mesh)
        s_dm2gl.mesh = malloc(DM1_MODERN_SCULPT_MAX_INDICES * sizeof(*s_dm2gl.mesh));
    if (!s_dm2gl.mesh) return;
    grid_rows(scene, grid);
    g->BindBuffer(GL_ARRAY_BUFFER, s_dm2gl.meshVbo);
    for (GLuint i = 0; i < 10; ++i) {
        if (i >= SDL_arraysize(fields)) { g->DisableVertexAttribArray(i); continue; }
        g->EnableVertexAttribArray(i);
        g->VertexAttribPointer(i, fields[i].size, GL_FLOAT, GL_FALSE,
            sizeof(DM2_ModernMeshVertex), (const void *)fields[i].at);
    }
    g->UseProgram(program);
    g->Uniform4fv(uniform(program, "lens"), 1, lens);
    g->Uniform4fv(uniform(program, "frame"), 1, frame);
    g->Uniform1f(uniform(program, "eye"), DM2_SCENE_EYE);
    g->Uniform1f(uniform(program, "old"), (float)s_dm2gl.sixteen);
    set_camera(program, scene);
    /* What moves stays visible in the dark. */
    g->Uniform1f(uniform(program, "light"), (still && scene->sky ? 0.02f : 0.09f) + 0.91f * scene->light);
    g->Uniform1f(uniform(program, "sky"), scene->sky ? scene->day : 0.0f);
    /* DM2's mist covers the hedges, not the trees and creatures before them. */
    g->Uniform1f(uniform(program, "mist"), 0.45f * scene->mist);
    g->Uniform3fv(uniform(program, "fog"), 1, scene->fog);
    /* Light that comes back from the walls and the floor. */
    for (int i = 0; i < 3; ++i) bounce[i] = 0.4f + 0.3f * (scene->wall[i] + scene->floor[i]);
    g->Uniform3fv(uniform(program, "bounce"), 1, bounce);
    g->Uniform1iv(uniform(program, "grid"), DM2_SCENE_ROWS, grid);
    set_lamps(program, scene);
    g->Uniform1i(uniform(program, "skin"), 0);
    g->Uniform1i(uniform(program, "form"), 1);
    for (int i = 0; i < scene->body_count + (still ? s_dm2gl.mask_count : 0); ++i) {
        const DM2_ModernBody *body = i < scene->body_count ? &scene->bodies[i]
            : &s_dm2gl.masks[i - scene->body_count];
        int count, maps;
        if (body->kind == 2 || still_body(body) != still) continue;
        if (!body->kind && (body->model < 0 || body->model >= DM2_BODY_FILES ||
                            !bind_skin(body->model))) continue;
        count = dm2_modern_body_build(body, s_dm2gl.mesh, DM1_MODERN_SCULPT_MAX_INDICES);
        if (!count) continue;
        g->BufferData(GL_ARRAY_BUFFER, (GLsizeiptr)((size_t)count * sizeof(*s_dm2gl.mesh)),
                      s_dm2gl.mesh, GL_STREAM_DRAW);
        maps = dm2_modern_item_maps(body);
        maps = maps && bind_item_skin(maps, scene->wait, since);
        g->Uniform1i(uniform(program, "skinned"), !body->kind ? 1 : maps ? 2 : 0);
        g->Uniform1f(uniform(program, "gone"), body->gone);
        g->Uniform1f(uniform(program, "asleep"), body->asleep);
        g->Uniform1f(uniform(program, "roof"), scene->top >= DM2_SCENE_ROOF ? 1.0f
                     : still ? 0.10f : 0.45f);
        g->Uniform3fv(uniform(program, "tint"), 1, body->kind ? plain : body->tint);
        g->Uniform2f(uniform(program, "stand"), body->x,
                     body->z - (in_alcove(scene, body) ? 0.4f : 0.0f));
        g->DrawArrays(GL_TRIANGLES, 0, count);
    }
}

static void draw_stone(const DM2_ModernScene *scene, const float lens[4],
                       const float frame[4], GLuint buffer, const Dm2Vertex *vertices,
                       int count, int changed)
{
    static const struct { int size; size_t at; } fields[] = {
        { 3, offsetof(Dm2Vertex, at) }, { 3, offsetof(Dm2Vertex, normal) },
        { 3, offsetof(Dm2Vertex, across) }, { 3, offsetof(Dm2Vertex, along) },
        { 2, offsetof(Dm2Vertex, uv) }, { 2, offsetof(Dm2Vertex, local) },
        { 4, offsetof(Dm2Vertex, corners) }, { 1, offsetof(Dm2Vertex, kind) },
        { 3, offsetof(Dm2Vertex, flat) }, { 0, offsetof(Dm2Vertex, paint) } };
    const Dm2Gl *g = &s_dm2gl.gl;
    const GLuint program = s_dm2gl.stoneProgram;
    float tint[9];
    GLint grid[DM2_SCENE_ROWS];
    memcpy(tint, scene->wall, sizeof(scene->wall));
    memcpy(tint + 3, scene->floor, sizeof(scene->floor));
    memcpy(tint + 6, scene->ceiling, sizeof(scene->ceiling));
    if (scene->sixteen && scene->style == 1) {
        /* As the light sinks, the sixteen colors make the rock of the caves
         * first a little more yellow and then red. */
        const float fall = 1.0f - fminf(1.0f, scene->light / 0.55f);
        for (int i = 0; i < 9; ++i)
            tint[i] *= i % 3 == 0 ? 1.0f : i % 3 == 1 ? 1.0f + fall * (1.3f - 2.0f * fall) : 1.0f - 0.66f * fall * fall;
    }
    grid_rows(scene, grid);
    g->BindBuffer(GL_ARRAY_BUFFER, buffer);
    if (changed) g->BufferData(GL_ARRAY_BUFFER, (GLsizeiptr)((size_t)count * sizeof(Dm2Vertex)),
                  vertices, GL_DYNAMIC_DRAW);
    for (GLuint i = 0; i < SDL_arraysize(fields); ++i) {
        g->EnableVertexAttribArray(i);
        g->VertexAttribPointer(i, fields[i].size ? fields[i].size : 4,
            fields[i].size ? GL_FLOAT : GL_UNSIGNED_BYTE,
            fields[i].size ? GL_FALSE : GL_TRUE,
            sizeof(Dm2Vertex), (const void *)fields[i].at);
    }
    g->UseProgram(program);
    g->BindTexture(GL_TEXTURE_2D_ARRAY, s_dm2gl.stone);
    g->Uniform1i(uniform(program, "stoneMaps"), 0);
    g->Uniform4fv(uniform(program, "lens"), 1, lens);
    g->Uniform4fv(uniform(program, "frame"), 1, frame);
    g->Uniform1f(uniform(program, "eye"), DM2_SCENE_EYE);
    set_camera(program, scene);
    /* As with the bodies, loose items stay visible in the dark. */
    g->Uniform1f(uniform(program, "light"), buffer == s_dm2gl.craftVbo
                 ? 1.35f * (0.09f + 0.91f * scene->light) : scene->light);
    g->Uniform1f(uniform(program, "loose"), buffer == s_dm2gl.craftVbo ? 1.0f : 0.0f);
    g->Uniform1f(uniform(program, "hedge"), scene->style == 2 ? 1.0f : 0.0f);
    g->Uniform1f(uniform(program, "old"), scene->sixteen ? 1.0f : 0.0f);
    g->Uniform1f(uniform(program, "roof"), scene->top < DM2_SCENE_ROOF ? 0.10f : 1.0f);
    g->Uniform1f(uniform(program, "sky"), !scene->sky ? 0.0f : buffer == s_dm2gl.craftVbo
                 ? 1.9f * scene->day : scene->day);
    g->Uniform3fv(uniform(program, "tint"), 3, tint);
    g->Uniform3fv(uniform(program, "fog"), 1, scene->fog);
    g->Uniform1iv(uniform(program, "grid"), DM2_SCENE_ROWS, grid);
    set_lamps(program, scene);
    g->Uniform1i(uniform(program, "blobCount"), scene->blob_count);
    if (scene->blob_count)
        g->Uniform4fv(uniform(program, "blobs"), scene->blob_count, scene->blobs[0]);
    g->DrawArrays(GL_TRIANGLES, 0, count);
}

static void draw_shades(const DM2_ModernScene *scene, const float lens[4],
                        const float frame[4])
{
    const Dm2Gl *g = &s_dm2gl.gl;
    const GLuint program = s_dm2gl.shadeProgram;
    SDL_COMPILE_TIME_ASSERT(shades, DM2_SCENE_SHADE_MAX == 32);
    if (!scene->shade_count) return;
    g->UseProgram(program);
    g->BindVertexArray(s_dm2gl.rainVao);
    g->Uniform4fv(uniform(program, "lens"), 1, lens);
    g->Uniform4fv(uniform(program, "frame"), 1, frame);
    g->Uniform1f(uniform(program, "eye"), DM2_SCENE_EYE);
    g->Uniform1f(uniform(program, "ground"), -DM2_SCENE_GROUND);
    set_camera(program, scene);
    g->Uniform4fv(uniform(program, "shades"), scene->shade_count, scene->shades[0]);
    g->Enable(GL_BLEND);
    g->BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    g->DepthMask(GL_FALSE);
    g->DrawArrays(GL_TRIANGLES, 0, 6 * scene->shade_count);
    g->DepthMask(GL_TRUE);
    g->Disable(GL_BLEND);
    g->BindVertexArray(s_dm2gl.vao);
}

/* The ground of the last level. */
static void draw_void(const DM2_ModernScene *scene, const float lens[4],
                      const float frame[4])
{
    const Dm2Gl *g = &s_dm2gl.gl;
    const GLuint program = s_dm2gl.voidProgram;
    float right[2], ahead[2];
    GLint land[8];
    SDL_COMPILE_TIME_ASSERT(land, DM2_SCENE_ROWS == 8);
    for (int i = 0; i < 8; ++i) land[i] = (GLint)scene->land[i];
    world_axes(scene->direction, right, ahead);
    g->UseProgram(program);
    g->BindVertexArray(s_dm2gl.rainVao);
    g->Uniform4fv(uniform(program, "lens"), 1, lens);
    g->Uniform4fv(uniform(program, "frame"), 1, frame);
    g->Uniform1f(uniform(program, "eye"), DM2_SCENE_EYE);
    g->Uniform1f(uniform(program, "ground"), -DM2_SCENE_GROUND);
    g->Uniform1f(uniform(program, "seconds"), fmodf(scene->seconds, 900.0f));
    g->Uniform4fv(uniform(program, "axes"), 1, (const float[4]){
        right[0], right[1], ahead[0], ahead[1] });
    g->Uniform2f(uniform(program, "party"), (float)(scene->party_x & 63),
                 (float)(scene->party_y & 63));
    g->Uniform1iv(uniform(program, "land"), 8, land);
    g->Uniform1f(uniform(program, "frameTall"), (float)scene->height);
    set_camera(program, scene);
    g->Enable(GL_BLEND);
    g->BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    /* Pictures farther on, such as the land in a gate, stay behind it. */
    g->DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    g->Disable(GL_BLEND);
    g->BindVertexArray(s_dm2gl.vao);
}

static void draw_rain(const DM2_ModernScene *scene, const float lens[4],
                      const float frame[4])
{
    static const int drops[4] = { 500, 1100, 2000, 3200 };
    const Dm2Gl *g = &s_dm2gl.gl;
    const GLuint program = s_dm2gl.rainProgram;
    const float wide = 1.15f * fmaxf(scene->reach, DM2_SCENE_CENTER_X) / DM2_SCENE_FOCAL;
    const float day = 0.30f + 0.70f * scene->day;
    const int count = (int)((float)drops[(scene->rain - 1) & 3] * wide /
                            (1.15f * DM2_SCENE_CENTER_X / DM2_SCENE_FOCAL));
    g->UseProgram(program);
    g->BindVertexArray(s_dm2gl.rainVao);
    g->Uniform4fv(uniform(program, "lens"), 1, lens);
    g->Uniform4fv(uniform(program, "frame"), 1, frame);
    g->Uniform1f(uniform(program, "eye"), DM2_SCENE_EYE);
    g->Uniform1f(uniform(program, "seconds"), fmodf(scene->seconds, 900.0f));
    g->Uniform1f(uniform(program, "slant"), scene->slant);
    g->Uniform1f(uniform(program, "wide"), wide);
    g->Uniform1f(uniform(program, "ground"), -DM2_SCENE_GROUND);
    g->Uniform3fv(uniform(program, "tone"), 1,
                  (const float[3]){ 1.05f * day, 1.10f * day, 1.20f * day });
    g->Enable(GL_BLEND);
    g->BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    g->DepthMask(GL_FALSE);
    g->DrawArrays(GL_TRIANGLES, 0, 6 * count);
    g->DepthMask(GL_TRUE);
    g->Disable(GL_BLEND);
    g->BindVertexArray(s_dm2gl.vao);
}

static void draw_quads(const DM2_ModernScene *scene, const float lens[4],
                       const float frame[4])
{
    enum { SLICES = 14 };
    const int on_its_way = scene->camera[0] || scene->camera[1] || scene->camera[2];
    const float pan = -DM2_SCENE_FOCAL * tanf(scene->camera[2]);
    const Dm2Gl *g = &s_dm2gl.gl;
    const GLuint program = s_dm2gl.spriteProgram;
    g->UseProgram(program);
    g->Uniform1i(uniform(program, "picture"), 0);
    g->Uniform4fv(uniform(program, "lens"), 1, lens);
    g->Uniform4fv(uniform(program, "frame"), 1, frame);
    g->Uniform1f(uniform(program, "eye"), DM2_SCENE_EYE);
    set_camera(program, scene);
    g->Uniform3fv(uniform(program, "fog"), 1, scene->mist_shown);
    g->Uniform1f(uniform(program, "old"), scene->sixteen ? 1.0f : 0.0f);
    g->Enable(GL_BLEND);
    g->BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    g->DepthMask(GL_FALSE);
    for (int i = 0; i < scene->quad_count; ++i) {
        const DM2_ModernQuad *quad = &scene->quads[i];
        if ((!quad->effect || quad->effect == 25) && !picture_texture(quad)) continue;
        g->Uniform1i(uniform(program, "effect"), quad->effect);
        g->Uniform4fv(uniform(program, "puffTone"), 1, quad->tone);
        /* All clouds share one clock. Flames must not keep time together. */
        g->Uniform1f(uniform(program, "seconds"), scene->seconds +
                     (quad->effect >= 17 && quad->effect < 29 ? 0.0f : (float)i * 1.7f));
        if (quad->effect >= 17) {
            g->Uniform3fv(uniform(program, "dark"), 1, quad->dark);
            g->Uniform3fv(uniform(program, "bright"), 1, quad->bright);
            g->Uniform1f(uniform(program, "cover"), quad->cover);
            g->Uniform1f(uniform(program, "yaw"),
                         (float)scene->direction * 1.57079633f + scene->camera[2]);
        }
        g->Uniform1i(uniform(program, "flip"), quad->flip);
        g->Uniform1i(uniform(program, "lies"), quad->lies);
        g->Uniform2f(uniform(program, "side"), quad->aside, quad->plane);
        g->Uniform1f(uniform(program, "relight"), quad->relight);
        g->Uniform4fv(uniform(program, "part"), 1,
                      quad->part[2] > 0 ? quad->part : (const float[4]){ 0, 0, 1, 1 });
        /* The shader takes 0 for a picture that has a place in the scene. */
        g->Uniform1f(uniform(program, "pan"),
                     quad->effect == 17 || quad->effect == 18 ? 1e-6f :
                     quad->sky && on_its_way ? pan ? pan : 0.001f : 0.0f);
        /* A turn shows the sky beside its picture, as reflections. */
        for (int over = -4; over <= 4 && quad->sky == 1 && !quad->effect && pan && quad->w >= 200;
             ++over) {
            /* The side views have some of them already. */
            if (!over || (scene->reach > 0 && over >= -1 && over <= 2)) continue;
            g->Uniform4fv(uniform(program, "place"), 1, (const float[4]){
                quad->x + (float)over * quad->w, quad->y, quad->w, quad->h });
            g->Uniform1f(uniform(program, "z"), quad->z);
            g->Uniform1f(uniform(program, "shade"), 1.0f);
            g->Uniform1i(uniform(program, "flip"), quad->flip ^ (over & 1));
            g->DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        }
        g->Uniform1i(uniform(program, "flip"), quad->flip);
        /* A solid is a stack of its outline, seen a little smaller for
         * each step away from the eye. The cut edges are darker. */
        for (int slice = quad->thick > 0 ? SLICES : 0; slice >= 0; --slice) {
            const float z = quad->z + quad->thick * (float)slice / SLICES;
            const float size = (quad->z + DM2_SCENE_EYE) / (z + DM2_SCENE_EYE);
            const float place[4] = {
                DM2_SCENE_CENTER_X + (quad->x - DM2_SCENE_CENTER_X) * size,
                DM2_SCENE_HORIZON + (quad->y - DM2_SCENE_HORIZON) * size,
                quad->w * size, quad->h * size };
            g->Uniform4fv(uniform(program, "place"), 1, place);
            g->Uniform1f(uniform(program, "z"), z);
            g->Uniform1f(uniform(program, "shade"),
                (1.0f - quad->dim) * (quad->effect > 1 ? quad->relight :
                slice ? 0.62f - 0.30f * (float)slice / SLICES : 1.0f));
            g->DrawArrays(GL_TRIANGLE_STRIP, 0, quad->lies ? 50 : 4);
        }
    }
    g->DepthMask(GL_TRUE);
    g->Disable(GL_BLEND);
}

static uint64_t mix(uint64_t hash, const void *data, size_t size)
{
    const uint8_t *from = data;
    for (size_t i = 0; i < size; ++i) hash = (hash ^ from[i]) * 1099511628211ull;
    return hash;
}

/* All that the stone and the still figures depend on. */
static uint64_t still_key(const DM2_ModernScene *scene)
{
    uint64_t hash = mix(14695981039346656037ull, &s_dm2gl.built, sizeof(s_dm2gl.built));
#define DM2_MIX(field) hash = mix(hash, &scene->field, sizeof(scene->field))
    DM2_MIX(width); DM2_MIX(height); DM2_MIX(frame); DM2_MIX(reach);
    DM2_MIX(party_x); DM2_MIX(party_y); DM2_MIX(direction); DM2_MIX(cells);
    DM2_MIX(style); DM2_MIX(sky); DM2_MIX(hollow); DM2_MIX(day); DM2_MIX(light);
    DM2_MIX(wall); DM2_MIX(floor); DM2_MIX(ceiling);
    DM2_MIX(fog); DM2_MIX(mist); DM2_MIX(mist_shown); DM2_MIX(camera);
    DM2_MIX(blob_count); DM2_MIX(lamp_count);
#undef DM2_MIX
    hash = mix(hash, scene->blobs, (size_t)scene->blob_count * sizeof(scene->blobs[0]));
    hash = mix(hash, scene->lamps, (size_t)scene->lamp_count * sizeof(scene->lamps[0]));
    hash = mix(hash, scene->lamp_tones, (size_t)scene->lamp_count * sizeof(scene->lamp_tones[0]));
    for (int i = 0; i < scene->body_count; ++i)
        if (still_body(&scene->bodies[i]))
            hash = mix(hash, &scene->bodies[i], sizeof(scene->bodies[i]));
    return hash ? hash : 1;
}

/* Room for the still part, of the same kind as the targets. */
static int still_target(int width, int height)
{
    const Dm2Gl *g = &s_dm2gl.gl;
    if (s_dm2gl.still.width == width && s_dm2gl.still.height == height) return s_dm2gl.still.fbo != 0;
    if (s_dm2gl.still.fbo) {
        g->DeleteFramebuffers(1, &s_dm2gl.still.fbo);
        g->DeleteFramebuffers(1, &s_dm2gl.still.rough);
        g->DeleteRenderbuffers(1, &s_dm2gl.still.color);
        g->DeleteRenderbuffers(1, &s_dm2gl.still.depth);
        g->DeleteRenderbuffers(1, &s_dm2gl.still.rough_color);
    }
    memset(&s_dm2gl.still, 0, sizeof(s_dm2gl.still));
    s_dm2gl.still.width = width;
    s_dm2gl.still.height = height;
    g->GenFramebuffers(1, &s_dm2gl.still.rough);
    g->BindFramebuffer(GL_FRAMEBUFFER, s_dm2gl.still.rough);
    s_dm2gl.still.rough_color = buffer(GL_RGBA8, 0, width, height, GL_COLOR_ATTACHMENT0);
    g->GenFramebuffers(1, &s_dm2gl.still.fbo);
    g->BindFramebuffer(GL_FRAMEBUFFER, s_dm2gl.still.fbo);
    s_dm2gl.still.color = buffer(GL_RGBA8, 4, width, height, GL_COLOR_ATTACHMENT0);
    s_dm2gl.still.depth = buffer(GL_DEPTH_COMPONENT24, 4, width, height, GL_DEPTH_ATTACHMENT);
    return g->CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
}

/* Copies the still part between the picture and its store. */
static void copy_still(int keep, int width, int height)
{
    const Dm2Gl *g = &s_dm2gl.gl;
    g->BindFramebuffer(GL_READ_FRAMEBUFFER, keep ? s_dm2gl.sampleFbo : s_dm2gl.still.fbo);
    g->BindFramebuffer(GL_DRAW_FRAMEBUFFER, keep ? s_dm2gl.still.fbo : s_dm2gl.sampleFbo);
    g->BlitFramebuffer(0, 0, width, height, 0, 0, width, height,
                       GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT, GL_NEAREST);
    g->BindFramebuffer(GL_FRAMEBUFFER, s_dm2gl.sampleFbo);
}

static int draw_scene(const DM2_ModernScene *scene, uint8_t *rgba, int stride)
{
    const Dm2Gl *g = &s_dm2gl.gl;
    const float lens[4] = { DM2_SCENE_FOCAL, DM2_SCENE_CENTER_X,
                            DM2_SCENE_HORIZON, 0.25f };
    const float clear[4] = { 0, 0, 0, 1 }, one = 1.0f;
    const float *f = scene->frame;
    /* The middle and half the size of the picture. */
    const float frame[4] = { f[2] > 0 ? f[0] + 0.5f * f[2] : 112.0f,
        f[2] > 0 ? f[1] + 0.5f * f[3] : 68.0f, f[2] > 0 ? 0.5f * f[2] : 112.0f,
        f[2] > 0 ? 0.5f * f[3] : 68.0f };
    const int width = scene->width, height = scene->height;
    const int changed = geometry_changed(scene);
    const int count = (s_dm2gl.sixteen = scene->sixteen, choose_paints(scene->sixteen), changed) ? build_geometry(scene) : s_dm2gl.count;
    const int sides = scene->gap[1] > scene->gap[0];
    const char *setting = getenv("FIRESTAFF_DM2_MODERN_KEEP_STILL");
    const int can_keep = !sides && (!setting || strcmp(setting, "0") != 0);
    int crafted = 0, crafts_new = 0, held = 0, drawn_width = width, drawn_height = height;
    ++s_dm2gl.frame;
    s_dm2gl.built += (uint32_t)changed;
    if (count < 1) return 0;
    if (!bake_stone(scene->style) || !make_targets(width, height, sides)) return 0;
    if (!sides && !still_target(width, height)) return 0;
    if (scene->hurry && !sides) {
        drawn_width = width * 2 / 3;
        drawn_height = height * 2 / 3;
    }
    g->BindFramebuffer(GL_FRAMEBUFFER, s_dm2gl.sampleFbo);
    g->Viewport(0, 0, drawn_width, drawn_height);
    g->ActiveTexture(GL_TEXTURE0);
    g->BindVertexArray(s_dm2gl.vao);
    g->Disable(GL_BLEND);
    g->Enable(GL_DEPTH_TEST);
    g->DepthMask(GL_TRUE);
    g->DepthFunc(GL_LEQUAL);
    g->ClearBufferfv(GL_COLOR, 0, clear);
    g->ClearBufferfv(GL_DEPTH, 0, &one);
    if (scene->gap[1] > scene->gap[0]) g->Enable(GL_SCISSOR_TEST);
    for (int part = 0; part < (scene->gap[1] > scene->gap[0] ? 2 : 1); ++part) {
        if (scene->gap[1] > scene->gap[0]) {
            /* A little overlap for the filter at the seam. */
            const float scale = (float)width / (2.0f * frame[2]), left = frame[0] - frame[2];
            const int nearEnd = (int)((scene->gap[0] - left + 1.0f) * scale);
            const int farEnd = (int)((scene->gap[1] - left - 1.0f) * scale);
            g->Scissor(part ? farEnd : 0, 0, part ? width - farEnd : nearEnd, height);
        }
        const uint64_t key = can_keep && drawn_width == width ? still_key(scene) : 0;
        held = key && key == s_dm2gl.still.held;
        if (held) copy_still(0, width, height);
        else {
            draw_stone(scene, lens, frame, s_dm2gl.vbo, s_dm2gl.vertices, count, changed && !part);
            draw_bodies(scene, lens, frame, 1);
            /* The second time that nothing has changed it is worth a copy. */
            if (key && key == s_dm2gl.still.seen) {
                copy_still(1, width, height);
                s_dm2gl.still.held = key;
            }
        }
        if (key) s_dm2gl.still.seen = key;
        if (scene->hollow) draw_void(scene, lens, frame);
        draw_shades(scene, lens, frame);
        if (!part) crafted = place_crafts(scene, &crafts_new);
        if (crafted) draw_stone(scene, lens, frame, s_dm2gl.craftVbo, s_crafts.moved, crafted, !part && crafts_new);
        draw_bodies(scene, lens, frame, 0);
        draw_quads(scene, lens, frame);
        if (scene->rain) draw_rain(scene, lens, frame);
    }
    if (!sides) fetch_skins(scene, held);
    g->Disable(GL_SCISSOR_TEST);
    g->BindFramebuffer(GL_READ_FRAMEBUFFER, s_dm2gl.sampleFbo);
    g->BindFramebuffer(GL_DRAW_FRAMEBUFFER, drawn_width < width ? s_dm2gl.still.rough : s_dm2gl.fbo);
    g->BlitFramebuffer(0, 0, drawn_width, drawn_height, 0, 0, drawn_width, drawn_height,
                       GL_COLOR_BUFFER_BIT, GL_NEAREST);
    if (drawn_width < width) {
        g->BindFramebuffer(GL_READ_FRAMEBUFFER, s_dm2gl.still.rough);
        g->BindFramebuffer(GL_DRAW_FRAMEBUFFER, s_dm2gl.fbo);
        g->BlitFramebuffer(0, 0, drawn_width, drawn_height, 0, 0, width, height,
                           GL_COLOR_BUFFER_BIT, GL_LINEAR);
    }
    g->BindFramebuffer(GL_FRAMEBUFFER, s_dm2gl.fbo);
    g->PixelStorei(GL_PACK_ALIGNMENT, 4);
    g->PixelStorei(GL_PACK_ROW_LENGTH, stride / 4);
    g->ReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    g->PixelStorei(GL_PACK_ROW_LENGTH, 0);
    /* OpenGL counts rows from the bottom. */
    for (int top = 0, bottom = height - 1; top <= bottom; ++top, --bottom) {
        uint32_t *a = (uint32_t *)(void *)(rgba + (size_t)top * (size_t)stride);
        uint32_t *b = (uint32_t *)(void *)(rgba + (size_t)bottom * (size_t)stride);
        const uint8_t solid[4] = { 0, 0, 0, 255 };
        uint32_t alpha;
        memcpy(&alpha, solid, sizeof(alpha));
        for (int i = 0; i < width; ++i) {
            const uint32_t swap = a[i] | alpha;
            a[i] = b[i] | alpha;
            b[i] = swap;
        }
    }
    return g->GetError() == GL_NO_ERROR;
}

int dm2_modern_gl_render(const DM2_ModernScene *scene, uint8_t *rgba, int stride)
{
    SDL_Window *window = SDL_GL_GetCurrentWindow();
    SDL_GLContext context = SDL_GL_GetCurrentContext();
    int ok;
    if (!scene || !rgba || scene->width < 1 || scene->height < 1 ||
        stride < scene->width * 4 || (stride & 3) || s_dm2gl.unavailable) return 0;
    if (!s_dm2gl.context) ok = open_context();
    else ok = SDL_GL_MakeCurrent(s_dm2gl.window, s_dm2gl.context);
    ok = ok && draw_scene(scene, rgba, stride);
    SDL_GL_MakeCurrent(window, context);
    if (!ok) {
        /* Do not retry each frame. The caller has its own fallback. */
        dm2_modern_gl_close();
        s_dm2gl.unavailable = 1;
    }
    return ok;
}
