/* ReDMCSB PROJEXPL.C F0217:490-506. C00 door material is
 * selected through the current map's DoorSet0/1 (DUNGEON.C F0174).
 * Dispatch a real C49 through a portcullis and a wooden door.
 * A key must collide after the passage roll.
 */
#include "csb_v1_runtime_pc34_compat.h"
#include "memory_combat_pc34_compat.h"
#include <stdio.h>
#include <string.h>
static void word(unsigned char *raw, int offset, unsigned value) {
    raw[offset]=(unsigned char)value; raw[offset+1]=(unsigned char)(value>>8);
}
static int run(int set, int subtype, int expect_pass, int corridor) {
    static CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData d;
    unsigned char raw[200]={0};
    struct ProjectileCreateInput_Compat input;
    struct TimelineEvent_Compat first;
    struct DM1_Event_V1 event;
    int slot=-1, ok=1;
    memset(&d,0,sizeof(d));
    d.level_count=1; d.level_widths[0]=3; d.level_heights[0]=3;
    d.square_bytes=1; d.raw_data=raw; d.raw_size=sizeof(raw);
    d.square_first_thing_base=100; d.square_first_thing_count=1;
    d.thing_data_bases[0]=140; d.thing_type_counts[0]=1;
    d.thing_data_bases[10]=144; d.thing_type_counts[10]=1;
    d.map_door_set0[0]=set;
    for(int i=0;i<9;i++) raw[i]=0x20;
    raw[3]=0x94; /* (1,0) closed door, has Thing */
    word(raw,78,0); word(raw,100,0);
    word(raw,140,0xfffe); word(raw,142,0);
    word(raw,144,0xfffe); word(raw,146,(unsigned)subtype);
    csb_v1_runtime_init(&p,NULL);
    p.chaos_magic.magic_initialized=1; p.dungeon_handle=&d;
    p.variant_id=CSB_V1_VARIANT_ST20_EN;
    p.csbwin_random_seed_valid=1; p.csbwin_random_seed=1;
    p.party_x=p.party_y=2;
    memset(&input,0,sizeof(input));
    input.category=PROJECTILE_CATEGORY_KINETIC;
    input.subtype=PROJECTILE_SUBTYPE_KINETIC_ARROW;
    input.ownerKind=PROJECTILE_OWNER_CHAMPION;
    input.mapIndex=0; input.mapX=1; input.mapY=corridor ? 1 : 0;
    input.cell=3; input.direction=0;
    input.kineticEnergy=250; input.attack=250; input.launcherStrength=250;
    input.stepEnergy=1; input.associatedThing=10<<10;
    if(!F0810_PROJECTILE_Create_Compat(&input,&p.projectiles,&slot,&first)) {ok=0;goto done;}
    p.projectiles.entries[slot].firstMoveGraceFlag=0;
    memset(&event,0,sizeof(event)); event.type=DM1_EVENT_MOVE_PROJECTILE;
    event.map_time=DM1_MAP_TIME_MAKE(0,first.fireAtTick);
    event.priority=(unsigned char)first.aux0;
    event.b_mapX=(unsigned char)first.mapX; event.b_mapY=(unsigned char)first.mapY;
    event.c_cell=(unsigned char)first.cell; event.c_effect=(unsigned char)first.aux3;
    if(csb_v1_runtime_add_timeline_event(&p,&event)<0) {ok=0;goto done;}
    p.game_time=first.fireAtTick; p.timeline_queue.gameTick=p.game_time;
    if(csb_v1_runtime_tick_v1(&p)!=1) {ok=0;goto done;}
    {
        int passed=p.projectiles.count==1 &&
            p.projectiles.entries[slot].reserved3 &&
            p.projectiles.entries[slot].cell==0 &&
            p.projectiles.entries[slot].mapX==1 &&
            p.projectiles.entries[slot].mapY==(corridor ? 1 : 0);
        printf("set=%d subtype=%d icon=%d slots=%x passed=%d expected=%d rng=%u\n",
            set,subtype,csb_v1_runtime_object_icon_index(&p,10<<10),
            csb_v1_runtime_object_allowed_slots(&p,10<<10),passed,expect_pass,
            p.csbwin_random_seed);
        ok=passed==expect_pass;
        if (expect_pass && !corridor) {
            struct RngState_Compat rng = {1};
            (void)F0732_COMBAT_RngRandom_Compat(&rng,128);
            if (p.csbwin_random_seed != rng.seed) {
                fprintf(stderr,"FAIL non-key passage must consume exactly RANDOM128\n");
                ok=0;
            }
        }
        if (corridor && p.csbwin_random_seed != 1) ok=0;
    }
done:
    p.dungeon_handle=NULL; csb_v1_runtime_cleanup(&p); return ok;
}
int main(void) {
    /* The junk subtype is selected from the source object-info icon table. */
    CSB_V1_RuntimeProfile p; CSB_V1_DungeonData d; unsigned char raw[160]={0};
    int key=-1, nonkey=-1;
    memset(&p,0,sizeof(p)); memset(&d,0,sizeof(d));
    d.raw_data=raw; d.raw_size=sizeof(raw); d.square_bytes=1;
    d.thing_data_bases[10]=144; d.thing_type_counts[10]=1; p.dungeon_handle=&d;
    for(int i=0;i<=52;i++) {
        word(raw,146,(unsigned)i);
        int icon=csb_v1_runtime_object_icon_index(&p,10<<10);
        if(icon==176) key=i;
        if(icon==8 && (csb_v1_runtime_object_allowed_slots(&p,10<<10)&0x100)) nonkey=i;
    }
    if(nonkey<0) for(int i=0;i<=52;i++) {
        word(raw,146,(unsigned)i);
        int icon=csb_v1_runtime_object_icon_index(&p,10<<10);
        if(icon>=0 && (icon<176 || icon>191) &&
           (csb_v1_runtime_object_allowed_slots(&p,10<<10)&0x100)) {nonkey=i;break;}
    }
    if(key<0 || nonkey<0) {fprintf(stderr,"missing key=%d nonkey=%d\n",key,nonkey);return 1;}
    int ok=run(0,nonkey,1,0);
    ok &= run(0,key,0,0);
    ok &= run(1,nonkey,0,0);
    ok &= run(1,nonkey,1,1); /* Corridor flip before a wooden door. */
    return !ok;
}
