/* PC34 source-owned partial presentation. This checks source pixels and
 * frame binding, including poses rejected by the full Modern presenter. */
#include "m11_dm1_modern_progressive.h"
#include "main_loop_m11.h"
#include "dm1_v1_collision_door_pc34_compat.h"
#include "dm1_v1_viewport_floor_ceiling_items_pc34_compat.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"
#include "dm1_v1_field_teleporter_effect_pc34_compat.h"
#include "dm1_modern_creature_mesh.h"
#include "dm1_modern_item_mesh.h"
#include "dm1_v1_creature_render_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include "dm1_modern_creature_transform.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "menu_startup_m12.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "render_sdl_m11.h"
static int modern_test_setting(const char *name,const char *value);

#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
#include <SDL3/SDL.h>
#endif

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

typedef struct LateralFloorPose {
    int map,x,z,dir,tx,tz,thing,subtype,graphic,w,h;
    float bodyW,bodyH;
    int left,centralDraws;
} LateralFloorPose;

#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
static const LateralFloorPose *sideFloor;
static const Dm1ModernPrimitive *outsideItem;
#include "dm1_modern_backend_registry.h"
#include "dm1_modern_gl_adapter.h"

static Dm1ModernGlAdapter adapter,lateralAdapter;
static int lateralCalls,lateralSuccess,lateralFail;
static unsigned lateralAttempts;
static int lateralExpected,lateralVerified;
static int sideX,sideZ,sideFacing,sideVisible,sideLeft;
typedef struct LateralTerrain { int kind,x,z,left; } LateralTerrain;
enum { LATERAL_HALL_RECORD = -2, LATERAL_WALL_FITTING = -1 };
static LateralTerrain sideTerrain[2];
static int sideCropWidth;
static int coinSubtype,coinCell;
static int sidePair,sideHidden,sideClipped,sideReflected;

/* On the reviewed disjoint poses, render
 * each alone to prove that a wall can hide all of one and only a strip
 * of the other. The counterfactual open grid is a CPU control only. */
static void lateral_pair_layers(void *user,const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,uint64_t revision,int width,int height,
    float exposure,const Dm1ModernCamera *reference,Dm1ModernFrame *frame,
    const uint8_t *base,const uint8_t *pair,unsigned differences,unsigned object)
{
    static Dm1ModernScene solo;
    uint8_t *one=malloc((size_t)width*height*4);
    unsigned total=0,samples=0;
    if(!one)exit(1);
    solo=*scene;
    solo.primitives[1].sourceCreatureType=10;
    if(dm1_modern_lateral_mesh(&solo,&solo.primitives[0],width,height))exit(1);
    solo.primitives[1]=solo.primitives[0];
    if(dm1_modern_lateral_mesh(&solo,&solo.primitives[0],width,height))exit(1);
    for(int i=0;i<2;i++){
        unsigned hit=0,unblocked=0,delta=0;
        solo=*scene;
        solo.primitiveCount=1;
        solo.primitives[0]=scene->primitives[i];
        if(!dm1_modern_gl_adapter_lateral(user,&solo,camera,revision,width,height,one,exposure) ||
           !dm1_modern_scene_render(&solo,reference,frame))exit(1);
        for(int p=0;p<width*height;p++){
            if(!memcmp(one+4*p,base+4*p,3))continue;
            if(memcmp(one+4*p,pair+4*p,3))exit(1);
            delta++;
        }
        for(int p=0;p<frame->width*frame->height;p++)hit+=frame->materialId[p]==6;
        memset(solo.solid,0,sizeof(solo.solid));
        if(!dm1_modern_scene_render(&solo,reference,frame))exit(1);
        for(int p=0;p<frame->width*frame->height;p++)unblocked+=frame->materialId[p]==6;
        fprintf(stderr,"G%d member %d CPU %u/%u GPU %u\n",lateralExpected,i,hit,unblocked,delta);
        int hidden=(sideHidden>>i)&1,clipped=(sideClipped>>i)&1;
        if(!unblocked || hit>unblocked || (hit<unblocked)!=clipped ||
           (!hit)!=hidden || (!delta)!=hidden)exit(1);
        total+=delta;
        samples+=hit;
    }
    free(one);
    if(total!=differences || samples*(width/frame->width)*(width/frame->width)!=object)exit(1);
}

static int lateral_gpu(void *user,const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,uint64_t revision,int width,int height,
    uint8_t *rgba,float exposure,Dm1ModernHdrPlane *hdrOutput)
{
    ++lateralCalls;
    lateralAttempts=(lateralAttempts<<4)|(unsigned)(width/712);
    if(scene->sourceSurfaceOwner || scene->primitiveCount!=(sidePair?2:lateralExpected!=0) ||
       !scene->worldBoundaryWalls)
        return 0;
    if(lateralExpected==525){
        const Dm1ModernPrimitive *p=&scene->primitives[0];
        float ratio=p->width/p->height;
        if(ratio<1.666f || ratio>1.667f)return 0;
    }
    if(lateralFail==1 || (lateralFail>1 && height>200*lateralFail))return 0;
    int ok=dm1_modern_gl_adapter_lateral_hdr(user,scene,camera,revision,width,height,
                                             rgba,exposure,hdrOutput);
    lateralSuccess+=ok!=0;
    if(ok){
        /* Use equal resolution at 3x for small floor meshes and the
         * helmet silhouette near the edge of a wall. */
        int exactItem=sideFloor || lateralExpected==503 || lateralExpected==508;
        int creature=lateralExpected==613?10:lateralExpected==627?14:
                     lateralExpected==603?6:lateralExpected==605?7:lateralExpected==607?8:
                     lateralExpected==658?22:(lateralExpected==601 || lateralExpected==602)?5:0;
        int exactCreature=(creature>=5 && creature<=8) || creature==22;
        /* Match individual CPU and GL pixels for the first visible
         * Mummy and the lone Screamer on map 1. */
        int surfaceProbe=(creature==10 && sideX==24 && sideZ==13) ||
                         (creature==6 && !sidePair && sideX==5 && sideZ==23);
        const int unit=width/712;
        const int referenceScale=(exactItem || exactCreature || surfaceProbe) && unit==3 ? 3 : 1;
        const int scale=unit/referenceScale,w=712*referenceScale,h=200*referenceScale;
        size_t n=(size_t)w*h;
        float *buf=calloc(n*9u,sizeof(*buf));
        uint16_t *ids=malloc(n*sizeof(*ids));
        uint8_t *cpu=malloc(n*4u);
        if(scale<1 || height!=h*scale || !buf || !ids || !cpu)exit(1);
        Dm1ModernCamera reference=*camera;
        reference.jitterX/=scale;reference.jitterY/=scale;
        reference.previousJitterX/=scale;reference.previousJitterY/=scale;
        Dm1ModernFrame frame={w,h,buf,buf+n*3,buf+n*4,buf+n*7,ids};
        if(!dm1_modern_scene_render(scene,&reference,&frame) ||
           !dm1_modern_tonemap_rgba8(&frame,cpu,w*4,exposure))exit(1);
        double direct=0,flipped=0;
        size_t count=0;
        for(int y=0;y<h;y++)for(int x=0;x<w;x++){
            if(x>=196*referenceScale && x<516*referenceScale)continue;
            int pos=((y*scale+scale/2)*width+x*scale+scale/2)*4;
            for(int c=0;c<3;c++){
                direct+=abs((int)rgba[pos+c]-(int)cpu[(y*w+x)*4+c]);
                flipped+=abs((int)rgba[pos+c]-(int)cpu[((h-1-y)*w+x)*4+c]);
                count++;
            }
        }
        for(int i=0;i<2 && sideTerrain[i].kind;i++){
            const LateralTerrain *tile=sideTerrain+i;
            /* Remove the fake wall or obstruct the clear floor
             * in a copy of the grid. Compare matching ray centres. */
            static Dm1ModernScene control;
            uint8_t *base=malloc((size_t)width*height*4u),*without=malloc(n*4u);
            control=*scene;
            int wall=tile->kind==DUNGEON_ELEMENT_FAKEWALL || tile->kind==LATERAL_WALL_FITTING;
            if(!base || !without || control.solid[tile->z][tile->x]!=wall ||
               control.sourceClass[tile->z][tile->x]!=(sideCropWidth?tile->kind:!wall))exit(1);
            control.solid[tile->z][tile->x]=!wall;control.sourceClass[tile->z][tile->x]=wall;
            /* Give the distant map 12 blocker a contrasting white material
             * so its silhouette is separable from the dark far wall. */
            int distant=sideCropWidth && !tile->left;
            if(distant)control.materialId[tile->z][tile->x]=6;
            if(!dm1_modern_gl_adapter_lateral(user,&control,camera,revision,width,height,base,exposure) ||
               !dm1_modern_scene_render(&control,&reference,&frame) ||
               !dm1_modern_tonemap_rgba8(&frame,without,w*4,exposure))exit(1);
            if(sideCropWidth){
                int first=(int)floorf(196*scale*(1600-sideCropWidth)/880.0f)-1;
                for(int y=0;y<height;y++)for(int x=first;x<width-first;x++){
                    if(x>=196*scale && x<516*scale)continue;
                    int at=4*(y*width+x);
                    if(memcmp(rgba+at,base+at,3))exit(1);
                }
            }
            unsigned hits=0,changes=0,both=0;
            for(int y=0;y<h;y++)for(int x=0;x<w;x++){
                if(x>=196 && x<516)continue;
                int at=4*((y*scale+scale/2)*width+x*scale+scale/2);
                int pos=4*(y*w+x);
                int delta=memcmp(rgba+at,base+at,3)!=0;
                int hit=memcmp(cpu+pos,without+pos,3)!=0;
                if((hit || delta) && (x<196)!=tile->left)exit(1);
                if(sideCropWidth && hit && (tile->left?x:w-1-x)>=
                   (int)floorf(196*(1600-sideCropWidth)/880.0f)-1)exit(1);
                if(distant){
                    /* The crop and opposite band above require exact RGB.
                     * Outside the crop, separate the white obstruction
                     * from 1–2 code differences in the GL floor. */
                    hit=delta=0;
                    for(int c=0;c<3;c++){
                        delta|=abs((int)rgba[at+c]-base[at+c])>=8;
                        hit|=abs((int)cpu[pos+c]-without[pos+c])>=8;
                    }
                }
                hits+=hit;changes+=delta;both+=hit&&delta;
            }
            free(base);free(without);
            fprintf(stderr,"%s (%d,%d) CPU %u GL %u overlap %u\n",
                    sideCropWidth?"Cropped terrain":
                    tile->kind==LATERAL_HALL_RECORD?"Hall record":
                    tile->kind==LATERAL_WALL_FITTING?"Wall fitting":
                    wall?"Fake wall":tile->kind==DUNGEON_ELEMENT_PIT?"Closed pit":"Teleporter",
                    tile->x,tile->z,hits,changes,both);
            /* The distant map 2 pit occupies a smaller off-screen strip. */
            if(hits<(sideCropWidth?3000u:5000u) || both*10<9*hits || both*10<9*changes)exit(1);
        }
        if(outsideItem){
            /* Draw the omitted model into the same empty bands. No GL
             * colour or CPU material sample may change. */
            static Dm1ModernScene withItem;
            uint8_t *check=malloc((size_t)width*height*4u);
            withItem=*scene;
            if(!check || !dm1_modern_scene_add_primitive(&withItem,outsideItem) ||
               !dm1_modern_gl_adapter_lateral(user,&withItem,camera,revision,width,height,
                                             check,exposure) ||
               memcmp(rgba,check,(size_t)width*height*4u) ||
               !dm1_modern_scene_render(&withItem,&reference,&frame))exit(1);
            free(check);
            for(size_t i=0;i<n;i++)if(ids[i]==13)exit(1);
        }
        if(lateralExpected){
            static Dm1ModernScene empty;
            const Dm1ModernPrimitive *p=scene->primitives;
            uint8_t *base=malloc((size_t)width*height*4u);
            unsigned object=0,changed=0,differences=0,meshError=0,alike=0;
            empty=*scene;empty.primitiveCount=0;
            if(creature){
                for(int i=0;i<scene->primitiveCount;i++,p++){
                    float x=sideX+(sidePair?(i?0.25f:0.75f):0.5f);
                    float z=sideZ+(sidePair?0.25f:0.5f);
                    if(creature==5){
                        float focal=112.0f/tanf(0.55f);
                        if(fabsf(p->width*focal-(lateralExpected==601?80:48))>0.001f ||
                           fabsf(p->height*focal-49)>0.001f ||
                           p->sourceOituProfileMirror!=sideReflected)exit(1);
                    }
                    if(creature==7 || creature==8 || creature==22){
                        float focal=112.0f/tanf(0.55f);
                        if(fabsf(p->width*focal-64)>0.001f ||
                           fabsf(p->height*focal-(creature==7?43:creature==8?83:89))>0.001f)exit(1);
                    }
                    if(!dm1_modern_lateral_mesh(scene,p,width,height) || p->sourceCreatureType!=creature ||
                       !p->sourceCreatureMesh || p->x!=x || p->z!=z ||
                       p->sourceCreatureFacing!=((sideFacing>>(2*i))&3) ||
                       p->y!=-0.5f+0.5f*p->height)exit(1);
                }
            }else if(!dm1_modern_lateral_item(scene,p,width,height) ||
                     dm1_item_sprite_index(p->sourceItemType,p->sourceItemSubtype)!=(unsigned)lateralExpected)
                exit(1);
            if(sideFloor){
                unsigned cell=THING_GET_CELL(sideFloor->thing);
                float focal=112.0f/tanf(0.55f);
                if(p->sourceItemType!=THING_GET_TYPE(sideFloor->thing) ||
                   p->sourceItemSubtype!=sideFloor->subtype || p->sourceItemMirror ||
                   p->sourceItemFacing!=((sideFloor->dir+2)&3) ||
                   p->x!=sideFloor->tx+((cell==1||cell==2)?0.75f:0.25f) ||
                   p->z!=sideFloor->tz+(cell<2?0.25f:0.75f) ||
                   p->y!=-0.5f+0.5f*p->height ||
                   fabsf(p->width*focal-sideFloor->bodyW)>0.001f ||
                   fabsf(p->height*focal-sideFloor->bodyH)>0.001f)exit(1);
            }
            if(lateralExpected==503 &&
               (p->sourceItemType!=THING_TYPE_JUNK || p->sourceItemSubtype!=coinSubtype ||
                p->sourceItemMirror || p->sourceItemFacing!=sideFacing ||
                p->x!=sideX+0.25f || p->z!=sideZ+(coinCell==3?0.75f:0.25f) ||
                !(p->width>0.0437f && p->width<0.0439f && p->height==0.5f*p->width) ||
                p->y!=-0.5f+0.5f*p->height))exit(1);
            if(lateralExpected==508 &&
               (p->sourceItemType!=THING_TYPE_ARMOUR || p->sourceItemSubtype!=27 ||
                p->sourceItemMirror || p->sourceItemFacing!=sideFacing ||
                p->x!=18.75f || p->z!=2.25f || p->y!=-0.5f+0.5f*p->height ||
                !(p->width>0.131f && p->width<0.132f && p->height>0.109f && p->height<0.110f)))exit(1);
            if(lateralExpected==553 &&
               (p->sourceItemType!=THING_TYPE_ARMOUR || p->sourceItemSubtype!=28 ||
                p->sourceItemMirror || p->x!=5.25f || p->z!=18.25f ||
                !(p->width>0.348f && p->width<0.349f && p->height>0.032f && p->height<0.033f) ||
                p->y!=-0.5f+0.5f*p->height || p->sourceItemFacing!=(sideLeft?3:1)))exit(1);
            if(!base || !dm1_modern_gl_adapter_lateral(user,&empty,camera,revision,width,height,
                                                base,exposure))exit(1);
            for(int y=0;y<height;y++)for(int x=0;x<width;x++){
                int at=y*width+x;
                int delta=memcmp(rgba+4*at,base+4*at,3)!=0;
                int hit=ids[(y/scale)*w+x/scale]==(creature?6u:13u);
                if((exactItem || surfaceProbe) && scale==1 && hit)
                    for(int c=0;c<3;c++){
                        int off=abs((int)rgba[4*at+c]-cpu[4*at+c]);
                        meshError+=off;
                        alike+=off<=2;
                    }
                if((hit || delta) && (x>=196*unit && x<516*unit))exit(1);
                if((creature || lateralExpected==553 || exactItem) && (hit || delta) &&
                   (x<196*unit)!=sideLeft)exit(1);
                object+=hit;
                changed+=hit&&delta;
                differences+=delta;
            }
            fprintf(stderr,"G%d side mesh CPU samples=%u GPU changes=%u\n",
                    lateralExpected,object,changed);
            if((surfaceProbe || lateralExpected==561) && unit==3){
                /* Unmasked G561 metal, G613 linen and G603 foliage
                 * still use mesh detail. Compare the two creature
                 * surfaces to CPU at the same sample locations. */
                unsigned detailed=0,flatError=0;
                empty=*scene;empty.creatureMeshDetailStrength=0.0f;
                if(!dm1_modern_gl_adapter_lateral(user,&empty,camera,revision,width,height,
                                                   base,exposure))exit(1);
                for(size_t j=0;j<n;j++)if(ids[j]==(creature?6:13)){
                    detailed+=memcmp(rgba+4*j,base+4*j,3)!=0;
                    for(int c=0;c<3;c++)flatError+=abs((int)base[4*j+c]-cpu[4*j+c]);
                }
                fprintf(stderr,"G%d detail changes=%u of %u, RGB error=%u without=%u\n",
                        lateralExpected,detailed,object,meshError,flatError);
                if(!detailed || meshError>=flatError ||
                   (surfaceProbe && meshError>3*2*object))
                    exit(1);
            }
            if(lateralExpected==508){
                /* Remove only (17,2) in the CPU control. In the native
                 * grid it hides the entire Basinet or about half. */
                empty=*scene;
                if(!empty.solid[2][17])exit(1);
                empty.solid[2][17]=0;
                if(!dm1_modern_scene_render(&empty,&reference,&frame))exit(1);
                unsigned open=0;
                for(size_t i=0;i<n;i++)open+=ids[i]==13;
                if(!open || (sideVisible && unit==3 &&
                    (5*object<2*open || 5*object>3*open)))exit(1);
            }
            if(exactItem && unit==3 && (lateralExpected!=508 || sideVisible)){
                /* Bound mean RGB error per channel to one byte for most
                 * objects and two for metal. There a few highlights move by
                 * a fraction of a sample: nine channels in ten must still
                 * agree within two bytes. */
                int metal=lateralExpected==508 || lateralExpected==514 ||
                          lateralExpected==517 || lateralExpected==561;
                unsigned limit=metal?2:1;
                fprintf(stderr,"G%d RGB error=%u limit=%u alike=%u of %u\n",lateralExpected,
                        meshError,3*limit*object,alike,3*object);
                if(object<(lateralExpected==508?250u:40u) || changed*10<9*object ||
                   meshError>3*limit*object || (metal && alike*10<9*3*object))exit(1);
            }
            if(exactCreature && unit==3){
                /* Floor contact shadows also change RGB outside the mesh.
                 * Compare the two material masks before post-processing. */
                Dm1ModernFrame gl={0};
                unsigned mismatch=0;
                gl.width=w;gl.height=h;gl.materialId=malloc(n*sizeof(*ids));
                if(!gl.materialId || !dm1_modern_gl_adapter_render(user,scene,camera,revision,&gl))
                    exit(1);
                /* Both Rusters stand diagonally ahead and left.
                 * Opposite walls meet the same 45-degree sightline. */
                int corner=(int)lroundf((308-112/tanf(0.55f))*unit);
                for(size_t j=0;j<n;j++){
                    mismatch+=(ids[j]==6)!=(gl.materialId[j]==6);
                    if(creature==5 && (ids[j]==6 || gl.materialId[j]==6) &&
                       (((int)j%w<corner)!=(sideX==15)))exit(1);
                }
                free(gl.materialId);
                fprintf(stderr,"G%d CPU/GL coverage mismatch %u of %u\n",lateralExpected,mismatch,object);
                if(1000*mismatch>object || (sideVisible && (object<500 || 10*changed<9*object)))
                    exit(1);
            }
            if(creature==5 && unit==3){
                int x=sideX==15?16:22,z=sideX==15?30:10;
                unsigned open=0;
                empty=*scene;
                if(!empty.solid[z][x])exit(1);
                empty.solid[z][x]=0;
                if(!dm1_modern_scene_render(&empty,&reference,&frame))exit(1);
                for(size_t j=0;j<n;j++)open+=ids[j]==6;
                /* Removing just that wall exposes the other half. */
                if(sideX==15 ? 2*object<=open || 3*object>=2*open :
                               2*object>=open || 3*object<=open)exit(1);
            }
            if((creature==7 || creature==22) && unit==3){
                /* Removing walls exposes the Rockpile and the distant
                 * Demon. The nearer Demon must remain unchanged. */
                unsigned open=0;
                empty=*scene;
                memset(empty.solid,0,sizeof(empty.solid));
                if(!dm1_modern_scene_render(&empty,&reference,&frame))exit(1);
                for(size_t j=0;j<n;j++)open+=ids[j]==6;
                if(!open)exit(1);
                if(creature==22 && !sideClipped){
                    if(object!=open)exit(1);
                }else if(sideVisible && (5*object<2*open || 5*object>3*open))exit(1);
            }
            if(creature==6 && sidePair && !sideLeft){
                /* At (20,14,S), the second crown just enters the outer
                 * edge. Its entire visible tip falls behind the first.
                 * The pair must match member zero alone in both passes. */
                uint8_t *one=malloc((size_t)width*height*4);
                if(!one || scale!=1)exit(1);
                for(int i=0;i<2;i++){
                    unsigned hit=0,delta=0;
                    empty.primitiveCount=1;
                    empty.primitives[0]=scene->primitives[i];
                    if(!dm1_modern_gl_adapter_lateral(user,&empty,camera,revision,width,height,
                                                      one,exposure) ||
                       !dm1_modern_scene_render(&empty,&reference,&frame))exit(1);
                    for(size_t j=0;j<n;j++){
                        hit+=ids[j]==6;
                        delta+=memcmp(one+4*j,base+4*j,3)!=0;
                        if(!i && memcmp(one+4*j,rgba+4*j,3))exit(1);
                    }
                    fprintf(stderr,"G603 overlap member %d CPU %u GPU %u\n",i,hit,delta);
                    if(!i && (hit!=object || delta!=differences))exit(1);
                    if(i && (!hit || !delta || hit>=object || delta>=differences))exit(1);
                }
                free(one);
            }else if(sidePair)lateral_pair_layers(user,scene,camera,revision,width,height,
                exposure,&reference,&frame,base,rgba,differences,object);
            free(base);
            if((creature || lateralExpected==508) && !sideVisible){
                if(object || differences)exit(1);
            }else if(!object || changed<object/2u)exit(1);
            ++lateralVerified;
        }
        free(buf);free(ids);free(cpu);
        if(direct/count>15.0 || direct>=flipped)return 0;
    }
    return ok;
}
/* The side texture must not change the active 320:200 rectangle or
 * accept input outside it. Run the large allocations only on request. */
static int lateral_display_check(M11_GameViewState *view,const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,uint8_t *rgba,unsigned char *tile)
{
    static const int sizes[][3]={
        {3840,2160,11},{3840,1080,6},{5120,1440,8},
        {2560,1080,6},{7680,2160,11}
    };
    for(unsigned n=0;n<sizeof(sizes)/sizeof(sizes[0]);n++){
        int w=sizes[n][0],h=sizes[n][1],scale=sizes[n][2];
        int x,y,rw,rh,fx,fy,calls=lateralCalls,success=lateralSuccess;
        if(M11_Render_Init(w,h,M11_SCALE_FIT)!=M11_RENDER_OK ||
           M11_Render_SetDisplayAspectMode(M11_DISPLAY_ASPECT_32_9)!=M11_RENDER_OK)return 0;
        M11_Render_SetDm1ModernCanvasFit(1);
        lateralAttempts=0;
        if(M11_Dm1ModernQueueLateral(view,scene,camera,1.0f)!=(scale!=0) ||
           lateralAttempts!=(unsigned)scale || lateralSuccess!=success+(scale!=0) ||
           M11_Render_PresentRGBA(rgba,1280,800)!=M11_RENDER_OK ||
           M11_Render_GetPresentRect(&x,&y,&rw,&rh)!=M11_RENDER_OK ||
           rw*5!=rh*8 || 2*x+rw!=w || y!=0 || rh!=h ||
           !M11_Render_MapWindowToFramebuffer(w/2,h/2,&fx,&fy) || fx!=640 || fy!=400 ||
           M11_Render_MapWindowToFramebuffer(x-1,h/2,&fx,&fy) ||
           M11_Render_MapWindowToFramebuffer(x+rw,h/2,&fx,&fy))return 0;
        if(scale){
            if(!M11_Dm1ModernQueueLateral(view,scene,camera,1.0f) ||
               lateralCalls!=calls+1)return 0;
            /* An unsupported square must invalidate even an exact cache hit. */
            unsigned char saved=*tile;
            *tile=(unsigned char)((saved&31u)|(DUNGEON_ELEMENT_PIT<<5)|8u);
            int rejected=!M11_Dm1ModernQueueLateral(view,scene,camera,1.0f);
            *tile=saved;
            if(!rejected || lateralCalls!=calls+1)return 0;
        }
        printf("PC34 display %dx%d lateral scale %d center %d,%d %dx%d\n",
               w,h,scale,x,y,rw,rh);
        if(scale==8){
            /* Simulate a 6x GPU ceiling. Retry the lower GPU target once
             * and reuse it across both stationary and changed frames. */
            lateralFail=6;lateralAttempts=0;
            int ok=M11_Dm1ModernQueueLateral(view,scene,camera,1.1f) &&
                   lateralAttempts==0x86u &&
                   M11_Dm1ModernQueueLateral(view,scene,camera,1.1f) &&
                   lateralAttempts==0x86u &&
                   M11_Dm1ModernQueueLateral(view,scene,camera,1.2f) &&
                   lateralAttempts==0x866u && lateralSuccess==success+3;
            lateralFail=0;
            if(!ok)return 0;
        }
        if(w==7680){
            /* Fail every GPU target. Only 4x may allocate CPU buffers.
             * A new exposure must not retry the rejected larger targets. */
            lateralFail=1;lateralAttempts=0;
            int ok=M11_Dm1ModernQueueLateral(view,scene,camera,1.1f) &&
                   lateralAttempts==0xb864u &&
                   M11_Dm1ModernQueueLateral(view,scene,camera,1.2f) &&
                   lateralAttempts==0xb8644u &&
                   M11_Render_PresentRGBA(rgba,1280,800)==M11_RENDER_OK;
            lateralFail=0;
            if(!ok)return 0;
        }
        dm1_modern_gl_adapter_destroy(&lateralAdapter);
        M11_Render_Shutdown();
    }
    return 1;
}

static int renderCalls, presentCalls, presentSuccess, failPresent, mixedGeometry;
static int renderedWidth,renderedHeight,observedChestMeshes;
static int observedArmourSubtype,observedArmourMirror;
static int observedOituMirror,observedRoomAir;
static int observedMaterializerForm;
static int observedSingleFacing,observedSingleMirror,observedSingleAttack;
static int observedGigglerFacing,observedGigglerMirror;
static int observedEyeFacing,observedEyeMirror,observedEyeAttack;
static const uint8_t *silhouetteWriters;
static int observedVexirkMirror,observedVexirkCast,observedVexirkFacing;
static int observedPair,pairOccluded,pairFacing[2],pairCast[2],pairFlip[2];
static float pairDepth[2],pairX[2],singleZ;
static const uint8_t *vexirkWriters,*vexirkWallOrder,*vexirkSpellWriters;
static unsigned vexirkShotCount;
static int missingVexirkBackground;
static int observedCut,observedPreviousPoses,observedPoseMotion;
static float observedScreamerDepth[4],observedTrioX[3];
static int observedMummyFacing,observedMummyAttack,observedMummyMirror,observedWallRing;
static uint16_t observedMummyWall[44*48];
static int observedMummyWallValid;
static int observedTrioFacing[3],observedTrioGaps;
static float observedWeight,observedJitterX,observedJitterY,observedBlur;
static int checkUnion,unionPass;
static const uint8_t *checkOrnament,*checkGreaves,*checkFlight;
static uint8_t flightPage[64*16*4*4*4];
static int flightWidth;
static const M11_Dm1FloorItemHostPresentationReceipt *checkFloorObject;
static int ornamentCreatures,greavesVerified;
enum { MIX_SCALE=12, MIX_W=224*MIX_SCALE, MIX_H=136*MIX_SCALE };
static uint8_t *mixedMaterials;
static int mixedReadback,mixedPresentOnly;
static uint8_t unionOwner[224*136],unionCreature[224*136],unionItem[224*136];
static uint64_t unionCreatureMask,unionItemMask;
static int puddleFrames;

/* Compare linear colour before postprocessing so bloom cannot cross the
 * source boundary. Use the actual host camera, room and owner page. */
static int puddle_render_check(void *user,const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,uint64_t revision)
{
    enum { W=896,H=544 };
    static Dm1ModernScene dry;
    static float hdr[W*H*3],before[W*H*3],depth[W*H],normal[W*H*3],velocity[W*H*2];
    static uint16_t ids[W*H];
    Dm1ModernFrame probe={W,H,hdr,depth,normal,velocity,ids};
    Dm1ModernCamera wide;
    if(!dm1_modern_scene_prepare_lateral(scene,camera,1280,192,W,&dry,&wide) ||
       dry.sourcePuddle || dry.sourceSurfaceOwner)return 0;
    for(int y=0;y<32;y++)for(int x=0;x<32;x++)if(dry.planarWater[y][x])return 0;
    dry=*scene;
    dry.sourcePuddle=0;
    memset(dry.planarWater,0,sizeof(dry.planarWater));
    for(int gl=0;gl<=1;gl++){
        for(int wet=0;wet<=1;wet++){
            const Dm1ModernScene *test=wet?scene:&dry;
            if(!(gl?dm1_modern_gl_adapter_render(user,test,camera,revision,&probe):
                 dm1_modern_scene_render(test,camera,&probe)))return 0;
            if(!wet)memcpy(before,hdr,sizeof(before));
        }
        unsigned changed=0;
        for(int i=0;i<W*H;i++){
            int x=(i%W)/4-DM1_PUDDLE_X,y=(i/W)/4-DM1_PUDDLE_Y;
            if(!memcmp(before+i*3,hdr+i*3,3*sizeof(float)))continue;
            if(x<0 || y<0 || x>=32 || y>=32 || !scene->planarWater[y][x] || ids[i]!=1)return 0;
            changed++;
        }
        if(changed<1000 || changed>181*16)return 0;
        printf("PC34 G438 %s changed %u blue fragments\n",gl?"GL":"CPU",changed);
    }
    return 1;
}

static int render_gpu(void *user,const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,uint64_t revision,Dm1ModernFrame *frame)
{
    ++renderCalls;
    if(scene->sourcePuddle && puddleFrames>=0){
        if(!puddle_render_check(user,scene,camera,revision))return 0;
        puddleFrames++;
    }
    renderedWidth=frame->width;renderedHeight=frame->height;
    int creatures=0,items=0;
    observedChestMeshes=0;
    observedArmourSubtype=-1;
    observedOituMirror=-1;
    for(int i=0;i<scene->primitiveCount;i++){
        if(scene->primitives[i].sourceCreatureMesh && scene->primitives[i].sourceCreatureType==21)
            observedOituMirror=scene->primitives[i].sourceOituProfileMirror;
        creatures+=scene->primitives[i].sourceCreatureMesh!=0;
        items+=scene->primitives[i].sourceItemMesh!=0;
        if(scene->primitives[i].sourceItemMesh&&scene->primitives[i].sourceItemType==THING_TYPE_ARMOUR){
            observedArmourSubtype=scene->primitives[i].sourceItemSubtype;
            observedArmourMirror=scene->primitives[i].sourceItemMirror;
        }
        observedChestMeshes+=scene->primitives[i].sourceItemMesh&&
            scene->primitives[i].sourceItemType==THING_TYPE_CONTAINER&&
            scene->primitives[i].sourceItemSubtype==0;
    }
    if(checkUnion){
        if(!scene->sourceSurfaceOwner || !scene->sourceSurfaceLuminance ||
           scene->sourceSurfaceOwner[49*224+121]!=1u ||
           scene->sourceSurfaceOwner[104*224+121]!=2u)return 0;
        for(unsigned i=0;i<224u*136u;i++){
            if(unionCreature[i] && !scene->sourceSurfaceOwner[i])return 0;
            if(unionItem[i] && !scene->sourceSurfaceOwner[i])return 0;
        }
        for(int p=0;p<scene->primitiveCount;p++){
            const Dm1ModernTexture *mask=&scene->primitives[p].sourceVisibility;
            if(!mask->rgba8)return 0;
            for(unsigned i=0;i<224u*136u;i++){
                unsigned c=unionCreature[i],t=unionItem[i];
                int expected=unionOwner[i] ||
                    (c && (unionCreatureMask & (UINT64_C(1)<<(c-1)))) ||
                    (t && (unionItemMask & (UINT64_C(1)<<(t-1))));
                if((mask->rgba8[i*4+3]!=0)!=!!expected)return 0;
            }
        }
        unionPass=1;
    }
    if(mixedMaterials && checkUnion){
        /* The base CPU reference below has fixed 896x544 buffers. At 12x
         * use the GL material page and preserve just the object classes. */
        if(!creatures || !items ||
           (frame->materialId && (frame->width!=MIX_W || frame->height!=MIX_H)) ||
           !dm1_modern_gl_adapter_render(user,scene,camera,revision,frame))return 0;
        if(frame->materialId){
            for(int i=0;i<MIX_W*MIX_H;i++){
                unsigned id=frame->materialId[i];
                mixedMaterials[i]=(id==6u || id==13u)?(uint8_t)id:0;
            }
            mixedReadback++;
        }
        return 1;
    }
    if((creatures && items) || checkOrnament || checkGreaves || checkFlight || checkFloorObject || silhouetteWriters){
        static float hdr[896*544*3],depth[896*544],normal[896*544*3],velocity[896*544*2];
        static uint16_t ids[896*544];
        unsigned creaturePixels=0,itemPixels=0;
        Dm1ModernFrame cpu={frame->width,frame->height,hdr,depth,normal,velocity,ids};
        if(frame->width!=896 || frame->height!=544 ||
           !dm1_modern_scene_render(scene,camera,&cpu))return 0;
        for(int i=0;i<frame->width*frame->height;i++){
            creaturePixels+=ids[i]==6u;
            itemPixels+=ids[i]==13u;
        }
        if(silhouetteWriters){
            /* Compare the complete projected source mask, including
             * the Giggler's baked shadow. The 3D caster has its own
             * shadow on the floor, outside material 6. */
            const Dm1ModernPrimitive *p=scene->primitives;
            int pair=creatures==2 && p->sourceCreatureType==16 &&
                     p->sourceTrolinForm==DM1_TROLIN_PROFILE &&
                     p[1].sourceCreatureType==16 && p[1].sourceTrolinForm==DM1_TROLIN_PROFILE;
            if(creatures!=(pair?2:1) || items || scene->primitiveCount!=creatures)return 0;
            unsigned minimum=80;
            if(p->sourceCreatureType==2)
                minimum=(p->sourceCreatureFacing&1)?34:p->sourceCreatureFacing==2?43:41;
            else if(p->sourceCreatureType==4)
                minimum=(p->sourceCreatureFacing&1)?58:p->sourceCreatureFacing==0?62:
                        p->creatureAttack>0.5f?56:65;
            else if(p->sourceCreatureType==5)
                /* Its feelers fill little of the smallest pictures. */
                minimum=(p->sourceCreatureFacing&1)?(p->sprite.width==35?47:53):
                        p->sourceCreatureFacing==2?(p->sprite.width==21?46:69):
                        p->sprite.width==21?59:68;
            else if(p->sourceCreatureType==7){
                int d1=p->sprite.width==64;
                minimum=p->creatureAttack>0.5f?(d1?52:58):(d1?75:79);
            }
            else if(p->sourceCreatureType==8){
                /* G806 has only 77 opaque pixels. Also require the
                 * eyes and raised claws in the presented frame. */
                minimum=p->creatureAttack>0.5f?
                        (p->sprite.width==64?31:p->sprite.width==42?27:22):
                        (p->sprite.width==64?42:p->sprite.width==42?29:22);
            }
            else if(p->sourceCreatureType==9){
                /* G810/812/814/816 occupy just 28x44 source pixels.
                 * Keep the D1 and D2 thresholds for larger projections. */
                int d3=p->sprite.width==28 && p->sprite.height==44;
                minimum=p->sourceGolemForm==DM1_GOLEM_PROFILE?(d3?64:70):
                        p->sourceGolemForm==DM1_GOLEM_REAR?(d3?67:71):
                        p->creatureAttack>0.5f?(d3?68:77):(d3?65:73);
            }
            else if(p->sourceCreatureType==12)
                minimum=p->sourceSkeletonForm==DM1_SKELETON_PROFILE?56:
                        p->sourceSkeletonForm==DM1_SKELETON_REAR?45:
                        p->creatureAttack>0.5f?59:55;
            else if(p->sourceCreatureType==13)
                minimum=p->sourceCouatlForm==DM1_COUATL_PROFILE?55:
                        p->sourceCouatlForm==DM1_COUATL_REAR?59:
                        p->creatureAttack>0.5f?68:58;
            else if(p->sourceCreatureType==16){
                /* G636 and derived profiles share the earlier pair limit.
                 * Only G869 has a 48-row attack frame. */
                minimum=p->sourceTrolinForm==DM1_TROLIN_PROFILE?66:
                        p->sourceTrolinForm==DM1_TROLIN_REAR?70:
                        p->creatureAttack>0.5f?(p->sprite.height==48?73:75):73;
            }
            else if(p->sourceCreatureType==18)
                minimum=p->sourceArmourForm==DM1_ARMOUR_PROFILE?61:
                        p->sourceArmourForm==DM1_ARMOUR_REAR?67:
                        p->creatureAttack>0.5f?68:70;
            else if(p->sourceCreatureType==19){
                /* G888/G889 preserve just 54/138 spark samples. Avoid
                 * accepting a full coil that overlaps scattered sparks. */
                int d2=p->sprite.width==42,d3=p->sprite.width==28;
                if(p->sourceMaterializerForm==DM1_MATERIALIZER_SPARKS){
                    unsigned low=d3?51:d2?128:290,high=d3?76:d2?161:365;
                    if(creaturePixels<low*16 || creaturePixels>high*16)return 0;
                    minimum=d3?26:d2?27:29;
                }else if(p->sourceMaterializerForm==DM1_MATERIALIZER_CORE)
                    minimum=30;
                else if(p->creatureAttack>0.5f)
                    minimum=d2?58:62;
                else minimum=34;
            }
            else if(p->sourceCreatureType==20){
                /* G651 is a shallow pool with long radial ripples.
                 * The taller G652 spray has a separate silhouette. */
                int d1=p->sprite.width==112;
                minimum=p->creatureAttack>0.5f?(d1?74:77):(d1?79:72);
            }
            else if(p->sourceCreatureType==23)
                minimum=(p->sourceCreatureFacing&1)?(p->sprite.width==64?74:77):
                        p->sourceCreatureFacing==2?81:83;
            else if(p->sourceCreatureType==24)
                /* G666 and its derivatives have a wider profile. The
                 * eastward approach has north/south world facings. */
                minimum=p->sprite.width==63?60:p->sprite.width==94?61:
                        p->sprite.width==95?62:p->sprite.width==144?64:
                        p->sourceCreatureFacing==2?78:65;
            else if(p->sourceCreatureType==25)
                minimum=91;
            else if(p->sourceCreatureType==26)
                minimum=84;
            else if(p->sourceCreatureType!=3)return 0;
            unsigned both=0,either=0,different=0;
            if(!frame->materialId ||
               !dm1_modern_gl_adapter_render(user,scene,camera,revision,frame))return 0;
            for(int i=0;i<896*544;i++){
                int owner=silhouetteWriters[(i/896/4)*224+(i%896)/4];
                int source=owner==1 || (pair && owner==2);
                int meshPixel=ids[i]==6;
                both+=source&&meshPixel;
                either+=source||meshPixel;
                different+=meshPixel!=(frame->materialId[i]==6);
            }
            if(p->sourceCreatureType==8 && p->sprite.width==64){
                /* G607 has 388 opaque pixels and G608 has 502. A thick
                 * double shroud could cover the right pixels three times
                 * over. Also constrain the projected area at 4x scale. */
                unsigned source=(p->creatureAttack>0.5f?502u:388u)*16;
                unsigned area=both+either-source;
                if(area*100<source*88 || area*100>source*110)return 0;
            }
            if(p->sourceCreatureType==8 && p->sprite.width==28){
                float distance=camera->x-p->x; /* West from (30,17). */
                if(distance<2.5f || distance>3.0f || p->y+0.5f*p->height>=0.5f)return 0;
            }
            if(p->sourceCreatureType==9 && p->sprite.width==42){
                float distance=camera->x-p->x; /* West from (16,29). */
                if(distance<1.5f || distance>2.0f || p->y+0.5f*p->height>=0.5f)return 0;
                /* G811/813/815/817 all touch the first source row.
                 * The raised G817 brow previously reached seven samples
                 * above it. Check the shifted top in both rasterizers. */
                int top=4*(p->sourceMaskY-33),cpuCrown=0,glCrown=0;
                if(top<88 || top>104)return 0;
                for(int y=0;y<top+4;y++)for(int x=103*4;x<121*4;x++){
                    int i=y*896+x;
                    if(y<top && (ids[i]==6 || frame->materialId[i]==6))return 0;
                    cpuCrown+=ids[i]==6;
                    glCrown+=frame->materialId[i]==6;
                }
                if(cpuCrown<32 || glCrown<32)return 0;
            }
            if(p->sourceCreatureType==16 && !pair && p->sprite.width==28){
                float distance=p->x-camera->x; /* East from (3,16). */
                if(distance<2.5f || distance>3.0f || p->y+0.5f*p->height>=0.5f)return 0;
            }
            if(p->sourceCreatureType==18 && p->sprite.width==28){
                /* At depth 3 the helmet used to project above the
                 * y=0.5 ceiling. Check the actual crown in the first
                 * two source rows, independently of total overlap. */
                int top=4*(p->sourceMaskY-33),cpuCrown=0,glCrown=0;
                float distance=p->x-camera->x; /* East from (6,23). */
                if(top!=136 || distance<2.5f || distance>3.0f ||
                   p->y+0.5f*p->height>=0.5f)return 0;
                for(int y=top;y<top+8;y++)for(int x=108*4;x<116*4;x++){
                    cpuCrown+=ids[y*896+x]==6;
                    glCrown+=frame->materialId[y*896+x]==6;
                }
                if(cpuCrown<32 || glCrown<32)return 0;
            }
            if(p->sourceCreatureType==23 && p->sprite.width==28){
                /* At square centre the ceiling removed 11–18 samples from
                 * the D3 crown. Check the first two source rows at 4x. */
                int top=4*(p->sourceMaskY-33),cpuCrown=0,glCrown=0;
                float distance=camera->z-p->z;
                if(distance<2.5f || distance>3.0f || p->y+0.5f*p->height>=0.5f)return 0;
                for(int y=top;y<top+8;y++)for(int x=98*4;x<126*4;x++){
                    cpuCrown+=ids[y*896+x]==6;
                    glCrown+=frame->materialId[y*896+x]==6;
                }
                if(!cpuCrown || !glCrown)return 0;
            }
            /* The three source depths have 323, 138 and 54 opaque
             * spark samples. Reject a full coil at each depth. */
            if(p->sourceCreatureType==19 && p->sourceMaterializerForm==DM1_MATERIALIZER_SPARKS){
                unsigned low=p->sprite.width==28?51:p->sprite.width==42?128:290;
                unsigned high=p->sprite.width==28?76:p->sprite.width==42?161:365;
                if(creaturePixels<low*16 || creaturePixels>high*16)return 0;
            }
            return both && 100*both>=minimum*either && different<=8;
        }
        if(checkFloorObject){
            const Dm1ModernPrimitive *p=scene->primitives;
            const M11_Dm1FloorItemHostPresentationReceipt *r=checkFloorObject;
            int x=r->destinationX,y=r->destinationY;
            int folded=r->graphicsId==506||r->graphicsId==522||r->graphicsId==523;
            unsigned opaque=folded?638:r->graphicsId==568?667:r->graphicsId==518?391:
                            r->graphicsId==521?377:r->graphicsId==571?261:
                            r->graphicsId==572?12:r->graphicsId==577?30:
                            r->graphicsId==562?70:r->graphicsId==578?120:0;
            int junk=r->graphicsId==562?43:r->graphicsId==578?42:
                     r->graphicsId==571?45:r->graphicsId==572?46:r->graphicsId==577?50:-1;
            /* Controlled D1C slot on map 2. Compare the projected
             * source mask and the GL material IDs against the CPU. */
            int shared=r->graphicsId==539||r->graphicsId==540||
                       r->graphicsId==574||r->graphicsId==576;
            if(shared){
                if(p->sourceItemType!=THING_TYPE_JUNK||!p->sourceItemDisplayTilt||
                   p->sourceItemMirror!=r->sourceMirrored||
                   dm1_item_sprite_index(THING_TYPE_JUNK,p->sourceItemSubtype)!=r->graphicsId)return 0;
                opaque=r->graphicsId==539?201:r->graphicsId==540?429:r->graphicsId==574?35:29;
            }
            int left=x<0?0:x,right=x+r->destinationW;
            if(right>224)right=224;
            if(creatures || items!=1 || (r->graphicsId==554 && observedArmourSubtype!=3) ||
               (junk>=0 && (p->sourceItemType!=THING_TYPE_JUNK ||
                            (p->sourceItemDisplayTilt &&
                             p->sourceItemDisplayTilt!=DM1_MODERN_SCAN_FLOOR_TILT) ||
                            p->sourceItemSubtype!=junk ||
                            p->sourceItemMirror!=r->sourceMirrored)) ||
               p->sourceMaskX!=left || p->sourceMaskY!=y ||
               p->sprite.width!=right-left || p->sprite.strideBytes!=4*r->destinationW ||
               !p->sprite.rgba8 || p->sprite.height!=r->destinationH ||
               (folded && (p->sprite.width!=64 || p->sprite.height!=16)) ||
               (r->graphicsId==568 && (p->sprite.width!=61 || p->sprite.height!=18)) ||
               !scene->sourceSurfaceOwner || !frame->materialId ||
               !dm1_modern_gl_adapter_render(user,scene,camera,revision,frame))return 0;
            unsigned gpu=0,different=0,overlap=0;
            for(int i=0;i<896*544;i++)if(ids[i]==13 || frame->materialId[i]==13){
                different+=ids[i]!=frame->materialId[i];
                int sx=(i%896)/4,sy=(i/896)/4+33;
                gpu+=frame->materialId[i]==13;
                /* These cases cross the wall and floor boundary
                 * at row 126. The other drops lie fully on the floor. */
                int crosses=shared || r->graphicsId==518 || r->graphicsId==521 || r->graphicsId==577;
                int surface=crosses && sy<126?1:2;
                if(scene->sourceSurfaceOwner[(sy-33)*224+sx]!=surface ||
                   sx<x-6 || sx>=x+r->destinationW+6 ||
                   sy<y-4 || sy>=y+r->destinationH+4)return 0;
                if(opaque && ids[i]==13 && sx>=x && sx<x+r->destinationW && sy>=y && sy<y+r->destinationH &&
                   p->sprite.rgba8[(sy-y)*p->sprite.strideBytes+(sx-x)*4+3])overlap++;
            }
            /* Shared part of the original picture and the scanned model that
             * lies there now, rounded down. Small things share least. */
            unsigned minPercent=r->graphicsId==506?75u:folded?78u:r->graphicsId==518?77u:
                                r->graphicsId==521?72u:r->graphicsId==562?84u:
                                r->graphicsId==571?71u:r->graphicsId==572?59u:
                                r->graphicsId==577?66u:r->graphicsId==578?77u:75u;
            if(shared)minPercent=r->graphicsId==539?70u:r->graphicsId==540?53u:
                                r->graphicsId==574?45u:64u;
            if(opaque && 100*overlap<minPercent*(opaque*16+itemPixels-overlap))return 0;
            unsigned minimum=(unsigned)p->sprite.width*p->sprite.height*3;
            /* Allow isolated rasterization edge ties on other drivers. */
            return itemPixels>=minimum && gpu>=minimum && different<=8;
        }
        if(checkGreaves || checkFlight){
            const uint8_t *writers=checkFlight?checkFlight:checkGreaves;
            if(creatures || items!=1 ||
               (checkFlight?(observedArmourSubtype!=10 || scene->primitiveContactShadowStrength!=0):
                            scene->primitives[0].sourceItemDisplayTilt!=DM1_MODERN_SCAN_FLOOR_TILT) ||
               !frame->materialId || !dm1_modern_gl_adapter_render(user,scene,camera,revision,frame))return 0;
            unsigned gpuPixels=0;
            for(int i=0;i<896*544;i++){
                unsigned at=(i/896/4)*224+(i%896)/4;
                gpuPixels+=frame->materialId[i]==13;
                if(!writers[at] && (ids[i]==13 || frame->materialId[i]==13))return 0;
            }
            unsigned visible=0;
            for(int i=0;i<224*136;i++)visible+=writers[i]!=0;
            /* Both backends must draw most of the surviving silhouette. */
            unsigned minimum=visible*(checkFlight?14:10);
            if(itemPixels<minimum || gpuPixels<minimum)return 0;
            if(!checkFlight)greavesVerified=1;
            return 1;
        }
        if(checkOrnament){
            if(creatures!=ornamentCreatures || items || !creaturePixels || !frame->materialId ||
               !dm1_modern_gl_adapter_render(user,scene,camera,revision,frame))return 0;
            if(!scene->sourceSurfaceOwner)return 0;
            for(int p=0;p<creatures;p++){
                const uint8_t *mask=scene->primitives[p].sourceVisibility.rgba8;
                if(!mask)return 0;
                if(scene->primitives[p].sourceCreatureType==22 &&
                   scene->primitives[p].sourceCreatureFacing!=0)return 0;
                for(int at=0;at<224*136;at++){
                    if(checkOrnament[at] && scene->sourceSurfaceOwner[at]!=2)return 0;
                    if(scene->sourceSurfaceOwner[at]==2 &&
                       (mask[at*4+3]!=0)==(checkOrnament[at]!=0))return 0;
                }
            }
            unsigned gpuPixels=0;
            for(int i=0;i<896*544;i++){
                unsigned at=(i/896/4)*224+(i%896)/4;
                gpuPixels+=frame->materialId[i]==6;
                if(checkOrnament[at] && (ids[i]==6 || frame->materialId[i]==6))return 0;
            }
            return gpuPixels>0;
        }
        mixedGeometry+=creaturePixels>0 && itemPixels>0;
    }
    return dm1_modern_gl_adapter_render(user,scene,camera,revision,frame);
}
static int render_present_only(void *user,const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,uint64_t revision,Dm1ModernFrame *frame)
{
    if(!frame || frame->hdrRgb || frame->depth || frame->normalXyz ||
       frame->velocityXy || frame->materialId)return 0;
    if(mixedMaterials)mixedPresentOnly++;
    return render_gpu(user,scene,camera,revision,frame);
}
static int render_temporal_gpu(void *user,const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,uint64_t revision,Dm1ModernFrame *frame)
{
    return dm1_modern_gl_adapter_render(user,scene,camera,revision,frame);
}
static int present_gpu(void *user,const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,uint8_t *rgba,int stride,float exposure,
    const Dm1ModernPostFx *post,float weight,int cut)
{
    ++presentCalls;
    observedWallRing=scene->primitiveCount==1 && scene->primitives[0].sourceWallRing &&
        scene->primitives[0].materialId==12 && scene->primitives[0].sourceItemFacing==3 &&
        scene->primitives[0].sourceVisibility.rgba8==scene->sourceWallOrnamentsRgba;
    observedRoomAir=scene->atmosphere.density>0.0f && scene->atmosphere.heightFalloff>0.0f &&
        scene->atmosphere.maxOpacity>0.0f && scene->atmosphere.maxOpacity<=0.15f;
    observedCut=cut;observedWeight=weight;
    observedJitterX=camera->jitterX;observedJitterY=camera->jitterY;
    observedBlur=post->motionBlurStrength;
    memset(observedScreamerDepth,0,sizeof(observedScreamerDepth));
    memset(observedTrioX,0,sizeof(observedTrioX));
    observedSingleFacing=-1;
    if(scene->primitiveCount==1 && scene->primitives[0].sourceCreatureMesh &&
       (scene->primitives[0].sourceCreatureType==4 || scene->primitives[0].sourceCreatureType==5 ||
        scene->primitives[0].sourceCreatureType==7 ||
        scene->primitives[0].sourceCreatureType==8 ||
        scene->primitives[0].sourceCreatureType==9 ||
        scene->primitives[0].sourceCreatureType==12 ||
        scene->primitives[0].sourceCreatureType==16 ||
        scene->primitives[0].sourceCreatureType==18 ||
        scene->primitives[0].sourceCreatureType==19 ||
        scene->primitives[0].sourceCreatureType==20 ||
        scene->primitives[0].sourceCreatureType==23 ||
        scene->primitives[0].sourceCreatureType==24)){
        const Dm1ModernPrimitive *p=scene->primitives;
        observedMaterializerForm=p->sourceMaterializerForm;
        observedSingleFacing=p->sourceCreatureFacing;
        observedSingleMirror=dm1_creature_mirrors_stance(p);
        observedSingleAttack=p->creatureAttack>0.5f;
    }
    observedGigglerFacing=-1;
    if(scene->primitiveCount==1 && scene->primitives[0].sourceCreatureMesh &&
       scene->primitives[0].sourceCreatureType==2){
        observedGigglerFacing=scene->primitives[0].sourceCreatureFacing;
        observedGigglerMirror=dm1_creature_mirrors_stance(scene->primitives);
    }
    observedEyeFacing=-1;
    if(scene->primitiveCount==1 && scene->primitives[0].sourceCreatureMesh &&
       scene->primitives[0].sourceCreatureType==3){
        const Dm1ModernPrimitive *p=scene->primitives;
        observedEyeFacing=p->sourceCreatureFacing;
        observedEyeMirror=dm1_creature_mirrors_stance(p);
        observedEyeAttack=p->creatureAttack>0.5f;
    }
    observedMummyFacing=-1;observedMummyAttack=0;observedMummyMirror=-1;
    /* A lone Mummy, also with models of things on the floor. */
    if(scene->primitiveCount>=1 && scene->primitives[0].sourceCreatureMesh &&
       (scene->primitiveCount==1 || !scene->primitives[1].sourceCreatureMesh) &&
       scene->primitives[0].sourceCreatureType==10){
        observedMummyFacing=scene->primitives[0].sourceCreatureFacing;
        observedMummyMirror=dm1_creature_mirrors_stance(scene->primitives);
        observedMummyAttack=scene->primitives[0].creatureAttack>0.5f;
    }
    observedVexirkMirror=observedVexirkCast=observedVexirkFacing=-1;
    observedPair=pairOccluded=0;
    if(vexirkWriters && scene->primitiveCount==2+vexirkShotCount){
        for(unsigned j=0;j<vexirkShotCount;j++)
            if(scene->primitives[2+j].kind!=DM1_MODERN_PROJECTILE)pairOccluded++;
        for(int j=0;j<2;j++){
            const Dm1ModernPrimitive *p=&scene->primitives[j];
            if(!p->sourceCreatureMesh || p->sourceCreatureType!=14)continue;
            observedPair++;
            const Dm1ModernTexture *mask=&p->sourceVisibility;
            if(!mask->rgba8 || mask->width!=224 || mask->height!=136 || mask->strideBytes!=224*4)
                pairOccluded=1;
            else for(int i=0;i<224*136;i++){
                if(vexirkSpellWriters && vexirkSpellWriters[i]){
                    if(mask->rgba8[4*i+3])pairOccluded++;
                }else if(vexirkWriters[i] && !mask->rgba8[4*i+3])pairOccluded++;
                if(vexirkWallOrder && vexirkWallOrder[i]>j && mask->rgba8[4*i+3])pairOccluded++;
            }
            pairX[j]=p->x-camera->x;
            pairFacing[j]=p->sourceCreatureFacing;
            pairCast[j]=p->creatureAttack>=0.5f;
            pairFlip[j]=p->sourceOituProfileMirror;
            float dx=p->x-camera->x,dz=p->z-camera->z;
            if(dx<0)dx=-dx;
            if(dz<0)dz=-dz;
            pairDepth[j]=dx>dz?dx:dz;
        }
    }
    if(vexirkWriters && scene->primitiveCount==1 && scene->primitives[0].sourceCreatureMesh &&
       scene->primitives[0].sourceCreatureType==14){
        pairX[0]=scene->primitives[0].x-camera->x;
        singleZ=scene->primitives[0].z-camera->z;
        observedVexirkMirror=scene->primitives[0].sourceOituProfileMirror;
        observedVexirkCast=scene->primitives[0].creatureAttack>=0.5f;
        observedVexirkFacing=scene->primitives[0].sourceCreatureFacing;
    }
    if(vexirkWriters && (observedPair==2 || observedVexirkFacing!=-1)){
        missingVexirkBackground=0;
        if(!scene->sourceSurfaceOwner || scene->sourceSurfaceOwnerStride!=224)missingVexirkBackground=1;
        else for(int k=0;k<224*136;k++)
            if(vexirkWriters[k] && !scene->sourceSurfaceOwner[k])missingVexirkBackground++;
    }
    observedTrioGaps=0;
    if(scene->primitiveCount==3 && scene->primitives[0].sourceCreatureType==10){
        if(!scene->sourceSurfaceOwner || scene->sourceSurfaceOwnerStride!=224)observedTrioGaps=1;
        else for(int k=0;k<224*136;k++)observedTrioGaps+=!scene->sourceSurfaceOwner[k];
        for(int j=0;j<3;j++){
            const Dm1ModernPrimitive *p=&scene->primitives[j];
            if(p->sourceCreatureMesh && p->sourceCreatureType==10){
                observedTrioX[j]=p->x-camera->x;
                observedTrioFacing[j]=p->sourceCreatureFacing;
            }
        }
    }
    observedPreviousPoses=observedPoseMotion=0;
    for(int i=0;i<scene->primitiveCount;i++){
        const Dm1ModernPrimitive *p=&scene->primitives[i];
        if(i<4 && p->sourceCreatureMesh && p->sourceCreatureType==6)
            observedScreamerDepth[i]=camera->x-p->x;
        if(p->hasPreviousCreaturePose){
            ++observedPreviousPoses;
            observedPoseMotion+=p->previousCreaturePhase!=p->creaturePhase;
        }
    }
    if(failPresent)return 0;
    int ok=dm1_modern_gl_adapter_present(user,scene,camera,rgba,stride,
                                          exposure,post,weight,cut);
    const Dm1ModernMaterialRegion *region=post->materialRegion;
    observedMummyWallValid=ok && region && region->valid &&
        region->x==424 && region->y==152 && region->width==44 && region->height==48;
    if(observedMummyWallValid)memcpy(observedMummyWall,region->ids,sizeof(observedMummyWall));
    if(ok && checkFlight){
        const Dm1ModernPrimitive *p=scene->primitives;
        int x=p->sourceMaskX,y=p->sourceMaskY-33,w=p->sprite.width,h=p->sprite.height;
        /* F0791 may show only six columns of a 36-column image.
         * The projected mesh must still span its full width. */
        float projected=p->width*h*0.53f/p->height;
        if(projected<flightWidth-0.01f || projected>flightWidth+0.01f ||
           stride!=896*4 || renderedHeight!=544 || x<0 || y<0 ||
           w<1 || w>64 || h<1 || h>16 || x+w>224 || y+h>136)return 0;
        for(int j=0;j<h*4;j++)
            memcpy(flightPage+j*w*16,rgba+(y*4+j)*stride+x*16,w*16);
    }
    presentSuccess+=ok!=0;
    return ok;
}
#endif

/* Independent quadrant form of constrained EPX. Non-source neighbors
 * contribute the center index and cannot introduce another owner. */
static uint8_t expected_source(const uint8_t *indexed,const uint8_t *owner,
                               int x,int y,int qx,int qy)
{
    uint8_t e=indexed[(y+33)*320+x],n[4]={e,e,e,e};
    int nx[4]={x-1,x+1,x,x},ny[4]={y,y,y-1,y+1};
    for(int k=0;k<4;k++)
        if(nx[k]>=0 && nx[k]<224 && ny[k]>=0 && ny[k]<136 &&
           !owner[ny[k]*224+nx[k]])
            n[k]=indexed[(ny[k]+33)*320+nx[k]];
    int horizontal=qx?1:0,vertical=qy?3:2;
    if(n[horizontal]==n[vertical] &&
       n[horizontal]!=n[vertical^1] && n[vertical]!=n[horizontal^1])
        return n[horizontal];
    return e;
}


#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
/* Map 2 (28,11,W). Reuse the same adapter and the verified 4x writer
 * masks. Release both canvases before the separate 12x door test. */
static int mixed_4k(M11_GameViewState *view,const uint8_t *indexed,
                    uint8_t palette[256][3])
{
    const char *taaSetting=getenv("FIRESTAFF_DM1_MODERN_TAA");
    char *savedTaa=taaSetting?strdup(taaSetting):NULL;
    const size_t bytes=320u*200u*MIX_SCALE*MIX_SCALE*4u;
    uint8_t *reference=malloc(bytes),*native=malloc(bytes);
    int ok=0;
    unsigned creatureChanges=0,itemChanges=0,protectedPixels=0;
    mixedMaterials=malloc(MIX_W*MIX_H);
    if(!reference || !native || !mixedMaterials)goto done;
    mixedReadback=mixedPresentOnly=0;
    /* Warm up the new target before the byte-for-byte comparison. */
    for(int pass=0;pass<3;pass++){
        int before=presentSuccess,panel=0;
        uint64_t creatures=0,items=0;
        unionPass=0;
        if(pass==2)dm1_modern_backend_register_present_only(render_present_only,&adapter);
        if(!M11_Dm1ModernProgressiveComposeAtScale(view,indexed,pass==2?native:reference,
               bytes,MIX_SCALE,&creatures,&items,&panel) ||
           creatures!=unionCreatureMask || items!=unionItemMask || panel ||
           !unionPass || presentSuccess!=before+1)goto done;
    }
    if(mixedReadback!=2 || mixedPresentOnly!=1 || memcmp(reference,native,bytes))goto done;
    /* Keep the same source frame and change only the admission guard.
     * With Thieves' Eye active, the presenter must retain the original
     * object pixels. Reuse the readback canvas for this control. */
    uint16_t eye=view->world.lifecycle.status.thievesEyeCount;
    view->world.lifecycle.status.thievesEyeCount=1;
    checkUnion=0;
    uint64_t rejectedCreatures=UINT64_MAX,rejectedItems=UINT64_MAX;
    int before=presentSuccess;
    int overlay=M11_Dm1ModernProgressiveComposeAtScale(view,indexed,reference,bytes,
                     MIX_SCALE,&rejectedCreatures,&rejectedItems,NULL);
    view->world.lifecycle.status.thievesEyeCount=eye;
    checkUnion=1;
    if(!overlay || rejectedCreatures || rejectedItems || mixedPresentOnly!=2 ||
       presentSuccess!=before+1)goto done;
    for(int y=0;y<MIX_H;y++)for(int x=0;x<MIX_W;x++){
        int sx=x/MIX_SCALE,sy=y/MIX_SCALE,at=sy*224+sx;
        unsigned c=unionCreature[at],t=unionItem[at],id=mixedMaterials[y*MIX_W+x];
        int admitted=unionOwner[at] ||
            (c && (unionCreatureMask & (UINT64_C(1)<<(c-1)))) ||
            (t && (unionItemMask & (UINT64_C(1)<<(t-1))));
        size_t pos=((y+33*MIX_SCALE)*320*MIX_SCALE+x)*4u;
        if(!unionOwner[at]){
            unsigned expected=expected_source(indexed,unionOwner,sx,sy,
                x%MIX_SCALE/(MIX_SCALE/2),y%MIX_SCALE/(MIX_SCALE/2));
            if(memcmp(reference+pos,palette[expected],3) || reference[pos+3]!=255u)goto done;
            protectedPixels++;
        }
        int changed=memcmp(native+pos,reference+pos,3)!=0;
        if(!admitted && (id || changed))goto done;
        if(changed){
            creatureChanges+=id==6u;
            itemChanges+=id==13u;
        }
    }
    fprintf(stderr,"PC34 mixed 12x changed creature=%u item=%u protected=%u\n",
            creatureChanges,itemChanges,protectedPixels);
    /* Compare the adaptive 12x canvas against the corresponding fixed
     * lower-resolution render. Center sampling must preserve the same
     * source writer, including every protected source and HUD pixel. */
    if(M11_Dm1ModernProgressiveComposeForDisplay(view,indexed,native,bytes,12,7) ||
       M11_Dm1ModernProgressiveComposeForDisplay(view,indexed,native,bytes,8,10) ||
       M11_Dm1ModernProgressiveComposeForDisplay(view,indexed,native,bytes-1,12,6))goto done;
    /* Fixed-scale diagnostics are unjittered. Compare like sample positions
     * here; the display temporal sequence is tested separately. */
    (void)modern_test_setting("FIRESTAFF_DM1_MODERN_TAA","0");
    for(int low=10;low>=6;low-=2){
        int before=presentSuccess;
        unionPass=0;
        if(!M11_Dm1ModernProgressiveComposeAtScale(view,indexed,reference,bytes,
              low,NULL,NULL,NULL) || !unionPass)goto done;
        unionPass=0;
        if(!M11_Dm1ModernProgressiveComposeForDisplay(view,indexed,native,bytes,12,low) ||
           !unionPass || renderedWidth!=224*low || renderedHeight!=136*low ||
           presentSuccess!=before+2)goto done;
        for(int y=0;y<200*12;y++)for(int x=0;x<320*12;x++){
            int u=(2*x+1)*low/24,v=(2*y+1)*low/24;
            const uint8_t *small=reference+(v*320*low+u)*4;
            const uint8_t *large=native+(y*320*12+x)*4;
            /* At exact 2:1 each 2x2 block must be identical, including
             * alpha and the last pair on either side of every owner edge. */
            if(low==6 && (((x&1) && memcmp(large,large-4,4)) ||
                          ((y&1) && memcmp(large,large-320*12*4,4))))goto done;
            int at=(y/12-33)*224+x/12;
            int scene=x<224*12 && y>=33*12 && y<169*12 &&
                (unionOwner[at] || unionCreature[at] || unionItem[at]);
            for(int c=0;c<4;c++)
                if(abs((int)small[c]-large[c])>(scene && c<3))goto done;
        }
        printf("PC34 mixed %dx scene retained 12x canvas and source ownership\n",low);
    }
    ok=creatureChanges && itemChanges && protectedPixels;
done:
    (void)modern_test_setting("FIRESTAFF_DM1_MODERN_TAA",savedTaa);
    free(savedTaa);
    dm1_modern_backend_register_present_only(NULL,NULL);
    free(mixedMaterials);mixedMaterials=NULL;
    free(native);free(reference);
    return ok;
}
#endif

/* A bare pointer is drawn over the finished page and leaves the icons alone.
 * An object in the leader's hand can cover them, so its page is protected. */
static void carry(M11_GameViewState *view,int x,int y,unsigned short thing)
{
    view->pointerPositionKnown=1;view->pointerX=x;view->pointerY=y;
    view->leaderHandObjectPresent=thing!=THING_NONE;
    view->leaderHandThing=thing;
}

static void carry_nothing(M11_GameViewState *view)
{
    carry(view,0,0,THING_NONE);
    view->pointerPositionKnown=0;
}

/* ReDMCSB F0355/F0291, layout-696 C520. Use a real apple record and
 * the real F0038 atlas crop in a controlled champion inventory. */
static int inventory_check(M11_GameViewState *view,uint8_t *indexed,uint8_t *rgba)
{
    static uint8_t base[640*400*4];
    struct ChampionState_Compat *champ=&view->world.party.champions[0];
    const int slot=CHAMPION_SLOT_BACKPACK_1;
    int x,y,changed=0;
    unsigned type,sub;
    unsigned short apple=THING_NONE;
    for(int i=0;i<view->world.things->junkCount;i++)
        if(view->world.things->junks[i].type==29){
            apple=(unsigned short)((THING_TYPE_JUNK<<10)|i);
            break;
        }
    if(apple==THING_NONE)return 0;
    F0600_CHAMPION_InitEmpty_Compat(champ);
    champ->present=1;champ->hp.current=champ->hp.maximum=100;
    champ->inventory[slot]=apple;
    view->world.party.championCount=1;view->world.party.activeChampionIndex=0;
    view->inventoryPanelActive=1;view->dm1InventoryChampionOrdinal=1;
    view->pointerPositionKnown=0;
    M11_GameView_Draw(view,indexed,320,200);
    if(!M11_GameView_Dm1ModernInventoryIcon(view,indexed,slot,&x,&y,&type,&sub)||
       x!=66||y!=66||type!=THING_TYPE_JUNK||sub!=29||
       !M11_Render_ExpandEpxIndexedRGBA(indexed,320,200,base,640*4)||
       !M11_Dm1ModernProgressiveCompose(view,indexed,rgba,1280*800*4))return 0;
    for(int j=0;j<800;j++)for(int i=0;i<1280;i++){
        const uint8_t *dst=rgba+(j*1280+i)*4;
        if(!memcmp(dst,base+(j/2*640+i/2)*4,4))continue;
        if(i/4<x||i/4>=x+16||j/4<y||j/4>=y+16||dst[3]!=255)return 0;
        changed++;
    }
    if(changed<128)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")){
        dm1_modern_backend_register_materials(render_gpu,&adapter);
        dm1_modern_backend_register_present(present_gpu,&adapter);
        for(int scale=6;scale<=12;scale+=6){
            size_t bytes=(size_t)320*200*scale*scale*4;
            uint8_t *large=malloc(bytes);
            if(!large || M11_Dm1ModernProgressiveComposeAtScale(view,indexed,large,
                 bytes-1,scale,NULL,NULL,NULL) ||
               !M11_Dm1ModernProgressiveComposeAtScale(view,indexed,large,
                 bytes,scale,NULL,NULL,NULL)){
                free(large);return 0;
            }
            free(large);
        }
        dm1_modern_backend_register_materials(NULL,NULL);
        dm1_modern_backend_register_present(NULL,NULL);
    }
#endif
    /* A later indexed write, overlapping pointer, moved Thing or stale
     * receipt must each preserve the source presentation. */
    indexed[y*320+x]^=1;
    if(M11_Dm1ModernProgressiveCompose(view,indexed,rgba,1280*800*4))return 0;
    indexed[y*320+x]^=1;
    carry(view,x,y,THING_NONE);
    if(!M11_Dm1ModernProgressiveCompose(view,indexed,rgba,1280*800*4))return 0;
    carry(view,x,y,apple);
    if(M11_Dm1ModernProgressiveCompose(view,indexed,rgba,1280*800*4))return 0;
    carry_nothing(view);
    champ->inventory[slot]=THING_NONE;
    if(M11_Dm1ModernProgressiveCompose(view,indexed,rgba,1280*800*4))return 0;
    champ->inventory[slot]=apple;
    view->world.gameTick++;
    if(M11_Dm1ModernProgressiveCompose(view,indexed,rgba,1280*800*4))return 0;
    view->world.gameTick--;
    /* Both pendants use G558 on the floor. Verify each icon using its
     * actual JUNK record in this controlled backpack slot. */
    for(unsigned n=0;n<2;n++){
        champ->inventory[slot]=n?0x68a4:0x2873;
        M11_GameView_Draw(view,indexed,320,200);
        if(!M11_GameView_Dm1ModernInventoryIcon(view,indexed,slot,&x,&y,&type,&sub)||
           type!=THING_TYPE_JUNK||sub!=40+n||dm1_item_sprite_index(type,sub)!=558||
           !M11_Dm1ModernProgressiveCompose(view,indexed,rgba,1280*800*4))return 0;
        unsigned red=0,left=0,right=0;
        for(int j=4*y;j<4*y+64;j++)for(int i=4*x;i<4*x+64;i++){
            const uint8_t *c=rgba+(j*1280+i)*4;
            if(c[0]>100&&c[0]>2*c[1]&&c[0]>2*c[2]){
                red++;
                left+=i<4*x+29;
                right+=i>=4*x+35;
            }
        }
        /* Require a gap between the Feral studs and a continuous
         * central stone in the Hellion's silver setting. */
        if(n?(left<12||right<12||red!=left+right):(red-left-right<45))return 0;
        printf("PC34 icon %u red=%u left=%u right=%u\n",123+n,red,left,right);
    }
    /* Use genuine potion records in a controlled inventory slot. Keep
     * G566, G501 and G579 changes within the original icon rectangle. */
    static const unsigned flasks[]={566,501,579};
    for(unsigned n=0;n<3;n++){
        unsigned short flask=THING_NONE;
        for(int i=0;i<view->world.things->potionCount;i++)
            if(dm1_item_sprite_index(THING_TYPE_POTION,view->world.things->potions[i].type)==flasks[n]){
                flask=(unsigned short)((THING_TYPE_POTION<<10)|i);break;
            }
        if(flask==THING_NONE)return 0;
        champ->inventory[slot]=flask;
        M11_GameView_Draw(view,indexed,320,200);
        if(!M11_GameView_Dm1ModernInventoryIcon(view,indexed,slot,&x,&y,&type,&sub)||
           type!=THING_TYPE_POTION||dm1_item_sprite_index(type,sub)!=flasks[n]||
           !M11_Render_ExpandEpxIndexedRGBA(indexed,320,200,base,640*4)||
           !M11_Dm1ModernProgressiveCompose(view,indexed,rgba,1280*800*4))return 0;
        int flaskChanged=0;
        for(int j=0;j<800;j++)for(int i=0;i<1280;i++){
            const uint8_t *dst=rgba+(j*1280+i)*4;
            if(!memcmp(dst,base+(j/2*640+i/2)*4,4))continue;
            if(i/4<x||i/4>=x+16||j/4<y||j/4>=y+16||dst[3]!=255)return 0;
            flaskChanged++;
        }
        if(flaskChanged<128)return 0;
    }
    /* Rabbit's Foot, C137 on G046. */
    champ->inventory[slot]=0x28b5;
    M11_GameView_Draw(view,indexed,320,200);
    if(!M11_GameView_Dm1ModernInventoryIcon(view,indexed,slot,&x,&y,&type,&sub)||
       type!=THING_TYPE_JUNK||sub!=46||
       !M11_Dm1ModernProgressiveCompose(view,indexed,rgba,1280*800*4))return 0;
    {
        const uint8_t *bg=rgba+4*(y*4*1280+x*4);
        unsigned gold=0,fur=0,overlap=0,either=0;
        for(int j=0;j<64;j++)for(int i=0;i<64;i++){
            const uint8_t *dst=bg+4*(j*1280+i);
            int native=indexed[(y+j/4)*320+x+i/4]!=12;
            int mesh=memcmp(bg,dst,3)!=0;
            if(mesh&&(i<8||i>=60||j<4||j>=60))return 0;
            overlap+=native&&mesh;
            either+=native||mesh;
            if(dst[0]>dst[2]+30&&j<27&&i<36)gold++;
            if(dst[2]>150&&j>=28&&i>=32)fur++;
        }
        if(!either||100*overlap<75*either||gold<220||fur<510)return 0;
        printf("PC34 Rabbit's Foot 137 mask %u/%u, gold %u, fur %u\n",
               overlap,either,gold,fur);
    }
    /* G046 icons 129..131 contain a 10x8 stone and nine detached
     * glint pixels. Compare every source region at host scale. */
    static const unsigned short stones[]={0x2820,0x2878,0x2848};
    for(unsigned n=0;n<3;n++){
        uint8_t palette[256][3];
        champ->inventory[slot]=stones[n];
        M11_GameView_Draw(view,indexed,320,200);
        if(!M11_GameView_Dm1ModernInventoryIcon(view,indexed,slot,&x,&y,&type,&sub)||
           type!=THING_TYPE_JUNK||sub!=26+n||
           dm1_v1_dungeon_get_object_icon_index_pc34(view->world.things,stones[n],0)!=129+(int)n||
           !M11_Render_CopyIndexedPaletteRgb8(palette)||
           !M11_Dm1ModernProgressiveCompose(view,indexed,rgba,1280*800*4))return 0;
        unsigned hit=0,either=0,white=0,whiteEither=0,glints=0,shade=0;
        for(int j=0;j<64;j++)for(int i=0;i<64;i++){
            int ink=indexed[(y+j/4)*320+x+i/4];
            const uint8_t *c=rgba+4*((y*4+j)*1280+x*4+i);
            int visible=memcmp(c,palette[12],3)!=0;
            int bright=c[0]>160&&c[1]>160&&c[2]>160;
            if(i<8||i>=48||j<20||j>=52){
                if(memcmp(c,palette[ink],3))return 0;
                glints+=ink!=12;
            }
            hit+=visible&&ink!=12;
            either+=visible||ink!=12;
            white+=bright&&ink==15;
            whiteEither+=bright||ink==15;
            if(j>=32&&i>=32)
                shade+=n==0?c[2]>2*c[1]:n==1?c[0]>2*c[1]:c[1]>2*c[0];
        }
        printf("PC34 gem %u mask %u/%u white %u/%u glints %u shade %u\n",
               129+n,hit,either,white,whiteEither,glints,shade);
        if(glints!=144||shade<70||!either||100*hit<90*either||
           !whiteEither||100*white<58*whiteEither)return 0;
        indexed[(y+2)*320+x+1]^=1;
        if(M11_GameView_Dm1ModernInventoryIcon(view,indexed,slot,&x,&y,&type,&sub))return 0;
        indexed[(y+2)*320+x+1]^=1;
        view->presentationMode=M12_PRESENTATION_V1_ORIGINAL;
        if(M11_Dm1ModernProgressiveCompose(view,indexed,rgba,1280*800*4))return 0;
        view->presentationMode=M12_PRESENTATION_V22_MODERN;
    }
    /* PC34 G046 icon 132. Verify the cyan lid, white left side and blue front. */
    champ->inventory[slot]=0x28eb;
    M11_GameView_Draw(view,indexed,320,200);
    if(!M11_GameView_Dm1ModernInventoryIcon(view,indexed,slot,&x,&y,&type,&sub)||
       type!=THING_TYPE_JUNK||sub!=42||
       !M11_Render_ExpandEpxIndexedRGBA(indexed,320,200,base,640*4)||
       !M11_Dm1ModernProgressiveCompose(view,indexed,rgba,1280*800*4))return 0;
    {
        const uint8_t *bg=rgba+4*(y*4*1280+x*4);
        unsigned overlap=0,either=0,cyan=0,white=0,blue=0;
        for(int j=0;j<64;j++)for(int i=0;i<64;i++){
            const uint8_t *dst=bg+4*(j*1280+i);
            int native=indexed[(y+j/4)*320+x+i/4]!=12;
            int mesh=memcmp(bg,dst,3)!=0;
            overlap+=native&&mesh;
            either+=native||mesh;
            cyan+=dst[1]>dst[0]+45&&dst[2]>dst[0]+45&&j<32;
            white+=dst[0]>150&&dst[1]>150&&dst[2]>150&&i<32;
            blue+=dst[2]>dst[1]+50&&i>=32;
        }
        if(!either||100*overlap<80*either||cyan<450||white<300||blue<300)return 0;
        printf("PC34 Blue Box 132 mask %u/%u cyan %u white %u blue %u\n",
               overlap,either,cyan,white,blue);
    }
    /* G046 icon 139. The PC34 Choker occupies only columns 3..12
     * and rows 1..5. Keep a visible opening above the gem. */
    champ->inventory[slot]=0x2807;
    M11_GameView_Draw(view,indexed,320,200);
    if(!M11_GameView_Dm1ModernInventoryIcon(view,indexed,slot,&x,&y,&type,&sub)||
       type!=THING_TYPE_JUNK||sub!=48||
       !M11_Render_ExpandEpxIndexedRGBA(indexed,320,200,base,640*4)||
       !M11_Dm1ModernProgressiveCompose(view,indexed,rgba,1280*800*4))return 0;
    {
        const uint8_t *bg=rgba+4*(y*4*1280+x*4);
        unsigned blue=0,bar[2]={0},overlap=0,either=0,gap=0;
        for(int j=0;j<64;j++)for(int i=0;i<64;i++){
            const uint8_t *dst=bg+4*(j*1280+i);
            int native=indexed[(y+j/4)*320+x+i/4]!=12;
            int mesh=memcmp(bg,dst,3)!=0;
            if(mesh&&(i<12||i>=52||j<4||j>=24))return 0;
            overlap+=native&&mesh;
            either+=native||mesh;
            if(!mesh&&i>=24&&i<44&&j>=12&&j<16)gap++;
            if(dst[2]>dst[0]+30&&j>=14&&i>=26&&i<38)blue++;
            if(dst[0]>=140&&j>=14&&(i<27||i>=37))bar[i>=37]++;
        }
        if(!either||100*overlap<62*either||gap<10||blue<50||bar[0]<10||bar[1]<10)return 0;
        printf("PC34 Choker 139 mask %u/%u, blue %u, fittings %u/%u\n",
               overlap,either,blue,bar[0],bar[1]);
    }
    /* Each G522 armour row keeps its own native inventory slot receipt. */
    static const unsigned jerkinTypes[]={16};
    for(unsigned n=0;n<sizeof(jerkinTypes)/sizeof(jerkinTypes[0]);n++){
        unsigned short jerkin=THING_NONE;
        for(int i=0;i<view->world.things->armourCount;i++)
            if(view->world.things->armours[i].type==jerkinTypes[n]){
                jerkin=(unsigned short)((THING_TYPE_ARMOUR<<10)|i);break;
            }
        if(jerkin==THING_NONE)return 0;
        champ->inventory[slot]=jerkin;
        M11_GameView_Draw(view,indexed,320,200);
        if(!M11_GameView_Dm1ModernInventoryIcon(view,indexed,slot,&x,&y,&type,&sub)||
           type!=THING_TYPE_ARMOUR||sub!=jerkinTypes[n]||
           !M11_Render_ExpandEpxIndexedRGBA(indexed,320,200,base,640*4)||
           !M11_Dm1ModernProgressiveCompose(view,indexed,rgba,1280*800*4))return 0;
        int changed=0;
        for(int j=0;j<800;j++)for(int i=0;i<1280;i++){
            const uint8_t *dst=rgba+(j*1280+i)*4;
            if(!memcmp(dst,base+(j/2*640+i/2)*4,4))continue;
            if(i/4<x||i/4>=x+16||j/4<y||j/4>=y+16||dst[3]!=255)return 0;
            changed++;
        }
        if(changed<128)return 0;
    }
    printf("PC34 G522 leather jerkin inventory verified\n");
    /* G519 cuirasses must point their shoulders upward in the slot.
     * The central neckline remains open between the two shoulders. */
    static const unsigned plateTypes[]={39,44,49};
    for(unsigned n=0;n<sizeof(plateTypes)/sizeof(plateTypes[0]);n++){
        unsigned short plate=THING_NONE;
        for(int i=0;i<view->world.things->armourCount;i++)
            if(view->world.things->armours[i].type==plateTypes[n]){
                plate=(unsigned short)((THING_TYPE_ARMOUR<<10)|i);break;
            }
        if(plate==THING_NONE)return 0;
        champ->inventory[slot]=plate;
        M11_GameView_Draw(view,indexed,320,200);
        if(!M11_GameView_Dm1ModernInventoryIcon(view,indexed,slot,&x,&y,&type,&sub)||
           type!=THING_TYPE_ARMOUR||sub!=plateTypes[n]||
           !M11_Dm1ModernProgressiveCompose(view,indexed,rgba,1280*800*4))return 0;
        const uint8_t *bg=rgba+4*((y*4)*1280+x*4);
        const uint8_t *left=rgba+4*((y*4+6)*1280+x*4+20);
        const uint8_t *neck=rgba+4*((y*4+6)*1280+x*4+32);
        const uint8_t *right=rgba+4*((y*4+6)*1280+x*4+44);
        if(!memcmp(left,bg,3)||memcmp(neck,bg,3)||!memcmp(right,bg,3))return 0;
    }
    printf("PC34 G519 plate inventory orientation verified\n");
    /* Each G555 leg is fitted separately so both feet sit at the same
     * height. The gap between the legs remains the slot background. */
    static const unsigned greaveTypes[]={41,46,51};
    for(unsigned n=0;n<sizeof(greaveTypes)/sizeof(greaveTypes[0]);n++){
        unsigned short greave=THING_NONE;
        for(int i=0;i<view->world.things->armourCount;i++)
            if(view->world.things->armours[i].type==greaveTypes[n]){
                greave=(unsigned short)((THING_TYPE_ARMOUR<<10)|i);break;
            }
        if(greave==THING_NONE)return 0;
        champ->inventory[slot]=greave;
        M11_GameView_Draw(view,indexed,320,200);
        if(!M11_GameView_Dm1ModernInventoryIcon(view,indexed,slot,&x,&y,&type,&sub)||
           type!=THING_TYPE_ARMOUR||sub!=greaveTypes[n]||
           !M11_Render_ExpandEpxIndexedRGBA(indexed,320,200,base,640*4)||
           !M11_Dm1ModernProgressiveCompose(view,indexed,rgba,1280*800*4))return 0;
        const uint8_t *bg=rgba+4*((y*4)*1280+x*4);
        const uint8_t *left=bg+4*(10*1280+(sub==41?20:14));
        const uint8_t *gap=bg+4*(10*1280+32);
        const uint8_t *right=bg+4*(10*1280+(sub==41?44:48));
        if(sub==41){
            unsigned overlap=0,either=0,changed=0;
            for(int j=0;j<64;j++)for(int i=0;i<64;i++){
                const uint8_t *dst=bg+4*(j*1280+i);
                int native=indexed[(y+j/4)*320+x+i/4]!=12;
                int mesh=memcmp(bg,dst,3)!=0;
                overlap+=native&&mesh;
                either+=native||mesh;
                changed+=memcmp(dst,base+4*((2*y+j/2)*640+2*x+i/2),4)!=0;
            }
            if(changed<1000||!either||100*overlap<65*either)return 0;
            printf("PC34 Foot Plate 116 mask %u/%u, changed %u\n",overlap,either,changed);
        }
        if(!memcmp(left,bg,3)||memcmp(gap,bg,3)||!memcmp(right,bg,3))return 0;
    }
    printf("PC34 G555 greave inventory alignment verified\n");
    /* Each C06 G508 variant has its own source icon but shares the
     * helmet geometry. A live inventory slot must retain its bounds. */
    static const unsigned helmetTypes[]={25,26,27,36};
    for(unsigned n=0;n<sizeof(helmetTypes)/sizeof(helmetTypes[0]);n++){
        unsigned short helmet=THING_NONE;
        for(int i=0;i<view->world.things->armourCount;i++)
            if(view->world.things->armours[i].type==helmetTypes[n]){
                helmet=(unsigned short)((THING_TYPE_ARMOUR<<10)|i);break;
            }
        if(helmet==THING_NONE)return 0;
        champ->inventory[slot]=helmet;
        M11_GameView_Draw(view,indexed,320,200);
        if(!M11_GameView_Dm1ModernInventoryIcon(view,indexed,slot,&x,&y,&type,&sub)||
           type!=THING_TYPE_ARMOUR||sub!=helmetTypes[n]||
           !M11_Render_ExpandEpxIndexedRGBA(indexed,320,200,base,640*4)||
           !M11_Dm1ModernProgressiveCompose(view,indexed,rgba,1280*800*4))return 0;
        int helmetChanged=0;
        for(int j=0;j<800;j++)for(int i=0;i<1280;i++){
            const uint8_t *dst=rgba+(j*1280+i)*4;
            if(!memcmp(dst,base+(j/2*640+i/2)*4,4))continue;
            if(i/4<x||i/4>=x+16||j/4<y||j/4>=y+16||dst[3]!=255)return 0;
            helmetChanged++;
        }
        if(helmetChanged<128)return 0;
    }
    champ->inventory[slot]=apple;
    /* The same apple in C507 uses its own hand rectangle. Weapons keep
     * source icons even when the inventory slot receipt is complete. */
    champ->inventory[slot]=THING_NONE;
    champ->inventory[CHAMPION_SLOT_HAND_LEFT]=apple;
    M11_GameView_Draw(view,indexed,320,200);
    if(!M11_GameView_Dm1ModernInventoryIcon(view,indexed,CHAMPION_SLOT_HAND_LEFT,
          &x,&y,&type,&sub)||x!=6||y!=86||sub!=29||
       !M11_Dm1ModernProgressiveCompose(view,indexed,rgba,1280*800*4))return 0;
    champ->inventory[CHAMPION_SLOT_HAND_LEFT]=THING_TYPE_WEAPON<<10;
    M11_GameView_Draw(view,indexed,320,200);
    if(M11_Dm1ModernProgressiveCompose(view,indexed,rgba,1280*800*4))return 0;
    champ->inventory[CHAMPION_SLOT_HAND_LEFT]=THING_NONE;
    champ->inventory[slot]=apple;
    view->presentationMode=M12_PRESENTATION_V1_ORIGINAL;
    M11_GameView_Draw(view,indexed,320,200);
    if(M11_GameView_Dm1ModernInventoryIcon(view,indexed,slot,&x,&y,&type,&sub)||
       M11_Dm1ModernProgressiveCompose(view,indexed,rgba,1280*800*4))return 0;
    view->presentationMode=M12_PRESENTATION_V22_MODERN;
    if(M11_Dm1ModernProgressiveCompose(view,indexed,rgba,1280*800*4))return 0;
    printf("PC34 C520 apple mesh changed %d samples inside slot only\n",changed);
    return 1;
}

/* The first PC34 chest holds a drumstick, corn, cheese, two loaves,
 * a magical box, a scroll and an empty flask (0x2003, G579). */
static int chest_check(M11_GameViewState *view,uint8_t *indexed,uint8_t *rgba)
{
    static uint8_t base[640*400*4];
    struct ChampionState_Compat *champ=&view->world.party.champions[0];
    const unsigned short chest=THING_TYPE_CONTAINER<<10;
    const unsigned food[5]={35,30,32,31,31};
    int left[8],top[8],x,y,w,h;
    unsigned type,sub;
    champ->inventory[CHAMPION_SLOT_BACKPACK_1]=THING_NONE;
    champ->inventory[CHAMPION_SLOT_ACTION_HAND]=chest;
    if(!DM1_V1_M11Runtime_OpenActionHandChestPc34Compat(view))return 0;
    M11_GameView_Draw(view,indexed,320,200);
    for(int i=0;i<5;i++){
        if(!M11_GameView_GetV1ChestSlotBoxZone(i,&x,&y,&w,&h)||w!=16||h!=16||
           !M11_GameView_Dm1ModernSlotBoxIcon(view,indexed,38+i,&left[i],&top[i],&type,&sub)||
           left[i]!=x||top[i]!=33+y||type!=THING_TYPE_JUNK||sub!=food[i])return 0;
    }
    if(view->v1OpenChestSlots[5]!=0x28ec||
       !M11_GameView_GetV1ChestSlotBoxZone(5,&x,&y,&w,&h)||w!=16||h!=16||
       !M11_GameView_Dm1ModernSlotBoxIcon(view,indexed,43,&left[7],&top[7],&type,&sub)||
       left[7]!=x||top[7]!=33+y||type!=THING_TYPE_JUNK||sub!=42)return 0;
    if(!M11_GameView_GetV1ChestSlotBoxZone(6,&x,&y,&w,&h)||w!=16||h!=16||
       !M11_GameView_Dm1ModernSlotBoxIcon(view,indexed,44,&left[5],&top[5],&type,&sub)||
       left[5]!=x||top[5]!=33+y||type!=THING_TYPE_SCROLL||sub!=0)return 0;
    if(view->v1OpenChestSlots[7]!=0x2003||
       !M11_GameView_GetV1ChestSlotBoxZone(7,&x,&y,&w,&h)||w!=16||h!=16||
       !M11_GameView_Dm1ModernSlotBoxIcon(view,indexed,45,&left[6],&top[6],&type,&sub)||
       left[6]!=x||top[6]!=33+y||type!=THING_TYPE_POTION||sub!=20)return 0;
    for(int overlay=0;overlay<2;overlay++){
        unsigned mask=0;
        if(overlay)indexed[top[0]*320+left[0]]^=1;
        if(!M11_Render_ExpandEpxIndexedRGBA(indexed,320,200,base,640*4)||
           !M11_Dm1ModernProgressiveCompose(view,indexed,rgba,1280*800*4))return 0;
        for(int j=0;j<800;j++)for(int i=0;i<1280;i++){
            if(!memcmp(rgba+(j*1280+i)*4,base+(j/2*640+i/2)*4,4))continue;
            int k=0;
            while(k<8&&(i/4<left[k]||i/4>=left[k]+16||j/4<top[k]||j/4>=top[k]+16))k++;
            if(k==8)return 0;
            mask|=1u<<k;
        }
        if(mask!=(overlay?254u:255u))return 0;
    }
    indexed[top[0]*320+left[0]]^=1;
    carry(view,left[0],top[0],chest);
    if(M11_GameView_Dm1ModernSlotBoxIcon(view,indexed,38,&x,&y,&type,&sub))return 0;
    carry_nothing(view);
    unsigned short saved=view->v1OpenChestSlots[0];
    view->v1OpenChestSlots[0]=THING_NONE;
    if(M11_GameView_Dm1ModernSlotBoxIcon(view,indexed,38,&x,&y,&type,&sub)||
       !M11_GameView_Dm1ModernSlotBoxIcon(view,indexed,39,&x,&y,&type,&sub))return 0;
    view->v1OpenChestSlots[0]=saved;
    view->v1OpenChestOpenedByEye=1;
    if(M11_GameView_Dm1ModernSlotBoxIcon(view,indexed,38,&x,&y,&type,&sub))return 0;
    view->v1OpenChestOpenedByEye=0;
    view->v1OpenChestSlotsOwner=THING_NONE;
    if(M11_GameView_Dm1ModernSlotBoxIcon(view,indexed,38,&x,&y,&type,&sub))return 0;
    view->v1OpenChestSlotsOwner=chest;
    DM1_V1_M11Runtime_CloseOpenChestPc34Compat(view);
    if(M11_GameView_Dm1ModernSlotBoxIcon(view,indexed,38,&x,&y,&type,&sub))return 0;
    puts("PC34 C537-C544 verified five food meshes, blue box, scroll, empty flask, holes and overlay exclusions");
    return 1;
}

/* F0124 draws G091, G087, mirrored G087, then F0110 item 453.
 * Replay their keyed footprints independently for the open first door. */
static int open_mummy_frame(M11_GameViewState *view,const uint8_t *indexed,
                            const uint8_t *rgba,int fixed)
{
    static uint8_t expected[224*136],actual[224*136];
    const DM1_WallFrame *button=dm1_v1_viewport_get_native_pc34_door_button_frame(
        1,DM1_VIEW_DOOR_BUTTON_D1C);
    if(!button || !M11_GameView_CopyDm1ModernProgressiveOpenDoorFrame(
        view,actual,sizeof(actual)))return 0;
    memset(expected,0,sizeof(expected));
    const int blits[][5]={{91,61,12,102,4},{87,44,13,25,94},{87,155,13,25,94},
                          {453,button->left_x,button->top_y,8,9}};
    for(int part=0;part<4;part++){
        const int *b=blits[part];
        const M11_AssetSlot *slot=M11_AssetLoader_Load(&view->assetLoader,b[0]);
        if(!slot || !slot->pixels || slot->width!=b[3] || slot->height!=b[4])return 0;
        for(int y=0;y<b[4];y++)for(int x=0;x<b[3];x++){
            unsigned pixel=slot->pixels[y*b[3]+(part==2?b[3]-1-x:x)];
            if(pixel!=10)expected[(y+b[2])*224+x+b[1]]=(part==3?32u:16u)|pixel;
        }
    }
    unsigned lit=0,key=0,mask=0,keys=0,red=0;
    for(int y=0;y<136;y++)for(int x=0;x<224;x++){
        unsigned at=y*224+x;
        if(expected[at]!=actual[at])return 0;
        if(!actual[at])continue;
        if((16u|(actual[at]&15u))!=indexed[(y+33)*320+x])return 0;
        const uint8_t *p=rgba+(((y+33)*4+2)*1280+x*4+2)*4;
        if(actual[at]>=32u){++keys;key+=p[0]>p[1]+40;}
        else{++mask;lit+=p[0]>75;red+=p[0];}
    }
    printf("PC34 open frame pixels=%u button=%u lit=%u red=%u\n",mask,keys,lit,key);
    if(mask!=4904 || keys!=72)return 0;
    return fixed ? lit>3000 && key>=4 : red/mask>2 && red/mask<32;
}

/* Mirror the main loop's source command polling between input events.
 * A queued mouse-up after equipping the torch otherwise delays the next
 * V1 turn by one command, changing the party's map entry tick. */
static int poll_pointer_commands(M11_GameViewState *s)
{
    if(!M11_GameView_UsesDm1SourceCommandQueue(s))return 1;
    for(int guard=0;guard<64 && s->dm1V1MovementPipeline.commandQueue.count;guard++)
        (void)M11_GameView_PollDm1SourceCommands(s);
    return !s->dm1V1MovementPipeline.commandQueue.count;
}

static int pointer_click(M11_GameViewState *s,uint8_t *frame,int x,int y,int button)
{
    M11_GameView_Draw(s,frame,320,200);
    int result=M11_GameView_HandlePointerButton(s,x,y,button);
    if(!poll_pointer_commands(s))return 0;
    M11_GameView_HandlePointerButtonRelease(s,x,y,button);
    return poll_pointer_commands(s) && result!=M11_GAME_INPUT_IGNORED;
}

static int modern_test_setting(const char *name,const char *value)
{
#ifdef _WIN32
    return !_putenv_s(name,value?value:"");
#else
    return value?!setenv(name,value,1):!unsetenv(name);
#endif
}

/* The G551 and G555 wall comparisons check exact geometry ownership.
 * Nearby armour changes which wall samples enter the DOF filter
 * even when its own color is rejected. Disable only that filter during
 * the two compared draws and restore the caller's setting after each. */
static int wall_compose(const M11_GameViewState *s,const uint8_t *indexed,
    uint8_t *rgba,size_t size,uint64_t *creatures,uint64_t *items,int compareWall)
{
    const char *name="FIRESTAFF_DM1_MODERN_DOF";
    if(!compareWall)return M11_Dm1ModernProgressiveComposeWithObjects(
        s,indexed,rgba,size,creatures,items);
    const char *setting=getenv(name);
    char *saved=setting?strdup(setting):NULL;
    if((setting && !saved) || !modern_test_setting(name,"0")){
        free(saved);
        return 0;
    }
    int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,size,creatures,items);
    int restored=modern_test_setting(name,saved);
    free(saved);
    return ok && restored;
}

/* Absolute color and silhouette probes were measured in the atrium
 * without F0337. Restore the default cellar for source lighting checks. */
static int fixed_room_light(int fixed)
{
    return modern_test_setting("FIRESTAFF_DM1_MODERN_SOURCE_ROOM_LIGHT",fixed?"test-atrium":NULL);
}

/* Original D3C G498 behind the D2C teleporter. Keep F0115 and F0113
 * writes on the source layer as the field changes over the chest. */
static int puddle_chest_check(M11_GameViewState *s,uint8_t *indexed,Dm1ModernScene *pond)
{
    static uint8_t owner[224*136],item[224*136],combined[224*136];
    uint8_t palette6[256][3],palette[256][3];
    struct RngState_Compat rng=s->world.masterRng;
    s->world.masterRng.seed=0xf1a5u; /* Fresh PC34 startup phase. */
    s->world.party.mapIndex=s->world.newPartyMapIndex=s->world.partyMapIndex=1;
    s->world.party.mapX=24;s->world.party.mapY=29;s->world.party.direction=1;
    const struct DungeonMapDesc_Compat *map=&s->world.dungeon->maps[1];
    uint8_t *tile=s->world.dungeon->tiles[1].squareData+26*map->height+29;
    if(!dm1_v1_field_square_is_visible_open_pc34(*tile) ||
       !dm1_viewport_3d_build_pc34_indexed_palette_for_map(M11_GameView_GetDungeonPaletteIndex(s),
           map,palette6) || M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK ||
       !M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
    for(int phase=0;phase<2;phase++){
        M11_GameView_Draw(s,indexed,320,200);
        M11_Dm1FloorItemHostPresentationReceipt r;
        M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
        if(r.graphicsId!=498 || r.sourceThing!=0x240a || r.sourceMapX!=27 || r.sourceMapY!=29 ||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(s,owner,sizeof(owner)) ||
           !M11_GameView_CopyDm1ModernProgressiveItemOwners(s,item,sizeof(item)) ||
           !M11_GameView_CopyDm1ModernItemFieldOwners(s,combined,sizeof(combined)))return 0;
        int chest=0,field=0,last[2]={0};
        for(int i=0;i<224*136;i++)if(combined[i]){
            if(owner[i])return 0;
            if(item[i]){
                if(combined[i]!=1 || item[i]!=1)return 0;
                chest++;last[0]=i;
            }else{
                if((combined[i]!=20 && combined[i]!=30) ||
                   indexed[(i/224+33)*320+i%224]!=combined[i])return 0;
                field++;last[1]=i;
            }
        }
        /* The shimmer follows the random numbers, the writes do not. */
        static uint8_t earlier[224*136];
        if(chest+field!=159 || field<4 || field>30 ||
           (phase && !memcmp(earlier,combined,sizeof(earlier))))return 0;
        memcpy(earlier,combined,sizeof(earlier));
        memset(pond,0,sizeof(*pond));
        memset(pond->sourceClass,1,sizeof(pond->sourceClass));
        pond->sourceSurfaceOwner=owner;pond->sourceSurfaceOwnerStride=224;
        M11_Dm1ModernBindPuddle(s,pond,indexed,1,0);
        if(!pond->sourcePuddle)return 0;
        for(int j=0;j<2;j++){
            int at=(last[j]/224+33)*320+last[j]%224;
            indexed[at]^=1;
            M11_Dm1ModernBindPuddle(s,pond,indexed,1,0);
            indexed[at]^=1;
            if(pond->sourcePuddle)return 0;
        }
        uint8_t original=*tile;
        *tile&=~DM1_FIELD_TELEPORTER_VISIBLE_MASK_PC34;
        M11_Dm1ModernBindPuddle(s,pond,indexed,1,0);
        *tile=original;
        if(pond->sourcePuddle)return 0;
        memcpy(M11_Render_GetFramebuffer(),indexed,320*200);
        if(!M11_MainLoop_TestPresentDm1ModernGameFrame(s,160,100))return 0;
        int w,h;
        const uint8_t *canvas=M11_Render_GetPresentedRGBA(&w,&h);
        if(!canvas || w!=1280 || h!=800)return 0;
        for(int k=0;k<224*136;k++)if(combined[k]){
            int x=k%224,y=k/224;
            for(int j=0;j<4;j++)for(int i=0;i<4;i++){
                unsigned color=expected_source(indexed,owner,x,y,i/2,j/2);
                int at=(((y+33)*4+j)*w+x*4+i)*4;
                if(memcmp(canvas+at,palette[color],3))return 0;
            }
        }
        printf("PC34 G438 phase %d G498 %d G076 %d\n",phase,chest,field);
    }
    s->world.masterRng=rng;
    s->world.masterRng.seed=0xf1a5u; /* Fresh PC34 startup phase. */
    s->world.party.mapIndex=s->world.newPartyMapIndex=s->world.partyMapIndex=0;
    return 1;
}

/* Controlled map 1 cameras before portal 3 and after portal 4. F0113
 * draws portal 3 head-on and at the left edge respectively. Suppress
 * just its visibility bit for a reference of the actual room beneath. */
static int field_check(M11_GameViewState *s,uint8_t *indexed,uint8_t *rgba)
{
    static uint8_t plain[320*200],reference[224*136],owner[224*136];
    static uint8_t covered[224*136],previous[224*136];
    uint8_t palette6[256][3],palette[256][3];
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    s->world.party.mapIndex=s->world.newPartyMapIndex=1;
    s->world.party.mapX=29;s->world.party.direction=1;
    int stride=s->world.dungeon->maps[1].height;
    uint8_t *tile=s->world.dungeon->tiles[1].squareData+30*stride+3;
    uint8_t square=*tile;
    if((square>>5)!=DUNGEON_ELEMENT_TELEPORTER ||
       !dm1_v1_field_square_is_visible_open_pc34(square) ||
       !dm1_viewport_3d_build_pc34_indexed_palette_for_map(
            M11_GameView_GetDungeonPaletteIndex(s),&s->world.dungeon->maps[1],palette6) ||
       M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK ||
       !M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
    M11_Dm1ModernProgressiveResetTemporal();
    for(int side=0;side<2;side++){
        s->world.party.mapY=3+side;
        if(side && M11_GameView_CopyDm1ModernFieldBackground(s,covered,sizeof(covered)))return 0;
        *tile=(uint8_t)(square&~DM1_FIELD_TELEPORTER_VISIBLE_MASK_PC34);
        M11_GameView_Draw(s,plain,320,200);
        *tile=square;
        if(M11_GameView_CopyDm1ModernFieldBackground(s,covered,sizeof(covered)) ||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(s,reference,sizeof(reference)))return 0;
        for(int phase=0;phase<2;phase++){
            M11_GameView_Draw(s,indexed,320,200);
            if(!M11_GameView_CopyDm1ModernFieldBackground(s,covered,sizeof(covered)) ||
               !M11_GameView_CopyDm1ModernProgressiveOwnership(s,owner,sizeof(owner)))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            int before=presentSuccess;
#endif
            memcpy(M11_Render_GetFramebuffer(),indexed,320*200);
            if(!M11_MainLoop_TestPresentDm1ModernGameFrame(s,160,100))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
               (presentSuccess!=before+1 || observedCut!=!phase))return 0;
#endif
            int w,h,count=0,changed=0;
            const uint8_t *canvas=M11_Render_GetPresentedRGBA(&w,&h);
            if(!canvas || w!=1280 || h!=800)return 0;
            for(int y=0;y<136;y++)for(int x=0;x<224;x++){
                int k=y*224+x,src=(y+33)*320+x;
                int field=plain[src]!=indexed[src];
                if(field){
                    if(!reference[k] || owner[k] ||
                       covered[k]!=((reference[k]<<4)|(plain[src]&15)))return 0;
                    for(int j=0;j<4;j++)for(int i=0;i<4;i++){
                        unsigned color=expected_source(indexed,owner,x,y,i/2,j/2);
                        int at=(((y+33)*4+j)*w+x*4+i)*4;
                        if(memcmp(canvas+at,palette[color],3))return 0;
                    }
                    count++;
                }else if(covered[k] || owner[k]!=reference[k])return 0;
                if(phase){
                    changed+=previous[k]!=covered[k];
                    if(!previous[k] && !field && !getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")){
                        /* No shimmer phase may relight an adjacent room texel. */
                        for(int j=0;j<4;j++){
                            int at=(((y+33)*4+j)*w+x*4)*4;
                            if(memcmp(canvas+at,rgba+at,16))return 0;
                        }
                    }
                }
            }
            printf("PC34 F0113 side=%d phase=%d pixels=%d changes=%d\n",side,phase,count,changed);
            if(count<(side?250:1400) || (phase && changed<count))return 0;
            memcpy(previous,covered,sizeof(previous));
            memcpy(rgba,canvas,1280*800*4);
        }
    }
    return 1;
}

/* Synthetic placements of the real PC34 group 3. Reproduce the turn
 * beside portal 3, then put the group inside the field to verify that
 * overlapping F0113/F0115 pixels retain the native foreground. */
static int mixed_field_check(M11_GameViewState *s,uint8_t *indexed,uint8_t *rgba)
{
    static uint8_t plain[320*200],reference[224*136],owner[224*136];
    uint8_t palette[256][3];
    struct DungeonThings_Compat *things=s->world.things;
    uint8_t *portal=&s->world.dungeon->tiles[1].squareData[
        30*s->world.dungeon->maps[1].height+3];
    uint16_t firstLight[2][45][32];
    int oldX=27,oldY=2;
    if(!M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
    for(int pose=0;pose<5;pose++){
        int groupX=pose>=3?30:29,groupY=pose<2?4:3;
        int direction=pose==0||pose==4?3:pose==1?1:0;
        if(groupX!=oldX || groupY!=oldY){
            if(!F0515_DUNGEON_UnlinkThingFromList_Compat(s->world.dungeon,things,
                   0x1003,THING_ENDOFLIST,1,oldX,oldY) ||
               !F0514_DUNGEON_LinkThingToList_Compat(s->world.dungeon,things,
                   0x1003,THING_ENDOFLIST,1,groupX,groupY))return 0;
            oldX=groupX;oldY=groupY;
        }
        if(!dm1_v1_dungeon_set_group_directions_f0148_pc34(things,s->world.creatureAI,
               s->world.creatureAICount,s->world.partyMapIndex,1,3,direction))return 0;
        s->world.party.mapY=pose==4?3:2;
        s->world.party.direction=pose==4?1:2;
        uint8_t saved=*portal;
        *portal=(uint8_t)(saved&~DM1_FIELD_TELEPORTER_VISIBLE_MASK_PC34);
        M11_GameView_Draw(s,plain,320,200);
        *portal=saved;
        if(!M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,reference,sizeof(reference)))return 0;
        M11_GameView_Draw(s,indexed,320,200);
        M11_Dm1CreatureHostPresentationReceipt r={0};
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&r);
        uint64_t creatures=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        if(!r.valid || r.groupThing!=0x1003 || r.graphicsId!=(pose<2?821:613) ||
           r.mirrored!=(pose==1) ||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(s,owner,sizeof(owner)) ||
           !M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,
               &creatures,&items) || creatures!=(uint64_t)(pose<3) || items)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") && presentSuccess!=before+1)return 0;
#endif
        int field=0,overlap=0;
        for(int y=0;y<136;y++)for(int x=0;x<224;x++){
            int k=y*224+x,src=(y+33)*320+x;
            if(plain[src]==indexed[src])continue;
            if(owner[k])return 0;
            field++;overlap+=reference[k]!=0;
            for(int j=0;j<4;j++)for(int i=0;i<4;i++){
                unsigned color=expected_source(indexed,owner,x,y,i/2,j/2);
                int at=(((y+33)*4+j)*1280+x*4+i)*4;
                if(memcmp(rgba+at,palette[color],3))return 0;
            }
        }
        printf("PC34 mixed G%d field=%d overlap=%d mesh=%u\n",
               r.graphicsId,field,overlap,(unsigned)creatures);
        if(field<150 || (pose<4?overlap!=0:overlap==0) ||
           M11_GameView_GetDm1CreatureDrawCount()!=(pose!=3))return 0;
        if(pose<2){
            /* G821 reaches right, then left. F0337 and the cellar HDRI
             * dim the bandages, so compare both poses at the same pixel.
             * Keep the field out of both windows and verify the original
             * F0115 silhouette independently of the rendered mesh. */
            for(int side=0;side<2;side++){
                int source=0,reach=0,opposite=0;
                for(int y=0;y<45;y++)for(int x=0;x<32;x++){
                    int px=388+88*side+x,py=194+y;
                    int at=(py/4+33)*320+px/4;
                    if(indexed[at]!=plain[at])return 0;
                    source+=reference[py/4*224+px/4]!=0;
                    const uint8_t *rgb=rgba+((py+132)*1280+px)*4;
                    int light=rgb[0]+rgb[1]+rgb[2];
                    if(!pose)firstLight[side][y][x]=(uint16_t)light;
                    else{
                        int delta=light-firstLight[side][y][x];
                        if(side)delta=-delta;
                        /* More than two code values per channel on average. */
                        reach += delta > 6;
                        opposite += delta < -6;
                    }
                }
                if(source!=(side==pose?32:744))return 0;
                if(pose){
                    printf("PC34 G821 side=%d reach=%d opposite=%d\n",side,reach,opposite);
                    if(reach<100 || opposite>20)return 0;
                }
            }
        }
    }
    /* Controlled return through portal 4. Group 3 faces away in D1C,
     * portal 3 is in D1R, portal 4 is in D3R2 and TextString 28 is
     * on the D2R wall. Preserve every final F0113 and F0107 pixel. */
    if(!F0515_DUNGEON_UnlinkThingFromList_Compat(s->world.dungeon,things,
           0x1003,THING_ENDOFLIST,1,oldX,oldY) ||
       !F0514_DUNGEON_LinkThingToList_Compat(s->world.dungeon,things,
           0x1003,THING_ENDOFLIST,1,29,3) ||
       !dm1_v1_dungeon_set_group_directions_f0148_pc34(things,s->world.creatureAI,
           s->world.creatureAICount,s->world.partyMapIndex,1,3,0))return 0;
    s->world.party.mapY=4;s->world.party.direction=0;
    M11_GameView_Draw(s,indexed,320,200);
    M11_Dm1CreatureHostPresentationReceipt rear={0};
    M11_GameView_GetDm1CreatureHostPresentationReceipt(&rear);
    static uint8_t marks[224*136*4],shimmer[224*136];
    unsigned count=0;
    uint64_t creatures=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    int before=presentSuccess;
#endif
    if(!rear.valid || rear.groupThing!=0x1003 || rear.graphicsId!=615 ||
       !M11_GameView_CopyDm1ModernProgressiveOwnership(s,owner,sizeof(owner)) ||
       !M11_GameView_CopyDm1ModernWallOrnamentsRgba(s,marks,sizeof(marks),&count) ||
       count!=29 || !M11_GameView_CopyDm1ModernFieldBackground(s,shimmer,sizeof(shimmer)) ||
       !M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,
           &creatures,&items) || creatures!=1 || items)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") && presentSuccess!=before+1)return 0;
#endif
    int inscription=-1,field=0;
    for(int y=0;y<136;y++)for(int x=0;x<224;x++){
        int k=y*224+x;
        if(!marks[k*4+3] && !shimmer[k])continue;
        if(owner[k] || (marks[k*4+3] && shimmer[k]))return 0;
        if(shimmer[k])field++;
        else inscription=(y+33)*320+x;
        for(int j=0;j<4;j++)for(int i=0;i<4;i++){
            int at=(((y+33)*4+j)*1280+x*4+i)*4;
            if(memcmp(rgba+at,palette[expected_source(indexed,owner,x,y,i/2,j/2)],3))return 0;
        }
    }
    printf("PC34 G615 return field=%d inscription=%u\n",field,count);
    if(inscription<0 || field<150)return 0;
    /* A stale index in the inscription invalidates the combined mesh. */
    indexed[inscription]^=1;
    int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,
        &creatures,&items);
    indexed[inscription]^=1;
    return ok && !creatures && !items;
}

/* Controlled camera only. Map 7's original Ghost 66 moves onto portal
 * 93 through the normal tick pipeline. Suppress only the visibility bit
 * for a reference of the F0115 silhouette before each F0113 pass. */
static int moving_field_check(M11_GameViewState *s,uint8_t *indexed)
{
    static uint8_t plain[320*200],reference[224*136],owner[224*136];
    static uint8_t actor[224*136],field[224*136];
    uint8_t palette6[256][3],palette[256][3];
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    s->world.party.mapIndex=s->world.newPartyMapIndex=7;
    s->world.party.mapX=12;s->world.party.mapY=22;s->world.party.direction=1;
    int stride=s->world.dungeon->maps[7].height;
    uint8_t *tile=s->world.dungeon->tiles[7].squareData+14*stride+22;
    uint8_t square=*tile;
    if((square>>5)!=DUNGEON_ELEMENT_TELEPORTER ||
       !dm1_v1_field_square_is_visible_open_pc34(square))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    int mirrored=-1;
#endif
    M11_Dm1ModernProgressiveResetTemporal();
    for(int tick=0;tick<=17;tick++){
        if(tick==1 || tick==16){
            if(M11_GameView_HandleInput(s,tick==1?M12_MENU_INPUT_UP:M12_MENU_INPUT_DOWN)
               ==M11_GAME_INPUT_IGNORED)return 0;
        }else if(tick)M11_GameView_AdvanceIdleTick(s);
        if(tick>3 && tick<16)continue;
        int near=tick>=1 && tick<16,onField=tick>=3;
        if(s->world.party.mapX!=(near?13:12) ||
           !dm1_viewport_3d_build_pc34_indexed_palette_for_map(
                M11_GameView_GetDungeonPaletteIndex(s),&s->world.dungeon->maps[7],palette6) ||
           M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK ||
           !M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
        *tile=(uint8_t)(square&~DM1_FIELD_TELEPORTER_VISIBLE_MASK_PC34);
        M11_GameView_Draw(s,plain,320,200);
        *tile=square;
        if(!M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,reference,sizeof(reference)))return 0;
        M11_GameView_Draw(s,indexed,320,200);
        M11_Dm1CreatureHostPresentationReceipt r={0};
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&r);
        if(!r.valid || r.groupThing!=0x1042 || r.sourceMapX!=(onField?14:15) ||
           r.sourceMapY!=22 || r.graphicsId!=(near?(onField?607:807):(onField?807:806)) ||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(s,owner,sizeof(owner)) ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,actor,sizeof(actor)) ||
           !M11_GameView_CopyDm1ModernFieldBackground(s,field,sizeof(field)))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        memcpy(M11_Render_GetFramebuffer(),indexed,320*200);
        if(!M11_MainLoop_TestPresentDm1ModernGameFrame(s,160,100))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        /* The shimmer must not cut history. Moving the party or the
         * Ghost onto a different source square must cut it. */
        /* The Ghost may flip its picture, which also cuts it. */
        int same=(tick==2 || tick==17) && r.mirrored==mirrored;
        mirrored=r.mirrored;
        if(tick==2 && !same)return 0;
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
           (presentSuccess!=before+1 || observedCut==same ||
            observedPreviousPoses!=same || observedPoseMotion!=same))return 0;
#endif
        int w,h,count=0,overlap=0,mesh=0;
        const uint8_t *canvas=M11_Render_GetPresentedRGBA(&w,&h);
        if(!canvas || w!=1280 || h!=800)return 0;
        for(int y=0;y<136;y++)for(int x=0;x<224;x++){
            int k=y*224+x;
            int covered=(field[k]&M11_DM1_FIELD_CREATURE_UNDERLAY)!=0;
            if((field[k]!=0)+(actor[k]!=0)+(owner[k]!=0)!=1 ||
               (reference[k]!=0)!=(actor[k] || covered))return 0;
            overlap+=covered;
            count+=field[k]!=0;
            for(int j=0;j<4;j++)for(int i=0;i<4;i++){
                const uint8_t *p=canvas+(((y+33)*4+j)*w+x*4+i)*4;
                if(field[k]){
                    unsigned color=expected_source(indexed,owner,x,y,i/2,j/2);
                    if(memcmp(p,palette[color],3))return 0;
                }else if(p[1]>90 && p[1]>2*p[0] && p[1]>2*p[2])mesh++;
            }
        }
        printf("PC34 moving G%d tick=%d field=%d overlap=%d mesh=%d\n",
               r.graphicsId,tick,count,overlap,mesh);
        if(count<(near?1400:600) || !overlap || mesh<100)return 0;
    }
    return 1;
}

/* Controlled map 7 cameras beside portal 93. The original groups and
 * the D3C plate stay in place. From the north, step south to see G607
 * on the left, clear of the portal. From the south, idle while the other
 * Ghosts come up behind the portal. The seed decides where they go. */
static int lateral_field_check(M11_GameViewState *s,uint8_t *indexed,uint8_t *rgba,int right)
{
    static uint8_t owner[224*136],actor[224*136],field[224*136],prior[224*136];
    static uint8_t planes[224*136],marks[224*136],projected[224*136*4];
    static uint8_t order[224*136];
    static const struct { int tick; unsigned n; struct { unsigned group; int graphic,mirrored,x; } draw[3];
                          unsigned hidden[3],wall; } poses[]={
        {  1,1,{{0x1042,607,1,0}},{0}},
        {  3,1,{{0x1042,607,1,80}},{41}},
        {  5,1,{{0x1042,608,1,80}},{49}},
        { 41,2,{{0x103f,806,1,98},{0x1042,607,1,80}},{7,41}},
        { 49,2,{{0x103f,806,1,98},{0x1042,608,0,80}},{5,55}},
        { 53,2,{{0x103f,807,1,91},{0x1042,608,0,80}},{20,33}},
        { 61,2,{{0x103f,807,1,184},{0x1042,607,0,80}},{2,33},135},
        { 69,2,{{0x103f,807,1,184},{0x1042,607,1,80}},{1,32},135},
        {117,3,{{0x1076,806,1,165},{0x103f,807,1,91},{0x1042,607,1,80}},{5,12,37},9},
        {121,3,{{0x1076,807,1,184},{0x103f,807,1,91},{0x1042,608,1,80}},{0,7,40},135},
        {125,3,{{0x1076,807,1,184},{0x103f,807,1,91},{0x1042,607,0,80}},{4,16,32},135},
        {189,3,{{0x103f,807,1,184},{0x1076,807,1,91},{0x1042,608,0,80}},{2,12,48},135},
        {193,3,{{0x103f,807,1,184},{0x1076,807,1,91},{0x1042,608,0,80}},{1,13,46},135}
    };
    const unsigned last=sizeof(poses)/sizeof(poses[0]);
    unsigned pose=right?1:0;
    uint8_t palette6[256][3],palette[256][3];
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    s->world.party.mapIndex=s->world.newPartyMapIndex=7;
    s->world.party.mapX=14;s->world.party.mapY=right?23:20;s->world.party.direction=right?0:2;
    s->world.masterRng.seed=right?269:2;
    for(int tick=1;tick<=(right?poses[last-1].tick:1);tick++){
        if(right)M11_GameView_AdvanceIdleTick(s);
        else if(M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)==M11_GAME_INPUT_IGNORED)return 0;
        /* Preserve the native draw cadence and its F0113 random calls. */
        if(tick>11 && (tick-1)%4)continue;
        if(!dm1_viewport_3d_build_pc34_indexed_palette_for_map(
                M11_GameView_GetDungeonPaletteIndex(s),&s->world.dungeon->maps[7],palette6) ||
           M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK ||
           !M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
        M11_GameView_Draw(s,indexed,320,200);
        if(pose==last || tick!=poses[pose].tick)continue;
        const unsigned n=poses[pose].n;
        uint64_t meshes=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        if(M11_GameView_GetDm1CreatureDrawCount()!=n ||
           !M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&items) ||
           items || meshes!=((1u<<n)-1u))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") && presentSuccess!=before+1)return 0;
#endif
        if(!M11_GameView_CopyDm1ModernProgressiveOwnership(s,owner,sizeof(owner)) ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,actor,sizeof(actor)) ||
           !M11_GameView_CopyDm1ModernFieldBackground(s,field,sizeof(field)) ||
           !M11_GameView_CopyDm1ModernPlanes(s,planes,marks,sizeof(marks)) ||
           (n>1 && !M11_GameView_CopyDm1ModernWallCreatureOrder(s,order,sizeof(order))))return 0;
        memset(prior,0,sizeof(prior));
        for(unsigned j=0;j<n;j++){
            M11_Dm1CreatureHostPresentationReceipt r={0};
            unsigned w=0,h=0;
            if(!M11_GameView_CopyDm1CreatureDrawProjectedRgba(s,j,&r,projected,sizeof(projected),&w,&h) ||
               !r.valid || r.groupThing!=poses[pose].draw[j].group ||
               r.graphicsId!=poses[pose].draw[j].graphic || r.mirrored!=poses[pose].draw[j].mirrored ||
               r.destinationX!=poses[pose].draw[j].x ||
               r.destinationX<0 || r.destinationY<33 ||
               w>224u || h>136u || r.destinationX>224-(int)w || r.destinationY>169-(int)h)return 0;
            for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++)
                if(projected[4*(y*w+x)+3])prior[(r.destinationY-33+y)*224+r.destinationX+x]=(uint8_t)(j+1);
        }
        unsigned hidden[4]={0},plate=0,wall=0;
        for(int y=0;y<136;y++)for(int x=0;x<224;x++){
            int k=y*224+x;
            unsigned covered=field[k]>>6;
            /* A nearer wall can cover part of the farthest Ghost. No green wisps or red eye pixels
             * may leak through, even at the edge under the shimmer. */
            if(n>1 && prior[k] && order[k]>=prior[k]){
                if(prior[k]!=1 || (field[k]?((field[k]>>4)&3u):owner[k])!=1)return 0;
                for(int j=0;j<4;j++)for(int i=0;i<4;i++){
                    const uint8_t *c=rgba+(((y+33)*4+j)*1280+x*4+i)*4;
                    if((c[1]>60 && c[1]>2*c[0] && c[1]>2*c[2]) ||
                       (c[0]>80 && 2*c[0]>3*c[1]))return 0;
                }
                prior[k]=0;
                wall++;
            }
            if(covered>n || (field[k]!=0)+(actor[k]!=0)+(owner[k]!=0)!=1 ||
               prior[k]!=(covered?covered:actor[k]))return 0;
            if(covered)hidden[covered]++;
            if(marks[k])plate++;
            if(!field[k] && !marks[k])continue;
            for(int j=0;j<4;j++)for(int i=0;i<4;i++){
                unsigned color=marks[k]?marks[k]:expected_source(indexed,owner,x,y,i/2,j/2);
                if(memcmp(rgba+(((y+33)*4+j)*1280+x*4+i)*4,palette[color],3))return 0;
            }
        }
        printf("PC34 lateral right=%d tick=%d hidden=%u/%u/%u wall=%u plate=%u\n",
               right,tick,hidden[1],hidden[2],hidden[3],wall,plate);
        if((plate!=0)!=right || wall!=poses[pose].wall)return 0;
        for(unsigned j=0;j<n;j++)if(hidden[j+1]!=poses[pose].hidden[j])return 0;
        pose++;
    }
    return pose==(right?last:1);
}

/* Controlled map 7 starting positions. Step forward into two separate
 * D2 fields, then let the native timeline bring Ghost 66 closer. */
static int split_field_check(M11_GameViewState *s,uint8_t *indexed,uint8_t *rgba,int east)
{
    static uint8_t owner[224*136],actor[224*136],field[224*136];
    uint8_t palette6[256][3],palette[256][3];
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    s->world.party.mapIndex=s->world.newPartyMapIndex=7;
    s->world.party.mapX=15+east;s->world.party.mapY=19;s->world.party.direction=2;
    if(M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)==M11_GAME_INPUT_IGNORED ||
       s->world.party.mapY!=20 || s->world.party.mapX!=15+east)return 0;
    for(int tick=1;tick<=(east?17:3);tick++){
        if(tick>1)M11_GameView_AdvanceIdleTick(s);
        if(tick>11 && (tick-1)%4)continue;
        if(!dm1_viewport_3d_build_pc34_indexed_palette_for_map(
                M11_GameView_GetDungeonPaletteIndex(s),&s->world.dungeon->maps[7],palette6) ||
           M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK ||
           !M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
        M11_GameView_Draw(s,indexed,320,200);
        if(tick!=1 && tick!=(east?17:3))continue;
        M11_Dm1CreatureHostPresentationReceipt r={0};
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&r);
        if(!r.valid || r.groupThing!=0x1042 || r.graphicsId!=(tick==1?807:607) ||
           r.sourceMapX!=(tick==1?15:15+east) || r.sourceMapY!=(tick==1?22:21) ||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(s,owner,sizeof(owner)) ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,actor,sizeof(actor)) ||
           !M11_GameView_CopyDm1ModernFieldBackground(s,field,sizeof(field)))return 0;
        uint64_t meshes=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        if(!M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&items) ||
           meshes!=1 || items)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") && presentSuccess!=before+1)return 0;
#endif
        int side=0,outer=0,visible=0,green=0;
        for(int y=0;y<136;y++)for(int x=0;x<224;x++){
            int k=y*224+x;
            if((field[k]!=0)+(actor[k]!=0)+(owner[k]!=0)!=1 ||
               actor[k]>1 || (field[k]>>6))return 0;
            visible+=actor[k];
            if(field[k]){
                int column=east?x:223-x;
                if(column<78 && y>=19 && y<=92)side++;
                else if(column>=216 && y>=24 && y<=75)outer++;
                else return 0;
            }
            for(int j=0;j<4;j++)for(int i=0;i<4;i++){
                const uint8_t *p=rgba+(((y+33)*4+j)*1280+x*4+i)*4;
                if(field[k]){
                    unsigned color=expected_source(indexed,owner,x,y,i/2,j/2);
                    if(memcmp(p,palette[color],3))return 0;
                }else if(p[1]>90 && p[1]>2*p[0] && p[1]>2*p[2])green++;
            }
        }
        printf("PC34 split G%d east=%d tick=%d side=%d outer=%d mesh=%d\n",
               r.graphicsId,east,tick,side,outer,green);
        /* Only the centred D2C uses F0129 on G607. The side
         * G807 remains on its original placement path. */
        if(visible!=(tick==1?167:388) || side<50 || outer<10 || green<100)return 0;
    }
    /* Reject a stale draw when either portal has since gone dark. */
    for(int x=14;x<=17;x+=3){
        uint8_t *tile=s->world.dungeon->tiles[7].squareData+x*s->world.dungeon->maps[7].height+22;
        uint8_t saved=*tile;
        uint64_t meshes=0,items=0;
        *tile=(uint8_t)(saved&~DM1_FIELD_TELEPORTER_VISIBLE_MASK_PC34);
        int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&items);
        *tile=saved;
        if(!ok || meshes || items)return 0;
    }
    return 1;
}

static int group_on_square(const M11_GameViewState *s,int index,int map,int x,int z)
{
    for(unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,
            s->world.things,map,x,z);t!=THING_NONE && t!=THING_ENDOFLIST;
        t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t))
        if(THING_GET_TYPE(t)==THING_TYPE_GROUP && THING_GET_INDEX(t)==index)return t;
    return -1;
}

/* Lift one group off its square or put it back. The side lanes now show
 * creatures that the reviewed strict views did not have. */
static int group_on_floor(M11_GameViewState *s,int thing,int map,int x,int z,int there)
{
    return there?F0514_DUNGEON_LinkThingToList_Compat(s->world.dungeon,s->world.things,
            (unsigned short)thing,THING_ENDOFLIST,map,x,z):
        F0515_DUNGEON_UnlinkThingFromList_Compat(s->world.dungeon,s->world.things,
            (unsigned short)thing,THING_ENDOFLIST,map,x,z);
}

/* Put a group on the square and in the stance that a picture check was
 * reviewed with. The walks themselves follow the random numbers, so any
 * corrected rule moves them. Everything that the presenter reads is set:
 * the square lists, the active group and the GROUP record. Negative cells
 * or stored direction keep what the group has. */
static int stand_group(M11_GameViewState *s,int thing,int map,int x,int z,
                       int cells,int directions,int stored)
{
    struct DungeonThings_Compat *things=s->world.things;
    int index=THING_GET_INDEX(thing),ai=0;
    if(index>=things->groupCount || !things->rawThingData[THING_TYPE_GROUP])return 0;
    while(ai<s->world.creatureAICount && (s->world.creatureAI[ai].reserved0!=index ||
          s->world.creatureAI[ai].groupMapIndex!=map))ai++;
    if(ai==s->world.creatureAICount)return 0;
    struct CreatureAIState_Compat *active=&s->world.creatureAI[ai];
    struct DungeonGroup_Compat *group=&things->groups[index];
    unsigned char *raw=things->rawThingData[THING_TYPE_GROUP]+16*index;
    int linked=group_on_square(s,index,map,active->groupMapX,active->groupMapY)==thing;
    if((active->groupMapX!=x || active->groupMapY!=z || !linked) &&
       ((linked && !F0515_DUNGEON_UnlinkThingFromList_Compat(s->world.dungeon,things,
            (unsigned short)thing,THING_ENDOFLIST,map,active->groupMapX,active->groupMapY)) ||
        !F0514_DUNGEON_LinkThingToList_Compat(s->world.dungeon,things,
            (unsigned short)thing,THING_ENDOFLIST,map,x,z)))return 0;
    active->groupMapX=x;active->groupMapY=z;
    if(cells>=0)active->groupCells=cells;
    active->groupDirection=directions&3;
    s->world.pc34ActiveGroupDirections[ai]=(uint8_t)directions;
    for(int i=0;i<4;i++)active->aspect[i]=0;
    if(stored<0)stored=directions&3;
    group->direction=(unsigned char)stored;
    raw[15]=(unsigned char)((raw[15]&~3u)|(unsigned)stored);
    return 1;
}

/* Take every other group off the squares, so that only the reviewed one
 * can show. Their timeline events then find nobody. */
static int clear_other_groups(M11_GameViewState *s,int thing,int map)
{
    for(int ai=0;ai<s->world.creatureAICount;ai++){
        const struct CreatureAIState_Compat *other=&s->world.creatureAI[ai];
        if(other->groupMapIndex!=map || other->reserved0==THING_GET_INDEX(thing))continue;
        int there=group_on_square(s,other->reserved0,map,other->groupMapX,other->groupMapY);
        if(there>=0 && !F0515_DUNGEON_UnlinkThingFromList_Compat(s->world.dungeon,
               s->world.things,(unsigned short)there,THING_ENDOFLIST,map,
               other->groupMapX,other->groupMapY))return 0;
    }
    return 1;
}

/* Controlled map 1 start. Native steps bring group 160 into D2 then
 * D1 beside G268. Check both meshes and every protected ornament pixel
 * through the live presenter at all three distances. */
static int screamer_pair_check(M11_GameViewState *s,uint8_t *indexed,uint8_t *rgba)
{
    static const int graphic[3]={603,799,798};
    static const unsigned seen[3][2]={{807,2014},{287,865},{158,388}},wall[3]={191,97,0};
    static uint8_t owner[224*136],actor[224*136],ornament[224*136*4];
    uint8_t palette6[256][3],palette[256][3];
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    s->world.party.mapIndex=s->world.newPartyMapIndex=1;
    s->world.party.mapX=19;s->world.party.mapY=16;s->world.party.direction=3;
    M11_Dm1ModernProgressiveResetTemporal();
    for(int tick=0;tick<=13;tick++){
        if(tick==1 || tick==7){
            if(M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)==M11_GAME_INPUT_IGNORED)return 0;
        }else if(tick)M11_GameView_AdvanceIdleTick(s);
        if(tick && !stand_group(s,0x10a0,1,16,16,-1,0,-1))return 0;
        if(!dm1_viewport_3d_build_pc34_indexed_palette_for_map(
                M11_GameView_GetDungeonPaletteIndex(s),&s->world.dungeon->maps[1],palette6) ||
           M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK ||
           !M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
        M11_GameView_Draw(s,indexed,320,200);
        if(tick!=0 && tick!=1 && tick!=7 && tick!=13)continue;
        int depth=!tick?3:tick==1?2:1;
        unsigned opaque;
        M11_Dm1CreatureHostPresentationReceipt r={0};
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&r);
        if(!r.valid || r.groupThing!=0x10a0 || r.graphicsId!=graphic[depth-1] ||
           r.sourceMapX!=16 || r.sourceMapY!=16 || s->world.party.mapX!=16+depth ||
           M11_GameView_GetDm1CreatureDrawCount()!=2 ||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(s,owner,sizeof(owner)) ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,actor,sizeof(actor)) ||
           !M11_GameView_CopyDm1ModernWallOrnamentsRgba(s,ornament,sizeof(ornament),&opaque) ||
           opaque!=wall[depth-1])return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        memcpy(M11_Render_GetFramebuffer(),indexed,320*200);
        if(!M11_MainLoop_TestPresentDm1ModernGameFrame(s,160,100))return 0;
        int w,h;
        const uint8_t *canvas=M11_Render_GetPresentedRGBA(&w,&h);
        if(!canvas || w!=1280 || h!=800)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")){
            if(presentSuccess!=before+1 || observedPreviousPoses!=(tick==13?2:0))return 0;
            for(int j=0;j<2;j++){
                /* The pair stands diagonally, the far one drawn first. */
                float error=observedScreamerDepth[j]-depth-(j?-0.25f:0.25f);
                if(error>0.0001f || error< -0.0001f)return 0;
            }
        }
#endif
        unsigned visible[2]={0},green[2]={0};
        for(int k=0;k<224*136;k++){
            int u=k%224,v=k/224;
            if(actor[k]>2 || (actor[k]!=0)+(owner[k]!=0)+(ornament[k*4+3]!=0)!=1)return 0;
            if(actor[k]){
                const uint8_t *p=canvas+(((v+33)*4+2)*1280+u*4+2)*4;
                visible[actor[k]-1]++;
                if(p[1]>p[0]+6 && p[1]>p[2]+3)green[actor[k]-1]++;
            }
            if(!ornament[k*4+3])continue;
            for(int y=0;y<4;y++)for(int x=0;x<4;x++){
                const uint8_t *p=canvas+(((v+33)*4+y)*1280+u*4+x)*4;
                if(memcmp(p,palette[expected_source(indexed,owner,u,v,x/2,y/2)],3))return 0;
            }
        }
        for(unsigned j=0;j<2;j++)if(visible[j]!=seen[depth-1][j] || green[j]<40)return 0;
        printf("PC34 pair G%d tick=%d visible=%u/%u ornament=%u\n",
               graphic[depth-1],tick,visible[0],visible[1],opaque);
    }
    /* Reject stale indexed ornament pixels and coincident group cells. */
    uint64_t meshes=0;
    if(!M11_Dm1ModernProgressiveComposeWithCreatures(s,indexed,rgba,1280*800*4,&meshes) ||
       meshes!=3u)return 0;
    for(int k=0;k<224*136;k++)if(ornament[k*4+3]){
        uint8_t *pixel=indexed+(k/224+33)*320+k%224;
        uint8_t old=*pixel;
        *pixel=15;
        int ok=M11_Dm1ModernProgressiveComposeWithCreatures(s,indexed,rgba,1280*800*4,&meshes);
        *pixel=old;
        if(!ok || meshes)return 0;
        break;
    }
    if(!dm1_v1_dungeon_set_group_cells_f0146_pc34(s->world.things,s->world.creatureAI,
         s->world.creatureAICount,s->world.partyMapIndex,1,160,0))return 0;
    return M11_Dm1ModernProgressiveComposeWithCreatures(s,indexed,rgba,1280*800*4,&meshes) && !meshes;
}

/* Controlled map 1 starts, then native movement and idle updates. The
 * full group supplies four centre draws or three recorded side draws. */
static int screamer_group_check(M11_GameViewState *s,uint8_t *indexed,uint8_t *rgba,int route)
{
    static uint8_t owner[224*136],actor[224*136],expected[224*136],projected[224*136*4];
    static uint8_t order[224*136];
    static const struct {
        int startX;
        struct { int tick,depth,lane,cut; } steps[5];
    } paths[]={
        {24,{{1,3,0,1},{7,2,0,1},{13,1,0,1},{15,1,0,0}}},
        {21,{{1,1,0,1},{2,1,-1,1},{9,2,-1,1},{17,3,-1,1}}},
        {22,{{1,2,1,1},{9,2,0,1}}},
        {23,{{121,3,0,1},{125,3,1,1},{133,3,1,0}}}
    };
    static const unsigned seen[3][3][4]={
        {{1129,950},{534,487,0,865},{195,170,40,388}},
        {{856,807,2014,2014},{289,287,865,865},{143,158,388,388}},
        {{0},{480,507,2,865},{354,241,20,388}}
    };
    static const int graphic[3]={603,799,798};
    struct DungeonThings_Compat *things=s->world.things;
    uint8_t palette6[256][3];
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    s->world.party.mapIndex=s->world.newPartyMapIndex=1;
    s->world.party.mapX=paths[route].startX;s->world.party.mapY=29;s->world.party.direction=3;
    M11_Dm1ModernProgressiveResetTemporal();
    int step=0;
    for(int tick=1;paths[route].steps[step].tick;tick++){
        int input=-1;
        if(route==0 && (tick==1 || tick==7 || tick==13))input=M12_MENU_INPUT_UP;
        if(route==1 && (tick==9 || tick==17))input=M12_MENU_INPUT_DOWN;
        if(route==2 && (tick==1 || tick==9))
            input=tick==1?M12_MENU_INPUT_STRAFE_LEFT:M12_MENU_INPUT_STRAFE_RIGHT;
        if(input>=0){
            if(M11_GameView_HandleInput(s,(M12_MenuInput)input)==M11_GAME_INPUT_IGNORED)return 0;
        }else M11_GameView_AdvanceIdleTick(s);
        if(!stand_group(s,0x1099,1,20,route==3 && tick>121?28:route==1 && tick>1?30:29,-1,0,-1))return 0;
        if(route==3 && tick>11 && (tick-1)%4)continue;
        if(!dm1_viewport_3d_build_pc34_indexed_palette_for_map(
                M11_GameView_GetDungeonPaletteIndex(s),&s->world.dungeon->maps[1],palette6) ||
           M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK)return 0;
        M11_GameView_Draw(s,indexed,320,200);
        if(tick!=paths[route].steps[step].tick)continue;
        int depth=paths[route].steps[step].depth,lane=paths[route].steps[step].lane;
        int partyY=route==2 && tick==1?30:29;
        unsigned n=M11_GameView_GetDm1CreatureDrawCount();
        if(s->world.party.mapX!=20+depth || s->world.party.mapY!=partyY ||
           n!=(lane==-1 && depth==1?2u:4u) ||
           !M11_GameView_CopyDm1ModernWallCreatureOrder(s,order,sizeof(order)) ||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(s,owner,sizeof(owner)) ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,actor,sizeof(actor)))return 0;
        memset(expected,0,sizeof(expected));
        unsigned members=0;
        for(unsigned j=0;j<n;j++){
            M11_Dm1CreatureHostPresentationReceipt r={0};
            unsigned w,h;
            if(!M11_GameView_CopyDm1CreatureDrawProjectedRgba(s,j,&r,projected,sizeof(projected),&w,&h) ||
               !r.valid || r.groupThing!=0x1099 || (members&1u<<r.creatureOrdinal) ||
               r.sourceMapX!=20 || r.sourceMapY!=partyY-lane || r.graphicsId!=graphic[depth-1] ||
               r.destinationX<0 || r.destinationY<33 || w>224u || h>136u ||
               r.destinationX>224-(int)w || r.destinationY>169-(int)h)return 0;
            members|=1u<<r.creatureOrdinal;
            for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++)
                if(projected[4*(y*w+x)+3])expected[(r.destinationY-33+y)*224+r.destinationX+x]=(uint8_t)(j+1);
        }
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        if(!M11_Dm1ModernProgressiveComposeForDisplay(s,indexed,rgba,1280*800*4,4,4))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")){
            int cut=paths[route].steps[step].cut;
            /* A member without a single pixel has no model. */
            unsigned shown[4]={0},models=0;
            for(int k=0;k<224*136;k++)if(actor[k] && actor[k]<=n)shown[actor[k]-1]++;
            for(unsigned j=0;j<n;j++){
                if(!shown[j])continue;
                float error=observedScreamerDepth[models++]-depth-(j<n/2?0.25f:-0.25f);
                if(error>0.0001f || error< -0.0001f)return 0;
            }
            if(presentSuccess!=before+1 || observedCut!=cut ||
               observedPreviousPoses!=(cut?0:(int)models) ||
               (models<4 && observedScreamerDepth[models]))return 0;
        }
#endif
        unsigned visible[4]={0},green[4]={0},clipped=0;
        for(int k=0;k<224*136;k++){
            if(order[k]){
                if(order[k]!=n || owner[k]!=1)return 0;
                if(expected[k])clipped++;
                expected[k]=0;
                for(int y=0;y<4;y++)for(int x=0;x<4;x++){
                    const uint8_t *p=rgba+(((k/224+33)*4+y)*1280+(k%224)*4+x)*4;
                    if(p[1]>p[0]+6 && p[1]>p[2]+3)return 0;
                }
            }
            if(actor[k]!=expected[k] || (actor[k]!=0)+(owner[k]!=0)!=1)return 0;
            if(!actor[k])continue;
            const uint8_t *p=rgba+(((k/224+33)*4+2)*1280+(k%224)*4+2)*4;
            visible[actor[k]-1]++;
            if(p[1]>p[0]+6 && p[1]>p[2]+3)green[actor[k]-1]++;
        }
        if(clipped!=(lane && depth==3?lane<0?376u:369u:0u))return 0;
        for(unsigned j=0;j<n;j++)if(visible[j]!=seen[lane+1][depth-1][j] ||
            (visible[j]>=10 && green[j]*10<visible[j]))return 0;
        /* Every member that shows is a model, not its sprite. This picture
         * ends the history, so leave it out before a step that keeps it. */
        uint64_t drawn=0;
        int kept=paths[route].steps[step+1].tick && !paths[route].steps[step+1].cut;
        if(!kept){
            if(!M11_Dm1ModernProgressiveComposeWithCreatures(s,indexed,rgba,1280*800*4,&drawn))return 0;
            for(unsigned j=0;j<n;j++)if(((drawn>>j)&1u)!=(visible[j]!=0))return 0;
        }
        printf("PC34 four G%d tick=%d lane=%d visible=%u/%u/%u/%u clipped=%u\n",
               graphic[depth-1],tick,lane,visible[0],visible[1],visible[2],visible[3],clipped);
        step++;
    }
    if(route)return 1;
    /* Reject stale receipts with a missing subcell or the inscription
     * on the visible left face of D3R2. Only controls change the data. */
    unsigned cells;
    uint64_t meshes=0,items=0;
    if(!M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&items) ||
       meshes!=15 || items)return 0;
    if(!dm1_v1_dungeon_get_group_cells_f0145_pc34(things,s->world.creatureAI,
           s->world.creatureAICount,s->world.partyMapIndex,1,153,&cells) ||
       !dm1_v1_dungeon_set_group_cells_f0146_pc34(things,s->world.creatureAI,
           s->world.creatureAICount,s->world.partyMapIndex,1,153,0))return 0;
    int ok=M11_Dm1ModernProgressiveComposeWithCreatures(s,indexed,rgba,1280*800*4,&meshes);
    if(!dm1_v1_dungeon_set_group_cells_f0146_pc34(things,s->world.creatureAI,
           s->world.creatureAICount,s->world.partyMapIndex,1,153,cells) || !ok || meshes)return 0;
    if(F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,things,1,18,27)!=0x0822 ||
       !F0515_DUNGEON_UnlinkThingFromList_Compat(s->world.dungeon,things,0x0822,THING_ENDOFLIST,1,18,27) ||
       !F0514_DUNGEON_LinkThingToList_Compat(s->world.dungeon,things,0x8822,THING_ENDOFLIST,1,18,27))return 0;
    return M11_Dm1ModernProgressiveComposeWithCreatures(s,indexed,rgba,1280*800*4,&meshes) && !meshes;
}

/* Controlled starts on opposite sides of Mummy group 6. The native
 * timeline turns it between D2 and D1. Test the live presenter and
 * the independent progressive fallback against the same indexed draw. */
static int mummy_trio_check(M11_GameViewState *s,uint8_t *indexed,uint8_t *rgba,int west)
{
    static const unsigned samples[2][3]={{210,56,41},{234,68,26}};
    static const unsigned visible[2][3]={{4518,1652,814},{4190,1652,775}};
    static uint8_t owner[224*136],actor[224*136],planes[224*136],marks[224*136];
    uint8_t palette6[256][3],palette[256][3];
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    s->world.party.mapIndex=s->world.newPartyMapIndex=1;
    s->world.party.mapX=west?30:24;s->world.party.mapY=20;s->world.party.direction=west?3:1;
    for(int tick=0;tick<=13;tick++){
        if(tick==1 || tick==7){
            if(M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)==M11_GAME_INPUT_IGNORED)return 0;
        }else if(tick)M11_GameView_AdvanceIdleTick(s);
        /* An empty party passes through groups, and this one wanders by
         * the random numbers: hold it, turned west for the D1 views. */
        if(tick && !stand_group(s,0x1006,1,27,20,-1,tick>=7?0x3f:0,-1))return 0;
        if(!dm1_viewport_3d_build_pc34_indexed_palette_for_map(
                M11_GameView_GetDungeonPaletteIndex(s),&s->world.dungeon->maps[1],palette6) ||
           M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK ||
           !M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
        M11_GameView_Draw(s,indexed,320,200);
        if(tick!=0 && tick!=1 && tick!=7 && tick!=13)continue;
        int depth=!tick?3:tick==1?2:1;
        int graphic=depth==3?820:depth==2?821:west?615:613;
        M11_Dm1CreatureHostPresentationReceipt r={0};
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&r);
        if(!r.valid || r.groupThing!=0x1006 || r.graphicsId!=graphic ||
           r.mirrored!=(!west && depth>1) || r.sourceMapX!=27 || r.sourceMapY!=20 ||
           s->world.party.mapX!=27+(west?depth:-depth) ||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(s,owner,sizeof(owner)) ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,actor,sizeof(actor)) ||
           !M11_GameView_CopyDm1ModernPlanes(s,planes,marks,sizeof(marks)))return 0;
        for(int pass=0;pass<2;pass++){
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            int before=presentSuccess;
#endif
            const uint8_t *canvas=rgba;
            if(!pass){
                int w,h;
                memcpy(M11_Render_GetFramebuffer(),indexed,320*200);
                if(!M11_MainLoop_TestPresentDm1ModernGameFrame(s,160,100))return 0;
                canvas=M11_Render_GetPresentedRGBA(&w,&h);
                if(!canvas || w!=1280 || h!=800)return 0;
            }else{
                uint64_t meshes=0,items=0;
                if(!M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&items) ||
                   meshes!=7u || items)return 0;
            }
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")){
                if(presentSuccess!=before+1 || observedTrioGaps)return 0;
                for(int j=0;j<3;j++){
                    float error=observedTrioX[j]*(west?-1:1)-depth-(j<(west?1:2)?0.25f:-0.25f);
                    if(error>0.0001f || error< -0.0001f || observedTrioFacing[j]!=(depth==1?3:0))return 0;
                }
            }
#endif
            unsigned seen=0,floor=0;
            for(int k=0;k<224*136;k++){
                if((owner[k]!=0)+(actor[k]!=0)!=1 || actor[k]>3)return 0;
                seen+=actor[k]!=0;
                if(!marks[k])continue;
                if(owner[k]!=2 || marks[k]!=indexed[(k/224+33)*320+k%224])return 0;
                for(int y=0;y<4;y++)for(int x=0;x<4;x++){
                    const uint8_t *p=canvas+(((k/224+33)*4+y)*1280+(k%224)*4+x)*4;
                    if(memcmp(p,palette[marks[k]],3))return 0;
                }
                floor++;
            }
            if(floor!=samples[west][depth-1] || seen!=visible[west][depth-1])return 0;
            printf("PC34 trio G%d west=%d tick=%d pass=%d actor=%u floor=%u\n",
                   graphic,west,tick,pass,seen,floor);
        }
    }
    /* A stale mark must invalidate the entire shared formation. */
    for(int k=0;k<224*136;k++)if(marks[k]){
        M11_Dm1ModernMummyTrio trio={0};
        uint8_t *pixel=indexed+(k/224+33)*320+k%224;
        if(!M11_Dm1ModernBindMummyTrio(s,indexed,&trio))return 0;
        *pixel^=1;
        int stale=M11_Dm1ModernBindMummyTrio(s,indexed,&trio);
        *pixel^=1;
        return !stale && !trio.floorMarks;
    }
    return 0;
}

/* Native route to Chani, C013 torch and the first G248 grate. Public
 * movement and clicks only. No injected position, object, light or tick. */
static void torch_walk(M11_GameViewState *s,const char *keys)
{
    static const M12_MenuInput moves[]={M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_RIGHT,
        M12_MENU_INPUT_TURN_LEFT,M12_MENU_INPUT_UP,M12_MENU_INPUT_TURN_RIGHT};
    for(;*keys;keys++){
        (void)M11_GameView_HandleInput(s,moves[*keys-'1']);
        for(int i=0;i<5;i++)M11_GameView_AdvanceIdleTick(s);
    }
}

static int lateral_center_unchanged(M11_GameViewState *s,uint8_t *indexed,uint8_t *rgba)
{
    static uint8_t center[1280*800*4];
    M11_Render_SetDm1ModernCanvasFit(0);
    if(!M11_Dm1ModernProgressiveCompose(s,indexed,center,sizeof(center)))return 0;
    M11_Render_SetDm1ModernCanvasFit(1);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    int before=lateralSuccess;
#endif
    if(!M11_Dm1ModernProgressiveCompose(s,indexed,rgba,sizeof(center)) ||
       memcmp(center,rgba,sizeof(center)) ||
       M11_Render_PresentRGBA(rgba,1280,800)!=M11_RENDER_OK)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") && lateralSuccess!=before+1)return 0;
#endif
    return 1;
}

/* Original PC34 map 1, (26,27,N). A strafe reaches the party sensor
 * on (27,27), then returns to the same view. The square permits a
 * random ornament, which the C003 sensor explicitly suppresses. */
static int lateral_sensor_check(M11_GameViewState *s,uint8_t *indexed,uint8_t *rgba)
{
    s->world.party.mapIndex=s->world.newPartyMapIndex=1;
    s->world.party.mapX=26;s->world.party.mapY=27;s->world.party.direction=0;
    for(int k=0;k<3;k++){
        if(k)torch_walk(s,k==1?"3":"1");
        if(s->world.party.mapIndex!=1 || s->world.party.mapX!=26+(k==1) ||
           s->world.party.mapY!=27 || s->world.party.direction)return 0;
        M11_GameView_Draw(s,indexed,320,200);
        struct DungeonThings_Compat *things=s->world.things;
        unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(
            s->world.dungeon,things,1,27,27);
        if(thing!=0x0c09 || !things->sensors || things->sensorCount<=9 ||
           !things->rawThingData[THING_TYPE_SENSOR] || things->thingCounts[THING_TYPE_SENSOR]<=9 ||
           s->world.dungeon->tiles[1].squareData[27*s->world.dungeon->maps[1].height+27]!=0x38 ||
           M11_GameView_GetFloorOrnamentOrdinal(s,0,k!=1))return 0;
        struct DungeonSensor_Compat *sensor=&things->sensors[9];
        Dm1ModernCamera camera={0};
        camera.x=s->world.party.mapX+0.5f;camera.z=27.5f;
        camera.yawRadians=-1.570796327f;camera.fieldOfViewRadians=1.10f;
        if(sensor->sensorType!=3 || sensor->ornamentOrdinal || sensor->next!=THING_ENDOFLIST ||
           !M11_Dm1ModernLateralSourceVisible(s,&camera))return 0;
        if(!lateral_center_unchanged(s,indexed,rgba))return 0;
        if(!k){
            /* Composition can still succeed without a side image.
             * Check the queue result independently on both backends. */
            static Dm1ModernScene grid;
            const struct DungeonMapDesc_Compat *map=&s->world.dungeon->maps[1];
            dm1_modern_scene_init(&grid);
            for(int z=0;z<map->height;z++)for(int x=0;x<map->width;x++){
                int cell=s->world.dungeon->tiles[1].squareData[x*map->height+z];
                if(!dm1_modern_scene_set_cell(&grid,x,z,(cell>>5)!=DUNGEON_ELEMENT_CORRIDOR,0))
                    return 0;
            }
            if(!M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f))return 0;
            grid.solid[27][27]=1;
            if(M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f))return 0;
            /* Negative controls change one source condition at a time. */
            unsigned char *raw=things->rawThingData[THING_TYPE_SENSOR]+
                9*s_thingDataByteCount[THING_TYPE_SENSOR];
            unsigned char saved=raw[5];
            raw[5]|=0x10;
            int blocked=!M11_Dm1ModernLateralSourceVisible(s,&camera);
            raw[5]=saved;
            sensor->ornamentOrdinal=1;
            blocked&=!M11_Dm1ModernLateralSourceVisible(s,&camera);
            sensor->ornamentOrdinal=0;
            sensor->sensorType=1;
            blocked&=!M11_Dm1ModernLateralSourceVisible(s,&camera);
            sensor->sensorType=3;
            sensor->next=thing;
            blocked&=!M11_Dm1ModernLateralSourceVisible(s,&camera);
            sensor->next=THING_ENDOFLIST;
            saved=raw[0];raw[0]=0;
            blocked&=!M11_Dm1ModernLateralSourceVisible(s,&camera);
            raw[0]=saved;
            DM1_V1_NeedsScentListPc34Compat scents=s->championScents;
            int first=s->world.magic.firstScentIndex,last=s->world.magic.lastScentIndex;
            s->championScents.count=1;
            s->championScents.entries[0]=(DM1_V1_NeedsScentPc34Compat){27,27,1,1};
            s->world.magic.firstScentIndex=0;s->world.magic.lastScentIndex=1;
            blocked&=!M11_Dm1ModernLateralSourceVisible(s,&camera);
            s->championScents=scents;
            s->world.magic.firstScentIndex=first;s->world.magic.lastScentIndex=last;
            if(!blocked || !M11_Dm1ModernLateralSourceVisible(s,&camera))return 0;
        }
    }
    printf("PC34 32:9 unmarked party sensor 0x0c09 strafe and return\n");
    return 1;
}

/* Original PC34 chains at controlled starts. Map 2 adds an actual
 * GROUP to a side ray after a strafe. On map 3 the same input swaps
 * which of two unmarked sensors is under the party. */
static int lateral_sensor_pair_check(M11_GameViewState *s,const char *archive,
                                     uint8_t *indexed,uint8_t *rgba)
{
    static const int poses[][4]={{2,24,27,1},{3,4,14,1},{3,7,17,0}};
    unsigned seed=0;
    for(int row=0;row<3;row++){
        const int *pose=poses[row];
        M11_GameView_Shutdown(s);
        M11_GameView_Init(s);
        if(!M11_GameView_StartDm1(s,archive))return 0;
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        s->world.party.mapIndex=s->world.newPartyMapIndex=pose[0];
        s->world.party.mapX=pose[1];s->world.party.mapY=pose[2];s->world.party.direction=pose[3];
        struct DungeonThings_Compat *t=s->world.things;
        const struct DungeonDatState_Compat *d=s->world.dungeon;
        if(!t->sensors || t->sensorCount<=0x221 || !t->rawThingData[THING_TYPE_SENSOR] ||
           t->thingCounts[THING_TYPE_SENSOR]<=0x221)return 0;
        for(int k=0;k<(row==0?2:row==1?3:1);k++){
            if(row==0 && k && seed)s->world.masterRng.seed=seed;
            if(k)torch_walk(s,k==1?"3":"1");
            /* The group steps as the random numbers fall. Start over with
             * the next seed until it takes the square the party left. */
            if(row==0 && k && seed<64 && F0511_DUNGEON_GetSquareFirstThing_Compat(
                    s->world.dungeon,s->world.things,2,24,27)!=0x1032){
                seed++;row--;break;
            }
            if(s->world.party.mapIndex!=pose[0] || s->world.party.mapX!=pose[1] ||
               s->world.party.mapY!=pose[2]+(k==1) || s->world.party.direction!=pose[3])return 0;
            M11_GameView_Draw(s,indexed,320,200);
            Dm1ModernCamera camera={0};
            camera.x=pose[1]+0.5f;camera.z=s->world.party.mapY+0.5f;
            camera.yawRadians=(pose[3]-1)*1.570796327f;camera.fieldOfViewRadians=1.10f;
            int visible=M11_Dm1ModernLateralSourceVisible(s,&camera);
            if(row==0){
                if(F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,2,24,28)!=0x0e21 ||
                   t->sensors[0x221].sensorType!=6 || t->sensors[0x221].ornamentOrdinal)return 0;
                if(k){
                    if(visible || F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,2,24,27)!=0x1032)
                        return 0;
                    continue;
                }
            }else if(row==1){
                if(F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,3,4,14)!=0x0e1d ||
                   F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,3,4,15)!=0x0c77 ||
                   t->sensors[0x21d].sensorType!=3 || t->sensors[0x77].sensorType!=6 ||
                   M11_GameView_GetFloorOrnamentOrdinal(s,0,k!=1) ||
                   M11_GameView_GetFloorOrnamentOrdinal(s,0,-(k==1)))return 0;
            }else{
                if(F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,3,7,16)!=0x0c7e ||
                   F0512_DUNGEON_GetThingNext_Compat(t,0x0c7e)!=0x0c7c ||
                   t->sensors[0x7e].sensorType!=3 || t->sensors[0x7c].sensorType!=3 ||
                   M11_GameView_GetFloorOrnamentOrdinal(s,1,0))return 0;
                /* Both records must stay unmarked, even when the last
                 * zero could suppress an earlier nonzero ordinal. */
                for(int i=0x7c;i<=0x7e;i+=2){
                    unsigned char *raw=t->rawThingData[THING_TYPE_SENSOR]+
                        i*s_thingDataByteCount[THING_TYPE_SENSOR];
                    unsigned char saved=raw[5];
                    raw[5]|=0x10;t->sensors[i].ornamentOrdinal=1;
                    int blocked=!M11_Dm1ModernLateralSourceVisible(s,&camera);
                    raw[5]=saved;t->sensors[i].ornamentOrdinal=0;
                    if(!blocked)return 0;
                }
                /* Three records cannot include a generator. Link one
                 * in both representations and restore the native tail. */
                unsigned char *tail=t->rawThingData[THING_TYPE_SENSOR]+
                    0x7c*s_thingDataByteCount[THING_TYPE_SENSOR];
                if(t->sensors[0x7c].next!=THING_ENDOFLIST ||
                   F0512_DUNGEON_GetThingNext_Compat(t,0x0c7c)!=THING_ENDOFLIST)return 0;
                tail[0]=0x77;tail[1]=0x0c;t->sensors[0x7c].next=0x0c77;
                int overflow=M11_Dm1ModernLateralSourceVisible(s,&camera);
                tail[0]=0xfe;tail[1]=0xff;t->sensors[0x7c].next=THING_ENDOFLIST;
                if(overflow)return 0;
            }
            /* A new seed starts from the same view, whose side picture is
             * still cached: its first round has been checked. */
            if(!visible || (!(row==0 && seed && !k) &&
                            !lateral_center_unchanged(s,indexed,rgba)))return 0;
        }
    }
    printf("PC34 32:9 unmarked generator, two sensor squares and C003 chain\n");
    return 1;
}

/* Inspect the two sides of each original wall with the PC34 F0172
 * metadata probe. A turn at the Hall mirror moves the blank west face
 * through both side bands. The portrait stays on the east face. */
static int lateral_wall_sensor_check(M11_GameViewState *s,const char *archive,
                                     uint8_t *indexed,uint8_t *rgba)
{
    static const struct { int map,x,z,thing,type,ordinal; } walls[]={
        {0,5,13,0x4c0e,127,10}, {1,2,12,0x8c05,4,12},
        {5,25,3,0x0dd3,1,13}, {11,3,26,0xcda6,1,8}
    };
    static const int dx[]={0,1,0,-1},dz[]={-1,0,1,0};
    for(size_t i=0;i<sizeof(walls)/sizeof(walls[0]);i++){
        M11_GameView_Shutdown(s);
        M11_GameView_Init(s);
        if(!M11_GameView_StartDm1(s,archive))return 0;
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        const struct DungeonDatState_Compat *d=s->world.dungeon;
        struct DungeonThings_Compat *t=s->world.things;
        int m=walls[i].map,x=walls[i].x,z=walls[i].z;
        unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,m,x,z);
        int face=THING_GET_CELL(thing),idx=THING_GET_INDEX(thing);
        unsigned char *tile=&d->tiles[m].squareData[x*d->maps[m].height+z];
        if(thing!=walls[i].thing || *tile!=0x10 || !t->sensors || t->sensorCount<=idx ||
           !t->rawThingData[THING_TYPE_SENSOR] || t->thingCounts[THING_TYPE_SENSOR]<=idx ||
           t->sensors[idx].sensorType!=walls[i].type ||
           t->sensors[idx].ornamentOrdinal!=walls[i].ordinal ||
           F0512_DUNGEON_GetThingNext_Compat(t,thing)!=THING_ENDOFLIST)return 0;
        s->world.party.mapIndex=s->world.newPartyMapIndex=m;
        for(int front=0;front<2;front++){
            int dir=front?(face^2):face;
            s->world.party.mapX=x-dx[dir];s->world.party.mapY=z-dz[dir];s->world.party.direction=dir;
            M11_GameView_Draw(s,indexed,320,200);
            int mx,my,element,ordinal,portrait,text,floor;
            if(!M11_GameView_ProbeViewportRenderMetadata(s,1,0,&mx,&my,&element,
                    &ordinal,&portrait,&text,&floor) || mx!=x || my!=z ||
               element!=DUNGEON_ELEMENT_WALL || ordinal!=(front?walls[i].ordinal:-1) ||
               portrait!=(front && !i ? 23 : -1))return 0;
            Dm1ModernCamera camera={0};
            camera.x=s->world.party.mapX+0.5f;camera.z=s->world.party.mapY+0.5f;
            camera.yawRadians=(dir-1)*1.570796327f;camera.fieldOfViewRadians=1.10f;
            if(front){
                if(M11_Dm1ModernLateralSourceVisible(s,&camera))return 0;
                continue;
            }
            if(!M11_Dm1ModernLateralSourceVisible(s,&camera) ||
               !lateral_center_unchanged(s,indexed,rgba))return 0;
            /* Keep this same camera and change only the sensor cell
             * to face the camera, then restore the original record. */
            int slot=F0510_DUNGEON_GetSquareFirstThingIndex_Compat(d,m,x,z);
            if(!t->squareFirstThings || slot<0 || slot>=t->squareFirstThingCount ||
               t->squareFirstThings[slot]!=thing)return 0;
            t->squareFirstThings[slot]^=0x8000;
            int blocked=!M11_Dm1ModernLateralSourceVisible(s,&camera);
            t->squareFirstThings[slot]=thing;
            if(!blocked)return 0;
            if(i)continue;
            unsigned char *raw=t->rawThingData[THING_TYPE_SENSOR]+idx*s_thingDataByteCount[THING_TYPE_SENSOR];
            raw[5]^=0x10;
            blocked=!M11_Dm1ModernLateralSourceVisible(s,&camera);
            raw[5]^=0x10;
            *tile|=1;
            blocked&=!M11_Dm1ModernLateralSourceVisible(s,&camera);
            *tile=0x10;
            s->world.lifecycle.status.thievesEyeCount=1;
            blocked&=!M11_Dm1ModernLateralSourceVisible(s,&camera);
            s->world.lifecycle.status.thievesEyeCount=0;
            if(!blocked)return 0;
            for(int k=0;k<2;k++){
                torch_walk(s,k?"66":"4");
                if(s->world.party.mapX!=4 || s->world.party.mapY!=13 ||
                   s->world.party.direction!=2*k)return 0;
                M11_GameView_Draw(s,indexed,320,200);
                camera.yawRadians=(2*k-1)*1.570796327f;
                if(!M11_Dm1ModernLateralSourceVisible(s,&camera) ||
                   !lateral_center_unchanged(s,indexed,rgba))return 0;
            }
        }
    }
    printf("PC34 32:9 hidden Hall mirror and wall switches on all four faces\n");
    return 1;
}

/* PC34 C06 squares with the imaginary and random bits in all four
 * combinations. The central viewport decides the effective element. */
static int lateral_fake_wall_check(M11_GameViewState *s,const char *archive,
                                    uint8_t *indexed,uint8_t *rgba)
{
    static const struct { int map,x,z,dir,forward,side,wallX,wallZ,square,plate,sx,sz; } poses[]={
        {1,14,30,0,1,0,14,29,0xc0,0,0,0},
        {2, 7, 8,2,1,0, 7, 9,0xc1,0,0,0},
        {2,29,24,1,0,1,29,25,0xc8,0,0,0},
        {3, 8,18,2,0,1, 7,18,0xc9,0,0,0},
        {3, 7,17,1,0,1, 7,18,0xc9,0xc7e, 7,16},
        {5,29,17,3,0,1,29,16,0xc0,0xd3e,29,17},
        {10,24,2,3,0,-1,24,3,0xc0,0xc8e,23,1}
    };
    for(size_t i=0;i<sizeof(poses)/sizeof(poses[0]);i++){
        M11_GameView_Shutdown(s);
        M11_GameView_Init(s);
        if(!M11_GameView_StartDm1(s,archive))return 0;
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        const struct DungeonDatState_Compat *d=s->world.dungeon;
        int m=poses[i].map,x=poses[i].x,z=poses[i].z,dir=poses[i].dir;
        int plate=poses[i].plate,sx=poses[i].sx,sz=poses[i].sz;
        if(m==10){
            int left=M11_DM1_MOUSE_MASK_LEFT;
            torch_walk(s,"5555511122222115115111112166");
            if(!pointer_click(s,indexed,112,83,left) || s->candidateMirrorOrdinal!=5 ||
               !pointer_click(s,indexed,130,115,left) || s->world.party.championCount!=1)return 0;
        }
        s->world.partyMapIndex=s->world.party.mapIndex=s->world.newPartyMapIndex=m;
        s->world.party.mapX=x;s->world.party.mapY=z;s->world.party.direction=dir;
        M11_GameView_Draw(s,indexed,320,200);
        int mx,mz,element,effective,wall,open,ordinal;
        unsigned char square;
        if(!M11_GameView_ProbeViewportCellClass(s,poses[i].forward,poses[i].side,
               &mx,&mz,&square,&element,&effective,&wall,&open) ||
           mx!=poses[i].wallX || mz!=poses[i].wallZ || square!=poses[i].square ||
           element!=DUNGEON_ELEMENT_FAKEWALL || effective!=DUNGEON_ELEMENT_WALL ||
           !wall || open || !M11_GameView_ProbeViewportRenderMetadata(s,poses[i].forward,
               poses[i].side,NULL,NULL,NULL,&ordinal,NULL,NULL,NULL) || ordinal!=-1)return 0;
        Dm1ModernCamera camera={0};
        camera.x=x+0.5f;camera.z=z+0.5f;
        camera.yawRadians=(dir-1)*1.570796327f;camera.fieldOfViewRadians=1.10f;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        sideTerrain[0]=(LateralTerrain){DUNGEON_ELEMENT_FAKEWALL,mx,mz,poses[i].side<=0};
#endif
        if(!M11_Dm1ModernLateralSourceVisible(s,&camera) ||
           !lateral_center_unchanged(s,indexed,rgba))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        sideTerrain[0].kind=0;
#endif
        unsigned char *tile=&d->tiles[m].squareData[mx*d->maps[m].height+mz];
        if(!i || plate){
            /* Independently check the queue on both backends. Neither
             * a stale grid nor a newly opened square can reuse the image. */
            static Dm1ModernScene grid;
            const struct DungeonMapDesc_Compat *map=&d->maps[m];
            dm1_modern_scene_init(&grid);
            for(int j=0;j<map->height;j++)for(int k=0;k<map->width;k++){
                int cell=d->tiles[m].squareData[k*map->height+j];
                int corridor=(cell>>5)==DUNGEON_ELEMENT_CORRIDOR;
                if(!dm1_modern_scene_set_cell(&grid,k,j,!corridor,0))return 0;
                grid.sourceClass[j][k]=corridor;
            }
            if(!M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f))return 0;
            grid.solid[mz][mx]=0;
            if(M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f))return 0;
            grid.solid[mz][mx]=1;
            *tile=square|4;
            int reused=M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f);
            *tile=square;
            if(reused)return 0;
            if(plate){
                struct DungeonThings_Compat *t=s->world.things;
                int index=THING_GET_INDEX(plate);
                if(!t->sensors || index>=t->sensorCount ||
                   F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,m,sx,sz)!=plate ||
                   t->sensors[index].sensorType!=(m==5?6:3) ||
                   t->sensors[index].ornamentOrdinal ||
                   t->sensors[index].next!=(m==3?0xc7c:THING_ENDOFLIST) ||
                   M11_GameView_GetFloorOrnamentOrdinal(s,m==10,m==3?-1:m==10))return 0;
                grid.sourceClass[sz][sx]=2;
                reused=M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f);
                grid.sourceClass[sz][sx]=1;
                grid.sourceClass[mz][mx]=1;
                reused|=M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f);
                grid.sourceClass[mz][mx]=0;
                t->sensors[index].ornamentOrdinal=1;
                reused|=M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f);
                t->sensors[index].ornamentOrdinal=0;
                if(m==3){
                    /* A generator may stand alone. Neither a mixed
                     * pair nor a third C003 has a wall-side witness. */
                    unsigned char *tail=t->rawThingData[THING_TYPE_SENSOR]+
                        0x7c*s_thingDataByteCount[THING_TYPE_SENSOR];
                    struct DungeonSensor_Compat *last=&t->sensors[0x7c];
                    if(last->next!=THING_ENDOFLIST || last->sensorType!=3 ||
                       last->ornamentOrdinal)return 0;
                    unsigned char type=tail[2];
                    tail[2]=(type&0x80)|6;last->sensorType=6;
                    reused|=M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f);
                    tail[2]=type;last->sensorType=3;
                    tail[0]=9;tail[1]=0x0c;last->next=0x0c09;
                    reused|=M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f);
                    tail[0]=0xfe;tail[1]=0xff;last->next=THING_ENDOFLIST;
                }
                if(reused || !M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f))return 0;
                if(m==10){
                    /* MOVESENS.C F0276:1674 and TIMELINE.C F0242:820-868.
                     * Trip the original once-only C003. Return to the same
                     * pose with the old scene to test cache invalidation. */
                    if(!t->sensors[index].onceOnly || t->sensors[index].targetMapX!=mx ||
                       t->sensors[index].targetMapY!=mz)return 0;
                    torch_walk(s,"35");
                    if(s->world.party.mapX!=sx || s->world.party.mapY!=sz ||
                       *tile!=0xc4 || t->sensors[index].sensorType)return 0;
                    torch_walk(s,"21");
                    M11_GameView_Draw(s,indexed,320,200);
                    if(s->world.party.mapIndex!=m || s->world.party.mapX!=x ||
                       s->world.party.mapY!=z || s->world.party.direction!=dir ||
                       *tile!=0xc4 || M11_Dm1ModernLateralSourceVisible(s,&camera) ||
                       M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f))return 0;
                    continue;
                }
            }
        }
        /* Negative controls change one source condition at a time. */
        *tile=square|4;
        int accepted=M11_Dm1ModernLateralSourceVisible(s,&camera);
        *tile=square|DUNGEON_SQUARE_MASK_THING_LIST;
        accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
        *tile=square;
        if(accepted || !M11_Dm1ModernLateralSourceVisible(s,&camera))return 0;
        if(m==3 && !plate){
            /* A right strafe enters the closed imaginary wall. Do
             * not render side rays from inside it. Step back out. */
            torch_walk(s,"3");
            M11_GameView_Draw(s,indexed,320,200);
            camera.x-=1.0f;
            if(s->world.party.mapX!=7 || s->world.party.mapY!=18 || *tile!=square ||
               M11_Dm1ModernLateralSourceVisible(s,&camera))return 0;
            torch_walk(s,"1");
            M11_GameView_Draw(s,indexed,320,200);
            camera.x+=1.0f;
            if(s->world.party.mapX!=8 || s->world.party.mapY!=18 || *tile!=square ||
               !M11_Dm1ModernLateralSourceVisible(s,&camera))return 0;
        }
    }
    printf("PC34 32:9 closed walls, map 3 strafe, plate and map 10 opening\n");
    return 1;
}

/* Original PC34 teleporter squares. F0172:2684-2689 shows the
 * ordinary corridor floor when either of the two flags is clear. */
static int lateral_teleporter_check(M11_GameViewState *s,const char *archive,
                                     uint8_t *indexed,uint8_t *rgba)
{
    static const struct { int map,x,z,tx,tz,thing,square,scope; } poses[]={
        {1,18,22,18,21,0x412,0xb8,1},
        {2, 2, 4, 3, 4,0x418,0xb8,3},
        {3,23,16,23,15,0x46a,0xb4,1},
        {9, 7, 9, 8, 9,0x472,0xb8,3}
    };
    for(size_t i=0;i<sizeof(poses)/sizeof(poses[0]);i++){
        M11_GameView_Shutdown(s);
        M11_GameView_Init(s);
        if(!M11_GameView_StartDm1(s,archive))return 0;
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        const struct DungeonDatState_Compat *d=s->world.dungeon;
        struct DungeonThings_Compat *t=s->world.things;
        int m=poses[i].map,x=poses[i].x,z=poses[i].z,tx=poses[i].tx,tz=poses[i].tz;
        /* The party is already on this map. A pending map entry
         * would reapply a self-targeting teleporter after input. */
        s->world.partyMapIndex=s->world.party.mapIndex=s->world.newPartyMapIndex=m;
        s->world.party.mapX=x;s->world.party.mapY=z;s->world.party.direction=0;
        M11_GameView_Draw(s,indexed,320,200);
        unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,m,tx,tz);
        unsigned char *tile=&d->tiles[m].squareData[tx*d->maps[m].height+tz];
        int idx=THING_GET_INDEX(thing),front=tx==x;
        if(thing!=poses[i].thing || *tile!=poses[i].square ||
           !t->teleporters || idx>=t->teleporterCount || !t->rawThingData[THING_TYPE_TELEPORTER] ||
           idx>=t->thingCounts[THING_TYPE_TELEPORTER] || t->teleporters[idx].scope!=poses[i].scope ||
           t->teleporters[idx].next!=THING_ENDOFLIST || dm1_v1_field_square_is_visible_open_pc34(*tile) ||
           M11_GameView_GetFloorOrnamentOrdinal(s,front,!front))return 0;
        Dm1ModernCamera camera={0};
        camera.x=x+0.5f;camera.z=z+0.5f;
        camera.yawRadians=-1.570796327f;camera.fieldOfViewRadians=1.10f;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        sideTerrain[0]=(LateralTerrain){DUNGEON_ELEMENT_TELEPORTER,tx,tz,front};
#endif
        if(!M11_Dm1ModernLateralSourceVisible(s,&camera) ||
           !lateral_center_unchanged(s,indexed,rgba))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        sideTerrain[0].kind=0;
#endif
        /* A visible field, a successor in either record, and a
         * footprint all need a writer absent from the side pass. */
        *tile|=DM1_FIELD_TELEPORTER_OPEN_MASK_PC34|DM1_FIELD_TELEPORTER_VISIBLE_MASK_PC34;
        int accepted=M11_Dm1ModernLateralSourceVisible(s,&camera);
        *tile=poses[i].square;
        t->teleporters[idx].next=thing;
        accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
        t->teleporters[idx].next=THING_ENDOFLIST;
        unsigned char *raw=t->rawThingData[THING_TYPE_TELEPORTER]+idx*s_thingDataByteCount[THING_TYPE_TELEPORTER];
        unsigned char saved=raw[0];raw[0]=0;
        accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
        raw[0]=saved;
        DM1_V1_NeedsScentListPc34Compat scents=s->championScents;
        int first=s->world.magic.firstScentIndex,last=s->world.magic.lastScentIndex;
        s->championScents.count=1;
        s->championScents.entries[0]=(DM1_V1_NeedsScentPc34Compat){tx,tz,m,1};
        s->world.magic.firstScentIndex=0;s->world.magic.lastScentIndex=1;
        accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
        s->championScents=scents;
        s->world.magic.firstScentIndex=first;s->world.magic.lastScentIndex=last;
        if(accepted || !M11_Dm1ModernLateralSourceVisible(s,&camera))return 0;
        /* MOVESENS.C F0267:488-535. The self-target on map 2
         * rotates the party once. Map 9 moves the party to (14,12). */
        torch_walk(s,front?"5":"3");
        M11_GameView_Draw(s,indexed,320,200);
        if(s->world.party.mapIndex!=m || s->world.party.direction!=(m==2?1:0) ||
           s->world.party.mapX!=(m==9?14:tx) ||
           s->world.party.mapY!=(m==9?12:tz))return 0;
        if(m!=9){
            camera.x=tx+0.5f;camera.z=tz+0.5f;
            camera.yawRadians=(s->world.party.direction-1)*1.570796327f;
            if(M11_Dm1ModernLateralSourceVisible(s,&camera))return 0;
        }
    }
    printf("PC34 32:9 hidden and closed teleporter corridors, map 9 strafe to (14,12)\n");
    return 1;
}

/* Two invisible teleporters on opposite sides (maps 2 and 9) or one
 * behind the other (map 4). Block each path separately in lateral_gpu. */
static int lateral_portal_pair_check(M11_GameViewState *s,const char *archive,
                                      uint8_t *indexed,uint8_t *rgba)
{
    static const struct { int map,x,z,dir,tx[2],tz[2],thing[2]; } poses[]={
        {2,4,4,0,{3,5},{4,4},{0x418,0x47f}},
        {4,23,17,0,{24,24},{17,16},{0x447,0x446}},
        {9,7,10,1,{8,8},{9,11},{0x472,0x471}}
    };
    for(size_t i=0;i<sizeof(poses)/sizeof(poses[0]);i++){
        M11_GameView_Shutdown(s);
        M11_GameView_Init(s);
        if(!M11_GameView_StartDm1(s,archive))return 0;
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        const struct DungeonDatState_Compat *d=s->world.dungeon;
        struct DungeonThings_Compat *t=s->world.things;
        int m=poses[i].map,x=poses[i].x,z=poses[i].z,dir=poses[i].dir;
        s->world.partyMapIndex=s->world.party.mapIndex=s->world.newPartyMapIndex=m;
        s->world.party.mapX=x;s->world.party.mapY=z;s->world.party.direction=dir;
        M11_GameView_Draw(s,indexed,320,200);
        Dm1ModernCamera camera={0};
        camera.x=x+0.5f;camera.z=z+0.5f;
        camera.yawRadians=(dir-1)*1.570796327f;camera.fieldOfViewRadians=1.10f;
        if(!M11_Dm1ModernLateralSourceVisible(s,&camera))return 0;
        for(int k=0;k<2;k++){
            int tx=poses[i].tx[k],tz=poses[i].tz[k];
            int slot=F0510_DUNGEON_GetSquareFirstThingIndex_Compat(d,m,tx,tz);
            unsigned char *tile=&d->tiles[m].squareData[tx*d->maps[m].height+tz];
            if(*tile!=0xb8 || !t->squareFirstThings || slot<0 || slot>=t->squareFirstThingCount ||
               t->squareFirstThings[slot]!=poses[i].thing[k])return 0;
            /* An alias or a visible field in either square disqualifies both. */
            t->squareFirstThings[slot]=poses[i].thing[1-k];
            int accepted=M11_Dm1ModernLateralSourceVisible(s,&camera);
            t->squareFirstThings[slot]=poses[i].thing[k];
            *tile=0xbc;
            accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
            *tile=0xb4;
            accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
            *tile=0xb8;
            if(accepted || !M11_Dm1ModernLateralSourceVisible(s,&camera))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            sideTerrain[k]=(LateralTerrain){DUNGEON_ELEMENT_TELEPORTER,tx,tz,m!=4 && !k};
#endif
        }
        if(!lateral_center_unchanged(s,indexed,rgba))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        memset(sideTerrain,0,sizeof(sideTerrain));
#endif
        if(m==2){
            /* The east pad sets an absolute direction, south. */
            torch_walk(s,"3");
            if(s->world.party.mapX!=5 || s->world.party.mapY!=4 || s->world.party.direction!=2)
                return 0;
        }else if(m==4){
            /* An actual third teleporter at (24,15) exceeds the bound. */
            torch_walk(s,"5566");
            M11_GameView_Draw(s,indexed,320,200);
            camera.z=15.5f;camera.yawRadians=1.570796327f;
            if(s->world.party.mapX!=23 || s->world.party.mapY!=15 || s->world.party.direction!=2 ||
               F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,m,24,15)!=0x445 ||
               M11_GameView_GetDm1FloorItemDrawCount() ||
               M11_Dm1ModernLateralSourceVisible(s,&camera))return 0;
        }
    }
    printf("PC34 32:9 independent teleporter pairs on maps 2, 4 and 9\n");
    return 1;
}

static int lateral_plain_floor_grid(Dm1ModernScene *grid,const struct DungeonDatState_Compat *d,int m)
{
    const struct DungeonMapDesc_Compat *map=&d->maps[m];
    const unsigned char *tiles=d->tiles[m].squareData;
    dm1_modern_scene_init(grid);
    for(int j=0;j<map->height;j++)for(int k=0;k<map->width;k++){
        int cell=tiles[k*map->height+j];
        int floor=(cell>>5)==DUNGEON_ELEMENT_CORRIDOR || cell==0x40 || cell==0x44;
        if(!dm1_modern_scene_set_cell(grid,k,j,!floor,0))return 0;
        grid->sourceClass[j][k]=floor;
    }
    return 1;
}

/* Walk from the PC34 start. Unlike a wall inscription, these C002
 * champion records sit in corridors and F0172 passes over them.
 * Block the first one or two off-centre squares in a control grid. */
static int lateral_hall_record_check(M11_GameViewState *s,const char *archive,
                                     uint8_t *indexed,uint8_t *rgba)
{
    static const struct {
        const char *input;
        int x,z,dir,count;
        struct { int x,z,thing; } record[4];
    } route[]={
        {"5555111222221151151555553354",7,10,1,1,{{7,9,0x801}}},
        {"33534",8,13,0,2,{{7,13,0x802},{9,13,0x808}}},
        {"322335356",12,13,1,4,{{13,12,0x811},{13,14,0x812},{14,12,0x815},{12,13,0x810}}},
        {"5511112234",12,10,0,3,{{11,10,0x80b},{9,9,0x807},{12,9,0x80f}}}
    };
    M11_GameView_Shutdown(s);
    M11_GameView_Init(s);
    if(!M11_GameView_StartDm1(s,archive))return 0;
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    const struct DungeonDatState_Compat *d=s->world.dungeon;
    struct DungeonThings_Compat *t=s->world.things;
    if(s->world.party.mapIndex || s->world.party.mapX!=1 || s->world.party.mapY!=3 ||
       s->world.party.direction!=2 || !t->textStrings || t->textStringCount<=0x15 ||
       !t->rawThingData[THING_TYPE_TEXTSTRING] || t->thingCounts[THING_TYPE_TEXTSTRING]<=0x15)
        return 0;
    static Dm1ModernScene grid;
    if(!lateral_plain_floor_grid(&grid,d,0))return 0;
    for(size_t i=0;i<sizeof(route)/sizeof(route[0]);i++){
        torch_walk(s,route[i].input);
        M11_GameView_Draw(s,indexed,320,200);
        int x=route[i].x,z=route[i].z,dir=route[i].dir;
        if(s->world.party.mapIndex || s->world.party.mapX!=x ||
           s->world.party.mapY!=z || s->world.party.direction!=dir)return 0;
        Dm1ModernCamera camera={0};
        camera.x=x+0.5f;camera.z=z+0.5f;
        camera.yawRadians=(dir-1)*1.570796327f;camera.fieldOfViewRadians=1.10f;
        if(!M11_Dm1ModernLateralSourceVisible(s,&camera) ||
           !M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f))return 0;
        for(int k=0;k<route[i].count;k++){
            int tx=route[i].record[k].x,tz=route[i].record[k].z,thing=route[i].record[k].thing;
            int idx=THING_GET_INDEX(thing),forward=dir?tx-x:z-tz,side=dir?tz-z:tx-x;
            unsigned char *tile=d->tiles[0].squareData+tx*d->maps[0].height+tz;
            struct DungeonTextString_Compat *record=&t->textStrings[idx];
            unsigned char *raw=t->rawThingData[THING_TYPE_TEXTSTRING]+
                idx*s_thingDataByteCount[THING_TYPE_TEXTSTRING];
            if(*tile!=0x30 || F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,0,tx,tz)!=thing ||
               record->next!=THING_ENDOFLIST || record->visible || (raw[2]&1) ||
               M11_GameView_GetFloorOrnamentOrdinal(s,forward,side))return 0;
            /* Both the decoded timeline state and the compact record
             * must stay invisible. Neither alone can authorize reuse. */
            record->visible=1;
            int reused=M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f);
            raw[2]|=1;
            reused|=M11_Dm1ModernLateralSourceVisible(s,&camera);
            record->visible=0;
            reused|=M11_Dm1ModernLateralSourceVisible(s,&camera);
            raw[2]&=0xfe;
            grid.sourceClass[tz][tx]=2;
            reused|=M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f);
            grid.sourceClass[tz][tx]=1;
            *tile=0x38;
            reused|=M11_Dm1ModernLateralSourceVisible(s,&camera);
            *tile=0x30;
            if(reused)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            if(!k || (k==1 && side>0))
                sideTerrain[k]=(LateralTerrain){LATERAL_HALL_RECORD,tx,tz,side<0};
#endif
        }
        if(!i){
            unsigned char *raw=t->rawThingData[THING_TYPE_TEXTSTRING]+
                s_thingDataByteCount[THING_TYPE_TEXTSTRING];
            raw[0]=0x02;raw[1]=0x08;
            int reused=M11_Dm1ModernLateralSourceVisible(s,&camera);
            raw[0]=0xfe;raw[1]=0xff;
            raw[2]^=8;
            reused|=M11_Dm1ModernLateralSourceVisible(s,&camera);
            raw[2]^=8;
            s->mirrorCatalogAvailable=0;
            reused|=M11_Dm1ModernLateralSourceVisible(s,&camera);
            s->mirrorCatalogAvailable=1;
            DM1_V1_NeedsScentListPc34Compat saved=s->championScents;
            int a=s->world.magic.firstScentIndex,b=s->world.magic.lastScentIndex;
            s->championScents.count=1;
            s->championScents.entries[0]=(DM1_V1_NeedsScentPc34Compat){7,9,0,1};
            s->world.magic.firstScentIndex=0;s->world.magic.lastScentIndex=1;
            reused|=M11_Dm1ModernLateralSourceVisible(s,&camera);
            s->championScents=saved;
            s->world.magic.firstScentIndex=a;s->world.magic.lastScentIndex=b;
            if(reused)return 0;
        }
        if(!lateral_center_unchanged(s,indexed,rgba))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        memset(sideTerrain,0,sizeof(sideTerrain));
#endif
    }
    /* A mirror facing the party still owns the original click targets. */
    torch_walk(s,"53335555551");
    M11_GameView_Draw(s,indexed,320,200);
    Dm1ModernCamera front={0};
    front.x=14.5f;front.z=3.5f;front.yawRadians=-1.570796327f;front.fieldOfViewRadians=1.10f;
    int left=M11_DM1_MOUSE_MASK_LEFT;
    if(s->world.party.mapX!=14 || s->world.party.mapY!=3 || s->world.party.direction ||
       M11_Dm1ModernLateralSourceVisible(s,&front) ||
       !pointer_click(s,indexed,112,83,left) || s->candidateMirrorOrdinal!=5 ||
       !pointer_click(s,indexed,130,115,left) || s->world.party.championCount!=1)return 0;
    printf("PC34 32:9 Hall corridor records, native walk and mirror recruitment\n");
    return 1;
}

/* F0172 handles the wall face and unmarked floor independently.
 * Map 2's native strafe moves the wall between the left and right bands.
 * On map 11, step onto the plate and turn to face the blank wall. */
static int lateral_wall_plate_check(M11_GameViewState *s,const char *archive,
                                    uint8_t *indexed,uint8_t *rgba)
{
    static const struct {
        int m,x,z,dir,wx,wz,wall,ordinal,sx,sz,plate;
        const char *input;
    } poses[]={
        {2,23,28,2,23,29,0x8c0c,5,24,28,0x0e21,"1"},
        {9,25,28,3,24,29,0xcd22,12,24,27,0x0dd9,""},
        {11,22,8,0,21,7,0x0c73,14,22,7,0x0dd7,"54"}
    };
    for(size_t i=0;i<sizeof(poses)/sizeof(poses[0]);i++){
        M11_GameView_Shutdown(s);
        M11_GameView_Init(s);
        if(!M11_GameView_StartDm1(s,archive))return 0;
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        int left=M11_DM1_MOUSE_MASK_LEFT;
        torch_walk(s,"5555511122222115115111112166");
        if(!pointer_click(s,indexed,112,83,left) || s->candidateMirrorOrdinal!=5 ||
           !pointer_click(s,indexed,130,115,left) || s->world.party.championCount!=1)return 0;
        int m=poses[i].m,wx=poses[i].wx,wz=poses[i].wz,wall=poses[i].wall;
        int sx=poses[i].sx,sz=poses[i].sz,plate=poses[i].plate;
        s->world.partyMapIndex=s->world.party.mapIndex=s->world.newPartyMapIndex=m;
        s->world.party.mapX=poses[i].x;s->world.party.mapY=poses[i].z;
        s->world.party.direction=poses[i].dir;
        const struct DungeonDatState_Compat *d=s->world.dungeon;
        struct DungeonThings_Compat *t=s->world.things;
        int wi=THING_GET_INDEX(wall),si=THING_GET_INDEX(plate);
        if(!t->squareFirstThings || !t->sensors ||
           wi>=t->sensorCount || si>=t->sensorCount ||
           F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,m,sx,sz)!=plate ||
           t->sensors[wi].sensorType!=(m==2?4:1) ||
           t->sensors[wi].ornamentOrdinal!=poses[i].ordinal ||
           t->sensors[si].sensorType!=(m==2?6:3) || t->sensors[si].ornamentOrdinal)return 0;
        static Dm1ModernScene grid;
        if(!lateral_plain_floor_grid(&grid,d,m))return 0;
        for(int k=0;k<(*poses[i].input?2:1);k++){
            if(k)torch_walk(s,poses[i].input);
            M11_GameView_Draw(s,indexed,320,200);
            int x=k?sx:poses[i].x,z=k?sz:poses[i].z,dir=k && m==11?3:poses[i].dir;
            if(s->world.party.mapIndex!=m || s->world.party.mapX!=x ||
               s->world.party.mapY!=z || s->world.party.direction!=dir ||
               M11_GameView_GetDm1FloorItemDrawCount())return 0;
            /* A trigger can move the packed first-Thing slots. Resolve
             * the wall anew before moving its fitting in the control. */
            int slot=F0510_DUNGEON_GetSquareFirstThingIndex_Compat(d,m,wx,wz);
            if(slot<0 || slot>=t->squareFirstThingCount || t->squareFirstThings[slot]!=wall ||
               F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,m,sx,sz)!=plate)return 0;
            static const int dx[]={0,1,0,-1},dz[]={-1,0,1,0};
            int side=(wz-z)*dx[dir]-(wx-x)*dz[dir],mx,mz,element,ordinal;
            int forward=(sx-x)*dx[dir]+(sz-z)*dz[dir];
            int across=(sz-z)*dx[dir]-(sx-x)*dz[dir];
            if(!M11_GameView_ProbeViewportRenderMetadata(s,1,side,&mx,&mz,&element,
                    &ordinal,NULL,NULL,NULL) || mx!=wx || mz!=wz ||
               element!=DUNGEON_ELEMENT_WALL || ordinal!=-1 ||
               M11_GameView_GetFloorOrnamentOrdinal(s,forward,across))return 0;
            Dm1ModernCamera camera={0};
            camera.x=x+0.5f;camera.z=z+0.5f;
            camera.yawRadians=(dir-1)*1.570796327f;camera.fieldOfViewRadians=1.10f;
            if(!M11_Dm1ModernLateralSourceVisible(s,&camera) ||
               !M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f))return 0;
            grid.sourceClass[wz][wx]=1;
            int reused=M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f);
            grid.sourceClass[wz][wx]=0;
            grid.sourceClass[sz][sx]=2;
            reused|=M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f);
            grid.sourceClass[sz][sx]=1;
            unsigned char *raw=t->rawThingData[THING_TYPE_SENSOR]+si*s_thingDataByteCount[THING_TYPE_SENSOR];
            unsigned char saved=raw[5];
            raw[5]|=0x10;t->sensors[si].ornamentOrdinal=1;
            reused|=M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f);
            raw[5]=saved;t->sensors[si].ornamentOrdinal=0;
            /* The other unmarked sensor type is not a verified pair. */
            unsigned char type=raw[2];
            t->sensors[si].sensorType=m==2?3:6;
            raw[2]=(type&0x80)|t->sensors[si].sensorType;
            reused|=M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f);
            raw[2]=type;t->sensors[si].sensorType=type&0x7f;
            /* Move only the fitting to the face towards the same camera. */
            t->squareFirstThings[slot]=(wall&0x3fff)|((dir^2)<<14);
            reused|=M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f);
            if(!side && (!M11_GameView_ProbeViewportRenderMetadata(s,1,0,NULL,NULL,NULL,
                 &ordinal,NULL,NULL,NULL) || ordinal!=poses[i].ordinal))reused=1;
            t->squareFirstThings[slot]=wall;
            if(reused)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            sideTerrain[0]=(LateralTerrain){LATERAL_WALL_FITTING,wx,wz,side<=0};
#endif
            if(!lateral_center_unchanged(s,indexed,rgba))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            sideTerrain[0].kind=0;
#endif
        }
    }
    printf("PC34 32:9 hidden wall fittings with unmarked floor sensors on maps 2, 9 and 11\n");
    return 1;
}

/* F0172:2628-2650. These bare closed pits have no floor sprite.
 * Use the real F0267 input path to step onto map 11's first cover. */
static int lateral_pit_check(M11_GameViewState *s,const char *archive,
                              uint8_t *indexed,uint8_t *rgba)
{
    static const struct { int map,x,z,dir,first,count,square; } poses[]={
        {7,8,16,0,15,1,0x40},
        {11,9,26,0,26,1,0x44},
        {11,9,27,1,26,4,0x44},
        {11,11,26,3,26,4,0x44}
    };
    for(size_t i=0;i<sizeof(poses)/sizeof(poses[0]);i++){
        M11_GameView_Shutdown(s);
        M11_GameView_Init(s);
        if(!M11_GameView_StartDm1(s,archive))return 0;
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        const struct DungeonDatState_Compat *d=s->world.dungeon;
        int m=poses[i].map,x=poses[i].x,z=poses[i].z,dir=poses[i].dir;
        int first=poses[i].first,count=poses[i].count;
        /* The party plate requires a recruited champion. */
        if(dir==3){
            int left=M11_DM1_MOUSE_MASK_LEFT;
            torch_walk(s,"5555511122222115115111112166");
            if(!pointer_click(s,indexed,112,83,left) || s->candidateMirrorOrdinal!=5 ||
               !pointer_click(s,indexed,130,115,left) || s->world.party.championCount!=1)return 0;
        }
        s->world.partyMapIndex=s->world.party.mapIndex=s->world.newPartyMapIndex=m;
        s->world.party.mapX=x;s->world.party.mapY=z;s->world.party.direction=dir;
        M11_GameView_Draw(s,indexed,320,200);
        Dm1ModernCamera camera={0};
        camera.x=x+0.5f;camera.z=z+0.5f;
        camera.yawRadians=(dir-1)*1.570796327f;camera.fieldOfViewRadians=1.10f;
        const struct DungeonMapDesc_Compat *map=&d->maps[m];
        unsigned char *tiles=d->tiles[m].squareData;
        unsigned char *pit=tiles+10*map->height+first;
        for(int k=0;k<count;k++){
            struct Dm1V1PitResult result;
            if(pit[k]!=poses[i].square ||
               !DM1_V1_Collision_DetectPit(d,m,10,first+k,&result) ||
               result.code!=DM1_PIT_CLOSED || M11_GameView_Dm1CeilingPitAt(s,10,first+k))
                return 0;
        }
        if(dir==3){
            /* From (11,26,W), back up and strafe onto the real C003
             * plate (12,25). Return to the same pose without editing
             * the map. All four openings must now suppress the bands. */
            if(!M11_Dm1ModernLateralSourceVisible(s,&camera) ||
               !lateral_center_unchanged(s,indexed,rgba))return 0;
            torch_walk(s,"23");
            if(s->world.party.mapX!=12 || s->world.party.mapY!=25)return 0;
            for(int k=0;k<count;k++)if(pit[k]!=0x4c)return 0;
            torch_walk(s,"15");
            M11_GameView_Draw(s,indexed,320,200);
            if(s->world.party.mapIndex!=m || s->world.party.mapX!=x ||
               s->world.party.mapY!=z || s->world.party.direction!=dir ||
               M11_GameView_GetDm1FloorItemDrawCount() ||
               M11_Dm1ModernLateralSourceVisible(s,&camera))return 0;
            continue;
        }
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        sideTerrain[0]=(LateralTerrain){DUNGEON_ELEMENT_PIT,10,first,count==4};
        if(count==4)sideTerrain[1]=(LateralTerrain){DUNGEON_ELEMENT_PIT,10,first+2,0};
#endif
        if(!M11_Dm1ModernLateralSourceVisible(s,&camera) ||
           !lateral_center_unchanged(s,indexed,rgba))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        memset(sideTerrain,0,sizeof(sideTerrain));
#endif
        /* The cached scene stays unchanged while a source pit opens.
         * Even the far end of the row must invalidate both bands. */
        static Dm1ModernScene grid;
        if(!lateral_plain_floor_grid(&grid,d,m))return 0;
        if(!M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f))return 0;
        for(int k=0;k<count;k++){
            pit[k]|=DM1_PIT_MASK_OPEN;
            int reused=M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f);
            pit[k]=poses[i].square|DUNGEON_SQUARE_MASK_THING_LIST;
            reused|=M11_Dm1ModernLateralSourceVisible(s,&camera);
            pit[k]=poses[i].square;
            if(reused)return 0;
        }
        grid.sourceClass[first][10]=2;
        if(M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f))return 0;
        if(m==7){
            /* F0154 maps this square to (25,21) on map 6. Temporarily
             * add a ceiling opening, then restore the original stone. */
            unsigned char *above=&d->tiles[6].squareData[25*d->maps[6].height+21];
            if(*above!=0)return 0;
            *above=0x48;
            int accepted=M11_GameView_Dm1CeilingPitAt(s,10,first)!=1 ||
                         M11_Dm1ModernLateralSourceVisible(s,&camera);
            *above=0;
            DM1_V1_NeedsScentListPc34Compat scents=s->championScents;
            int a=s->world.magic.firstScentIndex,b=s->world.magic.lastScentIndex;
            s->championScents.count=1;
            s->championScents.entries[0]=(DM1_V1_NeedsScentPc34Compat){10,first,m,1};
            s->world.magic.firstScentIndex=0;s->world.magic.lastScentIndex=1;
            accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
            s->championScents=scents;
            s->world.magic.firstScentIndex=a;s->world.magic.lastScentIndex=b;
            if(accepted || !M11_Dm1ModernLateralSourceVisible(s,&camera))return 0;
        }else if(count==1){
            torch_walk(s,"3");
            M11_GameView_Draw(s,indexed,320,200);
            camera.x+=1.0f;
            if(s->world.party.mapIndex!=11 || s->world.party.mapX!=10 ||
               s->world.party.mapY!=26 || s->world.party.direction || *pit!=0x44 ||
               !M11_Dm1ModernLateralSourceVisible(s,&camera) ||
               !lateral_center_unchanged(s,indexed,rgba))return 0;
        }
    }
    printf("PC34 32:9 closed pits, map 11 strafe and four-cover row\n");
    return 1;
}

/* Native map 7 after controlled placement. Entering the C003 plate
 * starts the C006 generator. Backing off the plate opens the pit. */
static int lateral_pit_plate_check(M11_GameViewState *s,const char *archive,
                                    uint8_t *indexed,uint8_t *rgba)
{
    M11_GameView_Shutdown(s);
    M11_GameView_Init(s);
    if(!M11_GameView_StartDm1(s,archive))return 0;
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    int left=M11_DM1_MOUSE_MASK_LEFT;
    torch_walk(s,"5555511122222115115111112166");
    if(!pointer_click(s,indexed,112,83,left) || s->candidateMirrorOrdinal!=5 ||
       !pointer_click(s,indexed,130,115,left) || s->world.party.championCount!=1)return 0;
    s->world.partyMapIndex=s->world.party.mapIndex=s->world.newPartyMapIndex=7;
    s->world.party.mapX=21;s->world.party.mapY=16;s->world.party.direction=2;
    const struct DungeonDatState_Compat *d=s->world.dungeon;
    struct DungeonThings_Compat *t=s->world.things;
    if(!t->sensors || t->sensorCount<=0xf5 ||
       F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,7,24,20)!=0xcf1 ||
       F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,7,20,17)!=0xcf5 ||
       t->sensors[0xf1].sensorType!=6 || t->sensors[0xf5].sensorType!=3 ||
       t->sensors[0xf1].next!=THING_ENDOFLIST || t->sensors[0xf5].next!=THING_ENDOFLIST ||
       t->sensors[0xf1].ornamentOrdinal || t->sensors[0xf5].ornamentOrdinal)return 0;
    const unsigned char *pit=d->tiles[7].squareData+21*d->maps[7].height+17;
    static Dm1ModernScene grid;
    if(*pit!=0x40 || !lateral_plain_floor_grid(&grid,d,7))return 0;
    static const struct { const char *input; int x,z,dir,plate; } route[]={
        {"",21,16,2,0xcf1},     /* Generator only. */
        {"5",21,17,2,0},        /* Two separate sensor squares. */
        {"66",21,17,0,0xcf5},   /* Plate only. */
        {"16",20,17,1,0xcf5},   /* Spawn outside the side rays. */
        {"25",20,17,1,0}        /* Identical camera, open pit. */
    };
    for(size_t i=0;i<sizeof(route)/sizeof(route[0]);i++){
        torch_walk(s,route[i].input);
        M11_GameView_Draw(s,indexed,320,200);
        int x=route[i].x,z=route[i].z,dir=route[i].dir,plate=route[i].plate;
        if(s->world.party.mapIndex!=7 || s->world.party.mapX!=x || s->world.party.mapY!=z ||
           s->world.party.direction!=dir || M11_GameView_GetDm1FloorItemDrawCount() ||
           *pit!=(i==4?0x48:0x40))return 0;
        if(i==3 && (t->sensors[0xf1].sensorType!=0 ||
           t->sensors[0xf1].next!=0x10b6 || M11_GameView_GetFloorOrnamentOrdinal(s,0,0)))return 0;
        Dm1ModernCamera camera={0};
        camera.x=x+0.5f;camera.z=z+0.5f;
        camera.yawRadians=(dir-1)*1.570796327f;camera.fieldOfViewRadians=1.10f;
        if(M11_Dm1ModernLateralSourceVisible(s,&camera)!=!!plate ||
           M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f)!=!!plate)return 0;
        if(!plate)continue;
        int sx=plate==0xcf1?24:20,sz=plate==0xcf1?20:17;
        grid.sourceClass[sz][sx]=2;
        int reused=M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f);
        grid.sourceClass[sz][sx]=1;
        t->sensors[THING_GET_INDEX(plate)].ornamentOrdinal=1;
        reused|=M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f);
        t->sensors[THING_GET_INDEX(plate)].ornamentOrdinal=0;
        if(reused)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(x!=21 || z!=17)sideTerrain[0]=(LateralTerrain){DUNGEON_ELEMENT_PIT,21,17,1};
#endif
        if(!lateral_center_unchanged(s,indexed,rgba))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        sideTerrain[0].kind=0;
#endif
    }
    printf("PC34 32:9 closed pit with map 7 plate and generator, native opening\n");
    return 1;
}

/* Native PC34 bare terrain. At 450 high the central 720 pixels and
 * the two full 440-pixel bands make the crop independently measurable. */
static int lateral_crop_check(M11_GameViewState *s,const char *archive,
                              uint8_t *indexed,uint8_t *rgba)
{
    static const struct { int map,x,z,dir,tx,tz,square,w; } poses[]={
        {1, 6,27,1, 6,26,0x68,800},
        {2,11, 1,2,15, 3,0x48,1066},
        {12,12,16,0,19,13,0x48,1200}
    };
    for(size_t i=0;i<sizeof(poses)/sizeof(poses[0]);i++){
        M11_GameView_Shutdown(s);
        M11_GameView_Init(s);
        if(!M11_GameView_StartDm1(s,archive))return 0;
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        const struct DungeonDatState_Compat *d=s->world.dungeon;
        int m=poses[i].map,x=poses[i].x,z=poses[i].z,dir=poses[i].dir;
        int tx=poses[i].tx,tz=poses[i].tz;
        s->world.partyMapIndex=s->world.party.mapIndex=s->world.newPartyMapIndex=m;
        s->world.party.mapX=x;s->world.party.mapY=z;s->world.party.direction=dir;
        Dm1ModernCamera camera={0};
        camera.x=x+0.5f;camera.z=z+0.5f;
        camera.yawRadians=(dir-1)*1.570796327f;camera.fieldOfViewRadians=1.10f;
        const struct DungeonMapDesc_Compat *map=&d->maps[m];
        unsigned char *tiles=d->tiles[m].squareData;
        unsigned char *tile=tiles+tx*map->height+tz;
        if(*tile!=poses[i].square)return 0;
        static Dm1ModernScene grid;
        dm1_modern_scene_init(&grid);
        for(int j=0;j<map->height;j++)for(int k=0;k<map->width;k++){
            int kind=tiles[k*map->height+j]>>5;
            if(!dm1_modern_scene_set_cell(&grid,k,j,kind==0,0))return 0;
            grid.sourceClass[j][k]=kind;
        }
        /* At 3x, stair column 375 neighbours the left crop starting
         * at 376.85. The map 12 pit reaches column 1942 just beyond
         * the right edge at 1941.33. Both need the filtering margin. */
        const int widths[]={poses[i].w,m==1?1036:m==12?1309:0,1600};
        for(int n=0;n<3;n++){
            if(!widths[n])continue;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            dm1_modern_gl_adapter_destroy(&lateralAdapter);
#endif
            M11_Render_Shutdown();
            if(M11_Render_Init(widths[n],450,M11_SCALE_FIT)!=M11_RENDER_OK ||
               M11_Render_SetDisplayAspectMode(M11_DISPLAY_ASPECT_32_9)!=M11_RENDER_OK)return 0;
            M11_Render_SetDm1ModernCanvasFit(1);
            M11_GameView_Draw(s,indexed,320,200);
            if(M11_Dm1ModernLateralSourceVisible(s,&camera))return 0;
            if(n){
                if(M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f))return 0;
                continue;
            }
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            sideTerrain[0]=(LateralTerrain){*tile>>5,tx,tz,m!=12};
            sideCropWidth=widths[n];
#endif
            if(!lateral_center_unchanged(s,indexed,rgba))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            sideTerrain[0].kind=0;sideCropWidth=0;
#endif
            if(!M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f))return 0;
            *tile|=DUNGEON_SQUARE_MASK_THING_LIST;
            int reused=M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f);
            *tile=poses[i].square;
            grid.sourceClass[tz][tx]=1;
            reused|=M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f);
            grid.sourceClass[tz][tx]=*tile>>5;
            if(reused)return 0;
            if(m==12){
                /* The same rays cross a genuine C003 plate at (18,13).
                 * Check all three writers even on an exact cache hit. */
                struct DungeonThings_Compat *t=s->world.things;
                if(tiles[18*map->height+13]!=0x38 ||
                   F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,m,18,13)!=0xdfe ||
                   !t->sensors || t->sensorCount<=0x1fe ||
                   !t->rawThingData[THING_TYPE_SENSOR] || t->thingCounts[THING_TYPE_SENSOR]<=0x1fe)
                    return 0;
                for(int id=0xdfe;id>=0xdfc;id--){
                    int index=THING_GET_INDEX(id);
                    struct DungeonSensor_Compat *sensor=&t->sensors[index];
                    unsigned char *raw=t->rawThingData[THING_TYPE_SENSOR]+
                        index*s_thingDataByteCount[THING_TYPE_SENSOR];
                    if(sensor->sensorType!=3 || sensor->ornamentOrdinal ||
                       sensor->next!=(id==0xdfc?THING_ENDOFLIST:id-1) ||
                       sensor->next!=F0512_DUNGEON_GetThingNext_Compat(t,id))return 0;
                    unsigned char mark=raw[5],type=raw[2];
                    raw[5]|=0x10;sensor->ornamentOrdinal=1;
                    reused|=M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f);
                    raw[5]=mark;sensor->ornamentOrdinal=0;
                    raw[2]=(type&0x80)|6;sensor->sensorType=6;
                    reused|=M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f);
                    raw[2]=type;sensor->sensorType=3;
                    if(id==0xdfc){
                        /* Append a fourth unmarked C003 sensor. */
                        raw[0]=9;raw[1]=0x0c;sensor->next=0x0c09;
                        reused|=M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f);
                        raw[0]=0xfe;raw[1]=0xff;sensor->next=THING_ENDOFLIST;
                    }
                }
                if(reused || !M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f))return 0;
            }
        }
    }
    /* The same plate is also visible at full 32:9. Recruit Chani, set
     * the controlled approach and strafe onto the plate and back. */
    M11_GameView_Shutdown(s);
    M11_GameView_Init(s);
    if(!M11_GameView_StartDm1(s,archive))return 0;
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    int left=M11_DM1_MOUSE_MASK_LEFT;
    torch_walk(s,"5555511122222115115111112166");
    if(!pointer_click(s,indexed,112,83,left) || s->candidateMirrorOrdinal!=5 ||
       !pointer_click(s,indexed,130,115,left) || s->world.party.championCount!=1)return 0;
    s->world.partyMapIndex=s->world.party.mapIndex=s->world.newPartyMapIndex=12;
    s->world.party.mapX=18;s->world.party.mapY=14;s->world.party.direction=3;
    Dm1ModernCamera camera={0};
    camera.x=18.5f;camera.yawRadians=3.141592654f;camera.fieldOfViewRadians=1.10f;
    for(int k=0;k<3;k++){
        if(k)torch_walk(s,k==1?"3":"1");
        M11_GameView_Draw(s,indexed,320,200);
        camera.z=14.5f-(k==1);
        if(s->world.party.mapIndex!=12 || s->world.party.mapX!=18 ||
           s->world.party.mapY!=14-(k==1) || s->world.party.direction!=3 ||
           F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,
               12,18,13)!=0xdfe || M11_GameView_GetFloorOrnamentOrdinal(s,0,k!=1) ||
           !M11_Dm1ModernLateralSourceVisible(s,&camera) ||
           !lateral_center_unchanged(s,indexed,rgba))return 0;
    }
    printf("PC34 map 12 three-C003 plate, strafe and return at full width\n");
    printf("PC34 cropped stair and pit with padded and full-width rejection\n");
    return 1;
}

/* Original G503, with two F0033 metal finishes and two different
 * quarter squares. No silver G582 or invented object placement. */
static int lateral_coin_check(M11_GameViewState *s,const char *archive,
                              uint8_t *indexed,uint8_t *rgba)
{
    static const struct { int map,x,z,dir,tx,tz,thing,subtype; } poses[]={
        {1,28,21,1,30,19,0x280a,6},
        {3,8,10,1,10,8,0x2838,8},
        {13,10,9,3,9,10,0xe889,6}
    };
    for(size_t i=0;i<sizeof(poses)/sizeof(poses[0]);i++){
        M11_GameView_Shutdown(s);
        M11_GameView_Init(s);
        if(!M11_GameView_StartDm1(s,archive))return 0;
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        int m=poses[i].map,x=poses[i].x,z=poses[i].z,dir=poses[i].dir;
        s->world.party.mapIndex=s->world.newPartyMapIndex=m;
        s->world.party.mapX=x;s->world.party.mapY=z;s->world.party.direction=dir;
        M11_GameView_Draw(s,indexed,320,200);
        struct DungeonThings_Compat *t=s->world.things;
        unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(
            s->world.dungeon,t,m,poses[i].tx,poses[i].tz);
        int idx=THING_GET_INDEX(thing),sub=poses[i].subtype;
        const M11_AssetSlot *slot=M11_AssetLoader_Load(&s->assetLoader,503);
        if(thing!=poses[i].thing || !slot || slot->width!=10 || slot->height!=4 ||
           !t->junks || idx>=t->junkCount || !t->rawThingData[THING_TYPE_JUNK] ||
           idx>=t->thingCounts[THING_TYPE_JUNK] || t->junks[idx].type!=sub ||
           dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=119+sub ||
           dm1_item_aspect_index(THING_TYPE_JUNK,sub)!=4 || dm1_object_aspect_graphic_info(4) ||
           M11_GameView_GetDm1FloorItemDrawCount())return 0;
        Dm1ModernCamera camera={0};
        camera.x=x+0.5f;camera.z=z+0.5f;
        camera.yawRadians=(dir-1)*1.570796327f;camera.fieldOfViewRadians=1.10f;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        lateralExpected=503;sideLeft=1;sideFacing=(dir+2)&3;
        sideX=poses[i].tx;sideZ=poses[i].tz;coinCell=THING_GET_CELL(thing);coinSubtype=sub;
#endif
        if(!M11_Dm1ModernLateralSourceVisible(s,&camera) ||
           !lateral_center_unchanged(s,indexed,rgba))return 0;
        /* Reject both a stale compact record and a consistent silver
         * coin, even after the lateral image has been cached. */
        unsigned char *raw=t->rawThingData[THING_TYPE_JUNK]+idx*s_thingDataByteCount[THING_TYPE_JUNK];
        unsigned char saved=raw[2];
        raw[2]=7;
        int accepted=M11_Dm1ModernLateralSourceVisible(s,&camera);
        t->junks[idx].type=7;
        accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
        t->junks[idx].type=sub;
        raw[2]=saved;
        if(t->junks[idx].next!=THING_ENDOFLIST)return 0;
        t->junks[idx].next=poses[i ? 0 : 1].thing;
        accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
        t->junks[idx].next=THING_ENDOFLIST;
        if(accepted || !M11_Dm1ModernLateralSourceVisible(s,&camera))return 0;
        if(m==13){
            /* A left strafe moves the same SAR coin to D1C. */
            torch_walk(s,"1");
            M11_GameView_Draw(s,indexed,320,200);
            M11_Dm1FloorItemHostPresentationReceipt r;
            M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
            camera.z+=1.0f;
            if(s->world.party.mapX!=10 || s->world.party.mapY!=10 ||
               !r.valid || r.sourceThing!=thing || r.graphicsId!=503 || r.sourceMirrored ||
               r.destinationX!=78 || r.destinationY!=129 || M11_GameView_GetDm1FloorItemDrawCount()!=1 ||
               M11_Dm1ModernLateralSourceVisible(s,&camera))return 0;
            torch_walk(s,"3");
            M11_GameView_Draw(s,indexed,320,200);
            camera.z-=1.0f;
            if(M11_GameView_GetDm1FloorItemDrawCount() ||
               !M11_Dm1ModernLateralSourceVisible(s,&camera))return 0;
        }
    }
    printf("PC34 32:9 G503 SAR and gold coins, map 13 D1C strafe and return\n");
    return 1;
}

/* A side ray crosses an occupied square. Check the actual transformed
 * vertices, independently of the visibility gate's bounding circle. */
static int lateral_outside_item_check(M11_GameViewState *s,const char *archive,
                                      uint8_t *indexed,uint8_t *rgba)
{
    static const struct {
        int map,x,z,dir,tx,tz,thing,subtype,outside;
        float width,height;
    } poses[]={
        /* outside is -1 left, 1 right or 0 behind. */
        {1,4,20,1,5,18,0x186b,28,-1,57,23},
        {1,3,31,0,2,31,0x2400,0,-1,47,27},
        {1,2,9,2,1,9,0x280f,19,0,16,5},
        {7,16,27,1,16,28,0xe8e8,6,0,8,4},
        {11,18,29,3,18,28,0x28a2,35,1,32,11}
    };
    for(size_t i=0;i<sizeof(poses)/sizeof(poses[0]);i++){
        M11_GameView_Shutdown(s);
        M11_GameView_Init(s);
        if(!M11_GameView_StartDm1(s,archive))return 0;
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        const struct DungeonDatState_Compat *d=s->world.dungeon;
        struct DungeonThings_Compat *t=s->world.things;
        int m=poses[i].map,x=poses[i].x,z=poses[i].z,dir=poses[i].dir;
        int tx=poses[i].tx,tz=poses[i].tz,thing=poses[i].thing,sub=poses[i].subtype;
        int cell=THING_GET_CELL(thing),type=THING_GET_TYPE(thing),idx=THING_GET_INDEX(thing);
        s->world.partyMapIndex=s->world.party.mapIndex=s->world.newPartyMapIndex=m;
        s->world.party.mapX=x-(!i);s->world.party.mapY=z;s->world.party.direction=dir;
        if(!i){
            M11_GameView_Draw(s,indexed,320,200);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            lateralExpected=553;sideLeft=1;
#endif
            if(!lateral_center_unchanged(s,indexed,rgba))return 0;
            torch_walk(s,"5");
        }
        M11_GameView_Draw(s,indexed,320,200);
        if(s->world.party.mapX!=x || s->world.party.mapY!=z ||
           F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,m,tx,tz)!=thing ||
           dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=sub ||
           M11_GameView_GetDm1FloorItemDrawCount())return 0;
        Dm1ModernCamera camera={0};
        camera.x=x+0.5f;camera.z=z+0.5f;
        camera.yawRadians=(dir-1)*1.570796327f;camera.fieldOfViewRadians=1.10f;
        const DM1ModernItemImport *asset=dm1_modern_floor_item_import_checked(type,sub);
        if(!asset || !asset->rest || !asset->rest->vertexCount ||
           !M11_Dm1ModernLateralSourceVisible(s,&camera))return 0;
        float focal=112.0f/tanf(0.55f),fx=cosf(camera.yawRadians),fz=sinf(camera.yawRadians);
        Dm1ModernPrimitive item={0};
        item.kind=DM1_MODERN_ITEM;item.materialId=13;item.sourceItemMesh=1;
        item.sourceItemType=type;item.sourceItemSubtype=sub;
        item.sourceCreatureFacing=item.sourceItemFacing=(dir+2)&3;
        item.width=poses[i].width/focal;item.height=poses[i].height/focal;
        if(!i)dm1_modern_shield_size(105,&item.width,&item.height);
        item.x=item.previousX=tx+(cell==1||cell==2?0.75f:0.25f);
        item.z=item.previousZ=tz+(cell<2?0.25f:0.75f);
        item.y=item.previousY=-0.5f+item.height*0.5f;
        float scale=dm1_creature_horizontal_scale(asset->rest,item.width);
        for(unsigned v=0;v<asset->rest->vertexCount;v++){
            float pos[3],normal[3];
            dm1_creature_transform(&item,&asset->rest->vertices[v],scale,pos,normal);
            float dx=pos[0]-camera.x,dz=pos[2]-camera.z,depth=dx*fx+dz*fz;
            if(poses[i].outside){
                if(depth<=0.05f)return 0;
                float px=308.0f+focal*(dz*fx-dx*fz)/depth;
                if(poses[i].outside<0?px>=-1.0f:px<=713.0f)return 0;
            }else if(depth>=0.0f)return 0;
        }
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        lateralExpected=0;
        outsideItem=poses[i].outside?&item:NULL;
#endif
        if(!lateral_center_unchanged(s,indexed,rgba))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        outsideItem=NULL;
#endif
        unsigned char *raw=t->rawThingData[type]+idx*s_thingDataByteCount[type];
        raw[0]^=1;
        int accepted=M11_Dm1ModernLateralSourceVisible(s,&camera);
        raw[0]^=1;
        if(accepted)return 0;
        if(i)continue;
        /* The shield is still a real Thing. A second link, stale wall
         * grid or a near pose that intersects the view cannot be culled. */
        static Dm1ModernScene grid;
        if(!lateral_plain_floor_grid(&grid,d,m) ||
           !M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f))return 0;
        grid.solid[tz][tx]=1;
        if(M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f))return 0;
        t->armours[idx].next=THING_NONE;
        accepted=M11_Dm1ModernLateralSourceVisible(s,&camera);
        t->armours[idx].next=THING_ENDOFLIST;
        if(accepted)return 0;
        torch_walk(s,"1");
        M11_GameView_Draw(s,indexed,320,200);camera.z-=1.0f;
        if(s->world.party.mapY!=19 || M11_GameView_GetDm1FloorItemDrawCount() ||
           M11_Dm1ModernLateralSourceVisible(s,&camera))return 0;
        torch_walk(s,"23");
        M11_GameView_Draw(s,indexed,320,200);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        lateralExpected=553;
#endif
        if(s->world.party.mapX!=3 || s->world.party.mapY!=20 ||
           !lateral_center_unchanged(s,indexed,rgba))return 0;
    }
    printf("PC34 32:9 five item meshes beyond the outer rays or behind the camera\n");
    return 1;
}

/* Controlled viewpoints with the original PC34 Things and wall grid.
 * Key height is the reviewed shaft and raised bow profile at width 16. */
static int lateral_catalog_check(M11_GameViewState *s,const char *archive,
                                 uint8_t *indexed,uint8_t *rgba)
{
    static const LateralFloorPose poses[]={
        {1, 9, 2,3, 8, 3,0xe813,17,561,16, 5,16,1.174f,1,0},
        {2,26,19,3,25,17,0x2821,17,561,16, 5,16,1.174f,0,0},
        {3, 1,19,0, 3,18,0x2004,20,579,16,18,12,18,0,0},
        {4,22,25,1,24,27,0xe83c,37,514,32, 9,31,2.5f,0,0},
        {5,21, 2,3,20, 3,0xe88f,11,517,16, 4,16,1.174f,1,0},
        {8, 9,22,2,10,23,0x9c0d, 0,500,39, 8,32,7,1,0},
        /* F0128 also draws two objects that a nearer wall covers here. */
        {1,10, 2,2, 8, 3,0xe813,17,561,16, 5,16,1.174f,0,0},
        /* G577 needs a D1C fit. */
        {9,17, 1,1,18, 3,0xa912,50,577,17, 9,0,0,0,0}
    };
    for(size_t i=0;i<sizeof(poses)/sizeof(poses[0]);i++){
        const LateralFloorPose *r=poses+i;
        M11_GameView_Shutdown(s);
        M11_GameView_Init(s);
        if(!M11_GameView_StartDm1(s,archive))return 0;
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        s->world.party.mapIndex=s->world.newPartyMapIndex=r->map;
        s->world.party.mapX=r->x;s->world.party.mapY=r->z;s->world.party.direction=r->dir;
        M11_GameView_Draw(s,indexed,320,200);
        struct DungeonThings_Compat *t=s->world.things;
        unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(
            s->world.dungeon,t,r->map,r->tx,r->tz);
        const M11_AssetSlot *slot=M11_AssetLoader_Load(&s->assetLoader,r->graphic);
        if(thing!=r->thing || !slot || slot->width!=r->w || slot->height!=r->h ||
           dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=r->subtype ||
           dm1_item_sprite_index(THING_GET_TYPE(thing),r->subtype)!=(unsigned)r->graphic ||
           M11_GameView_GetDm1FloorItemDrawCount()!=r->centralDraws)return 0;
        Dm1ModernCamera camera={0};
        camera.x=r->x+0.5f;camera.z=r->z+0.5f;
        camera.yawRadians=(r->dir-1)*1.570796327f;camera.fieldOfViewRadians=1.10f;
        if(!r->bodyW){
            if(M11_Dm1ModernLateralSourceVisible(s,&camera))return 0;
            continue;
        }
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        sideFloor=r;lateralExpected=r->graphic;sideLeft=r->left;
#endif
        if(!M11_Dm1ModernLateralSourceVisible(s,&camera) ||
           !lateral_center_unchanged(s,indexed,rgba))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        sideFloor=NULL;
#endif
        /* F0115 walks the entire pile. Neither representation may
         * report another link after the single mesh has been cached. */
        int idx=THING_GET_INDEX(thing),type=THING_GET_TYPE(thing);
        unsigned short *next;
        switch(type){
            case THING_TYPE_JUNK:next=&t->junks[idx].next;break;
            case THING_TYPE_POTION:next=&t->potions[idx].next;break;
            case THING_TYPE_SCROLL:next=&t->scrolls[idx].next;break;
            default:return 0;
        }
        if(*next!=THING_ENDOFLIST || F0512_DUNGEON_GetThingNext_Compat(t,thing)!=THING_ENDOFLIST)
            return 0;
        *next=poses[i ? 0 : 1].thing;
        int accepted=M11_Dm1ModernLateralSourceVisible(s,&camera);
        *next=THING_ENDOFLIST;
        unsigned char *raw=t->rawThingData[type]+idx*s_thingDataByteCount[type];
        raw[0]^=1;
        accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
        raw[0]^=1;
        if(accepted || !M11_Dm1ModernLateralSourceVisible(s,&camera))return 0;
    }
    printf("PC34 32:9 floor catalog keys, flask, necklace, scroll and two rejected poses\n");
    return 1;
}

/* Original PC34 map 3. The Basinet remains on (18,2) through
 * wall occlusion, two side-only poses, the clipped D2R and back. */
static int lateral_basinet_check(M11_GameViewState *s,const char *archive,
                                  uint8_t *indexed,uint8_t *rgba)
{
    static const struct { const char *keys; int x,z,dir; unsigned central; } route[]={
        {"",15,4,0,0},{"65",16,4,1,0},{"51",17,3,1,0},
        {"34",17,4,0,1},{"61",17,3,1,0}
    };
    M11_GameView_Shutdown(s);
    M11_GameView_Init(s);
    if(!M11_GameView_StartDm1(s,archive))return 0;
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    s->world.party.mapIndex=s->world.newPartyMapIndex=3;
    s->world.party.mapX=15;s->world.party.mapY=4;s->world.party.direction=0;
    const struct DungeonDatState_Compat *d=s->world.dungeon;
    struct DungeonThings_Compat *t=s->world.things;
    const M11_AssetSlot *g=M11_AssetLoader_Load(&s->assetLoader,508);
    unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,3,18,2);
    int idx=THING_GET_INDEX(thing);
    if(!g || g->width!=32 || g->height!=20 || thing!=0x5859 ||
       !t->armours || idx>=t->armourCount || !t->rawThingData[THING_TYPE_ARMOUR] ||
       idx>=t->thingCounts[THING_TYPE_ARMOUR] || t->armours[idx].type!=27 ||
       dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=98 ||
       dm1_item_aspect_index(THING_TYPE_ARMOUR,27)!=9 || dm1_object_aspect_graphic_info(9) ||
       (d->tiles[3].squareData[17*d->maps[3].height+2]>>5)!=DUNGEON_ELEMENT_WALL)return 0;
    for(size_t i=0;i<sizeof(route)/sizeof(route[0]);i++){
        torch_walk(s,route[i].keys);
        M11_GameView_Draw(s,indexed,320,200);
        if(s->world.party.mapIndex!=3 || s->world.party.mapX!=route[i].x ||
           s->world.party.mapY!=route[i].z || s->world.party.direction!=route[i].dir ||
           F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,3,18,2)!=thing ||
           M11_GameView_GetDm1FloorItemDrawCount()!=route[i].central)return 0;
        Dm1ModernCamera camera={0};
        camera.x=route[i].x+0.5f;camera.z=route[i].z+0.5f;
        camera.yawRadians=(route[i].dir-1)*1.570796327f;camera.fieldOfViewRadians=1.10f;
        if(route[i].central){
            M11_Dm1FloorItemHostPresentationReceipt r;
            M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
            if(!r.valid || r.sourceThing!=thing || r.graphicsId!=508 || r.sourceMirrored ||
               r.destinationX!=210 || r.destinationY!=103)return 0;
        }
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        lateralExpected=route[i].central?0:508;
        sideLeft=route[i].dir==1;sideFacing=(route[i].dir+2)&3;sideVisible=i!=0;
#endif
        if(!M11_Dm1ModernLateralSourceVisible(s,&camera) ||
           !lateral_center_unchanged(s,indexed,rgba))return 0;
        if(i==1){
            /* Armour subtype 26 shares G508 but has a different icon. */
            unsigned char *raw=t->rawThingData[THING_TYPE_ARMOUR]+idx*s_thingDataByteCount[THING_TYPE_ARMOUR];
            unsigned char saved=raw[2];
            raw[2]^=1;
            int accepted=M11_Dm1ModernLateralSourceVisible(s,&camera);
            t->armours[idx].type=26;
            accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
            t->armours[idx].type=27;raw[2]=saved;
            if(accepted)return 0;
        }
    }
    printf("PC34 32:9 G508 Basinet behind a wall, side views, D2R and back\n");
    return 1;
}

/* The twelve PC34 sandal poses include both F0791 clipping edges.
 * Check every original floor index, even where an opaque
 * sandal pixel and its background share the same palette colour. */
static int sandal_view(M11_GameViewState *s,uint8_t *indexed,uint8_t *rgba,
                       const uint8_t *empty,int expected,int changed,int x,int y)
{
    static uint8_t writers[224*136],under[224*136],indices[224*136];
    M11_Dm1FloorItemHostPresentationReceipt r;
    uint64_t creatures=0,items=0;
    int count=0,delta=0;
    M11_GameView_Draw(s,indexed,320,200);
    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
    if(!r.valid || r.graphicsId!=554 || (r.sourceThing&0x3fff)!=0x1828 ||
       r.destinationX!=x || r.destinationY!=y || M11_GameView_GetDm1FloorItemDrawCount()!=1 ||
       !M11_GameView_CopyDm1ModernProgressiveItemOwners(s,writers,sizeof(writers)) ||
       !M11_GameView_CopyDm1ModernProgressiveOwnership(s,under,sizeof(under)) ||
       !M11_GameView_RestoreDm1ModernItemBackground(s,1,under,indices,sizeof(under)))return 0;
    for(int i=0;i<224*136;i++)if(writers[i]){
        int at=(i/224+33)*320+i%224;
        if(writers[i]!=1 || under[i]!=2 || indices[i]!=empty[at])return 0;
        delta+=indexed[at]!=empty[at];
        count++;
    }
    if(count!=expected || delta!=changed)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    int before=presentSuccess;
    checkFloorObject=&r;
#endif
    if(!M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&creatures,&items) ||
       creatures || items!=1)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    checkFloorObject=NULL;
    if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") && presentSuccess!=before+1)return 0;
#endif
    if(x>=0 && x+r.destinationW<=224)return 1;
    struct DungeonArmour_Compat *pair=&s->world.things->armours[THING_GET_INDEX(r.sourceThing)];
    if(pair->type!=3)return 0;
    pair->type=4;
    int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&creatures,&items);
    pair->type=3;
    return ok && !creatures && !items;
}

static int sandals_check(M11_GameViewState *s,uint8_t *indexed,uint8_t *rgba,int odd)
{
    static uint8_t empty[6][320*200];
    const char *out=odd?"1":"3",*back=odd?"3":"1";
    int left=M11_DM1_MOUSE_MASK_LEFT;
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    torch_walk(s,"5555511122222115115111112166");
    if(!pointer_click(s,indexed,112,83,left)||s->candidateMirrorOrdinal!=5||
       !pointer_click(s,indexed,130,115,left)||s->world.party.championCount!=1)return 0;
    torch_walk(s,"66");
    if(!pointer_click(s,indexed,54,14,left)||!pointer_click(s,indexed,42,127,left)||
       !pointer_click(s,indexed,54,14,left)||!s->leaderHandObjectPresent)return 0;
    M11_GameView_HandlePointerMove(s,225,32);
    torch_walk(s,out);M11_GameView_Draw(s,empty[1],320,200);
    torch_walk(s,back);M11_GameView_Draw(s,empty[0],320,200);
    if(!pointer_click(s,indexed,odd?72:120,133,left) ||
       !sandal_view(s,indexed,rgba,empty[0],217,217,odd?54:133,133))return 0;
    torch_walk(s,out);
    int clipped=odd?140:155;
    if(!sandal_view(s,indexed,rgba,empty[1],clipped,clipped,odd?198:-12,132))return 0;
    torch_walk(s,back);
    if(!pointer_click(s,indexed,odd?74:151,139,left)||!s->leaderHandObjectPresent)return 0;
    M11_GameView_HandlePointerMove(s,225,32);
    M11_GameView_Draw(s,empty[4],320,200);
    torch_walk(s,"5");M11_GameView_Draw(s,empty[3],320,200);
    torch_walk(s,back);M11_GameView_Draw(s,empty[5],320,200);
    torch_walk(s,out);torch_walk(s,"5");M11_GameView_Draw(s,empty[2],320,200);
    if(!pointer_click(s,indexed,odd?145:78,157,left) ||
       !sandal_view(s,indexed,rgba,empty[2],317,317,odd?133:46,148))return 0;
    torch_walk(s,"2");
    if(!sandal_view(s,indexed,rgba,empty[3],127,127,odd?124:69,121))return 0;
    torch_walk(s,"2");
    if(!sandal_view(s,indexed,rgba,empty[4],62,odd?60:59,odd?120:85,104))return 0;
    torch_walk(s,"5");torch_walk(s,back);
    return sandal_view(s,indexed,rgba,empty[5],127,127,odd?7:186,121);
}

/* F0115:5896-5900 writes the thrown shirt before any nearer wall.
 * Unobstructed centre and right views use the folded shirt. Preserve every
 * remaining source pixel and check the nearer wall at native resolution. */
static int shirt_view(M11_GameViewState *s,uint8_t *indexed,uint8_t *rgba,
                      unsigned visible,unsigned hidden,const uint8_t *empty,
                      const uint8_t *backdrop)
{
    static uint8_t owner[224*136],shots[224*136];
    uint8_t pixels[64*16*4];
    unsigned w,h,count=0,wall=0,changed=0;
    M11_Dm1ProjectileHostPresentationReceipt r;
    M11_GameView_Draw(s,indexed,320,200);
    if(!M11_GameView_CopyDm1ProjectileDrawProjectedRgba(s,0,&r,pixels,sizeof(pixels),&w,&h) ||
       r.graphicsId!=523 || !r.objectMaterial || w>64 || h>16 ||
       r.destinationX<0 || r.destinationY<33 ||
       r.destinationX+(int)w>224 || r.destinationY+(int)h>169 ||
       !M11_GameView_CopyDm1ModernProgressiveOwnership(s,owner,sizeof(owner)) ||
       !M11_GameView_CopyDm1ModernProgressiveProjectileOwners(s,shots,sizeof(shots)))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    int before=presentSuccess;
    checkFlight=backdrop?shots:NULL;
    flightWidth=2*r.scaleUnits; /* M078 applied to G523's 64 columns. */
#endif
    if(!M11_Dm1ModernProgressiveCompose(s,indexed,rgba,1280*800*4))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    checkFlight=NULL;
    if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") && presentSuccess!=before+1)return 0;
#endif
    for(int y=0;y<136;y++)for(int x=0;x<224;x++){
        unsigned u=x-r.destinationX,v=y+33-r.destinationY;
        unsigned at=y*224+x;
        int opaque=u<w && v<h && pixels[4*(v*w+u)+3];
        if(shots[at]){
            if(!opaque || owner[at])return 0;
            if(backdrop && shots[at]!=backdrop[at])return 0;
            for(int j=0;j<4;j++)for(int i=0;i<4;i++){
                const uint8_t *out=rgba+4*(((y+33)*4+j)*1280+4*x+i);
                changed+=memcmp(out,pixels+4*(v*w+u),4)!=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
                /* Include the restored room visible between the folds.
                 * No part of the old sprite may cover the scene here. */
                if(backdrop && getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
                   memcmp(out,flightPage+4*((v*4+j)*w*4+4*u+i),4))return 0;
#endif
            }
            count++;
        }else if(opaque){
            if(!empty || owner[at]!=1)return 0;
            for(int j=0;j<4;j++){
                unsigned pixel=4*(((y+33)*4+j)*1280+4*x);
                if(memcmp(rgba+pixel,empty+pixel,4*4))return 0;
            }
            wall++;
        }
    }
    return count==visible && wall==hidden && (backdrop?changed>visible*12:!changed);
}

static int shirt_backdrop(M11_GameViewState *s,uint8_t *indexed,uint8_t *backdrop)
{
    M11_GameView_Draw(s,indexed,320,200);
    if(!M11_GameView_CopyDm1ModernProgressiveOwnership(s,backdrop,224*136))return 0;
    for(int i=0;i<224*136;i++)
        backdrop[i]=(uint8_t)((backdrop[i]<<4)|(indexed[(i/224+33)*320+i%224]&15u));
    return 1;
}

static int shirt_check(M11_GameViewState *s,uint8_t *indexed,uint8_t *rgba,int route)
{
    int left=M11_DM1_MOUSE_MASK_LEFT;
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    torch_walk(s,"5555511122222115115111112166");
    if(!pointer_click(s,indexed,112,83,left)||s->candidateMirrorOrdinal!=5||
       !pointer_click(s,indexed,130,115,left)||s->world.party.championCount!=1)return 0;
    torch_walk(s,"66");
    if(!pointer_click(s,indexed,54,14,left)||!pointer_click(s,indexed,42,87,left)||
       !pointer_click(s,indexed,54,14,left)||!s->leaderHandObjectPresent)return 0;
    /* Take the same empty side reference as the DOSBox-X comparison.
     * Routes 1 and 2 strafe immediately after the inner and outer throws. */
    static uint8_t backdrop[224*136],side[224*136];
    if(route){
        torch_walk(s,"1");
        if(s->world.party.mapX!=15 || !shirt_backdrop(s,indexed,side))return 0;
        torch_walk(s,"3");
    }
    if(s->world.party.mapX!=14 || !shirt_backdrop(s,indexed,backdrop))return 0;
    if(!route){
        static const unsigned samples[]={638,441,267,202,123,92};
        s->world.masterRng.seed=0x4fe388f2u;
        if(!pointer_click(s,indexed,80,60,left))return 0;
        for(int i=0;i<6;i++){
            if(i)M11_GameView_AdvanceIdleTick(s);
            if(!shirt_view(s,indexed,rgba,samples[i],0,NULL,backdrop))return 0;
        }
        return 1;
    }
    if(route==1){
        static const unsigned samples[]={290,267,202,123,92};
        s->world.masterRng.seed=0x4fe388f2u;
        if(!pointer_click(s,indexed,80,60,left) ||
           M11_GameView_HandleInput(s,M12_MENU_INPUT_STRAFE_LEFT)==M11_GAME_INPUT_IGNORED ||
           s->world.party.mapX!=15 || s->world.party.mapY!=3)return 0;
        for(int i=0;i<5;i++){
            if(i)M11_GameView_AdvanceIdleTick(s);
            if(!shirt_view(s,indexed,rgba,samples[i],0,NULL,side))return 0;
        }
        return 1;
    }
    /* Save a reference for the two controlled wall checks below. */
    static uint8_t empty[1280*800*4];
    s->world.party.mapX=12;s->world.party.mapY=4;s->world.party.direction=1;
    M11_GameView_Draw(s,indexed,320,200);
    if(!M11_Dm1ModernProgressiveCompose(s,indexed,empty,sizeof(empty)))return 0;
    s->world.party.mapX=14;s->world.party.mapY=3;s->world.party.direction=2;
    s->world.masterRng.seed=0x4fe388f2u;
    if(!pointer_click(s,indexed,142,70,left) ||
       !shirt_view(s,indexed,rgba,638,0,NULL,backdrop))return 0;
    /* A stale decoded subtype sharing G523 must fall back to the
     * complete native silhouette. The raw record is still icon 70. */
    unsigned shirt=THING_GET_INDEX(0x9827);
    if(s->world.things->projectiles[0].slot!=0x9827 ||
       s->world.things->armours[shirt].type!=10)return 0;
    s->world.things->armours[shirt].type=5;
    int fallback=shirt_view(s,indexed,rgba,638,0,NULL,NULL);
    s->world.things->armours[shirt].type=10;
    if(!fallback ||
       M11_GameView_HandleInput(s,M12_MENU_INPUT_STRAFE_LEFT)==M11_GAME_INPUT_IGNORED ||
       s->world.party.mapX!=15 || s->world.party.mapY!=3)return 0;
    for(int i=0;i<2;i++){
        M11_GameView_Draw(s,indexed,320,200);
        if(M11_GameView_GetDm1ProjectileDrawCount())return 0;
        M11_GameView_AdvanceIdleTick(s);
    }
    if(!shirt_view(s,indexed,rgba,23,0,NULL,side))return 0;
    /* A stale C14 slot must leave this pass on the source fallback. */
    uint8_t stale[224*136];
    unsigned short saved=s->world.things->projectiles[0].slot;
    s->world.things->projectiles[0].slot=THING_NONE;
    int accepted=M11_GameView_CopyDm1ModernProgressiveProjectileOwners(s,stale,sizeof(stale));
    s->world.things->projectiles[0].slot=saved;
    if(accepted)return 0;
    /* Controlled camera on the same live C14. The D2C wall covers
     * only part of the near half and all of the far half. */
    s->world.party.mapX=12;s->world.party.mapY=4;s->world.party.direction=1;
    if(M11_GameView_CopyDm1ModernProgressiveProjectileOwners(s,stale,sizeof(stale)) ||
       !shirt_view(s,indexed,rgba,164,38,empty,NULL))return 0;
    s->world.party.mapX=15;s->world.party.mapY=3;s->world.party.direction=2;
    M11_GameView_AdvanceIdleTick(s);
    if(!shirt_view(s,indexed,rgba,102,0,NULL,side))return 0;
    s->world.party.mapX=12;s->world.party.mapY=4;s->world.party.direction=1;
    if(!shirt_view(s,indexed,rgba,0,23,empty,NULL))return 0;
    s->world.party.mapX=15;s->world.party.mapY=3;s->world.party.direction=2;
    M11_GameView_AdvanceIdleTick(s);
    return shirt_view(s,indexed,rgba,92,0,NULL,side);
}

/* G506/G522/G523 own 638 source pixels, the 61x18 G568 owns 667.
 * F0374 changes the cell bits while preserving the original Thing. */
static int garment_drop_check(M11_GameViewState *s,uint8_t *indexed,uint8_t *rgba,
                              int right,int graphic,unsigned short thing,int subtype)
{
    int left=M11_DM1_MOUSE_MASK_LEFT;
    M11_GameView_HandlePointerMove(s,110,105);
    if(!pointer_click(s,indexed,right?150:80,155,left)||s->leaderHandObjectPresent)return 0;
    M11_GameView_Draw(s,indexed,320,200);
    M11_Dm1FloorItemHostPresentationReceipt r={0};
    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
    uint8_t writers[224*136];
    uint64_t creatures=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    int before=presentSuccess;
    if(graphic==506||graphic==522||(graphic==523&&subtype!=10)||graphic==568)
        checkFloorObject=&r;
#endif
    int blue=graphic==568,w=blue?61:64,h=blue?18:16;
    if(!r.valid||r.graphicsId!=graphic||r.sourceThing!=thing||
       r.destinationX!=(right?123:36)+blue||r.destinationY!=164-h||
       r.destinationW!=w||r.destinationH!=h||
       !M11_GameView_CopyDm1ModernProgressiveItemOwners(s,writers,sizeof(writers))||
       !M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&creatures,&items)||
       creatures||items!=1)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    checkFloorObject=NULL;
    if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") && (presentSuccess!=before+1||observedArmourSubtype!=subtype))return 0;
#endif
    unsigned count=0;
    for(int y=0;y<136;y++)for(int x=0;x<224;x++)if(writers[y*224+x]){
        if(x<r.destinationX||x>=r.destinationX+w||y+33<r.destinationY||y+33>=164)return 0;
        count++;
    }
    if(count!=(blue?667u:638u))return 0;
    if(graphic==506){
        /* Green cloth with brown hems, after lighting and composition. */
        int green=0,hem=0;
        for(int y=0;y<64;y++)for(int x=0;x<256;x++){
            const uint8_t *p=rgba+((4*r.destinationY+y)*1280+4*r.destinationX+x)*4;
            if(!writers[(r.destinationY-33+y/4)*224+r.destinationX+x/4])continue;
            green+=p[1]>p[0]+8&&p[1]>p[2]+12;
            hem+=p[0]>p[1]+12&&p[1]>p[2]+8;
        }
        if(green<500||hem<600)return 0;
    }
    /* Reject a stale decoded subtype sharing the same floor image. */
    struct DungeonArmour_Compat *garment=&s->world.things->armours[THING_GET_INDEX(r.sourceThing)];
    if(garment->type!=subtype)return 0;
    if(subtype==13||subtype==14)garment->type=27-subtype;
    else if(subtype==9||subtype==20)garment->type=subtype==9?20:9;
    else if(subtype==12||subtype==19)garment->type=subtype==12?19:12;
    else if(subtype==6||subtype==8)garment->type=subtype==6?8:6;
    else if(subtype==11||subtype==22)garment->type=subtype==11?22:11;
    else if(subtype==21)garment->type=10;
    else if(subtype==2)garment->type=17;
    else garment->type=subtype==10?5:16;
    int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&creatures,&items);
    garment->type=subtype;
    return ok&&!creatures&&!items;
}

/* CHANI's Silk Shirt, lifted from her torso and dropped into each D0C
 * cell in front of the mirror. Each unscaled G523 covers 638 source pixels. */
static int shirt_drop_check(M11_GameViewState *s,uint8_t *indexed,uint8_t *rgba,int right)
{
    int left=M11_DM1_MOUSE_MASK_LEFT;
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    torch_walk(s,"5555511122222115115111112166");
    if(!pointer_click(s,indexed,112,83,left)||s->candidateMirrorOrdinal!=5||
       !pointer_click(s,indexed,130,115,left)||s->world.party.championCount!=1)return 0;
    torch_walk(s,"66");
    if(!pointer_click(s,indexed,54,14,left)||!pointer_click(s,indexed,42,87,left)||
       !pointer_click(s,indexed,54,14,left)||!s->leaderHandObjectPresent)return 0;
    return garment_drop_check(s,indexed,rgba,right,523,right?0xd827:0x9827,10);
}

/* F0107 G272. No injected party pose, ornament ordinal or wall sensor.
 * Compare the actual 4x host page against the original fitting bevel. */
static int wall_ring_check(M11_GameViewState *s,uint8_t *indexed,uint8_t *reference)
{
    static uint8_t mask[224*136*4];
    uint8_t palette6[256][3];
    unsigned opaque=0,changed=0;
    const char *setting="FIRESTAFF_DM1_MODERN_WALL_RING";
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    torch_walk(s,"55551112222211511515555533555114");
    if(s->world.party.mapIndex || s->world.party.mapX!=9 || s->world.party.mapY!=12 ||
       s->world.party.direction!=1 ||
       !dm1_viewport_3d_build_pc34_indexed_palette_for_map(M11_GameView_GetDungeonPaletteIndex(s),
           &s->world.dungeon->maps[0],palette6) ||
       M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK)return 0;
    M11_GameView_Draw(s,indexed,320,200);
    M11_Dm1WallOrnamentHostPresentationReceipt r={0};
    M11_GameView_GetDm1WallOrnamentHostPresentationReceipt(&r);
    const M11_AssetSlot *slot=M11_AssetLoader_Load(&s->assetLoader,272);
    if(!slot || !r.valid || r.graphicIndex!=272 || r.viewWallIndex!=12 ||
       r.destinationX!=98 || r.destinationY!=70 || r.width!=28 || r.height!=26 ||
       !M11_GameView_CopyDm1ModernWallOrnamentsRgba(s,mask,sizeof(mask),&opaque) ||
       opaque!=522u)return 0;
    /* The narrow C13 backing extends above and below the wooden plate. */
    for(int y=1;y<=22;y++)if(y<=2 || y>=19)
        for(int x=12;x<=15;x++)if(slot->pixels[28*y+x]!=13)return 0;
    for(int pass=0;pass<3;pass++){
        int w,h;
        if(!modern_test_setting(setting,pass==0?"0":NULL))return 0;
        M11_Dm1ModernInvalidateFullTemporal();
        memcpy(M11_Render_GetFramebuffer(),indexed,320*200);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        /* The frame itself is still current, but the cached G272 no longer agrees. */
        if(pass==2)slot->pixels[12]^=1;
        int ok=M11_MainLoop_TestPresentDm1ModernGameFrame(s,160,100);
        if(pass==2)slot->pixels[12]^=1;
        const uint8_t *canvas=M11_Render_GetPresentedRGBA(&w,&h);
        if(!ok || !canvas || w!=1280 || h!=800 ||
           memcmp(indexed,M11_Render_GetFramebuffer(),320*200))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
           (presentSuccess!=before+1 || observedWallRing!=(pass==1)))return 0;
#endif
        if(!pass)memcpy(reference,canvas,w*h*4);
        else if(pass==2){
            if(memcmp(reference,canvas,w*h*4))return 0;
        }else for(int y=0;y<h;y++)for(int x=0;x<w;x++){
            int i=(y*w+x)*4;
            if(!memcmp(reference+i,canvas+i,4))continue;
            if(x/4>=224 || y/4<33 || y/4>=169 ||
               !mask[((y/4-33)*224+x/4)*4+3])return 0;
            changed++;
        }
    }
    torch_walk(s,"6");
    if(M11_GameView_CopyDm1ModernWallOrnamentsRgba(s,mask,sizeof(mask),&opaque))return 0;
    printf("PC34 G272 Bob wall ring changed %u owned 4x samples\n",changed);
    return changed>7000u;
}

static int torch_approach_mode(M11_GameViewState *s,uint8_t *indexed,int original)
{
    int left=M11_DM1_MOUSE_MASK_LEFT;
    s->presentationMode=original?M12_PRESENTATION_V1_ORIGINAL:M12_PRESENTATION_V22_MODERN;
    if(!!M11_GameView_UsesDm1SourceCommandQueue(s)!=original)return 0;
    torch_walk(s,"5555511122222115115111112166");
    if(!pointer_click(s,indexed,112,83,left)||s->candidateMirrorOrdinal!=5||
       !pointer_click(s,indexed,130,115,left)||s->world.party.championCount!=1)return 0;
    torch_walk(s,"211122211221111122222254");
    if(!pointer_click(s,indexed,112,82,left)||!s->leaderHandObjectPresent||
       !pointer_click(s,indexed,33,19,left))return 0;
    torch_walk(s,"4566153336");
    return s->world.party.mapIndex==1 && s->world.party.mapX==6 &&
           s->world.party.mapY==0 && s->world.party.direction==1;
}

static int torch_approach(M11_GameViewState *s,uint8_t *indexed)
{
    return torch_approach_mode(s,indexed,0);
}

/* Chani waits at the first grate and opens it at tick 411. The random
 * numbers from then on decide where the Mummy turns, walks and strikes, so
 * each check below names the numbers it needs. They start the same walk in
 * the original game. */
static int first_grate_open(M11_GameViewState *s,uint8_t *indexed,unsigned seed)
{
    torch_walk(s,"6");
    for(int i=0;i<64 && s->world.gameTick<411;i++)M11_GameView_AdvanceIdleTick(s);
    if(s->world.gameTick!=411 || !pointer_click(s,indexed,167,81,M11_DM1_MOUSE_MASK_LEFT))return 0;
    s->world.masterRng.seed=seed;
    return 1;
}

/* Let the first Mummy leave the grate. Chani sidesteps and turns
 * toward the Club at (6,0). Both routes show the G542 mesh inside its
 * own writer mask while the Mummy turns and attacks. No changes to the game. */
static int torch_sidestep_check(M11_GameViewState *s,uint8_t *indexed,int west)
{
    static uint8_t owner[224*136],actor[224*136],item[224*136];
    uint8_t palette6[256][3],palette[256][3];
    if(!torch_approach(s,indexed))return 0;
    if(!first_grate_open(s,indexed,415u))return 0;
    for(int i=0;i<64 && s->world.gameTick<457;i++)M11_GameView_AdvanceIdleTick(s);
    int hp=s->world.party.champions[0].hp.current;
    M11_Dm1ModernProgressiveResetTemporal();
    for(unsigned tick=458;tick<=494;tick++){
        if(tick==458 || tick==464){
            M12_MenuInput move=tick==458?(west?M12_MENU_INPUT_STRAFE_LEFT:M12_MENU_INPUT_STRAFE_RIGHT):
                                         (west?M12_MENU_INPUT_TURN_RIGHT:M12_MENU_INPUT_TURN_LEFT);
            if(M11_GameView_HandleInput(s,move)==M11_GAME_INPUT_IGNORED)return 0;
        }else M11_GameView_AdvanceIdleTick(s);
        if(s->world.gameTick!=tick ||
           !dm1_viewport_3d_build_pc34_indexed_palette_for_map(
                M11_GameView_GetDungeonPaletteIndex(s),&s->world.dungeon->maps[1],palette6) ||
           M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK ||
           !M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
        M11_GameView_Draw(s,indexed,320,200);
        if(tick!=464 && tick!=480 && tick!=487 && tick!=494)continue;
        int profile=tick==464;
        M11_Dm1CreatureHostPresentationReceipt r={0};
        M11_Dm1FloorItemHostPresentationReceipt weapon={0};
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&r);
        M11_GameView_GetDm1FloorItemHostPresentationReceipt(&weapon);
        if(s->world.party.mapX!=(west?7:5) || s->world.party.mapY ||
           s->world.party.direction!=(west?3:1) ||
           !r.valid || r.groupThing!=0x10a9 || r.graphicsId!=(profile?614:tick==494?616:613) ||
           r.sourceMapX!=6 || r.sourceMapY || r.mirrored!=(profile && !west) ||
           !weapon.valid || weapon.sourceThing!=0x1412 || weapon.graphicsId!=542 ||
           M11_GameView_GetDm1CreatureDrawCount()!=1 || M11_GameView_GetDm1FloorItemDrawCount()!=1 ||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(s,owner,sizeof(owner)) ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,actor,sizeof(actor)) ||
           !M11_GameView_CopyDm1ModernProgressiveItemOwners(s,item,sizeof(item)))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        memcpy(M11_Render_GetFramebuffer(),indexed,320*200);
        if(!M11_MainLoop_TestPresentDm1ModernGameFrame(s,160,100))return 0;
        int w,h;
        const uint8_t *canvas=M11_Render_GetPresentedRGBA(&w,&h);
        if(!canvas || w!=1280 || h!=800)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
           (presentSuccess!=before+1 || observedMummyFacing!=(profile?0:west?1:3) ||
            observedMummyAttack!=(tick==494) || observedPreviousPoses!=(tick>480)))return 0;
#endif
        unsigned visible=0,cloth=0,weaponPixels=0,weaponMesh=0,floorRed=0;
        for(int k=0;k<224*136;k++){
            int u=k%224,v=k/224;
            if((owner[k]!=0)+(actor[k]!=0)+(item[k]!=0)!=1)return 0;
            if(actor[k]){
                const uint8_t *p=canvas+(((v+33)*4+2)*1280+u*4+2)*4;
                visible++;
                if(p[0]>p[1]+4 && p[1]>p[2]+4)cloth++;
            }
            int tread=west && u>=85 && u<93 && v>=87 && v<94;
            int panel=west && profile && u>=101 && u<105 && v>=73 && v<80;
            if(!item[k] && !tread && !panel)continue;
            weaponPixels+=item[k]!=0;
            for(int y=0;y<4;y++)for(int x=0;x<4;x++){
                const uint8_t *p=canvas+(((v+33)*4+y)*1280+u*4+x)*4;
                weaponMesh+=item[k] && memcmp(p,palette[expected_source(indexed,owner,u,v,x/2,y/2)],3);
                /* D4L left an uncovered triangle. D6C darkened G78. */
                if(tread && p[2]>p[0]+4)return 0;
                if(panel)floorRed+=p[0];
            }
        }
        if(visible!=(profile?1635u:tick==494?2076u:1880u) || cloth<1000 ||
           weaponPixels!=(west?(profile?162u:163u):profile?233u:tick==494?275u:273u) ||
           weaponMesh<12*weaponPixels || (west && profile && floorRed<80u*4*7*16))return 0;
        printf("PC34 sidestep west=%d tick=%u G%d cloth=%u weapon=%u floor=%u\n",
               west,tick,r.graphicsId,cloth,weaponPixels,floorRed/(4*7*16));
    }
    return s->world.lifecycle.lastCreatureAttackTime==492 &&
           s->world.party.champions[0].hp.current<hp;
}

/* Step into the first open door before the Mummy turns. D3C has a
 * Falchion stored behind G358. D2C draws four floor objects. */
static int torch_threshold_check(M11_GameViewState *s,uint8_t *indexed,uint8_t *rgba)
{
    static uint8_t owner[224*136],actor[224*136],items[224*136],wall[224*136*4];
    uint8_t palette6[256][3],palette[256][3];
    if(!torch_approach(s,indexed))return 0;
    if(!first_grate_open(s,indexed,153u))return 0;
    int hp=s->world.party.champions[0].hp.current;
    M11_Dm1ModernProgressiveResetTemporal();
    for(unsigned tick=412;tick<=458;tick++){
        if(tick==424){
            if(M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)==M11_GAME_INPUT_IGNORED)return 0;
        }else if(tick>412)M11_GameView_AdvanceIdleTick(s);
        if(s->world.gameTick!=tick ||
           !dm1_viewport_3d_build_pc34_indexed_palette_for_map(
                M11_GameView_GetDungeonPaletteIndex(s),&s->world.dungeon->maps[1],palette6) ||
           M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK ||
           !M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
        M11_GameView_Draw(s,indexed,320,200);
        if(tick!=424 && tick!=456 && tick!=458)continue;
        int rear=tick==424;
        unsigned ornaments=0;
        M11_Dm1CreatureHostPresentationReceipt r={0};
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&r);
        if(s->world.party.mapX!=6 || s->world.party.mapY!=1 || s->world.party.direction!=2 ||
           !r.valid || r.graphicsId!=(rear?823:tick==458?616:613) || r.groupThing!=0x10a9 ||
           M11_GameView_GetDm1CreatureDrawCount()!=1 || M11_GameView_GetDm1FloorItemDrawCount()!=4 ||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(s,owner,sizeof(owner)) ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,actor,sizeof(actor)) ||
           !M11_GameView_CopyDm1ModernProgressiveItemOwners(s,items,sizeof(items)) ||
           !M11_GameView_CopyDm1ModernWallOrnamentsRgba(s,wall,sizeof(wall),&ornaments) ||
           ornaments!=(rear?10u:tick==458?5u:4u))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        memcpy(M11_Render_GetFramebuffer(),indexed,320*200);
        if(!M11_MainLoop_TestPresentDm1ModernGameFrame(s,160,100))return 0;
        int w,h;
        const uint8_t *canvas=M11_Render_GetPresentedRGBA(&w,&h);
        if(!canvas || w!=1280 || h!=800)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
           /* The full presenter draws tick 456 and reads no region back. */
           (presentSuccess!=before+1 || (!observedMummyWallValid && tick!=456) || observedMummyFacing!=(rear?2:0) ||
            observedMummyAttack!=(tick==458)))return 0;
#endif
        /* F0115:4837 starts G516 and G526 in separate cells. Replay
         * each keyed object in order, then protect the nearer actor. */
        static const struct { unsigned short thing; int graphic,x,y; } drops[]={
            {0xa8d0,526,91,106},{0xa8fa,527,88,107},
            {0xd41a,516,124,107},{0xdc1d,500,123,108}
        };
        uint8_t expected[224*136]={0},sprite[17*5*4];
        for(unsigned j=0;j<4;j++){
            M11_Dm1FloorItemHostPresentationReceipt drop;
            unsigned width,height;
            if(!M11_GameView_CopyDm1FloorItemDrawProjectedRgba(s,j,&drop,sprite,sizeof(sprite),
                   &width,&height) || drop.sourceThing!=drops[j].thing ||
               drop.graphicsId!=drops[j].graphic || drop.destinationX!=drops[j].x ||
               drop.destinationY!=drops[j].y || width>17 || height>5)return 0;
            for(unsigned y=0;y<height;y++)for(unsigned x=0;x<width;x++)
                if(sprite[(y*width+x)*4+3])
                    expected[(drop.destinationY-33+y)*224+drop.destinationX+x]=(uint8_t)(j+1);
        }
        unsigned visible=0,cloth=0,covered=0,bodies=0,counts[5]={0};
        int itemPixel=-1,wallPixel=-1;
        for(int k=0;k<224*136;k++){
            int u=k%224,v=k/224;
            if(items[k]!=(actor[k]?0:expected[k]) ||
               (owner[k]!=0)+(actor[k]!=0)+(items[k]!=0)+(wall[k*4+3]!=0)!=1)return 0;
            if(actor[k]){
                const uint8_t *p=canvas+(((v+33)*4+2)*1280+u*4+2)*4;
                visible++;
                if(p[0]>p[1]+4 && p[1]>p[2]+4)cloth++;
            }
            if(!items[k] && !wall[k*4+3])continue;
            counts[items[k]]++;
            if(items[k])itemPixel=(v+33)*320+u;
            else wallPixel=(v+33)*320+u;
            for(int y=0;y<4;y++)for(int x=0;x<4;x++){
                const uint8_t *p=canvas+(((v+33)*4+y)*1280+u*4+x)*4;
                int changed=memcmp(p,palette[expected_source(indexed,owner,u,v,x/2,y/2)],3)!=0;
                if(items[k]){
                    /* The things beyond the Mummy have bodies while it
                     * waits close by. In the other two views they keep
                     * their original pixels. */
                    if(changed && tick!=456)return 0;
                    bodies+=changed;
                    continue;
                }
                if(u<106 || u>=117 || v<38 || v>=50)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
                if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") && tick!=456){
                    unsigned sample=((v-38)*4+y)*44+(u-106)*4+x;
                    if(changed!=(observedMummyWall[sample]==6))return 0;
                }
#endif
                covered+=changed;
            }
        }
        printf("PC34 threshold tick=%u G%d cloth=%u ornament=%u covered=%u floor=%u/%u/%u/%u HP=%d\n",
               tick,r.graphicsId,cloth,counts[0],covered,counts[1],counts[2],counts[3],counts[4],
               s->world.party.champions[0].hp.current);
        /* Under cellar lighting G823's back is mostly in shadow.
         * At T424 only the brightest folds count as warm cloth. */
        /* At T458 G616 hides the third drop completely. */
        if(visible!=(rear?752u:tick==458?2076u:1880u) || (rear ? cloth<150 || cloth>195 : cloth<1000) ||
           (tick!=456 ? (covered<60 || covered>80) : covered!=16*ornaments) ||
           counts[0]!=ornaments || counts[3]!=(rear?6u:tick==458?0u:4u) ||
           counts[1]!=(tick==458?3u:10u) || counts[2]!=(tick==458?2u:26u) ||
           counts[4]!=(rear?42u:tick==458?7u:40u))return 0;
        if(!rear){
            if(tick==456 && bodies<15*(counts[1]+counts[2]+counts[3]+counts[4]))return 0;
            continue;
        }
        for(int foot=0;foot<2;foot++){
            int sole=0,gap=0;
            for(int y=0;y<4;y++)for(int x=-5;x<5;x++){
                int pos=(132+342-foot*2+y)*w+x;
                sole+=canvas[(pos+424+foot*48)*4];
                gap+=canvas[(pos+448)*4];
            }
            if(gap-sole<40*12)return 0;
        }
        /* Corrupt one surviving pixel from each protected layer. */
        for(int j=0;j<2;j++){
            uint64_t meshes=0,objects=0;
            int pixel=j?wallPixel:itemPixel;
            indexed[pixel]^=1;
            int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&objects);
            indexed[pixel]^=1;
            if(!ok || meshes || objects)return 0;
        }
    }
    return s->world.lifecycle.lastCreatureAttackTime==457 &&
           s->world.party.champions[0].hp.current<hp;
}

/* Close the first grate on the approaching Mummy with the actual
 * button. Compare every occupied pass with the unobstructed G613
 * draw and the same G248 stage before the Mummy entered the cell. */
typedef struct GrateTick {
    uint32_t rng;
    unsigned hp,door;
    uint8_t viewport[136][224];
} GrateTick;

static int torch_grate_replay(M11_GameViewState *s,uint8_t *indexed,int original,
                              GrateTick *trace)
{
    static uint8_t owner[224*136],actor[224*136],door[224*136],frame[224*136];
    static uint8_t bare[224*136],silhouette[224*136],colors[224*136];
    static const unsigned hp[5]={20,16,11,7,2};
    uint8_t palette6[256][3],palette[256][3];
    if(!torch_approach_mode(s,indexed,original) || s->world.gameTick!=372)return 0;
    if(!first_grate_open(s,indexed,182u))return 0;
    M11_Dm1ModernProgressiveResetTemporal();
    for(unsigned tick=412;tick<=462;tick++){
        if(tick==449){
            if(!pointer_click(s,indexed,167,81,M11_DM1_MOUSE_MASK_LEFT))return 0;
        }else if(tick>412)M11_GameView_AdvanceIdleTick(s);
        if(s->world.gameTick!=tick ||
           !dm1_viewport_3d_build_pc34_indexed_palette_for_map(
                M11_GameView_GetDungeonPaletteIndex(s),&s->world.dungeon->maps[1],palette6) ||
           M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK ||
           !M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
        M11_GameView_Draw(s,indexed,320,200);
        /* Compare native pixels before Modern presentation. The HUD is
         * mode-specific, so only check the 224 x 136 dungeon viewport. */
        GrateTick *expected=&trace[tick-412];
        const unsigned doorState=s->world.dungeon->tiles[1].squareData[
            6*s->world.dungeon->maps[1].height+1];
        const unsigned health=s->world.things->groups[169].health[0];
        if(s->world.party.mapIndex!=1 || s->world.party.mapX!=6 ||
           s->world.party.mapY!=0 || s->world.party.direction!=2)return 0;
        if(original){
            expected->rng=s->world.masterRng.seed;
            expected->hp=health;
            expected->door=doorState;
            for(int y=0;y<136;y++)memcpy(expected->viewport[y],indexed+(33+y)*320,224);
            continue;
        }
        if(expected->rng!=s->world.masterRng.seed || expected->hp!=health ||
           expected->door!=doorState)return 0;
        for(int y=0;y<136;y++)
            if(memcmp(expected->viewport[y],indexed+(33+y)*320,224))return 0;
        int hit=tick>=449 && tick<=461 && (tick-449)%3==0;
        if(!hit && tick!=414 && tick!=446 && tick!=462)continue;
        int gx,gy;
        int grate=M11_GameView_GetDm1ModernFrontGrate(s,&gx,&gy);
        if(!M11_GameView_CopyDm1ModernProgressiveDoorOwners(s,door,sizeof(door)) ||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(s,owner,sizeof(owner)) ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,actor,sizeof(actor)) ||
           (grate && (grate!=0x99 || gx!=6 || gy!=1)))return 0;
        if(tick==414){
            /* The Mummy is still two squares behind the grate. */
            if(!grate || M11_GameView_GetDm1CreatureDrawCount()!=1 ||
               M11_GameView_CopyDm1ModernProgressiveOccupiedGrateFrame(s,frame,sizeof(frame)))return 0;
            memcpy(bare,door,sizeof(bare));
            continue;
        }
        int death=tick==462;
        if((grate!=0)!=hit || M11_GameView_GetDm1CreatureDrawCount()!=(unsigned)!death ||
           (hit && s->world.things->groups[169].health[0]!=hp[(tick-449)/3]))return 0;
        if(hit){
            if(!M11_GameView_CopyDm1ModernProgressiveOccupiedGrateFrame(s,frame,sizeof(frame)))return 0;
        }else if(!M11_GameView_CopyDm1ModernProgressiveOpenDoorFrame(s,frame,sizeof(frame)))return 0;
        if(tick==446){
            M11_Dm1CreatureHostPresentationReceipt r={0};
            M11_GameView_GetDm1CreatureHostPresentationReceipt(&r);
            if(!r.valid || r.graphicsId!=613 || r.groupThing!=0x10a9 ||
               r.sourceMapX!=6 || r.sourceMapY!=1 || r.creatureOrdinal)return 0;
            memcpy(silhouette,actor,sizeof(silhouette));
            for(int k=0;k<224*136;k++)colors[k]=indexed[(k/224+33)*320+k%224];
        }
        if(death){
            M11_Dm1F0115C15RuntimeCaptureReceipt cloud={0};
            M11_GameView_GetDm1F0115C15RuntimeCaptureReceipt(&cloud);
            if(!cloud.valid || cloud.runtimeTick!=tick || cloud.requestedMaterialCount!=2 ||
               cloud.completedMaterialCount!=2 || s->world.things->groups[169].health[0])return 0;
        }
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        memcpy(M11_Render_GetFramebuffer(),indexed,320*200);
        if(!M11_MainLoop_TestPresentDm1ModernGameFrame(s,160,100))return 0;
        int w,h;
        const uint8_t *canvas=M11_Render_GetPresentedRGBA(&w,&h);
        if(!canvas || w!=1280 || h!=800)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
           (presentSuccess!=before+1 || observedMummyFacing!=(death?-1:0)))return 0;
#endif
        unsigned visible=0,cloth=0,overlap=0,bars=0,smoke=0,dust=0,floor=0;
        for(int k=0;k<224*136;k++){
            int u=k%224,v=k/224;
            int writers=(owner[k]!=0)+(actor[k]!=0)+(door[k]!=0)+(frame[k]!=0);
            if(writers>1 || (!writers && !death) || (!death && actor[k]!=silhouette[k]))return 0;
            if(hit && door[k]!=(bare[k] && !actor[k]))return 0;
            if(actor[k]){
                const uint8_t *p=canvas+(((v+33)*4+2)*1280+u*4+2)*4;
                if(indexed[(v+33)*320+u]!=colors[k])return 0;
                visible++;
                overlap+=bare[k]!=0;
                if(p[0]>p[1]+4 && p[1]>p[2]+4)cloth++;
            }
            int ground=u>=76 && u<148 && v>=112 && v<132;
            if(!ground && writers && !door[k])continue;
            bars+=door[k]!=0;
            smoke+=!writers;
            for(int y=0;y<4;y++)for(int x=0;x<4;x++){
                const uint8_t *p=canvas+(((v+33)*4+y)*1280+u*4+x)*4;
                if(ground)floor+=p[0]+p[1]+p[2];
                /* The dust cloud of the dead Mummy has soft edges. */
                if(!writers)dust+=p[0]>40 && p[0]>p[2]+15;
                if(door[k] && memcmp(p,palette[expected_source(indexed,owner,u,v,x/2,y/2)],3))return 0;
            }
        }
        if((!death && (visible!=1880 || cloth<1100 || overlap!=45)) ||
           bars!=(hit?970u:0u) || smoke!=(death?835u:0u) || (death && (dust<3000u || dust>8000u)) ||
           floor<120u*72*20*16*3)return 0;
        printf("PC34 grate tick=%u G613=%u cloth=%u bars=%u cloud=%u\n",
               tick,visible,cloth,bars,smoke);
    }
    return 1;
}

static int torch_grate_hit_check(M11_GameViewState *s,uint8_t *indexed,const char *archive)
{
    GrateTick *trace=malloc((462-412+1)*sizeof(*trace));
    if(!trace)return 0;
    int ok=torch_grate_replay(s,indexed,1,trace);
    M11_GameView_Shutdown(s);
    M11_GameView_Init(s);
    ok=ok && M11_GameView_StartDm1(s,archive) && torch_grate_replay(s,indexed,0,trace);
    free(trace);
    return ok;
}

/* Open the grate while the first Mummy is still facing away. Exercise
 * F0337 under actual attacks without altering the map, roster or AI. */
static int torch_combat_check(M11_GameViewState *s,uint8_t *indexed,uint8_t *rgba)
{
    static const struct { unsigned tick; int graphic,light,click; } poses[]={
        {425,822,100,0},{456,819,100,0},{464,819,0,1},{468,819,100,1},
        {474,613,100,0},{475,613,100,0},{476,613,100,0},
        {483,613,0,1},{491,616,100,1},{508,616,100,0}
    };
    int left=M11_DM1_MOUSE_MASK_LEFT;
    if(!torch_approach(s,indexed))return 0;
    if(!first_grate_open(s,indexed,803u))return 0;
    int hp=s->world.party.champions[0].hp.current;
    for(unsigned n=0;n<sizeof(poses)/sizeof(poses[0]);n++){
        for(int i=0;i<64 && s->world.gameTick<poses[n].tick;i++)M11_GameView_AdvanceIdleTick(s);
        if(poses[n].click && !pointer_click(s,indexed,33,19,left))return 0;
        uint8_t palette6[256][3];
        int level=poses[n].light?0:5,w,h;
        if(s->world.gameTick!=poses[n].tick || M11_GameView_GetLightLevel(s)!=poses[n].light ||
           M11_GameView_GetDungeonPaletteIndex(s)!=level ||
           !dm1_viewport_3d_build_pc34_indexed_palette_for_map(level,
               &s->world.dungeon->maps[1],palette6) ||
           M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK)return 0;
        M11_GameView_Draw(s,indexed,320,200);
        M11_Dm1CreatureHostPresentationReceipt r={0};
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&r);
        if(!r.valid || r.graphicsId!=poses[n].graphic || r.groupThing!=0x10a9 ||
           r.mirrored!=(r.graphicsId==819) || r.sourceMapX!=6 || r.sourceMapY!=r.depthIndex+1)return 0;
        if(r.graphicsId==616 && (s->attackCueTimer || r.destinationX!=80 || r.destinationY!=62 ||
           r.destinationW!=64 || r.destinationH!=83))return 0;
        if(n==0){
            static uint8_t owners[224*136];
            uint64_t creatures=0,items=0;
            if(r.mirrored || r.depthIndex!=2 || r.destinationX!=98 || r.destinationY!=70 ||
               r.destinationW!=28 || r.destinationH!=36 ||
               !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,owners,sizeof(owners)) ||
               !M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,
                   &creatures,&items) || creatures!=1 || items)return 0;
            int pixel=-1,count=0;
            for(int i=0;i<224*136;i++)if(owners[i]==1){
                pixel=(33+i/224)*320+i%224;
                count++;
            }
            if(count!=335)return 0;
            /* A later indexed write must invalidate the G822 substitution. */
            indexed[pixel]^=1;
            int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,
                   &creatures,&items);
            indexed[pixel]^=1;
            if(!ok || creatures || items)return 0;
            /* Negative control only. Keep the receipt and pixels intact,
             * then withdraw the stored GROUP direction that selected G822. */
            unsigned index=THING_GET_INDEX(r.groupThing);
            if(index>=(unsigned)s->world.things->groupCount ||
               s->world.things->groups[index].direction!=2)return 0;
            s->world.things->groups[index].direction=3;
            ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,
                   &creatures,&items);
            s->world.things->groups[index].direction=2;
            if(!ok || creatures || items)return 0;
        }
        memcpy(M11_Render_GetFramebuffer(),indexed,320*200);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        if(!M11_MainLoop_TestPresentDm1ModernGameFrame(s,160,100))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")){
            if(presentSuccess!=before+1 || observedMummyMirror!=r.mirrored ||
               observedMummyAttack!=(r.graphicsId==616) ||
               (poses[n].click&&!observedCut))return 0;
            /* The D2 to D1 step cuts pose velocity once. Preserve
             * animation within D1 through the former T475 probe. */
            if(poses[n].tick==474 && (!observedCut || observedPreviousPoses))return 0;
            if((poses[n].tick==475 || poses[n].tick==476) &&
               (observedCut || observedPreviousPoses!=1 || !observedPoseMotion))return 0;
        }
#endif
        const uint8_t *canvas=M11_Render_GetPresentedRGBA(&w,&h);
        if(!canvas || w!=1280 || h!=800)return 0;
        /* G613 and G616 have the same left sole on row 81. G819
         * reverses the stance. Locate the last dark strip of each sole
         * against the lit G78 floor on the actual 1280x800 canvas. */
        if(poses[n].tick==456 || poses[n].tick==474 || poses[n].tick==491){
            int d2=poses[n].tick==456,sole[2]={0};
            for(int y=d2?450:550;y<(d2?490:600);y++){
                int dark[2]={0};
                for(int x=390;x<505;x++)dark[x>=448]+=canvas[(y*w+x)*4]<65;
                for(int foot=0;foot<2;foot++)if(dark[foot]>=4)sole[foot]=y;
            }
            if(!sole[0] || !sole[1] ||
               (d2 && sole[1]<=sole[0]) ||
               (poses[n].tick==474 && sole[0]-sole[1]<5) ||
               (poses[n].tick==491 && abs(sole[0]-sole[1])>2))return 0;
        }
        unsigned total=0;
        for(int y=160;y<280;y++)for(int x=420;x<476;x++)
            total+=canvas[((y+132)*w+x)*4];
        int red=total/(120*56);
        if(poses[n].tick>=474 && poses[n].tick<=476){
            /* The red button and floor between the legs vanished for
             * one tick. Check the same patches on both adjacent frames. */
            int button=0,floorRed=0;
            for(int y=178;y<220;y++)for(int x=650;x<700;x++){
                const uint8_t *pixel=canvas+((y+132)*w+x)*4;
                button+=pixel[0]>pixel[1]+60;
            }
            for(int y=352;y<370;y++)for(int x=443;x<455;x++)
                floorRed+=canvas[((y+132)*w+x)*4];
            if(button<90 || floorRed<135*12*18)return 0;
            if(poses[n].tick==474){
                /* G613 row 9 separates the dark sockets with wrapped
                 * linen. Sample both openings and the bridge on the
                 * 4x host canvas, after temporal reconstruction. */
                static const int faceX[]={446,456,467};
                unsigned face[3]={0};
                for(int region=0;region<3;region++)
                    for(int y=265;y<271;y++)for(int x=faceX[region];x<faceX[region]+5;x++)
                        face[region]+=canvas[(y*w+x)*4];
                if(face[1]<75*30 || face[0]*2>=face[1] || face[2]*2>=face[1])return 0;
                /* At x=34..42 the native left wall descends one row
                 * per column. A 4x nearest copy has 51 rows of summed
                 * deviation from the expected one-row output slope. */
                static uint8_t surface[224*136];
                if(!M11_GameView_CopyDm1ModernProgressiveOwnership(s,surface,sizeof(surface)))return 0;
                int previous=0,deviation=0;
                for(int x=136;x<172;x++){
                    int y=736-(x&~3),rgb[8],at=(y/4-33)*224+x/4;
                    if(surface[at-224]!=1 || surface[at]!=2)return 0;
                    for(int i=0;i<8;i++){
                        const uint8_t *p=canvas+((y-4+i)*w+x)*4;
                        rgb[i]=p[0]+p[1]+p[2];
                    }
                    if(rgb[6]+rgb[7]-rgb[0]-rgb[1]<200)return 0;
                    int midpoint=rgb[0]+rgb[1]+rgb[6]+rgb[7],i=0;
                    while(i<8 && 4*rgb[i]<=midpoint)i++;
                    int edge=y-4+i;
                    if(x>136)deviation+=abs(edge-previous+1);
                    previous=edge;
                }
                printf("PC34 left wall edge deviation=%d\n",deviation);
                if(deviation>24)return 0;
                for(int i=0;i<w*h;i++)if(canvas[4*i+3]!=255)return 0;
                /* G78 has 37 flat 5x5 patches of index 13 in this strip.
                 * Measure vertical detail within their enlarged centers,
                 * away from source joints and highlights. The former scan
                 * varied by 0.75..0.82 red levels per row on CPU and GL. */
                unsigned faces=0,grain=0;
                for(int y=155;y<167;y++)for(int x=36;x<187;x++){
                    int flat=1;
                    for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++)
                        if(indexed[(y+j)*320+x+i]!=29)flat=0;
                    if(!flat)continue;
                    faces++;
                    for(int j=0;j<3;j++)for(int i=0;i<4;i++){
                        int k=((4*y+j)*w+4*x+i)*4;
                        grain+=abs((int)canvas[k]-canvas[k+4*w]);
                    }
                }
                printf("PC34 G78 unbroken faces=%u vertical grain=%u\n",faces,grain);
                if(faces!=37 || grain<faces*18)return 0;
                /* D2 pose velocity cut the average bandage edge from
                 * 21 levels to 8 at the instant G613 arrived. */
                int edges=0;
                for(int y=160;y<279;y++)for(int x=420;x<476;x++){
                    int i=((y+132)*w+x)*4;
                    edges+=abs((int)canvas[i]-canvas[i+w*4]);
                }
                if(edges<14*119*56)return 0;
            }
        }
        if(r.graphicsId==822 || r.graphicsId==819){
            /* The restored floor directly under each foot should be
             * darker than the lit strip between the feet. Without the
             * contacts the left G819 sample is brighter than the gap. */
            int rear=r.graphicsId==822;
            for(int foot=0;foot<2;foot++){
                int x=rear?(foot?465:431):(foot?473:423);
                int y=rear?293:(foot?347:345);
                int radius=rear?4:6,rows=rear?2:4,sole=0,gap=0;
                for(int dy=0;dy<rows;dy++)for(int dx=-radius;dx<radius;dx++){
                    int offset=(132+y+dy)*w+dx;
                    sole+=canvas[(offset+x)*4];
                    gap+=canvas[(offset+448)*4];
                }
                if(!sole || gap-sole<(level?1:5)*2*radius*rows)return 0;
            }
        }
        /* Measure the default cellar HDRI with live torch light. The
         * neutral test-atrium also suppresses F0337 dimming. At T425
         * the rear G822 covers about 4,140 bright samples in this box,
         * versus 2,323 for the incorrect west-facing profile. */
        printf("PC34 torch combat tick=%u G%d red=%d hp=%d\n",s->world.gameTick,
               r.graphicsId,red,s->world.party.champions[0].hp.current);
        if(!n){
            unsigned bright=0;
            for(int y=160;y<280;y++)for(int x=420;x<476;x++)
                bright+=canvas[((y+132)*w+x)*4]>40;
            if(red<50 || red>58 || bright<3950 || bright>4300)return 0;
        }else if(level){
            if(red<8 || red>14)return 0;
        }else if(r.graphicsId==819 ? red<69 || red>83 : red<81 || red>114)return 0;
    }
    return s->world.lifecycle.lastCreatureAttackTime>=490u &&
           s->world.lifecycle.lastCreatureAttackTime<510u &&
           s->world.party.champions[0].hp.current<hp;
}

static int torch_transition_check(M11_GameViewState *s,uint8_t *indexed,uint8_t *first)
{
    static uint8_t owner[224*136],panel[224*136],actor[224*136];
    uint8_t palette6[256][3],palette[256][3];
    int left=M11_DM1_MOUSE_MASK_LEFT;
    if(!torch_approach(s,indexed))return 0;
    for(int dir=1;dir<=2;dir++){
        if(dir==2)torch_walk(s,"6");
        if(s->world.party.mapIndex!=1||s->world.party.mapX!=6||
           s->world.party.mapY!=0||s->world.party.direction!=dir)return 0;
        /* East uses the full presenter. South uses progressive. At a
         * fixed camera remove, then replace, the actual equipped torch. */
        static const int power[]={100,97,94,89,82,76,68,59,51,46,40,33,24,12,5,0};
        static const int bank[]={0,1,1,1,1,1,2,2,2,3,3,3,4,4,4,5};
        for(int step=0;step<(dir==2?19:3);step++){
            int drop=step>3?step-3:0,removed=step==1,w,h;
            int level=removed?5:bank[drop];
            if(drop){
                /* GAMELOOP.C:126, PANEL.C F0338. Wait in place through
                 * all 15 native charge decrements, including burnout. */
                unsigned tick=512u*drop;
                for(int i=0;i<512 && s->world.gameTick<tick;i++)
                    M11_GameView_AdvanceIdleTick(s);
                if(s->world.gameTick!=tick || s->world.party.championCount!=1 ||
                   s->world.party.champions[0].hp.current<=0 ||
                   THING_GET_INDEX(0x5463)>=(unsigned)s->world.things->weaponCount ||
                   s->world.things->weapons[THING_GET_INDEX(0x5463)].chargeCount!=15-drop)
                    return 0;
            }else if(step==3){
                /* Waiting at the closed grate used to admit an unrelated
                 * Mummy probe for one frame at tick 447. */
                for(int tick=0;tick<100 && s->world.gameTick<447;tick++)
                    M11_GameView_AdvanceIdleTick(s);
                if(s->world.gameTick!=447)return 0;
            }else if(step&&!pointer_click(s,indexed,33,19,left))return 0;
            if(s->world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]!=
                   (removed?THING_NONE:0x5463) || !!s->leaderHandObjectPresent!=removed ||
               M11_GameView_GetLightLevel(s)!=(removed?0:power[drop]) ||
               M11_GameView_GetDungeonPaletteIndex(s)!=level)return 0;
            if(drop && level==bank[drop-1])continue;
            if(!dm1_viewport_3d_build_pc34_indexed_palette_for_map(level,
                   &s->world.dungeon->maps[1],palette6) ||
               M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK ||
               !M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
            M11_GameView_Draw(s,indexed,320,200);
            memcpy(M11_Render_GetFramebuffer(),indexed,320*200);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            int before=presentSuccess;
#endif
            if(!M11_MainLoop_TestPresentDm1ModernGameFrame(s,160,100))return 0;
            const uint8_t *canvas=M11_Render_GetPresentedRGBA(&w,&h);
            if(!canvas||w!=1280||h!=800)return 0;
            for(int y=132;y<676;y++){
                const uint8_t *row=canvas+4*1280*y;
                if(!step)memcpy(first+4*896*(y-132),row,4*896);
                if(step==2&&memcmp(first+4*896*(y-132),row,4*896))return 0;
            }
            int x,y,grate=M11_GameView_GetDm1ModernFrontGrate(s,&x,&y);
            if(dir==1){
                unsigned sum=0,count=0;
                if(grate || !M11_GameView_CopyDm1ModernProgressiveOwnership(
                        s,owner,sizeof(owner)))return 0;
                for(int v=0;v<136;v++)for(int u=0;u<224;u++)if(owner[v*224+u]==2){
                    const uint8_t *p=canvas+(((v+33)*4+2)*1280+u*4+2)*4;
                    sum+=p[0]+p[1]+p[2];count+=3;
                }
                if(!count || (removed?sum/count>25:sum/count<130))return 0;
            }
            if(dir==2){
                if(grate!=0x9c || x!=6 || y!=1 ||
                   !M11_GameView_CopyDm1ModernProgressiveOwnership(s,owner,sizeof(owner)) ||
                   !M11_GameView_CopyDm1ModernProgressiveDoorOwners(s,panel,sizeof(panel)))
                    return 0;
                /* The Mummy waiting behind the grate hides some of the floor. */
                int seen=M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,actor,sizeof(actor));
                unsigned count=0,sums[2]={0},shown[2]={0};
                for(int v=0;v<136;v++)for(int u=0;u<224;u++){
                    int k=v*224+u;
                    /* Source EPX owns the bars. F0098 supplies both the
                     * aperture and the exposed floor below the panel. */
                    int aperture=u>=94&&u<106&&v>=82&&v<94;
                    int floor=u>=76&&u<148&&v>=112&&v<132;
                    if(!panel[k]&&!aperture&&!floor)continue;
                    if(seen&&!panel[k]&&actor[k])continue;
                    if(panel[k]){if(owner[k]||aperture||floor)return 0;count++;}
                    else if(owner[k]!=2)return 0;
                    else shown[aperture]++;
                    for(int j=0;j<4;j++)for(int i=0;i<4;i++){
                        const uint8_t *p=canvas+(((v+33)*4+j)*1280+u*4+i)*4;
                        if(panel[k]){
                            int c=expected_source(indexed,owner,u,v,i/2,j/2);
                            if(memcmp(p,palette[c],3))return 0;
                        }else sums[aperture]+=p[0]+p[1]+p[2];
                    }
                }
                if(shown[0]<72*20*2/3 || shown[1]<12*12*2/3)return 0;
                unsigned base=sums[0]/(shown[0]*16*3),slot=sums[1]/(shown[1]*16*3);
                printf("PC34 G248 LIGHT%d bars=%u floor=%u aperture=%u\n",level,count,base,slot);
                static const int foreground[]={156,126,95,66,39,18};
                static const int opening[]={136,105,75,46,25,14};
                if(count!=4454 || abs((int)base-foreground[level])>5 ||
                   abs((int)slot-opening[level])>5)return 0;
            }
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
               (presentSuccess!=before+1 || (step!=3&&!observedCut) ||
                (!getenv("FIRESTAFF_DM1_MODERN_ATMOSPHERE") && !observedRoomAir) ||
                !M11_MainLoop_TestPresentDm1ModernGameFrame(s,160,100) ||
                presentSuccess!=before+2 || observedCut))return 0;
#endif
        }
    }
    return 1;
}

static int backpack_click(M11_GameViewState *s,uint8_t *frame,int slot)
{
    int box=M11_GameView_GetV1InventorySourceSlotBoxForChampionSlot(slot),x,y,w,h;
    return box>=0 && M11_GameView_GetV1InventorySourceSlotBoxZone(box,&x,&y,&w,&h) &&
           pointer_click(s,frame,x+w/2,33+y+h/2,M11_DM1_MOUSE_MASK_LEFT);
}

/* A source-backed V2.2 session has the same interactive HUD as PC34,
 * both before and after the first champion joins the party. */
static int source_hud_matches(M11_GameViewState *view,uint8_t *frame)
{
    static uint8_t classic[320*200];
    unsigned painted=0;
    view->presentationMode=M12_PRESENTATION_V1_ORIGINAL;
    M11_GameView_Draw(view,classic,320,200);
    view->presentationMode=M12_PRESENTATION_V22_MODERN;
    M11_GameView_Draw(view,frame,320,200);
    for(int y=0;y<200;y++)for(int x=0;x<320;x++){
        if(x<224 && y>=33 && y<169)continue;
        if(classic[y*320+x]!=frame[y*320+x])return 0;
        painted+=frame[y*320+x]!=0;
    }
    return painted>(view->world.party.championCount?3000u:1000u);
}

/* ReDMCSB IO.C F0702 (PC34), lines 2184-2185. The 16x16 icon has a
 * two-pixel shadow and an (8,8) hotspot.
 * Exercise the real writer after F0373 pickup, including the first pack
 * before it contains any imported mesh. */
static int held_item_check(M11_GameViewState *s,uint8_t *frame,uint8_t *rgba,
                            int graphic,int x,int y)
{
    static uint8_t before[320*200],restored[320*200],native[320*200];
    static uint8_t base[1280*800*4],epx[640*400*4];
    int l,t,w,h,at=0,treasure=graphic==572||graphic==574||graphic==573||graphic==563||graphic==557||graphic==558;
    int gem=graphic==502||graphic==559||graphic==560;
    int hellion=graphic==558&&DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(s)==123;
    unsigned type,sub,changed=0,shadow=0;
    M11_GameView_HandlePointerMove(s,x,y);
    M11_GameView_Draw(s,before,320,200);
    if(!M11_Dm1ModernProgressiveCompose(s,before,base,sizeof(base))){
        if(!s->inventoryPanelActive||(graphic!=501&&!treasure)||
           !M11_Render_ExpandEpxIndexedRGBA(before,320,200,epx,640*4))return 0;
        for(int j=0;j<800;j++)for(int i=0;i<1280;i++)
            memcpy(base+(j*1280+i)*4,epx+(j/2*640+i/2)*4,4);
    }
    memcpy(frame,before,sizeof(before));
    M11_GameView_DrawLeaderHandCursor(s,frame,320,200);
    memcpy(native,frame,sizeof(native));
    if(!M11_GameView_Dm1ModernLeaderCursorFrame(s,frame,restored,&l,&t,&w,&h,&type,&sub)||
       memcmp(before,restored,sizeof(before))||t!=y-(gem?6:(graphic==572||graphic==574)?7:8)||
       (gem ? l!=x-8||w!=15||h!=11||type!=THING_TYPE_JUNK||
               sub!=(graphic==502?26u:graphic==559?27u:28u) :
        graphic==572 ? l!=x-6||w!=13||h!=14||type!=THING_TYPE_JUNK||sub!=46 :
        graphic==574 ? l!=x-5||w!=10||h!=5||type!=THING_TYPE_JUNK||sub!=48 :
        treasure ? l!=x-8||w!=16||h!=(hellion?13:graphic==557||graphic==558?16:15)||type!=THING_TYPE_JUNK||
                   sub!=(graphic==557?39u:hellion?40u:graphic==558?41u:graphic==563?44u:47u) :
                l!=x-6||w!=12||h!=16||type!=THING_TYPE_POTION)||
       dm1_item_sprite_index(type,sub)!=graphic)return 0;
    while(at<320*200 && native[at]==before[at])at++;
    if(at==320*200)return 0;
    if(gem){
        /* Missing atlas ownership must retain the native F0702 cursor. */
        int saved=s->assetLoader.cacheUsed;
        s->assetLoader.cacheUsed=0;
        int requested=M11_Dm1ModernProgressiveCursorRequested(s,frame);
        s->assetLoader.cacheUsed=saved;
        if(requested)return 0;
    }
    /* A later overlay writing even one F0702 pixel must keep its byte.
     * Moving the pointer, advancing a tick or losing PC34 identity also
     * invalidates the old underlay without consuming the receipt. */
    frame[at]^=1;
    if(M11_Dm1ModernProgressiveCursorRequested(s,frame))return 0;
    frame[at]^=1;
    s->world.gameTick++;
    int stale=M11_Dm1ModernProgressiveCursorRequested(s,frame);
    s->world.gameTick--;
    s->bootAssetMd5[0]^=1;
    stale|=M11_Dm1ModernProgressiveCursorRequested(s,frame);
    s->bootAssetMd5[0]^=1;
    int icon=s->leaderHandIconIndex;
    s->leaderHandIconIndex=DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(s)^1;
    stale|=M11_Dm1ModernProgressiveCursorRequested(s,frame);
    s->leaderHandIconIndex=icon;
    s->dm1SourcePointerHidden=1;
    stale|=M11_Dm1ModernProgressiveCursorRequested(s,frame);
    s->dm1SourcePointerHidden=0;
    s->presentationMode=M12_PRESENTATION_V1_ORIGINAL;
    stale|=M11_Dm1ModernProgressiveCursorRequested(s,frame);
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    int previous=presentSuccess;
#endif
    if(stale||!M11_Dm1ModernProgressiveCursorRequested(s,frame)||
       !M11_Dm1ModernProgressiveCompose(s,frame,rgba,sizeof(base))||
       memcmp(frame,native,sizeof(native)))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    if(!s->inventoryPanelActive&&getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")&&
       presentSuccess!=previous+1)return 0;
#endif
    for(int j=0;j<800;j++)for(int i=0;i<1280;i++){
        const uint8_t *p=rgba+(j*1280+i)*4,*q=base+(j*1280+i)*4;
        if(!memcmp(p,q,4))continue;
        if(i/4<l||i/4>=l+w+2||j/4<t||j/4>=t+h+2||p[3]!=255)return 0;
        if(i/4>=l+w||j/4>=t+h){
            if(p[0]>q[0]||p[1]>q[1]||p[2]>q[2])return 0;
            shadow++;
        }
        changed++;
    }
    if(changed<128||(!shadow&&x<300))return 0;
    if(gem){
        uint8_t palette[256][3];
        if(!M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
        /* F0702 keeps the native hotspot. The top-left sparkle is
         * at (1,2) in the icon, above the fitted 3D crown. */
        const uint8_t *glint=palette[graphic==502?4:graphic==559?11:7];
        for(int j=t*4;j<t*4+4;j++)for(int i=(l+1)*4;i<(l+2)*4;i++)
            if(memcmp(rgba+4*(j*1280+i),glint,3))return 0;
    }
    /* The normal 4x host path used to bypass progressive composition
     * entirely when a floor mesh remained on map 7. Check the HUD
     * outside the jittered viewport, including the pointer hit test. */
    if(x==270||s->inventoryPanelActive){
        int width,height;
        memcpy(M11_Render_GetFramebuffer(),frame,sizeof(native));
        if(!M11_MainLoop_TestPresentDm1ModernGameFrame(s,x,y))return 0;
        const uint8_t *shown=M11_Render_GetPresentedRGBA(&width,&height);
        if(!shown||width!=1280||height!=800)return 0;
        for(int j=t*4;j<(t+h+2)*4;j++){
            int pos=(j*1280+l*4)*4;
            if(memcmp(shown+pos,rgba+pos,(w+2)*4*4))return 0;
        }
    }
    M11_GameView_HandlePointerMove(s,100,100);
    if(M11_Dm1ModernProgressiveCursorRequested(s,frame))return 0;
    printf("PC34 F0702 G%d pack=%d at (%d,%d) changed=%u shadow=%u\n",
           graphic,s->inventoryPanelActive,x,y,changed,shadow);
    return 1;
}

/* Tick 7 has two front-facing Oitus of the same type. The centre
 * attacks, the side does not. Repeat when the side turns on tick 9.
 * Compare V1 before toggling the aspect and the type-wide cue. */
static int oitu_strike_check(M11_GameViewState *s,uint8_t *frame,uint8_t *rgba)
{
    static uint8_t original[320*200],pixels[112*81*4];
    struct CreatureAIState_Compat *center=NULL,*side=NULL;
    for(int i=0;i<s->world.creatureAICount;i++){
        struct CreatureAIState_Compat *a=&s->world.creatureAI[i];
        if(a->reserved0==0xae)center=a;
        if(a->reserved0==0xaf)side=a;
    }
    unsigned tick=s->world.gameTick;
    int turn=tick==9;
    if((tick!=7 && !turn) || !center || !side || s->attackCueTimer ||
       center->aspect[0]!=(turn?0xb8:0x8f) || side->aspect[0]!=0x47)return 0;
    s->presentationMode=M12_PRESENTATION_V1_ORIGINAL;
    M11_GameView_Draw(s,original,320,200);
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    for(int y=33;y<169;y++)if(memcmp(original+y*320,frame+y*320,224))return 0;
    M11_Dm1CreatureHostPresentationReceipt r={0};
    M11_GameView_GetDm1CreatureHostPresentationReceipt(&r);
    if(!r.valid || r.groupThing!=0x10ae || r.graphicsId!=656)return 0;
    M11_GameView_Draw(s,frame,320,200);
    /* Changing only the attack flip invalidates the previous draw
     * and horizontally reverses its complete F0115 projection. */
    static uint8_t unflipped[112*77*4];
    uint64_t creatures=0,items=0;
    unsigned w,h;
    if(!M11_GameView_CopyDm1CreatureDrawProjectedRgba(
           s,2,&r,unflipped,sizeof(unflipped),&w,&h) || w!=112 || h!=77 || r.mirrored)return 0;
    center->aspect[0]^=0x40;
    int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,&creatures,&items);
    M11_GameView_Draw(s,frame,320,200);
    ok=ok && !creatures && !items && M11_GameView_CopyDm1CreatureDrawProjectedRgba(
        s,2,&r,pixels,sizeof(pixels),&w,&h) && w==112 && h==77 && r.graphicsId==656 && r.mirrored;
    if(ok)for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++)
        if(memcmp(unflipped+(y*w+x)*4,pixels+(y*w+w-1-x)*4,4))ok=0;
    center->aspect[0]^=0x40;
    M11_GameView_Draw(s,frame,320,200);
    if(!ok)return 0;
    /* A stale G656 receipt cannot authorize a Modern attack. */
    center->aspect[0]^=0x80;
    ok=M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,&creatures,&items);
    int prior=s->attackCueCreatureType;
    s->attackCueTimer=1;s->attackCueCreatureType=21;
    M11_GameView_Draw(s,frame,320,200);
    for(unsigned j=1;j<=2;j++){
        if(!M11_GameView_CopyDm1CreatureDrawProjectedRgba(
              s,j,&r,pixels,sizeof(pixels),&w,&h) || r.graphicsId!=(j==2?653:turn?901:899))ok=0;
    }
    center->aspect[0]^=0x80;
    s->attackCueTimer=0;s->attackCueCreatureType=prior;
    M11_GameView_Draw(s,frame,320,200);
    return ok && !creatures && !items && center->aspect[0]==(turn?0xb8:0x8f) &&
           s->world.gameTick==tick;
}

/* The pickup turns three Oitus towards the party: one straight ahead and
 * two in the side lane, at D2 and D3. Verify every original sample,
 * including those behind a nearer Oitu or the wall of the side lane. */
static int oitu_pair_check(M11_GameViewState *s,uint8_t *frame,uint8_t *rgba,int west,int turn)
{
    static uint8_t owner[224*136],writers[224*136],wall[224*136],marks[224*136];
    static uint8_t pixels[112*81*4],back[224*136],bg[224*136];
    if(!turn && s->world.gameTick==2){
        /* Mixed front aspects after pickup, including the reflected
         * west side Oitu beside its unreflected neighbour. */
        static uint8_t original[320*200];
        s->presentationMode=M12_PRESENTATION_V1_ORIGINAL;
        M11_GameView_Draw(s,original,320,200);
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        M11_GameView_Draw(s,frame,320,200);
        for(int y=33;y<169;y++)if(memcmp(original+y*320,frame+y*320,224))return 0;
    }
    const int strike=west && s->world.gameTick>=7;
    if(turn && !strike)return 0;
    enum {COUNT=3};
    /* East and west at pickup, west strike, west strike after turn.
     * Each row holds the visible samples of an Oitu, those behind a
     * nearer one and those behind a wall, for D3, D2 and D1. */
    static const unsigned samples[][COUNT][3]={
        {{227,87,179},{347,0,599},{2609,0,0}},{{217,99,177},{404,0,597},{2609,0,0}},
        {{220,155,118},{382,0,601},{3501,0,0}},{{229,140,124},{315,0,730},{3501,0,0}}
    };
    const unsigned (*expected)[3]=samples[west+strike+turn];
    uint64_t creatures=0,items=0;
    unsigned seen[COUNT]={0},stale=0,plate=0,foreground=0;
    if(M11_GameView_GetDm1CreatureDrawCount()!=COUNT ||
       !M11_GameView_CopyDm1ModernProgressiveOwnership(s,owner,sizeof(owner)) ||
       !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,writers,sizeof(writers)) ||
       !M11_GameView_CopyDm1ModernWallCreatureOrder(s,wall,sizeof(wall)) ||
       !M11_GameView_CopyDm1ModernProgressiveFloorOrnaments(s,3,west?1:-1,marks,sizeof(marks)))
        return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    int before=presentSuccess;
#endif
    if(!M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,&creatures,&items) ||
       creatures!=7 || items!=(west?0u:1u))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") && presentSuccess!=before+1)return 0;
#endif
    memset(back,0,sizeof(back));
    if(!M11_GameView_RestoreDm1ModernCreatureBackground(s,creatures,items,back,bg,sizeof(back)))return 0;
    for(unsigned i=0;i<224*136;i++){
        unsigned x=i%224,y=i/224+33;
        if(marks[i]){
            if(writers[i] || owner[i]!=2 || marks[i]!=frame[y*320+x])return 0;
            plate++;
        }
        if(wall[i]==COUNT){
            if(writers[i] || owner[i]!=1 || (west?x>32:x<191))return 0;
            foreground++;
        }
        if(!writers[i])continue;
        if(writers[i]>COUNT || owner[i] || !back[i])return 0;
        if(writers[i]==COUNT && frame[y*320+x]==16)stale=y*320+x;
    }
    if(!stale || plate!=(west?36u:27u) ||
       foreground!=(west?4235u:4234u))return 0;
    for(unsigned j=0;j<COUNT;j++){
        static const int ahead[3]={898,899,653};
        static const int places[][COUNT][2]={
            {{153,74},{166,73},{56,77}},{{24,74},{0,73},{56,76}},
            {{24,74},{0,73},{55,77}},{{24,74},{0,70},{56,75}}
        };
        const int *place=places[west+strike+turn][j];
        M11_Dm1CreatureHostPresentationReceipt r={0};
        unsigned w,h,visible=0,nearer=0,hidden=0;
        int profile=turn && j==1;
        /* The D2 one stands at the edge of the view, where F0791 cuts it. */
        if(!M11_GameView_CopyDm1CreatureDrawProjectedRgba(s,j,&r,pixels,sizeof(pixels),&w,&h) ||
           r.graphicsId!=(profile?901:j==2 && strike?656:ahead[j]) || r.creatureType!=21 ||
           r.mirrored!=(j==1?!turn:j==2?west && !strike:0) ||
           r.groupThing!=(j==0?0x1087:j==2?(west?0x10ae:0x10ad):(west?0x10af:0x10ac)) ||
           r.destinationX!=place[0] || r.destinationY!=place[1] ||
           w!=(j==0?49u:j==2?112u:!west?58u:strike?61u:62u) ||
           h!=(j==0?33u:j==2?77u:profile?53u:50u))return 0;
        for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
            if(!pixels[(y*w+x)*4+3])continue;
            unsigned i=(r.destinationY-33+y)*224+r.destinationX+x;
            if(writers[i]==j+1)visible++;
            else if(writers[i]>j+1)nearer++;
            else if(wall[i]>j && owner[i]==1)hidden++;
            else return 0;
        }
        if(visible!=expected[j][0] || nearer!=expected[j][1] || hidden!=expected[j][2])return 0;
        seen[j]=visible;
    }
    if(!fixed_room_light(1))return 0;
    int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,&creatures,&items);
    if(!fixed_room_light(0) || !ok || creatures!=7)return 0;
    /* The red coverage thresholds also use the fixed room. The
     * source masks above still come from the default cellar. The bodies
     * in the side lane end at the wall of the party's own square. */
    unsigned tint[COUNT]={0},spilled=0;
    for(unsigned i=0;i<224*136;i++){
        unsigned x=i%224,y=i/224+33;
        const uint8_t *p=rgba+(((y*4+2)*1280+x*4+2)*4);
        int red=p[0]>60 && p[0]>2*p[1];
        if(writers[i])tint[writers[i]-1]+=red;
        else spilled+=red && wall[i]==COUNT;
    }
    if(tint[0]<20 || tint[1]<50 || tint[2]<700 || spilled)return 0;
    /* A stale centre pixel or dead group must reject the
     * formation. */
    frame[stale]=31;
    ok=M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,&creatures,&items);
    frame[stale]=16;
    if(!ok || creatures || items)return 0;
    unsigned index=west?0x87:0xac;
    if(index>=(unsigned)s->world.things->groupCount)return 0;
    int health=s->world.things->groups[index].health[0];
    s->world.things->groups[index].health[0]=0;
    ok=M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,&creatures,&items);
    s->world.things->groups[index].health[0]=health;
    if(!health || !ok || creatures || items)return 0;
    printf("PC34 Oitus west=%d D3=%u D2=%u D1=%u\n",west,seen[0],seen[1],seen[2]);
    return 1;
}

/* Recruit through the mirror and use a controlled F0003 entry. */
static int creature_approach_with_champion(M11_GameViewState *s,const char *archive,uint8_t *frame,
                        int map,int x,int y,int direction,int halk)
{
    uint8_t palette6[256][3];
    int left=M11_DM1_MOUSE_MASK_LEFT;
    M11_GameView_Shutdown(s);
    M11_GameView_Init(s);
    if(!M11_GameView_StartDm1(s,archive))return 0;
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    s->world.party.mapX=halk?7:9;s->world.party.mapY=halk?9:13;s->world.party.direction=halk?0:1;
    if(!pointer_click(s,frame,112,83,left)||!s->candidateMirrorPanelActive||
       !pointer_click(s,frame,130,115,left)||s->world.party.championCount!=1 ||
       memcmp(s->world.party.champions[0].name,halk?"HALK":"TIGGY",halk?4:5))return 0;
    s->world.party.mapIndex=s->world.newPartyMapIndex=map;
    s->world.party.mapX=x;s->world.party.mapY=y;s->world.party.direction=direction;
    if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED ||
       s->world.partyMapIndex!=map || s->world.newPartyMapIndex!=-1 ||
       !dm1_viewport_3d_build_pc34_indexed_palette_for_map(M11_GameView_GetDungeonPaletteIndex(s),
            &s->world.dungeon->maps[map],palette6) ||
       M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK)return 0;
    return 1;
}

static int creature_approach(M11_GameViewState *s,const char *archive,uint8_t *frame,
                        int map,int x,int y,int direction)
{
    return creature_approach_with_champion(s,archive,frame,map,x,y,direction,0);
}

/* The original map 2 placement lacks a complete G78 floor underlay.
 * Pick up the Huke there, then use a controlled map change to the
 * Hall where both near cells have a verified floor. */
static int elven_huke_check(M11_GameViewState *s,const char *archive,
                            uint8_t *indexed,uint8_t *rgba)
{
    if(!creature_approach(s,archive,indexed,2,19,4,0))return 0;
    M11_GameView_Draw(s,indexed,320,200);
    M11_Dm1FloorItemHostPresentationReceipt r={0};
    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
    uint64_t creatures=0,items=0;
    int left=M11_DM1_MOUSE_MASK_LEFT;
    if(!r.valid||r.sourceThing!=0x184b||r.graphicsId!=506||
       r.destinationX!=36||r.destinationY!=148||r.sourceZoneRow!=11||
       !M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&creatures,&items)||
       creatures||items||!pointer_click(s,indexed,70,155,left)||
       DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=0x184b)return 0;
    s->world.party.mapIndex=s->world.newPartyMapIndex=0;
    s->world.party.mapX=14;s->world.party.mapY=3;s->world.party.direction=2;
    return M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&
           s->world.partyMapIndex==0&&s->world.newPartyMapIndex==-1&&
           garment_drop_check(s,indexed,rgba,1,506,0xd84b,14)&&
           pointer_click(s,indexed,150,155,left)&&
           garment_drop_check(s,indexed,rgba,0,506,0x984b,14);
}

/* DUNGEON.C G0237:185,200,253,254,258. The G518 receipt belongs to
 * Mithral Mail in the leg slot, G521 to the Poleyn of Darc, G571 to
 * the rope, G572 to the Rabbit Foot and G577 to the Magnifier. */
static int floor_equipment_check(M11_GameViewState *s,const char *archive,
                            uint8_t *indexed,uint8_t *rgba)
{
    static const struct {
        int map,x,y,facing,thing,graphic,type,subtype,left,top,width,height,opaque,mirror;
    } cases[]={
        {6,4,14,2,0xa8af,562,THING_TYPE_JUNK,43,79,123,10,8,70,0},
        {1,14,31,1,0x28eb,578,THING_TYPE_JUNK,42,71,135,13,11,120,0},
        {1,15,30,2,0x28eb,578,THING_TYPE_JUNK,42,145,135,13,11,120,1},
        {11,24,28,3,0x1868,521,THING_TYPE_ARMOUR,50,124,114,36,17,377,0},
        {5,18,27,1,0x5875,518,THING_TYPE_ARMOUR,35,61,117,39,14,391,0},
        {8,17,1,3,0x68ab,571,THING_TYPE_JUNK,45,133,133,27,13,261,0},
        {2,24,3,2,0xa8b5,572,THING_TYPE_JUNK,46,79,127,10,4,12,0},
        {9,17,3,1,0xa912,577,THING_TYPE_JUNK,50,136,125,11,6,30,0}
    };
    for(unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);i++){
        if(!creature_approach(s,archive,indexed,cases[i].map,cases[i].x,cases[i].y,
                              cases[i].facing))return 0;
        /* Group 0x72 would stand behind the first one. */
        if(!i && !group_on_floor(s,group_on_square(s,0x72,6,4,17),6,4,17,0))return 0;
        M11_GameView_Draw(s,indexed,320,200);
        M11_Dm1FloorItemHostPresentationReceipt r={0};
        M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
        unsigned type,subtype;
        uint8_t writers[224*136];
        if(!r.valid||r.sourceThing!=cases[i].thing||r.graphicsId!=cases[i].graphic||
           r.sourceMirrored!=cases[i].mirror||r.sourceZone!=2500||r.sourceZoneRow!=8||
           r.destinationX!=cases[i].left||r.destinationY!=cases[i].top||
           r.destinationW!=cases[i].width||r.destinationH!=cases[i].height||
           !dm1_modern_item_identity(s->world.things,r.sourceThing,r.graphicsId,&type,&subtype)||
           type!=(unsigned)cases[i].type||subtype!=(unsigned)cases[i].subtype||
           !M11_GameView_CopyDm1ModernProgressiveItemOwners(s,writers,sizeof(writers)))return 0;
        int opaque=0;
        for(unsigned j=0;j<sizeof(writers);j++)opaque+=writers[j]!=0;
        if(opaque!=cases[i].opaque)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
        checkFloorObject=&r;
#endif
        uint64_t creatures=0,items=0;
        int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&creatures,&items);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        checkFloorObject=NULL;
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
           (presentSuccess!=before+1||
            (type==THING_TYPE_ARMOUR && observedArmourSubtype!=cases[i].subtype)))return 0;
#endif
        if(!ok||creatures||items!=1)return 0;
    }
    return 1;
}

/* Map 13 Dragon97 has one centred member. First let F0179 latch its
 * attack, then isolate the four G0219:1651 views without the fireball. */
static int dragon_pose_check(M11_GameViewState *s,const char *archive,
                              uint8_t *indexed,uint8_t *rgba)
{
    if(!creature_approach(s,archive,indexed,13,24,8,2))return 0;
    for(int tick=0;tick<=2;tick++){
        if(tick && M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)return 0;
        M11_GameView_Draw(s,indexed,320,200);
        M11_Dm1CreatureHostPresentationReceipt r={0};
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&r);
        if(!r.valid||r.groupThing!=0x1061||r.creatureType!=24||
           r.graphicsId!=(tick==2?668:665)||r.mirrored!=(tick!=1)||
           M11_GameView_GetDm1ProjectileDrawCount()!=(unsigned)(tick==2))return 0;
        if(tick==2){
            static uint8_t projectile[224*136*4];
            uint8_t palette[256][3];
            M11_Dm1ProjectileHostPresentationReceipt shot={0};
            unsigned w,h,visible=0;
            uint64_t meshes=0,items=0;
            if(!M11_GameView_CopyDm1ProjectileDrawProjectedRgba(s,0,&shot,
                   projectile,sizeof(projectile),&w,&h) ||
               !shot.valid || shot.graphicsId!=482 || shot.drawSequence!=1 || r.drawSequence!=2 ||
               !M11_Render_CopyIndexedPaletteRgb8(palette) ||
               !M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,
                   1280*800*4,&meshes,&items) || meshes!=1 || items)return 0;
            /* The C14 is drawn before G668, which covers part of it.
             * Preserve its surviving native pixels beside the relit
             * Dragon on the 4x output canvas. */
            static uint8_t actor[224*136];
            if(!M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,actor,sizeof(actor)))return 0;
            for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
                const uint8_t *p=projectile+4*(y*w+x);
                if(!p[3])continue;
                int sx=shot.destinationX+(int)x,sy=shot.destinationY+(int)y;
                if(sx<0 || sx>=224 || sy<33 || sy>=169)return 0;
                if(actor[(sy-33)*224+sx])continue;
                if(memcmp(p,palette[indexed[sy*320+sx]],3))return 0;
                for(int j=0;j<4;j++)for(int i=0;i<4;i++)
                    if(memcmp(rgba+4*(((sy*4+j)*1280)+sx*4+i),p,4))return 0;
                visible++;
            }
            if(!visible)return 0;
        }
    }
    if(!creature_approach(s,archive,indexed,13,24,8,2))return 0;
    int ai=0;
    while(ai<s->world.creatureAICount && s->world.creatureAI[ai].reserved0!=0x61)ai++;
    if(ai==s->world.creatureAICount)return 0;
    /* Capture the actual G665–G668 source slots before host palette
     * conversion. DUNVIEW.C G0219:1651 and F0093:2017 select red
     * replacement sets for both slots through VIDEODRV.C F8160. */
    static const uint8_t ramp[6][2]={{32,24},{24,16},{16,8},{8,0},{0,0},{0,0}};
    for(int light=0;light<6;light++){
        uint8_t palette6[256][3];
        if(!dm1_viewport_3d_build_pc34_indexed_palette_for_map(light,&s->world.dungeon->maps[13],palette6))
            return 0;
        if(!light && (palette6[24][0]!=63 || palette6[24][1] || palette6[24][2]))return 0;
        for(int j=0;j<2;j++)
            if(palette6[25+j][0]!=ramp[light][j] || palette6[25+j][1] || palette6[25+j][2])return 0;
    }
    static const unsigned highlights[4]={386,900,980,399};
    static const unsigned red[4][2]={{3481,1990},{5169,2318},{4253,1616},{2532,2099}};
    for(unsigned i=0;i<4;i++){
        const M11_AssetSlot *native=M11_AssetLoader_Load(&s->assetLoader,665+i);
        if(!native||!native->loaded||!native->pixels||native->width!=(i==1?144:128)||
           native->height!=94)return 0;
        unsigned a=0,b=0,highlight=0;
        for(unsigned j=0;j<(unsigned)native->width*native->height;j++){
            highlight+=native->pixels[j]==8;
            a+=native->pixels[j]==9;
            b+=native->pixels[j]==10;
        }
        if(highlight!=highlights[i]||a!=red[i][0]||b!=red[i][1])return 0;
    }
    /* Side and rear images suppress the attack even when latched. */
    static const struct {int facing,aspect,graphic,mirror;} cases[]={
        {0,0,665,0},{0,0xc0,668,1},{1,0x80,666,1},{2,0x80,667,0},{3,0x80,666,0}
    };
    for(unsigned k=0;k<sizeof(cases)/sizeof(*cases);k++){
        int dir=cases[k].facing;
        s->world.creatureAI[ai].groupDirection=dir;
        s->world.pc34ActiveGroupDirections[ai]=(uint8_t)dir;
        s->world.creatureAI[ai].aspect[0]=(uint8_t)cases[k].aspect;
        M11_GameView_Draw(s,indexed,320,200);
        M11_Dm1CreatureHostPresentationReceipt r={0};
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&r);
        if(!r.valid||r.groupThing!=0x1061||r.creatureType!=24||r.graphicsId!=cases[k].graphic||
           r.mirrored!=cases[k].mirror||r.destinationX!=((dir&1)?40:48)||r.destinationY!=59||
           r.destinationW!=((dir&1)?144:128)||r.destinationH!=94||
           M11_GameView_GetDm1CreatureDrawCount()!=1||M11_GameView_GetDm1ProjectileDrawCount())return 0;
        uint64_t meshes=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        uint8_t writers[224*136];
        if(!M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,writers,sizeof(writers)))return 0;
        silhouetteWriters=writers;
        int before=presentSuccess;
#endif
        int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&items);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        silhouetteWriters=NULL;
#endif
        if(!ok||meshes!=1||items)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
           (presentSuccess!=before+1||observedSingleFacing!=dir||observedSingleMirror!=r.mirrored||
            observedSingleAttack!=(r.graphicsId==668)))return 0;
#endif
    }
    /* F0128:8491-8542. Face east down map 13 row 9. G297 is on
     * the left wall at D2 and D3. G503, G552 and G560 follow G924.
     * G552 lies on top of the whole G503. */
    static const int profiles[]={666,925,924};
    static const unsigned wallPixels[]={0,57,23};
    static uint8_t wall[224*136*4],item[224*136],writers[224*136];
    uint8_t palette[256][3];
    if(!M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
    for(int d=0;d<3;d++)for(int dir=0;dir<=2;dir+=2){
        s->world.party.direction=1;
        s->world.party.mapY=9;
        s->world.party.mapX=23-d;
        s->world.creatureAI[ai].groupDirection=dir;
        s->world.pc34ActiveGroupDirections[ai]=(uint8_t)dir;
        s->world.creatureAI[ai].aspect[0]=0;
        M11_GameView_Draw(s,indexed,320,200);
        M11_Dm1CreatureHostPresentationReceipt r={0};
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&r);
        unsigned pixels=0;
        if(!r.valid || r.groupThing!=0x1061 || r.graphicsId!=profiles[d] ||
           r.mirrored!=(dir==0) || r.depthIndex!=d ||
           M11_GameView_GetDm1FloorItemDrawCount()!=(d==2?3u:0u) ||
           !M11_GameView_CopyDm1ModernWallOrnamentsRgba(s,wall,sizeof(wall),&pixels) ||
           pixels!=wallPixels[d] ||
           !M11_GameView_CopyDm1ModernProgressiveItemOwners(s,item,sizeof(item)) ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,writers,sizeof(writers)))return 0;
        uint64_t meshes=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        silhouetteWriters=writers;
        int before=presentSuccess;
#endif
        int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&items);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        silhouetteWriters=NULL;
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
           (presentSuccess!=before+1 || observedSingleFacing!=dir ||
            observedSingleMirror!=r.mirrored || observedSingleAttack))return 0;
#endif
        if(!ok || meshes!=1 || items)return 0;
        unsigned seen[4]={0};
        int samples[4]={0};
        for(int i=0;i<224*136;i++)if(item[i] || wall[4*i+3]){
            if(item[i]>3 || writers[i] || (item[i] && wall[4*i+3]))return 0;
            seen[item[i]]++;
            samples[item[i]]=320*(33+i/224)+i%224;
            int x=i%224,y=33+i/224;
            for(int j=0;j<4;j++)for(int k=0;k<4;k++)
                if(memcmp(rgba+4*(1280*(4*y+j)+4*x+k),palette[indexed[320*y+x]],3))return 0;
        }
        if(seen[0]!=pixels || seen[1] || seen[2]!=(d==2?103u:0u) || seen[3]!=(d==2?23u:0u))return 0;
        if(d==2 && !dir){
            /* Reject stale G297/G503/G552/G560 data or a changed second
             * sensor instead of drawing over an unverified overlay. */
            struct DungeonThings_Compat *t=s->world.things;
            if(!t->sensors || t->sensorCount<=539 || t->sensors[539].sensorType!=8 ||
               t->sensors[539].ornamentOrdinal)return 0;
            for(int k=0;k<5;k++){
                if(k==1)continue;
                uint8_t old=0;
                if(k<4){
                    /* Several map 13 palette entries resolve to black. */
                    old=indexed[samples[k]];
                    int replacement=16;
                    while(replacement<32 && !memcmp(palette[old],palette[replacement],3))replacement++;
                    if(replacement==32)return 0;
                    indexed[samples[k]]=(uint8_t)replacement;
                }else t->sensors[539].ornamentOrdinal=1;
                ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&items);
                if(k<4)indexed[samples[k]]=old;
                else t->sensors[539].ornamentOrdinal=0;
                if(!ok || meshes || items)return 0;
            }
        }
    }
    return 1;
}

/* A dark palette can make a creature entirely black. Check each
 * source texel via F0129's half-step 6.6 sampler before colour. */
static int keyed_single_projection(M11_GameViewState *s,
    const M11_Dm1CreatureHostPresentationReceipt *receipt,unsigned graphic,
    int width,int height,const uint8_t *original,const uint8_t *sprite,const uint8_t *writers,
    unsigned w,unsigned h,uint8_t palette[256][3],int expectedOpaque,int expectedLit,
    uint32_t retailDigest)
{
    const M11_AssetSlot *native=M11_AssetLoader_Load(&s->assetLoader,graphic);
    if(!native || !native->pixels || native->width!=width || native->height!=height || !w || !h)return 0;
    unsigned sx=width*64u/w,sy=height*64u/h;
    uint32_t digest=2166136261u;
    int opaque=0,lit=0;
    for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
        unsigned u=(sx/2+(receipt->mirrored?w-1-x:x)*sx)>>6,v=(sy/2+y*sy)>>6;
        int pixel=native->pixels[v*native->width+u]!=4;
        if((sprite[4*(y*w+x)+3]!=0)!=pixel ||
           writers[(receipt->destinationY-33+y)*224+receipt->destinationX+x]!=pixel)return 0;
        if(pixel){
            const uint8_t *rgb=sprite+4*(y*w+x);
            if(memcmp(rgb,palette[original[(receipt->destinationY+y)*320+receipt->destinationX+x]],3))return 0;
            for(int j=0;j<3;j++)digest=(digest^rgb[j])*16777619u;
            lit+=rgb[0] || rgb[1] || rgb[2];
            opaque++;
        }
    }
    return opaque==expectedOpaque && lit==expectedLit && (!retailDigest || digest==retailDigest);
}

/* Map 12, controlled views of the original single Lord Chaos.
 * Hold the attack through both profiles and the rear. F0115:5321-5330
 * selects the attack bitmap only when he faces the party. */
static int chaos_pose_check(M11_GameViewState *s,const char *archive,
                            uint8_t *indexed,uint8_t *rgba)
{
    if(!creature_approach(s,archive,indexed,12,15,1,0))return 0;
    int ai=0;
    while(ai<s->world.creatureAICount && s->world.creatureAI[ai].reserved0!=0x5f)ai++;
    if(ai==s->world.creatureAICount)return 0;
    static const struct {int facing,aspect,graphic[3],opaque[3],lit[3];} cases[]={
        {2,0,{661,915,914},{4902,2130,937},{2,0,0}},
        {2,0xc0,{664,921,920},{5061,2205,980},{6,1,0}},
        {2,0x80,{664,921,920},{5061,2205,980},{6,1,0}},
        {3,0x80,{662,917,916},{4218,1833,809},{1,0,0}},
        {0,0x80,{663,919,918},{5031,2190,970},{0,0,0}},
        {1,0x80,{662,917,916},{4218,1833,809},{1,0,0}}
    };
    static const int width[]={64,42,28},bottom[]={153,123,107},height[]={96,63,42};
    static uint8_t original[320*200],sprite[64*96*4],writers[224*136];
    uint8_t palette[256][3];
    if(!M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
    for(int d=0;d<3;d++)for(unsigned k=0;k<sizeof(cases)/sizeof(*cases);k++){
        int dir=cases[k].facing,side=dir&1;
        s->world.party.mapY=1+d;
        s->world.creatureAI[ai].groupDirection=dir;
        s->world.pc34ActiveGroupDirections[ai]=(uint8_t)dir;
        s->world.things->groups[0x5f].direction=dir;
        s->world.creatureAI[ai].aspect[0]=cases[k].aspect;
        /* Deliberately contradict the selected attack with the global cue. */
        s->attackCueTimer=!cases[k].aspect;
        s->attackCueCreatureType=23;
        s->presentationMode=M12_PRESENTATION_V1_ORIGINAL;
        M11_GameView_Draw(s,original,320,200);
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        M11_GameView_Draw(s,indexed,320,200);
        for(int y=33;y<169;y++)if(memcmp(original+y*320,indexed+y*320,224))return 0;
        M11_Dm1CreatureHostPresentationReceipt r={0};
        unsigned w,h;
        int expectedH=height[d]-(side?(d?1:2):0);
        if(!M11_GameView_CopyDm1CreatureDrawProjectedRgba(s,0,&r,sprite,sizeof(sprite),&w,&h) ||
           !r.valid || r.groupThing!=0x105f || r.creatureType!=23 || r.graphicsId!=cases[k].graphic[d] ||
           r.mirrored!=(dir==3 || cases[k].aspect==0xc0) || r.depthIndex!=d || r.destinationX!=112-width[d]/2 ||
           r.destinationY!=bottom[d]-expectedH || r.destinationW!=width[d] || r.destinationH!=expectedH ||
           (int)w!=width[d] || (int)h!=expectedH ||
           M11_GameView_GetDm1CreatureDrawCount()!=1 || M11_GameView_GetDm1ProjectileDrawCount() ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,writers,sizeof(writers)))return 0;
        if(!keyed_single_projection(s,&r,cases[k].graphic[0],64,side?94:96,original,
                                    sprite,writers,w,h,palette,cases[k].opaque[d],cases[k].lit[d],0))return 0;
        if(d==2 && cases[k].aspect==0xc0){
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            int presented=presentSuccess;
#endif
            memcpy(M11_Render_GetFramebuffer(),indexed,320*200);
            if(!M11_MainLoop_TestPresentDm1ModernGameFrame(s,160,100))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
               (presentSuccess!=presented+1 || observedSingleFacing!=dir ||
                !observedSingleMirror || !observedSingleAttack))return 0;
#endif
        }
        uint64_t meshes=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        silhouetteWriters=writers;
        int before=presentSuccess;
#endif
        int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&items);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        silhouetteWriters=NULL;
#endif
        if(!ok||meshes!=1||items)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
           (presentSuccess!=before+1||observedSingleFacing!=dir||observedSingleMirror!=r.mirrored||
            observedSingleAttack!=(cases[k].graphic[0]==664)))return 0;
#endif
    }
    return 1;
}

/* Map 8 group 70 at (2,25) gives an unobstructed centre lane at
 * all three depths. G0219:1631 uses coordinate set 1. F0115:5244-5255
 * selects cell 3 for both profiles and cell 4 for the other poses. */
static int pain_rat_pose_check(M11_GameViewState *s,const char *archive,
                               uint8_t *indexed,uint8_t *rgba)
{
    if(!creature_approach(s,archive,indexed,8,2,26,0))return 0;
    int ai=0;
    while(ai<s->world.creatureAICount && s->world.creatureAI[ai].reserved0!=70)ai++;
    if(ai==s->world.creatureAICount || s->world.creatureAI[ai].groupCells!=0xff)return 0;
    static const struct {int dir,aspect,g[3],opaque[3],lit[3];} cases[]={
        {0,0,{598,789,788},{2506,1086,479},{12,0,0}},
        {1,0,{597,787,786},{3970,1702,757},{70,14,0}},
        {2,0,{596,785,784},{2315,1014,445},{132,35,0}},
        {3,0,{597,787,786},{3970,1702,757},{70,14,0}},
        {2,0x80,{599,791,790},{2607,1134,506},{221,53,0}},
        {2,0xc0,{599,791,790},{2607,1134,506},{221,53,0}},
        /* F0115 keeps the side bitmap even when the attack bit is set. */
        {3,0x80,{597,787,786},{3970,1702,757},{70,14,0}}
    };
    static const struct {int x,y,w,h;} rect[3][2]={
        {{80,89,64,64},{56,81,112,64}},
        {{91,81,42,42},{75,77,73,42}},
        {{98,79,28,28},{87,76,49,28}}
    };
    static uint8_t original[320*200],sprite[112*64*4],writers[224*136];
    uint8_t palette[256][3];
    if(!M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
    for(int depth=0;depth<3;depth++)for(unsigned k=0;k<sizeof(cases)/sizeof(*cases);k++){
        int dir=cases[k].dir,side=dir&1;
        s->world.party.mapY=26+depth;
        s->world.creatureAI[ai].groupDirection=dir;
        s->world.pc34ActiveGroupDirections[ai]=(uint8_t)dir;
        s->world.creatureAI[ai].aspect[0]=cases[k].aspect;
        s->world.things->groups[70].direction=dir;
        s->presentationMode=M12_PRESENTATION_V1_ORIGINAL;
        M11_GameView_Draw(s,original,320,200);
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        M11_GameView_Draw(s,indexed,320,200);
        for(int y=33;y<169;y++)if(memcmp(original+y*320,indexed+y*320,224))return 0;
        M11_Dm1CreatureHostPresentationReceipt r={0};
        unsigned w,h;
        if(!M11_GameView_CopyDm1CreatureDrawProjectedRgba(s,0,&r,sprite,sizeof(sprite),&w,&h) ||
           !r.valid || r.groupThing!=0x1046 || r.graphicsId!=cases[k].g[depth] ||
           r.destinationX!=rect[depth][side].x || r.destinationY!=rect[depth][side].y ||
           (int)w!=rect[depth][side].w || (int)h!=rect[depth][side].h ||
           r.mirrored!=(dir==3 || r.graphicsId==785 || cases[k].aspect==0xc0) || r.depthIndex!=depth ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,writers,sizeof(writers)))return 0;
        if(!keyed_single_projection(s,&r,cases[k].g[0],side?112:64,64,original,
                                    sprite,writers,w,h,palette,cases[k].opaque[depth],cases[k].lit[depth],0))return 0;
        /* Exercise the host presenter on the west-facing profile. */
        if(dir==3 && !cases[k].aspect){
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            int presented=presentSuccess;
#endif
            memcpy(M11_Render_GetFramebuffer(),indexed,320*200);
            if(!M11_MainLoop_TestPresentDm1ModernGameFrame(s,160,100))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
               (presentSuccess!=presented+1 || observedSingleFacing!=dir ||
                !observedSingleMirror || observedSingleAttack))return 0;
#endif
        }
        uint64_t meshes=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        silhouetteWriters=writers;
        int before=presentSuccess;
#endif
        int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&items);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        silhouetteWriters=NULL;
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
           (presentSuccess!=before+1 || observedSingleFacing!=dir ||
            observedSingleMirror!=r.mirrored || observedSingleAttack!=(cases[k].g[0]==599)))return 0;
#endif
        if(!ok || meshes!=1 || items)return 0;
    }
    return 1;
}

/* Map 8 group 76 at (23,10). G0219:1632 and F0115:5321–5331
 * select G600 for both the rest and the attacking front view. */
static int ruster_pose_check(M11_GameViewState *s,const char *archive,
                             uint8_t *indexed,uint8_t *rgba)
{
    if(!creature_approach(s,archive,indexed,8,23,11,0))return 0;
    int ai=0;
    while(ai<s->world.creatureAICount && s->world.creatureAI[ai].reserved0!=0x4c)ai++;
    if(ai==s->world.creatureAICount)return 0;

    /* Diagnostic retail DUNGEON.DAT copies, map 8 in slot 0. North at
     * (23,11) for D1, south at (23,8) and (23,7) for D2/D3. FNV-1a
     * covers row-major RGB on every keyed writer in the dark scene.
     * See docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md. */
    static const struct {
        int depth,dir,graphic,x,y,w,h,opaque;
        uint32_t rgb;
    } poses[]={
        {1,0,602, 88,104,48,49,1249,0x25dba32du},
        {1,1,601, 72, 96,80,49,1601,0x01c3ad5fu},
        {1,2,600, 88,104,48,49,1411,0x8964129bu},
        {1,3,601, 72, 96,80,49,1601,0x50f52637u},
        {2,0,793, 96, 91,31,32, 595,0x423918c0u},
        {2,1,795, 86, 87,52,32, 689,0x57b73f14u},
        {2,2,797, 96, 91,31,32, 521,0x91a2f374u},
        {2,3,795, 86, 87,52,32, 689,0x0962db8cu},
        {3,0,792,101, 86,21,21, 223,0xe0148bbbu},
        {3,1,794, 94, 83,35,21, 220,0xd19615adu},
        {3,2,796,101, 86,21,21, 167,0xf80cbdf5u},
        {3,3,794, 94, 83,35,21, 220,0xe6143cc5u}
    };
    static uint8_t original[320*200];
    uint8_t palette[256][3];
    if(!M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
    for(unsigned i=0;i<sizeof(poses)/sizeof(*poses);i++){
        int depth=poses[i].depth,dir=poses[i].dir;
        s->world.party.mapY=depth==1?11:10-depth;
        s->world.party.direction=depth==1?0:2;
        s->world.creatureAI[ai].groupDirection=dir;
        s->world.pc34ActiveGroupDirections[ai]=(uint8_t)dir;
        s->world.things->groups[0x4c].direction=dir;
        uint8_t sprite[80*49*4],writers[224*136];
        unsigned w,h;
        s->presentationMode=M12_PRESENTATION_V1_ORIGINAL;
        M11_GameView_Draw(s,original,320,200);
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        M11_GameView_Draw(s,indexed,320,200);
        for(int y=33;y<169;y++)if(memcmp(original+y*320,indexed+y*320,224))return 0;
        M11_Dm1CreatureHostPresentationReceipt r={0};
        if(!M11_GameView_CopyDm1CreatureDrawProjectedRgba(s,0,&r,sprite,sizeof(sprite),&w,&h) ||
           !r.valid || r.groupThing!=0x104c || r.graphicsId!=poses[i].graphic ||
           r.destinationX!=poses[i].x || r.destinationY!=poses[i].y ||
           (int)w!=poses[i].w || (int)h!=poses[i].h || r.depthIndex!=depth-1 ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,writers,sizeof(writers)))return 0;
        uint32_t rgb=2166136261u;
        int opaque=0;
        for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
            const uint8_t *c=sprite+4*(y*w+x);
            if(writers[(r.destinationY-33+y)*224+r.destinationX+x]!=(c[3]!=0))return 0;
            if(!c[3])continue;
            if(memcmp(c,palette[original[(r.destinationY+y)*320+r.destinationX+x]],3))return 0;
            for(int j=0;j<3;j++)rgb=(rgb^c[j])*16777619u;
            opaque++;
        }
        if(opaque!=poses[i].opaque || rgb!=poses[i].rgb)return 0;
        /* F0115:5619–5620. G0223 offsets (+3,-3) at D1
         * become (+2,-2) at D2 and (+1,-1) at D3. */
        if(dir==3){
            s->world.creatureAI[ai].aspect[0]=3|(5<<3);
            M11_GameView_Draw(s,indexed,320,200);
            M11_Dm1CreatureHostPresentationReceipt shifted={0};
            M11_GameView_GetDm1CreatureHostPresentationReceipt(&shifted);
            if(!shifted.valid || shifted.graphicsId!=r.graphicsId ||
               shifted.destinationX!=r.destinationX+4-depth ||
               shifted.destinationY!=r.destinationY-4+depth)return 0;
            s->world.creatureAI[ai].aspect[0]=0;
            M11_GameView_Draw(s,indexed,320,200);
        }
        if(depth==1)continue; /* Bright D1 and attack controls follow. */
        uint64_t meshes=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        silhouetteWriters=writers;
        int before=presentSuccess;
#endif
        int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&items);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        silhouetteWriters=NULL;
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
           (presentSuccess!=before+1 || observedSingleFacing!=dir))return 0;
#endif
        if(!ok || meshes!=1 || items)return 0;
    }
    s->world.party.mapY=11;s->world.party.direction=0;
    /* The facing and the shift are those of the ACTIVE_GROUP (F0147)
     * also without a native slot. GROUP still faces west here: it lags
     * behind during a turn. */
    s->world.creatureAI[ai].groupDirection=0;
    s->world.creatureAI[ai].aspect[0]=3|(5<<3);
    s->world.pc34ActiveGroupSourceSlotValid[ai]=0;
    M11_GameView_Draw(s,indexed,320,200);
    M11_Dm1CreatureHostPresentationReceipt stale={0};
    M11_GameView_GetDm1CreatureHostPresentationReceipt(&stale);
    if(!stale.valid || stale.graphicsId!=602 || stale.mirrored || stale.destinationX!=91)return 0;
    s->world.pc34ActiveGroupSourceSlotValid[ai]=1;

    s->world.magic.magicalLightAmount=99;
    uint8_t palette6[256][3];
    if(!dm1_viewport_3d_build_pc34_indexed_palette_for_map(0,&s->world.dungeon->maps[8],palette6)||
       M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK)return 0;
    static const unsigned profile[3]={601,795,794};
    static const unsigned ochre[3]={455,546,509},cyan[3]={11,12,11};
    static const struct {int facing,attack,graphic,mirror;} cases[]={
        {2,0,600,0},{2,1,600,0},{3,0,601,1},{0,0,602,0},{1,0,601,0}
    };
    for(unsigned k=0;k<sizeof(cases)/sizeof(*cases);k++){
        int dir=cases[k].facing,attack=cases[k].attack;
        for(int depth=0;depth<3;depth++){
            int mirror=0;
            unsigned g=M11_GameView_GetCreatureSpriteForView(5,depth,dir,0,attack,&mirror);
            unsigned expected=depth?profile[depth]+2*(cases[k].graphic-601):cases[k].graphic;
            if(g!=expected||mirror!=cases[k].mirror)return 0;
        }
        s->world.creatureAI[ai].groupDirection=dir;
        s->world.pc34ActiveGroupDirections[ai]=(uint8_t)dir;
        s->world.things->groups[0x4c].direction=dir;
        s->world.creatureAI[ai].aspect[0]=attack?0x80:0;
        s->attackCueTimer=attack;
        s->attackCueCreatureType=5;
        M11_GameView_Draw(s,indexed,320,200);
        M11_Dm1CreatureHostPresentationReceipt r={0};
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&r);
        if(!r.valid||r.groupThing!=0x104c||r.creatureType!=5||r.graphicsId!=cases[k].graphic||
           r.mirrored!=cases[k].mirror||r.destinationX!=(r.graphicsId==601?72:88)||
           r.destinationY!=(r.graphicsId==601?96:104)||
           r.destinationW!=(r.graphicsId==601?80:48)||r.destinationH!=49||
           M11_GameView_GetDm1CreatureDrawCount()!=1||M11_GameView_GetDm1ProjectileDrawCount())return 0;
        /* Count the D1 projected colours, catching a second palette
         * transformation of source index 9 into index 4. */
        uint8_t sprite[80*49*4];
        unsigned w,h,brown=0,blue=0;
        if(!M11_GameView_CopyDm1CreatureDrawProjectedRgba(s,0,&r,sprite,sizeof(sprite),&w,&h)||
           w!=r.destinationW||h!=49)return 0;
        for(unsigned j=0;j<w*h;j++){
            const uint8_t *c=sprite+4*j;
            if(!c[3])continue;
            brown+=c[0]==97&&c[1]==65&&c[2]==0;
            blue+=c[0]==0&&c[1]==219&&c[2]==219;
        }
        unsigned graphic=cases[k].graphic-600;
        if(brown!=ochre[graphic]||blue!=cyan[graphic])return 0;
        if(r.graphicsId==601){
            /* The DOSBox-X east-facing profile keeps all twelve G601
             * fork pixels. West reverses their columns. Compare local
             * coordinates independently of the D1 vertical anchor. */
            const M11_AssetSlot *native=M11_AssetLoader_Load(&s->assetLoader,601);
            if(!native || !native->pixels || native->width!=80 || native->height!=49)return 0;
            for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
                const uint8_t *c=sprite+4*(y*w+x);
                int fork=c[3] && c[0]==0 && c[1]==219 && c[2]==219;
                if(fork!=(native->pixels[y*w+(dir==3?w-1-x:x)]==4))return 0;
            }
        }
        uint64_t meshes=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        uint8_t writers[224*136];
        if(!M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,writers,sizeof(writers)))return 0;
        silhouetteWriters=writers;
        int before=presentSuccess;
#endif
        int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&items);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        silhouetteWriters=NULL;
#endif
        if(!ok||meshes!=1||items)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
           (presentSuccess!=before+1||observedSingleFacing!=dir||
            observedSingleMirror!=(r.mirrored||r.graphicsId==602)||
            observedSingleAttack!=attack))return 0;
#endif
    }
    return 1;
}

typedef struct CenteredSwingView {
    int group,x,y,camera,front;
    int left,top,w,h,swingH;
    int opaque[4],lit[4];
    uint32_t retail[4];
} CenteredSwingView;

/* D2/D3 on map 9 retain the indexed Skeleton beside a visible
 * inscription and floor item. */
static int skeleton_indexed_scene(int depth)
{
    M11_Dm1ViewportInscriptionDrawFrameReceipt frame={0};
    M11_Dm1ViewportInscriptionIndexedMaterial mat={0};
    M11_GameView_GetDm1ViewportInscriptionDrawFrameReceipt(&frame);
    if(!frame.valid || frame.overflow || frame.count!=1 ||
       frame.entries[0].mapX!=2 || frame.entries[0].mapY!=12 ||
       frame.entries[0].textStringIndex!=74 ||
       !M11_GameView_CopyDm1ViewportInscriptionIndexedMaterial(0,&mat) ||
       !mat.valid || mat.graphicIndex!=259 || mat.destinationX!=(depth==1?43:66) ||
       mat.destinationY!=(depth==1?70:71) || M11_GameView_GetDm1FloorItemDrawCount()!=1)return 0;
    return 1;
}

/* Compare EPX output wherever all four neighbours belong to the
 * same indexed creature or wall fitting. */
static int indexed_owner_output(const uint8_t *indexed,const uint8_t *writers,
                                   const uint8_t *rgba,int golemTop)
{
    static uint8_t epx[640*400*4];
    if(!M11_Render_ExpandEpxIndexedRGBA(indexed,320,200,epx,640*4))return 0;
    int samples=0,crown=0;
    for(int y=1;y<135;y++)for(int x=1;x<223;x++){
        int i=y*224+x;
        if(!writers[i] || !writers[i-224] || !writers[i+224] ||
           !writers[i-1] || !writers[i+1])continue;
        for(int v=0;v<4;v++)for(int u=0;u<4;u++){
            int sx=4*x+u,sy=4*(y+33)+v;
            if(memcmp(rgba+4*(sy*1280+sx),epx+4*((sy/2)*640+sx/2),4))return 0;
        }
        samples++;
        if(y+33<golemTop+7)crown++;
    }
    return samples>0 && (!golemTop || crown>0);
}

/* Keep the indexed draw and mutate one input at a time. A stale
 * actor, an open pit, a scheduled pit or a changed D5 sensor must
 * never reuse the previous creature admission. */
static int armour_scope_controls(M11_GameViewState *s,uint8_t *indexed,uint8_t *rgba,int ai)
{
    int stride=s->world.dungeon->maps[11].height;
    uint8_t *tiles=s->world.dungeon->tiles[11].squareData;
    uint8_t *remote=tiles+10*stride+26,*near=tiles+8*stride+23;
    struct DungeonThings_Compat *things=s->world.things;
    if(*remote!=0x44 || *near!=0x28 || things->sensorCount<=0x14a ||
       !things->sensors || things->sensors[0x149].sensorType!=3 ||
       things->sensors[0x149].ornamentOrdinal!=1 ||
       s->world.pc34ActiveGroupSourceSlotValid[ai]!=1)return 0;
    for(int k=0;k<4;k++){
        if(k==0)*remote=0x48;
        if(k==1)*near=0x44;
        if(k==2)things->sensors[0x149].ornamentOrdinal=0;
        if(k==3)s->world.pc34ActiveGroupSourceSlotValid[ai]=0;
        uint64_t meshes=0,items=0;
        int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&items);
        *remote=0x44;
        *near=0x28;
        things->sensors[0x149].ornamentOrdinal=1;
        s->world.pc34ActiveGroupSourceSlotValid[ai]=1;
        if(!ok || meshes || items)return 0;
    }
    return 1;
}

/* The left G331 stays indexed. Change one live receipt at a time
 * and require fallback without changing the saved dungeon. */
static int trolin_scope_controls(M11_GameViewState *s,uint8_t *indexed,uint8_t *rgba,
                                 int depth,int ai)
{
    static uint8_t walls[224*136*4],writers[224*136];
    unsigned pixels=0;
    int sample=-1;
    M11_Dm1WallOrnamentHostPresentationReceipt wall={0};
    M11_GameView_GetDm1WallOrnamentHostPresentationReceipt(&wall);
    if(!M11_GameView_CopyDm1ModernWallOrnamentsRgba(s,walls,sizeof(walls),&pixels) ||
       pixels!=(depth==2?191:depth?462:0))return 0;
    if(depth){
        if(!wall.valid || wall.graphicIndex!=331 || wall.globalOrnamentIndex!=36 ||
           wall.viewWallIndex!=(depth==2?5:10))return 0;
        for(int i=0;i<224*136;i++){
            writers[i]=walls[4*i+3]!=0;
            if(writers[i])sample=(33+i/224)*320+i%224;
        }
        if(sample<0 || !indexed_owner_output(indexed,writers,rgba,0))return 0;
    }
    struct DungeonThings_Compat *t=s->world.things;
    if(!t->sensors || t->sensorCount<=0x250 || t->sensors[0x250].sensorType!=8 ||
       t->sensors[0x250].ornamentOrdinal || t->sensors[0x1f3].sensorType!=3 ||
       t->sensors[0x1f3].ornamentOrdinal || !s->world.pc34ActiveGroupSourceSlotValid[ai])return 0;
    for(int k=0;k<4;k++){
        if((k==1 && depth==2) || (k==3 && !depth))continue;
        if(!k)t->sensors[0x250].ornamentOrdinal=1;
        if(k==1)t->sensors[0x1f3].ornamentOrdinal=1;
        if(k==2)s->world.pc34ActiveGroupSourceSlotValid[ai]=0;
        if(k==3)indexed[sample]^=15;
        uint64_t meshes=0,items=0;
        int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&items);
        t->sensors[0x250].ornamentOrdinal=t->sensors[0x1f3].ornamentOrdinal=0;
        s->world.pc34ActiveGroupSourceSlotValid[ai]=1;
        if(k==3)indexed[sample]^=15;
        if(!ok || meshes || items)return 0;
    }
    return 1;
}

/* G0219:1636,1639,1643,1645. These species order the poses as front, side,
 * rear and attack. Compare FNV-1a digests from DOSBox-X by relative
 * facing. Both attack reflections are controlled host checks. */
static int centered_swing_check(M11_GameViewState *s,uint8_t *indexed,uint8_t *rgba,
                                int type,const CenteredSwingView views[3])
{
    static const struct {int facing,aspect,pose,mirror;} cases[]={
        {2,0,0,0},{2,0x80,3,0},{3,0x80,1,1},{0,0x80,2,0},{1,0x80,1,0},{2,0xc0,3,1},
        {2,0x40,0,1},
        /* Reach the extremes of the vertical G0223 shift set. */
        {2,5<<3,0,0},{2,3<<3,0,0}
    };
    /* Use the same bright palette as the F0337 diagnostic captures,
     * so colour differences and both reflected profiles are visible. */
    static uint8_t original[320*200],sprite[64*101*4],writers[224*136];
    uint8_t palette6[256][3],palette[256][3];
    s->world.magic.magicalLightAmount=99;
    if(!dm1_viewport_3d_build_pc34_indexed_palette_for_map(0,&s->world.dungeon->maps[s->world.partyMapIndex],palette6) ||
       M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK ||
       !M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
    s->attackCueTimer=0;
    for(int depth=0;depth<3;depth++)for(unsigned k=0;k<sizeof(cases)/sizeof(*cases);k++){
        /* Only the Animated Armour flips the non-attacking front. */
        int flipFront=cases[k].aspect==0x40;
        if(flipFront && type!=18)continue;
        int shift=0;
        if(cases[k].aspect&0x38){
            if(type!=9 || !depth)continue;
            shift=(cases[k].aspect==(5<<3)?-1:1)*(depth==1?2:1);
        }
        const CenteredSwingView *v=&views[depth];
        int group=v->group,ai=0;
        int pose=cases[k].pose;
        int graphic=views[0].front+pose;
        int shortPose=pose==3 || (type==16 && pose==1);
        int nativeH=shortPose?views[0].swingH:views[0].h;
        int drawH=shortPose?v->swingH:v->h;
        int fallback=(type==12 && depth) || (type==9 && depth==2);
        while(ai<s->world.creatureAICount && s->world.creatureAI[ai].reserved0!=group)ai++;
        if(ai==s->world.creatureAICount || s->world.creatureAI[ai].groupCells!=0xff)return 0;
        int camera=v->camera,dir=(camera+cases[k].facing)&3;
        s->world.party.mapX=v->x;
        s->world.party.mapY=v->y;
        s->world.party.direction=camera;
        int mirror=0;
        unsigned g=M11_GameView_GetCreatureSpriteForView(type,depth,dir,camera,cases[k].aspect>>7,&mirror);
        unsigned expected=v->front+pose*(depth?2:1);
        if(g!=expected || mirror!=(cases[k].facing==3))return 0;
        s->world.creatureAI[ai].groupDirection=dir;
        s->world.pc34ActiveGroupDirections[ai]=(uint8_t)dir;
        s->world.things->groups[group].direction=dir;
        s->world.creatureAI[ai].aspect[0]=cases[k].aspect;
        /* F0113 draws a teleporter behind group 113. Give both
         * renders the same two random samples for its field. */
        struct RngState_Compat rng=s->world.masterRng;
        s->presentationMode=M12_PRESENTATION_V1_ORIGINAL;
        M11_GameView_Draw(s,original,320,200);
        s->world.masterRng=rng;
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        M11_GameView_Draw(s,indexed,320,200);
        for(int y=33;y<169;y++)if(memcmp(original+y*320,indexed+y*320,224))return 0;
        M11_Dm1CreatureHostPresentationReceipt r={0};
        unsigned w,h;
        uint32_t digest=pose==3?0:v->retail[cases[k].facing];
        /* DOSBox-X showed both D1 fronts, one D3 front and the
         * same reflected D2 front with or without the ACTIVE bit. */
        if(flipFront && depth!=1)digest=depth?0:0xce5b84fcu;
        if(!M11_GameView_CopyDm1CreatureDrawProjectedRgba(s,0,&r,sprite,sizeof(sprite),&w,&h) ||
           !r.valid || r.groupThing!=0x1000+group || r.creatureType!=type || r.graphicsId!=expected ||
           r.mirrored!=(cases[k].mirror || g==811 || g==879) || r.depthIndex!=depth ||
           r.destinationX!=v->left || r.destinationY!=v->top+v->h-drawH+shift ||
           (int)w!=v->w || (int)h!=drawH ||
           M11_GameView_GetDm1CreatureDrawCount()!=1 || M11_GameView_GetDm1ProjectileDrawCount() ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,writers,sizeof(writers)) ||
           !keyed_single_projection(s,&r,graphic,64,nativeH,original,sprite,writers,w,h,palette,
                                    v->opaque[pose],v->lit[pose],digest))return 0;
        uint64_t meshes=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        silhouetteWriters=fallback?NULL:writers;
        int before=presentSuccess;
#endif
        int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&items);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        silhouetteWriters=NULL;
#endif
        if(!ok || items || meshes!=(unsigned)!fallback)return 0;
        if(fallback && type==12 && !skeleton_indexed_scene(depth))return 0;
        if(fallback && !indexed_owner_output(indexed,writers,rgba,type==9?r.destinationY:0))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
           (presentSuccess!=before+1 || (!fallback && (observedSingleFacing!=dir ||
            observedSingleMirror!=r.mirrored || observedSingleAttack!=(pose==3)))))return 0;
#endif
        if(type==16 && !k && !trolin_scope_controls(s,indexed,rgba,depth,ai))return 0;
        if(type==18 && depth==1 && !k && !armour_scope_controls(s,indexed,rgba,ai))return 0;
    }
    return 1;
}

/* Map 6 groups 113 at (4,14) and 151 at (14,29). F0115:5321–5331 keeps both
 * profile views and the rear even when ACTIVE indicates a strike. */
static int golem_pose_check(M11_GameViewState *s,const char *archive,
                            uint8_t *indexed,uint8_t *rgba)
{
    if(!creature_approach(s,archive,indexed,6,4,15,0))return 0;
    /* G609–612 and their D2/D3 derivatives. The original slot
     * numbers are also used by the progressive pose selector. */
    static const unsigned white[4]={4,1,0,4};
    for(int i=0;i<4;i++){
        const M11_AssetSlot *native=M11_AssetLoader_Load(&s->assetLoader,609+i);
        if(!native||!native->loaded||!native->pixels||native->width!=64||native->height!=101)return 0;
        unsigned n=0;
        for(int j=0;j<64*101;j++)n+=native->pixels[j]==15;
        if(n!=white[i])return 0;
    }
    static const CenteredSwingView views[]={
        {113,4,15,0,609,80,52,64,101,101,{4235,2814,4248,3818},{3122,1956,3285,2761},
            {0x3c5974a3u,0xac03cd5fu,0x02a55c4eu,0x6b90a189u}},
        {151,16,29,3,811,91,57,42,66,66,{1836,1215,1848,1652},{1344,830,1411,1189},
            {0x88432e7du,0x464e3f58u,0x95de04e1u,0xd14dcde2u}},
        {151,17,29,3,810,98,63,28,44,44,{815,535,818,738},{419,200,428,330},
            {0xec48230du,0x3f27bbd5u,0xde31502cu,0x59b2cf95u}}
    };
    return centered_swing_check(s,indexed,rgba,9,views);
}

/* ReDMCSB DUNVIEW.C G0219, F0115:5314-5368 and DEFS.H M618.
 * A reflected profile is the same record. An attack is a pose and
 * may reuse the front. In particular G593 is a uniform 48x48 slot. */
static int pc34_creature_views_check(M11_GameViewState *s)
{
    static const unsigned short views[DM1_CREATURE_TYPE_COUNT][4]={
        {584,585,586,587},{588,0,0,589},{590,591,592,0},{594,0,0,595},
        {596,597,598,599},{600,601,602,0},{603,0,0,604},{605,0,0,606},
        {607,0,0,608},{609,610,611,612},{613,614,615,616},{617,0,0,618},
        {619,620,621,622},{623,624,625,626},{627,628,629,630},{631,632,633,634},
        {635,636,637,638},{639,640,641,642},{643,644,645,646},{647,648,649,650},
        {651,0,0,652},{653,654,655,656},{657,658,659,660},{661,662,663,664},
        {665,666,667,668},{669,0,0,0},{670,0,0,0}
    };
    for(int type=0;type<DM1_CREATURE_TYPE_COUNT;type++){
        int available[]={1,dm1_creature_has_side_bitmap(type),
                         dm1_creature_has_back_bitmap(type),dm1_creature_has_attack_bitmap(type)};
        for(int pose=0;pose<4;pose++){
            unsigned id=views[type][pose];
            if(available[pose]!=(id!=0) ||
               dm1_creature_native_bitmap_index(type,pose)!=(id?id:views[type][0]))return 0;
            if(!id)continue;
            const M11_AssetSlot *slot=M11_AssetLoader_Load(&s->assetLoader,id);
            if(!slot || !slot->loaded || !slot->pixels || !slot->width || !slot->height)return 0;
            size_t count=(size_t)slot->width*slot->height;
            if(!memcmp(slot->pixels,slot->pixels+1,count-1)){
                fprintf(stderr,"Uniform PC34 creature reference G%u for type %d pose %d\n",id,type,pose);
                return 0;
            }
        }
    }
    const M11_AssetSlot *unused=M11_AssetLoader_Load(&s->assetLoader,593);
    return unused && unused->loaded && unused->pixels && unused->width==48 && unused->height==48 &&
           !memcmp(unused->pixels,unused->pixels+1,48*48-1);
}

/* Map 9 group 126 at (3,11). F0115:5321–5331 keeps both
 * profile views and the rear even when ACTIVE indicates a strike. */
static int skeleton_pose_check(M11_GameViewState *s,const char *archive,
                            uint8_t *indexed,uint8_t *rgba)
{
    if(!creature_approach(s,archive,indexed,9,3,12,0))return 0;
    /* G619–622 and their D2/D3 derivatives. The original slot
     * numbers are also used by the progressive pose selector. */
    static const unsigned oak[4]={299,285,118,416};
    for(int i=0;i<4;i++){
        const M11_AssetSlot *native=M11_AssetLoader_Load(&s->assetLoader,619+i);
        if(!native||!native->loaded||!native->pixels||native->width!=64||native->height!=(i==3?76:80))return 0;
        unsigned n=0;
        for(int j=0;j<64*(i==3?76:80);j++)n+=native->pixels[j]==3;
        if(n!=oak[i])return 0;
    }
    static const CenteredSwingView views[]={
        {126,3,12,0,619,80,65,64,80,76,{1490,1387,1306,1558},{1105,1050,978,1242},
            {0xb0e704a6u,0xc3ce59fau,0x6ec8bb89u,0x14a994a2u}},
        {126,3,13,0,831,91,67,42,52,50,{645,604,579,678},{484,455,436,539},
            {0xcf2af0abu,0x54abeebcu,0xb84d073cu,0x90ac7a36u}},
        {126,3,14,0,830,98,71,28,35,33,{297,266,254,308},{205,193,184,225},
            {0xda39655fu,0x077f18eeu,0xebfa6d1du,0xde97d2d0u}}
    };
    return centered_swing_check(s,indexed,rgba,12,views);
}

/* Map 10 GROUP 106 at (6,16). G636 and G638 use the shorter
 * 74-row source. GROUP 105 behind it is outside the creature pass. */
static int trolin_pose_check(M11_GameViewState *s,const char *archive,
                              uint8_t *indexed,uint8_t *rgba)
{
    if(!creature_approach(s,archive,indexed,10,5,16,1))return 0;
    static const CenteredSwingView views[]={
        {106,5,16,1,635,80,62,64,83,74,{2522,2187,2348,2527},{2393,2089,2231,2426},
            {0xfea9b50au,0xeae7521fu,0xcca0eb20u,0x1e3d3f63u}},
        {106,4,16,1,863,91,65,42,54,48,{1080,936,1008,1083},{1021,897,958,1033},
            {0x716aca01u,0xfcd877ebu,0x00332dd4u,0xd0ed65e1u}},
        {106,3,16,1,862,98,70,28,36,32,{483,415,451,486},{196,191,173,213},
            {0x552b4329u,0x357c125fu,0xec769277u,0xb30f3cdfu}}
    };
    return centered_swing_check(s,indexed,rgba,16,views);
}

typedef struct FrontView {
    int map,group,x,y,camera,left,bottom,w,restH,attackH,rest,attack,opaque[2],lit[2];
    uint32_t retail[2];
} FrontView;

/* G606 extends above the resting stones. In the corresponding
 * band the longer red arc changes sides with the source flip. */
static int rockpile_arcs(const FrontView *v,const uint8_t *rgba,int attack,int mirror)
{
    unsigned left=0,right=0;
    for(int y=4*(v->bottom+1-v->attackH);y<4*(v->bottom+1-v->restH);y++)
        for(int x=0;x<4*v->w;x++){
            const uint8_t *c=rgba+4*(y*1280+4*v->left+x);
            if(c[0]>128 && c[0]>3*c[1] && c[0]>3*c[2]){
                if(x<2*v->w)left++;
                else right++;
            }
        }
    if(!attack)return !left && !right;
    return left+right>=200 && (mirror?left>right:right>left);
}

/* Compare the projected source in the illuminated diagnostic.
 * G606 red becomes orange at D2 and can go black in darkness. */
static int rockpile_source_arcs(const FrontView *v,const uint8_t *sprite,int mirror)
{
    unsigned sourceLeft=0,sourceRight=0;
    for(int y=0;y<v->attackH-v->restH;y++)for(int x=0;x<v->w;x++){
        const uint8_t *c=sprite+4*(y*v->w+x);
        if(c[3] && c[0]>128 && c[0]>c[1] && !c[2]){
            if(x<v->w/2)sourceLeft++;
            else sourceRight++;
        }
    }
    return sourceLeft+sourceRight==(v->w==64?94u:34u) &&
           (mirror?sourceLeft>sourceRight:sourceRight>sourceLeft);
}

/* Both red eyes stay level while G608 raises the claws into
 * the top strip above G607. Inspect each side independently. */
static int ghost_features(const FrontView *v,const uint8_t *rgba,int d,int attack)
{
    static const int eyeY[3]={69,69,73};
    for(int side=0;side<2;side++){
        int eye=0,claw=0;
        int left=4*v->left+side*2*v->w;
        for(int x=left;x<left+2*v->w;x++){
            for(int y=4*(eyeY[d]-3);y<4*(eyeY[d]+4);y++){
                const uint8_t *p=rgba+4*(y*1280+x);
                eye+=p[0]>128 && 2*p[0]>3*p[1] && 2*p[0]>3*p[2];
            }
            for(int y=4*(v->bottom-v->attackH);y<4*(v->bottom-v->restH);y++){
                const uint8_t *p=rgba+4*(y*1280+x);
                claw+=p[1]>90 && p[1]>2*p[0] && p[1]>2*p[2];
            }
        }
        if(eye<12 || (claw>=2*v->w)!=attack)return 0;
    }
    return 1;
}

/* Front-only species use the member aspect, regardless of
 * travel direction. The global cue deliberately requests the opposite. */
static int front_pose_check(M11_GameViewState *s,const char *archive,
                            uint8_t *indexed,uint8_t *rgba,int type,int d,const FrontView views[3])
{
    const FrontView *v=&views[d];
    static uint8_t original[320*200],sprite[112*80*4],writers[224*136];
    uint8_t palette6[256][3],palette[256][3];
    if(!creature_approach(s,archive,indexed,v->map,v->x,v->y,v->camera))return 0;
    int rock=type==7,fallback=(rock && d==2) || type==11;
    int ai=0;
    while(ai<s->world.creatureAICount && s->world.creatureAI[ai].reserved0!=v->group)ai++;
    if(ai==s->world.creatureAICount || s->world.creatureAI[ai].groupCells!=0xff)return 0;
    s->world.magic.magicalLightAmount=99;
    if(!dm1_viewport_3d_build_pc34_indexed_palette_for_map(0,&s->world.dungeon->maps[v->map],palette6) ||
       M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK ||
       !M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
    for(int k=0;k<4;k++){
        int attack=k>>1,mirror=(k&1) && (attack || !rock);
        int facing=k; /* A turn must not rotate a front-only projection. */
        s->world.creatureAI[ai].groupDirection=facing;
        s->world.pc34ActiveGroupDirections[ai]=(uint8_t)facing;
        s->world.things->groups[v->group].direction=facing;
        s->world.creatureAI[ai].aspect[0]=k<<6;
        s->attackCueTimer=!attack;
        s->attackCueCreatureType=type;
        s->presentationMode=M12_PRESENTATION_V1_ORIGINAL;
        M11_GameView_Draw(s,original,320,200);
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        M11_GameView_Draw(s,indexed,320,200);
        for(int y=33;y<169;y++)if(memcmp(original+y*320,indexed+y*320,224))return 0;
        M11_Dm1CreatureHostPresentationReceipt r={0};
        unsigned w,h;
        int height=attack?v->attackH:v->restH;
        if(!M11_GameView_CopyDm1CreatureDrawProjectedRgba(s,0,&r,sprite,sizeof(sprite),&w,&h) ||
           !r.valid || r.groupThing!=0x1000+v->group || r.creatureType!=type || r.mirrored!=mirror ||
           r.depthIndex!=d || r.graphicsId!=(attack?v->attack:v->rest) ||
           r.destinationX!=v->left || r.destinationY!=v->bottom+1-height ||
           (int)w!=v->w || (int)h!=height || M11_GameView_GetDm1CreatureDrawCount()!=1 ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,writers,sizeof(writers)) ||
           !keyed_single_projection(s,&r,attack?views->attack:views->rest,views->w,
                                    attack?views->attackH:views->restH,original,sprite,writers,w,h,palette,
                                    v->opaque[attack],v->lit[attack],
                                    attack?0:v->retail[mirror]))return 0;
        if(type==11){
            /* The larger flame obscures more of the plate. Check surviving
             * F0108 writes even when their colour matches the old floor. */
            static const unsigned visible[3][4]={{434,434,320,316},{178,177,140,139},{79,79,63,63}};
            static uint8_t planes[224*136],marks[224*136];
            if(!M11_GameView_CopyDm1ModernPlanes(s,planes,marks,sizeof(marks)))return 0;
            unsigned total=0;
            for(unsigned i=0;i<sizeof(marks);i++)if(marks[i]){
                if(writers[i] || marks[i]!=indexed[(33+i/224)*320+i%224])return 0;
                total++;
            }
            if(total!=visible[d][k])return 0;
        }
        if(type==20 && !d && !attack){
            /* G651 after map 10 replaces slots 9 and 10. */
            unsigned navy=0,blue=0,rim=0;
            for(unsigned j=0;j<w*h;j++){
                const uint8_t *c=sprite+4*j;
                if(c[3] && !c[0] && !c[1]){
                    navy+=c[2]==130;
                    blue+=c[2]==162;
                    rim+=c[2]==255;
                }
            }
            if(navy!=431 || blue!=465 || rim!=331)return 0;
        }
        uint64_t meshes=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        silhouetteWriters=fallback?NULL:writers;
        int before=presentSuccess;
#endif
        int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&items);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        silhouetteWriters=NULL;
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
           (presentSuccess!=before+1 || (!fallback && (observedSingleFacing!=((v->camera+2)&3) ||
            observedSingleMirror!=mirror || observedSingleAttack!=attack))))return 0;
#endif
        if(!ok || items || meshes!=(unsigned)!fallback)return 0;
        if(fallback){
            if(!indexed_owner_output(indexed,writers,rgba,0))return 0;
            continue;
        }
        if(type==8 && !ghost_features(v,rgba,d,attack))return 0;
        if(rock && (!rockpile_arcs(v,rgba,attack,mirror) ||
           (attack && !rockpile_source_arcs(v,sprite,mirror))))return 0;
        if(type==20 && d==2 && !k){
            /* At (9,25) D5L3 holds a lone C003 sensor. */
            struct DungeonThings_Compat *t=s->world.things;
            if(!t->sensors || t->sensorCount<=0x1f4 || t->sensors[0x1f4].sensorType!=3 ||
               t->sensors[0x1f4].ornamentOrdinal ||
               F0512_DUNGEON_GetThingNext_Compat(t,0xdf4)!=THING_ENDOFLIST)return 0;
            t->sensors[0x1f4].ornamentOrdinal=1;
            ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&items);
            t->sensors[0x1f4].ornamentOrdinal=0;
            if(!ok || meshes || items || !indexed_owner_output(indexed,writers,rgba,0))return 0;
        }
        if(!d && !k){
            /* Reject stale poses, reflections and ACTIVE slots.
             * The Rockpile ignores bit 6 at rest. */
            for(int change=0;change<3;change++){
                if(rock && change==1)continue;
                s->world.creatureAI[ai].aspect[0]=change==0?0x80:change==1?0x40:0;
                s->world.pc34ActiveGroupSourceSlotValid[ai]=change!=2;
                ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&items);
                s->world.pc34ActiveGroupSourceSlotValid[ai]=1;
                if(!ok || meshes || items || !indexed_owner_output(indexed,writers,rgba,0))return 0;
            }
        }
    }
    return 1;
}

/* Map 10 GROUP 150 at (7,28). I34E G0219:1687 selects set 1. */
static int water_elemental_pose_check(M11_GameViewState *s,const char *archive,
                                      uint8_t *indexed,uint8_t *rgba)
{
    static const FrontView views[]={
        {10,150,8,28,3,56,152,112,27,80,651,652,{1288,3853},{1288,3826},{0x70a0979bu,0xb055bba1u}},
        {10,150,9,28,3,75,122,73,18,52,895,897,{552,1636},{552,1625},{0x600ceafeu,0x4b0b8c8cu}},
        {10,150,4,28,1,87,106,49,12,35,894,896,{250,738},{99,268},{0x49cc7a67u,0xd7a055dfu}}
    };
    for(int d=0;d<3;d++)if(!front_pose_check(s,archive,indexed,rgba,20,d,views))return 0;
    return 1;
}

/* Start beside GROUP 29 and let the host timeline choose both
 * attack aspects. Do not edit the actor, cue or dungeon lighting. */
static int rockpile_idle_check(M11_GameViewState *s,const char *archive,
                                uint8_t *indexed,uint8_t *rgba,const FrontView *v)
{
    static uint8_t writers[224*136],sprite[64*64*4];
    for(int south=0;south<2;south++){
        if(!creature_approach(s,archive,indexed,3,25+south,28-south,1+south))return 0;
        int ai=0;
        while(ai<s->world.creatureAICount && s->world.creatureAI[ai].reserved0!=29)ai++;
        if(ai==s->world.creatureAICount)return 0;
        /* At rest, both halves of the attack, and at rest again. Random
         * numbers set the ticks, so wait for each stance in turn. */
        static const int stances[]={0,0x80,0xc0,0};
        enum { LAST=3 };
        for(int tick=0,stance=0;stance<=LAST;tick++){
            if(tick>40 || (tick && M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED))return 0;
            M11_GameView_Draw(s,indexed,320,200);
            if(s->world.creatureAI[ai].aspect[0]!=stances[stance])continue;
            M11_Dm1CreatureHostPresentationReceipt r={0};
            unsigned w,h;
            int attack=stance==1 || stance==2,mirror=stance==2;
            if(s->attackCueTimer || M11_GameView_GetDm1CreatureDrawCount()!=1 ||
               !M11_GameView_CopyDm1CreatureDrawProjectedRgba(s,0,&r,sprite,sizeof(sprite),&w,&h) ||
               !r.valid || r.groupThing!=0x101d || r.graphicsId!=605+attack || r.mirrored!=mirror ||
               w!=64 || h!=(unsigned)(attack?64:43) || r.destinationX!=80 || r.destinationY!=145-(int)h ||
               !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,writers,sizeof(writers)))return 0;
            uint64_t meshes=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            int before=presentSuccess;
            silhouetteWriters=writers;
#endif
            int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&items);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            silhouetteWriters=NULL;
            if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
               (presentSuccess!=before+1 || observedSingleMirror!=mirror || observedSingleAttack!=attack))return 0;
#endif
            if(!ok || meshes!=1 || items || !rockpile_arcs(v,rgba,attack,mirror))return 0;
            int samples=0;
            for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
                int opaque=sprite[4*(y*w+x)+3]!=0;
                if(writers[(r.destinationY-33+y)*224+r.destinationX+x]!=opaque)return 0;
                samples+=opaque;
            }
            if(samples!=v->opaque[attack])return 0;
            if(stance++!=LAST)continue;
            /* Losing either remote-square receipt must restore the
             * indexed stones. Restore each fixture before checking. */
            struct DungeonThings_Compat *t=s->world.things;
            int text=0x33+south;
            uint8_t *stair=s->world.dungeon->tiles[3].squareData+30*s->world.dungeon->maps[3].height+31;
            if(*stair!=0x6c || !t->textStrings || t->textStringCount<=text ||
               t->textStrings[text].next!=THING_ENDOFLIST)return 0;
            for(int change=0;change<2;change++){
                if(change)*stair=0x64;
                else t->textStrings[text].next=THING_NONE;
                ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&items);
                *stair=0x6c;
                t->textStrings[text].next=THING_ENDOFLIST;
                if(!ok || meshes || items || !indexed_owner_output(indexed,writers,rgba,0))return 0;
            }
        }
    }
    return 1;
}

/* Map 3 GROUP 29 at (26,28) and map 2 GROUP 11 at (8,24).
 * At D3 keep the indexed draw beside the false wall at (7,23). */
static int rockpile_pose_check(M11_GameViewState *s,const char *archive,
                               uint8_t *indexed,uint8_t *rgba)
{
    static const FrontView views[]={
        {3,29,26,29,0,80,144,64,43,64,605,606,{1790,1998},{1475,1473},{0x3976a006u,0}},
        {3,29,26,30,0,91,118,42,28,42,803,805,{762,856},{628,624},{0xc0cef0bbu,0}},
        {2,11,5,24,1,98,105,28,19,28,802,804,{352,382},{261,277},{0x7f72af84u,0}}
    };
    for(int d=0;d<3;d++)if(!front_pose_check(s,archive,indexed,rgba,7,d,views))return 0;
    return rockpile_idle_check(s,archive,indexed,rgba,views);
}

/* Map 3 GROUP 32 at (27,17). DOSBox-X showed both D1 G607
 * orientations, reflected G807 and ordinary G806. */
static int ghost_pose_check(M11_GameViewState *s,const char *archive,
                            uint8_t *indexed,uint8_t *rgba)
{
    static const FrontView views[]={
        {3,32,28,17,3,80,144,64,83,93,607,608,{388,502},{388,450},{0x3847a0e7u,0xabbd3e57u}},
        {3,32,29,17,3,91,118,42,54,61,807,809,{167,220},{167,196},{0,0xb5f7e70au}},
        {3,32,30,17,3,98,105,28,36,40,806,808,{77,87},{77,78},{0xd2384a43u,0}}
    };
    for(int d=0;d<3;d++)if(!front_pose_check(s,archive,indexed,rgba,8,d,views))return 0;
    return 1;
}

/* Map 12 GROUP 129. DOSBox-X captured both resting orientations
 * at each distance. Preserve indexed ownership on this pressure plate. */
static int black_flame_pose_check(M11_GameViewState *s,const char *archive,
                                  uint8_t *indexed,uint8_t *rgba)
{
    static const FrontView views[]={
        {12,129,14,4,0,80,152,64,80,99,617,618,{2023,3743},{543,1136},{0x5e081016u,0x9c5d3f7eu}},
        {12,129,14,5,0,91,122,42,52,65,827,829,{861,1627},{240,484},{0x4715c9a9u,0x2a5ea7b9u}},
        {12,129,14,6,0,98,106,28,35,43,826,828,{395,717},{33,156},{0xa5f5834au,0xb350c2aeu}}
    };
    for(int d=0;d<3;d++)if(!front_pose_check(s,archive,indexed,rgba,11,d,views))return 0;
    return 1;
}

/* Map 11 group 20 at (9,23). F0115:5321–5331 keeps both
 * profile views and the rear even when ACTIVE indicates a strike. */
static int armour_pose_check(M11_GameViewState *s,const char *archive,
                            uint8_t *indexed,uint8_t *rgba)
{
    if(!creature_approach(s,archive,indexed,11,9,24,0))return 0;
    /* G643–646 and their D2/D3 derivatives. The original slot
     * numbers are also used by the progressive pose selector. */
    /* Map 11 lists Armour, Materializer and Oitu. The latter two
     * request 0xA9. F0093/F8160 select sets 8 and 9 for slots 9/10
     * at the bright level used by centered_swing_check. Slot 11
     * supplies the unchanged yellow marks on the two sword guards. */
    static const uint8_t rgb6[3][3]={{56,40,0},{56,32,0},{63,63,0}};
    uint8_t palette6[256][3];
    if(!dm1_viewport_3d_build_pc34_indexed_palette_for_map(0,&s->world.dungeon->maps[11],palette6) ||
       memcmp(palette6+25,rgb6,sizeof(rgb6)))return 0;
    static const unsigned gold[4]={21,36,15,25};
    for(int i=0;i<4;i++){
        const M11_AssetSlot *native=M11_AssetLoader_Load(&s->assetLoader,643+i);
        if(!native||!native->loaded||!native->pixels||native->width!=64||native->height!=89)return 0;
        unsigned n=0;
        for(int j=0;j<64*89;j++)n+=native->pixels[j]==11;
        if(n!=gold[i])return 0;
    }
    static const CenteredSwingView views[]={
        {20,9,24,0,643,80,56,64,89,89,{2507,2256,2351,2435},{2348,2079,2164,2313},
            {0x0b1c6f35u,0xea654eafu,0x5b9b1ef2u,0xb3c9d387u}},
        {20,7,23,1,879,91,61,42,58,58,{1076,963,1008,1044},{1004,885,930,992},
            {0xae69b115u,0xe3db21b1u,0x496b7f57u,0x00815bdbu}},
        {20,6,23,1,878,98,67,28,39,39,{482,431,456,473},{434,388,390,435},
            {0xaa8e5a5eu,0x162cbe2au,0xc0dec5a5u,0xbf362ffeu}}
    };
    return centered_swing_check(s,indexed,rgba,18,views);
}

/* Map 11, original Materializer132 at (16,22). Drive the same
 * member through G647–650 and their F0115 derivatives. */
static int materializer_pose_check(M11_GameViewState *s,const char *archive,
                                   uint8_t *indexed,uint8_t *rgba,int depth)
{
    static const struct {int x,y,facing,left,top,w,h,graphics[5],samples[5];} views[]={
        {15,22,1,80,61,64,84,{647,650,648,649,648},{752,1609,323,58,323}},
        {16,24,0,91,64,42,55,{887,893,889,891,889},{319,706,138,29,138}},
        {16,25,0,98,70,28,36,{886,892,888,890,888},{156,307,54,10,54}}
    };
    int facing=views[depth].facing;
    if(!creature_approach(s,archive,indexed,11,views[depth].x,views[depth].y,facing))return 0;
    int ai=0;
    while(ai<s->world.creatureAICount && s->world.creatureAI[ai].reserved0!=0x84)ai++;
    if(ai==s->world.creatureAICount)return 0;
    static const struct {int relative,attack,mirror,form;} cases[]={
        {2,0,0,DM1_MATERIALIZER_FULL},{2,1,0,DM1_MATERIALIZER_FULL},
        {3,1,1,DM1_MATERIALIZER_SPARKS},{0,1,0,DM1_MATERIALIZER_CORE},
        {1,1,0,DM1_MATERIALIZER_SPARKS}
    };
    for(unsigned k=0;k<sizeof(cases)/sizeof(*cases);k++){
        int dir=(facing+cases[k].relative)&3,attack=cases[k].attack;
        s->world.creatureAI[ai].groupDirection=dir;
        s->world.pc34ActiveGroupDirections[ai]=(uint8_t)dir;
        s->world.things->groups[0x84].direction=(dir+1)&3;
        s->world.creatureAI[ai].aspect[0]=attack?0x80:0;
        s->attackCueTimer=!attack; /* ACTIVE takes precedence over a stale cue. */
        s->attackCueCreatureType=19;
        M11_GameView_Draw(s,indexed,320,200);
        M11_Dm1CreatureHostPresentationReceipt r={0};
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&r);
        if(!r.valid||r.groupThing!=0x1084||r.creatureType!=19||r.depthIndex!=depth||
           r.graphicsId!=views[depth].graphics[k]||
           r.mirrored!=cases[k].mirror||
           r.destinationX!=views[depth].left||r.destinationY!=views[depth].top||
           r.destinationW!=views[depth].w||r.destinationH!=views[depth].h||
           M11_GameView_GetDm1CreatureDrawCount()!=1)return 0;
        uint64_t meshes=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        uint8_t writers[224*136];
        if(!M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,writers,sizeof(writers)))return 0;
        int samples=0;
        for(size_t i=0;i<sizeof(writers);i++)samples+=writers[i]==1;
        if(samples!=views[depth].samples[k])return 0;
        silhouetteWriters=writers;
        int before=presentSuccess;
#endif
        int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&items);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        silhouetteWriters=NULL;
#endif
        if(!ok||meshes!=1||items)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
           (presentSuccess!=before+1||observedSingleFacing!=dir||observedMaterializerForm!=cases[k].form||
            observedSingleAttack!=(k==1)))return 0;
#endif
    }
    return 1;
}

/* Isolate the two FUSE forms on the original map 12 group. ENDGAME.C
 * F0446:829–831 prepares the active direction and cells once. Lines
 * 894 and 910 assign Lord Order and the Grey Lord in turn. */
static int fuse_lord_check(M11_GameViewState *s,const char *archive,
                           uint8_t *indexed,uint8_t *rgba,uint8_t type)
{
    if(!creature_approach(s,archive,indexed,12,15,1,0))return 0;
    int ai=0;
    while(ai<s->world.creatureAICount && s->world.creatureAI[ai].reserved0!=0x5f)ai++;
    if(ai==s->world.creatureAICount || s->world.creatureAI[ai].creatureType!=23 ||
       !s->world.things || s->world.things->groupCount<=0x5f ||
       !s->world.things->rawThingData[THING_TYPE_GROUP])return 0;
    if(!dm1_v1_dungeon_set_group_cells_f0146_pc34(s->world.things,s->world.creatureAI,
        s->world.creatureAICount,12,12,0x5f,0xff) ||
       !dm1_v1_dungeon_set_group_directions_f0148_pc34(s->world.things,s->world.creatureAI,
        s->world.creatureAICount,12,12,0x5f,2))return 0;
    s->world.pc34ActiveGroupDirections[ai]=2;
    uint8_t *raw=s->world.things->rawThingData[THING_TYPE_GROUP]+16*0x5f;
    raw[6]=10000&255;
    raw[7]=10000>>8;
    s->world.things->groups[0x5f].health[0]=10000;
    raw[4]=type;
    s->world.things->groups[0x5f].creatureType=type;
    s->world.creatureAI[ai].creatureType=type;
    M11_GameView_Draw(s,indexed,320,200);
    M11_Dm1CreatureHostPresentationReceipt r={0};
    M11_GameView_GetDm1CreatureHostPresentationReceipt(&r);
    if(!r.valid||r.groupThing!=0x105f||r.creatureType!=type||r.graphicsId!=(type==25?669:670)||
       r.mirrored||r.destinationX!=80||r.destinationY!=60||
       r.destinationW!=64||r.destinationH!=93||M11_GameView_GetDm1CreatureDrawCount()!=1)return 0;
    uint64_t meshes=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    uint8_t writers[224*136];
    if(!M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,writers,sizeof(writers)))return 0;
    silhouetteWriters=writers;
    int before=presentSuccess;
#endif
    int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&items);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    silhouetteWriters=NULL;
    if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") && presentSuccess!=before+1)return 0;
#endif
    return ok&&meshes==1&&!items;
}

/* Controlled F0407 setup on map 12. Move the party and clear cooldowns
 * to deploy cages without a campaign inventory. Leave C23, its actual
 * escape queries, the F0446 mutations and the F0445 draw clock intact. */
static int fuse_sequence_check(M11_GameViewState *s,const char *archive,
                               uint8_t *indexed,uint8_t *rgba)
{
    static const int cages[][2]={{16,0},{15,1},{15,0},{14,1},{16,1},{15,2}};
    if(!creature_approach_with_champion(s,archive,indexed,12,15,1,0,1))return 0;
    for(unsigned i=0;i<sizeof(cages)/sizeof(*cages);i++){
        s->world.party.mapX=cages[i][0];
        s->world.party.mapY=cages[i][1]+1;
        s->world.party.champions[0].direction=0;
        s->actionDisabledTicks[0]=0;
        if(!M11_GameView_TriggerNonMeleeActionByIndex(s,0,35))return 0;
    }
    s->world.party.mapX=15;
    s->world.party.mapY=2;
    s->actionDisabledTicks[0]=0;
    if(!M11_GameView_TriggerNonMeleeActionByIndex(s,0,43) ||
       !M11_GameView_IsGameWon(s))return 0;
    /* ENDGAME.C F0446:819-924. After both burst sequences the
     * alternation holds each form for three, two then one update. */
    static const int lengths[]={8,7,3,3,3,3,2,2,2,2,1,1,1,2,3};
    int step=0;
    for(unsigned run=0;run<sizeof(lengths)/sizeof(*lengths);run++)for(int j=0;j<lengths[run];j++,step++){
        int type=step>=40?26:(run&1)?25:23;
        if(s->dm1Pc34F0446Phase!=1 || s->dm1Pc34F0446Step!=step ||
           M11_GameView_GetEndgameFinalPresentationReady(s))return 0;
        M11_GameView_Draw(s,indexed,320,200);
        M11_Dm1CreatureHostPresentationReceipt r={0};
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&r);
        if(!r.valid || r.groupThing!=0x105f || r.creatureType!=type ||
           r.graphicsId!=(type==26?670:type==25?669:step?661:662) ||
           s->dm1Pc34F0446Phase!=2 || s->dm1Pc34F0445DrawCount!=step+1 ||
           s->dm1Pc34F0445SoundFlushCount!=step+1 ||
           M11_GameView_GetEndgameFinalPresentationReady(s) ||
           M11_GameView_GetEndgameDoNotDrawFluxcages(s)!=(step>=41))return 0;
        if(step==8 || step>=39){
            uint8_t palette6[256][3];
            if(!dm1_viewport_3d_build_pc34_indexed_palette_for_map(M11_GameView_GetDungeonPaletteIndex(s),
                 &s->world.dungeon->maps[12],palette6) ||
               M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK)return 0;
            uint64_t meshes=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            int before=presentSuccess;
            uint8_t writers[224*136];
            if(!M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,writers,sizeof(writers)))return 0;
            if(step>=41)silhouetteWriters=writers;
#endif
            int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&items);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            silhouetteWriters=NULL;
            if(step>=41 && getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") && presentSuccess!=before+1)return 0;
#endif
            if(!ok || meshes!=(step>=41) || items)return 0;
        }
        for(int i=0;i<16 && s->dm1Pc34F0446Phase==2;i++)
            M11_GameView_AdvanceDm1Pc34EndgameClockMs(s,55);
    }
    return step==43 && s->dm1Pc34F0446Phase==3 && s->endgameChaosOrderSwitchCount==12 &&
           M11_GameView_GetEndgameFinalHandoffReady(s) && M11_GameView_GetEndgameFinalPresentationReady(s);
}

/* Controlled entry, then native idle ticks. During the turn F0147
 * reports south, and F0115 shows it, before the stored GROUP follows. */
static int giggler_turn_check(M11_GameViewState *s,const char *archive,
                              uint8_t *indexed,uint8_t *rgba)
{
    if(!creature_approach(s,archive,indexed,9,7,7,0))return 0;
    /* It turns by itself and walks about. Wait for it to stand ahead in
     * each of the three states: first as it is in the dungeon file, then
     * turned with the stored facing behind by a quarter, then settled. */
    static const struct {int active,stored;} turns[]={{0,0},{2,1},{2,2}};
    for(int turn=0,tick=0;turn<3;tick++){
        if(tick>200 || (tick && M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED))return 0;
        M11_GameView_Draw(s,indexed,320,200);
        int ai=0;
        while(ai<s->world.creatureAICount && s->world.creatureAI[ai].reserved0!=0x4e)ai++;
        if(ai==s->world.creatureAICount)return 0;
        const struct CreatureAIState_Compat *active=&s->world.creatureAI[ai];
        if(active->groupMapX!=7 || active->groupMapY!=6 ||
           (active->groupDirection&3)!=turns[turn].active ||
           s->world.things->groups[0x4e].direction!=turns[turn].stored)continue;
        turn++;
        M11_Dm1CreatureHostPresentationReceipt r={0};
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&r);
        if(!r.valid||r.groupThing!=0x104e||r.creatureType!=2||
           r.graphicsId!=(turn>1?590:592)||r.mirrored||
           r.destinationX!=(turn==3?88:89)||r.destinationY!=97||r.destinationW!=48||r.destinationH!=48)return 0;
        uint64_t meshes=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        uint8_t writers[224*136];
        if(!M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,writers,sizeof(writers)))return 0;
        silhouetteWriters=writers;
        int before=presentSuccess;
#endif
        int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&items);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        silhouetteWriters=NULL;
#endif
        if(!ok||meshes!=1||items)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
           (presentSuccess!=before+1||observedGigglerFacing!=(turn>1?2:0)||
            observedGigglerMirror!=(turn==1)))return 0;
#endif
    }
    return 1;
}

/* Both map 5 groups face north. PC34 draws a frontal G594 or
 * G595 for both, reflected only in the westward view. A controlled
 * host cue requests the attack bitmap without changing the AI. */
static int wizard_eye_check(M11_GameViewState *s,const char *archive,
                            uint8_t *indexed,uint8_t *rgba)
{
    if(!creature_approach(s,archive,indexed,5,1,7,0))return 0;
    /* The one in the side lane would be a second creature to the north. */
    if(!group_on_floor(s,group_on_square(s,0xa4,5,0,6),5,0,6,0))return 0;
    for(int hit=0;hit<2;hit++)for(int west=0;west<2;west++){
        uint8_t writers[224*136];
        M11_Dm1CreatureHostPresentationReceipt r={0};
        uint64_t meshes=0,items=0;
        s->world.party.direction=west?3:0;
        /* The random flip is set here, so that both pictures are seen. */
        int eye=west?0xa1:0xa3;
        for(int ai=0;ai<s->world.creatureAICount;ai++)
            if(s->world.creatureAI[ai].reserved0==eye && s->world.creatureAI[ai].groupMapIndex==5)
                s->world.creatureAI[ai].aspect[0]=(west?0x40:0)|(hit?0x80:0);
        s->attackCueTimer=hit;s->attackCueCreatureType=3;
        M11_GameView_Draw(s,indexed,320,200);
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&r);
        if(!r.valid||r.groupThing!=(west?0x10a1:0x10a3)||r.creatureType!=3||
           r.graphicsId!=594+hit||r.mirrored!=west||r.destinationX!=80||r.destinationY!=54||
           r.destinationW!=64||r.destinationH!=61||M11_GameView_GetDm1CreatureDrawCount()!=1||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,writers,sizeof(writers)))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
        silhouetteWriters=writers;
#endif
        int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&meshes,&items);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        silhouetteWriters=NULL;
#endif
        if(!ok||meshes!=1||items)return 0;
        unsigned opaque=0;
        for(unsigned i=0;i<sizeof(writers);i++)opaque+=writers[i]==1;
        if(opaque!=(hit?2554u:2570u))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
           (presentSuccess!=before+1||observedEyeFacing!=(west?1:2)||
            observedEyeMirror!=west||observedEyeAttack!=hit))return 0;
#endif
    }
    return 1;
}

/* Compare the four D1 wing poses with the original writer, including
 * both mirrored profiles. G623–626 contain their own floor shadows. */
static int couatl_frame(M11_GameViewState *s,uint8_t *indexed,uint8_t *rgba,
                           uint64_t *mask)
{
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    uint8_t writers[224*136];
    if(!M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,writers,sizeof(writers)))return 0;
    silhouetteWriters=writers;
#endif
    int ok=M11_Dm1ModernProgressiveComposeWithCreatures(s,indexed,rgba,
        M11_DM1_PROGRESSIVE_WIDTH*M11_DM1_PROGRESSIVE_HEIGHT*4,mask);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    silhouetteWriters=NULL;
#endif
    return ok;
}

/* Start Halk on map 4 so he can survive the first bite and retreat.
 * Leave group 45 and its ACTIVE direction, offset and attack untouched. */
static int couatl_approach_check(M11_GameViewState *s,const char *archive,
                                 uint8_t *indexed,uint8_t *rgba)
{
    static const struct {int tick,g,x,y,w,h,pixels;} frames[]={
        {1,840,87,67,49,40,683}, {2,841,75,62,73,61,1510},
        {4,624,56,60,112,93,3546}, {11,626,79,63,64,90,2557},
        {12,845,90,64,42,59,1093}, {12,844,97,68,28,39,493}
    };
    if(!creature_approach_with_champion(s,archive,indexed,4,28,19,0,1))return 0;
    int tick=0;
    for(unsigned i=0;i<sizeof(frames)/sizeof(*frames);i++){
        while(tick<frames[i].tick){
            int result;
            if(tick==1 || tick==3)result=M11_GameView_HandleInput(s,M12_MENU_INPUT_UP);
            else if(tick==11)result=M11_GameView_HandleInput(s,M12_MENU_INPUT_DOWN);
            else result=M11_GameView_AdvanceIdleTick(s);
            if(result==M11_GAME_INPUT_IGNORED)return 0;
            tick++;
        }
        /* The attack ends before a second backward step is possible.
         * Replay the same live aspect at D3 as a controlled view only. */
        int replay=frames[i].g==844;
        int y=tick==1?19:tick==2||tick==12?18:17;
        if(s->world.party.mapX!=28 || s->world.party.mapY!=y)return 0;
        if(replay)s->world.party.mapY=19;
        /* It waits two squares ahead of the champion, seen from its side
         * until the party comes close. */
        if(tick==1 && !stand_group(s,0x102d,4,28,16,-1,3,-1))return 0;
        M11_GameView_Draw(s,indexed,320,200);
        M11_Dm1CreatureHostPresentationReceipt r={0};
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&r);
        uint8_t writers[224*136];
        if(!r.valid || r.creatureType!=13 || r.groupThing!=0x102d || !r.mirrored ||
           r.graphicsId!=frames[i].g || r.depthIndex!=s->world.party.mapY-17 ||
           r.destinationX!=frames[i].x || r.destinationY!=frames[i].y ||
           r.destinationW!=frames[i].w || r.destinationH!=frames[i].h ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,writers,sizeof(writers)))return 0;
        int pixels=0;
        for(size_t j=0;j<sizeof(writers);j++)pixels+=writers[j]==1;
        uint64_t mask=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        if(pixels!=frames[i].pixels || !couatl_frame(s,indexed,rgba,&mask) || mask!=1u)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") && presentSuccess!=before+1)return 0;
#endif
        if(replay)s->world.party.mapY=y;
    }
    return 1;
}

/* The live map 4 Couatl turns and attacks without a host damage cue.
 * F0115:5330-5331 selects its attack bitmap from ACTIVE's aspect. */
static int couatl_bite_check(M11_GameViewState *s,const char *archive,
                             uint8_t *indexed,uint8_t *rgba)
{
    unsigned bites=0,controls=0;
    if(!creature_approach(s,archive,indexed,4,7,24,0))return 0;
    /* One bite kills a fresh champion, and three are needed. */
    s->world.party.champions[0].hp.current=s->world.party.champions[0].hp.maximum=900;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    int gpu=getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")!=NULL;
    if(gpu){
        dm1_modern_backend_register_materials(render_gpu,&adapter);
        dm1_modern_backend_register_present(present_gpu,&adapter);
    }
#endif
    int ok=0;
    for(int tick=0;tick<64;tick++){
        M11_Dm1CreatureHostPresentationReceipt draw={0};
        M11_GameView_Draw(s,indexed,320,200);
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&draw);
        if(draw.valid&&draw.creatureType==13&&draw.groupThing==0x102a){
            int active=-1;
            for(int i=0;i<s->world.creatureAICount;i++){
                const struct CreatureAIState_Compat *a=&s->world.creatureAI[i];
                if(a->reserved0==42&&a->groupMapIndex==4)active=a->aspect[0];
            }
            if(draw.graphicsId==626){
                uint64_t mask=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
                int before=presentSuccess;
#endif
                if(active<0 || !(active&0x80) || s->attackCueTimer ||
                   !couatl_frame(s,indexed,rgba,&mask) ||
                   mask!=1u)goto finished;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
                if(gpu&&presentSuccess!=before+1)goto finished;
#endif
                if(++bites==3){ok=controls!=0;break;}
            }else if(active>=0)controls++;
        }
        if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)break;
    }
    if(ok)ok=couatl_approach_check(s,archive,indexed,rgba);
finished:
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    if(gpu){
        dm1_modern_backend_register_materials(NULL,NULL);
        dm1_modern_backend_register_present(NULL,NULL);
        dm1_modern_gl_adapter_destroy(&adapter);
    }
#endif
    return ok;
}

static int vexirk_light(M11_GameViewState *s,uint8_t *frame)
{
    /* Tiggy pays for Um Ful through the rune panel. */
    int left=M11_DM1_MOUSE_MASK_LEFT;
    uint8_t palette6[256][3];
    int mana=s->world.party.champions[0].mana.current;
    /* REVIVE.C F0280 opens the panel for the first champion already. */
    if((!s->spellPanelOpen && !pointer_click(s,frame,319,74,left)) || !s->spellPanelOpen ||
       (s->dm1SpellCasting.magicCasterIndex!=0 && !pointer_click(s,frame,235,43,left)) ||
       s->dm1SpellCasting.magicCasterIndex!=0 || !pointer_click(s,frame,250,52,left) ||
       !pointer_click(s,frame,278,52,left) || !pointer_click(s,frame,250,68,left) ||
       s->world.party.champions[0].mana.current!=mana-9 ||
       s->world.magic.magicalLightAmount!=33 || M11_GameView_GetDungeonPaletteIndex(s)!=3 ||
       !dm1_viewport_3d_build_pc34_indexed_palette_for_map(3,&s->world.dungeon->maps[8],palette6) ||
       M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK)return 0;
    return 1;
}

/* Controlled party entry only. Native updates move 0x1005 behind
 * a corner and turn 0x104a and the two members of 0x1049.
 * Side is -1 left, 1 right or 0 hidden. Pair directions are packed
 * two bits per member. Hidden and clipped are member bit masks. */
typedef struct LateralPose { int tick,x,z,facing,side,hidden,clipped; } LateralPose;
typedef struct LateralRoute {
    int map,x,z,dir,thing,type,graphic,height;
    LateralPose poses[6];
    int rejectTick,rejectX,rejectZ;
    int rejectThing; /* A second group that then stands on the first square. */
} LateralRoute;

static int lateral_creature_check(M11_GameViewState *s,const char *archive,
                                  uint8_t *frame,uint8_t *rgba,const LateralRoute *route)
{
    const LateralPose *poses=route->poses;
    int index=THING_GET_INDEX(route->thing),pair=route->thing==0x1049 || route->thing==0x10a0;
    static uint8_t center[1280*800*4];
    Dm1ModernCamera camera={0};
    camera.x=route->x+0.5f;camera.z=route->z+0.5f;
    camera.yawRadians=(route->dir-1)*1.570796327f;
    camera.fieldOfViewRadians=1.10f;
    if(!creature_approach(s,archive,frame,route->map,route->x,route->z,route->dir))return 0;
    const M11_AssetSlot *g=M11_AssetLoader_Load(&s->assetLoader,route->graphic);
    int sourceWidth=route->type==5?80:64;
    if(!g || g->width!=sourceWidth || g->height!=route->height)return 0;
    if(route->type==5){
        const M11_AssetSlot *rear=M11_AssetLoader_Load(&s->assetLoader,602);
        if(!rear || rear->width!=48 || rear->height!=49)return 0;
    }
    /* Check every quantized walk pose against the admitted radius. */
    float focal=112.0f/tanf(0.55f);
    for(unsigned q=0;q<16;q++){
        const DM1ModernCreatureMesh *m=dm1_creature_cached_mesh(route->type,(q+0.5f)*6.28318530718f/16,0);
        if(!m || !m->vertexCount)return 0;
        float scale=dm1_creature_pose_horizontal_scale(m,sourceWidth/focal,route->height/focal,route->type);
        if(route->type==5 && fabsf(scale-
           dm1_creature_pose_horizontal_scale(m,48.0f/focal,49.0f/focal,5))>0.00001f)return 0;
        if(!(scale>0))return 0;
        for(unsigned v=0;v<m->vertexCount;v++)
            if(!(scale*hypotf(m->vertices[v].x,m->vertices[v].z)<
                 (route->type==6?32.0f/focal+0.0001f:pair?0.125f:0.25f)))return 0;
    }
    int ai=0,tick=1;
    while(ai<s->world.creatureAICount && s->world.creatureAI[ai].reserved0!=index)ai++;
    if(ai==s->world.creatureAICount)return 0;
    struct CreatureAIState_Compat *active=&s->world.creatureAI[ai];
    for(unsigned k=0;k<sizeof(route->poses)/sizeof(poses[0]) && poses[k].tick;k++){
        if(route->type==14 && poses[k].tick==62){
            uint32_t beforeTick=s->world.gameTick;
            if(tick!=61 || M11_GameView_GetDungeonPaletteIndex(s)!=5 ||
               !vexirk_light(s,frame) || s->world.gameTick!=beforeTick+1)return 0;
            tick++;
        }else for(;tick<poses[k].tick;tick++)
            if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)return 0;
        /* DUNGEON.C F0147:1303-1310. On this tick ACTIVE faces
         * east while the stored GROUP direction still reads south. */
        if(!clear_other_groups(s,route->thing,route->map) ||
           !stand_group(s,route->thing,route->map,poses[k].x,poses[k].z,pair?1:0xff,
               poses[k].facing,route->type==14 && tick==61?2:-1))return 0;
        M11_GameView_Draw(s,frame,320,200);
        if(F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,
               route->map,poses[k].x,poses[k].z)!=route->thing ||
           active->creatureType!=route->type || active->groupCells!=(pair?1:0xff) ||
           active->aspect[0] || (pair && active->aspect[1]) ||
           s->world.pc34ActiveGroupDirections[ai]!=poses[k].facing ||
           (active->groupDirection&3)!=(poses[k].facing&3) ||
           /* F0115 can also show a strip of the same group in the view. */
           M11_GameView_GetDm1CreatureDrawCount()>1u+(unsigned)pair ||
           !M11_Dm1ModernLateralSourceVisible(s,&camera))return 0;
        int graphic=route->graphic,delta=(route->dir+4-poses[k].facing)&3;
        if(route->type==5){
            int mirror=0;
            graphic=delta?601:602;
            if(delta==2 ||
               M11_GameView_GetCreatureSpriteForView(5,0,poses[k].facing,route->dir,0,&mirror)!=
               (unsigned)graphic || mirror!=(delta==1))return 0;
        }
        if(route->type==22){
            int mirror=0;
            if(poses[k].facing!=0 ||
               M11_GameView_GetCreatureSpriteForView(22,0,poses[k].facing,route->dir,0,&mirror)!=658 ||
               mirror!=(route->dir==1))return 0;
        }
        if(route->type==14 && tick==61 && s->world.things->groups[index].direction!=2)return 0;
        M11_Render_SetDm1ModernCanvasFit(0);
        if(!M11_Dm1ModernProgressiveCompose(s,frame,center,sizeof(center)))return 0;
        M11_Render_SetDm1ModernCanvasFit(1);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=lateralCalls,verified=lateralVerified;
        lateralExpected=graphic;
        sideLeft=poses[k].side<0;
        sideX=poses[k].x;sideZ=poses[k].z;sideFacing=poses[k].facing;
        if(route->type==5)sideReflected=delta==0 || delta==1;
        sideVisible=poses[k].side!=0;
        sidePair=pair;sideHidden=poses[k].hidden;sideClipped=poses[k].clipped;
#endif
        for(int repeat=0;repeat<2;repeat++)
            if(!M11_Dm1ModernProgressiveCompose(s,frame,rgba,sizeof(center)) ||
               memcmp(center,rgba,sizeof(center)) ||
               M11_Render_PresentRGBA(rgba,1280,800)!=M11_RENDER_OK)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
           (lateralCalls!=before+1 || lateralVerified!=verified+1))return 0;
#endif
        if(!k){
            /* Reject stale ACTIVE ownership, shifted or attacking
             * poses, an extra member or a second Thing on the square. */
            struct DungeonGroup_Compat *group=&s->world.things->groups[index];
            if(group->next!=THING_ENDOFLIST || group->count!=pair)return 0;
            s->world.pc34ActiveGroupSourceSlotValid[ai]=0;
            int accepted=M11_Dm1ModernLateralSourceVisible(s,&camera);
            s->world.pc34ActiveGroupSourceSlotValid[ai]=1;
            s->world.pc34ActiveGroupDirections[ai]^=1;
            accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
            s->world.pc34ActiveGroupDirections[ai]^=1;
            unsigned short hp=group->health[0];
            group->health[0]=0;
            accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
            group->health[0]=hp;
            active->groupMapX++;
            accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
            active->groupMapX--;
            active->aspect[0]=0x80;
            accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
            active->aspect[0]=1;
            accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
            active->aspect[0]=0;
            if(pair){
                hp=group->health[1];
                group->health[1]=0;
                accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
                group->health[1]=hp;
                active->aspect[1]=0x80;
                accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
                active->aspect[1]=0;
                active->groupCells=0;
                accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
                active->groupCells=4;
                accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
                active->groupCells=1;
            }
            if(route->type==5 || route->type==22){
                /* Reject a coherent front view. Only the Ruster also
                 * has a verified rear pose beside the centre. */
                int saved=active->groupDirection;
                for(int offset=route->type==5?2:0;offset<=2;offset+=2){
                    active->groupDirection=(route->dir+offset)&3;
                    s->world.pc34ActiveGroupDirections[ai]=(uint8_t)active->groupDirection;
                    accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
                }
                active->groupDirection=saved;
                s->world.pc34ActiveGroupDirections[ai]=(uint8_t)poses[k].facing;
            }
            {
                unsigned char *raw=s->world.things->rawThingData[THING_TYPE_GROUP]+16*index;
                raw[4]^=1;
                accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
                raw[4]^=1;
                raw[5]^=1;
                accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
                raw[5]^=1;
                raw[14]^=32;
                accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
                if(route->type!=6 && !pair){
                    /* A coherent second member still has no reviewed
                     * placement for these creatures. */
                    unsigned short otherHealth=group->health[1];
                    group->count=1;group->health[1]=hp;active->groupCells=1;
                    accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
                    group->count=0;group->health[1]=otherHealth;active->groupCells=0xff;
                }
                raw[14]^=32;
                int saved=s->world.pc34ActiveGroupSourceSlot[ai];
                s->world.pc34ActiveGroupSourceSlot[ai]=-1;
                accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
                s->world.pc34ActiveGroupSourceSlot[ai]=saved;
                int other=ai?0:1;
                if(other>=s->world.creatureAICount || !s->world.pc34ActiveGroupSourceSlotValid[other])
                    return 0;
                int otherSlot=s->world.pc34ActiveGroupSourceSlot[other];
                s->world.pc34ActiveGroupSourceSlot[other]=saved;
                accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
                s->world.pc34ActiveGroupSourceSlot[other]=otherSlot;
            }
            group->count++;
            accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
            group->count--;
            group->next=0x1003;
            accepted|=M11_Dm1ModernLateralSourceVisible(s,&camera);
            group->next=THING_ENDOFLIST;
            /* Reject a grid that disagrees with the live walls.
             * The live grid must also work if the GPU call fails. */
            static Dm1ModernScene grid;
            dm1_modern_scene_init(&grid);
            if(accepted || M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f))return 0;
            const struct DungeonMapDesc_Compat *map=&s->world.dungeon->maps[route->map];
            for(int z=0;z<map->height;z++)for(int x=0;x<map->width;x++){
                int cell=s->world.dungeon->tiles[route->map].squareData[x*map->height+z];
                grid.sourceClass[z][x]=(cell>>5)==DUNGEON_ELEMENT_CORRIDOR;
                if(!dm1_modern_scene_set_cell(&grid,x,z,(cell>>5)!=DUNGEON_ELEMENT_CORRIDOR,0))
                    return 0;
            }
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            lateralFail=1;
#endif
            if(!M11_Dm1ModernQueueLateral(s,&grid,&camera,1.0f))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            lateralFail=0;
            if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") && lateralCalls!=before+2)return 0;
#endif
        }
        printf("PC34 lateral G%d tick %d at (%d,%d) facing %d\n",
               graphic,tick,poses[k].x,poses[k].z,poses[k].facing);
    }
    if(!route->rejectTick)return 1;
    /* The next step enters the central canvas or reaches zero depth.
     * The Ghost, Mummy and paired Vexirk routes each produce one indexed draw.
     * One Screamer stays beside the view, where a second group follows it. */
    for(;tick<route->rejectTick;tick++)
        if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)return 0;
    if(!clear_other_groups(s,route->thing,route->map) ||
       !stand_group(s,route->thing,route->map,route->rejectX,route->rejectZ,-1,
           s->world.pc34ActiveGroupDirections[ai],-1))return 0;
    if(route->rejectThing && !stand_group(s,route->rejectThing,route->map,
           poses[0].x,poses[0].z,-1,0,-1))return 0;
    M11_GameView_Draw(s,frame,320,200);
    return active->groupMapX==route->rejectX && active->groupMapY==route->rejectZ &&
        M11_GameView_GetDm1CreatureDrawCount()==(unsigned)(pair || route->type==8 || route->type==10) &&
        !M11_Dm1ModernLateralSourceVisible(s,&camera);
}

/* F0142 G0210 aspects 10/11, F0115 C2900. Each cast is an actual
 * world C14 from group 73. Both creature draws precede every shot. */
static int vexirk_spells(M11_GameViewState *s,unsigned pair,const uint8_t *frame,
    const uint8_t *writer,const uint8_t palette[256][3],uint8_t *mask)
{
    static const struct {
        unsigned pair,slot,graphic,energy,row,scale,left,top,w,h,opaque,covered;
    } spells[]={
        { 4,0,482,47, 8,10, 71,73,10,8,58,0},
        { 9,0,482,55, 5, 6, 85,76, 6,5,21,0},
        {10,1,483,30, 5, 6, 86,80, 3,1, 3,0},
        {10,0,482,57, 8,10, 71,73,10,8,58,0},
        {11,0,482,47, 5, 6,133,76, 6,5,21,0},
        {12,1,482,33, 5, 6, 85,76, 6,5,21,0},
        {12,0,483,29, 8,10,145,79, 5,2, 3,0},
        {13,1,482,30, 5, 5, 89,77, 5,4,16,0},
        {13,0,483,31, 5, 6,134,80, 3,1, 3,0},
        {14,1,482,47, 8, 7, 79,75, 7,6,30,0},
        {14,0,483,11, 8,10,145,79, 5,2, 3,0},
        {15,1,482,33,10, 7,193,75, 7,6,30,0},
        {16,1,482,48,10,10,215,73, 9,8,57,0}
    };
    memset(mask,0,224*136);
    unsigned n=0;
    for(unsigned k=0;k<sizeof(spells)/sizeof(spells[0]);k++){
        if(spells[k].pair!=pair)continue;
        M11_Dm1ProjectileHostPresentationReceipt r={0};
        unsigned w,h,opaque=0,covered=0;
        uint8_t pixels[10*8*4];
        if(!M11_GameView_CopyDm1ProjectileDrawProjectedRgba(s,n,&r,pixels,sizeof(pixels),&w,&h) ||
           !r.valid || !r.projectileLane || r.objectMaterial || r.drawSequence!=3+n ||
           r.sourceProjectileSlot!=(int)spells[k].slot || r.graphicsId!=(int)spells[k].graphic ||
           r.projectileAspectIndex!=r.graphicsId-472 || r.kineticEnergy!=(int)spells[k].energy ||
           r.sourceZoneRow!=(int)spells[k].row ||
           (r.sourceZoneRow==10 && (r.sourceMapIndex!=8 || r.sourceMapX!=4 || r.sourceMapY!=8)) ||
           r.scaleUnits!=(int)spells[k].scale || r.destinationX!=(int)spells[k].left ||
           r.destinationY!=(int)spells[k].top || w!=spells[k].w || h!=spells[k].h)return 0;
        /* Independent F0129 source samples from the mounted bitmap.
         * Use the G0214 changes only on the D2 back row. */
        const M11_AssetSlot *native=M11_AssetLoader_Load(&s->assetLoader,r.graphicsId);
        if(!native || !native->pixels || !w || !h)return 0;
        /* The edge of the view cuts the last column of a full-size shot. */
        unsigned full=r.scaleUnits==10 && r.graphicsId==482 && r.destinationX+w==224?10:w;
        unsigned dx=(native->width<<6)/full,dy=(native->height<<6)/h;
        for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
            const uint8_t *p=pixels+4*(y*w+x);
            unsigned color=native->pixels[(((dy/2)+dy*y)>>6)*native->width+(((dx/2)+dx*x)>>6)];
            if(color==10){if(p[3])return 0;continue;}
            if(r.sourceZoneRow==5 && r.scaleUnits==5)color=color==5?3:color==8?5:color;
            if(!p[3] || color>15 || memcmp(p,palette[16+color],3))return 0;
            unsigned sx=r.destinationX+x,sy=r.destinationY+y,i=(sy-33)*224+sx;
            if(mask[i] || frame[sy*320+sx]!=16+color)return 0;
            mask[i]=1;
            if(writer)covered+=!!writer[i];
            opaque++;
        }
        if(opaque!=spells[k].opaque || (writer && covered!=spells[k].covered))return 0;
        n++;
    }
    return n==M11_GameView_GetDm1ProjectileDrawCount() && !M11_GameView_GetDm1ProjectileDrawOverflow();
}

static int vexirk_spell_colors(const uint8_t *rgba,const uint8_t *frame,
    const uint8_t palette[256][3],const uint8_t *spells)
{
    for(unsigned i=0;i<224*136;i++)if(spells[i]){
        unsigned x=i%224,y=i/224+33;
        for(unsigned v=0;v<4;v++)for(unsigned u=0;u<4;u++){
            const uint8_t *p=rgba+4*((y*4+v)*1280+x*4+u);
            if(memcmp(p,palette[frame[y*320+x]],3) || p[3]!=255)return 0;
        }
    }
    return 1;
}

/* Mutate one piece of evidence at a time after a genuine two-shot
 * draw. A stale record must never admit either creature underneath. */
static int vexirk_stale_shots(M11_GameViewState *s,uint8_t *frame,uint8_t *rgba,
    const uint8_t *spells,const uint8_t palette[256][3])
{
    unsigned i=0;
    while(i<224*136 && !spells[i])i++;
    if(i==224*136 || !s->world.things->rawThingData[THING_TYPE_PROJECTILE] ||
       F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline))return 0;
    uint8_t *pixel=frame+(i/224+33)*320+i%224;
    uint8_t original=*pixel,other=0;
    while(other<255 && !memcmp(palette[original],palette[other],3))other++;
    if(!memcmp(palette[original],palette[other],3))return 0;
    uint8_t *raw=s->world.things->rawThingData[THING_TYPE_PROJECTILE];
    struct ProjectileInstance_Compat *live=&s->world.projectiles.entries[0];
    int event=s->world.things->projectiles[0].eventIndex;
    if(event>=s->world.timeline.count)return 0;
    for(int change=0;change<5;change++){
        if(change==0)raw[2]^=1;
        if(change==1)s->world.timeline.events[event].aux0^=1;
        if(change==2)live->cell^=1;
        if(change==3)live->ownerIndex^=1;
        if(change==4)*pixel=other;
        uint64_t cm=0,im=0;
        int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,&cm,&im);
        if(change==0)raw[2]^=1;
        if(change==1)s->world.timeline.events[event].aux0^=1;
        if(change==2)live->cell^=1;
        if(change==3)live->ownerIndex^=1;
        *pixel=original;
        if(!ok || cm || im)return 0;
    }
    /* Reject the invalid fireball before F0115 as well. The other
     * independent C14 spell must still draw. */
    raw[2]^=1;
    s->presentationMode=M12_PRESENTATION_V1_ORIGINAL;
    M11_GameView_Draw(s,frame,320,200);
    raw[2]^=1;
    M11_Dm1ProjectileHostPresentationReceipt r={0};
    M11_GameView_GetDm1ProjectileHostPresentationReceipt(&r);
    int ok=M11_GameView_GetDm1ProjectileDrawCount()==1 && r.valid &&
        r.sourceProjectileSlot==1 && r.graphicsId==483;
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    M11_GameView_Draw(s,frame,320,200);
    return ok && M11_GameView_GetDm1ProjectileDrawCount()==2;
}

/* Indexed fallback keeps each submitted sample flat across the first
 * two subpixels. Check the actual host output on both renderers. */
static int vexirk_host_detail(const uint8_t *writer,const uint8_t *spells,int meshes)
{
    int w,h,samples=0,detail=0;
    const uint8_t *shown=M11_Render_GetPresentedRGBA(&w,&h);
    if(!shown || w!=1280 || h!=800)return 0;
    for(int y=0;y<136;y++)for(int x=0;x<224;x++){
        if(!writer[y*224+x])continue;
        /* A shot lights the flat pixels close to it. */
        int lit=0;
        for(int i=0;i<224*136 && !meshes && !lit;i++)if(spells[i]){
            int dx=i%224-x,dy=i/224-y;
            lit=dx*dx+dy*dy<=24*24;
        }
        if(lit)continue;
        const uint8_t *p=shown+((y+33)*4*w+x*4)*4;
        samples++;
        detail+=memcmp(p,p+4,3)!=0;
    }
    return samples>100 && (meshes?detail>samples/4:!detail);
}

/* F0115 0x3421, F0176 and PC34 C696 set 0. Party entry only is
 * controlled. The second member turns and starts casting independently.
 * Looking north reverses member order in the centre. D2R uses 0x4312
 * and draws member 0 first after the left strafe. */
enum { BACK_AND_LEFT = -1 };
static const struct VexirkPair {
    unsigned seed; int x,y,dir,tick,backstep,packed,aspect[2],graphic[2],mirror[2],left[2],top[2],visible[2],overlap;
} vexirk_pairs[]={
    {20035,5,6,2,3, 0, 0,{0xc0,0x80},{630,630},{1,0},{44,116},{97,97},{1471,1471},0},
    {20099,5,6,2,7, 0, 0,{0,0x80},{627,630},{0,0},{44,116},{104,97},{1088,1471},0},
    {1,4,7,1,1, 0, 0,{0,0},{628,628},{1,1},{67,60},{91,104},{503,907},404},
    {5,4,7,1,2, 0, 3,{0,0},{627,628},{0,1},{51,60},{91,104},{606,907},482},
    {226,4,7,1,5, 0,15,{0,0x80},{627,630},{0,0},{51,44},{91,97},{360,1471},728},
    {60001,4,8,0,2, 0, 3,{0,0},{629,628},{0,1},{51,125},{91,91},{1090,907},0},
    {1,5,5,2,1, 0, 0,{0,0},{847,847},{0,0},{70,111},{92,92},{463,463},0},
    {40002,4,9,0,2, 0, 3,{0,0},{851,849},{0,1},{71,120},{85,85},{467,384},0},
    {9,4,10,0,2, 0,3,{0,0},{850,848},{0,1},{83,118},{80,80},{208,171},0},
    {20322,4,7,1,5, 4,15,{0,0xc0},{847,853},{0,1},{71,70},{85,87},{119,655},344},
    {27136,4,7,1,6, 4,15,{0x80,0xc0},{853,853},{0,1},{71,70},{80,87},{315,655},337},
    {363,4,8,0,17,15,10,{0x80,0},{847,853},{0,0},{71,110},{85,80},{463,655},0},
    {40147,4,8,0,19,15,10,{0x80,0xc0},{853,853},{1,0},{71,110},{80,80},{655,655},0},
    {60396,4,8,0,20,15,10,{0x80,0xc0},{852,852},{1,0},{83,111},{77,77},{287,290},0},
    {60474,4,8,0,21,15,10,{0,0xc0},{852,846},{1,0},{83,111},{77,80},{286,208},0},
    {40147,4,8,0,20,BACK_AND_LEFT,10,{0x80,0xc0},{853,853},{0,1},{203,156},{80,80},{285,655},0},
    {60698,4,8,0,21,BACK_AND_LEFT,10,{0,0xc0},{847,853},{0,1},{203,156},{85,80},{249,655},0},
    {569,4,8,0,22,BACK_AND_LEFT,10,{0,0xc0},{847,853},{0,1},{203,156},{85,80},{249,655},0}
};

/* Walks up to group 73 and stops at the recorded tick. What the pair does
 * is up to the random numbers, so each case starts from a seed that leads
 * to the recorded facings and casts. */
static int vexirk_pair_walk(M11_GameViewState *s,const char *archive,uint8_t *frame,unsigned k)
{
    const struct VexirkPair *c=&vexirk_pairs[k];
    int dir=c->dir;
    if(!creature_approach(s,archive,frame,8,c->x,c->y,dir))return 0;
    if(c->seed)s->world.masterRng.seed=c->seed;
    int right=c->backstep==BACK_AND_LEFT;
    int back=right?15:c->backstep;
    for(int tick=2;tick<=c->tick;tick++){
        if(tick==back || (back && tick==back+5)){
            int strafe=right && tick==20;
            M12_MenuInput cmd=strafe?M12_MENU_INPUT_STRAFE_LEFT:M12_MENU_INPUT_DOWN;
            if(M11_GameView_HandleInput(s,cmd)==M11_GAME_INPUT_IGNORED ||
               s->world.party.mapX!=(dir || strafe?3:4) ||
               s->world.party.mapY!=(dir?7:(tick==back || strafe)?9:10) ||
               s->world.party.direction!=dir)return 0;
        }else if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)return 0;
    }
    if(right){
        /* G2028[D0R] is -1. The fireball remains live but has no
         * draw. On update 22 the second shot follows it out. */
        int tick=c->tick;
        const struct ProjectileInstance_Compat *live=s->world.projectiles.entries;
        if(dm1_viewport_3d_f0115_c2500_c2900_row(0,1)!=-1 ||
           !live[0].reserved3 || live[0].reserved1!=(tick==21?0xff80:0xff83) ||
           live[0].mapX!=4 || live[0].mapY!=(tick==22?10:9) ||
           !live[1].reserved3 || live[1].reserved1!=0xff80 ||
           live[1].mapX!=4 || live[1].mapY!=(tick==22?9:8) ||
           live[1].cell!=(tick==21?3:0))return 0;
    }
    int ai=0;
    while(ai<s->world.creatureAICount && s->world.creatureAI[ai].reserved0!=0x49)ai++;
    if(ai==s->world.creatureAICount || s->world.pc34ActiveGroupSourceSlotValid[ai]!=1 ||
       s->world.pc34ActiveGroupDirections[ai]!=c->packed ||
       s->world.creatureAI[ai].groupMapX!=(dir?5:4) || s->world.creatureAI[ai].groupMapY!=7 ||
       s->world.creatureAI[ai].groupCells!=1 ||
       s->world.creatureAI[ai].aspect[0]!=c->aspect[0] ||
       s->world.creatureAI[ai].aspect[1]!=c->aspect[1])return 0;
    return 1;
}

static int vexirk_pair_check(M11_GameViewState *s,const char *archive,uint8_t *frame,uint8_t *rgba)
{
    const struct VexirkPair *cases=vexirk_pairs;
    static uint8_t original[320*200],pixels[64*56*4],writer[224*136],expected[224*136];
    uint8_t palette[256][3];
    for(unsigned k=0;k<sizeof(vexirk_pairs)/sizeof(vexirk_pairs[0]);k++){
        int dir=cases[k].dir,progressive=cases[k].x==5 && cases[k].y==5;
        int depth=cases[k].graphic[0]<846?1:
            (cases[k].graphic[0]==850 || cases[k].graphic[0]==852)?3:2;
        if(!vexirk_pair_walk(s,archive,frame,k))return 0;
        int right=cases[k].backstep==BACK_AND_LEFT;
        int back=right?15:cases[k].backstep;
        int ai=0;
        while(s->world.creatureAI[ai].reserved0!=0x49)ai++;
        static uint8_t spells[224*136];
        s->presentationMode=M12_PRESENTATION_V1_ORIGINAL;
        M11_GameView_Draw(s,original,320,200);
        if(!M11_Render_CopyIndexedPaletteRgb8(palette) ||
           !vexirk_spells(s,k,original,NULL,palette,spells))return 0;
        if(back && dir){
            /* Door 132 at D4, right 5 has neither a button callback
             * nor any indexed effect. Restore before the Modern draw. */
            M11_Dm1F0128PerSquareSchedulerReceipt schedule={0};
            M11_GameView_GetDm1F0128PerSquareSchedulerReceipt(&schedule);
            if(!schedule.valid || !schedule.planReady || !schedule.sourcePlanDispatched ||
               !schedule.planDrivenContentLoop || schedule.doorButtonCallbackStepCount ||
               M11_GameView_GetF0115ViewSquareIndex(4,5)>=0 ||
               F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,8,7,12)!=132 ||
               !s->world.things->doors || s->world.things->doorCount<=132 ||
               !s->world.things->doors[132].button)return 0;
            s->world.things->doors[132].button=0;
            M11_GameView_Draw(s,frame,320,200);
            s->world.things->doors[132].button=1;
            for(int y=33;y<169;y++)if(memcmp(original+y*320,frame+y*320,224))return 0;
        }
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        M11_GameView_Draw(s,frame,320,200);
        for(int y=33;y<169;y++)if(memcmp(original+y*320,frame+y*320,224))return 0;
        if(M11_GameView_GetDm1CreatureDrawCount()!=2 ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,writer,sizeof(writer)) ||
           !M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
        if(!vexirk_spells(s,k,frame,writer,palette,spells))return 0;
        memset(expected,0,sizeof(expected));
        int overlap=0;
        for(int j=0;j<2;j++){
            M11_Dm1CreatureHostPresentationReceipt r={0};
            unsigned w,h;
            if(!M11_GameView_CopyDm1CreatureDrawProjectedRgba(s,j,&r,pixels,sizeof(pixels),&w,&h) ||
               r.groupThing!=0x1049 || r.creatureOrdinal!=(dir || right?j:1-j) || r.depthIndex!=depth-1 ||
               r.graphicsId!=cases[k].graphic[j] || r.mirrored!=cases[k].mirror[j] ||
               r.destinationX!=cases[k].left[j] || r.destinationY!=cases[k].top[j] ||
               w>224u-r.destinationX || h>169u-r.destinationY)return 0;
            int visible=0;
            for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
                const uint8_t *p=pixels+4*(y*w+x);
                if(!p[3])continue;
                unsigned sx=r.destinationX+x,sy=r.destinationY+y,i=(sy-33)*224+sx;
                overlap+=expected[i]!=0;
                expected[i]=(uint8_t)(j+1);
                if(writer[i]!=j+1)continue;
                if(!spells[i] && memcmp(p,palette[frame[sy*320+sx]],3))return 0;
                visible++;
            }
            if(visible!=cases[k].visible[j])return 0;
        }
        if(overlap!=cases[k].overlap)return 0;
        /* A shot takes its pixels over from the creature behind it. */
        for(unsigned i=0;i<sizeof(writer);i++)
            if(writer[i]!=(spells[i]?0:expected[i]))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
        vexirkWriters=writer;
        vexirkSpellWriters=spells;
        vexirkShotCount=M11_GameView_GetDm1ProjectileDrawCount();
#endif
        if(progressive){
            uint64_t cm=0,im=0;
            if(!M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,&cm,&im) ||
               cm!=3 || im)return 0;
        }else{
            memcpy(M11_Render_GetFramebuffer(),frame,320*200);
            if(!M11_MainLoop_TestPresentDm1ModernGameFrame(s,160,100))return 0;
        }
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        vexirkWriters=vexirkSpellWriters=NULL;
        vexirkShotCount=0;
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")){
            if(presentSuccess!=before+1 || observedPair!=2 || pairOccluded || missingVexirkBackground)return 0;
            for(int j=0;j<2;j++){
                float z=depth+((!dir || (dir==1 && !j))?0.25f:-0.25f);
                int draw=dir || right?j:1-j;
                int graphic=cases[k].graphic[draw];
                int cast=graphic==630 || graphic==852 || graphic==853;
                if(pairFacing[j]!=((cases[k].packed>>(2*j))&3) || pairCast[j]!=cast ||
                   pairFlip[j]!=(cast && cases[k].mirror[draw]) ||
                   pairDepth[j]<z-0.001f || pairDepth[j]>z+0.001f)return 0;
            }
        }
#endif
        if(M11_GameView_GetDm1ProjectileDrawCount()){
            int w,h;
            const uint8_t *canvas=M11_Render_GetPresentedRGBA(&w,&h);
            if(!canvas || w!=1280 || h!=800 || !vexirk_spell_colors(canvas,frame,palette,spells))return 0;
        }
        if(back){
            uint64_t cm=0,im=0;
            if(!vexirk_host_detail(writer,spells,1))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            vexirkWriters=writer;
            vexirkSpellWriters=spells;
            before=presentSuccess;
#endif
            if(!M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,&cm,&im) ||
               cm!=3 || im)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            vexirkWriters=vexirkSpellWriters=NULL;
            if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
               (presentSuccess!=before+1 || observedPair!=2 || pairOccluded))return 0;
#endif
            if(!vexirk_spell_colors(rgba,frame,palette,spells))return 0;
            if(cases[k].tick==6 && !vexirk_stale_shots(s,frame,rgba,spells,palette))return 0;
        }
        if(back && dir){
            /* An open button door does not meet the closed-door guard.
             * Both presenters must keep the original source page. */
            uint8_t *tile=s->world.dungeon->tiles[8].squareData+7*s->world.dungeon->maps[8].height+12;
            if(*tile!=0x94)return 0;
            *tile=0x90;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            vexirkWriters=writer;
#endif
            int ok=M11_MainLoop_TestPresentDm1ModernGameFrame(s,160,100);
            *tile=0x94;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            vexirkWriters=NULL;
            if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") && observedPair)return 0;
#endif
            if(!ok || !vexirk_host_detail(writer,spells,0))return 0;
        }
        if(progressive){
            /* Reject stale ACTIVE data without redrawing the source page. */
            for(int change=0;change<5;change++){
                uint64_t cm=0,im=0;
                if(change==0)s->world.pc34ActiveGroupDirections[ai]^=4;
                if(change==1)s->world.creatureAI[ai].aspect[1]^=0x80;
                if(change==2)s->world.creatureAI[ai].groupCells=0;
                if(change==3)s->world.pc34ActiveGroupSourceSlotValid[ai]=0;
                if(change==4)s->world.creatureAI[ai].groupCells=0x101;
                int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,&cm,&im);
                s->world.pc34ActiveGroupDirections[ai]=0;
                s->world.creatureAI[ai].aspect[1]=0;
                s->world.creatureAI[ai].groupCells=1;
                s->world.pc34ActiveGroupSourceSlotValid[ai]=1;
                if(!ok || cm || im)return 0;
            }
        }
        printf("PC34 Vexirk pair dir=%d tick=%d G%d/G%d overlap=%d\n",
               dir,cases[k].tick,cases[k].graphic[0],cases[k].graphic[1],overlap);
    }
    return 1;
}

/* The pair cannot get out through the stairs (GROUP.C F0202:1495-1502).
 * The original door button lets it leave the starting corridor. Count
 * updates from the completed button click, including movement commands. */
static int vexirk_door_walk(M11_GameViewState *s,uint8_t *frame,unsigned seed,int light)
{
    static const struct { int tick; M12_MenuInput input; int x,y,dir; } moves[]={
        { 5,M12_MENU_INPUT_UP,7,12,1},{10,M12_MENU_INPUT_UP,8,12,1},
        {15,M12_MENU_INPUT_TURN_LEFT,8,12,0},{16,M12_MENU_INPUT_DOWN,8,13,0},
        {21,M12_MENU_INPUT_DOWN,8,14,0},{26,M12_MENU_INPUT_STRAFE_LEFT,7,14,0},
        {31,M12_MENU_INPUT_DOWN,7,15,0},{36,M12_MENU_INPUT_DOWN,7,16,0}
    };
    unsigned stride=s->world.dungeon->maps[8].height;
    uint8_t *tiles=s->world.dungeon->tiles[8].squareData;
    unsigned short door=F0511_DUNGEON_GetSquareFirstThing_Compat(
        s->world.dungeon,s->world.things,8,7,12);
    if(THING_GET_TYPE(door)!=THING_TYPE_DOOR || THING_GET_INDEX(door)!=132 ||
       !s->world.things->doors || s->world.things->doorCount<=132 ||
       !s->world.things->doors[132].button || tiles[7*stride+12]!=0x94 ||
       !pointer_click(s,frame,170,80,M11_DM1_MOUSE_MASK_LEFT))return 0;
    int ai=0;
    while(ai<s->world.creatureAICount && s->world.creatureAI[ai].reserved0!=0x49)ai++;
    if(ai==s->world.creatureAICount || !s->world.things->groups ||
       s->world.things->groupCount<=0x49)return 0;
    /* With this seed the pair comes out to the east and turns south. */
    s->world.masterRng.seed=seed;
    unsigned move=0;
    for(int tick=1;tick<=214;tick++){
        if(move<sizeof(moves)/sizeof(moves[0]) && tick==moves[move].tick){
            if(M11_GameView_HandleInput(s,moves[move].input)==M11_GAME_INPUT_IGNORED ||
               s->world.party.mapX!=moves[move].x || s->world.party.mapY!=moves[move].y ||
               s->world.party.direction!=moves[move].dir)return 0;
            move++;
        }else if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)return 0;
        const struct CreatureAIState_Compat *g=&s->world.creatureAI[ai];
        if(s->world.partyDead || g->reserved0!=0x49 || g->groupMapIndex!=8 ||
           (tick==3 && tiles[7*stride+12]!=0x90) ||
           (tick==175 && (g->groupMapX!=7 || g->groupMapY!=12)) ||
           (tick==203 && (g->groupMapX!=8 || g->groupMapY!=12 ||
                          s->world.things->groups[0x49].behavior!=DM1_BEHAVIOR_WANDER)) ||
           /* I34E GROUP.C F0209:2099–2106,2135–2140,2451–2463.
            * On sight the wandering pair switches to C7 and schedules
            * C37 one tick later. Only that event moves it south
            * (F0209:2244–2248,2260–2268). */
           (tick==213 && (g->groupMapX!=8 || g->groupMapY!=12 ||
                          s->world.things->groups[0x49].behavior!=DM1_BEHAVIOR_APPROACH ||
                          s->world.pc34ActiveGroupDirections[ai]!=0x09)) ||
           (tick==214 && (g->groupMapX!=8 || g->groupMapY!=13 || g->groupCells!=1 ||
                          s->world.pc34ActiveGroupDirections[ai]!=0x0a)))return 0;
    }
    if(M11_GameView_GetDungeonPaletteIndex(s)!=5)return 0;
    if(light && !vexirk_light(s,frame))return 0;
    return s->world.party.mapX==7 && s->world.party.mapY==16 && !s->world.party.direction;
}

/* D1R/D1L are behind walls at entry. After F0176 moves the group a
 * native strafe from the open corridor exposes D1R and D2R. D2L from
 * the west clips G849. The final right strafe and backstep expose D3L
 * with the rear robe partly behind a foreground wall. Opening door 132
 * lets the pair reach an unobstructed D3R square. */
static int vexirk_lateral_check(M11_GameViewState *s,const char *archive,uint8_t *frame,uint8_t *rgba)
{
    enum { STAY, LEFT_STEP, RIGHT_AND_BACK, DOOR_WALK, DOOR_WALK_LIT };
    static const struct {
        unsigned seed;
        int x,y,dir,route,hidden,count,meshes;
        struct { int member,graphic,mirror,x,y,width,asset,opaque; } draw[2];
    } cases[]={
        {0,4,8,0,STAY,1,0,0,{{0}}},
        {0,6,6,3,STAY,1,0,0,{{0}}},
        {1,4,8,0,LEFT_STEP,0,1,1,{{1,629,0,175,94,49,64,1090}}},
        {9,4,9,0,LEFT_STEP,0,2,2,{{0,849,1,213,85,11,21,240},{1,851,0,156,85,42,42,467}}},
        {0,3,8,1,STAY,0,1,1,{{0,849,1,0,85,14,21,271}}},
        {21,3,9,0,RIGHT_AND_BACK,0,2,2,{{1,850,0,21,81,28,28,208},{0,848,1,56,81,14,14,171}}},
        {0,4,10,0,STAY,1,0,0,{{0}}},
        {108,6,12,1,DOOR_WALK,0,2,2,{{0,846,0,167,80,28,28,208},{1,846,0,143,81,28,28,208}}},
        {108,6,12,1,DOOR_WALK_LIT,0,2,2,{{0,846,0,167,80,28,28,208},{1,846,0,143,81,28,28,208}}}
    };
    static uint8_t original[320*200],pixels[64*56*4],writer[224*136],wall[224*136],owner[224*136];
    uint8_t palette[256][3];
    for(unsigned k=0;k<sizeof(cases)/sizeof(cases[0]);k++){
        if(!creature_approach(s,archive,frame,8,cases[k].x,cases[k].y,cases[k].dir))return 0;
        if(cases[k].seed && cases[k].route<DOOR_WALK)s->world.masterRng.seed=cases[k].seed;
        int d2left=cases[k].draw[0].graphic==849 && cases[k].dir==1;
        int d3left=cases[k].route==RIGHT_AND_BACK,lit=cases[k].route==DOOR_WALK_LIT;
        int d3right=cases[k].route==DOOR_WALK || lit;
        if(d3right && !vexirk_door_walk(s,frame,cases[k].seed,lit))return 0;
        if(!cases[k].count){
            /* From the same camera at map entry, D3R is behind two
             * closed walls. There must be no F0115 receipt or mesh. */
            unsigned stride=s->world.dungeon->maps[8].height;
            const uint8_t *tiles=s->world.dungeon->tiles[8].squareData;
            int ai=0;
            while(ai<s->world.creatureAICount && s->world.creatureAI[ai].reserved0!=0x49)ai++;
            if(ai==s->world.creatureAICount || s->world.creatureAI[ai].groupMapX!=5 ||
               s->world.creatureAI[ai].groupMapY!=7 || tiles[5*stride+8]!=0x09 ||
               tiles[5*stride+9]!=0x05)return 0;
        }
        if(d3left){
            for(int tick=2;tick<=19;tick++){
                int result=tick==14?M11_GameView_HandleInput(s,M12_MENU_INPUT_STRAFE_RIGHT):
                           tick==19?M11_GameView_HandleInput(s,M12_MENU_INPUT_DOWN):
                                    M11_GameView_AdvanceIdleTick(s);
                if(result==M11_GAME_INPUT_IGNORED)return 0;
            }
            if(s->world.party.mapX!=4 || s->world.party.mapY!=10 || s->world.party.direction)return 0;
        }
        if(cases[k].route==LEFT_STEP &&
           (M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED ||
            M11_GameView_HandleInput(s,M12_MENU_INPUT_STRAFE_LEFT)==M11_GAME_INPUT_IGNORED ||
            s->world.party.mapX!=3 || s->world.party.mapY!=cases[k].y))return 0;
        s->presentationMode=M12_PRESENTATION_V1_ORIGINAL;
        M11_GameView_Draw(s,original,320,200);
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        M11_GameView_Draw(s,frame,320,200);
        for(int y=33;y<169;y++)if(memcmp(original+y*320,frame+y*320,224))return 0;
        if(M11_GameView_GetDm1CreatureDrawCount()!=(unsigned)cases[k].count ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,writer,sizeof(writer)) ||
           !M11_GameView_CopyDm1ModernWallCreatureOrder(s,wall,sizeof(wall)) ||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(s,owner,sizeof(owner)) ||
           !M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
        int surviving=0;
        for(int j=0;j<cases[k].count;j++){
            M11_Dm1CreatureHostPresentationReceipt r={0};
            unsigned w,h;
            if(!M11_GameView_CopyDm1CreatureDrawProjectedRgba(s,j,&r,pixels,sizeof(pixels),&w,&h) ||
               r.groupThing!=0x1049 || r.creatureOrdinal!=cases[k].draw[j].member ||
               r.graphicsId!=cases[k].draw[j].graphic || r.mirrored!=cases[k].draw[j].mirror ||
               r.destinationX!=cases[k].draw[j].x || r.destinationY!=cases[k].draw[j].y ||
               r.assetWidth!=cases[k].draw[j].asset || w!=(unsigned)cases[k].draw[j].width ||
               h!=((d3left || d3right)?21u:r.graphicsId<800?49u:32u))return 0;
            int opaque=0,covered=0;
            for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
                const uint8_t *p=pixels+4*(y*w+x);
                if(!p[3])continue;
                unsigned sx=r.destinationX+x,sy=r.destinationY+y,i=(sy-33)*224+sx;
                opaque++;
                if(cases[k].hidden || (d3left && !writer[i])){
                    if(writer[i] || wall[i]<=j || owner[i]!=1)return 0;
                    covered++;
                }else{
                    if(writer[i]!=j+1 || memcmp(p,palette[frame[sy*320+sx]],3))return 0;
                    surviving++;
                }
            }
            if(opaque!=cases[k].draw[j].opaque ||
               (d3left && covered!=(j?0:45)))return 0;
        }
        for(unsigned i=0;i<sizeof(writer);i++)surviving-=writer[i]!=0;
        if(surviving)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
        vexirkWriters=writer;
        vexirkWallOrder=(d3left || d3right)?wall:NULL;
#endif
        uint64_t cm=0,im=0;
        if(!M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,&cm,&im) ||
           cm!=((UINT64_C(1)<<cases[k].meshes)-1) || im)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(d3right && getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
           (presentSuccess!=before+1 || observedPair!=2 || pairOccluded || missingVexirkBackground))return 0;
        /* The full presenter checks the opaque source samples. D3L
         * needs the progressive wall mask even on the host path. */
        if(d3right)vexirkWallOrder=NULL;
#endif
        memcpy(M11_Render_GetFramebuffer(),frame,320*200);
        if(!M11_MainLoop_TestPresentDm1ModernGameFrame(s,160,100))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        vexirkWriters=vexirkWallOrder=NULL;
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")){
            if(presentSuccess!=before+2 || observedPair+(observedVexirkFacing!=-1)!=cases[k].meshes)return 0;
            if(cases[k].meshes && missingVexirkBackground)return 0;
            /* The clipped crop must not move either original mesh centre. */
            if(d2left){
                if(observedVexirkFacing!=0 || singleZ < -1.337f || singleZ > -1.335f ||
                   pairX[0]<2.249f || pairX[0]>2.251f)return 0;
            }else if(d3left || d3right){
                if(pairOccluded || pairDepth[0]<3.249f || pairDepth[0]>3.251f ||
                   pairDepth[1]<3.249f || pairDepth[1]>3.251f)return 0;
                if(d3left && (pairFacing[0]!=0 || pairFacing[1]!=3 ||
                   pairX[0] < -1.371f || pairX[0] > -1.369f ||
                   pairX[1] < -0.873f || pairX[1] > -0.871f))return 0;
                if(d3right && (pairFacing[0]!=2 || pairFacing[1]!=2 ||
                   pairX[0]<1.227f || pairX[0]>1.229f ||
                   pairX[1]<0.800f || pairX[1]>0.802f))return 0;
            }else if(cases[k].meshes==1 && (observedVexirkFacing!=0 ||
                     pairX[0]<0.649f || pairX[0]>0.651f))return 0;
            else if(cases[k].meshes==2 && (pairOccluded || pairFacing[0]!=3 || pairFacing[1]!=0 ||
                     pairX[0]<1.372f || pairX[0]>1.374f || pairX[1]<0.800f || pairX[1]>0.802f))return 0;
        }
#endif
        /* Only the inspected remote features may bypass scope checks.
         * Change one piece of evidence after capture and restore it. */
        if(d2left || d3right){
            unsigned short sensor=F0511_DUNGEON_GetSquareFirstThing_Compat(
                s->world.dungeon,s->world.things,8,8,13);
            if(THING_GET_TYPE(sensor)!=THING_TYPE_SENSOR || THING_GET_INDEX(sensor)!=515 ||
               s->world.things->sensorCount<=515 || !s->world.things->sensors ||
               s->world.things->sensors[515].sensorType!=3 ||
               s->world.things->sensors[515].ornamentOrdinal)return 0;
            s->world.things->sensors[515].sensorType=6;
            int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,&cm,&im);
            s->world.things->sensors[515].sensorType=3;
            if(!ok || cm || im)return 0;
        }
        if(d3right){
            unsigned short sensor=F0511_DUNGEON_GetSquareFirstThing_Compat(
                s->world.dungeon,s->world.things,8,9,11);
            if(THING_GET_TYPE(sensor)!=THING_TYPE_SENSOR || THING_GET_INDEX(sensor)!=252 ||
               s->world.things->sensors[252].sensorType!=1 ||
               s->world.things->sensors[252].ornamentOrdinal ||
               s->world.things->sensors[515].next!=0x1049)return 0;
            s->world.things->sensors[252].ornamentOrdinal=1;
            int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,&cm,&im);
            s->world.things->sensors[252].ornamentOrdinal=0;
            if(!ok || cm || im)return 0;
        }
        if(d3left){
            unsigned stride=s->world.dungeon->maps[8].height;
            for(unsigned i=0;i<2;i++){
                uint8_t *tile=s->world.dungeon->tiles[8].squareData+(10-i)*stride+5+i;
                if(*tile!=(i?0x48:0x68))return 0;
                *tile|=DUNGEON_SQUARE_MASK_THING_LIST;
                int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,&cm,&im);
                *tile&=~DUNGEON_SQUARE_MASK_THING_LIST;
                if(!ok || cm || im)return 0;
            }
        }
        printf("PC34 Vexirk lateral (%d,%d) dir=%d palette=%d draws=%d meshes=%d\n",
               s->world.party.mapX,s->world.party.mapY,s->world.party.direction,
               M11_GameView_GetDungeonPaletteIndex(s),cases[k].count,cases[k].meshes);
    }
    return 1;
}

/* G0219:1641 and F0115:5321-5344,5529-5533. Two genuine map 8
 * single Vexirks turn toward Tiggy and cast on opposite aspect phases.
 * Only the party entry is controlled. No pose or AI state is injected. */
static int vexirk_cast_check(M11_GameViewState *s,const char *archive,uint8_t *frame,uint8_t *rgba)
{
    static uint8_t original[320*200],pixels[64*56*4],writer[224*136];
    for(int west=0;west<2;west++){
        if(!creature_approach(s,archive,frame,8,west?1:22,west?1:25,west?3:1))return 0;
        /* Random numbers set the tick and the half of each cast. */
        int casting=0,thing=west?0x104a:0x103b;
        for(int tick=1;!casting;tick++){
            if(tick>12)return 0;
            if(tick>1 && M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)return 0;
            int side=tick==1,ai=0;
            while(ai<s->world.creatureAICount &&
                  s->world.creatureAI[ai].reserved0!=(thing&1023))ai++;
            if(ai==s->world.creatureAICount || s->world.pc34ActiveGroupSourceSlotValid[ai]!=1 ||
               s->world.creatureAI[ai].groupCells!=0xff ||
               (tick<3 && s->world.creatureAI[ai].aspect[0]&0xc0))return 0;
            int cast=(s->world.creatureAI[ai].aspect[0]&0x80)!=0;
            int half=(s->world.creatureAI[ai].aspect[0]&0x40)!=0;
            if(tick>2 && !cast)continue;
            s->presentationMode=M12_PRESENTATION_V1_ORIGINAL;
            M11_GameView_Draw(s,original,320,200);
            s->presentationMode=M12_PRESENTATION_V22_MODERN;
            M11_GameView_Draw(s,frame,320,200);
            for(int y=33;y<169;y++)if(memcmp(original+y*320,frame+y*320,224))return 0;
            /* Look at the caster once the shot has left the view. */
            if(M11_GameView_GetDm1ProjectileDrawCount())continue;
            casting=cast;
            M11_Dm1CreatureHostPresentationReceipt r={0};
            unsigned w,h,visible=0;
            if(M11_GameView_GetDm1CreatureDrawCount()!=1 ||
               !M11_GameView_CopyDm1CreatureDrawProjectedRgba(s,0,&r,pixels,sizeof(pixels),&w,&h) ||
               !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,writer,sizeof(writer)) ||
               r.groupThing!=thing || r.graphicsId!=(side?628:cast?630:627) ||
               r.mirrored!=(side?!west:cast&&half) || w!=(side?32u:64u) || h!=(cast?56u:49u) ||
               r.destinationX!=(side?96:80) || r.destinationY!=(cast?89:96))return 0;
            for(unsigned k=0;k<sizeof(writer);k++)visible+=writer[k]==1;
            if(visible!=(side?907u:cast?1471u:1088u))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            vexirkWriters=writer;
            int before=presentSuccess;
#endif
            uint64_t cm=0,im=0;
            if(!M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,&cm,&im) ||
               cm!=1 || im)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") && presentSuccess!=before+1)return 0;
#endif
            memcpy(M11_Render_GetFramebuffer(),frame,320*200);
            if(!M11_MainLoop_TestPresentDm1ModernGameFrame(s,160,100))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            vexirkWriters=NULL;
            if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
               (presentSuccess!=before+2 || missingVexirkBackground || observedVexirkCast!=cast ||
                observedVexirkMirror!=(cast&&half) || observedVexirkFacing!=(side?0:west?1:3)))return 0;
#endif
            if(!west && tick==1){
                /* F0098 starts G78 on row 39. The apparent rectangle
                 * between the distant walls is black in the original.
                 * Preserve the opening and keep foreground grain out. */
                static uint8_t owner[224*136];
                int width,height;
                const uint8_t *canvas=M11_Render_GetPresentedRGBA(&width,&height);
                if(!canvas || width!=1280 || height!=800 ||
                   !M11_GameView_CopyDm1ModernProgressiveOwnership(s,owner,sizeof(owner)))return 0;
                for(int y=39;y<61;y++)for(int x=44;x<59;x++)
                    if(owner[y*224+x]!=2 || original[(y+33)*320+x]!=16)return 0;
                for(int y=4*(33+42);y<4*(33+59);y++)for(int x=4*47;x<4*56;x++){
                    const uint8_t *c=canvas+(y*width+x)*4;
                    if(c[0] || c[1] || c[2])return 0;
                }
            }
            printf("PC34 Vexirk %x tick=%d G%d mirror=%d visible=%u\n",
                   thing,tick,r.graphicsId,r.mirrored,visible);
        }
    }
    return 1;
}

/* On tick 2 the ACTIVE directions differ from the stored GROUP
 * direction at D2R, D2L and D3L. Check the actual projected writes. */
static int oitu_distance_check(M11_GameViewState *s,const char *archive,uint8_t *frame,uint8_t *rgba)
{
    static uint8_t original[320*200],pixels[74*53*4],writer[224*136],wall[224*136];
    static const struct {
        unsigned thing,graphic,x,y,w,h,visible,nearer,hidden;
    } draws[]={
        {0x10af,899,75,73,73,50,643,463,0},
        {0x10ac,898,87,74,49,33,204,289,0},
        {0x1087,903,75,73,73,50,631,446,0}
    };
    for(int west=0;west<2;west++){
        if(!creature_approach(s,archive,frame,11,west?26:23,13,west?3:1) ||
           M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED || s->world.gameTick!=2)
            return 0;
        /* One behind the other in the corridor: two seen from the east,
         * and three from the west with the middle one turned away. */
        if(!stand_group(s,0x10af,11,25,13,-1,west?1:3,2) ||
           !stand_group(s,0x1087,11,24,13,-1,3,-1) ||
           (west && !stand_group(s,0x10ac,11,23,13,-1,1,2)))return 0;
        for(int i=0;i<s->world.creatureAICount;i++)
            if(!west && s->world.creatureAI[i].reserved0==0xaf)s->world.creatureAI[i].aspect[0]=0x40;
        s->presentationMode=M12_PRESENTATION_V1_ORIGINAL;
        M11_GameView_Draw(s,original,320,200);
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        M11_GameView_Draw(s,frame,320,200);
        for(int y=33;y<169;y++)if(memcmp(original+y*320,frame+y*320,224))return 0;
        if(M11_GameView_GetDm1CreatureDrawCount()!=2u+west ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,writer,sizeof(writer)) ||
           !M11_GameView_CopyDm1ModernWallCreatureOrder(s,wall,sizeof(wall)))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        if(!M11_Dm1ModernProgressiveCompose(s,frame,rgba,1280*800*4))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") && presentSuccess!=before+1)return 0;
#endif
        for(unsigned j=0;j<=(unsigned)west;j++){
            M11_Dm1CreatureHostPresentationReceipt r={0};
            unsigned k=j+west,w,h,visible=0,nearer=0,hidden=0;
            if(!M11_GameView_CopyDm1CreatureDrawProjectedRgba(s,j,&r,pixels,sizeof(pixels),&w,&h) ||
               r.groupThing!=draws[k].thing || (unsigned)r.graphicsId!=draws[k].graphic ||
               (unsigned)r.destinationX!=draws[k].x || (unsigned)r.destinationY!=draws[k].y ||
               r.mirrored!=(!west) || w!=draws[k].w || h!=draws[k].h)return 0;
            for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
                if(!pixels[(y*w+x)*4+3])continue;
                unsigned i=(r.destinationY-33+y)*224+r.destinationX+x;
                if(writer[i]==j+1)visible++;
                else if(writer[i]>j+1)nearer++;
                else if(wall[i]>j)hidden++;
                else return 0;
            }
            if(visible!=draws[k].visible || nearer!=draws[k].nearer || hidden!=draws[k].hidden)return 0;
            printf("PC34 G%d distant Oitu visible=%u nearer=%u wall=%u\n",r.graphicsId,visible,nearer,hidden);
        }
        /* Controlled changes to the first distant actor only. Its facing
         * is that of the ACTIVE_GROUP (F0147) also without a native slot,
         * never the GROUP one, which lags behind during a turn. The
         * attack bit selects the D2/D3 derivative. */
        int ai=0,group=west?0xac:0xaf;
        while(ai<s->world.creatureAICount && s->world.creatureAI[ai].reserved0!=group)ai++;
        if(ai==s->world.creatureAICount || s->world.pc34ActiveGroupSourceSlotValid[ai]!=1 ||
           s->world.things->groups[group].direction!=2 ||
           (s->world.pc34ActiveGroupDirections[ai]&3)!=(west?1:3))return 0;
        M11_Dm1CreatureHostPresentationReceipt r={0};
        unsigned w,h;
        s->world.pc34ActiveGroupSourceSlotValid[ai]=0;
        M11_GameView_Draw(s,frame,320,200);
        int ok=M11_GameView_CopyDm1CreatureDrawProjectedRgba(s,0,&r,pixels,sizeof(pixels),&w,&h) &&
               r.graphicsId==(west?898:899);
        s->world.pc34ActiveGroupSourceSlotValid[ai]=1;
        if(!west){
            /* G899 retains the special D2 flip without aspect bit 0x40. */
            s->world.creatureAI[ai].aspect[0]^=0x40;
            M11_GameView_Draw(s,frame,320,200);
            ok=ok && M11_GameView_CopyDm1CreatureDrawProjectedRgba(
                s,0,&r,pixels,sizeof(pixels),&w,&h) && r.graphicsId==899 && r.mirrored;
            s->world.creatureAI[ai].aspect[0]^=0x40;
        }
        s->world.creatureAI[ai].aspect[0]^=0x80;
        M11_GameView_Draw(s,frame,320,200);
        ok=ok && M11_GameView_CopyDm1CreatureDrawProjectedRgba(s,0,&r,pixels,sizeof(pixels),&w,&h) &&
           r.graphicsId==(west?904:905) && r.mirrored==(!west);
        s->world.creatureAI[ai].aspect[0]^=0x80;
        M11_GameView_Draw(s,frame,320,200);
        if(!ok || s->world.gameTick!=2)return 0;
    }
    return 1;
}

/* G654's reflected toe crosses the neck of the D0C flask. F0127
 * draws that flask last, so neither draw alone may restore G78. */
static int oitu_flask_overlap_check(M11_GameViewState *s,uint8_t *frame,uint8_t *rgba,int west)
{
    static uint8_t original[320*200],under[224*136],indices[224*136],items[224*136];
    static uint8_t pixels[112*81*4];
    s->presentationMode=M12_PRESENTATION_V1_ORIGINAL;
    M11_GameView_Draw(s,original,320,200);
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    M11_GameView_Draw(s,frame,320,200);
    for(int y=33;y<169;y++)if(memcmp(original+y*320,frame+y*320,224))return 0;
    if(!M11_GameView_CopyDm1ModernProgressiveItemOwners(s,items,sizeof(items)))return 0;
    static const int graphics[3]={900,901,654};
    unsigned slot=west?0:1,overlap=0;
    for(unsigned j=0;j<3;j++){
        M11_Dm1CreatureHostPresentationReceipt r={0};
        unsigned w,h;
        if(!M11_GameView_CopyDm1CreatureDrawProjectedRgba(s,j,&r,pixels,sizeof(pixels),&w,&h) ||
           r.graphicsId!=graphics[j] || r.mirrored!=1-west || r.destinationX<0 ||
           r.destinationY<33 || r.destinationX+w>224 || r.destinationY+h>169)return 0;
        if(j<2)continue;
        memset(under,0,sizeof(under));
        if(!M11_GameView_RestoreDm1ModernCreatureBackground(
                s,0,UINT64_C(1)<<slot,under,indices,sizeof(under)))return 0;
        for(int i=0;i<224*136;i++)if(items[i]==slot+1){
            unsigned x=i%224-r.destinationX,y=i/224+33-r.destinationY;
            int toe=x<w && y<h && pixels[(y*w+x)*4+3];
            if(under[i]!=(toe?0:2))return 0;
            overlap+=toe;
        }
    }
    memset(under,0,sizeof(under));
    if(overlap!=(west?6u:11u) || !M11_GameView_RestoreDm1ModernCreatureBackground(
           s,4,0,under,indices,sizeof(under)))return 0;
    for(int i=0;i<224*136;i++)if(items[i]==slot+1 && under[i])return 0;
    if(!fixed_room_light(1))return 0;
    uint64_t cm=0,im=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    int before=presentSuccess;
#endif
    int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,&cm,&im);
    if(!fixed_room_light(0) || !ok || cm!=7 || im!=(west?1u:3u))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") &&
       (presentSuccess!=before+1 || observedOituMirror!=1-west))return 0;
#endif
    unsigned green[2]={0};
    for(int y=411;y<455;y++)for(int x=0;x<896;x++)if(x<385 || x>510){
        const uint8_t *p=rgba+(((y+132)*1280+x)*4);
        green[x>510]+=p[1]>p[0]+32 && p[1]>p[2]+25;
    }
    printf("PC34 G654 west=%d toe=%u left=%u right=%u\n",west,overlap,green[0],green[1]);
    return green[!west]>900 && !green[west];
}

/* Controlled F0003 entry into map 11. Recruit Tiggy through the mirror
 * and use a native pickup from the party square in each direction. */
/* Puts the three Oitus of map 11 back where the recorded walk had them:
 * one straight ahead, the others in the side lane behind it. The facings
 * are absolute, and the aspects are those of the two near ones. */
static int oitu_trio(M11_GameViewState *s,int west,int side,int centerAspect,int sideAspect)
{
    int front=west?1:3,ahead=west?0xae:0xad,beside=west?0xaf:0xac;
    if(!stand_group(s,0x1000|ahead,11,west?26:22,12,-1,front,-1) ||
       !stand_group(s,0x1000|beside,11,west?25:23,13,-1,side,-1) ||
       !stand_group(s,0x1087,11,24,13,-1,front,-1))return 0;
    for(int i=0;i<s->world.creatureAICount;i++){
        struct CreatureAIState_Compat *a=&s->world.creatureAI[i];
        if(a->groupMapIndex!=11)continue;
        if(a->reserved0==ahead)a->aspect[0]=(uint8_t)centerAspect;
        if(a->reserved0==beside)a->aspect[0]=(uint8_t)sideAspect;
    }
    return 1;
}

static int oitu_pickup_check(M11_GameViewState *s,const char *archive,uint8_t *frame,uint8_t *rgba)
{
    static uint8_t before[224*136],under[224*136],indices[224*136],projected[16*18*4];
    for(int west=0;west<2;west++){
        int left=M11_DM1_MOUSE_MASK_LEFT;
        unsigned short thing=west?0xe035:0xa034;
        int graphic=west?566:567;
        if(!creature_approach(s,archive,frame,11,west?27:21,12,west?3:1))return 0;
        M11_GameView_Draw(s,frame,320,200);
        if(!oitu_flask_overlap_check(s,frame,rgba,west))return 0;
        uint64_t creatures=0,items=0;
        unsigned slot=west?0:1,w,h;
        M11_Dm1FloorItemHostPresentationReceipt r={0};
        if(!M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,&creatures,&items) ||
           creatures!=7 || items!=(west?1u:3u) ||
           !M11_GameView_CopyDm1FloorItemDrawProjectedRgba(s,slot,&r,projected,sizeof(projected),&w,&h) ||
           r.sourceThing!=thing || r.graphicsId!=graphic || r.sourceZoneRow!=11 ||
           r.sourceScaleUnits!=32 || w!=16 || h!=(west?18u:17u) ||
           !M11_GameView_CopyDm1ModernProgressiveItemOwners(s,before,sizeof(before)) ||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(s,under,sizeof(under)) ||
           !M11_GameView_RestoreDm1ModernCreatureBackground(s,creatures,items,under,indices,sizeof(under)) ||
           !pointer_click(s,frame,west?68:160,155,left) ||
           DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=thing)return 0;
        /* All three have turned to the party. Two would wander off. */
        if(!oitu_trio(s,west,west?1:3,west?0x40:8,0))return 0;
        M11_GameView_Draw(s,frame,320,200);
        unsigned recovered=0;
        static uint8_t feet[224*136];
        if(!M11_GameView_CopyDm1ModernProgressiveCreatureOwners(s,feet,sizeof(feet)))return 0;
        for(int k=0;k<224*136;k++)if(before[k]==slot+1){
            /* The turned Oitu may set a foot where the flask lay. */
            if(under[k]!=2 || (!feet[k] && indices[k]!=frame[(k/224+33)*320+k%224]))return 0;
            recovered++;
        }
        if(recovered!=173 || !oitu_pair_check(s,frame,rgba,west,0) ||
           !held_item_check(s,frame,rgba,graphic,153,135))return 0;
        printf("PC34 G%d D0C pickup restored %u floor samples\n",graphic,recovered);
        if(west){
            /* D1C strikes on tick 7. The one beside it turns to a
             * profile on tick 9. */
            s->world.party.champions[0].hp.current=s->world.party.champions[0].hp.maximum=900;
            for(int i=0;i<5;i++)
                if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)return 0;
            if(!oitu_trio(s,1,1,0x8f,0x47))return 0;
            M11_GameView_Draw(s,frame,320,200);
            if(!oitu_strike_check(s,frame,rgba) || !oitu_pair_check(s,frame,rgba,1,0))return 0;
            for(int i=0;i<2;i++)
                if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED)return 0;
            if(!oitu_trio(s,1,0,0xb8,0x47))return 0;
            M11_GameView_Draw(s,frame,320,200);
            if(!oitu_strike_check(s,frame,rgba) || !oitu_pair_check(s,frame,rgba,1,1) ||
               DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=thing)return 0;
        }
    }
    return oitu_distance_check(s,archive,frame,rgba);
}

static int moonstone_colors(const uint8_t *rgba,int x,int y,int folded)
{
    int height=folded?52:64;
    unsigned green=0,white=0,dark=0,stone=0;
    for(int j=4*y;j<4*y+height;j++)for(int i=4*x;i<4*x+64;i++){
        const uint8_t *c=rgba+(j*1280+i)*4;
        green+=c[1]>75&&c[1]>2*c[0]&&c[1]>2*c[2];
        white+=c[0]>165&&c[1]>165&&c[2]>165;
        dark+=c[0]<60&&c[1]<60&&c[2]<60;
        /* Nothing else there is greener than it is red. */
        stone+=c[1]>c[0]&&c[1]>c[2];
    }
    printf("PC34 Moonstone %s green=%u white=%u dark=%u stone=%u\n",
           folded?"G557":"icon 122",green,white,dark,stone);
    /* On the floor lies a scanned chain with a dull green stone. */
    return folded?dark>400&&stone>20:green>150&&white>300;
}

/* Walk to Chani, remove her Moonstone and drop the original Thing
 * with F0374. F0115 draws the folded G557 in the left D0C cell. */
static int moonstone_check(M11_GameViewState *s,uint8_t *frame,uint8_t *rgba)
{
    int left=M11_DM1_MOUSE_MASK_LEFT,slot=CHAMPION_SLOT_NECK;
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    torch_walk(s,"5555511122222115115111112166");
    if(!pointer_click(s,frame,112,83,left)||s->candidateMirrorOrdinal!=5||
       !pointer_click(s,frame,130,115,left)||s->world.party.championCount!=1)return 0;
    torch_walk(s,"66");
    if(!pointer_click(s,frame,54,14,left)||!s->inventoryPanelActive)return 0;
    M11_GameView_HandlePointerMove(s,219,140);
    M11_GameView_Draw(s,frame,320,200);
    int x,y;
    unsigned type,sub;
    if(!M11_GameView_Dm1ModernInventoryIcon(s,frame,slot,&x,&y,&type,&sub)||
       type!=THING_TYPE_JUNK||sub!=39||
       !M11_Dm1ModernProgressiveCompose(s,frame,rgba,1280*800*4))return 0;
    if(!moonstone_colors(rgba,x,y,0)||!pointer_click(s,frame,x+8,y+8,left)||
       DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(s)!=122||
       !pointer_click(s,frame,54,14,left)||s->inventoryPanelActive||
       !held_item_check(s,frame,rgba,557,270,163)||
       !pointer_click(s,frame,80,155,left)||s->leaderHandObjectPresent)return 0;
    M11_GameView_Draw(s,frame,320,200);
    M11_Dm1FloorItemHostPresentationReceipt r={0};
    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
    uint64_t creatures=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    int previous=presentSuccess;
#endif
    if(!r.valid||r.sourceThing!=0xa802||r.graphicsId!=557||
       r.destinationX!=60||r.destinationY!=156||r.destinationW!=16||r.destinationH!=8||
       !M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,&creatures,&items)||
       creatures||items!=1)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")&&presentSuccess!=previous+1)return 0;
#endif
    return moonstone_colors(rgba,r.destinationX,r.destinationY,1)&&
           pointer_click(s,frame,65,162,left)&&
           DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(s)==122;
}

/* Native PC34 map 12 alcove. F0115 draws 0x1456 over 0x2873 even
 * though the sensor links the necklace first. Only the map handoff
 * and room light are controlled after the mirror recruitment. */
static int hellion_check(M11_GameViewState *s,uint8_t *frame,uint8_t *rgba)
{
    int left=M11_DM1_MOUSE_MASK_LEFT,right=M11_DM1_MOUSE_MASK_RIGHT;
    int slot=CHAMPION_SLOT_BACKPACK_2;
    uint8_t palette[256][3];
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    s->world.party.mapX=9;s->world.party.mapY=13;s->world.party.direction=1;
    if(!source_hud_matches(s,frame)||!pointer_click(s,frame,112,83,left)||
       !s->candidateMirrorPanelActive||!pointer_click(s,frame,130,115,left)||
       s->world.party.championCount!=1)return 0;
    s->world.party.mapIndex=s->world.newPartyMapIndex=12;
    s->world.party.mapX=18;s->world.party.mapY=1;s->world.party.direction=2;
    s->world.magic.magicalLightAmount=99;
    if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||
       s->world.partyMapIndex!=12||!dm1_viewport_3d_build_pc34_indexed_palette_for_map(
           M11_GameView_GetDungeonPaletteIndex(s),&s->world.dungeon->maps[12],palette)||
       M11_Render_SetIndexedPaletteRgb6(palette)!=M11_RENDER_OK)return 0;
    M11_Dm1FloorItemHostPresentationReceipt r={0};
    M11_GameView_Draw(s,frame,320,200);
    M11_GameView_GetDm1AlcoveItemHostPresentationReceipt(&r);
    if(!r.valid||r.floorItemLane||r.sourceThing!=0x1456||r.graphicsId!=536||
       r.sourceZone!=2554||r.sourceMapIndex!=12||r.sourceMapX!=18||r.sourceMapY!=2||
       F0512_DUNGEON_GetThingNext_Compat(s->world.things,0x0d39)!=0x2873||
       F0512_DUNGEON_GetThingNext_Compat(s->world.things,0x2873)!=0x1456||
       !pointer_click(s,frame,115,119,left)||
       DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=0x1456||
       !pointer_click(s,frame,112,83,right)||!backpack_click(s,frame,CHAMPION_SLOT_BACKPACK_1)||
       !pointer_click(s,frame,112,83,right))return 0;
    M11_GameView_Draw(s,frame,320,200);
    M11_GameView_GetDm1AlcoveItemHostPresentationReceipt(&r);
    if(!r.valid||r.floorItemLane||r.sourceThing!=0x2873||r.graphicsId!=558||
       r.sourceZone!=2561||r.destinationX!=104||r.destinationY!=115||
       r.destinationW!=13||r.destinationH!=6||M11_GameView_GetDm1FloorItemDrawCount()!=1||
       !pointer_click(s,frame,110,118,left)||
       DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=0x2873||
       DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(s)!=123||
       F0512_DUNGEON_GetThingNext_Compat(s->world.things,0x0d39)!=THING_ENDOFLIST||
       !held_item_check(s,frame,rgba,558,270,163)||
       !pointer_click(s,frame,68,158,left)||s->leaderHandObjectPresent)return 0;
    /* F0377 checks the party-square drop zones before the wall. */
    M11_GameView_Draw(s,frame,320,200);
    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
    uint64_t creatures=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    int previous=presentSuccess;
#endif
    if(!r.valid||!r.floorItemLane||r.sourceThing!=0xa873||r.graphicsId!=558||
       r.sourceZone!=2500||r.sourceMapX!=18||r.sourceMapY!=1||r.sourceCell!=2||
       r.destinationX!=60||r.destinationY!=157||r.destinationW!=16||r.destinationH!=7||
       !M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,&creatures,&items)||
       creatures||items!=1)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")&&presentSuccess!=previous+1)return 0;
#endif
    if(!pointer_click(s,frame,68,158,left)||
       DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=0xa873||
       !pointer_click(s,frame,112,83,right)||!held_item_check(s,frame,rgba,558,112,83)||
       !backpack_click(s,frame,slot)||s->leaderHandObjectPresent||
       s->world.party.champions[0].inventory[CHAMPION_SLOT_BACKPACK_1]!=0x1456||
       s->world.party.champions[0].inventory[slot]!=0xa873)return 0;
    M11_GameView_HandlePointerMove(s,219,140);
    M11_GameView_Draw(s,frame,320,200);
    int x,y;
    unsigned type,sub;
    if(!M11_GameView_Dm1ModernInventoryIcon(s,frame,slot,&x,&y,&type,&sub)||
       type!=THING_TYPE_JUNK||sub!=40||
       !M11_Dm1ModernProgressiveCompose(s,frame,rgba,1280*800*4))return 0;
    unsigned red=0;
    for(int j=y*4;j<(y+16)*4;j++)for(int i=x*4;i<(x+16)*4;i++){
        const uint8_t *c=rgba+(j*1280+i)*4;
        red+=c[0]>100&&c[0]>2*c[1]&&c[0]>2*c[2];
    }
    printf("PC34 The Hellion backpack red=%u\n",red);
    return red>45;
}

/* Original Pendant Feral at (18,25) on map 8. Use a controlled F0003
 * handoff after recruiting Tiggy. F0373 picks up the right D0C item. */
static int pendant_check(M11_GameViewState *s,uint8_t *frame,uint8_t *rgba)
{
    int left=M11_DM1_MOUSE_MASK_LEFT;
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    s->world.party.mapX=9;s->world.party.mapY=13;s->world.party.direction=1;
    if(!source_hud_matches(s,frame)||!pointer_click(s,frame,112,83,left)||
       !s->candidateMirrorPanelActive||!pointer_click(s,frame,130,115,left)||
       s->world.party.championCount!=1)return 0;
    s->world.party.mapIndex=s->world.newPartyMapIndex=8;
    s->world.party.mapX=18;s->world.party.mapY=25;s->world.party.direction=0;
    s->world.magic.magicalLightAmount=99;
    uint8_t palette[256][3];
    if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||
       s->world.partyMapIndex!=8||!dm1_viewport_3d_build_pc34_indexed_palette_for_map(
           M11_GameView_GetDungeonPaletteIndex(s),&s->world.dungeon->maps[8],palette)||
       M11_Render_SetIndexedPaletteRgb6(palette)!=M11_RENDER_OK)return 0;
    M11_GameView_Draw(s,frame,320,200);
    M11_Dm1FloorItemHostPresentationReceipt r={0};
    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
    uint64_t creatures=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    int previous=presentSuccess;
#endif
    if(!r.valid||r.sourceThing!=0x68a4||r.graphicsId!=558||
       r.destinationX!=147||r.destinationY!=157||r.destinationW!=16||r.destinationH!=7||
       !M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,&creatures,&items)||
       creatures||items!=1)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")&&presentSuccess!=previous+1)return 0;
#endif
    unsigned tooth=0,cord[2]={0,0};
    for(int j=157*4;j<164*4;j++)for(int i=147*4;i<163*4;i++){
        const uint8_t *c=rgba+(j*1280+i)*4;
        tooth+=c[0]>110&&c[0]>2*c[2];
        cord[j>=161*4]+=c[0]<60&&c[1]<60&&c[2]<60;
    }
    printf("PC34 G558 tooth=%u cord=%u/%u\n",tooth,cord[0],cord[1]);
    /* A scanned cord with a tooth. The wall ahead must not cut off the
     * far half, which carries the tooth. */
    return tooth>15&&cord[0]>50&&cord[1]>50&&pointer_click(s,frame,156,160,left)&&
           DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==0x68a4&&
           DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(s)==124&&
           held_item_check(s,frame,rgba,558,270,163);
}

/* Original map 4 Mirror of Dawn at the teleporter exit, or map 8
 * Corbamite viewed from the false wall. F0373 picks up each Thing. */
static int treasure_pickup_check(M11_GameViewState *s,uint8_t *frame,uint8_t *rgba,int mirror)
{
    int map=mirror?4:8,graphic=mirror?563:573,icon=mirror?134:138;
    unsigned short thing=mirror?0x2895:0x284f;
    int x0=mirror?53:71,y0=mirror?151:133,w=mirror?30:13;
    static uint8_t base[640*400*4];
    uint8_t palette[256][3];
    int left=M11_DM1_MOUSE_MASK_LEFT,slot=CHAMPION_SLOT_BACKPACK_1;
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    s->world.party.mapX=9;s->world.party.mapY=13;s->world.party.direction=1;
    if(!source_hud_matches(s,frame) || !pointer_click(s,frame,112,83,left) ||
       !s->candidateMirrorPanelActive || !pointer_click(s,frame,130,115,left) ||
       s->world.party.championCount!=1)return 0;
    s->world.party.mapIndex=s->world.newPartyMapIndex=map;
    s->world.party.mapX=mirror?7:2;s->world.party.mapY=mirror?19:1;
    s->world.party.direction=mirror?0:1;
    if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED ||
       s->world.partyMapIndex!=map || !dm1_viewport_3d_build_pc34_indexed_palette_for_map(
           M11_GameView_GetDungeonPaletteIndex(s),&s->world.dungeon->maps[map],palette) ||
       M11_Render_SetIndexedPaletteRgb6(palette)!=M11_RENDER_OK)return 0;
    M11_GameView_Draw(s,frame,320,200);
    M11_Dm1FloorItemHostPresentationReceipt r={0};
    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
    if(mirror){
        /* TP50 leaves non-floor writers behind G563. Keep the native
         * draw there and use F0374 to drop it on bare Hall floor. */
        uint64_t drawn=0;
        if(!r.valid || r.sourceThing!=thing || r.graphicsId!=graphic ||
           !M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,NULL,&drawn) ||
           drawn || !pointer_click(s,frame,68,157,left) ||
           DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=thing)return 0;
        s->world.party.mapIndex=s->world.newPartyMapIndex=0;
        s->world.party.mapX=9;s->world.party.mapY=13;s->world.party.direction=0;
        if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED ||
           s->world.partyMapIndex!=0)return 0;
        M11_GameView_Draw(s,frame,320,200);
        if(!pointer_click(s,frame,68,157,left) ||
           DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=THING_NONE)return 0;
        M11_GameView_Draw(s,frame,320,200);
        M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
    }
    uint64_t creatures=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    int previous=presentSuccess;
#endif
    if(!r.valid || r.sourceThing!=thing || r.graphicsId!=graphic ||
       r.destinationX!=x0 || r.destinationY!=y0 || r.destinationW!=w || r.destinationH!=13 ||
       !M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,&creatures,&items) ||
       creatures || items!=1)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") && presentSuccess!=previous+1)return 0;
#endif
    unsigned red=0,blue=0,pane=0;
    for(int y=y0*4;y<(y0+13)*4;y++)for(int x=x0*4;x<(x0+w)*4;x++){
        const uint8_t *c=rgba+(y*1280+x)*4;
        blue+=c[2]>c[0]+20;
        pane+=c[0]>120 && c[1]>120 && c[2]>120 && abs(c[2]-c[0])<30;
        red+=c[0]>20 && c[0]>2*c[1];
    }
    /* The scanned Mirror of Dawn has a blue steel rim around a grey pane.
     * The red stone shows its lit edges in the dark passage. */
    if((mirror?blue<250 || pane<250:red<150) ||
       !pointer_click(s,frame,x0+w/2,y0+6,left) ||
       DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=thing ||
       DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(s)!=icon ||
       !held_item_check(s,frame,rgba,graphic,270,163) ||
       !pointer_click(s,frame,112,83,M11_DM1_MOUSE_MASK_RIGHT) || !s->inventoryPanelActive ||
       !held_item_check(s,frame,rgba,graphic,112,83) ||
       !backpack_click(s,frame,slot) || s->world.party.champions[0].inventory[slot]!=thing ||
       DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=THING_NONE)return 0;
    M11_GameView_HandlePointerMove(s,219,140);
    M11_GameView_Draw(s,frame,320,200);
    int x,y,changed=0,silver=0;
    unsigned type,sub;
    if(!M11_GameView_Dm1ModernInventoryIcon(s,frame,slot,&x,&y,&type,&sub) ||
       type!=THING_TYPE_JUNK || sub!=(mirror?44u:47u) ||
       !M11_Render_ExpandEpxIndexedRGBA(frame,320,200,base,640*4) ||
       !M11_Dm1ModernProgressiveCompose(s,frame,rgba,1280*800*4))return 0;
    for(int j=4*y;j<4*y+64;j++)for(int i=4*x;i<4*x+64;i++){
        const uint8_t *c=rgba+(j*1280+i)*4;
        changed+=memcmp(c,base+(j/2*640+i/2)*4,4)!=0;
        silver+=c[0]>175 && c[1]>175 && c[2]>175;
    }
    printf("PC34 G%d blue=%u pane=%u red=%u icon%d changed=%d\n",
           graphic,blue,pane,red,icon,changed);
    if(mirror){
        /* OBJECT.C F0033, icon 134. Compare the 4x host footprint to
         * each source colour region. The cyan grip inlay used to sit
         * too high even though the overall silhouette matched. */
        enum { MASK, RIM, CYAN, PANE, GRIP, REGIONS };
        unsigned hit[REGIONS]={0},either[REGIONS]={0};
        const unsigned minimum[REGIONS]={85,46,15,79,31};
        const uint8_t *bg=rgba+4*(4*y*1280+4*x);
        for(int j=0;j<64;j++)for(int i=0;i<64;i++){
            int index=frame[(y+j/4)*320+x+i/4];
            const uint8_t *c=bg+4*(j*1280+i);
            /* Rows 10..12 carry the four cyan grip pixels.
             * The other six cyan marks belong to the rim. */
            int inlay=c[1]>c[0]+30&&c[2]>c[0]+30&&abs(c[2]-c[1])<20;
            int native[REGIONS]={index!=12,index==14,index==4,
                index==13||index==15,index==4&&j>=40};
            int model[REGIONS]={memcmp(c,bg,3)!=0,c[2]>c[1]+30,
                inlay,c[0]>120,inlay&&j>=40};
            for(int k=0;k<REGIONS;k++){
                hit[k]+=native[k]&&model[k];
                either[k]+=native[k]||model[k];
            }
        }
        for(int k=0;k<REGIONS;k++){
            printf("PC34 icon 134 region %d overlap %u/%u\n",k,hit[k],either[k]);
            if(!either[k]||100*hit[k]<minimum[k]*either[k])return 0;
        }
    }
    return changed>500 && (!mirror || silver>500);
}

/* Controlled approaches, actual mirror recruitment and F0003 handoffs.
 * DUNVIEW.C F0115:5109-5113 supplies the hit rectangles. CLIKVIEW.C
 * F0373:78-130 and F0374:131-188 handle pickup and drop. No inventory
 * or floor links are staged. */
static int flask_pickup_check(M11_GameViewState *s,uint8_t *frame,uint8_t *rgba)
{
    static uint8_t base[640*400*4],before[320*200],under[224*136],backdrop[224*136];
    static uint8_t writers[224*136],images[2][13*15*4];
    M11_Dm1FloorItemHostPresentationReceipt r[2];
    const unsigned short ids[]={0xe013,0x2004,0xa027};
    const int graphics[]={501,579,567},left=M11_DM1_MOUSE_MASK_LEFT,right=M11_DM1_MOUSE_MASK_RIGHT;
    uint64_t creatures=0,items=0;
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    s->world.party.mapX=9;s->world.party.mapY=13;s->world.party.direction=1;
    if(!source_hud_matches(s,frame)||
       !pointer_click(s,frame,112,83,left)||!s->candidateMirrorPanelActive||
       !pointer_click(s,frame,130,115,left)||s->world.party.championCount!=1||
       memcmp(s->world.party.champions[0].name,"TIGGY",5)||!source_hud_matches(s,frame))return 0;
    struct ChampionState_Compat *champ=&s->world.party.champions[0];
    for(int n=0;n<3;n++){
        int map=n==0?4:n==1?3:7,slot=CHAMPION_SLOT_BACKPACK_1+n;
        s->world.party.mapIndex=s->world.newPartyMapIndex=map;
        s->world.party.mapX=n==0?8:n==1?2:30;
        s->world.party.mapY=n==0?3:n==1?18:20;
        s->world.party.direction=n==2?2:1;
        uint8_t palette[256][3];
        if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||
           s->world.partyMapIndex!=map||s->world.newPartyMapIndex!=-1||
           !dm1_viewport_3d_build_pc34_indexed_palette_for_map(
               M11_GameView_GetDungeonPaletteIndex(s),&s->world.dungeon->maps[map],palette)||
           M11_Render_SetIndexedPaletteRgb6(palette)!=M11_RENDER_OK)return 0;
        M11_GameView_Draw(s,frame,320,200);
        unsigned w,h;
        if(!M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,
            &creatures,&items)||creatures||items!=(n==2?3u:1u)||
           !M11_GameView_CopyDm1FloorItemDrawProjectedRgba(s,0,&r[0],images[0],
               sizeof(images[0]),&w,&h)||r[0].sourceThing!=ids[n]||
           r[0].graphicsId!=graphics[n])return 0;
        /* F0372 reaches only the near half of the next square, and this
         * flask lies in the far half. Take it from its own square. */
        if(n==2){
            if(pointer_click(s,frame,r[0].destinationX+w/2,r[0].destinationY+h/2,left)&&
               DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=THING_NONE)return 0;
            s->world.party.mapY++;
            M11_GameView_Draw(s,frame,320,200);
            if(!M11_GameView_CopyDm1FloorItemDrawProjectedRgba(s,1,&r[0],rgba,
                   1280*800*4,&w,&h)||r[0].sourceThing!=ids[n])return 0;
        }
        int taken=pointer_click(s,frame,r[0].destinationX+w/2,r[0].destinationY+h/2,left);
        if(n==2)s->world.party.mapY--;
        if(!taken||
           DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=ids[n]||
           !held_item_check(s,frame,rgba,graphics[n],153,135)||
           (n==0&&(!held_item_check(s,frame,rgba,graphics[n],0,0)||
                   !held_item_check(s,frame,rgba,graphics[n],319,199)))||
           (n==2&&!held_item_check(s,frame,rgba,graphics[n],270,163))||
           !pointer_click(s,frame,112,83,right)||!s->inventoryPanelActive||
           !held_item_check(s,frame,rgba,graphics[n],112,83)||
           champ->inventory[slot]!=THING_NONE||!backpack_click(s,frame,slot)||
           champ->inventory[slot]!=ids[n]||
           DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=THING_NONE)return 0;
        int x,y,changed=0;
        unsigned type,sub;
        M11_GameView_Draw(s,frame,320,200);
        /* A bare pointer on the slot leaves the icon a model. */
        if(!M11_GameView_Dm1ModernInventoryIcon(s,frame,slot,&x,&y,&type,&sub))return 0;
        M11_GameView_HandlePointerMove(s,219,140);
        M11_GameView_Draw(s,frame,320,200);
        if(!M11_GameView_Dm1ModernInventoryIcon(s,frame,slot,&x,&y,&type,&sub)||
           type!=THING_TYPE_POTION||dm1_item_sprite_index(type,sub)!=graphics[n]||
           !M11_Render_ExpandEpxIndexedRGBA(frame,320,200,base,640*4)||
           !M11_Dm1ModernProgressiveCompose(s,frame,rgba,1280*800*4))return 0;
        for(int j=4*y;j<4*y+64;j++)for(int i=4*x;i<4*x+64;i++)
            changed+=memcmp(rgba+(j*1280+i)*4,base+(j/2*640+i/2)*4,4)!=0;
        if(changed<128||!pointer_click(s,frame,112,83,right)||s->inventoryPanelActive)return 0;
        printf("PC34 G%d pickup to slot %d changed %d samples\n",graphics[n],slot,changed);
    }
    /* Leave one red flask on map 7. Drop both long-neck flasks into
     * the same near cell, above the static floor saved here. */
    M11_GameView_Draw(s,before,320,200);
    if(!M11_Dm1ModernProgressiveComposeWithObjects(s,before,rgba,1280*800*4,
            &creatures,&items)||creatures||items!=1)return 0;
    /* F0115:4837 starts this cell at shift 0 despite the red flask in
     * the adjacent cell. G2030[0] projects both drops at 27/32 scale.
     * The second shadow overlaps at (155,138). The first shadow at
     * (155,136) is clear of both 3D silhouettes. */
    uint8_t floor[4][16];
    for(int j=0;j<4;j++)
        memcpy(floor[j],rgba+((136*4+j)*1280+155*4)*4,16);
    for(int n=0;n<2;n++){
        int slot=CHAMPION_SLOT_BACKPACK_1+n;
        if(!pointer_click(s,frame,112,83,right)||!s->inventoryPanelActive||
           !backpack_click(s,frame,slot)||champ->inventory[slot]!=THING_NONE||
           DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=ids[n]||
           !pointer_click(s,frame,112,83,right)||s->inventoryPanelActive||
           !pointer_click(s,frame,120,133,left)||
           DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=THING_NONE)return 0;
    }
    M11_GameView_Draw(s,frame,320,200);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    int previous=presentSuccess;
#endif
    if(!M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,
            &creatures,&items)||creatures||items!=7||
       !M11_GameView_CopyDm1ModernProgressiveItemOwners(s,writers,sizeof(writers))||
       M11_GameView_RestoreDm1ModernItemBackground(s,5,backdrop,under,sizeof(under))||
       !M11_GameView_RestoreDm1ModernItemBackground(s,items,backdrop,under,sizeof(under)))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")&&presentSuccess!=previous+1)return 0;
#endif
    for(int n=0;n<2;n++){
        unsigned w,h;
        if(!M11_GameView_CopyDm1FloorItemDrawProjectedRgba(s,1+n,&r[n],images[n],
             sizeof(images[n]),&w,&h)||w!=13||h!=15||r[n].sourceScaleUnits!=27||
           r[n].graphicsId!=graphics[n]||r[n].destinationX!=145-2*n||r[n].destinationY!=131+n||
           (r[n].sourceThing&0x3fff)!=(ids[n]&0x3fff))return 0;
    }
    unsigned overlap=0,shadows=0;
    int difference=0;
    for(int y=0;y<15;y++)for(int x=0;x<13;x++){
        int px=r[1].destinationX+x,py=r[1].destinationY+y;
        int u=px-r[0].destinationX,v=py-r[0].destinationY;
        if(u<0||u>=13||v<0||v>=15||!images[0][(13*v+u)*4+3]||
           !images[1][(13*y+x)*4+3])continue;
        int at=(py-33)*224+px;
        if(writers[at]!=3||backdrop[at]!=2||under[at]!=before[py*320+px])return 0;
        overlap++;
        if(x>=10)shadows++;
    }
    if(writers[(138-33)*224+155]!=3||writers[(136-33)*224+155]!=2||
       backdrop[(136-33)*224+155]!=2||under[(136-33)*224+155]!=before[136*320+155])return 0;
    for(int j=0;j<4;j++)for(int i=0;i<16;i++)
        difference+=abs(rgba[((136*4+j)*1280+155*4)*4+i]-floor[j][i]);
    /* G579 lies in front of the blue G501 body at this source texel.
     * Its opaque gray finish alone has nearly equal channels here. */
    if(writers[(139-33)*224+147]!=3)return 0;
    /* The receiver behind the glass must dim with the room. Keep
     * the fixed-light transmission test as an independent control. */
    unsigned faint=0;
    for(int y=139*4;y<140*4;y++)for(int x=147*4;x<148*4;x++){
        const uint8_t *sample=rgba+(y*1280+x)*4;
        if(sample[2]<32 && sample[2]>sample[1]+2 && sample[2]>sample[0]+2)faint++;
    }
    if(faint<12 || !fixed_room_light(1) ||
       !M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,
            &creatures,&items)||creatures||items!=7||!fixed_room_light(0))return 0;
    unsigned blue=0;
    for(int y=139*4;y<140*4;y++)for(int x=147*4;x<148*4;x++){
        const uint8_t *sample=rgba+(y*1280+x)*4;
        if(sample[2]>sample[1]+28 && sample[2]>sample[0]+28)blue++;
    }
    if(blue<12)return 0;
    printf("PC34 flask overlap %u, shadows %u, 4x4 floor difference %d\n",
           overlap,shadows,difference);
    return overlap==47 && shadows==6 && difference<=48;
}

/* Synthetic placement, original PC34 data. There is no G499 alcove on
 * the sampled route. Move a real chest in this disposable session and
 * invoke the F0121/F0124 alcove pass (DUNVIEW.C F0115:4932-5078). */
extern int M11_GameView_TestDrawDm1AlcoveChest(M11_GameViewState *,
    uint8_t *,uint16_t,int,int,int);

static int synthetic_alcove_check(M11_GameViewState *s,uint8_t *frame,uint8_t *rgba)
{
    static uint8_t before[320*200],base[1280*800*4],sprite[43*27*4];
    static uint8_t wall[224*136],writers[224*136],restored[224*136],indices[224*136];
    uint8_t palette6[256][3],palette[256][3];
    unsigned w,h,owned=0,changed=0;
    uint64_t creatures=0,items=0;
    int sample=-1;
    M11_Dm1FloorItemHostPresentationReceipt r;
    const struct DungeonMapDesc_Compat *map=&s->world.dungeon->maps[1];
    const uint16_t chest=0x640a; /* 0x240a turned to face a westbound party. */
    if(!F0515_DUNGEON_UnlinkThingFromList_Compat(s->world.dungeon,s->world.things,
           0x240a,THING_ENDOFLIST,1,27,29)||
       !F0514_DUNGEON_LinkThingToList_Compat(s->world.dungeon,s->world.things,
           chest,THING_ENDOFLIST,1,2,29))return 0;
    uint8_t *tile=&s->world.dungeon->tiles[1].squareData[2*map->height+29];
    *tile=(*tile&31u)|(DUNGEON_ELEMENT_WALL<<5);
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    s->world.party.mapIndex=s->world.newPartyMapIndex=1;
    s->world.party.mapX=3;s->world.party.mapY=29;s->world.party.direction=3;
    if(!dm1_viewport_3d_build_pc34_indexed_palette_for_map(
           M11_GameView_GetDungeonPaletteIndex(s),map,palette6)||
       M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK||
       !M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
    M11_GameView_Draw(s,frame,320,200);
    memcpy(before,frame,sizeof(before));
    /* A wall Thing alone must never authorize the mesh. */
    if(!M11_GameView_CopyDm1ModernProgressiveOwnership(s,wall,sizeof(wall))||
       !M11_Dm1ModernProgressiveComposeWithObjects(s,frame,base,sizeof(base),&creatures,&items)||
       creatures||items||M11_GameView_TestDrawDm1AlcoveChest(s,frame,chest,2,29,1)!=1||
       !M11_GameView_CopyDm1FloorItemDrawProjectedRgba(s,0,&r,sprite,sizeof(sprite),&w,&h)||
       !r.valid||r.floorItemLane||r.graphicsId!=499||r.sourceThing!=chest||r.sourceCell!=1||
       r.sourceMapIndex!=1||r.sourceMapX!=2||r.sourceMapY!=29||r.sourceZone!=2554||
       r.destinationX!=96||r.destinationY!=95||w!=43||h!=27||
       !M11_GameView_CopyDm1ModernProgressiveItemOwners(s,writers,sizeof(writers))||
       !M11_GameView_RestoreDm1ModernItemBackground(s,1,restored,indices,sizeof(indices)))return 0;
    for(int y=0;y<136;y++)for(int x=0;x<224;x++){
        int at=y*224+x,pos=(y+33)*320+x,u=x-r.destinationX,v=y+33-r.destinationY;
        int opaque=u>=0&&u<43&&v>=0&&v<27&&sprite[(v*43+u)*4+3]==255;
        if(writers[at]!=opaque)return 0;
        if(!opaque){
            if(frame[pos]!=before[pos])return 0;
            continue;
        }
        /* The fixture draws after the normal viewport palette bank pass. */
        frame[pos]=0x10u|(frame[pos]&15u);
        if(memcmp(palette[frame[pos]],sprite+(v*43+u)*4,3)||
           restored[at]!=wall[at]||indices[at]!=before[pos])return 0;
        sample=pos;
        owned++;
    }
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    int previous=presentSuccess,renders=renderCalls;
#endif
    if(owned!=1061||!M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,sizeof(base),
           &creatures,&items)||creatures||items!=1)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")&&
       (presentSuccess!=previous+1||renderCalls!=renders+1||observedChestMeshes!=1))return 0;
#endif
    for(int y=0;y<136;y++)for(int x=0;x<224;x++)if(writers[y*224+x]){
        int pos=(((y+33)*4+2)*1280+4*x+2)*4;
        changed+=memcmp(rgba+pos,base+pos,3)!=0;
    }
    printf("PC34 synthetic alcove G499 zone=%d owned=%u changed=%u\n",r.sourceZone,owned,changed);
    /* A later source writer invalidates the entire mesh binding. */
    uint8_t saved=frame[sample];
    frame[sample]=saved==16?31:16;
    if(changed<700||!M11_Dm1ModernProgressiveComposeWithObjects(
        s,frame,rgba,sizeof(base),&creatures,&items)||creatures||items)return 0;
    frame[sample]=saved;
    /* Even an intact blit is insufficient after the Thing leaves this wall. */
    return F0515_DUNGEON_UnlinkThingFromList_Compat(s->world.dungeon,s->world.things,
        chest,THING_ENDOFLIST,1,2,29)&&M11_Dm1ModernProgressiveComposeWithObjects(
        s,frame,rgba,sizeof(base),&creatures,&items)&&!items&&!creatures;
}

static int footwear_pose(M11_GameViewState *s,int map,int x,int y,int direction)
{
    uint8_t palette[256][3];
    s->world.party.mapX=x;s->world.party.mapY=y;s->world.party.direction=direction;
    if(map){
        s->world.party.mapIndex=s->world.newPartyMapIndex=map;
        if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||
           s->world.partyMapIndex!=map||s->world.newPartyMapIndex!=-1)return 0;
    }
    return dm1_viewport_3d_build_pc34_indexed_palette_for_map(
        M11_GameView_GetDungeonPaletteIndex(s),&s->world.dungeon->maps[map],palette)&&
        M11_Render_SetIndexedPaletteRgb6(palette)==M11_RENDER_OK;
}

/* ELIJA wears the ordinary Robe (Legs). The Fine Robe (Legs) is
 * under its matching body on map 2. Use controlled camera positions
 * and native pickups, then drop each garment on the clear Hall floor. */
static int robe_skirt_check(M11_GameViewState *s,uint8_t *frame,uint8_t *rgba,int side,int fine)
{
    const int left=M11_DM1_MOUSE_MASK_LEFT,right=M11_DM1_MOUSE_MASK_RIGHT;
    const unsigned short skirt=fine?0x9872:0x5809;
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    if(!footwear_pose(s,0,9,7,3)||!pointer_click(s,frame,112,83,left)||!s->candidateMirrorPanelActive||
       !pointer_click(s,frame,130,115,left)||s->world.party.championCount!=1)return 0;
    if(fine){
        if(!footwear_pose(s,2,0,10,1))return 0;
        M11_GameView_Draw(s,frame,320,200);
        uint64_t creatures=0,items=0;
        /* Both parts occupy cell 2. Keep the pile on F0115 until the
         * overlapping upper garment has been lifted. */
        if(M11_GameView_GetDm1FloorItemDrawCount()!=2||
           !M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,1280*800*4,&creatures,&items)||
           creatures||items||!pointer_click(s,frame,155,156,left)||
           DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=0x9871||
           !pointer_click(s,frame,112,83,right)||!backpack_click(s,frame,CHAMPION_SLOT_BACKPACK_6)||
           !pointer_click(s,frame,112,83,right)||!pointer_click(s,frame,155,156,left))return 0;
        s->world.party.mapIndex=s->world.newPartyMapIndex=0;
        s->world.party.mapX=14;s->world.party.mapY=3;s->world.party.direction=2;
        if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||
           s->world.partyMapIndex!=0||s->world.newPartyMapIndex!=-1)return 0;
    }else if(s->world.party.champions[0].inventory[CHAMPION_SLOT_LEGS]!=skirt||
             !pointer_click(s,frame,112,83,right)||!backpack_click(s,frame,CHAMPION_SLOT_LEGS)||
             !pointer_click(s,frame,112,83,right))return 0;
    if(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=skirt||
       dm1_v1_dungeon_get_object_icon_index_pc34(s->world.things,skirt,2)!=(fine?84:83))return 0;
    return footwear_pose(s,0,14,3,2)&&garment_drop_check(s,frame,rgba,side,523,
           (skirt&0x3fff)|(side?0xc000:0x8000),fine?8:6);
}

/* Use native commands to recruit the wearer and remove each garment
 * with its original slot and inventory icon, then position the
 * camera on the same Hall floor as the other garment checks. */
static int mirror_garment_check(M11_GameViewState *s,const char *archive,uint8_t *frame,uint8_t *rgba,int side)
{
    static const struct {
        int x,y,dir,slot,sub,icon,graphic;
        unsigned short thing;
    } cases[]={
        {11,15,2,CHAMPION_SLOT_LEGS,17,88,522,0x181e},   /* STAMM, Leather Pants */
        {7,9,0,CHAMPION_SLOT_LEGS,2,82,522,0x9801},      /* HALK, Barbarian Hide */
        {7,16,2,CHAMPION_SLOT_LEGS,2,82,522,0x1805},     /* AZIZI, Barbarian Hide */
        {16,17,0,CHAMPION_SLOT_TORSO,1,81,522,0x9876},   /* GOTHMOG, Cloak of Night */
        {9,13,1,CHAMPION_SLOT_TORSO,9,69,568,0xd816},    /* TIGGY, Kirtle */
        {14,3,0,CHAMPION_SLOT_LEGS,12,86,568,0x9826},    /* CHANI, Gunna */
        {11,10,2,CHAMPION_SLOT_LEGS,19,89,568,0x181a},   /* GANDO, Blue Pants */
        {11,15,2,CHAMPION_SLOT_TORSO,20,73,568,0x181d},  /* STAMM, Tunic */
        {10,4,0,CHAMPION_SLOT_TORSO,21,74,523,0x9810},   /* IAIDO, Ghi */
        {10,4,0,CHAMPION_SLOT_LEGS,22,90,523,0x9811},    /* IAIDO, Ghi Trousers */
        {9,9,2,CHAMPION_SLOT_TORSO,13,71,506,0x180e},    /* SYRA, Elven Doublet */
        {12,9,0,CHAMPION_SLOT_TORSO,13,71,506,0x9820},   /* LINFLAS, Elven Doublet */
        {12,9,0,CHAMPION_SLOT_LEGS,14,87,506,0x9821},    /* LINFLAS, Elven Huke */
        {9,9,2,CHAMPION_SLOT_LEGS,11,85,523,0x180f},     /* SYRA, Tabard */
        {7,13,2,CHAMPION_SLOT_LEGS,11,85,523,0x1803}     /* WU TSE, Tabard */
    };
    const int left=M11_DM1_MOUSE_MASK_LEFT,right=M11_DM1_MOUSE_MASK_RIGHT;
    for(unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);i++){
        const unsigned short thing=cases[i].thing;
        M11_GameView_Shutdown(s);
        M11_GameView_Init(s);
        if(!M11_GameView_StartDm1(s,archive))return 0;
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        if(!footwear_pose(s,0,cases[i].x,cases[i].y,cases[i].dir)||
           !pointer_click(s,frame,112,83,left)||!s->candidateMirrorPanelActive||
           !pointer_click(s,frame,130,115,left)||s->world.party.championCount!=1||
           s->world.party.champions[0].inventory[cases[i].slot]!=thing||
           dm1_v1_dungeon_get_object_icon_index_pc34(s->world.things,thing,cases[i].dir)!=cases[i].icon||
           !pointer_click(s,frame,112,83,right)||!s->inventoryPanelActive||
           !backpack_click(s,frame,cases[i].slot)||
           DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=thing||
           !pointer_click(s,frame,112,83,right)||s->inventoryPanelActive||
           !footwear_pose(s,0,14,3,2)||!garment_drop_check(s,frame,rgba,side,cases[i].graphic,
               (thing&0x3fff)|(side?0xc000:0x8000),cases[i].sub))return 0;
    }
    return 1;
}

/* Controlled approaches, genuine PC34 Things. TIGGY, GANDO, STAMM and
 * LINFLAS start with four pairs. Pick up the speed boots on map 11.
 * F0373/F0374 (CLIKVIEW.C:78-188) own every handoff and drop. */
static int footwear_check(M11_GameViewState *s,const char *archive,uint8_t *frame,uint8_t *rgba)
{
    static const struct {
        int x,y,dir,sub,icon,graphic;
        uint16_t thing;
    } pairs[]={{9,13,1,3,112,554,0xd817},{11,10,2,4,114,507,0x181b},
               {11,15,2,18,113,528,0x181f},{12,9,0,15,119,556,0x9822},
               {9,13,1,56,194,580,0x183a}};
    static uint8_t base[1280*800*4],sprite[74*28*4],writers[224*136];
    const int left=M11_DM1_MOUSE_MASK_LEFT,right=M11_DM1_MOUSE_MASK_RIGHT,feet=CHAMPION_SLOT_FEET;
    for(unsigned n=0;n<sizeof(pairs)/sizeof(pairs[0]);n++){
        M11_GameView_Shutdown(s);
        M11_GameView_Init(s);
        if(!M11_GameView_StartDm1(s,archive))return 0;
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        if(!footwear_pose(s,0,pairs[n].x,pairs[n].y,pairs[n].dir)||
           !pointer_click(s,frame,112,83,left)||!s->candidateMirrorPanelActive||
           !pointer_click(s,frame,130,115,left)||s->world.party.championCount!=1||
           !pointer_click(s,frame,112,83,right)||!s->inventoryPanelActive)return 0;
        const uint16_t thing=pairs[n].thing;
        if(pairs[n].graphic==580){
            if(!backpack_click(s,frame,feet)||!backpack_click(s,frame,CHAMPION_SLOT_BACKPACK_1)||
               !pointer_click(s,frame,112,83,right)||s->inventoryPanelActive||
               !footwear_pose(s,11,24,13,2)||!pointer_click(s,frame,152,130,left)||
               DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=thing||
               !pointer_click(s,frame,112,83,right)||!s->inventoryPanelActive||
               !backpack_click(s,frame,feet))return 0;
        }
        int x,y,iconChanged=0;
        unsigned type,sub;
        M11_GameView_HandlePointerMove(s,219,140);
        M11_GameView_Draw(s,frame,320,200);
        if(s->world.party.champions[0].inventory[feet]!=thing||
           dm1_v1_dungeon_get_object_icon_index_pc34(s->world.things,thing,
               s->world.party.direction)!=pairs[n].icon||
           !M11_GameView_Dm1ModernInventoryIcon(s,frame,feet,&x,&y,&type,&sub)||
           type!=THING_TYPE_ARMOUR||sub!=(unsigned)pairs[n].sub||
           !M11_Render_ExpandEpxIndexedRGBA(frame,320,200,base,640*4)||
           !M11_Dm1ModernProgressiveCompose(s,frame,rgba,sizeof(base)))return 0;
        for(int j=y*4;j<y*4+64;j++)for(int i=x*4;i<x*4+64;i++)
            iconChanged+=memcmp(rgba+(j*1280+i)*4,base+(j/2*640+i/2)*4,4)!=0;
        if(iconChanged<128||!backpack_click(s,frame,feet)||
           DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=thing||
           !pointer_click(s,frame,112,83,right)||s->inventoryPanelActive||
           !footwear_pose(s,7,30,20,2))return 0;
        /* Leave the two real red flasks where they are. Compare this
         * exact floor before and after the third F0115 write. */
        uint64_t creatures=0,items=0;
        M11_GameView_Draw(s,frame,320,200);
        if(!M11_Dm1ModernProgressiveComposeWithObjects(s,frame,base,sizeof(base),&creatures,&items)||
           creatures||items!=3||!pointer_click(s,frame,120,133,left)||
           DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=THING_NONE)return 0;
        M11_GameView_Draw(s,frame,320,200);
        M11_Dm1FloorItemHostPresentationReceipt r;
        unsigned w,h,owned=0,changed=0;
        if(!M11_GameView_CopyDm1FloorItemDrawProjectedRgba(s,2,&r,sprite,sizeof(sprite),&w,&h)||
           !r.valid||!r.floorItemLane||r.graphicsId!=pairs[n].graphic||
           (r.sourceThing&0x3fffu)!=(thing&0x3fffu)||
           !M11_GameView_CopyDm1ModernProgressiveItemOwners(s,writers,sizeof(writers)))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int previous=presentSuccess;
#endif
        if(!M11_Dm1ModernProgressiveComposeWithObjects(s,frame,rgba,sizeof(base),&creatures,&items)||
           creatures||items!=7)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")&&
           (presentSuccess!=previous+1||observedArmourSubtype!=pairs[n].sub||
            observedArmourMirror!=!!r.sourceMirrored))return 0;
#endif
        for(int j=0;j<136;j++)for(int i=0;i<224;i++){
            int u=i-r.destinationX,v=j+33-r.destinationY;
            int painted=(unsigned)u<w&&(unsigned)v<h&&sprite[(v*w+u)*4+3];
            if((writers[j*224+i]==3)!=painted)return 0;
            if(!painted)continue;
            int at=(((j+33)*4+2)*1280+4*i+2)*4;
            owned++;
            changed+=memcmp(rgba+at,base+at,3)!=0;
        }
        printf("PC34 footwear G%d icon=%d owned=%u changed=%u mirror=%d\n",
               r.graphicsId,iconChanged,owned,changed,r.sourceMirrored);
        if(owned<200||changed<100)return 0;
    }
    return 1;
}

/* The G580 pair is the sole Thing on (24,14). Remove it for a reference
 * draw, then require an exact indexed round trip. The original owner page
 * must remain in force even where the 3D pair exposes fresh floor. */
static int oitu_boot_check(M11_GameViewState *s,const uint8_t *indexed,
    const uint8_t *rgba,const uint8_t *writers,uint64_t creatures,uint64_t items,
    int row,int mirror)
{
    static const unsigned ordinal[2][2]={{0,1},{0,0}};
    static const int remap[2][2]={{0,1},{1,2}};
    static const unsigned visible[2][2]={{330,353},{216,166}};
    static uint8_t floor[320*200],restored[320*200],owner[224*136],indices[224*136];
    static uint8_t pixels[48*28*4];
    unsigned slot=ordinal[row-1][mirror],w,h,count=0;
    int distant=remap[row-1][mirror]==2;
    unsigned gold=0,bright=0,grey=0;
    M11_Dm1FloorItemHostPresentationReceipt r;
    if(!M11_GameView_CopyDm1FloorItemDrawProjectedRgba(s,slot,&r,pixels,sizeof(pixels),&w,&h) ||
       r.sourcePaletteIndex!=remap[row-1][mirror] ||
       (distant && (r.sourceScaleUnits!=14 || M11_GameView_GetDungeonPaletteIndex(s)!=5)) ||
       r.graphicsId!=580 || r.sourceThing!=0x183a || r.sourceMirrored ||
       r.destinationX<0 || r.destinationY<33 || r.destinationY+(int)h>169 ||
       (r.destinationX+(int)w>224)!=(row==1 && !mirror))return 0;
    if(!M11_GameView_CopyDm1ModernProgressiveOwnership(s,owner,sizeof(owner)) ||
       !M11_GameView_RestoreDm1ModernCreatureBackground(s,creatures,items,
           owner,indices,sizeof(owner)) ||
       F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,
           11,24,14)!=r.sourceThing ||
       F0512_DUNGEON_GetThingNext_Compat(s->world.things,r.sourceThing)!=THING_ENDOFLIST ||
       !F0515_DUNGEON_UnlinkThingFromList_Compat(s->world.dungeon,s->world.things,
           r.sourceThing,THING_ENDOFLIST,11,24,14))return 0;
    M11_GameView_Draw(s,floor,320,200);
    if(!F0514_DUNGEON_LinkThingToList_Compat(s->world.dungeon,s->world.things,
           r.sourceThing,THING_ENDOFLIST,11,24,14))return 0;
    M11_GameView_Draw(s,restored,320,200);
    if(memcmp(indexed,restored,sizeof(restored)))return 0;
    /* In both G580 and its floor mesh the toes point right of the cuffs.
     * In D3, G0213 maps white index 15 to grey 13, which is black
     * at LIGHT5. Track the remaining cool reflections in that view. */
    unsigned sum[2][2]={{0}},samples[2][2]={{0}};
    for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w && r.destinationX+x<224;x++){
        unsigned px=r.destinationX+x,py=r.destinationY+y,at=(py-33)*224+px;
        int upper=100*y<42*h,lower=100*y>67*h;
        if(writers[at]==slot+1){
            if(!pixels[(y*w+x)*4+3] || owner[at]!=2 || indices[at]!=floor[py*320+px])return 0;
            count++;
            if(distant && indexed[py*320+px]==29)grey++;
            if((upper || lower) && indexed[py*320+px]!=16){
                samples[0][lower]++;sum[0][lower]+=x;
            }
        }
        /* At (22,13) the D0 wall covers the right edge of G580. */
        int wall=row==2 && !mirror && px>=191;
        if(wall && owner[at]!=1)return 0;
        if(!upper && !lower && !wall)continue;
        for(unsigned j=0;j<4;j++)for(unsigned i=0;i<4;i++){
            const uint8_t *c=rgba+(((py*4+j)*1280+px*4+i)*4);
            int silver=c[0]>=124 && c[2]>=92;
            if(distant){
                bright+=silver;
                gold+=c[0]>110 && c[0]>2*c[2];
            }
            /* The cuffs have an orange trim, the toes are pale. */
            int trim=c[0]>=110 && 5*c[2]<3*c[0];
            if(distant?(c[2]>20 && c[0]<c[2]):upper?trim:silver){
                if(wall)return 0;
                samples[1][lower]++;sum[1][lower]+=x;
            }
        }
    }
    if(distant && (grey!=81 || gold<70 || bright>40))return 0;
    for(int k=0;k<2;k++)
        if(samples[k][0]<20 || samples[k][1]<20 ||
           sum[k][1]*samples[k][0]<=sum[k][0]*samples[k][1])return 0;
    /* Where it is present, G551 shares a square with the Oitu.
     * Check its surviving writes without disturbing the Thing order. */
    if((items & 2u) && slot!=1){
        unsigned helmet=0;
        if(!M11_GameView_CopyDm1FloorItemDrawProjectedRgba(s,1,&r,pixels,sizeof(pixels),&w,&h) ||
           r.graphicsId!=551 || r.sourceThing!=0x1870)return 0;
        for(unsigned i=0;i<224*136;i++)if(writers[i]==2){
            if(!owner[i])return 0;
            helmet++;
        }
        if(helmet!=(mirror?16u:325u))return 0;
    }
    printf("PC34 G580 recovered %u floor samples at x=%d\n",count,s->world.party.mapX);
    return count==visible[row-1][mirror];
}

#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
/* Exercise the actual game presenter, including SDL readback of both
 * margins. The empty PC34 corridor is controlled, not a campaign route. */
static int runtime_wide_display_check(M11_GameViewState *view,uint8_t palette6[256][3])
{
    static const int sizes[][2]={{3840,2160},{2560,1080},{3840,1080},
                                 {5120,1440},{7680,2160}};
    int oldW=view->presentationWidth,oldH=view->presentationHeight,ok=0;
    view->presentationWidth=1280;view->presentationHeight=800;
    view->world.party.mapIndex=view->world.newPartyMapIndex=0;
    view->world.party.mapX=0;view->world.party.mapY=5;view->world.party.direction=2;
    dm1_modern_backend_register_present_only(render_present_only,&adapter);
    dm1_modern_backend_register_materials(render_gpu,&adapter);
    dm1_modern_backend_register_present(present_gpu,&adapter);
    dm1_modern_backend_register_lateral(lateral_gpu,&lateralAdapter);
    for(unsigned i=0;i<sizeof(sizes)/sizeof(sizes[0]);i++){
        int w=sizes[i][0],h=sizes[i][1],before=presentSuccess;
        if(M11_Render_Init(w,h,M11_SCALE_FIT)!=M11_RENDER_OK ||
           M11_Render_SetDisplayAspectMode(M11_DISPLAY_ASPECT_32_9)!=M11_RENDER_OK ||
           M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK)goto done;
        M11_GameView_Draw(view,M11_Render_GetFramebuffer(),320,200);
        if(!M11_MainLoop_TestPresentDm1ModernGameFrame(view,160,100) ||
           presentSuccess!=before+1)goto done;
        for(int edge=0;edge<2;edge++){
            SDL_Rect rect={edge?w-3:2,h/2,1,1};
            SDL_Surface *surface=SDL_RenderReadPixels(M11_Render_GetRenderer(),&rect);
            uint8_t r=0,g=0,b=0,a=0;
            int visible=surface && SDL_ReadSurfacePixel(surface,0,0,&r,&g,&b,&a) &&
                (r || g || b);
            if(surface)SDL_DestroySurface(surface);
            if(!visible)goto done;
        }
        M11_Render_Shutdown();
        dm1_modern_gl_adapter_destroy(&adapter);
        dm1_modern_gl_adapter_destroy(&lateralAdapter);
    }
    ok=1;
done:
    dm1_modern_backend_register_present_only(NULL,NULL);
    dm1_modern_backend_register_materials(NULL,NULL);
    dm1_modern_backend_register_present(NULL,NULL);
    dm1_modern_gl_adapter_destroy(&adapter);
    dm1_modern_gl_adapter_destroy(&lateralAdapter);
    M11_Render_Shutdown();
    view->presentationWidth=oldW;view->presentationHeight=oldH;
    return ok;
}
#endif

/* Use a controlled subtype in the original Rabbit's Foot slot. F0115
 * must still use each PC34 bitmap and the same C2500 square owner. */
static int shared_floor_check(M11_GameViewState *s,const char *archive,
                              uint8_t *indexed,uint8_t *rgba)
{
    static const int rows[][5]={{4,146,539,48,14},{5,147,540,80,20},
        {52,198,540,80,20},{48,139,574,15,9},{49,192,576,15,8}};
    if(!creature_approach(s,archive,indexed,2,24,3,2))return 0;
    unsigned short thing=0xa8b5;
    unsigned i=THING_GET_INDEX(thing);
    struct DungeonThings_Compat *t=s->world.things;
    if(i>=(unsigned)t->junkCount||t->junks[i].type!=46)return 0;
    uint8_t *raw=t->rawThingData[THING_TYPE_JUNK]+i*s_thingDataByteCount[THING_TYPE_JUNK];
    uint8_t saved=raw[2];
    for(unsigned n=0;n<sizeof(rows)/sizeof(rows[0]);n++){
        int sub=rows[n][0];
        t->junks[i].type=sub;
        raw[2]=(saved&0x80u)|sub;
        M11_GameView_Draw(s,indexed,320,200);
        M11_Dm1FloorItemHostPresentationReceipt r={0};
        M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
        if(!r.valid||r.sourceThing!=thing||r.graphicsId!=rows[n][2]||
           r.sourceZone!=2500||r.sourceZoneRow!=8||
           r.assetWidth!=rows[n][3]||r.assetHeight!=rows[n][4]||
           dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=rows[n][1]||
           !!dm1_modern_item_import_checked(THING_TYPE_JUNK,sub)!=(sub==48))return 0;
        uint64_t creatures=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
        checkFloorObject=&r;
#endif
        int ok=M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&creatures,&items);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        checkFloorObject=NULL;
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")&&presentSuccess!=before+1)return 0;
#endif
        if(!ok||creatures||items!=1)return 0;
        raw[2]=sub==5?52:5;
        unsigned ty,st;
        if(dm1_modern_item_identity(t,thing,r.graphicsId,&ty,&st))return 0;
    }
    t->junks[i].type=46;
    raw[2]=saved;
    return 1;
}

/* Place each loose gem in the same slot. Pixels that change between two
 * stones belong to the gem, both in the native frame and at 4x. The grey
 * source shadow is the same for all three and stays out of the mask. */
static int gem_floor_check(M11_GameViewState *s,const char *archive,
                           uint8_t *indexed,uint8_t *rgba)
{
    static const int views[2][3]={{24,3,2},{24,5,0}};
    static uint8_t native[2][320*200];
    static uint8_t crop[2][64*64*3];
    for(int v=0;v<2;v++){
        if(!creature_approach(s,archive,indexed,2,views[v][0],views[v][1],views[v][2]))return 0;
        unsigned short thing=0xa8b5;
        unsigned i=THING_GET_INDEX(thing);
        struct DungeonThings_Compat *t=s->world.things;
        if(i>=(unsigned)t->junkCount||t->junks[i].type!=46)return 0;
        uint8_t *raw=t->rawThingData[THING_TYPE_JUNK]+i*s_thingDataByteCount[THING_TYPE_JUNK];
        uint8_t saved=raw[2];
        /* Both cuts are almost black in the unlit corridor. */
        if(!fixed_room_light(1))return 0;
        M11_Dm1FloorItemHostPresentationReceipt r={0};
        for(int n=2;n>=0;n--){
            t->junks[i].type=26+n;
            raw[2]=(saved&0x80u)|(26+n);
            M11_GameView_Draw(s,indexed,320,200);
            M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
            uint64_t creatures=0,items=0;
            if(!r.valid||r.sourceThing!=thing||r.graphicsId!=(n?558+n:502)||
               r.sourceZone!=2500||r.assetWidth!=11||r.assetHeight!=8||
               r.destinationW>12||r.destinationH>12||
               !M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&creatures,&items)||
               creatures||items!=1)return 0;
            if(n>1)continue;
            memcpy(native[n],indexed,sizeof(native[n]));
            for(int y=0;y<64;y++)for(int x=0;x<64;x++)
                memcpy(crop[n]+3*(y*64+x),
                    rgba+4*((r.destinationY*4-8+y)*1280+r.destinationX*4-8+x),3);
        }
        if(!fixed_room_light(0))return 0;
        unsigned hit=0,either=0;
        for(int y=0;y<64;y++)for(int x=0;x<64;x++){
            int at=(r.destinationY-2+y/4)*320+r.destinationX-2+x/4;
            int source=native[0][at]!=native[1][at];
            int mesh=memcmp(crop[0]+3*(y*64+x),crop[1]+3*(y*64+x),3)!=0;
            hit+=source&&mesh;
            either+=source||mesh;
        }
        t->junks[i].type=46;
        raw[2]=saved;
        printf("PC34 floor gem view %d mask %u/%u\n",v,hit,either);
        /* The earlier compact cut reached 64% and 66%. */
        if(!either||100*hit<70*either)return 0;
    }
    return 1;
}

/* DUNVIEW.C F0115 at C2500. Lay each weapon on the same verified floor
 * square in turn. The mesh must cover the opaque source pixels that are
 * not black, and stay close to the image. Black is mostly cast shadow. */
static int weapon_floor_check(M11_GameViewState *s,const char *archive,
                              uint8_t *indexed,uint8_t *rgba)
{
    static const int views[2][3]={{24,3,2},{24,5,0}};
    static uint8_t bare[1280*800*4],sprite[224*136*4];
    for(int v=0;v<2;v++){
        if(!creature_approach(s,archive,indexed,2,views[v][0],views[v][1],views[v][2]))return 0;
        struct DungeonThings_Compat *t=s->world.things;
        unsigned short *first=t->squareFirstThings;
        int at=-1;
        for(int i=0;i<t->squareFirstThingCount&&at<0;i++)if(first[i]==0xa8b5)at=i;
        if(at<0||t->weaponCount<1)return 0;
        uint8_t *raw=t->rawThingData[THING_TYPE_WEAPON],saved[2]={raw[0],raw[1]};
        struct DungeonWeapon_Compat weapon=t->weapons[0];
        uint8_t type=raw[2];
        first[at]=THING_ENDOFLIST;
        M11_GameView_Draw(s,indexed,320,200);
        uint64_t creatures=0,items=0;
        if(!M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,bare,1280*800*4,&creatures,&items))return 0;
        first[at]=(unsigned short)((0xa8b5&0xc000)|(THING_TYPE_WEAPON<<10));
        t->weapons[0].next=THING_ENDOFLIST;raw[0]=0xfe;raw[1]=0xff;
        unsigned models=0,low=100;
        for(int n=0;n<46;n++){
            t->weapons[0].type=(unsigned char)n;raw[2]=(uint8_t)((type&0x80)|n);
            M11_GameView_Draw(s,indexed,320,200);
            creatures=items=0;
            M11_Dm1FloorItemHostPresentationReceipt r;
            unsigned w,h;
            if(M11_GameView_GetDm1FloorItemDrawCount()!=1||
               !M11_GameView_CopyDm1FloorItemDrawProjectedRgba(s,0,&r,sprite,sizeof(sprite),&w,&h)||
               r.graphicsId!=(int)dm1_modern_weapon_graphic((unsigned)n)||
               !M11_Dm1ModernProgressiveComposeWithObjects(s,indexed,rgba,1280*800*4,&creatures,&items)||
               creatures)return 0;
            if(items!=1)return 0;
            models++;
            unsigned colored=0,covered=0,ink=0,opaque=0;
            for(unsigned k=0;k<w*h;k++)if(sprite[4*k+3]){
                opaque++;
                ink+=(sprite[4*k]|sprite[4*k+1]|sprite[4*k+2])!=0;
            }
            /* Dark levels turn brown to black. The Flamitt has nothing else
             * left at this size and the Crossbow only its string. */
            int all=4*ink<opaque;
            for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
                const uint8_t *c=sprite+4*(y*w+x);
                if(!c[3]||(!all&&!(c[0]|c[1]|c[2])))continue;
                for(int j=0;j<4;j++)for(int i=0;i<4;i++){
                    size_t p=4u*((size_t)((r.destinationY+y)*4+j)*1280+(r.destinationX+x)*4+i);
                    int change=0;
                    for(int k=0;k<3;k++)change+=abs(rgba[p+k]-bare[p+k]);
                    colored++;covered+=change>4;
                }
            }
            if(n==35||n==36){
                /* The wands' only opaque row falls between the scaled rows,
                 * so the original shows nothing. The model must still show. */
                if(opaque)return 0;
                for(unsigned y=0;y<4*h;y++)for(unsigned x=0;x<4*w;x++){
                    size_t p=4u*((size_t)(r.destinationY*4+y)*1280+r.destinationX*4+x);
                    int change=0;
                    for(int k=0;k<3;k++)change+=abs(rgba[p+k]-bare[p+k]);
                    covered+=change>12;
                }
                printf("PC34 wand %d view %d pixels=%u\n",n,v,covered);
                if(covered<2*w)return 0;
                continue;
            }
            if(!colored)return 0;
            unsigned part=100*covered/colored;
            if(part<low)low=part;
            if(part<20){printf("PC34 weapon %d view %d covers %u%%\n",n,v,part);return 0;}
        }
        t->weapons[0]=weapon;raw[0]=saved[0];raw[1]=saved[1];raw[2]=type;
        first[at]=0xa8b5;
        printf("PC34 floor weapon view %d models=%u lowest cover=%u%%\n",v,models,low);
    }
    return 1;
}

/* Map 1 at (7,5) facing east shows an Arrow, a Dagger, a key and a Torch.
 * G506, drawn first, lies alone on the left. G561, drawn fourth, is the
 * key partly covered by the Torch. */
static int weapon_pile_check(M11_GameViewState *view,uint8_t *indexed,uint8_t *rgba)
{
    static uint8_t owner[224*136],itemWriters[224*136],palette[256][3];
    view->world.party.mapIndex=1;view->world.newPartyMapIndex=1;
    view->world.party.mapX=7;view->world.party.mapY=5;view->world.party.direction=1;
    M11_GameView_Draw(view,indexed,320,200);
    static const int graphics[]={506,515,516,561,534};
    static uint8_t sprite[224*136*4];
    uint64_t creatures=0,items=UINT64_MAX;
    unsigned seen[5]={0},changed[5]={0};
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    int before=presentSuccess;
#endif
    if(M11_GameView_GetDm1FloorItemDrawCount()!=5 ||
       !M11_GameView_CopyDm1ModernProgressiveOwnership(view,owner,sizeof(owner)) ||
       !M11_GameView_CopyDm1ModernProgressiveItemOwners(view,itemWriters,sizeof(itemWriters)) ||
       !M11_Render_CopyIndexedPaletteRgb8(palette) ||
       !M11_Dm1ModernProgressiveComposeWithObjects(view,indexed,rgba,1280*800*4,
           &creatures,&items) || creatures || items!=31u)return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") && presentSuccess!=before+1)return 0;
#endif
    for(unsigned i=0;i<5;i++){
        M11_Dm1FloorItemHostPresentationReceipt r;
        unsigned w,h;
        if(!M11_GameView_CopyDm1FloorItemDrawProjectedRgba(view,i,&r,sprite,
               sizeof(sprite),&w,&h) || r.graphicsId!=graphics[i] ||
           (i==0 ? r.sourceThing!=0x583f : i==3 ? r.sourceThing!=0x2814 :
            THING_GET_TYPE(r.sourceThing)!=THING_TYPE_WEAPON))
            return 0;
        /* The key starts a fresh pile in cell 0. The final weapon
         * covers 15 of its 20 opaque texels at the corrected origin. */
        if(i==3){
            unsigned hidden=0;
            if(r.destinationX!=71 || r.destinationY!=142 || w!=13 || h!=4)return 0;
            for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
                if(!sprite[4*(y*w+x)+3])continue;
                unsigned writer=itemWriters[(109+y)*224+71+x];
                if(writer!=4 && writer!=5)return 0;
                hidden+=writer==5;
            }
            if(hidden!=15)return 0;
        }
    }
    for(int y=0;y<136;y++)for(int x=0;x<224;x++){
        unsigned writer=itemWriters[y*224+x];
        if(!writer)continue;
        if(writer>5 || owner[y*224+x])return 0;
        seen[writer-1]++;
        for(int j=0;j<4;j++)for(int i=0;i<4;i++){
            const uint8_t *pixel=rgba+(((y+33)*4+j)*M11_DM1_PROGRESSIVE_WIDTH+x*4+i)*4;
            if(!memcmp(pixel,palette[expected_source(indexed,owner,x,y,i/2,j/2)],3))continue;
            changed[writer-1]++;
        }
    }
    printf("PC34 weapon pile G506=%u/%u G515=%u/%u G516=%u/%u G561=%u/%u G534=%u/%u\n",
           changed[0],seen[0],changed[1],seen[1],changed[2],seen[2],changed[3],seen[3],
           changed[4],seen[4]);
    if(seen[0]!=269 || seen[1]!=33 || seen[2]!=38 || seen[3]!=5 || seen[4]!=165 || !changed[3])return 0;
    for(int i=0;i<5;i++)if(i!=3 && changed[i]<12*seen[i])return 0;
    return 1;
}

/* F0291 status boxes 0..7 are distinct from the inventory hand slots.
 * Hold the same real apple in either hand opposite a weapon or floor-only key. */
static int status_hand_check(M11_GameViewState *view,uint8_t *indexed,uint8_t *rgba)
{
    static uint8_t base[640*400*4];
    unsigned short apple=THING_NONE;
    for(int i=0;i<view->world.things->junkCount;i++)
        if(view->world.things->junks[i].type==29){
            apple=(unsigned short)((THING_TYPE_JUNK<<10)|i);
            break;
        }
    if(apple==THING_NONE)return 0;
    unsigned short key=THING_NONE;
    for(int i=0;i<view->world.things->junkCount;i++)
        if(view->world.things->junks[i].type==9){
            key=(unsigned short)((THING_TYPE_JUNK<<10)|i);
            break;
        }
    if(key==THING_NONE||dm1_modern_item_import_checked(THING_TYPE_JUNK,9))return 0;
    int left=M11_DM1_MOUSE_MASK_LEFT;
    view->world.party.mapX=9;view->world.party.mapY=13;view->world.party.direction=1;
    if(!source_hud_matches(view,indexed)||!pointer_click(view,indexed,112,83,left)||
       !view->candidateMirrorPanelActive||!pointer_click(view,indexed,130,115,left)||
       view->world.party.championCount!=1)return 0;
    view->pointerPositionKnown=0;
    struct ChampionState_Compat *champ=&view->world.party.champions[0];
    for(int hand=0;hand<2;hand++){
        int slot=hand?CHAMPION_SLOT_ACTION_HAND:CHAMPION_SLOT_HAND_LEFT;
        champ->inventory[slot]=apple;
        champ->inventory[hand?CHAMPION_SLOT_HAND_LEFT:CHAMPION_SLOT_ACTION_HAND]=
            hand?key:(THING_TYPE_WEAPON<<10);
        int x,y,changed=0;
        unsigned type,sub;
        if(!source_hud_matches(view,indexed)||
           !M11_GameView_Dm1ModernSlotBoxIcon(view,indexed,1-hand,&x,&y,&type,&sub)||
           (hand?(type!=THING_TYPE_JUNK||sub!=9):type!=THING_TYPE_WEAPON))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        if(!M11_GameView_Dm1ModernSlotBoxIcon(view,indexed,hand,&x,&y,&type,&sub)||
           type!=THING_TYPE_JUNK||sub!=29||y+16>33||
           !M11_Render_ExpandEpxIndexedRGBA(indexed,320,200,base,640*4)||
           !M11_Dm1ModernProgressiveCompose(view,indexed,rgba,1280*800*4))return 0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")&&presentSuccess!=before+1)return 0;
#endif
        for(int j=0;j<33*4;j++)for(int i=0;i<1280;i++){
            const uint8_t *dst=rgba+(j*1280+i)*4;
            if(!memcmp(dst,base+(j/2*640+i/2)*4,4))continue;
            if(i/4<x||i/4>=x+16||j/4<y||j/4>=y+16||dst[3]!=255)return 0;
            changed++;
        }
        if(changed<128)return 0;
        indexed[y*320+x]^=1;
        if(M11_GameView_Dm1ModernSlotBoxIcon(view,indexed,hand,&x,&y,&type,&sub))return 0;
        indexed[y*320+x]^=1;
        carry(view,x,y,THING_NONE);
        if(!M11_GameView_Dm1ModernSlotBoxIcon(view,indexed,hand,&x,&y,&type,&sub))return 0;
        carry(view,x,y,apple);
        if(M11_GameView_Dm1ModernSlotBoxIcon(view,indexed,hand,&x,&y,&type,&sub))return 0;
        carry_nothing(view);
        champ->inventory[slot]=THING_NONE;
        if(M11_GameView_Dm1ModernSlotBoxIcon(view,indexed,hand,&x,&y,&type,&sub))return 0;
        champ->inventory[slot]=apple;
        view->presentationMode=M12_PRESENTATION_V1_ORIGINAL;
        M11_GameView_Draw(view,indexed,320,200);
        if(M11_GameView_Dm1ModernSlotBoxIcon(view,indexed,hand,&x,&y,&type,&sub))return 0;
        view->presentationMode=M12_PRESENTATION_V22_MODERN;
        printf("PC34 status hand %d apple changed %d samples inside icon only\n",hand,changed);
    }
    int x,y;
    unsigned type,sub,blue=0;
    static const unsigned short gems[]={0x2820,0x2878,0x2848};
    static const int gemGraphics[]={502,559,560};
    for(unsigned n=0;n<3;n++){
        champ->inventory[CHAMPION_SLOT_HAND_LEFT]=gems[n];
        if(!source_hud_matches(view,indexed)||
           !M11_GameView_Dm1ModernSlotBoxIcon(view,indexed,0,&x,&y,&type,&sub)||
           type!=THING_TYPE_JUNK||sub!=26+n||
           !pointer_click(view,indexed,x+6,y+6,left)||
           DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(view)!=gems[n]||
           !held_item_check(view,indexed,rgba,gemGraphics[n],112,83)||
           !pointer_click(view,indexed,x+6,y+6,left)||
           champ->inventory[CHAMPION_SLOT_HAND_LEFT]!=gems[n])return 0;
        view->pointerPositionKnown=0;
    }
    champ->inventory[CHAMPION_SLOT_HAND_LEFT]=0x28b5;
    if(!source_hud_matches(view,indexed)||
       !M11_GameView_Dm1ModernSlotBoxIcon(view,indexed,0,&x,&y,&type,&sub)||
       type!=THING_TYPE_JUNK||sub!=46||
       !pointer_click(view,indexed,x+6,y+6,left)||
       DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(view)!=0x28b5||
       !held_item_check(view,indexed,rgba,572,112,83)||
       !pointer_click(view,indexed,x+6,y+6,left)||
       champ->inventory[CHAMPION_SLOT_HAND_LEFT]!=0x28b5)return 0;
    view->pointerPositionKnown=0;
    champ->inventory[CHAMPION_SLOT_HAND_LEFT]=0x2807;
    if(!source_hud_matches(view,indexed)||
       !M11_GameView_Dm1ModernSlotBoxIcon(view,indexed,0,&x,&y,&type,&sub)||
       type!=THING_TYPE_JUNK||sub!=48||
       !M11_Dm1ModernProgressiveCompose(view,indexed,rgba,1280*800*4))return 0;
    for(int j=14;j<24;j++)for(int i=26;i<38;i++){
        const uint8_t *pixel=rgba+4*((y*4+j)*1280+x*4+i);
        blue+=pixel[2]>pixel[0]+30;
    }
    if(blue<50||!pointer_click(view,indexed,x+6,y+6,left)||
       DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(view)!=0x2807||
       !held_item_check(view,indexed,rgba,574,112,83))return 0;
    return 1;
}

int main(void)
{
    /* These checks compare HUD bytes with the EPX expansion.
     * test_m11_dm1_modern_hud_real covers the smoothed HUD. */
    if (!modern_test_setting("FIRESTAFF_MODERN_HUD_SMOOTH", "0")) return 1;
    const char *archive=getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    /* These poses compare the reviewed side-ray walk with the source.
     * test_m11_dm1_modern_side_fill_real covers the filled bands. */
    if(!modern_test_setting("FIRESTAFF_DM1_MODERN_SIDE_FILL","0"))return 1;
    /* The carved stone also draws more creatures and items as models. Keep
     * the strict drawing that these poses were reviewed with. Captures and
     * dm1_modern_carved_stone_gl cover the carved view. */
    if(!modern_test_setting("FIRESTAFF_DM1_MODERN_STONE","0"))return 1;
    /* The OpenGL renderer also has sculpted bodies and skins that the CPU
     * renderer lacks. Compare both on the meshes they share;
     * dm1_modern_creature_render_gl covers the bodies. */
    if(!modern_test_setting("FIRESTAFF_CREATURE_SKINS",""))return 1;
    if(M11_Dm1ModernLateralScaleForHeight(0)!=1 ||
       M11_Dm1ModernLateralScaleForHeight(200)!=1 ||
       M11_Dm1ModernLateralScaleForHeight(201)!=2 ||
       M11_Dm1ModernLateralScaleForHeight(450)!=3 ||
       M11_Dm1ModernLateralScaleForHeight(800)!=4 ||
       M11_Dm1ModernLateralScaleForHeight(801)!=5 ||
       M11_Dm1ModernLateralScaleForHeight(1000)!=5 ||
       M11_Dm1ModernLateralScaleForHeight(1080)!=6 ||
       M11_Dm1ModernLateralScaleForHeight(1440)!=8 ||
       M11_Dm1ModernLateralScaleForHeight(2160)!=11 ||
       M11_Dm1ModernLateralScaleForHeight(4320)!=11 ||
       M11_Dm1ModernProgressiveScaleForSize(1280,800)!=4 ||
       M11_Dm1ModernProgressiveScaleForSize(1920,1080)!=6 ||
       M11_Dm1ModernProgressiveScaleForSize(3456,2160)!=12)return 1;
    struct stat st;
    static M11_GameViewState view;
    static uint8_t indexed[320*200],rgba[M11_DM1_PROGRESSIVE_WIDTH*M11_DM1_PROGRESSIVE_HEIGHT*4],owner[224*136],writers[224*136],itemWriters[224*136],doorWriters[224*136];
    uint8_t palette[256][3],palette6[256][3];
    unsigned frames=0,sourcePixels=0,modernPixels=0,substitutions=0,meshFrames=0,meshPixels=0,multiFrames=0;
    int result=1;
    if(!archive || stat(archive,&st)) return 77;
    M11_GameView_Init(&view);
    if(!M11_GameView_StartDm1(&view,archive) ||
       strcmp(view.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e")) goto done;
    if(M11_Render_Init(640,400,M11_SCALE_2X)!=M11_RENDER_OK ||
       !dm1_viewport_3d_build_pc34_indexed_palette_for_map(
            M11_GameView_GetDungeonPaletteIndex(&view),
            &view.world.dungeon->maps[view.world.party.mapIndex],palette6) ||
       M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK) goto done;
    view.presentationMode=M12_PRESENTATION_V22_MODERN;
    /* Check empty corridors and special terrain first.
     * This original PC34 pose has no side Things. The central source canvas
     * remains the only interactive region. */
    {
        static Dm1ModernScene scene;
        Dm1ModernCamera camera={0};
        view.world.party.mapIndex=0;view.world.newPartyMapIndex=0;
        view.world.party.mapX=0;view.world.party.mapY=5;view.world.party.direction=2;
        M11_GameView_Draw(&view,indexed,320,200);
        camera.x=0.5f;camera.z=5.5f;camera.yawRadians=1.570796327f;
        camera.previousX=camera.x;camera.previousZ=camera.z;
        camera.previousYawRadians=camera.yawRadians;camera.fieldOfViewRadians=1.10f;
        if(!M11_Dm1ModernLateralSourceVisible(&view,&camera))goto done;
        unsigned char *tile=&view.world.dungeon->tiles[0].squareData[
            view.world.party.mapX*view.world.dungeon->maps[0].height+view.world.party.mapY];
        unsigned char saved=*tile;
        *tile=(unsigned char)((saved&31u)|(DUNGEON_ELEMENT_PIT<<5)|8u);
        int rejected=!M11_Dm1ModernLateralSourceVisible(&view,&camera);
        *tile=saved;
        if(!rejected)goto done;
        M11_Render_Shutdown();
        if(M11_Render_Init(1600,450,M11_SCALE_FIT)!=M11_RENDER_OK ||
           M11_Render_SetDisplayAspectMode(M11_DISPLAY_ASPECT_32_9)!=M11_RENDER_OK)goto done;
        M11_Render_SetDm1ModernCanvasFit(1);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int lateralTest=getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")!=NULL;
        if(lateralTest)dm1_modern_backend_register_lateral(lateral_gpu,&lateralAdapter);
#endif
        dm1_modern_scene_init(&scene);
        const struct DungeonMapDesc_Compat *map=&view.world.dungeon->maps[0];
        for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++){
            int solid=1;
            if(x<map->width&&z<map->height){
                unsigned element=view.world.dungeon->tiles[0].squareData[x*map->height+z]>>5;
                solid=element!=DUNGEON_ELEMENT_CORRIDOR;
            }
            if(!dm1_modern_scene_set_cell(&scene,x,z,solid,0))goto done;
        }
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(lateralTest && getenv("FIRESTAFF_PROGRESSIVE_TEST_4K")){
            M11_Render_Shutdown();
            if(!lateral_display_check(&view,&scene,&camera,rgba,tile) ||
               !runtime_wide_display_check(&view,palette6))goto done;
            lateralCalls=lateralSuccess=0;
            if(M11_Render_Init(1600,450,M11_SCALE_FIT)!=M11_RENDER_OK ||
               M11_Render_SetDisplayAspectMode(M11_DISPLAY_ASPECT_32_9)!=M11_RENDER_OK)goto done;
            M11_Render_SetDm1ModernCanvasFit(1);
        }
#endif
        if(!M11_Dm1ModernQueueLateral(&view,&scene,&camera,1.0f) ||
           M11_Render_PresentRGBA(rgba,1280,800)!=M11_RENDER_OK)goto done;
        /* An unchanged frame reuses the bounded side image. */
        if(!M11_Dm1ModernQueueLateral(&view,&scene,&camera,1.0f))goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(lateralTest){
            if(lateralCalls!=1 || lateralSuccess!=1)goto done;
            lateralFail=1;
            /* A failed independent GPU pass must use the CPU reference. */
            if(!M11_Dm1ModernQueueLateral(&view,&scene,&camera,1.1f) ||
               lateralCalls!=2)goto done;
            lateralFail=0;
        }
#endif
        if(!lateral_sensor_check(&view,indexed,rgba) ||
           !lateral_sensor_pair_check(&view,archive,indexed,rgba) ||
           !lateral_wall_sensor_check(&view,archive,indexed,rgba))goto done;
        if(!lateral_hall_record_check(&view,archive,indexed,rgba))goto done;
        if(!lateral_wall_plate_check(&view,archive,indexed,rgba))goto done;
        if(!lateral_fake_wall_check(&view,archive,indexed,rgba) ||
           !lateral_teleporter_check(&view,archive,indexed,rgba))goto done;
        if(!lateral_portal_pair_check(&view,archive,indexed,rgba))goto done;
        if(!lateral_pit_check(&view,archive,indexed,rgba))goto done;
        if(!lateral_pit_plate_check(&view,archive,indexed,rgba))goto done;
        if(!lateral_crop_check(&view,archive,indexed,rgba))goto done;
        M11_GameView_Shutdown(&view);
        M11_GameView_Init(&view);
        if(!M11_GameView_StartDm1(&view,archive))goto done;
        view.presentationMode=M12_PRESENTATION_V22_MODERN;
        /* Side-only PC34 floor items. Neither their source maps nor
         * their cell placement may leak into the central HUD. */
        static const int poses[][7]={
            {1,3,29,3,498,47,27},{2,11,20,1,504,32,11},
            {2,26,18,2,525,29,15},{1,1,21,1,553,57,23},
            {1,3,20,1,553,57,23},{1,6,20,3,553,57,23},
            {10,23,16,3,504,32,11}
        };
        for(unsigned n=0;n<sizeof(poses)/sizeof(poses[0]);n++){
            const int *pose=poses[n];
            view.world.party.mapIndex=view.world.newPartyMapIndex=pose[0];
            view.world.party.mapX=pose[1];view.world.party.mapY=pose[2];
            view.world.party.direction=pose[3];
            M11_GameView_Draw(&view,indexed,320,200);
            camera.x=pose[1]+0.5f;camera.z=pose[2]+0.5f;
            camera.yawRadians=(pose[3]-1)*1.570796327f;
            const M11_AssetSlot *slot=M11_AssetLoader_Load(&view.assetLoader,pose[4]);
            if(!slot || slot->width!=pose[5] || slot->height!=pose[6] ||
               M11_GameView_GetDm1FloorItemDrawCount() ||
               !M11_Dm1ModernLateralSourceVisible(&view,&camera))goto done;
            static uint8_t center[sizeof(rgba)];
            M11_Render_SetDm1ModernCanvasFit(0);
            if(!M11_Dm1ModernProgressiveCompose(&view,indexed,center,sizeof(center)))goto done;
            M11_Render_SetDm1ModernCanvasFit(1);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            if(pose[4]==553)sideLeft=pose[3]==1;
            lateralExpected=pose[4];
#endif
            if(!M11_Dm1ModernProgressiveCompose(&view,indexed,rgba,sizeof(rgba)) ||
               memcmp(center,rgba,sizeof(rgba)) ||
               M11_Render_PresentRGBA(rgba,1280,800)!=M11_RENDER_OK)goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            if(lateralTest && lateralVerified!=(int)n+1)goto done;
#endif
            uint16_t oldEye=view.world.lifecycle.status.thievesEyeCount;
            view.world.lifecycle.status.thievesEyeCount=1;
            int blocked=!M11_Dm1ModernLateralSourceVisible(&view,&camera);
            view.world.lifecycle.status.thievesEyeCount=oldEye;
            view.world.party.direction=(pose[3]+1)&3;
            int stale=M11_Dm1ModernLateralSourceVisible(&view,&camera);
            view.world.party.direction=pose[3];
            if(!blocked || stale)goto done;
            if(pose[4]==553){
                struct DungeonThings_Compat *t=view.world.things;
                unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(
                    view.world.dungeon,t,1,5,18);
                int idx=THING_GET_INDEX(thing);
                if(thing!=0x186b || !t->armours || idx>=t->armourCount ||
                   !t->rawThingData[THING_TYPE_ARMOUR] || idx>=t->thingCounts[THING_TYPE_ARMOUR] ||
                   t->armours[idx].type!=28 || dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=105 ||
                   dm1_item_aspect_index(THING_TYPE_ARMOUR,28)!=54 ||
                   dm1_object_aspect_graphic_info(54))goto done;
                /* The Hide Shield uses the same G553. Neither a stale
                 * record nor the other authentic subtype is a Buckler. */
                unsigned char *raw=t->rawThingData[THING_TYPE_ARMOUR]+idx*s_thingDataByteCount[THING_TYPE_ARMOUR];
                unsigned char saved=raw[2];
                raw[2]^=1;
                int accepted=M11_Dm1ModernLateralSourceVisible(&view,&camera);
                t->armours[idx].type=29;
                accepted|=M11_Dm1ModernLateralSourceVisible(&view,&camera);
                t->armours[idx].type=28;
                raw[2]=saved;
                if(accepted || !M11_Dm1ModernLateralSourceVisible(&view,&camera))goto done;
                if(pose[3]==3){
                    /* Turn right into D2L, then back. The clipped native
                     * image takes ownership at the central left edge. */
                    torch_walk(&view,"6");
                    M11_GameView_Draw(&view,indexed,320,200);
                    M11_Dm1FloorItemHostPresentationReceipt r;
                    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
                    camera.yawRadians=-1.570796327f;
                    if(view.world.party.direction!=0 || !r.valid || r.sourceThing!=thing ||
                       r.graphicsId!=553 || r.sourceMirrored || r.destinationX!=-2 ||
                       r.destinationY!=101 || M11_GameView_GetDm1FloorItemDrawCount()!=1 ||
                       M11_Dm1ModernLateralSourceVisible(&view,&camera))goto done;
                    torch_walk(&view,"4");
                    M11_GameView_Draw(&view,indexed,320,200);
                    camera.yawRadians=2*1.570796327f;
                    if(view.world.party.direction!=3 || M11_GameView_GetDm1FloorItemDrawCount() ||
                       !M11_Dm1ModernLateralSourceVisible(&view,&camera))goto done;
                }
            }
            if(pose[0]==10){
                /* Change just the live side Thing. An unsupported subtype
                 * rejects the pose. A supported change invalidates the cache. */
                unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(
                    view.world.dungeon,view.world.things,10,22,14);
                unsigned index=THING_GET_INDEX(thing);
                if(THING_GET_TYPE(thing)!=THING_TYPE_JUNK ||
                   index>=(unsigned)view.world.things->junkCount ||
                   view.world.things->junks[index].type!=35)goto done;
                unsigned char *raw=view.world.things->rawThingData[THING_TYPE_JUNK]+
                    index*s_thingDataByteCount[THING_TYPE_JUNK];
                unsigned char saved=raw[2];
                raw[2]=(saved&0x80u)|29u;
                view.world.things->junks[index].type=29;
                int unsupported=M11_Dm1ModernLateralSourceVisible(&view,&camera);
                view.world.things->junks[index].type=32;
                unsupported|=M11_Dm1ModernLateralSourceVisible(&view,&camera);
                raw[2]=(saved&0x80u)|32u;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
                lateralExpected=525;
#endif
                int refreshed=M11_Dm1ModernProgressiveCompose(&view,indexed,rgba,sizeof(rgba));
                view.world.things->junks[index].type=35;
                raw[2]=saved;
                if(unsupported || !refreshed || memcmp(center,rgba,sizeof(rgba)))goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
                if(lateralTest && lateralVerified!=(int)n+2)goto done;
#endif
            }
        }
        if(!lateral_coin_check(&view,archive,indexed,rgba) ||
           !lateral_basinet_check(&view,archive,indexed,rgba))goto done;
        if(!lateral_catalog_check(&view,archive,indexed,rgba))goto done;
        if(!lateral_outside_item_check(&view,archive,indexed,rgba))goto done;
        static const LateralRoute routes[]={
            {8,16,31,0,0x1039,5,601,49,
             {{1,15,30,0,-1,0,1},{2,15,30,1,-1,0,1},{23,15,30,0,-1,0,1}},0,0,0},
            {8,22,11,1,0x104c,5,601,49,{{1,23,10,0,-1,0,1},{2,23,10,1,-1,0,1}},0,0,0},
            {12,12,18,1,0x105d,22,658,89,{{1,13,17,0,-1,0,0}},2,12,17},
            {12,17,13,3,0x105d,22,658,89,{{1,13,17,0,-1,0,1}},0,0,0},
            {3,28,26,3,0x101d,7,605,43,{{1,26,28,0,-1,0,0},{2,26,28,3,-1,0,0}},0,0,0},
            {3,29,26,2,0x101d,7,605,43,{{1,26,28,0,0,0,0}},0,0,0},
            {3,29,19,0,0x1020,8,607,83,{{1,27,17,0,-1,0,0}},3,28,17},
            {3,30,21,3,0x1020,8,607,83,
             {{1,27,17,0,1,0,0},{15,28,17,1,1,0,0},{26,28,18,2,1,0,0}},0,0,0},
            /* The singleton moves north into the left band. The NE
             * member of the pair turns east while the NW one stays north. */
            {1,6,24,0,0x109a,6,603,60,{{2,5,23,0,-1,0,0}},0,0,0},
            {1,10,27,0,0x109a,6,603,60,{{1,5,24,0,0,0,0}},2,5,23,0x1007},
            {1,19,13,3,0x10a0,6,603,60,{{1,16,16,0,-1,0,0},{2,16,16,1,-1,0,0}},0,0,0},
            {1,20,14,2,0x10a0,6,603,60,{{1,16,16,0,1,0,0}},0,0,0},
            {1,26,17,3,0x1005,10,613,82,
             {{1,24,13,0,1,0,0},{2,24,14,3,0,0,0},{20,24,14,0,0,0,0},
              {52,25,15,2,1,0,0},{53,25,15,2,1,0,0}},
             72,25,16},
            {8,1,2,0,0x104a,14,627,49,{{1,0,1,0,-1,0,0}},2,0,2},
            {8,2,4,3,0x104a,14,627,49,
             {{1,0,1,0,1,0,0},{2,0,1,3,1,0,0},{52,0,0,0,1,0,0},
              {61,0,1,1,1,0,0},{62,0,1,1,1,0,0}},0,0,0},
            {8,3,8,0,0x1049,14,627,49,{{1,5,7,0,1,0,0}},2,4,7},
            {8,7,4,3,0x1049,14,627,49,
             {{1,5,7,0,-1,0,0},{11,4,7,2,-1,2,3},{20,4,7,6,-1,2,3},
              {30,4,8,6,-1,0,1},{54,4,8,7,-1,0,1},{66,4,9,6,0,3,3}},0,0,0}
        };
        for(unsigned n=0;n<sizeof(routes)/sizeof(routes[0]);n++)
            if(!lateral_creature_check(&view,archive,indexed,rgba,&routes[n]))goto done;
        M11_GameView_Shutdown(&view);
        M11_GameView_Init(&view);
        if(!M11_GameView_StartDm1(&view,archive))goto done;
        view.presentationMode=M12_PRESENTATION_V22_MODERN;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        lateralExpected=sidePair=0;
        dm1_modern_backend_register_lateral(NULL,NULL);
        dm1_modern_gl_adapter_destroy(&lateralAdapter);
#endif
        int fx,fy;
        if(!M11_Render_MapWindowToFramebuffer(800,225,&fx,&fy) ||
           fx<638||fx>641||fy<398||fy>401 ||
           M11_Render_MapWindowToFramebuffer(10,225,&fx,&fy))goto done;
        M11_Render_Shutdown();
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        /* Exercise host selection and SDL upload, including input mapping
         * when the configured resolution differs from the actual canvas. */
        if(lateralTest){
            int oldW=view.presentationWidth,oldH=view.presentationHeight;
            view.presentationWidth=1280;view.presentationHeight=800;
            view.world.party.mapIndex=view.world.newPartyMapIndex=7;
            view.world.party.mapX=30;view.world.party.mapY=20;view.world.party.direction=2;
            static const int displays[][3]={
                {800,500,4},{1600,900,6},{3840,2160,12},{3840,1080,6}
            };
            for(unsigned n=0;n<sizeof(displays)/sizeof(displays[0]);n++){
                if(n>=2&&!getenv("FIRESTAFF_PROGRESSIVE_TEST_4K"))break;
                int width=displays[n][0],height=displays[n][1],scale=displays[n][2];
                int w,h,x,y,rw,rh,before=presentSuccess;
                if(M11_Render_Init(width,height,M11_SCALE_FIT)!=M11_RENDER_OK ||
                   M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK ||
                   (n==3 && M11_Render_SetDisplayAspectMode(M11_DISPLAY_ASPECT_32_9)!=M11_RENDER_OK))goto done;
                dm1_modern_backend_register_present_only(render_present_only,&adapter);
                dm1_modern_backend_register_materials(render_gpu,&adapter);
                dm1_modern_backend_register_present(present_gpu,&adapter);
                M11_GameView_Draw(&view,M11_Render_GetFramebuffer(),320,200);
                if(!M11_MainLoop_TestPresentDm1ModernGameFrame(&view,270,163) ||
                   !M11_Render_GetPresentedSize(&w,&h) || presentSuccess!=before+1 ||
                   w!=320*scale || h!=200*scale ||
                   renderedWidth!=224*scale || renderedHeight!=136*scale ||
                   M11_Render_GetPresentRect(&x,&y,&rw,&rh)!=M11_RENDER_OK ||
                   rw*5!=rh*8 || x*2+rw!=width || y*2+rh!=height)goto done;
                static uint8_t hud[640*400*4];
                const uint8_t *canvas=M11_Render_GetPresentedRGBA(&w,&h);
                if(!canvas||!M11_Render_ExpandEpxIndexedRGBA(
                    M11_Render_GetFramebuffer(),320,200,hud,640*4))goto done;
                for(int row=0;row<h;row++)for(int col=0;col<w;col++){
                    if(col<224*scale && row>=33*scale && row<169*scale)continue;
                    int at=(row*2/scale)*640+col*2/scale;
                    if(memcmp(canvas+(row*w+col)*4,hud+at*4,4))goto done;
                }
                printf("PC34 host %dx%d presented %dx%d, mouse and touch aligned\n",
                       width,height,w,h);
                if(n==1){
                    failPresent=1;
                    if(!M11_MainLoop_TestPresentDm1ModernGameFrame(&view,160,100) ||
                       !M11_Render_GetPresentedSize(&w,&h) || w!=1280 || h!=800 ||
                       presentSuccess!=before+1)goto done;
                    failPresent=0;
                }
                dm1_modern_backend_register_materials(NULL,NULL);
                dm1_modern_backend_register_present_only(NULL,NULL);
                dm1_modern_backend_register_present(NULL,NULL);
                dm1_modern_gl_adapter_destroy(&adapter);
                M11_Render_Shutdown();
            }
            view.presentationWidth=oldW;view.presentationHeight=oldH;
        }
#endif
        if(M11_Render_Init(640,400,M11_SCALE_2X)!=M11_RENDER_OK)goto done;
        if(M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK)goto done;
    }
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    int gpuTest=getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")!=NULL;
    if(gpuTest){
        dm1_modern_backend_register_materials(render_gpu,&adapter);
        dm1_modern_backend_register_present(present_gpu,&adapter);
    }
#endif
    /* PC34 G438 at (16,17) and (4,10). The northern view from (4,11)
     * has an intact D2C apple. The opposite view hides G525 behind a wall. */
    {
        static Dm1ModernScene pond;
        static uint8_t marks[224*136],planes[224*136];
        view.world.party.mapIndex=view.world.newPartyMapIndex=view.world.partyMapIndex=0;
        static const int poses[][3]={{15,17,1},{17,17,3},{4,11,0},{4,9,2}};
        for(int pose=0;pose<4;pose++){
            view.world.party.mapX=poses[pose][0];
            view.world.party.mapY=poses[pose][1];
            view.world.party.direction=poses[pose][2];
            M11_GameView_Draw(&view,indexed,320,200);
            if(!M11_GameView_CopyDm1ModernPlanes(&view,planes,marks,sizeof(marks)) ||
               !M11_GameView_CopyDm1ModernProgressiveOwnership(&view,owner,sizeof(owner)))goto done;
            memset(&pond,0,sizeof(pond));
            memset(pond.sourceClass,1,sizeof(pond.sourceClass));
            pond.sourceSurfaceOwner=owner;pond.sourceSurfaceOwnerStride=224;
            M11_Dm1ModernBindPuddle(&view,&pond,indexed,0,0);
            if(!pond.sourcePuddle)goto done;
            int samples=0,last=0;
            for(int y=0;y<32;y++)for(int x=0;x<32;x++){
                int at=(y+DM1_PUDDLE_Y)*224+x+DM1_PUDDLE_X;
                if(pond.planarWater[y][x]!=(marks[at]==30))goto done;
                if(pond.planarWater[y][x]){samples++;last=at;}
            }
            if(samples!=181)goto done;
            int pixel=(last/224+33)*320+last%224;
            indexed[pixel]^=1;
            M11_Dm1ModernBindPuddle(&view,&pond,indexed,0,0);
            if(pond.sourcePuddle)goto done;
            if(pose>=2){
                /* A single stale puddle sample forces a dry reference. */
                if(!M11_Dm1ModernProgressiveComposeWithObjects(&view,indexed,rgba,
                       sizeof(rgba),NULL,NULL))goto done;
            }
            indexed[pixel]^=1;
            if(pose==2){
                M11_Dm1FloorItemHostPresentationReceipt apple;
                M11_GameView_GetDm1FloorItemHostPresentationReceipt(&apple);
                if(apple.graphicsId!=526 || apple.sourceThing!=0x2894 ||
                   !M11_GameView_CopyDm1ModernProgressiveItemOwners(&view,writers,sizeof(writers)))goto done;
                int count=0,lastItem=0;
                for(int i=0;i<224*136;i++)if(writers[i]){
                    if(writers[i]!=1 || owner[i] || marks[i])goto done;
                    count++;lastItem=i;
                }
                if(count!=28)goto done;
                int at=(lastItem/224+33)*320+lastItem%224;
                indexed[at]^=1;
                M11_Dm1ModernBindPuddle(&view,&pond,indexed,0,0);
                if(pond.sourcePuddle)goto done;
                indexed[at]^=1;
                owner[lastItem]=2;
                M11_Dm1ModernBindPuddle(&view,&pond,indexed,0,0);
                if(pond.sourcePuddle)goto done;
                owner[lastItem]=0;
            }else if(pose==3){
                /* The cheese 0x68f9 at (2,12) lies at (212,94), 16x8, behind
                 * the wall. F0115 leaves out what nearer squares hide
                 * completely, so the wall owns its whole rectangle. */
                if(M11_GameView_GetDm1FloorItemDrawCount() ||
                   !M11_GameView_CopyDm1ModernProgressiveItemOwners(&view,writers,sizeof(writers)))goto done;
                for(int i=0;i<224*136;i++)if(writers[i])goto done;
                for(int i=0;i<12*8;i++){
                    int at=(94-33+i/12)*224+212+i%12;
                    if(owner[at]!=1 || marks[at])goto done;
                }
                /* A puddle sample that a wall has taken rejects the water. */
                owner[last]=1;
                M11_Dm1ModernBindPuddle(&view,&pond,indexed,0,0);
                if(pond.sourcePuddle)goto done;
                owner[last]=2;
                pond.primitiveCount=1;
                M11_Dm1ModernBindPuddle(&view,&pond,indexed,0,0);
                if(pond.sourcePuddle)goto done;
                pond.primitiveCount=0;
                /* Compare the same fixed camera on both sides. The live
                 * GL presenter also jitters the wall for temporal AA. */
                static uint8_t wet[1280*800*4];
                if(!M11_Dm1ModernProgressiveComposeWithObjects(&view,indexed,wet,
                       sizeof(wet),NULL,NULL))goto done;
                for(int i=0;i<12*8;i++){
                    int x=212+i%12,y=94+i/12;
                    for(int row=0;row<4;row++){
                        int at=((y*4+row)*1280+x*4)*4;
                        if(memcmp(wet+at,rgba+at,16))goto done;
                    }
                }
            }
            pond.sourceClass[pose>=2?10:17][pose>=2?4:16]=2;
            M11_Dm1ModernBindPuddle(&view,&pond,indexed,0,0);
            if(pond.sourcePuddle)goto done;
            memcpy(M11_Render_GetFramebuffer(),indexed,320*200);
            if(!M11_MainLoop_TestPresentDm1ModernGameFrame(&view,160,100))goto done;
            if(pose>=2){
                int w,h;
                const uint8_t *canvas=M11_Render_GetPresentedRGBA(&w,&h);
                if(!canvas || w!=1280 || h!=800)goto done;
                int changed=0;
                for(int i=0;i<224*136;i++)if(writers[i] || marks[i]==30){
                    for(int row=0;row<4;row++){
                        int at=(((i/224+33)*4+row)*1280+(i%224)*4)*4;
                        if(writers[i] && memcmp(canvas+at,rgba+at,16))goto done;
                        if(marks[i]==30)for(int col=0;col<4;col++)
                            changed+=memcmp(canvas+at+col*4,rgba+at+col*4,3)!=0;
                    }
                }
                printf("PC34 G438 with G%d changed %d water pixels\n",
                       pose==2?526:525,changed);
                if(changed<1000)goto done;
            }
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            if(gpuTest && puddleFrames!=pose+1+(pose==3))goto done;
#endif
        }
        if(!puddle_chest_check(&view,indexed,&pond) ||
           M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK)goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(gpuTest && puddleFrames!=7)goto done;
        puddleFrames=-1;
#endif
    }
    /* The entrance walk alternates the orientation of G78/G79 and switches
     * between full and progressive presentation. Repeat the four poses
     * through the host presenter on the actual PC34 floor set. */
    {
        static uint8_t first[224*136],planes[224*136],marks[224*136];
        view.world.party.mapIndex=view.world.newPartyMapIndex=0;
        view.world.party.mapX=1;view.world.party.direction=2;
        static uint8_t light[224*136];
        int firstCeiling=0,firstWall=0;
        if(!M11_Render_CopyIndexedPaletteRgb8(palette))goto done;
        for(int z=3;z<=6;z++){
            int width,height;
            unsigned sum[2]={0},count[2]={0};
            view.world.party.mapY=z;
            if(z>3 && (M11_GameView_CopyDm1ModernPlanes(&view,planes,marks,sizeof(planes)) ||
                M11_GameView_ApplyDm1ModernWallLight(&view,light,owner,sizeof(light),palette)))goto done;
            M11_GameView_Draw(&view,indexed,320,200);
            if(!M11_GameView_CopyDm1ModernPlanes(&view,planes,marks,sizeof(planes)) ||
               !M11_GameView_CopyDm1ModernProgressiveOwnership(&view,owner,sizeof(owner)))
                goto done;
            /* The current wall writer, never an arbitrary owner byte,
             * must authenticate a sample. Leave all other surfaces alone. */
            memset(light,7,sizeof(light));
            if(owner[112]!=3u)goto done;
            owner[112]=1;
            if(M11_GameView_ApplyDm1ModernWallLight(&view,light,owner,sizeof(light),palette))
                goto done;
            owner[112]=3;
            for(size_t i=0;i<sizeof(light);i++)if(light[i]!=7u)goto done;
            if(!M11_GameView_ApplyDm1ModernWallLight(&view,light,owner,sizeof(light),palette))
                goto done;
            for(size_t i=0;i<sizeof(light);i++)
                if(owner[i]!=1u&&light[i]!=7u)goto done;
            if(z==3)memcpy(first,planes,sizeof(first));
            for(int y=0;y<136;y++)for(int x=0;x<224;x++)
                if(planes[y*224+x]!=first[y*224+(z%2?x:223-x)])goto done;
            memcpy(M11_Render_GetFramebuffer(),indexed,sizeof(indexed));
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            int before=presentSuccess;
#endif
            if(!M11_MainLoop_TestPresentDm1ModernGameFrame(&view,160,100))goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            if(gpuTest && z<6 && presentSuccess!=before+1)goto done;
#endif
            const uint8_t *canvas=M11_Render_GetPresentedRGBA(&width,&height);
            if(!canvas||width!=1280||height!=800)goto done;
            /* F0104/F0105 left near wall repeats at y=3 and y=5.
             * The two presenters formerly differed by seven levels. */
            unsigned nearWall=0;
            for(int y=44;y<88;y++)for(int x=0;x<16;x++){
                int k=y*224+x;
                if(owner[k]!=1 || light[k]<155 || light[k]>190)goto done;
                for(int j=0;j<4;j++)for(int i=0;i<4;i++){
                    const uint8_t *p=canvas+(((y+33)*4+j)*1280+x*4+i)*4;
                    nearWall+=p[0]+p[1]+p[2];
                }
            }
            int nearMean=(int)(nearWall/(44*16*16*3));
            printf("PC34 entrance wall y=%d near=%d tone=%u\n",z,nearMean,light[44*224]);
            if(z==3)firstWall=nearMean;
            if(z==5){
                /* The distant front wall has its own darker PC34 tone.
                 * The old second mortar grid gave a 15-level difference
                 * between palette groups 18 and 28 beneath the PBR. */
                unsigned group[2]={0},pixels[2]={0};
                for(int y=50;y<68;y++)for(int x=65;x<145;x++){
                    int k=y*224+x;
                    if(owner[k]!=1 || light[k]+25u>=light[44*224])goto done;
                    int c=indexed[(y+33)*320+x];
                    if(c!=18&&c!=28)continue;
                    for(int j=0;j<4;j++)for(int i=0;i<4;i++){
                        const uint8_t *p=canvas+(((y+33)*4+j)*1280+x*4+i)*4;
                        group[c==18]+=p[0]+p[1]+p[2];
                    }
                    pixels[c==18]++;
                }
                if(pixels[0]!=163||pixels[1]!=181)goto done;
                int contrast=(int)(group[0]/(48*pixels[0]))-(int)(group[1]/(48*pixels[1]));
                printf("PC34 entrance front wall tone=%u contrast=%d\n",light[60*224+112],contrast);
                if(abs(nearMean-firstWall)>4 || abs(contrast)>8)goto done;
            }
            for(int y=150;y<166;y++)for(int x=76;x<148;x++){
                int k=(y-33)*224+x;
                if(owner[k]!=2 || marks[k] || planes[k]!=indexed[y*320+x])goto done;
                if(planes[k]!=17 && planes[k]!=29)continue;
                int face=planes[k]==29;
                for(int j=0;j<4;j++)for(int i=0;i<4;i++){
                    const uint8_t *p=canvas+((y*4+j)*1280+x*4+i)*4;
                    sum[face]+=p[0]+p[1]+p[2];
                    count[face]+=3;
                }
            }
            if(!count[0]||!count[1])goto done;
            unsigned crack=sum[0]/count[0],face=sum[1]/count[1];
            printf("PC34 entrance G78 y=%d face=%u crack=%u\n",z,face,crack);
            if(face<crack+15)goto done;
            /* Both presenters see this central patch of dithered
             * G79. It used to jump from 129 to 63 to 58 to 180. */
            unsigned total=0,white=0;
            for(int y=0;y<8;y++)for(int x=78;x<146;x++){
                int k=y*224+x;
                if(owner[k]!=3 || planes[k]!=indexed[(y+33)*320+x])goto done;
                white+=planes[k]==31;
                for(int j=0;j<4;j++)for(int i=0;i<4;i++){
                    const uint8_t *p=canvas+(((y+33)*4+j)*1280+x*4+i)*4;
                    total+=p[0]+p[1]+p[2];
                }
            }
            int ceiling=(int)(total/(8*68*16*3));
            if(z==3)firstCeiling=ceiling;
            printf("PC34 entrance G79 y=%d ceiling=%d\n",z,ceiling);
            if(white!=89 || ceiling<165 || ceiling>205 ||
               abs(ceiling-firstCeiling)>10)goto done;
            if(z<5)for(int y=35;y<39;y++)for(int x=100;x<124;x++){
                if(owner[y*224+x]!=3 || indexed[(y+33)*320+x]!=16)goto done;
                for(int j=0;j<4;j++)for(int i=0;i<4;i++){
                    const uint8_t *p=canvas+(((y+33)*4+j)*1280+x*4+i)*4;
                    if(p[0]>4 || p[1]>4 || p[2]>4)goto done;
                }
            }
        }
    }
    /* DUNVIEW.C:3913-3928 draws C346 then C026. The Hall mirror backing
     * alone lost 571 changed pixels when Chani was drawn over it. */
    {
        static uint8_t ornament[224*136*4];
        static uint16_t ids[448*272];
        M11_Dm1HoCMirrorHostPresentationReceipt mirror={0};
        unsigned opaque=0;
        view.world.party.mapIndex=view.world.newPartyMapIndex=0;
        view.world.party.mapX=14;view.world.party.mapY=3;view.world.party.direction=0;
        M11_GameView_Draw(&view,indexed,320,200);
        M11_GameView_GetDm1HoCMirrorHostPresentationReceipt(&mirror);
        if(!mirror.valid || mirror.backingGraphicIndex!=346 ||
           mirror.portraitGraphicIndex!=26 || mirror.portraitDestinationX!=96 ||
           mirror.portraitDestinationY!=68 || mirror.portraitWidth!=32 ||
           mirror.portraitHeight!=29 ||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(&view,owner,sizeof(owner)) ||
           !M11_GameView_CopyDm1ModernWallOrnamentsRgba(&view,ornament,sizeof(ornament),&opaque) ||
           opaque!=1970 || !M11_Render_CopyIndexedPaletteRgb8(palette))goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
        if(gpuTest)dm1_modern_backend_register_materials(render_temporal_gpu,&adapter);
#endif
        if(!M11_MainLoop_TestPresentDm1ModernScene(&view,indexed) ||
           !M11_MainLoop_TestCopyDm1ModernMaterialIds(ids,448u*272u) ||
           !M11_Dm1ModernProgressiveCompose(&view,indexed,rgba,sizeof(rgba)))goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(gpuTest){
            if(presentSuccess!=before+2)goto done;
            dm1_modern_backend_register_materials(render_gpu,&adapter);
        }
#endif
        for(int y=0;y<136;y++)for(int x=0;x<224;x++){
            unsigned at=y*224+x;
            int painted=ornament[at*4+3]!=0;
            if(painted!=(owner[at]==0) ||
               (painted && memcmp(ornament+at*4,palette[indexed[(y+33)*320+x]],3)))goto done;
            for(int j=0;j<2;j++)for(int i=0;i<2;i++){
                if((ids[(y*2+j)*448+x*2+i]==12u)!=painted)goto done;
                if(painted){
                    uint8_t color=expected_source(indexed,owner,x,y,i,j);
                    if(memcmp(rgba+(((y+33)*4+j*2)*1280+x*4+i*2)*4,palette[color],3))goto done;
                }
            }
        }
        puts("PC34 Chani C346/C026 mirror retained by both Modern presenters");
    }
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    if(gpuTest){
        /* The display path advances jitter only after a successful GPU
         * presentation. Discrete movement, resizing and failures cut history. */
        (void)modern_test_setting("FIRESTAFF_DM1_MODERN_TAA","1");
        (void)modern_test_setting("FIRESTAFF_DM1_MODERN_MOTION_BLUR",NULL);
        view.world.party.mapIndex=view.world.newPartyMapIndex=7;
        view.world.party.mapX=30;view.world.party.mapY=20;
        view.world.party.direction=2;
        M11_GameView_Draw(&view,indexed,320,200);
        /* Invalid settings retain the bounded default. Zero disables blur,
         * and the endpoints and an ordinary override are accepted. */
        static const struct { const char *value; float expected; } blurCases[]={
            {NULL,0.20f},{"nan",0.20f},{"-0.1",0.20f},{"1.01",0.20f},
            {"0.35junk",0.20f},{"0",0.0f},{"1",1.0f},{"0.35",0.35f}
        };
        for(unsigned i=0;i<sizeof(blurCases)/sizeof(blurCases[0]);i++){
            if(blurCases[i].value)(void)modern_test_setting("FIRESTAFF_DM1_MODERN_MOTION_BLUR",blurCases[i].value);
            else (void)modern_test_setting("FIRESTAFF_DM1_MODERN_MOTION_BLUR",NULL);
            int successes=presentSuccess;
            if(!M11_Dm1ModernProgressiveComposeForDisplay(&view,indexed,rgba,sizeof(rgba),4,4) ||
               presentSuccess!=successes+1 || observedBlur!=blurCases[i].expected)goto done;
        }
        M11_Dm1ModernProgressiveResetTemporal();
        int before=presentSuccess;
        if(!M11_Dm1ModernProgressiveComposeForDisplay(&view,indexed,rgba,sizeof(rgba),4,4) ||
           presentSuccess!=before+1 || !observedCut || observedWeight!=0.85f ||
           observedBlur!=0.35f)goto done;
        float firstX=observedJitterX,firstY=observedJitterY;
        if(!M11_Dm1ModernProgressiveComposeForDisplay(&view,indexed,rgba,sizeof(rgba),4,4) ||
           observedCut || (firstX==observedJitterX && firstY==observedJitterY))goto done;
        /* Changing the internal scene dimensions must cut history even
         * when the party and source ownership have not moved. */
        size_t largerBytes=320u*200u*6u*6u*4u;
        uint8_t *larger=malloc(largerBytes);
        int resized=larger &&
            M11_Dm1ModernProgressiveComposeForDisplay(&view,indexed,larger,largerBytes,6,6) &&
            observedCut;
        free(larger);
        if(!resized ||
           !M11_Dm1ModernProgressiveComposeForDisplay(&view,indexed,rgba,sizeof(rgba),4,4) ||
           !observedCut)goto done;
        /* The same static viewport can lose its admitted item meshes
         * when the source visibility guard changes. */
        uint16_t savedEye=view.world.lifecycle.status.thievesEyeCount;
        view.world.lifecycle.status.thievesEyeCount=1;
        int guarded=M11_Dm1ModernProgressiveComposeForDisplay(&view,indexed,rgba,sizeof(rgba),4,4);
        view.world.lifecycle.status.thievesEyeCount=savedEye;
        if(!guarded || !observedCut ||
           !M11_Dm1ModernProgressiveComposeForDisplay(&view,indexed,rgba,sizeof(rgba),4,4) ||
           !observedCut)goto done;
        failPresent=1;
        (void)M11_Dm1ModernProgressiveComposeForDisplay(&view,indexed,rgba,sizeof(rgba),4,4);
        failPresent=0;
        if(!M11_Dm1ModernProgressiveComposeForDisplay(&view,indexed,rgba,sizeof(rgba),4,4) ||
           !observedCut)goto done;
        view.world.party.direction=1;
        M11_GameView_Draw(&view,indexed,320,200);
        if(!M11_Dm1ModernProgressiveComposeForDisplay(&view,indexed,rgba,sizeof(rgba),4,4) ||
           !observedCut)goto done;
        /* Both presenters use the same GPU adapter. Switching in either
         * direction must cut, even with an unchanged camera. */
        view.world.party.mapIndex=view.world.newPartyMapIndex=0;
        view.world.party.mapX=0;view.world.party.mapY=5;view.world.party.direction=2;
        M11_GameView_Draw(&view,indexed,320,200);
        dm1_modern_backend_register(render_temporal_gpu,&adapter);
        dm1_modern_backend_register_materials(render_temporal_gpu,&adapter);
        before=presentSuccess;
        if(!M11_MainLoop_TestPresentDm1ModernScene(&view,indexed) ||
           presentSuccess!=before+1 || !observedCut ||
           !M11_MainLoop_TestPresentDm1ModernScene(&view,indexed) ||
           presentSuccess!=before+2 || observedCut)goto done;
        if(!M11_Dm1ModernProgressiveComposeForDisplay(&view,indexed,rgba,sizeof(rgba),4,4) ||
           presentSuccess!=before+3 || !observedCut ||
           !M11_MainLoop_TestPresentDm1ModernScene(&view,indexed) ||
           presentSuccess!=before+4 || !observedCut)goto done;
        failPresent=1;
        (void)M11_MainLoop_TestPresentDm1ModernScene(&view,indexed);
        failPresent=0;
        before=presentSuccess;
        if(!M11_Dm1ModernProgressiveComposeForDisplay(&view,indexed,rgba,sizeof(rgba),4,4) ||
           presentSuccess!=before+1 || !observedCut)goto done;
        dm1_modern_backend_register(NULL,NULL);
        dm1_modern_backend_register_materials(render_gpu,&adapter);
        (void)modern_test_setting("FIRESTAFF_DM1_MODERN_TAA",NULL);
        (void)modern_test_setting("FIRESTAFF_DM1_MODERN_MOTION_BLUR",NULL);
        M11_Dm1ModernProgressiveResetTemporal();
        puts("PC34 progressive GPU temporal history, jitter, blur and cuts verified");
    }
#endif
    /* Keep the established geometry and material controls under fixed
     * room light. Their absolute color thresholds measure projected
     * silhouettes independently of F0337. Test both extremes below. */
    if(!fixed_room_light(1))goto done;
    /* Each native image extends four columns beyond the colored body.
     * Check both the atlas and the actual projected color envelope. */
    static const struct FloorPose {
        int map,x,y,dir,graphic;
        unsigned count,w,h,scale;
        int colorTop,colorBottom,minColorPixels;
    } itemPoses[]={
        {7,30,20,2,567,2,16,17,21,0,15,560},
        {11,27,11,2,566,1,16,18,21,1,16,350},
        {2,27,8,2,526,1,19,13,27,1,12,1400},
        {2,26,19,1,525,1,29,15,21,0,14,800}
    };
    for(unsigned n=0;n<sizeof(itemPoses)/sizeof(itemPoses[0]);n++){
        const struct FloorPose *pose=&itemPoses[n];
        int green=pose->graphic==566;
        view.world.party.mapIndex=view.world.newPartyMapIndex=pose->map;
        view.world.party.mapX=pose->x;view.world.party.mapY=pose->y;
        view.world.party.direction=pose->dir;
        M11_GameView_Draw(&view,indexed,320,200);
        uint64_t creatures=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=renderCalls;
#endif
        if(!M11_Dm1ModernProgressiveComposeWithObjects(&view,indexed,rgba,sizeof(rgba),
           &creatures,&items)||items!=((1u<<pose->count)-1u))goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(gpuTest && renderCalls!=before+1)goto done;
#endif
        for(unsigned j=0;j<pose->count;j++){
            M11_Dm1FloorItemHostPresentationReceipt r;
            uint8_t p[29*18*4];
            unsigned w,h;
            if(!M11_GameView_CopyDm1FloorItemDrawProjectedRgba(&view,j,&r,p,sizeof(p),&w,&h)||
               r.graphicsId!=pose->graphic||r.sourceScaleUnits!=(int)pose->scale||r.sourceMirrored||
               w!=(pose->w*pose->scale+pose->scale/2)/32||
               h!=(pose->h*pose->scale+pose->scale/2)/32)goto done;
            const M11_AssetSlot *asset=M11_AssetLoader_Load(&view.assetLoader,r.graphicsId);
            if(!asset||!asset->pixels||asset->width!=pose->w||asset->height!=pose->h)goto done;
            int left=(int)pose->w,right=-1,top=(int)pose->h,bottom=-1;
            for(int y=0;y<(int)pose->h;y++)for(int x=0;x<(int)pose->w;x++){
                int c=asset->pixels[y*pose->w+x];
                if(!c||c==r.transparentColor)continue;
                if(x<left)left=x;
                if(x>right)right=x;
                if(y<top)top=y;
                if(y>bottom)bottom=y;
            }
            if(left!=0||right!=(int)pose->w-5||top!=pose->colorTop||bottom!=pose->colorBottom)goto done;
            if(r.graphicsId==526 && asset->pixels[8]!=0)goto done; /* Black stem */
            int lo=(int)w*4,hi=-1,pixels=0;
            for(int y=0;y<(int)h*4;y++)for(int x=0;x<(int)w*4;x++){
                const uint8_t *rgb=rgba+((r.destinationY*4+y)*M11_DM1_PROGRESSIVE_WIDTH+r.destinationX*4+x)*4;
                /* The scanned food is brown, the floor nearly grey. */
                if(r.graphicsId==525?2*rgb[0]>3*rgb[2]+30&&rgb[0]>rgb[1]+20:
                   rgb[green]>2*rgb[!green]&&rgb[green]>2*rgb[2]){
                    if(x<lo)lo=x;
                    if(x>hi)hi=x;
                    pixels++;
                }
            }
            int inset=4;
            int edge=(int)(4*w)*(right+1)/(int)pose->w-1;
            if(pixels<pose->minColorPixels||lo>inset||hi<edge-inset||hi>edge+4)goto done;
            printf("G%d %d..%d %d pixels\n",r.graphicsId,lo,hi,pixels);
        }
    }
    /* Unmodified map 11, C06[109]. COORD.C F0635:2355-2357 places the
     * D1 bottom at y=130. F0128:8517-8533 draws the right lanes before
     * the centre wall, leaving only part of each side sprite visible. */
    for(int pose=0;pose<3;pose++){
        static const struct {
            int x,y,row,scale,left,top;
            unsigned width,height,opaque,visible;
        } poses[]={
            {29,29, 8,21, 63,115,42,16,394,394},
            {30,29,10,21,180,115,42,16,394,310},
            {30,28, 7,14,158,100,28,11,182,149}
        };
        static uint8_t owners[224*136],empty[sizeof(rgba)];
        M11_Dm1FloorItemHostPresentationReceipt r;
        uint8_t sprite[42*16*4];
        unsigned w,h,opaque=0,visible=0,stale=0;
        uint64_t creatures=0,items=0;
        view.world.party.mapIndex=view.world.newPartyMapIndex=11;
        view.world.party.mapX=poses[pose].x;view.world.party.mapY=poses[pose].y;
        view.world.party.direction=2;
        M11_GameView_Draw(&view,indexed,320,200);
        if(!M11_GameView_CopyDm1FloorItemDrawProjectedRgba(&view,0,&r,sprite,sizeof(sprite),&w,&h)||
           !r.floorItemLane||r.sourceThing!=0x986d||r.graphicsId!=555||r.sourceCell!=2||
           r.sourceZone!=2500||r.sourceZoneRow!=poses[pose].row||
           r.sourceScaleUnits!=poses[pose].scale||r.destinationX!=poses[pose].left||
           r.destinationY!=poses[pose].top||w!=poses[pose].width||h!=poses[pose].height||
           !M11_GameView_CopyDm1ModernProgressiveItemOwners(&view,owners,sizeof(owners))||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(&view,owner,sizeof(owner)))goto done;
        for(int y=0;y<136;y++)for(int x=0;x<224;x++){
            int u=x-r.destinationX,v=y+33-r.destinationY;
            int keyed=(unsigned)u<w&&(unsigned)v<h&&sprite[(v*w+u)*4+3]!=0;
            unsigned i=y*224+x;
            if(owners[i] && (owners[i]!=1||!keyed))goto done;
            if(keyed && !owners[i] && owner[i]!=1)goto done;
            opaque+=keyed;
            visible+=owners[i];
            if(owners[i])stale=(y+33)*320+x;
        }
        if(opaque!=poses[pose].opaque || visible!=poses[pose].visible)goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=renderCalls;
        greavesVerified=0;
        checkGreaves=pose?owners:NULL;
#endif
        if(!wall_compose(&view,indexed,rgba,sizeof(rgba),&creatures,&items,pose)||
           creatures||items!=1)goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        checkGreaves=NULL;
        if(gpuTest && (renderCalls!=before+1 || (pose && !greavesVerified)))goto done;
#endif
        if(!pose)continue;
        /* A stale native writer must veto the projected layer. */
        uint8_t saved=indexed[stale];
        indexed[stale]=saved==31?16:31;
        int ok=M11_Dm1ModernProgressiveComposeWithObjects(&view,indexed,empty,
            sizeof(empty),&creatures,&items);
        indexed[stale]=saved;
        if(!ok || creatures || items)goto done;

        /* Remove only the real G555 in memory to compare the underlying
         * room. SSAO can darken an adjacent wall by one intensity step.
         * Check every hidden sample, in addition to the exact material
         * masks above. */
        if(!F0515_DUNGEON_UnlinkThingFromList_Compat(view.world.dungeon,view.world.things,
                0x986d,THING_ENDOFLIST,11,29,30))goto done;
        M11_GameView_Draw(&view,indexed,320,200);
        if(!wall_compose(&view,indexed,empty,sizeof(empty),&creatures,&items,1)||
           creatures||items||!F0514_DUNGEON_LinkThingToList_Compat(view.world.dungeon,
                view.world.things,0x986d,THING_ENDOFLIST,11,29,30))goto done;
        unsigned changed=0;
        for(unsigned v=0;v<h*4;v++)for(unsigned u=0;u<w*4;u++){
            unsigned i=(v/4+r.destinationY-33)*224+r.destinationX+u/4;
            unsigned at=((v+4*r.destinationY)*1280+4*r.destinationX+u)*4;
            if(owners[i])changed+=memcmp(rgba+at,empty+at,4)!=0;
            else if(sprite[(v/4*w+u/4)*4+3]){
                for(unsigned c=0;c<3;c++)
                    if(abs((int)rgba[at+c]-empty[at+c])>1)goto done;
            }
        }
        if(changed<visible*10)goto done;
    }
    /* DUNGEON.C G0237:89-98,103. The original Ku Potion and empty
     * flask share their outline. A black cast shadow spans columns
     * 12..15 and should uncover floor instead of shading the mesh. */
    for(int empty=0;empty<2;empty++){
        static uint8_t backdrop[224*136],under[224*136];
        int map=empty?3:4,graphic=empty?579:501;
        view.world.party.mapIndex=view.world.newPartyMapIndex=map;
        view.world.party.mapX=empty?2:8;view.world.party.mapY=empty?18:3;
        view.world.party.direction=1;
        M11_GameView_Draw(&view,indexed,320,200);
        M11_Dm1FloorItemHostPresentationReceipt r;
        uint8_t p[16*18*4];
        unsigned w,h;
        uint64_t creatures=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        if(!M11_GameView_CopyDm1FloorItemDrawProjectedRgba(&view,0,&r,p,sizeof(p),&w,&h) ||
           r.sourceThing!=(empty?0x2004:0xe013) || r.graphicsId!=graphic ||
           w!=13 || h!=15 || r.sourceScaleUnits!=27 || r.transparentColor!=10 || r.sourceMirrored ||
           r.destinationX!=(empty?71:140) || r.destinationY!=131 ||
           !M11_GameView_CopyDm1ModernProgressiveItemOwners(&view,itemWriters,sizeof(itemWriters)) ||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(&view,owner,sizeof(owner)) ||
           !M11_Dm1ModernProgressiveComposeWithObjects(&view,indexed,rgba,sizeof(rgba),
               &creatures,&items) || creatures || items!=1u)goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(gpuTest && presentSuccess!=before+1)goto done;
#endif
        const M11_AssetSlot *asset=M11_AssetLoader_Load(&view.assetLoader,graphic);
        if(!asset||!asset->pixels||asset->width!=16||asset->height!=18)goto done;
        memset(backdrop,0,sizeof(backdrop));memset(under,0,sizeof(under));
        if(!M11_GameView_RestoreDm1ModernItemBackground(
            &view,items,backdrop,under,sizeof(backdrop)))goto done;
        unsigned shadow=0,blue=0,grey=0,cap=0;
        for(unsigned i=0;i<224u*136u;i++){
            if(!itemWriters[i] && (backdrop[i]||under[i]))goto done;
            if(itemWriters[i] && owner[i])goto done;
        }
        for(int y=4;y<=8;y++)for(int x=0;x<10;x++)
            if(x!=6 && (asset->pixels[y*16+x]!=10)!=(x>=4 && x<=7))goto done;
        /* BLTSHRNK.C F0129:1136-1145 samples the source with a Q6
         * half-step. Only projected shadow texels own the restored floor. */
        const unsigned dx=16*64/w,dy=18*64/h;
        for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
            unsigned ix=(r.destinationY-33+y)*224+r.destinationX+x;
            unsigned u=(x*dx+dx/2)/64,v=(y*dy+dy/2)/64;
            int color=asset->pixels[v*16+u];
            if((color!=10)!=(itemWriters[ix]==1))goto done;
            if(u>=12 && color!=10){
                if(color || backdrop[ix]!=2 || under[ix]<16 || under[ix]>31)goto done;
                shadow++;
            }
        }
        for(int y=0;y<60;y++)for(int x=0;x<41;x++){
            const uint8_t *rgb=rgba+((r.destinationY*4+y)*M11_DM1_PROGRESSIVE_WIDTH+r.destinationX*4+x)*4;
            if(y>=29 && 2*rgb[2]>3*rgb[1] && 2*rgb[2]>3*rgb[0])blue++;
            if(y>=29 && rgb[2]+7>rgb[0] && rgb[1]+7>rgb[0] && rgb[0]>48)grey++;
            if(y<8 && 3*rgb[0]>4*rgb[1] && 2*rgb[0]>3*rgb[2] && rgb[0]>30)cap++;
        }
        printf("PC34 G%d blue=%u grey=%u stopper=%u shadow=%u\n",graphic,blue,grey,cap,shadow);
        /* The scanned flask has a slim neck and a small cork. */
        if(shadow!=10 || cap<15 || (empty?(blue>10 || grey<120):blue<800))goto done;
        if(!empty){
            /* The D3L3 field is outside F0128. A field in D2C must
             * still keep this exact item on the original path. */
            unsigned stride=view.world.dungeon->maps[map].height;
            unsigned char *tiles=view.world.dungeon->tiles[map].squareData;
            unsigned remote=11*stride,closeCell=10*stride+3;
            unsigned char saved=tiles[remote],savedClose=tiles[closeCell];
            static uint8_t plain[320*200];
            if((saved>>5)!=DUNGEON_ELEMENT_TELEPORTER)goto done;
            tiles[remote]=(unsigned char)((saved&31u)|(DUNGEON_ELEMENT_CORRIDOR<<5));
            M11_GameView_Draw(&view,plain,320,200);
            tiles[remote]=saved;
            if(memcmp(indexed,plain,sizeof(plain)))goto done;
            tiles[closeCell]=(unsigned char)((savedClose&31u)|(DUNGEON_ELEMENT_TELEPORTER<<5));
            M11_GameView_Draw(&view,plain,320,200);
            int ok=M11_Dm1ModernProgressiveComposeWithObjects(&view,plain,rgba,sizeof(rgba),
                                                             &creatures,&items);
            tiles[closeCell]=savedClose;
            if(!ok || items)goto done;
        }
    }
    /* Map 11 has isolated G653 and G655 Oitu draws. Check both
     * sets of source writes, then the red shell and two green feet. */
    view.world.party.mapIndex=view.world.newPartyMapIndex=11;
    for(int rear=0;rear<2;rear++){
        M11_Dm1CreatureHostPresentationReceipt draw={0};
        unsigned covered=0,shell=0,feet[2]={0};
        int top=169,bottom=0;
        uint64_t mask=0;
        view.world.party.mapX=rear?24:22;view.world.party.mapY=rear?19:11;
        view.world.party.direction=rear?0:2;
        M11_GameView_Draw(&view,indexed,320,200);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&draw);
        if(!draw.valid || draw.creatureType!=21 || draw.groupThing!=(rear?0x1028:0x10ad) ||
           draw.graphicsId!=(rear?655:653) || draw.destinationX!=56 || draw.destinationY!=76 ||
           draw.destinationW!=112 || draw.destinationH!=77 ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(&view,writers,sizeof(writers)) ||
           !M11_Dm1ModernProgressiveComposeWithCreatures(&view,indexed,rgba,sizeof(rgba),&mask) ||
           mask!=1u)goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(gpuTest && (presentSuccess!=before+1 || observedOituMirror!=0))goto done;
#endif
        for(int y=59;y<168;y++)for(int x=45;x<180;x++){
            const uint8_t *c=rgba+((y*4+2)*M11_DM1_PROGRESSIVE_WIDTH+x*4+2)*4;
            if(writers[(y-33)*224+x]==1)covered++;
            if(c[0]>c[1]+30 && c[0]>c[2]+25){
                if(y<top)top=y;
                shell++;
            }
            if(c[1]>c[2]+15 && c[1]>c[0]+15){bottom=y;feet[x>=112]++;}
        }
        printf("PC34 G%d Oitu shell=%u feet=%u,%u rows=%d..%d\n",
               draw.graphicsId,shell,feet[0],feet[1],top,bottom);
        if(covered!=(rear?2537u:2609u) || shell<1100 || feet[0]<16 || feet[1]<16 ||
           top<73 || top>77 || bottom<147 || bottom>153)goto done;
    }
    /* PC34 map 11, (24,13) east and west. The D3L2/R2 sensors
     * have M558=0. G654 changes which fork is closest when mirrored.
     * The items on (21,12) and (27,12) show a strip beside the corner of
     * the D2 wall: 19 and 14 pixels. */
    for(int mirror=0;mirror<2;mirror++){
        static uint8_t pixels[112*81*4],after[224*136];
        M11_Dm1CreatureHostPresentationReceipt draw={0};
        unsigned directions=0xff,w,h,covered=0,protected=0,shell=0,foot=0;
        int dir=mirror?1:3,top=169,bottom=0,edge=224;
        uint64_t creatures=0,items=0;
        view.world.party.mapX=24;view.world.party.mapY=13;
        view.world.party.direction=dir;
        M11_GameView_Draw(&view,indexed,320,200);
        unsigned short sensor=F0511_DUNGEON_GetSquareFirstThing_Compat(
            view.world.dungeon,view.world.things,11,mirror?27:21,11);
        if(sensor!=(mirror?0x0ea0:0x0ea1) ||
           THING_GET_INDEX(sensor)>=(unsigned)view.world.things->sensorCount)goto done;
        struct DungeonSensor_Compat *record=&view.world.things->sensors[THING_GET_INDEX(sensor)];
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        if(record->sensorType!=6 || record->ornamentOrdinal ||
           M11_GameView_GetFloorOrnamentOrdinal(&view,3,mirror?-2:2) ||
           !M11_GameView_CopyDm1CreatureDrawProjectedRgba(
              &view,0,&draw,pixels,sizeof(pixels),&w,&h) ||
           !draw.valid || draw.creatureType!=21 || draw.graphicsId!=654 ||
           draw.groupThing!=(mirror?0x10af:0x10ac) || draw.depthIndex!=0 ||
           draw.mirrored!=mirror || w!=112 || h!=81 ||
           draw.destinationX!=56 || draw.destinationY!=72 ||
           !dm1_v1_dungeon_get_group_directions_f0147_pc34(view.world.things,view.world.creatureAI,
              view.world.creatureAICount,view.world.partyMapIndex,11,THING_GET_INDEX(draw.groupThing),
              &directions) || directions ||
           dm1_modern_creature_draw_facing(21,0,dir,0,draw.graphicsId,draw.mirrored)!=0 ||
           !M11_Render_CopyIndexedPaletteRgb8(palette) ||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(&view,owner,sizeof(owner)) ||
           !M11_GameView_CopyDm1ModernProgressiveItemOwners(&view,itemWriters,sizeof(itemWriters)) ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(&view,writers,sizeof(writers)) ||
           !M11_Dm1ModernProgressiveComposeWithObjects(&view,indexed,rgba,sizeof(rgba),
               &creatures,&items) || creatures!=1 || items ||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(&view,after,sizeof(after)) ||
           memcmp(owner,after,sizeof(after)))goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(gpuTest && (presentSuccess!=before+1 || observedOituMirror!=mirror))goto done;
#endif
        for(int y=33;y<169;y++)for(int x=0;x<224;x++){
            unsigned at=(y-33)*224+x;
            int opaque=x>=56 && x<168 && y>=72 && y<153 &&
                       pixels[((y-72)*112+x-56)*4+3]!=0;
            if(writers[at]!=opaque || (opaque && owner[at]))goto done;
            covered+=opaque;
            if(itemWriters[at]){
                if(writers[at] || owner[at])goto done;
                protected++;
                for(int j=0;j<4;j++)for(int i=0;i<4;i++)
                    if(memcmp(rgba+((y*4+j)*1280+x*4+i)*4,
                       palette[expected_source(indexed,owner,x,y-33,i/2,j/2)],3))goto done;
            }
            const uint8_t *c=rgba+((y*4+2)*1280+x*4+2)*4;
            if(c[0]>c[1]+30 && c[0]>c[2]+25){if(y<top)top=y;shell++;}
            if(y>=144 && c[1]>c[0]+15 && c[1]>c[2]+15){
                if((x>=112)!=mirror)goto done;
                int distance=mirror?223-x:x;
                if(distance<edge)edge=distance;
                bottom=y;foot++;
            }
        }
        printf("PC34 G654 mirror=%d opaque=%u protected=%u shell=%u rows=%d..%d fork=%u edge=%d\n",
               mirror,covered,protected,shell,top,bottom,foot,edge);
        if(covered!=2552 || protected!=(mirror?14u:103u) || shell<1300 ||
           top<69 || top>73 || bottom<149 || bottom>153 || foot<20 || edge<59 || edge>63)goto done;
        if(!mirror){
            /* The D5R2 wall sensors are outside F0128. A changed
             * ornament there must not alter any native pixel. */
            static uint8_t plain[320*200];
            unsigned short far=F0511_DUNGEON_GetSquareFirstThing_Compat(
                view.world.dungeon,view.world.things,11,19,11);
            if(far!=0x8d54 || THING_GET_INDEX(far)>=(unsigned)view.world.things->sensorCount)
                goto done;
            struct DungeonSensor_Compat *remote=&view.world.things->sensors[THING_GET_INDEX(far)];
            if(remote->ornamentOrdinal)goto done;
            remote->ornamentOrdinal=1;
            M11_GameView_Draw(&view,plain,320,200);
            remote->ornamentOrdinal=0;
            if(memcmp(indexed,plain,sizeof(plain)))goto done;
        }
        /* A visible ordinal in this outer lane has no protected mask. */
        record->ornamentOrdinal=1;
        M11_GameView_Draw(&view,indexed,320,200);
        int accepted=M11_Dm1ModernProgressiveComposeWithObjects(&view,indexed,rgba,
            sizeof(rgba),&creatures,&items);
        record->ornamentOrdinal=0;
        if(!accepted || creatures || items)goto done;
    }
    /* PC34 map 11 west edge. F0172 treats (0,11) as a side door.
     * The right-hand strip belongs to the F0151 wall behind it. */
    {
        uint64_t creatures=0,items=0;
        unsigned red=0,blue=0,lo=255,hi=0;
        view.world.party.mapX=1;view.world.party.mapY=12;view.world.party.direction=3;
        M11_GameView_Draw(&view,indexed,320,200);
        M11_Dm1CreatureHostPresentationReceipt draw={0};
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&draw);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        if(view.world.dungeon->tiles[11].squareData[11]!=0x9c ||
           !draw.valid || draw.graphicsId!=654 || draw.groupThing!=0x1088 ||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(&view,owner,sizeof(owner)) ||
           !M11_Dm1ModernProgressiveComposeWithObjects(&view,indexed,rgba,sizeof(rgba),
               &creatures,&items) || creatures!=1 || items)goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(gpuTest && presentSuccess!=before+1)goto done;
#endif
        /* The missing wall previously exposed a constant blue-grey GL
         * clear color. The CPU sampled a distant floor outside the map. */
        for(int y=84*4;y<116*4;y++)for(int x=176*4;x<224*4;x++){
            const uint8_t *c=rgba+(y*1280+x)*4;
            if(owner[(y/4-33)*224+x/4]!=1 || c[3]!=255)goto done;
            if(c[0]<lo)lo=c[0];
            if(c[0]>hi)hi=c[0];
            red+=c[0];blue+=c[2];
        }
        printf("PC34 map 11 west wall red range %u..%u, mean R/B %u/%u\n",
               lo,hi,red/24576u,blue/24576u);
        if(hi-lo<40 || red<blue+10u*24576u)goto done;
    }
    /* PC34 map 11. The five C003 sensors on (24,11) write one D3
     * floor ornament from row 12. On row 13 the same square is
     * outside the F0108 lanes. Compare the actual final F0115 writers
     * with the projection, including the fully hidden G901. */
    for(int row=0;row<3;row++)for(int west=0;west<2;west++){
        static const int sensorIds[]={0x2a3,0x2a2,0x29f,0x286,0x0ad};
        static const unsigned itemMasks[3][2]={{3,1},{1,3},{3,1}};
        static const unsigned itemPixels[3][2]={{307,173},{330,370},{541,166}};
        static const unsigned group[3][2][3]={
            {{0x10ad,0x10ac},{0x10ae,0x10af}},
            {{0x1087,0x10af},{0x1087,0x10ac}},
            {{0x10ac,0x1087,0x10af},{0x10af,0x1087,0x10ac}}};
        /* More Oitu show in the lanes beside these views. The strict
         * presenter shows them too, but not one on a square beside the
         * party, where the edge of the view leaves a strip of its legs. */
        static const int beside[3][2][2][3]={
            {{{0x1087,24,13},{0x10ac,23,13}},{{0x1087,24,13},{0x10af,25,13}}},
            {{{0}}},{{{0x10ad,22,12}},{{0x10ae,26,12}}}};
        const int (*lane)[3]=beside[row][west];
        static const int graphics[]={654,901,900};
        static const unsigned opaque[]={2552,1093,487};
        /* Front to back. The near Oitu of the first views also covers
         * 9 or 6 pixels of a flask. */
        static const unsigned seen[3][2][3]={{{2543,0,0},{2546,0,0}},
            {{2552,502,0},{2552,487,0}},{{2552,502,96},{2552,487,96}}};
        static const unsigned mask[]={1,3,7};
        static const int shellCenter[]={265,475,519};
        static uint8_t plain[320*200],marks[224*136],pixels[112*81*4];
        unsigned count=row+1,itemCount=0,marked=0,changed=0;
        int shell=0,mark=-1;
        uint64_t creatures=0,items=0;
        view.world.party.mapX=24+(west?1:-1)*(row?row:3);
        view.world.party.mapY=row?13:12;
        view.world.party.direction=west?3:1;
        if(lane[0][0]){
            M11_GameView_Draw(&view,indexed,320,200);
            if(M11_GameView_GetDm1CreatureDrawCount()!=count+1+(lane[1][0]!=0) ||
               !M11_Dm1ModernProgressiveComposeWithObjects(&view,indexed,rgba,sizeof(rgba),
                   &creatures,&items) || creatures!=(row?0u:7u) ||
               items!=(row?0u:(1u<<M11_GameView_GetDm1FloorItemDrawCount())-1u))goto done;
            for(int k=0;k<2;k++)if(lane[k][0] &&
               !group_on_floor(&view,lane[k][0],11,lane[k][1],lane[k][2],0))goto done;
        }
        for(int k=0;k<5;k++){
            if(sensorIds[k]>=view.world.things->sensorCount)goto done;
            struct DungeonSensor_Compat *sensor=&view.world.things->sensors[sensorIds[k]];
            if(sensor->sensorType!=3 || sensor->ornamentOrdinal!=2)goto done;
            sensor->ornamentOrdinal=0;
        }
        M11_GameView_Draw(&view,plain,320,200);
        for(int k=0;k<5;k++)view.world.things->sensors[sensorIds[k]].ornamentOrdinal=2;
        M11_GameView_Draw(&view,indexed,320,200);
        memset(marks,0,sizeof(marks));
        if((!row && !M11_GameView_CopyDm1ModernProgressiveFloorOrnaments(
                &view,3,west?1:-1,marks,sizeof(marks))) ||
           M11_GameView_GetDm1CreatureDrawCount()!=count ||
           !M11_Render_CopyIndexedPaletteRgb8(palette) ||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(&view,owner,sizeof(owner)) ||
           !M11_GameView_CopyDm1ModernProgressiveItemOwners(&view,itemWriters,sizeof(itemWriters)) ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(&view,writers,sizeof(writers)))goto done;
        for(unsigned k=0;k<count;k++){
            unsigned depth=count-k-1,w,h,visible=0,nearer=0,back=0,flask=0;
            M11_Dm1CreatureHostPresentationReceipt draw={0};
            if(!M11_GameView_CopyDm1CreatureDrawProjectedRgba(
                   &view,k,&draw,pixels,sizeof(pixels),&w,&h) ||
               !draw.valid || draw.creatureType!=21 || draw.graphicsId!=graphics[depth] ||
               draw.groupThing!=group[row][west][depth] || draw.depthIndex!=(int)depth ||
               draw.mirrored!=!west || draw.destinationX<0 || draw.destinationY<33 ||
               draw.destinationX+w>224 || draw.destinationY+h>169)goto done;
            for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
                if(!pixels[(y*w+x)*4+3])continue;
                int at=(draw.destinationY-33+y)*224+draw.destinationX+x;
                if(writers[at]==k+1)visible++;
                else if(writers[at]>k+1)nearer++;
                /* The near fork passes behind six G566/G567 pixels. */
                else if(!row && !depth && itemWriters[at]==(west?1:2))flask++;
                else if(owner[at])back++;
                else goto done;
            }
            if(visible!=seen[row][west][depth] || visible+nearer+back+flask!=opaque[depth] ||
               flask!=(row || depth?0u:opaque[0]-seen[0][west][0]) || back)goto done;
        }
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        if(!wall_compose(&view,indexed,rgba,sizeof(rgba),&creatures,&items,!row && !west) ||
           creatures!=mask[row] || items!=itemMasks[row][west])goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(gpuTest && presentSuccess!=before+1)goto done;
#endif
        for(int y=33;y<169;y++)for(int x=0;x<224;x++){
            unsigned at=(y-33)*224+x,src=y*320+x;
            if(plain[src]!=indexed[src]){
                if(!marks[at])goto done;
                changed++;
            }
            if(itemWriters[at] || marks[at]){
                if(writers[at])goto done;
                if(marks[at]){
                    if(marks[at]!=indexed[src] || owner[at]!=2 || itemWriters[at])goto done;
                    marked++;mark=(int)src;
                }else{
                    if(owner[at])goto done;
                    itemCount++;
                    if(items & (UINT64_C(1)<<(itemWriters[at]-1u)))continue;
                }
                for(int j=0;j<4;j++)for(int i=0;i<4;i++){
                    int ix=marks[at]?marks[at]:expected_source(indexed,owner,x,y-33,i/2,j/2);
                    if(memcmp(rgba+((y*4+j)*1280+x*4+i)*4,palette[ix],3))goto done;
                }
            }
            /* Far knees remain visible between the nearer pair. */
            if(y>=70 && y<100 && x>=100 && x<124){
                const uint8_t *c=rgba+((y*4+2)*1280+x*4+2)*4;
                if(c[0]>c[1]+30 && c[0]>c[2]+25)shell++;
            }
        }
        printf("PC34 Oitu x=%d mask=%u items=%u marks=%u changed=%u shell=%d\n",
               view.world.party.mapX,mask[row],itemCount,marked,changed,shell);
        if(itemCount!=itemPixels[row][west] || marked!=(row?0u:west?36u:27u) ||
           changed!=(row?0u:west?19u:13u) || abs(shell-shellCenter[row])>20)goto done;
        if(!row){
            /* G551 is partly behind the D0 wall. G566/G567 are on
             * the party square. Check the lit meshes and the contact
             * just below each flask against adjacent bare G78. */
            int tint=0,silver=0,flask=0,helmet=0,stale=-1,foot=0,gap=0;
            uint8_t wall[56][36*4];
            for(int k=0;k<224*136;k++)if(itemWriters[k]){
                int x=k%224,y=k/224+33;
                const uint8_t *p=rgba+(((y*4+2)*1280+x*4+2)*4);
                if(!west && itemWriters[k]==1){
                    helmet++;
                    silver+=p[0]>60 && abs((int)p[0]-p[1])<32 && abs((int)p[0]-p[2])<32;
                }else{
                    if(itemWriters[k]!=(west?1:2))goto done;
                    flask++;
                    tint+=west?p[1]>p[0]+20:p[0]>p[1]+20;
                    stale=y*320+x;
                }
            }
            for(int y=164*4;y<165*4;y++)for(int x=0;x<28;x++){
                int at=(y*1280+x+(west?228:616))*4;
                foot+=rgba[at];
                gap+=rgba[at-48*4];
            }
            if(flask!=173 || tint<70 || !foot || gap-foot<12*28*4)goto done;
            if(!west){
                M11_Dm1FloorItemHostPresentationReceipt helm;
                unsigned w,h,hidden=0;
                if(helmet!=134 || silver<70 ||
                   !M11_GameView_CopyDm1FloorItemDrawProjectedRgba(
                        &view,0,&helm,pixels,sizeof(pixels),&w,&h) ||
                   helm.sourceThing!=0x1870 || helm.graphicsId!=551 ||
                   helm.destinationX!=175 || helm.destinationY!=109 || w!=19 || h!=11)goto done;
                for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
                    int k=(76+y)*224+175+x;
                    if(!pixels[(y*w+x)*4+3] || itemWriters[k]==1)continue;
                    if(owner[k]!=1 || k%224<191)goto done;
                    hidden++;
                }
                if(hidden!=16)goto done;
                for(int y=0;y<56;y++)
                    memcpy(wall[y],rgba+(((107*4+y)*1280+191*4)*4),sizeof(wall[y]));
            }
            /* A stale flask pixel vetoes the item pass alone. The wall
             * beyond the G551 cut must be identical without the mesh. */
            uint8_t saved=indexed[stale];
            indexed[stale]=saved==31?16:31;
            int ok=wall_compose(&view,indexed,rgba,sizeof(rgba),&creatures,&items,!west);
            indexed[stale]=saved;
            if(!ok || creatures!=1 || items)goto done;
            if(!west)for(int y=0;y<56;y++)
                if(memcmp(wall[y],rgba+(((107*4+y)*1280+191*4)*4),sizeof(wall[y])))goto done;
        }
        if(row && !oitu_boot_check(&view,indexed,rgba,itemWriters,creatures,items,row,west))
            goto done;
        if(row==2){
            /* G78 starts at viewport row 39. In both original views
             * this part of the floor is uniformly dark. Sampling the
             * wall underneath produced a bright vertical streak. */
            unsigned upper=0,lower=0;
            for(int y=40;y<56;y++)for(int col=150;col<172;col++){
                int x=west?223-col:col;
                if(owner[y*224+x]!=2 || indexed[(y+33)*320+x]!=16)goto done;
                for(int j=0;j<4;j++)for(int i=0;i<4;i++){
                    const uint8_t *c=rgba+(((y+33)*4+j)*1280+x*4+i)*4;
                    if(c[0]>2 || c[1]>2 || c[2]>2 || c[3]!=255)goto done;
                }
            }
            /* F0104 D0 side wall above and below the physical face.
             * The old constant-V samples gave means of 41 and 113
             * on the mirrored upper margins. */
            for(int y=8;y<27;y++)for(int col=201;col<220;col++){
                int x=west?223-col:col;
                if(owner[y*224+x]!=1 || owner[(y+102)*224+x]!=1)goto done;
                for(int j=0;j<4;j++)for(int i=0;i<4;i++){
                    int pos=(((y+33)*4+j)*1280+x*4+i)*4;
                    upper+=rgba[pos];
                    lower+=rgba[pos+102*4*1280*4];
                }
            }
            upper/=19*19*16;lower/=19*19*16;
            printf("PC34 D0 wall x=%d upper=%u lower=%u\n",view.world.party.mapX,upper,lower);
            if(upper<60 || upper>90 || lower<60 || lower>90)goto done;
        }
        if(!row){
            /* Reject both a stale F0108 pixel and conflicting sensors. */
            if(mark<0)goto done;
            indexed[mark]^=1;
            if(!M11_Dm1ModernProgressiveComposeWithObjects(&view,indexed,rgba,sizeof(rgba),
                &creatures,&items) || creatures || items)goto done;
            indexed[mark]^=1;
            view.world.things->sensors[sensorIds[0]].ornamentOrdinal=1;
            M11_GameView_Draw(&view,indexed,320,200);
            int accepted=M11_Dm1ModernProgressiveComposeWithObjects(&view,indexed,rgba,
                sizeof(rgba),&creatures,&items);
            view.world.things->sensors[sensorIds[0]].ornamentOrdinal=2;
            if(!accepted || creatures || items)goto done;
        }
        for(int k=0;k<2;k++)if(lane[k][0] &&
           !group_on_floor(&view,lane[k][0],11,lane[k][1],lane[k][2],1))goto done;
    }
    if(!fixed_room_light(0))goto done;
    /* The same map 11 (26,13,W) with its unmodified LIGHT5 palette.
     * Sample the G654 shell, G580 boots and G78 floor. Dimming the
     * static stone alone leaves brilliant orange legs in the dark. */
    {
        uint64_t creatures=0,items=0;
        if(M11_GameView_GetDungeonPaletteIndex(&view)!=5 ||
           !M11_Dm1ModernProgressiveComposeWithObjects(&view,indexed,rgba,sizeof(rgba),
                 &creatures,&items) || creatures!=7 || items!=1)goto done;
        static const int patches[][6]={{360,260,160,64,21,31},
            {185,285,50,17,3,11},{430,425,118,54,11,21}};
        for(unsigned n=0;n<3;n++){
            const int *p=patches[n];
            int sum=0;
            for(int y=p[1];y<p[1]+p[3];y++)for(int x=p[0];x<p[0]+p[2];x++)
                sum+=rgba[((y+132)*1280+x)*4];
            int red=sum/(p[2]*p[3]);
            printf("PC34 LIGHT5 patch=%u red=%d\n",n,red);
            if(red<p[4] || red>p[5])goto done;
        }
    }
    /* Same map 11 (26,13,W) at LIGHT0. Raise only magical light
     * for this controlled comparison. G78 dithers three native
     * indices across the floor to the right of G580. */
    {
        int light=view.world.magic.magicalLightAmount;
        uint8_t bright[256][3];
        uint64_t creatures=0,items=0;
        unsigned total=0,dx=0,dy=0,native[16]={0};
        view.world.magic.magicalLightAmount=99;
        if(M11_GameView_GetDungeonPaletteIndex(&view)!=0 ||
           !dm1_viewport_3d_build_pc34_indexed_palette_for_map(
                0,&view.world.dungeon->maps[11],bright) ||
           M11_Render_SetIndexedPaletteRgb6(bright)!=M11_RENDER_OK ||
           !group_on_floor(&view,0x10ae,11,26,12,0))goto done;
        M11_GameView_Draw(&view,indexed,320,200);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        if(!M11_GameView_CopyDm1ModernProgressiveOwnership(&view,owner,sizeof(owner)) ||
           !M11_Dm1ModernProgressiveComposeWithObjects(&view,indexed,rgba,sizeof(rgba),
                 &creatures,&items) || creatures!=7 || items!=1)goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(gpuTest && presentSuccess!=before+1)goto done;
#endif
        for(int y=94;y<106;y++)for(int x=64;x<80;x++){
            unsigned index=indexed[y*320+x];
            if(owner[(y-33)*224+x]!=2 || index<16 || index>=32)goto done;
            native[index-16]++;
        }
        if(native[0]!=111 || native[1]!=17 || native[12]!=64)goto done;
        for(int y=376;y<424;y++)for(int x=256;x<320;x++){
            const uint8_t *c=rgba+(y*1280+x)*4;
            total+=c[0];
            if(x>256)dx+=abs(c[0]-c[-4]);
            if(y>376)dy+=abs(c[0]-c[-1280*4]);
        }
        /* Preserve the gradient while rejecting native checker blocks
         * and the old CPU vertical blur on a stationary camera. */
        printf("PC34 LIGHT0 horizon sum=%u dx=%u dy=%u\n",total,dx,dy);
        if(total<100000 || total>120000 || dx>2000 || dy<2500 || dy>5500)goto done;
        /* A bevel through the center of the Oitu shadow used to leak
         * a line of fully lit floor between two shaded neighbours. */
        unsigned leaks=0,receivers=0;
        for(int y=504;y<610;y++)for(int x=401;x<479;x++){
            if(owner[(y/4-33)*224+x/4]!=2)continue;
            const uint8_t *c=rgba+(y*1280+x)*4;
            if(c[0]>c[-4]+14 && c[0]>c[4]+14)leaks++;
            receivers++;
        }
        printf("PC34 LIGHT0 Oitu floor samples=%u isolated highlights=%u\n",receivers,leaks);
        if(receivers<7000 || leaks>3)goto done;
        /* G78 has a horizontal crack at y=158..159 and an unbroken
         * face below it. A generated joint used to split that face
         * at x=111..112, dropping red by 24 against its neighbours. */
        int center=0,sides=0,crack=0;
        for(int y=158;y<165;y++)for(int x=107;x<116;x++){
            unsigned index=indexed[y*320+x];
            if(owner[(y-33)*224+x]!=2 ||
               (y<160 ? index!=17 && index!=18 : index!=29 && index!=31))goto done;
            for(int j=0;j<4;j++)for(int i=0;i<4;i++){
                unsigned r=rgba[((y*4+j)*1280+x*4+i)*4];
                if(x==111 || x==112){
                    if(y<160)crack+=r;
                    else center+=r;
                }else if(y>=160 && (x<109 || x>=114))sides+=r;
            }
        }
        center/=5*2*16;sides/=5*4*16;crack/=2*2*16;
        printf("PC34 LIGHT0 G78 face=%d sides=%d crack=%d\n",center,sides,crack);
        if(abs(center-sides)>10 || center-crack<15)goto done;
        view.world.magic.magicalLightAmount=light;
        if(!group_on_floor(&view,0x10ae,11,26,12,1))goto done;
        if(M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK)goto done;
    }
    if(!fixed_room_light(1))goto done;
    /* The map 2 Trolin has a raised club to the right of its head.
     * Sample the projected tip and feet as well as native owner coverage. */
    view.world.party.mapIndex=view.world.newPartyMapIndex=2;
    view.world.party.mapX=1;view.world.party.mapY=15;view.world.party.direction=2;
    M11_GameView_Draw(&view,indexed,320,200);
    {
        M11_Dm1CreatureHostPresentationReceipt draw={0};
        uint64_t mask=0;
        unsigned covered=0,blue=0,green=0,wood=0;
        int top=169,bottom=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&draw);
        if(!draw.valid || draw.groupThing!=0x109f || draw.creatureType!=16 ||
           draw.graphicsId!=635 || draw.destinationX!=80 || draw.destinationY!=62 ||
           draw.destinationW!=64 || draw.destinationH!=83 ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(&view,writers,sizeof(writers)) ||
           !M11_Dm1ModernProgressiveComposeWithCreatures(&view,indexed,rgba,sizeof(rgba),&mask) ||
           mask!=1u)goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(gpuTest && presentSuccess!=before+1)goto done;
#endif
        for(int y=40;y<160;y++)for(int x=80;x<144;x++){
            const uint8_t *c=rgba+((y*4+2)*M11_DM1_PROGRESSIVE_WIDTH+x*4+2)*4;
            if(writers[(y-33)*224+x]==1)covered++;
            if(y<85 && x>112 && c[0]>c[1]+18 && c[1]>c[2]+7){
                if(y<top)top=y;
                wood++;
            }
            if(y>125 && c[1]>c[2]+10 && c[1]>c[0]+15){bottom=y;green++;}
            if(c[2]>c[1]+25 && c[2]>c[0]+10)blue++;
        }
        printf("PC34 G635 verified %u blue, %u green, %u wood samples in rows %d..%d\n",
               blue,green,wood,top,bottom);
        if(covered!=2522 || blue<900 || green<110 || wood<70 ||
           top<59 || top>63 || bottom<140 || bottom>145)goto done;
    }
    /* In the default cellar, use LIGHT0 for both views of the same
     * map 2 group. Control the attack cue for the indexed draw and
     * the matching active aspect for the mesh. The club must leave
     * the area above the head and enter the area beside the chest. */
    {
        int n=view.world.creatureAICount,light=view.world.magic.magicalLightAmount;
        int cue=view.attackCueCreatureType,partyMap=view.world.partyMapIndex;
        if(n<0 || n>=GAMEWORLD_CREATURE_AI_CAPACITY || view.attackCueTimer ||
           !fixed_room_light(0))goto done;
        struct CreatureAIState_Compat saved=view.world.creatureAI[n];
        view.world.magic.magicalLightAmount=99;
        view.world.creatureAI[n]=(struct CreatureAIState_Compat){
            .reserved0=0x9f,.creatureType=16,.groupMapIndex=2,.groupMapX=1,.groupMapY=16,
            .groupCells=view.world.things->groups[0x9f].cells};
        view.world.creatureAICount=n+1;
        view.world.partyMapIndex=2; /* F0145/F0147: ACTIVE counts on the party map. */
        view.attackCueCreatureType=16;
        /* G637 keeps the free hand low and lifts the trailing foot.
         * Turn only this off-map group via F0148, keeping the raw
         * record and its decoded direction in sync. */
        for(int pose=0;pose<3;pose++){
            int strike=pose==1,rear=pose==2;
            if(rear && !dm1_v1_dungeon_set_group_directions_f0148_pc34(
               view.world.things,view.world.creatureAI,n+1,view.world.partyMapIndex,2,0x9f,2))goto done;
            M11_Dm1CreatureHostPresentationReceipt draw={0};
            uint64_t mask=0;
            unsigned covered=0,raised=0,lowered=0;
            view.attackCueTimer=strike;
            view.world.creatureAI[n].aspect[0]=strike?DM1_CREATURE_ASPECT_IS_ATTACKING:0;
            M11_GameView_Draw(&view,indexed,320,200);
            M11_GameView_GetDm1CreatureHostPresentationReceipt(&draw);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            int before=presentSuccess;
#endif
            if(!draw.valid || draw.groupThing!=0x109f || draw.creatureType!=16 ||
               draw.graphicsId!=(strike?638:rear?637:635) || draw.destinationY!=(strike?71:62) ||
               draw.destinationW!=64 || draw.destinationH!=(strike?74:83) ||
               !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(&view,writers,sizeof(writers)))goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            silhouetteWriters=writers;
#endif
            if(!M11_Dm1ModernProgressiveComposeWithCreatures(&view,indexed,rgba,sizeof(rgba),&mask) ||
               mask!=1u)goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            silhouetteWriters=NULL;
            if(gpuTest && presentSuccess!=before+1)goto done;
#endif
            for(unsigned k=0;k<sizeof(writers);k++)covered+=writers[k]==1;
            if(rear){
                if(covered!=2348 || !dm1_v1_dungeon_set_group_directions_f0148_pc34(
                   view.world.things,view.world.creatureAI,n+1,view.world.partyMapIndex,2,0x9f,0))goto done;
                printf("PC34 G637 Trolin rear source=%u\n",covered);
                continue;
            }
            for(int y=59;y<111;y++)for(int x=123;x<145;x++){
                const uint8_t *c=rgba+((y*4+2)*M11_DM1_PROGRESSIVE_WIDTH+x*4+2)*4;
                if(4*c[0]<=5*c[1] || 10*c[1]<=11*c[2])continue;
                if(x<136 && y<76)raised++;
                if(x>=130 && y>=86)lowered++;
            }
            printf("PC34 G%d Trolin source=%u club above=%u beside=%u\n",
                   draw.graphicsId,covered,raised,lowered);
            if(covered!=(strike?2527u:2522u) ||
               (strike?lowered<raised+64:raised<lowered+64))goto done;
        }
        view.world.creatureAI[n]=saved;
        view.world.creatureAICount=n;view.world.partyMapIndex=partyMap;
        view.attackCueTimer=0;view.attackCueCreatureType=cue;
        view.world.magic.magicalLightAmount=light;
        if(!fixed_room_light(1))goto done;
    }
    /* The northbound Trolins face left from the eastward camera. */
    for(int i=0;i<3;i++){
        int mirror=i==0,depth=i==2,dir=mirror?1:3;
        unsigned directions=0xff;
        uint64_t mask=0;
        view.world.party.mapX=mirror?29:20+depth;
        view.world.party.mapY=mirror?19:20+depth;
        view.world.party.direction=dir;
        /* Three Mummies show on the left behind the near Trolins. */
        if(i==1 && !group_on_floor(&view,0x1012,2,17,21,0))goto done;
        M11_GameView_Draw(&view,indexed,320,200);
        if(i==1 && !group_on_floor(&view,0x1012,2,17,21,1))goto done;
        M11_Dm1CreatureHostPresentationReceipt draw={0};
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&draw);
        if(!draw.valid || draw.creatureType!=16 || draw.graphicsId!=(depth?865:636) ||
           draw.groupThing!=(mirror?0x1016:0x1011) || draw.depthIndex!=depth ||
           draw.mirrored!=mirror ||
           !dm1_v1_dungeon_get_group_directions_f0147_pc34(view.world.things,view.world.creatureAI,
              view.world.creatureAICount,view.world.partyMapIndex,2,THING_GET_INDEX(draw.groupThing),
              &directions) || directions ||
           dm1_modern_creature_draw_facing(16,0,dir,depth,draw.graphicsId,draw.mirrored)!=0 ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(&view,writers,sizeof(writers)))goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
        if(!depth)silhouetteWriters=writers;
#endif
        if(!M11_Dm1ModernProgressiveComposeWithCreatures(&view,indexed,rgba,sizeof(rgba),&mask) ||
           mask!=3u)goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        silhouetteWriters=NULL;
        if(gpuTest && presentSuccess!=before+1)goto done;
#endif
        printf("PC34 G%d Trolin profile verified at D%d mirror=%d\n",draw.graphicsId,1+depth,mirror);
    }
    /* G627-G630 have different frame widths. Verify the painted extents
     * with an off-map G629 asset control. No map-entry tick has made
     * the pair active here. vexirk_lateral_check covers live D1R. */
    view.world.party.mapIndex=view.world.newPartyMapIndex=8;
    view.world.party.mapX=5;view.world.party.mapY=8;view.world.party.direction=0;
    M11_GameView_Draw(&view,indexed,320,200);
    {
        M11_Dm1CreatureHostPresentationReceipt draw={0};
        uint64_t mask=0;
        unsigned covered=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&draw);
        if(!draw.valid || draw.groupThing!=0x1049 || draw.creatureType!=14 ||
           draw.graphicsId!=629 || draw.destinationX!=109 || draw.destinationY!=91 ||
           draw.destinationW!=64 || draw.destinationH!=49 ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(&view,writers,sizeof(writers)) ||
           !M11_Dm1ModernProgressiveComposeWithCreatures(&view,indexed,rgba,sizeof(rgba),&mask) ||
           mask!=3u)goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(gpuTest && presentSuccess!=before+1)goto done;
#endif
        for(int pose=0;pose<4;pose++){
            static const int span[4]={30,29,30,60};
            const M11_AssetSlot *asset=M11_AssetLoader_Load(&view.assetLoader,627+pose);
            if(!asset||!asset->pixels||asset->width!=(pose==1?32:64)||
               asset->height!=(pose==3?56:49))goto done;
            int left=64,right=-1;
            for(int y=0;y<asset->height;y++)for(int x=0;x<asset->width;x++){
                if(asset->pixels[y*asset->width+x]==4)continue;
                if(x<left)left=x;
                if(x>right)right=x;
            }
            if(right-left+1!=span[pose])goto done;
        }
        for(unsigned i=0;i<sizeof(writers);i++)covered+=writers[i]!=0;
        if(covered!=2180)goto done;
        for(int side=0;side<2;side++){
            int left=224,right=-1;
            for(int y=91;y<140;y++)for(int x=51+61*side;x<112+61*side;x++){
                const uint8_t *rgb=rgba+((y*4+2)*M11_DM1_PROGRESSIVE_WIDTH+x*4+2)*4;
                if(rgb[0]<=rgb[1]+32 || rgb[1]<=rgb[2]+4)continue;
                if(x<left)left=x;
                if(x>right)right=x;
            }
            int width=right-left+1;
            if(width<27 || width>36)goto done;
            printf("PC34 G629 robe %d spans %d columns\n",side,width);
        }
    }
    /* Off-map GROUP control without ACTIVE. The map-entry case above
     * checks both reflections and the surge with a live source slot. */
    view.world.party.mapIndex=view.world.newPartyMapIndex=10;
    view.world.party.mapX=8;view.world.party.mapY=28;view.world.party.direction=3;
    M11_GameView_Draw(&view,indexed,320,200);
    {
        M11_Dm1CreatureHostPresentationReceipt draw={0};
        uint64_t mask=0;
        unsigned covered=0,violet=0,blue=0,navy=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&draw);
        if(!draw.valid || draw.groupThing!=0x1096 || draw.creatureType!=20 ||
           draw.graphicsId!=651 || draw.destinationX!=56 || draw.destinationY!=126 ||
           draw.destinationW!=112 || draw.destinationH!=27 ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(&view,writers,sizeof(writers)) ||
           !M11_Dm1ModernProgressiveComposeWithCreatures(&view,indexed,rgba,sizeof(rgba),&mask) ||
           mask!=1u)goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(gpuTest && presentSuccess!=before+1)goto done;
#endif
        for(int g=651;g<=652;g++){
            const M11_AssetSlot *asset=M11_AssetLoader_Load(&view.assetLoader,g);
            if(!asset||!asset->pixels||asset->width!=112||asset->height!=(g==651?27:80))goto done;
            int left=112,right=-1;
            for(int y=0;y<asset->height;y++)for(int x=0;x<112;x++){
                if(asset->pixels[y*112+x]==4)continue;
                if(x<left)left=x;
                if(x>right)right=x;
            }
            if(left!=(g==651?10:16)||right!=(g==651?104:100))goto done;
        }
        int bottom=0;
        for(int y=125;y<169;y++)for(int x=56;x<168;x++){
            const uint8_t *pixel=rgba+((y*4+2)*M11_DM1_PROGRESSIVE_WIDTH+x*4+2)*4;
            if(pixel[2]>pixel[1]+25)bottom=y;
            if(writers[(y-33)*224+x]!=1)continue;
            if(pixel[2]>pixel[1]+25 && pixel[0]>pixel[1]+34)violet++;
            if(pixel[2]>pixel[1]+27 && pixel[2]>pixel[0]+15){
                blue++;
                if(pixel[2]<160)navy++;
            }
            covered++;
        }
        printf("PC34 G651 blue %u navy %u violet %u rim row %d\n",blue,navy,violet,bottom);
        /* Check the two blues and the height of the resting rim. */
        if(covered!=1288 || violet>12 || blue<660 || navy<120 || bottom<149 || bottom>152)goto done;
    }
    /* A single G603 Screamer in the westward corridor. Its head and
     * branching collar sit above the root fan in a 64 by 60 source draw. */
    view.world.party.mapIndex=view.world.newPartyMapIndex=1;
    view.world.party.mapX=6;view.world.party.mapY=24;view.world.party.direction=3;
    M11_GameView_Draw(&view,indexed,320,200);
    {
        M11_Dm1CreatureHostPresentationReceipt draw={0};
        uint64_t mask=0;
        unsigned covered=0,green=0,roots=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&draw);
        if(!draw.valid || draw.groupThing!=0x109a || draw.creatureType!=6 ||
           draw.graphicsId!=603 || draw.destinationX!=80 || draw.destinationY!=85 ||
           draw.destinationW!=64 || draw.destinationH!=60 ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(&view,writers,sizeof(writers)) ||
           !M11_Dm1ModernProgressiveComposeWithCreatures(&view,indexed,rgba,sizeof(rgba),&mask) ||
           mask!=1u)goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(gpuTest && presentSuccess!=before+1)goto done;
#endif
        for(int y=85;y<145;y++)for(int x=80;x<144;x++){
            if(writers[(y-33)*224+x]!=1)continue;
            const uint8_t *pixel=rgba+((y*4+2)*M11_DM1_PROGRESSIVE_WIDTH+x*4+2)*4;
            if(y<108 && pixel[1]>pixel[0]+22 && pixel[1]>pixel[2]+22)green++;
            if(y>115 && pixel[0]>pixel[1]+24 && pixel[1]>pixel[2]+8)roots++;
            covered++;
        }
        if(covered!=2014 || green<400 || roots<250)goto done;
        printf("PC34 G603 verified %u crown and %u root samples\n",green,roots);
    }
    for(int map=0;map<2;map++){
        const struct DungeonMapDesc_Compat *m=&view.world.dungeon->maps[map];
        for(int x=0;x<m->width;x+=4)for(int y=0;y<m->height;y+=4){
            if((view.world.dungeon->tiles[map].squareData[x*m->height+y]>>5)
                !=DUNGEON_ELEMENT_CORRIDOR) continue;
            for(int dir=0;dir<4;dir++){
                uint64_t drawMask=0,itemMask=0;
                int panel=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
                int priorRenderCalls=renderCalls,priorPresentCalls=presentCalls;
                int priorPresentSuccess=presentSuccess;
#endif
                view.world.party.mapIndex=map;view.world.newPartyMapIndex=map;
                view.world.party.mapX=x;view.world.party.mapY=y;
                view.world.party.direction=dir;
                M11_GameView_Draw(&view,indexed,320,200);
                if(!M11_Render_CopyIndexedPaletteRgb8(palette) ||
                   !M11_GameView_CopyDm1ModernProgressiveOwnership(
                        &view,owner,sizeof(owner)) ||
                   !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(
                        &view,writers,sizeof(writers)) ||
                   !M11_GameView_CopyDm1ModernProgressiveItemOwners(
                        &view,itemWriters,sizeof(itemWriters)) ||
                   !M11_GameView_CopyDm1ModernProgressiveDoorOwners(
                        &view,doorWriters,sizeof(doorWriters)) ||
                   !M11_Dm1ModernProgressiveComposeWithPanels(
                        &view,indexed,rgba,sizeof(rgba),&drawMask,&itemMask,&panel)) goto done;
                meshFrames+=drawMask!=0;
                for(int sy=0;sy<136;sy++)for(int sx=0;sx<224;sx++){
                    const uint8_t *pixel=rgba+((sy+33)*4*M11_DM1_PROGRESSIVE_WIDTH+sx*4)*4;
                    unsigned ix=indexed[(sy+33)*320+sx];
                    int diff=memcmp(pixel,palette[ix],3)!=0;
                    if(!owner[sy*224+sx]){
                        unsigned writer=writers[sy*224+sx];
                        unsigned itemWriter=itemWriters[sy*224+sx];
                        if((panel && doorWriters[sy*224+sx]) ||
                           (writer && writer<=64 && (drawMask & (UINT64_C(1)<<(writer-1)))) ||
                           (itemWriter && itemWriter<=64 && (itemMask & (UINT64_C(1)<<(itemWriter-1))))){
                            meshPixels++; continue;
                        }
                        sourcePixels++;
                        for(int yy=0;yy<4;yy++)for(int xx=0;xx<4;xx++){
                            unsigned expected=expected_source(indexed,owner,
                                sx,sy,xx/2,yy/2);
                            substitutions+=expected!=ix;
                            if(memcmp(pixel+(yy*M11_DM1_PROGRESSIVE_WIDTH+xx)*4,
                                      palette[expected],3)) goto done;
                        }
                    }else modernPixels+=diff!=0;
                }
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
                if(gpuTest && drawMask){
                    if(renderCalls!=priorRenderCalls+1 ||
                       presentCalls!=priorPresentCalls+1 ||
                       presentSuccess!=priorPresentSuccess+1) goto done;
                    /* A failed GPU present must rebuild the full CPU frame. */
                    failPresent=1;
                    if(!M11_Dm1ModernProgressiveCompose(
                        &view,indexed,rgba,sizeof(rgba)) ||
                       renderCalls!=priorRenderCalls+2 ||
                       presentCalls!=priorPresentCalls+2 ||
                       presentSuccess!=priorPresentSuccess+1)
                        goto done;
                    for(int sy=0;sy<136;sy++)for(int sx=0;sx<224;sx++)
                        if(!owner[sy*224+sx] && !(writers[sy*224+sx] &&
                            (drawMask & (UINT64_C(1)<<(writers[sy*224+sx]-1)))) &&
                            !(itemWriters[sy*224+sx] &&
                            (itemMask & (UINT64_C(1)<<(itemWriters[sy*224+sx]-1))))){
                            const uint8_t *pixel=rgba+((sy+33)*4*
                                M11_DM1_PROGRESSIVE_WIDTH+sx*4)*4;
                            if(memcmp(pixel,palette[expected_source(indexed,owner,sx,sy,0,0)],3))
                                goto done;
                        }
                    dm1_modern_backend_register_materials(NULL,NULL);
                    dm1_modern_backend_register_present(NULL,NULL);
                    dm1_modern_gl_adapter_destroy(&adapter);
                    gpuTest=0;
                }
#endif
                if(drawMask || itemMask){
                    uint64_t rejected=UINT64_MAX;
                    /* An unsupported overlay must retain every original
                     * creature pixel even when the previous page was valid. */
                    unsigned savedEye=view.world.lifecycle.status.thievesEyeCount;
                    view.world.lifecycle.status.thievesEyeCount=1;
                    uint64_t rejectedItem=UINT64_MAX;
                    if(!M11_Dm1ModernProgressiveComposeWithObjects(
                        &view,indexed,rgba,sizeof(rgba),&rejected,&rejectedItem) ||
                        rejected || rejectedItem)
                        goto done;
                    for(int sy=0;sy<136;sy++)for(int sx=0;sx<224;sx++)
                        if(!owner[sy*224+sx]){
                            const uint8_t *pixel=rgba+((sy+33)*4*
                                M11_DM1_PROGRESSIVE_WIDTH+sx*4)*4;
                            for(int yy=0;yy<4;yy++)for(int xx=0;xx<4;xx++)
                                if(memcmp(pixel+(yy*M11_DM1_PROGRESSIVE_WIDTH+xx)*4,
                                    palette[expected_source(indexed,owner,sx,sy,xx/2,yy/2)],3))
                                    goto done;
                        }
                    view.world.lifecycle.status.thievesEyeCount=savedEye;
                }
                /* A changed pose cannot reuse the previous writer page. */
                view.world.party.direction=(dir+1)&3;
                if(M11_GameView_CopyDm1ModernProgressiveOwnership(
                    &view,owner,sizeof(owner)) ||
                   M11_Dm1ModernProgressiveCompose(
                    &view,indexed,rgba,sizeof(rgba))) goto done;
                view.world.party.direction=dir;
                view.presentationMode=M12_PRESENTATION_V1_ORIGINAL;
                if(M11_Dm1ModernProgressiveCompose(
                    &view,indexed,rgba,sizeof(rgba))) goto done;
                view.presentationMode=M12_PRESENTATION_V22_MODERN;
                frames++;
            }
        }
    }
    /* Map 1 contains a four-member group visible from this corridor.
     * Each final writer must remain distinct, including overlapping draws. */
    view.world.party.mapIndex=1;view.world.newPartyMapIndex=1;
    view.world.party.mapX=20;view.world.party.mapY=28;
    view.world.party.direction=2;
    M11_GameView_Draw(&view,indexed,320,200);
    {
        uint64_t mask=0;
        if(!M11_GameView_CopyDm1ModernProgressiveOwnership(&view,owner,sizeof(owner)) ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(&view,writers,sizeof(writers)) ||
           !M11_Dm1ModernProgressiveComposeWithCreatures(&view,indexed,rgba,sizeof(rgba),&mask) ||
           (mask & 15u)!=15u) goto done;
        uint64_t seen=0;
        for(int sy=0;sy<136;sy++)for(int sx=0;sx<224;sx++){
            unsigned writer=writers[sy*224+sx];
            if(writer && writer<=64 && (mask & (UINT64_C(1)<<(writer-1))))
                seen|=1u<<(writer-1);
            else if(!owner[sy*224+sx]){
                const uint8_t *pixel=rgba+((sy+33)*4*M11_DM1_PROGRESSIVE_WIDTH+sx*4)*4;
                for(int yy=0;yy<4;yy++)for(int xx=0;xx<4;xx++)
                    if(memcmp(pixel+(yy*M11_DM1_PROGRESSIVE_WIDTH+xx)*4,
                        palette[expected_source(indexed,owner,sx,sy,xx/2,yy/2)],3))
                        goto done;
            }
        }
        if((seen & 15u)!=15u)goto done;
        multiFrames++;
    }
    /* G617/G827 Black Flame, G658/G909 Demons and G823 Mummies. Suppress only
     * the visual ordinal to count the equal-color writes F0108 still owns. */
    static const struct {
        int map,x,y,dir,depth,side,graphic,members;
        unsigned sensor,ordinal,marks,changes,coverage;
    } floorPoses[]={
        /* F0115 cuts G617 to a strip at the view edge. */
        {12,13,4,0,1,1,617,1,0x0dd0,1,196,169,19},
        {12,17,15,2,1,-1,617,1,0x0dcf,1,179,152,70},
        {12,16,2,3,2,-1,827,1,0x0dd0,1,176,127,861},
        {12,16,4,3,2,1,827,1,0x0dd0,1,181,124,861},
        {12,18,5,1,1,-1,658,2,0x0d5d,1,206,179,4265},
        {12,17,5,1,2,-1,909,2,0x0d5d,1,374,294,1730},
        {7,1,27,0,1,1,823,4,0x0ce0,5,208,128,1888}
    };
    for(unsigned pose=0;pose<sizeof(floorPoses)/sizeof(floorPoses[0]);pose++){
        static uint8_t plain[320*200],floorMarks[224*136],after[224*136];
        static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
        int map=floorPoses[pose].map,dir=floorPoses[pose].dir,right=(dir+1)&3;
        int depth=floorPoses[pose].depth,side=floorPoses[pose].side;
        uint64_t creatures=0,items=0,expected=(UINT64_C(1)<<floorPoses[pose].members)-1u;
        view.world.party.mapIndex=view.world.newPartyMapIndex=map;
        view.world.party.mapX=floorPoses[pose].x;
        view.world.party.mapY=floorPoses[pose].y;
        view.world.party.direction=dir;
        unsigned short sensor=F0511_DUNGEON_GetSquareFirstThing_Compat(
            view.world.dungeon,view.world.things,map,
            view.world.party.mapX+depth*dx[dir]+side*dx[right],
            view.world.party.mapY+depth*dy[dir]+side*dy[right]);
        if(sensor!=floorPoses[pose].sensor || !view.world.things->sensors ||
           THING_GET_INDEX(sensor)>=(unsigned)view.world.things->sensorCount)goto done;
        struct DungeonSensor_Compat *record=&view.world.things->sensors[THING_GET_INDEX(sensor)];
        if(record->ornamentOrdinal!=floorPoses[pose].ordinal)goto done;
        record->ornamentOrdinal=0;
        M11_GameView_Draw(&view,plain,320,200);
        record->ornamentOrdinal=(uint8_t)floorPoses[pose].ordinal;
        M11_GameView_Draw(&view,indexed,320,200);
        M11_Dm1CreatureHostPresentationReceipt draw={0};
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&draw);
        if(!draw.valid || draw.graphicsId!=floorPoses[pose].graphic ||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(&view,owner,sizeof(owner)) ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(&view,writers,sizeof(writers)) ||
           !M11_GameView_CopyDm1ModernProgressiveFloorOrnaments(&view,depth,side,floorMarks,sizeof(floorMarks)) ||
           !M11_Dm1ModernProgressiveComposeWithObjects(&view,indexed,rgba,sizeof(rgba),
                &creatures,&items) || creatures!=expected || items ||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(&view,after,sizeof(after)) ||
           memcmp(owner,after,sizeof(owner)))goto done;
        unsigned marked=0,changed=0,covered=0,first=0;
        for(unsigned i=0;i<224*136;i++){
            unsigned ix=(i/224+33)*320+i%224;
            covered+=writers[i]!=0;
            if(floorMarks[i]){
                if(writers[i] || owner[i]!=2 || floorMarks[i]!=indexed[ix])goto done;
                if(!marked)first=ix;
                marked++;
            }else if(plain[ix]!=indexed[ix])goto done;
            changed+=plain[ix]!=indexed[ix];
        }
        if(marked!=floorPoses[pose].marks || changed!=floorPoses[pose].changes ||
           covered!=floorPoses[pose].coverage)goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")){
            int before=presentSuccess;
            dm1_modern_backend_register_materials(render_gpu,&adapter);
            dm1_modern_backend_register_present(present_gpu,&adapter);
            failPresent=0;
            ornamentCreatures=floorPoses[pose].members;
            checkOrnament=floorMarks;
            if(!M11_Dm1ModernProgressiveComposeWithObjects(&view,indexed,rgba,sizeof(rgba),
                &creatures,&items) || creatures!=expected || items || presentSuccess!=before+1)goto done;
            checkOrnament=NULL;
            dm1_modern_backend_register_materials(NULL,NULL);
            dm1_modern_backend_register_present(NULL,NULL);
            dm1_modern_gl_adapter_destroy(&adapter);
        }
#endif
        if(draw.graphicsId==909){
            /* The remote D3R4 sensor falls beyond F0128's draw plan.
             * Removing its ornament must have no effect on any pixel. */
            unsigned extra=F0511_DUNGEON_GetSquareFirstThing_Compat(
                view.world.dungeon,view.world.things,map,20,9);
            if(extra!=0x0dfb || THING_GET_INDEX(extra)>=(unsigned)view.world.things->sensorCount)
                goto done;
            struct DungeonSensor_Compat *remote=&view.world.things->sensors[THING_GET_INDEX(extra)];
            if(remote->ornamentOrdinal!=1)goto done;
            remote->ornamentOrdinal=0;
            M11_GameView_Draw(&view,plain,320,200);
            remote->ornamentOrdinal=1;
            if(memcmp(indexed,plain,320*200) ||
               !M11_GameView_CopyDm1ModernProgressiveOwnership(&view,after,sizeof(after)) ||
               memcmp(owner,after,sizeof(owner)))goto done;
            M11_GameView_Draw(&view,indexed,320,200);
        }
        /* A later untracked pixel, stale pose or central ornament must
         * keep the creature on its original presentation path. */
        indexed[first]^=1;
        if(!M11_Dm1ModernProgressiveComposeWithCreatures(&view,indexed,rgba,sizeof(rgba),
            &creatures) || creatures)goto done;
        indexed[first]^=1;
        view.world.party.mapX+=side*dx[right];
        view.world.party.mapY+=side*dy[right];
        if(M11_GameView_CopyDm1ModernProgressiveFloorOrnaments(&view,depth,side,after,sizeof(after)))goto done;
        M11_GameView_Draw(&view,indexed,320,200);
        if(!M11_Dm1ModernProgressiveComposeWithCreatures(&view,indexed,rgba,sizeof(rgba),
            &creatures) || creatures)goto done;
        printf("PC34 G%d verified %u D%d%c floor writes including %u same-color pixels\n",
               draw.graphicsId,marked,depth,side>0?'R':'L',marked-changed);
    }
    /* Both northbound groups face left from the eastward camera. */
    for(int mirror=0;mirror<2;mirror++)for(int depth=0;depth<3;depth++){
        static const int profile[3]={658,909,908};
        int dir=mirror?1:3;
        unsigned directions=0xff;
        view.world.party.mapIndex=view.world.newPartyMapIndex=12;
        view.world.party.mapX=mirror?18-depth:18+depth;
        view.world.party.mapY=mirror?5:8;
        view.world.party.direction=dir;
        M11_GameView_Draw(&view,indexed,320,200);
        M11_Dm1CreatureHostPresentationReceipt draw={0};
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&draw);
        if(!draw.valid || draw.creatureType!=22 || draw.graphicsId!=profile[depth] ||
           draw.groupThing!=(mirror?0x105c:0x105b) || draw.depthIndex!=depth ||
           draw.mirrored!=mirror ||
           !dm1_v1_dungeon_get_group_directions_f0147_pc34(view.world.things,view.world.creatureAI,
              view.world.creatureAICount,view.world.partyMapIndex,12,THING_GET_INDEX(draw.groupThing),
              &directions) || directions ||
           dm1_modern_creature_draw_facing(22,0,dir,depth,draw.graphicsId,draw.mirrored)!=0)
            goto done;
    }
    /* Original PC34 map 2 has a non-weapon item alongside a four-member
     * group. Check actual final writer ownership and both presentation paths. */
    view.world.party.mapIndex=2;view.world.newPartyMapIndex=2;
    view.world.party.mapX=28;view.world.party.mapY=11;view.world.party.direction=3;
    /* Facing south, the front Mummy leaves a part of the food in sight. */
    if(!dm1_v1_dungeon_set_group_directions_f0148_pc34(view.world.things,view.world.creatureAI,
           view.world.creatureAICount,view.world.partyMapIndex,2,0x17,2))goto done;
    M11_GameView_Draw(&view,indexed,320,200);
    {
        uint64_t creatures=0,items=0;
        M11_Dm1FloorItemHostPresentationReceipt receipt;
        static uint8_t projected[224*136*4];
        unsigned width=0,height=0,owned=0,changed=0;
        if(!M11_Render_CopyIndexedPaletteRgb8(palette) ||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(&view,owner,sizeof(owner)) ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(&view,writers,sizeof(writers)) ||
           !M11_GameView_CopyDm1ModernProgressiveItemOwners(&view,itemWriters,sizeof(itemWriters)) ||
           !M11_GameView_CopyDm1FloorItemDrawProjectedRgba(&view,0,&receipt,
                projected,sizeof(projected),&width,&height) ||
           !M11_Dm1ModernProgressiveComposeWithObjects(&view,indexed,rgba,sizeof(rgba),
                &creatures,&items) || (creatures&15u)!=15u || !(items&1u)) goto done;
        /* At (28,11,W) the second mummy covers both wall and floor.
         * PC34 banked indices 0x12 and 0x1d lie beneath its 0x1f pixels.
         * The final writer page must stay unchanged, even after restoration. */
        static uint8_t underOwner[224*136],underIndex[224*136];
        const unsigned wall=28*224+139,floor=97*224+132;
        if(writers[wall]!=2 || writers[floor]!=2 || owner[wall] || owner[floor] ||
           indexed[(28+33)*320+139]!=0x1f || indexed[(97+33)*320+132]!=0x1f ||
           !M11_GameView_RestoreDm1ModernCreatureBackground(&view,2,0,
               underOwner,underIndex,sizeof(underOwner)) ||
           underOwner[wall]!=1 || underIndex[wall]!=0x12 ||
           underOwner[floor]!=2 || underIndex[floor]!=0x1d ||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(&view,owner,sizeof(owner)) ||
           owner[wall] || owner[floor])goto done;
        for(int sy=0;sy<136;sy++)for(int sx=0;sx<224;sx++){
            unsigned at=sy*224+sx;
            if(writers[at]!=2 && (underOwner[at] || underIndex[at]))goto done;
            if(itemWriters[at]==1){
                int x=sx-receipt.destinationX,y=sy+33-receipt.destinationY;
                if(owner[at] || writers[at] || x<0 || y<0 ||
                   (unsigned)x>=width || (unsigned)y>=height) goto done;
                const uint8_t *p=projected+((unsigned)y*width+(unsigned)x)*4;
                if(p[3]!=255 || memcmp(p,palette[indexed[(sy+33)*320+sx]],3)) goto done;
                const uint8_t *out=rgba+((sy+33)*4*M11_DM1_PROGRESSIVE_WIDTH+sx*4)*4;
                changed+=memcmp(out,p,3)!=0;owned++;
            }else if(!owner[at] &&
                !(writers[at] && (creatures & (UINT64_C(1)<<(writers[at]-1)))) &&
                !(itemWriters[at] && (items & (UINT64_C(1)<<(itemWriters[at]-1))))){
                const uint8_t *out=rgba+((sy+33)*4*M11_DM1_PROGRESSIVE_WIDTH+sx*4)*4;
                for(int yy=0;yy<4;yy++)for(int xx=0;xx<4;xx++)
                    if(memcmp(out+(yy*M11_DM1_PROGRESSIVE_WIDTH+xx)*4,
                        palette[expected_source(indexed,owner,sx,sy,xx/2,yy/2)],3))
                        goto done;
            }
        }
        if(!owned || !changed) goto done;
        /* G525 was drawn before the four mummies. Check the surviving
         * item writes separately from those covered by a creature. An
         * unrelated item bit cannot restore either group. */
        static uint8_t withoutItem[224*136],withoutIndex[224*136];
        unsigned walls=0,floors=0,itemWalls=0,itemFloors=0;
        if(!M11_GameView_RestoreDm1ModernCreatureBackground(&view,creatures,2,
               withoutItem,withoutIndex,sizeof(withoutItem)) ||
           !M11_GameView_RestoreDm1ModernCreatureBackground(&view,creatures,items,
               underOwner,underIndex,sizeof(underOwner)))goto done;
        for(unsigned i=0;i<224u*136u;i++){
            if(underOwner[i]==withoutItem[i]){
                if(underIndex[i]!=withoutIndex[i] || (itemWriters[i] && underOwner[i]))goto done;
                continue;
            }
            int x=(int)(i%224)-receipt.destinationX;
            int y=(int)(i/224)+33-receipt.destinationY;
            if((!writers[i] && itemWriters[i]!=1u) || owner[i] || withoutItem[i] ||
               x<0 || y<0 || (unsigned)x>=width || (unsigned)y>=height ||
               projected[((unsigned)y*width+(unsigned)x)*4+3]!=255u)goto done;
            if(itemWriters[i]){
                itemWalls+=underOwner[i]==1;itemFloors+=underOwner[i]==2;
                continue;
            }
            walls+=underOwner[i]==1;
            floors+=underOwner[i]==2;
        }
        if(receipt.graphicsId!=525 || receipt.sourceScaleUnits!=21 || width!=19 || height!=10 ||
           receipt.sourceThing!=0xe832 || receipt.destinationX!=71 || receipt.destinationY!=121 ||
           walls!=65 || floors!=67 || itemWalls!=2 || itemFloors!=11 || owned!=13)goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")){
            int beforeRender=renderCalls,beforePresent=presentSuccess;
            memcpy(unionOwner,owner,sizeof(unionOwner));
            memcpy(unionCreature,writers,sizeof(unionCreature));
            memcpy(unionItem,itemWriters,sizeof(unionItem));
            unionCreatureMask=creatures;unionItemMask=items;checkUnion=1;
            uint64_t gpuCreatures=0,gpuItems=0;
            dm1_modern_backend_register_materials(render_gpu,&adapter);
            dm1_modern_backend_register_present(present_gpu,&adapter);
            failPresent=0;
            if(!M11_Dm1ModernProgressiveComposeWithObjects(&view,indexed,rgba,sizeof(rgba),
                &gpuCreatures,&gpuItems) || gpuCreatures!=creatures || gpuItems!=items ||
                renderCalls!=beforeRender+1 || presentSuccess!=beforePresent+1 ||
                !mixedGeometry || !unionPass) goto done;
            failPresent=1;
            if(!M11_Dm1ModernProgressiveComposeWithObjects(&view,indexed,rgba,sizeof(rgba),
                &gpuCreatures,&gpuItems) || gpuCreatures!=creatures || gpuItems!=items ||
                renderCalls!=beforeRender+2 || presentSuccess!=beforePresent+1) goto done;
            failPresent=0;
            /* The native GPU-only path must present exactly the same image
             * as material readback, and recover when presentation fails. */
            static uint8_t materialReadbackImage[sizeof(rgba)];
            if(!M11_Dm1ModernProgressiveComposeWithObjects(&view,indexed,rgba,sizeof(rgba),
                &gpuCreatures,&gpuItems))goto done;
            memcpy(materialReadbackImage,rgba,sizeof(rgba));
            dm1_modern_backend_register_present_only(render_present_only,&adapter);
            if(!M11_Dm1ModernProgressiveComposeWithObjects(&view,indexed,rgba,sizeof(rgba),
                &gpuCreatures,&gpuItems) ||
               memcmp(materialReadbackImage,rgba,sizeof(rgba)))goto done;
            failPresent=1;
            if(!M11_Dm1ModernProgressiveComposeWithObjects(&view,indexed,rgba,sizeof(rgba),
                &gpuCreatures,&gpuItems))goto done;
            dm1_modern_backend_register_present_only(NULL,NULL);
            failPresent=0;
            if(getenv("FIRESTAFF_PROGRESSIVE_TEST_4K") &&
               !mixed_4k(&view,indexed,palette))goto done;
            checkUnion=0;
            /* The same PC34 group members retain their pose identity across
             * frames, enabling velocity blur without moving the camera. */
            dm1_modern_backend_register_materials(render_temporal_gpu,&adapter);
            unsigned savedTick=view.world.gameTick;
            if(!M11_Dm1ModernProgressiveComposeForDisplay(&view,indexed,rgba,sizeof(rgba),4,4) ||
               !observedCut || observedPreviousPoses)goto done;
            ++view.world.gameTick;
            M11_GameView_Draw(&view,indexed,320,200);
            if(!M11_Dm1ModernProgressiveComposeForDisplay(&view,indexed,rgba,sizeof(rgba),4,4) ||
               !observedPreviousPoses || !observedPoseMotion)goto done;
            /* A change in the admission mask at the same camera must
             * reject history even if the static world is unchanged. */
            uint16_t savedEye=view.world.lifecycle.status.thievesEyeCount;
            view.world.lifecycle.status.thievesEyeCount=1;
            int guarded=M11_Dm1ModernProgressiveComposeForDisplay(
                &view,indexed,rgba,sizeof(rgba),4,4);
            view.world.lifecycle.status.thievesEyeCount=savedEye;
            if(!guarded || !observedCut)goto done;
            view.world.gameTick=savedTick;
            M11_Dm1ModernProgressiveResetTemporal();
            dm1_modern_backend_register_materials(NULL,NULL);
            dm1_modern_backend_register_present(NULL,NULL);
            dm1_modern_gl_adapter_destroy(&adapter);
        }
#endif
    }
    if(!fixed_room_light(0))goto done;
    /* Closed PC34 D1C and D3C panels, including a separately drawn
     * F0110 button. The original source remains authoritative outside them. */
    static const int doorPoses[3][4]={{1,6,2,0},{3,0,1,2},{1,5,13,1}};
    /* A torch lies behind the first grate and shows between its bars. The
     * strict presenter then keeps the source panel. Take the torch away
     * for the panel checks below. */
    {
        uint64_t creatures=0,items=0;
        int panel=1;
        view.world.party.mapIndex=view.world.newPartyMapIndex=1;
        view.world.party.mapX=6;view.world.party.mapY=2;view.world.party.direction=0;
        M11_GameView_Draw(&view,indexed,320,200);
        if(!M11_Dm1ModernProgressiveComposeWithPanels(&view,indexed,rgba,sizeof(rgba),
                &creatures,&items,&panel) || panel || creatures || items!=1 ||
           !F0515_DUNGEON_UnlinkThingFromList_Compat(view.world.dungeon,view.world.things,
                0x1412,THING_ENDOFLIST,1,6,0))goto done;
    }
    for(unsigned pose=0;pose<3;pose++){
        view.world.party.mapIndex=doorPoses[pose][0];
        view.world.newPartyMapIndex=doorPoses[pose][0];
        view.world.party.mapX=doorPoses[pose][1];
        view.world.party.mapY=doorPoses[pose][2];
        view.world.party.direction=doorPoses[pose][3];
        if(pose==2){
            /* The east-facing source door carries ornament ordinal 3. */
            unsigned ordinal=0;
            for(int x=6;x<=8;x++){
                unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(
                    view.world.dungeon,view.world.things,1,x,13);
                for(int guard=0;guard<64 && t!=THING_NONE && t!=THING_ENDOFLIST;guard++){
                    if(THING_GET_TYPE(t)==THING_TYPE_DOOR &&
                       THING_GET_INDEX(t)<view.world.things->doorCount)
                        ordinal=view.world.things->doors[THING_GET_INDEX(t)].ornamentOrdinal;
                    t=F0512_DUNGEON_GetThingNext_Compat(view.world.things,t);
                }
            }
            if(ordinal!=3)goto done;
        }
        M11_GameView_Draw(&view,indexed,320,200);
        static uint8_t cpuPanel[sizeof(rgba)];
        uint64_t creatures=0,items=0;
        int panel=0;
        unsigned panelPixels=0,changed=0;
        if(!M11_Render_CopyIndexedPaletteRgb8(palette) ||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(&view,owner,sizeof(owner)) ||
           !M11_GameView_CopyDm1ModernProgressiveDoorOwners(&view,doorWriters,sizeof(doorWriters)) ||
           !M11_Dm1ModernProgressiveComposeWithPanels(&view,indexed,rgba,sizeof(rgba),
                &creatures,&items,&panel) || !panel || creatures ||
           items) goto done;
        memcpy(cpuPanel,rgba,sizeof(rgba));
        for(int sy=0;sy<136;sy++)for(int sx=0;sx<224;sx++){
            const uint8_t *out=rgba+((sy+33)*4*M11_DM1_PROGRESSIVE_WIDTH+sx*4)*4;
            if(doorWriters[sy*224+sx]){
                panelPixels++;
                changed+=memcmp(out,palette[indexed[(sy+33)*320+sx]],3)!=0;
            }else if(!owner[sy*224+sx]){
                for(int yy=0;yy<4;yy++)for(int xx=0;xx<4;xx++)
                    if(memcmp(out+(yy*M11_DM1_PROGRESSIVE_WIDTH+xx)*4,
                        palette[expected_source(indexed,owner,sx,sy,xx/2,yy/2)],3))
                        goto done;
            }
        }
        if(!panelPixels || !changed) goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")){
            int beforeRender=renderCalls,beforePresent=presentSuccess;
            dm1_modern_backend_register_materials(render_gpu,&adapter);
            dm1_modern_backend_register_present(present_gpu,&adapter);
            failPresent=0;
            if(!M11_Dm1ModernProgressiveComposeWithPanels(&view,indexed,rgba,sizeof(rgba),
                &creatures,&items,&panel) || !panel || renderCalls!=beforeRender+1 ||
                presentSuccess!=beforePresent+1) goto done;
            for(int sy=0;sy<136;sy++)for(int sx=0;sx<224;sx++)
                if(doorWriters[sy*224+sx])for(int yy=0;yy<4;yy++)for(int xx=0;xx<4;xx++){
                    size_t at=(((size_t)(sy+33)*4+yy)*M11_DM1_PROGRESSIVE_WIDTH+sx*4+xx)*4;
                    if(memcmp(rgba+at,cpuPanel+at,4))goto done;
                }
            failPresent=1;
            if(!M11_Dm1ModernProgressiveComposeWithPanels(&view,indexed,rgba,sizeof(rgba),
                &creatures,&items,&panel) || !panel || renderCalls!=beforeRender+2 ||
                presentSuccess!=beforePresent+1)goto done;
            failPresent=0;
            if(pose==0){
                size_t bytes=1920u*1200u*4u;
                uint8_t *large=malloc(bytes);
                int before=presentSuccess;
                if(!large || !M11_Dm1ModernProgressiveComposeAtScale(
                    &view,indexed,large,bytes,6,&creatures,&items,&panel) ||
                    !panel || creatures || items || presentSuccess!=before+1){
                    free(large);goto done;
                }
                free(large);
                /* The maximum canvas is intentionally opt-in because it
                 * allocates the full 4K-class render targets. */
                if(getenv("FIRESTAFF_PROGRESSIVE_TEST_4K")){
                    bytes=3840u*2400u*4u;
                    large=malloc(bytes);
                    before=presentSuccess;
                    if(!large || !M11_Dm1ModernProgressiveComposeAtScale(
                        &view,indexed,large,bytes,12,&creatures,&items,&panel) ||
                        !panel || creatures || items || presentSuccess!=before+1){
                        free(large);goto done;
                    }
                    /* The first draw warms the GL context. Compare two
                     * subsequent draws to avoid cold-driver rounding. */
                    before=presentSuccess;
                    if(!M11_Dm1ModernProgressiveComposeAtScale(
                        &view,indexed,large,bytes,12,&creatures,&items,&panel) ||
                        !panel || creatures || items || presentSuccess!=before+1){
                        free(large);goto done;
                    }
                    uint8_t *native=malloc(bytes);
                    before=presentSuccess;
                    dm1_modern_backend_register_present_only(render_present_only,&adapter);
                    int identical=native && M11_Dm1ModernProgressiveComposeAtScale(
                        &view,indexed,native,bytes,12,&creatures,&items,&panel) &&
                        panel && !creatures && !items && presentSuccess==before+1 &&
                        !memcmp(large,native,bytes);
                    /* The F0111 overlay keeps the full 12x canvas grid. */
                    if(identical)identical=M11_Dm1ModernProgressiveComposeForDisplay(
                        &view,indexed,native,bytes,12,6) && renderedWidth==1344;
                    for(int sy=0;identical && sy<136;sy++)for(int sx=0;sx<224;sx++)
                        if(doorWriters[sy*224+sx])for(int row=0;row<12;row++){
                            size_t pos=((size_t)((sy+33)*12+row)*3840+sx*12)*4;
                            if(memcmp(large+pos,native+pos,12*4))identical=0;
                        }
                    dm1_modern_backend_register_present_only(NULL,NULL);
                    free(native);
                    free(large);
                    if(!identical)goto done;
                }
            }
            dm1_modern_backend_register_materials(NULL,NULL);
            dm1_modern_backend_register_present(NULL,NULL);
            dm1_modern_gl_adapter_destroy(&adapter);
        }
#endif
        unsigned savedEye=view.world.lifecycle.status.thievesEyeCount;
        view.world.lifecycle.status.thievesEyeCount=1;
        panel=1;
        if(!M11_Dm1ModernProgressiveComposeWithPanels(&view,indexed,rgba,sizeof(rgba),
            &creatures,&items,&panel) || panel) goto done;
        view.world.lifecycle.status.thievesEyeCount=savedEye;
    }
    /* Exercise F0111's moving vertical panels and the unsupported split
     * panel control using original door Things and graphics. Only the live
     * square state is changed. */
    static const int movingPoses[2][4]={{1,6,2,0},{0,1,3,0}};
    for(unsigned pose=0;pose<2;pose++)for(unsigned state=1;state<=3;state++){
        int map=movingPoses[pose][0],px=movingPoses[pose][1],py=movingPoses[pose][2];
        int dir=movingPoses[pose][3],dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
        unsigned char *square=NULL,saved=0;
        for(int d=1;d<=3;d++){
            int x=px+dx[dir]*d,y=py+dy[dir]*d;
            const struct DungeonMapDesc_Compat *m=&view.world.dungeon->maps[map];
            if(x<0||y<0||x>=m->width||y>=m->height)continue;
            unsigned char *p=&view.world.dungeon->tiles[map].squareData[x*m->height+y];
            if((*p>>5)==DUNGEON_ELEMENT_DOOR && (*p&7u)==4u){square=p;saved=*p;break;}
        }
        if(!square)goto done;
        *square=(saved&~7u)|state;
        view.world.party.mapIndex=map;view.world.newPartyMapIndex=map;
        view.world.party.mapX=px;view.world.party.mapY=py;view.world.party.direction=dir;
        M11_GameView_Draw(&view,indexed,320,200);
        uint64_t creatures=0,items=0;
        int panel=0,changed=0,count=0;
        int ok=M11_Render_CopyIndexedPaletteRgb8(palette) &&
            M11_GameView_CopyDm1ModernProgressiveDoorOwners(&view,doorWriters,sizeof(doorWriters)) &&
            M11_Dm1ModernProgressiveComposeWithPanels(&view,indexed,rgba,sizeof(rgba),
                &creatures,&items,&panel) && (pose==0 ? !!panel : !panel);
        if(ok)for(int y=0;y<136;y++)for(int x=0;x<224;x++)if(doorWriters[y*224+x]){
            count++;
            const uint8_t *out=rgba+((y+33)*4*M11_DM1_PROGRESSIVE_WIDTH+x*4)*4;
            changed+=memcmp(out,palette[indexed[(y+33)*320+x]],3)!=0;
            if(pose==1)for(int yy=0;yy<4;yy++)for(int xx=0;xx<4;xx++)
                if(memcmp(out+(yy*M11_DM1_PROGRESSIVE_WIDTH+xx)*4,
                   palette[expected_source(indexed,owner,x,y,xx/2,yy/2)],3))ok=0;
        }
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(ok && getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")){
            int beforeRender=renderCalls,beforePresent=presentSuccess;
            dm1_modern_backend_register_materials(render_gpu,&adapter);
            dm1_modern_backend_register_present(present_gpu,&adapter);
            ok=M11_Dm1ModernProgressiveComposeWithPanels(&view,indexed,rgba,sizeof(rgba),
                &creatures,&items,&panel) && (pose==0 ? !!panel : !panel) &&
                renderCalls==beforeRender+1 &&
                presentSuccess==beforePresent+1;
            dm1_modern_backend_register_materials(NULL,NULL);
            dm1_modern_backend_register_present(NULL,NULL);
            dm1_modern_gl_adapter_destroy(&adapter);
        }
#endif
        *square=saved;
        if(!ok || !count || (pose==0 && !changed))goto done;
    }
    /* An ornamented closed door elsewhere in the source cone must not
     * suppress a verified creature. Its final panel pixels stay on source. */
    view.world.party.mapIndex=5;view.world.newPartyMapIndex=5;
    view.world.party.mapX=18;view.world.party.mapY=27;view.world.party.direction=2;
    M11_GameView_Draw(&view,indexed,320,200);
    {
        uint64_t creatures=0,items=0;
        int panel=0,doorPixels=0,creaturePixels=0,changed=0,ornament=0;
        for(int d=1;d<=3;d++){
            int y=27+d;
            if(y>=view.world.dungeon->maps[5].height)continue;
            unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(
                view.world.dungeon,view.world.things,5,18,y);
            for(int guard=0;guard<64 && t!=THING_NONE && t!=THING_ENDOFLIST;guard++){
                if(THING_GET_TYPE(t)==THING_TYPE_DOOR &&
                   THING_GET_INDEX(t)<view.world.things->doorCount)
                    ornament|=view.world.things->doors[THING_GET_INDEX(t)].ornamentOrdinal;
                t=F0512_DUNGEON_GetThingNext_Compat(view.world.things,t);
            }
        }
        if(!ornament || !M11_Render_CopyIndexedPaletteRgb8(palette) ||
           !M11_GameView_CopyDm1ModernProgressiveOwnership(&view,owner,sizeof(owner)) ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(&view,writers,sizeof(writers)) ||
           !M11_GameView_CopyDm1ModernProgressiveDoorOwners(&view,doorWriters,sizeof(doorWriters)) ||
           !M11_Dm1ModernProgressiveComposeWithPanels(&view,indexed,rgba,sizeof(rgba),
                &creatures,&items,&panel) || !(creatures&1u)) goto done;
        for(int sy=0;sy<136;sy++)for(int sx=0;sx<224;sx++){
            unsigned at=sy*224+sx;
            const uint8_t *out=rgba+((sy+33)*4*M11_DM1_PROGRESSIVE_WIDTH+sx*4)*4;
            if(writers[at] && (creatures & (UINT64_C(1)<<(writers[at]-1)))){
                creaturePixels++;
                changed+=memcmp(out,palette[indexed[(sy+33)*320+sx]],3)!=0;
            }
            if(doorWriters[at]){
                doorPixels++;
                if(owner[at] || writers[at])goto done;
                if(!panel)for(int yy=0;yy<4;yy++)for(int xx=0;xx<4;xx++)
                    if(memcmp(out+(yy*M11_DM1_PROGRESSIVE_WIDTH+xx)*4,
                       palette[expected_source(indexed,owner,sx,sy,xx/2,yy/2)],3))
                        goto done;
            }
        }
        if(!doorPixels || !creaturePixels || !changed)goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")){
            int beforeRender=renderCalls,beforePresent=presentSuccess;
            dm1_modern_backend_register_materials(render_gpu,&adapter);
            dm1_modern_backend_register_present(present_gpu,&adapter);
            failPresent=0;
            uint64_t gpuCreatures=0,gpuItems=0;
            if(!M11_Dm1ModernProgressiveComposeWithPanels(&view,indexed,rgba,sizeof(rgba),
                &gpuCreatures,&gpuItems,&panel) || gpuCreatures!=creatures ||
                gpuItems!=items || renderCalls!=beforeRender+1 ||
                presentSuccess!=beforePresent+1)goto done;
            failPresent=1;
            if(!M11_Dm1ModernProgressiveComposeWithPanels(&view,indexed,rgba,sizeof(rgba),
                &gpuCreatures,&gpuItems,&panel) || gpuCreatures!=creatures ||
                renderCalls!=beforeRender+2 || presentSuccess!=beforePresent+1)goto done;
            failPresent=0;
            dm1_modern_backend_register_materials(NULL,NULL);
            dm1_modern_backend_register_present(NULL,NULL);
            dm1_modern_gl_adapter_destroy(&adapter);
        }
#endif
    }
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")){
        dm1_modern_backend_register_materials(render_gpu,&adapter);
        dm1_modern_backend_register_present(present_gpu,&adapter);
    }
#endif
    if(!fixed_room_light(1))goto done;
    /* Map 4 has remote teleporters on both sides of 0x102d. F0128
     * cannot draw those fields at D3L4/R4 and beyond. Check the
     * corresponding front and rear views at all three distances. */
    view.world.party.mapIndex=view.world.newPartyMapIndex=4;
    for(int rear=0;rear<2;rear++)for(int depth=0;depth<3;depth++){
        static const int ids[2][3]={{623,839,838},{625,843,842}};
        static const unsigned counts[2][3]={{2634,1145,502},{2923,1258,575}};
        M11_Dm1CreatureHostPresentationReceipt draw={0};
        unsigned covered=0,green=0,blue=0;
        uint64_t mask=0;
        view.world.party.mapX=28;view.world.party.mapY=rear?17+depth:15-depth;
        view.world.party.direction=rear?0:2;
        M11_GameView_Draw(&view,indexed,320,200);
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&draw);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        if(!draw.valid || draw.creatureType!=13 || draw.groupThing!=0x102d ||
           draw.graphicsId!=ids[rear][depth] || draw.depthIndex!=depth ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(&view,writers,sizeof(writers)) ||
           !(depth?M11_Dm1ModernProgressiveComposeWithCreatures(&view,indexed,rgba,sizeof(rgba),&mask):
                   couatl_frame(&view,indexed,rgba,&mask)) ||
           mask!=1u)goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") && presentSuccess!=before+1)goto done;
#endif
        for(int y=33;y<169;y++)for(int x=0;x<224;x++){
            const uint8_t *c=rgba+((y*4+2)*M11_DM1_PROGRESSIVE_WIDTH+x*4+2)*4;
            if(writers[(y-33)*224+x]==1)covered++;
            if(x<55 || x>=169 || y<48)continue;
            if(c[1]>c[0]+15 && c[1]>c[2]+15)green++;
            if(c[2]>c[0]+20 && c[2]>c[1]+15)blue++;
        }
        printf("PC34 G%d Couatl green=%u blue=%u source=%u\n",draw.graphicsId,green,blue,covered);
        if(covered!=counts[rear][depth] || green*7u<covered || blue*32u<covered)goto done;
        if(!depth && !rear){
            /* Removing the remote D3R4 field leaves all indexed pixels
             * and ownership unchanged. A near field still blocks binding. */
            unsigned stride=view.world.dungeon->maps[4].height;
            unsigned char *tiles=view.world.dungeon->tiles[4].squareData;
            unsigned farCell=24*stride+18,nearCell=27*stride+16;
            unsigned char saved=tiles[farCell],savedNear=tiles[nearCell];
            static uint8_t plain[320*200],after[224*136];
            if((saved>>5)!=DUNGEON_ELEMENT_TELEPORTER ||
               !M11_GameView_CopyDm1ModernProgressiveOwnership(&view,owner,sizeof(owner)))goto done;
            tiles[farCell]=(unsigned char)((saved&31u)|(DUNGEON_ELEMENT_CORRIDOR<<5));
            M11_GameView_Draw(&view,plain,320,200);
            tiles[farCell]=saved;
            if(memcmp(indexed,plain,sizeof(plain)) ||
               !M11_GameView_CopyDm1ModernProgressiveOwnership(&view,after,sizeof(after)) ||
               memcmp(owner,after,sizeof(owner)))goto done;
            tiles[nearCell]=(unsigned char)((savedNear&31u)|(DUNGEON_ELEMENT_TELEPORTER<<5));
            M11_GameView_Draw(&view,plain,320,200);
            int ok=M11_Dm1ModernProgressiveComposeWithCreatures(&view,plain,rgba,sizeof(rgba),&mask);
            tiles[nearCell]=savedNear;
            if(!ok || mask)goto done;
        }
    }
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    dm1_modern_backend_register_materials(NULL,NULL);
    dm1_modern_backend_register_present(NULL,NULL);
    dm1_modern_gl_adapter_destroy(&adapter);
#endif
    /* Both G624 mirror flags occur on the northbound 0x102a. */
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")){
        dm1_modern_backend_register_materials(render_gpu,&adapter);
        dm1_modern_backend_register_present(present_gpu,&adapter);
    }
#endif
    for(int mirror=0;mirror<2;mirror++){
        M11_Dm1CreatureHostPresentationReceipt draw={0};
        unsigned directions=0xff;
        int dir=mirror?1:3;
        uint64_t mask=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        int before=presentSuccess;
#endif
        view.world.party.mapX=mirror?6:8;view.world.party.mapY=23;
        view.world.party.direction=dir;
        M11_GameView_Draw(&view,indexed,320,200);
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&draw);
        if(!draw.valid || draw.creatureType!=13 || draw.graphicsId!=624 ||
           draw.groupThing!=0x102a || draw.depthIndex || draw.mirrored!=mirror ||
           !dm1_v1_dungeon_get_group_directions_f0147_pc34(view.world.things,view.world.creatureAI,
              view.world.creatureAICount,view.world.partyMapIndex,4,THING_GET_INDEX(draw.groupThing),
              &directions) || directions ||
           dm1_modern_creature_draw_facing(13,0,dir,0,draw.graphicsId,draw.mirrored)!=0 ||
           !couatl_frame(&view,indexed,rgba,&mask) ||
           mask!=1u)goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
        if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") && presentSuccess!=before+1)goto done;
#endif
        /* D2L2/D2R2 draw the wall side only. Replacing the outer
         * pit/stairs with corridor must leave the native frame unchanged. */
        {
            static uint8_t plain[320*200],prior[224*136],after[224*136];
            unsigned stride=view.world.dungeon->maps[4].height;
            unsigned char *tiles=view.world.dungeon->tiles[4].squareData;
            unsigned pos=(mirror?8u:6u)*stride+25u;
            unsigned char saved=tiles[pos];
            unsigned expected=mirror?DUNGEON_ELEMENT_PIT:DUNGEON_ELEMENT_STAIRS;
            if((saved>>5)!=expected ||
               !M11_GameView_CopyDm1ModernProgressiveOwnership(&view,prior,sizeof(prior)))goto done;
            tiles[pos]=(unsigned char)((saved&31u)|(DUNGEON_ELEMENT_CORRIDOR<<5));
            M11_GameView_Draw(&view,plain,320,200);
            int same=!memcmp(indexed,plain,sizeof(plain)) &&
                M11_GameView_CopyDm1ModernProgressiveOwnership(&view,after,sizeof(after)) &&
                !memcmp(prior,after,sizeof(prior));
            tiles[pos]=saved;
            M11_GameView_Draw(&view,indexed,320,200);
            if(!same)goto done;
        }
    }
    if(!fixed_room_light(0))goto done;
    if(!weapon_pile_check(&view,indexed,rgba))goto done;
    M11_GameView_Shutdown(&view);M11_GameView_Init(&view);
    if(!M11_GameView_StartDm1(&view,archive))goto done;
    view.presentationMode=M12_PRESENTATION_V22_MODERN;
    if(!status_hand_check(&view,indexed,rgba)||
       !shared_floor_check(&view,archive,indexed,rgba)||
       !gem_floor_check(&view,archive,indexed,rgba)||
       !weapon_floor_check(&view,archive,indexed,rgba))goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    dm1_modern_backend_register_materials(NULL,NULL);
    dm1_modern_backend_register_present(NULL,NULL);
    dm1_modern_gl_adapter_destroy(&adapter);
#endif
    M11_GameView_Shutdown(&view);M11_GameView_Init(&view);
    if(!M11_GameView_StartDm1(&view,archive))goto done;
    view.presentationMode=M12_PRESENTATION_V22_MODERN;
    if(!inventory_check(&view,indexed,rgba)||!chest_check(&view,indexed,rgba))goto done;
    /* Start afresh after the controlled inventory tests above. */
    M11_GameView_Shutdown(&view);
    M11_GameView_Init(&view);
    if(!M11_GameView_StartDm1(&view,archive))goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")){
        dm1_modern_backend_register_materials(render_gpu,&adapter);
        dm1_modern_backend_register_present(present_gpu,&adapter);
        dm1_modern_backend_register(render_temporal_gpu,&adapter);
    }
#endif
    for(int odd=0;odd<2;odd++){
        if(!sandals_check(&view,indexed,rgba,odd))goto done;
        M11_GameView_Shutdown(&view);
        M11_GameView_Init(&view);
        if(!M11_GameView_StartDm1(&view,archive))goto done;
    }
    for(int route=0;route<3;route++){
        if(!shirt_check(&view,indexed,rgba,route))goto done;
        M11_GameView_Shutdown(&view);
        M11_GameView_Init(&view);
        if(!M11_GameView_StartDm1(&view,archive))goto done;
    }
    if(!field_check(&view,indexed,rgba) || !mixed_field_check(&view,indexed,rgba))goto done;
    M11_GameView_Shutdown(&view);
    M11_GameView_Init(&view);
    if(!M11_GameView_StartDm1(&view,archive))goto done;
    if(!moving_field_check(&view,indexed))goto done;
    for(int right=0;right<2;right++){
        M11_GameView_Shutdown(&view);
        M11_GameView_Init(&view);
        if(!M11_GameView_StartDm1(&view,archive)||!lateral_field_check(&view,indexed,rgba,right))goto done;
        M11_GameView_Shutdown(&view);
        M11_GameView_Init(&view);
        if(!M11_GameView_StartDm1(&view,archive)||!split_field_check(&view,indexed,rgba,right))goto done;
    }
    for(int west=0;west<2;west++){
        M11_GameView_Shutdown(&view);
        M11_GameView_Init(&view);
        if(!M11_GameView_StartDm1(&view,archive)||!mummy_trio_check(&view,indexed,rgba,west))goto done;
    }
    M11_GameView_Shutdown(&view);
    M11_GameView_Init(&view);
    if(!M11_GameView_StartDm1(&view,archive)||!screamer_pair_check(&view,indexed,rgba))goto done;
    for(int route=0;route<4;route++){
        M11_GameView_Shutdown(&view);
        M11_GameView_Init(&view);
        if(!M11_GameView_StartDm1(&view,archive)||!screamer_group_check(&view,indexed,rgba,route))goto done;
    }
    M11_GameView_Shutdown(&view);
    M11_GameView_Init(&view);
    if(!M11_GameView_StartDm1(&view,archive))goto done;
    if(!torch_transition_check(&view,indexed,rgba))goto done;
    M11_GameView_Shutdown(&view);
    M11_GameView_Init(&view);
    if(!M11_GameView_StartDm1(&view,archive)||!torch_combat_check(&view,indexed,rgba))goto done;
    for(int west=0;west<2;west++){
        M11_GameView_Shutdown(&view);
        M11_GameView_Init(&view);
        if(!M11_GameView_StartDm1(&view,archive)||!torch_sidestep_check(&view,indexed,west))goto done;
    }
    M11_GameView_Shutdown(&view);
    M11_GameView_Init(&view);
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    /* gpuTest tracks the earlier forced-fallback case and is cleared by
     * that test. This native walk uses the re-registered GPU presenter. */
    if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU"))
        dm1_modern_backend_register_present_only(render_present_only,&adapter);
#endif
    if(!M11_GameView_StartDm1(&view,archive)||!torch_threshold_check(&view,indexed,rgba))goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    dm1_modern_backend_register_present_only(NULL,NULL);
#endif
    M11_GameView_Shutdown(&view);
    M11_GameView_Init(&view);
    if(!M11_GameView_StartDm1(&view,archive)||!torch_grate_hit_check(&view,indexed,archive))goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    dm1_modern_backend_register(NULL,NULL);
#endif
    M11_GameView_Shutdown(&view);
    M11_GameView_Init(&view);
    if(!M11_GameView_StartDm1(&view,archive))goto done;
    /* Original Chani mirror and source F0003 handoff. The first door
     * admits G819 at D2, then G613 as group 0x10a9 enters D1. */
    {
        const int left=M11_DM1_MOUSE_MASK_LEFT;
        view.presentationMode=M12_PRESENTATION_V22_MODERN;
        view.world.party.mapIndex=view.world.newPartyMapIndex=0;
        view.world.party.mapX=14;view.world.party.mapY=3;view.world.party.direction=0;
        if(!pointer_click(&view,indexed,112,83,left)||!view.candidateMirrorPanelActive||
           !pointer_click(&view,indexed,130,115,left)||view.world.party.championCount!=1)goto done;
        view.world.party.mapIndex=view.world.newPartyMapIndex=1;
        view.world.party.mapX=6;view.world.party.mapY=0;view.world.party.direction=2;
        if(M11_GameView_AdvanceIdleTick(&view)==M11_GAME_INPUT_IGNORED ||
           view.world.partyMapIndex!=1 ||
           !dm1_viewport_3d_build_pc34_indexed_palette_for_map(M11_GameView_GetDungeonPaletteIndex(&view),
                &view.world.dungeon->maps[1],palette6) ||
           M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK ||
           !M11_Render_CopyIndexedPaletteRgb8(palette) ||
           !pointer_click(&view,indexed,167,81,left))goto done;
        /* The preceding click drew the closed door. It has no open frame. */
        if(M11_GameView_CopyDm1ModernProgressiveOpenDoorFrame(
            &view,doorWriters,sizeof(doorWriters)))goto done;
        unsigned seen=0;
        for(int i=0;i<48 && seen<2;i++){
            if(M11_GameView_AdvanceIdleTick(&view)==M11_GAME_INPUT_IGNORED)goto done;
            M11_GameView_Draw(&view,indexed,320,200);
            M11_Dm1CreatureHostPresentationReceipt draw={0};
            M11_GameView_GetDm1CreatureHostPresentationReceipt(&draw);
            /* Wait for the grate to open all the way first. */
            if(!draw.valid || draw.graphicsId!=(seen?613:819) ||
               (view.world.dungeon->tiles[1].squareData[6*view.world.dungeon->maps[1].height+1]&7u))continue;
            uint64_t creatures=0,items=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            int before=presentSuccess;
#endif
            /* DUNVIEW.C F0115:4923 excludes D3 cells 0/1. The four
             * distant objects previously inherited D2's scale and
             * incorrectly obscured the approaching mummy. */
            if(draw.groupThing!=0x10a9 || draw.sourceMapX!=6 || draw.sourceMapY!=(seen?1:2) ||
               M11_GameView_GetDm1FloorItemDrawCount()!=0 ||
               !M11_GameView_CopyDm1ModernProgressiveOwnership(&view,owner,sizeof(owner)) ||
               !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(&view,writers,sizeof(writers)) ||
               !M11_GameView_CopyDm1ModernProgressiveItemOwners(&view,itemWriters,sizeof(itemWriters)) ||
               !M11_Dm1ModernProgressiveComposeWithObjects(&view,indexed,rgba,sizeof(rgba),
                   &creatures,&items) || creatures!=1 || items)goto done;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
            if(getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU") && presentSuccess!=before+1)goto done;
#endif
            if(!open_mummy_frame(&view,indexed,rgba,0) || !fixed_room_light(1) ||
               !M11_Dm1ModernProgressiveComposeWithObjects(&view,indexed,rgba,sizeof(rgba),
                   &creatures,&items) || creatures!=1 || items ||
               !open_mummy_frame(&view,indexed,rgba,1) || !fixed_room_light(0))goto done;
            unsigned covered=0,protected=0,bright=0;
            for(int y=0;y<136;y++)for(int x=0;x<224;x++){
                int at=y*224+x;
                const uint8_t *pixel=rgba+((y+33)*4*1280+x*4)*4;
                if(writers[at]){
                    covered++;
                    bright+=pixel[0]>100 && pixel[1]>90;
                }
                if(itemWriters[at]){
                    protected++;
                    for(int j=0;j<2;j++)for(int k=0;k<2;k++)
                        if(memcmp(pixel+(j*2*1280+k*2)*4,
                            palette[expected_source(indexed,owner,x,y,k,j)],3))goto done;
                }
            }
            printf("PC34 G%d source=%u protected=%u bright=%u\n",draw.graphicsId,covered,protected,bright);
            if(covered!=(seen?1880u:820u) || protected!=0 ||
               bright<covered/4u)goto done;
            if(seen){
                /* Look for dark folds between lighter bands on G613's
                 * forehead and chin in this controlled front pose. The
                 * unwrapped face had only 8-9 such samples at 4x. */
                unsigned creases=0;
                for(int x=456;x<472;x++)for(int y=243;y<286;y++){
                    const uint8_t *pixel=rgba+(y*1280+x)*4;
                    if(pixel[0]+30<pixel[-1280*4*2] && pixel[0]+30<pixel[1280*4*2])
                        ++creases;
                }
                if(creases<32)goto done;
            }
            ++seen;
        }
        if(seen!=2)goto done;
        /* A later untracked color change invalidates the entire frame.
         * The fallback must display the changed native pixel. */
        {
            int x=52,y=18,offset=(y+33)*320+x;
            uint8_t saved=indexed[offset];
            indexed[offset]=31;
            int ok=M11_Dm1ModernProgressiveCompose(&view,indexed,rgba,sizeof(rgba)) &&
                !memcmp(rgba+((y+33)*4*1280+x*4)*4,
                    palette[expected_source(indexed,owner,x,y,0,0)],3);
            indexed[offset]=saved;
            if(!ok || saved==31)goto done;
        }
        /* F0162 skips D4C sensors but must still reach a valid weapon.
         * A truncated weapon table cannot authorize the replacement. */
        struct DungeonThings_Compat *things=view.world.things;
        unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(view.world.dungeon,things,1,6,4);
        for(int i=0;i<2;i++){
            if(THING_GET_TYPE(t)!=THING_TYPE_SENSOR)goto done;
            t=F0512_DUNGEON_GetThingNext_Compat(things,t);
        }
        if(THING_GET_TYPE(t)!=THING_TYPE_WEAPON || THING_GET_INDEX(t)>=(unsigned)things->weaponCount)
            goto done;
        int original=things->weaponCount;
        uint64_t rejected=UINT64_MAX;
        things->weaponCount=(int)THING_GET_INDEX(t);
        int ok=M11_Dm1ModernProgressiveComposeWithCreatures(&view,indexed,rgba,sizeof(rgba),&rejected);
        things->weaponCount=original;
        if(!ok || rejected)goto done;
    }
    M11_GameView_Shutdown(&view);
    M11_GameView_Init(&view);
    if(!M11_GameView_StartDm1(&view,archive))goto done;
    /* Keep source-to-window round trips exact for the held-object HUD. */
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    dm1_modern_gl_adapter_destroy(&adapter);
#endif
    M11_Render_Shutdown();
    if(M11_Render_Init(1280,800,M11_SCALE_FIT)!=M11_RENDER_OK)goto done;
    for(int right=0;right<2;right++){
        if(!shirt_drop_check(&view,indexed,rgba,right))goto done;
        for(int fine=0;fine<2;fine++){
            M11_GameView_Shutdown(&view);
            M11_GameView_Init(&view);
            if(!M11_GameView_StartDm1(&view,archive)||!robe_skirt_check(&view,indexed,rgba,right,fine))goto done;
        }
        if(!mirror_garment_check(&view,archive,indexed,rgba,right))goto done;
        M11_GameView_Shutdown(&view);
        M11_GameView_Init(&view);
        if(!M11_GameView_StartDm1(&view,archive))goto done;
    }
    if(!elven_huke_check(&view,archive,indexed,rgba))goto done;
    if(!floor_equipment_check(&view,archive,indexed,rgba))goto done;
    if(!fuse_sequence_check(&view,archive,indexed,rgba))goto done;
    if(!dragon_pose_check(&view,archive,indexed,rgba))goto done;
    if(!chaos_pose_check(&view,archive,indexed,rgba))goto done;
    if(!fuse_lord_check(&view,archive,indexed,rgba,25) ||
       !fuse_lord_check(&view,archive,indexed,rgba,26))goto done;
    if(!pain_rat_pose_check(&view,archive,indexed,rgba))goto done;
    if(!ruster_pose_check(&view,archive,indexed,rgba))goto done;
    if(!golem_pose_check(&view,archive,indexed,rgba))goto done;
    if(!pc34_creature_views_check(&view))goto done;
    if(!skeleton_pose_check(&view,archive,indexed,rgba))goto done;
    if(!armour_pose_check(&view,archive,indexed,rgba))goto done;
    if(!ghost_pose_check(&view,archive,indexed,rgba))goto done;
    if(!black_flame_pose_check(&view,archive,indexed,rgba))goto done;
    if(!rockpile_pose_check(&view,archive,indexed,rgba))goto done;
    if(!water_elemental_pose_check(&view,archive,indexed,rgba))goto done;
    if(!trolin_pose_check(&view,archive,indexed,rgba))goto done;
    for(int depth=0;depth<3;depth++)
        if(!materializer_pose_check(&view,archive,indexed,rgba,depth))goto done;
    if(!giggler_turn_check(&view,archive,indexed,rgba))goto done;
    if(!wizard_eye_check(&view,archive,indexed,rgba))goto done;
    M11_GameView_Shutdown(&view);
    M11_GameView_Init(&view);
    if(!M11_GameView_StartDm1(&view,archive))goto done;
    if(!wall_ring_check(&view,indexed,rgba))goto done;
    M11_GameView_Shutdown(&view);
    M11_GameView_Init(&view);
    if(!M11_GameView_StartDm1(&view,archive)||!hellion_check(&view,indexed,rgba))goto done;
    M11_GameView_Shutdown(&view);M11_GameView_Init(&view);
    if(!M11_GameView_StartDm1(&view,archive)||!pendant_check(&view,indexed,rgba))goto done;
    M11_GameView_Shutdown(&view);M11_GameView_Init(&view);
    if(!M11_GameView_StartDm1(&view,archive)||!moonstone_check(&view,indexed,rgba))goto done;
    M11_GameView_Shutdown(&view);M11_GameView_Init(&view);
    if(!M11_GameView_StartDm1(&view,archive)||!treasure_pickup_check(&view,indexed,rgba,0))goto done;
    M11_GameView_Shutdown(&view);M11_GameView_Init(&view);
    if(!M11_GameView_StartDm1(&view,archive)||!treasure_pickup_check(&view,indexed,rgba,1))goto done;
    M11_GameView_Shutdown(&view);
    M11_GameView_Init(&view);
    if(!M11_GameView_StartDm1(&view,archive)||!flask_pickup_check(&view,indexed,rgba))goto done;
    M11_GameView_Shutdown(&view);
    M11_GameView_Init(&view);
    if(!M11_GameView_StartDm1(&view,archive)||!synthetic_alcove_check(&view,indexed,rgba))goto done;
    if(!footwear_check(&view,archive,indexed,rgba))goto done;
    if(!vexirk_cast_check(&view,archive,indexed,rgba))goto done;
    if(!vexirk_pair_check(&view,archive,indexed,rgba))goto done;
    if(!vexirk_lateral_check(&view,archive,indexed,rgba))goto done;
    if(!oitu_pickup_check(&view,archive,indexed,rgba))goto done;
    if(!couatl_bite_check(&view,archive,indexed,rgba))goto done;
    if(frames && sourcePixels && modernPixels && substitutions && meshFrames && meshPixels && multiFrames){
        printf("PASS PC34 partial Modern frames=%u source=%u relit=%u EPX=%u meshFrames=%u meshPixels=%u multi=%u\n",
               frames,sourcePixels,modernPixels,substitutions,meshFrames,meshPixels,multiFrames);
        result=0;
    }
done:
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    if(gpuTest)result=1;
    dm1_modern_backend_register_materials(NULL,NULL);
    dm1_modern_backend_register_present(NULL,NULL);
    dm1_modern_gl_adapter_destroy(&adapter);
#endif
    M11_Render_Shutdown();
    return result;
}
