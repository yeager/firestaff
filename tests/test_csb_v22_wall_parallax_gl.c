/* Exercise the production wall parallax and UV Jacobian on the GPU. */
#include <SDL3/SDL.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <math.h>
#include <stdio.h>
static const char fragment[] =
    "#version 330 core\n"
    "out vec4 color;"
#include "../src/csb_gpu/csb_v22_uv_jacobian_glsl.inc"
#include "../src/csb_gpu/csb_v22_wall_parallax_glsl.inc"
    "uniform sampler2D atlas;"
    "void main(){int i=int(gl_FragCoord.x);"
    "if(i>=11){float w=wall_parallax_pixel_weight(0.25+float(i-11)*0.25);"
    "color=vec4(w,0,0,1);return;}"
    /* At 1:1 horizontal/vertical travel, the 2x1 atlas consumes
     * three texels per UV unit. The cap allows 1/12 on each axis. */
    "if(i==10){vec2 uv=vec2(0.25,0.5);"
    "vec2 q=wall_parallax_uv(atlas,uv,vec4(0.1,0.1,0.9,0.9),"
    "vec3(0),vec3(0,0,1),vec3(0.5),vec3(0.00006,0,0),vec3(0,0.00006,0),"
    "vec2(0.001,0),vec2(0,0.001));"
    "color=vec4(uv-q,0,1);return;}"
    "if(i>=7){bool ok=i==7?valid_uv_jacobian(vec2(1e-8,0),vec2(0,1e-8)):"
    "i==8?valid_uv_jacobian(vec2(1e-4,1e-4),vec2(2e-4,2e-4)):"
    "valid_uv_jacobian(vec2(1,1),vec2(2,2.1));"
    "color=vec4(ok?1.0:0.0);return;}"
    "vec2 uv=vec2(i==2?0.75:i==4?0.10001:0.25,0.5);"
    "vec3 eye=i==0?vec3(0,0,1):i==3?vec3(1,0,0.1):vec3(1,0,1);"
    "float step_size=i==6?0.00000001:i==5?0.1:0.001;"
    "vec2 q=wall_parallax_uv(atlas,uv,vec4(0.1,0.1,0.9,0.9),"
    "vec3(0),vec3(0,0,1),eye,vec3(step_size,0,0),vec3(0,step_size,0),"
    "vec2(step_size/16.0,0),vec2(0,step_size/16.0));"
    "color=vec4((uv.x-q.x)*1000.0,q.x,q.y,1);}";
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
    GLuint vs=0,fs=0,program=0,vao=0,fbo=0,tex=0,input=0;
    GLint linked=0;float pixels[15*4];int result=1;
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE) ||
        !(window=SDL_CreateWindow("CSB wall parallax",16,16,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN)) ||
        !(context=SDL_GL_CreateContext(window))) { result=77;goto done; }
    vs=compile(GL_VERTEX_SHADER,vertex);fs=compile(GL_FRAGMENT_SHADER,fragment);
    if (!vs || !fs) goto done;
    program=glCreateProgram();glAttachShader(program,vs);glAttachShader(program,fs);
    glLinkProgram(program);glGetProgramiv(program,GL_LINK_STATUS,&linked);
    if (!linked) goto done;
    const unsigned char colors[8]={0,0,0,255,255,255,255,255};
    glGenTextures(1,&input);glBindTexture(GL_TEXTURE_2D,input);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,2,1,0,GL_RGBA,GL_UNSIGNED_BYTE,colors);
    glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,15,1,0,GL_RGBA,GL_FLOAT,NULL);
    glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) goto done;
    glGenVertexArrays(1,&vao);glBindVertexArray(vao);glUseProgram(program);
    glBindTexture(GL_TEXTURE_2D,input);glUniform1i(glGetUniformLocation(program,"atlas"),0);
    glViewport(0,0,15,1);glDrawArrays(GL_TRIANGLES,0,3);
    glReadPixels(0,0,15,1,GL_RGBA,GL_FLOAT,pixels);
    if (glGetError()!=GL_NO_ERROR) goto done;
    if (fabsf(pixels[0])>0.001f || pixels[4]<0.5f || pixels[4]>1.0f ||
        fabsf(pixels[8])>0.001f || fabsf(pixels[12])>0.001f ||
        pixels[17]<0.0999f || pixels[17]>0.1001f || fabsf(pixels[20])>0.001f ||
        fabsf(pixels[24]-pixels[4])>0.001f || pixels[28]!=1.0f ||
        pixels[32]!=0.0f || pixels[36]!=1.0f ||
        fabsf(pixels[40]-1.0f/12.0f)>1e-5f ||
        fabsf(pixels[41]-1.0f/12.0f)>1e-5f) goto done;
    const float expected_weight[4]={0.0f,7.0f/27.0f,20.0f/27.0f,1.0f};
    for (int i=0;i<4;++i)
        if (fabsf(pixels[(11+i)*4]-expected_weight[i])>0.0001f) goto done;
    /* Uniform bright height is zero and must return the original UV.
     * A dark first sample still moves along the projected ray. */
    for (int i=0;i<3;++i) {
        const float levels[3]={0.1f,0.2f,0.8f};
        const float c=levels[i];
        const float rgba[4]={c,c,c,1.0f};
        glBindTexture(GL_TEXTURE_2D,input);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,1,1,0,GL_RGBA,GL_FLOAT,rgba);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(1,0,1,1,GL_RGBA,GL_FLOAT,pixels);
        if (glGetError()!=GL_NO_ERROR ||
            (i==0 ? fabsf(pixels[0])<0.001f : fabsf(pixels[0])>0.0001f)) goto done;
    }
    result=0;
done:
    if (context) {
        if (vao) glDeleteVertexArrays(1,&vao);
        if (fbo) glDeleteFramebuffers(1,&fbo);
        if (tex) glDeleteTextures(1,&tex);
        if (input) glDeleteTextures(1,&input);
        if (program) glDeleteProgram(program);
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        SDL_GL_DestroyContext(context);
    }
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();return result;
}
