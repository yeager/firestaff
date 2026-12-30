#include "dm1_modern_item_mesh.h"
#include "dm1_modern_scene.h"
#include "vga_palette_pc34_compat.h"
#include <math.h>
#include "m11_game_view.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "dm1_v1_viewport_floor_ceiling_items_pc34_compat.h"
int dm1_modern_item_identity(const struct DungeonThings_Compat *t,
    unsigned short thing,int graphic,unsigned *outType,unsigned *outSubtype)
{
    unsigned type=THING_GET_TYPE(thing),i=THING_GET_INDEX(thing),sub;
    if(!t||!outType||!outSubtype||graphic<=0)return 0;
    switch(type){
    case THING_TYPE_WEAPON:
        if(!t->weapons||t->weaponCount<=0||i>=(unsigned)t->weaponCount)return 0;
        sub=t->weapons[i].type;break;
    case THING_TYPE_ARMOUR:
        if(!t->armours||t->armourCount<=0||i>=(unsigned)t->armourCount)return 0;
        sub=t->armours[i].type;break;
    case THING_TYPE_SCROLL:
        if(!t->scrolls||t->scrollCount<=0||i>=(unsigned)t->scrollCount)return 0;
        sub=0;break;
    case THING_TYPE_POTION:
        if(!t->potions||t->potionCount<=0||i>=(unsigned)t->potionCount)return 0;
        sub=t->potions[i].type;break;
    case THING_TYPE_CONTAINER:
        if(!t->containers||t->containerCount<=0||i>=(unsigned)t->containerCount)return 0;
        sub=t->containers[i].type;break;
    case THING_TYPE_JUNK:
        if(!t->junks||t->junkCount<=0||i>=(unsigned)t->junkCount)return 0;
        sub=t->junks[i].type;break;
    default:return 0;
    }
    /* F0115 C2548 uses G499 for the chest alcove image, while C2500
     * uses G498. The raw container subtype must agree in both lanes. */
    if(type==THING_TYPE_CONTAINER&&
       dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=(int)sub)return 0;
    /* The Elven Doublet and Huke have distinct F0033 icons. */
    if(type==THING_TYPE_ARMOUR&&dm1_modern_elven_garment_icon(sub)>=0){
        int icon=dm1_modern_elven_garment_icon(sub);
        if(dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=(int)sub||
           dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=icon)return 0;
    }
    /* DUNGEON.C G0237:159,162,169-170, OBJECT.C F0033:147-213.
     * The Kirtle and Tunic are torso rows. The Gunna and Blue Pants
     * occupy the leg slot despite sharing their G568 floor graphic. */
    if(type==THING_TYPE_ARMOUR&&dm1_modern_blue_garment_icon(sub)>=0){
        unsigned slots=(sub==9u||sub==20u)?0x0408u:0x0410u;
        if(dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=(int)sub||
           dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=dm1_modern_blue_garment_icon(sub)||
           dm1_v1_dungeon_get_object_allowed_slots_pc34(t,thing)!=slots)return 0;
    }
    /* DUNGEON.C G0237:156,158,161,171-172 and OBJECT.C F0033:147-213.
     * Only the Ghi occupies the torso among these folded G523 rows.
     * The two robe bodies and Silk Shirt retain their own models. */
    if(type==THING_TYPE_ARMOUR&&dm1_modern_folded_robe_icon(sub)>=0&&
       (dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=(int)sub||
        dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=dm1_modern_folded_robe_icon(sub)||
        dm1_v1_dungeon_get_object_allowed_slots_pc34(t,thing)!=(sub==21u?0x0408u:0x0410u)))return 0;
    /* DUNGEON.C G0237:160. Several torso and leg rows share G523. */
    if(type==THING_TYPE_ARMOUR&&sub==10u&&
       (dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=10||
        dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=70||
        dm1_v1_dungeon_get_object_allowed_slots_pc34(t,thing)!=0x0408u))return 0;
    /* F0033 selects the two G523 robe-body inventory icons. */
    if(type==THING_TYPE_ARMOUR&&(sub==5u||sub==7u)){
        int icon=sub==5u?67:68;
        if(dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=(int)sub ||
           dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=icon)return 0;
    }
    /* PC34 G0237 separates leg, foot and torso mail despite the same G518. */
    if(type==THING_TYPE_ARMOUR&&dm1_modern_floor_mail_icon(sub)>=0){
        unsigned slots=sub==37u?0x0420u:sub==54u?0x0408u:0x0410u;
        if(dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=(int)sub||
           dm1_v1_dungeon_get_object_allowed_slots_pc34(t,thing)!=slots||
           dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=dm1_modern_floor_mail_icon(sub))return 0;
    }
    /* F0033 selects the Mail Aketon and Mithral Aketon icons. */
    if(type==THING_TYPE_ARMOUR&&(sub==32u||sub==34u)){
        int icon=sub==32u?75:76;
        if(dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=(int)sub ||
           dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=icon)return 0;
    }
    /* PC34 Leg Plate, the two named poleyns and Powertowers share G521. */
    if(type==THING_TYPE_ARMOUR&&dm1_modern_leg_plate_icon(sub)>=0&&
       (dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=(int)sub||
        dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=dm1_modern_leg_plate_icon(sub)))return 0;
    /* DUNGEON.C G0237:191,196,201 and F0033 select the three G555 icons. */
    if(type==THING_TYPE_ARMOUR&&(sub==41u||sub==46u||sub==51u)){
        int icon=sub==41u?116:sub==46u?117:118;
        if(dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=(int)sub ||
           dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=icon)return 0;
    }
    /* F0033 selects distinct icons for the three G519 torso plates. */
    if(type==THING_TYPE_ARMOUR&&(sub==39u||sub==44u||sub==49u)){
        int icon=sub==39u?77:sub==44u?78:79;
        if(dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=(int)sub ||
           dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=icon)return 0;
    }
    /* DUNGEON.C G0237:150-152,167 and OBJECT.C F0033:147-213.
     * Cape and Cloak of Night can occupy neck or torso. The two leg garments
     * also use G522 (DUNVIEW.C G0209:1446). */
    if(type==THING_TYPE_ARMOUR&&dm1_modern_folded_hide_icon(sub)>=0&&
       (dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=(int)sub||
        dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=dm1_modern_folded_hide_icon(sub)||
        dm1_v1_dungeon_get_object_allowed_slots_pc34(t,thing)!=(sub<=1u?0x040cu:0x0410u)))return 0;
    /* F0141/F0033 select icon 72 for the G522 leather jerkin. */
    if(type==THING_TYPE_ARMOUR&&sub==16u){
        int icon=72;
        if(dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=(int)sub ||
           dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=icon)return 0;
    }
    /* DUNGEON.C G0237:207 and OBJECT.C F0033:147-213 select icon 196
     * for the last PC34 armour row, the G583 halter. */
    if(type==THING_TYPE_ARMOUR&&sub==57u&&
       (dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=57||
        dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=196))return 0;
    /* DUNGEON.C G0237:173-174, OBJECT.C F0033:147-213. Calista and
     * Crown of Nerra have the same aspect but different icon rows. */
    if(type==THING_TYPE_ARMOUR&&(sub==23u||sub==24u)&&
       (dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=(int)sub||
        dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=(int)sub+80))return 0;
    /* OBJECT.C F0033:147-213. Require the exact icon even though the
     * helmets share G551 and shields share G509 or G553. */
    if(type==THING_TYPE_ARMOUR){
        int icon=dm1_modern_closed_helmet_icon(sub);
        if(icon<0)icon=dm1_modern_shield_icon(sub);
        if(icon>=0&&(dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=(int)sub||
           dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=icon))return 0;
    }
    /* F0033 selects distinct inventory icons for the four G508 helmet rows. */
    if(type==THING_TYPE_ARMOUR&&(sub==25u||sub==26u||sub==27u||sub==36u)){
        int icon=sub==36u?99:(int)sub+71;
        if(dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=(int)sub ||
           dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=icon)return 0;
    }
    /* F0141/F0033 select the PC34 footwear icons from G0237. Require
     * the raw subtype and icon as well as the decoded armour record. */
    if(type==THING_TYPE_ARMOUR){
        int icon=sub==4u?114:sub==18u?113:sub==15u?119:
                 sub==56u?194:sub==3u?112:-1;
        if(icon>=0 && (dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=(int)sub ||
           dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=icon))return 0;
    }
    /* The waterskin's inventory icon changes with the raw charge bits,
     * while its floor graphic remains G505. F0141/F0033 own both decisions.
     * Reject a stale decoded mirror before selecting the shared mesh. */
    if(type==THING_TYPE_JUNK&&sub==1u){
        int icon=dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0);
        if(dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=1||
           (icon!=8&&icon!=9))return 0;
    }
    /* F0033 can select either equipped icon for each amulet. Both
     * subtypes retain G514 as their floor graphic. */
    if(type==THING_TYPE_JUNK&&(sub==2u||sub==3u)){
        int icon=dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0);
        int base=sub==2u?10:12;
        if(dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=(int)sub||
           (icon!=base&&icon!=base+1))return 0;
    }
    /* DUNGEON.C G0237:245-246. Gem of Ages and Ekkhard Cross share
     * G514 on the floor but retain distinct fixed icons 120 and 121. */
    if(type==THING_TYPE_JUNK&&(sub==37u||sub==38u)&&
       (dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=(int)sub||
        dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=(int)sub+83))return 0;
    /* F0033 icons 125..127 identify SAR, silver and gold. Silver uses
     * G582 on the floor, while SAR and gold share G503. */
    if(type==THING_TYPE_JUNK&&sub>=6u&&sub<=8u){
        int icon=dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0);
        if(dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=(int)sub||
           icon!=(int)(sub+119u))return 0;
    }
    /* DUNGEON.C G0237:217-232 and OBJECT.C F0033:147-213. The raw
     * subtype distinguishes keys sharing the same floor silhouette. */
    if(type==THING_TYPE_JUNK&&sub>=9u&&sub<=24u&&
       (dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=(int)sub||
        dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=(int)sub+167))return 0;
    /* F0033 selects boulder icon 128 for the G575 rock. */
    if(type==THING_TYPE_JUNK&&sub==25u&&
       (dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=25||
        dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=128))return 0;
    /* F0033 rotates the compass inventory icon with party direction.
     * The floor remains G533. Validate the raw subtype before binding. */
    if(type==THING_TYPE_JUNK&&sub==0u&&
       (dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=0||
        dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=0))return 0;
    /* DUNGEON.C G0237:254 and OBJECT.C F0033 select icon 137. */
    if(type==THING_TYPE_JUNK&&sub==46u&&
       (dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=46||
        dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=137))return 0;
    /* DUNGEON.C G0237:258 and OBJECT.C F0033 select Magnifier icon 193. */
    if(type==THING_TYPE_JUNK&&sub==50u&&
       (dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=50||
        dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=193))return 0;
    /* PC34 DUNGEON.C G0237:255,259 and OBJECT.C F0033:147-213. */
    if(type==THING_TYPE_JUNK&&(sub==47u||sub==51u)&&
       (dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=(int)sub||
        dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=(sub==47u?138:197)))return 0;
    /* F0033 selects rope icon 136. Its raw subtype must agree with the
     * decoded Thing before replacing the G571 floor graphic. */
    if(type==THING_TYPE_JUNK&&sub==45u&&
       (dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=45||
        dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=136))return 0;
    /* DUNGEON.C G0237:247-249 and OBJECT.C F0033:147-213. */
    if(type==THING_TYPE_JUNK&&sub>=39u&&sub<=41u&&
       (dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=(int)sub||
        dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=(int)sub+83))return 0;
    /* DUNGEON.C G0237:250-252 and OBJECT.C F0033:147-213 select
     * icons 132-134 for the magical boxes and Mirror of Dawn. */
    if(type==THING_TYPE_JUNK&&(sub>=42u&&sub<=44u)&&
       (dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=(int)sub||
        dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=(int)sub+90))return 0;
    if(type==THING_TYPE_JUNK&&dm1_modern_floor_find_icon(sub)>=0&&
       (dm1_v1_dungeon_get_object_subtype_pc34(t,thing)!=(int)sub||
        dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,0)!=dm1_modern_floor_find_icon(sub)))return 0;
    unsigned expected=dm1_item_sprite_index(type,sub);
    if(!expected || (expected!=(unsigned)graphic &&
       !(type==THING_TYPE_CONTAINER&&sub==0u&&expected==498u&&graphic==499)))return 0;
    *outType=type;*outSubtype=sub;return 1;
}

