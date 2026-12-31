/* Exercise the production aperture and indirect-light functions on the GPU. */
#include <SDL3/SDL.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <math.h>
#include <stdio.h>
static const char fragment[] =
    "#version 330 core\n"
    "out vec4 color;"
#include "../src/csb_gpu/csb_v22_pit_lighting_glsl.inc"
    /* A shaft in the ceiling: its walls count, plain walls do not, and only
     * light below the opening reaches up into it. */
    "void main(){if(gl_FragCoord.y>3.0){"
    "color=vec4(ceiling_shaft_surface(vec3(0.43,1.5,0),vec3(1,0,0))?1.0:0.0,"
    "ceiling_shaft_surface(vec3(0.43,0.5,0),vec3(1,0,0))?1.0:0.0,"
    "ceiling_light_visibility(vec3(0.43,1.5,0),vec3(0,0.5,0)),"
    "ceiling_light_visibility(vec3(0.43,1.5,0),vec3(-2.0,0.5,0)));return;}"
    "if(gl_FragCoord.y>2.0){"
    "int k=int(gl_FragCoord.x)%5;vec3 p=vec3(0,-0.5,0),l=vec3(0,0.5,0);"
    "if(k==0)p.y=0.1;if(k==2)l.x=2.0;if(k==3)p.x=1.0;"
    "if(k==4)l.y=-0.2;"
    "color=vec4(pit_scatter_visibility(p,l,vec2(0)));return;}"
    "if(gl_FragCoord.y>1.0){"
    "color=vec4(pit_shaft_surface(vec3(0.43,-0.5,0),vec3(1,0,0))?1.0:0.0,"
    "pit_shaft_surface(vec3(0.25,-0.5,0),vec3(1,0,0))?1.0:0.0,"
    "pit_shaft_surface(vec3(0,-0.5,-1.43),vec3(0,0,1))?1.0:0.0,"
    "pit_shaft_surface(vec3(0.43,0,0),vec3(1,0,0))?1.0:0.0);return;}"
    "float d=float(int(gl_FragCoord.x))/10.0;"
    "vec3 p=vec3(0.43,-d,0);"
    "color=vec4(pit_indirect_visibility(d),pit_light_visibility(p,vec3(0,0.5,0)),"
    "pit_light_visibility(p,vec3(2,0.5,0)),"
    "pit_light_visibility(vec3(-0.43,-d,0),vec3(0,0.5,0)));}";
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
    GLint linked=0;float pixels[11*4*4];int result=1;
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE) ||
        !(window=SDL_CreateWindow("CSB pit lighting",16,16,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN)) ||
        !(context=SDL_GL_CreateContext(window))) { result=77;goto done; }
    vs=compile(GL_VERTEX_SHADER,vertex);fs=compile(GL_FRAGMENT_SHADER,fragment);
    if (!vs || !fs) goto done;
    program=glCreateProgram();glAttachShader(program,vs);glAttachShader(program,fs);
    glLinkProgram(program);glGetProgramiv(program,GL_LINK_STATUS,&linked);
    if (!linked) goto done;
    glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,11,4,0,GL_RGBA,GL_FLOAT,NULL);
    glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) goto done;
    glGenVertexArrays(1,&vao);glBindVertexArray(vao);glUseProgram(program);
    glViewport(0,0,11,4);glDrawArrays(GL_TRIANGLES,0,3);
    glReadPixels(0,0,11,4,GL_RGBA,GL_FLOAT,pixels);
    if (glGetError()!=GL_NO_ERROR) goto done;
    for (int i=0;i<11;++i) {
        float d=(float)i/8.6f,expected=0.25f+0.75f/(1.0f+4.0f*d*d);
        if (fabsf(pixels[i*4]-expected)>0.0001f ||
            fabsf(pixels[i*4+1]-pixels[i*4+3])>0.0001f ||
            (i && pixels[i*4]>=pixels[(i-1)*4])) goto done;
    }
    if (pixels[1]<0.99f ||
        pixels[41]<0.99f || pixels[42]>0.01f) goto done;
    for (int i=0;i<11;++i) {
        const float *p=pixels+44+i*4;
        if (p[0]!=1 || p[1]!=0 || p[2]!=1 || p[3]!=0) goto done;
    }
    for (int i=0;i<11;++i) {
        float expected=(i%5<2)?1.0f:0.0f;
        const float *p=pixels+88+i*4;
        if (fabsf(p[0]-expected)>0.0001f) goto done;
    }
    for (int i=0;i<11;++i) {
        const float *p=pixels+132+i*4;
        if (p[0]!=1 || p[1]!=0 || p[2]<0.99f || p[3]>0.01f) goto done;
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
