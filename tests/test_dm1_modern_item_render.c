/* Synthetic static import exercises the real CPU and optional GL rasterizers. */
#include "dm1_modern_item_mesh.h"
#include "dm1_modern_scene.h"
#include "dm1_modern_source_occlusion.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#ifdef DM1_ITEM_RENDER_GL
#include "dm1_modern_gl.h"
#include <SDL3/SDL.h>
#endif
enum { W=448,H=272,N=W*H };
#ifdef DM1_ITEM_MAIL_TEST
#include "dm1_modern_mail_detail.h"
static unsigned mailSubtype=32;
static float mailSaved[N*3];
#endif
#ifdef DM1_ITEM_ROBE_TEST
#include "dm1_modern_cloth_detail.h"
static unsigned robeSubtype=5;
static float mailSaved[N*3];
#endif
#ifdef DM1_ITEM_GREAVES_TEST
#include "dm1_modern_contact_footprint.h"
static unsigned greavesSubtype=46,greavesFloor;
#endif
#ifdef DM1_ITEM_JERKIN_TEST
static unsigned leatherSubtype=16,bootFloor,bootMirror;
#endif
#ifdef DM1_ITEM_CUIRASS_TEST
static unsigned cuirassSubtype=39;
#endif
#ifdef DM1_ITEM_CROWN_TEST
static unsigned crownSubtype=23,crownTilt;
#endif
#ifdef DM1_ITEM_HELMET_TEST
static unsigned helmetSubtype=25,helmetMirror;
#endif
#ifdef DM1_ITEM_SHIELD_TEST
static unsigned shieldSubtype=30,shieldTilt;
#endif
#ifdef DM1_ITEM_HALTER_TEST
static unsigned halterMirror,halterTilt;
#endif
#ifdef DM1_ITEM_KEY_TEST
static unsigned keySubtype=9,keyMirror;
#endif
#if !defined(DM1_ITEM_KEY_TEST) && !defined(DM1_ITEM_HALTER_TEST) && !defined(DM1_ITEM_SHIELD_TEST) && !defined(DM1_ITEM_CROWN_TEST) && !defined(DM1_ITEM_CHEST_TEST) && !defined(DM1_ITEM_RED_POTION_TEST) && !defined(DM1_ITEM_HELMET_TEST) && !defined(DM1_ITEM_JERKIN_TEST) && !defined(DM1_ITEM_CUIRASS_TEST) && !defined(DM1_ITEM_GREAVES_TEST) && !defined(DM1_ITEM_MAIL_TEST) && !defined(DM1_ITEM_ROBE_TEST) && !defined(DM1_ITEM_BOULDER_TEST)
static const DM1ModernCreatureMesh mesh={
  5,18,{
   {-0.6f,0,-0.6f,0,1,0,0,0,0.5f,0},
   { 0.6f,0,-0.6f,0,1,0,1,0,0.5f,0},
   { 0.6f,0, 0.6f,0,1,0,1,1,0.5f,0},
   {-0.6f,0, 0.6f,0,1,0,0,1,0.5f,0},
   {0,1.8f,0,0,1,0,0.5f,0.5f,0.5f,0}},
  {0,1,4,1,2,4,2,3,4,3,0,4,0,3,2,0,2,1}
};
static const DM1ModernCreatureMaterial materials[]={{{0.6f,0.2f,0.1f},0.5f,0.2f,{0,0,0}}};
static const DM1ModernCreatureSurface surfaces[]={
 {0,0,0.5f,0.2f,{0.6f,0.2f,0.1f}}};
static const uint16_t corners[18]={0};
static const DM1ModernItemImport asset={&mesh,materials,surfaces,corners,1,1};
/* Test-only catalog. Production links the separate empty catalog. */
const DM1ModernItemImport *dm1_modern_item_import(unsigned type,unsigned subtype)
{return type==5&&subtype==5?&asset:NULL;}
#endif
static Dm1ModernScene scene;
static float hdr[N*3],depth[N],normal[N*3],velocity[N*2];
static uint16_t material[N];
static uint8_t mask[224*136*4],occluder[112*136*4];
#ifdef DM1_ITEM_RED_POTION_TEST
static unsigned potionSubtype=16;
static int flask_pixels(const uint16_t *ids)
{
 int blue=0,grey=0;
 for(int i=0;i<N;i++)if(ids[i]==13){
  const float *c=hdr+3*i;
  blue+=c[2]>0.02f && c[2]>3*c[1] && c[2]>3*c[0];
  grey+=c[1]>0.01f && c[2]<2*c[1] && c[0]<2*c[1];
 }
 return potionSubtype==20 ? !blue && grey>200 : blue>200;
}
static int green_pixels(const uint16_t *ids)
{
 int count=0;
 for(int i=0;i<N;i++)if(ids[i]==13 && hdr[3*i+1]>2*hdr[3*i] &&
     hdr[3*i+1]>2*hdr[3*i+2] && hdr[3*i+1]>.01f)++count;
 return count;
}
#endif
#ifdef DM1_ITEM_RENDER_GL
static Dm1ModernGl gl;
static uint16_t gpuMaterial[N];
#endif
#ifdef DM1_ITEM_RED_POTION_TEST
/* Keep the foreground flask fixed and switch a larger rear flask
 * between red and green. These two rear materials share the same mesh.
 * Only the left half of the source page belongs to the floor. */
static int stack_check(const Dm1ModernCamera *camera,int gpu)
{
 static float red[N*3],opaqueDepth[N],opaqueVelocity[N*2];
 static uint16_t ids[N];
 Dm1ModernFrame frame={W,H,hdr,depth,normal,velocity,material};
 Dm1ModernPrimitive original=scene.primitives[0],front=original;
 front.sourceMaskX=104;front.sourceMaskY=92;
 front.sprite=(Dm1ModernTexture){mask,16,18,16*4};
 front.width=0.096f;front.height=0.135f;
 Dm1ModernPrimitive rear=front;
 rear.x=rear.previousX=7.4f;rear.width=0.24f;rear.height=0.30f;
 scene.primitives[0]=rear;
 if(!dm1_modern_scene_add_primitive(&scene,&front))return 0;
 for(int pass=0;pass<3;pass++){
  scene.sourceFlaskStack=pass!=0;
  scene.primitives[0].sourceItemSubtype=pass==2?0:16;
#ifdef DM1_ITEM_RENDER_GL
  if(gpu){
   if(!dm1_modern_gl_render(&gl,&scene,camera,&frame))return 0;
  }else
#endif
  if(!dm1_modern_scene_render(&scene,camera,&frame))return 0;
  if(!pass){
   memcpy(opaqueDepth,depth,sizeof(depth));
   memcpy(opaqueVelocity,velocity,sizeof(velocity));
   memcpy(ids,material,sizeof(ids));
  }else if(memcmp(opaqueDepth,depth,sizeof(depth)) ||
           memcmp(opaqueVelocity,velocity,sizeof(velocity)) ||
           memcmp(ids,material,sizeof(ids)))return 0;
  if(pass==1)memcpy(red,hdr,sizeof(red));
 }
 int changed=0,body=0,blocked=0;
 for(int i=0;i<N;i++){
  if(ids[i]!=13 || depth[i]>1.6f)continue;
  /* Supersampling averages both material-13 surfaces at silhouette
   * edges. Compare only the interior of the foreground projection. */
  if(gpu==2 && (i<W || i>=N-W || depth[i-1]>1.6f || depth[i+1]>1.6f ||
                depth[i-W]>1.6f || depth[i+W]>1.6f))continue;
  float dr=red[3*i]-hdr[3*i],dg=hdr[3*i+1]-red[3*i+1];
  if(!isfinite(dr)||!isfinite(dg))return 0;
  if(i%W>=W/2){
   if(fabsf(dr)>0.001f || fabsf(dg)>0.001f)return 0;
   blocked++;
  }else if(dr>0.001f && dg>0.001f){
   changed++;
   body+=i/W>H/2+2;
  }
 }
 printf("G%d %s transmitted rear color %d, body %d, protected %d\n",
        potionSubtype==20?579:501,gpu==2?"GL 2x":gpu?"GL":"CPU",changed,body,blocked);
 scene.primitives[0]=original;scene.primitiveCount=1;scene.sourceFlaskStack=0;
 return changed>=5 && blocked>100 && (potionSubtype==20?body>=50:body==0);
}
/* Only the left half is eligible floor. Varying the background must
 * affect the neck and empty body, preserving depth and ownership. */
