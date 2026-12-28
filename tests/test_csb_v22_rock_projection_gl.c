/* Check the production Rockpile projection under rigid poses and reflection. */
#include <SDL3/SDL.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static const char vertex[] =
    "#version 330 core\n"
    "out vec2 uv;void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);"
    "uv=p;gl_Position=vec4(p*2.0-1.0,0,1);}";
static const char fragment[] =
    "#version 330 core\n"
    "in vec2 uv;out vec4 result;"
    "uniform sampler2D albedo_atlas,detail_atlas;uniform int output_normal;"
#include "../src/csb_gpu/csb_v22_rock_projection_glsl.inc"
    "void main(){vec3 p=vec3(uv*0.4,0.17);"
    "vec3 n=normalize(vec3(0.3,0.7,0.5));"
    "vec3 world=rock_world(p)+vec3(rock_origin.x,0,rock_origin.y);"
    "vec3 color,mapped;float rough;"
    "rock_project(world,rock_world(n),dFdx(world),dFdy(world),color,mapped,rough);"
    "result=output_normal!=0?vec4(rock_local(mapped),rough):vec4(color,rough);}";

static GLuint compile(GLenum type,const char *source)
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
    enum { W=32,H=32,TW=576,TH=384,COUNT=W*H*4 };
    SDL_Window *window=NULL;
    SDL_GLContext context=NULL;
    GLuint vs=0,fs=0,program=0,vao=0,fbo=0,tex[3]={0};
    float reference[2][COUNT],pixels[COUNT],*map=NULL;
    static const float bases[][3]={{1,0,1},{0,1,1},{-1,0,-1},{0,-1,-1}};
    int result=1;
    GLint linked=0;
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE) ||
        !(window=SDL_CreateWindow("CSB stone projection",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN)) ||
        !(context=SDL_GL_CreateContext(window))) {
        result=77;
        goto cleanup;
    }
    vs=compile(GL_VERTEX_SHADER,vertex);
    fs=compile(GL_FRAGMENT_SHADER,fragment);
    if (!vs || !fs || !(program=glCreateProgram())) goto cleanup;
    glAttachShader(program,vs);glAttachShader(program,fs);
    glLinkProgram(program);glGetProgramiv(program,GL_LINK_STATUS,&linked);
    if (!linked || !(map=malloc((size_t)TW*TH*4*sizeof(float)))) goto cleanup;
    glGenTextures(3,tex);
    for (int i=0;i<3;++i) {
        glBindTexture(GL_TEXTURE_2D,tex[i]);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    }
    for (int kind=0;kind<2;++kind) {
        for (int y=0;y<TH;++y) for (int x=0;x<TW;++x) {
            float a=6.2831853f*(x%144)/143.0f,b=6.2831853f*y/383.0f;
            size_t i=((size_t)y*TW+x)*4;
            map[i]=kind?0.5f+0.12f*sinf(3*a):0.5f+0.2f*sinf(3*a+b);
            map[i+1]=kind?0.5f+0.12f*cosf(2*b):0.5f+0.2f*cosf(a-2*b);
            map[i+2]=kind?0.98f:0.6f;
            map[i+3]=0.7f;
        }
        glActiveTexture(GL_TEXTURE0+kind);glBindTexture(GL_TEXTURE_2D,tex[kind]);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,TW,TH,0,GL_RGBA,GL_FLOAT,map);
    }
    glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,tex[2]);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,W,H,0,GL_RGBA,GL_FLOAT,NULL);
    glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[2],0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) goto cleanup;
    glGenVertexArrays(1,&vao);glBindVertexArray(vao);
    glViewport(0,0,W,H);glUseProgram(program);
    glUniform1i(glGetUniformLocation(program,"albedo_atlas"),0);
    glUniform1i(glGetUniformLocation(program,"detail_atlas"),1);
    for (int kind=0;kind<2;++kind) for (int pose=0;pose<4;++pose) {
        glUniform1i(glGetUniformLocation(program,"output_normal"),kind);
        glUniform2f(glGetUniformLocation(program,"rock_origin"),pose*2.3f,-pose*1.7f);
        glUniform3fv(glGetUniformLocation(program,"rock_basis"),1,bases[pose]);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,W,H,GL_RGBA,GL_FLOAT,pixels);
        if (glGetError()!=GL_NO_ERROR) goto cleanup;
        if (!pose) for (int i=0;i<COUNT;++i) reference[kind][i]=pixels[i];
        else for (int i=0;i<COUNT;++i)
            if (!isfinite(pixels[i]) || fabsf(pixels[i]-reference[kind][i])>0.0002f) {
                fprintf(stderr,"Projection kind %d pose %d channel %d differs\n",kind,pose,i);
                goto cleanup;
            }
    }
    if (fabsf(reference[0][0]-reference[0][4*17])<0.001f) goto cleanup;
    puts("CSB Rockpile projection: color and normals stable across four poses");
    result=0;
cleanup:
    free(map);
    if (context) {
        glDeleteVertexArrays(1,&vao);glDeleteFramebuffers(1,&fbo);
        glDeleteTextures(3,tex);glDeleteProgram(program);
        glDeleteShader(vs);glDeleteShader(fs);SDL_GL_DestroyContext(context);
    }
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
}
