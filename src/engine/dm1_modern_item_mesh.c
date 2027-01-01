#include "dm1_modern_item_mesh.h"
#include "dm1_modern_scene.h"
#include <math.h>
int dm1_modern_item_import_valid(const DM1ModernItemImport *a)
{
    if(!a||!a->rest||!a->materials||!a->surfaces||!a->corners||
       !a->materialCount||a->materialCount>DM1_MODERN_CREATURE_MATERIALS||
       !a->surfaceCount||a->surfaceCount>65535u)return 0;
    const DM1ModernCreatureMesh *m=a->rest;
    if(!m->vertexCount||m->vertexCount>DM1_MODERN_CREATURE_MAX_VERTICES||
       !m->indexCount||m->indexCount>DM1_MODERN_CREATURE_MAX_INDICES||
       m->indexCount%3u)return 0;
    for(unsigned i=0;i<a->materialCount;i++){
        const DM1ModernCreatureMaterial *mat=&a->materials[i];
        if(!isfinite(mat->roughness)||!isfinite(mat->metallic))return 0;
        for(int c=0;c<3;c++)
            if(!isfinite(mat->baseColor[c])||!isfinite(mat->emissive[c]))return 0;
    }
    for(unsigned i=0;i<m->vertexCount;i++){
        const DM1ModernCreatureVertex *v=&m->vertices[i];
        if(v->material>=a->materialCount||!isfinite(v->x)||!isfinite(v->y)||
           !isfinite(v->z)||!isfinite(v->nx)||!isfinite(v->ny)||!isfinite(v->nz)||
           !isfinite(v->roughness))return 0;
    }
    for(unsigned i=0;i<m->indexCount;i++){
        if(m->indices[i]>=m->vertexCount||a->corners[i]>=a->surfaceCount)return 0;
        const DM1ModernCreatureSurface *s=&a->surfaces[a->corners[i]];
        if(!isfinite(s->u)||!isfinite(s->v)||!isfinite(s->roughness)||
           !isfinite(s->metallic)||!isfinite(s->baseColor[0])||
           !isfinite(s->baseColor[1])||!isfinite(s->baseColor[2]))return 0;
    }
    return 1;
}

const DM1ModernItemImport *dm1_modern_item_import_checked(unsigned type,unsigned subtype)
{
    /* Render-thread cache. Catalog data is immutable and validation scans
     * every index and surface, so perform it once per identity. */
    static const DM1ModernItemImport *entries[11][58];
    static unsigned char checked[11][58];
    if(type<5u||type>10u||subtype>=58u)return 0;
    if(!checked[type][subtype]){
        const DM1ModernItemImport *asset=dm1_modern_item_import(type,subtype);
        entries[type][subtype]=dm1_modern_item_import_valid(asset)?asset:0;
        checked[type][subtype]=1u;
    }
    return entries[type][subtype];
}

const DM1ModernItemImport *dm1_modern_key_import_checked(unsigned subtype);
const DM1ModernItemImport *dm1_modern_floor_box_import(unsigned subtype);
const DM1ModernItemImport *dm1_modern_wall_ring_import(void);
const DM1ModernItemImport *dm1_modern_pendant_import(unsigned icon);
const DM1ModernItemImport *dm1_modern_moonstone_import(int icon);
const DM1ModernItemImport *dm1_modern_dawn_mirror_import(int icon);
const DM1ModernItemImport *dm1_modern_floor_rope_import(void);
const DM1ModernItemImport *dm1_modern_magnifier_import(void);
const DM1ModernItemImport *dm1_modern_leg_plate_import(void);
const DM1ModernItemImport *dm1_modern_floor_mail_import(unsigned subtype);
const DM1ModernItemImport *dm1_modern_elven_garment_import(void);
const DM1ModernItemImport *dm1_modern_blue_garment_import(void);
const DM1ModernItemImport *dm1_modern_robe_skirt_import(void);
const DM1ModernItemImport *dm1_modern_silk_shirt_import(void);
const DM1ModernItemImport *dm1_modern_leather_pants_import(void);
const DM1ModernItemImport *dm1_modern_floor_sandals_import(void);
const DM1ModernItemImport *dm1_modern_floor_greaves_import(unsigned subtype);