void dm1_modern_apply_floor_palette(Dm1ModernPrimitive *p,
    const M11_Dm1FloorItemHostPresentationReceipt *item,int level)
{
    /* PC34 F0115 and F0129 use G0213 on the two farthest scale steps.
     * G580's white upper (15) becomes grey (13). Its gold trim (11)
     * keeps its index. Transfer the neutral ratio to linear albedo,
     * leaving reflections and the original draw pixels intact. */
    p->sourceItemNeutralLoss=0;
    if(!p->sourceItemMesh || p->sourceItemType!=THING_TYPE_ARMOUR ||
       p->sourceItemSubtype!=56u || item->graphicsId!=580 ||
       item->sourceZone!=2500 || item->assetWidth!=48 || item->assetHeight!=28 ||
       item->sourcePaletteIndex!=2 ||
       (item->sourceScaleUnits!=14 && item->sourceScaleUnits!=12) ||
       (unsigned)level>=VGA_PALETTE_PC34_BRIGHTNESS_LEVELS)return;
    const unsigned char (*rgb)[3]=G9010_auc_VgaPaletteAll_Compat[level];
    float gain=(float)rgb[DM1_FloorOrnPalette_D3[15]][0]/rgb[15][0];
    p->sourceItemNeutralLoss=(uint8_t)(255.0f*(1.0f-powf(gain,2.2f))+0.5f);
}

