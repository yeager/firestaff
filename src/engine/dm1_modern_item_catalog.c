#include "dm1_modern_item_mesh.h"
#include "dm1_tripo_item_9_00.h"
#include "dm1_modern_red_potion.h"
/* Reviewed static imports are keyed by PC34 Thing type and subtype.
 * The chest uses a reviewed Tripo export. The red flask follows G567.
 * Other identities retain their authenticated source sprites. */
const DM1ModernItemImport *dm1_modern_item_import(unsigned type,unsigned subtype)
{
    /* PC34 potion subtypes 0–5 share the red G567 flask graphic. */
    if(type==THING_TYPE_POTION&&subtype<=5u)return &dm1_red_potion_import;
    if(type==THING_TYPE_CONTAINER&&subtype==0u)return &dm1_tripo_item_9_00_import;
    return 0;
}