int dm1_modern_leg_plate_icon(unsigned subtype)
{
    return subtype==40?93:subtype==45?94:subtype==50?95:subtype==55?142:-1;
}

/* DUNGEON.C G0237 gives several garments one floor graphic. The display
 * models hang upright, so on the floor use the folded model that was made for
 * the same graphic: G522 for the Leather Jerkin, G523 for the Robe and Fine
 * Robe, and G518 for the mail shirts and Flamebain. */
unsigned dm1_modern_folded_twin(int graphic,unsigned subtype)
{
    if(graphic==522&&subtype==16u)return 1u;
    if(graphic==523&&(subtype==5u||subtype==7u))return 6u;
    if(graphic==518&&(subtype==32u||subtype==54u))return 33u;
    if(graphic==518&&subtype==34u)return 35u;
    return subtype;
}

void dm1_modern_fit_floor_leg_plate(Dm1ModernPrimitive *p)
{
    /* DUNVIEW.C F0115:4929, C2500. G521 has 53 visible columns.
     * Fit the steel span first, then compress the raised knee to
     * fit the D1C projection. The lip closest to the camera projects
     * below the centre, so fit the lowest projected point of the pair. */
    const float height=18.85f;
    float scale=p->width*53.0f/(55.0f*46.110682f),lift=0;
    const DM1ModernItemImport *asset=dm1_modern_leg_plate_import();
    if(asset && p->sprite.height>0){
        float slope=(p->sourceMaskY+p->sprite.height-101)*tanf(0.55f)/112.0f;
        const DM1ModernCreatureMesh *m=asset->rest;
        for(unsigned i=0;i<m->vertexCount;i++){
            const DM1ModernCreatureVertex *v=m->vertices+i;
            lift=fmaxf(lift,v->z*slope-v->y*height/1.8f);
        }
    }
    p->width=56.079052f*scale;
    p->y+=0.5f*(height*scale-p->height)+lift*scale;
    p->previousY=p->y;
    p->height=height*scale;
}

const DM1ModernItemImport *dm1_modern_floor_item_import_checked(unsigned type,unsigned subtype)
{
    if(type==THING_TYPE_WEAPON)return dm1_modern_floor_weapon_import(subtype);
    if(type==THING_TYPE_ARMOUR&&dm1_modern_floor_mail_icon(subtype)>=0)
        return dm1_modern_floor_mail_import(subtype);
    if(type==THING_TYPE_ARMOUR&&dm1_modern_blue_garment_icon(subtype)>=0)
        return dm1_modern_blue_garment_import();
    if(type==THING_TYPE_ARMOUR&&dm1_modern_folded_robe_icon(subtype)>=0)
        return dm1_modern_robe_skirt_import();
    if(type==THING_TYPE_ARMOUR&&subtype==10u)return dm1_modern_silk_shirt_import();
    if(type==THING_TYPE_ARMOUR&&dm1_modern_folded_hide_icon(subtype)>=0)
        return dm1_modern_leather_pants_import();
    if(type==THING_TYPE_ARMOUR&&subtype==3u)return dm1_modern_floor_sandals_import();
    if(type==THING_TYPE_ARMOUR&&dm1_modern_elven_garment_icon(subtype)>=0)
        return dm1_modern_elven_garment_import();
    if(type==THING_TYPE_ARMOUR&&dm1_modern_leg_plate_icon(subtype)>=0)
        return dm1_modern_leg_plate_import();
    if(type==THING_TYPE_ARMOUR&&subtype==41)
        return dm1_modern_floor_greaves_import(subtype);
    if(type==THING_TYPE_JUNK&&subtype>=26&&subtype<=28)return dm1_modern_floor_gem(subtype);
    /* G514 uses the same chain and pendant for all four necklace rows. */
    if(type==THING_TYPE_JUNK&&(subtype==37||subtype==38))
        return dm1_modern_item_import_checked(type,2);
    if(type==THING_TYPE_JUNK&&(subtype==42||subtype==43))return dm1_modern_floor_box_import(subtype);
    if(type==THING_TYPE_JUNK&&(subtype==40||subtype==41))return dm1_modern_pendant_import(0);
    if(type==THING_TYPE_JUNK&&subtype==39)return dm1_modern_moonstone_import(0);
    if(type==THING_TYPE_JUNK&&subtype==44)return dm1_modern_dawn_mirror_import(0);
    if(type==THING_TYPE_JUNK&&subtype==45)return dm1_modern_floor_rope_import();
    /* DUNGEON.C G0237:255,259. Zokathra shares G573 only on the floor.
     * Its white and yellow F0033 icon 197 must retain its own artwork. */
    if(type==THING_TYPE_JUNK&&subtype==51)return dm1_modern_item_import_checked(type,47);
    if(type==THING_TYPE_JUNK&&dm1_modern_floor_find_icon(subtype)>=0)
        return dm1_modern_bob_find(subtype);
    if(type==THING_TYPE_JUNK&&subtype==50)return dm1_modern_magnifier_import();
    if(type==THING_TYPE_JUNK&&subtype>=9&&subtype<=24)
        return dm1_modern_key_import_checked(subtype);
    return dm1_modern_item_import_checked(type,subtype);
}

