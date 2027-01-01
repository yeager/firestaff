/* Exercise the standalone production scene pass. Original media is optional
 * and remains outside the repository. This is not a full viewport comparison. */
#include "csb_v22_gl_renderer.h"
#include "csb_v22_source_projection.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include <SDL3/SDL.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define W 224
#define H 136
static uint8_t albedo[CSB_V22_F31_ATLAS_RGBA_BYTES];
static uint8_t detail[CSB_V22_F31_ATLAS_RGBA_BYTES];
static float environment[CSB_V22_ENV_FLOATS];
static uint8_t before[W*H*4], after[W*H*4], blocked[W*H*4];
static uint8_t image[512*512*4];
static CSB_V22_WideDrawPacket packet;

static void quad(float x0,float x1,float y0,float y1,float z)
{
    const float p[4][3]={{x0,y1,z},{x1,y1,z},{x1,y0,z},{x0,y0,z}};
    const int order[6]={0,3,2,0,2,1};
    for (int i=0;i<6;++i) {
        float *v=packet.vertices+packet.vertex_count++*CSB_V22_DRAW_VERTEX_FLOATS;
        memcpy(v,p[order[i]],3*sizeof(float));
        v[3]=v[4]=0.01f; v[5]=v[6]=0; v[7]=1;
    }
}

static size_t difference(const uint8_t *a,const uint8_t *b,int x0,int x1)
{
    size_t n=0;
    for (int y=0;y<H;++y) for (int x=x0;x<x1;++x)
        n+=memcmp(a+4*(y*W+x),b+4*(y*W+x),3)!=0;
    return n;
}

static int draw(CSB_V22_GLRenderer *r,const float p[16],
                const CSB_V22_GLWallDecal *d,int n,uint8_t *out)
{
    return csb_v22_gl_renderer_draw_wide_with_decals(
        r,&packet,NULL,0,NULL,0,d,n,p,out,sizeof(before),W*4);
}

/* Read the borrowed texture only in this test. Production consumers share
 * the texture and synchronize the context without CPU readback. */
static int shared_matches(CSB_V22_GLRenderer *r,const float p[16],
                          const CSB_V22_GLWallDecal *d,int n)
{
    GLint previous;
    unsigned texture;
    if (!draw(r,p,d,n,before)) return 0;
    texture=csb_v22_gl_renderer_draw_wide_shared_with_decals(
        r,&packet,NULL,0,NULL,0,d,n,p);
    if (!texture) return 0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&previous);
    glBindTexture(GL_TEXTURE_2D,texture);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,after);
    glBindTexture(GL_TEXTURE_2D,(GLuint)previous);
    return glGetError()==GL_NO_ERROR && !memcmp(before,after,sizeof(before));
}

static int clipped_synthetic(CSB_V22_GLRenderer *r)
{
    float p[16]={0}; p[0]=p[5]=p[10]=p[15]=1;
    CSB_V22_WideCell cell={1,0,0,0,0};
    CSB_V22_WallOrnamentWorld world={0};
    CSB_V22_WallClippedOrnament clip,invalid;
    const float xy[4][2]={{0,1.25f},{.75f,.5f},{0,-.25f},{-.75f,.5f}};
    world.normal[2]=1;
    for (int i=0;i<4;++i) {
        world.position[i][0]=xy[i][0]; world.position[i][1]=xy[i][1];
        world.position[i][2]=-.5f; world.q[i]=1;
        world.uv[i][0]=(xy[i][0]+.75f)/1.5f;
        world.uv[i][1]=(1.25f-xy[i][1])/1.5f;
    }
    for (int i=0;i<8*8;++i) {
        image[4*i]=220; image[4*i+1]=60; image[4*i+2]=20; image[4*i+3]=255;
    }
    CSB_V22_GLWallDecal d={&world,image,8*8*4,8,8};
    if (!csb_v22_wall_ornament_clip(&world,&cell,CSB_V22_WALL_ORNAMENT_FRONT,&clip) ||
        clip.count!=8) return 0;
    memset(&packet,0,sizeof(packet)); quad(-1,1,-1,1,.5f);
    if (!draw(r,p,NULL,0,before) ||
        !csb_v22_gl_renderer_draw_wide_with_clipped_decals(r,&packet,NULL,0,
            NULL,0,&d,&clip,1,p,after,sizeof(after),W*4)) return 0;
    unsigned texture=csb_v22_gl_renderer_draw_wide_shared_with_clipped_decals(
        r,&packet,NULL,0,NULL,0,&d,&clip,1,p);
    if (!texture) return 0;
    GLint previous;
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&previous);
    glBindTexture(GL_TEXTURE_2D,texture);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,blocked);
    glBindTexture(GL_TEXTURE_2D,(GLuint)previous);
    if (glGetError()!=GL_NO_ERROR || memcmp(after,blocked,sizeof(after))) return 0;
    int interior=0, exterior=0;
    for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
        float wx=2*(x+.5f)/W-1, wy=1-2*(y+.5f)/H;
        int changed=memcmp(before+4*(y*W+x),after+4*(y*W+x),3)!=0;
        if (fabsf(wx)>.55f || wy<-.05f || wy>1.05f) exterior+=changed;
        if (fabsf(wx)<.45f && wy>.05f && wy<.95f) interior+=changed;
    }
    invalid=clip; invalid.count=9;
    if (csb_v22_gl_renderer_draw_wide_with_clipped_decals(r,&packet,NULL,0,
            NULL,0,&d,&invalid,1,p,blocked,sizeof(blocked),W*4) ||
        csb_v22_gl_renderer_draw_wide_shared_with_clipped_decals(
            r,&packet,NULL,0,NULL,0,&d,&invalid,1,p)) return 0;
    printf("Clipped wall fan interior=%d exterior=%d CPU/shared=exact\n",interior,exterior);
    return interior>1000 && exterior==0;
}

