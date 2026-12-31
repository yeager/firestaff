/* DM1 floor weapons and scanned armour. ReDMCSB DUNGEON.C G0237:104-205
 * and DUNVIEW.C G0209:1423-1508 select G507-G581 through F0115. Each graphic
 * has a Tripo model reduced, shaded and fitted by
 * tools/import_dm1_weapon_glb.py. */
#include "dm1_modern_item_mesh.h"
#include "dm1_modern_scene.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

/* Full metal turns black where the scene has nothing to reflect, and the
 * baked albedo reads too dark beside the pale floor. */
#define SCAN_METAL 0.45f
#define SCAN_GAIN 1.35f

/* Positions are 1/256 native pixels. Colour holds the square root of the
 * linear value. Vertices from Gnnn_SOLID on are flames,
 * and their metalness holds the heat. */
typedef struct {
    int16_t position[3];
    int8_t normal[3];
    uint8_t color[3],roughness,metallic;
} WeaponVertex;
#include "dm1_modern_weapon_g510.inc"
#include "dm1_modern_weapon_g511.inc"
#include "dm1_modern_weapon_g512.inc"
#include "dm1_modern_weapon_g513.inc"
#include "dm1_modern_weapon_g515.inc"
#include "dm1_modern_weapon_g516.inc"
#include "dm1_modern_weapon_g520.inc"
#include "dm1_modern_weapon_g529.inc"
#include "dm1_modern_weapon_g530.inc"
#include "dm1_modern_weapon_g531.inc"
#include "dm1_modern_weapon_g532.inc"
#include "dm1_modern_weapon_g534.inc"
#include "dm1_modern_weapon_g536.inc"
#include "dm1_modern_weapon_g537.inc"
#include "dm1_modern_weapon_g538.inc"
#include "dm1_modern_weapon_g541.inc"
#include "dm1_modern_weapon_g542.inc"
#include "dm1_modern_weapon_g543.inc"
#include "dm1_modern_weapon_g544.inc"
#include "dm1_modern_weapon_g545.inc"
#include "dm1_modern_weapon_g546.inc"
#include "dm1_modern_weapon_g547.inc"
#include "dm1_modern_weapon_g548.inc"
#include "dm1_modern_weapon_g549.inc"
#include "dm1_modern_weapon_g550.inc"
#include "dm1_modern_weapon_g564.inc"
#include "dm1_modern_weapon_g581.inc"
#include "dm1_modern_armour_g507.inc"
#include "dm1_modern_armour_g519.inc"
#include "dm1_modern_armour_g528.inc"
#include "dm1_modern_armour_g551.inc"
#include "dm1_modern_armour_g556.inc"
#include "dm1_modern_armour_g518.inc"
#include "dm1_modern_armour_g580.inc"
#include "dm1_modern_junk_g504.inc"
#include "dm1_modern_junk_g505.inc"
#include "dm1_modern_junk_g524.inc"
#include "dm1_modern_junk_g526.inc"
#include "dm1_modern_junk_g527.inc"
#include "dm1_modern_scroll_g500.inc"
#include "dm1_modern_potion_g501.inc"
#include "dm1_modern_potion_g566.inc"
#include "dm1_modern_potion_g567.inc"
#include "dm1_modern_potion_g579.inc"
#include "dm1_modern_armour_g506.inc"
#include "dm1_modern_armour_g508.inc"
#include "dm1_modern_armour_g509.inc"
#include "dm1_modern_armour_g553.inc"
#include "dm1_modern_armour_g521.inc"
#include "dm1_modern_armour_g522.inc"
#include "dm1_modern_armour_g523.inc"
#include "dm1_modern_armour_g552.inc"
#include "dm1_modern_armour_g554.inc"
#include "dm1_modern_armour_g555.inc"
#include "dm1_modern_armour_g568.inc"
#include "dm1_modern_armour_g583.inc"
#include "dm1_modern_junk_g540.inc"
#include "dm1_modern_junk_g578.inc"
#include "dm1_modern_junk_g562.inc"
#include "dm1_modern_junk_g563.inc"
#include "dm1_modern_junk_g571.inc"
#include "dm1_modern_junk_g573.inc"
#include "dm1_modern_junk_g570.inc"
#include "dm1_modern_junk_g569.inc"
#include "dm1_modern_junk_g565.inc"