const DM1ModernItemImport *dm1_modern_item_pose(const Dm1ModernPrimitive *p)
{
    if(p->sourceWallRing)
        return p->materialId==12&&p->sourceVisibility.rgba8?dm1_modern_wall_ring_import():NULL;
    if(p->sourceItemFlight)
        return p->sourceItemType==THING_TYPE_WEAPON?
            dm1_modern_flight_import(p->sourceItemSubtype,p->sourceItemFlight):NULL;
    if(p->sourceItemGreavesFloor)
        return p->sourceItemType==THING_TYPE_ARMOUR?dm1_modern_floor_greaves_import(p->sourceItemSubtype):NULL;
    if(p->sourceItemDisplayTilt==DM1_MODERN_SCAN_FLOOR_TILT)
        return dm1_modern_floor_scan_import(p->sourceItemType,p->sourceItemSubtype);
    /* Icons 122-124, 129-134 and 136 keep their original tilted display models. */
    if(p->sourceItemType==THING_TYPE_JUNK&&p->sourceItemDisplayTilt&&
       ((p->sourceItemSubtype>=26&&p->sourceItemSubtype<=28)||
        (p->sourceItemSubtype>=39&&p->sourceItemSubtype<=45)))
        return dm1_modern_item_import_checked(THING_TYPE_JUNK,p->sourceItemSubtype);
    /* Only the verified G554 floor pose includes the loose ties. */
    if(p->sourceItemType==THING_TYPE_ARMOUR&&p->sourceItemSubtype==3&&
       p->sourceItemDisplayTilt!=DM1_MODERN_SANDAL_FLOOR_TILT)
        return dm1_modern_item_import_checked(THING_TYPE_ARMOUR,3);
    /* Unverified G555 floor receipts disable the Foot Plate mesh. */
    if(p->sourceItemType==THING_TYPE_ARMOUR&&p->sourceItemSubtype==41)
        return p->sourceItemMesh?dm1_modern_item_import_checked(THING_TYPE_ARMOUR,41):NULL;
    return dm1_modern_floor_item_import_checked(p->sourceItemType,p->sourceItemSubtype);
}

/* The fits use the authored geometry. Only the renderers draw the worn
 * copy, which keeps its extent. */
const DM1ModernItemImport *dm1_modern_item_drawn_pose(const Dm1ModernPrimitive *p)
{
    const DM1ModernItemImport *asset=dm1_modern_item_pose(p);
    if(!asset||p->sourceWallRing||p->sourceItemFlight||
       p->sourceItemDisplayTilt==DM1_MODERN_SCAN_FLOOR_TILT)return asset;
    int floor=p->sourceItemGreavesFloor||(p->sourceItemType==THING_TYPE_JUNK&&
        asset!=dm1_modern_item_import_checked(p->sourceItemType,p->sourceItemSubtype));
    return dm1_modern_worn_item(p->sourceItemType,p->sourceItemSubtype,floor,asset);
}