static int synthetic(CSB_V22_GLRenderer *r)
{
    float p[16]={0}; p[0]=p[5]=p[10]=p[15]=1;
    CSB_V22_WallOrnamentWorld world={0};
    const float xy[4][2]={{-.7f,.7f},{.7f,.7f},{.7f,-.7f},{-.7f,-.7f}};
    world.normal[2]=1;
    for (int i=0;i<4;++i) {
        world.position[i][0]=xy[i][0]; world.position[i][1]=xy[i][1];
        world.uv[i][0]=(i==1 || i==2); world.uv[i][1]=(i>=2);
        world.q[i]=1;
    }
    for (int y=0;y<8;++y) for (int x=0;x<8;++x) {
        uint8_t *v=image+4*(y*8+x);
        v[0]=x<4?220:20; v[1]=x<4?30:220; v[2]=30;
        v[3]=y<2?0:255;
    }
    CSB_V22_GLWallDecal d={&world,image,8*8*4,8,8};
    memset(&packet,0,sizeof(packet)); quad(-1,1,-1,1,.5f);
    if (!draw(r,p,NULL,0,before) || !draw(r,p,&d,1,after) ||
        difference(before,after,0,W)<1000 ||
        difference(before,after,0,W)>(size_t)W*H*3/4 ||
        !shared_matches(r,p,&d,1) || !shared_matches(r,p,NULL,0)) return 0;
    world.q[0]=0;
    if (draw(r,p,&d,1,blocked) ||
        csb_v22_gl_renderer_draw_wide_shared_with_decals(
            r,&packet,NULL,0,NULL,0,&d,1,p)) return 0;
    world.q[0]=1; world.normal[2]=0;
    if (draw(r,p,&d,1,blocked)) return 0;
    world.normal[2]=1;
    /* Perspective W differs across the quad. */
    p[3]=.4f;
    for (int i=0;i<4;++i) world.q[i]=1+.4f*world.position[i][0];
    if (!draw(r,p,&d,1,after)) return 0;
    for (int i=0;i<4;++i) world.q[i]=1;
    if (!draw(r,p,&d,1,blocked) || difference(after,blocked,0,W)<100) return 0;
    size_t sample=4u*(H/2*W+100);
    if (after[sample+1]<=after[sample] || blocked[sample]<=blocked[sample+1]) return 0;
    p[3]=0; quad(-1,0,-1,1,-.5f);
    if (!draw(r,p,NULL,0,before) || !draw(r,p,&d,1,blocked)) return 0;
    size_t left=difference(before,blocked,0,W/2);
    size_t right=difference(before,blocked,W/2,W);
    printf("Wall decal occluded=%zu visible=%zu CPU/shared=exact\n",left,right);
    return left==0 && right>500;
}

