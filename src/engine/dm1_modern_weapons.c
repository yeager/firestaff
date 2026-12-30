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
    {THING_TYPE_JUNK,35,SCAN(504,32,11),1.0f}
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
    /* Heat 0 to 2 lights the flames around the complete Firestaff. */
    static const DM1ModernCreatureMaterial finishes[4]={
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
        mesh->vertices[i]=(DM1ModernCreatureVertex){x,y*1.8f/rise,z,
            s->normal[0],s->normal[1],s->normal[2],0,0,s->roughness,(uint8_t)(flame?1+v->metallic:0)};
    }
    memcpy(mesh->indices,scan->indices,scan->indexCount*sizeof(*scan->indices));
    mesh->vertexCount=scan->vertexCount;
    mesh->indexCount=scan->indexCount;
    /* A separate corner table selects the baked surface normals. */
    out->asset=(DM1ModernItemImport){mesh,finishes,surfaces,scan->indices,4,scan->vertexCount};
    if(!dm1_modern_item_import_valid(&out->asset))goto fail;
    out->mesh=mesh;
    out->diameter=2.0f*radius;
    out->rise=rise;
    return 1;
fail:
    free(mesh);free(surfaces);
    return 0;
}

/* The render thread owns the catalog. Each model is built once and kept. */
static const WeaponModel *weapon_model(unsigned subtype)
{
    static WeaponModel models[WEAPONS];
    int i=weapon_index(subtype);
    if(i<0)return NULL;
    WeaponModel *model=models+i;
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
    static WeaponModel models[FLOOR_SCANS];
    int i=floor_scan_index(type,subtype);
    if(i<0)return NULL;
    /* Rows with the same graphic and tone share one model. */
    for(int j=0;j<i;j++)
        if(floor_scans[j].scan.graphic==floor_scans[i].scan.graphic&&
           floor_scans[j].gain==floor_scans[i].gain){i=j;break;}
    WeaponModel *model=models+i;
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