static int glass_check(const Dm1ModernCamera *camera,int gpu)
{
 static uint8_t owner[224*136],luma[224*136];
 static float dark[N*3],opaqueDepth[N];
 static uint16_t ids[N];
 Dm1ModernFrame frame={W,H,hdr,depth,normal,velocity,material};
 for(int i=0;i<224*136;i++)owner[i]=i%224<112?2:1;
 scene.sourceSurfaceOwner=owner;
 scene.sourceSurfaceOwnerStride=224;
 scene.sourceSurfaceLuminance=luma;
 scene.sourceSmoothSurfaces=1;
 for(int pass=0;pass<2;pass++){
  memset(luma,pass?160:20,sizeof(luma));
#ifdef DM1_ITEM_RENDER_GL
  if(gpu){
   if(!dm1_modern_gl_render(&gl,&scene,camera,&frame))return 0;
  }else
#endif
  if(!dm1_modern_scene_render(&scene,camera,&frame))return 0;
  if(!pass){
   memcpy(dark,hdr,sizeof(dark));memcpy(opaqueDepth,depth,sizeof(depth));
   memcpy(ids,material,sizeof(ids));
  }
 }
 unsigned neck=0,body=0,blocked=0;
 for(int i=0;i<N;i++){
  if(ids[i]!=material[i])return 0;
  if(material[i]!=13)continue;
  if(opaqueDepth[i]!=depth[i])return 0;
  float change=hdr[3*i+2]-dark[3*i+2];
  if(!isfinite(change)||change< -0.001f||change>0.32f)return 0;
  if(i%W>=W/2){
   if(fabsf(change)>0.001f)return 0;
   blocked++;
  }else if(change>0.01f){
   if(i/W<H/2-12)neck++;
   if(i/W>H/2+12)body++;
  }
 }
 printf("G%d %s transmitted neck %u, body %u, protected %u\n",
        potionSubtype==20?579:501,gpu?"GL":"CPU",neck,body,blocked);
 return neck>100 && blocked>500 && (potionSubtype==20?body>500:body==0) &&
        stack_check(camera,gpu);
}
#endif
#ifdef DM1_ITEM_GREAVES_TEST
/* G521. Both plates and the loose end of the tie should meet the
 * same floor. Check the actual projected lip in both handed views. */
static int leg_plate_support(const Dm1ModernPrimitive *p,const Dm1ModernCamera *camera)
{
 const DM1ModernItemImport *floor=dm1_modern_item_pose(p);
 if(!floor||floor->materialCount!=2)return 0;
 float scale=dm1_creature_horizontal_scale(floor->rest,p->width);
 float lowest=-INFINITY,rough=0,smooth=1;
 unsigned contacts=0;
 Dm1ModernPrimitive pose=*p;
 pose.sourceCreatureFacing=p->sourceItemFacing;
 for(unsigned i=0;i<floor->rest->vertexCount;i++){
  const DM1ModernCreatureVertex *v=floor->rest->vertices+i;
  if(v->y<0||v->y>1.8001f)return 0;
  float world[3],n[3];
  dm1_creature_transform(&pose,v,scale,world,n);
  float row=101.0f-world[1]*112.0f/((world[0]-camera->x)*tanf(0.55f));
  if(!isfinite(row))return 0;
  lowest=fmaxf(lowest,row);
  if(!v->material){
   rough=fmaxf(rough,floor->surfaces[i].roughness);
   smooth=fminf(smooth,floor->surfaces[i].roughness);
  }
  if(v->y<0.000002f){
   if(row<125.0f||row>131.01f)return 0;
   contacts|=v->material?4u:v->x<0?1u:2u;
  }
 }
 return contacts==7u && fabsf(lowest-131.0f)<0.01f && rough-smooth>0.15f;
}

/* Use the corresponding inventory vertices to identify each rigid plate.
 * Uniform thin-shell centroids must lie inside their support triangles. */
