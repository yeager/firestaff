/* The kept dungeon must give the same frames as drawing everything.
 * Synthetic scene, no original media. */
#include "dm1_modern_gl_adapter.h"

#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { S=4,W=224*S,H=136*S,N=W*H };

typedef struct Shot {
    float hdr[N*3],depth[N],normal[N*3],velocity[N*2];
    uint16_t ids[N];
} Shot;

static Dm1ModernGlAdapter plain,keeping;
static Dm1ModernScene scene;
static uint8_t owner[224*136],clear[4];
static Dm1ModernCamera camera;
static Shot *want,*got;
static uint32_t frameNumber;

static int draw(Dm1ModernGlAdapter *adapter,Shot *shot,const char *keep)
{
    Dm1ModernFrame frame={W,H,shot->hdr,shot->depth,shot->normal,shot->velocity,shot->ids};
    SDL_SetHint("FIRESTAFF_DM1_MODERN_KEEP_STILL",keep);
    return dm1_modern_gl_adapter_render(adapter,&scene,&camera,1,&frame);
}

/* Draw one frame both ways. Returns the number of differing pixels. */
static int step(int *reused)
{
    int differ=0;
    uint64_t before=dm1_modern_gl_adapter_still_frames(&keeping);
    dm1_modern_camera_advance_jitter(&camera,frameNumber++);
    if(!draw(&plain,want,"0")||!draw(&keeping,got,"1"))return -1;
    *reused=dm1_modern_gl_adapter_still_frames(&keeping)!=before;
    for(int i=0;i<N;i++){
        int bad=want->ids[i]!=got->ids[i]||fabsf(want->depth[i]-got->depth[i])>0.003f*want->depth[i];
        for(int c=0;c<3;c++)bad|=fabsf(want->hdr[i*3+c]-got->hdr[i*3+c])>0.002f+0.01f*want->hdr[i*3+c]||
            fabsf(want->normal[i*3+c]-got->normal[i*3+c])>0.002f;
        for(int c=0;c<2;c++)bad|=fabsf(want->velocity[i*2+c]-got->velocity[i*2+c])>0.01f;
        differ+=bad;
    }
    return differ;
}

/* Draw frames, moving the item in each. The first `fresh` frames must not
 * reuse anything and at least one later frame must. */
static int run(const char *name,int frames,int fresh,int item)
{
    int reuses=0,worst=0;
    for(int n=0;n<frames;n++){
        int reused=0;
        if(item>=0){
            Dm1ModernPrimitive *p=&scene.primitives[item];
            p->previousX=p->x;p->x+=0.03f;
        }
        int differ=step(&reused);
        if(differ<0)return 1;
        if(n<fresh&&reused){fprintf(stderr,"%s: stale frame %d\n",name,n);return 1;}
        reuses+=reused;
        if(differ>worst)worst=differ;
    }
    printf("%s: %d of %d frames reused the dungeon, at most %d of %d pixels differ\n",
           name,reuses,frames,worst,N);
    /* Single pixels may round differently where the item meets the floor and
     * on the edge of a mesh shadow. */
    if(worst>N/5000){fprintf(stderr,"%s: wrong picture\n",name);return 1;}
    if(frames>fresh&&!reuses){fprintf(stderr,"%s: nothing reused\n",name);return 1;}
    return 0;
}

int main(void)
{
    want=calloc(1,sizeof(*want));got=calloc(1,sizeof(*got));
    if(!want||!got)return 1;
    if(!SDL_Init(SDL_INIT_VIDEO)){
        SDL_Quit();SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"offscreen");
        if(!SDL_Init(SDL_INIT_VIDEO))return 77;
    }
    dm1_modern_scene_init(&scene);
    scene.sourceSmoothSurfaces=1;scene.carvedStone=1;
    for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++)
        if(!dm1_modern_scene_set_cell(&scene,x,z,!(x>=2&&x<=8&&z>=4&&z<=6),0))return 2;
    for(int y=0;y<136;y++)for(int x=0;x<224;x++)
        owner[y*224+x]=x<20||x>204?1:y<40?3:y>90?2:1;
    scene.sourceSurfaceOwner=owner;scene.sourceSurfaceOwnerStride=224;
    camera.x=camera.previousX=3.5f;camera.z=camera.previousZ=5.5f;
    camera.fieldOfViewRadians=1.1f;
    Dm1ModernPrimitive item={0};
    item.kind=DM1_MODERN_ITEM;item.materialId=13u;
    item.x=item.previousX=4.6f;item.z=item.previousZ=5.5f;
    item.y=item.previousY=-0.5f;item.width=0.8f;item.height=0.1f;
    item.sprite=(Dm1ModernTexture){clear,1,1,4};
    item.sourceItemFacing=1;item.sourceMaskY=33;
    item.sourceItemMesh=1;item.sourceItemType=5;item.sourceItemSubtype=29;
    if(!dm1_modern_scene_add_primitive(&scene,&item))return 3;
    int reused;
    if(step(&reused)<0)return plain.unavailable?77:4;

    if(run("still party",12,0,0))return 5;
    camera.previousX=camera.x;camera.x=4.5f;
    scene.primitives[0].x=5.6f;
    if(run("first frame after a step",1,1,0))return 6;
    camera.previousX=camera.x;
    if(run("after the step",10,0,0))return 7;
    /* The palette, the map and the source page can change under a still party. */
    scene.sourceRoomWhite/=2;
    if(run("darker palette",10,1,0))return 8;
    if(!dm1_modern_scene_set_cell(&scene,7,5,1,0))return 9;
    if(run("a wall closes",10,1,0))return 10;
    for(int y=100;y<110;y++)memset(owner+y*224+60,1,30);
    if(run("changed source page",10,0,0))return 11;
    scene.pointLightPosition[0]=camera.x+0.12f;scene.pointLightPosition[1]=0.15f;
    scene.pointLightPosition[2]=camera.z+0.10f;
    scene.pointLightColor[0]=1.0f;scene.pointLightColor[1]=0.72f;scene.pointLightColor[2]=0.42f;
    scene.pointLightIntensity=0.15f;scene.pointLightRadius=5.0f;
    scene.pointLightPhysical=1;scene.pointShadowSoftnessRadians=0.035f;
    scene.primitives[0].x=5.6f;
    if(run("torch and moving shadow",10,1,0))return 12;
    /* A party that turns in every frame must not pay for keeping views. */
    for(int n=0;n<4;n++){
        camera.previousYawRadians=camera.yawRadians;camera.yawRadians=(float)(n+1)*1.570796327f;
        int differ=step(&reused);
        if(differ||reused){fprintf(stderr,"turn %d: %d pixels differ, reused %d\n",n,differ,reused);return 13;}
    }
    dm1_modern_gl_adapter_destroy(&plain);dm1_modern_gl_adapter_destroy(&keeping);
    free(want);free(got);
    SDL_Quit();
    return 0;
}
