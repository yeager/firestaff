#include "dm1_modern_item_mesh.h"
#include "dm1_v1_viewport_floor_ceiling_items_pc34_compat.h"
#include <stdio.h>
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
 /* Only the first six potion types use the red G567 flask. */
 for(unsigned i=0;i<6;i++)
  if(dm1_item_sprite_index(THING_TYPE_POTION,(int)i)!=567u||
     !dm1_modern_item_import(THING_TYPE_POTION,i))return 1;
 if(dm1_item_sprite_index(THING_TYPE_POTION,6)==567u||
    dm1_modern_item_import(THING_TYPE_POTION,6))return 1;
 puts("PC34 item identity requires a live matching Thing and graphic");
 return 0;
}
