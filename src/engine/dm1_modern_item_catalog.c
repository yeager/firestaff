#include "dm1_modern_item_mesh.h"
#include "dm1_tripo_item_9_00.h"
#include "dm1_modern_red_potion.h"
#include "dm1_modern_food.h"
#include "dm1_modern_scroll.h"
#include "dm1_modern_gems.h"
#include "csb_v22_shared_potion.h"
#include "csb_v22_shared_gem.h"
#include <math.h>
#include <stdlib.h>

/* Shared CSB body with DM1-specific surface detailing. */
const DM1ModernItemImport *dm1_modern_waterskin_import(void);
const DM1ModernItemImport *dm1_modern_coin_import(unsigned variant);
const DM1ModernItemImport *dm1_modern_compass_import(void);
const DM1ModernItemImport *dm1_modern_boulder_import(void);
const DM1ModernItemImport *dm1_modern_pendant_import(unsigned icon);
const DM1ModernItemImport *dm1_modern_moonstone_import(int icon);
const DM1ModernItemImport *dm1_modern_dawn_mirror_import(int icon);
const DM1ModernItemImport *dm1_modern_corbamite_import(void);
const DM1ModernItemImport *dm1_modern_jeweled_crown_import(void);
const DM1ModernItemImport *dm1_modern_golden_halter_import(void);
const DM1ModernItemImport *dm1_modern_rope_import(void);
const DM1ModernItemImport *dm1_modern_box_import(void);
const DM1ModernItemImport *dm1_modern_blue_box_display_import(void);
const DM1ModernItemImport *dm1_modern_amulet_import(void);
const DM1ModernItemImport *dm1_modern_boots_import(unsigned subtype);
const DM1ModernItemImport *dm1_modern_helmet_import(int closed);
const DM1ModernItemImport *dm1_modern_shield_import(int roundShield);
const DM1ModernItemImport *dm1_modern_leather_jerkin_import(void);
const DM1ModernItemImport *dm1_modern_plate_cuirass_import(unsigned subtype);
const DM1ModernItemImport *dm1_modern_plate_greaves_import(unsigned subtype);
const DM1ModernItemImport *dm1_modern_woven_robe_import(unsigned subtype);
const DM1ModernItemImport *dm1_modern_mail_aketon_import(unsigned subtype);

/* ReDMCSB DUNGEON.C G0237:89-98,103 and DUNVIEW.C G0209:1426,1504.
 * Both editions use one long-neck silhouette for the liquid and empty
 * flasks. Fit the shared mesh to the PC34 shoulder at row 9 and rim at
 * row 3. Coordinates are measured from the base, in tenths of a unit. */
static float flask_height(int ring)
{
    if(ring<=15)return ring*(0.9f/15.0f);
    if(ring<=19)return 0.9f+(ring-15)*0.15f;
    return 1.5f+(ring-19)*0.1f;
}