static int greave_support(const Dm1ModernPrimitive *p,const Dm1ModernCamera *camera)
{
 const DM1ModernItemImport *floor=dm1_modern_item_pose(p);
 const DM1ModernItemImport *icon=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,p->sourceItemSubtype);
 float ground[4],foot[2][3][2]={0},area[2]={0},cx[2]={0},cz[2]={0};
 unsigned count[2]={0};
 float left=-INFINITY,right=INFINITY;
 if(!floor||!icon||floor->rest==icon->rest||floor->materialCount!=3||
    floor->rest->indexCount<=icon->rest->indexCount||
    !dm1_contact_ground_footprint(p,camera,ground)||ground[2]<=0||ground[3]<=0)return 0;
 float scale=dm1_creature_horizontal_scale(floor->rest,p->width);
 Dm1ModernPrimitive pose=*p;
 pose.sourceCreatureFacing=p->sourceItemFacing;
 unsigned straps[2]={0};
 for(unsigned i=0;i<floor->rest->indexCount;i+=3){
  /* The steel triangles keep the inventory order. The leather pieces
   * belong to the side of the separating plane where they attach. */
  int strap=i>=icon->rest->indexCount;
  const DM1ModernCreatureVertex *first=floor->rest->vertices+floor->rest->indices[i];
  unsigned leg=strap ? first->x*0.8660254f+first->z*0.5f > (left+right)*0.5f :
                       icon->rest->vertices[icon->rest->indices[i]].y>0.9f;
  if(strap)straps[leg]++;
  float q[3][3];
  for(int j=0;j<3;j++){
   const DM1ModernCreatureVertex *v=floor->rest->vertices+floor->rest->indices[i+j];
   if((v->material==2)!=strap||(strap&&v->y<=0))return 0;
   float x=v->x,z=v->z,axis=x*0.8660254f+z*0.5f;
   if(leg)right=fminf(right,axis);else left=fmaxf(left,axis);
   if(v->y<0||v->y>1.8001f)return 0;
   float world[3],n[3];
   dm1_creature_transform(&pose,v,scale,world,n);
   if(fabsf(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]-1)>0.001f)return 0;
   q[j][0]=x;q[j][1]=v->y*p->height/(1.8f*scale);q[j][2]=z;
   if(v->y!=0)continue;
   float depth=world[0]-camera->x;
   float row=101.0f-world[1]*112.0f/(depth*tanf(0.55f));
   if(row<126.0f||row>131.01f)return 0;
   unsigned k=0;
   while(k<count[leg]&&(foot[leg][k][0]!=x||foot[leg][k][1]!=z))k++;
   if(k==count[leg]){
    if(k==3)return 0;
    foot[leg][k][0]=x;foot[leg][k][1]=z;count[leg]++;
   }
  }
  float u[3],v[3];
  for(int j=0;j<3;j++){u[j]=q[1][j]-q[0][j];v[j]=q[2][j]-q[0][j];}
  float weight=hypotf(hypotf(u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2]),
                       u[0]*v[1]-u[1]*v[0]);
  area[leg]+=weight;
  cx[leg]+=weight*(q[0][0]+q[1][0]+q[2][0])/3;
  cz[leg]+=weight*(q[0][2]+q[1][2]+q[2][2])/3;
 }
 if(right-left<0.37f||!straps[0]||!straps[1])return 0;
 for(unsigned leg=0;leg<2;leg++){
  if(count[leg]!=3||!(area[leg]>0))return 0;
  float previous=0;
  for(unsigned j=0;j<3;j++){
   float *a=foot[leg][j],*b=foot[leg][(j+1)%3];
   float dx=b[0]-a[0],dz=b[1]-a[1];
   float distance=(dx*(cz[leg]/area[leg]-a[1])-dz*(cx[leg]/area[leg]-a[0]))/hypotf(dx,dz);
   if(!isfinite(distance)||fabsf(distance)<0.38f||previous*distance<0)return 0;
   previous=distance;
  }
 }
 return 1;
}
#endif
static int render(int clipped,unsigned *coverage)
{
 Dm1ModernCamera camera={0};Dm1ModernPrimitive p={0};
 Dm1ModernFrame frame={W,H,hdr,depth,normal,velocity,material};
 camera.x=camera.previousX=5.5f;camera.z=camera.previousZ=6.5f;
 camera.fieldOfViewRadians=1.1f;
 p.kind=DM1_MODERN_ITEM;p.materialId=13;
 p.sourceItemMesh=1;p.sourceItemType=5;p.sourceItemSubtype=5;p.sourceItemFacing=1;
#ifdef DM1_ITEM_KEY_TEST
 p.sourceItemType=THING_TYPE_JUNK;p.sourceItemSubtype=keySubtype;p.sourceItemFacing=3;
 p.sourceItemMirror=keyMirror;
#elif defined(DM1_ITEM_HALTER_TEST)
 p.sourceItemType=THING_TYPE_ARMOUR;p.sourceItemSubtype=57;p.sourceItemFacing=3;
 p.sourceItemDisplayTilt=halterTilt;p.sourceItemMirror=halterMirror;
#elif defined(DM1_ITEM_SHIELD_TEST)
 p.sourceItemType=THING_TYPE_ARMOUR;p.sourceItemSubtype=shieldSubtype;p.sourceItemFacing=3;
 p.sourceItemDisplayTilt=shieldTilt;
#elif defined(DM1_ITEM_CROWN_TEST)
 p.sourceItemType=THING_TYPE_ARMOUR;p.sourceItemSubtype=crownSubtype;p.sourceItemFacing=3;
 p.sourceItemDisplayTilt=crownTilt;
#elif defined(DM1_ITEM_BOULDER_TEST)
 p.sourceItemType=THING_TYPE_JUNK;p.sourceItemSubtype=25;p.sourceItemFacing=3;
#elif defined(DM1_ITEM_ROBE_TEST)
 p.sourceItemType=THING_TYPE_ARMOUR;p.sourceItemSubtype=robeSubtype;p.sourceItemFacing=3;
#elif defined(DM1_ITEM_MAIL_TEST)
 p.sourceItemType=THING_TYPE_ARMOUR;p.sourceItemSubtype=mailSubtype;p.sourceItemFacing=3;
#elif defined(DM1_ITEM_GREAVES_TEST)
 p.sourceItemType=THING_TYPE_ARMOUR;p.sourceItemSubtype=greavesSubtype;p.sourceItemFacing=3;
#elif defined(DM1_ITEM_CUIRASS_TEST)
 p.sourceItemType=THING_TYPE_ARMOUR;p.sourceItemSubtype=cuirassSubtype;p.sourceItemFacing=3;
#elif defined(DM1_ITEM_JERKIN_TEST)
 p.sourceItemType=THING_TYPE_ARMOUR;p.sourceItemSubtype=leatherSubtype;p.sourceItemFacing=3;
#elif defined(DM1_ITEM_HELMET_TEST)
 p.sourceItemType=THING_TYPE_ARMOUR;p.sourceItemSubtype=helmetSubtype;p.sourceItemFacing=3;
 p.sourceItemMirror=helmetMirror;
#elif defined(DM1_ITEM_CHEST_TEST)
 p.sourceItemType=THING_TYPE_CONTAINER;p.sourceItemSubtype=0;p.sourceItemFacing=3;
#elif defined(DM1_ITEM_RED_POTION_TEST)
 p.sourceItemType=THING_TYPE_POTION;p.sourceItemSubtype=potionSubtype;p.sourceItemFacing=3;
#endif
 p.x=p.previousX=7.0f;p.z=p.previousZ=6.5f;p.width=0.8f;p.height=1.0f;
#ifdef DM1_ITEM_HELMET_TEST
 if(helmetSubtype>=38)p.height=p.width*(20.0f/34.0f);
#endif
#ifdef DM1_ITEM_JERKIN_TEST
 if(leatherSubtype==3){
  p.height=p.width*(3.6f/44.0f);
  p.sourceItemDisplayTilt=1;
 }else if(leatherSubtype==4||leatherSubtype==18){
  p.height=bootFloor?p.width*(24.0f/74.0f):0.75f;
  p.sourceItemMirror=bootMirror;
 }else p.height=p.width*(leatherSubtype==16?16.0f:10.0f)/64.0f;
#endif
#ifdef DM1_ITEM_CUIRASS_TEST
 p.height=p.width*(25.0f/59.0f);
#endif
#ifdef DM1_ITEM_GREAVES_TEST
 p.height=p.width*(25.0f/64.0f);
#endif
#ifdef DM1_ITEM_KEY_TEST
 p.height=p.width*DM1_MODERN_KEY_HEIGHT_RATIO;
#elif defined(DM1_ITEM_HALTER_TEST)
 p.height=p.width*DM1_MODERN_HALTER_HEIGHT_RATIO;
#elif defined(DM1_ITEM_SHIELD_TEST)
 dm1_modern_shield_size(dm1_modern_shield_icon(shieldSubtype),&p.width,&p.height);
#elif defined(DM1_ITEM_CROWN_TEST)
 p.height=p.width*(6.32f/21.0f);
#elif defined(DM1_ITEM_BOULDER_TEST)
 p.height=p.width*(14.0f/23.0f);
#endif
#ifdef DM1_ITEM_ROBE_TEST
 p.height=p.width*0.25f;
#endif
#ifdef DM1_ITEM_MAIL_TEST
 p.height=p.width*(21.0f/59.0f);
 if(dm1_modern_floor_mail_icon(mailSubtype)>=0&&mailSubtype!=54u)
  p.height*=dm1_modern_lower_mail_height(mailSubtype);
#endif
 p.sourceMaskX=0;p.sourceMaskY=33;
 memset(mask,255,sizeof(mask));memset(occluder,255,sizeof(occluder));
 if(clipped==1)dm1_modern_source_occlude(mask,10,11,112,33,112,136,occluder);
 /* Earlier or same-sequence writers cannot erase the current item. */
 dm1_modern_source_occlude(mask,10,9,0,33,112,136,occluder);
 p.sprite=(Dm1ModernTexture){mask,224,136,224*4};
 p.sourceVisibility=(Dm1ModernTexture){mask,224,136,224*4};
#ifdef DM1_ITEM_GREAVES_TEST
 if(greavesFloor){
  /* Map 11, G521 west at (24,28) and G555 south at (29,29), plus reflections. */
  int plate=dm1_modern_leg_plate_icon(greavesSubtype)>=0;
  int w=plate?36:42,h=plate?17:16,origin=plate?124:63,top=plate?114:115;
  if(greavesFloor==2)origin=224-origin-w;
  Dm1ModernTexture sprite={mask,w,h,w*4};
  if(!dm1_modern_source_creature_from_pc34_rect(&camera,1.0f,origin,top,w,h,0,&sprite,&p))return 0;
  p.kind=DM1_MODERN_ITEM;p.materialId=13;
  p.sourceItemType=THING_TYPE_ARMOUR;p.sourceItemSubtype=greavesSubtype;
  p.sourceItemMesh=1;p.sourceItemFacing=3;p.sourceItemMirror=greavesFloor==2;
  p.sourceMaskX=origin;p.sourceMaskY=top;
  p.sourceVisibility=(Dm1ModernTexture){mask,224,136,224*4};
  if(plate){
   dm1_modern_fit_floor_leg_plate(&p);
   if(!leg_plate_support(&p,&camera))return 0;
  }
  else if(!dm1_modern_fit_floor_greaves(&p)||!greave_support(&p,&camera))return 0;
 }
#endif
 static uint8_t transparent[224*136*4];
 if(clipped==4)p.sprite=(Dm1ModernTexture){transparent,224,136,224*4};
 if(clipped==3){p.sourceItemMesh=0;p.sourceItemSubtype=6;}
 dm1_modern_scene_init(&scene);
#if defined(DM1_ITEM_MAIL_TEST) || defined(DM1_ITEM_ROBE_TEST)
 scene.creatureMeshDetailStrength=0.8f;
#endif
 if(clipped==2&&!dm1_modern_scene_set_cell(&scene,6,6,1,0))return 0;
 if(!dm1_modern_scene_add_primitive(&scene,&p)||
    !dm1_modern_scene_render(&scene,&camera,&frame))return 0;
#if defined(DM1_ITEM_MAIL_TEST) || defined(DM1_ITEM_ROBE_TEST)
 if(!clipped){
  memcpy(mailSaved,hdr,sizeof(mailSaved));
  scene.creatureMeshDetailStrength=0.0f;
  if(!dm1_modern_scene_render(&scene,&camera,&frame))return 0;
  unsigned changed=0;
  for(int i=0;i<N;i++)if(material[i]==13&&fabsf(mailSaved[i*3]-hdr[i*3])>0.001f)changed++;
  if(changed<50)return 0;
  scene.creatureMeshDetailStrength=0.8f;
  if(!dm1_modern_scene_render(&scene,&camera,&frame))return 0;
 }
#endif
 *coverage=0;
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  int i=y*W+x;
  if(material[i]!=13)continue;
  if((clipped==1&&x>=224)||!isfinite(depth[i])||!isfinite(hdr[3*i]))return 0;
#if defined(DM1_ITEM_KEY_TEST) || defined(DM1_ITEM_HALTER_TEST) || defined(DM1_ITEM_SHIELD_TEST) || defined(DM1_ITEM_CROWN_TEST) || defined(DM1_ITEM_CHEST_TEST) || defined(DM1_ITEM_HELMET_TEST) || defined(DM1_ITEM_JERKIN_TEST) || defined(DM1_ITEM_CUIRASS_TEST) || defined(DM1_ITEM_GREAVES_TEST) || defined(DM1_ITEM_MAIL_TEST) || defined(DM1_ITEM_ROBE_TEST) || defined(DM1_ITEM_BOULDER_TEST)
  float n2=0;
  for(int c=0;c<3;c++)n2+=normal[3*i+c]*normal[3*i+c];
  if(!isfinite(n2)||n2<0.9f||n2>1.1f)return 0;
#endif
  ++*coverage;
 }
