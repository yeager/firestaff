#include "dm1_modern_item_mesh.h"
#include "dm1_modern_scene.h"
#include "m11_game_view.h"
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

void dm1_modern_bind_floor_mesh(Dm1ModernPrimitive *p,
    const M11_Dm1FloorItemHostPresentationReceipt *item,
    unsigned type,unsigned subtype,int direction)
{
    /* ReDMCSB DUNVIEW.C F0115 draws front graphics for all four cells.
     * Keep the full receipt for visibility and source-writer validation. */
    p->sourceItemMesh=1u;
    p->sourceItemType=(uint8_t)type;
    p->sourceItemSubtype=(uint8_t)subtype;
    p->sourceItemFacing=(uint8_t)((direction+2)&3);
    p->creatureDrawSequence=item->drawSequence;
    p->sourceMaskX=(int16_t)item->destinationX;
    p->sourceMaskY=(int16_t)item->destinationY;

    /* Native PC34 G566/G567 share a 12x16 bottle at x=0, y=1/0.
     * Exclude the painted cast shadow and transparent padding from mesh
     * dimensions. F0129 scales and may mirror the full source rectangle. */
    if(type!=THING_TYPE_POTION || item->assetWidth!=16 ||
       !((item->graphicsId==566 && item->assetHeight==18 && subtype<=5) ||
         (item->graphicsId==567 && item->assetHeight==17 && subtype>=16 && subtype<=19)))
        return;
    static const int rightX[4]={1,0,-1,0},rightZ[4]={0,1,0,-1};
    float side=p->width*(item->sourceMirrored?2.0f:-2.0f)/16.0f;
    p->x+=side*rightX[direction&3];
    p->z+=side*rightZ[direction&3];
    if(item->graphicsId==567)p->y+=0.5f*p->height/17.0f;
    p->width*=12.0f/16.0f;
    p->height*=16.0f/item->assetHeight;
    p->previousX=p->x;
    p->previousY=p->y;
    p->previousZ=p->z;
}
