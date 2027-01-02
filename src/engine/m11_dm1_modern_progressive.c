#include "dm1_v1_pc34_program_identity.h"
#include "dm1_modern_source_edges.h"
#include "m11_dm1_modern_glide.h"
#include "m11_dm1_modern_progressive.h"
#include "m11_modern_hud_scaler.h"
#include "m11_modern_icon.h"
#include "m11_modern_item_pictures.h"
#include "m11_dm1_single_pose.h"
#include "dm1_modern_scene.h"
#include "dm1_modern_vexirk_palette.h"
#include "dm1_modern_dof.h"
#include "dm1_modern_creature_mesh.h"
#include "dm1_modern_item_mesh.h"
#include "dm1_modern_door_bitmap.h"
#include "dm1_v1_center_door_render_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "dm1_v1_f0115_creature_order_pc34_compat.h"
#include "dm1_v1_floor_ornament_pc34_compat.h"
#include "dm1_v1_f0446_cage_cleanup_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include "dm1_v1_field_teleporter_effect_pc34_compat.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"
#include "dm1_v1_viewport_floor_ceiling_items_pc34_compat.h"
#include "dm1_v1_viewport_fakewall_pc34_compat.h"
#include "dm1_v1_wall_ornament_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "dm1_modern_hdri.h"
#include "dm1_modern_fittings.h"
#include "dm1_modern_body_place.h"
#include "dm1_modern_marks.h"
#include "dm1_modern_effects.h"
#include "dm1_modern_side_marks.h"
#include "dm1_modern_soft_pixels.h"
#include "dm1_modern_backend_registry.h"
#include "dm1_modern_scene_default.h"
#include "dm1_modern_dynamic_scale.h"
#include "dm1_modern_lateral_layout.h"
#include "dm1_modern_stage.h"
#include "menu_startup_m12.h"
#include "render_sdl_m11.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <SDL3/SDL.h>

enum { SOURCE_W = 224, SOURCE_H = 136, VIEW_Y = 33,
       BASE_W = 640, BASE_H = 400 };

/* Live play moves creature meshes with the clock. Without a clock, as in
 * tests and captures, the pose follows the source tick. */
static uint64_t s_motion_ms;
static int s_motion_meshes;
/* A modelled fountain with moving water hangs in the view. */
static int s_motion_water;

void M11_Dm1ModernSetMotionClock(uint64_t milliseconds)
{
    const char *setting=getenv("FIRESTAFF_DM1_MODERN_MOTION");
    s_motion_ms=setting && !strcmp(setting,"0")?0:milliseconds;
}

int M11_Dm1ModernMotionVisible(void){return s_motion_ms && (s_motion_meshes || s_motion_water);}

static float progressive_creature_phase(const M11_GameViewState *view,unsigned short thing,int member)
{
    /* The poses repeat after a full turn, so wrap at a whole number. */
    float base=s_motion_ms?(float)fmod((double)s_motion_ms*0.0013,200.0*3.14159265358979):
        (float)(view->world.gameTick%4096u)*0.22f;
    return base+(float)(thing&15u)*0.37f+(float)member;
}

/* Ease the strike in over 250 ms and out over 350 ms. */
static float progressive_creature_strike(const M11_GameViewState *view,unsigned short thing,
    int member,int type,int body,float target)
{
    static struct {uint32_t key;uint64_t seen;float value;} strikes[64];
    /* The Wizard Eye uses the value to number its poses. */
    if(!s_motion_ms || (type==3 && !body))return target;
    uint32_t key=((uint32_t)(view->world.party.mapIndex+1)<<18)|((uint32_t)thing<<2)|(uint32_t)(member&3)|
        (body?UINT32_C(1)<<31:0u);
    int at=0;
    for(int i=0;i<64;i++){
        if(strikes[i].key==key){at=i;break;}
        if(strikes[i].seen<strikes[at].seen)at=i;
    }
    if(strikes[at].key!=key || s_motion_ms<strikes[at].seen || s_motion_ms-strikes[at].seen>1000u){
        strikes[at].key=key;strikes[at].value=0.0f;strikes[at].seen=s_motion_ms;
    }
    float elapsed=(float)(s_motion_ms-strikes[at].seen);
    if(strikes[at].value<target)strikes[at].value=fminf(target,strikes[at].value+elapsed/250.0f);
    else strikes[at].value=fmaxf(target,strikes[at].value-elapsed/350.0f);
    strikes[at].seen=s_motion_ms;
    return strikes[at].value;
}

/* Bind only verified front/attack views of C014. Source light tables
 * describe palette appearance; the renderer still shades the surfaces. */
static void progressive_vexirk_palette(const M11_GameViewState *view,
    const struct DungeonMapDesc_Compat *map, int depth, int graphic,
    Dm1ModernPrimitive *p)
{
    uint8_t rgb6[256][3], remap[16];
    const uint8_t *source;
    if (!view || !map || !p || depth < 0 || depth > 2 ||
        (strcmp(view->bootAssetMd5, "fa6b1aa29e191418713bf2cda93d962e") &&
         strcmp(view->bootAssetMd5, "f934d97e43e1ba6e5159839acbcd0611"))) return;
    if ((depth == 0 && graphic != 627 && graphic != 630) ||
        (depth == 1 && graphic != 847 && graphic != 853) ||
        (depth == 2 && graphic != 846 && graphic != 852)) return;
    if (!dm1_viewport_3d_build_pc34_indexed_palette_for_map(
            M11_GameView_GetDungeonPaletteIndex(view), map, rgb6)) return;
    source = depth == 0 ? NULL : depth == 1 ? dm1_creature_palette_d2()
                                           : dm1_creature_palette_d3();
    for (unsigned i = 0; i < 16; ++i) remap[i] = source ? source[i] : (uint8_t)i;
    if (depth) remap[9] = 9, remap[10] = 10;
    /* The selected source graphic owns the cast state, even in a pair. */
    p->creatureAttack = (float)(graphic == 630 || graphic == 852 || graphic == 853);
    (void)dm1_modern_bind_vexirk_palette(p, rgb6, remap);
}

enum { LATERAL_W=712,LATERAL_H=200,LATERAL_CENTER_X=196,LATERAL_MARGIN=12,
       LATERAL_VIEW_CENTER=308 };

/* DUNVIEW.C G0219:1632–1635,1637,1641,1649. Each checked D1
 * image is 64 pixels wide except the 80/48-pixel Ruster views. */
static int lateral_creature_height(int type)
{
    switch(type){
        case 5:return 49;
        case 6:return 60;
        case 7:return 43;
        case 8:return 83;
        case 10:return 82;
        case 14:return 49;
        case 22:return 89;
        default:return 0;
    }
}

/* GROUP.C F0176:86 and DUNVIEW.C F0115:5244 identify a single
 * centred creature. No source sprite exists beyond the PC34 viewport.
 * Use the D1 dimensions at one cell and place the base of the
 * source rectangle on the world floor. The side pass has no attack
 * or aspect-shift evidence. */
static int lateral_creature_pose(const M11_GameViewState *view,const Dm1ModernCamera *camera,
    unsigned short thing,float x,float z,float fx,float fz,float focal,
    int type,int facing,int member,int width,float radius,Dm1ModernPrimitive *p)
{
    float dx=x-camera->x,dz=z-camera->z;
    float depth=dx*fx+dz*fz,side=dz*fx-dx*fz;
    if(depth<0.99f)return 0;
    /* Signed perpendicular distance to the nearer canvas edge ray.
     * Each robe fits an eighth of a square. The G603 transform fits
     * every walk phase inside its horizontal radius of 32/focal.
     * The scene depth buffer clips the outer edge and foreground walls. */
    float edge=side<0 ? LATERAL_VIEW_CENTER-LATERAL_CENTER_X :
                        LATERAL_CENTER_X+320-LATERAL_VIEW_CENTER;
    if(fabsf(side)*focal-depth*edge<=radius*sqrtf(focal*focal+edge*edge))return 0;
    p->kind=DM1_MODERN_CREATURE;p->materialId=6;
    p->sourceCreatureMesh=1;p->sourceCreatureType=(uint8_t)type;
    p->sourceCreatureFacing=(uint8_t)facing;
    p->x=p->previousX=x;p->z=p->previousZ=z;
    p->width=width/focal;p->height=lateral_creature_height(type)/focal;
    p->y=p->previousY=-0.5f+p->height*0.5f;
    p->creaturePhase=progressive_creature_phase(view,thing,member);
    return 1;
}

static int lateral_creature(const M11_GameViewState *view,const Dm1ModernCamera *camera,
    unsigned short thing,int x,int z,float fx,float fz,float focal,Dm1ModernPrimitive *p)
{
    const struct DungeonThings_Compat *things=view->world.things;
    int index=THING_GET_INDEX(thing);
    if(!things->groups || index>=things->groupCount ||
       !things->rawThingData[THING_TYPE_GROUP] || index>=things->thingCounts[THING_TYPE_GROUP] ||
       things->groups[index].next!=THING_ENDOFLIST ||
       M11_GameView_GetDm1CreatureDrawOverflow())return 0;
    /* F0115 clips a creature beside the party at the viewport edge. Its
     * own strip may show there, but no other creature. */
    unsigned drawn=M11_GameView_GetDm1CreatureDrawCount();
    if(drawn){
        M11_Dm1CreatureHostPresentationReceipt last={0};
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&last);
        if(drawn>1u+things->groups[index].count || !last.valid || last.groupThing!=thing ||
           last.sourceMapX!=x || last.sourceMapY!=z)return 0;
    }
    int type=things->groups[index].creatureType;
    const unsigned char *raw=dm1_v1_dungeon_get_thing_data_pc34(things,thing);
    unsigned short width,height;
    int members=1+things->groups[index].count;
    if(!lateral_creature_height(type))return 0;
    if(members!=1 && type!=6 && type!=14)return 0;
    if((type==5 || type==7 || type==8 || type==10) && !dm1_modern_creature_import(type))return 0;
    if(!raw || raw[4]!=type || ((raw[14]>>5)&3)!=members-1)return 0;
    int slot=type==14 && members!=1 ?
        m11_dm1_pc34_vexirk_pair_slot(view,thing,view->world.party.mapIndex,x,z) :
        m11_dm1_pc34_active_slot(view,thing,view->world.party.mapIndex,x,z,type,members);
    if(slot<=0 || view->world.creatureAICount>DM1_PC34_ACTIVE_GROUP_CAPACITY ||
       view->world.pc34ActiveGroupSourceCount>DM1_PC34_ACTIVE_GROUP_CAPACITY)return 0;
    /* GROUP.C:432-435. Native GROUP byte 5 indexes ACTIVE_GROUP. The host timeline
     * retains the GROUP cells in byte 5 and tracks slots separately. */
    int sourceSlot=view->world.pc34ActiveGroupSourceSlot[slot-1];
    if((unsigned)sourceSlot>=DM1_PC34_ACTIVE_GROUP_CAPACITY ||
       raw[5]!=(F0729_TIMELINE_IsNativePC34_Compat(&view->world.timeline)?
                sourceSlot:things->groups[index].cells))return 0;
    for(int i=0;i<view->world.creatureAICount;i++)
        if(i!=slot-1 && view->world.pc34ActiveGroupSourceSlotValid[i] &&
           view->world.pc34ActiveGroupSourceSlot[i]==sourceSlot)return 0;
    int facing=view->world.pc34ActiveGroupDirections[slot-1],mirror=0;
    if(members==1 && (facing&~3))return 0;
    int graphic,expectedWidth=64;
    if(type==5 || type==22){
        /* F0115:5321–5331,5529–5533. G601 and G658 look right
         * before mirroring. G602 uses the shorter rear frame. */
        int party=view->world.party.direction;
        graphic=M11_GameView_GetCreatureSpriteForView(type,0,facing,party,0,&mirror);
        if(type==5){
            if(graphic!=601 && graphic!=602)return 0;
            expectedWidth=graphic==601?80:48;
        }else if(graphic!=658)return 0;
        facing=dm1_modern_creature_draw_facing(type,facing,party,0,graphic,mirror);
        if(facing<0)return 0;
    }else graphic=type==6?603:type==7?605:type==8?607:type==10?613:627;
    if(!M11_AssetLoader_QuerySize(&view->assetLoader,graphic,&width,&height) ||
       width!=expectedWidth || height!=lateral_creature_height(type))return 0;
    if(members==1){
        /* As in the central pass, reflect the Ruster's blue fork
         * and six contacts in the rear and flipped profile views. */
        if(type==5)p->sourceOituProfileMirror=(uint8_t)(mirror || graphic==602);
        return lateral_creature_pose(view,camera,thing,x+0.5f,z+0.5f,
            fx,fz,focal,type,facing,0,width,type==6?32.0f/focal+0.0001f:0.25f,p);
    }else{
        /* F0176 (GROUP.C:86-105) uses absolute cells. The only
         * verified arrangement is member 0 NE and member 1 NW.
         * Neither may cross the centre, even behind a wall. */
        const struct CreatureAIState_Compat *pair=&view->world.creatureAI[slot-1];
        int packed=view->world.pc34ActiveGroupDirections[slot-1];
        if(pair->groupCells!=0x01 || pair->aspect[0] || pair->aspect[1] || (packed&~15))return 0;
        float radius=type==6?32.0f/focal+0.0001f:0.125f;
        for(int i=0;i<2;i++)
            if(!lateral_creature_pose(view,camera,thing,x+(i?0.25f:0.75f),z+0.25f,
                 fx,fz,focal,type,(packed>>(2*i))&3,i,64,radius,p+i))return 0;
        return 1;
    }
}

/* ReDMCSB DUNGEON.C F0141:1136 and G0237:79-259, DUNVIEW.C
 * G0209:1423-1508 and F0115:4854-4863. Select the floor model from
 * the central catalog and read the native bitmap dimensions without
 * allocating a sprite. Only these graphic families have a reviewed
 * world fit independent of a particular central draw rectangle. */
static int lateral_floor_model(const M11_GameViewState *view,unsigned short thing,
    float focal,Dm1ModernPrimitive *p)
{
    const struct DungeonThings_Compat *things=view->world.things;
    int raw=dm1_v1_dungeon_get_object_subtype_pc34(things,thing);
    if(raw<0 || THING_GET_TYPE(thing)==THING_TYPE_WEAPON)return 0;
    unsigned graphic=dm1_item_sprite_index(THING_GET_TYPE(thing),raw);
    unsigned type,subtype;
    unsigned short w,h;
    if(!dm1_modern_item_identity(things,thing,graphic,&type,&subtype) ||
       subtype!=(unsigned)raw ||
       !M11_GameView_GetDm1ObjectPictureSize(view,graphic,&w,&h))return 0;

    /* Use the physical body without the sprite's cast shadow. The
     * quarter-cell anchor is already its centre, so the compensating
     * screen offsets from dm1_modern_bind_floor_mesh do not apply. */
    p->width=w/focal;p->height=h/focal;
    switch(graphic){
    case 498: /* chest */
        if(w!=47 || h!=27)return 0;
        break;
    case 504: /* drumstick */
        if(w!=32 || h!=11)return 0;
        break;
    case 500: /* scroll */
        if(w!=39 || h!=8)return 0;
        p->width=(w-7)/focal;p->height=(h-1)/focal;
        break;
    case 503: /* SAR and gold */
        if(w!=10 || h!=4)return 0;
        p->width=(w-2)/focal;
        break;
    case 508: /* Basinet cap and straps */
        if(subtype!=27 || w!=32 || h!=20)return 0;
        p->width=(w-8)/focal;
        break;
    case 514: /* necklace */
        if(w!=32 || h!=9)return 0;
        p->width=(w-1)/focal;p->height=p->width*(2.5f/31.0f);
        break;
    case 517: /* silver keys */
    case 561: /* gold keys */
        if(w!=16 || h!=(graphic==517?4:5))return 0;
        p->height=p->width*DM1_MODERN_KEY_HEIGHT_RATIO;
        break;
    case 525: /* cheese */
    case 579: /* empty flask */
        if(graphic==525 ? w!=29 || h!=15 : w!=16 || h!=18)return 0;
        p->width=(w-4)/focal;
        break;
    case 533: /* compass */
        if(w!=16 || h!=7)return 0;
        p->height=p->width*(2.9327929f/15.388f);
        break;
    case 553: /* Buckler */
        if(subtype!=28 || w!=57 || h!=23)return 0;
        dm1_modern_shield_size(dm1_modern_shield_icon(subtype),&p->width,&p->height);
        break;
    case 562: /* green magical box */
        if(w!=15 || h!=13)return 0;
        p->height=DM1_MODERN_FLOOR_BOX_HEIGHT/focal;
        break;
    case 571: /* rope */
        if(w!=32 || h!=15)return 0;
        p->width=DM1_MODERN_FLOOR_ROPE_WIDTH/focal;
        p->height=DM1_MODERN_FLOOR_ROPE_HEIGHT/focal;
        break;
    default:
        return 0;
    }
    if(!dm1_modern_floor_item_import_checked(type,subtype))return 0;
    p->kind=DM1_MODERN_ITEM;p->materialId=13;
    p->sourceItemMesh=1;p->sourceItemType=(uint8_t)type;
    p->sourceItemSubtype=(uint8_t)subtype;
    p->sourceItemFacing=(uint8_t)((view->world.party.direction+2)&3);
    return 1;
}

static int lateral_pc34_pose(const M11_GameViewState *view,const Dm1ModernCamera *camera,
    float fx,float fz)
{
    float heading=((view->world.party.direction&3)-1)*1.570796327f;
    return M11_GameView_Dm1ModernEdition(view) &&
        !M11_GameView_GetDm1FloorItemDrawCount() && !view->world.lifecycle.status.thievesEyeCount &&
        fabsf(fx-cosf(heading))<=0.00001f && fabsf(fz-sinf(heading))<=0.00001f &&
        camera->x==view->world.party.mapX+0.5f && camera->z==view->world.party.mapY+0.5f &&
        fabsf(camera->fieldOfViewRadians-1.10f)<=0.00001f;
}

/* Only after lateral_floor_model has authenticated the decoded type,
 * index and dimensions. F0512 checks the separate compact next link. */
static int lateral_item_ends_chain(const struct DungeonThings_Compat *t,unsigned short thing)
{
    int i=THING_GET_INDEX(thing);
    switch(THING_GET_TYPE(thing)){
        case THING_TYPE_ARMOUR:return t->armours[i].next==THING_ENDOFLIST;
        case THING_TYPE_SCROLL:return t->scrolls[i].next==THING_ENDOFLIST;
        case THING_TYPE_POTION:return t->potions[i].next==THING_ENDOFLIST;
        case THING_TYPE_CONTAINER:return t->containers[i].next==THING_ENDOFLIST;
        case THING_TYPE_JUNK:return t->junks[i].next==THING_ENDOFLIST;
        default:return 0;
    }
}

enum { LATERAL_ITEM_OUTSIDE=2 };

/* ReDMCSB DEFS.H numbers cells NW, NE, SE, SW. The side bands have
 * no F0115 screen rectangles. Use the center of the original quarter
 * square and size the reviewed mesh from its native PC34 graphic at
 * one cell distance. Keep it entirely outside the central canvas. */
static int lateral_mesh(const M11_GameViewState *view,const Dm1ModernCamera *camera,
    unsigned short thing,int x,int z,float fx,float fz,float focal,Dm1ModernPrimitive *p)
{
    if(!lateral_pc34_pose(view,camera,fx,fz))return 0;
    if(THING_GET_TYPE(thing)==THING_TYPE_GROUP)
        return lateral_creature(view,camera,thing,x,z,fx,fz,focal,p);
    /* DUNVIEW.C F0115:5191 follows F0159 until C0xFFFE. Only one
     * model is supported. Require the decoded link to agree with the
     * compact end marker even when the item is visible. */
    if(!lateral_floor_model(view,thing,focal,p) ||
       !lateral_item_ends_chain(view->world.things,thing))return 0;
    unsigned cell=THING_GET_CELL(thing);
    p->x=p->previousX=x+((cell==1||cell==2)?0.75f:0.25f);
    p->z=p->previousZ=z+(cell<2?0.25f:0.75f);
    p->y=p->previousY=-0.5f+p->height*0.5f;
    float dx=p->x-camera->x,dz=p->z-camera->z;
    float depth=dx*fx+dz*fz,radius=p->width*0.5f;
    float side=dz*fx-dx*fz;
    if(depth<1.0f){
        /* The ray can cross an item's square without reaching its quarter.
         * dm1_creature_horizontal_scale encloses every untilted vertex
         * in this circle. Require it entirely behind the camera or beyond
         * the full side plane, including one base pixel for filtering.
         * Lateral scenes have no primitive contact shadows. */
        float edge=(side<0?LATERAL_VIEW_CENTER:LATERAL_W-LATERAL_VIEW_CENTER)+1.0f;
        float bound=radius+0.0001f;
        if(p->sourceItemDisplayTilt || !(depth+bound<0.0f ||
           (depth-bound>0.05f && fabsf(side)*focal-depth*edge>bound*hypotf(focal,edge))))return 0;
        *p=(Dm1ModernPrimitive){0};
        return LATERAL_ITEM_OUTSIDE;
    }
    float offset=focal*side/depth;
    float center=LATERAL_VIEW_CENTER+offset;
    /* dm1_creature_horizontal_scale fits the mesh in this circle. */
    float extent=(focal+fabsf(offset))*radius/(depth-radius);
    if(center+extent>=LATERAL_CENTER_X &&
       center-extent<=LATERAL_CENTER_X+320)return 0;
    return 1;
}

typedef struct LateralSensor {
    int x,z;
    unsigned short thing;
} LateralSensor;

static const struct DungeonSensor_Compat *lateral_sensor(const M11_GameViewState *view,
    unsigned short thing)
{
    const struct DungeonThings_Compat *things=view->world.things;
    unsigned index=THING_GET_INDEX(thing);
    if(THING_GET_TYPE(thing)!=THING_TYPE_SENSOR ||
       !M11_GameView_Dm1ModernEdition(view) ||
       view->world.lifecycle.status.thievesEyeCount ||
       !things->sensors || !things->rawThingData[THING_TYPE_SENSOR] ||
       things->sensorCount<=0 || things->thingCounts[THING_TYPE_SENSOR]<=0 ||
       index>=(unsigned)things->sensorCount || index>=(unsigned)things->thingCounts[THING_TYPE_SENSOR])
        return NULL;
    const struct DungeonSensor_Compat *sensor=&things->sensors[index];
    const unsigned char *raw=things->rawThingData[THING_TYPE_SENSOR]+
        s_thingDataByteCount[THING_TYPE_SENSOR]*index;
    if((raw[2]&0x7fu)!=sensor->sensorType || (raw[5]>>4)!=sensor->ornamentOrdinal ||
       sensor->next!=F0512_DUNGEON_GetThingNext_Compat(things,thing))return NULL;
    return sensor;
}

/* F0172:2716-2719 can mark corridors, closed pits and teleporters. */
static int lateral_no_footprints(const M11_GameViewState *view,int x,int z,
    unsigned char square)
{
    int first=view->world.magic.firstScentIndex,last=view->world.magic.lastScentIndex;
    const DM1_V1_NeedsScentListPc34Compat *scents=&view->championScents;
    return scents->count<=DM1_V1_NEEDS_SCENT_CAPACITY &&
        first>=0 && first<=last && last<=scents->count &&
        !dm1_v1_floor_footprints_visible_pc34(scents,view->world.party.mapIndex,
                                              x,z,square,first,last);
}

/* PC34 DUNGEON.C F0172:2684-2689 shows a corridor unless both
 * teleporter flags are set. T0172029 skips random floor decorations.
 * A following sensor, item or group can still add a visible writer. */
static int lateral_bare_teleporter(const M11_GameViewState *view,unsigned short thing,
    int x,int z,unsigned char square)
{
    const struct DungeonThings_Compat *things=view->world.things;
    int index=THING_GET_INDEX(thing);
    if(!(square&DUNGEON_SQUARE_MASK_THING_LIST) || (square&3u) ||
       !(square&(DM1_FIELD_TELEPORTER_VISIBLE_MASK_PC34|DM1_FIELD_TELEPORTER_OPEN_MASK_PC34)) ||
       dm1_v1_field_square_is_visible_open_pc34(square) ||
       THING_GET_TYPE(thing)!=THING_TYPE_TELEPORTER ||
       !things->teleporters || index>=things->teleporterCount ||
       !things->rawThingData[THING_TYPE_TELEPORTER] || index>=things->thingCounts[THING_TYPE_TELEPORTER] ||
       things->teleporters[index].next!=THING_ENDOFLIST ||
       F0512_DUNGEON_GetThingNext_Compat(things,thing)!=THING_ENDOFLIST)return 0;
    return lateral_no_footprints(view,x,z,square);
}

/* PC34 DUNGEON.C F0172:2665-2682 walks through sensors before F0115.
 * Only accept an unmarked C003 party sensor or C006 group generator.
 * TIMELINE.C F0245:964-974 can add a GROUP. Reject any such successor
 * even if the cached image and the first sensor are unchanged. */
static int lateral_unmarked_sensors(const M11_GameViewState *view,unsigned short thing,
    int x,int z,unsigned char square,LateralSensor seen[3],int *count)
{
    /* Multiple rays can revisit the same chain in one visibility walk. */
    for(int i=0;i<*count;i++)
        if(seen[i].x==x && seen[i].z==z)return seen[i].thing==thing;
    /* Map 12 has three C003 records on one plate. Keep the two-record
     * bound for separate squares and any C006 generator. */
    int singlePlate=!*count;
    while(thing!=THING_ENDOFLIST){
        if(*count>=3)return 0;
        for(int i=0;i<*count;i++)
            if(THING_GET_INDEX(seen[i].thing)==THING_GET_INDEX(thing))return 0;
        const struct DungeonSensor_Compat *sensor=lateral_sensor(view,thing);
        if(!sensor || (sensor->sensorType!=3 && sensor->sensorType!=6) || sensor->ornamentOrdinal)
            return 0;
        if(sensor->sensorType!=3)singlePlate=0;
        if(*count==2 && !singlePlate)return 0;
        seen[(*count)++]=(LateralSensor){x,z,thing};
        thing=sensor->next;
    }
    /* Ordinal zero suppresses even a random floor mark. F0108:3959-3962
     * has no bitmap unless F0172:2716-2719 added visible footprints. */
    return lateral_no_footprints(view,x,z,square);
}

/* F0172:2665-2682 skips C002 in corridors. The Hall's invisible
 * champion records do not draw a floor ornament. F0245:949-959 can
 * change visibility, so check both representations before reuse. */
static int lateral_mirror_record(const M11_GameViewState *view,unsigned short thing)
{
    const struct DungeonThings_Compat *t=view->world.things;
    int i=THING_GET_INDEX(thing);
    if(view->world.party.mapIndex || THING_GET_CELL(thing) ||
       !view->mirrorCatalogAvailable || view->mirrorCatalog.count<1 ||
       view->mirrorCatalog.count>CHAMPION_MIRROR_CATALOG_MAX ||
       !t->textStrings || !t->rawThingData[THING_TYPE_TEXTSTRING] || !t->textData ||
       i>=t->textStringCount || i>=t->thingCounts[THING_TYPE_TEXTSTRING])return 0;
    const struct DungeonTextString_Compat *record=&t->textStrings[i];
    const unsigned char *raw=t->rawThingData[THING_TYPE_TEXTSTRING]+
        i*s_thingDataByteCount[THING_TYPE_TEXTSTRING];
    return !record->visible && !(raw[2]&1) && record->next==THING_ENDOFLIST &&
        F0512_DUNGEON_GetThingNext_Compat(t,thing)==THING_ENDOFLIST &&
        record->textDataWordOffset==((raw[2]|(raw[3]<<8))>>3) &&
        record->textDataWordOffset<t->textDataWordCount &&
        F0676_CHAMPION_MirrorCatalogGetOrdinalForTextStringIndex_Compat(&view->mirrorCatalog,i)>=0;
}

/* F0172:2568-2621 assigns a wall fitting to THING_GET_CELL only.
 * Require the camera behind that face's plane, so no ray can see it,
 * even at the corner of the adjacent face or at a different scale. */
static int lateral_hidden_fitting(const M11_GameViewState *view,const Dm1ModernCamera *camera,
    unsigned short thing,int x,int z,unsigned char square,unsigned wallOrnaments)
{
    /* Plain wall with a Thing list and no random ornaments on any face. */
    if(square!=DUNGEON_SQUARE_MASK_THING_LIST)return 0;
    const struct DungeonSensor_Compat *sensor=lateral_sensor(view,thing);
    if(!sensor || (sensor->sensorType!=1 && sensor->sensorType!=4 && sensor->sensorType!=127) ||
       !sensor->ornamentOrdinal || sensor->ornamentOrdinal>wallOrnaments ||
       sensor->next!=THING_ENDOFLIST)return 0;
    switch(THING_GET_CELL(thing)){
        case 0:return camera->z>z;
        case 1:return camera->x<x+1;
        case 2:return camera->z<z+1;
        default:return camera->x>x;
    }
}

/* The carved stone uses the camera of dm1_modern_stone_shade_gl.inc:
 * 1.3125 cells behind the party, 290 source pixels focal length. */
#define STONE_BACK 1.3125f
#define STONE_FOCAL 290.0f
/* It sees creatures and things on the squares right beside the party
 * (D0L, D0R) too. The physical camera stands between them. */
#define LATERAL_STONE_NEAREST -0.4f

/* That camera can see squares that no physical side ray crosses. Accept
 * only plain walls and corridors without a Thing or footprints there. */
static int lateral_stone_visible(const M11_GameViewState *view,const Dm1ModernCamera *camera,
    const Dm1ModernScene *scene,const struct DungeonMapDesc_Compat *map,
    const unsigned char *tiles,int scale,float fx,float fz,
    uint8_t seen[DM1_MODERN_GRID_SIZE][DM1_MODERN_GRID_SIZE])
{
    int mapIndex=view->world.party.mapIndex;
    for(int px=0;px<LATERAL_W*scale;px++){
        if(px>=LATERAL_CENTER_X*scale && px<(LATERAL_CENTER_X+320)*scale)continue;
        float column=((float)px+0.5f)/(float)scale-LATERAL_VIEW_CENTER;
        float slope=column/STONE_FOCAL,dx=fx-fz*slope,dz=fz+fx*slope;
        float at=fminf((STONE_BACK-0.5f)*1.001f,0.4995f/fabsf(slope));
        float px0=camera->x-fx*STONE_BACK+dx*at,pz0=camera->z-fz*STONE_BACK+dz*at;
        int x=(int)floorf(px0),z=(int)floorf(pz0),sx=dx<0?-1:1,sz=dz<0?-1:1;
        float deltaX=1.0f/fmaxf(fabsf(dx),0.000001f),deltaZ=1.0f/fmaxf(fabsf(dz),0.000001f);
        float edgeX=(sx>0?x+1.0f-px0:px0-x)*deltaX,edgeZ=(sz>0?z+1.0f-pz0:pz0-z)*deltaZ;
        for(int step=0;step<=24;step++){
            /* The shader does not test the first square. It belongs to
             * the party or lies behind it, outside the picture. */
            if(step){
                if(x<0||z<0||x>=map->width||z>=map->height)break;
                if(!seen[z][x]){
                    unsigned char square=tiles[x*map->height+z];
                    unsigned element=(square&DUNGEON_SQUARE_MASK_TYPE)>>5;
                    unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(
                        view->world.dungeon,view->world.things,mapIndex,x,z);
                    if((element!=DUNGEON_ELEMENT_WALL && element!=DUNGEON_ELEMENT_CORRIDOR) ||
                       (element==DUNGEON_ELEMENT_CORRIDOR &&
                        ((thing!=THING_NONE && thing!=THING_ENDOFLIST) ||
                         !lateral_no_footprints(view,x,z,square))) ||
                       !!scene->solid[z][x]!=(element==DUNGEON_ELEMENT_WALL))return 0;
                    seen[z][x]=1;
                }
                if(scene->solid[z][x])break;
            }
            if(edgeX<edgeZ){x+=sx;edgeX+=deltaX;}
            else {z+=sz;edgeZ+=deltaZ;}
        }
    }
    return 1;
}

/* Move a side mesh to the place where the physical camera shows it as the
 * stone camera would. Its native size applies at one cell distance. */
static int lateral_stone_mesh(const Dm1ModernCamera *camera,Dm1ModernPrimitive *p,int whole)
{
    float fx=cosf(camera->yawRadians),fz=sinf(camera->yawRadians);
    float focal=SOURCE_W/(2.0f*tanf(camera->fieldOfViewRadians*0.5f));
    float dx=p->x-camera->x,dz=p->z-camera->z;
    float side=dz*fx-dx*fz,z=dx*fx+dz*fz+STONE_BACK;
    if(z<STONE_BACK+(whole?0.5f:LATERAL_STONE_NEAREST))return 0;
    float depth=z*focal/STONE_FOCAL,size=(1.0f+STONE_BACK)*focal/STONE_FOCAL;
    float center=LATERAL_VIEW_CENTER+side*STONE_FOCAL/z;
    float extent=0.75f*p->width*size*STONE_FOCAL/z;
    /* The strict walk never cuts a mesh at the edge of the source canvas. */
    if(whole && center+extent>=LATERAL_CENTER_X && center-extent<=LATERAL_CENTER_X+320)return 0;
    if(!whole && p->sourceItemMesh && !p->sourceItemFlight){
        /* The central view has no picture of this thing. Lay it a little
         * farther out instead of cutting it at the edge of that view. */
        float half=0.52f*p->width*size*STONE_FOCAL/z;
        float over=side<0?center+half-LATERAL_CENTER_X:LATERAL_CENTER_X+320-(center-half);
        /* One that lies at the near side of its square has room for more. */
        float across=fabsf(side)+0.5f;across-=floorf(across);
        float room=fmaxf(0.25f,0.85f-across);
        if(over>0.0f)side+=(side<0?-1.0f:1.0f)*fminf(room,over*z/STONE_FOCAL);
        /* Leave it out when only a sliver would show. */
        center=LATERAL_VIEW_CENTER+side*STONE_FOCAL/z;
        if(center>=LATERAL_CENTER_X+0.5f*half && center<=LATERAL_CENTER_X+320-0.5f*half)return 0;
    }
    float lift=p->y+0.5f,floorY=(68.0f-37.1f)*z/STONE_FOCAL-0.518f;
    p->x=p->previousX=camera->x+fx*depth-fz*side;
    p->z=p->previousZ=camera->z+fz*depth+fx*side;
    p->y=p->previousY=floorY+lift*size;
    p->width*=size;p->height*=size;
    /* A sculpt takes its size and its floor from the body. */
    p->bodyFloor=floorY+(p->bodyFloor+0.5f)*size;p->bodyPixel*=size;
    p->hasPreviousCreaturePose=0;
    return 1;
}

/* A central mesh already matches the source picture. Move it along its own
 * sight lines to the depth where the stone camera sees that square. */
static int lateral_stone_central(const Dm1ModernCamera *camera,Dm1ModernPrimitive *p)
{
    float fx=cosf(camera->yawRadians),fz=sinf(camera->yawRadians);
    float focal=SOURCE_W/(2.0f*tanf(camera->fieldOfViewRadians*0.5f));
    float dx=p->x-camera->x,dz=p->z-camera->z,depth=dx*fx+dz*fz;
    if(depth<0.1f)return 0;
    float size=(depth+STONE_BACK)*focal/(STONE_FOCAL*depth);
    if(p->sourceItemMesh){
        /* The source picture may put a thing lower than the stone floor at
         * its distance. Bring it nearer until the floor no longer hides it. */
        float rise=(68.0f-37.1f)/focal,low=p->y-0.5f*p->height,radius=0.5f*p->width;
        float buried=rise*(depth+radius)-low;
        if(buried*size>0.518f)size=0.518f/buried;
    }
    p->x=p->previousX=camera->x+dx*size;
    p->z=p->previousZ=camera->z+dz*size;
    p->y*=size;p->previousY=p->y;
    p->width*=size;p->height*=size;
    p->bodyFloor*=size;p->bodyPixel*=size;
    p->hasPreviousCreaturePose=0;
    return 1;
}

static int lateral_stone_inside(int x,int z)
{
    return x>=0 && z>=0 && x<DM1_MODERN_GRID_SIZE && z<DM1_MODERN_GRID_SIZE;
}

/* The stone camera stands in the square behind the party. Open it, so
 * that the walls on both sides of the camera are drawn. Walls beside the
 * party go on there. The party cannot see a passage behind it, and the
 * inner end of its wall would fill the whole side as a dark slab. */
static void lateral_stone_open(const Dm1ModernCamera *camera,Dm1ModernScene *workspace)
{
    const int forwardX=(int)lrintf(cosf(camera->yawRadians));
    const int forwardZ=(int)lrintf(sinf(camera->yawRadians));
    const int partyX=(int)floorf(camera->x),partyZ=(int)floorf(camera->z);
    const int x=partyX-forwardX,z=partyZ-forwardZ;
    if(!lateral_stone_inside(x,z))return;
    workspace->solid[z][x]=0;
    workspace->sourceClass[z][x]=1;
    for(int side=-1;side<=1;side+=2){
        const int dx=-forwardZ*side,dz=forwardX*side;
        if(!lateral_stone_inside(partyX+dx,partyZ+dz) ||
           !lateral_stone_inside(x+dx,z+dz) ||
           !workspace->solid[partyZ+dz][partyX+dx] ||
           workspace->sourceClass[partyZ+dz][partyX+dx]==4)continue;
        workspace->solid[z+dz][x+dx]=1;
        workspace->sourceClass[z+dz][x+dx]=workspace->sourceClass[partyZ+dz][partyX+dx];
        workspace->materialId[z+dz][x+dx]=workspace->materialId[partyZ+dz][partyX+dx];
    }
}

/* Walk every side ray. Accept one reviewed mesh placement, one hidden
 * wall fitting, one closed fake wall, unmarked floor sensors,
 * invisible Hall records or bare terrain (two teleporters or four
 * closed pits). A hidden fitting, closed fake wall or single bare
 * cover may share the view with one independently checked plate. */
static int lateral_source_visible_at(const M11_GameViewState *view,
    const Dm1ModernCamera *camera,int scale,Dm1ModernPrimitive *mesh,
    const Dm1ModernScene *scene,const M11_Dm1LateralTarget *target)
{
    unsigned short found=THING_NONE;
    int meshX=0,meshZ=0,wallMismatch=0,fakeWall=-1;
    int portals[2]={-1,-1};
    int pits[4],pitCount=0;
    struct { int square; unsigned short thing; } records[4];
    int recordCount=0;
    unsigned short firstPortal=THING_NONE;
    LateralSensor sensors[3];
    int sensorCount=0;
    LateralSensor fitting={0,0,THING_NONE};
    uint8_t seen[DM1_MODERN_GRID_SIZE][DM1_MODERN_GRID_SIZE]={{0}};
    if(!view||!camera)return 0;
    const struct DungeonDatState_Compat *d=view->world.dungeon;
    const struct DungeonThings_Compat *things=view->world.things;
    if(!d||!d->loaded||!d->maps||!d->tiles||!things||
       view->world.party.mapIndex<0||view->world.party.mapIndex>=d->header.mapCount||
       M11_GameView_GetDm1ProjectileDrawCount()||M11_GameView_GetDm1ProjectileDrawOverflow())
        return 0;
    int mapIndex=view->world.party.mapIndex;
    const struct DungeonMapDesc_Compat *map=&d->maps[mapIndex];
    const unsigned char *tiles=d->tiles[mapIndex].squareData;
    if(!tiles||map->width>DM1_MODERN_GRID_SIZE||map->height>DM1_MODERN_GRID_SIZE||
       map->width<1||map->height<1||!isfinite(camera->x)||!isfinite(camera->z)||
       camera->x<0||camera->z<0||camera->x>=map->width||camera->z>=map->height||
       !isfinite(camera->yawRadians)||!isfinite(camera->fieldOfViewRadians)||
       camera->fieldOfViewRadians<=0.1f||camera->fieldOfViewRadians>=3.0f)return 0;
    float fx=cosf(camera->yawRadians),fz=sinf(camera->yawRadians);
    float focal=SOURCE_W/(2.0f*tanf(camera->fieldOfViewRadians*0.5f));
    int first=0,end=LATERAL_W*scale;
    if(target && lateral_pc34_pose(view,camera,fx,fz)){
        Dm1LateralLayout layout;
        if(!dm1_modern_lateral_layout(target->dw,target->dh,target->x,target->y,
              target->w,target->h,LATERAL_W*scale,LATERAL_H*scale,LATERAL_CENTER_X*scale,
              (LATERAL_CENTER_X+320)*scale,&layout))return 0;
        /* Round outwards and keep the neighbour for SDL linear filtering. */
        first=(int)floorf(layout.source[0].x)-1;
        end=(int)ceilf(layout.source[1].x+layout.source[1].w)+1;
    }
    for(int px=0;px<LATERAL_W*scale;px++){
        if(px>=LATERAL_CENTER_X*scale && px<(LATERAL_CENTER_X+320)*scale)continue;
        float slope=(((float)px+0.5f)/(float)scale-LATERAL_VIEW_CENTER)/focal;
        float dx=fx-fz*slope,dz=fz+fx*slope;
        int x=(int)floorf(camera->x),z=(int)floorf(camera->z);
        int sx=dx<0?-1:1,sz=dz<0?-1:1;
        float deltaX=fabsf(dx)>0.00001f?fabsf(1.0f/dx):1.0e30f;
        float deltaZ=fabsf(dz)>0.00001f?fabsf(1.0f/dz):1.0e30f;
        float edgeX=(sx>0?x+1.0f-camera->x:camera->x-x)*deltaX;
        float edgeZ=(sz>0?z+1.0f-camera->z:camera->z-z)*deltaZ;
        for(int step=0;step<2*DM1_MODERN_GRID_SIZE+2;step++){
            if(x<0||z<0||x>=map->width||z>=map->height)break;
            int index=x*map->height+z;
            unsigned char square=tiles[index];
            unsigned element=(square&DUNGEON_SQUARE_MASK_TYPE)>>5;
            seen[z][x]=1;
            if(element==DUNGEON_ELEMENT_FAKEWALL){
                /* PC34 DUNGEON.C F0172:2651-2664 jumps to line 2566
                 * after the random ornament selection. Even an imaginary
                 * wall draws as solid stone when seen from outside. */
                if(fakeWall<0){
                    if(!step || portals[0]>=0 || (square&(DUNGEON_SQUARE_MASK_THING_LIST|2u)) ||
                       !DM1_V1_Viewport_SquareIsWallLikePc34Compat(square) ||
                       !lateral_pc34_pose(view,camera,fx,fz))return 0;
                    fakeWall=index;
                }else if(fakeWall!=index)return 0;
                element=DUNGEON_ELEMENT_WALL;
            }
            unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(d,things,mapIndex,x,z);
            /* DEFS.H:1025-1029, open pit or either stairs orientation.
             * The side renderer selects pits and stairs per floor ray.
             * Only a bare tile wholly outside the padded crop may skip
             * the terrain gate. Continue the full walk for every Thing,
             * including meshes projecting across a crop boundary. */
            if((px<first || px>=end) && (square==0x48 || (square&0xf3u)==0x60) &&
               (thing==THING_NONE || thing==THING_ENDOFLIST) && scene &&
               scene->sourceClass[z][x]==element && !scene->solid[z][x])
                element=DUNGEON_ELEMENT_CORRIDOR;
            if(element==DUNGEON_ELEMENT_PIT){
                /* PC34 DUNGEON.C F0172:2628-2650 treats closed pits as
                 * corridors without random marks. DUNVIEW.C F0112:4341-4370
                 * can still draw a ceiling hole. Check once per square. */
                int i=0;
                while(i<pitCount && pits[i]!=index)i++;
                if(i==pitCount){
                    if(pitCount>=4 || (square!=0x40 && square!=0x44) ||
                       (thing!=THING_NONE && thing!=THING_ENDOFLIST) ||
                       (scene && scene->sourceClass[z][x]!=1) ||
                       !lateral_pc34_pose(view,camera,fx,fz) ||
                       !lateral_no_footprints(view,x,z,square) ||
                       M11_GameView_Dm1CeilingPitAt(view,x,z)!=0)return 0;
                    pits[pitCount++]=index;
                }
                element=DUNGEON_ELEMENT_CORRIDOR;
            }
            if(element==DUNGEON_ELEMENT_TELEPORTER){
                /* F0172:2684-2689 resolves each square independently.
                 * The measured pairs have distinct open, invisible
                 * teleporters. A closed teleporter still stands alone. */
                if(index!=portals[0] && index!=portals[1]){
                    if(!step || fakeWall>=0 || portals[1]>=0 ||
                       !lateral_pc34_pose(view,camera,fx,fz) ||
                       !lateral_bare_teleporter(view,thing,x,z,square))return 0;
                    if(portals[0]<0){
                        portals[0]=index;firstPortal=thing;
                    }else{
                        if(!(square&DM1_FIELD_TELEPORTER_OPEN_MASK_PC34) ||
                           tiles[portals[0]]!=square ||
                           THING_GET_INDEX(thing)==THING_GET_INDEX(firstPortal))return 0;
                        portals[1]=index;
                    }
                }
                element=DUNGEON_ELEMENT_CORRIDOR;
                thing=THING_ENDOFLIST;
            }
            if(element!=DUNGEON_ELEMENT_WALL&&element!=DUNGEON_ELEMENT_CORRIDOR)return 0;
            if(scene && !!scene->solid[z][x]!=(element==DUNGEON_ELEMENT_WALL))wallMismatch=1;
            if(thing!=THING_NONE&&thing!=THING_ENDOFLIST){
                if(element==DUNGEON_ELEMENT_WALL){
                    if(fitting.thing==THING_NONE){
                        if(!step || found!=THING_NONE ||
                           !lateral_hidden_fitting(view,camera,thing,x,z,tiles[x*map->height+z],
                                                   map->wallOrnamentCount))return 0;
                        fitting=(LateralSensor){x,z,thing};
                    }else if(fitting.thing!=thing || fitting.x!=x || fitting.z!=z)return 0;
                    break;
                }
                if(THING_GET_TYPE(thing)==THING_TYPE_TEXTSTRING){
                    int i=0;
                    while(i<recordCount && records[i].square!=index){
                        if(records[i].thing==thing)return 0;
                        i++;
                    }
                    if(i==recordCount){
                        if(recordCount>=4 || square!=0x30 ||
                           (scene && scene->sourceClass[z][x]!=1) ||
                           !lateral_pc34_pose(view,camera,fx,fz) ||
                           !lateral_mirror_record(view,thing) ||
                           !lateral_no_footprints(view,x,z,square))return 0;
                        records[i].square=index;records[i].thing=thing;recordCount++;
                    }else if(records[i].thing!=thing)return 0;
                }else if(THING_GET_TYPE(thing)==THING_TYPE_SENSOR){
                    if(found!=THING_NONE || !lateral_unmarked_sensors(view,thing,x,z,
                        tiles[x*map->height+z],sensors,&sensorCount))return 0;
                }else if(found==THING_NONE){
                    if(sensorCount || fitting.thing!=THING_NONE ||
                       F0512_DUNGEON_GetThingNext_Compat(things,thing)!=THING_ENDOFLIST)return 0;
                    int result=lateral_mesh(view,camera,thing,x,z,fx,fz,focal,mesh);
                    if(!result)return 0;
                    /* A group on the floor does not suppress F0172's
                     * ornament or footprints. Keep unmodelled marks fitted. */
                    if(result==LATERAL_ITEM_OUTSIDE ||
                       (mesh->sourceCreatureMesh && (mesh->sourceCreatureType==22 ||
                        (mesh->sourceCreatureType>=5 && mesh->sourceCreatureType<=8)))){
                        int mx,mz,elementType,ordinal;
                        float dx=x-view->world.party.mapX,dz=z-view->world.party.mapY;
                        int forward=(int)lroundf(dx*fx+dz*fz),side=(int)lroundf(dz*fx-dx*fz);
                        if((square!=0x30 && square!=0x38) ||
                           (scene && scene->sourceClass[z][x]!=1) ||
                           !lateral_no_footprints(view,x,z,square) ||
                           !M11_GameView_ProbeViewportRenderMetadata(view,forward,side,
                               &mx,&mz,&elementType,NULL,NULL,NULL,&ordinal) ||
                           mx!=x || mz!=z || elementType!=DUNGEON_ELEMENT_CORRIDOR || ordinal)return 0;
                    }
                    found=thing;meshX=x;meshZ=z;
                }else if(found!=thing || meshX!=x || meshZ!=z)return 0;
            }
            if(element==DUNGEON_ELEMENT_WALL)break;
            if(edgeX<edgeZ){x+=sx;edgeX+=deltaX;}
            else {z+=sz;edgeZ+=deltaZ;}
            if(step==2*DM1_MODERN_GRID_SIZE+1)return 0;
        }
    }
    if(scene && scene->carvedStone &&
       !lateral_stone_visible(view,camera,scene,map,tiles,scale,fx,fz,seen))return 0;
    if(recordCount)return !wallMismatch && fitting.thing==THING_NONE && !sensorCount &&
        found==THING_NONE && !pitCount && fakeWall<0 && portals[0]<0;
    if(fitting.thing!=THING_NONE && sensorCount){
        /* F0172 checks the decorated wall face and the adjacent floor
         * independently. Both chains must end after their first sensor. */
        const LateralSensor *plate=sensors;
        if(sensorCount!=1 || pitCount || fakeWall>=0 || portals[0]>=0 ||
           wallMismatch || found!=THING_NONE || !lateral_pc34_pose(view,camera,fx,fz) ||
           (scene && (scene->sourceClass[fitting.z][fitting.x]!=0 ||
                      scene->sourceClass[plate->z][plate->x]!=1)))return 0;
        int wallType=things->sensors[THING_GET_INDEX(fitting.thing)].sensorType;
        int floorType=things->sensors[THING_GET_INDEX(plate->thing)].sensorType;
        return (wallType==1 && floorType==3) || (wallType==4 && floorType==6);
    }
    if(pitCount && (fakeWall>=0 || portals[0]>=0))return 0;
    if(pitCount && sensorCount){
        /* PC34 F0172 resolves the cover and the unmarked corridor
         * independently. Map 7 has one bare 0x40 cover beside a C003
         * party plate or C006 generator. Recheck both on every frame. */
        const LateralSensor *plate=sensors;
        if(pitCount!=1 || tiles[pits[0]]!=0x40 || sensorCount!=1 ||
           (scene && scene->sourceClass[plate->z][plate->x]!=1))return 0;
        return !wallMismatch && fitting.thing==THING_NONE && found==THING_NONE;
    }
    if(fakeWall>=0 && sensorCount){
        /* PC34 DUNGEON.C F0172:2651-2682 resolves each square separately.
         * Require one unmarked plate with a single C003/C006 or a C003
         * pair. A live trigger can open the wall or add a new Thing. */
        const LateralSensor *plate=sensors;
        if(sensorCount>2 || (sensorCount==2 &&
           (sensors[1].x!=plate->x || sensors[1].z!=plate->z ||
            things->sensors[THING_GET_INDEX(plate->thing)].sensorType!=3 ||
            things->sensors[THING_GET_INDEX(sensors[1].thing)].sensorType!=3)))return 0;
        if(scene && (scene->sourceClass[plate->z][plate->x]!=1 ||
           scene->sourceClass[fakeWall%map->height][fakeWall/map->height]!=0))return 0;
        return !wallMismatch && fitting.thing==THING_NONE && found==THING_NONE;
    }
    if(pitCount || fakeWall>=0 || portals[0]>=0)
        return !wallMismatch && fitting.thing==THING_NONE && !sensorCount && found==THING_NONE;
    return !wallMismatch || (fitting.thing==THING_NONE && !sensorCount && found==THING_NONE &&
        !mesh->sourceCreatureMesh && !mesh->sourceItemMesh);
}

int M11_Dm1ModernLateralSourceVisible(const M11_GameViewState *view,
                                     const Dm1ModernCamera *camera)
{
    Dm1ModernPrimitive mesh[2]={0};
    return lateral_source_visible_at(view,camera,1,mesh,NULL,NULL);
}

int M11_Dm1ModernLateralScaleForHeight(int height)
{
    for(int scale=1;scale<DM1_LATERAL_GPU_MAX_SCALE;scale++)
        if(height<=LATERAL_H*scale)return scale;
    return DM1_LATERAL_GPU_MAX_SCALE;
}

static uint64_t lateral_hash(uint64_t hash,const void *data,size_t size)
{
    const uint8_t *p=(const uint8_t *)data;
    while(size--){hash^=*p++;hash*=UINT64_C(1099511628211);}
    return hash;
}

static uint64_t lateral_mesh_hash(uint64_t hash,const Dm1ModernPrimitive *mesh,
    int *count)
{
    int meshCount=mesh[1].sourceCreatureMesh?2:(mesh[0].sourceItemMesh || mesh[0].sourceCreatureMesh);
    hash=lateral_hash(hash,&meshCount,sizeof(meshCount));
    for(int i=0;i<meshCount;i++){
        hash=lateral_hash(hash,&mesh[i].x,sizeof(mesh[i].x));
        hash=lateral_hash(hash,&mesh[i].z,sizeof(mesh[i].z));
        hash=lateral_hash(hash,&mesh[i].sourceCreatureMesh,sizeof(mesh[i].sourceCreatureMesh));
        hash=lateral_hash(hash,&mesh[i].sourceCreatureType,sizeof(mesh[i].sourceCreatureType));
        hash=lateral_hash(hash,&mesh[i].sourceCreatureFacing,sizeof(mesh[i].sourceCreatureFacing));
        hash=lateral_hash(hash,&mesh[i].sourceOituProfileMirror,sizeof(mesh[i].sourceOituProfileMirror));
        hash=lateral_hash(hash,&mesh[i].creaturePhase,sizeof(mesh[i].creaturePhase));
        hash=lateral_hash(hash,&mesh[i].sourceItemType,sizeof(mesh[i].sourceItemType));
        hash=lateral_hash(hash,&mesh[i].sourceItemSubtype,sizeof(mesh[i].sourceItemSubtype));
    }
    *count=meshCount;
    return hash;
}

/* The strict walk above withholds both bands whenever a side ray meets
 * anything outside its reviewed list. FIRESTAFF_DM1_MODERN_SIDE_FILL=0
 * keeps that behaviour for the source comparisons. The default draws the
 * dungeon around the original viewport from the same map data instead.
 * Wall and floor ornaments, spells and Things without a Modern model
 * are left out of the bands. */
static int lateral_fill_requested(void)
{
    const char *value=getenv("FIRESTAFF_DM1_MODERN_SIDE_FILL");
    return !value || strcmp(value,"0");
}

enum { LATERAL_FILL_MESHES=48,LATERAL_GLIDE_SCALE=4 };

/* The side picture is drawn up to this column, and from its mirror image on.
 * Between them the page hides it, but a glide shows that too. */
static int lateral_inner(void)
{
    return M11_Dm1ModernGlide_WantsSide()?LATERAL_W/2:LATERAL_CENTER_X+LATERAL_MARGIN;
}

/* Where the walls beside the view go on, for the marks on them. */
static int lateral_beyond(void)
{
    return LATERAL_CENTER_X+(M11_Dm1ModernGlide_WantsSide()?SOURCE_W:320)-LATERAL_MARGIN;
}

typedef struct LateralFill {
    int count;
    int central; /* The first meshes come from the central view. */
    Dm1ModernPrimitive mesh[LATERAL_FILL_MESHES];
    uint32_t seen[DM1_MODERN_GRID_SIZE]; /* One bit per x in each z row. */
    uint32_t open[DM1_MODERN_GRID_SIZE]; /* Fake walls that are open now. */
    uint8_t thrown[PROJECTILE_LIST_CAPACITY]; /* Slots that have a model here. */
} LateralFill;

/* Slots whose model is among the central primitives. */
static uint8_t s_thrownSlots[PROJECTILE_LIST_CAPACITY];

/* The central mesh uses the same world camera. Reusing it in the bands
 * continues a creature or item that crosses the viewport edge. Its writer
 * mask only describes the central 224x136 page. */
static void lateral_fill_add(LateralFill *fill,const Dm1ModernPrimitive *source)
{
    if(fill->count>=LATERAL_FILL_MESHES || !(source->width>0.0f) || !(source->height>0.0f) ||
       !isfinite(source->x) || !isfinite(source->y) || !isfinite(source->z))return;
    Dm1ModernPrimitive p=*source;
    p.sprite=(Dm1ModernTexture){0};p.sourceVisibility=(Dm1ModernTexture){0};
    p.sourceMummyExtrusion=p.sourceCreatureVolume=0;
    p.hasPreviousCreaturePose=0;
    p.previousX=p.x;p.previousY=p.y;p.previousZ=p.z;
    fill->mesh[fill->count++]=p;
}

static float lateral_depth(const Dm1ModernCamera *camera,float fx,float fz,float x,float z)
{
    return (x-camera->x)*fx+(z-camera->z)*fz;
}

/* ReDMCSB GROUP.C F0145/F0147 supplies the cell and direction of each
 * member. DUNVIEW.C F0115:5314-5379 selects its image. Size the model from
 * the D1 image and stand it on the world floor, or at the height of its
 * G0224 coordinate set if it levitates (MOVESENS.C F0264). */
static void lateral_fill_group(const M11_GameViewState *view,const Dm1ModernCamera *camera,
    const struct DungeonMapDesc_Compat *map,unsigned short thing,int x,int z,
    float fx,float fz,float focal,float nearest,LateralFill *fill)
{
    const struct DungeonThings_Compat *things=view->world.things;
    int index=THING_GET_INDEX(thing),mapIndex=view->world.party.mapIndex;
    int party=view->world.party.direction&3;
    unsigned cells,directions;
    unsigned short attributes=0;
    if(!things->groups || index>=things->groupCount)return;
    int type=things->groups[index].creatureType,members=1+(things->groups[index].count&3);
    if(!dm1_v1_dungeon_get_group_cells_f0145_pc34(things,view->world.creatureAI,
          view->world.creatureAICount,view->world.partyMapIndex,mapIndex,index,&cells))
        cells=things->groups[index].cells;
    if(!dm1_v1_dungeon_get_group_directions_f0147_pc34(things,view->world.creatureAI,
          view->world.creatureAICount,view->world.partyMapIndex,mapIndex,index,&directions))
        directions=(things->groups[index].direction&3u)*0x55u;
    if(!dm1_v1_dungeon_get_creature_attributes_f0144_pc34(things,thing,&attributes))attributes=0;
    const struct CreatureAIState_Compat *active=NULL;
    for(int i=0;i<view->world.creatureAICount && i<GAMEWORLD_CREATURE_AI_CAPACITY;i++)
        if(view->world.creatureAI[i].reserved0==index &&
           view->world.creatureAI[i].groupMapIndex==mapIndex)active=&view->world.creatureAI[i];
    for(int i=0;i<members;i++){
        int facing=(int)((directions>>(2*i))&3u),mirror=0;
        int attacking=active && (active->aspect[i]&0x80);
        unsigned short w,h;
        unsigned graphic=M11_GameView_GetCreatureSpriteForView(type,0,facing,party,attacking,&mirror);
        if(!graphic || !M11_AssetLoader_QuerySize(&view->assetLoader,graphic,&w,&h) ||
           w<8 || w>224 || h<8 || h>136)continue;
        float ox=0.0f,oz=0.0f;
        if(cells!=0xffu){
            unsigned cell=(cells>>(2*i))&3u;
            ox=cell==1||cell==2?0.25f:-0.25f;
            oz=cell<2?-0.25f:0.25f;
            /* DEFS.H C1 half-square creatures fill two cells along
             * their own heading. */
            if((attributes&3u)==DM1_CREATURE_SIZE_HALF){
                if(facing&1)ox=0.0f;
                else oz=0.0f;
            }
        }
        Dm1ModernPrimitive p={0};
        p.kind=DM1_MODERN_CREATURE;p.materialId=6;
        p.sourceCreatureMesh=1;p.sourceCreatureType=(uint8_t)type;
        p.x=x+0.5f+ox;p.z=z+0.5f+oz;
        if(lateral_depth(camera,fx,fz,p.x,p.z)<nearest)continue;
        p.width=w/focal;p.height=h/focal;
        p.y=-0.5f+p.height*0.5f;
        int zx,ground,base;
        if(F0264_DM1_MOVE_IsLevitating_Compat(THING_TYPE_GROUP,attributes) &&
           M11_GameView_GetC3200CreatureZonePoint(0,0,1,0,&zx,&ground) &&
           M11_GameView_GetC3200CreatureZonePoint(M11_GameView_GetCreatureCoordinateSet(type),
                                                  0,1,0,&zx,&base) && base<ground)
            p.y+=fminf((ground-base)/focal,fmaxf(0.0f,0.98f-p.height));
        int drawn=dm1_modern_creature_draw_facing(type,facing,party,0,(int)graphic,mirror);
        p.sourceCreatureFacing=(uint8_t)(drawn>=0?drawn:facing);
        p.creaturePhase=progressive_creature_phase(view,thing,(int)i);
        p.creatureAttack=attacking?1.0f:0.0f;
        M11_Dm1CreatureHostPresentationReceipt draw={0};
        draw.valid=1;draw.creatureType=type;draw.groupThing=thing;
        draw.sourceMapIndex=mapIndex;draw.sourceMapX=x;draw.sourceMapY=z;
        draw.graphicsId=(int)graphic;draw.mirrored=mirror;
        draw.destinationW=draw.assetWidth=w;draw.destinationH=draw.assetHeight=h;
        /* Pick the front, profile or rear form as the central pass does. */
        if(type==5)p.sourceOituProfileMirror=(uint8_t)(mirror || graphic==602);
        else if(type==2)p.sourceOituProfileMirror=(uint8_t)(((p.sourceCreatureFacing+4-party)&3)<2);
        else if(type==3)p.creatureAttack=(float)dm1_modern_wizard_eye_pose(0,(int)graphic);
        else if(type==DM1_CREATURE_WATER_ELEMENTAL || m11_dm1_pc34_front_only(type))
            m11_dm1_pc34_front_pose(&p,&draw,party);
        else if(type==DM1_CREATURE_PAIN_RAT)m11_dm1_pc34_pain_rat_pose(&p,&draw);
        else if(type==14){
            p.creatureAttack=(float)m11_dm1_pc34_vexirk_cast((int)graphic);
            progressive_vexirk_palette(view,map,0,(int)graphic,&p);
        }
        else if(type==19)p.creatureAttack=(float)dm1_modern_materializer_cast((int)graphic);
        else if(type==DM1_CREATURE_STONE_GOLEM)m11_dm1_pc34_golem_pose(&p,&draw,0.0f);
        else if(type==DM1_CREATURE_SKELETON)m11_dm1_pc34_skeleton_pose(&p,&draw);
        else if(type==DM1_CREATURE_MUMMY)m11_dm1_pc34_mummy_pose(&p,&draw);
        else if(type==DM1_CREATURE_COUATL)m11_dm1_pc34_couatl_pose(&p,&draw);
        else if(type==DM1_CREATURE_TROLIN)m11_dm1_pc34_trolin_pose(&p,&draw);
        else if(type==DM1_CREATURE_ANIMATED_ARMOUR)m11_dm1_pc34_armour_pose(&p,&draw);
        p.creatureAttack=progressive_creature_strike(view,thing,(int)i,type,0,p.creatureAttack);
        p.bodyPixel=1.0f/focal;p.bodyFloor=p.y-p.height*0.5f;
        p.bodyStrike=progressive_creature_strike(view,thing,(int)i,type,1,attacking?1.0f:0.0f);
        lateral_fill_add(fill,&p);
    }
}

/* DUNVIEW.C F0115:4854-4933 draws every floor object with one front
 * image, in the quarter of its own cell. */
static int lateral_item_model(const M11_GameViewState *view,unsigned short thing,
    float focal,Dm1ModernPrimitive *p)
{
    const struct DungeonThings_Compat *things=view->world.things;
    unsigned type,subtype;
    unsigned short w,h;
    int raw=dm1_v1_dungeon_get_object_subtype_pc34(things,thing);
    if(raw<0)return 0;
    unsigned graphic=dm1_item_sprite_index(THING_GET_TYPE(thing),raw);
    memset(p,0,sizeof(*p));
    /* The scans lie as they do in the central view. */
    if(dm1_modern_item_identity(things,thing,graphic,&type,&subtype) &&
       M11_GameView_GetDm1ObjectPictureSize(view,graphic,&w,&h) && w && h){
        if(type==THING_TYPE_ARMOUR)subtype=dm1_modern_folded_twin((int)graphic,subtype);
        p->kind=DM1_MODERN_ITEM;p->materialId=13;
        p->sourceItemMesh=1;p->sourceItemType=(uint8_t)type;
        p->sourceItemSubtype=(uint8_t)subtype;
        p->sourceItemFacing=(uint8_t)((view->world.party.direction+2)&3);
        p->width=w/focal;p->height=h/focal;
        if(type==THING_TYPE_WEAPON?dm1_modern_fit_floor_weapon(p,graphic,2500,w,h,0):
           dm1_modern_fit_floor_scan(p,graphic,2500,w,h,0))return 1;
    }
    memset(p,0,sizeof(*p));
    if(!lateral_floor_model(view,thing,focal,p)){
        if(!dm1_modern_item_identity(things,thing,graphic,&type,&subtype) ||
           !dm1_modern_floor_item_import_checked(type,subtype) ||
           !M11_GameView_GetDm1ObjectPictureSize(view,graphic,&w,&h) ||
           !w || !h || w>96 || h>64)return 0;
        *p=(Dm1ModernPrimitive){0};
        p->kind=DM1_MODERN_ITEM;p->materialId=13;
        p->sourceItemMesh=1;p->sourceItemType=(uint8_t)type;
        p->sourceItemSubtype=(uint8_t)subtype;
        p->sourceItemFacing=(uint8_t)((view->world.party.direction+2)&3);
        p->width=w/focal;p->height=h/focal;
    }
    return 1;
}

static void lateral_fill_item(const M11_GameViewState *view,const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,unsigned short thing,int x,int z,int pile,int first,
    float fx,float fz,float focal,float nearest,LateralFill *fill)
{
    Dm1ModernPrimitive p;
    if(!lateral_item_model(view,thing,focal,&p))return;
    unsigned cell=THING_GET_CELL(thing);
    /* Keep the parts of a pile apart like the F0115 pile shifts. */
    static const float shift[5][2]={{0,0},{0.06f,0.04f},{-0.06f,0.05f},{0.05f,-0.05f},{-0.05f,-0.04f}};
    p.x=x+((cell==1||cell==2)?0.75f:0.25f)+shift[pile%5][0];
    p.z=z+(cell<2?0.25f:0.75f)+shift[pile%5][1];
    /* Stand in front of the things of the pile that it covers, as in
     * progressive_bind_items. */
    const float from=lateral_depth(camera,fx,fz,p.x,p.z),unit=1.0f+STONE_BACK;
    float depth=from;
    for(int k=first;scene->carvedStone && k<fill->count;k++){
        const Dm1ModernPrimitive *under=&fill->mesh[k];
        const float side=(p.z-under->z)*fx-(p.x-under->x)*fz;
        if(fabsf(side)>=0.5f*unit*(p.width+under->width))continue;
        depth=fminf(depth,lateral_depth(camera,fx,fz,under->x,under->z)-
                          0.5f*unit*fminf(under->width,under->height));
    }
    const float move=fminf(0.30f,from-depth);
    p.x-=move*fx;p.z-=move*fz;
    if(from-move<nearest)return;
    p.y=-0.5f+p.height*0.5f;
    lateral_fill_add(fill,&p);
}

/* Whether every thing in the alcove that a wall turns to the party has a
 * model. Otherwise the side bands show the original picture of them all. */
static int lateral_alcove_modelled(const M11_GameViewState *view,int x,int z,float focal)
{
    const struct DungeonThings_Compat *things=view->world.things;
    const int cell=(view->world.party.direction+2)&3;
    int found=0;
    if(!things)return 0;
    unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(view->world.dungeon,things,
        view->world.party.mapIndex,x,z);
    for(int guard=0;guard<64 && thing!=THING_NONE && thing!=THING_ENDOFLIST;guard++){
        const int type=THING_GET_TYPE(thing);
        Dm1ModernPrimitive p;
        if(type>=THING_TYPE_WEAPON && type<=THING_TYPE_JUNK && (int)THING_GET_CELL(thing)==cell){
            if(!lateral_item_model(view,thing,focal,&p))return 0;
            found=1;
        }
        thing=F0512_DUNGEON_GetThingNext_Compat(things,thing);
    }
    return found;
}

/* DUNVIEW.C F0115 with C2548: a thing in an alcove has 27 of 32 parts of its
 * size at the face of the wall ahead. That is 0.5 squares nearer than where
 * lateral_stone_mesh gives it its own size. The shelf is at row 88 of that
 * wall, and the horizon at line 37.1, where 0.518 squares lie between the eye
 * and the floor. */
static void lateral_fill_alcove(const M11_GameViewState *view,const Dm1ModernCamera *camera,
    unsigned short thing,int x,int z,int pile,float fx,float fz,float focal,LateralFill *fill)
{
    /* Each thing of a pile lies in front of the one before. */
    static const float shift[5]={0.0f,0.035f,-0.03f,0.055f,-0.05f};
    const float out=0.52f+0.04f*(pile%5);
    const float from=0.5f+STONE_BACK,share=27.0f/32.0f*from/(1.0f+STONE_BACK);
    Dm1ModernPrimitive p;
    if(!lateral_item_model(view,thing,focal,&p))return;
    p.x=x+0.5f-out*fx-fz*shift[pile%5];
    p.z=z+0.5f-out*fz+fx*shift[pile%5];
    const float depth=lateral_depth(camera,fx,fz,p.x,p.z);
    if(depth<LATERAL_STONE_NEAREST)return;
    /* Behind the view and the panel it must not move out into a band. */
    const float column=LATERAL_VIEW_CENTER+STONE_FOCAL*
        ((p.z-camera->z)*fx-(p.x-camera->x)*fz)/(depth+STONE_BACK);
    if(column>=LATERAL_CENTER_X && column<=LATERAL_CENTER_X+320)return;
    p.width*=share;p.height*=share;
    p.sourceItemShelf=1;
    p.y=-0.5f+0.5f*p.height+(0.518f*STONE_FOCAL-(88.0f-37.1f)*from)/((1.0f+STONE_BACK)*focal);
    lateral_fill_add(fill,&p);
}

/* Things in the air. F0115:5635-5900 draws the near half of D1 with the
 * bottom at line 48. Keep the size and height above the floor from there.
 * lateral_stone_mesh gives a picture its own size one square ahead, where
 * 0.518 squares lie between the eye and the floor, and the horizon is at
 * line 37.1. */
static void lateral_fill_thrown(const M11_GameViewState *view,const Dm1ModernCamera *camera,
    float fx,float fz,float focal,LateralFill *fill)
{
    const float from=0.75f+STONE_BACK,share=from/(1.0f+STONE_BACK);
    for(int slot=0;slot<PROJECTILE_LIST_CAPACITY;slot++){
        M11_Dm1ModernThrown shot;
        Dm1ModernPrimitive p;
        if(s_thrownSlots[slot]){fill->thrown[slot]=1;continue;}
        if(!M11_GameView_CopyDm1ModernThrown(view,slot,&shot) ||
           shot.mapX<0 || shot.mapY<0 || shot.mapX>=DM1_MODERN_GRID_SIZE ||
           shot.mapY>=DM1_MODERN_GRID_SIZE || !(fill->seen[shot.mapY]>>shot.mapX&1u) ||
           !lateral_item_model(view,shot.thing,focal,&p))continue;
        const float size=share*shot.scaleUnits/32.0f;
        p.x=shot.mapX+(shot.cell==1 || shot.cell==2?0.75f:0.25f);
        p.z=shot.mapY+(shot.cell<2?0.25f:0.75f);
        if(lateral_depth(camera,fx,fz,p.x,p.z)<0.5f)continue;
        if(shot.object){p.width*=size;p.height*=size;}
        else{
            const unsigned subtype=p.sourceItemSubtype;
            p.width=shot.width*size/focal;
            if(!dm1_modern_fit_flight(&p,subtype,shot.graphic,shot.width,shot.course,
                   shot.flips))continue;
            p.sourceItemFacing=(uint8_t)((view->world.party.direction+2)&3);
        }
        const float middle=48.0f-37.1f-0.5f*shot.height*shot.scaleUnits/32.0f;
        p.y=-0.5f+(0.518f*STONE_FOCAL-middle*from)/((1.0f+STONE_BACK)*focal);
        const int before=fill->count;
        lateral_fill_add(fill,&p);
        if(fill->count>before)fill->thrown[slot]=1;
    }
}

/* A Thing in the central draw list is only covered when its model
 * is among the central primitives. The source rectangles compress side
 * lanes, so compare the distance along the view and allow a wide offset. */
static int lateral_fill_covered(const Dm1ModernScene *scene,const Dm1ModernCamera *camera,
    int creature,int type,int subtype,int x,int z,float fx,float fz)
{
    float dx=x+0.5f-camera->x,dz=z+0.5f-camera->z;
    float depth=dx*fx+dz*fz,side=dz*fx-dx*fz;
    for(int i=0;i<scene->primitiveCount && i<DM1_MODERN_PRIMITIVE_CAPACITY;i++){
        const Dm1ModernPrimitive *p=&scene->primitives[i];
        if(creature?(!p->sourceCreatureMesh || p->sourceCreatureType!=type):
           (!p->sourceItemMesh || p->sourceItemType!=type || p->sourceItemSubtype!=subtype))continue;
        float px=p->x-camera->x,pz=p->z-camera->z;
        if(fabsf(px*fx+pz*fz-depth)<=0.6f && fabsf(pz*fx-px*fz-side)<=0.9f)return 1;
    }
    return 0;
}

/* Walk the visible squares of both bands on the source map. Things the
 * central view already drew come from its own list, never from here. */
static int lateral_fill_collect(const M11_GameViewState *view,const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,LateralFill *fill)
{
    memset(fill,0,sizeof(*fill));
    const struct DungeonDatState_Compat *d=view->world.dungeon;
    const struct DungeonThings_Compat *things=view->world.things;
    int mapIndex=view->world.party.mapIndex;
    if(!d || !d->loaded || !d->maps || !d->tiles || !things ||
       mapIndex<0 || mapIndex>=d->header.mapCount)return 0;
    const struct DungeonMapDesc_Compat *map=&d->maps[mapIndex];
    const unsigned char *tiles=d->tiles[mapIndex].squareData;
    if(!tiles || map->width<1 || map->height<1 || map->width>DM1_MODERN_GRID_SIZE ||
       map->height>DM1_MODERN_GRID_SIZE || !isfinite(camera->x) || !isfinite(camera->z) ||
       camera->x<0 || camera->z<0 || camera->x>=map->width || camera->z>=map->height ||
       !isfinite(camera->yawRadians) || !isfinite(camera->fieldOfViewRadians) ||
       camera->fieldOfViewRadians<=0.1f || camera->fieldOfViewRadians>=3.0f)return 0;
    float fx=cosf(camera->yawRadians),fz=sinf(camera->yawRadians);
    float focal=SOURCE_W/(2.0f*tanf(camera->fieldOfViewRadians*0.5f));
    const int whole=M11_Dm1ModernGlide_WantsSide();
    for(int x=0;x<map->width;x++)for(int z=0;z<map->height;z++){
        /* PC34 DUNGEON.C F0172:2651-2664. An open fake wall is a corridor. */
        unsigned char square=tiles[x*map->height+z];
        if((square&DUNGEON_SQUARE_MASK_TYPE)>>5==DUNGEON_ELEMENT_FAKEWALL &&
           !DM1_V1_Viewport_SquareIsWallLikePc34Compat(square))fill->open[z]|=1u<<x;
    }
    for(int px=0;px<LATERAL_W;px++){
        if(px>=LATERAL_CENTER_X && px<LATERAL_CENTER_X+(whole?SOURCE_W:320))continue;
        /* Walk the same rays as the camera that draws the bands. */
        float slope=((float)px+0.5f-LATERAL_VIEW_CENTER)/(scene->carvedStone?STONE_FOCAL:focal);
        float dx=fx-fz*slope,dz=fz+fx*slope,ox=camera->x,oz=camera->z;
        if(scene->carvedStone){
            float at=fminf((STONE_BACK-0.5f)*1.001f,0.4995f/fabsf(slope));
            ox+=dx*at-fx*STONE_BACK;oz+=dz*at-fz*STONE_BACK;
        }
        int x=(int)floorf(ox),z=(int)floorf(oz);
        int sx=dx<0?-1:1,sz=dz<0?-1:1;
        float deltaX=fabsf(dx)>0.00001f?fabsf(1.0f/dx):1.0e30f;
        float deltaZ=fabsf(dz)>0.00001f?fabsf(1.0f/dz):1.0e30f;
        float edgeX=(sx>0?x+1.0f-ox:ox-x)*deltaX;
        float edgeZ=(sz>0?z+1.0f-oz:oz-z)*deltaZ;
        for(int step=0;step<2*DM1_MODERN_GRID_SIZE+2;step++){
            if(x<0 || z<0 || x>=map->width || z>=map->height)break;
            if(step && scene->solid[z][x] && !(fill->open[z]>>x&1u) &&
               scene->sourceClass[z][x]!=4)break;
            if(step && scene->carvedStone && scene->sourceClass[z][x]==3)break;
            fill->seen[z]|=1u<<x;
            if(edgeX<edgeZ){x+=sx;edgeX+=deltaX;}
            else {z+=sz;edgeZ+=deltaZ;}
        }
    }
    static uint8_t scratch[SOURCE_W*SOURCE_H*4];
    unsigned short drawn[2*M11_DM1_CREATURE_DRAW_MAX];
    unsigned drawnCount=0;
    /* A list that belongs to another frame yields no receipts. */
    for(unsigned n=0;n<M11_DM1_CREATURE_DRAW_MAX;n++){
        M11_Dm1CreatureHostPresentationReceipt draw;
        M11_Dm1FloorItemHostPresentationReceipt item;
        unsigned w,h;
        if(n<M11_GameView_GetDm1CreatureDrawCount() &&
           M11_GameView_CopyDm1CreatureDrawProjectedRgba((M11_GameViewState *)view,n,&draw,
               scratch,sizeof(scratch),&w,&h))drawn[drawnCount++]=draw.groupThing;
        if(n<M11_GameView_GetDm1FloorItemDrawCount() &&
           M11_GameView_CopyDm1FloorItemDrawProjectedRgba((M11_GameViewState *)view,n,&item,
               scratch,sizeof(scratch),&w,&h))drawn[drawnCount++]=item.sourceThing;
    }
    for(int i=0;i<scene->primitiveCount && i<DM1_MODERN_PRIMITIVE_CAPACITY;i++){
        const Dm1ModernPrimitive *p=&scene->primitives[i];
        if(p->stonePlaced)continue;
        if((p->kind==DM1_MODERN_CREATURE && p->sourceCreatureMesh && p->materialId==6) ||
           (p->kind==DM1_MODERN_ITEM && p->sourceItemMesh && p->materialId==13))
            lateral_fill_add(fill,p);
    }
    fill->central=fill->count;
    if(scene->carvedStone)lateral_fill_thrown(view,camera,fx,fz,focal,fill);
    const float nearest=scene->carvedStone?LATERAL_STONE_NEAREST:0.5f;
    /* Nearest squares first, so the bound only drops distant Things. */
    int cx=(int)camera->x,cz=(int)camera->z;
    for(int ring=0;ring<DM1_MODERN_GRID_SIZE;ring++)
    for(int z=cz-ring;z<=cz+ring;z++)for(int x=cx-ring;x<=cx+ring;x++){
        if((abs(x-cx)!=ring && abs(z-cz)!=ring) || x<0 || z<0 ||
           x>=map->width || z>=map->height || !(fill->seen[z]>>x&1u))continue;
        /* F0128 draws Things up to three squares ahead. Further away the middle
         * view shows none, so one in a band would be cut at its edge. */
        if(scene->carvedStone && lroundf((x-cx)*fx+(z-cz)*fz)>3)continue;
        unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(d,things,mapIndex,x,z);
        int pile[4]={0};
        const int first=fill->count;
        for(int guard=0;guard<64 && thing!=THING_NONE && thing!=THING_ENDOFLIST;guard++){
            int type=THING_GET_TYPE(thing),index=THING_GET_INDEX(thing),central=0;
            for(unsigned n=0;n<drawnCount && !central;n++)central=drawn[n]==thing;
            if(type==THING_TYPE_GROUP){
                if(things->groups && index<things->groupCount &&
                   !(central && lateral_fill_covered(scene,camera,1,
                       things->groups[index].creatureType,0,x,z,fx,fz)))
                    lateral_fill_group(view,camera,map,thing,x,z,fx,fz,focal,nearest,fill);
            }else if(type>=THING_TYPE_WEAPON && type<=THING_TYPE_JUNK){
                int raw=dm1_v1_dungeon_get_object_subtype_pc34(things,thing);
                if(!(central && lateral_fill_covered(scene,camera,0,type,raw,x,z,fx,fz)))
                    lateral_fill_item(view,scene,camera,thing,x,z,pile[THING_GET_CELL(thing)]++,
                                      first,fx,fz,focal,nearest,fill);
            }
            thing=F0512_DUNGEON_GetThingNext_Compat(things,thing);
        }
    }
    for(int r=0;scene->carvedStone && r<scene->roomCount;r++){
        const int x=scene->room[r].x,z=scene->room[r].z;
        const int cell=(view->world.party.direction+2)&3;
        if(scene->room[r].kind>3 || scene->room[r].face!=cell ||
           !lateral_alcove_modelled(view,x,z,focal))continue;
        unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(d,things,mapIndex,x,z);
        for(int guard=0,pile=0;guard<64 && thing!=THING_NONE && thing!=THING_ENDOFLIST;guard++){
            const int type=THING_GET_TYPE(thing);
            int central=0;
            for(unsigned n=0;n<drawnCount && !central;n++)central=drawn[n]==thing;
            if(type>=THING_TYPE_WEAPON && type<=THING_TYPE_JUNK &&
               (int)THING_GET_CELL(thing)==cell){
                const int raw=dm1_v1_dungeon_get_object_subtype_pc34(things,thing);
                if(!(central && lateral_fill_covered(scene,camera,0,type,raw,
                         x-(int)lroundf(fx),z-(int)lroundf(fz),fx,fz)))
                    lateral_fill_alcove(view,camera,thing,x,z,pile,fx,fz,focal,fill);
                pile++;
            }
            thing=F0512_DUNGEON_GetThingNext_Compat(things,thing);
        }
    }
    return 1;
}

/* PC34 draws a few pixels of a creature on the square beside the party
 * (DUNVIEW.C F0125/F0126). In a carved view the whole body stands there, as
 * in the side views. Returns the number of sprites that it replaces. */
static int progressive_bind_beside(const M11_GameViewState *view,
    const struct DungeonMapDesc_Compat *map,const Dm1ModernCamera *camera,
    Dm1ModernScene *scene,uint8_t *bound)
{
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    static LateralFill fill;
    static uint8_t all[SOURCE_W*SOURCE_H*4];
    const struct DungeonThings_Compat *things=view->world.things;
    const int right=(view->world.party.direction+1)&3;
    const float fx=cosf(camera->yawRadians),fz=sinf(camera->yawRadians);
    const float focal=SOURCE_W/(2.0f*tanf(camera->fieldOfViewRadians*0.5f));
    int replaced=0;
    if(!things || !things->groups)return 0;
    memset(all,255,sizeof(all));
    for(int side=-1;side<=1;side+=2){
        const int x=view->world.party.mapX+side*dx[right];
        const int z=view->world.party.mapY+side*dy[right];
        if(x<0 || z<0 || x>=map->width || z>=map->height || scene->solid[z][x])continue;
        unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(view->world.dungeon,
            things,view->world.party.mapIndex,x,z);
        for(int guard=0;guard<64 && thing!=THING_NONE && thing!=THING_ENDOFLIST &&
                        THING_GET_TYPE(thing)!=THING_TYPE_GROUP;guard++)
            thing=F0512_DUNGEON_GetThingNext_Compat(things,thing);
        if(thing==THING_NONE || thing==THING_ENDOFLIST ||
           THING_GET_TYPE(thing)!=THING_TYPE_GROUP)continue;
        fill.count=0;
        lateral_fill_group(view,camera,map,thing,x,z,fx,fz,focal,LATERAL_STONE_NEAREST,&fill);
        int added=0;
        for(int i=0;i<fill.count;i++){
            Dm1ModernPrimitive p=fill.mesh[i];
            if(!lateral_stone_mesh(camera,&p,0))continue;
            /* Nothing stands nearer. Move the body along its sight lines in
             * front of a wall ahead, which the physical camera has at 0.5. */
            const float nearer=0.45f;
            p.x=p.previousX=camera->x+nearer*(p.x-camera->x);
            p.z=p.previousZ=camera->z+nearer*(p.z-camera->z);
            p.y*=nearer;p.previousY=p.y;
            p.width*=nearer;p.height*=nearer;
            p.bodyFloor*=nearer;p.bodyPixel*=nearer;
            p.stonePlaced=1;
            p.sprite=(Dm1ModernTexture){all,1,1,4};p.sourceMaskY=VIEW_Y;
            p.sourceVisibility=(Dm1ModernTexture){all,SOURCE_W,SOURCE_H,SOURCE_W*4};
            added+=dm1_modern_scene_add_primitive(scene,&p)!=0;
        }
        for(unsigned n=0;added && n<M11_DM1_CREATURE_DRAW_MAX &&
                         n<M11_GameView_GetDm1CreatureDrawCount();n++){
            M11_Dm1CreatureHostPresentationReceipt draw;
            static uint8_t scratch[SOURCE_W*SOURCE_H*4];
            unsigned w,h;
            if(bound[n] || !M11_GameView_CopyDm1CreatureDrawProjectedRgba(
                   (M11_GameViewState *)view,n,&draw,scratch,sizeof(scratch),&w,&h) ||
               draw.groupThing!=thing)continue;
            bound[n]=1u;replaced++;
        }
    }
    return replaced;
}

static int progressive_visible_field(const struct DungeonMapDesc_Compat *map,
    const struct DungeonMapTiles_Compat *tiles,int x,int y);

/* The nearest open, visible teleporters (ReDMCSB DUNGEON.C F0172). */
static void progressive_field_lights(const M11_GameViewState *view,const Dm1ModernCamera *camera,
    Dm1ModernScene *scene,int own)
{
    const struct DungeonDatState_Compat *d=view->world.dungeon;
    const int mapIndex=view->world.party.mapIndex,cx=(int)camera->x,cz=(int)camera->z;
    for(int away=0;away<=4;away++)for(int z=cz-away;z<=cz+away;z++)for(int x=cx-away;x<=cx+away;x++){
        if(abs(x-cx)!=away && abs(z-cz)!=away)continue;
        if(scene->fireCount+own>=DM1_MODERN_FIRES)return;
        if(!progressive_visible_field(&d->maps[mapIndex],&d->tiles[mapIndex],x,z))continue;
        /* Behind the party it lights nothing in the view. */
        if((x+0.5f-camera->x)*cosf(camera->yawRadians)+
           (z+0.5f-camera->z)*sinf(camera->yawRadians)<-0.6f)continue;
        field_glow(x+0.5f,z+0.5f,scene->fireAt[scene->fireCount],scene->fireColor[scene->fireCount]);
        scene->fireCount++;
    }
}

/* Burning creatures beside the view light the stone inside it too. The view
 * and the bands share this list, or the glow ends at the edge between them.
 * The view's own flames come from its primitives in fire_lights. */
static void progressive_side_fires(const M11_GameViewState *view,const Dm1ModernCamera *camera,
    Dm1ModernScene *scene)
{
    enum { REACH=5 };
    static LateralFill fill;
    const struct DungeonThings_Compat *things=view->world.things;
    const struct DungeonDatState_Compat *d=view->world.dungeon;
    const int mapIndex=view->world.party.mapIndex,cx=(int)camera->x,cz=(int)camera->z;
    int burning=0,own=0;
    scene->fireCount=0;
    if(!d || !d->maps || !things || !things->groups || mapIndex<0 || mapIndex>=d->header.mapCount)return;
    /* Most maps have none, so look before the rays are cast. */
    for(int z=cz-REACH;z<=cz+REACH;z++)for(int x=cx-REACH;x<=cx+REACH;x++){
        if(x<0 || z<0 || x>=d->maps[mapIndex].width || z>=d->maps[mapIndex].height)continue;
        unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(d,things,mapIndex,x,z);
        for(int guard=0;guard<64 && thing!=THING_NONE && thing!=THING_ENDOFLIST;guard++){
            const int index=THING_GET_INDEX(thing);
            if(THING_GET_TYPE(thing)==THING_TYPE_GROUP && index<things->groupCount)
                burning|=things->groups[index].creatureType==DM1_CREATURE_BLACK_FLAME ||
                         things->groups[index].creatureType==19;
            thing=F0512_DUNGEON_GetThingNext_Compat(things,thing);
        }
    }
    for(int i=0;i<scene->primitiveCount;i++)own+=creature_volume(&scene->primitives[i])>=0;
    if(!burning || !lateral_fill_collect(view,scene,camera,&fill)){
        progressive_field_lights(view,camera,scene,own);
        return;
    }
    for(int i=fill.central;i<fill.count && scene->fireCount+own<DM1_MODERN_FIRES;i++){
        const int kind=creature_volume(&fill.mesh[i]);
        if(kind<0)continue;
        fire_glow(kind,fill.mesh[i].x,fill.mesh[i].z,0.0f,
                  scene->fireAt[scene->fireCount],scene->fireColor[scene->fireCount]);
        scene->fireCount++;
    }
    progressive_field_lights(view,camera,scene,own);
}

static uint64_t lateral_fill_hash(uint64_t hash,const Dm1ModernScene *scene,const LateralFill *fill)
{
    hash=lateral_hash(hash,&fill->count,sizeof(fill->count));
    hash=lateral_hash(hash,&fill->central,sizeof(fill->central));
    hash=lateral_hash(hash,fill->open,sizeof(fill->open));
    for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++)
        if(scene->sourceClass[z][x]==4){
            uint8_t door[4]={(uint8_t)x,(uint8_t)z,scene->sourceDoor[z][x].present,
                             scene->sourceDoor[z][x].rawSquare};
            hash=lateral_hash(hash,door,sizeof(door));
        }
#define MESH_FIELD(field) hash=lateral_hash(hash,&p->field,sizeof(p->field))
    for(int i=0;i<fill->count;i++){
        const Dm1ModernPrimitive *p=&fill->mesh[i];
        MESH_FIELD(kind);MESH_FIELD(x);MESH_FIELD(y);MESH_FIELD(z);
        MESH_FIELD(width);MESH_FIELD(height);MESH_FIELD(sourceCreatureType);
        MESH_FIELD(sourceCreatureFacing);MESH_FIELD(sourceOituProfileMirror);
        MESH_FIELD(creaturePhase);MESH_FIELD(creatureAttack);
        MESH_FIELD(sourceCouatlForm);MESH_FIELD(sourceTrolinForm);
        MESH_FIELD(sourceArmourForm);MESH_FIELD(sourceSkeletonForm);
        MESH_FIELD(sourceGolemForm);MESH_FIELD(sourceMaterializerForm);
        MESH_FIELD(sourceVexirkPaletteValid);MESH_FIELD(sourceVexirkRobeRgb6);
        MESH_FIELD(sourceItemType);MESH_FIELD(sourceItemSubtype);
        MESH_FIELD(sourceItemFacing);MESH_FIELD(sourceItemMirror);
        MESH_FIELD(sourceItemDisplayTilt);MESH_FIELD(sourceItemGreavesFloor);
        MESH_FIELD(sourceItemNeutralLoss);MESH_FIELD(sourceItemFlight);
        MESH_FIELD(sourceItemShelf);
        MESH_FIELD(bodyPixel);MESH_FIELD(bodyFloor);MESH_FIELD(bodyStrike);
    }
#undef MESH_FIELD
    return hash;
}

/* The central ceiling takes its light from the source picture (G79 through
 * ReDMCSB DUNVIEW.C F0098), which has no pixels in the bands. Carry the mean
 * light of its near rows over, so both ceilings are equally bright. */
static float lateral_fill_ceiling(const Dm1ModernScene *scene)
{
    const uint8_t *owner=scene->sourceSurfaceOwner;
    const uint8_t *luma=scene->sourceSurfaceLuminance?scene->sourceSurfaceLuminance:
        scene->sourcePlaneLuminance;
    float reference=dm1_modern_ceiling_reference(scene),sum=0.0f;
    int stride=scene->sourceSurfaceOwnerStride,count=0;
    if(!scene->sourceCeilingLight || !owner || !luma || stride<SOURCE_W ||
       !(reference>0.0f))return scene->sourceCeilingBounce;
    for(int y=0;y<16;y++)for(int x=0;x<SOURCE_W;x++)if(owner[y*stride+x]==3){
        sum+=scene->srgbToLinear[luma[y*stride+x]];
        count++;
    }
    if(!count)return scene->sourceCeilingBounce;
    /* The scene is tone mapped afterwards. Undo that curve first, as the
     * central ceiling does in dm1_modern_gl.c. */
    float y=sum/(float)count,a=2.51f-2.43f*y,b=0.03f-0.59f*y;
    return (-b+sqrtf(b*b+4.0f*a*0.14f*y))/(2.0f*a)/reference;
}

/* DEFS.H DOOR.Vertical: this door rises. */
static int lateral_door_vertical(const M11_GameViewState *view,int x,int z)
{
    const struct DungeonThings_Compat *things=view->world.things;
    unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(view->world.dungeon,things,
        view->world.party.mapIndex,x,z);
    for(int guard=0;guard<64 && thing!=THING_NONE && thing!=THING_ENDOFLIST;guard++){
        const unsigned index=THING_GET_INDEX(thing);
        if(THING_GET_TYPE(thing)==THING_TYPE_DOOR && things->doors &&
           index<(unsigned)things->doorCount)return things->doors[index].vertical!=0;
        thing=F0512_DUNGEON_GetThingNext_Compat(things,thing);
    }
    return 0;
}

/* dm1_modern_scene_prepare_lateral drops the central door art together
 * with its screen masks. The state and orientation are map data and keep
 * a door seen from the side open to view (DUNGEON.C F0172:2698-2703). */
static void lateral_fill_terrain(const M11_GameViewState *view,const Dm1ModernScene *scene,
    const LateralFill *fill,Dm1ModernScene *workspace)
{
    const struct DungeonDatState_Compat *d=view->world.dungeon;
    const int mapIndex=view->world.party.mapIndex;
    const struct DungeonMapDesc_Compat *map=&d->maps[mapIndex];
    const unsigned char *tiles=d->tiles[mapIndex].squareData;
    workspace->lateralWorld=1;
    /* An open or a broken door keeps its frame (DUNVIEW.C F0124:7887-7892). */
    for(int x=0;x<map->width;x++)for(int z=0;z<map->height;z++){
        const unsigned char square=tiles[x*map->height+z];
        if(scene->carvedStone && (square&DUNGEON_SQUARE_MASK_TYPE)>>5==DUNGEON_ELEMENT_STAIRS){
            /* The party stands on the floor of its own flight. */
            const int own=x==view->world.party.mapX && z==view->world.party.mapY;
            workspace->solid[z][x]=!own;
            workspace->sourceClass[z][x]=(uint8_t)own;
            continue;
        }
        if((square&DUNGEON_SQUARE_MASK_TYPE)>>5!=DUNGEON_ELEMENT_DOOR)continue;
        if((square&7u)==0u || (square&7u)==5u){
            workspace->solid[z][x]=1;
            workspace->sourceClass[z][x]=4;
            workspace->sourceDoor[z][x]=(Dm1ModernSourceDoor){.present=1,.rawSquare=square};
            continue;
        }
        workspace->sourceDoor[z][x].vertical=(uint8_t)lateral_door_vertical(view,x,z);
    }
    for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++){
        if(scene->sourceClass[z][x]==4){
            workspace->sourceDoor[z][x].present=scene->sourceDoor[z][x].present;
            workspace->sourceDoor[z][x].rawSquare=scene->sourceDoor[z][x].rawSquare;
        }
        if(fill->open[z]>>x&1u){
            workspace->solid[z][x]=0;
            workspace->sourceClass[z][x]=1;
        }
    }
    /* DUNVIEW.C draws the end of the wall D3L a few pixels inside the view.
     * In perspective it ends two pixels outside, which left a thin post in the
     * left band beside the gap of the view. Nothing else of that square shows
     * there. */
    if(scene->carvedStone){
        static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
        const int ahead=view->world.party.direction&3,left=(ahead+3)&3;
        const int x=view->world.party.mapX+3*dx[ahead]+dx[left];
        const int z=view->world.party.mapY+3*dy[ahead]+dy[left];
        const int nx=x+dx[left],nz=z+dy[left];
        if(x>=0 && z>=0 && x<map->width && z<map->height &&
           nx>=0 && nz>=0 && nx<map->width && nz<map->height &&
           workspace->solid[z][x] && workspace->sourceClass[z][x]!=4 &&
           !workspace->solid[nz][nx]){
            workspace->solid[z][x]=0;
            workspace->sourceClass[z][x]=1;
        }
    }
}

static void progressive_torch_tone(uint8_t color[4]);

/* The wall faces with a fitting or a text that the bands can show. */
enum { SIDE_FACES=96 };
typedef struct SideFace {
    int x,z,face,forward,side; unsigned key;
    float field,fieldAlong; /* Where the ray enters a teleporter, or 0. */
    float door,doorAlong;   /* Where it meets the first door leaf, or 0. */
    float way,wayAlong;     /* The same for the first open doorway. */
    int doorX,doorZ;
} SideFace;
enum { SIDE_FLOORS=48, SIDE_DOORS=32 };
typedef struct SideFaces {
    int count; SideFace face[SIDE_FACES];
    int floors; SideFace floor[SIDE_FLOORS]; /* Squares with a floor ornament. */
    int doors; SideFace door[SIDE_DOORS]; Dm1ModernSideDoor leaf[SIDE_DOORS];
    int ways; /* Whether an open doorway shows. */
} SideFaces;

/* Follow the ray of one column of the stone camera to the first wall or
 * closed door. Returns 0 if no wall face is there. With through set, a ray
 * also passes the opening of a partly open door. The leaf has its own
 * material tag, so nothing is painted on it. */
static int lateral_stone_ray(const M11_GameViewState *view,const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,const LateralFill *fill,int through,float column,
    float *depth,float *along,SideFace *hit)
{
    const int map=view->world.party.mapIndex,direction=view->world.party.direction&3;
    const int width=view->world.dungeon->maps[map].width;
    const int height=view->world.dungeon->maps[map].height;
    const unsigned char *tiles=view->world.dungeon->tiles[map].squareData;
    const float fx=cosf(camera->yawRadians),fz=sinf(camera->yawRadians);
    const float slope=(column-LATERAL_VIEW_CENTER)/STONE_FOCAL;
    const float dx=fx-fz*slope,dz=fz+fx*slope;
    const float at=fminf((STONE_BACK-0.5f)*1.001f,0.4995f/fmaxf(fabsf(slope),1.0e-4f));
    const float ox=camera->x+dx*at-fx*STONE_BACK,oz=camera->z+dz*at-fz*STONE_BACK;
    int x=(int)floorf(ox),z=(int)floorf(oz),alongX=0;
    const int sx=dx<0?-1:1,sz=dz<0?-1:1;
    const float deltaX=fabsf(dx)>0.00001f?fabsf(1.0f/dx):1.0e30f;
    const float deltaZ=fabsf(dz)>0.00001f?fabsf(1.0f/dz):1.0e30f;
    float edgeX=(sx>0?x+1.0f-ox:ox-x)*deltaX,edgeZ=(sz>0?z+1.0f-oz:oz-z)*deltaZ,far=0.0f;
    *depth=1.0e6f;
    hit->field=hit->door=hit->way=0.0f;
    for(int step=0;step<2*DM1_MODERN_GRID_SIZE+2;step++){
        const int outside=x<0 || z<0 || x>=width || z>=height;
        const int door=!outside &&
            (tiles[x*height+z]&DUNGEON_SQUARE_MASK_TYPE)>>5==DUNGEON_ELEMENT_DOOR;
        /* A flight of stairs closes the corridor with its own front. */
        const int stairs=!outside && scene->sourceClass[z][x]==3;
        if(step && (outside || stairs ||
           (scene->solid[z][x] && !(fill->open[z]>>x&1u) && !door))){
            *depth=at+far;
            /* Looking along +x is east, along +z south. */
            const int looking=alongX?(sx>0?1:3):(sz>0?2:0);
            const int px=x-(int)floorf(camera->x),pz=z-(int)floorf(camera->z);
            static const int stepX[4]={0,1,0,-1},stepZ[4]={-1,0,1,0};
            const int right=(looking+1)&3;
            *along=(ox+dx*far-x-0.5f)*stepX[right]+(oz+dz*far-z-0.5f)*stepZ[right]+0.5f;
            hit->x=x;hit->z=z;
            hit->face=((looking-direction+1)&3)-1;
            hit->forward=px*stepX[direction]+pz*stepZ[direction];
            hit->side=pz*stepX[direction]-px*stepZ[direction];
            return hit->face<=1;
        }
        /* DUNGEON.C F0172 shows a teleporter that is open and visible. */
        if(step && !outside && hit->field<=0.0f && (tiles[x*height+z]&0xecu)==0xacu){
            hit->field=at+far;
            hit->fieldAlong=alongX?(oz+dz*far-z)*(float)sx+(sx<0?1.0f:0.0f)
                                  :(sz<0?ox+dx*far-x:1.0f-(ox+dx*far-x));
            hit->x=x;hit->z=z;
        }
        const float next=fminf(edgeX,edgeZ);
        /* F0172 shows a door from its side as a corridor. */
        if(step && door && ((tiles[x*height+z]&8u)!=0u)==((direction&1)==0)){
            const int state=tiles[x*height+z]&7;
            const float ahead=(direction==1?x+0.5f-ox:direction==3?ox-x-0.5f:
                               direction==2?z+0.5f-oz:oz-z-0.5f);
            if(ahead>=far && ahead<=next){
                const float across=direction&1?oz+dz*ahead-z:ox+dx*ahead-x;
                if(!state && hit->way<=0.0f && hit->door<=0.0f){
                    hit->way=at+ahead;
                    hit->wayAlong=direction>=2?1.0f-across:across;
                }
                /* An open door counts where its button can be. */
                if((state || across<0.13f || across>0.87f) && hit->door<=0.0f){
                    hit->door=at+ahead;
                    hit->doorAlong=direction>=2?1.0f-across:across;
                    hit->doorX=x;hit->doorZ=z;
                }
                if((state==4 && through<2) || across<0.13f || across>0.87f ||
                   (!through && state>=1 && state<=3)){
                    *depth=at+ahead;
                    return 0;
                }
            }
        }
        far=next;
        alongX=edgeX<edgeZ;
        if(alongX){x+=sx;edgeX+=deltaX;}
        else {z+=sz;edgeZ+=deltaZ;}
    }
    return 0;
}

static int lateral_face_index(const SideFaces *faces,const SideFace *hit)
{
    for(int i=0;i<faces->count;i++)if(faces->face[i].x==hit->x &&
        faces->face[i].z==hit->z && faces->face[i].face==hit->face)return i;
    return -1;
}

static int lateral_door_index(const SideFaces *faces,const SideFace *hit)
{
    for(int i=0;i<faces->doors;i++)
        if(faces->door[i].x==hit->doorX && faces->door[i].z==hit->doorZ)return i;
    return -1;
}

/* Note a door that a band can show, with its panel art. */
static void lateral_collect_door(const M11_GameViewState *view,
    const Dm1ModernCamera *camera,const SideFace *hit,SideFaces *faces)
{
    static const int stepX[4]={0,1,0,-1},stepZ[4]={-1,0,1,0};
    const int direction=view->world.party.direction&3,map=view->world.party.mapIndex;
    faces->ways|=hit->way>0.0f;
    if(hit->door<=0.0f || faces->doors>=SIDE_DOORS || lateral_door_index(faces,hit)>=0)return;
    const int x=hit->doorX,z=hit->doorZ;
    const int px=x-(int)floorf(camera->x),pz=z-(int)floorf(camera->z);
    SideFace door={0};
    int seeThrough=0;
    door.x=x;door.z=z;
    door.forward=px*stepX[direction]+pz*stepZ[direction];
    door.side=pz*stepX[direction]-px*stepZ[direction];
    door.key=M11_GameView_DrawDm1ModernDoorPanel(view,door.forward,door.side,NULL,&seeThrough);
    const int state=view->world.dungeon->tiles[map].squareData[
        x*view->world.dungeon->maps[map].height+z]&7;
    Dm1ModernSideDoor *leaf=&faces->leaf[faces->doors];
    leaf->button=(uint8_t)M11_GameView_DrawDm1ModernDoorButton(view,door.forward,door.side,NULL);
    if(leaf->button)door.key|=0x80000000u;
    leaf->closed=state<4?0.25f*state:1.0f;
    leaf->vertical=(uint8_t)lateral_door_vertical(view,x,z);
    leaf->seeThrough=(uint8_t)seeThrough;
    leaf->beams=(door.key&255u)==1u+DM1_MODERN_DOOR_BEAMS;
    faces->door[faces->doors++]=door;
}

static void lateral_collect_faces(const M11_GameViewState *view,const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,const LateralFill *fill,SideFaces *faces)
{
    faces->count=faces->doors=faces->ways=0;
    for(int px=0;px<2*LATERAL_W;px++){
        float depth,along;
        SideFace hit;
        if(px==2*(LATERAL_CENTER_X+LATERAL_MARGIN))px=2*lateral_beyond();
        const int wall=lateral_stone_ray(view,scene,camera,fill,1,0.5f*px+0.25f,
                                         &depth,&along,&hit);
        lateral_collect_door(view,camera,&hit,faces);
        if(!wall ||
           lateral_face_index(faces,&hit)>=0 || faces->count>=SIDE_FACES)continue;
        hit.key=M11_GameView_DrawDm1ModernWallFace(view,hit.forward,hit.side,hit.face,NULL);
        faces->face[faces->count++]=hit;
    }
    faces->floors=0;
    for(int forward=0;forward<DM1_SIDE_FLOOR_AHEAD;forward++)
    for(int side=-DM1_SIDE_FLOOR_LANES;side<=DM1_SIDE_FLOOR_LANES;side++){
        const unsigned key=M11_GameView_DrawDm1ModernFloorMark(view,forward,side,NULL);
        if(!key || faces->floors>=SIDE_FLOORS)continue;
        faces->floor[faces->floors++]=(SideFace){0,0,0,forward,side,key,0.0f,0.0f};
    }
}

/* The kind of niche or stairs that a wall face opens into, or 0
 * (dm1_modern_room_gl.inc). */
static int modern_room_kind(unsigned key)
{
    if(key>=DM1_MODERN_FACE_STAIRS)return key&1u?4:5;
    if(key>=DM1_MODERN_FACE_TEXT)return 0;
    const unsigned global=key&0xfffu;
    return global>=2u && global<=4u?(int)global-1:0;
}

/* List the faces with real depth that the stone camera can see in the view
 * and in the side bands. Columns gets the kind that each view column shows. */
static void modern_collect_rooms(const M11_GameViewState *view,Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,uint8_t columns[SOURCE_W])
{
    static LateralFill none;
    const int direction=view->world.party.direction&3;
    const struct DungeonMapDesc_Compat *map=
        &view->world.dungeon->maps[view->world.party.mapIndex];
    const int cellX=(int)floorf(camera->x),cellZ=(int)floorf(camera->z);
    scene->roomCount=scene->stairRail=0;
    memset(columns,0,SOURCE_W);
    /* F0127 draws the rails of D0C when the party looks along the stairs. */
    if(cellX>=0 && cellZ>=0 && cellX<map->width && cellZ<map->height){
        const unsigned char square=view->world.dungeon->tiles[
            view->world.party.mapIndex].squareData[cellX*map->height+cellZ];
        if(square>>5==DUNGEON_ELEMENT_STAIRS && ((square>>3)&1)!=(direction&1))
            scene->stairRail=square&4?1:-1;
    }
    for(int px=0;px<2*LATERAL_W;px++){
        float depth,along;
        SideFace hit;
        if(!lateral_stone_ray(view,scene,camera,&none,2,0.5f*px+0.25f,&depth,&along,&hit))continue;
        const int face=(direction+hit.face+2)&3;
        int at=0;
        while(at<scene->roomCount && (scene->room[at].x!=hit.x || scene->room[at].z!=hit.z ||
              scene->room[at].face!=face))at++;
        if(at==scene->roomCount){
            const int kind=at<DM1_MODERN_ROOMS?modern_room_kind(M11_GameView_DrawDm1ModernWallFace(
                view,hit.forward,hit.side,hit.face,NULL)):0;
            if(!kind)continue;
            scene->room[at].x=(int16_t)hit.x;scene->room[at].z=(int16_t)hit.z;
            scene->room[at].face=(uint8_t)face;scene->room[at].kind=(uint8_t)kind;
            scene->roomCount++;
        }
        /* The frames of the source differ from the camera by a few pixels. */
        for(int x=px/2-LATERAL_CENTER_X-3;x<=px/2-LATERAL_CENTER_X+3;x++)
            if(x>=0 && x<SOURCE_W)columns[x]=scene->room[at].kind;
    }
}

/* The kind of model that replaces the fitting of a wall face, or 0. */
static unsigned modern_fitting_kind(unsigned key)
{
    return key && key<DM1_MODERN_FACE_TEXT?dm1_modern_fitting_kind((int)(key&0xfffu)-1):0u;
}

/* List the modelled fittings (dm1_modern_fittings.h) that the stone camera
 * can see in the view and in the side bands. */
static void modern_collect_fittings(const M11_GameViewState *view,Dm1ModernScene *scene,
    const Dm1ModernCamera *camera)
{
    static LateralFill none;
    static uint8_t page[SOURCE_W*SOURCE_H];
    const int direction=view->world.party.direction&3;
    int lastX=-1,lastZ=-1,lastFace=-1;
    scene->fittingCount=0;
    memset(scene->fitting,0,sizeof(scene->fitting));
    for(int px=0;px<2*LATERAL_W && scene->fittingCount<DM1_MODERN_FITTINGS;px++){
        float depth,along;
        SideFace hit;
        if(!lateral_stone_ray(view,scene,camera,&none,2,0.5f*px+0.25f,&depth,&along,&hit))continue;
        /* The shader closes a distant door, even a grate. */
        if(hit.door>4.0f+STONE_BACK-0.5f && (scene->sourceDoor[hit.doorZ][hit.doorX].rawSquare&7)==4)continue;
        const int face=(direction+hit.face+2)&3;
        if(hit.x==lastX && hit.z==lastZ && face==lastFace)continue;
        lastX=hit.x;lastZ=hit.z;lastFace=face;
        const unsigned kind=modern_fitting_kind(
            M11_GameView_DrawDm1ModernWallFace(view,hit.forward,hit.side,hit.face,NULL));
        int at=0,left=SOURCE_W,right=-1,top=SOURCE_H,bottom=-1;
        if(!kind)continue;
        while(at<scene->fittingCount && (scene->fitting[at].x!=hit.x ||
              scene->fitting[at].z!=hit.z || scene->fitting[at].face!=face))at++;
        if(at<scene->fittingCount ||
           !M11_GameView_DrawDm1ModernWallFace(view,hit.forward,hit.side,hit.face,page))continue;
        for(int y=0;y<SOURCE_H;y++)for(int x=0;x<SOURCE_W;x++)if(page[y*SOURCE_W+x]!=255u){
            if(x<left)left=x;
            if(x>right)right=x;
            if(y<top)top=y;
            if(y>bottom)bottom=y;
        }
        if(right<left)continue;
        scene->fitting[at].x=(int16_t)hit.x;scene->fitting[at].z=(int16_t)hit.z;
        scene->fitting[at].face=(uint8_t)face;scene->fitting[at].kind=(uint8_t)kind;
        scene->fitting[at].left=(float)left;scene->fitting[at].width=(float)(right-left+1);
        scene->fitting[at].top=(float)top;scene->fitting[at].height=(float)(bottom-top+1);
        scene->fittingCount++;
    }
}

/* Material codes in the bevel page. dm1_modern_gl.c reads them. The low two
 * bits hold the PC34 depth of the graphic, 0 to 3. */
enum { FIXTURE_STONE=200, FIXTURE_WOOD=204, FIXTURE_METAL=208, FIXTURE_PIT=212, FIXTURE_ROOF_PIT=214,
       FIXTURE_WALL=220, FIXTURE_FLOOR=221,
       FIXTURE_MIRROR=222, /* A wall fitting in the Hall of Champions. */
       FIXTURE_AMALGAM=223, /* The veins of metal around the Power Gem. */
       FIXTURE_ROOM=224 }; /* Stairs and alcoves with real depth. */

/* Slime from a drain (wall ornament 12) and moss (33) share their green with the
 * gems. Paint them olive. The shader tells moss by its smaller share of red. */
static void progressive_olive(uint8_t *c,int moss)
{
    const unsigned green=c[1];
    if(green<=c[0]*2u || green<=c[2]*2u)return;
    c[0]=(uint8_t)(green*(moss?44u:55u)/100u);c[1]=(uint8_t)(green*70u/100u);c[2]=(uint8_t)(green*18u/100u);
}

/* List the texts that the stone camera can see in the view, except the one on
 * the wall ahead, which F0107 writes itself (dm1_modern_marks.h). Fittings get
 * a page too, with the front graphic in its colors. With bands set, list those
 * of the side bands instead, where no source page shows the wall ahead. */
static void modern_collect_texts(const M11_GameViewState *view,Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,const uint8_t (*palette)[3],const LateralFill *bands,int outer)
{
    enum { PAGE=SOURCE_W*DM1_MODERN_TEXT_H*4, LEFT=32, TOP=9 };
    static LateralFill none;
    static uint8_t store[2][DM1_MODERN_TEXTS*PAGE],page[SOURCE_W*SOURCE_H];
    uint8_t *pages=store[bands!=NULL];
    const int direction=view->world.party.direction&3;
    int lastX=-1,lastZ=-1,lastFace=-1;
    unsigned most=1;
    float seen[2*LATERAL_W]={0}; /* How far each half column of a band sees. */
    float away[DM1_MODERN_TEXTS]={0};
    scene->textCount=0;
    memset(scene->text,0,sizeof(scene->text));
    scene->textPages=pages;
    for(int i=16;i<32;i++){
        const unsigned light=54u*palette[i][0]+183u*palette[i][1]+19u*palette[i][2];
        if(light>most)most=light;
    }
    const int inner=2*(LATERAL_CENTER_X+LATERAL_MARGIN);
    int px=bands?2*outer:2*(LATERAL_CENTER_X-LATERAL_MARGIN);
    const int end=bands?2*(LATERAL_W-outer):2*(LATERAL_CENTER_X+SOURCE_W+LATERAL_MARGIN);
    for(;px<end;px++){
        float depth,along;
        SideFace hit;
        if(bands && px==inner)px=2*lateral_beyond();
        if(!lateral_stone_ray(view,scene,camera,bands?bands:&none,bands?1:2,0.5f*px+0.25f,
               &depth,&along,&hit)){
            if(bands)seen[px]=40.0f;
            continue;
        }
        if(bands)seen[px]=depth;
        const int ahead=!bands && hit.forward==1 && !hit.side && !hit.face;
        const int face=(direction+hit.face+2)&3;
        /* Neighbouring columns mostly show the same face. */
        if(hit.x==lastX && hit.z==lastZ && face==lastFace)continue;
        lastX=hit.x;lastZ=hit.z;lastFace=face;
        int at=0;
        while(at<scene->textCount && (scene->text[at].x!=hit.x || scene->text[at].z!=hit.z ||
              scene->text[at].face!=face))at++;
        if(at<scene->textCount)continue;
        /* A long wall can hold more marks than there are pages. Keep the nearest. */
        if(at==DM1_MODERN_TEXTS){
            at=0;
            for(int i=1;i<DM1_MODERN_TEXTS;i++)if(away[i]>away[at])at=i;
            if(depth>=away[at])continue;
        }
        const unsigned key=M11_GameView_DrawDm1ModernWallFace(view,hit.forward,hit.side,hit.face,NULL);
        const int fitting=key && key<DM1_MODERN_FACE_TEXT &&
            dm1_modern_fitting_turns((int)(key&0xfffu)-1) &&
            !(ahead && (key&0xfffu)==DM1_FITTING_MIRROR+1u);
        if((ahead && !fitting) || (!fitting && key<DM1_MODERN_FACE_TEXT) || key>=DM1_MODERN_FACE_STAIRS ||
           !M11_GameView_DrawDm1ModernWallFace(view,hit.forward,hit.side,hit.face,page))continue;
        uint8_t *out=pages+(size_t)at*PAGE;
        memset(out,0,PAGE);
        away[at]=depth;
        scene->text[at].code=0;
        if(fitting){
            static uint8_t art[SOURCE_W*SOURCE_H*4],cover[SOURCE_W*SOURCE_H],closed[SOURCE_W*SOURCE_H];
            const int global=(int)(key&0xfffu)-1;
            memset(art,0,sizeof(art));
            /* The two holes have a painted edge of light stone. The carved
             * stone has its own, so keep the dark inside. */
            if(global==41)for(int i=0;i<SOURCE_W*SOURCE_H;i++){
                const unsigned tone=page[i]&15u;
                if(tone!=0u && tone!=12u && tone!=1u)page[i]=255u;
            }
            for(int i=0;i<SOURCE_W*SOURCE_H;i++)if(page[i]!=255u){
                for(int c=0;c<3;c++)
                    art[i*4+c]=(uint8_t)((palette[16u|(page[i]&15u)][c]*255u+31u)/63u);
                art[i*4+3]=255u;
                if(global==12 || global==33)progressive_olive(art+i*4,global==33);
            }
            dm1_modern_close_joint(art,closed);
            dm1_modern_joint_covers(art,cover);
            for(int i=0;i<SOURCE_W*SOURCE_H;i++)if(cover[i])memset(art+i*4,0,4u);
            dm1_modern_mend_plate(art,SOURCE_W,SOURCE_H,global);
            if(global==22 || global==28)dm1_modern_stone_lock(art,SOURCE_W,SOURCE_H);
            if(global!=DM1_FITTING_MIRROR && !dm1_modern_plain_metal(art,SOURCE_W,SOURCE_H))
                dm1_modern_turquoise_plate(art,SOURCE_W,SOURCE_H);
            for(int y=0;y<DM1_MODERN_TEXT_H;y++)
                memcpy(out+(size_t)y*SOURCE_W*4,art+((size_t)(TOP+y)*SOURCE_W+LEFT)*4,DM1_MODERN_TEXT_W*4);
            scene->text[at].code=(uint8_t)(view->world.party.mapIndex?FIXTURE_WALL:FIXTURE_MIRROR);
        }else for(int y=0;y<DM1_MODERN_TEXT_H;y++)for(int x=0;x<DM1_MODERN_TEXT_W;x++){
            const unsigned mark=page[(TOP+y)*SOURCE_W+LEFT+x];
            if(mark==255u || !(mark&128u))continue;
            const uint8_t *c=palette[16u|(mark&15u)];
            out[(y*SOURCE_W+x)*4+(54u*c[0]+183u*c[1]+19u*c[2]>most/2u?1:0)]=255u;
        }
        scene->text[at].x=(int16_t)hit.x;scene->text[at].z=(int16_t)hit.z;
        scene->text[at].face=(uint8_t)face;
        const uint64_t hash=lateral_hash(UINT64_C(1469598103934665603),out,PAGE);
        scene->text[at].hash=(uint32_t)(hash^hash>>32);
        if(at==scene->textCount)scene->textCount++;
    }
    if(!bands || !scene->carvedStone)return;
    /* Marks in the floor of the bands, the nearest first. Their graphic is that
     * of the square ahead (ReDMCSB DUNVIEW.C F0108), which fills the page. */
    static const int stepX[4]={0,1,0,-1},stepZ[4]={-1,0,1,0};
    for(int forward=0;forward<DM1_SIDE_FLOOR_AHEAD;forward++)
    for(int side=-DM1_SIDE_FLOOR_LANES;side<=DM1_SIDE_FLOOR_LANES;side++){
        const int at=scene->textCount;
        int shown=0;
        if(at==DM1_MODERN_TEXTS)return;
        for(px=2*outer;px<2*(LATERAL_W-outer) && !shown;px++)for(int k=1;k<16;k+=2){
            const float depth=(float)(forward-1)+DM1_SIDE_WALL_DEPTH+k/16.0f;
            const float across=(0.5f*px+0.25f-LATERAL_VIEW_CENTER)*depth/STONE_FOCAL;
            shown|=depth<seen[px] && (int)floorf(across+0.5f)==side;
        }
        if(!shown || !M11_GameView_DrawDm1ModernFloorMark(view,forward,side,page))continue;
        uint8_t *out=pages+(size_t)at*PAGE;
        memset(out,0,PAGE);
        for(int y=0;y<DM1_MODERN_TEXT_H;y++)for(int x=0;x<DM1_MODERN_TEXT_W;x++){
            const uint8_t mark=page[(TOP+y)*SOURCE_W+LEFT+x];
            if(mark==255u)continue;
            for(int c=0;c<3;c++)
                out[(y*SOURCE_W+x)*4+c]=(uint8_t)((palette[16u|(mark&15u)][c]*255u+31u)/63u);
            out[(y*SOURCE_W+x)*4+3]=255u;
        }
        scene->text[at].x=(int16_t)((int)floorf(camera->x)+forward*stepX[direction]-side*stepZ[direction]);
        scene->text[at].z=(int16_t)((int)floorf(camera->z)+forward*stepZ[direction]+side*stepX[direction]);
        scene->text[at].face=DM1_MODERN_TEXT_FLOOR;
        scene->text[at].code=FIXTURE_FLOOR;
        const uint64_t hash=lateral_hash(UINT64_C(1469598103934665603),out,PAGE);
        scene->text[at].hash=(uint32_t)(hash^hash>>32);
        scene->textCount++;
    }
}

/* The door set of the map (DUNGEON.C F0172) for the door on this square. */
static int modern_door_set(const M11_GameViewState *view,int x,int z)
{
    const struct DungeonThings_Compat *things=view->world.things;
    const struct DungeonMapDesc_Compat *map=&view->world.dungeon->maps[view->world.party.mapIndex];
    unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(view->world.dungeon,things,
        view->world.party.mapIndex,x,z);
    for(int guard=0;guard<64 && thing!=THING_NONE && thing!=THING_ENDOFLIST;guard++){
        const unsigned index=THING_GET_INDEX(thing);
        if(THING_GET_TYPE(thing)==THING_TYPE_DOOR && things->doors &&
           index<(unsigned)things->doorCount)
            return (things->doors[index].type?map->doorSet1:map->doorSet0)&3;
        thing=F0512_DUNGEON_GetThingNext_Compat(things,thing);
    }
    return map->doorSet0&3;
}

/* List the pressure plates, grates and fire pits. F0108 draws floor ornaments
 * one to three squares away. The shader models these in place of their graphic,
 * on every square in sight but that of the party. Footprints over one need its
 * graphic. */
static void modern_floor_sets(const M11_GameViewState *view,Dm1ModernScene *scene)
{
    static const int stepX[4]={0,1,0,-1},stepZ[4]={-1,0,1,0};
    const int direction=view->world.party.direction&3;
    memset(scene->floorSet,0,sizeof(scene->floorSet));
    for(int forward=0;forward<DM1_SIDE_FLOOR_AHEAD;forward++)
    for(int side=-DM1_SIDE_FLOOR_LANES;side<=DM1_SIDE_FLOOR_LANES;side++){
        if(!forward && !side)continue;
        const int x=view->world.party.mapX+forward*stepX[direction]-side*stepZ[direction];
        const int z=view->world.party.mapY+forward*stepZ[direction]+side*stepX[direction];
        if(x<0 || z<0 || x>=DM1_MODERN_GRID_SIZE || z>=DM1_MODERN_GRID_SIZE)continue;
        const unsigned key=M11_GameView_DrawDm1ModernFloorMark(view,forward,side,NULL);
        if(key<0x100u)scene->floorSet[z][x]=(uint8_t)dm1_modern_floor_set((int)key-1);
        /* A closed door notes its set instead, for the walls in the distance. */
        if(forward>3 && scene->sourceClass[z][x]==4 && (scene->sourceDoor[z][x].rawSquare&7)==4)
            scene->floorSet[z][x]=(uint8_t)(1+modern_door_set(view,x,z));
    }
}

/* Note how far away the creatures and items of a finished band are. Returns
 * the distances, or NULL when there are none. */
static const uint8_t *lateral_note_things(const Dm1ModernCamera *camera,
    const Dm1ModernScene *workspace,int scale,int outer,const uint8_t *rgba)
{
    static Dm1ModernSideThing thing[DM1_MODERN_PRIMITIVE_CAPACITY];
    static uint8_t *note;
    static size_t capacity;
    const float fx=cosf(camera->yawRadians),fz=sinf(camera->yawRadians);
    const float focal=SOURCE_W/(2.0f*tanf(camera->fieldOfViewRadians*0.5f));
    const size_t bytes=(size_t)LATERAL_W*LATERAL_H*scale*scale;
    const int width=LATERAL_W*scale,first=outer*scale;
    const int last=lateral_inner()*scale;
    int count=0;
    for(int i=0;i<workspace->primitiveCount;i++){
        const Dm1ModernPrimitive *p=&workspace->primitives[i];
        const float dx=p->x-camera->x,dz=p->z-camera->z,depth=dx*fx+dz*fz;
        if(depth<0.1f)continue;
        const float unit=focal/depth,center=LATERAL_VIEW_CENTER+(dz*fx-dx*fz)*unit;
        const float middle=VIEW_Y+0.5f*SOURCE_H-p->y*unit;
        const float wide=0.5f*p->width*unit,high=0.5f*p->height*unit;
        thing[count++]=(Dm1ModernSideThing){center-wide,center+wide,middle-high,middle+high,
                                            depth*STONE_FOCAL/focal};
    }
    if(!count || first>=last)return NULL;
    if(bytes>capacity){
        uint8_t *next=(uint8_t *)realloc(note,bytes);
        if(!next)return NULL;
        note=next;capacity=bytes;
    }
    memset(note,0,bytes);
    /* One whole picture or two bands. */
    if(2*last>=width)dm1_modern_side_things_note(note,rgba,scale,first,width-first,thing,count);
    else {
        dm1_modern_side_things_note(note,rgba,scale,first,last,thing,count);
        dm1_modern_side_things_note(note,rgba,scale,width-last,width-first,thing,count);
    }
    return note;
}

/* Whether the shader has already drawn the text or fitting of a wall face. */
static int lateral_face_painted(const M11_GameViewState *view,const Dm1ModernScene *painted,
    const SideFace *f)
{
    const int face=((view->world.party.direction&3)+f->face+2)&3;
    for(int i=0;painted && i<painted->textCount;i++)
        if(painted->text[i].x==f->x && painted->text[i].z==f->z && painted->text[i].face==face)
            return 1;
    return 0;
}

/* The same for a mark in the floor. */
static int lateral_floor_painted(const M11_GameViewState *view,const Dm1ModernScene *painted,
    const Dm1ModernCamera *camera,int forward,int side)
{
    static const int stepX[4]={0,1,0,-1},stepZ[4]={-1,0,1,0};
    const int direction=view->world.party.direction&3;
    const int x=(int)floorf(camera->x)+forward*stepX[direction]-side*stepZ[direction];
    const int z=(int)floorf(camera->z)+forward*stepZ[direction]+side*stepX[direction];
    for(int i=0;painted && i<painted->textCount;i++)
        if(painted->text[i].x==x && painted->text[i].z==z &&
           painted->text[i].face==DM1_MODERN_TEXT_FLOOR)return 1;
    return 0;
}

/* Add the fittings to a finished band and make its pixels opaque. */
static void lateral_draw_faces(const M11_GameViewState *view,const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,const LateralFill *fill,const SideFaces *faces,
    int scale,int outer,uint8_t *rgba,Dm1ModernHdrPlane *linear,const uint8_t *things,
    const Dm1ModernScene *painted)
{
    static uint8_t pages[SIDE_FACES][SOURCE_W*SOURCE_H];
    static Dm1ModernSideColumn columns[LATERAL_W*DM1_LATERAL_GPU_MAX_SCALE];
    uint8_t palette[256][3];
    const int width=LATERAL_W*scale;
    int any=0;
    const int rooms=scene->roomCount>0;
    uint8_t drawn[SIDE_FACES]={0};
    const float focal=SOURCE_W/(2.0f*tanf(camera->fieldOfViewRadians*0.5f));
    for(int i=0;i<faces->count;i++){
        const SideFace *f=&faces->face[i];
        drawn[i]=(uint8_t)lateral_face_painted(view,painted,f);
        if(!f->key || drawn[i] || (scene->fittingCount && modern_fitting_kind(f->key)))continue;
        if(!rooms || !modern_room_kind(f->key))
            any|=M11_GameView_DrawDm1ModernWallFace(view,f->forward,f->side,f->face,pages[i])!=0;
        else if(scene->carvedStone && f->face==0 && lateral_alcove_modelled(view,f->x,f->z,focal))
            memset(pages[i],255,sizeof(pages[i]));
        else any|=M11_GameView_DrawDm1ModernAlcoveItems(view,f->forward,f->side,f->face,pages[i])!=0;
    }
    static uint8_t floorPages[SIDE_FLOORS][SOURCE_W*SOURCE_H];
    static Dm1ModernSideFloor floor;
    int anyFloor=0;
    memset(floor.page,-1,sizeof(floor.page));
    floor.center=LATERAL_VIEW_CENTER;floor.focal=STONE_FOCAL;floor.back=STONE_BACK;
    for(int i=0;i<faces->floors;i++)
        if(!lateral_floor_painted(view,painted,camera,faces->floor[i].forward,faces->floor[i].side) &&
           M11_GameView_DrawDm1ModernFloorMark(view,faces->floor[i].forward,
               faces->floor[i].side,floorPages[i])){
            floor.page[faces->floor[i].forward][faces->floor[i].side+DM1_SIDE_FLOOR_LANES]=(int8_t)i;
            anyFloor=1;
        }
    static uint8_t doorPages[SIDE_DOORS][SOURCE_W*SOURCE_H];
    static Dm1ModernSideColumn leaves[LATERAL_W*DM1_LATERAL_GPU_MAX_SCALE];
    static Dm1ModernSideColumn ways[LATERAL_W*DM1_LATERAL_GPU_MAX_SCALE];
    int anyDoor=0;
    for(int i=0;i<faces->doors;i++)if(faces->door[i].key){
        const SideFace *door=&faces->door[i];
        if(!M11_GameView_DrawDm1ModernDoorPanel(view,door->forward,door->side,doorPages[i],NULL))
            memset(doorPages[i],255,sizeof(doorPages[i]));
        M11_GameView_DrawDm1ModernDoorButton(view,door->forward,door->side,doorPages[i]);
        anyDoor=1;
    }
    const int first=outer*scale,last=lateral_inner()*scale;
    if((any || anyFloor || anyDoor || faces->ways) && scale<=DM1_LATERAL_GPU_MAX_SCALE &&
       dm1_viewport_3d_build_pc34_indexed_palette_for_map(0,
           &view->world.dungeon->maps[view->world.party.mapIndex],palette)){
        for(int i=0;i<32;i++)for(int c=0;c<3;c++)palette[i][c]=(uint8_t)(palette[i][c]*255/63);
        /* The warm light of the central view (progressive_torch_tone). */
        for(int i=16;i<32;i++){
            uint8_t color[4]={palette[i][0],palette[i][1],palette[i][2],255u};
            progressive_torch_tone(color);
            memcpy(palette[i],color,3u);
        }
        /* Rows 0 to 15 hold the same colors for stairs, where gray is the
         * color of the lit stone around them. */
        for(int i=0;i<16;i++){
            const uint8_t *from=palette[16+i];
            const int high=from[0]>from[1]?from[0]>from[2]?from[0]:from[2]:from[1]>from[2]?from[1]:from[2];
            const int low=from[0]<from[1]?from[0]<from[2]?from[0]:from[2]:from[1]<from[2]?from[1]:from[2];
            /* The torch tone leaves gray a little blue or green. */
            const int gray=2*(high-low)<=high;
            const float light=0.30f*from[0]+0.59f*from[1]+0.11f*from[2];
            static const float stone[3]={0.95f,0.73f,0.50f};
            for(int c=0;c<3;c++)palette[i][c]=(uint8_t)(gray?light*stone[c]:0.70f*from[c]);
        }
        for(int x=0;x<width;x++){
            SideFace hit;
            columns[x].page=leaves[x].page=ways[x].page=-1;
            if(x<first || x>=width-first || (x>=last && x<width-last))continue;
            /* The bands close the opening behind a wall beside the party. */
            const int wall=lateral_stone_ray(view,
                painted && scene->carvedStone?painted:scene,camera,fill,1,(x+0.5f)/scale,
                &columns[x].depth,&columns[x].along,&hit);
            if(hit.door>0.0f){
                const int door=lateral_door_index(faces,&hit);
                leaves[x].depth=hit.door;leaves[x].along=hit.doorAlong;
                if(door>=0 && faces->door[door].key)leaves[x].page=door;
            }
            ways[x].page=hit.way>0.0f?DM1_SIDE_DOORWAY:-1;
            ways[x].depth=hit.way;ways[x].along=hit.wayAlong;
            if(!wall)continue;
            const int face=lateral_face_index(faces,&hit);
            if(face>=0 && faces->face[face].key && !drawn[face] &&
               !(scene->fittingCount && modern_fitting_kind(faces->face[face].key)))
                columns[x].page=face;
        }
        uint16_t *half=linear?linear->pixels:NULL;
        const float gain=linear?linear->brightness*0.01f:1.0f;
        for(int end=0;anyFloor && end<2;end++)
            dm1_modern_side_floor_draw(rgba,scale,end?width-last:first,end?width-first:last,
                columns,&floor,(const uint8_t (*)[SOURCE_W*SOURCE_H])floorPages,
                (const uint8_t (*)[3])palette,half,gain);
        if(any)dm1_modern_side_marks_draw(rgba,scale,first,last,columns,
            (const uint8_t (*)[SOURCE_W*SOURCE_H])pages,(const uint8_t (*)[3])palette,half,gain);
        if(any)dm1_modern_side_marks_draw(rgba,scale,width-last,width-first,columns,
            (const uint8_t (*)[SOURCE_W*SOURCE_H])pages,(const uint8_t (*)[3])palette,half,gain);
        /* Last, so a grate stands in front of the wall behind it. */
        for(int end=0;anyDoor && end<2;end++)
            dm1_modern_side_doors_draw(rgba,scale,end?width-last:first,end?width-first:last,
                leaves,faces->leaf,(const uint8_t (*)[SOURCE_W*SOURCE_H])doorPages,
                (const uint8_t (*)[3])palette,half,gain,things);
        /* The stone above open doorways, in front of what lies beyond them. */
        for(int end=0;faces->ways && end<2;end++)
            dm1_modern_side_doors_draw(rgba,scale,end?width-last:first,end?width-first:last,
                ways,faces->leaf,(const uint8_t (*)[SOURCE_W*SOURCE_H])doorPages,
                (const uint8_t (*)[3])palette,half,gain,things);
    }
    for(int y=0;y<LATERAL_H*scale;y++){
        uint8_t *row=rgba+(size_t)y*width*4u;
        for(int x=first;x<last;x++)row[x*4+3]=row[(width-1-x)*4+3]=255u;
    }
}

/* Draw spells, explosions and thrown things over a copy of the bands.
 * Returns the copy, or NULL when there is nothing to add. */
static uint8_t *lateral_draw_effects(const M11_GameViewState *view,const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,const LateralFill *fill,int scale,
    const uint8_t *rgba,const uint8_t *things)
{
    static M11_Dm1ModernEffects effects;
    static uint8_t *copy,colors[SOURCE_W*SOURCE_H][3],kinds[SOURCE_W*SOURCE_H];
    static uint8_t softColors[SOURCE_W*SOURCE_H][3];
    static size_t capacity;
    const size_t bytes=(size_t)LATERAL_W*LATERAL_H*scale*scale*4u;
    const int stride=LATERAL_W*scale*4;
    uint8_t palette[256][3];
    int copied=0;
    static Dm1ModernSideColumn fields[LATERAL_W*DM1_LATERAL_GPU_MAX_SCALE];
    const int width=LATERAL_W*scale,band=lateral_inner()*scale;
    int anyField=0;
    if(scale>DM1_LATERAL_GPU_MAX_SCALE)return NULL;
    for(int x=0;x<width;x++){
        float depth,along;
        SideFace hit;
        if(x==band)x=width-band;
        (void)lateral_stone_ray(view,scene,camera,fill,0,(x+0.5f)/scale,&depth,&along,&hit);
        fields[x].depth=hit.field;
        fields[x].along=hit.fieldAlong;
        fields[x].page=hit.field>0.0f?hit.x*64+hit.z:-1;
        anyField|=hit.field>0.0f;
    }
    const float seconds=(float)fmod(SDL_GetTicks()*0.001,600.0);
    if(anyField){
        if(bytes>capacity){
            uint8_t *next=(uint8_t *)realloc(copy,bytes);
            if(!next)return NULL;
            copy=next;capacity=bytes;
        }
        memcpy(copy,rgba,bytes);
        copied=1;
        dm1_modern_side_field_draw(copy,scale,0,band,fields,seconds,things);
        dm1_modern_side_field_draw(copy,scale,width-band,width,fields,seconds,things);
    }
    if(!view->world.projectiles.count && !view->world.explosions.count)return copied?copy:NULL;
    if(!M11_Render_CopyIndexedPaletteRgb8(palette))return copied?copy:NULL;
    for(int end=0;end<2;end++){
        const int left=end?LATERAL_W-SOURCE_W:0;
        const M11_Dm1ModernSideView side={STONE_BACK,STONE_FOCAL,LATERAL_VIEW_CENTER,37.1f,
                                          (float)left};
        static float nearest[SOURCE_W*SOURCE_H];
        float depth[SOURCE_W];
        SideFace hit;
        for(int x=0;x<SOURCE_W;x++){
            float along;
            (void)lateral_stone_ray(view,scene,camera,fill,0,left+x+0.5f,&depth[x],&along,&hit);
        }
        dm1_modern_side_things_page(nearest,SOURCE_W,SOURCE_H,things,scale,left,VIEW_Y);
        if(!M11_GameView_CopyDm1ModernSideEffects(view,&side,depth,nearest,
               fill->thrown,&effects))continue;
        if(!copied){
            if(bytes>capacity){
                uint8_t *next=(uint8_t *)realloc(copy,bytes);
                if(!next)return NULL;
                copy=next;capacity=bytes;
            }
            memcpy(copy,rgba,bytes);
            copied=1;
        }
        int soft=0;
        memset(kinds,DM1_SOFT_NONE,sizeof(kinds));
        for(int i=0;i<SOURCE_W*SOURCE_H;i++){
            const unsigned number=effects.owners[i];
            if(!number)continue;
            const unsigned kind=effects.kinds[number];
            unsigned strongest=1;
            memcpy(colors[i],palette[effects.colors[i]],3u);
            for(int c=0;c<3;c++)if(colors[i][c]>strongest)strongest=colors[i][c];
            if(kind==DM1_EFFECT_THING)kinds[i]=DM1_SOFT_SHAPE;
            else if(kind==DM1_EFFECT_SPARKS && strongest>=60u)kinds[i]=DM1_SOFT_GLOW;
            else continue;
            for(int c=0;c<3;c++)softColors[i][c]=kind==DM1_EFFECT_THING?colors[i][c]:
                (uint8_t)(colors[i][c]*255u/strongest);
            soft=1;
        }
        uint8_t *page=copy+((size_t)VIEW_Y*scale*LATERAL_W*scale+left*scale)*4u;
        dm1_modern_effects_draw(page,stride,scale,effects.owners,effects.kinds,effects.count,
            (const uint8_t (*)[3])colors,LATERAL_VIEW_CENTER-(float)left,
            VIEW_Y,LATERAL_H-VIEW_Y-SOURCE_H,seconds,effects.cages,NULL);
        if(soft)(void)dm1_modern_soft_pixels_draw(page,stride,scale,kinds,
            (const uint8_t (*)[3])softColors);
    }
    return copied?copy:NULL;
}

/* The CPU renderer has no stone camera. Draw its bands without the stone. */
enum { LATERAL_NEEDS_PLAIN=-2 };

/* A negative result means the source view itself is unsupported. Never
 * hide a rejected side ray by sampling it again at lower resolution. */
static int lateral_queue_at(const M11_GameViewState *view,
    const Dm1ModernScene *scene,const Dm1ModernCamera *camera,float exposure,
    int *limit,int gpuRequested,const M11_Dm1LateralTarget *drawable)
{
    static Dm1ModernLateralScale timing;
    int scale=*limit;
    static Dm1ModernScene workspace;
    static float *storage;
    static uint16_t *ids;
    static uint8_t *rgba;
    static size_t storagePixels,rgbaPixels;
    static uint64_t cached;
    static int valid;
    Dm1ModernCamera side;
    Dm1ModernPrimitive mesh[2]={0};
    static LateralFill fill;
    static const uint8_t *things; /* Belongs to the cached picture. */
    int filled=lateral_fill_requested();
    if(filled?!lateral_fill_collect(view,scene,camera,&fill):
       !lateral_source_visible_at(view,camera,scale,mesh,scene,drawable))return -1;
    uint64_t hash=UINT64_C(1469598103934665603);
#define HASH_FIELD(field) hash=lateral_hash(hash,&scene->field,sizeof(scene->field))
    HASH_FIELD(solid);HASH_FIELD(materialId);HASH_FIELD(sourceClass);
    HASH_FIELD(sourceSmoothSurfaces);HASH_FIELD(sourceRoomWhite);
    HASH_FIELD(carvedStone);HASH_FIELD(roomCount);HASH_FIELD(room);HASH_FIELD(fittingCount);HASH_FIELD(fitting);HASH_FIELD(stairRail);HASH_FIELD(ceilingPit);HASH_FIELD(floorSet);
    HASH_FIELD(creatureMeshDetailStrength);
    HASH_FIELD(materials);HASH_FIELD(lightDirection);HASH_FIELD(lightColor);
    HASH_FIELD(lightIntensity);HASH_FIELD(sourceCeilingBounce);
    HASH_FIELD(pointLightPosition);HASH_FIELD(pointLightColor);
    HASH_FIELD(pointLightIntensity);HASH_FIELD(pointLightRadius);
    HASH_FIELD(pointLightPhysical);HASH_FIELD(pointShadowSoftnessRadians);
    HASH_FIELD(environment);HASH_FIELD(environmentColor);HASH_FIELD(atmosphere);
    HASH_FIELD(floorMaterialId);HASH_FIELD(ceilingMaterialId);
#undef HASH_FIELD
    hash=lateral_hash(hash,&camera->x,sizeof(camera->x));
    hash=lateral_hash(hash,&camera->z,sizeof(camera->z));
    hash=lateral_hash(hash,&camera->yawRadians,sizeof(camera->yawRadians));
    hash=lateral_hash(hash,&camera->fieldOfViewRadians,sizeof(camera->fieldOfViewRadians));
    hash=lateral_hash(hash,&exposure,sizeof(exposure));
    int meshCount;
    uint64_t base=hash;
    hash=lateral_mesh_hash(base,mesh,&meshCount);
    float ceiling=0.0f;
    if(filled){
        meshCount=fill.count;
        ceiling=lateral_fill_ceiling(scene);
        hash=lateral_fill_hash(hash,scene,&fill);
        hash=lateral_hash(hash,&ceiling,sizeof(ceiling));
    }
    static SideFaces faces;
    const int marks=filled && scene->carvedStone;
    if(marks){
        lateral_collect_faces(view,scene,camera,&fill,&faces);
        for(int i=0;i<faces.count;i++)if(faces.face[i].key){
            const int face[4]={faces.face[i].x,faces.face[i].z,faces.face[i].face,
                               (int)faces.face[i].key};
            hash=lateral_hash(hash,face,sizeof(face));
        }
        for(int i=0;i<faces.doors;i++){
            const int door[3]={faces.door[i].x,faces.door[i].z,(int)faces.door[i].key};
            hash=lateral_hash(hash,door,sizeof(door));
        }
        for(int i=0;i<faces.floors;i++){
            const int mark[3]={faces.floor[i].forward,faces.floor[i].side,(int)faces.floor[i].key};
            hash=lateral_hash(hash,mark,sizeof(mark));
        }
    }
    float fireAt[DM1_MODERN_FIRES][4]={{0}},fireColor[DM1_MODERN_FIRES][4]={{0}};
    const int fires=marks?dm1_modern_resting_fires(scene,camera,fireAt,fireColor):0;
    hash=lateral_hash(hash,fireAt,sizeof(fireAt));
    /* Skip the columns that the original canvas or the display edge hides.
     * The margin serves bloom, contact shadows and linear filtering. */
    int outer=0;
    if(drawable){
        Dm1LateralLayout layout;
        int wide=M11_Render_GetDisplayAspectMode()==M11_DISPLAY_ASPECT_21_9?21:32;
        if(dm1_modern_lateral_layout_ratio(drawable->dw,drawable->dh,drawable->x,drawable->y,
               drawable->w,drawable->h,LATERAL_W,LATERAL_H,LATERAL_CENTER_X,
               LATERAL_CENTER_X+320,wide,9,&layout))
            outer=(int)layout.source[0].x-LATERAL_MARGIN;
        if(outer<0)outer=0;
    }
    /* A glide also looks at what the page hides. */
    const int whole=M11_Dm1ModernGlide_WantsSide();
    if(whole)outer=0;
    hash=lateral_hash(hash,&outer,sizeof(outer));
    hash=lateral_hash(hash,&whole,sizeof(whole));
    int linearOutput=M11_Render_Dm1HDRAvailable();
    int adaptive=!linearOutput && scale>DM1_LATERAL_CPU_MAX_SCALE && gpuRequested &&
        dm1_modern_source_feature_requested(view->presentationMode,
            getenv("FIRESTAFF_DM1_MODERN_DYNAMIC_SCALE"),NULL);
    if(adaptive || (linearOutput && scale>DM1_LATERAL_CPU_MAX_SCALE)){
        /* The FP16 readback and matching upload are bounded to 2848x800.
         * Verify the full and reduced frusta before using fewer rays. */
        int target=linearOutput?DM1_LATERAL_CPU_MAX_SCALE:
            dm1_modern_lateral_begin(&timing,scale,hash,SDL_GetTicks());
        if(target!=scale){
            /* Validate both grids. A reduced sample may see a different
             * Thing or an unsupported tile through a narrow opening. */
            Dm1ModernPrimitive reduced[2]={0};
            int count;
            if(!filled && (!lateral_source_visible_at(view,camera,target,reduced,scene,drawable) ||
               lateral_mesh_hash(base,reduced,&count)!=hash || count!=meshCount))return -1;
            scale=target;
        }
    }else timing=(Dm1ModernLateralScale){0};
    hash=lateral_hash(hash,&scale,sizeof(scale));
    hash=lateral_hash(hash,&gpuRequested,sizeof(gpuRequested));
    Dm1ModernHdrPlane *linear=linearOutput?M11_Render_AcquireDm1LateralHDR(scale):NULL;
    if(linear){
        hash=lateral_hash(hash,&linear->headroom,sizeof(linear->headroom));
        hash=lateral_hash(hash,&linear->brightness,sizeof(linear->brightness));
    }
    const float *cpuRgb=NULL;
    int width=LATERAL_W*scale,height=LATERAL_H*scale;
    size_t pixels=(size_t)width*(size_t)height;
    if(pixels>rgbaPixels){
        uint8_t *next=(uint8_t *)realloc(rgba,pixels*4u);
        if(!next){*limit=scale;return 0;}
        rgba=next;rgbaPixels=pixels;valid=0;
    }
    if(!valid||hash!=cached||(linear&&!linear->valid)){
        if(linear)linear->valid=0;
        side=*camera;
        side.previousX=side.x;side.previousZ=side.z;
        side.previousYawRadians=side.yawRadians;
        side.jitterX=side.previousJitterX=0.0f;
        /* The 136-line source viewport begins at Y=33 on the 200-line
         * canvas. Its optical center is therefore at canvas Y=101. */
        side.jitterY=side.previousJitterY=(float)scale;
        valid=0;
        Dm1ModernCamera wide;
        if(!dm1_modern_scene_prepare_lateral(scene,&side,width,
            LATERAL_CENTER_X*scale,SOURCE_W*scale,&workspace,&wide))return -1;
        const Dm1ModernPrimitive *meshes=filled?fill.mesh:mesh;
        if(filled){
            lateral_fill_terrain(view,scene,&fill,&workspace);
            for(int i=0;marks && i<faces.doors;i++)
                workspace.sourceDoor[faces.door[i].z][faces.door[i].x].seeThrough=
                    faces.leaf[i].seeThrough;
            workspace.sourceCeilingBounce=ceiling;
            /* The central owner page gives G79 pixels material 7. */
            if(scene->sourceCeilingLight)workspace.ceilingMaterialId=7;
            workspace.lateralOuter=(uint16_t)outer;
            workspace.lateralInner=lateral_inner();
        }
        if(scene->carvedStone){
            lateral_stone_open(&side,&workspace);
            /* Things on the floor darken the stone as in the centre. */
            if(filled)workspace.primitiveContactShadowStrength=scene->primitiveContactShadowStrength;
        }
        workspace.fireCount=fires;
        memcpy(workspace.fireAt,fireAt,sizeof(fireAt));
        memcpy(workspace.fireColor,fireColor,sizeof(fireColor));
        workspace.textCount=workspace.sourceFramePaint=0;
        uint8_t pigment[256][3];
        if(marks && dm1_viewport_3d_build_pc34_indexed_palette_for_map(0,
               &view->world.dungeon->maps[view->world.party.mapIndex],pigment)){
            modern_collect_texts(view,&workspace,camera,(const uint8_t (*)[3])pigment,&fill,outer);
            for(int i=0;i<workspace.textCount;i++)workspace.sourceFramePaint|=workspace.text[i].code!=0u;
        }
        int placedCount=0;
        for(int i=0;i<meshCount;i++){
            Dm1ModernPrimitive placed=meshes[i];
            if(scene->carvedStone){
                if(filled && i<fill.central){
                    if(!lateral_stone_central(&side,&placed))continue;
                }else if(!lateral_stone_mesh(&side,&placed,!filled)){
                    if(filled)continue;
                    return -1;
                }
            }
            if(!dm1_modern_scene_add_primitive(&workspace,&placed))return -1;
            placedCount++;
        }
        meshCount=placedCount;
        uint64_t revision=lateral_hash(UINT64_C(1469598103934665603),
                                       scene->materials,sizeof(scene->materials));
        revision=lateral_hash(revision,&scene->environment,sizeof(scene->environment));
        Uint64 start=adaptive?SDL_GetTicksNS():0;
        int gpu=gpuRequested && dm1_modern_backend_lateral(&workspace,&wide,revision,width,height,
                                                          rgba,exposure,linear);
        if(gpuRequested && !gpu && filled && meshCount){
            /* Prefer bare terrain to an empty band if a model fails. */
            workspace.primitiveCount=0;
            gpu=dm1_modern_backend_lateral(&workspace,&wide,revision,width,height,
                                           rgba,exposure,linear);
            if(!gpu)workspace.primitiveCount=meshCount;
        }
        if(gpu && adaptive)
            dm1_modern_lateral_record(&timing,(SDL_GetTicksNS()-start)*1e-6);
        if(!gpu){
            *limit=scale;
            if(scale>DM1_LATERAL_CPU_MAX_SCALE)goto smaller;
            if(scene->carvedStone)return LATERAL_NEEDS_PLAIN;
            if(pixels>storagePixels){
                float *next=(float *)malloc(pixels*9u*sizeof(float));
                uint16_t *nextIds=(uint16_t *)malloc(pixels*sizeof(*ids));
                if(!next||!nextIds){free(next);free(nextIds);return 0;}
                free(storage);free(ids);storage=next;ids=nextIds;storagePixels=pixels;
            }
            float *hdr=storage,*depth=hdr+pixels*3,*normal=depth+pixels;
            float *velocity=normal+pixels*3;
            Dm1ModernFrame frame={width,height,hdr,depth,normal,velocity,ids};
            /* Tonemapping also visits the unused center. Initialize its HDR
             * samples before rendering only the side columns. */
            memset(hdr,0,pixels*3u*sizeof(float));
            int rendered=filled?
                dm1_modern_scene_render(&workspace,&wide,&frame):meshCount?
                dm1_modern_scene_render(&workspace,&wide,&frame):
                dm1_modern_scene_render_lateral_at(scene,&side,&frame,
                    LATERAL_CENTER_X*scale,SOURCE_W*scale,&workspace);
            if(!rendered && filled && meshCount){
                workspace.primitiveCount=0;
                rendered=dm1_modern_scene_render(&workspace,&wide,&frame);
            }
            if(!rendered ||
               !dm1_modern_tonemap_rgba8(&frame,rgba,width*4,exposure))return 0;
            cpuRgb=frame.hdrRgb;
        }
        things=marks?lateral_note_things(&side,&workspace,scale,outer,rgba):NULL;
        if(marks)lateral_draw_faces(view,scene,camera,&fill,&faces,scale,outer,rgba,
                                    linear && linear->valid?linear:NULL,things,
                                    gpu?&workspace:NULL);
        /* The renderer leaves the alpha of columns behind the page at 0. */
        if(whole)for(int y=0;y<height;y++)
            for(int x=LATERAL_CENTER_X*scale;x<(LATERAL_CENTER_X+320)*scale;x++)
                rgba[((size_t)y*width+x)*4u+3u]=255;
        cached=hash;valid=1;
    }
    if(whole)M11_Dm1ModernGlide_SideReady(rgba,things,scale,hash);
    const uint8_t *shown=marks?lateral_draw_effects(view,scene,camera,&fill,scale,rgba,things):NULL;
    if(shown){
        /* Effects move in every frame. HDR sides pause while they last. */
        const Uint64 now=SDL_GetTicksNS();
        if(whole)M11_Render_Dm1GlideWantSide();
        if(!M11_Render_QueueDm1LateralForTarget(shown,width,height,LATERAL_CENTER_X*scale,
            320*scale,lateral_hash(hash,&now,sizeof(now)),drawable))return 0;
        if(whole)M11_Render_Dm1GlideSideQueued();
        return 1;
    }
    if(whole)M11_Render_Dm1GlideWantSide();
    if(M11_Render_QueueDm1LateralForTarget(rgba,width,height,
                                    LATERAL_CENTER_X*scale,320*scale,hash,drawable)){
        if(linear)(void)M11_Render_QueueDm1LateralHDR(linear,hash,cpuRgb,exposure);
        if(whole)M11_Render_Dm1GlideSideQueued();
        return 1;
    }
smaller:
    *limit=scale;
    if(scale>DM1_LATERAL_CPU_MAX_SCALE){
        free(rgba);rgba=NULL;rgbaPixels=0;valid=0;
    }
    return 0;
}

int M11_Dm1ModernQueueLateral(const M11_GameViewState *view,
    const Dm1ModernScene *scene,const Dm1ModernCamera *camera,float exposure)
{
    static int requestedScale,workingScale,previousHdr;
    int ww,wh,dw,dh;
    M11_Render_ClearDm1Lateral();
    const int display=M11_Render_Dm1LateralRequested();
    if((!display && !M11_Dm1ModernGlide_WantsSide())||!view||!scene||!camera||
       view->presentationMode!=M12_PRESENTATION_V22_MODERN||
       strcmp(view->sourceId,"dm1")||
       !M11_Render_GetWindowAndDrawableSize(&ww,&wh,&dw,&dh))return 0;
    M11_Dm1LateralTarget bounds={dw,dh,0,0,0,0};
    const M11_Dm1LateralTarget *drawable=NULL;
    if((int64_t)dw*9<(int64_t)dh*32 &&
       M11_Render_GetPresentRect(&bounds.x,&bounds.y,&bounds.w,&bounds.h)==M11_RENDER_OK)
        drawable=&bounds;
    int scale=M11_Dm1ModernLateralScaleForHeight(dh);
    if(!display){
        /* Only a turn or a step aside shows this picture, and for a moment.
         * One for each square will do. Look for changes once a second. */
        static Uint64 drawn;
        const Uint64 now=SDL_GetTicks();
        if(M11_Render_Dm1GlideSideFresh() && now<drawn+1000)return 0;
        drawn=now;
        drawable=NULL;
        if(scale>LATERAL_GLIDE_SCALE)scale=LATERAL_GLIDE_SCALE;
    }
    int gpuRequested=dm1_modern_gpu_requested(view->presentationMode,
        getenv("FIRESTAFF_DM1_MODERN_3D"),getenv("FIRESTAFF_DM1_MODERN_GPU"));
    gpuRequested=gpuRequested && dm1_modern_backend_can_render_lateral();
    int hdr=M11_Render_Dm1HDRAvailable();
    if(!gpuRequested && !hdr && scale>DM1_LATERAL_CPU_MAX_SCALE)
        scale=DM1_LATERAL_CPU_MAX_SCALE;
    /* Retain the reduced SDR target across camera changes. HDR validates
     * both ray grids even when CPU fallback last rendered a smaller one. */
    if(hdr || previousHdr || requestedScale!=scale)requestedScale=workingScale=scale;
    previousHdr=hdr;
    static Dm1ModernScene plain;
    if(scene->carvedStone && !gpuRequested){plain=*scene;plain.carvedStone=0;scene=&plain;}
    for(;;){
        int result=lateral_queue_at(view,scene,camera,exposure,&workingScale,gpuRequested,drawable);
        if(result==LATERAL_NEEDS_PLAIN){
            plain=*scene;plain.carvedStone=0;scene=&plain;gpuRequested=0;
            continue;
        }
        if(result || workingScale<=DM1_LATERAL_CPU_MAX_SCALE)return result>0;
        workingScale=dm1_modern_lateral_lower(workingScale);
    }
}

int M11_Dm1ModernProgressiveScaleForSize(int width,int height)
{
    const int scales[]={4,6,8,10,12};
    for(unsigned i=0;i<sizeof(scales)/sizeof(scales[0]);i++)
        if(width<=320*scales[i] && height<=200*scales[i])return scales[i];
    return 12;
}

/* Scale only the unsupported source lane. Treat a neighbor owned by a
 * relit surface as the center pixel, so EPX cannot import its color or
 * expand source ownership across the boundary. */
static void progressive_source_epx(uint8_t *out,const uint8_t *owner,
                                  const uint8_t *indexed)
{
    for(int y=0;y<SOURCE_H;y++)for(int x=0;x<SOURCE_W;x++){
        size_t at=(size_t)y*SOURCE_W+(unsigned)x;
        uint8_t e=indexed[(y+VIEW_Y)*320+x],b=e,d=e,f=e,h=e;
        uint8_t q[4]={e,e,e,e};
        if(owner[at]==0){
            if(y>0 && !owner[at-SOURCE_W]) b=indexed[(y+VIEW_Y-1)*320+x];
            if(x>0 && !owner[at-1]) d=indexed[(y+VIEW_Y)*320+x-1];
            if(x+1<SOURCE_W && !owner[at+1]) f=indexed[(y+VIEW_Y)*320+x+1];
            if(y+1<SOURCE_H && !owner[at+SOURCE_W]) h=indexed[(y+VIEW_Y+1)*320+x];
            if(d==b && d!=h && b!=f) q[0]=d;
            if(b==f && b!=d && f!=h) q[1]=f;
            if(d==h && d!=b && h!=f) q[2]=d;
            if(h==f && d!=h && b!=f) q[3]=f;
        }
        size_t dst=(size_t)y*2u*(SOURCE_W*2u)+(unsigned)x*2u;
        out[dst]=q[0];out[dst+1]=q[1];
        out[dst+SOURCE_W*2]=q[2];out[dst+SOURCE_W*2+1]=q[3];
    }
}

static int progressive_door_row(const M11_GameViewState *view,
    const struct DungeonMapDesc_Compat *map,const struct DungeonMapTiles_Compat *tiles)
{
    /* The nearest door that can put panel pixels in the view. */
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    int direction=view->world.party.direction&3;
    for(int f=1;f<=4;f++)for(int side=-1;side<=1;side++){
        int x=view->world.party.mapX+f*dx[direction]+side*dx[(direction+1)&3];
        int y=view->world.party.mapY+f*dy[direction]+side*dy[(direction+1)&3];
        if(x<0 || y<0 || x>=map->width || y>=map->height)continue;
        unsigned square=tiles->squareData[x*map->height+y];
        if((square&DUNGEON_SQUARE_MASK_TYPE)>>5==DUNGEON_ELEMENT_DOOR && (square&7u))return f;
    }
    return 0;
}

enum { G358_WIDTH=11, G358_HEIGHT=12 };
typedef struct ProgressiveFloorSensor {
    int forward,side,outside,oituProfiles,mummyRear,fieldForward,fieldSide,fieldTextSide;
    int fieldPlate,splitField,mummyWall,trolinLane,dragonLane,isolatedLane;
    uint64_t spellSlots;
    const uint8_t *spellWriters;
    int vexirkLane; /* Signed distance, negative on the left. */
    int wallX,wallY;
    uint8_t wallPixels[G358_WIDTH*G358_HEIGHT];
    int oituFront; /* An Oitu straight ahead faces the party. */
    unsigned short screamerGroup;
    M11_Dm1ModernMummyTrio trio;
    const uint8_t *plateWriters,*wallOrder;
    /* Draw ordinal and row of each mesh from the general path. */
    uint8_t drawOf[M11_DM1_CREATURE_DRAW_MAX],depthOf[M11_DM1_CREATURE_DRAW_MAX];
} ProgressiveFloorSensor;

static int progressive_single_item(void)
{
    return M11_GameView_GetDm1FloorItemDrawCount()==1 &&
           !M11_GameView_GetDm1CreatureDrawCount() && !M11_GameView_GetDm1CreatureDrawOverflow();
}

/* A partial frame may contain unsupported source objects. Only admit meshes
 * when the surrounding source writers are covered by the ownership hooks.
 * Unknown things, special terrain, animated door gaps and button/ornament
 * overlays retain the original source presentation. */
/* A wall Thing is admissible only when F0121/F0124 actually drew
 * this exact chest through C2548. Ordinary wall Things stay protected. */
static int progressive_alcove_chest(const M11_GameViewState *view,
                                   unsigned short thing,int x,int y)
{
    static uint8_t rgba[SOURCE_W*SOURCE_H*4];
    unsigned count=M11_GameView_GetDm1FloorItemDrawCount(),type,subtype;
    if(THING_GET_TYPE(thing)!=THING_TYPE_CONTAINER || count>=64u ||
       !dm1_modern_item_identity(view->world.things,thing,499,&type,&subtype))
        return 0;
    for(unsigned n=0;n<count;n++){
        M11_Dm1FloorItemHostPresentationReceipt r;
        unsigned w,h;
        if(M11_GameView_CopyDm1FloorItemDrawProjectedRgba((M11_GameViewState *)view,
               n,&r,rgba,sizeof(rgba),&w,&h) && r.valid && !r.floorItemLane &&
           r.graphicsId==499 && r.sourceZone>=2548 && r.sourceZone<2569 &&
           r.sourceThing==thing && r.sourceMapIndex==view->world.party.mapIndex &&
           r.sourceMapX==x && r.sourceMapY==y) return 1;
    }
    return 0;
}

static int progressive_visible_field(const struct DungeonMapDesc_Compat *map,
    const struct DungeonMapTiles_Compat *tiles,int x,int y)
{
    if(x<0 || x>=map->width || y<0 || y>=map->height)return 0;
    unsigned cell=tiles->squareData[x*map->height+y];
    return ((cell&DUNGEON_SQUARE_MASK_TYPE)>>5)==DUNGEON_ELEMENT_TELEPORTER &&
           dm1_v1_field_square_is_visible_open_pc34(cell);
}

/* Map 11's eastward approach to a lone Animated Armour has four
 * C003 pressure sensors on one remote D5 floor square. F0128 has no
 * D5 pass. Authenticate the entire chain before omitting its F0108
 * ornament from the centre view. */
static int progressive_remote_armour_sensors(const struct DungeonThings_Compat *things,
    const struct DungeonMapDesc_Compat *map,unsigned short thing)
{
    if(!things->sensors || things->sensorCount<4 ||
       things->thingCounts[THING_TYPE_SENSOR]<4 || map->floorOrnamentCount<1)return 0;
    for(int i=0;i<4;i++){
        unsigned index=THING_GET_INDEX(thing);
        if(THING_GET_TYPE(thing)!=THING_TYPE_SENSOR || THING_GET_CELL(thing) ||
           index>=(unsigned)things->sensorCount ||
           index>=(unsigned)things->thingCounts[THING_TYPE_SENSOR] ||
           things->sensors[index].sensorType!=3 ||
           things->sensors[index].ornamentOrdinal!=1)return 0;
        thing=F0512_DUNGEON_GetThingNext_Compat(things,thing);
    }
    return thing==THING_ENDOFLIST;
}

static int progressive_source_scope(const M11_GameViewState *view,
    const struct DungeonDatState_Compat *dungeon,
    const struct DungeonMapDesc_Compat *map,
    const struct DungeonMapTiles_Compat *tiles,ProgressiveFloorSensor *floorSensor)
{
    const struct DungeonThings_Compat *things=view->world.things;
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    int direction=view->world.party.direction&3;
    unsigned shots=M11_GameView_GetDm1ProjectileDrawCount();
    int spellPair=0,dragonDepth=0;
    if(!things || view->world.lifecycle.status.thievesEyeCount ||
       (shots && (!floorSensor || shots>2 || M11_GameView_GetDm1FloorItemDrawCount())) ||
       M11_GameView_GetDm1ProjectileDrawOverflow()) return 0;
    int singleItem=!floorSensor && progressive_single_item();
    unsigned short fieldActor=THING_ENDOFLIST;
    int wallOrnamentsVerified=0,outerFieldSide=0,splitSide=0;
    int oituProfile=0,mummyLane=0,singleCreature=0,centerField=0;
    int mummyItems=0,distantArmour=0,centerTrolin=0,distantWater=0,nearRock=0;
    unsigned drawCount=M11_GameView_GetDm1CreatureDrawCount();
    unsigned short fullGroup=0,pair=0;
    int groupLane=0;
    if(floorSensor && drawCount>=1 && drawCount<=4){
        M11_Dm1CreatureHostPresentationReceipt draw={0};
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&draw);
        if(draw.valid && draw.creatureLane){
            M11_Dm1F0128PerSquareSchedulerReceipt schedule={0};
            M11_GameView_GetDm1F0128PerSquareSchedulerReceipt(&schedule);
            int planned=schedule.valid && schedule.planReady &&
                schedule.sourcePlanDispatched && schedule.planDrivenContentLoop;
            if(planned && !shots && drawCount==1 && draw.drawSequence==1 &&
               draw.creatureType==24 && draw.groupThing==0x1061 && draw.sourceMapIndex==13 &&
               draw.sourceMapX==24 && draw.sourceMapY==9 && direction==1 &&
               m11_dm1_pc34_center_lane(view,draw.sourceMapX,draw.sourceMapY,draw.depthIndex) &&
               draw.graphicsId==(draw.depthIndex==0?666:draw.depthIndex==1?925:924) &&
               M11_GameView_GetDm1FloorItemDrawCount()==(draw.depthIndex==2?3u:0u))
                dragonDepth=draw.depthIndex+1;
            /* F0179 latches the Dragon's fireball after the G668 draw.
             * Keep the completed C14 pixels above the Dragon mesh. */
            if(shots==1 && planned && drawCount==1 && draw.creatureType==24 &&
               draw.groupThing==0x1061 && draw.sourceMapIndex==13 &&
               draw.graphicsId==668 && draw.drawSequence<=2)
                spellPair=3;
            if(shots && planned && drawCount==2 && draw.creatureType==14 &&
               draw.drawSequence==2 && draw.depthIndex>=1 && draw.depthIndex<=2){
                M11_Dm1VexirkMember member;
                if(m11_dm1_pc34_vexirk_draw(view,&draw,1,&member)==1 && member.visible==2){
                    if(!member.side)spellPair=1;
                    /* D2R pair behind one D1R shot. G2028[D0R] is
                     * -1 even if another live C14 passes beside us. */
                    else if(member.side==1 && draw.depthIndex==1 && shots==1 &&
                            dm1_viewport_3d_f0115_c2500_c2900_row(0,1)<0)
                        spellPair=2;
                }
            }
            /* F0115 draws pairs and full groups in the centre lane.
             * In a side lane the viewport edge or a near wall can
             * cut or hide members of a full group.
             * Verify every C3200 anchor and group member below. */
            if(planned && drawCount>=2 && !M11_GameView_GetDm1FloorItemDrawCount() &&
               draw.creatureType==6 &&
               draw.sourceMapIndex==view->world.party.mapIndex &&
               draw.depthIndex>=0 && draw.depthIndex<=2){
                int vx=draw.sourceMapX-view->world.party.mapX;
                int vy=draw.sourceMapY-view->world.party.mapY;
                int lane=vx*dx[(direction+1)&3]+vy*dy[(direction+1)&3];
                unsigned index=THING_GET_INDEX(draw.groupThing);
                if(vx*dx[direction]+vy*dy[direction]==1+draw.depthIndex && abs(lane)<=1 &&
                   THING_GET_TYPE(draw.groupThing)==THING_TYPE_GROUP && things->groups &&
                   things->groupCount>0 && index<(unsigned)things->groupCount){
                    groupLane=lane;
                    if(things->groups[index].count==3)fullGroup=draw.groupThing;
                    else if(things->groups[index].count==1 && !lane)pair=draw.groupThing;
                }
            }
            singleCreature=planned && drawCount==1 && !M11_GameView_GetDm1FloorItemDrawCount();
            if(singleCreature && !shots &&
               (draw.creatureType==DM1_CREATURE_TROLIN ||
                (draw.creatureType==DM1_CREATURE_WATER_ELEMENTAL && draw.depthIndex==2) ||
                (draw.creatureType==DM1_CREATURE_ROCKPILE && draw.depthIndex==0) ||
                (draw.creatureType==DM1_CREATURE_ANIMATED_ARMOUR && draw.depthIndex>=1)) &&
               m11_dm1_pc34_center_lane(view,draw.sourceMapX,draw.sourceMapY,draw.depthIndex)){
                const struct CreatureAIState_Compat *actor=m11_dm1_pc34_single_active(view,
                    draw.groupThing,draw.sourceMapIndex,draw.sourceMapX,draw.sourceMapY);
                if(actor && m11_dm1_pc34_single_facing(actor,&draw,direction)>=0){
                    distantArmour=draw.creatureType==DM1_CREATURE_ANIMATED_ARMOUR;
                    centerTrolin=draw.creatureType==DM1_CREATURE_TROLIN;
                    distantWater=draw.creatureType==DM1_CREATURE_WATER_ELEMENTAL;
                    nearRock=draw.creatureType==DM1_CREATURE_ROCKPILE;
                }
            }
            if(planned && !M11_GameView_GetDm1FloorItemDrawCount() && draw.creatureType==14 &&
               ((drawCount==1 && draw.depthIndex==1) || (drawCount==2 && draw.depthIndex==2))){
                M11_Dm1VexirkMember member;
                if(m11_dm1_pc34_vexirk_draw(view,&draw,(int)drawCount-1,&member)==1 &&
                   member.visible==(int)drawCount && member.side &&
                   (member.side==-1 || draw.depthIndex==2))
                    floorSensor->vexirkLane=member.side*(1+draw.depthIndex);
            }
            /* DUNVIEW.C F0128:8479-8542 dispatches D1L and D1R
             * before D1C. A central field can therefore cover a
             * lateral actor as well as a group in the same lane. */
            if(planned && drawCount<=3 && !M11_GameView_GetDm1FloorItemDrawCount() &&
               !draw.creatureOrdinal && draw.sourceMapIndex==view->world.party.mapIndex &&
               draw.depthIndex>=0 && draw.depthIndex<=2){
                int vx=draw.sourceMapX-view->world.party.mapX;
                int vy=draw.sourceMapY-view->world.party.mapY;
                int depth=vx*dx[direction]+vy*dy[direction];
                int lane=vx*dx[(direction+1)&3]+vy*dy[(direction+1)&3];
                for(int d=1;d<=2;d++){
                    if(depth!=draw.depthIndex+1 || (depth!=d && depth!=d+1))continue;
                    if(lane && (abs(lane)!=1 || depth!=d || d!=1))continue;
                    if(drawCount>1 && (lane || depth!=1))continue;
                    int x=view->world.party.mapX+d*dx[direction];
                    int y=view->world.party.mapY+d*dy[direction];
                    if(!progressive_visible_field(map,tiles,x,y))continue;
                    centerField=d;
                    if(depth==d && !lane)fieldActor=draw.groupThing;
                }
                /* F0678/F0679 draw D2L2/R2 before the D2 side lanes.
                 * Look for a side field beside a single D1/D2 actor.
                 * Require a bare opposite outer field below, too. */
                if(singleCreature && !centerField && depth==draw.depthIndex+1 &&
                   depth<=2 && abs(lane)<=1){
                    for(int s=-1;s<=1;s+=2){
                        int x=view->world.party.mapX+2*dx[direction]+s*dx[(direction+1)&3];
                        int y=view->world.party.mapY+2*dy[direction]+s*dy[(direction+1)&3];
                        if(progressive_visible_field(map,tiles,x,y))splitSide=s;
                    }
                }
            }
            if(planned && drawCount && drawCount<=3 && draw.creatureType==21 &&
               (draw.graphicsId==653 || draw.graphicsId==656) && !draw.depthIndex &&
               (M11_GameView_GetFloorOrnamentOrdinal(view,3,-1)==2 ||
                M11_GameView_GetFloorOrnamentOrdinal(view,3,1)==2))
                floorSensor->oituFront=1;
            oituProfile=planned && drawCount<=3 && draw.creatureType==21 &&
                (draw.graphicsId==654 || floorSensor->oituFront) && draw.depthIndex==0;
            int firstMummy=planned && drawCount==1 && draw.creatureType==10 &&
                draw.sourceMapIndex==1 && draw.groupThing==0x10a9 && !draw.creatureOrdinal &&
                !draw.mirrored && draw.depthIndex>=0 && draw.depthIndex<=2 &&
                draw.sourceMapX==view->world.party.mapX+(1+draw.depthIndex)*dx[direction] &&
                draw.sourceMapY==view->world.party.mapY+(1+draw.depthIndex)*dy[direction];
            /* The same D4 exclusions apply when the first Mummy
             * presents its back in D3C before turning toward the party. */
            floorSensor->mummyRear=firstMummy && draw.graphicsId==822 && draw.depthIndex==2 &&
                draw.destinationW==28 && draw.destinationH==36;
            mummyItems=firstMummy && view->world.party.mapIndex==1 &&
                M11_GameView_GetDm1FloorItemDrawCount()==4 &&
                ((draw.graphicsId==823 && draw.depthIndex==1 && draw.destinationW==42 &&
                  draw.destinationH==54) || ((draw.graphicsId==613 || draw.graphicsId==616) && draw.depthIndex==0));
            mummyLane=floorSensor->mummyRear || (planned && floorSensor->trio.floorMarks) ||
                (planned && drawCount==1 &&
                draw.creatureType==10 && (((draw.graphicsId==613 || draw.graphicsId==616) && draw.depthIndex==0) ||
                (draw.graphicsId==819 && draw.depthIndex==1)));
        }
    }
    if(shots && !spellPair)return 0;
    for(int y=0;y<map->height;y++)for(int x=0;x<map->width;x++){
        int vx=x-view->world.party.mapX,vy=y-view->world.party.mapY;
        int forward=vx*dx[direction]+vy*dy[direction];
        int side=vx*dx[(direction+1)&3]+vy*dy[(direction+1)&3];
        if(forward<=0 || forward>5 || abs(side)>forward+1)continue;
        unsigned square=tiles->squareData[x*map->height+y];
        unsigned element=(square&DUNGEON_SQUARE_MASK_TYPE)>>5;
        /* ReDMCSB DUNVIEW.C F0128:8466-8542 dispatches D4L..R,
         * D3L2..R2, D2L2..R2 and the near rows. For an isolated
         * floor draw, remote fields, pits and sensors outside those
         * slots cannot contribute pixels. Keep D4C and its neighbors
         * guarded even if they have no F0115 object row. */
        int outside=forward>4 || (forward>=2 && abs(side)>2);
        /* F0128:8466–8542 visits at most D4L/R and D3L2/R2.
         * These closed invisible pits have no Things. Keep open pits,
         * all scheduled squares and every source writer guarded. */
        if(distantArmour && outside && (forward==3 || forward==4) &&
           square==0x44 && M11_GameView_GetF0115ViewSquareIndex(forward,side)<0)continue;
        /* F0128:8466–8486 stops at D4L/C/R. The map 3 stair
         * at (30,31) has no Thing list and no scheduled square. */
        if(nearRock && ((forward==5 && side==3) || (forward==4 && side==-4)) &&
           square==0x6c && M11_GameView_GetF0115ViewSquareIndex(forward,side)<0){
            floorSensor->isolatedLane=1;
            continue;
        }
        /* F0128:8466-8542 has no D5 pass. A D4 outer pit
         * without a Thing list has no floor or content pass either. */
        if(spellPair && (forward>4 || (forward==4 && abs(side)>2 &&
           element==DUNGEON_ELEMENT_PIT && !(square&DUNGEON_SQUARE_MASK_THING_LIST))) &&
           M11_GameView_GetF0115ViewSquareIndex(forward,side)<0)continue;
        /* D2L2/D2R2 have no F0115 step in the active F0128 plan.
         * The outer lane draws wall-side material before the regular
         * stairs/pit lanes. Neither feature contributed source pixels in
         * the verified Couatl profiles. F0128:8466-8477 calls
         * only F0115 at D4L/C/R. Bare stairs there have no object
         * list and no stair bitmap pass. */
        if(((floorSensor && element==DUNGEON_ELEMENT_TELEPORTER && outside) ||
            (floorSensor && forward==2 && abs(side)==2 &&
             ((element==DUNGEON_ELEMENT_PIT && (square&8u)) ||
              element==DUNGEON_ELEMENT_STAIRS)) ||
            (drawCount==1 && forward==4 && abs(side)<=1 &&
             element==DUNGEON_ELEMENT_STAIRS && !(square&DUNGEON_SQUARE_MASK_THING_LIST)) ||
            (floorSensor && abs(floorSensor->vexirkLane)==3 && outside &&
             ((forward==5 && element==DUNGEON_ELEMENT_STAIRS) ||
              (floorSensor->vexirkLane<0 && forward==4 && element==DUNGEON_ELEMENT_PIT && (square&8u))) &&
             !(square&DUNGEON_SQUARE_MASK_THING_LIST)) ||
            (singleItem && (outside || (forward==4 && abs(side)==2)))) &&
           M11_GameView_GetF0115ViewSquareIndex(forward,side)<0){
            M11_Dm1F0128PerSquareSchedulerReceipt schedule={0};
            M11_GameView_GetDm1F0128PerSquareSchedulerReceipt(&schedule);
            if(schedule.valid && schedule.planReady && schedule.sourcePlanDispatched &&
               schedule.planDrivenContentLoop)continue;
        }
        /* ReDMCSB DUNVIEW.C F0128:8466-8542 has no text or floor
         * ornament outside D4L..R, D3L2..R2 or D1L..R. F0678/F0679
         * at 6837-6900 draw walls and fields only in D2L2/R2. */
        int remote=oituProfile &&
            (outside || (forward==4 && abs(side)==2) ||
             (forward<=2 && abs(side)==2)) &&
            M11_GameView_GetF0115ViewSquareIndex(forward,side)<0;
        if(remote && forward==3 && abs(side)==3 &&
           element==DUNGEON_ELEMENT_FAKEWALL && !(square&DUNGEON_SQUARE_MASK_THING_LIST)){
            floorSensor->oituProfiles=1;
            continue;
        }
        /* DUNVIEW.C F0128:8466-8542 dispatches no F0113 or F0108
         * outside the three near rows. Check all F0115 receipts and
         * every final pixel below. */
        if((centerField || splitSide || pair) && (forward>=4 || abs(side)>2 ||
           (forward==1 && abs(side)==2)))continue;
        /* Bare closed fake walls in the outer lanes draw as walls. */
        if(centerField && (abs(side)==2 || (forward==3 && abs(side)==1)) &&
           element==DUNGEON_ELEMENT_FAKEWALL &&
           !(square&(4u|DUNGEON_SQUARE_MASK_THING_LIST)))continue;
        /* DUNGEON.C F0172 treats closed pits as corridors. Check
         * their Things normally. DUNVIEW.C F0676/F0677 may also draw
         * an outer stair. Reject any unclassified writes below. */
        if(centerField==1 && forward==3){
            if(abs(side)==1 && element==DUNGEON_ELEMENT_PIT && !(square&8u))
                element=DUNGEON_ELEMENT_CORRIDOR;
            if(abs(side)==2 && element==DUNGEON_ELEMENT_STAIRS &&
               !(square&DUNGEON_SQUARE_MASK_THING_LIST))continue;
        }
        /* F0113's bare D3L2/R2 zone lies entirely inside the
         * matching D1 side zone. Require that near field below and
         * keep both disjoint from the actor. A central D1C/D2C
         * field must cover the actor with verified F0113 writes. */
        int outerPortal=!centerField && forward==3 && abs(side)==2 && !outerFieldSide;
        int nearPortal=centerField?(forward==centerField && !side):(forward==1 && abs(side)==1);
        if(splitSide){
            outerPortal=forward==2 && side==-2*splitSide;
            nearPortal=forward==2 && side==splitSide;
        }
        if((singleCreature || centerField) && element==DUNGEON_ELEMENT_TELEPORTER &&
           (outerPortal || (nearPortal && !floorSensor->fieldForward)) &&
           dm1_v1_field_square_is_visible_open_pc34(square)){
            unsigned short portal=F0511_DUNGEON_GetSquareFirstThing_Compat(
                dungeon,things,view->world.party.mapIndex,x,y);
            unsigned index=THING_GET_INDEX(portal);
            if(THING_GET_TYPE(portal)!=THING_TYPE_TELEPORTER || !things->teleporters ||
               things->teleporterCount<=0 || index>=(unsigned)things->teleporterCount ||
               things->teleporters[index].next!=fieldActor)return 0;
            if(outerPortal){
                outerFieldSide=side/2;
                continue;
            }
            if(fieldActor!=THING_ENDOFLIST){
                unsigned group=THING_GET_INDEX(fieldActor);
                if(THING_GET_TYPE(fieldActor)!=THING_TYPE_GROUP || !things->groups ||
                   things->groupCount<=0 || group>=(unsigned)things->groupCount ||
                   things->groups[group].count ||
                   F0512_DUNGEON_GetThingNext_Compat(things,fieldActor)!=THING_ENDOFLIST)return 0;
            }
            floorSensor->fieldForward=forward;
            floorSensor->fieldSide=side;
            continue;
        }
        if(element!=DUNGEON_ELEMENT_WALL &&
           element!=DUNGEON_ELEMENT_CORRIDOR &&
           element!=DUNGEON_ELEMENT_DOOR) return 0;
        if(element==DUNGEON_ELEMENT_DOOR && (square&7u)>4u) return 0;
        unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(
            dungeon,things,view->world.party.mapIndex,x,y);
        if(distantArmour && forward==5 && abs(side)==2 && element==DUNGEON_ELEMENT_CORRIDOR &&
           THING_GET_TYPE(thing)==THING_TYPE_SENSOR &&
           M11_GameView_GetF0115ViewSquareIndex(forward,side)<0){
            if(!progressive_remote_armour_sensors(things,map,thing))return 0;
            continue;
        }
        int guard,frontOrnament=-1;
        for(guard=0;guard<64 && thing!=THING_NONE && thing!=THING_ENDOFLIST;guard++){
            unsigned type=THING_GET_TYPE(thing),index=THING_GET_INDEX(thing);
            /* DUNVIEW.C F0128:8466-8477 only visits D4L/C/R through
             * F0162 (DUNGEON.C:1762 skips sensors) and F0115. PC34
             * G2028[16..18] is -1, so a D4 weapon cannot reach C2500
             * (DUNVIEW.C:373,4811,4923). Keep visiting the chain and
             * protect all nearer item and door writers as usual.
             * F0128 has no D5 pass. A verified three-member formation
             * also excludes unowned pixels across the whole viewport. */
            if(mummyLane && (forward==4 || (forward==5 && floorSensor->trio.floorMarks)) &&
               element==DUNGEON_ELEMENT_WALL &&
               dm1_viewport_3d_f0115_c2500_c2900_row(forward,side)<0 &&
               (type==THING_TYPE_SENSOR || type==THING_TYPE_WEAPON)){
                if(things->thingCounts[type]<=0 || index>=(unsigned)things->thingCounts[type] ||
                   (type==THING_TYPE_SENSOR && (!things->sensors || things->sensorCount<=0 ||
                       index>=(unsigned)things->sensorCount)) ||
                   (type==THING_TYPE_WEAPON && (!things->weapons || things->weaponCount<=0 ||
                       index>=(unsigned)things->weaponCount)))return 0;
                thing=F0512_DUNGEON_GetThingNext_Compat(things,thing);
                continue;
            }
            /* DUNGEON.C F0172:2573 maps cells relative to the party.
             * DUNVIEW.C F0676:6263 and F0677:6330 draw only the right
             * face of D3L2 and left face of D3R2. F0128 has no D4
             * outer or D5 wall pass. D3C cannot show a back-face text
             * behind the pair. Require an empty F0107 list. */
            int outerText=fullGroup && forward>=3 &&
                (abs(side)==2 || (groupLane && forward>=4 && abs(side)==3 &&
                                  M11_GameView_GetF0115ViewSquareIndex(forward,side)<0));
            int backText=pair && !side && forward==3;
            int rockText=nearRock && ((forward==5 && side==1) || (forward==4 && side==4)) &&
                M11_GameView_GetF0115ViewSquareIndex(forward,side)<0;
            if((outerText || backText || rockText) && type==THING_TYPE_TEXTSTRING && !guard &&
               element==DUNGEON_ELEMENT_WALL &&
               things->textStrings && things->textStringCount>0 &&
               index<(unsigned)things->textStringCount &&
               F0512_DUNGEON_GetThingNext_Compat(things,thing)==THING_ENDOFLIST){
                int face=(THING_GET_CELL(thing)+4-direction)&3;
                M11_Dm1ViewportInscriptionDrawFrameReceipt frame={0};
                M11_GameView_GetDm1ViewportInscriptionDrawFrameReceipt(&frame);
                if((backText && face!=0) || (outerText && forward==3 && face==(side<0?1:3)) ||
                   !frame.valid ||
                   frame.mapIndex!=view->world.party.mapIndex || frame.direction!=direction ||
                   frame.partyX!=view->world.party.mapX || frame.partyY!=view->world.party.mapY ||
                   frame.count || frame.overflow)return 0;
                if(rockText){
                    if(things->thingCounts[type]<=0 || index>=(unsigned)things->thingCounts[type] ||
                       things->textStrings[index].next!=THING_ENDOFLIST)return 0;
                    floorSensor->isolatedLane=1;
                }
                if(fullGroup)floorSensor->screamerGroup=fullGroup;
                break;
            }
            /* F0107 draws the unreadable inscription on the D2 side
             * wall. Match the actual draw and its TextString before
             * verifying the final F0791 raster below. */
            if(singleCreature && !centerField && forward==2 && abs(side)==1 &&
               type==THING_TYPE_TEXTSTRING && element==DUNGEON_ELEMENT_WALL &&
               !floorSensor->fieldTextSide){
                M11_Dm1ViewportInscriptionDrawFrameReceipt frame={0};
                M11_GameView_GetDm1ViewportInscriptionDrawFrameReceipt(&frame);
                if(!frame.valid || frame.overflow || frame.count!=1 ||
                   frame.mapIndex!=view->world.party.mapIndex || frame.direction!=direction ||
                   frame.partyX!=view->world.party.mapX || frame.partyY!=view->world.party.mapY ||
                   frame.entries[0].mapX!=x || frame.entries[0].mapY!=y ||
                   frame.entries[0].textStringIndex!=(int)index || !frame.entries[0].materialAvailable ||
                   !things->textStrings || things->textStringCount<=0 ||
                   index>=(unsigned)things->textStringCount || !things->textStrings[index].visible ||
                   things->textStrings[index].next!=THING_ENDOFLIST)return 0;
                floorSensor->fieldTextSide=side;
                thing=THING_ENDOFLIST;
                continue;
            }
            if(remote && type==THING_TYPE_TEXTSTRING && element==DUNGEON_ELEMENT_WALL &&
               things->thingCounts[type]>0 && index<(unsigned)things->thingCounts[type]){
                floorSensor->oituProfiles=1;
                thing=F0512_DUNGEON_GetThingNext_Compat(things,thing);
                continue;
            }
            if(type==THING_TYPE_SENSOR){
                if(!things->sensors || things->sensorCount<=0 ||
                   index>=(unsigned)things->sensorCount || things->thingCounts[type]<=0 ||
                   index>=(unsigned)things->thingCounts[type])return 0;
                /* DUNVIEW.C F0128:8491-8542, F0676:6284 and F0108:3959.
                 * The Dragon's left sensor pair has no floor ornament.
                 * D3L2 still runs F0108, so check the final plane too. */
                if(dragonDepth && !guard && forward==dragonDepth && side==-2 &&
                   element==DUNGEON_ELEMENT_CORRIDOR && things->sensors[index].sensorType==3 &&
                   !things->sensors[index].ornamentOrdinal &&
                   !M11_GameView_GetFloorOrnamentOrdinal(view,forward,side) &&
                   !dm1_v1_floor_footprints_visible_pc34(&view->championScents,
                       view->world.party.mapIndex,x,y,square,
                       view->world.magic.firstScentIndex,view->world.magic.lastScentIndex)){
                    unsigned short next=F0512_DUNGEON_GetThingNext_Compat(things,thing);
                    unsigned tail=THING_GET_INDEX(next);
                    if(THING_GET_TYPE(next)!=THING_TYPE_SENSOR ||
                       tail>=(unsigned)things->sensorCount || tail>=(unsigned)things->thingCounts[type] ||
                       things->sensors[tail].sensorType!=8 || things->sensors[tail].ornamentOrdinal ||
                       F0512_DUNGEON_GetThingNext_Compat(things,next)!=THING_ENDOFLIST)return 0;
                    floorSensor->dragonLane=dragonDepth;
                    break;
                }
                /* F0172:2665–2719 selects M558. The type 8 party
                 * possession sensors on the left have no ornament.
                 * F0676 can still draw the D3L2 floor. Require both
                 * an empty source ordinal and the final F0108 page. */
                if(centerTrolin && !guard && side==-2 && forward<=3 &&
                   element==DUNGEON_ELEMENT_CORRIDOR && things->sensors[index].sensorType==8 &&
                   !things->sensors[index].ornamentOrdinal &&
                   F0512_DUNGEON_GetThingNext_Compat(things,thing)==THING_ENDOFLIST &&
                   !M11_GameView_GetFloorOrnamentOrdinal(view,forward,side) &&
                   !dm1_v1_floor_footprints_visible_pc34(&view->championScents,
                       view->world.party.mapIndex,x,y,square,
                       view->world.magic.firstScentIndex,view->world.magic.lastScentIndex)){
                    floorSensor->trolinLane=1;
                    break;
                }
                /* F0128:8466–8477 has no D5 pass. F0162 skips the
                 * unornamented pressure sensor at D4L and F0115:5198
                 * stops before drawing that distant group. */
                if(centerTrolin && !guard && side==-1 && forward>=4 &&
                   element==DUNGEON_ELEMENT_CORRIDOR && things->sensors[index].sensorType==3 &&
                   !things->sensors[index].ornamentOrdinal){
                    unsigned short next=F0512_DUNGEON_GetThingNext_Compat(things,thing);
                    int group=THING_GET_INDEX(next);
                    if(THING_GET_TYPE(next)!=THING_TYPE_GROUP || !things->groups ||
                       group>=things->groupCount || group>=things->thingCounts[THING_TYPE_GROUP] ||
                       things->groups[group].creatureType!=DM1_CREATURE_TROLIN ||
                       things->groups[group].count!=3 ||
                       F0512_DUNGEON_GetThingNext_Compat(things,next)!=THING_ENDOFLIST)return 0;
                    floorSensor->trolinLane=1;
                    break;
                }
                /* F0128:8466–8542 has no D5L3 pass. Only a terminal
                 * unornamented pressure sensor may be skipped. */
                if(distantWater && !guard && forward==5 && side==-3 &&
                   element==DUNGEON_ELEMENT_CORRIDOR &&
                   M11_GameView_GetF0115ViewSquareIndex(forward,side)<0 &&
                   things->sensors[index].sensorType==3 && !things->sensors[index].ornamentOrdinal &&
                   F0512_DUNGEON_GetThingNext_Compat(things,thing)==THING_ENDOFLIST){
                    floorSensor->isolatedLane=1;
                    break;
                }
                /* F0128:8466-8542 has no D5 pass. Neither remote
                 * sensor has an F0172 ornament. Validate the rest of
                 * the chain even though this square cannot draw. */
                if(floorSensor && forward==5 && element==DUNGEON_ELEMENT_CORRIDOR &&
                   M11_GameView_GetF0115ViewSquareIndex(forward,side)<0 &&
                   ((floorSensor->vexirkLane==-2 && things->sensors[index].sensorType==3) ||
                    (floorSensor->vexirkLane==3 && things->sensors[index].sensorType==1)) &&
                   !things->sensors[index].ornamentOrdinal){
                    thing=F0512_DUNGEON_GetThingNext_Compat(things,thing);
                    continue;
                }
                /* D3R: F0172 selects no floor decoration above the
                 * unornamented C003 sensor. Its immediate successor
                 * must be this very pair. F0115 still owns both draws. */
                if(floorSensor && floorSensor->vexirkLane==3 && forward==3 && side==1 &&
                   !guard && element==DUNGEON_ELEMENT_CORRIDOR &&
                   things->sensors[index].sensorType==3 && !things->sensors[index].ornamentOrdinal &&
                   F0512_DUNGEON_GetThingNext_Compat(things,thing)==0x1049 &&
                   !M11_GameView_GetFloorOrnamentOrdinal(view,forward,side) &&
                   !dm1_v1_floor_footprints_visible_pc34(&view->championScents,
                       view->world.party.mapIndex,x,y,square,
                       view->world.magic.firstScentIndex,view->world.magic.lastScentIndex)){
                    thing=F0512_DUNGEON_GetThingNext_Compat(things,thing);
                    continue;
                }
                /* F0172 supplies no M558 ornament for ordinal zero.
                 * D2L2/R2 have no F0108 step. */
                if((centerField || splitSide || pair) && element==DUNGEON_ELEMENT_CORRIDOR &&
                   (!things->sensors[index].ornamentOrdinal || (forward==2 && abs(side)==2))){
                    thing=F0512_DUNGEON_GetThingNext_Compat(things,thing);
                    continue;
                }
                /* A D3 side plate can be entirely hidden. Check that
                 * no F0108 marks survived in either split-field view. */
                if(splitSide && forward==3 && side &&
                   element==DUNGEON_ELEMENT_CORRIDOR && things->sensors[index].sensorType==3 &&
                   things->sensors[index].ornamentOrdinal<=map->floorOrnamentCount &&
                   M11_GameView_GetFloorOrnamentOrdinal(view,forward,side)==things->sensors[index].ornamentOrdinal){
                    thing=F0512_DUNGEON_GetThingNext_Compat(things,thing);
                    continue;
                }
                /* Several C003 sensors may select one D3C F0108
                 * plate. Require a consistent source selection. */
                if(centerField==1 && forward==3 && !side &&
                   element==DUNGEON_ELEMENT_CORRIDOR && things->sensors[index].sensorType==3 &&
                   things->sensors[index].ornamentOrdinal &&
                   things->sensors[index].ornamentOrdinal<=map->floorOrnamentCount &&
                   M11_GameView_GetFloorOrnamentOrdinal(view,3,0)==things->sensors[index].ornamentOrdinal){
                    floorSensor->fieldPlate=1;
                    thing=F0512_DUNGEON_GetThingNext_Compat(things,thing);
                    continue;
                }
                if(remote && element==DUNGEON_ELEMENT_CORRIDOR){
                    floorSensor->oituProfiles=1;
                    thing=F0512_DUNGEON_GetThingNext_Compat(things,thing);
                    continue;
                }
                /* ReDMCSB DUNVIEW.C F0128:8466-8542 has no D5 wall
                 * or object step. Still validate the entire chain. */
                if(oituProfile && forward==5 && element==DUNGEON_ELEMENT_WALL &&
                   M11_GameView_GetF0115ViewSquareIndex(forward,side)<0){
                    if(drawCount>1)floorSensor->oituProfiles=1;
                    thing=F0512_DUNGEON_GetThingNext_Compat(things,thing);
                    continue;
                }
                /* ReDMCSB DUNGEON.C F0172 selects sensor wall ornaments.
                 * The F0107/F0791 writer page protects their actual pixels
                 * from the static surface pass and from creature geometry. */
                if(element==DUNGEON_ELEMENT_WALL){
                    static uint8_t ornaments[224u*136u*4u],owners[224u*136u];
                    unsigned count=0;
                    if(!things->sensors || things->sensorCount<=0 ||
                       index>=(unsigned)things->sensorCount ||
                       things->thingCounts[type]<=0 || index>=(unsigned)things->thingCounts[type] ||
                       !things->sensors[index].ornamentOrdinal ||
                       things->sensors[index].ornamentOrdinal>map->wallOrnamentCount)

                        return 0;
                    if(!wallOrnamentsVerified){
                        if(!M11_GameView_CopyDm1ModernWallOrnamentsRgba(
                               view,ornaments,sizeof(ornaments),&count) ||
                           !M11_GameView_CopyDm1ModernProgressiveOwnership(view,owners,sizeof(owners)))
                            return 0;
                        for(unsigned i=0;i<224u*136u;i++)
                            if(ornaments[4u*i+3u] && owners[i])return 0;
                        wallOrnamentsVerified=1;
                    }
                    if(mummyItems && forward==3 && !side &&
                       THING_GET_CELL(thing)==((direction+2)&3) &&
                       view->ornamentCacheSourceValid[1] && things->sensors[index].ornamentOrdinal<=16)
                        frontOrnament=view->wallOrnamentIndices[1][things->sensors[index].ornamentOrdinal-1];
                    thing=F0512_DUNGEON_GetThingNext_Compat(things,thing);
                    continue;
                }
                /* ReDMCSB DUNGEON.C F0172:2625-2719 selects M558.
                 * DUNVIEW.C F0676:6284 and F0677:6351 send it to F0108,
                 * which skips zero at line 3959. Only allow the single
                 * unornamented outer sensor observed with G654. */
                if(oituProfile && drawCount==1 && forward==3 && abs(side)==2 && !guard &&
                   element==DUNGEON_ELEMENT_CORRIDOR &&
                   things->sensors[index].sensorType==6 &&
                   !things->sensors[index].ornamentOrdinal &&
                   F0512_DUNGEON_GetThingNext_Compat(things,thing)==THING_ENDOFLIST &&
                   !M11_GameView_GetFloorOrnamentOrdinal(view,forward,side) &&
                   !dm1_v1_floor_footprints_visible_pc34(&view->championScents,
                       view->world.party.mapIndex,x,y,square,
                       view->world.magic.firstScentIndex,view->world.magic.lastScentIndex))break;
                /* Five C003 sensors may share one D3 side square.
                 * F0172 produces one M558 value. Require every record
                 * to agree before checking the final F0108 writer page. */
                if(oituProfile && forward==3 && abs(side)==1 &&
                   element==DUNGEON_ELEMENT_CORRIDOR && things->sensors[index].sensorType==3 &&
                   things->sensors[index].ornamentOrdinal==2 && map->floorOrnamentCount>=2 &&
                   M11_GameView_GetFloorOrnamentOrdinal(view,forward,side)==2 &&
                   (!floorSensor->side || (floorSensor->forward==forward &&
                                           floorSensor->side==side))){
                    floorSensor->oituProfiles=1;
                    floorSensor->forward=forward;
                    floorSensor->side=side;
                    thing=F0512_DUNGEON_GetThingNext_Compat(things,thing);
                    continue;
                }
                /* ReDMCSB DUNGEON.C F0172:2625-2719 selects M558.
                 * DUNVIEW.C F0108:3989-3998 uses the native side zones.
                 * Only the creature pass can protect the ornament.
                 * Leave mixed items and extra visible sensors guarded. */
                if(!floorSensor || element!=DUNGEON_ELEMENT_CORRIDOR ||
                   M11_GameView_GetDm1FloorItemDrawCount())return 0;
                unsigned ordinal=things->sensors[index].ornamentOrdinal;
                if(!ordinal || ordinal>map->floorOrnamentCount)return 0;
                if(forward==3 && abs(side)==4){
                    /* ReDMCSB DUNVIEW.C F0128:8491-8542 reaches only
                     * D3L2..R2. The G909 profile has one remote sensor
                     * beyond these slots. Require an active source plan. */
                    M11_Dm1F0128PerSquareSchedulerReceipt schedule={0};
                    M11_GameView_GetDm1F0128PerSquareSchedulerReceipt(&schedule);
                    if(floorSensor->outside || !schedule.valid || !schedule.planReady ||
                       !schedule.sourcePlanDispatched || !schedule.planDrivenContentLoop ||
                       M11_GameView_GetF0115ViewSquareIndex(forward,side)>=0)return 0;
                    floorSensor->outside=1;
                }else{
                    if(floorSensor->side || forward>2 || abs(side)!=1 ||
                       (int)ordinal!=M11_GameView_GetFloorOrnamentOrdinal(view,forward,side))
                        return 0;
                    floorSensor->forward=forward;
                    floorSensor->side=side;
                }
            }else if(type==THING_TYPE_DOOR){
                /* Door pixels and separately drawn button rectangles are
                 * excluded from the final source-surface ownership page.
                 * Other meshes may therefore be admitted without replacing
                 * these overlays. Panel admission has its own bitmap checks. */
                if(element!=DUNGEON_ELEMENT_DOOR || !things->doors ||
                   index>=(unsigned)things->doorCount)return 0;
                if(spellPair && things->doors[index].button &&
                   (forward!=4 || abs(side)!=5 || (square&7u)!=4u ||
                    guard || things->doors[index].next!=THING_ENDOFLIST))return 0;
            }else if(mummyItems && element==DUNGEON_ELEMENT_WALL && forward==3 && !side &&
                     type==THING_TYPE_WEAPON && frontOrnament==49){
                /* F0118 (DUNVIEW.C:6716-6720) returns after F0107
                 * unless this face is an alcove. The stored Falchion
                 * has no C2548 draw. Preserve the actual G358 writes. */
                M11_Dm1WallOrnamentHostPresentationReceipt wall={0};
                M11_GameView_GetDm1WallOrnamentHostPresentationReceipt(&wall);
                if(!wall.valid || wall.viewWallIndex!=3 || wall.graphicIndex!=358 ||
                   wall.globalOrnamentIndex!=frontOrnament ||
                   wall.width!=G358_WIDTH || wall.height!=G358_HEIGHT ||
                   wall.destinationX<0 || wall.destinationX>SOURCE_W-G358_WIDTH ||
                   wall.destinationY<VIEW_Y || wall.destinationY>VIEW_Y+SOURCE_H-G358_HEIGHT ||
                   dm1_v1_wall_ornament_is_alcove_global_pc34(frontOrnament) ||
                   THING_GET_CELL(thing)!=((direction+2)&3) ||
                   !things->weapons || things->weaponCount<=0 || things->thingCounts[type]<=0 ||
                   index>=(unsigned)things->thingCounts[type] ||
                   index>=(unsigned)things->weaponCount || things->weapons[index].type!=9 ||
                   things->weapons[index].next!=THING_ENDOFLIST)return 0;
                floorSensor->mummyWall=1;
                floorSensor->wallX=wall.destinationX;
                floorSensor->wallY=wall.destinationY-VIEW_Y;
            }else if(type==THING_TYPE_PROJECTILE && element==DUNGEON_ELEMENT_CORRIDOR &&
                     ((spellPair==1 && !side && forward<=2) ||
                      (spellPair==2 && side==1 && forward==1) ||
                      (spellPair==3 && !side && forward<=3)) &&
                     index<PROJECTILE_LIST_CAPACITY){
                uint64_t bit=UINT64_C(1)<<index;
                const struct ProjectileInstance_Compat *live=&view->world.projectiles.entries[index];
                if((floorSensor->spellSlots&bit) || live->mapX!=x || live->mapY!=y ||
                   live->cell!=(int)THING_GET_CELL(thing))return 0;
                floorSensor->spellSlots|=bit;
            }else if(type==THING_TYPE_EXPLOSION){
                /* I34 ENDGAME.C F0446:910-924 leaves C050 in the list.
                 * DUNVIEW.C F0115:6199-6203 skips the field only after
                 * G0077 is set. Keep all visible bursts and cages indexed. */
                if(!floorSensor || drawCount!=1 || view->dm1Pc34F0446Phase!=2 ||
                   !view->endgameDoNotDrawFluxcages ||
                   !dm1_v1_f0446_source_program_admitted_pc34(view->bootAssetMd5) ||
                   !things->explosions || things->explosionCount<=0 ||
                   index>=(unsigned)things->explosionCount)return 0;
                M11_Dm1CreatureHostPresentationReceipt lord={0};
                M11_GameView_GetDm1CreatureHostPresentationReceipt(&lord);
                const unsigned char *raw=dm1_v1_dungeon_get_thing_data_pc34(things,thing);
                const struct DungeonExplosion_Compat *cage=&things->explosions[index];
                if(!lord.valid || lord.graphicsId!=670 || lord.creatureType!=DM1_CREATURE_GREY_LORD ||
                   lord.groupThing!=view->dm1Pc34F0446ChaosThing || lord.depthIndex ||
                   !raw || raw[2]!=C050_EXPLOSION_FLUXCAGE || raw[3] ||
                   cage->type!=C050_EXPLOSION_FLUXCAGE || cage->centered || cage->attack ||
                   cage->next!=(unsigned)(raw[0]|raw[1]<<8))return 0;
            }else if(type!=THING_TYPE_GROUP &&
                !(element==DUNGEON_ELEMENT_CORRIDOR &&
                  type>=THING_TYPE_WEAPON && type<=THING_TYPE_JUNK) &&
                !(element==DUNGEON_ELEMENT_WALL &&
                  progressive_alcove_chest(view,thing,x,y))) return 0;
            thing=F0512_DUNGEON_GetThingNext_Compat(things,thing);
        }
        if(guard==64)return 0;
    }
    if(pair)floorSensor->screamerGroup=pair;
    if(centerField && !floorSensor->fieldForward)return 0;
    if(splitSide){
        if(floorSensor->fieldSide!=splitSide || outerFieldSide!=-splitSide)return 0;
        floorSensor->splitField=1;
    }else if(outerFieldSide){
        if(floorSensor->fieldSide!=outerFieldSide)return 0;
        /* The remote D3 sensor passed the schedule check above.
         * It has no F0108 or F0115 slot in this field view. */
        floorSensor->outside=0;
    }
    if(floorSensor && floorSensor->fieldTextSide &&
       floorSensor->fieldTextSide!=floorSensor->fieldSide)return 0;
    return !floorSensor || !floorSensor->outside || floorSensor->forward==2;
}

/* Authenticate the single F0107 inscription against all final wall
 * writers. Reuse the pending primitive's mask until the field and
 * creature pages have also passed the full partition check. */
static int progressive_field_inscription(const M11_GameViewState *view,
    const M11_Dm1CreatureHostPresentationReceipt *draw,const uint8_t *indexed,
    const uint8_t palette[256][3],uint8_t *mask)
{
    M11_Dm1ViewportInscriptionIndexedMaterial text;
    unsigned count=0,matched=0;
    if(!M11_GameView_CopyDm1ViewportInscriptionIndexedMaterial(0,&text) ||
       !text.valid || text.width<1 || text.height<1 ||
       text.width>M11_DM1_VIEWPORT_INSCRIPTION_PIXEL_SIDE ||
       text.height>M11_DM1_VIEWPORT_INSCRIPTION_PIXEL_SIDE ||
       text.destinationX<0 || text.destinationX>SOURCE_W-text.width ||
       text.destinationY<VIEW_Y || text.destinationY>VIEW_Y+SOURCE_H-text.height ||
       (draw->destinationX<text.destinationX+text.width &&
        draw->destinationX+draw->destinationW>text.destinationX) ||
       !M11_GameView_CopyDm1ModernWallOrnamentsRgba(
           view,mask,SOURCE_W*SOURCE_H*4u,&count) || !count)return 0;
    for(int y=0;y<text.height;y++)for(int x=0;x<text.width;x++){
        int at=y*M11_DM1_VIEWPORT_INSCRIPTION_PIXEL_SIDE+x;
        if(!text.alpha[at])continue;
        int px=text.destinationX+x,py=text.destinationY+y;
        const uint8_t *sample=mask+4*((py-VIEW_Y)*SOURCE_W+px);
        unsigned color=indexed[py*320+px];
        if(!sample[3] || color!=(16u|text.indexed[at]) ||
           memcmp(sample,palette[color],3))return 0;
        matched++;
    }
    return count==matched;
}

/* F0115 turns the ACTIVE_GROUP cell of a member to the view: cells 0 and
 * 1 are the far half of the square. A member is drawn at the C3200 point
 * of its own cell, whatever its number in the group is. */
static int progressive_member_cell(unsigned cells,int member,int direction)
{
    return (int)(((cells>>(member*2))+4u-(unsigned)direction)&3u);
}

static int progressive_member_zone(int set,int forward,int lane,unsigned cells,
    int member,int direction,int *x,int *y,unsigned *occupied)
{
    int cell=progressive_member_cell(cells,member,direction);
    if(*occupied&(1u<<cell))return 0;
    *occupied|=1u<<cell;
    return dm1_v1_f0115_creature_zone_pc34(set,
        dm1_v1_f0115_creature_row_pc34(forward,lane),cell,x,y);
}

/* F0115 projects the same group graphic at each C3200 anchor. The
 * individual ACTIVE directions can differ during a turn. Require the
 * selected bitmap and mirror, plus a complete unobstructed group, before
 * using the stored direction and separate front and back row depths. */
int M11_Dm1ModernBindMummyTrio(const M11_GameViewState *view,const uint8_t *indexed,
    M11_Dm1ModernMummyTrio *trio)
{
    static uint8_t marks[SOURCE_W*SOURCE_H],owner[SOURCE_W*SOURCE_H];
    static uint8_t actual[SOURCE_W*SOURCE_H],expected[SOURCE_W*SOURCE_H];
    static uint8_t projected[64u*82u*4u];
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    M11_Dm1CreatureHostPresentationReceipt last={0};
    if(!trio)return 0;
    *trio=(M11_Dm1ModernMummyTrio){0};
    if(!view || !indexed || M11_GameView_GetDm1CreatureDrawCount()!=3 ||
       M11_GameView_GetDm1CreatureDrawOverflow() || M11_GameView_GetDm1FloorItemDrawCount() ||
       M11_GameView_GetDm1ProjectileDrawCount() || M11_GameView_GetDm1ProjectileDrawOverflow())return 0;
    M11_GameView_GetDm1CreatureHostPresentationReceipt(&last);
    const struct DungeonThings_Compat *things=view->world.things;
    unsigned index=THING_GET_INDEX(last.groupThing);
    int direction=view->world.party.direction&3;
    if(last.depthIndex<0 || last.depthIndex>2)return 0;
    int depth=last.depthIndex+1;
    if(!last.valid || last.creatureType!=10 || last.creatureOrdinal<0 || last.creatureOrdinal>2 ||
       THING_GET_TYPE(last.groupThing)!=THING_TYPE_GROUP || !things || !things->groups ||
       things->groupCount<=0 || index>=(unsigned)things->groupCount ||
       things->groups[index].count!=2 || things->groups[index].creatureType!=10 ||
       view->world.creatureAICount<0 || view->world.creatureAICount>GAMEWORLD_CREATURE_AI_CAPACITY ||
       last.sourceMapIndex!=view->world.party.mapIndex ||
       last.sourceMapX!=view->world.party.mapX+depth*dx[direction] ||
       last.sourceMapY!=view->world.party.mapY+depth*dy[direction])return 0;
    M11_Dm1F0128PerSquareSchedulerReceipt schedule={0};
    M11_GameView_GetDm1F0128PerSquareSchedulerReceipt(&schedule);
    if(!schedule.valid || !schedule.planReady || !schedule.sourcePlanDispatched ||
       !schedule.planDrivenContentLoop)return 0;
    int facing=things->groups[index].direction,mirror=0;
    if((depth==1 && last.graphicsId!=613 && last.graphicsId!=615) ||
       (depth==2 && last.graphicsId!=821) || (depth==3 && last.graphicsId!=820) ||
       M11_GameView_GetCreatureSpriteForView(10,depth-1,facing,direction,0,&mirror)!=last.graphicsId ||
       mirror!=last.mirrored)return 0;
    unsigned cells,occupied=0;
    if(!dm1_v1_dungeon_get_group_cells_f0145_pc34(things,view->world.creatureAI,
        view->world.creatureAICount,view->world.partyMapIndex,last.sourceMapIndex,(int)index,&cells) ||
       !M11_GameView_CopyDm1ModernPlanes(view,owner,marks,sizeof(marks)) ||
       !M11_GameView_CopyDm1ModernProgressiveOwnership(view,owner,sizeof(owner)) ||
       !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(view,actual,sizeof(actual)))return 0;
    memset(expected,0,sizeof(expected));
    for(unsigned j=0;j<3;j++){
        unsigned w,h;
        M11_Dm1CreatureHostPresentationReceipt r={0};
        int x,y;
        if(!M11_GameView_CopyDm1CreatureDrawProjectedRgba((M11_GameViewState *)view,j,&r,
                projected,sizeof(projected),&w,&h) ||
           !r.valid || !r.creatureLane || r.groupThing!=last.groupThing ||
           r.creatureOrdinal<0 || r.creatureOrdinal>2 || r.creatureType!=10 || r.sourceMapIndex!=last.sourceMapIndex ||
           r.sourceMapX!=last.sourceMapX || r.sourceMapY!=last.sourceMapY ||
           r.depthIndex!=depth-1 || r.graphicsId!=last.graphicsId || r.mirrored!=mirror ||
           !things->groups[index].health[r.creatureOrdinal] ||
           !progressive_member_zone(0,depth,0,cells,r.creatureOrdinal,direction,&x,&y,&occupied) ||
           !w || !h || w>64 || h>82 || r.destinationW!=(int)w || r.destinationH!=(int)h ||
           r.destinationX<0 || r.destinationX>SOURCE_W-(int)w ||
           r.destinationY<VIEW_Y || r.destinationY>VIEW_Y+SOURCE_H-(int)h ||
           r.destinationX!=x-((int)w+1)/2 || r.destinationY!=VIEW_Y+y+1-(int)h)return 0;
        if(progressive_member_cell(cells,r.creatureOrdinal,direction)<2)trio->farMembers|=1u<<j;
        for(unsigned v=0;v<h;v++)for(unsigned u=0;u<w;u++)
            if(projected[4u*(v*w+u)+3u])
                expected[(r.destinationY-VIEW_Y+v)*SOURCE_W+r.destinationX+u]=(uint8_t)(j+1u);
    }
    unsigned seen=0;
    for(unsigned i=0;i<sizeof(actual);i++){
        if(actual[i]!=expected[i] || (actual[i]!=0)+(owner[i]!=0)!=1 ||
           (marks[i] && (owner[i]!=2u || marks[i]!=indexed[(i/SOURCE_W+VIEW_Y)*320u+i%SOURCE_W])))
            return 0;
        if(actual[i])seen|=1u<<(actual[i]-1u);
    }
    if(seen!=7u)return 0;
    trio->floorMarks=marks;
    trio->facing=facing;
    return 1;
}

/* F0115 draws are numbered from one. The wall order records the
 * number of draws already dispatched when F0104/F0105 wrote here. */
static int progressive_creature_writer_matches(unsigned ordinal,unsigned count,
    int opaque,unsigned last,unsigned wallAfter,unsigned surface)
{
    int clipped=!last && wallAfter>ordinal && surface==1u;
    return last<=count && wallAfter<=count && (!last || last>wallAfter) &&
        (opaque?(last>ordinal || clipped):last!=ordinal+1u);
}

/* F0115 draws four overlapping C2500 objects in D2C before the
 * approaching Mummy. Validate each final writer against its own
 * projection, leaving these objects on the indexed source page. */
static int progressive_mummy_items(const M11_GameViewState *view,const uint8_t *indexed,
    const uint8_t palette[256][3],const uint8_t *writers,uint8_t *items,uint8_t *rgba)
{
    const unsigned pixels=SOURCE_W*SOURCE_H;
    if(!M11_GameView_CopyDm1ModernProgressiveItemOwners(view,items,pixels))return 0;
    for(unsigned j=0;j<4;j++){
        M11_Dm1FloorItemHostPresentationReceipt draw={0};
        unsigned width,height,opaque=0;
        if(!M11_GameView_CopyDm1FloorItemDrawProjectedRgba((M11_GameViewState *)view,j,
               &draw,rgba,pixels*4u,&width,&height) ||
           !draw.valid || !draw.floorItemLane || draw.sourceZone!=2500 ||
           draw.sourceMapIndex!=1 || draw.sourceMapX!=6 || draw.sourceMapY!=3 ||
           draw.destinationW!=(int)width || draw.destinationH!=(int)height ||
           !width || width>SOURCE_W || !height || height>SOURCE_H ||
           draw.destinationX<0 || draw.destinationX>SOURCE_W-(int)width ||
           draw.destinationY<VIEW_Y || draw.destinationY>VIEW_Y+SOURCE_H-(int)height)return 0;
        for(unsigned i=0;i<pixels;i++)if(items[i]==j+1){
            int x=(int)(i%SOURCE_W)-draw.destinationX;
            int y=(int)(i/SOURCE_W)+VIEW_Y-draw.destinationY;
            if((unsigned)x>=width || (unsigned)y>=height)return 0;
            const uint8_t *p=rgba+4u*((unsigned)y*width+(unsigned)x);
            if(p[3]!=255 || memcmp(p,palette[indexed[(i/SOURCE_W+VIEW_Y)*320u+i%SOURCE_W]],3))
                return 0;
        }
        /* F0115:4837-4923. G616 can cover the entire first drop.
         * Every opaque texel must still belong to this draw, a later
         * validated item or the sole nearer creature. */
        for(unsigned y=0;y<height;y++)for(unsigned x=0;x<width;x++){
            if(!rgba[(y*width+x)*4u+3u])continue;
            unsigned i=(draw.destinationY-VIEW_Y+y)*SOURCE_W+draw.destinationX+x;
            if(writers[i]!=1u && items[i]<j+1u)return 0;
            opaque++;
        }
        if(!opaque)return 0;
    }
    return 1;
}

/* Source receipts identify the group/member. The writer page restricts
 * replacement to pixels actually owned by that draw. Geometry may extend
 * over source static surfaces, with ordinary scene depth testing. */
/* F0115:5668-5686 draws a C14 after the creatures in its cell.
 * Accept the reviewed Vexirk pair and Dragon cast sequences only.
 * Their final opaque samples remain indexed over the creature mesh. */
static int progressive_creature_spells(const M11_GameViewState *view,
    const uint8_t *indexed,const uint8_t palette[256][3],const uint8_t *writers,
    ProgressiveFloorSensor *floorSensor)
{
    static uint8_t mask[SOURCE_W*SOURCE_H];
    uint8_t pixels[32*32*4];
    uint64_t remaining=floorSensor->spellSlots;
    M11_Dm1CreatureHostPresentationReceipt creature={0};
    M11_GameView_GetDm1CreatureHostPresentationReceipt(&creature);
    int dragon=creature.valid && creature.creatureType==24 &&
        creature.groupThing==0x1061 && creature.graphicsId==668 &&
        creature.sourceMapIndex==13;
    /* F0115 visits the far cells first. A shot that has just left the
     * mouth lies in a far cell and draws before the centred Dragon. */
    int behind=dragon && creature.drawSequence==2;
    memset(mask,0,sizeof(mask));
    for(unsigned j=0;j<M11_GameView_GetDm1ProjectileDrawCount();j++){
        M11_Dm1ProjectileHostPresentationReceipt draw={0};
        unsigned w,h;
        if(!M11_GameView_CopyDm1ProjectileDrawProjectedRgba((M11_GameViewState *)view,
               j,&draw,pixels,sizeof(pixels),&w,&h) ||
           !draw.valid || !draw.projectileLane || draw.objectMaterial ||
           draw.drawSequence!=(behind?1:dragon?2:3)+(int)j || draw.sourceProjectileSlot<0 ||
           draw.sourceProjectileSlot>=PROJECTILE_LIST_CAPACITY ||
           draw.destinationX<0 || draw.destinationY<VIEW_Y ||
           draw.destinationX+(int)w>SOURCE_W || draw.destinationY+(int)h>VIEW_Y+SOURCE_H)
            return 0;
        uint64_t bit=UINT64_C(1)<<draw.sourceProjectileSlot;
        const struct ProjectileInstance_Compat *live=&view->world.projectiles.entries[draw.sourceProjectileSlot];
        if(!(remaining&bit) || live->ownerKind!=PROJECTILE_OWNER_CREATURE ||
           live->ownerIndex!=(dragon?0x61:0x49) ||
           live->direction!=((view->world.party.direction+2)&3) ||
           !((live->reserved1==DM1_PROJECTILE_THING_FIREBALL && draw.graphicsId==482) ||
             (!dragon && live->reserved1==DM1_PROJECTILE_THING_HARM_NON_MATERIAL && draw.graphicsId==483)))
            return 0;
        remaining&=~bit;
        unsigned opaque=0;
        for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
            const uint8_t *p=pixels+4u*(y*w+x);
            if(!p[3])continue;
            unsigned sx=draw.destinationX+x,sy=draw.destinationY+y;
            unsigned at=(sy-VIEW_Y)*SOURCE_W+sx;
            opaque++;
            if(behind && writers[at])continue;
            if(mask[at] || memcmp(p,palette[indexed[sy*320u+sx]],3u))return 0;
            mask[at]=1;
        }
        if(!opaque)return 0;
    }
    if(remaining)return 0;
    floorSensor->spellWriters=mask;
    return 1;
}

/* A jointed body is seen from every side, so it takes its size from the D1
 * graphic of this view and its strike from the live group, where the source
 * may still show a profile at rest. */
static void progressive_creature_body(const M11_GameViewState *view,int direction,
    Dm1ModernPrimitive *p,const M11_Dm1CreatureHostPresentationReceipt *draw,int facing,int index)
{
    int mirror=0,attacking=0;
    unsigned short w,h;
    for(int i=0;i<view->world.creatureAICount && i<GAMEWORLD_CREATURE_AI_CAPACITY;i++){
        const struct CreatureAIState_Compat *active=&view->world.creatureAI[i];
        if(active->reserved0==index && active->groupMapIndex==view->world.party.mapIndex &&
           (unsigned)draw->creatureOrdinal<4u)
            attacking=(active->aspect[draw->creatureOrdinal]&0x80u)!=0;
    }
    unsigned graphic=M11_GameView_GetCreatureSpriteForView(draw->creatureType,0,facing,direction,
                                                           attacking,&mirror);
    if(!graphic || !M11_AssetLoader_QuerySize(&view->assetLoader,graphic,&w,&h) || !w)return;
    p->bodyPixel=p->width/(float)w;p->bodyFloor=p->y-0.5f*p->height;
    p->bodyStrike=progressive_creature_strike(view,draw->groupThing,draw->creatureOrdinal,
        draw->creatureType,1,attacking?1.0f:0.0f);
}

/* The facing, projection and pose of a creature mesh follow the PC34
 * graphic that F0115 selected for its sprite. */
static void progressive_creature_pose(const M11_GameViewState *view,int direction,
    Dm1ModernPrimitive *primitive,const M11_Dm1CreatureHostPresentationReceipt *draw,
    int width,int height,int forward,float depth,int single,int vexirkPair,int oituFront,
    int meshFacing)
{
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    unsigned index=THING_GET_INDEX(draw->groupThing);
    progressive_creature_body(view,direction,primitive,draw,meshFacing,(int)index);
    /* G592 keeps the raised hand on the same side as G590.
     * G591 puts the high elbow in front of the brow. */
    if (draw->creatureType == 2)
        primitive->sourceOituProfileMirror = (uint8_t)(((meshFacing+4-direction)&3)<2);
    if (draw->creatureType == DM1_CREATURE_MUMMY && draw->graphicsId == 819)
        primitive->sourceOituProfileMirror=(uint8_t)draw->mirrored;
    /* G632 mirrors the whole coil, including the offset jaw. */
    if (draw->creatureType == 15 && ((meshFacing ^ direction) & 1))
        primitive->sourceOituProfileMirror = (uint8_t)draw->mirrored;
    /* ReDMCSB DUNVIEW.C G0219:1643,1648. Project the top and
     * bottom of the 1.8-unit models at the depths of their closest
     * features. G635 shows the Trolin's club and leading toes.
     * G653/G655/G656 show the Oitu's tall knees and forked feet. */
    if ((draw->creatureType == 16 && draw->graphicsId == 635) ||
        (draw->creatureType == 21 && (draw->graphicsId == 653 || draw->graphicsId == 655 ||
                                     draw->graphicsId == 656))) {
        int oitu = draw->creatureType == 21;
        float scale = primitive->height / (1.8f * depth);
        float top = (primitive->y + 0.5f * primitive->height) * (1.0f - (oitu ? 0.29f : 0.65f) * scale);
        float bottom = (primitive->y - 0.5f * primitive->height) * (1.0f - (oitu ? 0.76f : 0.25f) * scale);
        primitive->height = top - bottom;
        primitive->previousY = primitive->y = 0.5f * (top + bottom);
    }
    /* ReDMCSB DUNVIEW.C G0219:1648. The 112x81 G654 occupies
     * x=5..99 and y=0..80. Project the Bob stance at 47.5 pixels
     * per model unit. The nearest knee and fork lie 0.72 and 1.20
     * units in front of the center. Scale the G901/G900 derivatives
     * by their projected width and mirror the stance with F0115. */
    if(draw->creatureType==21 &&
       ((draw->graphicsId==654 && draw->depthIndex==0 && width==112 && height==81) ||
        (draw->graphicsId==901 && draw->depthIndex==1 && width==74 && height==53) ||
        (draw->graphicsId==900 && draw->depthIndex==2 && width==49 && height==35))){
        float pixel=primitive->width/112.0f;
        float scale=47.5f*pixel/depth;
        float top=(primitive->y+0.5f*primitive->height)*(1.0f-0.72f*scale);
        float bottom=(primitive->y-0.5f*primitive->height)*(1.0f-1.20f*scale);
        float shift=(draw->mirrored?-1.5f:1.5f)*pixel;
        primitive->width*=47.5f*2.45f/103.0f;
        primitive->height=top-bottom;
        primitive->previousY=primitive->y=0.5f*(top+bottom);
        primitive->previousX=primitive->x+=shift*dx[(direction+1)&3];
        primitive->previousZ=primitive->z+=shift*dy[(direction+1)&3];
        primitive->sourceOituProfileMirror=(uint8_t)draw->mirrored;
    }
    if (draw->creatureType == 19)
        dm1_modern_fit_materializer(primitive,direction,draw->depthIndex,
            draw->graphicsId,draw->mirrored,width,height);
    if (draw->creatureType == 20)
        dm1_modern_fit_water_elemental(primitive, (float)forward);
    primitive->sourceMaskX=(int16_t)draw->destinationX;
    primitive->sourceMaskY=(int16_t)draw->destinationY;
    primitive->creatureDrawSequence=draw->drawSequence;
    primitive->creaturePhase=progressive_creature_phase(view,draw->groupThing,draw->creatureOrdinal);
    if(draw->creatureType==5){
        /* G0219:1632, F0115:5321–5331. Both G600 and G602 show
         * the blue fork on the left. Reflect the rear and the
         * reversed G601 profile with all six foot contacts.
         * Offset the nearer feet in D1. Retain the ACTIVE lunge
         * below, since G600 is also the attack frame. */
        int g=draw->graphicsId;
        primitive->sourceOituProfileMirror=(uint8_t)(draw->mirrored ||
            g==602 || g==796 || g==797);
        if(!draw->depthIndex){
            float row=primitive->height/49.0f;
            primitive->previousY=primitive->y+=row*(g==602?0.5f:3.0f);
            primitive->height-=row*(g==602?1.0f:4.0f);
        }
    }
    /* For the pair the checked F0115 selection already resolved
     * side/back precedence and the owning ACTIVE aspect. */
    if(draw->creatureType==3){
        /* G594/G595 show the same front-facing crown from every
         * direction. Reflect Bob's stalks with the indexed image. */
        primitive->sourceOituProfileMirror=(uint8_t)draw->mirrored;
        primitive->creatureAttack=(float)dm1_modern_wizard_eye_pose(draw->depthIndex,draw->graphicsId);
    }else if(draw->creatureType==DM1_CREATURE_WATER_ELEMENTAL ||
             (single && m11_dm1_pc34_front_only(draw->creatureType)))
        m11_dm1_pc34_front_pose(primitive,draw,direction);
    else if(single && draw->creatureType==DM1_CREATURE_PAIN_RAT)
        m11_dm1_pc34_pain_rat_pose(primitive,draw);
    else if(draw->creatureType==19)
        primitive->creatureAttack=(float)dm1_modern_materializer_cast(draw->graphicsId);
    else if(draw->creatureType==23)
        m11_dm1_pc34_chaos_pose(view,primitive,draw,depth);
    else if(single && draw->creatureType==24)
        m11_dm1_pc34_dragon_pose(primitive,draw,depth);
    else if((single || vexirkPair) && draw->creatureType==14)
        primitive->creatureAttack=(float)m11_dm1_pc34_vexirk_cast(draw->graphicsId);
    else if(draw->creatureType==DM1_CREATURE_STONE_GOLEM)
        m11_dm1_pc34_golem_pose(primitive,draw,single?depth:0.0f);
    else if(draw->creatureType==DM1_CREATURE_SKELETON)
        m11_dm1_pc34_skeleton_pose(primitive,draw);
    else if(single && draw->creatureType==DM1_CREATURE_MUMMY)
        m11_dm1_pc34_mummy_pose(primitive,draw);
    else if(draw->creatureType==DM1_CREATURE_COUATL)
        m11_dm1_pc34_couatl_pose(primitive,draw);
    else if(draw->creatureType==DM1_CREATURE_TROLIN)
        m11_dm1_pc34_trolin_pose(primitive,draw);
    else if(draw->creatureType==DM1_CREATURE_ANIMATED_ARMOUR)
        m11_dm1_pc34_armour_pose(primitive,draw);
    else if(oituFront)primitive->creatureAttack=draw->graphicsId==656?1.0f:0.0f;
    else for(int ai=0;ai<view->world.creatureAICount;ai++){
        const struct CreatureAIState_Compat *active=&view->world.creatureAI[ai];
        if(active->reserved0==(int)index &&
           active->groupMapIndex==view->world.party.mapIndex &&
           active->groupMapX==draw->sourceMapX && active->groupMapY==draw->sourceMapY){
            primitive->creatureAttack=(active->aspect[draw->creatureOrdinal]&0x80u)?1.0f:0.0f;
            break;
        }
    }
    primitive->creatureAttack=progressive_creature_strike(view,draw->groupThing,
        draw->creatureOrdinal,draw->creatureType,0,primitive->creatureAttack);
}

static int progressive_bind_creatures(const M11_GameViewState *view,
    const struct DungeonDatState_Compat *dungeon,
    const struct DungeonMapDesc_Compat *map,
    const struct DungeonMapTiles_Compat *tiles,const Dm1ModernCamera *camera,
    Dm1ModernScene *scene,const uint8_t *indexed,const uint8_t palette[256][3],
    uint8_t *writers,uint8_t *bound,uint8_t *ornaments,ProgressiveFloorSensor *floorSensor,
    uint64_t *poseKeys)
{
    static uint8_t arena[SOURCE_W*SOURCE_H*4*8];
    static uint8_t masks[M11_DM1_CREATURE_DRAW_MAX][SOURCE_W*SOURCE_H*4];
    const struct DungeonThings_Compat *things=view->world.things;
    unsigned count=M11_GameView_GetDm1CreatureDrawCount(),used=0,meshes=0;
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    int direction=view->world.party.direction&3;
    memset(bound,0,M11_DM1_CREATURE_DRAW_MAX);
    M11_Dm1ModernMummyTrio *trio=&floorSensor->trio;
    if(count==3)M11_Dm1ModernBindMummyTrio(view,indexed,trio);
    if(!count || count>M11_DM1_CREATURE_DRAW_MAX ||
       M11_GameView_GetDm1CreatureDrawOverflow() ||
       !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(view,writers,
                                                            SOURCE_W*SOURCE_H) ||
       !progressive_source_scope(view,dungeon,map,tiles,floorSensor))return 0;
    if(M11_GameView_GetDm1ProjectileDrawCount() &&
       !progressive_creature_spells(view,indexed,palette,writers,floorSensor))return 0;
    if(floorSensor->fieldForward && (floorSensor->side || floorSensor->oituProfiles ||
       !M11_GameView_CopyDm1ModernFieldBackground(view,ornaments,SOURCE_W*SOURCE_H)))return 0;
    int oituFront=floorSensor->oituFront;
    if(oituFront && (!floorSensor->oituProfiles || floorSensor->forward!=3 ||
                     !floorSensor->side || floorSensor->fieldForward))return 0;
    int pair=floorSensor->screamerGroup &&
        things->groups[THING_GET_INDEX(floorSensor->screamerGroup)].count==1;
    if(oituFront || floorSensor->vexirkLane || (floorSensor->fieldForward && count>1) ||
       (floorSensor->screamerGroup && !pair) ||
       (floorSensor->oituProfiles && floorSensor->forward==3)){
        static uint8_t order[SOURCE_W*SOURCE_H];
        if(!M11_GameView_CopyDm1ModernWallCreatureOrder(view,order,sizeof(order)))return 0;
        floorSensor->wallOrder=order;
    }
    const uint8_t *wallOrder=floorSensor->wallOrder;
    if(floorSensor->screamerGroup && (floorSensor->side || floorSensor->fieldForward))return 0;
    int isolated=floorSensor->trolinLane || floorSensor->dragonLane || floorSensor->isolatedLane;
    if(isolated && (floorSensor->side || floorSensor->fieldForward ||
       floorSensor->fieldPlate || floorSensor->splitField))return 0;
    if(floorSensor->fieldPlate || floorSensor->splitField || floorSensor->screamerGroup || isolated){
        static uint8_t marks[SOURCE_W*SOURCE_H];
        if(!M11_GameView_CopyDm1ModernPlanes(view,arena,marks,sizeof(marks)))return 0;
        int marked=0;
        for(unsigned i=0;i<sizeof(marks);i++)if(marks[i]){
            if(writers[i] || ornaments[i] || scene->sourceSurfaceOwner[i]!=2u ||
               marks[i]!=indexed[(i/SOURCE_W+VIEW_Y)*320u+i%SOURCE_W])return 0;
            marked=1;
        }
        if(marked!=floorSensor->fieldPlate)return 0;
        if(marked)floorSensor->plateWriters=marks;
    }
    if(pair || floorSensor->mummyWall){
        /* Verify all source overlays before reusing the actor masks.
         * Only creature writers and static surfaces may be relit. */
        unsigned pixels;
        if(!M11_GameView_CopyDm1ModernWallOrnamentsRgba(view,masks[0],sizeof(masks[0]),&pixels))return 0;
        if(floorSensor->mummyWall && (!pixels ||
           !progressive_mummy_items(view,indexed,palette,writers,masks[1],arena)))return 0;
        for(unsigned i=0;i<SOURCE_W*SOURCE_H;i++){
            const uint8_t *wall=masks[0]+4u*i;
            unsigned item=floorSensor->mummyWall?masks[1][i]:0;
            if(item>4 || writers[i]>count ||
               (writers[i]!=0)+(scene->sourceSurfaceOwner[i]!=0)+(wall[3]!=0)+(item!=0)!=1 ||
               (wall[3] && memcmp(wall,palette[indexed[(i/SOURCE_W+VIEW_Y)*320u+i%SOURCE_W]],3)))
                return 0;
            if(floorSensor->mummyWall && wall[3]){
                int x=(int)(i%SOURCE_W)-floorSensor->wallX;
                int y=(int)(i/SOURCE_W)-floorSensor->wallY;
                if((unsigned)x>=G358_WIDTH || (unsigned)y>=G358_HEIGHT)return 0;
                floorSensor->wallPixels[y*G358_WIDTH+x]=1;
            }
        }
    }
    if(trio->floorMarks)floorSensor->plateWriters=trio->floorMarks;
    int floorSide=floorSensor->side;
    if(floorSide){
        int marked=0;
        if(!M11_GameView_CopyDm1ModernProgressiveFloorOrnaments(
            view,floorSensor->forward,floorSide,ornaments,SOURCE_W*SOURCE_H))return 0;
        for(unsigned i=0;i<SOURCE_W*SOURCE_H;i++)if(ornaments[i]){
            if(writers[i] || scene->sourceSurfaceOwner[i]!=2u ||
               ornaments[i]!=indexed[(i/SOURCE_W+VIEW_Y)*320u+i%SOURCE_W])
                return 0;
            marked=1;
        }
        if(!marked)return 0;
    }
    if(view->world.creatureAICount<0 ||
       view->world.creatureAICount>GAMEWORLD_CREATURE_AI_CAPACITY)return 0;
    unsigned vexirkMembers=0,screamerCells=0;
    for(unsigned ordinal=0;ordinal<count;ordinal++){
        M11_Dm1CreatureHostPresentationReceipt draw;
        unsigned width=0,height=0,index,directions;
        int visible=0,forward;
        for(unsigned i=0;i<SOURCE_W*SOURCE_H;i++)
            if(writers[i]==ordinal+1u){visible=1;break;}
        if(!visible && floorSensor->fieldForward)goto fail;
        if(!visible && !floorSensor->oituProfiles)continue;
        if(used>=sizeof(arena) ||
           !M11_GameView_CopyDm1CreatureDrawProjectedRgba(
              (M11_GameViewState *)view,ordinal,&draw,arena+used,
              (unsigned)(sizeof(arena)-used),&width,&height) ||
           !draw.valid || !draw.creatureLane || !draw.groupThing ||
           (floorSensor->outside && (draw.creatureType!=22 || draw.graphicsId!=909)) ||
           draw.sourceMapIndex!=view->world.party.mapIndex ||
           draw.sourceMapX<0 || draw.sourceMapX>=map->width ||
           draw.sourceMapY<0 || draw.sourceMapY>=map->height ||
           draw.creatureOrdinal<0 || draw.creatureOrdinal>=4 ||
           draw.creatureType<0 || draw.creatureType>=DM1_MODERN_CREATURE_TYPES ||
           draw.destinationW!=(int)width || draw.destinationH!=(int)height ||
           draw.assetWidth<(int)width ||
           /* F0104 cuts an image at the edge of the viewport only. */
           (draw.assetWidth!=(int)width && draw.destinationX &&
            draw.destinationX+(int)width!=SOURCE_W) ||
           draw.destinationX<0 || draw.destinationX>=SOURCE_W ||
           draw.destinationY<VIEW_Y || draw.destinationY>=VIEW_Y+SOURCE_H ||
           width==0 || height==0 ||
           width>(unsigned)(SOURCE_W-draw.destinationX) ||
           height>(unsigned)(VIEW_Y+SOURCE_H-draw.destinationY)) goto fail;
        if(floorSensor->fieldForward){
            DM1_FieldRenderPlanPc34 field;
            int side=floorSensor->fieldSide,intersections=0;
            /* An actor beside a field may reach its columns. The samples
             * below show whether the field covers any part of it. */
            if(!dm1_v1_field_render_plan_for_relative_pc34(floorSensor->fieldForward,side,&field))goto fail;
            DM1_FieldRenderPlanPc34 outer={0};
            int split=floorSensor->splitField,seenSide=0,seenOuter=0;
            if(split && !dm1_v1_field_render_plan_for_relative_pc34(2,-2*side,&outer))goto fail;
            int inscription=floorSensor->fieldTextSide!=0;
            if(inscription && !progressive_field_inscription(
                view,&draw,indexed,palette,masks[ordinal]))goto fail;
            /* Each final pixel belongs to exactly one writer. Every
             * opaque F0115 texel must survive, be covered by a later
             * verified creature or wall, or be recorded beneath F0113. */
            for(unsigned i=0;i<SOURCE_W*SOURCE_H;i++){
                int x=(int)(i%SOURCE_W),y=(int)(i/SOURCE_W);
                int wall=inscription && masks[ordinal][4u*i+3u];
                if(wall+(ornaments[i]!=0)+(writers[i]!=0)+(scene->sourceSurfaceOwner[i]!=0)!=1)
                    goto fail;
                if(ornaments[i]){
                    if(x>=field.dstX && x<field.dstX+field.dstW &&
                       y>=field.dstY && y<field.dstY+field.dstH)seenSide=1;
                    else if(split && x>=outer.dstX && x<outer.dstX+outer.dstW &&
                            y>=outer.dstY && y<outer.dstY+outer.dstH)seenOuter=1;
                    else goto fail;
                }
                unsigned covered=ornaments[i]>>6;
                intersections+=covered!=0;
                unsigned sx=(unsigned)(x-draw.destinationX);
                unsigned sy=(unsigned)(y+VIEW_Y-draw.destinationY);
                int opaque=sx<width && sy<height && arena[used+(sy*width+sx)*4u+3u]==255;
                unsigned last=covered?covered:writers[i];
                unsigned wallAfter=wallOrder?wallOrder[i]:0;
                unsigned surface=ornaments[i]?(ornaments[i]>>4)&3u:scene->sourceSurfaceOwner[i];
                if(!progressive_creature_writer_matches(ordinal,count,opaque,last,
                                                        wallAfter,surface))goto fail;
            }
            if(split && (!seenSide || !seenOuter))goto fail;
            /* The field must cover an actor in its own lane. In the other
             * lanes F0113 may reach the image or miss it. */
            int lane=(draw.sourceMapX-view->world.party.mapX)*dx[(direction+1)&3]+
                     (draw.sourceMapY-view->world.party.mapY)*dy[(direction+1)&3];
            if(lane==side && !intersections)goto fail;
        }
        if(floorSensor->oituProfiles && !oituFront){
            static const int profiles[3]={654,901,900};
            unsigned depth=count-1-ordinal;
            if(depth>=3 || draw.creatureType!=21 || draw.depthIndex!=(int)depth ||
               draw.graphicsId!=profiles[depth])goto fail;
            /* In the D3 ornament view static geometry and G654 can cover
             * G901 fully. Keep it out of the depth and shadow passes then.
             * Require visible writers for every other profile. */
            if(floorSensor->forward==3 && depth==1 && !visible){
                for(unsigned y=0;y<height;y++)for(unsigned x=0;x<width;x++){
                    if(!arena[used+(y*width+x)*4u+3u])continue;
                    unsigned i=(draw.destinationY-VIEW_Y+y)*SOURCE_W+draw.destinationX+x;
                    if(!scene->sourceSurfaceOwner[i] && writers[i]!=ordinal+2)goto fail;
                }
                continue;
            }
            if(!visible)goto fail;
        }
        if(oituFront){
            /* The side face can reach the same columns as F0108. Check
             * the actual opaque samples, including a hidden Oitu. */
            for(unsigned y=0;y<height;y++)for(unsigned x=0;x<width;x++){
                if(!arena[used+(y*width+x)*4u+3u])continue;
                unsigned i=(draw.destinationY-VIEW_Y+y)*SOURCE_W+draw.destinationX+x;
                if(ornaments[i] || !progressive_creature_writer_matches(
                    ordinal,count,1,writers[i],wallOrder[i],scene->sourceSurfaceOwner[i]))
                    goto fail;
            }
        }else if(floorSide){
            /* F0108 draws before F0115, so a creature can stand in front
             * of the ornament. Keep each ornament sample that survives. */
            for(unsigned y=0;y<height;y++)for(unsigned x=0;x<width;x++)
                if(arena[used+(y*width+x)*4u+3u] && ornaments[
                       (draw.destinationY-VIEW_Y+y)*SOURCE_W+draw.destinationX+x])goto fail;
        }
        if(floorSensor->isolatedLane){
            /* G605/G606 and G894/G896 must be unobstructed. Every other pixel
             * belongs to a static surface, with no later overlay. */
            for(unsigned i=0;i<SOURCE_W*SOURCE_H;i++){
                unsigned u=i%SOURCE_W-draw.destinationX,v=i/SOURCE_W+VIEW_Y-draw.destinationY;
                int opaque=u<width && v<height && arena[used+4u*(v*width+u)+3u];
                if(writers[i]!=opaque || (scene->sourceSurfaceOwner[i]!=0)==opaque)goto fail;
            }
        }
        if(floorSensor->trolinLane || floorSensor->dragonLane){
            /* G331 or G297 on the left wall remains indexed. At D3
             * F0115 also draws three floor items after the Dragon.
             * Check their final writers before reusing the masks. */
            int dragon=floorSensor->dragonLane;
            unsigned items=dragon==3?3u:0u;
            static const int besideDragon[3]={503,552,560};
            if(items && !M11_GameView_CopyDm1ModernProgressiveItemOwners(
                   view,masks[1],SOURCE_W*SOURCE_H))goto fail;
            for(unsigned n=0;n<items;n++){
                M11_Dm1FloorItemHostPresentationReceipt r={0};
                unsigned w,h,visible=0;
                if(!M11_GameView_CopyDm1FloorItemDrawProjectedRgba((M11_GameViewState *)view,
                       n,&r,masks[2],sizeof(masks[2]),&w,&h) || !r.valid || !r.floorItemLane ||
                   r.drawSequence!=2+n || r.sourceMapIndex!=13 || r.sourceMapX!=22 ||
                   r.sourceMapY!=(n==2?10:8) || r.graphicsId!=besideDragon[n] ||
                   w>SOURCE_W || h>SOURCE_H)goto fail;
                for(unsigned i=0;i<SOURCE_W*SOURCE_H;i++)if(masks[1][i]==n+1){
                    unsigned x=i%SOURCE_W,y=i/SOURCE_W+VIEW_Y;
                    unsigned u=x-r.destinationX,v=y-r.destinationY;
                    if(u>=w || v>=h || !masks[2][4u*(v*w+u)+3] ||
                       memcmp(masks[2]+4u*(v*w+u),palette[indexed[y*320+x]],3))goto fail;
                    visible++;
                }
                /* A later item may lie on top of the whole image. */
                if(!visible)for(unsigned v=0;v<h;v++)for(unsigned u=0;u<w;u++)
                    if(masks[2][4u*(v*w+u)+3] && masks[1][(r.destinationY-VIEW_Y+(int)v)*SOURCE_W+
                                                          r.destinationX+(int)u]<=n+1)goto fail;
            }
            unsigned pixels=0;
            M11_Dm1WallOrnamentHostPresentationReceipt wall={0};
            M11_GameView_GetDm1WallOrnamentHostPresentationReceipt(&wall);
            if(!M11_GameView_CopyDm1ModernWallOrnamentsRgba(view,masks[0],sizeof(masks[0]),&pixels) ||
               (dragon && ((pixels!=0)!=(dragon>1) ||
                (pixels && wall.viewWallIndex!=(dragon==2?10:5)))) ||
               (pixels && (!wall.valid || wall.graphicIndex!=(dragon?297:331) ||
                wall.globalOrnamentIndex!=(dragon?19:36) ||
                (wall.viewWallIndex!=5 && wall.viewWallIndex!=10) ||
                wall.destinationX<0 || wall.destinationY<VIEW_Y ||
                wall.width<=0 || wall.height<=0 || wall.width>draw.destinationX-wall.destinationX ||
                wall.height>VIEW_Y+SOURCE_H-wall.destinationY)))goto fail;
            for(unsigned i=0;i<SOURCE_W*SOURCE_H;i++){
                unsigned x=i%SOURCE_W,y=i/SOURCE_W+VIEW_Y;
                unsigned u=x-draw.destinationX,v=y-draw.destinationY;
                int opaque=u<width && v<height && arena[used+4u*(v*width+u)+3u];
                const uint8_t *sample=masks[0]+4u*i;
                unsigned item=items?masks[1][i]:0;
                if(writers[i]!=opaque || item>items ||
                   opaque+(item!=0)+(sample[3]!=0)+(scene->sourceSurfaceOwner[i]!=0)!=1)goto fail;
                if(sample[3] && (!pixels || x-wall.destinationX>=(unsigned)wall.width ||
                   y-wall.destinationY>=(unsigned)wall.height ||
                   memcmp(sample,palette[indexed[y*320+x]],3)))goto fail;
            }
        }
        /* Writer hooks establish ownership. Verify their projected color
         * against the final source page as a supplementary guard against
         * an untracked later write. Equal colors alone never grant ownership. */
        for(unsigned i=0;i<SOURCE_W*SOURCE_H;i++)if(writers[i]==ordinal+1u){
            int x=(int)(i%SOURCE_W)-draw.destinationX;
            int y=(int)(i/SOURCE_W)+VIEW_Y-draw.destinationY;
            if(x<0 || y<0 || (unsigned)x>=width || (unsigned)y>=height)
                goto fail;
            const uint8_t *expected=arena+used+((unsigned)y*width+(unsigned)x)*4u;
            const uint8_t *actual=palette[indexed[(i/SOURCE_W+VIEW_Y)*320u+i%SOURCE_W]];
            if(expected[3]!=255u || (!(floorSensor->spellWriters && floorSensor->spellWriters[i]) &&
               memcmp(expected,actual,3u)))goto fail;
        }
        if(THING_GET_TYPE(draw.groupThing)!=THING_TYPE_GROUP || !things->groups)
            goto fail;
        index=THING_GET_INDEX(draw.groupThing);
        if(index>=(unsigned)things->groupCount ||
           things->groups[index].creatureType!=draw.creatureType ||
           draw.creatureOrdinal>things->groups[index].count ||
           !things->groups[index].health[draw.creatureOrdinal] ||
           !dm1_v1_dungeon_get_group_directions_f0147_pc34(things,
              view->world.creatureAI,view->world.creatureAICount,
              view->world.partyMapIndex,view->world.party.mapIndex,
              (int)index,&directions)) goto fail;
        /* Authenticate the receipt's group against its source square. */
        unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(
            dungeon,things,view->world.party.mapIndex,draw.sourceMapX,draw.sourceMapY);
        int found=0;
        for(int guard=0;guard<64 && thing!=THING_NONE && thing!=THING_ENDOFLIST;guard++){
            if(thing==draw.groupThing){found=1;break;}
            thing=F0512_DUNGEON_GetThingNext_Compat(things,thing);
        }
        forward=(draw.sourceMapX-view->world.party.mapX)*dx[direction]+
                (draw.sourceMapY-view->world.party.mapY)*dy[direction];
        if(!found || forward<1 || forward>5) goto fail;
        /* A shut door is a solid square in the scene, so a body and the
         * rebuilt floor behind it would turn black. Keep the sprite, which
         * already shows between the bars of a grate. */
        for(int f=1;f<forward;f++){
            unsigned square=tiles->squareData[(view->world.party.mapX+f*dx[direction])*map->height+
                                              view->world.party.mapY+f*dy[direction]];
            if((square&DUNGEON_SQUARE_MASK_TYPE)>>5==DUNGEON_ELEMENT_DOOR &&
               (square&7u) && (square&7u)<5u)goto fail;
        }
        int centerPose=m11_dm1_pc34_center_pose(view,draw.creatureType,
            draw.sourceMapX,draw.sourceMapY,draw.depthIndex);
        const struct CreatureAIState_Compat *single=(draw.creatureType==21 || draw.creatureType==14 ||
                                                     draw.creatureType==13 || draw.creatureType==24 || centerPose ||
            m11_dm1_pc34_close_mummy(view,draw.creatureType,draw.sourceMapX,draw.sourceMapY,draw.depthIndex))?
            m11_dm1_pc34_single_active(view,draw.groupThing,draw.sourceMapIndex,
                                     draw.sourceMapX,draw.sourceMapY):NULL;
        int singleFacing=single?m11_dm1_pc34_single_facing(single,&draw,direction):-1;
        M11_Dm1VexirkMember member;
        int vexirkPair=draw.creatureType==14?
            m11_dm1_pc34_vexirk_draw(view,&draw,(int)ordinal,&member):0;
        if(vexirkPair<0)goto fail;
        if(vexirkPair){
            if(count!=(unsigned)member.visible)goto fail;
            if(floorSensor->vexirkLane){
                /* F0104 can hide only a strip of the rear robe at D3L.
                 * Account for the entire viewport before using wallOrder
                 * to clip both meshes, including newly exposed edges. */
                if(!visible || member.side*forward!=floorSensor->vexirkLane)goto fail;
                for(unsigned i=0;i<SOURCE_W*SOURCE_H;i++){
                    unsigned x=i%SOURCE_W-draw.destinationX;
                    unsigned y=i/SOURCE_W+VIEW_Y-draw.destinationY;
                    unsigned surface=scene->sourceSurfaceOwner[i];
                    int opaque=x<width && y<height && arena[used+(y*width+x)*4u+3u];
                    if((surface!=0)+(writers[i]!=0)!=1 || surface>3 ||
                       !progressive_creature_writer_matches(ordinal,count,opaque,writers[i],
                                                             wallOrder[i],surface))goto fail;
                }
            }else if(!m11_dm1_pc34_vexirk_visible(view,&draw,arena+used,writers,ordinal,count))goto fail;
            vexirkMembers++;
        }
        if(single && singleFacing<0)goto fail;
        if(!single && centerPose && m11_dm1_pc34_front_only(draw.creatureType) &&
           draw.sourceMapIndex==view->world.partyMapIndex)goto fail;
        if(oituFront){
            /* G0219:1648 supplies set 1. F0115:5616-5627 uses its C3200
             * centre slot for each single Oitu, and F0128 draws the far
             * squares first. Only the last one stands straight ahead. */
            int lane=(draw.sourceMapX-view->world.party.mapX)*dx[(direction+1)&3]+
                     (draw.sourceMapY-view->world.party.mapY)*dy[(direction+1)&3];
            int x,y;
            if(!single || draw.creatureType!=21 || draw.creatureOrdinal ||
               things->groups[index].count || forward>3 || draw.depthIndex!=forward-1 ||
               (ordinal+1==count)!=(forward==1 && !lane) ||
               !dm1_v1_f0115_creature_zone_pc34(1,dm1_v1_f0115_creature_row_pc34(forward,lane),
                                                4,&x,&y))goto fail;
            /* F0115 moves each of them a little by its own aspect. */
            x+=dm1_viewport_3d_object_source_shift_value(forward-1,
                dm1_creature_aspect_horizontal_offset(single->aspect[0]));
            y+=dm1_viewport_3d_object_source_shift_value(forward-1,
                dm1_creature_aspect_vertical_offset(single->aspect[0]));
            if((draw.destinationX?draw.destinationX:(int)width-draw.assetWidth)+
                   (draw.assetWidth+1)/2!=x ||
               draw.destinationY+(int)height!=y+VIEW_Y+1)goto fail;
            /* F0104 or a nearer Oitu may cover it. */
            if(!visible)continue;
        }
        if(floorSensor->fieldForward && count>1){
            int side=(draw.sourceMapX-view->world.party.mapX)*dx[(direction+1)&3]+
                     (draw.sourceMapY-view->world.party.mapY)*dy[(direction+1)&3];
            if(forward>(wallOrder?3:2) || abs(side)>1 || draw.depthIndex!=forward-1 ||
               draw.creatureOrdinal || things->groups[index].count)goto fail;
        }
        Dm1ModernTexture texture={arena+used,(int)width,(int)height,(int)width*4};
        Dm1ModernPrimitive primitive;
        float depth=(float)forward;
        /* F0115 selects the two back C3200 slots, then the front one. */
        if(trio->floorMarks)depth+=(trio->farMembers>>ordinal)&1u?0.25f:-0.25f;
        if(vexirkPair)depth+=member.cell<2?0.25f:-0.25f;
        /* F0128 draws the lateral square before the centre. Project
         * its original rectangle at the diagonal square's distance so
         * its legs stay behind the centre face in both views. */
        if(oituFront && forward==1 && ordinal+1<count)depth=sqrtf(2.0f);
        if(floorSensor->screamerGroup){
            static const int graphics[3]={603,799,798};
            unsigned cells=0;
            int x,y;
            int lane=(draw.sourceMapX-view->world.party.mapX)*dx[(direction+1)&3]+
                     (draw.sourceMapY-view->world.party.mapY)*dy[(direction+1)&3];
            if(draw.groupThing!=floorSensor->screamerGroup || draw.creatureType!=6 ||
               things->groups[index].count!=(pair?1:3) ||
               forward>3 || draw.depthIndex!=forward-1 || draw.graphicsId!=graphics[forward-1] ||
               abs(lane)>(pair?0:1) ||
               !dm1_v1_dungeon_get_group_cells_f0145_pc34(things,view->world.creatureAI,
                     view->world.creatureAICount,view->world.partyMapIndex,
                     view->world.party.mapIndex,(int)index,&cells) ||
               !progressive_member_zone(0,forward,lane,cells,draw.creatureOrdinal,direction,
                                        &x,&y,&screamerCells) ||
               (draw.destinationX?draw.destinationX:(int)width-draw.assetWidth)+
                   (draw.assetWidth+1)/2!=x ||
               draw.destinationY+(int)height!=y+VIEW_Y+1)goto fail;
            /* Each opaque sample must survive or yield to a later
             * member or a recorded foreground wall in a side view. */
            for(unsigned i=0;i<SOURCE_W*SOURCE_H;i++){
                unsigned sx=i%SOURCE_W-draw.destinationX;
                unsigned sy=i/SOURCE_W+VIEW_Y-draw.destinationY;
                int opaque=sx<width && sy<height && arena[used+(sy*width+sx)*4u+3u]==255;
                unsigned surface=scene->sourceSurfaceOwner[i];
                if((!pair && (writers[i]!=0)+(surface!=0)!=1) ||
                   !progressive_creature_writer_matches(ordinal,count,opaque,writers[i],
                                                         wallOrder?wallOrder[i]:0,surface))goto fail;
            }
            /* Cells 0/1 are the back row. Project at the quarter-cell
             * centre so the two rows do not share a depth plane. */
            depth+=progressive_member_cell(cells,draw.creatureOrdinal,direction)<2?0.25f:-0.25f;
        }
        if(count==1)depth=m11_dm1_pc34_ceiling_depth(view,&draw,camera,depth);
        if(!dm1_modern_source_creature_from_pc34_rect(camera,depth,
                draw.destinationX,draw.destinationY,(int)width,(int)height,
                (uint8_t)draw.creatureType,&texture,&primitive))goto fail;
        primitive.sourceCreatureMesh=1u;
        m11_dm1_pc34_vexirk_unclip(&primitive,&draw,direction);
        if((single || vexirkPair) && (draw.creatureType==21 || m11_dm1_pc34_vexirk_cast(draw.graphicsId)))
            primitive.sourceOituProfileMirror=(uint8_t)draw.mirrored;
        int meshFacing=vexirkPair?member.facing:single?singleFacing:dm1_modern_creature_draw_facing(draw.creatureType,
            trio->floorMarks?trio->facing:(int)((directions>>(draw.creatureOrdinal*2))&3u),direction,
            draw.depthIndex,draw.graphicsId,draw.mirrored);
        if(floorSensor->mummyRear || (floorSensor->mummyWall && !single)){
            /* The distant or inactive fallback still uses the GROUP view.
             * The indexed draw uses the stored GROUP direction, which
             * can differ from ACTIVE during the turn. Match the actual
             * selection and reject a stale group instead of rotating the mesh. */
            int mirror=0;
            meshFacing=things->groups[index].direction;
            if((draw.graphicsId==613 ? meshFacing!=((direction+2)&3) : meshFacing!=direction) ||
               things->groups[index].count ||
               M11_GameView_GetCreatureSpriteForView(10,draw.depthIndex,meshFacing,
                                                     direction,0,&mirror)!=draw.graphicsId ||
               mirror)goto fail;
        }
        if(meshFacing<0)goto fail;
        primitive.sourceCreatureFacing=(uint8_t)meshFacing;
        /* The first G822/G819 approach has a continuous G78 receiver
         * behind the open grate. Keep D1 on the normal world floor. */
        if(count==1 && !floorSide && draw.groupThing==0x10a9 && !draw.creatureOrdinal &&
           draw.sourceMapIndex==1 && draw.sourceMapX==6 && draw.sourceMapY==forward &&
           view->world.party.mapX==6 && view->world.party.mapY==0 && direction==2 &&
           draw.creatureType==10 && draw.mirrored==(draw.graphicsId==819) &&
           ((floorSensor->mummyRear && forward==3) ||
            (forward==2 && draw.graphicsId==819 && draw.depthIndex==1 &&
             width==42 && height==54 && meshFacing==0)) &&
           ((tiles->squareData[draw.sourceMapX*map->height+draw.sourceMapY]&
             DUNGEON_SQUARE_MASK_TYPE)>>5)==DUNGEON_ELEMENT_CORRIDOR)
            scene->sourceMummyFloor=DM1_MUMMY_BEHIND_GRATE;
        /* From the open door itself there is no D1 frame. Authenticate
         * the threshold and the rear G823 draw before projecting soles. */
        if(floorSensor->mummyWall && draw.graphicsId==823 && direction==2 &&
           view->world.party.mapX==6 && view->world.party.mapY==1 &&
           tiles->squareData[6*map->height+1]==0x98 &&
           ((tiles->squareData[6*map->height+3]&DUNGEON_SQUARE_MASK_TYPE)>>5)==DUNGEON_ELEMENT_CORRIDOR)
            scene->sourceMummyFloor=DM1_MUMMY_BEYOND_THRESHOLD;
        progressive_creature_pose(view,direction,&primitive,&draw,(int)width,(int)height,
            forward,depth,single!=NULL,vexirkPair,oituFront,meshFacing);
        for(unsigned i=0;i<SOURCE_W*SOURCE_H;i++){
            masks[ordinal][i*4u+0u]=255u;masks[ordinal][i*4u+1u]=255u;
            masks[ordinal][i*4u+2u]=255u;
            masks[ordinal][i*4u+3u]=0u; /* Filled after all mesh admissions. */
        }
        primitive.sourceVisibility=(Dm1ModernTexture){
            masks[ordinal],SOURCE_W,SOURCE_H,SOURCE_W*4};
        int primitiveIndex=scene->primitiveCount;
        if (draw.creatureType == DM1_CREATURE_VEXIRK)
            progressive_vexirk_palette(view, map, draw.depthIndex, draw.graphicsId, &primitive);
        if(!dm1_modern_scene_add_primitive(scene,&primitive))goto fail;
        /* Keep pose velocity across draw-order changes on the same square.
         * F0115 switches rectangles in one tick at a grid step. Carrying
         * the previous square into that cut smears the arriving mesh. */
        poseKeys[primitiveIndex]=((uint64_t)(uint16_t)draw.sourceMapX<<48) |
            ((uint64_t)(uint16_t)draw.sourceMapY<<32) |
            ((uint64_t)draw.groupThing<<16) |
            ((uint64_t)(unsigned)draw.creatureType<<8) | (unsigned)draw.creatureOrdinal;
        used+=width*height*4u;
        bound[ordinal]=1u;++meshes;
    }
    if(vexirkMembers && vexirkMembers!=count)goto fail;
    if(floorSensor->spellWriters && meshes!=count)goto fail;
    return (int)meshes;
fail:
    scene->primitiveCount=0;
    memset(bound,0,M11_DM1_CREATURE_DRAW_MAX);
    return 0;
}

static int progressive_dragon_drawn(const M11_GameViewState *view)
{
    static uint8_t pixels[SOURCE_W*SOURCE_H*4*2];
    M11_Dm1CreatureHostPresentationReceipt draw;
    unsigned width=0,height=0;
    return M11_GameView_GetDm1CreatureDrawCount() &&
        M11_GameView_CopyDm1CreatureDrawProjectedRgba((M11_GameViewState *)view,0,&draw,
            pixels,sizeof(pixels),&width,&height) &&
        draw.valid && draw.creatureType==DM1_CREATURE_RED_DRAGON;
}

/* Draw every creature that has a mesh in a carved view. The checks above
 * prove that the original floor and walls can be rebuilt behind a sprite.
 * Carved stone does not need those pixels, because it computes the surface
 * from the map. A creature that cannot be bound keeps its own sprite. */
static int progressive_bind_any_creatures(const M11_GameViewState *view,
    const struct DungeonDatState_Compat *dungeon,const struct DungeonMapDesc_Compat *map,
    const Dm1ModernCamera *camera,Dm1ModernScene *scene,const uint8_t *indexed,
    const uint8_t palette[256][3],uint8_t *writers,uint8_t *bound,
    ProgressiveFloorSensor *floorSensor,uint64_t *poseKeys)
{
    static uint8_t arena[SOURCE_W*SOURCE_H*4*8],order[SOURCE_W*SOURCE_H],marks[SOURCE_W*SOURCE_H];
    static uint8_t masks[M11_DM1_CREATURE_DRAW_MAX][SOURCE_W*SOURCE_H*4];
    static uint8_t planes[SOURCE_W*SOURCE_H*4*8];
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    const struct DungeonThings_Compat *things=view->world.things;
    unsigned count=M11_GameView_GetDm1CreatureDrawCount();
    int direction=view->world.party.direction&3,meshes=0;
    unsigned used=0;
    memset(bound,0,M11_DM1_CREATURE_DRAW_MAX);
    if(!count || count>M11_DM1_CREATURE_DRAW_MAX || !things || !things->groups ||
       M11_GameView_GetDm1CreatureDrawOverflow() ||
       !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(view,writers,SOURCE_W*SOURCE_H))return 0;
    if(M11_GameView_CopyDm1ModernWallCreatureOrder(view,order,sizeof(order)))
        floorSensor->wallOrder=order;
    if(M11_GameView_CopyDm1ModernPlanes(view,planes,marks,sizeof(marks)))
        floorSensor->plateWriters=marks;
    for(unsigned ordinal=0;ordinal<count && used<sizeof(arena);ordinal++){
        M11_Dm1CreatureHostPresentationReceipt draw;
        unsigned width=0,height=0,directions=0,cells=0,visible=0;
        if(!M11_GameView_CopyDm1CreatureDrawProjectedRgba((M11_GameViewState *)view,ordinal,
               &draw,arena+used,(unsigned)(sizeof(arena)-used),&width,&height) ||
           !draw.valid || !draw.creatureLane || !width || !height ||
           draw.sourceMapIndex!=view->world.party.mapIndex ||
           draw.creatureOrdinal<0 || draw.creatureOrdinal>=4 ||
           draw.creatureType<0 || draw.creatureType>=DM1_MODERN_CREATURE_TYPES ||
           THING_GET_TYPE(draw.groupThing)!=THING_TYPE_GROUP)continue;
        unsigned index=THING_GET_INDEX(draw.groupThing);
        if(index>=(unsigned)things->groupCount ||
           things->groups[index].creatureType!=draw.creatureType)continue;
        /* A spell or another later draw can cover part of the sprite
         * without a writer record. Its pixels stay on top. */
        for(unsigned i=0;i<SOURCE_W*SOURCE_H;i++)if(writers[i]==ordinal+1u){
            unsigned x=i%SOURCE_W-draw.destinationX,y=i/SOURCE_W+VIEW_Y-draw.destinationY;
            const uint8_t *p=arena+used+(y*width+x)*4u;
            if(x>=width || y>=height || p[3]!=255u ||
               memcmp(p,palette[indexed[(i/SOURCE_W+VIEW_Y)*320u+i%SOURCE_W]],3))writers[i]=0;
            else visible++;
        }
        int forward=(draw.sourceMapX-view->world.party.mapX)*dx[direction]+
                    (draw.sourceMapY-view->world.party.mapY)*dy[direction];
        if(!visible || forward<1 || forward>5)continue;
        /* F0147 has no answer while the group on the party's map is not in
         * the active list. The sprite then shows its stored direction. */
        if(!dm1_v1_dungeon_get_group_directions_f0147_pc34(things,view->world.creatureAI,
               view->world.creatureAICount,view->world.partyMapIndex,
               view->world.party.mapIndex,(int)index,&directions))
            directions=(things->groups[index].direction&3u)*0x55u;
        const struct CreatureAIState_Compat *single=things->groups[index].count?NULL:
            m11_dm1_pc34_single_active(view,draw.groupThing,draw.sourceMapIndex,
                                       draw.sourceMapX,draw.sourceMapY);
        int facing=single?m11_dm1_pc34_single_facing(single,&draw,direction):-1;
        if(facing<0)single=NULL;
        M11_Dm1VexirkMember member;
        int pair=draw.creatureType==DM1_CREATURE_VEXIRK &&
            m11_dm1_pc34_vexirk_draw(view,&draw,(int)ordinal,&member)==1;
        if(pair)facing=member.facing;
        else if(!single)facing=dm1_modern_creature_draw_facing(draw.creatureType,
            (int)((directions>>(draw.creatureOrdinal*2))&3u),direction,
            draw.depthIndex,draw.graphicsId,draw.mirrored);
        /* During a turn the image can lag behind the live direction. Take
         * the stored GROUP direction, then the side that a profile shows. */
        if(facing<0)facing=dm1_modern_creature_draw_facing(draw.creatureType,
            things->groups[index].direction,direction,draw.depthIndex,draw.graphicsId,draw.mirrored);
        for(int turn=1;facing<0 && turn<4;turn+=2)
            facing=dm1_modern_creature_draw_facing(draw.creatureType,(direction+turn)&3,
                direction,draw.depthIndex,draw.graphicsId,draw.mirrored);
        if(facing<0)facing=(direction+2)&3;
        /* DUNGEON.C F0145 stores the cell of each group member. Cells 0
         * and 1 are the far half of the square after F0115 turns them. */
        float depth=(float)forward;
        if(things->groups[index].count &&
           (dm1_v1_dungeon_get_group_cells_f0145_pc34(things,view->world.creatureAI,
                view->world.creatureAICount,view->world.partyMapIndex,
                view->world.party.mapIndex,(int)index,&cells) ||
            (cells=things->groups[index].cells)!=0xffu))
            depth+=((((cells>>(draw.creatureOrdinal*2))&3u)+4u-(unsigned)direction)&3u)<2u?0.25f:-0.25f;
        if(count==1){
            /* Zero means that no reviewed ceiling fit exists. */
            float ceiling=m11_dm1_pc34_ceiling_depth(view,&draw,camera,depth);
            if(ceiling>0.01f)depth=ceiling;
        }
        /* A sprite can reach past the edges of the view. Project the part
         * inside it, then restore the full size and center. */
        int left=draw.destinationX<0?-draw.destinationX:0;
        int top=draw.destinationY<VIEW_Y?VIEW_Y-draw.destinationY:0;
        int right=draw.destinationX+(int)width-SOURCE_W,bottom=draw.destinationY+(int)height-VIEW_Y-SOURCE_H;
        if(right<0)right=0;
        if(bottom<0)bottom=0;
        int shownW=(int)width-left-right,shownH=(int)height-top-bottom;
        if(shownW<=0 || shownH<=0)continue;
        Dm1ModernTexture texture={arena+used+(top*(int)width+left)*4,shownW,shownH,(int)width*4};
        Dm1ModernPrimitive primitive;
        if(!dm1_modern_source_creature_from_pc34_rect(camera,depth,draw.destinationX+left,
               draw.destinationY+top,shownW,shownH,(uint8_t)draw.creatureType,
               &texture,&primitive))continue;
        /* The PC 3.4 renderer already cut the image at the edge of the
         * view and kept the whole width in the receipt. */
        int cut=pair?0:draw.assetWidth-(int)width;
        if(cut<0)cut=0;
        if(cut && !draw.destinationX)left+=cut;
        else right+=cut;
        float pixel=primitive.width/(float)shownW,across=0.5f*(float)(right-left)*pixel;
        primitive.previousX=primitive.x+=across*dx[(direction+1)&3];
        primitive.previousZ=primitive.z+=across*dy[(direction+1)&3];
        primitive.previousY=primitive.y+=0.5f*(float)(top-bottom)*pixel;
        primitive.width=(float)((int)width+cut)*pixel;
        primitive.height=(float)height*pixel;
        primitive.sourceCreatureMesh=1u;
        primitive.sourceCreatureFacing=(uint8_t)facing;
        if(pair)m11_dm1_pc34_vexirk_unclip(&primitive,&draw,direction);
        if(draw.creatureType==21 || (pair && m11_dm1_pc34_vexirk_cast(draw.graphicsId)))
            primitive.sourceOituProfileMirror=(uint8_t)draw.mirrored;
        progressive_creature_pose(view,direction,&primitive,&draw,(int)width,(int)height,
            forward,depth,single!=NULL,pair,0,facing);
        memset(masks[ordinal],255,sizeof(masks[ordinal]));
        primitive.sourceVisibility=(Dm1ModernTexture){masks[ordinal],SOURCE_W,SOURCE_H,SOURCE_W*4};
        if(draw.creatureType==DM1_CREATURE_VEXIRK)
            progressive_vexirk_palette(view,map,draw.depthIndex,draw.graphicsId,&primitive);
        int at=scene->primitiveCount;
        if(!dm1_modern_scene_add_primitive(scene,&primitive))continue;
        poseKeys[at]=((uint64_t)(uint16_t)draw.sourceMapX<<48) |
            ((uint64_t)(uint16_t)draw.sourceMapY<<32) |
            ((uint64_t)draw.groupThing<<16) |
            ((uint64_t)(unsigned)draw.creatureType<<8) | (unsigned)draw.creatureOrdinal;
        floorSensor->drawOf[at]=(uint8_t)ordinal;
        floorSensor->depthOf[at]=(uint8_t)forward;
        used+=width*height*4u;
        bound[ordinal]=1u;meshes++;
    }
    (void)dungeon;
    return meshes;
}

/* ReDMCSB DUNVIEW.C F0128:8517-8533 draws D2R/D1R before the
 * I34E/I34M centre walls (F0792 at 7300 and 7834). A C2500 side
 * rectangle can remain partly visible even though
 * a world ray reaches the centre wall first. For the older G555 fit and
 * the scanned floor items in the far cells, require every missing opaque
 * write to be a final wall pixel.
 * Return -1 to keep the original sprite when the overlap is ambiguous. */
static int progressive_greaves_wall(const M11_GameViewState *view,
    const struct DungeonDatState_Compat *dungeon,const struct DungeonMapDesc_Compat *map,
    const Dm1ModernCamera *camera,const uint8_t *owner,const uint8_t *writers,
    const M11_Dm1FloorItemHostPresentationReceipt *item,Dm1ModernPrimitive *p,
    int forward,int rightX,int rightY)
{
    if(forward<1 || forward>2)return 0;
    int side=(item->sourceMapX-view->world.party.mapX)*rightX+
             (item->sourceMapY-view->world.party.mapY)*rightY;
    if(side!=1)return 0;
    /* The centre square shares one coordinate with the party and the
     * other with the already checked item. Reject nearer obstructions. */
    const uint8_t *tiles=dungeon->tiles[item->sourceMapIndex].squareData;
    int x=item->sourceMapX-rightX,y=item->sourceMapY-rightY;
    if(((tiles[x*map->height+y]&DUNGEON_SQUARE_MASK_TYPE)>>5)!=DUNGEON_ELEMENT_WALL)return 0;
    if(forward==2){
        int nearX=(x+view->world.party.mapX)/2,nearY=(y+view->world.party.mapY)/2;
        if(((tiles[nearX*map->height+nearY]&DUNGEON_SQUARE_MASK_TYPE)>>5)!=DUNGEON_ELEMENT_CORRIDOR)
            return -1;
    }
    if(item->sourceZoneRow!=dm1_viewport_3d_f0115_c2500_c2900_row(forward,1) ||
       item->sourceScaleUnits!=(forward==1?21:14))return -1;
    unsigned hidden=0;
    for(int v=0;v<p->sprite.height;v++)for(int u=0;u<p->sprite.width;u++){
        unsigned i=(v+item->destinationY-VIEW_Y)*SOURCE_W+item->destinationX+u;
        if(!p->sprite.rgba8[v*p->sprite.strideBytes+u*4+3] || writers[i])continue;
        if(owner[i]!=1u)return -1;
        ++hidden;
    }
    if(!hidden)return -1;
    /* Put the far bound of the fitted pair at the centre wall face.
     * Scaling about the eye preserves every projected vertex and both
     * contacts. Only surviving F0115 pixels admit this projection. */
    float scale=(forward-0.5f)/(forward+0.5f*p->width);
    p->previousX=p->x=camera->x+(p->x-camera->x)*scale;
    p->previousZ=p->z=camera->z+(p->z-camera->z)*scale;
    p->y*=scale;
    p->previousY=p->y;
    p->width*=scale;
    p->height*=scale;
    return 1;
}

/* A mirror's equipment can veto the whole corridor. A single local
 * draw remains eligible only where the complete footprint, including
 * mesh overhang, restores to G78. F0791:3423 clips to the viewport. */
static int progressive_bare_item_floor(const M11_GameViewState *view,
    const M11_Dm1FloorItemHostPresentationReceipt *r,int padY)
{
    static uint8_t under[SOURCE_W*SOURCE_H],indices[SOURCE_W*SOURCE_H];
    int left=r->destinationX<6?0:r->destinationX-6;
    int right=r->destinationX+r->destinationW+6;
    int top=r->destinationY-VIEW_Y-padY,bottom=top+r->destinationH+2*padY;
    if(right>SOURCE_W && r->graphicsId==554)right=SOURCE_W;
    if(right>SOURCE_W || top<0 || bottom>SOURCE_H ||
       !M11_GameView_CopyDm1ModernProgressiveOwnership(view,under,sizeof(under)) ||
       !M11_GameView_RestoreDm1ModernItemBackground(view,1,under,indices,sizeof(under)))return 0;
    for(int y=top;y<bottom;y++)for(int x=left;x<right;x++)
        if(under[y*SOURCE_W+x]!=2u)return 0;
    return 1;
}

/* DUNVIEW.C F0115:4923,5004-5039,5109. The twelve reviewed G554
 * Hall views include F0791 clipping 12 columns in D1L and 11 in D1R. */
static int progressive_sandal_drop(const M11_GameViewState *view)
{
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    M11_Dm1FloorItemHostPresentationReceipt r={0};
    unsigned type,subtype;
    if(!progressive_single_item() || view->world.lifecycle.status.thievesEyeCount ||
       M11_GameView_GetDm1ProjectileDrawCount() || M11_GameView_GetDm1ProjectileDrawOverflow())
        return 0;
    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
    if(!r.valid || !r.floorItemLane || r.sourceZone!=2500 || r.sourceMirrored ||
       r.graphicsId!=554 || r.assetWidth!=44 || r.assetHeight!=16 ||
       r.sourceMapIndex!=view->world.party.mapIndex ||
       !dm1_modern_item_identity(view->world.things,r.sourceThing,554,&type,&subtype) ||
       type!=THING_TYPE_ARMOUR || subtype!=3u)return 0;
    int direction=view->world.party.direction&3;
    int x=r.sourceMapX-view->world.party.mapX,y=r.sourceMapY-view->world.party.mapY;
    int depth=x*dx[direction]+y*dy[direction],side=y*dx[direction]-x*dy[direction];
    int cell=(r.sourceCell+4-direction)&3;
    int far=cell<2;
    int sideLane=cell==0 || cell==3 ? 1 : -1;
    int reviewed=(depth==1 && (!side || side==sideLane)) ||
        (far && !side && (depth==0 || depth==2));
    int zx,zy,sx,sy;
    if(!reviewed ||
       r.sourceZoneRow!=dm1_viewport_3d_f0115_c2500_c2900_row(depth,side) ||
       !dm1_viewport_3d_c2500_object_raw_zone_point(r.sourceZoneRow,cell,&zx,&zy))return 0;
    int index=depth?2*depth-1-(cell>>1):-1;
    int scale=depth?dm1_viewport_3d_object_source_scale_units(index):32;
    if(r.sourceScaleIndex!=index || r.sourceScaleUnits!=scale ||
       r.sourcePaletteIndex!=(index+1)/2 ||
       r.destinationW!=((44*scale+(scale>>1))>>5) ||
       r.destinationH!=((16*scale+(scale>>1))>>5))return 0;
    /* F0115:4826-4837,5075-5090 seeds G0217 by absolute cell.
     * COORD.C F0635:2355-2357 rounds the half-width up. */
    dm1_viewport_3d_object_pile_shift_indices((r.sourceCell&1)<<3,&sx,&sy);
    zx+=dm1_viewport_3d_object_source_shift_value(r.sourcePaletteIndex,sx);
    zy+=dm1_viewport_3d_object_source_shift_value(r.sourcePaletteIndex,sy);
    return r.destinationX==zx-((r.destinationW+1)>>1) &&
           r.destinationY==VIEW_Y+zy+1-r.destinationH &&
           progressive_bare_item_floor(view,&r,4);
}

/* F0127:8294, F0115:5109. A garment, mirror or necklace can
 * be resolved locally even with equipment behind a mirror wall.
 * Require the entire draw rectangle and a margin around the model
 * to reveal only G78 floor under the item. */
static int progressive_single_near_item(const M11_GameViewState *view)
{
    M11_Dm1FloorItemHostPresentationReceipt r={0};
    unsigned type,subtype;
    if(!progressive_single_item() || view->world.lifecycle.status.thievesEyeCount ||
       M11_GameView_GetDm1ProjectileDrawCount() || M11_GameView_GetDm1ProjectileDrawOverflow())
        return 0;
    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
    int cell=(r.sourceCell+4-view->world.party.direction)&3;
    int blue=r.graphicsId==568,mirror=r.graphicsId==563;
    int necklace=r.graphicsId==557||r.graphicsId==558;
    int width=necklace?16:mirror?30:blue?61:64;
    int height=necklace?(r.graphicsId==557?8:7):mirror?13:blue?18:16;
    if(!r.valid || !r.floorItemLane || r.sourceZone!=2500 ||
       r.sourceZoneRow!=dm1_viewport_3d_f0115_c2500_c2900_row(0,0) ||
       r.sourceMapIndex!=view->world.party.mapIndex || r.sourceMapX!=view->world.party.mapX ||
       r.sourceMapY!=view->world.party.mapY || cell>=2 ||
       r.sourceScaleIndex!=-1 || r.sourceScaleUnits!=32 || r.sourcePaletteIndex ||
       r.assetWidth!=width || r.assetHeight!=height ||
       r.destinationW!=width || r.destinationH!=height || r.destinationY!=164-height ||
       /* F0115:4837,5077-5090. The left edge is the shifted anchor
        * minus half the width rounded up (COORD.C F0635:2355-2357). */
       r.destinationX!=(cell?158:66)+((r.sourceCell&1)?-3:2)-(width+1)/2 ||
       !dm1_modern_item_identity(view->world.things,r.sourceThing,r.graphicsId,&type,&subtype) ||
       type!=(mirror||necklace?THING_TYPE_JUNK:THING_TYPE_ARMOUR))return 0;
    if(necklace){
        if(r.graphicsId==557?subtype!=39u:(subtype!=40u&&subtype!=41u))return 0;
    }else if(mirror){
        if(subtype!=44u)return 0;
    }else if(blue){
        if(dm1_modern_blue_garment_icon(subtype)<0)return 0;
    }else if(r.graphicsId==506){
        /* DUNGEON.C G0237:163-164. Both elven garments use aspect 7. */
        if(dm1_modern_elven_garment_icon(subtype)<0)return 0;
    }else if(r.graphicsId==522){
        if(dm1_modern_folded_hide_icon(subtype)<0)return 0;
    }else if(r.graphicsId!=523 || (subtype!=10u && dm1_modern_folded_robe_icon(subtype)<0))return 0;
    return progressive_bare_item_floor(view,&r,3);
}

/* G530 has opaque pixels in its middle row only. F0129 skips that row at
 * D1 and D2, so the original shows no wand there. Only accept a drawing
 * that is empty for this reason, not one covered by a later writer. */
static int progressive_lost_wand(const M11_GameViewState *view,unsigned ordinal)
{
    static uint8_t rgba[22*3*4];
    M11_Dm1FloorItemHostPresentationReceipt item;
    unsigned w=0,h=0;
    if(!M11_GameView_CopyDm1FloorItemDrawProjectedRgba((M11_GameViewState *)view,
           ordinal,&item,rgba,sizeof(rgba),&w,&h) || !item.valid ||
       item.graphicsId!=530 || item.sourceZone!=2500 || w*h*4u>sizeof(rgba))return 0;
    for(unsigned i=0;i<w*h;i++)if(rgba[4*i+3])return 0;
    return 1;
}

/* Bind only reviewed floor meshes. The final source writer page
 * protects overlapping creatures, other items and unrepresented objects. */
/* With any set, an item that fails a check keeps its own sprite and the
 * others are still drawn as meshes. Only carved views use it. */
static int progressive_bind_items(const M11_GameViewState *view,
    const struct DungeonDatState_Compat *dungeon,
    const struct DungeonMapDesc_Compat *map,const Dm1ModernCamera *camera,
    Dm1ModernScene *scene,const uint8_t *indexed,const uint8_t palette[256][3],
    uint8_t *writers,uint8_t *bound,int oituOnly,int stripSide,int singleNearItem,int sandals,
    uint64_t admittedActors,int any,int *greavesWall)
{
    static uint8_t arena[SOURCE_W*SOURCE_H*4*8];
    static uint8_t masks[64][SOURCE_W*SOURCE_H*4];
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    const struct DungeonThings_Compat *things=view->world.things;
    unsigned count=M11_GameView_GetDm1FloorItemDrawCount(),used=0,meshes=0;
    int direction=view->world.party.direction&3,initial=scene->primitiveCount;
    int floorOnly=1;
    memset(bound,0,64);
    if(!count || count>=64 || !things ||
       !M11_GameView_CopyDm1ModernProgressiveItemOwners(view,writers,
                                                         SOURCE_W*SOURCE_H))
        return 0;
    if(stripSide){
        /* Reuse the mask scratch before constructing any primitives.
         * Only admit an item if its first and last opaque writes restore
         * an actual G78 floor pixel. Stacks and overlays cannot do so. */
        uint8_t *under=masks[0],*colors=under+SOURCE_W*SOURCE_H;
        memset(under,0,SOURCE_W*SOURCE_H);
        if(!M11_GameView_RestoreDm1ModernCreatureBackground(view,admittedActors,
             (UINT64_C(1)<<count)-1,under,colors,SOURCE_W*SOURCE_H))return 0;
        for(unsigned i=0;i<SOURCE_W*SOURCE_H;i++)
            if(writers[i] && (writers[i]>count || under[i]!=2u))return 0;
    }
    for(unsigned ordinal=0;ordinal<count;ordinal++){
        M11_Dm1FloorItemHostPresentationReceipt item;
        unsigned width=0,height=0,type,subtype;
        int visible=0,forward,alcove=0;
        for(unsigned i=0;i<SOURCE_W*SOURCE_H;i++)
            if(writers[i]==ordinal+1u){visible=1;break;}
        if(!visible && (oituOnly || stripSide || !progressive_lost_wand(view,ordinal)))continue;
        if(used>=sizeof(arena) ||
           !M11_GameView_CopyDm1FloorItemDrawProjectedRgba(
              (M11_GameViewState *)view,ordinal,&item,arena+used,
              (unsigned)(sizeof(arena)-used),&width,&height) ||
           !item.valid || (!item.floorItemLane &&
            !((alcove=item.sourceZone>=2548 && item.sourceZone<2569)!=0 &&
              (any || (item.graphicsId==499 &&
                       THING_GET_TYPE(item.sourceThing)==THING_TYPE_CONTAINER)))) || !item.sourceThing ||
           item.sourceMapIndex!=view->world.party.mapIndex ||
           item.sourceMapX<0 || item.sourceMapX>=map->width ||
           item.sourceMapY<0 || item.sourceMapY>=map->height ||
           item.sourceCell!=(int)THING_GET_CELL(item.sourceThing) ||
           (item.destinationX<0 && !any && !(sandals && item.graphicsId==554 && item.destinationX==-12)) ||
           item.destinationX>=SOURCE_W ||
           item.destinationY<VIEW_Y || item.destinationY>=VIEW_Y+SOURCE_H ||
           !width || !height || item.destinationW!=(int)width ||
           item.destinationH!=(int)height ||
           width>SOURCE_W ||
           height>(unsigned)(VIEW_Y+SOURCE_H-item.destinationY)){if(any)continue;goto fail;}
        /* G580 projects past the right edge in the near right lane.
         * Verify the full sprite against the surviving F0115 writes. */
        int clipped=item.destinationX+(int)width-SOURCE_W;
        if(clipped>0 && !any && !(oituOnly && item.graphicsId==580) &&
           !(sandals && item.graphicsId==554 && item.destinationX==198)){if(any)continue;goto fail;}
        /* F0127:8294 dispatches D0C after the other squares. F0115
         * uses G2028 row 11 and an unscaled image for the two cells
         * in front of the party. The Oitu lane allows flasks only. */
        int d0=stripSide && item.floorItemLane && item.sourceZone==2500 &&
            THING_GET_TYPE(item.sourceThing)==THING_TYPE_POTION &&
            item.sourceMapX==view->world.party.mapX && item.sourceMapY==view->world.party.mapY &&
            ((item.sourceCell+4-direction)&3)<2 &&
            item.sourceZoneRow==dm1_viewport_3d_f0115_c2500_c2900_row(0,0) &&
            item.sourceScaleIndex==-1 && item.sourceScaleUnits==32 && !item.sourcePaletteIndex &&
            width==16 && width==(unsigned)item.assetWidth && height==(unsigned)item.assetHeight &&
            ((item.graphicsId==566 && height==18) || (item.graphicsId==567 && height==17));
        if(singleNearItem)d0=1;
        if(any && item.sourceMapX==view->world.party.mapX && item.sourceMapY==view->world.party.mapY)d0=1;
        if(sandals && item.sourceScaleIndex==-1)d0=1;
        if(stripSide && !d0 && !(item.graphicsId==551 &&
           item.assetWidth==34 && item.assetHeight==20 && width==19 && height==11 &&
           item.sourceScaleIndex==2 && item.sourceScaleUnits==18 && item.sourcePaletteIndex==1 &&
           item.sourceZoneRow==dm1_viewport_3d_f0115_c2500_c2900_row(2,-stripSide) &&
           item.sourceMapX==view->world.party.mapX+2*dx[direction]-stripSide*dx[(direction+1)&3] &&
           item.sourceMapY==view->world.party.mapY+2*dy[direction]-stripSide*dy[(direction+1)&3]))
            {if(any)continue;goto fail;}
        if(oituOnly && !d0 && (!item.floorItemLane || item.sourceZone!=2500 ||
           THING_GET_TYPE(item.sourceThing)!=THING_TYPE_ARMOUR ||
           (item.graphicsId!=580 && item.graphicsId!=551)))continue;
        /* Weapons on the party's own square keep their source graphics,
         * except in carved views, which use the D0C fit above. */
        if((THING_GET_TYPE(item.sourceThing)==THING_TYPE_WEAPON &&
            ((item.sourceZone!=2500 && !alcove) ||
             (!any && item.sourceMapX==view->world.party.mapX &&
              item.sourceMapY==view->world.party.mapY))) ||
           !dm1_modern_item_identity(things,item.sourceThing,item.graphicsId,
                                     &type,&subtype) ||
           !dm1_modern_floor_item_import_checked(type,subtype))continue;
        unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(
            dungeon,things,view->world.party.mapIndex,item.sourceMapX,item.sourceMapY);
        int found=0;
        for(int guard=0;guard<64 && thing!=THING_NONE && thing!=THING_ENDOFLIST;guard++){
            if(thing==item.sourceThing){found=1;break;}
            thing=F0512_DUNGEON_GetThingNext_Compat(things,thing);
        }
        forward=(item.sourceMapX-view->world.party.mapX)*dx[direction]+
                (item.sourceMapY-view->world.party.mapY)*dy[direction];
        if(!found || (!d0 && forward<1) || forward>5){if(any)continue;goto fail;}
        for(unsigned i=0;i<SOURCE_W*SOURCE_H;i++)if(writers[i]==ordinal+1u){
            int x=(int)(i%SOURCE_W)-item.destinationX;
            int y=(int)(i/SOURCE_W)+VIEW_Y-item.destinationY;
            if(x<0 || y<0 || (unsigned)x>=width || (unsigned)y>=height){
                if(any){writers[i]=0;continue;}
                goto fail;
            }
            const uint8_t *expected=arena+used+((unsigned)y*width+(unsigned)x)*4u;
            const uint8_t *actual=palette[indexed[(i/SOURCE_W+VIEW_Y)*320u+i%SOURCE_W]];
            if(expected[3]!=255u || memcmp(expected,actual,3u)){
                if(any){writers[i]=0;continue;}
                goto fail;
            }
        }
        Dm1ModernTexture texture={arena+used,(int)width,(int)height,(int)width*4};
        Dm1ModernPrimitive primitive;
        /* Project D0C at the front edge of the party square. Its centre
         * coincides with the camera. This keeps the native rectangle in
         * front of D1. C2548 puts the alcove chest on the near wall face.
         * A wall ahead stands at 0.5 and would cut a mesh there, so those
         * views use the middle of the two front cells. */
        int wallAhead=any;
        if(d0 && !any){
            int x=view->world.party.mapX+dx[direction],y=view->world.party.mapY+dy[direction];
            wallAhead=x>=0 && y>=0 && x<map->width && y<map->height &&
                (dungeon->tiles[view->world.party.mapIndex].squareData[x*map->height+y]&
                 DUNGEON_SQUARE_MASK_TYPE)>>5==DUNGEON_ELEMENT_WALL;
        }
        float depth=d0?(wallAhead?0.3f:0.5f):(float)forward-(item.floorItemLane?0.0f:0.55f);
        /* F0115 draws the things of a square over each other. A model has a
         * body, so it must stand in front of those it covers. The rectangle
         * keeps its place and size on the screen at every depth. */
        const float nearest=0.7f*depth;
        for(int k=initial;scene->carvedStone && k<scene->primitiveCount;k++){
            const Dm1ModernPrimitive *under=&scene->primitives[k];
            const int ux=under->sourceMaskX,uy=under->sourceMaskY;
            if(ux>=item.destinationX+(int)width || item.destinationX>=ux+under->sprite.width ||
               uy>=item.destinationY+(int)height || item.destinationY>=uy+under->sprite.height)continue;
            const float gone=(under->x-camera->x)*cosf(camera->yawRadians)+
                             (under->z-camera->z)*sinf(camera->yawRadians);
            const float body=0.75f*fminf(under->width,under->height);
            if(gone-body<depth)depth=fmaxf(gone-body,nearest);
        }
        int left=item.destinationX<0?-item.destinationX:0;
        /* F0791 advances the source pointer past the cropped columns
         * without changing the source row stride or projection. */
        if(left){
            if((unsigned)left>=width){if(any)continue;goto fail;}
            texture.rgba8+=left*4;
            texture.width-=left;
        }
        if(clipped>0)texture.width-=clipped;
        if(!dm1_modern_source_creature_from_pc34_rect(camera,
              depth-(float)ordinal*0.0001f,item.destinationX+left,
              item.destinationY,texture.width,(int)height,0,&texture,&primitive))
            {if(any)continue;goto fail;}
        if(left || clipped>0){
            /* Keep the original projected width and center. Cropping
             * changes only the visible texture. */
            float extra=primitive.width*(left?-left:clipped)/texture.width;
            primitive.width+=fabsf(extra);
            primitive.x+=0.5f*extra*dx[(direction+1)&3];
            primitive.z+=0.5f*extra*dy[(direction+1)&3];
            primitive.previousX=primitive.x;primitive.previousZ=primitive.z;
        }
        primitive.kind=DM1_MODERN_ITEM;
        primitive.materialId=13;
        primitive.sourceItemShelf=alcove!=0;
        if(alcove && item.graphicsId!=499){
            /* F0115 shows the same graphic in an alcove as on the floor.
             * Only the zone differs, so the floor fits hold there too. */
            M11_Dm1FloorItemHostPresentationReceipt shelf=item;
            shelf.sourceZone=2500;
            shelf.sourceZoneRow=8;
            dm1_modern_bind_floor_mesh(&primitive,&shelf,type,subtype,direction);
        }else dm1_modern_bind_floor_mesh(&primitive,&item,type,subtype,direction);
        if(sandals){
            if(!primitive.sourceItemMesh){if(any)continue;goto fail;}
            unsigned end=(unsigned)(left+texture.width);
            for(unsigned y=0;y<height;y++)for(unsigned x=(unsigned)left;x<end;x++){
                int sx=item.destinationX+(int)x,sy=item.destinationY-VIEW_Y+(int)y;
                int opaque=arena[used+4u*(y*width+x)+3u]!=0;
                if((writers[sy*SOURCE_W+sx]==1u)!=opaque){if(any)continue;goto fail;}
            }
        }
        if(left)primitive.sourceMaskX=0;
        if((primitive.sourceItemGreavesFloor ||
            primitive.sourceItemDisplayTilt==DM1_MODERN_SCAN_FLOOR_TILT) &&
           !initial && !oituOnly && progressive_single_item()){
            int wall=progressive_greaves_wall(view,dungeon,map,camera,scene->sourceSurfaceOwner,
                writers,&item,&primitive,forward,dx[(direction+1)&3],dy[(direction+1)&3]);
            if(wall<0)continue;
            *greavesWall=wall;
        }
        if(item.sourcePaletteIndex==2)
            dm1_modern_apply_floor_palette(&primitive,&item,M11_GameView_GetDungeonPaletteIndex(view));
        if(oituOnly && !primitive.sourceItemMesh){if(any)continue;goto fail;}
        if(!item.floorItemLane || item.sourceZone!=2500 || !primitive.sourceItemMesh)
            floorOnly=0;
        /* Keep the original writer when a floor-only item falls outside
         * its verified views or the receipt fails the fit checks. */
        if(!primitive.sourceItemMesh&&
           (type==THING_TYPE_WEAPON||
            (type==THING_TYPE_JUNK&&(dm1_modern_floor_find_icon(subtype)>=0||
                                      (subtype>=39u&&subtype<=41u)||subtype==44u||subtype==46u||subtype==47u||subtype==50u||subtype==51u))||
            (type==THING_TYPE_ARMOUR&&(dm1_modern_elven_garment_icon(subtype)>=0||
                                       dm1_modern_floor_mail_icon(subtype)>=0||
                                       dm1_modern_folded_robe_icon(subtype)>=0||
                                       dm1_modern_blue_garment_icon(subtype)>=0||
                                       dm1_modern_folded_hide_icon(subtype)>=0||
                                       subtype==10u||subtype==41u||
                                       dm1_modern_leg_plate_icon(subtype)>=0))))continue;
        for(unsigned i=0;i<SOURCE_W*SOURCE_H;i++){
            masks[ordinal][i*4u+0u]=255u;masks[ordinal][i*4u+1u]=255u;
            masks[ordinal][i*4u+2u]=255u;
            masks[ordinal][i*4u+3u]=(writers[i]==ordinal+1u ||
                                     scene->sourceSurfaceOwner[i]!=0u)?255u:0u;
        }
        primitive.sourceVisibility=(Dm1ModernTexture){
            masks[ordinal],SOURCE_W,SOURCE_H,SOURCE_W*4};
        if(!dm1_modern_scene_add_primitive(scene,&primitive)){if(any)continue;goto fail;}
        used+=width*height*4u;
        bound[ordinal]=1u;++meshes;
    }
    /* One layer only. F0115 supplies the draw order and the full set of
     * source receipts. A missing writer or unverified backdrop vetoes it. */
    if(floorOnly && !initial && count>1 && meshes==count){
        const Dm1ModernPrimitive *front=&scene->primitives[count-1];
        if(dm1_modern_item_glass(front->sourceItemType,front->sourceItemSubtype,2))
            for(unsigned i=0;i+1<count;i++){
                const Dm1ModernPrimitive *rear=&scene->primitives[i];
                if(rear->sourceMaskX<front->sourceMaskX+front->sprite.width &&
                   rear->sourceMaskY<front->sourceMaskY+front->sprite.height &&
                   front->sourceMaskX<rear->sourceMaskX+rear->sprite.width &&
                   front->sourceMaskY<rear->sourceMaskY+rear->sprite.height){
                    scene->sourceFlaskStack=1;
                    break;
                }
            }
    }
    return (int)meshes;
fail:
    scene->primitiveCount=initial;
    memset(bound,0,64);
    return 0;
}

/* F0115:5896-5900 uses the front object graphic at the C2900
 * anchor. A throw has neither a C2500 pickup zone nor floor support.
 * Only admit a single centre or right-lane Silk Shirt with a complete
 * pre-blit backdrop and an exact final opaque writer mask. */
/* F0115:4837 (C2548) puts a thing into the alcove of the wall ahead. The shader
 * builds the alcove, so the shape of the model may leave the original drawing
 * there as it does on the floor. */
static void progressive_open_alcoves(Dm1ModernScene *scene,const uint8_t *bevel,
                                     const uint8_t *writers)
{
    for(int k=0;k<scene->primitiveCount;k++){
        const Dm1ModernPrimitive *p=&scene->primitives[k];
        uint8_t *mask=(uint8_t *)p->sourceVisibility.rgba8;
        if(p->kind!=DM1_MODERN_ITEM || !p->sourceItemMesh || !mask ||
           p->sourceVisibility.width!=SOURCE_W || p->sourceVisibility.height!=SOURCE_H)continue;
        for(int i=0;i<SOURCE_W*SOURCE_H;i++)
            if(bevel[i]==FIXTURE_ROOM && !writers[i])mask[i*4+3]=255u;
    }
}

/* Spells, explosions and thrown things lifted from the frame drawn now. */
static M11_Dm1ModernEffects s_effects;

/* The creature models that stand in front of effects, and where they are. */
typedef struct {
    struct { float depth; uint8_t behind; } model[M11_DM1_CREATURE_DRAW_MAX];
    int count,hides;
    Dm1ModernMaterialRegion region;
} ProgressiveEffectCover;

/* Ask for the pixels of the models. Returns 0 if no effect is behind one or
 * if a model has no known draw. */
static int progressive_cover_request(ProgressiveEffectCover *cover,const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,const uint8_t *bound,const ProgressiveFloorSensor *floorSensor,
    int general,int creatures,int scale)
{
    static uint16_t *ids;
    static float *depths;
    static size_t capacity;
    const float fx=cosf(camera->yawRadians),fz=sinf(camera->yawRadians);
    const float focal=SOURCE_W/(2.0f*tanf(camera->fieldOfViewRadians*0.5f));
    float left=SOURCE_W,right=0.0f,top=SOURCE_H,bottom=0.0f;
    unsigned next=0;
    memset(cover,0,sizeof(*cover));
    if(creatures<1 || creatures>(int)M11_DM1_CREATURE_DRAW_MAX || creatures>scene->primitiveCount)return 0;
    for(int i=0;i<creatures;i++){
        const Dm1ModernPrimitive *p=&scene->primitives[i];
        const float dx=p->x-camera->x,dz=p->z-camera->z,depth=dx*fx+dz*fz;
        /* Both binders add the models in draw order. */
        while(next<M11_DM1_CREATURE_DRAW_MAX && !bound[next])next++;
        const unsigned ordinal=general?floorSensor->drawOf[i]:next++;
        if(p->kind!=DM1_MODERN_CREATURE || p->materialId!=6 || depth<0.1f ||
           ordinal>=M11_DM1_CREATURE_DRAW_MAX)return 0;
        cover->model[i].depth=depth;
        cover->model[i].behind=(uint8_t)M11_GameView_GetDm1CreatureEffectsBehind(ordinal);
        cover->count=i+1;
        if(!cover->model[i].behind)continue;
        cover->hides=1;
        /* A pose may reach outside the picture of the original. */
        const float unit=focal/depth,x=0.5f*SOURCE_W+(dz*fx-dx*fz)*unit;
        const float y=0.5f*SOURCE_H-p->y*unit;
        const float wide=0.8f*p->width*unit+4.0f,high=0.8f*p->height*unit+4.0f;
        left=fminf(left,x-wide);right=fmaxf(right,x+wide);
        top=fminf(top,y-high);bottom=fmaxf(bottom,y+high);
    }
    if(!cover->hides)return 0;
    const int x0=left>0.0f?(int)left:0,y0=top>0.0f?(int)top:0;
    const int x1=right<SOURCE_W?(int)ceilf(right):SOURCE_W;
    const int y1=bottom<SOURCE_H?(int)ceilf(bottom):SOURCE_H;
    if(x1<=x0 || y1<=y0)return 0;
    const size_t need=(size_t)(x1-x0)*(y1-y0)*scale*scale;
    if(need>capacity){
        uint16_t *nextIds=(uint16_t *)realloc(ids,need*sizeof(*ids));
        if(nextIds)ids=nextIds;
        float *nextDepths=(float *)realloc(depths,need*sizeof(*depths));
        if(nextDepths)depths=nextDepths;
        if(!nextIds || !nextDepths)return 0;
        capacity=need;
    }
    cover->region=(Dm1ModernMaterialRegion){x0*scale,y0*scale,(x1-x0)*scale,(y1-y0)*scale,
                                            ids,capacity,0,depths};
    return 1;
}

/* Turn the pixels into the order of the effects. Two creatures with a spell
 * between them are told apart by their distance. The numbers take the place
 * of the material pixels. */
static const Dm1ModernEffectCover *progressive_cover_ready(ProgressiveEffectCover *cover,int scale)
{
    static Dm1ModernEffectCover ready;
    const Dm1ModernMaterialRegion *r=&cover->region;
    if(!cover->hides || !r->valid)return NULL;
    uint8_t *order=(uint8_t *)r->ids;
    const size_t pixels=(size_t)r->width*r->height;
    for(size_t i=0;i<pixels;i++){
        uint8_t behind=0;
        if(r->ids[i]==6u){
            float nearest=1e9f;
            for(int j=0;j<cover->count;j++){
                const float away=fabsf(r->depth[i]-cover->model[j].depth);
                if(away<nearest){nearest=away;behind=cover->model[j].behind;}
            }
        }
        order[i]=behind;
    }
    ready=(Dm1ModernEffectCover){order,scale,r->x,r->y,r->width,r->height};
    return &ready;
}

/* Whether the models hide most of a source pixel of an effect. */
static int progressive_cover_hides(const Dm1ModernEffectCover *cover,unsigned number,int at)
{
    int hidden=0;
    if(!cover)return 0;
    for(int i=0;i<4;i++)hidden+=dm1_modern_effect_hidden(cover,(int)number,
        at%SOURCE_W+(i&1?0.75f:0.25f),at/SOURCE_W+(i&2?0.75f:0.25f));
    return hidden>8;
}

/* Thrown things use the model of the same graphic on the floor. ReDMCSB
 * DUNVIEW.C F0115:5896-5900 draws them with the object raster, G2030 scale
 * and G2031 palette, at the C2900 anchor and without a pile shift. */
static void progressive_bind_thrown(const M11_GameViewState *view,
    const Dm1ModernCamera *camera,Dm1ModernScene *scene)
{
    enum { MOST=4 };
    static uint8_t pixels[MOST][SOURCE_W*SOURCE_H*4],all[SOURCE_W*SOURCE_H*4];
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    const int direction=view->world.party.direction&3;
    int used=0;
    if(!view->world.things)return;
    memset(all,255,sizeof(all));
    for(int n=1;n<=s_effects.count && used<MOST;n++)if(s_effects.kinds[n]==DM1_EFFECT_THING){
        M11_Dm1ProjectileHostPresentationReceipt r;
        unsigned width,height,type,subtype;
        int zx,zy;
        if(!M11_GameView_CopyDm1ProjectileDrawProjectedRgba((M11_GameViewState *)view,
               s_effects.draws[n],&r,pixels[used],sizeof(pixels[used]),&width,&height) ||
           r.sourceProjectileSlot<0 ||
           r.sourceProjectileSlot>=PROJECTILE_LIST_CAPACITY || r.scaleUnits<1)continue;
        const struct ProjectileInstance_Compat *shot=
            &view->world.projectiles.entries[r.sourceProjectileSlot];
        const unsigned short thing=(unsigned short)shot->reserved1;
        const int cell=(shot->cell-direction)&3;
        /* F0142 gives arrows, blades, axes and clubs graphics of their own
         * for the flight. The floor graphic still tells what they are. */
        int graphic=r.graphicsId;
        if(!r.objectMaterial){
            const unsigned index=THING_GET_INDEX(thing);
            if(THING_GET_TYPE(thing)!=THING_TYPE_WEAPON || !view->world.things->weapons ||
               index>=(unsigned)view->world.things->weaponCount)continue;
            graphic=(int)dm1_modern_weapon_graphic(view->world.things->weapons[index].type);
        }
        const int mx=r.sourceMapX-view->world.party.mapX,my=r.sourceMapY-view->world.party.mapY;
        const int forward=mx*dx[direction]+my*dy[direction];
        if(forward<0 || forward>3 ||
           !dm1_modern_item_identity(view->world.things,thing,graphic,&type,&subtype) ||
           !dm1_modern_floor_item_import_checked(type,subtype) ||
           !dm1_viewport_3d_c2900_projectile_raw_zone_point(r.sourceZoneRow,cell,&zx,&zy))continue;
        const int scaleIndex=forward?2*forward-1-(cell>>1):-1;
        const int full=(r.assetWidth*r.scaleUnits+(r.scaleUnits>>1))>>5;
        const int leftCut=r.destinationX-(zx-((full+1)>>1)),rightCut=full-leftCut-(int)width;
        if(leftCut<0 || rightCut<0)continue;
        M11_Dm1FloorItemHostPresentationReceipt item={0};
        item.valid=item.floorItemLane=1;
        item.drawSequence=r.drawSequence;
        item.sourceThing=thing;
        item.sourceMapIndex=r.sourceMapIndex;
        item.sourceMapX=r.sourceMapX;item.sourceMapY=r.sourceMapY;
        item.sourceCell=shot->cell;
        item.graphicsId=r.graphicsId;
        item.transparentColor=r.transparentColor;
        item.sourceZone=2500;item.sourceZoneRow=8;
        item.sourceScaleIndex=scaleIndex;
        item.sourcePaletteIndex=(scaleIndex+1)>>1;
        item.sourceScaleUnits=r.scaleUnits;
        item.sourceMirrored=!!r.flipFlags;
        item.destinationX=r.destinationX-leftCut;item.destinationY=r.destinationY;
        item.destinationW=full;item.destinationH=(int)height;
        item.assetWidth=r.assetWidth;item.assetHeight=r.assetHeight;
        Dm1ModernTexture texture={pixels[used],(int)width,(int)height,(int)width*4};
        Dm1ModernPrimitive p;
        /* The front cells of a square lie nearer than its back cells. */
        const float depth=forward?forward+(cell<2?0.25f:-0.25f):0.5f;
        if(!dm1_modern_source_creature_from_pc34_rect(camera,depth,r.destinationX,
               r.destinationY,(int)width,(int)height,0,&texture,&p))continue;
        if(leftCut || rightCut){
            const float unit=p.width/width,shift=0.5f*unit*(rightCut-leftCut);
            p.width+=unit*(leftCut+rightCut);
            p.x+=shift*dx[(direction+1)&3];p.z+=shift*dy[(direction+1)&3];
            p.previousX=p.x;p.previousZ=p.z;
        }
        p.kind=DM1_MODERN_ITEM;p.materialId=13;
        if(r.objectMaterial){
            dm1_modern_bind_floor_mesh(&p,&item,type,subtype,direction);
            if(!p.sourceItemMesh)continue;
        }else{
            if(!dm1_modern_fit_flight(&p,subtype,r.graphicsId,r.assetWidth,
                   (shot->direction-direction)&3,r.flipFlags))continue;
            p.sourceItemFacing=(uint8_t)((direction+2)&3);
            p.creatureDrawSequence=r.drawSequence;
            p.sourceMaskY=(int16_t)r.destinationY;
        }
        /* The mask holds the visible part only. A start left of the view
         * makes the renderers refuse the whole frame. */
        p.sourceMaskX=r.destinationX;
        if(r.objectMaterial && item.sourcePaletteIndex==2)
            dm1_modern_apply_floor_palette(&p,&item,M11_GameView_GetDungeonPaletteIndex(view));
        p.sourceVisibility=(Dm1ModernTexture){all,SOURCE_W,SOURCE_H,SOURCE_W*4};
        if(!dm1_modern_scene_add_primitive(scene,&p))continue;
        s_thrownSlots[r.sourceProjectileSlot]=1;
        s_effects.draws[n]=255u;
        used++;
    }
}

static int progressive_bind_shirt_flight(const M11_GameViewState *view,
    const Dm1ModernCamera *camera,Dm1ModernScene *scene,const uint8_t *indexed,
    const uint8_t palette[256][3],const uint8_t *writers,uint8_t *mask)
{
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    static uint8_t rgba[64*16*4];
    M11_Dm1ProjectileHostPresentationReceipt r;
    unsigned w,h,type,subtype;
    if(scene->primitiveCount || !M11_GameView_CopyDm1ProjectileDrawProjectedRgba(
           (M11_GameViewState *)view,0,&r,rgba,sizeof(rgba),&w,&h) ||
       !r.projectileLane || r.assetWidth!=64 || r.assetHeight!=16 ||
       r.sourceProjectileSlot<0 || r.sourceProjectileSlot>=PROJECTILE_LIST_CAPACITY ||
       r.destinationW!=(int)w || r.destinationH!=(int)h ||
       r.destinationX<0 || r.destinationY<VIEW_Y ||
       r.destinationX+(int)w>SOURCE_W || r.destinationY+(int)h>VIEW_Y+SOURCE_H)
        return 0;
    /* The current writer page already validated this C14 slot and Thing. */
    const struct ProjectileInstance_Compat *live=&view->world.projectiles.entries[r.sourceProjectileSlot];
    int direction=view->world.party.direction&3;
    int x=r.sourceMapX-view->world.party.mapX,y=r.sourceMapY-view->world.party.mapY;
    int depth=x*dx[direction]+y*dy[direction];
    int side=y*dx[direction]-x*dy[direction];
    if(live->ownerKind!=PROJECTILE_OWNER_CHAMPION || live->direction!=direction ||
       depth<0 || depth>3 || side<0 || side>1 ||
       r.sourceZoneRow!=dm1_viewport_3d_f0115_c2500_c2900_row(depth,side) ||
       !dm1_modern_item_identity(view->world.things,(unsigned short)live->reserved1,
           r.graphicsId,&type,&subtype) || type!=THING_TYPE_ARMOUR || subtype!=10u ||
       !dm1_modern_floor_item_import_checked(type,subtype))return 0;
    int cell=(live->cell+4-direction)&3;
    /* DUNVIEW.C:7691 excludes the outer D1R cells. The centre
     * anchor can sit beyond the viewport in D2R, notably C2930. */
    int zx,zy;
    if((!depth && (side || cell>=2)) || (depth==3 && cell<2) ||
       (side && depth==1 && cell!=0 && cell!=3) ||
       !dm1_viewport_3d_c2900_projectile_raw_zone_point(r.sourceZoneRow,cell,&zx,&zy))
        return 0;
    int scale=depth?dm1_viewport_3d_object_source_scale_units(2*depth-1-(cell>>1)):32;
    int fullWidth=(64*scale+(scale>>1))>>5;
    int clipped=fullWidth-(int)w;
    if(r.scaleUnits!=scale || r.destinationX!=zx-((fullWidth+1)>>1) ||
       r.destinationY!=VIEW_Y+zy-(int)h+1 || clipped<0 ||
       (clipped && (!side || r.destinationX+(int)w!=SOURCE_W)) ||
       h!=(unsigned)((16*scale+(scale>>1))>>5))return 0;
    unsigned opaque=0;
    for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
        unsigned sx=r.destinationX+x,sy=r.destinationY+y;
        unsigned at=(sy-VIEW_Y)*SOURCE_W+sx;
        const uint8_t *p=rgba+4u*(y*w+x);
        if(!p[3])continue;
        if(!writers[at] || memcmp(p,palette[indexed[sy*320u+sx]],3u))return 0;
        opaque++;
    }
    unsigned covered=0;
    for(unsigned i=0;i<SOURCE_W*SOURCE_H;i++){
        mask[i*4+3]=writers[i]?255:0;
        covered+=writers[i]!=0;
    }
    if(!opaque || covered!=opaque)return 0;
    Dm1ModernTexture texture={rgba,(int)w,(int)h,(int)w*4};
    Dm1ModernPrimitive p;
    if(!dm1_modern_source_creature_from_pc34_rect(camera,depth?depth:0.5f,
           r.destinationX,r.destinationY,w,h,0,&texture,&p))return 0;
    if(clipped){
        /* F0791 cuts off the right columns after F0675 scaling.
         * Restore the full width and centre, leaving only the
         * cropped source texture and final writer mask on screen. */
        float extra=p.width*clipped/w;
        p.width+=extra;
        p.x+=0.5f*extra*dx[(direction+1)&3];
        p.z+=0.5f*extra*dy[(direction+1)&3];
        p.previousX=p.x;p.previousZ=p.z;
    }
    p.kind=DM1_MODERN_ITEM;p.materialId=13;
    p.sourceItemMesh=1;p.sourceItemType=(uint8_t)type;p.sourceItemSubtype=(uint8_t)subtype;
    p.sourceItemFacing=(uint8_t)((direction+2)&3);p.sourceItemMirror=(uint8_t)!!r.flipFlags;
    /* Expose the folded cloth with the existing display tilt. At
     * 53% of the projected height its depth and cloth folds together
     * cover 93–96% of the opaque C2900 silhouette through D3C. */
    p.sourceItemDisplayTilt=1;p.height*=0.53f;
    p.sourceMaskX=(int16_t)r.destinationX;p.sourceMaskY=(int16_t)r.destinationY;
    p.sourceVisibility=(Dm1ModernTexture){mask,SOURCE_W,SOURCE_H,SOURCE_W*4};
    if(!dm1_modern_scene_add_primitive(scene,&p))return 0;
    scene->primitiveContactShadowStrength=0;
    return 1;
}

/* Bind one centered source panel. The existing C696/F0635
 * geometry is admitted only when every final panel writer agrees with the
 * selected native bitmap. Animated set 3 and mixed scenes remain
 * on the source fallback. */
static int progressive_prepare_door(const M11_GameViewState *view,
    const struct DungeonDatState_Compat *dungeon,
    const struct DungeonMapDesc_Compat *map,
    const struct DungeonMapTiles_Compat *tiles,Dm1ModernScene *scene,
    const uint8_t *indexed,uint8_t *doorWriters,Dm1ModernPanelSlice slices[2])
{
    static uint8_t rgba[96u*88u*4u],panel[96u*88u];
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    Dm1ModernDoorBitmap snapshot={0};
    Dm1ModernDoorZoneBlit blits[2];
    const struct DungeonThings_Compat *things=view->world.things;
    int direction=view->world.party.direction&3,doorX=-1,doorY=-1,depth=-1;
    int count=0,level=M11_GameView_GetDungeonPaletteIndex(view),result=0;
    Dm1ModernSourceDoor source={0};
    if(!things || scene->primitiveCount || M11_GameView_GetDm1CreatureDrawCount() ||
       M11_GameView_GetDm1FloorItemDrawCount() ||
       !progressive_source_scope(view,dungeon,map,tiles,NULL) ||
       !M11_GameView_CopyDm1ModernProgressiveDoorOwners(view,doorWriters,
                                                          SOURCE_W*SOURCE_H))
        return 0;
    for(int y=0;y<map->height;y++)for(int x=0;x<map->width;x++){
        int vx=x-view->world.party.mapX,vy=y-view->world.party.mapY;
        int f=vx*dx[direction]+vy*dy[direction];
        int side=vx*dx[(direction+1)&3]+vy*dy[(direction+1)&3];
        if(f<1 || f>5 || abs(side)>f+1)continue;
        unsigned square=tiles->squareData[x*map->height+y];
        if((square&DUNGEON_SQUARE_MASK_TYPE)>>5 != DUNGEON_ELEMENT_DOOR)continue;
        if(doorX>=0 || side || f>3 || (square&7u)<1u ||
           (square&7u)>4u)return 0;
        doorX=x;doorY=y;depth=f-1;
        source.present=1;source.rawSquare=(uint8_t)square;
        unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(
            dungeon,things,view->world.party.mapIndex,x,y);
        int guard;
        for(guard=0;guard<64 && thing!=THING_NONE && thing!=THING_ENDOFLIST;guard++){
            if(THING_GET_TYPE(thing)==THING_TYPE_DOOR){
                unsigned index=THING_GET_INDEX(thing);
                if(source.thingPresent || !things->doors ||
                   index>=(unsigned)things->doorCount)return 0;
                const struct DungeonDoor_Compat *door=&things->doors[index];
                /* Split-panel orientation has not yet been verified against
                 * the live source compositor. Preserve those source pixels. */
                if((square&7u)<4u && !door->vertical)return 0;
                if(door->ornamentOrdinal>15 || door->type>1)return 0;
                source.ornamentOrdinal=door->ornamentOrdinal;
                source.button=door->button;
                source.thingPresent=1;source.artType=door->type;
                source.vertical=door->vertical;source.mapDoorSet=door->type?
                    map->doorSet1:map->doorSet0;
                if(source.mapDoorSet==3)return 0;
                for(int d=0;d<3;d++){
                    int graphic=dm1_v1_door_panel_graphic_for_current_map_depth_pc34(
                        dungeon,view->world.party.mapIndex,door->type,d);
                    if(graphic<=0 || graphic>32767)return 0;
                    source.frontGraphic[d]=(int16_t)graphic;
                }
            }else return 0;
            thing=F0512_DUNGEON_GetThingNext_Compat(things,thing);
        }
        if(guard==64 || !source.thingPresent)return 0;
    }
    int localToGlobal[16],tableValid=0;
    if(source.ornamentOrdinal)
        tableValid=M11_GameView_CopyCurrentMapDoorOrnamentTable(
            (M11_GameViewState *)view,localToGlobal);
    if(doorX<0 || level<0 ||
       !dm1_modern_door_bitmap_capture(&snapshot,(M11_AssetLoader *)&view->assetLoader,
             &source,tableValid?localToGlobal:NULL,tableValid,(unsigned)level))goto done;
    const Dm1ModernIndexedBitmap *bitmap=&snapshot.panel[depth];
    if((size_t)bitmap->width*bitmap->height>sizeof(panel) ||
       !dm1_modern_door_bitmap_compose_indexed(&snapshot,depth,0,0,0,
                                                panel,sizeof(panel)))goto done;
    int state=source.rawSquare&7u;
    int n=dm1_modern_door_pc34_zone_blits(depth,state,source.vertical,
                                          bitmap->width,bitmap->height,blits);
    if(n<1 || n>2)goto done;
    for(int y=0;y<SOURCE_H;y++)for(int x=0;x<SOURCE_W;x++){
        if(!doorWriters[y*SOURCE_W+x])continue;
        int expected=-1;
        /* Split doors can overlap after clipping. Later F0635 blits win
         * where their source pixel is opaque. */
        for(int part=n-1;part>=0;part--){
            const Dm1ModernDoorZoneBlit *b=&blits[part];
            int sx=x-b->dstX+b->srcX,sy=y-b->dstY+b->srcY;
            if(x<b->dstX || y<b->dstY || x>=b->dstX+b->width ||
               y>=b->dstY+b->height || sx<0 || sy<0 ||
               sx>=bitmap->width || sy>=bitmap->height)continue;
            int pixel=panel[sy*bitmap->width+sx];
            if(pixel!=10){expected=pixel;break;}
        }
        if(expected<0 || (indexed[(y+VIEW_Y)*320+x]&15u)!=expected)goto done;
        count++;
    }
    if(!count || !dm1_modern_scene_set_source_door(scene,doorX,doorY,&source) ||
       !dm1_modern_door_bitmap_bind_panel_preview(&*scene,doorX,doorY,depth,
                                                   &snapshot,rgba,sizeof(rgba)) ||
       !dm1_modern_door_bitmap_set_pc34_zone_preview_state(scene,doorX,doorY,state))
        goto done;
    for(int part=0;part<n;part++)
        slices[part]=(Dm1ModernPanelSlice){blits[part].dstX,blits[part].dstY,
            blits[part].width,blits[part].height,blits[part].srcX,blits[part].srcY};
    result=n;
done:
    dm1_modern_door_bitmap_clear(&snapshot);
    return result;
}

/* EPX enlargement, kept as the opt-out and the allocation fallback. */
static int hud_epx(const uint8_t *indexed,uint8_t *rgba,int scale,int skipViewport)
{
    static uint8_t base[BASE_W*BASE_H*4];
    if(!M11_Render_ExpandEpxIndexedRGBA(indexed,320,200,base,BASE_W*4))return 0;
    const int repeat=scale/2,stride=320*scale*4;
    for(int y=0;y<BASE_H;y++){
        uint8_t *row=rgba+(size_t)y*repeat*stride;
        const uint8_t *src=base+(size_t)y*BASE_W*4u;
        int first=skipViewport && y>=VIEW_Y*2 && y<(VIEW_Y+SOURCE_H)*2?SOURCE_W*2:0;
        for(int x=first;x<BASE_W;x++)
            for(int k=0;k<repeat;k++)
                memcpy(row+(x*repeat+k)*4u,src+x*4u,4u);
        for(int k=1;k<repeat;k++)memcpy(row+(size_t)k*stride+(size_t)first*repeat*4u,
            row+(size_t)first*repeat*4u,(size_t)(BASE_W-first)*repeat*4u);
    }
    return 1;
}

/* Inventory and dungeon share the same enlargement and source coordinate
 * map. The page's own pixels decide every contour, so the original HUD
 * layout, text and state are unchanged. */
int M11_Dm1ModernDrawHud(const uint8_t *indexed,uint8_t *rgba,int scale,int skipViewport)
{
    static M11_ModernHudScaler scaler;
    uint8_t entries[256],colors[256*4],palette[256][3];
    if(!indexed || !rgba || scale<2 || scale%2)return 0;
    if(m11_modern_hud_smooth_enabled()){
        /* Resolve colors exactly as the indexed presenters do. */
        for(int i=0;i<256;i++)entries[i]=(uint8_t)i;
        if(!M11_Render_ExpandIndexedRGBA(entries,256,1,colors,sizeof(colors)))return 0;
        for(int i=0;i<256;i++)memcpy(palette[i],colors+i*4,3u);
        if(m11_modern_hud_draw_page(&scaler,indexed,(const uint8_t (*)[3])palette,
               0,VIEW_Y,skipViewport,scale,rgba))return 1;
    }
    return hud_epx(indexed,rgba,scale,skipViewport);
}

/* A page the Modern scene could not bind still gets the smoothed HUD. A
 * dungeon view changes on every step, so it keeps the cheaper EPX image. */
int M11_Dm1ModernDrawPage(const uint8_t *indexed,uint8_t *rgba,int scale,int dungeonView)
{
    if(!indexed || !rgba || scale<2 || scale%2)return 0;
    if(!dungeonView)return M11_Dm1ModernDrawHud(indexed,rgba,scale,0);
    return hud_epx(indexed,rgba,scale,0) && M11_Dm1ModernDrawHud(indexed,rgba,scale,1);
}

/* Static imports use the same material-13 rasterizer as floor items. Cache
 * only the isolated mesh, independent of palette, champion and slot. */
enum { ICON_SIDE=192 };
typedef struct {
    const DM1ModernItemImport *asset;
    unsigned compassDirection;
    uint8_t rgba[ICON_SIDE*ICON_SIDE*4];
} InventoryModel;

/* The player tells objects apart by their icons: the rune on a flask, the
 * water left in a skin, the emblem of a shield. A model may replace an icon
 * only when no other object shows the same model. */
static int icon_has_own_model(unsigned type,unsigned subtype)
{
    enum { UNKNOWN,OWN,SHARED };
    static uint8_t known[16][64];
    if(type>=16u||subtype>=64u||type==THING_TYPE_POTION||type==THING_TYPE_SCROLL||
       (type==THING_TYPE_JUNK&&subtype==1u)||(type==THING_TYPE_ARMOUR&&subtype==57u))return 0;
    if(known[type][subtype]==UNKNOWN){
        const DM1ModernItemImport *asset=dm1_modern_item_import_checked(type,subtype);
        known[type][subtype]=OWN;
        for(unsigned i=0;asset&&i<64u;i++)
            if(i!=subtype&&dm1_modern_item_import_checked(type,i)==asset)known[type][subtype]=SHARED;
    }
    return known[type][subtype]==OWN;
}

static const InventoryModel *inventory_model(unsigned type,unsigned subtype,unsigned direction,
    Dm1ModernScene *scene,float *storage,uint16_t *ids,uint8_t *viewport)
{
    enum { W=448,H=272,N=W*H };
    static InventoryModel cache[16];
    static unsigned cursor;
    const DM1ModernItemImport *asset=dm1_modern_item_import_checked(type,subtype);
    if(!asset||type==THING_TYPE_WEAPON||
       (m11_modern_hud_smooth_enabled()&&!icon_has_own_model(type,subtype)))return NULL;
    if(type!=THING_TYPE_JUNK||subtype!=0u)direction=0;
    for(unsigned i=0;i<16;i++)
        if(cache[i].asset==asset&&cache[i].compassDirection==direction)return cache+i;
    /* Status hands can miss the cache while the dungeon frame is live.
     * Keep its depth, material IDs, HDR and lateral scene intact. */
    static Dm1ModernScene iconScene;
    void *temporary=NULL;
    if(!scene){
        temporary=malloc(N*(9*sizeof(float)+sizeof(uint16_t)+4));
        if(!temporary)return NULL;
        storage=temporary;
        ids=(uint16_t *)(storage+9*N);
        viewport=(uint8_t *)(ids+N);
        scene=&iconScene;
    }
    Dm1ModernFrame frame={W,H,storage,storage+3*N,storage+4*N,storage+7*N,ids};
    Dm1ModernCamera camera={0};
    Dm1ModernPrimitive p={0};
    static const uint8_t clear[4]={0};
    camera.x=camera.previousX=5.5f;camera.z=camera.previousZ=6.5f;
    camera.fieldOfViewRadians=1.1f;
    p.kind=DM1_MODERN_ITEM;p.materialId=13;p.sourceItemMesh=1;
    p.sourceItemType=(uint8_t)type;p.sourceItemSubtype=(uint8_t)subtype;
    p.sourceItemFacing=3;p.x=p.previousX=7.0f;p.z=p.previousZ=6.5f;
    p.width=0.8f;p.height=0.75f;p.sourceMaskY=VIEW_Y;
    if(type==THING_TYPE_JUNK&&subtype==0u){
        p.height=p.width*(2.9327929f/15.388f);
        p.sourceItemDisplayTilt=1;
        p.sourceItemCompassDirection=(uint8_t)(direction&3u);
    }
    if(type==THING_TYPE_JUNK&&subtype>=26u&&subtype<=28u){
        p.height=p.width*(DM1_MODERN_GEM_ICON_RISE/DM1_MODERN_GEM_ICON_DIAMETER);
        p.sourceItemDisplayTilt=1;
    }
    if(type==THING_TYPE_JUNK&&subtype==25u)p.height=p.width*(14.0f/23.0f);
    if(type==THING_TYPE_JUNK&&subtype==45u){
        p.height=p.width*(1.06151f/13.3f);
        p.sourceItemDisplayTilt=1;
    }
    if(type==THING_TYPE_ARMOUR&&subtype==3u){
        p.height=p.width*(3.6f/44.0f);
        p.sourceItemDisplayTilt=1;
    }
    if(type==THING_TYPE_JUNK&&(subtype==40u||subtype==41u)){
        p.height=p.width*(subtype==40u?2.07f/20.0f:1.99f/21.6f);
        p.sourceItemDisplayTilt=1;
    }
    if(type==THING_TYPE_JUNK&&subtype==39u){
        p.height=p.width*(2.58f/21.6f);
        p.sourceItemDisplayTilt=1;
    }
    if(type==THING_TYPE_JUNK&&subtype==44u){
        p.height=p.width*(4.59f/21.0f);
        p.sourceItemDisplayTilt=1;
    }
    if(type==THING_TYPE_JUNK&&subtype==46u){
        /* G046 icon 137 has the eyelet at top left and the white toes
         * at bottom right, opposite the unflipped G572 floor graphic. */
        p.height=p.width*(4.997485f/DM1_MODERN_RABBIT_FOOT_DIAMETER);
        p.sourceItemMirror=1;
        p.sourceItemDisplayTilt=1;
    }
    if(type==THING_TYPE_JUNK&&subtype==48u){
        /* F0033 icon 139 centres the stone between bright bars. Orbit the
         * display camera 25 degrees without rotating the floor pose. */
        const float yaw=0.436332313f;
        camera.yawRadians=camera.previousYawRadians=yaw;
        camera.x=camera.previousX=p.x-1.5f*cosf(yaw);
        camera.z=camera.previousZ=p.z-1.5f*sinf(yaw);
        p.height=p.width*(DM1_MODERN_CHOKER_RISE/DM1_MODERN_CHOKER_DIAMETER);
        p.sourceItemDisplayTilt=1;
    }
    if(type==THING_TYPE_JUNK&&subtype==42u){
        p.height=p.width*(11.77f/15.0f);
        p.sourceItemDisplayTilt=1;
    }
    if(type==THING_TYPE_JUNK&&subtype==43u){
        p.height=p.width*(0.9536f/2.414f);
        p.sourceItemDisplayTilt=1;
    }
    if(type==THING_TYPE_JUNK&&(subtype==2u||subtype==3u)){
        p.height=p.width*(2.5f/31.0f);
        p.sourceItemDisplayTilt=1;
    }
    if(type==THING_TYPE_ARMOUR&&subtype==57u){
        p.height=p.width*DM1_MODERN_HALTER_HEIGHT_RATIO;
        p.sourceItemDisplayTilt=1;
    }
    if(type==THING_TYPE_ARMOUR&&(subtype==23u||subtype==24u)){
        p.height=p.width*(6.32f/21.0f);
        p.sourceItemDisplayTilt=1;
    }
    int shieldIcon=type==THING_TYPE_ARMOUR?dm1_modern_shield_icon(subtype):-1;
    if(shieldIcon>=0){
        dm1_modern_shield_size(shieldIcon,&p.width,&p.height);
        p.sourceItemDisplayTilt=1;
    }
    if(type==THING_TYPE_ARMOUR&&dm1_modern_closed_helmet_icon(subtype)>=0)
        p.height=p.width*(20.0f/34.0f);
    if(type==THING_TYPE_ARMOUR&&(subtype==25u||subtype==26u||
       subtype==27u||subtype==36u)){
        p.height=p.width*(20.0f/24.0f);
    }
    p.sprite=(Dm1ModernTexture){clear,1,1,4};
    dm1_modern_scene_init(scene);
    /* Neutral light from above the camera keeps small icons legible. */
    scene->lightDirection[0]=-0.75f;scene->lightDirection[1]=0.55f;
    scene->lightDirection[2]=-0.35f;
    for(int c=0;c<3;c++){
        scene->lightColor[c]=1.0f;
        scene->environmentColor[c]=0.24f;
    }
    if(!dm1_modern_scene_add_primitive(scene,&p)||
       !dm1_modern_scene_render(scene,&camera,&frame)||
       !dm1_modern_tonemap_rgba8(&frame,viewport,W*4,1.0f))goto failed;
    int l=W,r=-1,t=H,b=-1;
    for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(ids[y*W+x]==13){
        if(x<l)l=x;
        if(x>r)r=x;
        if(y<t)t=y;
        if(y>b)b=y;
    }
    if(l>=r||t>=b||!l||!t||r==W-1||b==H-1)goto failed;
    /* The two greaves have different horizontal extents in the floor
     * pose. Fit each leg independently before turning the inventory icon. */
    int greaves=type==THING_TYPE_ARMOUR&&(subtype==41u||subtype==46u||subtype==51u);
    int xmin[2]={W,W},xmax[2]={-1,-1};
    if(greaves){
        for(int y=t;y<=b;y++)for(int x=l;x<=r;x++)if(ids[y*W+x]==13){
            int half=2*y>t+b;
            if(x<xmin[half])xmin[half]=x;
            if(x>xmax[half])xmax[half]=x;
        }
        if(xmin[0]>=xmax[0]||xmin[1]>=xmax[1])goto failed;
    }
    InventoryModel *entry=&cache[cursor++%16];
    for(int y=0;y<ICON_SIDE;y++)for(int x=0;x<ICON_SIDE;x++){
        /* Garment and cuirass meshes have their necks at the top
         * of the inventory icons. Preserve the independent floor poses. */
        int upright=type==THING_TYPE_ARMOUR&&
            (subtype==16u||subtype==39u||subtype==44u||subtype==49u||
             greaves);
        int ix=upright?ICON_SIDE-1-y:x;
        int iy=upright?x:y;
        int half=x>=ICON_SIDE/2;
        /* G045 icon 116 shows five-pixel shafts flanking the centre,
         * then both feet turn outward below the tenth row. Sample each
         * half independently so the opposite leg cannot bleed through. */
        if(greaves&&subtype==41u){
            const int unit=ICON_SIDE/16;
            int outward=y>10*unit?(y-10*unit)/2:0;
            int across=(half?ICON_SIDE-1-x:x)-3*unit+outward;
            if(across<0||across>=5*unit){
                memcpy(entry->rgba+4*(y*ICON_SIDE+x),clear,4);
                continue;
            }
            iy=across*8/5;
            if(half)iy=ICON_SIDE-1-iy;
        }
        int x0=greaves?xmin[half]:l,x1=greaves?xmax[half]:r;
        int sx=x0+(2*ix+1)*(x1-x0+1)/(2*ICON_SIDE);
        int sy=t+(2*iy+1)*(b-t+1)/(2*ICON_SIDE);
        int at=sy*W+sx;
        memcpy(entry->rgba+4*(y*ICON_SIDE+x),ids[at]==13?viewport+4*at:clear,4);
    }
    entry->asset=asset;entry->compassDirection=direction;
    free(temporary);
    return entry;
failed:
    free(temporary);
    return NULL;
}

/* The rendered picture of an object, or else its original icon, lit. It is
 * made again only when the pixels or colors of the icon change. */
static const InventoryModel *lit_icon(int icon,const uint8_t pixels[256],const uint8_t palette[256][3])
{
    typedef struct { InventoryModel model; uint8_t pixels[256],colors[16][3]; int icon,ready; } LitIcon;
    static LitIcon *cache[48];
    static unsigned cursor;
    _Static_assert((int)ICON_SIDE==(int)M11_MODERN_ICON_SIDE,"icon size");
    if(!m11_modern_hud_smooth_enabled())return NULL;
    for(unsigned i=0;i<48;i++)
        if(cache[i]&&cache[i]->ready&&cache[i]->icon==icon&&!memcmp(cache[i]->pixels,pixels,256)&&
           !memcmp(cache[i]->colors,palette,sizeof(cache[i]->colors)))return &cache[i]->model;
    LitIcon **slot=&cache[cursor++%48];
    if(!*slot)*slot=(LitIcon *)calloc(1,sizeof(**slot));
    if(!*slot)return NULL;
    memcpy((*slot)->pixels,pixels,256);
    memcpy((*slot)->colors,palette,sizeof((*slot)->colors));
    (*slot)->icon=icon;
    const uint8_t *picture=m11_modern_item_picture(icon);
    if(picture)memcpy((*slot)->model.rgba,picture,sizeof((*slot)->model.rgba));
    (*slot)->ready=picture||m11_modern_icon_draw(pixels,12,palette,(*slot)->model.rgba);
    return (*slot)->ready?&(*slot)->model:NULL;
}

static int progressive_inventory(const M11_GameViewState *view,const uint8_t *indexed,
    uint8_t *rgba,int scale,Dm1ModernScene *scene,float *storage,uint16_t *ids,uint8_t *viewport)
{
    uint8_t palette[256][3];
    int drawn=0;
    if(!M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
    /* CHAMDRAW.C F0291 champion slots and CHEST.C F0333 contents. */
    for(int box=0;box<(view->inventoryPanelActive?46:8);box++){
        int left,top,l=16,r=-1,t=16,b=-1;
        unsigned type,sub;
        if(!M11_GameView_Dm1ModernSlotBoxIcon(view,indexed,box,&left,&top,&type,&sub))continue;
        /* F0038 writes opaque C12-backed icons. Use the actual atlas
         * footprint for sizing, keeping the surrounding slot frame intact. */
        for(int y=0;y<16;y++)for(int x=0;x<16;x++)
            if(indexed[(top+y)*320+left+x]!=12){
                if(x<l)l=x;
                if(x>r)r=x;
                if(y<t)t=y;
                if(y>b)b=y;
            }
        /* G046 icons 129..131. Nine glint pixels outside the 10x8
         * cut widen the source bounds to 15x11. Leave them indexed. */
        int gem=type==THING_TYPE_JUNK&&sub>=26&&sub<=28;
        if(gem){
            if(l!=0||r!=14||t!=2||b!=12)continue;
            l=2;r=11;t=5;
        }
        if(l>=r||t>=b)continue;
        const int icon=M11_GameView_Dm1ModernSlotBoxObject(box);
        const InventoryModel *model=m11_modern_item_picture(icon)?NULL:inventory_model(type,sub,
            (unsigned)view->world.party.direction&3u,scene,storage,ids,viewport);
        if(!model){
            uint8_t pixels[256];
            for(int y=0;y<16;y++)memcpy(pixels+y*16,indexed+(top+y)*320+left,16);
            model=lit_icon(icon,pixels,(const uint8_t (*)[3])palette);
            if(!model)continue;
            gem=0;l=t=0;r=b=15;
        }
        if(!drawn&&view->inventoryPanelActive&&!M11_Dm1ModernDrawHud(indexed,rgba,scale,0))return 0;
        drawn++;
        int w=(r-l+1)*scale,h=(b-t+1)*scale;
        for(int y=0;y<16*scale;y++)for(int x=0;x<16*scale;x++){
            uint8_t *dst=rgba+4*((top*scale+y)*320*scale+left*scale+x);
            int dx=x-l*scale,dy=y-t*scale;
            if(gem&&(dx<0||dy<0||dx>=w||dy>=h)){
                memcpy(dst,palette[indexed[(top+y/scale)*320+left+x/scale]],3);
                dst[3]=255;
                continue;
            }
            memcpy(dst,palette[12],3);dst[3]=255;
            if(dx<0||dy<0||dx>=w||dy>=h)continue;
            int samples=model->asset?(scale<8?2:1):scale<6?12/scale:2,amount=0,sum[3]={0};
            for(int v=0;v<samples;v++)for(int u=0;u<samples;u++){
                int sx=((dx*samples+u)*2+1)*ICON_SIDE/(2*w*samples);
                int sy=((dy*samples+v)*2+1)*ICON_SIDE/(2*h*samples);
                const uint8_t *src=model->rgba+4*(sy*ICON_SIDE+sx);
                for(int c=0;c<3;c++)sum[c]+=src[c]*src[3];
                amount+=src[3];
            }
            int n=samples*samples*255;
            for(int c=0;c<3;c++)dst[c]=(uint8_t)((sum[c]+(n-amount)*dst[c])/n);
        }
    }
    return drawn>0;
}

/* F0702 includes the detached G046 glints when measuring its pointer.
 * Read them from the same resident atlas, leaving the full hit rectangle
 * and the two-pixel shadow offset intact. */
typedef struct { uint8_t rgba[11][15][4]; } GemGlints;
static int gem_cursor_glints(const M11_GameViewState *view,unsigned subtype,
                             int width,int height,GemGlints *out)
{
    int graphic,x,y,w,h;
    uint8_t palette[256][3];
    if(width!=15||height!=11||view->assetLoader.cacheUsed>M11_ASSET_CACHE_SLOTS||
       !M11_GameView_GetV1ObjectIconSourceZone(129+(int)subtype-26,&graphic,&x,&y,&w,&h)||
       x<0||y<0||w!=16||h!=16||!M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
    for(int i=0;i<view->assetLoader.cacheUsed;i++){
        const M11_AssetSlot *s=view->assetLoader.cache+i;
        if(!s->loaded||s->graphicIndex!=(unsigned)graphic||!s->pixels||
           x+w>s->width||y+h>s->height)continue;
        int count=0;
        memset(out,0,sizeof(*out));
        for(int j=0;j<11;j++)for(int k=0;k<15;k++){
            if(j>=3&&k>=2&&k<12)continue;
            unsigned color=s->pixels[(y+2+j)*s->width+x+k];
            if(color==12)continue;
            if(color!=(subtype==26?4u:subtype==27?11u:7u))return 0;
            memcpy(out->rgba[j][k],palette[color],3);
            out->rgba[j][k][3]=255;
            count++;
        }
        return count==9;
    }
    return 0;
}

/* Composite the isolated model over the restored F0702 underlay. The native
 * hotspot and icon bounds stay fixed; the shadow follows the rendered mesh. */
static void progressive_cursor(const InventoryModel *model,uint8_t *rgba,int scale,
                               int left,int top,int width,int height,const GemGlints *glints)
{
    const int stride=320*scale,screenH=200*scale;
    for(int shadow=1;shadow>=0;shadow--){
        int x0=(left+(shadow?2:0))*scale,y0=(top+(shadow?2:0))*scale;
        int w=width*scale,h=height*scale;
        for(int y=0;y<h;y++)for(int x=0;x<w;x++){
            int dx=x0+x,dy=y0+y;
            if(dx<0||dy<0||dx>=stride||dy>=screenH)continue;
            int mx=x,my=y,mw=w,mh=h;
            if(glints){
                mx-=2*scale;my-=3*scale;mw=10*scale;mh=8*scale;
                if(mx<0||mx>=mw||my<0){
                    const uint8_t *pixel=glints->rgba[y/scale][x/scale];
                    if(pixel[3]){
                        uint8_t *dst=rgba+4*((size_t)dy*stride+dx);
                        for(int c=0;c<3;c++)dst[c]=shadow?dst[c]/2:pixel[c];
                    }
                    continue;
                }
            }
            unsigned sum[3]={0},count=0;
            const int n=model->asset||scale>=6?2:12/scale;
            for(int sy=0;sy<n;sy++)for(int sx=0;sx<n;sx++){
                int u=((2*n*mx+2*sx+1)*ICON_SIDE)/(2*n*mw);
                int v=((2*n*my+2*sy+1)*ICON_SIDE)/(2*n*mh);
                const uint8_t *p=model->rgba+4*(v*ICON_SIDE+u);
                count+=p[3];
                for(int c=0;c<3;c++)sum[c]+=(unsigned)p[c]*p[3];
            }
            if(!count)continue;
            uint8_t *dst=rgba+4*((size_t)dy*stride+dx);
            for(int c=0;c<3;c++){
                unsigned opacity=shadow?count:count*2u;
                unsigned denominator=2u*(unsigned)(n*n)*255u;
                unsigned color=shadow?0u:sum[c]*2u;
                dst[c]=(uint8_t)((color+(denominator-opacity)*dst[c])/denominator);
            }
            dst[3]=255u;
        }
    }
}

/* Grow independently so a GPU-only frame never reserves CPU HDR buffers.
 * Capacities are in pixels and allocations survive a failed growth. */
static void *progressive_reserve(void *old,size_t *capacity,size_t pixels,
                                  size_t bytesPerPixel)
{
    if(*capacity>=pixels)return old;
    void *next=realloc(old,pixels*bytesPerPixel);
    if(next)*capacity=pixels;
    return next;
}

static int progressive_cpu_frame(Dm1ModernFrame *frame,float **storage,
                                  size_t *capacity,size_t pixels)
{
    float *next=progressive_reserve(*storage,capacity,pixels,9u*sizeof(float));
    if(!next)return 0;
    *storage=next;
    frame->hdrRgb=next;frame->depth=next+pixels*3u;
    frame->normalXyz=frame->depth+pixels;
    frame->velocityXy=frame->normalXyz+pixels*3u;
    return 1;
}

/* Only the display path advances temporal state. Diagnostic composition is
 * deterministic and must never inherit the display renderer's history. */
typedef struct ProgressiveTemporal {
    int valid,map,x,z,direction,width,height,taa,paletteIndex;
    float pointLightIntensity;
    const void *dungeon;
    uint32_t frame;
    float jitterX,jitterY;
    uint64_t ownership;
    unsigned count;
    struct { uint64_t key; Dm1ModernPrimitive pose; } poses[M11_DM1_CREATURE_DRAW_MAX];
} ProgressiveTemporal;

static ProgressiveTemporal progressiveTemporal;

void M11_Dm1ModernProgressiveResetTemporal(void)
{
    memset(&progressiveTemporal,0,sizeof(progressiveTemporal));
}

static int progressive_temporal_prepare(const M11_GameViewState *view,
    Dm1ModernCamera *camera,Dm1ModernScene *scene,const uint64_t *keys,
    int width,int height,uint64_t ownership,int taa)
{
    ProgressiveTemporal *t=&progressiveTemporal;
    int cut=!t->valid || t->dungeon!=view->world.dungeon ||
        t->map!=view->world.party.mapIndex || t->x!=view->world.party.mapX ||
        t->z!=view->world.party.mapY || t->direction!=(view->world.party.direction&3) ||
        /* F0337 can change both illumination and palette while the
         * camera and every source writer remain in place. */
        t->paletteIndex!=M11_GameView_GetDungeonPaletteIndex(view) ||
        t->pointLightIntensity!=scene->pointLightIntensity ||
        t->width!=width || t->height!=height || t->taa!=taa;
    if(cut){
        t->frame=0;
        camera->jitterX=camera->jitterY=0.0f;
    }else{
        camera->jitterX=t->jitterX;
        camera->jitterY=t->jitterY;
    }
    if(taa)dm1_modern_camera_advance_jitter(camera,t->frame);
    else camera->jitterX=camera->jitterY=0.0f;
    if(cut){
        camera->previousJitterX=camera->jitterX;
        camera->previousJitterY=camera->jitterY;
    }else{
        for(int i=0;i<scene->primitiveCount;i++){
            Dm1ModernPrimitive *p=&scene->primitives[i];
            if(!keys[i] || !p->sourceCreatureMesh)continue;
            for(unsigned j=0;j<t->count;j++){
                const Dm1ModernPrimitive *old=&t->poses[j].pose;
                if(t->poses[j].key!=keys[i] ||
                   old->sourceCreatureFacing!=p->sourceCreatureFacing ||
                   old->sourceMaterializerForm!=p->sourceMaterializerForm ||
                   old->sourceCouatlForm!=p->sourceCouatlForm ||
                   old->sourceTrolinForm!=p->sourceTrolinForm ||
                   old->sourceGolemForm!=p->sourceGolemForm ||
                   old->sourceSkeletonForm!=p->sourceSkeletonForm ||
                   old->sourceArmourForm!=p->sourceArmourForm ||
                   old->sourceOituProfileMirror!=p->sourceOituProfileMirror)continue;
                p->hasPreviousCreaturePose=1;
                p->previousX=old->x;p->previousY=old->y;p->previousZ=old->z;
                p->previousCreatureFacing=old->sourceCreatureFacing;
                p->previousCreaturePhase=old->creaturePhase;
                p->previousCreatureAttack=old->creatureAttack;
                p->previousBodyStrike=old->bodyStrike;
                p->previousCreatureWidth=old->width;p->previousCreatureHeight=old->height;
                break;
            }
        }
    }
    /* A changed owner page cannot safely reuse the old pixel history. */
    return cut || t->ownership!=ownership;
}

static void progressive_temporal_commit(const M11_GameViewState *view,
    const Dm1ModernCamera *camera,const Dm1ModernScene *scene,const uint64_t *keys,
    int width,int height,uint64_t ownership,int taa)
{
    ProgressiveTemporal *t=&progressiveTemporal;
    t->taa=taa;t->valid=1;t->dungeon=view->world.dungeon;t->map=view->world.party.mapIndex;
    t->x=view->world.party.mapX;t->z=view->world.party.mapY;
    t->direction=view->world.party.direction&3;t->width=width;t->height=height;
    t->paletteIndex=M11_GameView_GetDungeonPaletteIndex(view);
    t->pointLightIntensity=scene->pointLightIntensity;
    t->ownership=ownership;t->jitterX=camera->jitterX;t->jitterY=camera->jitterY;
    ++t->frame;t->count=0;
    for(int i=0;i<scene->primitiveCount && t->count<M11_DM1_CREATURE_DRAW_MAX;i++){
        if(!keys[i] || !scene->primitives[i].sourceCreatureMesh)continue;
        t->poses[t->count].key=keys[i];
        t->poses[t->count++].pose=scene->primitives[i];
    }
}

/* Each 2:1 run contains complete pairs of RGBA output pixels. Keep the
 * loads and stores safe for byte-aligned caller-owned canvases. */
static void progressive_double_run(uint8_t *out,const uint8_t *in,int count)
{
    for(int i=0;i<count;i++){
        uint32_t color;
        memcpy(&color,in+i*4,4);
        memcpy(out+i*8,&color,4);
        memcpy(out+i*8+4,&color,4);
    }
}

/* ReDMCSB DUNVIEW.C:8486 calls F0677:6353 for D3R2 before
 * F0120/F0123 draw nearer walls. G525 can cross the right clip edge.
 * Every on-screen opaque sample must have a later wall owner, with
 * no remaining F0115 writes. No hidden item enters the mirror pass. */
static int puddle_hidden_cheese(const M11_GameViewState *view,const Dm1ModernScene *scene,
    const M11_Dm1FloorItemHostPresentationReceipt *r,const uint8_t *pixels,
    unsigned w,unsigned h,int transparent,const uint8_t *writers)
{
    unsigned type,subtype;
    if(r->graphicsId!=525 || r->assetWidth!=29 || r->assetHeight!=15 ||
       r->sourceScaleIndex!=2 || r->sourceScaleUnits!=18 || w!=16 || h!=8 ||
       r->destinationX!=212 || r->destinationY!=94 || r->sourceMirrored ||
       !dm1_modern_item_identity(view->world.things,r->sourceThing,525,&type,&subtype) ||
       type!=THING_TYPE_JUNK || subtype!=32)return 0;
    for(int i=0;i<SOURCE_W*SOURCE_H;i++)if(writers[i])return 0;
    unsigned hidden=0,clipped=0;
    for(unsigned row=0;row<h;row++)for(unsigned col=0;col<w;col++){
        if(pixels[row*w+col]==transparent)continue;
        unsigned x=r->destinationX+col,y=r->destinationY-VIEW_Y+row;
        if(x>=SOURCE_W){clipped++;continue;}
        if(scene->sourceSurfaceOwner[y*SOURCE_W+x]!=1)return 0;
        hidden++;
    }
    return hidden==79 && clipped==15;
}

/* ReDMCSB DUNVIEW.C:8521-8533 draws the D2C item (F0115:7368)
 * before the D1C floor ornament (F0108:7926). A single fully visible
 * sprite above G438 stays on the original EPX layer. Require
 * its entire projected bitmap to match the final item writer page,
 * including transparent holes. The reflected room has no primitives. */
static int puddle_distant_item(const M11_GameViewState *view,const Dm1ModernScene *scene,
    const uint8_t *indexed,int fx,int fz,uint8_t *writers)
{
    M11_Dm1FloorItemHostPresentationReceipt r;
    uint8_t pixels[32*32];
    unsigned w,h;
    int transparent;
    if(!progressive_single_item() ||
       !M11_GameView_CopyDm1ModernItemFieldOwners(view,writers,SOURCE_W*SOURCE_H))return 0;
    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
    int x=r.sourceMapX,z=r.sourceMapY;
    if(!r.valid || !r.floorItemLane || !r.sourceThing || r.sourceZone!=2500 ||
       r.sourceMapIndex!=view->world.party.mapIndex || x<0 || z<0 ||
       x>=DM1_MODERN_GRID_SIZE || z>=DM1_MODERN_GRID_SIZE ||
       scene->solid[z][x] || scene->sourceClass[z][x]!=1 ||
       r.destinationX<0 || r.destinationY<VIEW_Y ||
       !M11_GameView_CopyDm1FloorItemProjectedIndexed((M11_GameViewState *)view,
           pixels,sizeof(pixels),&w,&h,&transparent))return 0;
    int dx=x-view->world.party.mapX,dz=z-view->world.party.mapY;
    int forward=dx*fx+dz*fz,side=dz*fx-dx*fz;
    if(r.sourceZoneRow!=dm1_viewport_3d_f0115_c2500_c2900_row(forward,side))return 0;
    if(forward==3 && side==2)
        return puddle_hidden_cheese(view,scene,&r,pixels,w,h,transparent,writers);
    if(side || w>SOURCE_W || h>98 || r.destinationX>SOURCE_W-(int)w ||
       r.destinationY>VIEW_Y+98-(int)h)return 0;
    /* D3C G498 behind a D2C teleporter. It lies in the left front cell,
     * where F0115:4995 does not flip it. Its F0113 phase can change
     * each draw. Neither the field nor the chest enters the mirror. */
    if(forward==3){
        const struct DungeonDatState_Compat *d=view->world.dungeon;
        int map=r.sourceMapIndex;
        unsigned type,subtype;
        if(!d || !d->maps || !d->tiles || map>=d->header.mapCount ||
           !d->tiles[map].squareData ||
           !progressive_visible_field(&d->maps[map],&d->tiles[map],x-fx,z-fz) ||
           r.graphicsId!=498 || r.assetWidth!=47 || r.assetHeight!=27 ||
           r.destinationX!=90 || r.destinationY!=93 || w!=17 || h!=10 ||
           r.sourceScaleIndex!=4 || r.sourceScaleUnits!=12 || r.sourceMirrored ||
           !dm1_modern_item_identity(view->world.things,r.sourceThing,498,&type,&subtype) ||
           type!=THING_TYPE_CONTAINER || subtype!=0)return 0;
    }else if(forward!=2)return 0;
    unsigned visible=0,covered=0;
    for(int i=0;i<SOURCE_W*SOURCE_H;i++){
        unsigned col=i%SOURCE_W-r.destinationX,row=i/SOURCE_W+VIEW_Y-r.destinationY;
        if(col>=w || row>=h || pixels[row*w+col]==transparent){
            if(writers[i])return 0;
            continue;
        }
        if(scene->sourceSurfaceOwner[i])return 0;
        uint8_t actual=indexed[(i/SOURCE_W+VIEW_Y)*320+i%SOURCE_W];
        if(forward==3 && writers[i]>=16){
            if(writers[i]!=actual)return 0;
            covered++;
        }else{
            if(writers[i]!=1 || actual!=(16u|pixels[row*w+col]))return 0;
            visible++;
        }
    }
    return visible && (forward==2 || (covered && visible+covered==159));
}

/* ReDMCSB DUNVIEW.C:916 names floor ornament 8 Puddle. G0191 and
 * F0108:3995-3998 select increment 5 at D1C, hence PC34 G438
 * (DEFS.H:2384). Require all 181 blue samples and 36 bank samples
 * from the current F0108 writer. Never infer water from palette alone. */
void M11_Dm1ModernBindPuddle(const M11_GameViewState *view,Dm1ModernScene *scene,
    const uint8_t *indexed,int map,int live)
{
    if(scene && scene->sourcePuddle){
        scene->sourcePuddle=0;
        memset(scene->planarWater,0,sizeof(scene->planarWater));
    }
    if(!view || !indexed || !scene || !scene->sourceSurfaceOwner ||
       scene->sourceSurfaceOwnerStride!=SOURCE_W || map<0 || map>=32 ||
       map!=view->world.party.mapIndex || !view->ornamentCacheSourceValid[map] ||
       view->assetLoader.cacheUsed>M11_ASSET_CACHE_SLOTS ||
       scene->primitiveCount || M11_GameView_GetDm1CreatureDrawOverflow() ||
       M11_GameView_GetDm1CreatureDrawCount() || M11_GameView_GetDm1ProjectileDrawCount() ||
       !M11_GameView_Dm1ModernEdition(view))return;
    int ordinal=M11_GameView_GetFloorOrnamentOrdinal(view,1,0);
    if(ordinal<1 || ordinal>16 || view->floorOrnamentIndices[map][ordinal-1]!=8)return;
    /* At the Modern FOV a D1C floor texel may project into D2 or D3.
     * Reject a pit or stair anywhere along that ray. A wall clips it. */
    static const int dx[4]={0,1,0,-1},dz[4]={-1,0,1,0};
    int dir=view->world.party.direction&3;
    for(int depth=1;depth<=3;depth++){
        int x=view->world.party.mapX+depth*dx[dir],z=view->world.party.mapY+depth*dz[dir];
        if(x<0 || z<0 || x>=DM1_MODERN_GRID_SIZE || z>=DM1_MODERN_GRID_SIZE)return;
        if(depth>1 && scene->solid[z][x])break;
        if(scene->sourceClass[z][x]!=1)return;
    }
    const M11_AssetSlot *slot=NULL;
    for(int i=0;i<view->assetLoader.cacheUsed;i++){
        const M11_AssetSlot *entry=&view->assetLoader.cache[i];
        if(entry->loaded && entry->graphicIndex==438){slot=entry;break;}
    }
    if(!slot || !slot->pixels || slot->width!=50 || slot->height!=15)return;
    DM1_FloorOrnamentRenderPlanPc34 plan;
    static uint8_t planes[SOURCE_W*SOURCE_H],marks[SOURCE_W*SOURCE_H];
    if(!dm1_v1_floor_ornament_native_plan_pc34(1,0,8,50,15,0,&plan) ||
       plan.blit.graphicIndex!=438 || plan.blit.dstX!=87 || plan.blit.dstY!=98 ||
       !M11_GameView_CopyDm1ModernPlanes(view,planes,marks,sizeof(marks)))return;
    if(M11_GameView_GetDm1FloorItemDrawCount() &&
       !puddle_distant_item(view,scene,indexed,dx[dir],dz[dir],planes))return;
    unsigned blue=0,bank=0;
    for(int y=98;y<113;y++)for(int x=87;x<137;x++){
        int i=y*SOURCE_W+x;
        uint8_t ink=slot->pixels[(y-98)*50+x-87];
        if(ink==10)continue;
        if(scene->sourceSurfaceOwner[i]!=2 || marks[i]!=(16u|ink) ||
           marks[i]!=indexed[(VIEW_Y+y)*320+x])return;
        if(marks[i]==22)bank++;
        else if(marks[i]==30 && x>=DM1_PUDDLE_X)blue++;
        else return;
    }
    if(blue!=181 || bank!=36)return;
    for(int y=98;y<113;y++)for(int x=DM1_PUDDLE_X;x<137;x++)
        scene->planarWater[y-DM1_PUDDLE_Y][x-DM1_PUDDLE_X]=slot->pixels[(y-98)*50+x-87]==14;
    scene->sourcePuddle=1;
    /* The ripple frequencies are integer multiples of 0.1 rad/s. */
    scene->waterTimeSeconds=live?(float)fmod(SDL_GetTicks()*0.001,62.83185307179586):0.0f;
}

/* This is deliberately separate from full scene admission. The source writer
 * page determines which pixels can be relit. All other pixels are copied
 * from the final source frame after postprocessing, in source draw order. */
int M11_Dm1ModernCarvedStoneRequested(void)
{
    const char *stone=getenv("FIRESTAFF_DM1_MODERN_STONE");
    return !stone || strcmp(stone,"0")!=0;
}

/* Party torch color for samples that bypass the scene light. */
static void progressive_torch_tone(uint8_t color[4])
{
    static const unsigned gain[3]={252u,210u,160u}; /* Out of 256. */
    for(int c=0;c<3;c++){
        unsigned value=color[c]*gain[c]>>8;
        color[c]=(uint8_t)(value>255u?255u:value);
    }
}

static unsigned fixture_depth(unsigned graphic)
{
    /* Graphic order in dm1_v1_floor_pit_pc34_compat.h, the ceiling pit
     * routes, the door plans and dm1_v1_stairs_render_pc34_compat.h. */
    if(graphic<=51u)return 3u;
    if(graphic<=53u)return 2u;
    if(graphic<=55u)return 1u;
    if(graphic<=57u)return 0u;
    if(graphic<=65u)return 2u;
    if(graphic<=67u)return 1u;
    if(graphic<=69u)return 0u;
    if(graphic==87u || graphic==91u)return 1u;
    if(graphic==88u || graphic==92u)return 2u;
    if(graphic==89u || graphic==90u)return 3u;
    if(graphic<=92u)return 0u;
    if(graphic<=121u){
        unsigned at=(graphic-108u)%7u;
        return at<2u?3u:at<4u?2u:at<6u?1u:0u;
    }
    return graphic==122u?2u:graphic==125u?0u:1u;
}

/* A door in the lane beside the party, turned towards it and not open. */
static int progressive_side_door(const M11_GameViewState *view,int forward,int side)
{
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    const int map=view->world.party.mapIndex,direction=view->world.party.direction&3;
    const struct DungeonMapDesc_Compat *desc=&view->world.dungeon->maps[map];
    const int x=view->world.party.mapX+forward*dx[direction]+side*dx[(direction+1)&3];
    const int y=view->world.party.mapY+forward*dy[direction]+side*dy[(direction+1)&3];
    if(x<0 || y<0 || x>=desc->width || y>=desc->height)return 0;
    const unsigned square=view->world.dungeon->tiles[map].squareData[x*desc->height+y];
    /* DUNGEON.C F0172 shows a door from its side as a corridor. */
    return (square&DUNGEON_SQUARE_MASK_TYPE)>>5==DUNGEON_ELEMENT_DOOR && (square&7u) &&
        ((square&8u)!=0u)==((direction&1)==0);
}

/* Redraw stairs, floor pits, distant door frames and wooden doors as the
 * materials they show. The PC34 pixels keep the outline and the broad light
 * and dark. Their speckles and grain lines are pixel art and are removed.
 * Returns the number of pixels taken over. */
/* The amalgam is drawn in browns and dark red on black, with a bright red
 * gem. The palette change of the second row turns the gem brown. Pass the
 * parts on instead of the colors: red is a fold between two strands, green
 * the gem, blue its light. Alpha 128 to 255 is the height above the hole, a round section
 * from the distance to the black. The shader reads the relief from it. */
static void progressive_amalgam(const M11_GameViewState *view,uint8_t *paint,uint8_t *bevel)
{
    static uint8_t mask[SOURCE_W*SOURCE_H];
    static float high[SOURCE_W*SOURCE_H];
    unsigned light=0,brown=0;
    if(!M11_GameView_CopyDm1ModernAmalgam(view,mask,sizeof(mask)))return;
    for(int i=0;i<SOURCE_W*SOURCE_H;i++){
        const uint8_t *c=paint+i*4;
        if(!c[3] || bevel[i]<FIXTURE_WALL || bevel[i]>=FIXTURE_ROOM)mask[i]=0;
        /* The gray rim is the broken wall around the hole. */
        if(mask[i] && c[0]>=24u && c[0]<c[2]*2u)mask[i]=2u;
        high[i]=mask[i]==1u && c[0]>=24u?99.0f:0.0f;
        if(mask[i]==1u && c[1]){light+=c[1]>54u;brown+=c[1]<=54u;}
    }
    const int row=light*4u>brown?1:2;
    float gemX=0.0f,gemY=0.0f,gems=0.0f;
    for(int i=0;i<SOURCE_W*SOURCE_H;i++)if(mask[i]==1u &&
        (row==1?paint[i*4]>=200u && paint[i*4+1]<60u:paint[i*4+1]>54u)){
        gemX+=(float)(i%SOURCE_W);gemY+=(float)(i/SOURCE_W);gems+=1.0f;
    }
    if(gems>0.0f){gemX/=gems;gemY/=gems;}
    /* Two passes of a 3-4 chamfer distance, in source pixels. Outside the
     * page the vein goes on. */
    for(int pass=0;pass<2;pass++)for(int n=0;n<SOURCE_W*SOURCE_H;n++){
        const int i=pass?SOURCE_W*SOURCE_H-1-n:n,x=i%SOURCE_W,y=i/SOURCE_W,way=pass?1:-1;
        static const int dx[4]={1,0,-1,1},dy[4]={0,1,1,1};
        for(int k=0;k<4;k++){
            const int px=x+way*dx[k],py=y+way*dy[k];
            if(px<0 || py<0 || px>=SOURCE_W || py>=SOURCE_H)continue;
            const float next=high[py*SOURCE_W+px]+(k==0||k==1?1.0f:1.35f);
            if(next<high[i])high[i]=next;
        }
    }
    for(int i=0;i<SOURCE_W*SOURCE_H;i++){
        uint8_t *c=paint+i*4;
        if(mask[i]!=1u)continue;
        /* Black specks in the gray belong to the wall. */
        int rim=0;
        for(int k=0;k<9 && c[0]<24u;k++){
            const int px=i%SOURCE_W+k%3-1,py=i/SOURCE_W+k/3-1;
            rim|=px>=0 && py>=0 && px<SOURCE_W && py<SOURCE_H && mask[py*SOURCE_W+px]==2u;
        }
        if(rim)continue;
        const int fold=c[0]>=24u && c[0]<200u && c[1]*5u<c[0];
        const int gem=row==1?c[0]>=200u:c[1]>54u;
        float rest=1.0f-high[i]/6.0f;
        if(rest<0.0f)rest=0.0f;
        rest=sqrtf(1.0f-rest*rest);
        if(fold)rest*=0.72f;
        if(gem)rest=1.0f;
        /* Blue is the light of the gem on the metal around it. */
        const float ox=(float)(i%SOURCE_W)-gemX,oy=(float)(i/SOURCE_W)-gemY;
        const float halo=gems>0.0f?expf(-(ox*ox+oy*oy)/(gems*2.2f)):0.0f;
        c[0]=fold?255u:0u;c[1]=gem?255u:0u;c[2]=(uint8_t)(255.0f*halo);
        c[3]=(uint8_t)(128.0f+127.0f*rest);
        bevel[i]=FIXTURE_AMALGAM;
    }
}

/* Mark the crossed beams of every door that faces the party. */
static int progressive_door_beams(const M11_GameViewState *view,uint8_t *beam)
{
    /* F0111 and its zones: the doorway, and the step of a closed door in it. */
    static const struct { signed char forward,side; short x,y; signed char dx,dy; } place[]={
        {3,-2,-35,28,0,0},{3,2,210,28,0,0},{3,-1,30,29,-1,0},{3,1,150,29,1,0},{3,0,90,29,0,1},
        {2,-1,-4,24,0,0},{2,1,164,23,0,0},{2,0,80,24,0,0},
        {1,-1,-64,17,0,1},{1,1,192,17,0,1},{1,0,64,15,0,1}};
    /* The smaller pictures hold the beams a little higher than the scale says. */
    static const struct { short width,height,part[3]; float first,step; } size[3]={
        {96,88,{22,44,66},2.5f,1.0f},{64,61,{16,31,46},2.66f,1.52f},{44,38,{10,20,30},5.5f,2.15f}};
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    const int direction=view->world.party.direction&3;
    int found=0;
    memset(beam,0,SOURCE_W*SOURCE_H);
    for(unsigned k=0;k<sizeof(place)/sizeof(place[0]);k++){
        if(!progressive_side_door(view,place[k].forward,place[k].side))continue;
        const unsigned key=M11_GameView_DrawDm1ModernDoorPanel(view,place[k].forward,
            place[k].side,NULL,NULL);
        const unsigned state=key>>16&15u,depth=(unsigned)place[k].forward-1u;
        if((key&255u)!=1u+DM1_MODERN_DOOR_BEAMS || !state)continue;
        /* A door that opens to the sides keeps its old look on the way. */
        const int shut=state>3u;
        if(!shut && !lateral_door_vertical(view,
            view->world.party.mapX+place[k].forward*dx[direction]+place[k].side*dx[(direction+1)&3],
            view->world.party.mapY+place[k].forward*dy[direction]+place[k].side*dy[(direction+1)&3]))
            continue;
        const int height=size[depth].height;
        const int left=place[k].x+(shut?place[k].dx:0);
        const int top=place[k].y+(shut?place[k].dy:size[depth].part[state-1u]-height+1);
        for(int row=0;row<height;row++)for(int x=0;x<size[depth].width;x++){
            const int px=left+x,py=top+row;
            if(px<0 || py<0 || px>=SOURCE_W || py>=SOURCE_H)continue;
            const unsigned kind=dm1_modern_door_beam((x+0.5f)*96.0f/size[depth].width,
                size[depth].first+row*size[depth].step);
            beam[py*SOURCE_W+px]=(uint8_t)kind;
            found|=kind!=0u;
        }
    }
    return found;
}

/* The locks of wooden doors (G0103 and the like) hold red stones, which share
 * their hue with the wood. Pure red with a light or yellow fitting on both
 * sides is a stone. The red edges of crossed beams have wood beside them. The
 * stones of the gold door (G0693 set 1) are half brown: give that part 2 in
 * stone, and red 1. */
static void progressive_door_stones(const uint8_t *indexed,const uint8_t (*pigment)[3],
    const uint8_t *door,uint8_t *kind,uint8_t *stone)
{
    memset(stone,0,SOURCE_W*SOURCE_H);
    for(int y=0;y<SOURCE_H;y++)for(int x=0;x<SOURCE_W;x++){
        const int i=y*SOURCE_W+x;
        const uint8_t *c=pigment[16u|(indexed[(y+VIEW_Y)*320+x]&15u)];
        int held=0;
        if(!door[i] || kind[i]!=2u || c[0]<40u || c[1]>8u || c[2]>8u)continue;
        for(int way=-1;way<=1;way+=2)for(int step=1;step<=8;step++){
            const int at=x+way*step;
            if(at<0 || at>=SOURCE_W || !door[y*SOURCE_W+at])break;
            const uint8_t *by=pigment[16u|(indexed[(y+VIEW_Y)*320+at]&15u)];
            if(kind[y*SOURCE_W+at]==1u || kind[y*SOURCE_W+at]==3u ||
               (by[0]>=40u && by[1]>=40u)){held++;break;}
        }
        stone[i]=held==2;
    }
    /* Two squares away they are all brown. Gold on four sides and a blue stone
     * close by tell them from the gaps in the ornaments above. */
    for(int y=5;y+5<SOURCE_H;y++)for(int x=5;x+5<SOURCE_W;x++){
        static const int step[4]={-1,1,-SOURCE_W,SOURCE_W};
        const int i=y*SOURCE_W+x;
        int held=0,blue=0;
        if(stone[i] || !door[i] || (kind[i]!=2u && kind[i]!=4u))continue;
        for(int k=0;k<4;k++)for(int n=1;n<=5;n++){
            const int at=i+step[k]*n;
            const uint8_t *by=pigment[16u|(indexed[(at/SOURCE_W+VIEW_Y)*320+at%SOURCE_W]&15u)];
            if(by[0]>=40u && by[1]>=40u){held++;break;}
        }
        for(int dy=-5;held==4 && dy<=5;dy++)for(int dx=-5;dx<=5;dx++){
            const uint8_t *by=pigment[16u|(indexed[(y+dy+VIEW_Y)*320+x+dx]&15u)];
            blue|=door[i+dy*SOURCE_W+dx] && by[2]>=40u && by[0]<8u;
        }
        if(blue)stone[i]=2u;
    }
    for(int turn=0;turn<8;turn++)for(int y=1;y+1<SOURCE_H;y++)for(int x=1;x+1<SOURCE_W;x++){
        const int i=y*SOURCE_W+x;
        int held=0;
        if(stone[i] || !door[i] || (kind[i]!=2u && kind[i]!=4u) ||
           (!stone[i-1] && !stone[i+1] && !stone[i-SOURCE_W] && !stone[i+SOURCE_W]))continue;
        for(int way=-1;way<=1;way+=2)for(int step=1;step<=8 && x+way*step>=0 && x+way*step<SOURCE_W;step++){
            const uint8_t *by=pigment[16u|(indexed[(y+VIEW_Y)*320+x+way*step]&15u)];
            if(by[0]>=40u && by[1]>=40u && by[2]<8u){held++;break;}
        }
        if(held==2)stone[i]=2u;
    }
    for(int i=0;i<SOURCE_W*SOURCE_H;i++)if(stone[i])kind[i]=3u;
}

static int progressive_fixture_paint(const M11_GameViewState *view,const uint8_t *indexed,
    const uint8_t (*pigment)[3],const uint8_t *owner,const uint8_t *frame,int doorRow,
    const uint8_t *rooms,const uint8_t *gone,uint8_t *paint,uint8_t *bevel,uint8_t *glow)
{
    static uint8_t graphic[SOURCE_W*SOURCE_H],door[SOURCE_W*SOURCE_H];
    static uint8_t kind[SOURCE_W*SOURCE_H],light[SOURCE_W*SOURCE_H];
    unsigned total[256]={0},count[256]={0};
    int taken=0;
    if(!M11_GameView_CopyDm1ModernProgressiveFixtures(view,graphic,sizeof(graphic)))return 0;
    if(!M11_GameView_CopyDm1ModernProgressiveDoorOwners(view,door,sizeof(door)))
        memset(door,0,sizeof(door));
    /* A door has the depth of the frame beside it. G247 is the D2 set. */
    unsigned doorDepth[SOURCE_W];
    for(int x=0;x<SOURCE_W;x++){
        doorDepth[x]=0;
        /* The doors at D1L, D1R, D2L and D2R show no posts, only a lintel
         * above the rows that are searched here. Use their panel zones. */
        const int side=x<SOURCE_W/2?-1:1,edge=side<0?x:SOURCE_W-1-x;
        if(edge<32 && progressive_side_door(view,1,side))doorDepth[x]=1u;
        else if(edge<60 && progressive_side_door(view,2,side))doorDepth[x]=2u;
        for(int step=0;step<SOURCE_W && !doorDepth[x];step++)for(int way=-1;way<=1;way+=2){
            int at=x+way*step;
            if(at<0 || at>=SOURCE_W)continue;
            for(int y=30;y<100 && !doorDepth[x];y+=3){
                unsigned g=graphic[y*SOURCE_W+at];
                if(g>=87u && g<=92u)doorDepth[x]=fixture_depth(g);
            }
        }
        /* The frame of a D1 door has its own path. G0693 spans 96 pixels. */
        if(doorRow==1 && x>=60 && x<164)doorDepth[x]=1u;
        if(!doorDepth[x])doorDepth[x]=3u;
    }
    /* The button itself must stay easy to see. Keep its colored part with
     * a margin, and give the rest of its rectangle back to the frame. */
    static uint8_t button[SOURCE_W*SOURCE_H];
    memset(button,0,sizeof(button));
    for(int y=0;y<SOURCE_H;y++)for(int x=0;x<SOURCE_W;x++)if(graphic[y*SOURCE_W+x]==255u){
        const uint8_t *c=pigment[16u|(indexed[(y+VIEW_Y)*320+x]&15u)];
        unsigned high=c[0]>c[1]?c[0]:c[1],low=c[0]<c[1]?c[0]:c[1];
        if(c[2]>high)high=c[2];
        if(c[2]<low)low=c[2];
        if(high-low<=high/5u)continue;
        /* The hole goes all around. A light rim outside it is the stone of the frame. */
        for(int py=y-2;py<=y+2;py++)for(int px=x-2;px<=x+2;px++)
            if(px>=0 && py>=0 && px<SOURCE_W && py<SOURCE_H && graphic[py*SOURCE_W+px]==255u){
                const uint8_t *by=pigment[16u|(indexed[(py+VIEW_Y)*320+px]&15u)];
                if((abs(px-x)<2 && abs(py-y)<2) || (by[0]<20u && by[1]<20u && by[2]<20u))button[py*SOURCE_W+px]=1u;
            }
    }
    for(int y=0;y<SOURCE_H;y++)for(int x=0;x<SOURCE_W;x++)if(graphic[y*SOURCE_W+x]==255u && !button[y*SOURCE_W+x]){
        unsigned found=0;
        for(int step=1;step<20 && !found;step++)
            for(int side=-1;side<=1;side+=2){
                int at=x+side*step;
                if(at<0 || at>=SOURCE_W)continue;
                unsigned g=graphic[y*SOURCE_W+at];
                if(g>=87u && g<=90u)found=g;
            }
        graphic[y*SOURCE_W+x]=(uint8_t)found;
    }
    /* First pass: hue. 1 neutral, 2 wood, 3 other color, 4 black. */
    for(int i=0;i<SOURCE_W*SOURCE_H;i++){
        kind[i]=0;
        if(owner[i] || frame[i] || (!graphic[i] && !door[i]))continue;
        const uint8_t *c=pigment[16u|(indexed[(i/SOURCE_W+VIEW_Y)*320+i%SOURCE_W]&15u)];
        unsigned high=c[0]>c[1]?c[0]:c[1],low=c[0]<c[1]?c[0]:c[1];
        if(c[2]>high)high=c[2];
        if(c[2]<low)low=c[2];
        light[i]=(uint8_t)((54u*c[0]+183u*c[1]+19u*c[2])>>8);
        kind[i]=high<6u?4u:high-low<=high/5u?1u:c[0]*2u>=c[1]*3u && c[0]*2u>=c[2]*3u?2u:3u;
    }
    /* A door that shows little wood is a grate or a metal door. */
    unsigned wooden=0,doors=0,vivid=0,tone=0;
    for(int i=0;i<SOURCE_W*SOURCE_H;i++)if(door[i] && kind[i]){
        const uint8_t *c=pigment[16u|(indexed[(i/SOURCE_W+VIEW_Y)*320+i%SOURCE_W]&15u)];
        doors++;wooden+=kind[i]==2u;tone+=light[i];
        /* G0693 set 3 is drawn in the bright yellow and cyan only. */
        vivid+=kind[i]!=4u && (c[0]>=48u || c[1]>=30u) && kind[i]!=1u;
    }
    /* Percent that brings the mean of a metal door to 24 of 63. */
    unsigned iron=tone?2400u*doors/tone:100u;
    if(iron<100u)iron=100u;
    if(iron>400u)iron=400u;
    int energy=doors && vivid*2u>doors;
    int woodDoor=doors && !energy && wooden*4u>doors;
    static uint8_t stone[SOURCE_W*SOURCE_H];
    memset(stone,0,sizeof(stone));
    /* G0693's wooden panel draws its grain and the shade of its boards in the
     * same dark gray as iron. Only dark gray between light gray belongs to a
     * fitting, such as a lock or a barred window. Around it, it is a shadow. */
    if(woodDoor){
        static uint8_t timber[SOURCE_W*SOURCE_H];
        memset(timber,0,sizeof(timber));
        for(int y=0;y<SOURCE_H;y++)for(int x=0;x<SOURCE_W;x++){
            const int i=y*SOURCE_W+x;
            unsigned sides=0;
            if(!door[i] || (kind[i]!=1u && kind[i]!=4u) || light[i]>=23u)continue;
            for(int way=0;way<4;way++)for(int step=1;step<=2;step++){
                const int px=x+(way==0?-step:way==1?step:0),py=y+(way==2?-step:way==3?step:0);
                const int at=py*SOURCE_W+px;
                if(px<0 || py<0 || px>=SOURCE_W || py>=SOURCE_H)break;
                /* A hole lies between the bars of a window. */
                if(!door[at] || kind[at]==3u || (kind[at]==1u && light[at]>=23u)){sides|=1u<<way;break;}
            }
            timber[i]=(sides&3u)!=3u && (sides&12u)!=12u;
        }
        for(int i=0;i<SOURCE_W*SOURCE_H;i++)if(timber[i])kind[i]=2u;
        progressive_door_stones(indexed,pigment,door,kind,stone);
    }
    for(int y=0;y<SOURCE_H;y++)for(int x=0;x<SOURCE_W;x++){
        int i=y*SOURCE_W+x;
        unsigned g=graphic[i],material=FIXTURE_STONE,depth,value;
        if(!kind[i])continue;
        /* The strokes of an energy door also show through the clear corners
         * of its button. They are its only bright yellow or cyan. */
        if(energy && g==255u && !door[i]){
            const uint8_t *c=pigment[16u|(indexed[(y+VIEW_Y)*320+x]&15u)];
            const unsigned other=c[0]>c[2]?c[0]:c[2],least=c[0]<c[2]?c[0]:c[2];
            if(c[1]>=30u && other>=30u && least*4u<other){glow[i]=1u;continue;}
        }
        if(door[i] && !woodDoor){
            /* Grates and iron doors. The strokes of the energy door are
             * light, drawn after the scene. */
            const uint8_t *c=pigment[16u|(indexed[(y+VIEW_Y)*320+x]&15u)];
            if(energy){glow[i]=kind[i]!=4u;continue;}
            /* The dark copies for distance would add to the torch falloff. */
            for(int k=0;k<3;k++){
                unsigned v=(c[k]*255u+31u)/63u;
                v=v*iron/100u;
                paint[i*4+k]=(uint8_t)(v>255u?255u:v);
            }
            paint[i*4+3]=255u;
            bevel[i]=(uint8_t)(FIXTURE_METAL+doorDepth[x]);
            taken++;continue;
        }
        /* A button is bronze in a dark hole. */
        if(g==255u && !door[i]){
            static const uint8_t bronze[3]={210u,112u,16u};
            const int dark=kind[i]==1u || kind[i]==4u;
            /* The shader lifts distant wall pictures, which are painted darker. */
            const unsigned lift=doorRow>2?40u:doorRow==2?50u:100u;
            for(int k=0;k<3;k++)paint[i*4+k]=dark?0u:(uint8_t)(bronze[k]*lift/100u);
            paint[i*4+3]=255u;
            bevel[i]=FIXTURE_WALL;taken++;continue;
        }
        /* The shader builds stairs, and the rails around the party. */
        if(rooms && !door[i] && g>=108u && g<=125u){
            memset(paint+i*4,0,3u);paint[i*4+3]=255u;
            bevel[i]=FIXTURE_ROOM;taken++;continue;
        }
        /* Invisible pits (G058..G063) keep the hint that PC34 draws. */
        if(g>=58u && g<=63u)continue;
        depth=door[i]?doorDepth[x]:fixture_depth(g);
        if(g>=49u && g<=57u && !door[i]){
            memset(paint+i*4,0,3u);paint[i*4+3]=255u;
            bevel[i]=FIXTURE_PIT;taken++;continue;
        }
        if(g>=64u && g<=69u && !door[i]){
            memset(paint+i*4,0,3u);paint[i*4+3]=255u;
            bevel[i]=FIXTURE_ROOF_PIT;taken++;continue;
        }
        /* Black belongs to the material around it. */
        unsigned hue=kind[i];
        if(hue==4u){
            unsigned near[4]={0};
            for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++){
                int px=x+dx,py=y+dy;
                if(px<0 || py<0 || px>=SOURCE_W || py>=SOURCE_H)continue;
                int at=py*SOURCE_W+px;
                if(kind[at] && kind[at]<4u && !door[at]==!door[i])near[kind[at]]++;
            }
            hue=near[2]>near[1] && near[2]>=near[3]?2u:near[3]>near[1]?3u:door[i] && !near[1]?2u:1u;
        }
        if(hue==2u)material=FIXTURE_WOOD;
        else if(hue==3u || door[i])material=FIXTURE_METAL;
        if(material==FIXTURE_METAL){
            const uint8_t *c=pigment[16u|(indexed[(y+VIEW_Y)*320+x]&15u)];
            /* White beside the yellow of a door fitting is the shine of its
             * gold. The shader gives gold a shine of its own. */
            if(door[i] && kind[i]==1u && light[i]>=56u){
                const uint8_t *gold=NULL;
                unsigned yellow=0;
                for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++){
                    const int px=x+dx,py=y+dy;
                    if(px<0 || py<0 || px>=SOURCE_W || py>=SOURCE_H || !door[py*SOURCE_W+px])continue;
                    const uint8_t *by=pigment[16u|(indexed[(py+VIEW_Y)*320+px]&15u)];
                    if(by[0]>=40u && by[1]*3u>=by[0]*2u && by[2]*3u<by[0]){gold=by;yellow++;}
                }
                if(yellow>=3u)c=gold;
            }
            for(int k=0;k<3;k++)paint[i*4+k]=(uint8_t)((c[k]*255u+31u)/63u);
            if(stone[i]==2u){paint[i*4]=170u;paint[i*4+1]=paint[i*4+2]=0u;}
        }else{
            unsigned sum=0,n=0;
            if(door[i]){
                /* The shader turns the grain lines into smooth curves. */
                sum=light[i];n=1;
            }else{
                /* Treads and joints run along the rows. A mean along the
                 * row removes the speckles and keeps every step. */
                int reach=material==FIXTURE_WOOD?1:depth<=1u?7:depth==2u?5:3;
                for(int side=-1;side<=1;side+=2)for(int step=side<0?0:1;step<=reach;step++){
                    int px=x+side*step;
                    if(px<0 || px>=SOURCE_W || graphic[y*SOURCE_W+px]!=g ||
                       !kind[y*SOURCE_W+px] || (kind[y*SOURCE_W+px]==2u)!=(material==FIXTURE_WOOD) )break;
                    sum+=light[y*SOURCE_W+px];n++;
                }
            }
            value=((n?sum/n:light[i])*255u+31u)/63u;
            memset(paint+i*4,(int)value,3u);
            /* Rows 0..255 of the totals: a graphic as stone, or as wood. */
            unsigned group=door[i]?0u:material==FIXTURE_WOOD?g+128u:g;
            total[group]+=value;count[group]++;
        }
        paint[i*4+3]=255u;
        bevel[i]=(uint8_t)(material+depth);
        taken++;
    }
    /* Wall fittings and floor plates keep their colors. The shader gives
     * them a smooth outline, relief from light and dark, and torchlight. */
    static uint8_t art[SOURCE_W*SOURCE_H*4],planes[SOURCE_W*SOURCE_H*4*8],marks[SOURCE_W*SOURCE_H];
    unsigned opaque=0;
    if(!M11_GameView_CopyDm1ModernWallOrnamentsRgba(view,art,sizeof(art),&opaque) || !opaque)
        memset(art,0,sizeof(art));
    /* The joints of fittings that are drawn elsewhere are not painted here. */
    for(int i=0;i<SOURCE_W*SOURCE_H;i++)if(gone[i])memset(art+i*4,0,4u);
    if(!M11_GameView_CopyDm1ModernPlanes(view,planes,marks,sizeof(marks)))memset(marks,0,sizeof(marks));
    static uint8_t cover[SOURCE_W*SOURCE_H],closed[SOURCE_W*SOURCE_H];
    dm1_modern_close_joint(art,closed);
    dm1_modern_joint_covers(art,cover);
    for(int i=0;i<SOURCE_W*SOURCE_H;i++){
        unsigned color=indexed[(i/SOURCE_W+VIEW_Y)*320+i%SOURCE_W];
        int wall=art[i*4+3] && (!owner[i] || (closed[i] && owner[i]==1u)),plate=marks[i] && marks[i]==color;
        if(paint[i*4+3] || frame[i] || (!wall && !plate))continue;
        const uint8_t *c=pigment[16u|(color&15u)];
        if(wall && rooms && (cover[i] || (rooms[i%SOURCE_W] && rooms[i%SOURCE_W]<4u))){
            memset(paint+i*4,0,3u);paint[i*4+3]=255u;
            bevel[i]=FIXTURE_ROOM;taken++;continue;
        }
        for(int k=0;k<3;k++)paint[i*4+k]=wall && closed[i]?art[i*4+k]:(uint8_t)((c[k]*255u+31u)/63u);
        paint[i*4+3]=255u;
        bevel[i]=(uint8_t)(!wall?FIXTURE_FLOOR:view->world.party.mapIndex?FIXTURE_WALL:FIXTURE_MIRROR);
        taken++;
    }
    /* The frame graphics leave out single pixels at their corners. */
    for(int y=1;y+1<SOURCE_H;y++)for(int x=1;x+1<SOURCE_W;x++){
        static const int step[4]={-1,1,-SOURCE_W,SOURCE_W};
        const int i=y*SOURCE_W+x;
        int k=0;
        if(paint[i*4+3])continue;
        for(;k<4;k++){
            const int at=i+step[k];
            if(!paint[at*4+3] || bevel[at]>=FIXTURE_WOOD)break;
        }
        if(k<4)continue;
        memcpy(paint+i*4,paint+(i-1)*4,4u);
        bevel[i]=bevel[i-1];taken++;
    }
    progressive_amalgam(view,paint,bevel);
    /* The distant graphics are painted darker. The torch falls off by
     * itself, so give every fixture the same middle tone. */
    for(int i=0;i<SOURCE_W*SOURCE_H;i++){
        if(!paint[i*4+3] || bevel[i]<FIXTURE_STONE || bevel[i]>=FIXTURE_METAL)continue;
        unsigned g=graphic[i],group=door[i]?0u:bevel[i]>=FIXTURE_WOOD?g+128u:g;
        if(!count[group])continue;
        unsigned mean=total[group]/count[group];
        if(mean<8u)mean=8u;
        unsigned value=paint[i*4]*105u/mean;
        /* Stairs lead into the dark. */
        if(g>=108u && !door[i] && bevel[i]<FIXTURE_WOOD)value=value*(value+60u)/165u;
        memset(paint+i*4,(int)(value>255u?255u:value),3u);
    }
    /* The shader knows a beam by its lack of green. Blue gives its direction. */
    static uint8_t beam[SOURCE_W*SOURCE_H];
    if(woodDoor && progressive_door_beams(view,beam))
        for(int i=0;i<SOURCE_W*SOURCE_H;i++)if(beam[i] && door[i] && paint[i*4+3] &&
           bevel[i]>=FIXTURE_WOOD && bevel[i]<FIXTURE_METAL){
            uint8_t *c=paint+i*4;
            if(c[0]<24u)continue;
            c[1]=0u;c[2]=(uint8_t)(c[0]*(beam[i]-1u)/2u);
        }
    return taken;
}


static int progressive_compose(const M11_GameViewState *view,
    const uint8_t *indexed,uint8_t *rgba,size_t capacity,int scale,int sceneScale,uint64_t *drawMask,
    uint64_t *itemMask,int *panelBound,int live)
{
    if(scale!=4 && scale!=6 && scale!=8 && scale!=10 && scale!=12)return 0;
    /* FSR 1 may start from a smaller scene than nearest expansion. */
    const int fsr=live && sceneScale<scale &&
        M11_Render_GetScaleFilter()==M11_SCALE_FILTER_FSR && dm1_modern_backend_can_upscale();
    if(sceneScale!=scale && (sceneScale<(fsr?4:6) || sceneScale>scale || sceneScale%2 ||
       !dm1_modern_backend_can_render_present_only()))return 0;
    if(!view || !indexed || !rgba || !view->world.dungeon ||
       !view->world.dungeon->loaded ||
       view->presentationMode!=M12_PRESENTATION_V22_MODERN ||
       strcmp(view->sourceId,"dm1"))return 0;
    if(scale>4 &&
       (!dm1_modern_gpu_requested(view->presentationMode,
            getenv("FIRESTAFF_DM1_MODERN_3D"),getenv("FIRESTAFF_DM1_MODERN_GPU")) ||
        (!dm1_modern_backend_can_render_materials() &&
         !dm1_modern_backend_can_render_present_only()) ||
        !dm1_modern_backend_can_present()))
        return 0;
    const int SCALE=scale,W=SOURCE_W*scale,H=SOURCE_H*scale;
    const int OUT_W=320*scale,OUT_H=200*scale;
    const size_t pixels=(size_t)W*H;
    static float *storage,*scratch;
    static uint16_t *ids;
    static uint8_t *viewport,*doorViewport;
    static size_t storageCapacity,scratchCapacity,idCapacity,viewportCapacity,doorCapacity;
    static uint8_t owner[SOURCE_W*SOURCE_H], luminance[SOURCE_W*SOURCE_H];
    static uint8_t sourceEpx[SOURCE_W*SOURCE_H*4];
    static uint8_t creatureWriters[SOURCE_W*SOURCE_H], creatureBound[M11_DM1_CREATURE_DRAW_MAX];
    static uint8_t itemWriters[SOURCE_W*SOURCE_H], itemBound[64];
    static uint8_t doorWriters[SOURCE_W*SOURCE_H];
    if(drawMask)*drawMask=0;
    if(itemMask)*itemMask=0;
    if(panelBound)*panelBound=0;
    if(capacity<(size_t)OUT_W*OUT_H*4u)return 0;
    static Dm1ModernScene scene;
    Dm1ModernFrame frame={W,H,NULL,NULL,NULL,NULL,NULL};
    static uint8_t restored[320*200];
    static InventoryModel cursorCopy;
    const InventoryModel *cursorModel=NULL;
    int cursorLeft=0,cursorTop=0,cursorWidth=0,cursorHeight=0;
    unsigned cursorType=0,cursorSubtype=0;
    GemGlints glintData;
    const GemGlints *glints=NULL;
    int carried=dm1_modern_scene_requested(view->presentationMode,getenv("FIRESTAFF_DM1_MODERN_3D")) &&
       M11_GameView_Dm1ModernLeaderCursorFrame(view,indexed,restored,
           &cursorLeft,&cursorTop,&cursorWidth,&cursorHeight,&cursorType,&cursorSubtype);
    if(carried){
        const DM1ModernItemImport *asset=cursorType==THING_TYPE_WEAPON||
            m11_modern_item_picture(M11_GameView_Dm1ModernLeaderCursorObject(view))?NULL:
            dm1_modern_item_import_checked(cursorType,cursorSubtype);
        if(cursorType==THING_TYPE_JUNK&&cursorSubtype>=26&&cursorSubtype<=28){
            if(gem_cursor_glints(view,cursorSubtype,cursorWidth,cursorHeight,&glintData))
                glints=&glintData;
            else asset=NULL;
        }
        unsigned direction=cursorType==THING_TYPE_JUNK&&cursorSubtype==0u?
            (unsigned)view->world.party.direction&3u:0u;
        if(asset&&cursorCopy.asset==asset&&cursorCopy.compassDirection==direction){
            cursorModel=&cursorCopy;indexed=restored;
        }else if(asset){
            const size_t iconPixels=448u*272u;
            if(progressive_cpu_frame(&frame,&storage,&storageCapacity,iconPixels)){
                uint16_t *nextIds=progressive_reserve(ids,&idCapacity,iconPixels,sizeof(*ids));
                uint8_t *nextViewport=progressive_reserve(viewport,&viewportCapacity,iconPixels,4u);
                if(nextIds)ids=nextIds;
                if(nextViewport)viewport=nextViewport;
                if(nextIds&&nextViewport){
                    const InventoryModel *model=inventory_model(cursorType,cursorSubtype,
                        (unsigned)view->world.party.direction&3u,&scene,storage,ids,viewport);
                    if(model){cursorCopy=*model;cursorModel=&cursorCopy;indexed=restored;}
                }
            }
        }
        const uint8_t *icon=cursorModel?NULL:M11_GameView_Dm1ModernLeaderCursorIcon(view);
        uint8_t colors[256][3];
        if(icon&&M11_Render_CopyIndexedPaletteRgb8(colors)){
            /* The lit icon is the full box, including the glints of a gem. */
            cursorModel=lit_icon(M11_GameView_Dm1ModernLeaderCursorObject(view),icon,(const uint8_t (*)[3])colors);
            if(cursorModel){
                glints=NULL;indexed=restored;
                cursorLeft=view->pointerX-8;cursorTop=view->pointerY-8;
                cursorWidth=cursorHeight=16;
            }
        }
    }
    if(view->inventoryPanelActive){
        if(live)M11_Dm1ModernProgressiveResetTemporal();
        const size_t iconPixels=448u*272u;
        if(!dm1_modern_scene_requested(view->presentationMode,
               getenv("FIRESTAFF_DM1_MODERN_3D")) ||
           !progressive_cpu_frame(&frame,&storage,&storageCapacity,iconPixels))
            return 0;
        uint16_t *nextIds=progressive_reserve(ids,&idCapacity,iconPixels,sizeof(*ids));
        if(!nextIds)return 0;
        ids=nextIds;
        uint8_t *nextViewport=progressive_reserve(viewport,&viewportCapacity,iconPixels,4u);
        if(!nextViewport)return 0;
        viewport=nextViewport;
        int ok=progressive_inventory(view,indexed,rgba,scale,&scene,storage,ids,viewport);
        /* A pack containing only the leader-hand object still needs the
         * native HUD under its rendered cursor. */
        if(!ok&&cursorModel)ok=M11_Dm1ModernDrawHud(indexed,rgba,scale,0);
        if(ok)M11_Dm1ModernInvalidateFullTemporal();
        if(ok&&cursorModel)progressive_cursor(cursorModel,rgba,scale,
            cursorLeft,cursorTop,cursorWidth,cursorHeight,glints);
        return ok;
    }
    Dm1ModernPostFx fx = {0.12f,1.0f,0.20f,0.15f,0,0.0f,0.0f,1,NULL,0.0f,0.0f,NULL};
    int hdrOutput=live && M11_Render_Dm1HDRAvailable();
    if(hdrOutput){
        fx.hdrOutput=M11_Render_AcquireDm1HDRPlane(scale,sceneScale);
        if(!fx.hdrOutput && scale>4)return 0;
    }
    if(live)fx.motionBlurStrength=dm1_modern_motion_blur_strength(
        getenv("FIRESTAFF_DM1_MODERN_MOTION_BLUR"));
    uint64_t poseKeys[DM1_MODERN_PRIMITIVE_CAPACITY]={0};
    /* Absolute material probes use the original fixed atrium. Keep the
     * two irradiance caches and GPU revisions distinct across test draws.
     * Ordinary composition, including the "0" room-light override, uses
     * the cellar. Only "1" or the ordinary default enables F0337. */
    const char *roomLight=getenv("FIRESTAFF_DM1_MODERN_SOURCE_ROOM_LIGHT");
    int reference=roomLight && !strcmp(roomLight,"test-atrium");
    uint64_t materialRevision=reference?2u:1u;
    static struct Lighting {
        float pixels[DM1_MODERN_ATRIUM_FLOATS];
        Dm1ModernEnvironment environment;
        Dm1ModernSpecularEnvironment specular;
        int attempted,ready,specularReady;
    } lights[2];
    struct Lighting *light=&lights[reference];
    Dm1ModernCamera camera = {0};
    uint8_t palette[256][3];
    const struct DungeonDatState_Compat *dungeon;
    const struct DungeonMapDesc_Compat *map;
    const struct DungeonMapTiles_Compat *tiles;
    int mapIndex, direction, gpuPresented=0;
    dungeon=view->world.dungeon;
    if (!dungeon->maps || !dungeon->tiles ||
        !M11_GameView_CopyDm1ModernProgressiveOwnership(view,owner,sizeof(owner)) ||
        !M11_Render_CopyIndexedPaletteRgb8(palette))
        return 0;
    mapIndex=view->world.party.mapIndex;
    if(mapIndex<0 || mapIndex>=dungeon->header.mapCount) return 0;
    map=&dungeon->maps[mapIndex]; tiles=&dungeon->tiles[mapIndex];
    if(!tiles->squareData || map->width<1 || map->height<1 ||
       map->width>DM1_MODERN_GRID_SIZE || map->height>DM1_MODERN_GRID_SIZE ||
       view->world.party.mapX<0 || view->world.party.mapX>=map->width ||
       view->world.party.mapY<0 || view->world.party.mapY>=map->height) return 0;
    dm1_modern_scene_init(&scene);
    scene.sourceSmoothSurfaces=1;
    scene.carvedStone=live && M11_Dm1ModernCarvedStoneRequested();
    scene.primitiveContactShadowStrength=0.6f;
    scene.creatureMeshDetailStrength=0.8f;
    if(!light->attempted){
        light->attempted=1;
        light->ready=(reference?dm1_modern_hdri_make_atrium:dm1_modern_hdri_make_cellar)(
            light->pixels,DM1_MODERN_ATRIUM_FLOATS,&light->environment);
        if(light->ready)
            light->specularReady=dm1_modern_specular_environment_build(
                &light->specular,&light->environment,scene.environmentColor);
    }
    if(light->ready){
        scene.environment=light->environment;
        if(light->specularReady)scene.specularEnvironment=&light->specular;
    }
    for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++){
        int solid=1; unsigned kind=0;
        if(x<map->width && z<map->height){
            unsigned square=tiles->squareData[x*map->height+z];
            unsigned element=(square&DUNGEON_SQUARE_MASK_TYPE)>>5;
            kind=element==DUNGEON_ELEMENT_PIT?((square&8u)?2u:1u):
                 element==DUNGEON_ELEMENT_STAIRS?3u:
                 element==DUNGEON_ELEMENT_DOOR?(((square&7u)==0u||(square&7u)==5u)?1u:4u):
                 (element==DUNGEON_ELEMENT_CORRIDOR||element==DUNGEON_ELEMENT_TELEPORTER||
                  /* DUNGEON.C F0172:2651-2664 turns an open fake wall into a corridor. */
                  (element==DUNGEON_ELEMENT_FAKEWALL && (square&4u)))?1u:0u;
            solid=kind==0u || kind==4u;
        }
        if(!dm1_modern_scene_set_cell(&scene,x,z,solid,kind==4u?3u:0u)) return 0;
        scene.sourceClass[z][x]=(uint8_t)kind;
        if(kind==4u){
            Dm1ModernSourceDoor door={0};
            door.present=1u;door.rawSquare=tiles->squareData[x*map->height+z];
            if(!dm1_modern_scene_set_source_door(&scene,x,z,&door))return 0;
        }
    }
    direction=view->world.party.direction&3;
    camera.x=view->world.party.mapX+0.5f;
    camera.z=view->world.party.mapY+0.5f;
    camera.yawRadians=(direction-1)*1.570796327f;
    camera.fieldOfViewRadians=1.10f;
    camera.previousX=camera.x; camera.previousZ=camera.z;
    camera.previousYawRadians=camera.yawRadians;
    if(dm1_modern_source_feature_requested(view->presentationMode,
            getenv("FIRESTAFF_DM1_MODERN_SOURCE_LOCAL_LIGHT"),
            getenv("FIRESTAFF_DM1_MODERN_3D"))){
        /* ReDMCSB PANEL.C F0337 combines torch and magical light.
         * Use the same bounded presentation emitter as the full scene. */
        int light=M11_GameView_GetLightLevel(view);
        if(light>0){
            float strength=fminf((float)light/100.0f,1.0f);
            float fxDir=cosf(camera.yawRadians),fzDir=sinf(camera.yawRadians);
            scene.pointLightPosition[0]=camera.x+0.12f*fxDir-0.10f*fzDir;
            scene.pointLightPosition[1]=0.15f;
            scene.pointLightPosition[2]=camera.z+0.12f*fzDir+0.10f*fxDir;
            scene.pointLightColor[0]=1.0f;
            scene.pointLightColor[1]=0.72f;
            scene.pointLightColor[2]=0.42f;
            scene.pointLightIntensity=0.15f*strength;
            scene.pointLightRadius=3.0f+2.0f*strength;
            scene.pointLightPhysical=1;
            scene.pointShadowSoftnessRadians=0.035f;
        }
    }
    scene.sourceSurfaceOwner=owner; scene.sourceSurfaceOwnerStride=SOURCE_W;
    const uint8_t *surface=indexed+VIEW_Y*320;
    unsigned stride=320;
    memset(creatureWriters,0,sizeof(creatureWriters));
    memset(creatureBound,0,sizeof(creatureBound));
    ProgressiveFloorSensor floorSensor={0};
    /* Preserve F0108 indices until the final per-pixel source choice. */
    static uint8_t sourceKind[SOURCE_W*SOURCE_H];
    uint8_t *ornaments=sourceKind;
    int general=0;
    /* The reviewed poses keep a body inside its old sprite where a door or a
     * wall ornament stands behind it. Carved stone needs them for the Dragon
     * only, which stands nearer there and so clear of the side walls. */
    int creatures=scene.carvedStone && !progressive_dragon_drawn(view)?0:
        progressive_bind_creatures(view,dungeon,map,tiles,&camera,&scene,
        indexed,palette,creatureWriters,creatureBound,ornaments,&floorSensor,poseKeys);
    if(!creatures && scene.carvedStone){
        floorSensor=(ProgressiveFloorSensor){0};
        creatures=general=progressive_bind_any_creatures(view,dungeon,map,&camera,&scene,
            indexed,palette,creatureWriters,creatureBound,&floorSensor,poseKeys);
    }
    const int beside=scene.carvedStone && !M11_GameView_GetDm1CreatureDrawOverflow()?
        progressive_bind_beside(view,map,&camera,&scene,creatureBound):0;
    memset(itemWriters,0,sizeof(itemWriters));
    memset(itemBound,0,sizeof(itemBound));
    unsigned itemMeshes=0;
    int greavesWall=0;
    /* Preserve the verified D3 F0108 strip in both the profile
     * and the pair view. Keep fully covered Oitus out of the scene. */
    uint64_t admittedActors=0;
    for(unsigned i=0;i<M11_DM1_CREATURE_DRAW_MAX;i++)
        if(creatureBound[i])admittedActors|=UINT64_C(1)<<i;
    int singleNearItem=progressive_single_near_item(view);
    int sandals=progressive_sandal_drop(view);
    int normalItems=sandals || singleNearItem || progressive_source_scope(view,dungeon,map,tiles,NULL);
    int stripSide=!normalItems && floorSensor.oituProfiles && floorSensor.forward==3 &&
        ((creatures==1 && M11_GameView_GetDm1CreatureDrawCount()==2 &&
          !creatureBound[0] && creatureBound[1]) ||
         (creatures && (unsigned)creatures==M11_GameView_GetDm1CreatureDrawCount()) || (creatures && floorSensor.oituFront))?floorSensor.side:0;
    if(normalItems || stripSide ||
       (creatures>=2 && (unsigned)creatures==M11_GameView_GetDm1CreatureDrawCount() &&
        floorSensor.oituProfiles && !floorSensor.side))
        itemMeshes=progressive_bind_items(view,dungeon,map,&camera,&scene,indexed,palette,
                               itemWriters,itemBound,!normalItems,stripSide,singleNearItem,sandals,admittedActors,0,&greavesWall);
    int anyItems=0;
    if(!itemMeshes && scene.carvedStone){
        memset(itemWriters,0,sizeof(itemWriters));
        itemMeshes=progressive_bind_items(view,dungeon,map,&camera,&scene,indexed,palette,
                               itemWriters,itemBound,0,0,0,0,admittedActors,1,&greavesWall);
        anyItems=itemMeshes!=0;
        greavesWall=0;
    }
    /* Thrown things fly in front of the scene that is already bound. */
    const int thrownFrom=scene.primitiveCount;
    memset(s_thrownSlots,0,sizeof(s_thrownSlots));
    if(live && s_effects.count)progressive_bind_thrown(view,&camera,&scene);
    const int thrownTo=scene.primitiveCount;
    if(scene.carvedStone)progressive_side_fires(view,&camera,&scene);
    int allItems=itemMeshes && itemMeshes==M11_GameView_GetDm1FloorItemDrawCount() &&
        !M11_GameView_GetDm1CreatureDrawCount() && !M11_GameView_GetDm1CreatureDrawOverflow();
    if(!allItems)scene.sourceFlaskStack=0;
    /* Keep the native field on top. Its changing F0113 phase must
     * neither relight the floor nor invalidate static room history. */
    int field=creatures?floorSensor.fieldForward!=0:
        !allItems && M11_GameView_CopyDm1ModernFieldBackground(view,sourceKind,sizeof(sourceKind));
    /* Both scratch pages are free until the final EPX pass. */
    static uint8_t runEnd[SOURCE_W*SOURCE_H];
    int shot=M11_GameView_GetDm1ProjectileDrawCount() &&
        M11_GameView_CopyDm1ModernProgressiveProjectileOwners(view,runEnd,sizeof(runEnd));
    int flight=shot && !field && !creatures && !allItems &&
        progressive_bind_shirt_flight(view,&camera,&scene,indexed,palette,runEnd,sourceEpx);
    if(creatures || beside || allItems || anyItems || field || flight){
        /* Calibrate newly exposed surfaces from the pixels underneath the
         * original sprites. Never expand the final writer or EPX masks. */
        static uint8_t backdrop[SOURCE_W*SOURCE_H],indices[SOURCE_W*SOURCE_H];
        uint64_t admittedItems=0;
        for(unsigned i=0;i<64;i++)
            if(itemBound[i])admittedItems|=UINT64_C(1)<<i;
        memcpy(backdrop,owner,sizeof(backdrop));
        for(unsigned y=0;y<SOURCE_H;y++)
            memcpy(indices+y*SOURCE_W,surface+y*stride,SOURCE_W);
        if(field){
            for(unsigned i=0;i<SOURCE_W*SOURCE_H;i++)if(sourceKind[i] && !owner[i]){
                if(!creatures && (sourceKind[i]&M11_DM1_FIELD_CREATURE_UNDERLAY))continue;
                backdrop[i]=(sourceKind[i]>>4)&3u;
                indices[i]=16u|(sourceKind[i]&15u);
            }
        }
        if(flight){
            for(unsigned i=0;i<SOURCE_W*SOURCE_H;i++)if(runEnd[i]){
                owner[i]=backdrop[i]=runEnd[i]>>4;
                indices[i]=16u|(runEnd[i]&15u);
            }
        }
        if(allItems && !anyItems){
            if(!M11_GameView_RestoreDm1ModernItemBackground(
                view,admittedItems,backdrop,indices,sizeof(backdrop)))return 0;
        }else if((creatures || beside || anyItems) && !M11_GameView_RestoreDm1ModernCreatureBackground(
            view,admittedActors,admittedItems,backdrop,indices,sizeof(backdrop)))return 0;
        scene.sourceSurfaceOwner=backdrop;
        surface=indices;stride=SOURCE_W;
        for(int c=0;c<3;c++)scene.materials[6].baseColor[c]=1.0f;
    }
    if(!dm1_modern_source_luminance_build(luminance,SOURCE_W,scene.sourceSurfaceOwner,
            SOURCE_W,surface,stride,palette))return 0;
    const uint8_t *floorMarks=creatures?(floorSensor.side?ornaments:floorSensor.plateWriters):NULL;
    dm1_modern_filter_distant_floor(luminance,scene.sourceSurfaceOwner,
        floorMarks,camera.fieldOfViewRadians);
    scene.sourceSurfaceLuminance=luminance;
    /* ReDMCSB DUNVIEW.C F0098:2962-3000 uses G78 for PC34 floor set
     * zero. Derive relief only after restoring admitted sprite underlays. */
    uint8_t pigment[256][3];
    int havePigment=dm1_viewport_3d_build_pc34_indexed_palette_for_map(0,map,pigment);
    if(!map->floorSet && havePigment){
        static uint8_t slopes[SOURCE_W*SOURCE_H*3];
        dm1_modern_source_floor_relief(slopes,luminance,scene.sourceSurfaceOwner,
            floorMarks,surface,stride,pigment,
            direction,camera.fieldOfViewRadians);
        scene.sourceFloorRelief=slopes;
        if(!getenv("FIRESTAFF_DM1_MODERN_SOURCE_WALL_LUMA") &&
           dm1_modern_source_stone_active(&scene))
            scene.sourceStoneLight=M11_GameView_ApplyDm1ModernWallLight(
                view,luminance,scene.sourceSurfaceOwner,sizeof(luminance),palette);
        if(!getenv("FIRESTAFF_DM1_MODERN_SOURCE_CEILING_LUMA") &&
           !getenv("FIRESTAFF_DM1_MODERN_SOURCE_CEILING_BOUNCE"))
            dm1_modern_source_ceiling_light(&scene,luminance);
        if(dm1_modern_source_feature_requested(view->presentationMode,
               roomLight,getenv("FIRESTAFF_DM1_MODERN_3D")))
            dm1_modern_source_room_light(&scene,palette);
        if(dm1_modern_source_feature_requested(view->presentationMode,
               getenv("FIRESTAFF_DM1_MODERN_ATMOSPHERE"),getenv("FIRESTAFF_DM1_MODERN_3D")))
            dm1_modern_source_atmosphere(&scene);
    }
    if(!flight && !creatures && !allItems)
        M11_Dm1ModernBindPuddle(view,&scene,indexed,mapIndex,live);
    /* Bound meshes share the union of admitted source pixels. Restricting
     * each mesh to its own old sprite silhouette cuts overlapping new meshes
     * into strips. Unbound source pixels remain protected, and depth testing
     * resolves overlap between the actual meshes. */
    static uint8_t fixtureGraphic[SOURCE_W*SOURCE_H];
    static uint8_t doorPage[SOURCE_W*SOURCE_H];
    int doorRow=0;
    if(general && M11_GameView_CopyDm1ModernProgressiveDoorOwners(view,doorPage,sizeof(doorPage)))
        doorRow=progressive_door_row(view,map,tiles);
    if(!general || !M11_GameView_CopyDm1ModernProgressiveFixtures(view,fixtureGraphic,sizeof(fixtureGraphic)))
        memset(fixtureGraphic,0,sizeof(fixtureGraphic));
    /* F0107 fittings and F0108 floor marks lie on their surface. The old
     * sprite left them visible, but a new body in front covers them. */
    static uint8_t fittings[SOURCE_W*SOURCE_H*4],floorPlates[SOURCE_W*SOURCE_H];
    static uint8_t surfacePlanes[SOURCE_W*SOURCE_H*4*8];
    unsigned fittingPixels=0;
    const int ownSurfaces=general || (creatures && scene.carvedStone);
    if(!ownSurfaces || !M11_GameView_CopyDm1ModernWallOrnamentsRgba(view,fittings,sizeof(fittings),&fittingPixels) ||
       !fittingPixels)memset(fittings,0,sizeof(fittings));
    if(!ownSurfaces || !M11_GameView_CopyDm1ModernPlanes(view,surfacePlanes,floorPlates,sizeof(floorPlates)))
        memset(floorPlates,0,sizeof(floorPlates));
    for(int p=0;p<scene.primitiveCount;p++){
        Dm1ModernPrimitive *primitive=&scene.primitives[p];
        if(flight || (p>=thrownFrom && p<thrownTo) || primitive->stonePlaced ||
           !primitive->sourceVisibility.rgba8)continue;
        uint8_t *mask=(uint8_t *)primitive->sourceVisibility.rgba8;
        /* F0115 draws G580 and the D2 side helmet before the D0 wall.
         * Geometry may extend onto floor but never over the nearer wall. */
        int behindWall=!normalItems && primitive->sourceItemMesh &&
            primitive->sourceItemType==THING_TYPE_ARMOUR &&
            (primitive->sourceItemSubtype==56 || stripSide);
        /* A hidden Oitu counts in F0104 order but has no primitive. */
        unsigned ordinal=general?floorSensor.drawOf[p]:
            p+(floorSensor.oituProfiles && floorSensor.wallOrder?
               M11_GameView_GetDm1CreatureDrawCount()-(unsigned)creatures:0u);
        for(unsigned i=0;i<SOURCE_W*SOURCE_H;i++){
            int admitted=owner[i]!=0u ||
                (creatureWriters[i] && creatureBound[creatureWriters[i]-1u]) ||
                (itemWriters[i] && itemBound[itemWriters[i]-1u]);
            /* Doors, stairs and frames behind the creature do not cut its edge. */
            if(general && doorRow && doorPage[i] && doorRow>floorSensor.depthOf[p])admitted=1;
            if(general && fixtureGraphic[i] && fixtureGraphic[i]!=255u &&
               fixture_depth(fixtureGraphic[i])>floorSensor.depthOf[p])admitted=1;
            if(fittings[i*4u+3u] || (floorPlates[i] &&
               floorPlates[i]==indexed[(i/SOURCE_W+VIEW_Y)*320u+i%SOURCE_W]))admitted=1;
            /* Keep the native field as the final EPX overlay, with
             * complete geometry behind its changing shimmer. This pass
             * admits every F0115 draw in order. A later F0104 wall
             * blocks the full mesh, including newly exposed edges. */
            if(creatures && primitive->sourceCreatureMesh){
                if(field && sourceKind[i])admitted=1;
                if(floorSensor.wallOrder && floorSensor.wallOrder[i]>ordinal)
                    admitted=0;
            }
            if(creatures && floorSensor.spellWriters && floorSensor.spellWriters[i])admitted=0;
            if(behindWall && owner[i]==1u)admitted=0;
            if(greavesWall)admitted=itemWriters[i]==1u;
            if(sandals){
                int x=(int)(i%SOURCE_W)-primitive->sourceMaskX;
                int y=(int)(i/SOURCE_W)+VIEW_Y-primitive->sourceMaskY;
                admitted=scene.sourceSurfaceOwner[i]==2u &&
                    x>=-6 && x<primitive->sprite.width+6 &&
                    y>=-4 && y<primitive->sprite.height+4;
            }
            if(creatures && floorSensor.side && ornaments[i])admitted=0;
            mask[i*4u+3u]=admitted?255u:0u;
        }
    }
    /* F0128 draws the D3C wall before the D2C and D1C occupants.
     * Let the mesh pass through the surviving G358 holes in the old
     * silhouette. The final depth test below preserves all visible EPX. */
    Dm1ModernMaterialRegion patch={0};
    ProgressiveEffectCover cover={0};
    if(floorSensor.mummyWall && creatures==1 && scene.primitiveCount==1 &&
       scene.primitives[0].sourceCreatureMesh && scene.primitives[0].sourceVisibility.rgba8){
        uint8_t *mask=(uint8_t *)scene.primitives[0].sourceVisibility.rgba8;
        static uint16_t samples[G358_WIDTH*G358_HEIGHT*12*12];
        patch=(Dm1ModernMaterialRegion){floorSensor.wallX*sceneScale,floorSensor.wallY*sceneScale,
            G358_WIDTH*sceneScale,G358_HEIGHT*sceneScale,samples,sizeof(samples)/sizeof(*samples),0,NULL};
        for(int y=0;y<G358_HEIGHT;y++)for(int x=0;x<G358_WIDTH;x++)
            if(floorSensor.wallPixels[y*G358_WIDTH+x])
                mask[((floorSensor.wallY+y)*SOURCE_W+floorSensor.wallX+x)*4+3]=255;
    }
    /* F0124:7887-7892 draws G091 across the lintel and G087 twice,
     * mirrored on the right. Use the undimmed source palette as pigment
     * for the existing wall material. Lighting is applied by the scene.
     * Keep the door outside the admitted creature and item masks. */
    static uint8_t frameOwners[SOURCE_W*SOURCE_H],framePaint[SOURCE_W*SOURCE_H*4];
    static uint8_t frameBevel[SOURCE_W*SOURCE_H];
    int occupiedGrate=creatures==1 && scene.primitiveCount==1 &&
        M11_GameView_CopyDm1ModernProgressiveOccupiedGrateFrame(
            view,frameOwners,sizeof(frameOwners));
    int openFrame=occupiedGrate || M11_GameView_CopyDm1ModernProgressiveOpenDoorFrame(
        view,frameOwners,sizeof(frameOwners));
    /* Carved views model the surround of a closed door as well. */
    int surround=!openFrame && scene.carvedStone && !scene.sourceWallOrnamentsRgba &&
        M11_GameView_CopyDm1ModernProgressiveDoorSurround(view,frameOwners,sizeof(frameOwners));
    if(surround){
        for(unsigned i=0;i<SOURCE_W*SOURCE_H;i++)if(frameOwners[i] && (owner[i] ||
            (16u|(frameOwners[i]&15u))!=indexed[(i/SOURCE_W+VIEW_Y)*320u+i%SOURCE_W]))
            frameOwners[i]=0;
        openFrame=1;
    }
    if(openFrame){
        openFrame=havePigment;
        memset(framePaint,0,sizeof(framePaint));
        memset(frameBevel,255,sizeof(frameBevel));
        for(unsigned i=0;openFrame && i<SOURCE_W*SOURCE_H;i++)if(frameOwners[i]){
            unsigned color=16u|(frameOwners[i]&15u);
            if(owner[i] || color!=indexed[(i/SOURCE_W+VIEW_Y)*320u+i%SOURCE_W]){
                openFrame=0;
                break;
            }
            for(int c=0;c<3;c++)
                framePaint[i*4+c]=(uint8_t)((pigment[color][c]*255u+31u)/63u);
            framePaint[i*4+3]=255;
            /* Neutral slopes in the existing wall fitting codes.
             * The button uses metal (4+4*16), the jambs and lintel
             * use matte stone (144+4+4*9), without projecting the
             * masonry joints of the corridor behind them. */
            frameBevel[i]=frameOwners[i]>=32u?68u:184u;
        }
        if(openFrame){
            scene.sourceFramePaint=1;
            scene.sourceWallOrnamentsRgba=framePaint;
            scene.sourceWallBevel=frameBevel;
        }
    }
    /* Cut texts further away into the stone. F0107 shows a scribble there. */
    static uint8_t farText[SOURCE_W*SOURCE_H];
    static uint8_t modelled[SOURCE_W*SOURCE_H];
    int texts=0,turned=0,fountain=0;
    scene.textCount=scene.fittingCount=0;
    memset(modelled,0,sizeof(modelled));
    if(scene.carvedStone && havePigment){
        /* A model replaces some fittings. The wall goes on behind it. */
        modern_collect_fittings(view,&scene,&camera);
        if(scene.fittingCount && M11_GameView_CopyDm1ModernFittings(view,modelled,sizeof(modelled)))
            for(unsigned i=0;i<sizeof(modelled);i++){
                modelled[i]=modelled[i] && !owner[i];
                if(modelled[i])owner[i]=1u;
            }
        for(int i=0;i<scene.fittingCount;i++)fountain|=scene.fitting[i].kind==DM1_FITTING_MEDUSA;
        /* The puddle has its own clock with the same turn. */
        if(fountain && !scene.sourcePuddle)
            scene.waterTimeSeconds=(float)fmod((double)s_motion_ms*0.001,62.83185307179586);
        modern_collect_texts(view,&scene,&camera,(const uint8_t (*)[3])pigment,NULL,0);
        for(int i=0;i<scene.textCount;i++)turned|=scene.text[i].code!=0u;
        static uint8_t side[SOURCE_W*SOURCE_H];
        if(turned && M11_GameView_CopyDm1ModernSideFittings(view,side,sizeof(side)))
            for(unsigned i=0;i<sizeof(side);i++)if(side[i] && !owner[i])modelled[i]=owner[i]=1u;
        if(M11_GameView_CopyDm1ModernFarText(view,farText,sizeof(farText)))
            for(unsigned i=0;i<sizeof(farText);i++){
                farText[i]=farText[i] && !owner[i];
                if(farText[i]){owner[i]=1u;texts=1;}
            }
    }
    /* The GPU can redraw the remaining dungeon fixtures as well. The CPU
     * fallback removes them again and keeps the original pixels. */
    int fixtures=0;
    static uint8_t energyPixels[SOURCE_W*SOURCE_H];
    memset(energyPixels,0,sizeof(energyPixels));
    if(scene.carvedStone && (openFrame || !scene.sourceWallOrnamentsRgba) &&
       havePigment){
        if(!openFrame){
            memset(framePaint,0,sizeof(framePaint));
            memset(frameBevel,255,sizeof(frameBevel));
            memset(frameOwners,0,sizeof(frameOwners));
        }
        static uint8_t roomColumns[SOURCE_W];
        modern_collect_rooms(view,&scene,&camera,roomColumns);
        fixtures=progressive_fixture_paint(view,indexed,pigment,owner,frameOwners,
                                           progressive_door_row(view,map,tiles),
                                           roomColumns,modelled,framePaint,frameBevel,energyPixels);
        /* The button of the door ahead (F0110) is bronze in a dark hole. Its
         * white and gray rim is the stone of the frame. */
        for(int i=0;fixtures && i<SOURCE_W*SOURCE_H;i++)if(frameOwners[i]>=32u){
            uint8_t *c=framePaint+i*4;
            const int gray=c[0]==c[1] && c[1]==c[2];
            if(gray && c[0]>=64u){c[0]=c[1]=c[2]=182u;frameBevel[i]=184u;continue;}
            if(!gray && (c[1]<32u || c[0]>=140u)){c[0]=210u;c[1]=112u;c[2]=16u;}
            frameBevel[i]=FIXTURE_WALL;
        }
        progressive_open_alcoves(&scene,frameBevel,itemWriters);
        /* The light of an energy door lies over the scene behind it. Its
         * pixels take the surface of the nearest ones between the strokes. */
        for(int turn=0;turn<12;turn++){
            static uint8_t from[SOURCE_W*SOURCE_H];
            int left=0,found=0;
            for(int i=0;i<SOURCE_W*SOURCE_H;i++){
                from[i]=0;
                if(!energyPixels[i] || owner[i] || framePaint[i*4+3])continue;
                left=1;
                static const int step[4]={-1,1,-SOURCE_W,SOURCE_W};
                for(int k=0;k<4 && !from[i];k++){
                    const int at=i+step[k];
                    if(at<0 || at>=SOURCE_W*SOURCE_H || (k<2 && at/SOURCE_W!=i/SOURCE_W))continue;
                    if(owner[at] || framePaint[at*4+3])from[i]=(uint8_t)(k+1);
                }
                found|=from[i];
            }
            if(!left || !found)break;
            for(int i=0;i<SOURCE_W*SOURCE_H;i++)if(from[i]){
                static const int step[5]={0,-1,1,-SOURCE_W,SOURCE_W};
                const int at=i+step[from[i]];
                if(owner[at])owner[i]=owner[at],modelled[i]=1u;
                else{
                    memcpy(framePaint+i*4,framePaint+at*4,4u);
                    frameBevel[i]=frameBevel[at];
                }
            }
        }
        /* The shader treats the turned fittings as painted ones. */
        if(turned)fixtures=1;
        if(fixtures){
            scene.sourceFramePaint=1;
            scene.sourceWallOrnamentsRgba=framePaint;
            scene.sourceWallBevel=frameBevel;
        }
    }
    /* F0111 already owns the opaque grate pixels on the source grid.
     * Render the corridor behind them without the solid proxy that
     * would cover the transparent slots and the floor in front. Keep
     * the door record for the independent panel overlay below. */
    int grateX,grateY;
    int grate=M11_GameView_GetDm1ModernFrontGrate(view,&grateX,&grateY);
    if(grate && (!scene.primitiveCount || occupiedGrate) &&
       grateX>=0 && grateX<map->width &&
       grateY>=0 && grateY<map->height &&
       scene.sourceDoor[grateY][grateX].rawSquare==grate &&
       !dm1_modern_source_door_side(&scene,grateX,grateY,direction&1))
        scene.solid[grateY][grateX]=0;
    /* PC34 pixels show every door panel and pit in the source view. The
     * box and the floor hole of the physical camera would stand beside
     * them. The lateral view gets its boxes back below. */
    static uint8_t lateralSolid[DM1_MODERN_GRID_SIZE][DM1_MODERN_GRID_SIZE];
    static uint8_t lateralClass[DM1_MODERN_GRID_SIZE][DM1_MODERN_GRID_SIZE];
    memcpy(lateralSolid,scene.solid,sizeof(lateralSolid));
    memcpy(lateralClass,scene.sourceClass,sizeof(lateralClass));
    if(scene.carvedStone)for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++){
        if(scene.sourceClass[z][x]==4u)scene.solid[z][x]=0;
        if(scene.sourceClass[z][x]==2u){
            /* DUNGEON.C pit bit 2 hides the opening from the player. */
            int hidden=x<map->width && z<map->height &&
                (tiles->squareData[x*map->height+z]&4u);
            scene.sourceClass[z][x]=hidden?1u:5u;
            if(hidden)lateralClass[z][x]=1u;
        }
    }
    /* DUNVIEW.C F0128 draws D1C over the squares behind it but leaves 32
     * pixels free on each side. Keep the models that show there. */
    {
        const int wallX=view->world.party.mapX+(direction==1)-(direction==3);
        const int wallZ=view->world.party.mapY+(direction==2)-(direction==0);
        scene.narrowWallX=0;
        if(scene.carvedStone && scene.primitiveCount && wallX>=0 && wallZ>=0 &&
           wallX<DM1_MODERN_GRID_SIZE && wallZ<DM1_MODERN_GRID_SIZE &&
           scene.solid[wallZ][wallX] && scene.sourceClass[wallZ][wallX]==0u){
            scene.narrowWallX=wallX+1;scene.narrowWallZ=wallZ;
        }
    }
    if(scene.carvedStone)for(int z=0;z<map->height;z++)for(int x=0;x<map->width;x++){
        const int away=abs(x-view->world.party.mapX)+abs(z-view->world.party.mapY);
        if(away<=12 && !scene.solid[z][x] && M11_GameView_Dm1CeilingPitAt(view,x,z)>0)
            scene.ceilingPit[z]|=UINT32_C(1)<<x;
    }
    if(scene.carvedStone)modern_floor_sets(view,&scene);
    uint64_t ownership=UINT64_C(1469598103934665603);
    int taa=0,temporalCut=1;
    if(live){
        const char *setting=getenv("FIRESTAFF_DM1_MODERN_TAA");
        taa=setting?strcmp(setting,"1")==0:
            dm1_modern_source_feature_requested(view->presentationMode,NULL,
                getenv("FIRESTAFF_DM1_MODERN_3D"));
        ownership=lateral_hash(ownership,scene.sourceSurfaceOwner,SOURCE_W*SOURCE_H);
        ownership=lateral_hash(ownership,scene.ceilingPit,sizeof(scene.ceilingPit));
        ownership=lateral_hash(ownership,scene.floorSet,sizeof(scene.floorSet));
        if(fixtures)ownership=lateral_hash(ownership,frameBevel,sizeof(frameBevel));
        /* Dynamic writer pages and admission masks can change while the
         * static owner page stays identical. Reject history across those
         * changes even when depth and material happen to match. */
        /* F0113 changes the final writers each tick. Hash the verified
         * pre-field silhouette for the 3D pass. Keep creatureWriters
         * untouched for the final native composition below. */
        const uint8_t *silhouette=creatureWriters;
        if(creatures && field && !floorSensor.fieldSide){
            for(unsigned i=0;i<SOURCE_W*SOURCE_H;i++)
                sourceKind[i]=(uint8_t)(creatureWriters[i] | (sourceKind[i]>>6));
            silhouette=sourceKind;
        }
        ownership=lateral_hash(ownership,silhouette,sizeof(creatureWriters));
        if(creatures && floorSensor.spellWriters)
            ownership=lateral_hash(ownership,floorSensor.spellWriters,SOURCE_W*SOURCE_H);
        if(flight)ownership=lateral_hash(ownership,runEnd,sizeof(runEnd));
        ownership=lateral_hash(ownership,itemWriters,sizeof(itemWriters));
        ownership=lateral_hash(ownership,creatureBound,sizeof(creatureBound));
        ownership=lateral_hash(ownership,itemBound,sizeof(itemBound));
        ownership=lateral_hash(ownership,poseKeys,sizeof(poseKeys));
        ownership=lateral_hash(ownership,&scene.sourcePuddle,sizeof(scene.sourcePuddle));
        if(openFrame)ownership=lateral_hash(ownership,frameOwners,sizeof(frameOwners));
        temporalCut=progressive_temporal_prepare(view,&camera,&scene,poseKeys,
            SOURCE_W*sceneScale,SOURCE_H*sceneScale,ownership,taa);
        fx.motionJitterX=camera.jitterX-camera.previousJitterX;
        fx.motionJitterY=camera.jitterY-camera.previousJitterY;
    }
    {
        uint8_t *nextViewport=progressive_reserve(viewport,&viewportCapacity,pixels,4u);
        if(!nextViewport)return 0;
        viewport=nextViewport;
    }
    /* The full presenter may have rendered before this fallback, and its
     * temporal state cannot span a progressive frame. This also covers CPU
     * fallback and diagnostic GPU renders. */
    M11_Dm1ModernInvalidateFullTemporal();
    {
        static Dm1ModernFocusHistory focusHistory;
        dm1_modern_dof_configure(&fx,&scene,&camera,getenv("FIRESTAFF_DM1_MODERN_DOF"));
        dm1_modern_dof_smooth_focus(&fx,&focusHistory,(uint64_t)SDL_GetTicks(),temporalCut);
    }
    dm1_modern_stage("scene binding");
    /* GPU presentation consumes its own attachments. Avoid synchronously
     * reading back a full material page unless the backend requires it. */
    if(dm1_modern_gpu_requested(view->presentationMode,
            getenv("FIRESTAFF_DM1_MODERN_3D"),getenv("FIRESTAFF_DM1_MODERN_GPU")) &&
       dm1_modern_backend_can_present()){
        int rendered=0;
        if(dm1_modern_backend_can_render_present_only()){
            if(patch.ids)fx.materialRegion=&patch;
            else if(live && s_effects.count && progressive_cover_request(&cover,&scene,&camera,
                        creatureBound,&floorSensor,general,creatures,sceneScale))
                fx.materialRegion=&cover.region;
            rendered=dm1_modern_backend_render_present_only(&scene,&camera,materialRevision,
                SOURCE_W*sceneScale,SOURCE_H*sceneScale);
        }else if(dm1_modern_backend_can_render_materials()){
            uint16_t *nextIds=progressive_reserve(ids,&idCapacity,pixels,sizeof(*ids));
            if(!nextIds)return 0;
            ids=nextIds;frame.materialId=ids;
            rendered=dm1_modern_backend_render_materials(&scene,&camera,materialRevision,&frame);
        }
        if(rendered)
            gpuPresented=dm1_modern_backend_present(&scene,&camera,viewport,SOURCE_W*sceneScale*4,
                                                    1.0f,&fx,taa?0.85f:0.0f,temporalCut);
        if(live){
            if(gpuPresented)
                progressive_temporal_commit(view,&camera,&scene,poseKeys,
                    SOURCE_W*sceneScale,SOURCE_H*sceneScale,ownership,taa);
            else M11_Dm1ModernProgressiveResetTemporal();
        }
    }
    /* Large frames require the GPU. Retry at the established scale if the
     * GPU cannot allocate or present the requested target. */
    if(live && !gpuPresented)M11_Dm1ModernProgressiveResetTemporal();
    if(live){s_motion_meshes=gpuPresented && creatures>0;s_motion_water=gpuPresented && fountain;}
    if(scale>4 && !gpuPresented)return 0;
    if(!gpuPresented){
        if(texts)for(unsigned i=0;i<sizeof(farText);i++)if(farText[i])owner[i]=0;
        for(unsigned i=0;i<sizeof(modelled);i++)if(modelled[i])owner[i]=0;
        scene.textCount=scene.fittingCount=0;
        if(fixtures){
            fixtures=0;
            for(unsigned i=0;i<SOURCE_W*SOURCE_H;i++)if(framePaint[i*4+3] && !frameOwners[i]){
                memset(framePaint+i*4,0,4u);
                frameBevel[i]=255u;
            }
            if(!openFrame){
                scene.sourceFramePaint=0;
                scene.sourceWallOrnamentsRgba=NULL;
                scene.sourceWallBevel=NULL;
            }
        }
        if(live){
            /* The CPU fallback has no temporal history or jitter resolve. */
            camera.jitterX=camera.jitterY=0.0f;
            camera.previousJitterX=camera.previousJitterY=0.0f;
            fx.motionJitterX=fx.motionJitterY=0.0f;
            for(int i=0;i<scene.primitiveCount;i++){
                Dm1ModernPrimitive *p=&scene.primitives[i];
                p->hasPreviousCreaturePose=0;
                p->previousX=p->x;p->previousY=p->y;p->previousZ=p->z;
            }
        }
        uint16_t *nextIds=progressive_reserve(ids,&idCapacity,pixels,sizeof(*ids));
        if(!nextIds)return 0;
        ids=nextIds;frame.materialId=ids;
        if(!progressive_cpu_frame(&frame,&storage,&storageCapacity,pixels))return 0;
        float *nextScratch=progressive_reserve(scratch,&scratchCapacity,pixels,
                                                 3u*sizeof(float));
        if(!nextScratch)return 0;
        scratch=nextScratch;
        if(!dm1_modern_scene_render(&scene,&camera,&frame) ||
           !dm1_modern_postprocess(&frame,scratch,&fx) ||
           !dm1_modern_tonemap_rgba8(&frame,viewport,W*4,1.0f))return 0;
    }
    if(!gpuPresented&&frame.materialId&&dm1_modern_source_stone_active(&scene))
        dm1_modern_resolve_source_edges(scene.sourceSurfaceOwner,frame.materialId,
                                       viewport,W,H);
    /* The source panel overlay is shaded through the same PBR scene
     * function on both backends. Only final F0111 writer pixels are copied.
     * GPU presentation stays available for the surrounding scene. */
    int doorPresented=0;
    /* The shader already drew every pixel of a door with its fixtures. This
     * slow overlay would only be covered by it again. */
    int doorPainted=gpuPresented && fixtures &&
        M11_GameView_CopyDm1ModernProgressiveDoorOwners(view,doorWriters,sizeof(doorWriters));
    for(int i=0;doorPainted && i<SOURCE_W*SOURCE_H;i++)
        if(doorWriters[i] && !framePaint[i*4+3])doorPainted=0;
    Dm1ModernPanelSlice doorSlices[2];
    int doorSliceCount=doorPainted?0:progressive_prepare_door(view,dungeon,map,tiles,&scene,indexed,
                                 doorWriters,doorSlices);
    if(doorSliceCount &&
       progressive_cpu_frame(&frame,&storage,&storageCapacity,pixels)){
        uint16_t *nextIds=progressive_reserve(ids,&idCapacity,pixels,sizeof(*ids));
        if(!nextIds)return 0;
        ids=nextIds;frame.materialId=ids;
        uint8_t *nextDoor=progressive_reserve(doorViewport,&doorCapacity,pixels,4u);
        if(!nextDoor)doorSliceCount=0;
        else doorViewport=nextDoor;
        /* Clear only the panel rectangles. Overlay shading writes opaque
         * texels, and composition never reads IDs outside these bounds. */
        for(int part=0;part<doorSliceCount;part++){
            const Dm1ModernPanelSlice *b=&doorSlices[part];
            for(int y=b->dstY*SCALE;y<(b->dstY+b->height)*SCALE;y++){
                size_t at=(size_t)y*W+(unsigned)b->dstX*SCALE;
                size_t count=(size_t)b->width*SCALE;
                memset(ids+at,0,count*sizeof(*ids));
                /* Tonemapping visits transparent panel texels as well. A
                 * GPU-only frame has no initialized CPU HDR page. */
                if(gpuPresented)memset(frame.hdrRgb+at*3u,0,count*3u*sizeof(float));
            }
        }
        /* Panel texels are composited on the fixed source grid. They are
         * outside the temporal resolve and must use the unjittered camera. */
        Dm1ModernCamera panelCamera=camera;
        panelCamera.jitterX=panelCamera.jitterY=0.0f;
        panelCamera.previousJitterX=panelCamera.previousJitterY=0.0f;
        if(doorSliceCount && dm1_modern_scene_overlay_panel_preview(&scene,&panelCamera,doorSlices,doorSliceCount,&frame)){
            /* Tone-map only the panel bounds. The source writer and material
             * IDs below prevent transparent or unrelated samples being used. */
            doorPresented=1;
            for(int part=0;part<doorSliceCount && doorPresented;part++){
                const Dm1ModernPanelSlice *b=&doorSlices[part];
                for(int y=b->dstY*SCALE;y<(b->dstY+b->height)*SCALE;y++){
                    size_t at=(size_t)y*W+(unsigned)b->dstX*SCALE;
                    Dm1ModernFrame row=frame;
                    row.width=b->width*SCALE;row.height=1;row.hdrRgb=frame.hdrRgb+at*3u;
                    if(!dm1_modern_tonemap_rgba8(&row,doorViewport+at*4u,W*4,1.0f)){
                        doorPresented=0;break;
                    }
                }
            }
        }
    }
    dm1_modern_stage("door panel");
    if(!M11_Dm1ModernDrawHud(indexed,rgba,scale,1))return 0;
    dm1_modern_stage("HUD");
    if(dm1_modern_scene_requested(view->presentationMode,getenv("FIRESTAFF_DM1_MODERN_3D")))
        (void)progressive_inventory(view,indexed,rgba,scale,NULL,NULL,NULL,NULL);
    const int repeat=scale/2;
    /* An unmodeled or occluded throw retains its native
     * indexed samples. A reviewed mesh owns only its final writes. */
    const uint8_t *epxMask=owner;
    if(shot && !flight){
        for(unsigned i=0;i<sizeof(runEnd);i++)runEnd[i]|=owner[i];
        epxMask=runEnd;
    }
    progressive_source_epx(sourceEpx,epxMask,indexed);
    static uint8_t nativeColors[SOURCE_W*SOURCE_H];
    if(!M11_GameView_CopyDm1ModernNativeColors(view,nativeColors,sizeof(nativeColors)))
        memset(nativeColors,0,sizeof(nativeColors));
    uint32_t packedPalette[256],nativePalette[256];
    for(int i=0;i<256;i++){
        uint8_t color[4]={palette[i][0],palette[i][1],palette[i][2],255u};
        memcpy(&nativePalette[i],color,sizeof(color));
        /* Doors, stairs, pits and creatures that have no model yet share
         * the warm light. Items and field sparks keep their colors. */
        if(scene.carvedStone && gpuPresented)progressive_torch_tone(color);
        memcpy(&packedPalette[i],color,sizeof(color));
    }
    for(int y=0;y<SOURCE_H;y++){
        size_t row=(size_t)y*SOURCE_W;
        for(int x=SOURCE_W-1;x>=0;x--){
            size_t src=row+(unsigned)x;
            int owned=owner[src] || (openFrame && frameOwners[src]) ||
                (creatureWriters[src] && creatureBound[creatureWriters[src]-1u]) ||
                (itemWriters[src] && itemBound[itemWriters[src]-1u]);
            if(floorMarks && (floorSensor.forward==3 || floorSensor.plateWriters) && floorMarks[src])owned=0;
            if(creatures && ((floorSensor.spellWriters && floorSensor.spellWriters[src]) ||
               (floorSensor.dragonLane && !owned))){
                /* Copy surviving spells and the Dragon lane's verified
                 * wall and item samples without EPX edge substitutions. */
                uint8_t *p=sourceEpx+4*row+2*x;
                p[0]=p[1]=p[2*SOURCE_W]=p[2*SOURCE_W+1]=indexed[(y+VIEW_Y)*320+x];
                owned=0;
            }
            int painted=fixtures && framePaint[src*4u+3u];
            sourceKind[src]=painted?1u:(doorPresented && doorWriters[src])?2u:owned?1u:0u;
            runEnd[src]=(uint8_t)((x+1<SOURCE_W &&
                sourceKind[src+1]==sourceKind[src])?runEnd[src+1]:x+1);
        }
    }
    /* The carved view shows the scene up to the soft edge of the remaining
     * original pixels. Door panels keep their own path. */
    static uint8_t softKinds[SOURCE_W*SOURCE_H],softColors[SOURCE_W*SOURCE_H][3];
    int soft=0;
    if(live && gpuPresented && scene.carvedStone && !doorPresented){
        for(int i=0;i<SOURCE_W*SOURCE_H;i++){
            softKinds[i]=energyPixels[i]?DM1_SOFT_BOLT:sourceKind[i]?DM1_SOFT_NONE:
                nativeColors[i]==2u?DM1_SOFT_SPARK:DM1_SOFT_SHAPE;
            memcpy(softColors[i],(nativeColors[i] || energyPixels[i]?nativePalette:packedPalette)+
                indexed[(i/SOURCE_W+VIEW_Y)*320+i%SOURCE_W],3u);
            soft|=softKinds[i]!=DM1_SOFT_NONE;
        }
    }
    dm1_modern_stage("source pixels");
    /* Upscale scene pixels only. The HUD, native sprites, door panels and
     * the HDR plane keep their own samples. */
    const uint8_t *full=NULL;
    if(fsr && gpuPresented && !fx.hdrOutput){
        static uint8_t *upscaled;
        static size_t upscaledCapacity;
        uint8_t *next=progressive_reserve(upscaled,&upscaledCapacity,pixels,4u);
        if(next){
            upscaled=next;
            if(dm1_modern_backend_upscale(viewport,SOURCE_W*sceneScale,SOURCE_H*sceneScale,
                   sourceKind,SOURCE_W,SOURCE_H,upscaled,W,H))full=upscaled;
        }
    }
    /* Sample the nearest scene pixel at each output pixel center. Because
     * both scales are integral, no tap ever crosses a PC34 owner boundary.
     * Keep the original contiguous copies when running at full resolution. */
    uint16_t sourceX[SOURCE_W*12];
    uint8_t expanded[SOURCE_W*12*4];
    int lastRow=-1;
    /* At 2:1, each scene sample covers exactly two canvas columns.
     * Door fallback samples the expanded row at individual canvas pixels. */
    const int doubleScene=!full && !doorPresented && scale==2*sceneScale;
    if(!full && sceneScale!=scale && !doubleScene)for(int x=0;x<W;x++)
        sourceX[x]=(uint16_t)(((2*x+1)*sceneScale)/(2*SCALE));
    for(int y=0;y<H;y++){
        uint8_t *dst=rgba+(size_t)(y+VIEW_Y*SCALE)*OUT_W*4u;
        /* Adaptive scaling often repeats the complete output row. Ownership
         * and EPX are constant within these rows. Door overlays can vary at
         * canvas resolution, so keep their per-pixel composition unchanged. */
        if(!full && !doorPresented && dm1_modern_dynamic_scale_reuses_row(y,SCALE,sceneScale)){
            memcpy(dst,dst-(size_t)OUT_W*4u,(size_t)W*4u);
            continue;
        }
        const uint8_t *sceneRow;
        if(full){
            sceneRow=full+(size_t)y*W*4u;
        }else if(doubleScene){
            sceneRow=viewport+(size_t)(y/2)*SOURCE_W*sceneScale*4u;
        }else if(sceneScale!=scale){
            int sy=((2*y+1)*sceneScale)/(2*SCALE);
            if(sy!=lastRow){
                const uint8_t *src=viewport+(size_t)sy*SOURCE_W*sceneScale*4u;
                for(int x=0;x<W;x++)memcpy(expanded+x*4,src+sourceX[x]*4,4);
                lastRow=sy;
            }
            sceneRow=expanded;
        }else{
            sceneRow=viewport+(size_t)y*W*4u;
        }
        size_t sourceRow=(size_t)(y/SCALE)*SOURCE_W;
        const uint8_t *epx=sourceEpx+(size_t)(y/repeat)*SOURCE_W*2u;
        size_t row=(size_t)y*W;
        for(int sx=0;sx<SOURCE_W;){
            size_t src=sourceRow+(unsigned)sx;
            uint8_t *pixel=dst+(size_t)sx*SCALE*4u;
            int end=runEnd[src];
            if(sourceKind[src]==1u || soft){
                if(doubleScene)
                    progressive_double_run(pixel,sceneRow+(size_t)sx*sceneScale*4u,
                                           (end-sx)*sceneScale);
                else
                    memcpy(pixel,sceneRow+(size_t)sx*SCALE*4u,(size_t)(end-sx)*SCALE*4u);
            }else if(sourceKind[src]==2u){
                for(int x=sx;x<end;x++)for(int k=0;k<SCALE;k++){
                    size_t pos=row+(unsigned)x*SCALE+(unsigned)k;
                    size_t offset=(size_t)(x-sx)*SCALE+(unsigned)k;
                    uint8_t *out=pixel+offset*4u;
                    if(ids[pos]==15u){
                        memcpy(out,doorViewport+pos*4u,4u);
                        if(scene.carvedStone && gpuPresented)progressive_torch_tone(out);
                    }
                    else if(owner[sourceRow+(unsigned)x] ||
                       (creatureWriters[sourceRow+(unsigned)x] &&
                        creatureBound[creatureWriters[sourceRow+(unsigned)x]-1u]) ||
                       (itemWriters[sourceRow+(unsigned)x] &&
                        itemBound[itemWriters[sourceRow+(unsigned)x]-1u]))
                        memcpy(out,sceneRow+(pos-row)*4u,4u);
                    else{
                        uint32_t color=(nativeColors[sourceRow+(unsigned)x]?
                            nativePalette:packedPalette)[epx[x*2+(k>=repeat)]];
                        memcpy(out,&color,4u);
                    }
                }
            }else{
                for(int x=sx;x<end;x++){
                    const uint32_t *colors=nativeColors[sourceRow+(unsigned)x]?
                        nativePalette:packedPalette;
                    uint32_t left=colors[epx[x*2]];
                    uint32_t right=colors[epx[x*2+1]];
                    for(int k=0;k<repeat;k++){
                        memcpy(dst+((size_t)x*SCALE+k)*4u,&left,4u);
                        memcpy(dst+((size_t)x*SCALE+repeat+k)*4u,&right,4u);
                    }
                }
            }
            sx=end;
        }
    }
    dm1_modern_stage("compose");
    /* Preserve native ornament samples unless the authenticated mesh
     * actually won at the same scene sample used for canvas scaling. */
    if(patch.ids && !doorSliceCount && (patch.valid || frame.materialId)){
        for(int y=0;y<G358_HEIGHT;y++)for(int x=0;x<G358_WIDTH;x++){
            if(!floorSensor.wallPixels[y*G358_WIDTH+x])continue;
            for(int j=0;j<SCALE;j++)for(int k=0;k<SCALE;k++){
                int sy=y*sceneScale+((2*j+1)*sceneScale)/(2*SCALE);
                int sx=x*sceneScale+((2*k+1)*sceneScale)/(2*SCALE);
                int src=(sy+patch.y)*SOURCE_W*sceneScale+sx+patch.x;
                unsigned material=patch.valid?patch.ids[sy*patch.width+sx]:frame.materialId[src];
                if(material!=scene.primitives[0].materialId)continue;
                int dst=((floorSensor.wallY+y+VIEW_Y)*SCALE+j)*OUT_W+
                         (floorSensor.wallX+x)*SCALE+k;
                memcpy(rgba+dst*4,viewport+src*4,4);
            }
        }
    }
    if(soft)(void)dm1_modern_soft_pixels_draw(rgba+(size_t)VIEW_Y*SCALE*OUT_W*4u,
        OUT_W*4,SCALE,softKinds,(const uint8_t (*)[3])softColors);
    if(s_effects.count && live){
        static uint8_t effectColors[SOURCE_W*SOURCE_H][3],effectOwners[SOURCE_W*SOURCE_H];
        uint8_t *view0=rgba+(size_t)VIEW_Y*SCALE*OUT_W*4u;
        int sparks=0;
        const Dm1ModernEffectCover *models=progressive_cover_ready(&cover,sceneScale);
        /* An effect goes on behind the bitmap of a creature. Its model then
         * hides what it really covers. */
        if(models)for(int i=0;i<SOURCE_W*SOURCE_H;i++)
            if(s_effects.behind[i] && creatureWriters[i] && creatureBound[creatureWriters[i]-1u])
                effectOwners[i]=s_effects.behind[i];
            else effectOwners[i]=s_effects.owners[i];
        else memcpy(effectOwners,s_effects.owners,sizeof(effectOwners));
        memset(softKinds,DM1_SOFT_NONE,sizeof(softKinds));
        for(int i=0;i<SOURCE_W*SOURCE_H;i++){
            const unsigned number=effectOwners[i],kind=s_effects.kinds[number];
            if(!number)continue;
            memcpy(effectColors[i],nativePalette+s_effects.colors[i],3u);
            if((kind==DM1_EFFECT_THING || kind==DM1_EFFECT_SPARKS) &&
               progressive_cover_hides(models,number,i))continue;
            if(kind==DM1_EFFECT_THING){
                softKinds[i]=s_effects.draws[number]==255u?DM1_SOFT_NONE:DM1_SOFT_SHAPE;
                memcpy(softColors[i],effectColors[i],3u);
                sparks|=softKinds[i]!=DM1_SOFT_NONE;
                continue;
            }
            /* Sparks shine in full color. Their dark outline is not light. */
            unsigned strongest=1;
            for(int c=0;c<3;c++)if(effectColors[i][c]>strongest)strongest=effectColors[i][c];
            if(kind!=DM1_EFFECT_SPARKS || strongest<60u)continue;
            softKinds[i]=DM1_SOFT_GLOW;
            for(int c=0;c<3;c++)softColors[i][c]=(uint8_t)(effectColors[i][c]*255u/strongest);
            sparks=1;
        }
        dm1_modern_effects_draw(view0,OUT_W*4,SCALE,
            effectOwners,s_effects.kinds,s_effects.count,
            (const uint8_t (*)[3])effectColors,LATERAL_VIEW_CENTER-(float)LATERAL_CENTER_X,0,0,(float)fmod(SDL_GetTicks()*0.001,600.0),
            s_effects.cages,models);
        if(sparks)(void)dm1_modern_soft_pixels_draw(view0,OUT_W*4,SCALE,softKinds,
            (const uint8_t (*)[3])softColors);
    }
    {
        static uint8_t markPage[SOURCE_W*SOURCE_H];
        if(M11_GameView_CopyDm1ModernMarks(view,indexed+VIEW_Y*320,320,markPage,sizeof(markPage))){
            /* Marks that already show their original pixels stay as they are. */
            for(unsigned i=0;i<sizeof(markPage);i++)
                if(!sourceKind[i])markPage[i]=DM1_MODERN_MARK_KEEP;
                else if(fixtures && framePaint[i*4u+3u] && frameBevel[i]==FIXTURE_FLOOR)
                    markPage[i]=0;
            dm1_modern_draw_marks(rgba,OUT_W,0,VIEW_Y*SCALE,SCALE,markPage,palette,NULL);
            if(hdrOutput)for(unsigned i=0;i<sizeof(markPage);i++)if(markPage[i]&~DM1_MODERN_MARK_KEEP)sourceKind[i]=0;
        }
    }
    if(drawMask)for(unsigned i=0;i<M11_DM1_CREATURE_DRAW_MAX;i++)
        if(creatureBound[i])*drawMask|=UINT64_C(1)<<i;
    if(itemMask)for(unsigned i=0;i<64;i++)
        if(itemBound[i])*itemMask|=UINT64_C(1)<<i;
    if(panelBound)*panelBound=doorPresented || doorPainted;
    if(cursorModel)progressive_cursor(cursorModel,rgba,scale,
        cursorLeft,cursorTop,cursorWidth,cursorHeight,glints);
    if(hdrOutput){
        /* Kind 1 is the scene. The indexed overlays and composited door
         * stay in SDR. Protect the cursor and its two-pixel shadow too. */
        if(cursorModel)for(int y=0;y<SOURCE_H;y++)for(int x=0;x<SOURCE_W;x++)
            if((unsigned)(x-cursorLeft)<(unsigned)(cursorWidth+2) &&
               (unsigned)(y+VIEW_Y-cursorTop)<(unsigned)(cursorHeight+2))
                sourceKind[y*SOURCE_W+x]=0;
        int queued=gpuPresented?
            M11_Render_QueueDm1HDRPlane(rgba,scale,sourceKind,fx.hdrOutput):
            M11_Render_QueueDm1HDR(rgba,scale,sourceKind,frame.hdrRgb,1.0f);
        /* Give the fixed full presenter a chance to supply linear data. */
        if(!queued && scale>4)return 0;
    }
    scene.narrowWallX=0;
    memcpy(scene.solid,lateralSolid,sizeof(lateralSolid));
    memcpy(scene.sourceClass,lateralClass,sizeof(lateralClass));
    dm1_modern_stage("cursor and ornaments");
    (void)M11_Dm1ModernQueueLateral(view,&scene,&camera,1.0f);
    dm1_modern_stage("side views");
    return 1;
}

int M11_Dm1ModernProgressiveCursorRequested(const M11_GameViewState *view,const uint8_t *indexed)
{
    static uint8_t restored[320*200];
    int x,y,w,h;
    unsigned type,subtype;
    GemGlints glints;
    return view&&indexed&&dm1_modern_scene_requested(view->presentationMode,
        getenv("FIRESTAFF_DM1_MODERN_3D"))&&
        M11_GameView_Dm1ModernLeaderCursorFrame(view,indexed,restored,&x,&y,&w,&h,&type,&subtype)&&
        (m11_modern_hud_smooth_enabled()||
         ((type!=THING_TYPE_JUNK||subtype<26||subtype>28||
           gem_cursor_glints(view,subtype,w,h,&glints))&&
          type!=THING_TYPE_WEAPON&&dm1_modern_item_import_checked(type,subtype)!=NULL));
}

int M11_Dm1ModernProgressiveComposeForDisplay(const M11_GameViewState *view,
    const uint8_t *indexed,uint8_t *rgba,size_t capacity,int canvasScale,int sceneScale)
{
    static uint8_t clean[320*200];
    s_motion_meshes=s_motion_water=0;
    /* Draw the scene behind spells and explosions first. */
    s_effects.count=0;
    if(M11_GameView_LiftDm1ModernEffects(view,indexed,clean,M11_Dm1ModernCarvedStoneRequested() &&
           dm1_modern_backend_can_present(),&s_effects))indexed=clean;
    int ok=progressive_compose(view,indexed,rgba,capacity,canvasScale,sceneScale,NULL,NULL,NULL,1);
    M11_GameView_ReturnDm1ModernEffects(&s_effects);
    s_effects.count=0;
    if(!ok)M11_Dm1ModernProgressiveResetTemporal();
    return ok;
}

int M11_Dm1ModernProgressiveComposeAtScale(const M11_GameViewState *view,
    const uint8_t *indexed,uint8_t *rgba,size_t capacity,int scale,uint64_t *drawMask,
    uint64_t *itemMask,int *panelBound)
{
    M11_Dm1ModernProgressiveResetTemporal();
    return progressive_compose(view,indexed,rgba,capacity,scale,scale,drawMask,itemMask,panelBound,0);
}

int M11_Dm1ModernProgressiveComposeWithPanels(const M11_GameViewState *view,
    const uint8_t *indexed,uint8_t *rgba,size_t capacity,uint64_t *drawMask,
    uint64_t *itemMask,int *panelBound)
{
    return M11_Dm1ModernProgressiveComposeAtScale(view,indexed,rgba,capacity,4,
                                                 drawMask,itemMask,panelBound);
}

int M11_Dm1ModernProgressiveComposeWithObjects(const M11_GameViewState *view,
    const uint8_t *indexed,uint8_t *rgba,size_t capacity,uint64_t *creatureMask,
    uint64_t *itemMask)
{
    return M11_Dm1ModernProgressiveComposeWithPanels(
        view,indexed,rgba,capacity,creatureMask,itemMask,NULL);
}

int M11_Dm1ModernProgressiveComposeWithCreatures(const M11_GameViewState *view,
    const uint8_t *indexed,uint8_t *rgba,size_t capacity,uint64_t *drawMask)
{
    return M11_Dm1ModernProgressiveComposeWithObjects(
        view,indexed,rgba,capacity,drawMask,NULL);
}

int M11_Dm1ModernProgressiveCompose(const M11_GameViewState *view,
    const uint8_t *indexed,uint8_t *rgba,size_t capacity)
{
    return M11_Dm1ModernProgressiveComposeWithCreatures(
        view,indexed,rgba,capacity,NULL);
}
