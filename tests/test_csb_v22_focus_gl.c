/* Verify visibility rejection in the production focus pass. */
#include <SDL3/SDL.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <math.h>
#include <stdio.h>
#include "csb_v22_focus_budget.h"
static const char fragment[] =
#include "../src/csb_gpu/csb_v22_focus_glsl.inc"
    ;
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
    if (csb_v22_focus_samples_per_subject(0)!=0 ||
        csb_v22_focus_samples_per_subject(1)!=8 ||
        csb_v22_focus_samples_per_subject(16)!=8 ||
        csb_v22_focus_samples_per_subject(17)!=7 ||
        csb_v22_focus_samples_per_subject(32)!=4 ||
        csb_v22_focus_samples_per_subject(128)!=1 ||
        csb_v22_focus_samples_per_subject(129)!=0) return 1;
    SDL_Window *window=NULL;SDL_GLContext context=NULL;
    GLuint vs=0,fs=0,program=0,vao=0,fbo=0,tex=0,input=0;
    GLint linked=0;float pixel=0;int result=1;
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE) ||
        !(window=SDL_CreateWindow("CSB focus visibility",16,16,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN)) ||
        !(context=SDL_GL_CreateContext(window))) { result=77;goto done; }
    vs=compile(GL_VERTEX_SHADER,vertex);fs=compile(GL_FRAGMENT_SHADER,fragment);
    if (!vs || !fs) goto done;
    program=glCreateProgram();glAttachShader(program,vs);glAttachShader(program,fs);
    glLinkProgram(program);glGetProgramiv(program,GL_LINK_STATUS,&linked);
    if (!linked) goto done;
    glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,1,1,0,GL_RGBA,GL_FLOAT,NULL);
    glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) goto done;
    glGenVertexArrays(1,&vao);glBindVertexArray(vao);glUseProgram(program);
    const float depths[4]={0.2f,0.6f,0.8f,1.0f};
    const float candidates[4][4]={{0.125f,0.5f,0.7f,0.00003f},
        {0.375f,0.5f,0.6f,0.00003f},{0.625f,0.5f,0.8f,0.00003f},
        {0.875f,0.5f,1.0f,0.00003f}};
    glGenTextures(1,&input);glBindTexture(GL_TEXTURE_2D,input);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D,0,GL_R32F,4,1,0,GL_RED,GL_FLOAT,depths);
    glUniform1i(glGetUniformLocation(program,"scene_depth"),0);
    glUniform4fv(glGetUniformLocation(program,"candidates"),4,&candidates[0][0]);
    glViewport(0,0,1,1);
    /* The closest candidate is hidden, the second is visible, and the
     * cleared background must never become a focus subject. */
    glUniform1i(glGetUniformLocation(program,"candidate_count"),4);
    glDrawArrays(GL_TRIANGLES,0,3);
    glReadPixels(0,0,1,1,GL_RED,GL_FLOAT,&pixel);
    if (glGetError()!=GL_NO_ERROR || fabsf(pixel-0.6f)>0.00001f) goto done;
    const float hidden[4]={0.125f,0.5f,0.7f,0.00003f};
    glUniform4fv(glGetUniformLocation(program,"candidates"),1,hidden);
    glUniform1i(glGetUniformLocation(program,"candidate_count"),1);
    glDrawArrays(GL_TRIANGLES,0,3);
    glReadPixels(0,0,1,1,GL_RED,GL_FLOAT,&pixel);
    if (fabsf(pixel+1.0f)>0.00001f) goto done;
    glUniform1i(glGetUniformLocation(program,"candidate_count"),0);
    glDrawArrays(GL_TRIANGLES,0,3);
    glReadPixels(0,0,1,1,GL_RED,GL_FLOAT,&pixel);
    if (glGetError()!=GL_NO_ERROR || fabsf(pixel+1.0f)>0.00001f) goto done;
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
