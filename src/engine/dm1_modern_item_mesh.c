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
const DM1ModernItemImport *dm1_modern_blue_box_import(void);
const DM1ModernItemImport *dm1_modern_wall_ring_import(void);
const DM1ModernItemImport *dm1_modern_rabbit_foot_import(void);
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
    return subtype==40?93:subtype==45?94:subtype==50?95:-1;
}

void dm1_modern_fit_floor_leg_plate(Dm1ModernPrimitive *p)
{
    /* G521 has 53 visible columns. Fit the 46.11-unit steel span before
     * converting to the circular XZ bound. Compress the raised knee to
     * fit the D1C projection and keep the bottom of the receipt fixed. */
    float scale=p->width*53.0f/(55.0f*46.11068f);
    p->width=55.686387f*scale;
    p->y+=0.5f*(16.6f*scale-p->height);
    p->previousY=p->y;
    p->height=16.6f*scale;
}

const DM1ModernItemImport *dm1_modern_floor_item_import_checked(unsigned type,unsigned subtype)
{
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
    /* G514 uses the same chain and pendant for all four necklace rows. */
    if(type==THING_TYPE_JUNK&&(subtype==37||subtype==38))
        return dm1_modern_item_import_checked(type,2);
    if(type==THING_TYPE_JUNK&&subtype==42)return dm1_modern_blue_box_import();
    if(type==THING_TYPE_JUNK&&subtype==46)return dm1_modern_rabbit_foot_import();
    if(type==THING_TYPE_JUNK&&subtype==50)return dm1_modern_magnifier_import();
    if(type==THING_TYPE_JUNK&&subtype>=9&&subtype<=24)
        return dm1_modern_key_import_checked(subtype);
    return dm1_modern_item_import_checked(type,subtype);
}

const DM1ModernItemImport *dm1_modern_item_pose(const Dm1ModernPrimitive *p)
{
    if(p->sourceWallRing)
        return p->materialId==12&&p->sourceVisibility.rgba8?dm1_modern_wall_ring_import():NULL;
    if(p->sourceItemGreavesFloor)
        return p->sourceItemType==THING_TYPE_ARMOUR?dm1_modern_floor_greaves_import(p->sourceItemSubtype):NULL;
    /* Only the verified G554 floor pose uses the splayed pair. */
    if(p->sourceItemType==THING_TYPE_ARMOUR&&p->sourceItemSubtype==3&&
       p->sourceItemDisplayTilt!=DM1_MODERN_SANDAL_FLOOR_TILT)
        return dm1_modern_item_import_checked(THING_TYPE_ARMOUR,3);
    /* Foot Plate has no parallel inventory model to fall back to. */
    if(p->sourceItemType==THING_TYPE_ARMOUR&&p->sourceItemSubtype==41)return NULL;
    return dm1_modern_floor_item_import_checked(p->sourceItemType,p->sourceItemSubtype);
}
