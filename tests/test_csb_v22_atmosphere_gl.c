/* Exercise homogeneous transmittance for surface and scattering paths on the GPU. */
#include <SDL3/SDL.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <math.h>
#include <stdio.h>
static const char fragment[] =
    "#version 330 core\n"
    "out vec4 color;"
#include "../src/csb_gpu/csb_v22_atmosphere_glsl.inc"
#include "../src/csb_gpu/csb_v22_scatter_sampling_glsl.inc"
    "void main(){if(gl_FragCoord.y>4.0){"
    "float i=float(int(gl_FragCoord.x));bool reverse=gl_FragCoord.y>5.0;"
    "float b=reverse?2.3995+i*0.0001:-0.3995-i*0.0001;"
    "ScatterInterval interval=scatter_interval(b,0.01,0.0,2.0);float sum=0.0;"
    "for(int j=0;j<6;j++){float weight;float t=scatter_sample(interval,j,weight);"
    "float q=(t-(reverse?1.5:0.5))/0.1;"
    "sum+=weight*exp(-q*q)/max(0.01+(t-b)*(t-b),0.04);}"
    "color=vec4(sum,0,0,1);return;}"
    "if(gl_FragCoord.y>3.0){"
    "float p=0.3995+float(int(gl_FragCoord.x))*0.0001;"
    "ScatterInterval interval=scatter_interval(1.0,p*p,0.0,2.0);float sum=0.0;"
    "for(int j=0;j<6;j++){float weight;float t=scatter_sample(interval,j,weight);"
    "float q=(t-0.5)/0.1;sum+=weight*exp(-q*q)/max(p*p+(t-1.0)*(t-1.0),0.04);}"
    "color=vec4(sum,0,0,1);return;}"
    "if(gl_FragCoord.y>2.0){"
    "float p=float(int(gl_FragCoord.x))*0.04;"
    "ScatterInterval interval=scatter_interval(1.0,p*p,0.0,2.0);float sum=0.0;"
    "for(int j=0;j<6;j++){float weight;float t=scatter_sample(interval,j,weight);"
    "sum+=weight/max(p*p+(t-1.0)*(t-1.0),0.04);}"
    "color=vec4(sum,0,0,1);return;}"
    "if(gl_FragCoord.y>1.0){"
    "float v=source_horizon_visibility(2.5+float(int(gl_FragCoord.x))*0.25);"
    "color=vec4(v,v,0,1);return;}"
    "float d=float(int(gl_FragCoord.x))/5.0;"
    "float eye=d*0.7,light=d*0.3;"
    "color=vec4(atmospheric_transmission(0.45,d),"
    "atmospheric_transmission(0.45,eye)*atmospheric_transmission(0.45,light),"
    "atmospheric_transmission(0.0,d),atmospheric_transmission(0.45,-d));}";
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
    GLint linked=0;float pixels[11*6*4];int result=1;
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE) ||
        !(window=SDL_CreateWindow("CSB atmosphere",16,16,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN)) ||
        !(context=SDL_GL_CreateContext(window))) { result=77;goto done; }
    vs=compile(GL_VERTEX_SHADER,vertex);fs=compile(GL_FRAGMENT_SHADER,fragment);
    if (!vs || !fs) goto done;
    program=glCreateProgram();glAttachShader(program,vs);glAttachShader(program,fs);
    glLinkProgram(program);glGetProgramiv(program,GL_LINK_STATUS,&linked);
    if (!linked) goto done;
    glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,11,6,0,GL_RGBA,GL_FLOAT,NULL);
    glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) goto done;
    glGenVertexArrays(1,&vao);glBindVertexArray(vao);glUseProgram(program);
    glViewport(0,0,11,6);glDrawArrays(GL_TRIANGLES,0,3);
    glReadPixels(0,0,11,6,GL_RGBA,GL_FLOAT,pixels);
    if (glGetError()!=GL_NO_ERROR) goto done;
    for (int i=0;i<33;++i) {
        const float *p=pixels+i*4;
        if (i>=22) {
            double perpendicular=(i-22)*0.04, reference=0.0;
            for (int j=0;j<10000;++j) {
                double d=(j+0.5)*0.0002-1.0;
                reference+=0.0002/fmax(perpendicular*perpendicular+d*d,0.04);
            }
            if (!isfinite(p[0]) || fabs(p[0]/reference-1.0)>0.06 ||
                p[1]!=0 || p[2]!=0 || p[3]!=1) {
                fprintf(stderr,"Scatter sample %d: %f reference %f\n",i-22,p[0],reference);
                goto done;
            }
            continue;
        }
        if (i>=11) {
            float t=fminf(1.0f,fmaxf(0.0f,((float)(i%11)*0.25f-0.75f)/1.25f));
            float expected=1.0f-t*t*(3.0f-2.0f*t);
            if (!isfinite(p[0]) || fabsf(p[0]-expected)>0.00001f ||
                fabsf(p[1]-expected)>0.00001f || p[2]!=0 || p[3]!=1) goto done;
            continue;
        }
        float expected=expf(-0.45f*(float)(i%11)/5.0f);
        if (!isfinite(p[0]) || fabsf(p[0]-expected)>0.00001f ||
            fabsf(p[1]-expected)>0.00001f || p[2]!=1 || p[3]!=1)
            goto done;
    }
    {
        float largest=0;
        for (int row=3;row<6;++row) for (int i=1;i<11;++i) {
            int k=row*11+i;
            if (!isfinite(pixels[k*4]) || !isfinite(pixels[(k-1)*4]) ||
                pixels[k*4+1]!=0 || pixels[k*4+2]!=0 || pixels[k*4+3]!=1)
                goto done;
            float delta=fabsf(pixels[k*4]-pixels[(k-1)*4]);
            largest=fmaxf(largest,delta);
        }
        printf("CSB scatter switch maximum step: %.6f\n",largest);
        if (!isfinite(largest) || largest>0.01f) goto done;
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
