/* Exercise the production horizontal tint projection on decoded F31 media.
 * This verifies source sampling, not final lit scene or emulator parity. */
#include "csb_v22_fmtowns_atlas.h"
#include "csb_v22_source_horizontal.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include <SDL3/SDL.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char fragment[] =
    "#version 330 core\n"
    "uniform sampler2D atlas;uniform vec2 extent;"
    "uniform int flipped,filtered;uniform vec4 floor_rect,ceiling_rect;out vec4 color;\n"
#include "../src/csb_gpu/csb_v22_horizontal_tint_glsl.inc"
    "void main(){int c=gl_FragCoord.y*136.0>=extent.y*97.0?1:0;"
    "vec2 p=horizontal_tint_uv(gl_FragCoord.xy,extent,c!=0?ceiling_rect:floor_rect,c,flipped);"
    "vec4 r=c!=0?ceiling_rect:floor_rect;"
    "float v=(filtered==2?source_linear_tint(atlas,p,r):"
    "filtered==1?horizontal_filtered_tint(atlas,p,r,c!=0?2.0:1.0):"
    "texture(atlas,p)).r;color=vec4(vec3(v),1);}";
static const char vertex[] =
    "#version 330 core\n"
    "void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);"
    "gl_Position=vec4(p*2.0-1.0,0,1);}";

static GLuint compile(GLenum type,const char *src)
{
    GLuint shader=glCreateShader(type);
    GLint ok=0;
    glShaderSource(shader,1,&src,NULL);glCompileShader(shader);
    glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
    if (!ok) {
        char log[2048];glGetShaderInfoLog(shader,sizeof(log),NULL,log);
        fprintf(stderr,"%s\n",log);glDeleteShader(shader);return 0;
    }
    return shader;
}