static const DM1ModernItemImport *long_flask(int empty)
{
    enum { SIDES=32, BANDS=22, COUNT=BANDS*SIDES*6, POINTS=BANDS*SIDES*2 };
    _Static_assert(POINTS<=DM1_MODERN_CREATURE_MAX_VERTICES &&
                   COUNT<=DM1_MODERN_CREATURE_MAX_INDICES,"Flask exceeds mesh capacity");
    /* G501 has blue liquid and G579 has grey glass. Both show a
     * brown plug above a bright lip and a pale, reflective neck. */
    static const DM1ModernCreatureMaterial finishes[2][4]={
        {{{0.012f,0.048f,0.89f},0.16f,0.02f,{0}},
         {{0.31f,0.089f,0.018f},0.72f,0.0f,{0}},
         {{0.37f,0.46f,0.51f},0.13f,0.08f,{0}},
         {{0.68f,0.74f,0.76f},0.19f,0.14f,{0}}},
        {{{0.21f,0.25f,0.29f},0.13f,0.08f,{0}},
         {{0.31f,0.089f,0.018f},0.72f,0.0f,{0}},
         {{0.37f,0.46f,0.51f},0.13f,0.08f,{0}},
         {{0.68f,0.74f,0.76f},0.19f,0.14f,{0}}}
    };
    static DM1ModernCreatureMesh mesh;
    static DM1ModernCreatureSurface surfaces[2][POINTS];
    static const DM1ModernItemImport variants[]={
        {&mesh,finishes[0],surfaces[0],mesh.indices,4,POINTS},
        {&mesh,finishes[1],surfaces[1],mesh.indices,4,POINTS}
    };
    /* The item catalog is owned by the render thread. Build once,
     * retaining only the indexed mesh and two sets of surface colors. */
    if(mesh.vertexCount)return &variants[empty];
    int count=0;
    float *raw=malloc(COUNT*8*sizeof(*raw));
    if(!raw || !csb_v22_shared_potion_build(raw,COUNT*8,&count) || count!=COUNT){
        free(raw);
        return NULL;
    }
    /* The shared builder uses 0.9/82 world units per native pixel.
     * Its terminal ring must reach the top of an 18-pixel flask. */
    const float scale=0.1f/(0.9f/82.0f);
    if(fabsf(raw[(COUNT-1)*8+1]*scale-1.8f)>0.0001f){
        free(raw);
        return NULL;
    }
    for(int band=0;band<BANDS;band++)for(int side=0;side<SIDES;side++){
        int i=band*SIDES+side;
        unsigned material=band>=20?1u:band>=19?3u:band>=15?2u:0u;
        /* The shared builder emits two triangles per strip cell.
         * Corners 0 and 4 are the lower and upper points at this angle.
         * Keep rings separate across the material boundaries. */
        for(int top=0;top<=1;top++){
            const float *v=raw+(6*i+4*top)*8;
            int ring=band+top,lo=ring?ring-1:ring,hi=ring<BANDS?ring+1:ring;
            float ny=v[6]*((hi-lo)*(1.8f/BANDS))/(flask_height(hi)-flask_height(lo));
            float inv=1.0f/sqrtf(v[5]*v[5]+ny*ny+v[7]*v[7]);
            unsigned j=2*i+top;
            mesh.vertices[j]=(DM1ModernCreatureVertex){
                v[0]*scale,flask_height(ring),v[2]*scale,v[5]*inv,ny*inv,v[7]*inv,
                v[3],v[4],finishes[0][material].roughness,(uint8_t)material};
            for(int variant=0;variant<2;variant++){
                const DM1ModernCreatureMaterial *m=&finishes[variant][material];
                surfaces[variant][j]=(DM1ModernCreatureSurface){
                    v[3],v[4],m->roughness,m->metallic,
                    {m->baseColor[0],m->baseColor[1],m->baseColor[2]},
                    {v[5]*inv,ny*inv,v[7]*inv}};
            }
        }
        /* Preserve the source winding, dropping the collapsed cap triangles. */
        int a=2*i,b=2*(band*SIDES+(side+1)%SIDES);
        if(band>0){
            mesh.indices[mesh.indexCount++]=a;
            mesh.indices[mesh.indexCount++]=b+1;
            mesh.indices[mesh.indexCount++]=b;
        }
        if(band<BANDS-1){
            mesh.indices[mesh.indexCount++]=a;
            mesh.indices[mesh.indexCount++]=a+1;
            mesh.indices[mesh.indexCount++]=b+1;
        }
    }
    free(raw);
    mesh.vertexCount=POINTS;
    return &variants[empty];
}

/* The G514 amulet bezel holds this compact cut in DM1 and CSB. */
const DM1ModernItemImport *dm1_modern_bezel_gem(void)
{
    return &dm1_gem_26_import;
}