/* Measure the off-axis extent against the two rays through the sides
 * of the PC34 rectangle. A near handle or loose end projects outwards. */
static int floor_projected_span(const M11_Dm1FloorItemHostPresentationReceipt *item,
    unsigned type,unsigned subtype,float *lo,float *hi)
{
    if(item->destinationW<=0)return 0;
    const DM1ModernItemImport *asset=dm1_modern_floor_item_import_checked(type,subtype);
    if(!asset)return 0;
    float left=item->destinationX-112.0f,right=left+item->destinationW;
    *lo=INFINITY;*hi=-INFINITY;
    for(unsigned i=0;i<asset->rest->vertexCount;i++){
        const DM1ModernCreatureVertex *v=asset->rest->vertices+i;
        float x=item->sourceMirrored?-v->x:v->x;
        float z=v->z*tanf(0.55f)/112.0f;
        *lo=fminf(*lo,x+z*left);*hi=fmaxf(*hi,x+z*right);
    }
    return 1;
}

void dm1_modern_bind_floor_mesh(Dm1ModernPrimitive *p,
    const M11_Dm1FloorItemHostPresentationReceipt *item,
    unsigned type,unsigned subtype,int direction)
{
    int fold=type==THING_TYPE_ARMOUR&&item->sourceZone==2500;
    int shirt=fold&&(subtype==32u||subtype==34u||subtype==54u);
    if(fold)subtype=dm1_modern_folded_twin(item->graphicsId,subtype);
    /* ReDMCSB DUNVIEW.C F0115 draws front graphics for all four cells.
     * Keep the full receipt for visibility and source-writer validation. */
    p->sourceItemMesh=1u;
    p->sourceItemType=(uint8_t)type;
    p->sourceItemSubtype=(uint8_t)subtype;
    p->sourceItemFacing=(uint8_t)((direction+2)&3);
    p->sourceItemMirror=0;
    p->sourceItemNeutralLoss=0;
    p->sourceItemDisplayTilt=0;
    p->sourceItemGreavesFloor=0;
    p->creatureDrawSequence=item->drawSequence;
    p->sourceMaskX=(int16_t)item->destinationX;
    p->sourceMaskY=(int16_t)item->destinationY;

    if(type==THING_TYPE_WEAPON){
        p->sourceItemMesh=(uint8_t)dm1_modern_fit_floor_weapon(p,(unsigned)item->graphicsId,
            item->sourceZone,item->assetWidth,item->assetHeight,item->sourceMirrored);
        return;
    }
    if(type==THING_TYPE_ARMOUR&&dm1_modern_fit_floor_armour(p,(unsigned)item->graphicsId,
        item->sourceZone,item->assetWidth,item->assetHeight,item->sourceMirrored))return;
    /* DUNVIEW.C G0209:1481-1482,1487 and F0115:4922-4933. */
    if(type==THING_TYPE_JUNK&&((subtype>=39u&&subtype<=41u)||subtype==44u)){
        int moon=subtype==39u,mirror=subtype==44u;
        if(item->sourceZone!=2500||item->graphicsId!=(mirror?563:moon?557:558)||
           item->assetWidth!=(mirror?30:16)||item->assetHeight!=(mirror?13:moon?8:7)){
            p->sourceItemMesh=0;
            return;
        }
        p->sourceItemMirror=(uint8_t)!!item->sourceMirrored;
        return;
    }
    /* DUNVIEW.C G0209:1497 and F0115:4922-4933. G573 is 16 by 15
     * including the isolated sparks. Preserve the full draw rectangle. */
    if(type==THING_TYPE_JUNK&&(subtype==47u||subtype==51u)){
        if(item->sourceZone!=2500||item->graphicsId!=573||
           item->assetWidth!=16||item->assetHeight!=15){
            p->sourceItemMesh=0;
            return;
        }
        p->sourceItemMirror=(uint8_t)!!item->sourceMirrored;
        return;
    }
    /* F0115 C2500. G517 and G561 differ in color and native height. */
    if(type==THING_TYPE_JUNK&&subtype>=9u&&subtype<=24u){
        int gold=subtype>=17u;
        if(item->sourceZone!=2500||item->graphicsId!=(gold?561:517)||
           item->assetWidth!=16||item->assetHeight!=(gold?5:4)){
            p->sourceItemMesh=0;
            return;
        }
        p->sourceItemMirror=(uint8_t)!!item->sourceMirrored;
        p->height=p->width*DM1_MODERN_KEY_HEIGHT_RATIO;
        p->y+=0.5f*p->height;
        p->previousY=p->y;
        return;
    }
    /* DUNVIEW.C G0209:1496,1501 and F0115:4922-4933. G572 spans
     * columns 2..11 of 16. G577 points towards the lower left. */
    if(type==THING_TYPE_JUNK&&(subtype==46u||subtype==50u)){
        int foot=subtype==46u;
        if(item->sourceZone!=2500||item->sourceZoneRow!=8||
           item->graphicsId!=(foot?572:577)||item->assetWidth!=(foot?16:17)||
           item->assetHeight!=(foot?7:9)){
            p->sourceItemMesh=0;
            return;
        }
        static const int rightX[4]={1,0,-1,0},rightZ[4]={0,1,0,-1};
        float pixel=p->width/item->assetWidth;
        float side=0;
        if(foot){
            /* Both D1C views occupy seven of ten projected columns.
             * Fit that span and centre the pad and ring at column 4. */
            float lo,hi,scale=pixel;
            side=(item->sourceMirrored?1.4f:-1.4f)*pixel;
            if(floor_projected_span(item,type,subtype,&lo,&hi) && hi>lo){
                scale*=11.2f/(hi-lo);
                side-=0.5f*(lo+hi)*scale;
            }
            p->width=DM1_MODERN_RABBIT_FOOT_DIAMETER*scale;
            p->height=4.90f*pixel;
            p->y+=0.29f*pixel;
        }else{
            /* Keep the grip inside the original frame when perspective
             * widens the diagonal. The upright bezel retains its height. */
            float lo,hi,scale=pixel;
            if(floor_projected_span(item,type,subtype,&lo,&hi) && hi-lo>17.0f){
                scale*=17.0f/(hi-lo);
                side=-0.5f*(lo+hi)*scale;
            }
            p->width=31.552961f*scale;
            p->height=5.3792f*pixel;
            p->y+=0.42f*pixel;
        }
        p->x+=side*rightX[direction&3];p->z+=side*rightZ[direction&3];
        p->sourceItemMirror=(uint8_t)!!item->sourceMirrored;
        p->previousX=p->x;p->previousY=p->y;p->previousZ=p->z;
        return;
    }
    /* F0115, C2500 D1C. The Bob exports use source pixels. The
     * renderer fits their XZ diameter, not the graphic's native width. */
    if(type==THING_TYPE_JUNK&&dm1_modern_floor_find_icon(subtype)>=0){
        static const struct { int graphic,w,h; float diameter,rise,lift; } fits[]={
            {539,48,14,48.186409f,5.91f,1.5f},{540,80,20,79.311936f,10.3f,1.25f},
            {574,15,9,DM1_MODERN_CHOKER_DIAMETER,DM1_MODERN_CHOKER_RISE,0},{576,15,8,14.752912f,4.092482f,0.35f}
        };
        unsigned i=subtype==4?0:subtype==48?2:subtype==49?3:1;
        if(item->sourceZone!=2500||item->sourceZoneRow!=8||
           item->graphicsId!=fits[i].graphic||item->assetWidth!=fits[i].w||
           item->assetHeight!=fits[i].h){
            p->sourceItemMesh=0;
            return;
        }
        float pixel=p->width/fits[i].w;
        /* G539/540/574/576 show the upper face. Reuse the 55 degree
         * pitch and register the crest against the native D1C mask. */
        p->width=fits[i].diameter*pixel;
        p->sourceItemDisplayTilt=1;
        p->height=fits[i].rise*pixel;
        p->y+=pixel*fits[i].lift;
        p->previousY=p->y;
        p->sourceItemMirror=(uint8_t)!!item->sourceMirrored;
        return;
    }
    /* G575 is the 23x14 boulder. Its Bob geometry sits on the floor. */
    if(type==THING_TYPE_JUNK&&subtype==25u&&item->graphicsId==575&&
       item->assetWidth==23&&item->assetHeight==14){
        p->sourceItemMirror=(uint8_t)!!item->sourceMirrored;
        return;
    }
    /* The 55x26 leg plates are fitted to the C2500 D1C floor view. */
    if(type==THING_TYPE_ARMOUR&&dm1_modern_leg_plate_icon(subtype)>=0){
        if(item->sourceZone!=2500||item->sourceZoneRow!=8||item->graphicsId!=521||
           item->assetWidth!=55||item->assetHeight!=26){
            p->sourceItemMesh=0;
            return;
        }
        dm1_modern_fit_floor_leg_plate(p);
        p->sourceItemMirror=(uint8_t)!!item->sourceMirrored;
        return;
    }
    if(type==THING_TYPE_ARMOUR&&dm1_modern_elven_garment_icon(subtype)>=0){
        if(item->sourceZone!=2500||item->graphicsId!=506||
           item->assetWidth!=64||item->assetHeight!=16){
            p->sourceItemMesh=0;
            return;
        }
        p->sourceItemMirror=(uint8_t)!!item->sourceMirrored;
        /* DUNVIEW.C F0115:4923-4932. Fit the G506 flap in the two
         * centre views. Its apparent depth grows with the angle below
         * the horizon (row 101). At D0C the bottom is at row 164. */
        if(item->sourceZoneRow==11||item->sourceZoneRow==8){
            float bottom=(float)item->destinationY+item->destinationH;
            float tilt=fminf(1.0f,fmaxf(0.0f,(bottom-101.0f)/63.0f));
            p->y+=p->height*(2.15f/16.0f)*tilt;
            p->previousY=p->y;
            p->height*=1.0f-0.40f*tilt;
        }
        return;
    }
    /* The open roll projects toward the viewer. Keep its bottom
     * aligned with the last opaque row of the native 61x18 G568. */
    if(type==THING_TYPE_ARMOUR&&dm1_modern_blue_garment_icon(subtype)>=0){
        if(item->sourceZone!=2500||item->graphicsId!=568||
           item->assetWidth!=61||item->assetHeight!=18){
            p->sourceItemMesh=0;
            return;
        }
        p->sourceItemMirror=(uint8_t)!!item->sourceMirrored;
        p->y+=p->height*(1.75f/18.0f);
        p->previousY=p->y;
        p->height*=11.5f/18.0f;
        return;
    }
    /* PC34 DUNVIEW.C F0115:4922-4933. The near folds of the
     * G523 and G522 garments complete the 64x16 outline. */
    if(type==THING_TYPE_ARMOUR&&(dm1_modern_folded_robe_icon(subtype)>=0||
                                 dm1_modern_folded_hide_icon(subtype)>=0||subtype==10u)){
        int hide=dm1_modern_folded_hide_icon(subtype)>=0;
        if(item->sourceZone!=2500||item->graphicsId!=(hide?522:523)||
           item->assetWidth!=64||item->assetHeight!=16){
            p->sourceItemMesh=0;
            return;
        }
        p->sourceItemMirror=(uint8_t)!!item->sourceMirrored;
        if(subtype!=10u){
            /* The folded hems extend farther toward the viewer than the
             * Silk Shirt cuff. Fit them to the last row of G522/G523. */
            p->y+=p->height*(1.75f/16.0f);
            p->previousY=p->y;
        }
        p->height*=10.0f/16.0f;
        return;
    }
    /* G523 is a flattened 64x16 robe. */
    if(type==THING_TYPE_ARMOUR&&(subtype==5u||subtype==7u)&&
       item->graphicsId==523&&item->assetWidth==64&&item->assetHeight==16){
        p->sourceItemMirror=(uint8_t)!!item->sourceMirrored;
        return;
    }
    if(type==THING_TYPE_ARMOUR&&dm1_modern_floor_mail_icon(subtype)>=0){
        if(item->sourceZone!=2500||(item->sourceZoneRow!=8&&!shirt)||item->graphicsId!=518||
           item->assetWidth!=59||item->assetHeight!=21){
            p->sourceItemMesh=0;
            return;
        }
        if(subtype!=54u){
            /* Keep the D1C floor anchor. The common transform fits
             * a bounding circle. Compensate for the leggings' folded
             * depth so the raised cuffs span the full G518 image. */
            float ratio=dm1_modern_lower_mail_height(subtype);
            p->y+=0.5f*(ratio-1.0f)*p->height;
            p->previousY=p->y;
            p->height*=ratio;
            if(subtype!=37u)p->width*=1.104f;
        }
        p->sourceItemMirror=(uint8_t)!!item->sourceMirrored;
        return;
    }
    /* G518 is a flattened 59x21 mail shirt. */
    if(type==THING_TYPE_ARMOUR&&(subtype==32u||subtype==34u)&&
       item->graphicsId==518&&item->assetWidth==59&&item->assetHeight==21){
        p->sourceItemMirror=(uint8_t)!!item->sourceMirrored;
        return;
    }
    /* DUNVIEW.C F0115:4820-5075 selects the C2500 floor aspect. */
    if(type==THING_TYPE_ARMOUR&&(subtype==41u||subtype==46u||subtype==51u)){
        if(item->graphicsId==555&&item->assetWidth==64&&item->assetHeight==25){
            p->sourceItemMirror=(uint8_t)!!item->sourceMirrored;
            if(item->sourceZone==2500&&item->destinationW==p->sprite.width&&
               item->destinationH==p->sprite.height&&dm1_modern_fit_floor_greaves(p))return;
        }
        if(subtype==41u)p->sourceItemMesh=0;
        return;
    }
    /* G519 is a flattened 59x25 plate. The shared mesh is oriented
     * toward the camera with the long axis horizontal. */
    if(type==THING_TYPE_ARMOUR&&(subtype==39u||subtype==44u||subtype==49u)&&
       item->graphicsId==519&&item->assetWidth==59&&item->assetHeight==25){
        p->sourceItemMirror=(uint8_t)!!item->sourceMirrored;
        return;
    }
    /* G522 is a flattened 64x16 garment. The shared mesh is oriented
     * toward the camera with the long axis horizontal. */
    if(type==THING_TYPE_ARMOUR&&subtype==16u&&
       item->graphicsId==522&&item->assetWidth==64&&item->assetHeight==16){
        p->sourceItemMirror=(uint8_t)!!item->sourceMirrored;
        return;
    }

    /* The chain lies flat and its two raised settings face up. */
    if(type==THING_TYPE_ARMOUR&&subtype==57u){
        if(item->graphicsId!=583||item->assetWidth!=55||item->assetHeight!=17){
            p->sourceItemMesh=0;
            return;
        }
        p->height=p->width*DM1_MODERN_HALTER_HEIGHT_RATIO;
        p->y+=0.5f*p->height;
        p->previousY=p->y;
        p->sourceItemMirror=(uint8_t)!!item->sourceMirrored;
        return;
    }
    /* G552 includes the visible inside of the circlet. Use only its
     * physical height for the upright ring and keep its bottom anchored. */
    if(type==THING_TYPE_ARMOUR&&(subtype==23u||subtype==24u)){
        if(item->graphicsId!=552||item->assetWidth!=23||item->assetHeight!=14){
            p->sourceItemMesh=0;
            return;
        }
        float oldHeight=p->height;
        p->height=p->width*(6.32f/21.0f);
        p->y+=0.5f*(p->height-oldHeight);
        p->previousY=p->y;
        p->sourceItemMirror=(uint8_t)!!item->sourceMirrored;
        return;
    }
    /* G509 and G553 include the receding shield face and shadow. */
    int shieldIcon=type==THING_TYPE_ARMOUR?dm1_modern_shield_icon(subtype):-1;
    if(shieldIcon>=0){
        int roundShield=shieldIcon<=107;
        if(item->graphicsId!=(roundShield?553:509)||
           item->assetWidth!=(roundShield?57:70)||item->assetHeight!=(roundShield?23:20)){
            p->sourceItemMesh=0;
            return;
        }
        dm1_modern_shield_size(shieldIcon,&p->width,&p->height);
        p->y+=0.5f*p->height;
        p->previousY=p->y;
        p->sourceItemMirror=(uint8_t)!!item->sourceMirrored;
        return;
    }
    /* The visor faces left in the 34x20 G551 source. */
    if(type==THING_TYPE_ARMOUR&&dm1_modern_closed_helmet_icon(subtype)>=0){
        if(item->graphicsId!=551||item->assetWidth!=34||item->assetHeight!=20){
            p->sourceItemMesh=0;
            return;
        }
        p->sourceItemMirror=(uint8_t)!!item->sourceMirrored;
        return;
    }
    /* G508 is 32x20. The cap and straps occupy the central 24 columns. */
    if(type==THING_TYPE_ARMOUR&&(subtype==25u||subtype==26u||
       subtype==27u||subtype==36u)&&item->graphicsId==508&&
       item->assetWidth==32&&item->assetHeight==20){
        float oldHeight=p->height;
        p->width*=24.0f/32.0f;
        p->height=p->width*(20.0f/24.0f);
        p->y+=0.5f*(p->height-oldHeight);
        p->sourceItemMirror=(uint8_t)!!item->sourceMirrored;
        p->previousY=p->y;
        return;
    }

    /* F0115 may mirror the footwear pair as a whole on side cells. */
    if(type==THING_TYPE_ARMOUR &&
       (subtype==3u||subtype==4u||subtype==15u||subtype==18u||subtype==56u)){
        /* G0209 G580 faces right before the F0115 flip. The shared
         * upright pair faces left in the DM1 floor camera. */
        p->sourceItemMirror=(uint8_t)(!!item->sourceMirrored ^ (subtype==56u));
        /* DUNVIEW.C F0115:4854. G554 shows the straps from above.
         * Fit the 5.94-unit arch and move the centre up one sole
         * thickness to compensate for the pitched toes. */
        if(subtype==3u && item->graphicsId==554 && item->sourceZone==2500 &&
           item->assetWidth==44 && item->assetHeight==16){
            p->height=p->width*(5.94f/44.0f);
            p->y+=p->width*(1.15f/44.0f);
            p->previousY=p->y;
            p->sourceItemDisplayTilt=DM1_MODERN_SANDAL_FLOOR_TILT;
        }
        return;
    }

    if(type==THING_TYPE_JUNK&&(subtype==37u||subtype==38u)&&
       (item->sourceZone!=2500||item->graphicsId!=514||
        item->assetWidth!=32||item->assetHeight!=9)){
        p->sourceItemMesh=0;
        return;
    }
    /* G514 is 32x9. The rightmost column is cast shadow. Retain the
     * chain and pendant and mirror their placement together. */
    if(type==THING_TYPE_JUNK&&(subtype==2u||subtype==3u||subtype==37u||subtype==38u)&&
       item->graphicsId==514&&item->assetWidth==32&&item->assetHeight==9){
        static const int rightX[4]={1,0,-1,0},rightZ[4]={0,1,0,-1};
        float side=p->width*(item->sourceMirrored?0.5f:-0.5f)/32.0f;
        p->x+=side*rightX[direction&3];p->z+=side*rightZ[direction&3];
        p->width*=31.0f/32.0f;
        p->height=p->width*(2.5f/31.0f);
        p->y+=0.5f*p->height;
        p->sourceItemMirror=(uint8_t)!!item->sourceMirrored;
        p->previousX=p->x;p->previousY=p->y;p->previousZ=p->z;
        return;
    }

    if(type==THING_TYPE_JUNK&&subtype==42u&&
       (item->sourceZone!=2500||item->graphicsId!=578||
        item->assetWidth!=15||item->assetHeight!=13)){
        p->sourceItemMesh=0;
        return;
    }
    /* DUNVIEW.C G0209:1486,1502 and F0115:4923-4932. In each
     * 15x13 image the case fills 13 columns and casts a two-column
     * shadow. Mirror the offset and lift the near corner to the last
     * row. The turned box's bounding circle spans the full 15 pixels. */
    if(type==THING_TYPE_JUNK&&((subtype==43u&&item->graphicsId==562)||
       (subtype==42u&&item->graphicsId==578))&&
       item->assetWidth==15&&item->assetHeight==13){
        static const int rightX[4]={1,0,-1,0},rightZ[4]={0,1,0,-1};
        float pixel=p->width/15.0f;
        float side=pixel*(item->sourceMirrored?0.9f:-0.9f);
        p->x+=side*rightX[direction&3];p->z+=side*rightZ[direction&3];
        float height=DM1_MODERN_FLOOR_BOX_HEIGHT*pixel;
        p->y+=0.5f*(height-p->height)+1.15f*pixel;
        p->height=height;
        p->sourceItemMirror=(uint8_t)!!item->sourceMirrored;
        p->previousX=p->x;p->previousY=p->y;p->previousZ=p->z;
        return;
    }

    /* DUNGEON.C G0237:253 and DUNVIEW.C G0209:1495 select G571.
     * Fit the stacked coil and let the loose tip reach the last row. */
    if(type==THING_TYPE_JUNK&&subtype==45u){
        if(item->graphicsId!=571||item->assetWidth!=32||item->assetHeight!=15){
            p->sourceItemMesh=0;
            return;
        }
        p->sourceItemMirror=(uint8_t)!!item->sourceMirrored;
        float pixel=p->width/32.0f;
        p->width=DM1_MODERN_FLOOR_ROPE_WIDTH*pixel;
        p->height=DM1_MODERN_FLOOR_ROPE_HEIGHT*pixel;
        p->y+=0.50f*pixel;
        float lo,hi;
        if(floor_projected_span(item,type,subtype,&lo,&hi)){
            static const int rightX[4]={1,0,-1,0},rightZ[4]={0,1,0,-1};
            float shift=-0.5f*(lo+hi)*p->width/DM1_MODERN_FLOOR_ROPE_DIAMETER;
            p->x+=rightX[direction&3]*shift;p->z+=rightZ[direction&3]*shift;
        }
        p->previousX=p->x;p->previousY=p->y;p->previousZ=p->z;
        return;
    }

    /* G533 is 16x7. Its asymmetric suspension loop follows the source
     * mirror. Use the authored case's physical depth for thickness. */
    if(type==THING_TYPE_JUNK&&subtype==0u&&item->graphicsId==533&&
       item->assetWidth==16&&item->assetHeight==7){
        p->sourceItemMirror=(uint8_t)!!item->sourceMirrored;
        p->height=p->width*(2.9327929f/15.388f);
        p->y+=0.5f*p->height;
        p->previousY=p->y;
        return;
    }

    /* G582 is 9x4. Its eight-column silver disc lies to the left of
     * the final cast-shadow column. Mirror the half-column offset too. */
    if(type==THING_TYPE_JUNK&&subtype==7u&&item->graphicsId==582&&
       item->assetWidth==9&&item->assetHeight==4){
        static const int rightX[4]={1,0,-1,0},rightZ[4]={0,1,0,-1};
        float side=p->width*(item->sourceMirrored?0.5f:-0.5f)/9.0f;
        p->x+=side*rightX[direction&3];p->z+=side*rightZ[direction&3];
        p->width*=8.0f/9.0f;
        p->y+=0.5f*p->height;
        p->previousX=p->x;p->previousY=p->y;p->previousZ=p->z;
        return;
    }

    /* G503 is 10x4. Column 0 is transparent and column 9 is
     * cast shadow. The eight-column coin is centered in the source
     * rectangle. Keep its full height, including the dark lower rim. */
    if(type==THING_TYPE_JUNK&&(subtype==6u||subtype==8u)&&
       item->graphicsId==503&&item->assetWidth==10&&item->assetHeight==4){
        p->width*=8.0f/10.0f;
        /* The shared coin is a horizontal solid. Anchor its lower face
         * at the source rectangle's projected floor center. */
        p->y+=0.5f*p->height;
        p->previousY=p->y;
        return;
    }

    /* G505's last two columns and last row are cast shadow. F0129
     * scales the complete 40x13 bitmap; keep the source mask unchanged. */
    if(type==THING_TYPE_JUNK&&subtype==1u&&item->graphicsId==505&&
       item->assetWidth==40&&item->assetHeight==13){
        static const int rightX[4]={1,0,-1,0},rightZ[4]={0,1,0,-1};
        float side=p->width*(item->sourceMirrored?1.0f:-1.0f)/40.0f;
        p->x+=side*rightX[direction&3];p->z+=side*rightZ[direction&3];
        p->y+=0.5f*p->height/13.0f;
        p->width*=38.0f/40.0f;p->height*=12.0f/13.0f;
        p->previousX=p->x;p->previousY=p->y;p->previousZ=p->z;
        return;
    }

    /* F0129 scales G500's 39x8 bitmap as a whole. Its rightward
     * cast shadow occupies seven columns and the bottom row. The rolled
     * parchment itself spans 32x7. Mirroring swaps the shadow side.
     * Keep the original receipt and source mask coordinates unchanged. */
    if(type==THING_TYPE_SCROLL&&subtype==0u&&item->graphicsId==500&&
       item->assetWidth==39&&item->assetHeight==8){
        static const int rightX[4]={1,0,-1,0},rightZ[4]={0,1,0,-1};
        float side=p->width*(item->sourceMirrored?3.5f:-3.5f)/39.0f;
        p->x+=side*rightX[direction&3];
        p->z+=side*rightZ[direction&3];
        p->y+=0.5f*p->height/8.0f;
        p->width*=32.0f/39.0f;
        p->height*=7.0f/8.0f;
        p->previousX=p->x;p->previousY=p->y;p->previousZ=p->z;
        return;
    }

    /* PC34 G525 cheese, G526 apple and all four flasks have four columns
     * of cast shadow to the right of the model. The apple's black stem
     * at y=0 belongs to the fruit, so keep its full height. */
    int food=type==THING_TYPE_JUNK &&
        ((subtype==29 && item->graphicsId==526 && item->assetWidth==19 && item->assetHeight==13) ||
         (subtype==32 && item->graphicsId==525 && item->assetWidth==29 && item->assetHeight==15));
    int flask=type==THING_TYPE_POTION && item->assetWidth==16 &&
        ((item->graphicsId==501 && item->assetHeight==18 && subtype>=6 && subtype<=15) ||
         (item->graphicsId==579 && item->assetHeight==18 && subtype==20) ||
         (item->graphicsId==566 && item->assetHeight==18 && subtype<=5) ||
         (item->graphicsId==567 && item->assetHeight==17 && subtype>=16 && subtype<=19));
    if(!food && !flask)return;
    /* F0129 scales and may mirror the full source rectangle. */
    static const int rightX[4]={1,0,-1,0},rightZ[4]={0,1,0,-1};
    float side=p->width*(item->sourceMirrored?2.0f:-2.0f)/item->assetWidth;
    p->x+=side*rightX[direction&3];
    p->z+=side*rightZ[direction&3];
    if(item->graphicsId==567)p->y+=0.5f*p->height/17.0f;
    p->width*=(item->assetWidth-4.0f)/item->assetWidth;
    if(flask && (item->graphicsId==566 || item->graphicsId==567))
        p->height*=16.0f/item->assetHeight;
    p->previousX=p->x;
    p->previousY=p->y;
    p->previousZ=p->z;
}
