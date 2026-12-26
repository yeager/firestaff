#include "dm1_modern_item_mesh.h"
#include "dm1_v1_viewport_floor_ceiling_items_pc34_compat.h"
int dm1_modern_item_identity(const struct DungeonThings_Compat *t,
    unsigned short thing,int graphic,unsigned *outType,unsigned *outSubtype)
{
    unsigned type=THING_GET_TYPE(thing),i=THING_GET_INDEX(thing),sub;
    if(!t||!outType||!outSubtype||graphic<=0)return 0;
    switch(type){
    case THING_TYPE_WEAPON:
        if(!t->weapons||t->weaponCount<=0||i>=(unsigned)t->weaponCount)return 0;
        sub=t->weapons[i].type;break;
    case THING_TYPE_ARMOUR:
        if(!t->armours||t->armourCount<=0||i>=(unsigned)t->armourCount)return 0;
        sub=t->armours[i].type;break;
    case THING_TYPE_SCROLL:
        if(!t->scrolls||t->scrollCount<=0||i>=(unsigned)t->scrollCount)return 0;
        sub=0;break;
    case THING_TYPE_POTION:
        if(!t->potions||t->potionCount<=0||i>=(unsigned)t->potionCount)return 0;
        sub=t->potions[i].type;break;
    case THING_TYPE_CONTAINER:
        if(!t->containers||t->containerCount<=0||i>=(unsigned)t->containerCount)return 0;
        sub=t->containers[i].type;break;
    case THING_TYPE_JUNK:
        if(!t->junks||t->junkCount<=0||i>=(unsigned)t->junkCount)return 0;
        sub=t->junks[i].type;break;
    default:return 0;
    }
    unsigned expected=dm1_item_sprite_index(type,sub);
    if(!expected||expected!=(unsigned)graphic)return 0;
    *outType=type;*outSubtype=sub;return 1;
}
