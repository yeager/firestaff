#ifndef DM1_MODERN_ITEM_MESH_H
#define DM1_MODERN_ITEM_MESH_H
#include "dm1_modern_creature_mesh.h"
#include "memory_dungeon_dat_pc34_compat.h"
/* Static item exports share the bounded GLB surface layout used by creatures. */
typedef DM1ModernCreatureImport DM1ModernItemImport;
const DM1ModernItemImport *dm1_modern_item_import(unsigned type,unsigned subtype);
int dm1_modern_item_import_valid(const DM1ModernItemImport *asset);
/* Catalog entries and backing arrays must have static immutable lifetime. */
const DM1ModernItemImport *dm1_modern_item_import_checked(unsigned type,unsigned subtype);
/* Caller must also match the F0115 receipt's map, square and cell to this Thing. */
int dm1_modern_item_identity(const struct DungeonThings_Compat *things,
    unsigned short thing,int graphic,unsigned *type,unsigned *subtype);
/* ReDMCSB DUNGEON.C G0237:89-98,103. The G501 and G579 necks
 * (role 2) are clear. Only G579 has an empty body (role 0).
 * Retain the opaque cork, bright rim and G501 liquid. */
static inline int dm1_modern_item_glass(unsigned type,unsigned subtype,unsigned role)
{
    return type==THING_TYPE_POTION &&
           ((role==2 && subtype>=6 && subtype<=15) ||
            (subtype==20 && (role==0 || role==2)));
}
struct Dm1ModernPrimitive;
struct M11_Dm1FloorItemHostPresentationReceipt;
/* Bind only after verifying the live Thing, graphic and mesh catalog entry. */
void dm1_modern_bind_floor_mesh(struct Dm1ModernPrimitive *p,
    const struct M11_Dm1FloorItemHostPresentationReceipt *item,
    unsigned type,unsigned subtype,int direction);
#endif
