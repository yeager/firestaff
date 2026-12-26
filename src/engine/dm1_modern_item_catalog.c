#include "dm1_modern_item_mesh.h"
#include "dm1_tripo_item_9_00.h"
#include "dm1_modern_red_potion.h"
#include "dm1_modern_food.h"
#include "dm1_modern_gems.h"
/* Reviewed static imports are keyed by PC34 Thing type and subtype.
 * The chest uses a reviewed Tripo export. The flasks follow G566/G567.
 * Other identities retain their authenticated source sprites. */
const DM1ModernItemImport *dm1_modern_item_import(unsigned type,unsigned subtype)
{
    /* DUNGEON.C G0237 rows 2–7 and 18–21 select G566 and G567. */
    if(type==THING_TYPE_POTION&&subtype<=5u)return &dm1_green_potion_import;
    if(type==THING_TYPE_POTION&&subtype>=16u&&subtype<=19u)return &dm1_red_potion_import;
    if(type==THING_TYPE_CONTAINER&&subtype==0u)return &dm1_tripo_item_9_00_import;
    /* PC34 gems C26..C28 and food C29..C36 have distinct source graphics. */
    if(type==THING_TYPE_JUNK){
        switch(subtype){
        case 26: return &dm1_gem_26_import;
        case 27: return &dm1_gem_27_import;
        case 28: return &dm1_gem_28_import;
        case 29: return &dm1_food_29_import;
        case 30: return &dm1_food_30_import;
        case 31: return &dm1_food_31_import;
        case 32: return &dm1_food_32_import;
        case 33: return &dm1_food_33_import;
        case 34: return &dm1_food_34_import;
        case 35: return &dm1_food_35_import;
        case 36: return &dm1_food_36_import;
        default: break;
        }
    }
    return 0;
}
