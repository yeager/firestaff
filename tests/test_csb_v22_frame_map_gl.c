/* Verify the production frame projection on all six axis-aligned faces. */
#include <SDL3/SDL.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <math.h>
#include <stdio.h>
static const char fragment[] =
    "#version 330 core\n"
    "out vec4 color;"
#include "../src/csb_gpu/csb_v22_frame_map_glsl.inc"
    "void main(){int i=int(gl_FragCoord.x),axis=i/2;"
    "float signv=(i%2)==0?1.0:-1.0;"
    "vec3 p=vec3(0.2,0.4,0.6);"
    "vec3 gx=axis==0?vec3(0,1,0):vec3(1,0,0);"
    "vec3 gy=axis==1?vec3(0,0,1):axis==0?vec3(0,0,1):vec3(0,1,0);"
    "gx*=signv;vec2 uv,x,y;frame_map_uv(p,gx,gy,uv,x,y);"
    "color=gl_FragCoord.y<1.0?vec4(uv,x):vec4(y,0,1);}";
static const char vertex[] =
    "#version 330 core\n"
    "void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);"
    "gl_Position=vec4(p*2.0-1.0,0,1);}";
static GLuint compile(GLenum type,const char *src)
{
    GLuint s=glCreateShader(type);GLint ok=0;
    glShaderSource(s,1,&src,NULL);glCompileShader(s);
    glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
    if (!ok) {
        char log[2048];glGetShaderInfoLog(s,sizeof(log),NULL,log);
        fprintf(stderr,"%s\n",log);glDeleteShader(s);return 0;
    }
    return s;
}
int main(void)
{
    SDL_Window *window=NULL;SDL_GLContext context=NULL;
    GLuint vs=0,fs=0,program=0,vao=0,fbo=0,tex=0;
    GLint linked=0;float pixels[6*2*4];int result=1;
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE) ||
        !(window=SDL_CreateWindow("CSB frame mapping",16,16,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN)) ||
        !(context=SDL_GL_CreateContext(window))) { result=77;goto done; }
    vs=compile(GL_VERTEX_SHADER,vertex);fs=compile(GL_FRAGMENT_SHADER,fragment);
    if (!vs || !fs) goto done;
    program=glCreateProgram();glAttachShader(program,vs);glAttachShader(program,fs);
    glLinkProgram(program);glGetProgramiv(program,GL_LINK_STATUS,&linked);
    if (!linked) goto done;
    glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,6,2,0,GL_RGBA,GL_FLOAT,NULL);
    glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) goto done;
    glGenVertexArrays(1,&vao);glBindVertexArray(vao);glUseProgram(program);
    glViewport(0,0,6,2);glDrawArrays(GL_TRIANGLES,0,3);
    glReadPixels(0,0,6,2,GL_RGBA,GL_FLOAT,pixels);
    if (glGetError()!=GL_NO_ERROR) goto done;
    for (int i=0;i<6;++i) {
        int axis=i/2;float signv=(i%2)==0?1.0f:-1.0f;
        const float u=axis==0?0.6f:0.2f;
        const float v=axis==1?0.6f:0.4f;
        const float dx=axis==0?0.0f:3.2f*signv;
        const float dy=axis==0?3.2f*signv:0.0f;
        const float ex=axis==1?0.0f:axis==0?3.2f:0.0f;
        const float ey=axis==1?3.2f:axis==0?0.0f:3.2f;
        const float *a=pixels+i*4,*b=pixels+(6+i)*4;
        if (fabsf(a[0]-(u*3.2f+0.31f))>0.0001f ||
            fabsf(a[1]-(v*3.2f+0.17f))>0.0001f ||
            fabsf(a[2]-dx)>0.0001f || fabsf(a[3]-dy)>0.0001f ||
            fabsf(b[0]-ex)>0.0001f || fabsf(b[1]-ey)>0.0001f) {
            fprintf(stderr,"frame projection mismatch on face %d\n",i);goto done;
        }
    }
    result=0;
done:
    if (context) {
        if (vao) glDeleteVertexArrays(1,&vao);
        if (fbo) glDeleteFramebuffers(1,&fbo);
        if (tex) glDeleteTextures(1,&tex);
        if (program) glDeleteProgram(program);
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        SDL_GL_DestroyContext(context);
    }
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();return result;
}
