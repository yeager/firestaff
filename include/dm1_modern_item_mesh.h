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
/* Floor-only meshes preserve the individual inventory and leader-cursor
 * icons when an item has only a floor model. */
const DM1ModernItemImport *dm1_modern_floor_item_import_checked(unsigned type,unsigned subtype);
const DM1ModernItemImport *dm1_modern_bob_find(unsigned subtype);
const DM1ModernItemImport *dm1_modern_rabbit_foot_import(void);
const DM1ModernItemImport *dm1_modern_floor_gem(unsigned subtype);
const DM1ModernItemImport *dm1_modern_bezel_gem(void);
const DM1ModernItemImport *dm1_modern_gem_icon(unsigned subtype);
/* Floor weapons keep their inventory and hand icons indexed. */
unsigned dm1_modern_weapon_graphic(unsigned subtype);
const DM1ModernItemImport *dm1_modern_floor_weapon_import(unsigned subtype);
struct Dm1ModernPrimitive;
/* A weapon in the air, drawn in the original with a projectile graphic
 * (G454-G481) instead of its floor graphic. direction is its course seen from
 * the party: 0 away, 1 right, 2 towards it, 3 left. flips are the original's.
 * width covers the graphic's columns. Returns 0 if the weapon has no model. */
int dm1_modern_fit_flight(struct Dm1ModernPrimitive *p,unsigned subtype,
    int graphic,int graphicWidth,int direction,int flips);
const DM1ModernItemImport *dm1_modern_flight_import(unsigned subtype,unsigned pose);
/* The floor graphic of a scanned model that is in use, or 0. */
unsigned dm1_modern_scan_graphic(const DM1ModernItemImport *asset);
/* Scanned armour, food and waterskin in the pose of the floor graphic. Displays keep their models. */
const DM1ModernItemImport *dm1_modern_floor_scan_import(unsigned type,unsigned subtype);
/* Copy of an authored item with split triangles and baked wear. Returns the
 * source itself for items without a reviewed finish. */
const DM1ModernItemImport *dm1_modern_worn_item(unsigned type,unsigned subtype,
    int floor,const DM1ModernItemImport *source);
#define DM1_MODERN_GEM_ICON_RISE 5.473296f
#define DM1_MODERN_GEM_ICON_DIAMETER 10.289758f
#define DM1_MODERN_RABBIT_FOOT_DIAMETER 13.343163f
#define DM1_MODERN_CHOKER_DIAMETER 15.749603f
#define DM1_MODERN_CHOKER_RISE 3.58f
/* G0237 junk rows 4, 5, 48, 49 and 52. Icon 147 is champion
 * remains, distinct from 198 even though F0115 draws both with G540. */
static inline int dm1_modern_floor_find_icon(unsigned subtype)
{
    switch(subtype){
    case 4:return 146;
    case 5:return 147;
    case 48:return 139;
    case 49:return 192;
    case 52:return 198;
    default:return -1;
    }
}
/* G562 and G578 include the handle in their projected height. */
#define DM1_MODERN_FLOOR_BOX_HEIGHT 11.4f
/* G571 fills 32 px across its 34.170135-unit span. The item transform
 * fits the XZ bounding circle, including the end trailing toward us. */
#define DM1_MODERN_FLOOR_ROPE_DIAMETER 43.903156f
#define DM1_MODERN_FLOOR_ROPE_WIDTH (32.0f*DM1_MODERN_FLOOR_ROPE_DIAMETER/34.170135f)
#define DM1_MODERN_FLOOR_ROPE_HEIGHT 8.05f
/* ReDMCSB DUNGEON.C G0237:183,185,187. The same G518 graphic
 * covers thicker folded leggings and flat stockings. The Aketons
 * also have independent inventory registrations. */
#define DM1_MODERN_LOWER_MAIL_HEIGHT_RATIO 0.64f
static inline float dm1_modern_lower_mail_height(unsigned subtype)
{
    return subtype==33u || subtype==35u ? 1.02f : DM1_MODERN_LOWER_MAIL_HEIGHT_RATIO;
}
static inline int dm1_modern_floor_mail_icon(unsigned subtype)
{
    switch(subtype){
    case 33:return 91;
    case 35:return 92;
    case 37:return 115;
    case 54:return 141;
    default:return -1;
    }
}
static inline int dm1_modern_mail_surface(unsigned subtype,unsigned material)
{
    return material==0&&(subtype==32u||subtype==34u||dm1_modern_floor_mail_icon(subtype)>=0);
}

static inline int dm1_modern_elven_garment_icon(unsigned subtype)
{
    return subtype==13?71:subtype==14?87:-1;
}

/* ReDMCSB DUNGEON.C G0237:150-152,167. F0033 keeps the Cape,
 * Cloak of Night, Barbarian Hide and Leather Pants icons separate. */
static inline int dm1_modern_folded_hide_icon(unsigned subtype)
{
    return subtype<=2u?80+(int)subtype:subtype==17u?88:-1;
}

/* ReDMCSB DUNGEON.C G0237:156,158,161,171-172. These five
 * garments use the same G523 floor folds and distinct F0033 icons. */
static inline int dm1_modern_folded_robe_icon(unsigned subtype)
{
    switch(subtype){
    case 6:return 83;
    case 8:return 84;
    case 11:return 85;
    case 21:return 74;
    case 22:return 90;
    default:return -1;
    }
}