#ifdef DM1_ITEM_RED_POTION_TEST
 if(potionSubtype==0 && green_pixels(material)<20)return 0;
 if((potionSubtype==6||potionSubtype==20)&&!flask_pixels(material))return 0;
#endif
#ifdef DM1_ITEM_RENDER_GL
 Dm1ModernFrame gpu={W,H,hdr,depth,NULL,NULL,gpuMaterial};
 if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 0;
#if defined(DM1_ITEM_MAIL_TEST) || defined(DM1_ITEM_ROBE_TEST)
 if(!clipped){
  memcpy(mailSaved,hdr,sizeof(mailSaved));
  scene.creatureMeshDetailStrength=0.0f;
  if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 0;
  unsigned changed=0;
  for(int i=0;i<N;i++)if(gpuMaterial[i]==13&&fabsf(mailSaved[i*3]-hdr[i*3])>0.001f)changed++;
  if(changed<50)return 0;
  scene.creatureMeshDetailStrength=0.8f;
  if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 0;
 }
#endif
 unsigned difference=0;
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  int i=y*W+x;
  if(gpuMaterial[i]==13&&((clipped==1&&x>=224)||
      !isfinite(hdr[3*i])||!isfinite(hdr[3*i+1])||!isfinite(hdr[3*i+2])))return 0;
  difference+=(material[i]==13)!=(gpuMaterial[i]==13);
 }
 if(difference>*coverage/10+16)return 0;
#ifdef DM1_ITEM_RED_POTION_TEST
 if(potionSubtype==0 && green_pixels(gpuMaterial)<20)return 0;
 if((potionSubtype==6||potionSubtype==20)&&!flask_pixels(gpuMaterial))return 0;
#endif
#endif
#ifdef DM1_ITEM_RED_POTION_TEST
 if(!clipped && (potionSubtype==6 || potionSubtype==20)){
  if(!glass_check(&camera,0))return 0;
#ifdef DM1_ITEM_RENDER_GL
  if(!glass_check(&camera,1) || !dm1_modern_gl_set_supersampling(&gl,2) ||
     !stack_check(&camera,2) || !dm1_modern_gl_set_supersampling(&gl,1))return 0;
#endif
 }
#endif
#ifdef DM1_ITEM_ROBE_TEST
 if(robeSubtype==10&&!clipped){
  /* A grazing scatter term must vanish with the incident light.
   * The haze also contributes radiance independently of the sky. */
  scene.lightIntensity=scene.pointLightIntensity=0;
  memset(scene.atmosphere.color,0,sizeof(scene.atmosphere.color));
  memset(scene.environmentColor,0,sizeof(scene.environmentColor));
  /* Atmospheric in-scattering has its own color in this isolated test. */
  scene.atmosphere.density=0;
  if(!dm1_modern_scene_render(&scene,&camera,&frame))return 0;
  for(int i=0;i<N;i++)if(material[i]==13)
   for(int c=0;c<3;c++)if(fabsf(hdr[3*i+c])>1e-5f)return 0;
#ifdef DM1_ITEM_RENDER_GL
  /* The fallback environment is baked on material upload. */
  if(!dm1_modern_gl_upload_materials(&gl,&scene)||
     !dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 0;
  for(int i=0;i<N;i++)if(gpuMaterial[i]==13)
   for(int c=0;c<3;c++)if(fabsf(hdr[3*i+c])>1e-5f)return 0;
  dm1_modern_scene_init(&scene);
  if(!dm1_modern_gl_upload_materials(&gl,&scene))return 0;
#endif
 }
#endif
 return clipped==2?*coverage==0:*coverage>20;
}
#if defined(DM1_ITEM_MAIL_TEST) || defined(DM1_ITEM_ROBE_TEST)
static int garment_surfaces(const DM1ModernItemImport *a,unsigned subtype)
{
 const DM1ModernCreatureMesh *m=a->rest;
 unsigned used=0;
 if(a->materialCount!=3||a->materials[1].metallic!=0||
    a->materials[1].baseColor[0]<=a->materials[1].baseColor[2])return 0;
 for(unsigned i=0;i<m->indexCount;i+=3){
  const DM1ModernCreatureSurface *p=a->surfaces+a->corners[i];
  const DM1ModernCreatureSurface *q=a->surfaces+a->corners[i+1];
  const DM1ModernCreatureSurface *r=a->surfaces+a->corners[i+2];
  unsigned mat=m->vertices[m->indices[i]].material;
  float area=(q->u-p->u)*(r->v-p->v)-(r->u-p->u)*(q->v-p->v);
  if(!isfinite(area)||fabsf(area)<1e-10f||mat>=3)return 0;
  if(dm1_modern_woven_surface(subtype,mat)!=(subtype<32&&mat==0)||
     dm1_modern_mail_surface(subtype,mat)!=(subtype>=32&&mat==0))return 0;
  used|=1u<<mat;
 }
 return used==7;
}
#endif

