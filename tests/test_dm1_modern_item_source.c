#include "dm1_modern_item_mesh.h"
#include "dm1_modern_scene.h"
#include "dm1_modern_creature_transform.h"
#include "m11_game_view.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "dm1_v1_viewport_floor_ceiling_items_pc34_compat.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
int main(void)
{
 struct DungeonThings_Compat things;
 struct DungeonWeapon_Compat weapons[2];
 struct DungeonPotion_Compat potions[1];
 unsigned type=0,sub=0;
 memset(&things,0,sizeof(things));memset(weapons,0,sizeof(weapons));
 memset(potions,0,sizeof(potions));
 things.weapons=weapons;things.weaponCount=2;weapons[1].type=5;
 things.potions=potions;things.potionCount=1;potions[0].type=0;
 unsigned short weapon=(THING_TYPE_WEAPON<<10)|1;
 unsigned short potion=THING_TYPE_POTION<<10;
 int wg=(int)dm1_item_sprite_index(THING_TYPE_WEAPON,5);
 int pg=(int)dm1_item_sprite_index(THING_TYPE_POTION,0);
 if(!dm1_modern_item_identity(&things,weapon,wg,&type,&sub)||
    type!=THING_TYPE_WEAPON||sub!=5||
    dm1_modern_item_identity(&things,weapon,pg,&type,&sub)||
    dm1_modern_item_identity(&things,(THING_TYPE_WEAPON<<10)|2,wg,&type,&sub)||
    !dm1_modern_item_identity(&things,potion,pg,&type,&sub)||
    type!=THING_TYPE_POTION||sub!=0||
    dm1_modern_item_identity(NULL,weapon,wg,&type,&sub)||
    dm1_modern_item_identity(&things,THING_TYPE_GROUP<<10,wg,&type,&sub))
  return 1;
 /* F0115 C2500 uses G498, C2548 uses adjacent G499 for
  * the same chest. Raw PC34 container type is authoritative. */
 {
  struct DungeonContainer_Compat containers[1]={{0}};
  unsigned char raw[8]={0};
  unsigned short chest=(unsigned short)(THING_TYPE_CONTAINER<<10);
  things.loaded=1;things.containers=containers;things.containerCount=1;
  things.thingCounts[THING_TYPE_CONTAINER]=1;
  things.rawThingData[THING_TYPE_CONTAINER]=raw;
  if(dm1_item_sprite_index(THING_TYPE_CONTAINER,0)!=498||
     !dm1_modern_item_identity(&things,chest,498,&type,&sub)||
     !dm1_modern_item_identity(&things,chest,499,&type,&sub)||
     type!=THING_TYPE_CONTAINER||sub!=0||
     dm1_modern_item_identity(&things,chest,500,&type,&sub))return 1;
  raw[4]=2;
  if(dm1_modern_item_identity(&things,chest,499,&type,&sub))return 1;
  raw[4]=0;things.rawThingData[THING_TYPE_CONTAINER]=NULL;
  if(dm1_modern_item_identity(&things,chest,499,&type,&sub))return 1;
  things.containers=NULL;things.containerCount=0;
 }
 /* The two floor key shapes must never mask sixteen inventory icons. */
 {
  struct DungeonJunk_Compat junk[1]={{0}};
  unsigned char raw[4]={0};
  unsigned short key=(unsigned short)(THING_TYPE_JUNK<<10);
  things.loaded=1;things.junks=junk;things.junkCount=1;
  things.thingCounts[THING_TYPE_JUNK]=1;
  things.rawThingData[THING_TYPE_JUNK]=raw;
  for(unsigned v=9;v<=24;v++){
   int gold=v>=17,graphic=gold?561:517;
   junk[0].type=v;raw[2]=(unsigned char)v;
   if(dm1_item_sprite_index(THING_TYPE_JUNK,v)!=(unsigned)graphic||
      dm1_v1_dungeon_get_object_icon_index_pc34(&things,key,0)!=(int)(v+167)||
      !dm1_modern_item_identity(&things,key,graphic,&type,&sub)||
      type!=THING_TYPE_JUNK||sub!=v||dm1_modern_item_import_checked(type,sub)||
      !dm1_modern_floor_item_import_checked(type,sub)||
      dm1_modern_item_identity(&things,key,gold?517:561,&type,&sub))return 1;
   raw[2]=(unsigned char)(v==16||v==24?v-1:v+1);
   if(dm1_modern_item_identity(&things,key,graphic,&type,&sub))return 1;
   for(int d=0;d<4;d++)for(int mirror=0;mirror<2;mirror++){
    M11_Dm1FloorItemHostPresentationReceipt r={0};
    Dm1ModernPrimitive p={0};
    r.sourceZone=2500;r.graphicsId=graphic;r.assetWidth=16;
    r.assetHeight=gold?5:4;r.sourceMirrored=mirror;
    p.width=16;p.height=r.assetHeight;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,v,d);
    if(!p.sourceItemMesh||p.sourceItemMirror!=mirror||p.sourceItemFacing!=((d+2)&3)||
       p.sourceItemDisplayTilt!=DM1_MODERN_SCAN_FLOOR_TILT||
       dm1_modern_item_pose(&p)!=dm1_modern_floor_scan_import(THING_TYPE_JUNK,v))return 1;
    r.sourceZone=2548;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,v,d);
    if(p.sourceItemMesh)return 1;
    r.sourceZone=2500;r.assetHeight=gold?4:5;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,v,d);
    if(p.sourceItemMesh)return 1;
   }
  }
  things.junks=NULL;things.junkCount=0;things.rawThingData[THING_TYPE_JUNK]=NULL;
 }
 /* G557 folds the necklace. G563 shows the blue mirror back.
  * The F0033 icons require separate display meshes. */
 for(unsigned moon=0;moon<2;moon++){
  int graphic=moon?557:563;
  unsigned subtype=moon?39u:44u;
  struct DungeonJunk_Compat junk[1]={{0}};
  unsigned char raw[4]={0};
  unsigned short thing=(unsigned short)(THING_TYPE_JUNK<<10);
  things.loaded=1;things.junks=junk;things.junkCount=1;
  things.thingCounts[THING_TYPE_JUNK]=1;
  things.rawThingData[THING_TYPE_JUNK]=raw;
  junk[0].type=raw[2]=(unsigned char)subtype;
  if(dm1_v1_dungeon_get_object_icon_index_pc34(&things,thing,0)!=(moon?122:134)||
     !dm1_modern_item_identity(&things,thing,graphic,&type,&sub)||
     type!=THING_TYPE_JUNK||sub!=subtype)return 1;
  const DM1ModernItemImport *back=dm1_modern_floor_item_import_checked(type,sub);
  const DM1ModernItemImport *face=dm1_modern_item_import_checked(type,sub);
  if(!back||!face||back==face||back->materialCount!=3||face->materialCount!=3)return 1;
  if(moon){
   if(back->materials[2].baseColor[1]<0.5f||face->materials[2].baseColor[2]>0.05f)return 1;
  }else if(back->materials[1].baseColor[0]>0.05f||face->materials[1].baseColor[0]<0.8f)return 1;
  M11_Dm1FloorItemHostPresentationReceipt r={0};
  Dm1ModernPrimitive p={0};
  r.sourceZone=2500;r.graphicsId=graphic;r.assetWidth=moon?16:30;r.assetHeight=moon?8:13;r.sourceMirrored=1;
  p.width=r.assetWidth;p.height=r.assetHeight;
  dm1_modern_bind_floor_mesh(&p,&r,type,sub,0);
  if(!p.sourceItemMesh||!p.sourceItemMirror||
     dm1_modern_item_pose(&p)!=dm1_modern_floor_scan_import(type,sub))return 1;
  p.sourceItemDisplayTilt=1;
  if(dm1_modern_item_pose(&p)!=face)return 1;
  r.assetWidth--;
  dm1_modern_bind_floor_mesh(&p,&r,type,sub,0);
  if(p.sourceItemMesh||dm1_modern_item_identity(&things,thing,562,&type,&sub))return 1;
  raw[2]=43;
  if(dm1_modern_item_identity(&things,thing,graphic,&type,&sub))return 1;
  things.junks=NULL;things.junkCount=0;things.rawThingData[THING_TYPE_JUNK]=NULL;
 }
 /* Shared Bob finds only replace the verified D1C floor lane. */
 {
  static const unsigned rows[][4]={{4,539,48,14},
                                   {48,574,15,9},{49,576,15,8}};
  for(unsigned i=0;i<sizeof(rows)/sizeof(rows[0]);i++){
   M11_Dm1FloorItemHostPresentationReceipt r={0};
   Dm1ModernPrimitive p={0};
   unsigned v=rows[i][0];
   r.graphicsId=rows[i][1];r.assetWidth=rows[i][2];r.assetHeight=rows[i][3];
   r.sourceZone=2500;r.sourceZoneRow=8;
   p.width=1;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,v,0);
   if(!p.sourceItemMesh||!p.sourceItemDisplayTilt||!dm1_modern_item_pose(&p)||
      !!dm1_modern_item_import_checked(THING_TYPE_JUNK,v)!=(v==48))return 1;
   /* The two scans also lie on the other rows of the floor. */
   r.sourceZoneRow=5;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,v,0);
   if(!p.sourceItemMesh!=(v==49))return 1;
   r.sourceZoneRow=8;r.sourceZone=2548;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,v,0);
   if(p.sourceItemMesh)return 1;
   r.sourceZone=2500;r.assetWidth--;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,v,0);
   if(p.sourceItemMesh)return 1;
  }
 }
 /* G558 is shared by the Hellion and Pendant Feral. A stale
  * raw subtype must still be rejected even when the sprite matches. */
 {
  struct DungeonJunk_Compat junk[1]={{0}};
  unsigned char raw[4]={0};
  unsigned short thing=(unsigned short)(THING_TYPE_JUNK<<10);
  things.loaded=1;things.junks=junk;things.junkCount=1;
  things.thingCounts[THING_TYPE_JUNK]=1;
  things.rawThingData[THING_TYPE_JUNK]=raw;
  const DM1ModernItemImport *floor=dm1_modern_floor_item_import_checked(THING_TYPE_JUNK,40);
  if(!floor||dm1_modern_item_import_checked(THING_TYPE_JUNK,40)==
             dm1_modern_item_import_checked(THING_TYPE_JUNK,41))return 1;
  for(unsigned v=40;v<=41;v++){
   junk[0].type=raw[2]=(unsigned char)v;
   if(dm1_v1_dungeon_get_object_icon_index_pc34(&things,thing,0)!=(int)v+83||
      !dm1_modern_item_identity(&things,thing,558,&type,&sub)||
      type!=THING_TYPE_JUNK||sub!=v)return 1;
   const DM1ModernItemImport *icon=dm1_modern_item_import_checked(type,sub);
   M11_Dm1FloorItemHostPresentationReceipt r={0};
   Dm1ModernPrimitive p={0};
   r.sourceZone=2500;r.graphicsId=558;r.assetWidth=16;r.assetHeight=7;
   p.width=16;p.height=7;
   dm1_modern_bind_floor_mesh(&p,&r,type,sub,0);
   if(!icon||icon==floor||!p.sourceItemMesh||
      dm1_modern_item_pose(&p)!=dm1_modern_floor_scan_import(type,sub))return 1;
   p.sourceItemDisplayTilt=1;
   if(dm1_modern_item_pose(&p)!=icon)return 1;
   r.assetHeight=8;
   dm1_modern_bind_floor_mesh(&p,&r,type,sub,0);
   if(p.sourceItemMesh)return 1;
   raw[2]^=1;
   if(dm1_modern_item_identity(&things,thing,558,&type,&sub))return 1;
  }
  things.junks=NULL;things.junkCount=0;things.rawThingData[THING_TYPE_JUNK]=NULL;
 }
 /* G573 is shared by the stone and spell. Only icon 138 depicts
  * the same red crystal. Icon 197 is a yellow-white burst. */
 {
  struct DungeonJunk_Compat junk[1]={{0}};
  unsigned char raw[4]={0};
  unsigned short thing=(unsigned short)(THING_TYPE_JUNK<<10);
  const DM1ModernItemImport *stone=dm1_modern_item_import_checked(THING_TYPE_JUNK,47);
  if(!stone||stone->materialCount!=4||dm1_modern_item_import_checked(THING_TYPE_JUNK,51))return 1;
  things.loaded=1;things.junks=junk;things.junkCount=1;
  things.thingCounts[THING_TYPE_JUNK]=1;
  things.rawThingData[THING_TYPE_JUNK]=raw;
  for(unsigned v=47;v<=51;v+=4){
   junk[0].type=raw[2]=(unsigned char)v;
   if(dm1_item_sprite_index(THING_TYPE_JUNK,v)!=573||
      dm1_v1_dungeon_get_object_icon_index_pc34(&things,thing,0)!=(v==47?138:197)||
      !dm1_modern_item_identity(&things,thing,573,&type,&sub)||
      type!=THING_TYPE_JUNK||sub!=v||dm1_modern_floor_item_import_checked(type,sub)!=stone||
      dm1_modern_item_identity(&things,thing,574,&type,&sub))return 1;
   raw[2]=(unsigned char)(v==47?51:47);
   if(dm1_modern_item_identity(&things,thing,573,&type,&sub))return 1;
   M11_Dm1FloorItemHostPresentationReceipt r={0};
   Dm1ModernPrimitive p={0};
   r.sourceZone=2500;r.graphicsId=573;r.assetWidth=16;r.assetHeight=15;r.sourceMirrored=1;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,v,1);
   if(!p.sourceItemMesh||!p.sourceItemMirror||dm1_modern_item_pose(&p)!=stone)return 1;
   r.assetHeight=14;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,v,1);
   if(p.sourceItemMesh)return 1;
   r.assetHeight=15;r.sourceZone=2548;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,v,1);
   if(p.sourceItemMesh)return 1;
  }
  things.junks=NULL;things.junkCount=0;things.rawThingData[THING_TYPE_JUNK]=NULL;
 }
 /* G575 is the boulder, C25 and icon 128. Reject a stale raw Thing
  * before using the shared rock mesh. */
 {
  struct DungeonJunk_Compat junk[1]={{0}};
  unsigned char raw[4]={0,0,25,0};
  unsigned short rock=(unsigned short)(THING_TYPE_JUNK<<10);
  const DM1ModernItemImport *asset=dm1_modern_item_import_checked(THING_TYPE_JUNK,25);
  things.loaded=1;things.junks=junk;things.junkCount=1;junk[0].type=25;
  things.thingCounts[THING_TYPE_JUNK]=1;
  things.rawThingData[THING_TYPE_JUNK]=raw;
  if(!asset||asset->materialCount!=1||dm1_item_sprite_index(THING_TYPE_JUNK,25)!=575||
     dm1_v1_dungeon_get_object_icon_index_pc34(&things,rock,0)!=128||
     !dm1_modern_item_identity(&things,rock,575,&type,&sub)||
     type!=THING_TYPE_JUNK||sub!=25||
     dm1_modern_item_identity(&things,rock,574,&type,&sub))return 1;
  raw[2]=24;
  if(dm1_modern_item_identity(&things,rock,575,&type,&sub))return 1;
  things.junks=NULL;things.junkCount=0;
  for(int d=0;d<4;d++)for(int mirror=0;mirror<2;mirror++){
   M11_Dm1FloorItemHostPresentationReceipt r={0};
   Dm1ModernPrimitive p={0};
   r.graphicsId=575;r.assetWidth=23;r.assetHeight=14;r.sourceMirrored=mirror;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,25,d);
   if(p.sourceItemMirror!=mirror||p.sourceItemFacing!=((d+2)&3))return 1;
  }
 }
 /* G554 uses a dedicated floor pose. The upright icon uses the
  * compact pair and the 55 degree inventory tilt. */
 {
  const DM1ModernItemImport *icon=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,3);
  const DM1ModernItemImport *pair=dm1_modern_floor_item_import_checked(THING_TYPE_ARMOUR,3);
  if(!icon||!pair||pair==icon)return 1;
  for(int d=0;d<4;d++)for(int mirror=0;mirror<2;mirror++){
   Dm1ModernPrimitive p={0};
   M11_Dm1FloorItemHostPresentationReceipt r={0};
   r.graphicsId=554;r.sourceZone=2500;r.assetWidth=44;r.assetHeight=16;
   r.sourceMirrored=mirror;p.width=44;p.height=16;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,3,d);
   if(p.sourceItemMirror!=mirror||p.sourceItemFacing!=((d+2)&3)||
      p.sourceItemDisplayTilt!=DM1_MODERN_SCAN_FLOOR_TILT||
      dm1_modern_item_pose(&p)!=dm1_modern_floor_scan_import(THING_TYPE_ARMOUR,3)||
      p.previousY!=p.y)return 1;
   p.sourceItemDisplayTilt=1;
   if(dm1_modern_item_pose(&p)!=icon)return 1;
   r.sourceZone=2900;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,3,d);
   if(dm1_modern_item_pose(&p)==pair)return 1;
   r.sourceZone=2500;r.assetWidth=43;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,3,d);
   if(dm1_modern_item_pose(&p)==pair)return 1;
  }
 }
 /* F0115 G580 D3 uses 15 -> 13 at each of the six VGA light levels.
  * The gold material keeps index 11. Never change the shared asset. */
 {
  static const unsigned loss[]={134,150,172,200,233,255};
  M11_Dm1FloorItemHostPresentationReceipt r={0};
  Dm1ModernPrimitive p={0};
  p.kind=DM1_MODERN_ITEM;
  r.graphicsId=580;r.sourceZone=2500;r.assetWidth=48;r.assetHeight=28;
  r.sourcePaletteIndex=2;r.sourceScaleUnits=14;
  dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,56,1);
  const DM1ModernItemImport *boots=dm1_modern_item_pose(&p);
  if(!boots || !boots->rest || boots->surfaceCount!=boots->rest->vertexCount ||
     boots->materialCount!=3)return 1;
  for(int level=0;level<6;level++){
   unsigned seen=0;
   r.sourceScaleUnits=level&1?12:14;
   dm1_modern_apply_floor_palette(&p,&r,level);
   if(p.sourceItemNeutralLoss!=loss[level])return 1;
   for(unsigned i=0;i<boots->surfaceCount;i++){
    const DM1ModernCreatureVertex *v=boots->rest->vertices+i;
    const DM1ModernCreatureSurface *surface=boots->surfaces+i;
    float color[3],gain=v->material==2?1.0f:(255-loss[level])/255.0f;
    dm1_creature_surface_color(&p,v,surface,color);
    if(v->material>=3)return 1;
    seen|=1u<<v->material;
    for(int c=0;c<3;c++)
     if(fabsf(color[c]-gain*boots->materials[v->material].baseColor[c])>1.0e-5f)return 1;
   }
   if(seen!=7u)return 1;
  }
  for(int k=0;k<6;k++){
   M11_Dm1FloorItemHostPresentationReceipt stale=r;
   if(k==0)stale.graphicsId=556;
   if(k==1)stale.sourceZone=2548;
   if(k==2)stale.sourcePaletteIndex=1;
   if(k==3)stale.sourceScaleUnits=21;
   if(k==4)p.sourceItemSubtype=15;
   dm1_modern_apply_floor_palette(&p,&stale,k==5?6:5);
   if(p.sourceItemNeutralLoss)return 1;
   p.sourceItemSubtype=56;
  }
 }
 /* G583 is the last armour row. Reject stale boots and the next index. */
 {
  struct DungeonArmour_Compat armour[1]={{0}};
  unsigned char raw[4]={0,0,57,0};
  unsigned short halter=(unsigned short)(THING_TYPE_ARMOUR<<10);
  things.loaded=1;things.armours=armour;things.armourCount=1;
  things.thingCounts[THING_TYPE_ARMOUR]=1;
  things.rawThingData[THING_TYPE_ARMOUR]=raw;armour[0].type=57;
  if(dm1_item_sprite_index(THING_TYPE_ARMOUR,57)!=583||
     dm1_v1_dungeon_get_object_icon_index_pc34(&things,halter,0)!=196||
     !dm1_modern_item_identity(&things,halter,583,&type,&sub)||
     type!=THING_TYPE_ARMOUR||sub!=57||
     !dm1_modern_item_import_checked(type,sub)||
     dm1_modern_item_import_checked(type,58)||
     dm1_modern_item_identity(&things,halter,552,&type,&sub))return 1;
  raw[2]=56;
  if(dm1_modern_item_identity(&things,halter,583,&type,&sub))return 1;
  things.rawThingData[THING_TYPE_ARMOUR]=NULL;
  if(dm1_modern_item_identity(&things,halter,583,&type,&sub))return 1;
  things.armours=NULL;things.armourCount=0;
  for(int d=0;d<4;d++)for(int mirror=0;mirror<2;mirror++){
   M11_Dm1FloorItemHostPresentationReceipt r={0};
   Dm1ModernPrimitive p={0};
   r.graphicsId=583;r.assetWidth=55;r.assetHeight=17;r.sourceMirrored=mirror;
   p.width=55;p.height=17;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,57,d);
   if(!p.sourceItemMesh||p.width!=55||fabsf(p.height-4.73f)>0.01f||
      p.y!=0.5f*p.height||p.previousY!=p.y||p.sourceItemDisplayTilt||
      p.sourceItemMirror!=mirror||p.sourceItemFacing!=((d+2)&3))return 1;
   r.assetHeight=16;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,57,d);
   if(p.sourceItemMesh)return 1;
  }
 }
 /* G552 shares geometry but the decoded and raw identities must agree. */
 {
  struct DungeonArmour_Compat armour[1]={{0}};
  unsigned char raw[4]={0};
  unsigned short crown=(unsigned short)(THING_TYPE_ARMOUR<<10);
  const unsigned variants[]={23,24},icons[]={103,104};
  const DM1ModernItemImport *base=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,23);
  things.loaded=1;things.armours=armour;things.armourCount=1;
  things.thingCounts[THING_TYPE_ARMOUR]=1;
  things.rawThingData[THING_TYPE_ARMOUR]=raw;
  if(!base||base->materialCount!=4) return 1;
  for(unsigned n=0;n<2;n++){
   unsigned v=variants[n];armour[0].type=v;raw[2]=(unsigned char)v;
   const DM1ModernItemImport *a=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,v);
   if(!a||a->rest!=base->rest||dm1_item_sprite_index(THING_TYPE_ARMOUR,v)!=552||
      dm1_v1_dungeon_get_object_icon_index_pc34(&things,crown,0)!=(int)icons[n]||
      !dm1_modern_item_identity(&things,crown,552,&type,&sub)||
      type!=THING_TYPE_ARMOUR||sub!=v||
      dm1_modern_item_identity(&things,crown,508,&type,&sub))return 1;
   raw[2]=(unsigned char)variants[1-n];
   if(dm1_modern_item_identity(&things,crown,552,&type,&sub))return 1;
   for(int d=0;d<4;d++)for(int mirror=0;mirror<2;mirror++){
    M11_Dm1FloorItemHostPresentationReceipt r={0};
    Dm1ModernPrimitive p={0};
    p.height=14;p.width=23;p.y=7;
    r.graphicsId=552;r.assetWidth=23;r.assetHeight=14;r.sourceMirrored=mirror;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,d);
    if(!p.sourceItemMesh||p.sourceItemMirror!=mirror||p.sourceItemFacing!=((d+2)&3)||
       p.sourceItemDisplayTilt||fabsf(p.y-p.height*0.5f)>0.0001f||p.previousY!=p.y)return 1;
    r.assetWidth=24;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,d);
    if(p.sourceItemMesh)return 1;
   }
  }
  things.armours=NULL;things.armourCount=0;
 }
 /* G568 retains four inventory identities. A stale record must fail
  * even when its equipment mask still points to the correct slot. */
 {
  struct DungeonArmour_Compat armour[1]={{0}};
  unsigned char raw[4]={0};
  unsigned short garment=(unsigned short)(THING_TYPE_ARMOUR<<10);
  const unsigned variants[]={9,12,19,20},icons[]={69,86,89,73};
  const DM1ModernItemImport *base=dm1_modern_floor_item_import_checked(THING_TYPE_ARMOUR,9);
  things.loaded=1;things.armours=armour;things.armourCount=1;
  things.thingCounts[THING_TYPE_ARMOUR]=1;
  things.rawThingData[THING_TYPE_ARMOUR]=raw;
  if(!base||base->materialCount!=3)return 1;
  for(unsigned n=0;n<4;n++){
   unsigned v=variants[n];armour[0].type=raw[2]=v;
   if(dm1_modern_floor_item_import_checked(THING_TYPE_ARMOUR,v)!=base||
      dm1_modern_item_import_checked(THING_TYPE_ARMOUR,v)||
      dm1_v1_dungeon_get_object_icon_index_pc34(&things,garment,0)!=(int)icons[n]||
      !dm1_modern_item_identity(&things,garment,568,&type,&sub)||
      type!=THING_TYPE_ARMOUR||sub!=v||
      dm1_modern_item_identity(&things,garment,523,&type,&sub))return 1;
   raw[2]=variants[3-n];
   if(dm1_modern_item_identity(&things,garment,568,&type,&sub))return 1;
   for(int mirror=0;mirror<2;mirror++){
    M11_Dm1FloorItemHostPresentationReceipt r={0};
    Dm1ModernPrimitive p={0};
    r.graphicsId=568;r.assetWidth=61;r.assetHeight=18;r.sourceMirrored=mirror;
    r.sourceZone=2500;p.height=18;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,2);
    if(!p.sourceItemMesh||p.sourceItemMirror!=mirror||fabsf(p.height-11.5f)>0.001f||
       fabsf(p.y-1.75f)>0.001f||p.previousY!=p.y||dm1_modern_item_pose(&p)!=base)return 1;
    r.sourceZone=2900;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,2);
    if(p.sourceItemMesh)return 1;
    r.sourceZone=2500;r.assetWidth=64;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,2);
    if(p.sourceItemMesh)return 1;
   }
  }
  things.armours=NULL;things.armourCount=0;
 }
 /* G523 also serves trousers, the tabard and other shirts. Only the two
  * robe-body rows share this geometry. */
 {
  struct DungeonArmour_Compat armour[1]={{0}};
  unsigned char raw[4]={0};
  unsigned short robe=(unsigned short)(THING_TYPE_ARMOUR<<10);
  const unsigned variants[]={5,7},icons[]={67,68};
  const DM1ModernItemImport *base=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,5);
  things.loaded=1;things.armours=armour;things.armourCount=1;
  things.thingCounts[THING_TYPE_ARMOUR]=1;
  things.rawThingData[THING_TYPE_ARMOUR]=raw;
  if(!base||base->materialCount!=3) return 1;
  for(unsigned n=0;n<2;n++){
   unsigned v=variants[n];armour[0].type=v;raw[2]=(unsigned char)v;
   const DM1ModernItemImport *a=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,v);
   if(!a||a->rest!=base->rest||dm1_item_sprite_index(THING_TYPE_ARMOUR,v)!=523||
      dm1_v1_dungeon_get_object_icon_index_pc34(&things,robe,0)!=(int)icons[n]||
      !dm1_modern_item_identity(&things,robe,523,&type,&sub)||
      type!=THING_TYPE_ARMOUR||sub!=v||
      dm1_modern_item_identity(&things,robe,522,&type,&sub))return 1;
  }
  const unsigned other[]={6,8,10,11,21,22};
  for(unsigned n=0;n<sizeof(other)/sizeof(other[0]);n++)
   if(dm1_modern_item_import(THING_TYPE_ARMOUR,other[n]))return 1;
  /* The folded G523 garments share a floor model. Keep the two
   * robe bodies, Silk Shirt and every inventory icon separate. */
  const unsigned folded[]={6,8,11,21,22},foldedIcons[]={83,84,85,74,90};
  const DM1ModernItemImport *skirt=dm1_modern_floor_item_import_checked(THING_TYPE_ARMOUR,6);
  if(!skirt||skirt->rest==base->rest)return 1;
  for(unsigned n=0;n<2;n++){
   M11_Dm1FloorItemHostPresentationReceipt r={0};
   Dm1ModernPrimitive p={0};
   r.graphicsId=523;r.assetWidth=64;r.assetHeight=16;r.sourceZone=2500;p.height=16;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,variants[n],2);
   if(!p.sourceItemMesh||p.height!=10||dm1_modern_item_pose(&p)!=skirt)return 1;
  }
  for(unsigned n=0;n<sizeof(folded)/sizeof(folded[0]);n++){
   unsigned v=folded[n];
   armour[0].type=raw[2]=v;
   if(dm1_modern_floor_item_import_checked(THING_TYPE_ARMOUR,v)!=skirt)return 1;
   if(!dm1_modern_item_identity(&things,robe,523,&type,&sub)||type!=THING_TYPE_ARMOUR||sub!=v||
      dm1_v1_dungeon_get_object_icon_index_pc34(&things,robe,0)!=(int)foldedIcons[n]||
      dm1_modern_item_identity(&things,robe,522,&type,&sub))return 1;
   raw[2]=v==6?8:6;
   if(dm1_modern_item_identity(&things,robe,523,&type,&sub))return 1;
   raw[2]=v==21?10:5;
   if(dm1_modern_item_identity(&things,robe,523,&type,&sub))return 1;
   for(int mirror=0;mirror<2;mirror++){
    M11_Dm1FloorItemHostPresentationReceipt r={0};
    Dm1ModernPrimitive p={0};
    r.graphicsId=523;r.assetWidth=64;r.assetHeight=16;r.sourceMirrored=mirror;
    r.sourceZone=2500;p.height=16;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,2);
    if(!p.sourceItemMesh||p.sourceItemMirror!=mirror||p.height!=10||p.y!=1.75f||
       p.previousY!=p.y||dm1_modern_item_pose(&p)!=skirt)return 1;
    r.sourceZone=2900;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,2);
    if(p.sourceItemMesh)return 1;
    r.sourceZone=2500;r.assetWidth=63;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,2);
    if(p.sourceItemMesh)return 1;
   }
  }
  /* The folded Silk Shirt is floor-only. Icon 70 and the two
   * robe imports remain separate even though all three use G523. */
  armour[0].type=raw[2]=10;
  const DM1ModernItemImport *shirt=dm1_modern_floor_item_import_checked(THING_TYPE_ARMOUR,10);
  if(!shirt || shirt->rest==skirt->rest || shirt->rest==base->rest || dm1_modern_item_import_checked(THING_TYPE_ARMOUR,10) ||
     !dm1_modern_item_identity(&things,robe,523,&type,&sub) || sub!=10 || type!=THING_TYPE_ARMOUR ||
     dm1_modern_item_identity(&things,robe,506,&type,&sub))return 1;
  raw[2]=5;
  if(dm1_modern_item_identity(&things,robe,523,&type,&sub))return 1;
  armour[0].type=7;
  if(dm1_modern_item_identity(&things,robe,523,&type,&sub))return 1;
  things.armours=NULL;things.armourCount=0;
  for(int d=0;d<4;d++)for(int mirror=0;mirror<2;mirror++){
   M11_Dm1FloorItemHostPresentationReceipt r={0};
   Dm1ModernPrimitive p={0};
   r.graphicsId=523;r.assetWidth=64;r.assetHeight=16;r.sourceMirrored=mirror;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,5,d);
   if(p.sourceItemMirror!=mirror||p.sourceItemFacing!=((d+2)&3))return 1;
   r.sourceZone=2500;p.height=16;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,10,d);
   if(!p.sourceItemMesh||p.sourceItemMirror!=mirror||p.sourceItemFacing!=((d+2)&3)||
      p.height!=10||dm1_modern_item_pose(&p)!=shirt)return 1;
   r.sourceZone=2900;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,10,d);
   if(p.sourceItemMesh)return 1;
   r.sourceZone=2500;r.assetHeight=15;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,10,d);
   if(p.sourceItemMesh)return 1;
  }
 }
 /* G518 serves the torso, leg and foot slots with separate icons. */
 {
  struct DungeonArmour_Compat armour[1]={{0}};
  unsigned char raw[4]={0};
  unsigned short mail=(unsigned short)(THING_TYPE_ARMOUR<<10);
  const unsigned variants[]={32,34,33,35,37,54},icons[]={75,76,91,92,115,141};
  const DM1ModernItemImport *base=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,32);
  things.loaded=1;things.armours=armour;things.armourCount=1;
  things.thingCounts[THING_TYPE_ARMOUR]=1;
  things.rawThingData[THING_TYPE_ARMOUR]=raw;
  if(!base||base->materialCount!=3||
     dm1_modern_item_import_checked(THING_TYPE_ARMOUR,33)||
     dm1_modern_item_import_checked(THING_TYPE_ARMOUR,35)||
     dm1_modern_item_import_checked(THING_TYPE_ARMOUR,37)||
     dm1_modern_item_import_checked(THING_TYPE_ARMOUR,54))return 1;
  for(unsigned n=0;n<6;n++){
   unsigned v=variants[n];armour[0].type=v;raw[2]=(unsigned char)v;
   const DM1ModernItemImport *a=dm1_modern_floor_item_import_checked(THING_TYPE_ARMOUR,v);
   if(!a||(a->rest==base->rest)!=(n<2||v==54)||dm1_item_sprite_index(THING_TYPE_ARMOUR,v)!=518||
      dm1_v1_dungeon_get_object_icon_index_pc34(&things,mail,0)!=(int)icons[n]||
      !dm1_modern_item_identity(&things,mail,518,&type,&sub)||
      type!=THING_TYPE_ARMOUR||sub!=v||
      dm1_modern_item_identity(&things,mail,519,&type,&sub))return 1;
   raw[2]=(unsigned char)variants[(n+1)%6];
   if(dm1_modern_item_identity(&things,mail,518,&type,&sub))return 1;
  }
  raw[2]=32;
  if(dm1_modern_item_identity(&things,mail,518,&type,&sub))return 1;
  things.armours=NULL;things.armourCount=0;
  for(unsigned n=0;n<6;n++)for(int d=0;d<4;d++)for(int mirror=0;mirror<2;mirror++){
   M11_Dm1FloorItemHostPresentationReceipt r={0};
   Dm1ModernPrimitive p={0};
   r.graphicsId=518;r.assetWidth=59;r.assetHeight=21;r.sourceMirrored=mirror;
   r.sourceZone=2500;r.sourceZoneRow=8;p.height=14;p.width=39;
   unsigned v=variants[n];
   /* The shirts lie folded like the leggings with the same graphic. */
   int shirt=v==32||v==34||v==54;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,d);
   v=v==34?35:shirt?33:v;
   if(!p.sourceItemMesh||p.sourceItemMirror!=mirror||p.sourceItemFacing!=((d+2)&3)||
      p.sourceItemDisplayTilt!=DM1_MODERN_SCAN_FLOOR_TILT||
      dm1_modern_item_pose(&p)!=dm1_modern_floor_scan_import(THING_TYPE_ARMOUR,v)||
      p.previousY!=p.y)return 1;
   /* A receipt with another size draws the source sprite instead. */
   r.assetHeight=20;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,d);
   if(p.sourceItemMesh)return 1;
   r.assetHeight=21;
   if(shirt){
    v=variants[n];
    r.sourceZoneRow=7;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,d);
    if(!p.sourceItemMesh)return 1;
    if(v==54)continue;
    /* An alcove keeps the upright display model. */
    r.sourceZone=2548;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,d);
    if(dm1_modern_item_pose(&p)!=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,v))return 1;
    continue;
   }
   r.assetWidth=58;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,d);
   if(p.sourceItemMesh)return 1;
  }
 }
 /* The Elven Doublet and Huke use the same G506 floor graphic. */
 {
  struct DungeonArmour_Compat armour[1]={{0}};
  unsigned char raw[4]={0};
  unsigned short cloth=(unsigned short)(THING_TYPE_ARMOUR<<10);
  const DM1ModernItemImport *base=dm1_modern_floor_item_import_checked(THING_TYPE_ARMOUR,13);
  if(!base||!dm1_modern_item_import_valid(base)||base->materialCount!=4)return 1;
  things.loaded=1;things.armours=armour;things.armourCount=1;
  things.thingCounts[THING_TYPE_ARMOUR]=1;
  things.rawThingData[THING_TYPE_ARMOUR]=raw;
  for(unsigned v=13;v<=14;v++){
   armour[0].type=v;raw[2]=(unsigned char)v;
   if(dm1_modern_item_import_checked(THING_TYPE_ARMOUR,v)||
      dm1_v1_dungeon_get_object_icon_index_pc34(&things,cloth,0)!=(v==13?71:87)||
      !dm1_modern_item_identity(&things,cloth,506,&type,&sub)||
      type!=THING_TYPE_ARMOUR||sub!=v||
      dm1_modern_item_identity(&things,cloth,523,&type,&sub))return 1;
   raw[2]=(unsigned char)(27-v);
   if(dm1_modern_item_identity(&things,cloth,506,&type,&sub))return 1;
   for(int mirror=0;mirror<2;mirror++){
    M11_Dm1FloorItemHostPresentationReceipt r={0};
    Dm1ModernPrimitive p={0};
    r.graphicsId=506;r.assetWidth=64;r.assetHeight=16;r.sourceMirrored=mirror;
    r.sourceZone=2500;r.sourceZoneRow=8;r.destinationY=121;r.destinationH=10;
    p.height=10;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,1);
    if(!p.sourceItemMesh||p.sourceItemMirror!=mirror||p.sourceItemFacing!=3||
       dm1_modern_item_pose(&p)!=base||p.y!=p.previousY||
       fabsf(p.height-8.095238f)>0.001f||fabsf(p.y-0.639881f)>0.001f)return 1;
    r.sourceZoneRow=11;r.destinationY=148;r.destinationH=16;
    p.y=0;p.height=16;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,1);
    if(!p.sourceItemMesh||p.sourceItemMirror!=mirror||dm1_modern_item_pose(&p)!=base||
       p.y!=p.previousY||fabsf(p.height-9.60f)>0.001f||fabsf(p.y-2.15f)>0.001f)return 1;
    r.assetHeight=15;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,1);
    if(p.sourceItemMesh)return 1;
    r.assetHeight=16;r.sourceZone=2548;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,1);
    if(p.sourceItemMesh)return 1;
   }
  }
  things.armours=NULL;things.armourCount=0;
 }
 /* Leg Plate, both poleyns and Powertowers share only the floor mesh. */
 {
  struct DungeonArmour_Compat armour[1]={{0}};
  unsigned char raw[4]={0};
  unsigned short plate=(unsigned short)(THING_TYPE_ARMOUR<<10);
  const unsigned variants[]={40,45,50,55},icons[]={93,94,95,142};
  const DM1ModernItemImport *base=dm1_modern_floor_item_import_checked(THING_TYPE_ARMOUR,40);
  if(!base||!dm1_modern_item_import_valid(base)||base->materialCount!=2)return 1;
  things.loaded=1;things.armours=armour;things.armourCount=1;
  things.thingCounts[THING_TYPE_ARMOUR]=1;
  things.rawThingData[THING_TYPE_ARMOUR]=raw;
  for(unsigned n=0;n<sizeof(variants)/sizeof(*variants);n++){
   unsigned v=variants[n];armour[0].type=v;raw[2]=(unsigned char)v;
   if(dm1_modern_item_import_checked(THING_TYPE_ARMOUR,v)||
      dm1_v1_dungeon_get_object_icon_index_pc34(&things,plate,0)!=(int)icons[n]||
      !dm1_modern_item_identity(&things,plate,521,&type,&sub)||
      type!=THING_TYPE_ARMOUR||sub!=v||
      dm1_modern_item_identity(&things,plate,555,&type,&sub))return 1;
   raw[2]=(unsigned char)variants[(n+1)%4];
   if(dm1_modern_item_identity(&things,plate,521,&type,&sub))return 1;
   for(int d=0;d<4;d++)for(int mirror=0;mirror<2;mirror++){
    M11_Dm1FloorItemHostPresentationReceipt r={0};
    Dm1ModernPrimitive p={0};
    r.graphicsId=521;r.assetWidth=55;r.assetHeight=26;r.sourceMirrored=mirror;
    r.sourceZone=2500;r.sourceZoneRow=8;
    p.width=36;p.height=17;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,d);
    if(!p.sourceItemMesh||p.sourceItemMirror!=mirror||p.sourceItemFacing!=((d+2)&3)||
       p.sourceItemGreavesFloor||p.y!=p.previousY||
       dm1_modern_item_pose(&p)!=dm1_modern_floor_scan_import(THING_TYPE_ARMOUR,v))return 1;
    r.assetWidth=54;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,d);
    if(p.sourceItemMesh)return 1;
    r.assetWidth=55;r.sourceZone=2548;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,d);
    if(p.sourceItemMesh)return 1;
   }
  }
  things.armours=NULL;things.armourCount=0;
 }
 /* All three G555 rows share a floor pose. Each display has its own steel finish. */
 {
  struct DungeonArmour_Compat armour[1]={{0}};
  unsigned char raw[4]={0};
  unsigned short greave=(unsigned short)(THING_TYPE_ARMOUR<<10);
  const unsigned variants[]={41,46,51},icons[]={116,117,118};
  const DM1ModernItemImport *base=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,46);
  things.loaded=1;things.armours=armour;things.armourCount=1;
  things.thingCounts[THING_TYPE_ARMOUR]=1;
  things.rawThingData[THING_TYPE_ARMOUR]=raw;
  if(!base||base->materialCount!=2)return 1;
  for(unsigned n=0;n<3;n++){
   unsigned v=variants[n];armour[0].type=v;raw[2]=(unsigned char)v;
   const DM1ModernItemImport *a=dm1_modern_floor_item_import_checked(THING_TYPE_ARMOUR,v);
   const DM1ModernItemImport *display=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,v);
   if(!display||display->rest!=base->rest||display->materialCount!=2)return 1;
   if(!a||(v!=41&&a->rest!=base->rest)||dm1_item_sprite_index(THING_TYPE_ARMOUR,v)!=555||
      dm1_v1_dungeon_get_object_icon_index_pc34(&things,greave,0)!=(int)icons[n]||
      !dm1_modern_item_identity(&things,greave,555,&type,&sub)||
      type!=THING_TYPE_ARMOUR||sub!=v||
      dm1_modern_item_identity(&things,greave,556,&type,&sub))return 1;
  }
  armour[0].type=41;raw[2]=46;
  if(dm1_modern_item_identity(&things,greave,555,&type,&sub))return 1;
  armour[0].type=51;
  if(dm1_modern_item_identity(&things,greave,555,&type,&sub))return 1;
  things.armours=NULL;things.armourCount=0;
  for(unsigned n=0;n<3;n++)for(int d=0;d<4;d++)for(int mirror=0;mirror<2;mirror++){
   unsigned v=variants[n];
   M11_Dm1FloorItemHostPresentationReceipt r={0};
   Dm1ModernPrimitive p={0};
   r.graphicsId=555;r.assetWidth=64;r.assetHeight=25;r.sourceMirrored=mirror;
   r.sourceZone=2500;r.destinationX=63;r.destinationY=115;
   r.destinationW=p.sprite.width=42;r.destinationH=p.sprite.height=16;
   p.width=42;p.height=16;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,d);
   if(p.sourceItemMirror!=mirror||p.sourceItemFacing!=((d+2)&3)||
      p.sourceItemGreavesFloor||
      dm1_modern_item_pose(&p)!=dm1_modern_floor_scan_import(THING_TYPE_ARMOUR,v)||
      p.x!=p.previousX||p.z!=p.previousZ||p.y!=p.previousY)return 1;
   r.sourceZone=2548;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,d);
   if(p.sourceItemGreavesFloor||dm1_modern_item_pose(&p)!=(v==41?NULL:dm1_modern_item_import_checked(THING_TYPE_ARMOUR,v))||
      (v==41&&p.sourceItemMesh))return 1;
   if(v==41){
    r.sourceZone=2500;r.assetHeight=24;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,d);
    if(p.sourceItemMesh||dm1_modern_item_pose(&p))return 1;
   }
  }
 }
 /* G519 is shared by the three torso plate rows, each with its own icon. */
 {
  struct DungeonArmour_Compat armour[1]={{0}};
  unsigned char raw[4]={0};
  unsigned short plate=(unsigned short)(THING_TYPE_ARMOUR<<10);
  const unsigned variants[]={39,44,49},icons[]={77,78,79};
  const DM1ModernItemImport *base=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,39);
  things.loaded=1;things.armours=armour;things.armourCount=1;
  things.thingCounts[THING_TYPE_ARMOUR]=1;
  things.rawThingData[THING_TYPE_ARMOUR]=raw;
  if(!base||base->materialCount!=2)return 1;
  for(unsigned n=0;n<3;n++){
   unsigned v=variants[n];armour[0].type=v;raw[2]=(unsigned char)v;
   const DM1ModernItemImport *a=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,v);
   if(!a||a->rest!=base->rest||dm1_item_sprite_index(THING_TYPE_ARMOUR,v)!=519||
      dm1_v1_dungeon_get_object_icon_index_pc34(&things,plate,0)!=(int)icons[n]||
      !dm1_modern_item_identity(&things,plate,519,&type,&sub)||
      type!=THING_TYPE_ARMOUR||sub!=v||
      dm1_modern_item_identity(&things,plate,520,&type,&sub))return 1;
  }
  raw[2]=39;
  if(dm1_modern_item_identity(&things,plate,519,&type,&sub))return 1;
  things.armours=NULL;things.armourCount=0;
  for(int d=0;d<4;d++)for(int mirror=0;mirror<2;mirror++){
   M11_Dm1FloorItemHostPresentationReceipt r={0};
   Dm1ModernPrimitive p={0};
   r.graphicsId=519;r.assetWidth=59;r.assetHeight=25;r.sourceMirrored=mirror;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,39,d);
   if(p.sourceItemMirror!=mirror||p.sourceItemFacing!=((d+2)&3))return 1;
  }
 }
 /* Scanned armour only replaces its own graphic on the open floor.
  * Alcoves and inventory keep the upright models. */
 {
  static const struct { unsigned type,subtype;int graphic,w,h; } scans[]={
   {6,4,507,74,24},{6,15,556,48,25},{6,18,528,74,24},{6,39,519,59,25},{6,44,519,59,25},
   {6,49,519,59,25},{6,38,551,34,20},{6,43,551,34,20},{6,48,551,34,20},{6,53,551,34,20},
   {6,33,518,59,21},{6,35,518,59,21},{6,37,518,59,21},{6,56,580,48,28},{10,1,505,40,13},
   {10,29,526,19,13},{10,30,527,27,10},{10,31,524,27,16},{10,35,504,32,11},
   {7,0,500,39,8},{8,6,501,16,18},{8,7,501,16,18},{8,8,501,16,18},
   {8,9,501,16,18},{8,10,501,16,18},{8,11,501,16,18},{8,12,501,16,18},
   {8,13,501,16,18},{8,14,501,16,18},{8,15,501,16,18},{8,0,566,16,18},
   {8,1,566,16,18},{8,2,566,16,18},{8,3,566,16,18},{8,4,566,16,18},
   {8,5,566,16,18},{8,16,567,16,17},{8,17,567,16,17},{8,18,567,16,17},
   {8,19,567,16,17},{8,20,579,16,18},{6,13,506,64,16},{6,14,506,64,16},
   {6,25,508,32,20},{6,26,508,32,20},{6,27,508,32,20},{6,36,508,32,20},
   {6,30,509,70,20},{6,42,509,70,20},{6,47,509,70,20},{6,52,509,70,20},
   {6,28,553,57,23},{6,29,553,57,23},{6,31,553,57,23},{6,40,521,55,26},
   {6,45,521,55,26},{6,50,521,55,26},{6,55,521,55,26},{6,0,522,64,16},
   {6,1,522,64,16},{6,2,522,64,16},{6,16,522,64,16},{6,17,522,64,16},
   {6,5,523,64,16},{6,6,523,64,16},{6,7,523,64,16},{6,8,523,64,16},
   {6,10,523,64,16},{6,11,523,64,16},{6,21,523,64,16},{6,22,523,64,16},
   {6,23,552,23,14},{6,24,552,23,14},{6,3,554,44,16},{6,41,555,64,25},
   {6,46,555,64,25},{6,51,555,64,25},{6,9,568,61,18},{6,12,568,61,18},
   {6,19,568,61,18},{6,20,568,61,18},{6,57,583,55,17},{10,5,540,80,20},
   {10,52,540,80,20},{10,42,578,15,13},{10,43,562,15,13},{10,44,563,30,13},
   {10,45,571,32,15},{10,47,573,16,15},{10,51,573,16,15},{10,33,570,21,24},
   {10,34,569,30,23},{10,36,565,25,10},
   {10,2,514,32,9},{10,3,514,32,9},{10,37,514,32,9},{10,38,514,32,9},
   {10,0,533,16,7},{10,4,539,48,14},{10,6,503,10,4},{10,7,582,9,4},
   {10,8,503,10,4},{10,9,517,16,4},{10,16,517,16,4},{10,17,561,16,5},
   {10,24,561,16,5},{10,25,575,23,14},{10,32,525,29,15},{10,39,557,16,8},
   {10,40,558,16,7},{10,41,558,16,7},{10,46,572,16,7},{10,48,574,15,9},
   {10,50,577,17,9},{9,0,498,47,27}};
  if(dm1_modern_floor_scan_import(THING_TYPE_JUNK,49)||dm1_modern_floor_scan_import(THING_TYPE_JUNK,26))return 1;
  for(unsigned n=0;n<sizeof(scans)/sizeof(scans[0]);n++)for(int d=0;d<4;d++)for(int mirror=0;mirror<2;mirror++){
   unsigned t=scans[n].type,v=scans[n].subtype;
   const DM1ModernItemImport *scan=dm1_modern_floor_scan_import(t,v);
   const DM1ModernItemImport *display=dm1_modern_item_import_checked(t,v);
   M11_Dm1FloorItemHostPresentationReceipt r={0};
   Dm1ModernPrimitive p={0};
   if(!scan||scan==display||!dm1_modern_item_import_valid(scan))return 1;
   r.graphicsId=scans[n].graphic;r.assetWidth=scans[n].w;r.assetHeight=scans[n].h;
   r.sourceMirrored=mirror;r.sourceZone=2500;
   p.width=(float)r.assetWidth;p.height=(float)r.assetHeight;
   dm1_modern_bind_floor_mesh(&p,&r,t,v,d);
   if(!p.sourceItemMesh||p.sourceItemMirror!=mirror||p.sourceItemFacing!=((d+2)&3)||
      p.sourceItemDisplayTilt!=DM1_MODERN_SCAN_FLOOR_TILT||
      dm1_modern_item_pose(&p)!=scan||dm1_modern_item_drawn_pose(&p)!=scan)return 1;
   r.sourceZone=2900;
   p.width=(float)r.assetWidth;p.height=(float)r.assetHeight;
   dm1_modern_bind_floor_mesh(&p,&r,t,v,d);
   if(p.sourceItemDisplayTilt||(p.sourceItemMesh&&dm1_modern_item_pose(&p)!=display&&
      dm1_modern_item_pose(&p)!=dm1_modern_floor_item_import_checked(t,v)))return 1;
  }
 }
 /* G522 is shared with capes and trousers. Only C06 row 16
  * is the leather jerkin, with icon 72. */
 {
  struct DungeonArmour_Compat armour[1]={{0}};
  unsigned char raw[4]={0};
  unsigned short jerkin=(unsigned short)(THING_TYPE_ARMOUR<<10);
  const DM1ModernItemImport *asset=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,16);
  things.loaded=1;things.armours=armour;things.armourCount=1;
  things.thingCounts[THING_TYPE_ARMOUR]=1;
  things.rawThingData[THING_TYPE_ARMOUR]=raw;
  armour[0].type=16;raw[2]=16;
  if(!asset||asset->materialCount!=2||dm1_item_sprite_index(THING_TYPE_ARMOUR,16)!=522||
     dm1_v1_dungeon_get_object_icon_index_pc34(&things,jerkin,0)!=72||
     !dm1_modern_item_identity(&things,jerkin,522,&type,&sub)||
     type!=THING_TYPE_ARMOUR||sub!=16||
     dm1_modern_item_identity(&things,jerkin,523,&type,&sub))return 1;
  raw[2]=17;
  if(dm1_modern_item_identity(&things,jerkin,522,&type,&sub))return 1;
  const DM1ModernItemImport *pants=dm1_modern_floor_item_import_checked(THING_TYPE_ARMOUR,17);
  if(!pants||pants->rest==asset->rest)return 1;
  {
   M11_Dm1FloorItemHostPresentationReceipt r={0};
   Dm1ModernPrimitive p={0};
   r.graphicsId=522;r.assetWidth=64;r.assetHeight=16;r.sourceZone=2500;p.height=16;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,16,2);
   if(!p.sourceItemMesh||p.height!=10||dm1_modern_item_pose(&p)!=pants)return 1;
  }
  const unsigned folded[]={0,1,2,17},icons[]={80,81,82,88};
  for(unsigned n=0;n<sizeof(folded)/sizeof(folded[0]);n++){
   unsigned v=folded[n];
   armour[0].type=raw[2]=v;
   if(dm1_modern_item_import_checked(THING_TYPE_ARMOUR,v)||
      dm1_modern_floor_item_import_checked(THING_TYPE_ARMOUR,v)!=pants||
      dm1_v1_dungeon_get_object_icon_index_pc34(&things,jerkin,0)!=(int)icons[n]||
      !dm1_modern_item_identity(&things,jerkin,522,&type,&sub)||type!=THING_TYPE_ARMOUR||sub!=v||
      dm1_modern_item_identity(&things,jerkin,523,&type,&sub))return 1;
   raw[2]=v==17?2:17;
   if(dm1_modern_item_identity(&things,jerkin,522,&type,&sub))return 1;
   raw[2]=16;
   if(dm1_modern_item_identity(&things,jerkin,522,&type,&sub))return 1;
   for(int d=0;d<4;d++)for(int mirror=0;mirror<2;mirror++){
    M11_Dm1FloorItemHostPresentationReceipt r={0};
    Dm1ModernPrimitive p={0};
    r.graphicsId=522;r.assetWidth=64;r.assetHeight=16;r.sourceMirrored=mirror;
    r.sourceZone=2500;p.height=16;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,d);
    if(!p.sourceItemMesh||p.sourceItemMirror!=mirror||p.sourceItemFacing!=((d+2)&3)||
       p.height!=10||p.y!=1.75f||p.previousY!=p.y||dm1_modern_item_pose(&p)!=pants)return 1;
    r.sourceZone=2900;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,d);
    if(p.sourceItemMesh)return 1;
    r.sourceZone=2500;r.assetWidth=63;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,d);
    if(p.sourceItemMesh)return 1;
   }
  }
  things.armours=NULL;things.armourCount=0;
 }
 /* F0033 selects distinct icons for the two shield graphics. */
 {
  struct DungeonArmour_Compat armour[1]={{0}};
  unsigned char raw[4]={0};
  unsigned short shield=(unsigned short)(THING_TYPE_ARMOUR<<10);
  const unsigned variants[]={28,29,31,30,42,47,52};
  const DM1ModernItemImport *asset=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,30);
  things.loaded=1;things.armours=armour;things.armourCount=1;
  things.thingCounts[THING_TYPE_ARMOUR]=1;
  things.rawThingData[THING_TYPE_ARMOUR]=raw;
  const DM1ModernItemImport *small=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,28);
  if(!asset||!small||small==asset)return 1;
  for(unsigned n=0;n<7;n++){
   int roundShield=n<3;
   unsigned graphic=roundShield?553:509;
   unsigned v=variants[n];armour[0].type=v;raw[2]=(unsigned char)v;
   if(dm1_item_sprite_index(THING_TYPE_ARMOUR,v)!=graphic||
      dm1_v1_dungeon_get_object_icon_index_pc34(&things,shield,0)!=(int)(105+n)||
      !dm1_modern_item_identity(&things,shield,graphic,&type,&sub)||
      type!=THING_TYPE_ARMOUR||sub!=v||
      dm1_modern_item_import_checked(type,sub)!=(roundShield?small:asset)||
      dm1_modern_item_identity(&things,shield,roundShield?509:553,&type,&sub))return 1;
   raw[2]=(unsigned char)variants[(n+1)%7];
   if(dm1_modern_item_identity(&things,shield,graphic,&type,&sub))return 1;
   for(int d=0;d<4;d++)for(int mirror=0;mirror<2;mirror++){
    M11_Dm1FloorItemHostPresentationReceipt r={0};
    Dm1ModernPrimitive p={0};
    r.graphicsId=graphic;r.assetWidth=roundShield?57:70;
    r.assetHeight=roundShield?23:20;r.sourceMirrored=mirror;
    p.width=r.assetWidth;p.height=r.assetHeight;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,d);
    if(!p.sourceItemMesh||fabsf(p.width-(roundShield?63.68f:70.0f))>0.01f||
       fabsf(p.height-5.87f)>0.01f||
       p.y!=0.5f*p.height||p.previousY!=p.y||p.sourceItemDisplayTilt||
       p.sourceItemMirror!=mirror||
       p.sourceItemFacing!=((d+2)&3))return 1;
    r.assetWidth=roundShield?70:57;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,d);
    if(p.sourceItemMesh)return 1;
   }
  }
  things.armours=NULL;things.armourCount=0;
 }
 /* F0033 selects four distinct icons for the G551 closed visor. */
 {
  struct DungeonArmour_Compat armour[1]={{0}};
  unsigned char raw[4]={0};
  unsigned short helmet=(unsigned short)(THING_TYPE_ARMOUR<<10);
  const unsigned variants[]={38,43,48,53},icons[]={100,101,102,140};
  const DM1ModernItemImport *asset=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,38);
  things.loaded=1;things.armours=armour;things.armourCount=1;
  things.thingCounts[THING_TYPE_ARMOUR]=1;
  things.rawThingData[THING_TYPE_ARMOUR]=raw;
  if(!asset||asset==dm1_modern_item_import_checked(THING_TYPE_ARMOUR,25))return 1;
  for(unsigned n=0;n<4;n++){
   unsigned v=variants[n];armour[0].type=v;raw[2]=(unsigned char)v;
   if(dm1_item_sprite_index(THING_TYPE_ARMOUR,v)!=551||
      dm1_v1_dungeon_get_object_icon_index_pc34(&things,helmet,0)!=(int)icons[n]||
      !dm1_modern_item_identity(&things,helmet,551,&type,&sub)||
      type!=THING_TYPE_ARMOUR||sub!=v||
      dm1_modern_item_import_checked(type,sub)!=asset||
      dm1_modern_item_identity(&things,helmet,508,&type,&sub))return 1;
   raw[2]=(unsigned char)variants[(n+1)%4];
   if(dm1_modern_item_identity(&things,helmet,551,&type,&sub))return 1;
   for(int d=0;d<4;d++)for(int mirror=0;mirror<2;mirror++){
    M11_Dm1FloorItemHostPresentationReceipt r={0};
    Dm1ModernPrimitive p={0};
    r.graphicsId=551;r.assetWidth=34;r.assetHeight=20;r.sourceMirrored=mirror;
    p.width=34;p.height=20;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,d);
    if(!p.sourceItemMesh||p.width!=34||p.height!=20||p.sourceItemMirror!=mirror||
       p.sourceItemFacing!=((d+2)&3))return 1;
    r.assetWidth=32;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,v,d);
    if(p.sourceItemMesh)return 1;
   }
  }
  things.armours=NULL;things.armourCount=0;
 }
 /* G508 is shared by four C06 helmet rows. F0033 keeps their
  * inventory icons distinct, while the raw subtype owns the floor. */
 {
  struct DungeonArmour_Compat armour[1]={{0}};
  unsigned char raw[4]={0};
  unsigned short helmet=(unsigned short)(THING_TYPE_ARMOUR<<10);
  const unsigned variants[]={25,26,27,36};
  const DM1ModernItemImport *asset=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,25);
  things.loaded=1;things.armours=armour;things.armourCount=1;
  things.thingCounts[THING_TYPE_ARMOUR]=1;
  things.rawThingData[THING_TYPE_ARMOUR]=raw;
  if(!asset||asset->materialCount!=3)return 1;
  for(unsigned n=0;n<4;n++){
   unsigned v=variants[n];armour[0].type=v;raw[2]=(unsigned char)v;
   if(dm1_item_sprite_index(THING_TYPE_ARMOUR,v)!=508||
      dm1_v1_dungeon_get_object_icon_index_pc34(&things,helmet,0)!=(int)(96+n)||
      !dm1_modern_item_identity(&things,helmet,508,&type,&sub)||
      type!=THING_TYPE_ARMOUR||sub!=v||
      dm1_modern_item_import_checked(type,sub)!=asset||
      dm1_modern_item_identity(&things,helmet,509,&type,&sub))return 1;
  }
  raw[2]=25;
  if(dm1_modern_item_identity(&things,helmet,508,&type,&sub))return 1;
  raw[2]=36;things.rawThingData[THING_TYPE_ARMOUR]=NULL;
  if(dm1_modern_item_identity(&things,helmet,508,&type,&sub))return 1;
  things.armours=NULL;things.armourCount=0;
  for(int d=0;d<4;d++)for(int mirror=0;mirror<2;mirror++){
   M11_Dm1FloorItemHostPresentationReceipt r={0};
   Dm1ModernPrimitive p={0};
   r.graphicsId=508;r.assetWidth=32;r.assetHeight=20;r.sourceMirrored=mirror;
   p.width=32;p.height=20;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_ARMOUR,25,d);
   if(p.width!=24||p.height!=20||p.y!=0||p.sourceItemMirror!=mirror||
      p.sourceItemFacing!=((d+2)&3))return 1;
  }
 }
 /* DUNGEON.C G0237 rows 2–22, DUNVIEW.C G0209 native offsets. */
 for(unsigned i=0;i<=20;i++){
  unsigned expected=i<6?566u:i<16?501u:i<20?567u:579u;
  potions[0].type=i;
  if(dm1_item_sprite_index(THING_TYPE_POTION,(int)i)!=expected||
     !dm1_modern_item_identity(&things,potion,(int)expected,&type,&sub)||
     sub!=i||!dm1_modern_item_import_checked(THING_TYPE_POTION,i)||
     dm1_modern_item_identity(&things,potion,expected==501u?579:501,&type,&sub))
   return 1;
 }
 if(dm1_item_sprite_index(THING_TYPE_SCROLL,0)!=500||
    !dm1_modern_item_import_checked(THING_TYPE_SCROLL,0)||
    dm1_modern_item_import(THING_TYPE_SCROLL,1))return 1;
 for(int d=0;d<4;d++)for(int mirror=0;mirror<=1;mirror++){
  M11_Dm1FloorItemHostPresentationReceipt r={0};
  Dm1ModernPrimitive p={0};
  r.graphicsId=500;r.assetWidth=39;r.assetHeight=8;r.sourceMirrored=mirror;
  r.destinationX=89;r.destinationY=99;r.drawSequence=3;
  p.width=39;p.height=8;
  dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_SCROLL,0,d);
  float shift=mirror?3.5f:-3.5f;
  if(fabsf(p.width-32)>0.00001f||p.height!=7||p.y!=0.5f||
     p.x!=(d==0?shift:d==2?-shift:0)||p.z!=(d==1?shift:d==3?-shift:0)||
     p.previousX!=p.x||p.previousY!=p.y||p.previousZ!=p.z||
     p.sourceMaskX!=89||p.sourceMaskY!=99||p.creatureDrawSequence!=3||
     p.sourceItemFacing!=((d+2)&3))return 1;
  p=(Dm1ModernPrimitive){0};p.width=39;p.height=8;r.assetWidth=38;
  dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_SCROLL,0,d);
  if(p.width!=39||p.height!=8||p.x!=0||p.y!=0||p.z!=0)return 1;
 }
 /* F0033 selects inventory icon 8 when empty and 9 when charged.
  * F0115 still selects G505 for every charge count. */
 {
  struct DungeonJunk_Compat junk[1]={{0}};
  unsigned char raw[4]={0,0,1,0};
  unsigned short water=(unsigned short)(THING_TYPE_JUNK<<10);
  things.loaded=1;things.junks=junk;things.junkCount=1;junk[0].type=1;
  things.thingCounts[THING_TYPE_JUNK]=1;
  things.rawThingData[THING_TYPE_JUNK]=raw;
  for(unsigned charge=0;charge<4;charge++){
   raw[3]=(unsigned char)(charge<<6);
   if(dm1_v1_dungeon_get_object_icon_index_pc34(&things,water,0)!=(charge?9:8)||
      dm1_item_sprite_index(THING_TYPE_JUNK,1)!=505||
      !dm1_modern_item_identity(&things,water,505,&type,&sub)||
      type!=THING_TYPE_JUNK||sub!=1||
      !dm1_modern_item_import_checked(type,sub)||
      dm1_modern_item_identity(&things,water,514,&type,&sub))return 1;
  }
  raw[2]=2;
  if(dm1_modern_item_identity(&things,water,505,&type,&sub))return 1;
  raw[2]=1;things.rawThingData[THING_TYPE_JUNK]=NULL;
  if(dm1_modern_item_identity(&things,water,505,&type,&sub))return 1;
 }
 for(int d=0;d<4;d++)for(int mirror=0;mirror<=1;mirror++){
  M11_Dm1FloorItemHostPresentationReceipt r={0};
  Dm1ModernPrimitive p={0};
  r.graphicsId=505;r.assetWidth=40;r.assetHeight=13;r.sourceMirrored=mirror;
  r.destinationX=89;r.destinationY=99;r.drawSequence=3;
  p.width=40;p.height=13;
  dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,1,d);
  float shift=mirror?1.0f:-1.0f;
  if(fabsf(p.width-38)>0.00001f||fabsf(p.height-12)>0.00001f||p.y!=0.5f||
     p.x!=(d==0?shift:d==2?-shift:0)||p.z!=(d==1?shift:d==3?-shift:0)||
     p.previousX!=p.x||p.previousY!=p.y||p.previousZ!=p.z||
     p.sourceMaskX!=89||p.sourceMaskY!=99||p.creatureDrawSequence!=3||
     p.sourceItemFacing!=((d+2)&3))return 1;
  p=(Dm1ModernPrimitive){0};p.width=40;p.height=13;r.assetHeight=12;
  dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,1,d);
  if(p.width!=40||p.height!=13||p.x!=0||p.y!=0||p.z!=0)return 1;
 }
 /* Four necklaces share G514. Only Jewel Symal and Illumulet change
  * inventory icons when equipped. */
 static const unsigned necklaces[]={2,3,37,38};
 {
  struct DungeonJunk_Compat junk[1]={{0}};
  unsigned char raw[4]={0};
  unsigned short amulet=(unsigned short)(THING_TYPE_JUNK<<10);
  things.loaded=1;things.junks=junk;things.junkCount=1;
  things.thingCounts[THING_TYPE_JUNK]=1;
  things.rawThingData[THING_TYPE_JUNK]=raw;
  const DM1ModernItemImport *jewel=dm1_modern_item_import_checked(THING_TYPE_JUNK,2);
  const DM1ModernItemImport *amuletAsset=dm1_modern_item_import_checked(THING_TYPE_JUNK,3);
  if(!jewel||jewel!=amuletAsset||jewel->materialCount!=2)return 1;
  for(unsigned n=0;n<4;n++)for(unsigned charge=0;charge<4;charge++){
   unsigned subtype=necklaces[n];
   if(dm1_modern_floor_item_import_checked(THING_TYPE_JUNK,subtype)!=jewel||
      (subtype>=37&&dm1_modern_item_import_checked(THING_TYPE_JUNK,subtype)))return 1;
   junk[0].type=subtype;raw[2]=(unsigned char)subtype;
   raw[3]=(unsigned char)(charge<<6);
   if(dm1_v1_dungeon_get_object_icon_index_pc34(&things,amulet,0)!=
        (int)(subtype>=37?subtype+83:subtype==2?10+(charge!=0):12+(charge!=0))||
      dm1_item_sprite_index(THING_TYPE_JUNK,subtype)!=514||
      !dm1_modern_item_identity(&things,amulet,514,&type,&sub)||
      type!=THING_TYPE_JUNK||sub!=subtype||
      dm1_modern_item_identity(&things,amulet,505,&type,&sub))return 1;
  }
  for(unsigned n=0;n<4;n++){
   junk[0].type=necklaces[n];raw[2]=necklaces[n^1];
   if(dm1_modern_item_identity(&things,amulet,514,&type,&sub))return 1;
  }
 }
 for(int d=0;d<4;d++)for(int mirror=0;mirror<=1;mirror++){
  for(unsigned n=0;n<4;n++){
   unsigned subtype=necklaces[n];
   M11_Dm1FloorItemHostPresentationReceipt r={0};
   Dm1ModernPrimitive p={0};
   r.sourceZone=2500;r.graphicsId=514;r.assetWidth=32;r.assetHeight=9;r.sourceMirrored=mirror;
   r.destinationX=89;r.destinationY=99;r.drawSequence=3;
   p.width=32;p.height=9;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,subtype,d);
   if(!p.sourceItemMesh||p.sourceItemSubtype!=subtype||
      dm1_modern_item_pose(&p)!=dm1_modern_floor_scan_import(THING_TYPE_JUNK,subtype)||
      p.previousX!=p.x||p.previousY!=p.y||p.previousZ!=p.z||
      p.sourceItemMirror!=mirror||p.sourceMaskX!=89||p.sourceMaskY!=99||
      p.creatureDrawSequence!=3||p.sourceItemFacing!=((d+2)&3))return 1;
   p=(Dm1ModernPrimitive){0};p.width=32;p.height=9;r.assetWidth=31;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,subtype,d);
   if(p.width!=32||p.height!=9||p.y!=0||p.sourceItemMirror)return 1;
   if(subtype>=37){
    if(p.sourceItemMesh)return 1;
    r.assetWidth=32;r.sourceZone=2548;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,subtype,d);
    if(p.sourceItemMesh)return 1;
    r.sourceZone=2500;r.graphicsId=505;
    dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,subtype,d);
    if(p.sourceItemMesh)return 1;
   }
  }
 }
 /* The paw has a mirrored display pose. The magnifier remains floor-only. */
 for(unsigned variant=0;variant<2;variant++){
  unsigned subtype=variant?50:46;
  int graphic=variant?577:572;
  struct DungeonJunk_Compat junk[1]={{0}};
  unsigned char raw[4]={0};
  unsigned short item=(unsigned short)(THING_TYPE_JUNK<<10);
  things.loaded=1;things.junks=junk;things.junkCount=1;
  things.thingCounts[THING_TYPE_JUNK]=1;
  things.rawThingData[THING_TYPE_JUNK]=raw;junk[0].type=subtype;raw[2]=subtype;
  const DM1ModernItemImport *a=dm1_modern_floor_item_import_checked(THING_TYPE_JUNK,subtype);
  if(!a||a->materialCount!=2||
     dm1_modern_item_import_checked(THING_TYPE_JUNK,subtype)!=(variant?NULL:a)||
     dm1_v1_dungeon_get_object_icon_index_pc34(&things,item,0)!=(variant?193:137)||
     dm1_item_sprite_index(THING_TYPE_JUNK,subtype)!=graphic||
     !dm1_modern_item_identity(&things,item,graphic,&type,&sub)||
     type!=THING_TYPE_JUNK||sub!=subtype||
     dm1_modern_item_identity(&things,item,571,&type,&sub))return 1;
  raw[2]=variant?46:50;
  if(dm1_modern_item_identity(&things,item,graphic,&type,&sub))return 1;
  unsigned supports[2]={0};
  for(unsigned i=0;i<a->rest->vertexCount;i++){
   const DM1ModernCreatureVertex *v=a->rest->vertices+i;
   if(v->y<0||v->y>1.8001f||fabsf(v->nx*v->nx+v->ny*v->ny+v->nz*v->nz-1)>0.001f)return 1;
   if(v->y==0)supports[v->material]++;
  }
  if(variant){
   if(supports[0]<32||supports[1])return 1;
  }else if(supports[0]<4||supports[1]<3)return 1;
  for(int d=0;d<4;d++)for(int mirror=0;mirror<=1;mirror++){
   M11_Dm1FloorItemHostPresentationReceipt r={0};
   Dm1ModernPrimitive p={0};
   r.sourceZone=2500;r.sourceZoneRow=8;r.graphicsId=graphic;
   r.assetWidth=variant?17:16;r.assetHeight=variant?9:7;r.sourceMirrored=mirror;
   p.width=r.assetWidth;p.height=r.assetHeight;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,subtype,d);
   if(!p.sourceItemMesh||p.sourceItemMirror!=mirror||p.sourceItemFacing!=((d+2)&3)||
      p.sourceItemDisplayTilt!=DM1_MODERN_SCAN_FLOOR_TILT||
      dm1_modern_item_pose(&p)!=dm1_modern_floor_scan_import(THING_TYPE_JUNK,subtype)||
      p.previousX!=p.x||p.previousY!=p.y||p.previousZ!=p.z)return 1;
   for(int bad=0;bad<4;bad++){
    M11_Dm1FloorItemHostPresentationReceipt invalid=r;
    if(bad==0)invalid.sourceZone=2548;
    if(bad==1)invalid.graphicsId=573;
    if(bad==2)invalid.assetWidth=15;
    if(bad==3)invalid.assetHeight=8;
    dm1_modern_bind_floor_mesh(&p,&invalid,THING_TYPE_JUNK,subtype,d);
    if(p.sourceItemMesh)return 1;
   }
  }
 }
 /* C42 and C43 have matching masks, distinct colors, icons and clasps. */
 for(unsigned v=42;v<=43;v++){
  int graphic=v==42?578:562;
  struct DungeonJunk_Compat junk[1]={{0}};
  unsigned char raw[4]={0};
  unsigned short box=(unsigned short)(THING_TYPE_JUNK<<10);
  things.loaded=1;things.junks=junk;things.junkCount=1;
  things.thingCounts[THING_TYPE_JUNK]=1;
  things.rawThingData[THING_TYPE_JUNK]=raw;junk[0].type=v;raw[2]=(unsigned char)v;
  if(!dm1_modern_floor_item_import_checked(THING_TYPE_JUNK,v)||
     !dm1_modern_item_import_checked(THING_TYPE_JUNK,v)||
     dm1_item_sprite_index(THING_TYPE_JUNK,v)!=(unsigned)graphic)return 1;
  for(unsigned charge=0;charge<4;charge++){
   raw[3]=(unsigned char)(charge<<6);
   if(dm1_v1_dungeon_get_object_icon_index_pc34(&things,box,0)!=(int)v+90||
      !dm1_modern_item_identity(&things,box,graphic,&type,&sub)||
      type!=THING_TYPE_JUNK||sub!=v||
      dm1_modern_item_identity(&things,box,v==42?562:578,&type,&sub))return 1;
  }
  raw[2]=v==42?43:42;
  if(dm1_modern_item_identity(&things,box,graphic,&type,&sub))return 1;
  for(int d=0;d<4;d++)for(int mirror=0;mirror<=1;mirror++){
   M11_Dm1FloorItemHostPresentationReceipt r={0};
   Dm1ModernPrimitive p={0};
   r.sourceZone=2500;r.graphicsId=graphic;r.assetWidth=15;r.assetHeight=13;r.sourceMirrored=mirror;
   r.destinationX=89;r.destinationY=99;r.drawSequence=3;
   p.width=15;p.height=13;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,v,d);
   if(!p.sourceItemMesh||dm1_modern_item_pose(&p)!=dm1_modern_floor_scan_import(THING_TYPE_JUNK,v)||
      p.previousX!=p.x||p.previousY!=p.y||p.previousZ!=p.z||
      p.sourceItemMirror!=mirror||p.sourceMaskX!=89||p.sourceMaskY!=99||
      p.creatureDrawSequence!=3||p.sourceItemFacing!=((d+2)&3))return 1;
   p=(Dm1ModernPrimitive){0};p.width=15;p.height=13;r.assetWidth=14;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,v,d);
   if(v==42&&p.sourceItemMesh)return 1;
   if(p.width!=15||p.height!=13||p.y!=0||p.sourceItemMirror)return 1;
  }
 }
 /* Rope C45 uses icon 136 and the 32x15 G571 floor graphic. */
 {
  struct DungeonJunk_Compat junk[1]={{0}};
  unsigned char raw[4]={0};
  unsigned short rope=(unsigned short)(THING_TYPE_JUNK<<10);
  things.loaded=1;things.junks=junk;things.junkCount=1;
  things.thingCounts[THING_TYPE_JUNK]=1;
  things.rawThingData[THING_TYPE_JUNK]=raw;junk[0].type=45;raw[2]=45;
  if(!dm1_modern_item_import_checked(THING_TYPE_JUNK,45)||
     dm1_item_sprite_index(THING_TYPE_JUNK,45)!=571)return 1;
  for(unsigned charge=0;charge<4;charge++){
   raw[3]=(unsigned char)(charge<<6);
   if(dm1_v1_dungeon_get_object_icon_index_pc34(&things,rope,0)!=136||
      !dm1_modern_item_identity(&things,rope,571,&type,&sub)||
      type!=THING_TYPE_JUNK||sub!=45||
      dm1_modern_item_identity(&things,rope,533,&type,&sub))return 1;
  }
  raw[2]=44;
  if(dm1_modern_item_identity(&things,rope,571,&type,&sub))return 1;
 }
 for(int d=0;d<4;d++)for(int mirror=0;mirror<=1;mirror++){
  M11_Dm1FloorItemHostPresentationReceipt r={0};
  Dm1ModernPrimitive p={0};
  r.graphicsId=571;r.assetWidth=32;r.assetHeight=15;r.sourceMirrored=mirror;
  r.destinationX=89;r.destinationY=99;r.drawSequence=3;
  p.width=32;p.height=15;
  dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,45,d);
  if(fabsf(p.width-41.114191f)>0.001f||fabsf(p.height-8.05f)>0.001f||
     p.y!=0.50f||p.previousY!=p.y||p.sourceItemMirror!=mirror||
     p.sourceMaskX!=89||p.sourceMaskY!=99||p.creatureDrawSequence!=3||
     p.sourceItemFacing!=((d+2)&3)||p.sourceItemDisplayTilt||
     dm1_modern_item_pose(&p)!=dm1_modern_floor_item_import_checked(THING_TYPE_JUNK,45))return 1;
  p.sourceItemDisplayTilt=1;
  if(dm1_modern_item_pose(&p)!=dm1_modern_item_import_checked(THING_TYPE_JUNK,45))return 1;
  p=(Dm1ModernPrimitive){0};p.width=32;p.height=15;r.assetWidth=31;
  dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,45,d);
  if(p.sourceItemMesh||p.width!=32||p.height!=15||p.y!=0||p.sourceItemMirror)return 1;
 }
 /* The compass has a direction-dependent inventory icon and fixed G533. */
 {
  struct DungeonJunk_Compat junk[1]={{0}};
  unsigned char raw[4]={0};
  unsigned short compass=(unsigned short)(THING_TYPE_JUNK<<10);
  things.loaded=1;things.junks=junk;things.junkCount=1;
  things.thingCounts[THING_TYPE_JUNK]=1;
  things.rawThingData[THING_TYPE_JUNK]=raw;
  if(!dm1_modern_item_import_checked(THING_TYPE_JUNK,0)||
     dm1_item_sprite_index(THING_TYPE_JUNK,0)!=533)return 1;
  for(int direction=0;direction<4;direction++){
   if(dm1_v1_dungeon_get_object_icon_index_pc34(&things,compass,direction)!=direction||
      !dm1_modern_item_identity(&things,compass,533,&type,&sub)||
      type!=THING_TYPE_JUNK||sub!=0||
      dm1_modern_item_identity(&things,compass,503,&type,&sub))return 1;
  }
  raw[2]=1;
  if(dm1_modern_item_identity(&things,compass,533,&type,&sub))return 1;
 }
 for(int d=0;d<4;d++)for(int mirror=0;mirror<=1;mirror++){
  M11_Dm1FloorItemHostPresentationReceipt r={0};
  Dm1ModernPrimitive p={0};
  r.graphicsId=533;r.assetWidth=16;r.assetHeight=7;r.sourceMirrored=mirror;
  r.destinationX=89;r.destinationY=99;r.drawSequence=3;
  p.width=16;p.height=7;
  dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,0,d);
  if(p.width!=16||fabsf(p.height-16*2.9327929f/15.388f)>0.0001f||
     p.y!=0.5f*p.height||p.previousY!=p.y||p.sourceItemMirror!=mirror||
     p.sourceMaskX!=89||p.sourceMaskY!=99||p.creatureDrawSequence!=3||
     p.sourceItemFacing!=((d+2)&3))return 1;
  p=(Dm1ModernPrimitive){0};p.width=16;p.height=7;r.assetWidth=15;
  dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,0,d);
  if(p.width!=16||p.height!=7||p.y!=0||p.sourceItemMirror)return 1;
 }
 /* F0033 icons 125..127 identify SAR, silver and gold.
  * Silver uses G582; the other two use G503 regardless of charge bits. */
 {
  struct DungeonJunk_Compat junk[1]={{0}};
  unsigned char raw[4]={0};
  unsigned short coin=(unsigned short)(THING_TYPE_JUNK<<10);
  things.loaded=1;things.junks=junk;things.junkCount=1;
  things.thingCounts[THING_TYPE_JUNK]=1;
  things.rawThingData[THING_TYPE_JUNK]=raw;
  const DM1ModernItemImport *copper=dm1_modern_item_import_checked(THING_TYPE_JUNK,6);
  const DM1ModernItemImport *silver=dm1_modern_item_import_checked(THING_TYPE_JUNK,7);
  const DM1ModernItemImport *gold=dm1_modern_item_import_checked(THING_TYPE_JUNK,8);
  if(!copper||!silver||!gold||copper->rest!=gold->rest||copper->rest!=silver->rest||
     copper->materialCount!=3||silver->materials[0].baseColor[2]<=copper->materials[0].baseColor[2]||
     gold->materials[0].baseColor[1]<=copper->materials[0].baseColor[1])return 1;
  for(unsigned subcoin=6;subcoin<=8;subcoin+=2)for(unsigned charge=0;charge<4;charge++){
   junk[0].type=subcoin;raw[2]=(unsigned char)subcoin;raw[3]=(unsigned char)(charge<<6);
   if(dm1_v1_dungeon_get_object_icon_index_pc34(&things,coin,0)!=(subcoin==6?125:127)||
      dm1_item_sprite_index(THING_TYPE_JUNK,subcoin)!=503||
      !dm1_modern_item_identity(&things,coin,503,&type,&sub)||
      type!=THING_TYPE_JUNK||sub!=subcoin||
      dm1_modern_item_identity(&things,coin,582,&type,&sub))return 1;
  }
  for(unsigned charge=0;charge<4;charge++){
   junk[0].type=7;raw[2]=7;raw[3]=(unsigned char)(charge<<6);
   if(dm1_v1_dungeon_get_object_icon_index_pc34(&things,coin,0)!=126||
      dm1_item_sprite_index(THING_TYPE_JUNK,7)!=582||
      !dm1_modern_item_identity(&things,coin,582,&type,&sub)||
      type!=THING_TYPE_JUNK||sub!=7||
      dm1_modern_item_identity(&things,coin,503,&type,&sub))return 1;
  }
  raw[2]=6;
  if(dm1_modern_item_identity(&things,coin,582,&type,&sub))return 1;
  junk[0].type=8;
  raw[2]=6;
  if(dm1_modern_item_identity(&things,coin,503,&type,&sub))return 1;
  raw[2]=8;things.rawThingData[THING_TYPE_JUNK]=NULL;
  if(dm1_modern_item_identity(&things,coin,503,&type,&sub))return 1;
 }
 for(int d=0;d<4;d++)for(int mirror=0;mirror<=1;mirror++){
  M11_Dm1FloorItemHostPresentationReceipt r={0};
  Dm1ModernPrimitive p={0};
  static const int rightX[4]={1,0,-1,0},rightZ[4]={0,1,0,-1};
  r.graphicsId=582;r.assetWidth=9;r.assetHeight=4;r.sourceMirrored=mirror;
  r.destinationX=89;r.destinationY=99;r.drawSequence=3;
  p.width=9;p.height=4;
  dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,7,d);
  float side=mirror?0.5f:-0.5f;
  if(p.width!=8||p.height!=4||p.y!=2||p.x!=side*rightX[d]||
     p.z!=side*rightZ[d]||p.previousX!=p.x||p.previousY!=p.y||
     p.previousZ!=p.z||p.sourceMaskX!=89||p.sourceMaskY!=99||
     p.creatureDrawSequence!=3||p.sourceItemFacing!=((d+2)&3))return 1;
  p=(Dm1ModernPrimitive){0};p.width=9;p.height=4;r.assetWidth=10;
  dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,7,d);
  if(p.width!=9||p.y!=0)return 1;
 }
 for(int d=0;d<4;d++)for(int mirror=0;mirror<=1;mirror++){
  for(unsigned subtype=6;subtype<=8;subtype+=2){
   M11_Dm1FloorItemHostPresentationReceipt r={0};
   Dm1ModernPrimitive p={0};
   r.graphicsId=503;r.assetWidth=10;r.assetHeight=4;r.sourceMirrored=mirror;
   r.destinationX=89;r.destinationY=99;r.drawSequence=3;
   p.width=10;p.height=4;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,subtype,d);
   if(p.width!=8||p.height!=4||p.y!=2||p.x!=0||p.z!=0||
      p.previousY!=p.y||p.sourceMaskX!=89||p.sourceMaskY!=99||
      p.creatureDrawSequence!=3||p.sourceItemFacing!=((d+2)&3))return 1;
   p=(Dm1ModernPrimitive){0};p.width=10;p.height=4;r.assetWidth=9;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,subtype,d);
   if(p.width!=10||p.y!=0)return 1;
  }
 }
 /* F0129 scales the complete sprite. A mirrored projection swaps the
  * shadow side, while the mask stays in full source coordinates. */
 for(int d=0;d<4;d++)for(int mirror=0;mirror<=1;mirror++){
  for(int variant=0;variant<4;variant++){
   static const unsigned subtypes[]={3,19,6,20};
   static const int ids[]={566,567,501,579};
   M11_Dm1FloorItemHostPresentationReceipt r={0};
   r.graphicsId=ids[variant];r.assetWidth=16;r.assetHeight=variant==1?17:18;
   r.destinationX=89;r.destinationY=99;r.drawSequence=3;r.sourceMirrored=mirror;
   Dm1ModernPrimitive p={0};
   p.width=8;p.height=r.assetHeight*0.5f;
   p.sprite.width=10;p.sprite.height=11;
   dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_POTION,subtypes[variant],d);
   float shift=mirror?1.0f:-1.0f;
   if(p.width!=6||p.height!=(variant>=2?9:8)||p.y!=(variant==1?0.25f:0.0f)||
      p.x!=(d==0?shift:d==2?-shift:0)||p.z!=(d==1?shift:d==3?-shift:0)||
      p.previousX!=p.x||p.previousY!=p.y||p.previousZ!=p.z||
      p.sourceMaskX!=89||p.sourceMaskY!=99||p.creatureDrawSequence!=3||
      p.sprite.width!=10||p.sprite.height!=11||p.sourceItemFacing!=((d+2)&3))return 1;
  }
 }
 for(int cheese=0;cheese<2;cheese++)for(int mirror=0;mirror<=1;mirror++){
  M11_Dm1FloorItemHostPresentationReceipt r={0};
  r.graphicsId=cheese?525:526;r.assetWidth=cheese?29:19;
  r.assetHeight=cheese?15:13;r.sourceMirrored=mirror;
  Dm1ModernPrimitive p={0};
  p.width=r.assetWidth;p.height=r.assetHeight;
  dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,cheese?32:29,0);
  if(fabsf(p.width-(r.assetWidth-4))>0.00001f||p.height!=r.assetHeight||p.x!=(mirror?2:-2)||
     p.y!=0 || p.z!=0 || p.previousX!=p.x)return 1;
  p.width=r.assetWidth;p.x=0;
  r.assetHeight++;
  dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,cheese?32:29,0);
  if(p.width!=r.assetWidth||p.x!=0)return 1;
 }
 puts("PC34 item identity requires a live matching Thing and graphic");
 return 0;
}
