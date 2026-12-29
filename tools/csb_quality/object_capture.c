/* Private offscreen previews of the measured object packets. Uses the
 * Modern GL renderer, original F31 palette and the viewport texture builders.
 * This is a controlled product view, not an in-game placement or a reference. */
#include "object_packets.h"
#include "object_materials.h"
#include "object_references.h"
#include "csb_v22_fmtowns_mummy_material.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v22_gl_renderer.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_source_projection.h"
#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

enum { W=320, H=240 };
static CSB_V22_ActorPacket actor;
static CSB_V22_DrawPacket scene;
static float local[CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES*8];
static float world[CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES*8];
static uint8_t atlas[CSB_V22_F31_ATLAS_RGBA_BYTES], detail[sizeof(atlas)];
static uint8_t color[CSB_V22_CHEST_TEXTURE_BYTES], surface[sizeof(color)];
static uint8_t pixels[W*H*4];
static float environment[CSB_V22_ENV_FLOATS];

static uint8_t *read_file(const char *path, size_t *size)
{
    FILE *f=fopen(path,"rb");
    long n;
    uint8_t *p=NULL;
    if (!f) return NULL;
    if (!fseek(f,0,SEEK_END) && (n=ftell(f))>0 && n<=32*1024*1024 &&
        !fseek(f,0,SEEK_SET) && (p=malloc((size_t)n))) {
        if (fread(p,1,(size_t)n,f)!=(size_t)n) { free(p); p=NULL; }
        else *size=(size_t)n;
    }
    fclose(f);
    return p;
}

static void floor_vertex(float *v, float x, float z, float u, float t)
{
    v[0]=x; v[1]=0.0f; v[2]=z; v[3]=u; v[4]=t;
    v[5]=0; v[6]=1; v[7]=0;
}

static void make_floor(const CSB_V22_AtlasRect *rect)
{
    float corners[4][8];
    const int order[]={0,1,2,0,2,3};
    floor_vertex(corners[0],-4,-0.5f,rect->u0,rect->v0);
    floor_vertex(corners[1], 4,-0.5f,rect->u1,rect->v0);
    floor_vertex(corners[2], 4,-8,rect->u1,rect->v1);
    floor_vertex(corners[3],-4,-8,rect->u0,rect->v1);
    for (int i=0;i<6;++i) memcpy(scene.vertices+i*8,corners[order[i]],8*sizeof(float));
    scene.vertex_count=6;
}

/* Recenter and uniformly scale the preview, preserving source proportions.
 * Two fixed views expose the opposite sides without changing the UVs. */
static void place(int n, int view)
{
    float low[3]={0}, high[3]={0};

    for (int i=0;i<n;++i) {
        const float *p=local+8*i;
        for (int j=0;j<3;++j) {
            if (!i || p[j]<low[j]) low[j]=p[j];
            if (!i || p[j]>high[j]) high[j]=p[j];
        }
    }
    float span=fmaxf(high[0]-low[0],fmaxf(high[1]-low[1],high[2]-low[2]));
    /* Present the source-facing plane first. Ground-flat packets need a
     * steeper tilt to expose their decorated upper surface. */
    int upright=(high[1]-low[1]) > 0.35f*span &&
                (high[1]-low[1]) > 0.8f*(high[2]-low[2]);
    float yaw=view ? 0.61f : 0.0f;
    float pitch=upright ? (view ? 0.30f : 0.0f) : (view ? 0.75f : 0.95f);
    float cy=cosf(yaw), sy=sinf(yaw), cp=cosf(pitch), sp=sinf(pitch);
    float scale=0.58f/fmaxf(span,0.00001f), bottom=1e30f;
    for (int i=0;i<n;++i) {
        const float *p=local+8*i;
        float *q=world+8*i;
        float x=(p[0]-(low[0]+high[0])*0.5f)*scale;
        float y=(p[1]-low[1])*scale;
        float z=(p[2]-(low[2]+high[2])*0.5f)*scale;
        q[0]=cy*x+sy*z;
        q[1]=cp*y-sp*(-sy*x+cy*z);
        q[2]=sp*y+cp*(-sy*x+cy*z);
        if (q[1]<bottom) bottom=q[1];
        q[3]=p[3]; q[4]=p[4];
        float nx=cy*p[5]+sy*p[7], nz=-sy*p[5]+cy*p[7];
        q[5]=nx; q[6]=cp*p[6]-sp*nz; q[7]=sp*p[6]+cp*nz;
    }
    for (int i=0;i<n;++i) {
        world[8*i+1]+=0.005f-bottom;
        world[8*i+2]-=1.65f;
    }
    actor.vertex_count=n;
    if (n<=CSB_V22_ACTOR_PACKET_MAX_VERTICES) {
        memcpy(actor.vertices,world,(size_t)n*8*sizeof(float));
        actor.extended_vertices=NULL;
    } else actor.extended_vertices=world;
}