int main(void)
{
 unsigned full,clipped,wall,fallback,smooth;
#ifdef DM1_ITEM_RENDER_GL
 SDL_Window *window;SDL_GLContext context;
 if(!SDL_Init(SDL_INIT_VIDEO)){
  SDL_Quit();SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"offscreen");
  if(!SDL_Init(SDL_INIT_VIDEO))return 77;
 }
 if(!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE))return 77;
 window=SDL_CreateWindow("Item mesh test",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
 if(!window||!(context=SDL_GL_CreateContext(window))||!dm1_modern_gl_create(&gl,W,H))return 77;
#endif
#if defined(DM1_ITEM_RED_POTION_TEST)
 {
  const DM1ModernItemImport *potion=dm1_modern_item_import(THING_TYPE_POTION,16);
  unsigned used=0;
  if(!dm1_modern_item_import_valid(potion)||potion->materialCount!=3)return 1;
  for(unsigned i=0;i<potion->rest->vertexCount;i++){
   const DM1ModernCreatureVertex *v=&potion->rest->vertices[i];
   float length=v->nx*v->nx+v->ny*v->ny+v->nz*v->nz;
   if(fabsf(length-1.0f)>0.001f||v->y<0||v->y>1.8f||
      hypotf(v->x,v->z)>0.631f)return 1;
   used|=1u<<v->material;
  }
  if(used!=7u||potion->materials[0].baseColor[0]<
     10*potion->materials[0].baseColor[1])return 1;
  const DM1ModernItemImport *green=dm1_modern_item_import(THING_TYPE_POTION,0);
  if(!dm1_modern_item_import_valid(green)||green->rest!=potion->rest||
     green->materials[0].baseColor[1]<10*green->materials[0].baseColor[0])return 1;
  for(unsigned i=1;i<=5;i++)
   if(dm1_modern_item_import(THING_TYPE_POTION,i)!=green)return 1;
  potionSubtype=0;
  unsigned greenCoverage;
  if(!render(0,&greenCoverage))return 1;
  const DM1ModernItemImport *blue=dm1_modern_item_import(THING_TYPE_POTION,6);
  const DM1ModernItemImport *empty=dm1_modern_item_import(THING_TYPE_POTION,20);
  if(!dm1_modern_item_import_valid(blue)||!dm1_modern_item_import_valid(empty)||
     blue->rest!=empty->rest||blue->rest==green->rest||blue->surfaces==empty->surfaces||
     blue->rest->vertexCount!=1408||blue->rest->indexCount!=4032)return 1;
  for(unsigned i=7;i<=15;i++)
   if(dm1_modern_item_import(THING_TYPE_POTION,i)!=blue)return 1;
  float width=0,neck=0;
  for(unsigned i=0;i<blue->rest->vertexCount;i++){
   const DM1ModernCreatureVertex *v=blue->rest->vertices+i;
   float radius=hypotf(v->x,v->z);
   if(fabsf(v->nx*v->nx+v->ny*v->ny+v->nz*v->nz-1)>0.001f)return 1;
   if(v->y>0.95f&&v->y<1.46f)neck=fmaxf(neck,2*radius);
   width=fmaxf(width,2*radius);
  }
  if(fabsf(width-1.2f)>0.001f||fabsf(neck-0.36f)>0.001f)return 1;
  potionSubtype=6;
  if(!render(0,&full)||!render(1,&clipped)||clipped>=full)return 1;
  potionSubtype=20;
  if(!render(0,&smooth)||smooth!=full)return 1;
  potionSubtype=16;
 }
#endif
#if defined(DM1_ITEM_KEY_TEST)
 {
  const DM1ModernItemImport *iron=dm1_modern_floor_item_import_checked(THING_TYPE_JUNK,9);
  const DM1ModernItemImport *gold=dm1_modern_floor_item_import_checked(THING_TYPE_JUNK,17);
  unsigned contacts=0,coverage;
  if(!iron||!gold||iron==gold||iron->rest!=gold->rest||iron->rest->indexCount!=1260||
     iron->materials[0].baseColor[2]<=gold->materials[0].baseColor[2]||
     iron->materials[0].metallic<0.7f||gold->materials[0].metallic<0.7f)return 1;
  for(unsigned i=0;i<iron->rest->vertexCount;i++){
   const DM1ModernCreatureVertex *v=iron->rest->vertices+i;
   float n=v->nx*v->nx+v->ny*v->ny+v->nz*v->nz;
   if(!isfinite(n)||fabsf(n-1)>0.001f||v->y<0||v->y>1.8001f)return 1;
   if(v->y<0.0001f)contacts|=v->x<0?1u:v->z<0?2u:4u;
  }
  if(contacts!=7u)return 1;
  for(unsigned v=9;v<=24;v++)
   if(dm1_modern_item_import_checked(THING_TYPE_JUNK,v)||
      dm1_modern_floor_item_import_checked(THING_TYPE_JUNK,v)!=(v>=17?gold:iron))return 1;
  for(keySubtype=9;keySubtype<=17;keySubtype+=8)
   for(keyMirror=0;keyMirror<=1;keyMirror++)
    if(!render(0,&coverage)||coverage<100)return 1;
  keySubtype=9;keyMirror=0;
 }
#endif
#if defined(DM1_ITEM_HALTER_TEST)
 {
  const DM1ModernItemImport *halter=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,57);
  const DM1ModernItemImport *ring=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,23);
  unsigned roles=0,coverage;
  float left=INFINITY,right=-INFINITY;
  if(!halter||!ring||halter->rest==ring->rest||halter->materialCount!=3||
     halter->rest->vertexCount!=692||halter->rest->indexCount!=4104||
     halter->surfaceCount!=4104||halter->materials[0].metallic<0.7f||
     halter->materials[1].metallic<0.7f||halter->materials[2].metallic!=0)return 1;
  for(unsigned i=0;i<halter->surfaceCount;i++){
   const float *n=halter->surfaces[halter->corners[i]].normal;
   float len=n[0]*n[0]+n[1]*n[1]+n[2]*n[2];
   const DM1ModernCreatureVertex *v=halter->rest->vertices+halter->rest->indices[i];
   if(!isfinite(len)||fabsf(len-1)>0.001f)return 1;
   left=fminf(left,v->x);right=fmaxf(right,v->x);
   roles|=1u<<v->material;
  }
  if(roles!=7||fabsf(left+right)>0.0001f)return 1;
  for(halterTilt=0;halterTilt<=1;halterTilt++)
   for(halterMirror=0;halterMirror<=1;halterMirror++)
    if(!render(0,&coverage)||coverage<100)return 1;
  halterMirror=halterTilt=0;
 }
#endif
#if defined(DM1_ITEM_SHIELD_TEST)
 {
  const DM1ModernItemImport *shield=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,30);
  const DM1ModernItemImport *small=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,28);
  const unsigned variants[]={30,42,47,52,28,29,31};
  unsigned roles=0,coverage;
  if(!shield||!small||small==shield||small->rest->vertexCount!=shield->rest->vertexCount||
     shield->materialCount!=3||shield->rest->indexCount!=3132||
     shield->materials[0].metallic!=0||shield->materials[0].roughness<0.7f||
     shield->materials[1].metallic<0.7f||shield->materials[2].metallic<0.7f)return 1;
  for(unsigned i=0;i<shield->rest->vertexCount;i++){
   const DM1ModernCreatureVertex *v=shield->rest->vertices+i;
   const DM1ModernCreatureVertex *r=small->rest->vertices+i;
   float len=r->nx*r->nx+r->ny*r->ny+r->nz*r->nz;
   if(!isfinite(len)||fabsf(len-1)>0.001f||
      fabsf(r->x-v->x*57.0f/70.0f)>0.00001f||
      fabsf(r->z-v->z*23.0f/20.0f)>0.00001f||
      r->y!=v->y||r->material!=v->material)return 1;
   float n=v->nx*v->nx+v->ny*v->ny+v->nz*v->nz;
   if(!isfinite(n)||fabsf(n-1)>0.001f||v->y<0||v->y>1.8001f)return 1;
   roles|=1u<<v->material;
  }
  if(roles!=7)return 1;
  for(unsigned i=0;i<7;i++){
   shieldSubtype=variants[i];
   if(dm1_modern_item_import_checked(THING_TYPE_ARMOUR,shieldSubtype)!=(i<4?shield:small))return 1;
   for(shieldTilt=0;shieldTilt<=1;shieldTilt++)
    if(!render(0,&coverage)||coverage<100)return 1;
  }
  shieldSubtype=28;shieldTilt=0;
  if(!render(0,&coverage)||!render(1,&clipped)||clipped>=coverage)return 1;
  shieldSubtype=30;
 }
#endif
#if defined(DM1_ITEM_CROWN_TEST)
 {
  const DM1ModernItemImport *ring=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,23);
  unsigned roles=0,coverage;
  if(!ring||ring!=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,24)||
     ring->materialCount!=4||ring->rest->vertexCount!=804||ring->rest->indexCount!=4680||
     ring->surfaceCount!=4680||ring->materials[0].metallic<0.7f||
     ring->materials[1].metallic<0.7f||ring->materials[2].metallic!=0)return 1;
  for(unsigned i=0;i<ring->surfaceCount;i++){
   const float *n=ring->surfaces[ring->corners[i]].normal;
   float len=n[0]*n[0]+n[1]*n[1]+n[2]*n[2];
   if(!isfinite(len)||fabsf(len-1)>0.001f)return 1;
   roles|=1u<<ring->rest->vertices[ring->rest->indices[i]].material;
  }
  if(roles!=15||ring->materials[3].baseColor[2]<=ring->materials[3].baseColor[0])return 1;
  for(crownSubtype=23;crownSubtype<=24;crownSubtype++)
   for(crownTilt=0;crownTilt<=1;crownTilt++)
    if(!render(0,&coverage)||coverage<100)return 1;
  crownSubtype=23;crownTilt=0;
 }
