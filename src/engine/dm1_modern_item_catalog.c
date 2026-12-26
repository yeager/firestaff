#include "dm1_modern_item_mesh.h"
#include "dm1_tripo_item_9_00.h"
/* Reviewed static imports are keyed by PC34 Thing type and subtype.
 * The chest was reduced from the supplied Tripo export. Other identities
 * retain their authenticated source sprites. */
const DM1ModernItemImport *dm1_modern_item_import(unsigned type,unsigned subtype)
{
    if(type==THING_TYPE_CONTAINER&&subtype==0u)return &dm1_tripo_item_9_00_import;
    return 0;
}