/* G502, G559 and G560 on the floor. ReDMCSB DUNGEON.C G0237:234-236 and
 * DUNVIEW.C G0209:1427,1484-1485 give both games the same 11 by 8 image,
 * so reuse the CSB cut. It is separate from the G046 inventory gems. */
const DM1ModernItemImport *dm1_modern_floor_gem(unsigned subtype)
{
    enum { CORNERS=336*3 };
    _Static_assert(CORNERS<=DM1_MODERN_CREATURE_MAX_VERTICES &&
                   CORNERS<=DM1_MODERN_CREATURE_MAX_INDICES,"Gem exceeds mesh capacity");
    static const DM1ModernCreatureMaterial base={{1,1,1},0.16f,0,{0}};
    /* Body, reflection, lower facets and bottom edge in linear light.
     * The scene casts its own shadow, so the bottom edge keeps a dark
     * tone of the stone in place of the grey source shadow. */
    static const float pigment[3][4][3]={
        {{0.004f,0.62f,0.70f},{0.88f,0.97f,1},{0.001f,0.010f,0.78f},{0.001f,0.007f,0.17f}},
        {{0.90f,0.016f,0.002f},{1,0.80f,0.04f},{0.29f,0.055f,0.002f},{0.10f,0.010f,0.001f}},
        {{0.004f,0.68f,0.010f},{0.90f,1,0.90f},{0.002f,0.24f,0.005f},{0.001f,0.060f,0.002f}}
    };
    static const float roughness[4]={0.16f,0.11f,0.18f,0.22f};
    static DM1ModernCreatureMesh mesh;
    static DM1ModernCreatureSurface surfaces[3][CORNERS];
    static const DM1ModernItemImport variants[]={
        {&mesh,&base,surfaces[0],mesh.indices,1,CORNERS},
        {&mesh,&base,surfaces[1],mesh.indices,1,CORNERS},
        {&mesh,&base,surfaces[2],mesh.indices,1,CORNERS}
    };
    if(subtype<26||subtype>28)return NULL;
    if(mesh.vertexCount)return variants+subtype-26;
    int count=0;
    float *raw=malloc(CORNERS*8*sizeof(*raw));
    if(!raw||!csb_v22_shared_gem_build(26,raw,CORNERS*8,&count)||count!=CORNERS){
        free(raw);
        return NULL;
    }
    /* The builder uses 0.9/82 world units per native pixel. Fit the eight
     * source rows to the common 1.8 height and centre the outline. */
    const float pixel=82.0f/0.9f,sy=1.8f/8.0f;
    for(unsigned i=0;i<CORNERS;i++){
        const float *v=raw+8*i;
        unsigned band=(unsigned)(v[3]*4.0f);
        float ny=v[6]/sy,len=sqrtf(v[5]*v[5]+ny*ny+v[7]*v[7]);
        if(band>3||!(len>0)||!isfinite(len)){
            free(raw);
            return NULL;
        }
        mesh.vertices[i]=(DM1ModernCreatureVertex){
            v[0]*pixel-0.085f,v[1]*pixel*sy,v[2]*pixel,
            v[5]/len,ny/len,v[7]/len,0,0,roughness[band],0};
        mesh.indices[i]=(uint16_t)i;
        for(unsigned j=0;j<3;j++){
            const float *c=pigment[j][band];
            surfaces[j][i]=(DM1ModernCreatureSurface){0,0,roughness[band],0,
                {c[0],c[1],c[2]},{v[5]/len,ny/len,v[7]/len}};
        }
    }
    free(raw);
    mesh.indexCount=CORNERS;
    mesh.vertexCount=CORNERS;
    return variants+subtype-26;
}

/* Reviewed static imports are keyed by PC34 Thing type and subtype.
 * The chest uses a reviewed Tripo export. The round flasks follow G566/G567.
 * Other identities retain their authenticated source sprites. */