#endif
#if defined(DM1_ITEM_BOULDER_TEST)
 {
  const DM1ModernItemImport *rock=dm1_modern_item_import_checked(THING_TYPE_JUNK,25);
  unsigned coverage;
  float lo=INFINITY,hi=-INFINITY;
  float darkest=1,brightest=0,smoothest=1,roughest=0;
  if(!rock||rock->materialCount!=1||rock->rest->indexCount<100||
     rock->materials[0].metallic!=0||rock->materials[0].roughness<0.7f)return 1;
  for(unsigned i=0;i<rock->rest->vertexCount;i++){
   const DM1ModernCreatureVertex *v=rock->rest->vertices+i;
   float n=v->nx*v->nx+v->ny*v->ny+v->nz*v->nz;
   if(v->material||!isfinite(n)||fabsf(n-1)>0.001f)return 1;
   lo=fminf(lo,v->y);hi=fmaxf(hi,v->y);
  }
  for(unsigned i=0;i<rock->surfaceCount;i++){
   const DM1ModernCreatureSurface *s=rock->surfaces+i;
   darkest=fminf(darkest,s->baseColor[0]);brightest=fmaxf(brightest,s->baseColor[0]);
   smoothest=fminf(smoothest,s->roughness);roughest=fmaxf(roughest,s->roughness);
  }
  /* A raw CSB height of 0.158 collapsed G575 to a thin slice.
   * Check both the normalized height and the visible 23:14 aspect. */
  if(fabsf(lo)>0.0001f||fabsf(hi-1.8f)>0.0001f||brightest-darkest<0.2f||
     roughest-smoothest<0.08f||!render(0,&coverage)||coverage<100)return 1;
  int left=W,right=-1,top=H,bottom=-1;
  for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(material[y*W+x]==13){
   if(x<left)left=x;
   if(x>right)right=x;
   if(y<top)top=y;
   if(y>bottom)bottom=y;
  }
  if(right<=left||fabsf((float)(bottom-top+1)/(right-left+1)-14.0f/23.0f)>0.09f)return 1;
 }
#endif
#if defined(DM1_ITEM_ROBE_TEST)
 {
  const DM1ModernItemImport *plain=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,5);
  const DM1ModernItemImport *fine=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,7);
  float dx,dy,h0,h1;
  unsigned baseline,variant,used=0;
  if(!plain||!fine||plain->rest!=fine->rest||plain->surfaces==fine->surfaces||
     !garment_surfaces(plain,5)||!garment_surfaces(fine,7)||
     fine->materials[2].metallic<=plain->materials[2].metallic||
     fine->materials[0].baseColor[0]<=plain->materials[0].baseColor[0]||
     dm1_modern_item_import(THING_TYPE_ARMOUR,6)||dm1_modern_item_import(THING_TYPE_ARMOUR,8))return 1;
  for(unsigned i=0;i<plain->rest->vertexCount;i++){
   const DM1ModernCreatureVertex *v=plain->rest->vertices+i;
   if(v->material>=3||!isfinite(v->nx)||!isfinite(v->ny)||!isfinite(v->nz))return 1;
   used|=1u<<v->material;
  }
  h0=dm1_cloth_weave(0,0,&dx,&dy);
  h1=dm1_cloth_weave(0.25f/40.0f,0.25f/16.0f,&dx,&dy);
  if(used!=7||!isfinite(dx)||!isfinite(dy)||h1<h0+0.9f)return 1;
  if(!render(0,&baseline))return 1;
  robeSubtype=7;
  if(!render(0,&variant)||variant!=baseline)return 1;
  const DM1ModernItemImport *elven=dm1_modern_floor_item_import_checked(THING_TYPE_ARMOUR,13);
  if(!elven||elven->rest==plain->rest||elven->materialCount!=4||
     dm1_modern_floor_item_import_checked(THING_TYPE_ARMOUR,14)!=elven)return 1;
  used=0;
  for(unsigned i=0;i<elven->rest->vertexCount;i++){
   const DM1ModernCreatureVertex *v=elven->rest->vertices+i;
   if(v->material>=4||v->y<0||v->y>1.8001f||
      dm1_modern_woven_surface(13,v->material)!=(v->material==0))return 1;
   used|=1u<<v->material;
  }
  robeSubtype=13;
  if(used!=15||!render(0,&baseline)||baseline<100)return 1;
  robeSubtype=14;
  if(!render(0,&variant)||variant!=baseline)return 1;
  const DM1ModernItemImport *shirt=dm1_modern_floor_item_import_checked(THING_TYPE_ARMOUR,10);
  if(!dm1_modern_item_import_valid(shirt)||shirt->rest==plain->rest||shirt->rest==elven->rest||
     shirt->materialCount!=2||shirt->materials[0].baseColor[0]<0.8f||
     shirt->materials[1].baseColor[0]>0.01f||shirt->materials[1].baseColor[1]<0.6f||
     shirt->materials[1].baseColor[2]<0.6f)return 1;
  for(int j=0;j<2;j++)for(int c=0;c<3;c++)
   if(shirt->materials[j].emissive[c]!=0.0f)return 1;
  /* Integrate over both hemispheres in equal solid angle bands.
   * Transmission redistributes the same diffuse budget as Lambert. */
  float silk=0.0f,lambert=0.0f;
  for(int i=0;i<256;i++){
   float nl=(i+0.5f)/128.0f-1.0f;
   silk+=dm1_silk_diffuse(nl);lambert+=fmaxf(nl,0.0f);
  }
  if(fabsf(silk-lambert)>0.001f || dm1_silk_diffuse(-1.0f)<=dm1_silk_diffuse(0.0f))return 1;
  robeSubtype=10;
  if(!render(0,&variant)||variant<100)return 1;
  const DM1ModernItemImport *skirt=dm1_modern_floor_item_import_checked(THING_TYPE_ARMOUR,6);
  if(!dm1_modern_item_import_valid(skirt)||skirt->rest==shirt->rest||skirt->rest==plain->rest||
     skirt->materialCount!=2||skirt->materials[0].roughness<=shirt->materials[0].roughness||
     skirt->materials[1].baseColor[0]>0.01f||skirt->materials[1].baseColor[1]<0.6f||
     skirt->materials[1].baseColor[2]<0.6f)return 1;
  robeSubtype=6;
  if(!render(0,&baseline)||baseline<100)return 1;
  const unsigned folded[]={8,11,21,22};
  for(unsigned i=0;i<sizeof(folded)/sizeof(folded[0]);i++){
   robeSubtype=folded[i];
   if(!render(0,&variant)||variant!=baseline)return 1;
  }
  const DM1ModernItemImport *blue=dm1_modern_floor_item_import_checked(THING_TYPE_ARMOUR,9);
  if(!dm1_modern_item_import_valid(blue)||blue->rest==skirt->rest||blue->materialCount!=3||
     blue->materials[0].baseColor[2]<0.9f||blue->materials[0].baseColor[1]>0.1f||
     blue->materials[1].baseColor[1]<0.6f||blue->materials[1].baseColor[2]<0.6f||
     blue->materials[2].metallic<0.2f)return 1;
  used=0;
  for(unsigned i=0;i<blue->rest->vertexCount;i++){
   const DM1ModernCreatureVertex *v=blue->rest->vertices+i;
   if(v->material>=3||v->y<0||v->y>1.8001f||
      dm1_modern_woven_surface(9,v->material)!=(v->material<2))return 1;
   used|=1u<<v->material;
  }
  robeSubtype=9;
  if(used!=7||!render(0,&baseline)||baseline<100)return 1;
  robeSubtype=19;
  if(!render(0,&variant)||variant!=baseline)return 1;
  robeSubtype=5;
 }
