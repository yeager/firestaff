#ifndef DM1_MODERN_BODY_PLACE_H
#define DM1_MODERN_BODY_PLACE_H

#include "dm1_modern_scene.h"

#include <math.h>
#include <string.h>

/* Where the bodies of DM1 Modern stand on the carved stone, and the light of
 * those that burn. Used by the OpenGL scene and by the side bands, which also
 * build without OpenGL. */

/* 0 for a Black Flame, 1 for a Materializer and -1 for a solid body. */
static inline int creature_volume(const Dm1ModernPrimitive *p){
 return p->kind!=DM1_MODERN_CREATURE||!p->sourceCreatureMesh||p->sourceItemMesh?-1:
        p->sourceCreatureType==11?0:p->sourceCreatureType==19?1:-1;
}

/* PC34 draws both rows of a square in one size and only lifts the back row
 * up the picture. The feet mark a spot on the floor of the stone camera: 290
 * pixels focal length, 1.3125 cells back, floor 0.518 below an eye that is
 * 30.9 pixels above the centre. Keep the feet where they are in the picture,
 * but give the body the size and depth of that spot. The front row of the
 * nearest square stands 1.834 away and keeps the size of its graphic. */
static inline void stand_on_stone(const Dm1ModernCamera *camera,float frame,Dm1ModernPrimitive *p){
 const float focal=112.0f/tanf(camera->fieldOfViewRadians*0.5f);
 const float depth=(p->x-camera->x)*cosf(camera->yawRadians)+
                   (p->z-camera->z)*sinf(camera->yawRadians);
 float foot=p->y-0.5f*p->height,drop,distance,size,along;
 if(!(frame>0.0f)||!(depth>0.05f)||!(p->width>0.0f))return;
 drop=30.9f-focal*foot/depth;
 /* DUNGEON.C G0243 lets these four fly, so their lowest point says nothing
  * about the distance. Their row does: the nearest front row has depth 0.75. */
 const int type=p->sourceCreatureType;
 if(type==3||type==8||type==13||type==17)drop=0.518f*290.0f/(depth+1.084f);
 if(!(drop>10.0f))return;
 distance=0.518f*290.0f/drop;
 size=1.834f*depth*frame/(distance*focal*p->width);
 along=(distance-1.3125f+0.4f)/depth;
 if(!(size>0.4f&&size<2.5f&&along>0.6f&&along<1.8f))return;
 size*=along;
 p->width*=size;p->height*=size;
 p->x=camera->x+along*(p->x-camera->x);p->z=camera->z+along*(p->z-camera->z);
 p->y=along*foot+0.5f*p->height;
 foot=p->previousY-0.5f*p->previousCreatureHeight;
 p->previousCreatureWidth*=size;p->previousCreatureHeight*=size;
 p->previousX=camera->x+along*(p->previousX-camera->x);
 p->previousZ=camera->z+along*(p->previousZ-camera->z);
 p->previousY=along*foot+0.5f*p->previousCreatureHeight;
}

/* Undo the fits that the shared meshes need. The body has one size for every
 * view and strikes with the live group. */
static inline void take_body(float frame,Dm1ModernPrimitive *p){
 if(!(p->bodyPixel>0.0f)||!(frame>0.0f))return;
 const float width=p->bodyPixel*frame,move=p->bodyFloor+0.5f*p->height-p->y;
 p->previousCreatureWidth*=width/p->width;p->width=width;
 p->y+=move;p->previousY+=move;
 p->creatureAttack=p->bodyStrike;p->previousCreatureAttack=p->previousBodyStrike;
}

/* A Black Flame and a Materializer light the stone within one and a half
 * squares, and more so when they strike. The values are those of
 * viewport_creature_light in csb_v22_gl_viewport.c. The light does not flicker,
 * so that the kept picture of a quiet view stays valid. */
enum { FIRES=DM1_MODERN_FIRES };
typedef struct { int count; float at[FIRES][4],color[FIRES][4]; } FireLights;
static inline void fire_glow(int kind,float x,float z,float strike,float at[4],float color[4]){
 static const float glow[2][5]={{1.0f,0.26f,0.045f,0.60f,0.35f},{1.0f,0.34f,0.06f,0.16f,0.24f}};
 at[0]=x;at[1]=-0.518f+0.32f;at[2]=z;
 at[3]=glow[kind][3]+glow[kind][4]*roundf(8.0f*fminf(1.0f,fmaxf(0.0f,strike)))/8.0f;
 memcpy(color,glow[kind],3*sizeof(float));
}
/* A teleporter field shines blue on the stone around it. It is steady for the
 * same reason. */
static inline void field_glow(float x,float z,float at[4],float color[4]){
 at[0]=x;at[1]=-0.16f;at[2]=z;at[3]=0.30f;
 color[0]=0.10f;color[1]=0.34f;color[2]=1.0f;color[3]=0.0f;
}
/* The scene's own list holds the flames beside the view. A band gets the whole
 * list of the view that way, and its primitives only repeat those flames. */
static inline FireLights fire_lights(const Dm1ModernScene *scene,const Dm1ModernCamera *camera,int band){
 const float ch=cosf(camera->yawRadians),sh=sinf(camera->yawRadians);
 const float focal=112.0f/tanf(camera->fieldOfViewRadians*0.5f);
 FireLights f;
 memset(&f,0,sizeof(f));
 f.count=scene->fireCount;
 memcpy(f.at,scene->fireAt,sizeof(f.at));memcpy(f.color,scene->fireColor,sizeof(f.color));
 for(int i=0;!band&&i<scene->primitiveCount&&f.count<FIRES;i++){
  const int kind=creature_volume(&scene->primitives[i]);
  if(kind<0)continue;
  Dm1ModernPrimitive p=scene->primitives[i];
  take_body(64.0f,&p);
  stand_on_stone(camera,64.0f,&p);
  float depth=(p.x-camera->x)*ch+(p.z-camera->z)*sh,side=(p.z-camera->z)*ch-(p.x-camera->x)*sh;
  if(depth>5.0f)continue;
  /* stand_on_stone puts a body 0.4 squares behind its place on the stone. */
  if(depth>0.1f){
   side*=focal*(depth+0.9125f)/(290.0f*depth);depth-=0.4f;
  }
  fire_glow(kind,camera->x+depth*ch-side*sh,camera->z+depth*sh+side*ch,p.creatureAttack,
            f.at[f.count],f.color[f.count]);
  f.count++;
 }
 return f;
}

static inline int dm1_modern_resting_fires(const Dm1ModernScene *scene,const Dm1ModernCamera *camera,
                        float at[DM1_MODERN_FIRES][4],float color[DM1_MODERN_FIRES][4]){
 const FireLights f=fire_lights(scene,camera,0);
 memcpy(at,f.at,sizeof(f.at));memcpy(color,f.color,sizeof(f.color));
 /* At rest, or a blow would draw the side bands again. */
 for(int i=0;i<f.count;i++)if(color[i][2]<0.5f)at[i][3]=color[i][1]<0.3f?0.60f:0.16f;
 return f.count;
}

#endif