const DM1ModernItemImport *dm1_modern_item_import(unsigned type,unsigned subtype)
{
    /* DUNGEON.C G0237 row 0 and DUNVIEW.C G0209 select G500. */
    if(type==THING_TYPE_SCROLL&&subtype==0u)return &dm1_scroll_import;
    /* DUNGEON.C G0237 rows 2–7 and 18–21 select G566 and G567. */
    if(type==THING_TYPE_POTION&&subtype<=5u)return &dm1_green_potion_import;
    if(type==THING_TYPE_POTION&&subtype>=16u&&subtype<=19u)return &dm1_red_potion_import;
    if(type==THING_TYPE_POTION&&((subtype>=6u&&subtype<=15u)||subtype==20u))
        return long_flask(subtype==20u);
    if(type==THING_TYPE_CONTAINER&&subtype==0u)return &dm1_tripo_item_9_00_import;
    if(type==THING_TYPE_ARMOUR&&(subtype==5u||subtype==7u))
        return dm1_modern_woven_robe_import(subtype);
    if(type==THING_TYPE_ARMOUR&&(subtype==32u||subtype==34u))
        return dm1_modern_mail_aketon_import(subtype);
    if(type==THING_TYPE_ARMOUR&&(subtype==41u||subtype==46u||subtype==51u))
        return dm1_modern_plate_greaves_import(subtype);
    if(type==THING_TYPE_ARMOUR&&(subtype==39u||subtype==44u||subtype==49u))
        return dm1_modern_plate_cuirass_import(subtype);
    if(type==THING_TYPE_ARMOUR&&subtype==16u)
        return dm1_modern_leather_jerkin_import();
    if(type==THING_TYPE_ARMOUR&&subtype==57u)return dm1_modern_golden_halter_import();
    if(type==THING_TYPE_ARMOUR&&(subtype==23u||subtype==24u))
        return dm1_modern_jeweled_crown_import();
    /* G508 is the common helmet aspect for these four C06 rows. */
    if(type==THING_TYPE_ARMOUR&&(subtype==25u||subtype==26u||
       subtype==27u||subtype==36u))return dm1_modern_helmet_import(0);
    if(type==THING_TYPE_ARMOUR&&dm1_modern_closed_helmet_icon(subtype)>=0)
        return dm1_modern_helmet_import(1);
    if(type==THING_TYPE_ARMOUR){
        int icon=dm1_modern_shield_icon(subtype);
        if(icon>=0)return dm1_modern_shield_import(icon<=107);
        return dm1_modern_boots_import(subtype);
    }
    /* PC34 gems C26..C28 and food C29..C36 have distinct source graphics. */
    if(type==THING_TYPE_JUNK){
        if(subtype==25u)return dm1_modern_boulder_import();
        if(subtype==40u||subtype==41u)return dm1_modern_pendant_import(subtype+83u);
        if(subtype==39u)return dm1_modern_moonstone_import(1);
        if(subtype==44u)return dm1_modern_dawn_mirror_import(1);
        if(subtype==46u)return dm1_modern_rabbit_foot_import();
        if(subtype==47u)return dm1_modern_corbamite_import();
        /* F0033 icon 139 and G574 both show the open black band,
         * white fittings and blue stone of the same Choker. */
        if(subtype==48u)return dm1_modern_bob_find(subtype);
        if(subtype==0u)return dm1_modern_compass_import();
        if(subtype==45u)return dm1_modern_rope_import();
        if(subtype==42u)return dm1_modern_blue_box_display_import();
        if(subtype==43u)return dm1_modern_box_import();
        if(subtype==1u)return dm1_modern_waterskin_import();
        if(subtype==2u||subtype==3u)return dm1_modern_amulet_import();
        if(subtype>=6u&&subtype<=8u)
            return dm1_modern_coin_import(subtype==6u?0u:subtype==8u?1u:2u);
        switch(subtype){
        case 26: case 27: case 28: return dm1_modern_gem_icon(subtype);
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