#endif
#if defined(DM1_ITEM_MAIL_TEST)
 {
  const DM1ModernItemImport *iron=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,32);
  const DM1ModernItemImport *mithral=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,34);
  float dx,dy,h0,h1;
  unsigned baseline,variant;
  if(!iron||!mithral||iron->rest!=mithral->rest||iron->surfaces==mithral->surfaces||
     !garment_surfaces(iron,32)||!garment_surfaces(mithral,34)||
     mithral->materials[0].metallic<iron->materials[0].metallic||
     mithral->materials[0].baseColor[0]<=iron->materials[0].baseColor[0]||
     dm1_modern_item_import_checked(THING_TYPE_ARMOUR,33))return 1;
  h0=dm1_mail_ring_detail(0,0,&dx,&dy);
  h1=dm1_mail_ring_detail(0.32f/28.0f,0,&dx,&dy);
  if(!isfinite(dx)||!isfinite(dy)||h1<h0+0.2f)return 1;
  if(!render(0,&baseline))return 1;
  mailSubtype=34;
  if(!render(0,&variant)||variant!=baseline)return 1;
  mailSubtype=54;
  if(!render(0,&variant)||variant!=baseline)return 1;
  const DM1ModernItemImport *legs=dm1_modern_floor_item_import_checked(THING_TYPE_ARMOUR,33);
  const DM1ModernItemImport *bright=dm1_modern_floor_item_import_checked(THING_TYPE_ARMOUR,35);
  const DM1ModernItemImport *feet=dm1_modern_floor_item_import_checked(THING_TYPE_ARMOUR,37);
  if(!legs||!bright||!feet||legs->rest==iron->rest||feet->rest==legs->rest||
     legs->rest!=bright->rest||legs->surfaces==bright->surfaces||
     legs->materials[0].baseColor[0]>=bright->materials[0].baseColor[0])return 1;
  for(unsigned n=0;n<2;n++){
   const DM1ModernCreatureMesh *m=(n?feet:legs)->rest;
   unsigned used=0;
   for(unsigned j=0;j<m->indexCount;j+=3){
    const DM1ModernCreatureVertex *a=m->vertices+m->indices[j];
    const DM1ModernCreatureVertex *b=m->vertices+m->indices[j+1];
    const DM1ModernCreatureVertex *c=m->vertices+m->indices[j+2];
    float area=(b->u-a->u)*(c->v-a->v)-(c->u-a->u)*(b->v-a->v);
    if(!isfinite(area)||fabsf(area)<1e-10f)return 1;
    used|=1u<<a->material;
   }
   if(used!=3u)return 1;
  }
  /* The binding and lifted folds share UV seams between both
   * finishes. Require a grounded knee, dark cuffs and a bright ridge. */
  unsigned grounded=0,dark=0,light=0,rough=0;
  if(legs->rest->vertexCount!=3965 || legs->rest->indexCount!=15162)return 1;
  for(unsigned i=0;i<legs->rest->vertexCount;i++){
   const DM1ModernCreatureVertex *v=legs->rest->vertices+i;
   const DM1ModernCreatureSurface *a=legs->surfaces+i,*b=bright->surfaces+i;
   if(v->y<0 || v->y>1.8001f || a->u!=b->u || a->v!=b->v ||
      a->baseColor[0]>=b->baseColor[0] || a->roughness<=b->roughness)return 1;
   if(v->material)continue;
   grounded+=v->y<0.0001f;
   dark+=a->baseColor[0]<0.16f;
   light+=a->baseColor[0]>0.31f;
   rough+=a->roughness>0.67f;
  }
  if(grounded<10 || dark<150 || light<100 || rough<150)return 1;
  mailSubtype=33;
  if(!render(0,&baseline)||baseline<100)return 1;
  mailSubtype=35;
  if(!render(0,&variant)||variant!=baseline)return 1;
  /* Both stockings rest on the ground. Each has a bound opening,
   * a toe seam, and varied mail shading after ring relief fades out. */
  unsigned contact=0,cuffs=0,toes=0,highlight=0,shade=0;
  for(unsigned i=0;i<feet->rest->vertexCount;i++){
   const DM1ModernCreatureVertex *v=feet->rest->vertices+i;
   const DM1ModernCreatureSurface *s=feet->surfaces+i;
   unsigned side=v->z>0?1u:2u;
   if(v->y<0||v->y>1.8001f)return 1;
   if(v->y<0.0001f)contact|=side;
   if(v->material){
    if(v->x< -15.0f)cuffs|=side;
    if(v->x>10.0f)toes|=side;
   }else{
    if(s->baseColor[0]>0.39f)highlight|=side;
    if(s->baseColor[0]<0.15f&&s->roughness>0.60f)shade|=side;
   }
  }
  if(contact!=3||cuffs!=3||toes!=3||highlight!=3||shade!=3)return 1;
  mailSubtype=37;
  if(!render(0,&variant)||variant<100)return 1;
  mailSubtype=32;
 }
#endif
#if defined(DM1_ITEM_GREAVES_TEST)
 {
  const DM1ModernItemImport *light=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,46);
  const DM1ModernItemImport *dark=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,51);
  unsigned used=0,baseline,variant;
  if(!light||!dark||light->materialCount!=2||light->rest!=dark->rest||
     light->surfaces==dark->surfaces||
     dark->materials[0].baseColor[0]>=light->materials[0].baseColor[0]||
     !dm1_modern_item_import_checked(THING_TYPE_ARMOUR,41))return 1;
  for(unsigned i=0;i<light->rest->vertexCount;i++){
   const DM1ModernCreatureVertex *v=light->rest->vertices+i;
   float n=v->nx*v->nx+v->ny*v->ny+v->nz*v->nz;
   if(fabsf(n-1)>0.001f||v->y<0||v->y>1.8f)return 1;
   used|=1u<<v->material;
  }
  if(used!=3u||!render(0,&baseline))return 1;
  greavesSubtype=51;
  if(!render(0,&variant)||variant!=baseline)return 1;
  greavesSubtype=41;
  if(!render(0,&variant)||variant!=baseline)return 1;
  const DM1ModernItemImport *plain=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,41);
  const DM1ModernItemImport *steel=dm1_modern_floor_item_import_checked(THING_TYPE_ARMOUR,41);
  if(!steel||plain->materials!=steel->materials||steel->materialCount!=3||steel->rest==light->rest||
     steel->materials[2].metallic>0.05f||steel->materials[2].roughness<0.7f||
     steel->materials[2].baseColor[0]<3*steel->materials[2].baseColor[1]||
     steel->materials[0].baseColor[0]>=light->materials[0].baseColor[0]||
     steel->materials[0].baseColor[0]<=dark->materials[0].baseColor[0])return 1;
  for(greavesFloor=1;greavesFloor<=2;greavesFloor++){
   greavesSubtype=40;
   if(!render(0,&baseline)||baseline<500)return 1;
   greavesSubtype=45;
   if(!render(0,&variant)||variant!=baseline)return 1;
   greavesSubtype=50;
   if(!render(0,&variant)||variant!=baseline)return 1;
   greavesSubtype=55;
   if(!render(0,&variant)||variant!=baseline)return 1;
   greavesSubtype=46;
   if(!render(0,&baseline)||baseline<500)return 1;
   greavesSubtype=51;
   if(!render(0,&variant)||variant!=baseline)return 1;
   greavesSubtype=41;
   if(!render(0,&variant)||variant!=baseline)return 1;
  }
  greavesFloor=0;greavesSubtype=46;
 }
#endif
#if defined(DM1_ITEM_CUIRASS_TEST)
 {
  const DM1ModernItemImport *plate=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,39);
  const DM1ModernItemImport *light=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,44);
  const DM1ModernItemImport *dark=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,49);
  unsigned used=0;
  if(!plate||!light||!dark||plate->materialCount!=2||plate->rest!=light->rest||
     plate->rest!=dark->rest||plate->surfaces==light->surfaces||
     light->materials[0].baseColor[0]<=plate->materials[0].baseColor[0]||
     dark->materials[0].baseColor[0]>=plate->materials[0].baseColor[0])return 1;
  for(unsigned i=0;i<plate->rest->vertexCount;i++){
   const DM1ModernCreatureVertex *v=plate->rest->vertices+i;
   float n=v->nx*v->nx+v->ny*v->ny+v->nz*v->nz;
   if(fabsf(n-1)>0.001f||v->y<0||v->y>1.8f)return 1;
   used|=1u<<v->material;
  }
  if(used!=3u||dm1_modern_item_import_checked(THING_TYPE_ARMOUR,38)==plate)return 1;
  unsigned baseline,variant;
  if(!render(0,&baseline))return 1;
  cuirassSubtype=44;
  if(!render(0,&variant)||variant!=baseline)return 1;
  cuirassSubtype=49;
  if(!render(0,&variant)||variant!=baseline)return 1;
  cuirassSubtype=39;
 }
