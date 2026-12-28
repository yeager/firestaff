/* Compare production GGX masking GLSL to the Smith equation in double
 * precision, including grazing angles. */
#include <SDL3/SDL.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static const char fragment[] =
    "#version 330 core\n"
    "uniform float nl,nv,rough;out vec4 color;\n"
#include "../src/csb_gpu/csb_v22_ggx_glsl.inc"
    "void main(){float a=rough*rough;float a2=a*a;"
    "color=vec4(ggx_smith_g1(nl,a2),ggx_smith_g1(nv,a2),"
    "ggx_smith_g(nl,nv,a2),1.0);}\n";
static const char vertex[] =
    "#version 330 core\n"
    "void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);"
    "gl_Position=vec4(p*2.0-1.0,0,1);}\n";

static GLuint compile(GLenum type, const char *source)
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

static double smith(double c, double a2)
{
    return 2*c/(c+sqrt(a2+(1-a2)*c*c));
}

int main(void)
{
    static const float cases[][3]={{1,1,1},{0,1,0.08f},{0.001f,0.01f,0.08f},
        {0.01f,0.2f,0.3f},{0.2f,0.6f,0.5f},{0.4f,0.9f,0.9f},
        {1,0.1f,0.7f},{0.5f,0.5f,0.25f}};
    SDL_Window *window=NULL;
    SDL_GLContext context=NULL;
    GLuint vs=0,fs=0,program=0,vao=0,fbo=0,texture=0;
    GLint linked=0;
    int result=1;
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE) ||
        !(window=SDL_CreateWindow("CSB GGX",16,16,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN)) ||
        !(context=SDL_GL_CreateContext(window))) {
        result=77;
        goto cleanup;
    }
    vs=compile(GL_VERTEX_SHADER,vertex);
    fs=compile(GL_FRAGMENT_SHADER,fragment);
    if (!vs || !fs) goto cleanup;
    program=glCreateProgram();
    glAttachShader(program,vs); glAttachShader(program,fs);
    glLinkProgram(program); glGetProgramiv(program,GL_LINK_STATUS,&linked);
    if (!linked) goto cleanup;
    glGenTextures(1,&texture); glBindTexture(GL_TEXTURE_2D,texture);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,1,1,0,GL_RGBA,GL_FLOAT,NULL);
    glGenFramebuffers(1,&fbo); glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) goto cleanup;
    glGenVertexArrays(1,&vao); glBindVertexArray(vao);
    glViewport(0,0,1,1); glUseProgram(program);
    for (unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);++i) {
        float pixel[4]={0};
        double a=cases[i][2]*cases[i][2], a2=a*a;
        double l=smith(cases[i][0],a2), v=smith(cases[i][1],a2);
        glUniform1f(glGetUniformLocation(program,"nl"),cases[i][0]);
        glUniform1f(glGetUniformLocation(program,"nv"),cases[i][1]);
        glUniform1f(glGetUniformLocation(program,"rough"),cases[i][2]);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,1,1,GL_RGBA,GL_FLOAT,pixel);
        if (glGetError()!=GL_NO_ERROR || !isfinite(pixel[0]) ||
            !isfinite(pixel[1]) || !isfinite(pixel[2]) ||
            fabs(pixel[0]-l)>2e-6 || fabs(pixel[1]-v)>2e-6 ||
            fabs(pixel[2]-l*v)>2e-6) {
            fprintf(stderr,"GGX case %u: got %.8f %.8f %.8f expected %.8f %.8f %.8f\n",
                    i,pixel[0],pixel[1],pixel[2],l,v,l*v);
            goto cleanup;
        }
    }
    puts("CSB GGX GLSL: separable Smith masking matches the BRDF equation");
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