static int original(CSB_V22_GLRenderer *r,const char *path,const char *executable_path)
{
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    uint8_t layout[65536],indices[512*512],*graphics=NULL;
    FILE *f=fopen(path,"rb"); long size, graphics_size;
    if (!f) return 77;
    if (fseek(f,0,SEEK_END) || (size=ftell(f))<=0 || size>32*1024*1024 ||
        fseek(f,0,SEEK_SET) || !(graphics=malloc((size_t)size))) {
        fclose(f); return 1;
    }
    if (fread(graphics,1,(size_t)size,f)!=(size_t)size) {
        fclose(f); free(graphics); return 1;
    }
    fclose(f);
    graphics_size=size;
    int result=1;
    uint8_t palette[256][3], *executable=NULL;
    f=fopen(executable_path,"rb");
    if (!f) { result=77; goto done; }
    if (fseek(f,0,SEEK_END) || (size=ftell(f))<=0 || size>16*1024*1024 ||
        fseek(f,0,SEEK_SET) || !(executable=malloc((size_t)size))) {
        fclose(f); goto done;
    }
    if (fread(executable,1,(size_t)size,f)!=(size_t)size ||
        !csb_v22_fmtowns_base_palette_rgb6(executable,(size_t)size,0,palette)) {
        fclose(f); goto done;
    }
    fclose(f);
    if (!csb_v1_fmtowns_graphics_copy_raw_item(graphics,(size_t)graphics_size,696,
            layout,sizeof(layout),&receipt)) goto done;
    size_t layout_size=receipt.stream_byte_count;
    if (!csb_v1_fmtowns_graphics_decode_item(graphics,(size_t)graphics_size,260,
            indices,sizeof(indices),&receipt)) goto done;
    int width=receipt.width,height=receipt.height;
    if (width<1 || height<1 || width>512 || height>512) goto done;
    for (int i=0;i<width*height;++i) {
        /* Original F31 palette and the source transparency register. */
        uint8_t *v=image+4*i;
        for (int c=0;c<3;++c) v[c]=(uint8_t)((palette[indices[i]][c]*255+31)/63);
        v[3]=indices[i]==10?0:255;
    }
    CSB_V22_WideCell cell={1,0,0,0,0};
    CSB_V22_WallOrnamentWorld world;
    float p[16];
    if (!csb_v22_wall_ornament_world_build(layout,layout_size,0,&cell,
            CSB_V22_WALL_ORNAMENT_FRONT,width,height,0,&world) ||
        !csb_v22_source_projection(W,H,p)) goto done;
    CSB_V22_GLWallDecal d={&world,image,(size_t)width*height*4,width,height};
    memset(&packet,0,sizeof(packet)); quad(-20,20,0,1,-4);
    if (!draw(r,p,NULL,0,before) || !draw(r,p,&d,1,after)) goto done;
    size_t changed=difference(before,after,0,W);
    /* Compare the visible source-key coverage in the projected rectangle.
     * Ignore exact texel boundaries where floating point ties may differ. */
    float w=p[11]*world.position[0][2]+p[15];
    float left=((p[0]*world.position[0][0]+p[12])/w+1)*W*.5f;
    float right=((p[0]*world.position[1][0]+p[12])/w+1)*W*.5f;
    float top=(1-(p[5]*world.position[0][1]+p[9]*world.position[0][2]+p[13])/w)*H*.5f;
    float bottom=(1-(p[5]*world.position[3][1]+p[9]*world.position[3][2]+p[13])/w)*H*.5f;
    int transparent=0, opaque=0, opaque_changed=0;
    for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
        float u=((float)x+.5f-left)/(right-left)*width;
        float v=((float)y+.5f-top)/(bottom-top)*height;
        if (u<=0 || v<=0 || u>=width || v>=height ||
            fabsf(u-roundf(u))<.0002f || fabsf(v-roundf(v))<.0002f) continue;
        int different=memcmp(before+4*(y*W+x),after+4*(y*W+x),3)!=0;
        if (image[4*((int)v*width+(int)u)+3]) {
            ++opaque; opaque_changed+=different;
        } else {
            /* Rounding may move a shaded pixel by one step beside the decal. */
            int shown=0;
            for (int c=0;c<3;++c)
                shown|=abs(before[4*(y*W+x)+c]-after[4*(y*W+x)+c])>1;
            ++transparent;
            if (shown) {
                fprintf(stderr,"Unexpected source transparency at %d,%d u=%f v=%f\n",x,y,u,v);
                goto done;
            }
        }
    }
    fprintf(stderr,"Source coverage transparent=%d opaque=%d changed=%d\n",
            transparent,opaque,opaque_changed);
    if (opaque<100 || opaque_changed<opaque*9/10 ||
        !shared_matches(r,p,&d,1)) goto done;
    printf("F31 source wall ornament %dx%d changed=%zu\n",width,height,changed);
    if (changed>20) result=0;
done:
    free(executable); free(graphics); return result;
}

int main(int argc,char **argv)
{
    SDL_Window *window=NULL; SDL_GLContext context=NULL;
    CSB_V22_GLRenderer renderer={0}; int result=1;
    for (size_t i=0;i<sizeof(albedo);i+=4) {
        albedo[i]=albedo[i+1]=albedo[i+2]=85; albedo[i+3]=255;
        detail[i]=detail[i+1]=128; detail[i+2]=255; detail[i+3]=210;
    }
    for (size_t i=0;i<CSB_V22_ENV_FLOATS;++i) environment[i]=.3f;
    if (!SDL_Init(SDL_INIT_VIDEO)) return 77;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
    window=SDL_CreateWindow("Floor decal test",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    if (!window || !(context=SDL_GL_CreateContext(window))) { result=77; goto done; }
    if (!csb_v22_gl_renderer_create(&renderer,W,H,albedo,sizeof(albedo),
            detail,sizeof(detail),environment,CSB_V22_ENV_FLOATS) ||
        !csb_v22_gl_renderer_set_bloom(&renderer,0) || !synthetic(&renderer) ||
        !clipped_synthetic(&renderer)) goto done;
    result=argc==2 && !strcmp(argv[1],"--local")?0:
           argc==3?original(&renderer,argv[1],argv[2]):1;
done:
    csb_v22_gl_renderer_destroy(&renderer);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit(); return result;
}