#endif
#if defined(DM1_ITEM_JERKIN_TEST)
 {
  const DM1ModernItemImport *jerkin=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,16);
  unsigned used=0;
  if(!jerkin||jerkin->materialCount!=2)return 1;
  for(unsigned i=0;i<jerkin->rest->vertexCount;i++){
   const DM1ModernCreatureVertex *v=jerkin->rest->vertices+i;
   float n=v->nx*v->nx+v->ny*v->ny+v->nz*v->nz;
   if(fabsf(n-1)>0.001f||v->y<0||v->y>1.8f)return 1;
   used|=1u<<v->material;
  }
  if(used!=3u||dm1_modern_item_import_checked(THING_TYPE_ARMOUR,0)||
     dm1_modern_item_import_checked(THING_TYPE_ARMOUR,1)||
     dm1_modern_item_import_checked(THING_TYPE_ARMOUR,2)||
     dm1_modern_item_import_checked(THING_TYPE_ARMOUR,17))return 1;
  const DM1ModernItemImport *pants=dm1_modern_floor_item_import_checked(THING_TYPE_ARMOUR,17);
  if(!dm1_modern_item_import_valid(pants)||pants->rest==jerkin->rest||pants->materialCount!=3)return 1;
  used=0;
  for(unsigned i=0;i<pants->rest->vertexCount;i++){
   const DM1ModernCreatureVertex *v=pants->rest->vertices+i;
   float n=v->nx*v->nx+v->ny*v->ny+v->nz*v->nz;
   if(fabsf(n-1)>0.001f||v->y<0||v->y>1.8f||fabsf(v->x)>32)return 1;
   used|=1u<<v->material;
  }
  leatherSubtype=17;
  if(used!=7u||!render(0,&full)||!render(1,&clipped)||clipped>=full||
     !render(2,&wall)||wall||!render(4,&smooth)||smooth!=full)return 1;
  for(unsigned v=0;v<=2;v++){
   leatherSubtype=v;
   if(!render(0,&smooth)||smooth!=full)return 1;
  }
  /* Icon 112 uses the compact leather pair at inventory pitch. */
  leatherSubtype=3;
  if(!render(0,&full)||full<100||!render(1,&clipped)||clipped>=full||
     !render(2,&wall)||wall||!render(4,&smooth)||smooth!=full)return 1;
  /* Icons 114/113 share the pose, including G507/G528 side-cell flips. */
  for(bootFloor=0;bootFloor<=1;bootFloor++)for(bootMirror=0;bootMirror<=bootFloor;bootMirror++){
   leatherSubtype=4;
   if(!render(0,&full)||full<100||!render(1,&clipped)||clipped>=full||
      !render(2,&wall)||wall)return 1;
   leatherSubtype=18;
   if(!render(0,&smooth)||smooth!=full)return 1;
  }
  leatherSubtype=16;
 }
#endif
#if defined(DM1_ITEM_HELMET_TEST)
 {
  const DM1ModernItemImport *helmet=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,25);
  unsigned used=0;
  if(!helmet||helmet->materialCount!=3)return 1;
  for(unsigned i=0;i<helmet->rest->vertexCount;i++){
   const DM1ModernCreatureVertex *v=helmet->rest->vertices+i;
   float n=v->nx*v->nx+v->ny*v->ny+v->nz*v->nz;
   if(fabsf(n-1)>0.001f||v->y<0||v->y>1.8f)return 1;
   used|=1u<<v->material;
  }
  if(used!=7u||dm1_modern_item_import_checked(THING_TYPE_ARMOUR,26)!=helmet||
     dm1_modern_item_import_checked(THING_TYPE_ARMOUR,27)!=helmet||
     dm1_modern_item_import_checked(THING_TYPE_ARMOUR,36)!=helmet||
     dm1_modern_item_import_checked(THING_TYPE_ARMOUR,28)==helmet)return 1;
  const DM1ModernItemImport *closed=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,38);
  if(!closed||closed==helmet||closed->materialCount!=3||closed->rest->indexCount!=2940||
     closed->materials[2].metallic!=0||closed->materials[0].metallic<0.7f)return 1;
  used=0;
  for(unsigned i=0;i<closed->rest->vertexCount;i++){
   const DM1ModernCreatureVertex *v=closed->rest->vertices+i;
   float n=v->nx*v->nx+v->ny*v->ny+v->nz*v->nz;
   if(!isfinite(n)||fabsf(n-1)>0.001f||v->y<0||v->y>1.8001f)return 1;
   used|=1u<<v->material;
  }
  if(used!=7u)return 1;
  for(helmetSubtype=38;helmetSubtype<=53;helmetSubtype+=5){
   if(dm1_modern_item_import_checked(THING_TYPE_ARMOUR,helmetSubtype)!=closed)return 1;
   for(helmetMirror=0;helmetMirror<=1;helmetMirror++){
    unsigned area,partial;
    if(!render(0,&area)||area<100||!render(1,&partial)||partial>=area)return 1;
   }
  }
  helmetSubtype=25;helmetMirror=0;
 }
#endif
#if defined(DM1_ITEM_RED_POTION_TEST)
 if(!dm1_modern_item_import_valid(dm1_modern_item_import(THING_TYPE_POTION,16))||
    dm1_modern_item_import(THING_TYPE_POTION,19)!=dm1_modern_item_import(THING_TYPE_POTION,16)||
    dm1_modern_item_import(THING_TYPE_POTION,21)||
#elif defined(DM1_ITEM_KEY_TEST)
 if(!dm1_modern_item_import_valid(dm1_modern_floor_item_import_checked(THING_TYPE_JUNK,9))||
#elif defined(DM1_ITEM_HALTER_TEST)
 if(!dm1_modern_item_import_valid(dm1_modern_item_import(THING_TYPE_ARMOUR,57))||
#elif defined(DM1_ITEM_SHIELD_TEST)
 if(!dm1_modern_item_import_valid(dm1_modern_item_import(THING_TYPE_ARMOUR,30))||
#elif defined(DM1_ITEM_CROWN_TEST)
 if(!dm1_modern_item_import_valid(dm1_modern_item_import(THING_TYPE_ARMOUR,23))||
#elif defined(DM1_ITEM_BOULDER_TEST)
 if(!dm1_modern_item_import_valid(dm1_modern_item_import(THING_TYPE_JUNK,25))||
#elif defined(DM1_ITEM_ROBE_TEST)
 if(!dm1_modern_item_import_valid(dm1_modern_item_import(THING_TYPE_ARMOUR,5))||
#elif defined(DM1_ITEM_MAIL_TEST)
 if(!dm1_modern_item_import_valid(dm1_modern_item_import(THING_TYPE_ARMOUR,32))||
#elif defined(DM1_ITEM_GREAVES_TEST)
 if(!dm1_modern_item_import_valid(dm1_modern_item_import(THING_TYPE_ARMOUR,46))||
#elif defined(DM1_ITEM_CUIRASS_TEST)
 if(!dm1_modern_item_import_valid(dm1_modern_item_import(THING_TYPE_ARMOUR,39))||
#elif defined(DM1_ITEM_JERKIN_TEST)
 if(!dm1_modern_item_import_valid(dm1_modern_item_import(THING_TYPE_ARMOUR,16))||
#elif defined(DM1_ITEM_HELMET_TEST)
 if(!dm1_modern_item_import_valid(dm1_modern_item_import(THING_TYPE_ARMOUR,25))||
#elif defined(DM1_ITEM_CHEST_TEST)
 if(!dm1_modern_item_import_valid(dm1_modern_item_import(THING_TYPE_CONTAINER,0))||
#else
 if(!dm1_modern_item_import_valid(&asset)||
#endif
    dm1_modern_item_import_valid(NULL)||
    dm1_modern_item_import(5,6)||!render(0,&full)||!render(1,&clipped)||
    clipped>=full||!render(2,&wall)||wall||!render(3,&fallback)||
    !render(4,&smooth)||smooth!=full)return 1;
#ifdef DM1_ITEM_RENDER_GL
 dm1_modern_gl_destroy(&gl);SDL_GL_DestroyContext(context);
 SDL_DestroyWindow(window);SDL_Quit();
#endif
 printf("Item mesh coverage %u, source-occluded %u\n",full,clipped);
 return 0;
}
