/* Compare the production contact shader to distances to original F31
 * source wall segments. The radius and attenuation are Modern choices. */
#include "csb_v22_wall_contact.h"
#include "csb_v22_door_source.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v22_fmtowns_atlas.h"
#include "csb_v22_scene_snapshot.h"
#include <SDL3/SDL.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char fragment[] =
    "#version 330 core\n"
    "out vec4 color;\n"
#include "../src/csb_gpu/csb_v22_wall_contact_glsl.inc"
    "void main(){int i=int(gl_FragCoord.x);int j=int(gl_FragCoord.y);"
    "vec2 cell=vec2(float(i%33-16),float(-(i/33)));"
    "vec2 p=cell+vec2(float(j%3-1),float(j/3-1))*0.45;"
    "color=vec4(wall_contact_ao(p),wall_vertical_contact(float(i)/164.0),0,1);}";
static const char vertex[] =
    "#version 330 core\n"
    "void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);"
    "gl_Position=vec4(p*2.0-1.0,0,1);}";
static GLuint compile(GLenum type,const char *src)
{
    GLuint shader=glCreateShader(type);GLint ok=0;
    glShaderSource(shader,1,&src,NULL);glCompileShader(shader);
    glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
    if (!ok) { char log[2048];glGetShaderInfoLog(shader,sizeof(log),NULL,log);
        fprintf(stderr,"%s\n",log);glDeleteShader(shader);return 0; }
    return shader;
}
static int read_square(void *ctx,int level,int x,int y)
{
    return csb_v1_dungeon_f0151_get_square_pc34(ctx,level,x,y);
}
static float expected(const CSB_V22_DrawPacket *packet,float x,float z,float *single)
{
    float distance[2]={10.0f,10.0f};
    for (int i=0;i<packet->wall_count;++i) {
        const CSB_V22_DrawWall *w=&packet->walls[i];
        if (w->masked||w->bottom>0.0001f||w->top<0.9999f) continue;
        float dx=w->x1-w->x0,dz=w->z1-w->z0,l=dx*dx+dz*dz;
        if (l<0.99f||l>1.01f) continue;
        float t=fminf(1,fmaxf(0,((x-w->x0)*dx+(z-w->z0)*dz)/l));
        int axis=fabsf(dx)<fabsf(dz) ? 0 : 1;
        distance[axis]=fminf(distance[axis],hypotf(x-w->x0-t*dx,z-w->z0-t*dz));
    }
    float nearest=fminf(distance[0],distance[1]);
    float t=fminf(1,fmaxf(0,nearest/CSB_V22_CONTACT_RADIUS));
    *single=0.80f+0.20f*t*t*(3-2*t);
    float visibility=1.0f;
    for (int axis=0;axis<2;++axis) {
        float t=fminf(1,fmaxf(0,distance[axis]/CSB_V22_CONTACT_RADIUS));
        visibility*=0.80f+0.20f*t*t*(3-2*t);
    }
    return visibility;
}
static uint8_t *read_file(const char *path,size_t *size)
{
    FILE *f=fopen(path,"rb");uint8_t *p=NULL;long n;
    if (!f) return NULL;
    if (!fseek(f,0,SEEK_END)&&(n=ftell(f))>0&&n<32*1024*1024&&
        !fseek(f,0,SEEK_SET)&&(p=malloc((size_t)n))) {
        if (fread(p,1,(size_t)n,f)!=(size_t)n) {free(p);p=NULL;}
        else *size=(size_t)n;
    }
    fclose(f);return p;
}
int main(int argc,char **argv)
{
    static CSB_V1_DungeonData dungeon;
    static CSB_V22_SceneMesh mesh;
    static CSB_V22_DrawPacket packet;
    static uint8_t atlas[CSB_V22_F31_ATLAS_RGBA_BYTES],palette[256][3];
    static float pixels[165*9*4];
    CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT];
    CSB_V22_SceneSnapshot snapshot;
    uint32_t words[CSB_V22_CONTACT_WORDS],empty[CSB_V22_CONTACT_WORDS];
    uint8_t *graphics=NULL;size_t size=0;
    SDL_Window *window=NULL;SDL_GLContext context=NULL;
    GLuint vs=0,fs=0,program=0,vao=0,fbo=0,texture=0;
    GLint linked=0;int result=1,scenes=0,samples=0,corners=0;
    if (argc!=3) return 1;
    {
        /* Masked doors, partial panels and non-grid segments must not
         * manufacture a solid contact along an aperture. */
        CSB_V22_DrawWall controls[4] = {
            {-.5f,0,.5f,0,0,1,1,0,0,0,0},
            {-.5f,-.5f,.5f,-.5f,0,.5f,0,0,0,0,0},
            {-.25f,.5f,.25f,.5f,0,1,0,0,0,0,0},
            {-.5f,-.5f,.5f,-.5f,0,1,0,0,0,0,0}
        };
        if (!csb_v22_wall_contact_build(controls,3,words) ||
            memcmp(words,(uint32_t[CSB_V22_CONTACT_WORDS]){0},sizeof(words)) ||
            !csb_v22_wall_contact_build(controls+3,1,words) ||
            !(words[16/8] & (8u<<((16%8)*4))) ||
            !(words[(33+16)/8] & (4u<<(((33+16)%8)*4))))
            return 1;
    }
    graphics=read_file(argv[2],&size);
    if (!graphics) return 77;
    for (int i=0;i<256;i++) for (int c=0;c<3;c++) palette[i][c]=(i&15)*4;
    if (csb_v1_dungeon_load_from_file(&dungeon,argv[1])||
        !csb_v22_fmtowns_build_albedo_atlas(graphics,size,palette,atlas,sizeof(atlas),rects))
        goto done;
    if (!SDL_Init(SDL_INIT_VIDEO)||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE)||
        !(window=SDL_CreateWindow("CSB wall contacts",16,16,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN))||
        !(context=SDL_GL_CreateContext(window))) { result=77;goto done; }
    vs=compile(GL_VERTEX_SHADER,vertex);fs=compile(GL_FRAGMENT_SHADER,fragment);
    if (!vs||!fs) goto done;
    program=glCreateProgram();glAttachShader(program,vs);glAttachShader(program,fs);
    glLinkProgram(program);glGetProgramiv(program,GL_LINK_STATUS,&linked);
    if (!linked) goto done;
    glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_2D,texture);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,165,9,0,GL_RGBA,GL_FLOAT,NULL);
    glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) goto done;
    glGenVertexArrays(1,&vao);glBindVertexArray(vao);glUseProgram(program);
    glViewport(0,0,165,9);
    /* Compare a bounded selection of source rooms and all four headings. */
    for (int level=0;level<dungeon.level_count;++level)
    for (int x=0;x<dungeon.level_widths[level];x+=8)
    for (int y=0;y<dungeon.level_heights[level];y+=8)
    for (int dir=0;dir<4;++dir) {
        if (!csb_v22_scene_snapshot_build_with_doors(read_square,
                csb_v22_door_vertical_from_dungeon,&dungeon,level,x,y,dir,&snapshot) ||
            !csb_v22_scene_mesh_build(&snapshot,&mesh) ||
            !csb_v22_draw_packet_build(&mesh,rects,&packet)) continue;
        if (!csb_v22_wall_contact_build(packet.walls,packet.wall_count,words)) goto done;
        memset(empty,0,sizeof(empty));
        if (!csb_v22_wall_contact_build(NULL,0,empty)||memcmp(empty,(uint32_t[24]){0},sizeof(empty)))
            goto done;
        glUniform4uiv(glGetUniformLocation(program,"contact_tiles"),6,words);
        glDrawArrays(GL_TRIANGLES,0,3);
        glReadPixels(0,0,165,9,GL_RGBA,GL_FLOAT,pixels);
        if (glGetError()!=GL_NO_ERROR) goto done;
        for (int j=0;j<9;++j) for (int i=0;i<165;++i) {
            float px=(float)(i%33-16)+(float)(j%3-1)*0.45f;
            float pz=(float)(-(i/33))+(float)(j/3-1)*0.45f;
            /* The grid deliberately ignores walls outside the view. Compare
             * inner cells where every adjacent source cell is representable. */
            if (i%33==0||i%33==32||i/33==0||i/33==4) continue;
            float single, want=expected(&packet,px,pz,&single),got=pixels[(j*165+i)*4];
            /* The wall face meets both horizontal planes symmetrically.
             * Check its production GLSL independently of the grid contacts. */
            float height=(float)i/164.0f;
            float t=fminf(1.0f,fminf(height,1.0f-height)/0.16f);
            float vertical=0.80f+0.20f*t*t*(3.0f-2.0f*t);
            if (fabsf(pixels[(j*165+i)*4+1]-vertical)>0.001f) {
                fprintf(stderr,"vertical contact %.3f: %.4f != %.4f\n",
                        height,pixels[(j*165+i)*4+1],vertical);
                goto done;
            }
            corners+=want<single-0.001f;
            if (fabsf(want-got)>0.001f) {
                fprintf(stderr,"contact level %d at %.2f %.2f: %.4f != %.4f\n",
                        level,px,pz,got,want);goto done;
            }
            ++samples;
        }
        ++scenes;
    }
    if (!scenes||!samples||!corners) goto done;
    printf("F31 wall contacts: %d source views, %d GPU distance samples, %d corner samples passed\n",
           scenes,samples,corners);
    result=0;
done:
    if (context) {
        glDeleteVertexArrays(1,&vao);glDeleteFramebuffers(1,&fbo);
        glDeleteTextures(1,&texture);glDeleteProgram(program);
        glDeleteShader(vs);glDeleteShader(fs);SDL_GL_DestroyContext(context);
    }
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();free(graphics);return result;
}