/* Fit the same perspective to the packet in clip space. The eye and
 * lighting remain fixed. This is a catalog view, not the game camera. */
static void frame(int n, const float original[16], float p[16])
{
    float lo[2]={0}, hi[2]={0};
    for (int i=0;i<n;++i) {
        const float *v=world+8*i;
        float w=original[3]*v[0]+original[7]*v[1]+original[11]*v[2]+original[15];
        for (int k=0;k<2;++k) {
            float x=(original[k]*v[0]+original[4+k]*v[1]+
                     original[8+k]*v[2]+original[12+k])/w;
            if (!i || x<lo[k]) lo[k]=x;
            if (!i || x>hi[k]) hi[k]=x;
        }
    }
    float scale=fminf(1.5f/fmaxf(hi[0]-lo[0],0.001f),
                      1.5f/fmaxf(hi[1]-lo[1],0.001f));
    memcpy(p,original,16*sizeof(float));
    for (int k=0;k<2;++k) {
        float center=(hi[k]+lo[k])*0.5f;
        for (int col=0;col<4;++col)
            p[4*col+k]=scale*(original[4*col+k]-center*original[4*col+3]);
    }
}

static int save(const char *dir, const char *name, int variant, int view)
{
    char path[4096];
    int len=snprintf(path,sizeof(path),"%s/%s%s%d-v%d.ppm",dir,name,
                     variant<0 ? "-" : ".",variant<0 ? 0 : variant,view);
    if (len<0 || (size_t)len>=sizeof(path)) return 0;
    FILE *f=fopen(path,"wb");
    if (!f) return 0;
    fprintf(f,"P6\n%d %d\n255\n",W,H);
    for (int i=0;i<W*H;++i)
        if (fwrite(pixels+4*i,1,3,f)!=3) { fclose(f); return 0; }
    return fclose(f)==0;
}

/* Original source aspect. Chest mirror poses share the floor bitmap.
 * Transparent pixels are shown on a neutral gray background. */
static int reference(const char *dir, const Object *o, int variant,
    const uint8_t *graphics, size_t gs, const uint8_t palette[256][3], FILE *manifest)
{
    static uint8_t rgba[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    int type, subtype, graphic, width=0, height=0;
    char path[4096];
    if (!object_reference(o->name,variant,&type,&subtype,&graphic)) return 0;
    if (type==9) {
        uint8_t indexed[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES/4];
        CSB_V1_FmtownsItemDecodeReceipt receipt;
        if (!csb_v1_fmtowns_graphics_decode_item(graphics,gs,498,indexed,sizeof(indexed),&receipt))
            return 0;
        width=receipt.width; height=receipt.height;
        if (width<=0 || height<=0 || (size_t)width*height>sizeof(indexed)) return 0;
        for (int i=0;i<width*height;++i) {
            unsigned c=indexed[i];
            for (int k=0;k<3;++k) rgba[4*i+k]=(uint8_t)((palette[c][k]*255u+31u)/63u);
            rgba[4*i+3]=c==10 ? 0 : 255;
        }
    } else {
        if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(type,subtype)!=graphic ||
            !csb_v22_fmtowns_floor_object_build(graphics,gs,palette,type,subtype,
                rgba,sizeof(rgba),&width,&height)) return 0;
    }
    int len=snprintf(path,sizeof(path),"%s/%s%s%d-original.ppm",dir,o->name,
                     o->variant ? "." : "-",o->variant ? variant : 0);
    if (len<0 || (size_t)len>=sizeof(path)) return 0;
    FILE *f=fopen(path,"wb");
    if (!f) return 0;
    fprintf(f,"P6\n%d %d\n255\n",width,height);
    for (int i=0;i<width*height;++i) {
        const uint8_t gray[3]={96,96,96};
        if (fwrite(rgba[4*i+3] ? rgba+4*i : gray,1,3,f)!=3) { fclose(f); return 0; }
    }
    if (fclose(f)) return 0;
    fprintf(manifest,"%s\t%d\t%d\t%d\t%d\t%d\t%d\n",
            o->name,o->variant ? variant : -1,type,subtype,graphic,width,height);
    return 1;
}