int main(int argc,char **argv)
{
    static const int sizes[][2]={{224,136},{448,272},{768,216}};
    static uint8_t atlas[CSB_V22_F31_ATLAS_WIDTH*CSB_V22_F31_ATLAS_HEIGHT];
    static uint8_t indexed[224*97], result_pixels[768*272*4];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    uint8_t *graphics=NULL;
    SDL_Window *window=NULL;
    SDL_GLContext context=NULL;
    GLuint vs=0,fs=0,program=0,vao=0,fbo=0,source=0,target=0;
    GLint linked=0;
    int result=1;
    FILE *f;
    if (argc!=2 || !(f=fopen(argv[1],"rb"))) return 77;
    if (fseek(f,0,SEEK_END)) { fclose(f);return 1; }
    long length=ftell(f);
    if (length<=0 || length>32*1024*1024 || fseek(f,0,SEEK_SET) ||
        !(graphics=malloc((size_t)length))) { fclose(f);return 1; }
    if (fread(graphics,1,(size_t)length,f)!=(size_t)length) { fclose(f);goto done; }
    fclose(f);
    for (int c=0;c<2;++c) {
        int ax=c?CSB_V22_F31_CEILING_X:CSB_V22_F31_FLOOR_X;
        int h=c?CSB_V22_F31_CEILING_HEIGHT:CSB_V22_F31_FLOOR_HEIGHT;
        if (!csb_v1_fmtowns_graphics_decode_item(graphics,(size_t)length,
                (uint16_t)(78+c),indexed,sizeof(indexed),&receipt) ||
            receipt.width!=224 || receipt.height!=h) goto done;
        for (int y=0;y<h;++y) for (int x=0;x<224;++x)
            atlas[(CSB_V22_F31_HORIZONTAL_Y+y)*CSB_V22_F31_ATLAS_WIDTH+ax+x]=
                (uint8_t)(indexed[(h-1-y)*224+x]*17);
    }
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE) ||
        !(window=SDL_CreateWindow("CSB horizontal tint",16,16,
                                  SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN)) ||
        !(context=SDL_GL_CreateContext(window))) { result=77;goto done; }
    vs=compile(GL_VERTEX_SHADER,vertex);fs=compile(GL_FRAGMENT_SHADER,fragment);
    if (!vs || !fs) goto done;
    program=glCreateProgram();glAttachShader(program,vs);glAttachShader(program,fs);
    glLinkProgram(program);glGetProgramiv(program,GL_LINK_STATUS,&linked);
    if (!linked) goto done;
    glGenTextures(1,&source);glBindTexture(GL_TEXTURE_2D,source);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D,0,GL_R8,CSB_V22_F31_ATLAS_WIDTH,
                 CSB_V22_F31_ATLAS_HEIGHT,0,GL_RED,GL_UNSIGNED_BYTE,atlas);
    glGenTextures(1,&target);glBindTexture(GL_TEXTURE_2D,target);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,target,0);
    glGenVertexArrays(1,&vao);glBindVertexArray(vao);glUseProgram(program);
    const float aw=CSB_V22_F31_ATLAS_WIDTH,ah=CSB_V22_F31_ATLAS_HEIGHT;
    glUniform4f(glGetUniformLocation(program,"floor_rect"),
        (CSB_V22_F31_FLOOR_X+.5f)/aw,(CSB_V22_F31_HORIZONTAL_Y+.5f)/ah,
        (CSB_V22_F31_FLOOR_X+223.5f)/aw,(CSB_V22_F31_HORIZONTAL_Y+96.5f)/ah);
    glUniform4f(glGetUniformLocation(program,"ceiling_rect"),
        (CSB_V22_F31_CEILING_X+.5f)/aw,(CSB_V22_F31_HORIZONTAL_Y+.5f)/ah,
        (CSB_V22_F31_CEILING_X+223.5f)/aw,(CSB_V22_F31_HORIZONTAL_Y+38.5f)/ah);
    for (int x=0;x<4;++x) for (int y=0;y<4;++y)
        for (int dir=0;dir<4;++dir)
            if (csb_v22_source_horizontal_flip(x,y,dir) != ((x+y+dir)&1))
                goto done;
    for (int filtered=0;filtered<3;++filtered)
    for (int flipped=0;flipped<2;++flipped)
    for (unsigned i=0;i<sizeof(sizes)/sizeof(sizes[0]);++i) {
        glUniform1i(glGetUniformLocation(program,"flipped"),flipped);
        glUniform1i(glGetUniformLocation(program,"filtered"),filtered);
        int w=sizes[i][0],h=sizes[i][1];
        glBindTexture(GL_TEXTURE_2D,target);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) goto done;
        glBindTexture(GL_TEXTURE_2D,source);
        glUniform2f(glGetUniformLocation(program,"extent"),(float)w,(float)h);
        glViewport(0,0,w,h);glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,result_pixels);
        if (glGetError()!=GL_NO_ERROR) goto done;
        for (int y=0;y<h;++y) for (int x=0;x<w;++x) {
            float u=((x+.5f)/w-.5f)*w/(h*(224.0f/136.0f))+.5f;
            u=1.0f-fabsf(fmodf(fmodf(u,2.0f)+2.0f,2.0f)-1.0f);
            int c=(y+.5f)*136.0f>=h*97.0f;
            float v=c?(((y+.5f)/h*136.0f-97.0f)/39.0f):((y+.5f)/h*136.0f/97.0f);
            v=fminf(1.0f,fmaxf(0.0f,v));
            if (flipped) u=1.0f-u;
            int sx=(int)floorf(u*223.0f+.5f);
            int sy=(int)floorf(v*(c?38:96)+.5f);
            int ax=c?CSB_V22_F31_CEILING_X:CSB_V22_F31_FLOOR_X;
            int want=atlas[(CSB_V22_F31_HORIZONTAL_Y+sy)*CSB_V22_F31_ATLAS_WIDTH+ax+sx];
            if (filtered==1) {
                int sum=0;
                for (int dy=-1;dy<=1;++dy) for (int dx=-1;dx<=1;++dx) {
                    int radius=c?2:1;
                    int tx=sx+dx*radius, ty=sy+dy*radius;
                    if (tx<0) tx=0;
                    if (tx>223) tx=223;
                    if (ty<0) ty=0;
                    if (ty>(c?38:96)) ty=c?38:96;
                    sum+=atlas[(CSB_V22_F31_HORIZONTAL_Y+ty)*CSB_V22_F31_ATLAS_WIDTH+ax+tx] *
                         (dx==0?2:1)*(dy==0?2:1);
                }
                want=(sum+8)/16;
            }
            if (filtered==2) {
                float fx=u*223.0f, fy=v*(c?38:96);
                int x0=(int)floorf(fx), y0=(int)floorf(fy);
                int x1=x0<223 ? x0+1 : x0, y1=y0<(c?38:96) ? y0+1 : y0;
                float tx=fx-x0, ty=fy-y0;
                const uint8_t *base=atlas+CSB_V22_F31_HORIZONTAL_Y*CSB_V22_F31_ATLAS_WIDTH+ax;
                int stride=CSB_V22_F31_ATLAS_WIDTH;
                float a=base[y0*stride+x0]*(1-tx)+base[y0*stride+x1]*tx;
                float b=base[y1*stride+x0]*(1-tx)+base[y1*stride+x1]*tx;
                want=(int)floorf(a*(1-ty)+b*ty+0.5f);
            }
            int got=result_pixels[((size_t)y*w+x)*4];
            if (abs(want-got)>1) {
                fprintf(stderr,"projection %dx%d at %d,%d: %d != %d\n",w,h,x,y,got,want);
                goto done;
            }
        }
    }
    puts("F31 horizontal tint: original sampling, filtered floor and ceiling, both orientations and wide reflection passed");
    result=0;
done:
    if (context) {
        glDeleteVertexArrays(1,&vao);glDeleteFramebuffers(1,&fbo);
        glDeleteTextures(1,&source);glDeleteTextures(1,&target);
        glDeleteProgram(program);glDeleteShader(vs);glDeleteShader(fs);
        SDL_GL_DestroyContext(context);
    }
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();free(graphics);return result;
}