typedef struct {
    unsigned graphic,width,height;
    const WeaponVertex *vertices;
    const uint16_t *indices;
    unsigned vertexCount,indexCount,solid;
} WeaponScan;
#define SCAN(g,w,h) {g,w,h,G##g##_vertices,G##g##_indices, \
    sizeof(G##g##_vertices)/sizeof(G##g##_vertices[0]), \
    sizeof(G##g##_indices)/sizeof(G##g##_indices[0]),G##g##_SOLID}
static const WeaponScan weapon_scans[]={
    SCAN(510,64,4),SCAN(511,72,8),SCAN(512,64,17),SCAN(513,80,17),
    SCAN(515,46,5),SCAN(516,26,9),SCAN(520,64,14),SCAN(529,73,9),
    SCAN(530,22,3),SCAN(531,49,4),SCAN(532,77,16),SCAN(534,61,7),
    SCAN(536,24,8),SCAN(537,6,3),SCAN(538,71,9),SCAN(541,80,15),
    SCAN(542,64,10),SCAN(543,63,19),SCAN(544,73,25),SCAN(545,47,7),
    SCAN(546,13,7),SCAN(547,32,5),SCAN(548,15,9),SCAN(549,60,11),
    SCAN(550,64,14),SCAN(564,32,14),SCAN(581,73,13)
};
/* G0237 armour and junk rows. The plain, Lyte and Darc torso plates share
 * G519 and keep the finishes of their F0033 icons 77, 78 and 79. The G518 rows are
 * the folded twins of all mail and hosen on the floor. */
typedef struct { unsigned type,subtype; WeaponScan scan; float gain; } FloorScan;
static const FloorScan floor_scans[]={
    {THING_TYPE_ARMOUR,4,SCAN(507,74,24),1.0f},{THING_TYPE_ARMOUR,15,SCAN(556,48,25),1.0f},
    {THING_TYPE_ARMOUR,18,SCAN(528,74,24),1.0f},{THING_TYPE_ARMOUR,38,SCAN(551,34,20),1.0f},
    {THING_TYPE_ARMOUR,43,SCAN(551,34,20),1.0f},{THING_TYPE_ARMOUR,48,SCAN(551,34,20),1.0f},
    {THING_TYPE_ARMOUR,53,SCAN(551,34,20),1.0f},{THING_TYPE_ARMOUR,39,SCAN(519,59,25),1.0f},
    {THING_TYPE_ARMOUR,44,SCAN(519,59,25),1.45f},{THING_TYPE_ARMOUR,49,SCAN(519,59,25),0.42f},
    {THING_TYPE_ARMOUR,33,SCAN(518,59,21),1.0f},{THING_TYPE_ARMOUR,35,SCAN(518,59,21),1.2f},
    {THING_TYPE_ARMOUR,37,SCAN(518,59,21),1.0f},{THING_TYPE_ARMOUR,56,SCAN(580,48,28),1.0f},
    {THING_TYPE_JUNK,1,SCAN(505,40,13),1.0f},{THING_TYPE_JUNK,29,SCAN(526,19,13),1.0f},
    {THING_TYPE_JUNK,30,SCAN(527,27,10),1.0f},{THING_TYPE_JUNK,31,SCAN(524,27,16),1.0f},
    {THING_TYPE_JUNK,35,SCAN(504,32,11),1.0f},
    {THING_TYPE_SCROLL,0,SCAN(500,39,8),1.0f},{THING_TYPE_POTION,6,SCAN(501,16,18),1.0f},
    {THING_TYPE_POTION,7,SCAN(501,16,18),1.0f},{THING_TYPE_POTION,8,SCAN(501,16,18),1.0f},
    {THING_TYPE_POTION,9,SCAN(501,16,18),1.0f},{THING_TYPE_POTION,10,SCAN(501,16,18),1.0f},
    {THING_TYPE_POTION,11,SCAN(501,16,18),1.0f},{THING_TYPE_POTION,12,SCAN(501,16,18),1.0f},
    {THING_TYPE_POTION,13,SCAN(501,16,18),1.0f},{THING_TYPE_POTION,14,SCAN(501,16,18),1.0f},
    {THING_TYPE_POTION,15,SCAN(501,16,18),1.0f},{THING_TYPE_POTION,0,SCAN(566,16,18),1.0f},
    {THING_TYPE_POTION,1,SCAN(566,16,18),1.0f},{THING_TYPE_POTION,2,SCAN(566,16,18),1.0f},
    {THING_TYPE_POTION,3,SCAN(566,16,18),1.0f},{THING_TYPE_POTION,4,SCAN(566,16,18),1.0f},
    {THING_TYPE_POTION,5,SCAN(566,16,18),1.0f},{THING_TYPE_POTION,16,SCAN(567,16,17),1.0f},
    {THING_TYPE_POTION,17,SCAN(567,16,17),1.0f},{THING_TYPE_POTION,18,SCAN(567,16,17),1.0f},
    {THING_TYPE_POTION,19,SCAN(567,16,17),1.0f},{THING_TYPE_POTION,20,SCAN(579,16,18),1.0f},
    {THING_TYPE_ARMOUR,13,SCAN(506,64,16),1.0f},{THING_TYPE_ARMOUR,14,SCAN(506,64,16),1.0f},
    {THING_TYPE_ARMOUR,25,SCAN(508,32,20),1.0f},{THING_TYPE_ARMOUR,26,SCAN(508,32,20),1.0f},
    {THING_TYPE_ARMOUR,27,SCAN(508,32,20),1.0f},{THING_TYPE_ARMOUR,36,SCAN(508,32,20),1.0f},
    {THING_TYPE_ARMOUR,30,SCAN(509,70,20),1.0f},{THING_TYPE_ARMOUR,42,SCAN(509,70,20),1.0f},
    {THING_TYPE_ARMOUR,47,SCAN(509,70,20),1.2f},{THING_TYPE_ARMOUR,52,SCAN(509,70,20),0.6f},
    {THING_TYPE_ARMOUR,28,SCAN(553,57,23),1.0f},{THING_TYPE_ARMOUR,29,SCAN(553,57,23),1.0f},
    {THING_TYPE_ARMOUR,31,SCAN(553,57,23),1.0f},{THING_TYPE_ARMOUR,40,SCAN(521,55,26),1.0f},
    {THING_TYPE_ARMOUR,45,SCAN(521,55,26),1.45f},{THING_TYPE_ARMOUR,50,SCAN(521,55,26),0.42f},
    {THING_TYPE_ARMOUR,55,SCAN(521,55,26),1.0f},{THING_TYPE_ARMOUR,0,SCAN(522,64,16),1.0f},
    {THING_TYPE_ARMOUR,1,SCAN(522,64,16),1.0f},{THING_TYPE_ARMOUR,2,SCAN(522,64,16),1.0f},
    {THING_TYPE_ARMOUR,16,SCAN(522,64,16),1.0f},{THING_TYPE_ARMOUR,17,SCAN(522,64,16),1.0f},
    {THING_TYPE_ARMOUR,5,SCAN(523,64,16),1.0f},{THING_TYPE_ARMOUR,6,SCAN(523,64,16),1.0f},
    {THING_TYPE_ARMOUR,7,SCAN(523,64,16),1.0f},{THING_TYPE_ARMOUR,8,SCAN(523,64,16),1.0f},
    {THING_TYPE_ARMOUR,10,SCAN(523,64,16),1.0f},{THING_TYPE_ARMOUR,11,SCAN(523,64,16),1.0f},
    {THING_TYPE_ARMOUR,21,SCAN(523,64,16),1.0f},{THING_TYPE_ARMOUR,22,SCAN(523,64,16),1.0f},
    {THING_TYPE_ARMOUR,23,SCAN(552,23,14),1.0f},{THING_TYPE_ARMOUR,24,SCAN(552,23,14),1.0f},
    {THING_TYPE_ARMOUR,3,SCAN(554,44,16),1.0f},{THING_TYPE_ARMOUR,41,SCAN(555,64,25),1.0f},
    {THING_TYPE_ARMOUR,46,SCAN(555,64,25),1.45f},{THING_TYPE_ARMOUR,51,SCAN(555,64,25),0.42f},
    {THING_TYPE_ARMOUR,9,SCAN(568,61,18),1.0f},{THING_TYPE_ARMOUR,12,SCAN(568,61,18),1.0f},
    {THING_TYPE_ARMOUR,19,SCAN(568,61,18),1.0f},{THING_TYPE_ARMOUR,20,SCAN(568,61,18),1.0f},
    {THING_TYPE_ARMOUR,57,SCAN(583,55,17),1.0f},{THING_TYPE_JUNK,5,SCAN(540,80,20),1.0f},
    {THING_TYPE_JUNK,52,SCAN(540,80,20),1.0f},{THING_TYPE_JUNK,42,SCAN(578,15,13),1.0f},
    {THING_TYPE_JUNK,43,SCAN(562,15,13),1.0f},{THING_TYPE_JUNK,44,SCAN(563,30,13),1.0f},
    {THING_TYPE_JUNK,45,SCAN(571,32,15),1.0f},{THING_TYPE_JUNK,47,SCAN(573,16,15),1.0f},
    {THING_TYPE_JUNK,51,SCAN(573,16,15),1.0f},{THING_TYPE_JUNK,33,SCAN(570,21,24),1.0f},
    {THING_TYPE_JUNK,34,SCAN(569,30,23),1.0f},{THING_TYPE_JUNK,36,SCAN(565,25,10),1.0f}
};
#undef SCAN
enum { FLOOR_SCANS=sizeof(floor_scans)/sizeof(floor_scans[0]) };
enum { WEAPONS=sizeof(weapon_scans)/sizeof(weapon_scans[0]) };

typedef struct {
    DM1ModernCreatureMesh *mesh;
    DM1ModernItemImport asset;
    float diameter,rise;
    unsigned char tried;
} WeaponModel;

unsigned dm1_modern_weapon_graphic(unsigned subtype)
{
    /* G0237 rows 23-68 through G0209 column one. */
    static const unsigned short graphics[46]={
        537,537,534,536,510,511,511,538,516,511,511,511,
        511,511,511,511,541,511,512,512,520,520,532,542,
        543,513,544,515,545,510,546,547,548,549,510,530,
        530,510,510,510,550,531,529,564,544,581
    };
    return subtype<46u?graphics[subtype]:0u;
}

static int weapon_index(unsigned subtype)
{
    unsigned graphic=dm1_modern_weapon_graphic(subtype);
    for(unsigned i=0;graphic&&i<WEAPONS;i++)
        if(weapon_scans[i].graphic==graphic)return (int)i;
    return -1;
}

static int unpack_scan(const WeaponScan *scan,float tone,WeaponModel *out)
{
    /* Heat 0 to 2 lights the flames around the complete Firestaff.
     * dm1_modern_item_glass draws the flask roles 0 and 2 as clear glass.
     * Role 1 is their opaque stopper. */
    enum { FINISHES=DM1_MODERN_CREATURE_MATERIALS, STOPPER=1, NECK=2 };
    static const DM1ModernCreatureMaterial plain[FINISHES]={
        {{1,1,1},0.6f,0,{0}},{{1,1,1},0.6f,0,{0}},{{1,1,1},0.6f,0,{0}},{{1,1,1},0.6f,0,{0}}
    },finishes[FINISHES]={
        {{1,1,1},0.6f,0,{0}},{{1,1,1},0.6f,0,{0.40f,0.030f,0.002f}},
        {{1,1,1},0.6f,0,{0.85f,0.190f,0.010f}},{{1,1,1},0.6f,0,{1.30f,0.620f,0.090f}}
    };
    DM1ModernCreatureMesh *mesh=calloc(1,sizeof(*mesh));
    DM1ModernCreatureSurface *surfaces=calloc(scan->vertexCount,sizeof(*surfaces));
    float radius=0,rise=0;
    if(!mesh||!surfaces||scan->vertexCount>DM1_MODERN_CREATURE_MAX_VERTICES||
       scan->indexCount>DM1_MODERN_CREATURE_MAX_INDICES)goto fail;
    for(unsigned i=0;i<scan->vertexCount;i++)
        rise=fmaxf(rise,scan->vertices[i].position[1]/256.0f);
    if(!(rise>0.1f))goto fail;
    for(unsigned i=0;i<scan->vertexCount;i++){
        const WeaponVertex *v=scan->vertices+i;
        float x=v->position[0]/256.0f,y=v->position[1]/256.0f,z=v->position[2]/256.0f;
        /* Heights are stored in units of 1.8 for the full rise. */
        float n[3]={v->normal[0],v->normal[1]*rise/1.8f,v->normal[2]};
        float length=sqrtf(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
        if(!(length>0)){n[1]=length=1;}
        radius=fmaxf(radius,hypotf(x,z));
        DM1ModernCreatureSurface *s=surfaces+i;
        /* Polished flats facing the lamp would wash out black steel. */
        s->roughness=0.5f+0.5f*v->roughness/255.0f;
        int flame=i>=scan->solid;
        if(flame&&v->metallic>2)goto fail;
        s->metallic=flame?0:SCAN_METAL*v->metallic/255.0f;
        for(int c=0;c<3;c++){
            float shade=v->color[c]/255.0f,gain=flame?1.0f:SCAN_GAIN*tone;
            s->baseColor[c]=fminf(0.90f,fmaxf(0.010f,gain*shade*shade));
            s->normal[c]=n[c]/length;
        }
        int role=0;
        if(scan->graphic==501u||scan->graphic==579u)
            role=y>0.86f*rise?STOPPER:y>0.60f*rise?NECK:0;
        mesh->vertices[i]=(DM1ModernCreatureVertex){x,y*1.8f/rise,z,
            s->normal[0],s->normal[1],s->normal[2],0,0,s->roughness,
            (uint8_t)(flame?1+v->metallic:role)};
    }
    memcpy(mesh->indices,scan->indices,scan->indexCount*sizeof(*scan->indices));
    mesh->vertexCount=scan->vertexCount;
    mesh->indexCount=scan->indexCount;
    dm1_modern_fabric_finish(scan->graphic,mesh,surfaces);
    /* A separate corner table selects the baked surface normals. */
    out->asset=(DM1ModernItemImport){mesh,scan->solid<scan->vertexCount?finishes:plain,surfaces,
        scan->indices,FINISHES,scan->vertexCount};
    if(!dm1_modern_item_import_valid(&out->asset))goto fail;
    out->mesh=mesh;
    out->diameter=2.0f*radius;
    out->rise=rise;
    return 1;
fail:
    free(mesh);free(surfaces);
    return 0;
}

static WeaponModel weapon_models[WEAPONS],floor_scan_models[FLOOR_SCANS];

unsigned dm1_modern_scan_graphic(const DM1ModernItemImport *asset)
{
    for(unsigned i=0;asset&&i<WEAPONS;i++)
        if(asset==&weapon_models[i].asset)return weapon_scans[i].graphic;
    for(unsigned i=0;asset&&i<FLOOR_SCANS;i++)
        if(asset==&floor_scan_models[i].asset)return floor_scans[i].scan.graphic;
    return 0;
}

/* The render thread owns the catalog. Each model is built once and kept. */
static const WeaponModel *weapon_model(unsigned subtype)
{
    int i=weapon_index(subtype);
    if(i<0)return NULL;
    WeaponModel *model=weapon_models+i;
    if(!model->tried){
        model->tried=1;
        (void)unpack_scan(weapon_scans+i,1.0f,model);
    }
    return model->mesh?model:NULL;
}

const DM1ModernItemImport *dm1_modern_floor_weapon_import(unsigned subtype)
{
    const WeaponModel *model=weapon_model(subtype);
    return model?&model->asset:NULL;
}

static int floor_scan_index(unsigned type,unsigned subtype)
{
    for(unsigned i=0;i<FLOOR_SCANS;i++)
        if(floor_scans[i].type==type&&floor_scans[i].subtype==subtype)return (int)i;
    return -1;
}

static const WeaponModel *floor_scan_model(unsigned type,unsigned subtype)
{
    int i=floor_scan_index(type,subtype);
    if(i<0)return NULL;
    /* Rows with the same graphic and tone share one model. */
    for(int j=0;j<i;j++)
        if(floor_scans[j].scan.graphic==floor_scans[i].scan.graphic&&
           floor_scans[j].gain==floor_scans[i].gain){i=j;break;}
    WeaponModel *model=floor_scan_models+i;
    if(!model->tried){
        model->tried=1;
        (void)unpack_scan(&floor_scans[i].scan,floor_scans[i].gain,model);
    }
    return model->mesh?model:NULL;
}

const DM1ModernItemImport *dm1_modern_floor_scan_import(unsigned type,unsigned subtype)
{
    const WeaponModel *model=floor_scan_model(type,subtype);
    return model?&model->asset:NULL;
}

/* F0115:4922-4933 draws the front graphic at C2500 for all four cells.
 * The mesh is centred on the source rectangle, so scale it by the
 * projected pixel and mirror it about the same axis. */
static int fit_scan(Dm1ModernPrimitive *p,const WeaponModel *model,const WeaponScan *scan,
    unsigned graphic,int zone,int width,int height,int mirrored,int tilt)
{
    if(!model||zone!=2500||!(p->width>0)||graphic!=scan->graphic||
       width!=(int)scan->width||height!=(int)scan->height)return 0;
    float pixel=p->width/(float)width;
    p->width=model->diameter*pixel;
    p->height=model->rise*pixel;
    p->sourceItemDisplayTilt=(uint8_t)tilt;
    p->sourceItemMirror=(uint8_t)!!mirrored;
    return 1;
}

int dm1_modern_fit_floor_weapon(Dm1ModernPrimitive *p,unsigned graphic,
    int zone,int width,int height,int mirrored)
{
    int i=weapon_index(p->sourceItemSubtype);
    return i>=0&&fit_scan(p,weapon_model(p->sourceItemSubtype),weapon_scans+i,
        graphic,zone,width,height,mirrored,1);
}

int dm1_modern_fit_floor_scan(Dm1ModernPrimitive *p,unsigned graphic,
    int zone,int width,int height,int mirrored)
{
    int i=floor_scan_index(p->sourceItemType,p->sourceItemSubtype);
    return i>=0&&fit_scan(p,floor_scan_model(p->sourceItemType,p->sourceItemSubtype),&floor_scans[i].scan,
        graphic,zone,width,height,mirrored,DM1_MODERN_SCAN_FLOOR_TILT);
}

const DM1ModernItemImport *dm1_modern_floor_graphic_import(unsigned type,
    unsigned subtype,unsigned graphic,float *yScale)
{
    const WeaponModel *model=NULL;
    if(type==THING_TYPE_WEAPON){
        if(dm1_modern_weapon_graphic(subtype)==graphic)model=weapon_model(subtype);
        for(unsigned i=0;!model&&i<46u;i++)
            if(dm1_modern_weapon_graphic(i)==graphic)model=weapon_model(i);
    }else{
        int i=floor_scan_index(type,subtype);
        if(i>=0&&floor_scans[i].scan.graphic==graphic)model=floor_scan_model(type,subtype);
        for(i=0;!model&&i<(int)FLOOR_SCANS;i++)
            if(floor_scans[i].type==type&&floor_scans[i].scan.graphic==graphic)
                model=floor_scan_model(type,floor_scans[i].subtype);
    }
    if(!model)return NULL;
    if(yScale)*yScale=model->rise/1.8f;
    return &model->asset;
}

const DM1ModernItemImport *dm1_modern_floor_authored_import(unsigned type,
    unsigned subtype,unsigned graphic,float scale[2])
{
    /* Drawn diameter and height in pixels, as dm1_modern_bind_floor_mesh
     * fits them. The chest keeps the proportions of its scan. */
    static const struct { uint8_t type,first,last; uint16_t graphic; float width,rise; } rows[]={
        {THING_TYPE_CONTAINER,0,0,498,55.9f,27},
        {THING_TYPE_JUNK,0,0,533,16,3.05f},
        {THING_TYPE_JUNK,9,16,517,16,16*DM1_MODERN_KEY_HEIGHT_RATIO},
        {THING_TYPE_JUNK,17,24,561,16,16*DM1_MODERN_KEY_HEIGHT_RATIO},
        {THING_TYPE_JUNK,26,26,502,10.7f,7},{THING_TYPE_JUNK,27,27,559,10.7f,7},
        {THING_TYPE_JUNK,28,28,560,10.7f,7},{THING_TYPE_JUNK,32,32,525,24,10},{THING_TYPE_JUNK,50,50,577,17,2.9f}
    };
    for(unsigned i=0;i<sizeof(rows)/sizeof(rows[0]);i++){
        if(rows[i].type!=type||rows[i].graphic!=graphic||
           subtype<rows[i].first||subtype>rows[i].last)continue;
        const DM1ModernItemImport *own=dm1_modern_floor_item_import_checked(type,subtype);
        if(!own)return NULL;
        float radius=0;
        for(unsigned v=0;v<own->rest->vertexCount;v++)
            radius=fmaxf(radius,hypotf(own->rest->vertices[v].x,own->rest->vertices[v].z));
        if(!(radius>0))return NULL;
        scale[0]=0.5f*rows[i].width/radius;
        scale[1]=rows[i].rise/1.8f;
        return dm1_modern_worn_item(type,subtype,type==THING_TYPE_JUNK&&
            own!=dm1_modern_item_import_checked(type,subtype),own);
    }
    return NULL;
}