/* ReDMCSB DUNGEON.C G0237:159,162,169-170. These four inventory
 * icons have a single blue cloth aspect (69) on the PC34 floor. */
static inline int dm1_modern_blue_garment_icon(unsigned subtype)
{
    switch(subtype){
    case 9:return 69;
    case 12:return 86;
    case 19:return 89;
    case 20:return 73;
    default:return -1;
    }
}

static inline int dm1_modern_woven_surface(unsigned subtype,unsigned material)
{
    return ((subtype==5u||subtype==7u)&&material==0)||subtype==10u||dm1_modern_folded_robe_icon(subtype)>=0||
           (dm1_modern_blue_garment_icon(subtype)>=0&&material<2)||
           (dm1_modern_elven_garment_icon(subtype)>=0&&material==0);
}
#define DM1_MODERN_KEY_HEIGHT_RATIO ((1.0f+3.8f*(0.2f/10.6f))/14.6f)
/* ReDMCSB DUNGEON.C G0237:188,193,198,203. These armour rows use
 * aspect 52 (G551) with separate F0033 inventory icons. */
static inline int dm1_modern_closed_helmet_icon(unsigned subtype)
{
    switch(subtype){
    case 38: return 100;
    case 43: return 101;
    case 48: return 102;
    case 53: return 140;
    default: return -1;
    }
}
/* ReDMCSB DUNGEON.C G0237:178-181,192,197,202. Icons 105-107 use
 * the round G553 shield. Icons 108-111 use the wider G509 shield. */
static inline int dm1_modern_shield_icon(unsigned subtype)
{
    switch(subtype){
    case 28: return 105;
    case 29: return 106;
    case 31: return 107;
    case 30: return 108;
    case 42: return 109;
    case 47: return 110;
    case 52: return 111;
    default: return -1;
    }
}
/* dm1_creature_horizontal_scale fits the horizontal bounding circle.
 * The G553 model is deeper than wide, so preserve the source width by
 * compensating for its longer depth axis. Both grips rise 5.87 units. */
static inline void dm1_modern_shield_size(int icon,float *width,float *height)
{
    if(icon>=105&&icon<=107){
        *height=*width*(5.87f/57.02f);
        *width*=63.70f/57.02f;
    }else{
        *height=*width*(5.87f/70.02f);
    }
}
/* Bob G583 chain width and raised setting depth. */
#define DM1_MODERN_HALTER_HEIGHT_RATIO (3.58f/41.64f)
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
const DM1ModernItemImport *dm1_modern_item_pose(const struct Dm1ModernPrimitive *p);
const DM1ModernItemImport *dm1_modern_item_drawn_pose(const struct Dm1ModernPrimitive *p);
/* Returns 0 when the C2500 receipt does not match the reviewed graphic. */
int dm1_modern_fit_floor_weapon(struct Dm1ModernPrimitive *p,unsigned graphic,
    int zone,int width,int height,int mirrored);
int dm1_modern_fit_floor_scan(struct Dm1ModernPrimitive *p,unsigned graphic,
    int zone,int width,int height,int mirrored);
/* The scanned model of a floor graphic. CSB draws the same graphics, so a row
 * with the same type and graphic serves a subtype without its own row. x and
 * z are pixels of the graphic. Multiply y by *yScale for pixels. */
const DM1ModernItemImport *dm1_modern_floor_graphic_import(unsigned type,
    unsigned subtype,unsigned graphic,float *yScale);
/* Floor scans are flattened to fit their picture from 55 degrees above. For
 * chest, cheese, ore and boulder this gives the factors for rise and depth that
 * restore the solid shape, for cameras closer to the floor. */
int dm1_modern_scan_solid(unsigned graphic,float shape[2]);
/* The green snake that CSB draws for G550, which is DM1's Conduit. */
const DM1ModernItemImport *dm1_modern_serpent_staff_import(float *yScale);
/* The other reviewed models of floor graphics, with DM1's wear. Multiply x
 * and z by scale[0] and y by scale[1] for pixels of the graphic. */
const DM1ModernItemImport *dm1_modern_floor_authored_import(unsigned type,
    unsigned subtype,unsigned graphic,float scale[2]);
float dm1_modern_wood_grain(const float q[3]);
float dm1_modern_cloth_grain(const float q[3]);
/* Colours of the floor graphic for a scanned garment. Others stay as made. */
void dm1_modern_fabric_finish(unsigned graphic,const DM1ModernCreatureMesh *mesh,
    DM1ModernCreatureSurface *surfaces);
int dm1_modern_leg_plate_icon(unsigned subtype);
void dm1_modern_fit_floor_leg_plate(struct Dm1ModernPrimitive *p);
int dm1_modern_fit_floor_greaves(struct Dm1ModernPrimitive *p);
/* Armour identity whose folded model fits the same floor graphic. */
unsigned dm1_modern_folded_twin(int graphic,unsigned subtype);
/* Bind only after verifying the live Thing, graphic and mesh catalog entry. */
void dm1_modern_bind_floor_mesh(struct Dm1ModernPrimitive *p,
    const struct M11_Dm1FloorItemHostPresentationReceipt *item,
    unsigned type,unsigned subtype,int direction);
/* Apply the active PC34 dungeon palette to a bound floor mesh. */
void dm1_modern_apply_floor_palette(struct Dm1ModernPrimitive *p,
    const struct M11_Dm1FloorItemHostPresentationReceipt *item,int level);
#endif
