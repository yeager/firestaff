/* Exercise the production normal-filter GLSL on a one-pixel framebuffer. */
#include <SDL3/SDL.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static const char fragment[] =
    "#version 330 core\n"
    "uniform float r,l; out vec4 color;\n"
#include "../src/csb_gpu/csb_v22_normal_filter_glsl.inc"
    "void main(){color=vec4(filtered_roughness(r,l),0,0,1);}\n";
static const char vertex[] =
    "#version 330 core\n"
    "void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);"
    "gl_Position=vec4(p*2.0-1.0,0,1);}\n";

static GLuint compile_shader(GLenum type, const char *source)
{
    GLuint shader=glCreateShader(type);
    GLint ok=0;
    glShaderSource(shader,1,&source,NULL);
    glCompileShader(shader);
    glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
    if (!ok) {
        char log[2048];
        glGetShaderInfoLog(shader,sizeof(log),NULL,log);
        fprintf(stderr,"%s\n",log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

int main(void)
{
    static const float cases[][2]={{0.08f,1},{0.5f,1},{0.4f,1.02f},
        {0.15f,0.95f},{0.4f,0.8f},{0.7f,0.5f},{1.0f,0.1f},{0.1f,0}};
    SDL_Window *window=NULL;
    SDL_GLContext context=NULL;
    GLuint vs=0,fs=0,program=0,vao=0,fbo=0,texture=0;
    GLint linked=0;
    int result=1;
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE) ||
        !(window=SDL_CreateWindow("CSB normal filter",16,16,
                                  SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN)) ||
        !(context=SDL_GL_CreateContext(window))) {
        result=77;
        goto cleanup;
    }
    vs=compile_shader(GL_VERTEX_SHADER,vertex);
    fs=compile_shader(GL_FRAGMENT_SHADER,fragment);
    if (!vs || !fs) goto cleanup;
    program=glCreateProgram();
    glAttachShader(program,vs); glAttachShader(program,fs);
    glLinkProgram(program); glGetProgramiv(program,GL_LINK_STATUS,&linked);
    if (!linked) goto cleanup;
    glGenTextures(1,&texture); glBindTexture(GL_TEXTURE_2D,texture);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
    glGenFramebuffers(1,&fbo); glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) goto cleanup;
    glGenVertexArrays(1,&vao); glBindVertexArray(vao);
    glViewport(0,0,1,1); glUseProgram(program);
    glDisable(GL_DITHER); glDisable(GL_FRAMEBUFFER_SRGB);
    for (unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);++i) {
        float r=cases[i][0], l=cases[i][1];
        float variance=fminf(fmaxf((1-l)/fmaxf(l,0.5f),0),0.25f);
        float alpha=r*r;
        int expected=(int)lroundf(255*sqrtf(sqrtf(fminf(alpha*alpha+variance,1))));
        unsigned char pixel[4]={0};
        glUniform1f(glGetUniformLocation(program,"r"),r);
        glUniform1f(glGetUniformLocation(program,"l"),l);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
        if (glGetError()!=GL_NO_ERROR || abs((int)pixel[0]-expected)>1) {
            fprintf(stderr,"normal filter case %u: got %u expected %d\n",i,pixel[0],expected);
            goto cleanup;
        }
    }
    puts("CSB normal filter GLSL: unit, shortened and bounded normals passed");
    result=0;
cleanup:
    if (context) {
        glDeleteVertexArrays(1,&vao); glDeleteFramebuffers(1,&fbo);
        glDeleteTextures(1,&texture); glDeleteProgram(program);
        glDeleteShader(vs); glDeleteShader(fs);
        SDL_GL_DestroyContext(context);
    }
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
}
