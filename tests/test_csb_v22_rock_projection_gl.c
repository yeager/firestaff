/* Check the production Rockpile and Stone Golem material projections. */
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
#include "../src/csb_gpu/csb_v22_normal_filter_glsl.inc"
#include "../src/csb_gpu/csb_v22_golem_pose_glsl.inc"
#include "../src/csb_gpu/csb_v22_golem_projection_glsl.inc"
    "uniform vec3 facing;"

    "void main(){vec3 p=vec3(uv*0.4,0.17);"
    "vec3 n=normalize(vec3(0.3,0.7,0.5));"
    "vec3 world=rock_world(p)+vec3(rock_origin.x,0,rock_origin.y);"
    "vec3 color,mapped;float rough;"
    "if(rock_surface>=2){"
    "if(output_normal==3){"
    "vec2 tc=(vec2(220.5,235.5)+vec2(floor(gl_FragCoord.x),0.0))/vec2(576,384);"
    "result=golem_cubic(albedo_atlas,tc);return;}"
    "p=output_normal==2?vec3(uv*0.024+vec2(-0.012,0.65),0.083):"
    "vec3(0.0,uv.y*0.9,(uv.x-0.5)*0.32);"
    "bool swing=rock_surface==3&&rock_basis.x==1.0;"
    "float angle=rock_surface==3?(swing?0.20:0.55)*smoothstep(0.40,0.55,p.y):0.0;"
    "mat2 lean=mat2(cos(angle),sin(angle),-sin(angle),cos(angle));"
    "vec2 arm=swing?vec2(-0.15,0.115)*smoothstep(0.55,0.65,p.y):vec2(0);"
    "vec2 posed=lean*(p.yz+arm-vec2(0.45,0))+vec2(0.45,0);"
    "vec3 yza=rock_surface==3?golem_rest(posed,p.yz+vec2(0.01,0.5),rock_basis.x):vec3(0);"
    "if(rock_surface==2&&rock_basis.x==1.0){yza.x=p.x;p.x+=0.03;}"
    "if(rock_surface==2&&rock_basis.x==0.0){yza.xy=p.yz;posed+=vec2(-0.09,0.15);}"
    "n=normalize(facing);n.yz=lean*n.yz;"
    "world=rock_world(vec3(p.x,posed))+vec3(rock_origin.x,0,rock_origin.y);"
    "float len;golem_project(world,rock_world(n),yza,color,mapped,rough,len);"
    "if(output_normal==2){vec3 local=rock_local(mapped);"
    "local.yz=transpose(lean)*local.yz;"
    "result=vec4(color.rg,local.xy);return;}"
    "float error=rock_surface==3?length(yza-vec3(p.yz,angle)):0.0;"
    "result=vec4(color.r,length(rock_local(mapped)-n),error,rough);return;}"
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
    /* Label the six C09 atlas faces in signed X/Y/Z order. With a flat
     * normal map the blend must preserve the geometric normal, including
     * at ties between projection axes and during the bent attack. */
    for (int kind=0;kind<2;++kind) {
        for (int y=0;y<TH;++y) for (int x=0;x<TW;++x) {
            size_t i=((size_t)y*TW+x)*4;
            int face=(y/192)*3+x/192;
            map[i]=kind?0.5f:(face+1)*0.125f;
            map[i+1]=0.5f;
            map[i+2]=1.0f;
            map[i+3]=0.625f;
        }
        glActiveTexture(GL_TEXTURE0+kind);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,TW,TH,GL_RGBA,GL_FLOAT,map);
    }
    static const float cases[][4]={
        {1,0,0,1},{-1,0,0,2},{0,1,0,3},{0,-1,0,4},{0,0,1,5},{0,0,-1,6},
        {1,0,1,3},{-1,-1,-1,4}
    };
    for (int surface=2;surface<=3;++surface) for (int pose=0;pose<4;++pose) {
        glUniform1i(glGetUniformLocation(program,"rock_surface"),surface);
        glUniform2f(glGetUniformLocation(program,"rock_origin"),pose*2.3f,-pose*1.7f);
        glUniform3fv(glGetUniformLocation(program,"rock_basis"),1,bases[pose]);
        for (unsigned j=0;j<sizeof(cases)/sizeof(cases[0]);++j) {
            glUniform3fv(glGetUniformLocation(program,"facing"),1,cases[j]);
            glDrawArrays(GL_TRIANGLES,0,3);
            glReadPixels(0,0,W,H,GL_RGBA,GL_FLOAT,pixels);
            if (glGetError()!=GL_NO_ERROR) goto cleanup;
            for (int i=0;i<COUNT;i+=4) {
                if (!(fabsf(pixels[i]-cases[j][3]*0.125f)<0.0003f &&
                      pixels[i+1]<0.0001f && pixels[i+2]<0.0001f &&
                      fabsf(pixels[i+3]-0.625f)<0.0001f)) {
                    fprintf(stderr,"Golem %d pose %d case %u pixel %d: %g %g %g %g\n",
                            surface,pose,j,i/4,pixels[i],pixels[i+1],pixels[i+2],pixels[i+3]);
                    goto cleanup;
                }
            }
        }
    }
    puts("CSB Golem projection: six faces, blended edges and attack coordinates passed");
    /* Magnify the same patch of the front tile. Lighting relief should
     * stay attached to the unposed surface and preserve the palette hue.
     * The distant flat-normal cases above also check the fade-out. */
    glUniform1i(glGetUniformLocation(program,"output_normal"),2);
    glUniform3f(glGetUniformLocation(program,"facing"),0.0f,0.0f,1.0f);
    for (int surface=2;surface<=3;++surface) for (int pose=0;pose<4;++pose) {
        float low=1.0f,high=0.0f;
        int relief=0;
        glUniform1i(glGetUniformLocation(program,"rock_surface"),surface);
        glUniform2f(glGetUniformLocation(program,"rock_origin"),pose*2.3f,-pose*1.7f);
        glUniform3fv(glGetUniformLocation(program,"rock_basis"),1,bases[pose]);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,W,H,GL_RGBA,GL_FLOAT,pixels);
        if (glGetError()!=GL_NO_ERROR) goto cleanup;
        for (int i=0;i<COUNT;i+=4) {
            if (!(fabsf(pixels[i]-1.25f*pixels[i+1])<1e-5f)) goto cleanup;
            low=fminf(low,pixels[i]);
            high=fmaxf(high,pixels[i]);
            relief+=hypotf(pixels[i+2],pixels[i+3])>0.02f;
            for (int c=0;c<4;++c) {
                if (surface==2&&!pose) reference[0][i+c]=pixels[i+c];
                if (!(fabsf(reference[0][i+c]-pixels[i+c])<0.001f)) {
                    fprintf(stderr,"Golem material slipped on pose %d surface %d: %g %g\n",
                            pose,surface,reference[0][i+c],pixels[i+c]);
                    goto cleanup;
                }
            }
        }
        if (high-low<0.02f || relief<W*H/2) goto cleanup;
    }
    /* A unit impulse through a separable cubic B-spline gives 4/9
     * at the center, 1/9 one texel away and zero beyond that. */
    for (int i=0;i<TW*TH*4;++i) map[i]=0.0f;
    map[(235*TW+220)*4]=1.0f;
    glActiveTexture(GL_TEXTURE0);
    glTexSubImage2D(GL_TEXTURE_2D,0,0,0,TW,TH,GL_RGBA,GL_FLOAT,map);
    glUniform1i(glGetUniformLocation(program,"output_normal"),3);
    glDrawArrays(GL_TRIANGLES,0,3);
    glReadPixels(0,0,W,H,GL_RGBA,GL_FLOAT,pixels);
    if (glGetError()!=GL_NO_ERROR || !(fabsf(pixels[0]-4.0f/9)<0.002f &&
        fabsf(pixels[4]-1.0f/9)<0.002f && fabsf(pixels[8])<0.0001f)) goto cleanup;
    puts("CSB Golem magnification: cubic filter, pose stability and palette hue passed");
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