int main(int argc, char **argv)
{
    size_t gs=0, es=0;
    uint8_t palette[256][3], *graphics=NULL, *exe=NULL;
    CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT];
    CSB_V22_GLRenderer renderer={0};
    SDL_Window *window=NULL;
    SDL_GLContext context=NULL;
    float projection[16];
    int result=1;
    FILE *manifest=NULL;
    if (argc!=4) {
        fprintf(stderr,"usage: %s GRAPHICS.DAT CHTW.EXP OUTPUT_DIRECTORY\n",argv[0]);
        return 2;
    }
    graphics=read_file(argv[1],&gs); exe=read_file(argv[2],&es);
    if (!graphics || !exe ||
        !csb_v22_fmtowns_base_palette_rgb6(exe,es,0,palette) ||
        !csb_v22_fmtowns_build_albedo_atlas(graphics,gs,palette,atlas,sizeof(atlas),rects) ||
        !csb_v22_fmtowns_estimate_detail_atlas(atlas,sizeof(atlas),rects,detail,sizeof(detail)) ||
        !csb_v22_source_environment_build(atlas,sizeof(atlas),rects,environment,CSB_V22_ENV_FLOATS))
        goto done;
    if (!SDL_Init(SDL_INIT_VIDEO)) goto done;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
    window=SDL_CreateWindow("CSB private object review",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    if (!window || !(context=SDL_GL_CreateContext(window)) ||
        !csb_v22_gl_renderer_create(&renderer,W,H,atlas,sizeof(atlas),detail,sizeof(detail),
                                    environment,CSB_V22_ENV_FLOATS) ||
        !csb_v22_source_projection(W,H,projection)) goto done;
    char manifest_path[4096];
    int path_len=snprintf(manifest_path,sizeof(manifest_path),"%s/references.tsv",argv[3]);
    if (path_len<0 || (size_t)path_len>=sizeof(manifest_path) ||
        !(manifest=fopen(manifest_path,"w"))) goto done;
    fputs("builder\tvariant\ttype\tsubtype\tgraphic\twidth\theight\n",manifest);
    /* The preview floor is a source atlas patch, not a game square. */
    make_floor(&rects[0]);
    for (size_t i=0;i<sizeof(objects)/sizeof(objects[0]);++i) {
        const Object *o=objects+i;
        for (int v=o->first;v<=o->last;++v) {
            int n=0, variant=o->variant ? v : -1;
            size_t cap=sizeof(local)/sizeof(local[0]);
            if (!(o->build ? o->build(local,cap,&n) : o->variant(v,local,cap,&n)) ||
                n<=0 || n>CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES) {
                fprintf(stderr,"Unsupported packet %s %d (%d vertices)\n",o->name,v,n);
                goto done;
            }
            if (!reference(argv[3],o,v,graphics,gs,palette,manifest)) {
                fprintf(stderr,"Missing original reference %s %d\n",o->name,v); goto done;
            }
            if (!object_material(o->name,v,(const uint8_t (*)[3])palette,color,surface,sizeof(color))) {
                fprintf(stderr,"Missing material %s\n",o->name); goto done;
            }
            for (int view=0;view<2;++view) {
                CSB_V22_GLActorDraw draw={0};
                float framed[16];
                place(n,view);
                frame(n,projection,framed);
                draw.packet=&actor; draw.rgba=color; draw.rgba_size=sizeof(color);
                draw.detail_rgba=surface; draw.detail_size=sizeof(surface);
                draw.width=CSB_V22_CHEST_TEXTURE_WIDTH; draw.height=CSB_V22_CHEST_TEXTURE_HEIGHT;
                object_metal(o->name,&draw.metallic,&draw.metallic_bands);
                draw.chest_wood=!strcmp(o->name,"shared_chest") ||
                                !strcmp(o->name,"distant_chest");
                /* Fixed emission approximates the viewport's firestaff and
                 * lit torch. The catalog does not add their local lights. */
                if (!strcmp(o->name,"firestaff") || !strcmp(o->name,"torch_lit")) {
                    draw.emissive_bands=4u;
                    draw.emissive_strength=2.5f;
                }
                if (!csb_v22_gl_renderer_draw_with_actors(&renderer,&scene,&draw,1,framed,
                        pixels,sizeof(pixels),W*4) || !save(argv[3],o->name,variant,view)) {
                    fprintf(stderr,"Capture failed %s %d view %d\n",o->name,v,view);
                    goto done;
                }
            }
        }
    }
    result=0;
done:
    if (manifest && fclose(manifest)) result=1;
    csb_v22_gl_renderer_destroy(&renderer);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    free(graphics); free(exe);
    return result;
}
