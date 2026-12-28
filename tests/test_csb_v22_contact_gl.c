/* A planar depth slope must not shadow itself at a contact boundary. */
#include <SDL3/SDL.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <math.h>
#include <stdio.h>

static const char vertex[] =
    "#version 330 core\n"
    "out vec2 uv;void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);"
    "uv=p;gl_Position=vec4(p*2.0-1.0,0,1);}";
static const char fragment[] =
    "#version 330 core\n"
    "in vec2 uv;out vec4 result;uniform sampler2D depths;uniform vec2 sample_point;"
#include "../src/csb_gpu/csb_v22_post_glsl.inc"
#include "../src/csb_gpu/csb_v22_contact_glsl.inc"
    "void main(){float c=texture(depths,sample_point).r;"
    "result=vec4(contact_occlusion(depths,sample_point,c),0,0,1);}";

static GLuint compile(GLenum type,const char *source)
{
    GLuint shader=glCreateShader(type);
    GLint ok=0;
    glShaderSource(shader,1,&source,NULL);glCompileShader(shader);
    glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
    if (!ok) {
        char log[2048];
        glGetShaderInfoLog(shader,sizeof(log),NULL,log);fprintf(stderr,"%s\n",log);
        glDeleteShader(shader);return 0;
    }
    return shader;
}

int main(void)
{
    SDL_Window *window=NULL;
    SDL_GLContext context=NULL;
    GLuint vs=0,fs=0,program=0,vao=0,fbo=0,tex[2]={0};
    float depth[49],pixel[4];
    GLint linked=0;
    int result=1;
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE) ||
        !(window=SDL_CreateWindow("CSB contact",16,16,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN)) ||
        !(context=SDL_GL_CreateContext(window))) {
        result=77;goto cleanup;
    }
    vs=compile(GL_VERTEX_SHADER,vertex);fs=compile(GL_FRAGMENT_SHADER,fragment);
    if (!vs || !fs || !(program=glCreateProgram())) goto cleanup;
    glAttachShader(program,vs);glAttachShader(program,fs);
    glLinkProgram(program);glGetProgramiv(program,GL_LINK_STATUS,&linked);
    if (!linked) goto cleanup;
    glGenTextures(2,tex);
    for (int i=0;i<2;++i) {
        glBindTexture(GL_TEXTURE_2D,tex[i]);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    }
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,1,1,0,GL_RGBA,GL_FLOAT,NULL);
    glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[1],0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) goto cleanup;
    glGenVertexArrays(1,&vao);glBindVertexArray(vao);glViewport(0,0,1,1);
    glUseProgram(program);glUniform1i(glGetUniformLocation(program,"depths"),0);
    for (int scenario=0;scenario<10;++scenario) {
        float slope=scenario==0?0.0f:scenario==2?-0.001f:0.001f;
        for (int y=0;y<7;++y) for (int x=0;x<7;++x)
            depth[y*7+x]=0.5f+(x-3)*slope+(y-3)*slope;
        if (scenario==3) depth[3*7+4]-=0.012f;
        glUniform2f(glGetUniformLocation(program,"sample_point"),
                    scenario==4||scenario==8?0.5f/7:
                    scenario==5||scenario==9?6.5f/7:0.5f,
                    scenario==6||scenario==8?0.5f/7:
                    scenario==7||scenario==9?6.5f/7:0.5f);
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,tex[0]);
        glTexImage2D(GL_TEXTURE_2D,0,GL_R32F,7,7,0,GL_RED,GL_FLOAT,depth);
        glDrawArrays(GL_TRIANGLES,0,3);glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,pixel);
        if (glGetError()!=GL_NO_ERROR || !isfinite(pixel[0]) ||
            (scenario!=3 && pixel[0]>0.0001f) || (scenario==3 && pixel[0]<0.05f)) {
            fprintf(stderr,"Contact scenario %d: %f\n",scenario,pixel[0]);goto cleanup;
        }
    }
    puts("CSB contact: sloped plane and nearby occluder passed");result=0;
cleanup:
    if (context) {
        glDeleteVertexArrays(1,&vao);glDeleteFramebuffers(1,&fbo);
        glDeleteTextures(2,tex);glDeleteProgram(program);
        glDeleteShader(vs);glDeleteShader(fs);SDL_GL_DestroyContext(context);
    }
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();return result;
}
