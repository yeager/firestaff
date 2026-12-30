/* Original PC34 controlled approach, not a natural route to this puzzle.
 * IAIDO is recruited through C127/C040; his actual Katana is moved only by
 * inventory/pointer input. Only the party approach pose is controlled.
 * No object, sensor, tile, champion statistics, AI or RNG state is staged.
 * CLIKVIEW.C F0374:166-172 sends the removed G4055 Thing through F0267
 * from off-square. MOVESENS.C F0267:444-486 admits ordinary objects through
 * scope0/2/3 but rejects scope1; final floor C001/CLEAR56 closes the real pit.
 * The C14 case separately verifies levitation through the first arrival,
 * then this actual Katana's F0215 wall-impact landing and floor effect.
 * It does not establish all projectile/landing/teleporter combinations. */
#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "menu_input_m12.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
static unsigned char frame[320*200];
#define REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"FAIL %s: %s\n",label,m);goto done;}}while(0)
static unsigned short word(const unsigned char *p){return p[0]|((unsigned short)p[1]<<8);}
static int click(M11_GameViewState *s,int x,int y)
{
    M11_GameView_Draw(s,frame,320,200);
    int r=M11_GameView_HandlePointerButton(s,x,y,M11_DM1_MOUSE_MASK_LEFT);
    (void)M11_GameView_HandlePointerButtonRelease(s,x,y,M11_DM1_MOUSE_MASK_LEFT);
    /* The host loop polls the source command queue between clicks. */
    for(int poll=0;poll<8&&s->dm1V1MovementPipeline.commandQueue.count;poll++)
        (void)M11_GameView_PollDm1SourceCommands(s);
    return r!=M11_GAME_INPUT_IGNORED;
}
static int chain(M11_GameViewState *s,int m,int x,int y,unsigned short wanted)
{
    unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,m,x,y);
    for(int guard=0;guard<4096&&t!=THING_NONE&&t!=THING_ENDOFLIST;guard++) {
        if((t&0x3fff)==(wanted&0x3fff))return 1;
        t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t);
    }
    return 0;
}
static int floor_owners(M11_GameViewState *s,unsigned short thing)
{
    int count=0;
    for(int m=0;m<s->world.dungeon->header.mapCount;m++)
        for(int x=0;x<s->world.dungeon->maps[m].width;x++)
            for(int y=0;y<s->world.dungeon->maps[m].height;y++)count+=chain(s,m,x,y,thing);
    return count;
}
static int inventory_owners(M11_GameViewState *s,unsigned short thing)
{
    int count=0;unsigned short t=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
    if(t!=THING_NONE&&(t&0x3fff)==(thing&0x3fff))count++;
    for(int c=0;c<s->world.party.championCount;c++)for(int k=0;k<CHAMPION_SLOT_COUNT;k++){
        t=s->world.party.champions[c].inventory[k];
        if(t!=THING_NONE&&(t&0x3fff)==(thing&0x3fff))count++;
    }
    return count;
}
static unsigned char square(M11_GameViewState *s,int x,int y)
{return s->world.dungeon->tiles[1].squareData[x*s->world.dungeon->maps[1].height+y];}
static int clear_events(M11_GameViewState *s,uint32_t due)
{
    int count=0;
    for(int i=0;i<s->world.timeline.count;i++){
        const struct TimelineEvent_Compat *e=&s->world.timeline.events[i];
        count+=e->kind==TIMELINE_EVENT_SQUARE_STATE&&e->mapIndex==1&&e->mapX==13&&
            e->mapY==15&&e->aux1==1&&e->fireAtTick==due;
    }
    return count;
}
static int clear_events_any_time(M11_GameViewState *s)
{
    int count=0;
    for(int i=0;i<s->world.timeline.count;i++) {
        const struct TimelineEvent_Compat *e=&s->world.timeline.events[i];
        count+=e->kind==TIMELINE_EVENT_SQUARE_STATE&&e->mapIndex==1&&
            e->mapX==13&&e->mapY==15&&e->aux1==1;
    }
    return count;
}
static int run(const char *archive,int keyboard,int creaturesOnly,int projectile)
{
    const char *label=projectile?"scope0 original Katana C14 throw":
        creaturesOnly?"scope1 original pointer drop rejects object":
        keyboard?"scope0 original keyboard drop":"scope0 original pointer drop";
    static M11_GameViewState s;int result=1,x,y,w,h;
    M11_GameView_Init(&s);
    REQUIRE(M11_GameView_StartDm1(&s,archive)&&!strcmp(s.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e"),"hash-pinned original PC34 installation");
    REQUIRE(!strcmp(s.sourceId,"dm1")&&s.sourceKind==M11_GAME_SOURCE_BUILTIN_CATALOG&&
        s.world.things->loaded&&s.world.dungeon->tilesLoaded&&
        s.world.things->rawThingData[THING_TYPE_WEAPON]&&s.world.things->rawThingData[THING_TYPE_TELEPORTER]&&
        s.world.things->rawThingData[THING_TYPE_SENSOR],"genuinely admitted native source banks");
    s.world.party.mapX=10;s.world.party.mapY=4;s.world.party.direction=0;
    REQUIRE(M11_GameView_GetFrontMirrorOrdinal(&s)==14&&click(&s,112,83)&&click(&s,130,115)&&
        s.world.party.championCount==1&&!memcmp(s.world.party.champions[0].name,"IAIDO",5),"actual original IAIDO recruitment");
    unsigned short katana=s.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND];
    REQUIRE(katana!=THING_NONE&&THING_GET_TYPE(katana)==THING_TYPE_WEAPON&&
        dm1_v1_dungeon_get_object_subtype_pc34(s.world.things,katana)==13&&
        floor_owners(&s,katana)==0&&inventory_owners(&s,katana)==1,"the actual recruited Katana has exactly one genuine owner");
    int portal=creaturesOnly?7:16,entryX=creaturesOnly?20:13,entryY=creaturesOnly?4:16;
    int approachX=creaturesOnly?20:12,approachY=creaturesOnly?3:16,direction=creaturesOnly?2:1;
    const struct DungeonTeleporter_Compat original=s.world.things->teleporters[portal];
    unsigned char portalPayload[4],sensorPayload[6],weaponPayload[2];
    unsigned char *portalRaw=s.world.things->rawThingData[THING_TYPE_TELEPORTER]+portal*6;
    unsigned char *sensorRaw=s.world.things->rawThingData[THING_TYPE_SENSOR]+56*8;
    unsigned char *weaponRaw=s.world.things->rawThingData[THING_TYPE_WEAPON]+THING_GET_INDEX(katana)*4;
    memcpy(portalPayload,portalRaw+2,4);memcpy(sensorPayload,sensorRaw+2,6);memcpy(weaponPayload,weaponRaw+2,2);
    REQUIRE(chain(&s,1,entryX,entryY,(unsigned short)(0x400|portal))&&
        (square(&s,entryX,entryY)>>5)==DUNGEON_ELEMENT_TELEPORTER&&(square(&s,entryX,entryY)&8)&&
        original.scope==(creaturesOnly?1:0)&&original.targetMapIndex==1&&
        original.targetMapX==(creaturesOnly?19:14)&&original.targetMapY==(creaturesOnly?4:14),"unaltered active original teleporter scope and target");
    const struct DungeonSensor_Compat sensor=s.world.things->sensors[56];
    REQUIRE(chain(&s,1,14,14,0xc38)&&sensor.sensorType==1&&sensor.effect==1&&sensor.onceOnly==0&&
        sensor.value==1&&sensor.targetMapX==13&&sensor.targetMapY==15&&
        (square(&s,13,15)>>5)==DUNGEON_ELEMENT_PIT&&(square(&s,13,15)&8),"original reusable C001/CLEAR56 delay1 targets the genuinely open pit");
    s.world.party.mapIndex=1;s.world.party.mapX=approachX;s.world.party.mapY=approachY;
    s.world.party.direction=direction;s.world.newPartyMapIndex=1;
    REQUIRE(M11_GameView_AdvanceIdleTick(&s)!=M11_GAME_INPUT_IGNORED&&s.world.partyMapIndex==1&&
        s.world.newPartyMapIndex==-1,"ordinary F0003 native map1 handoff, retaining actual group/AI owners");
    REQUIRE(click(&s,54,14)&&s.inventoryPanelActive,"ordinary original inventory input");
    int box=M11_GameView_GetV1InventorySourceSlotBoxForChampionSlot(CHAMPION_SLOT_ACTION_HAND);
    REQUIRE(box>=0&&M11_GameView_GetV1InventorySourceSlotBoxZone(box,&x,&y,&w,&h)&&
        click(&s,x+w/2,33+y+h/2)&&s.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]==THING_NONE&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&s)==katana&&click(&s,54,14)&&!s.inventoryPanelActive,
        "actual original Katana transfers from action hand to G4055 through inventory clicks");
    if(projectile) {
        /* PROJEXPL.C F0219:721-739 passes the first cross-square C14
         * through F0267. MOVESENS.C:893 suppresses floor C001 while it
         * levitates. The ordinary F0215 landing is checked separately below. */
        REQUIRE(original.rotation==0&&!original.absoluteRotation&&
            s.world.things->rawThingData[THING_TYPE_PROJECTILE],"source scope0 relative-zero rotation and actual raw C14 pool");
        int before=clear_events_any_time(&s);
        REQUIRE(click(&s,80,60)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&s)==THING_NONE,
            "ordinary F0375/F0329 Katana throw consumes the actual cursor object");
        int index=-1;
        for(int i=0;i<PROJECTILE_LIST_CAPACITY;i++)if(s.world.projectiles.entries[i].reserved3&&
            (s.world.projectiles.entries[i].reserved1&0x3fff)==(katana&0x3fff)){index=i;break;}
        REQUIRE(index>=0&&index<s.world.things->projectileCount,"genuine thrown Katana retains native C14 first-move owner");
        int reached=0;
        for(int step=0;step<4;step++) {
            const struct ProjectileInstance_Compat *live=&s.world.projectiles.entries[index];
            const struct DungeonProjectile_Compat *p=&s.world.things->projectiles[index];
            const unsigned char *raw=s.world.things->rawThingData[THING_TYPE_PROJECTILE]+index*8;
            fprintf(stderr,"C14 scope0 step%d tick%u slot%d active%d pose%d:%d,%d cell%d dir%d KE%d rawNext%04x rawSlot%04x event%u floorKatana%d\n",
                step,(unsigned)s.world.gameTick,index,live->reserved3,live->mapIndex,live->mapX,live->mapY,
                live->cell,live->direction,live->kineticEnergy,word(raw),word(raw+2),word(raw+6),floor_owners(&s,katana));
            REQUIRE(live->reserved3&&p->next!=THING_NONE&&(p->slot&0x3fff)==(katana&0x3fff)&&
                word(raw)==p->next&&word(raw+2)==p->slot&&word(raw+6)==p->eventIndex&&
                floor_owners(&s,(unsigned short)((THING_TYPE_PROJECTILE<<10)|index))==1&&
                inventory_owners(&s,katana)==0&&floor_owners(&s,katana)==0,
                "airborne Katana has native raw/decoded C14 ownership, not a premature ordinary floor owner");
            int events=0;
            for(int i=0;i<s.world.timeline.count;i++) {
                const struct TimelineEvent_Compat *e=&s.world.timeline.events[i];
                if(e->kind==TIMELINE_EVENT_PROJECTILE_MOVE&&e->aux0==index) {
                    events++;
                    REQUIRE(p->eventIndex==i,"raw C14 event index identifies its unique native movement owner");
                }
            }
            REQUIRE(events==1&&live->mapIndex==1,"one native movement event on the actual original map");
            if(live->mapX==14&&live->mapY==14) {
                REQUIRE(live->direction==1&&live->cell==0,
                    "source relative-zero F0263 preserves E and the actual F0219 landing cell0");
                reached=1;break;
            }
            REQUIRE(live->mapX==12&&live->mapY==16,
                "first actual C14 square crossing must honor source scope0 and land at14,14, not portal13,16");
            REQUIRE(M11_GameView_AdvanceIdleTick(&s)!=M11_GAME_INPUT_IGNORED,"ordinary source C49 projectile idle dispatch");
        }
        REQUIRE(reached&&clear_events_any_time(&s)==before&&(square(&s,13,15)&8)&&
            memcmp(portalPayload,portalRaw+2,4)==0&&memcmp(sensorPayload,sensorRaw+2,6)==0,
            "scope0 admits the live C14 while levitation suppresses floor C001 until the carried object is dropped");
        /* PROJEXPL.C F0215:248-260 moves the ordinary Slot through F0267
         * from CM2_MAPX_PROJECTILE_ASSOCIATED_OBJECT. It no longer levitates;
         * landing on actual C00156 must schedule its delayed pit CLEAR. */
        int retired=0;
        uint32_t sourceImpactTick=0;
        for(int tick=0;tick<8;tick++) {
            /* End(T) dispatches F0887 before incrementing gameTick. The
             * F0276 delay belongs to this source GT, not the post-frame GT. */
            uint32_t sourceTick=s.world.gameTick;
            REQUIRE(M11_GameView_AdvanceIdleTick(&s)!=M11_GAME_INPUT_IGNORED,"ordinary source flight/impact tick");
            const struct ProjectileInstance_Compat *live=&s.world.projectiles.entries[index];
            fprintf(stderr,"F0215 live tick%u active%d map%d:%d,%d cell%d dir%d KE%d ordinaryFloor14,14=%d floor13,16=%d C14next=%04x CLEAR56any=%d pit=%02x\n",
                (unsigned)s.world.gameTick,live->reserved3,live->mapIndex,live->mapX,live->mapY,live->cell,
                live->direction,live->kineticEnergy,chain(&s,1,14,14,katana),chain(&s,1,13,16,katana),
                s.world.things->projectiles[index].next,clear_events_any_time(&s),square(&s,13,15));
            if(!live->reserved3) {
                REQUIRE(s.lastTickResult.preTick==sourceTick,
                    "impact source GT is the orchestrator preTick, preceding the post-frame increment");
                sourceImpactTick=sourceTick;retired=1;break;
            }
            REQUIRE(clear_events_any_time(&s)==before&&(square(&s,13,15)&8),
                "the still-airborne C14 cannot cause an early floor CLEAR or pit change");
        }
        uint32_t landingTick=sourceImpactTick;
        fprintf(stderr,"F0215 LANDING sourceGT%u postGT%u retired%d targetOwner%d totalFloor%d inventory%d rawKatanaNext%04x decodedNext%04x expectedCLEARdue%u queued%d pit%02x\n",
            landingTick,(unsigned)s.world.gameTick,retired,chain(&s,1,14,14,katana),floor_owners(&s,katana),inventory_owners(&s,katana),
            word(weaponRaw),s.world.things->weapons[THING_GET_INDEX(katana)].next,landingTick+sensor.value,
            clear_events(&s,landingTick+sensor.value),square(&s,13,15));
        int movementEvents=0;
        for(int i=0;i<s.world.timeline.count;i++) {
            const struct TimelineEvent_Compat *e=&s.world.timeline.events[i];
            movementEvents+=e->kind==TIMELINE_EVENT_PROJECTILE_MOVE&&e->aux0==index;
        }
        REQUIRE(retired&&!s.world.projectiles.entries[index].reserved3&&movementEvents==0&&
            s.world.things->projectiles[index].next==THING_NONE&&
            word(s.world.things->rawThingData[THING_TYPE_PROJECTILE]+index*8)==THING_NONE&&
            floor_owners(&s,(unsigned short)((THING_TYPE_PROJECTILE<<10)|index))==0&&
            chain(&s,1,14,14,katana)&&floor_owners(&s,katana)==1&&inventory_owners(&s,katana)==0&&
            word(weaponRaw)==s.world.things->weapons[THING_GET_INDEX(katana)].next&&
            memcmp(weaponPayload,weaponRaw+2,2)==0,
            "real wall impact retires C14 and preserves the actual Katana as one raw/decoded ordinary floor owner at14,14");
        REQUIRE(clear_events(&s,landingTick+sensor.value)==1&&
            clear_events_any_time(&s)==before+1&&(square(&s,13,15)&8)&&
            memcmp(portalPayload,portalRaw+2,4)==0&&memcmp(sensorPayload,sensorRaw+2,6)==0,
            "F0215 ordinary-object landing reaches final C00156 and queues exact source delay1 CLEAR");
        for(int tick=0;tick<3&&(square(&s,13,15)&8);tick++)
            REQUIRE(M11_GameView_AdvanceIdleTick(&s)!=M11_GAME_INPUT_IGNORED,"ordinary source CLEAR56 dispatch tick");
        REQUIRE(!(square(&s,13,15)&8)&&chain(&s,1,14,14,katana)&&floor_owners(&s,katana)==1&&
            inventory_owners(&s,katana)==0&&memcmp(sensorPayload,sensorRaw+2,6)==0&&
            word(weaponRaw)==s.world.things->weapons[THING_GET_INDEX(katana)].next,
            "actual landed Katana triggers C00156 and closes original pit13,15");

    } else {
        if(keyboard) {
            REQUIRE(M11_GameView_HandleInput(&s,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED&&
                s.world.party.mapIndex==1&&s.world.party.mapX==entryX&&s.world.party.mapY==entryY,
                "ordinary party step enters scope0 square without transporting the party");
        }
        uint32_t tick=s.world.gameTick,due=tick+sensor.value;int before=clear_events(&s,due);
        int drop=keyboard?M11_GameView_HandleInput(&s,M12_MENU_INPUT_DROP_ITEM)!=M11_GAME_INPUT_IGNORED:click(&s,120,133);
        fprintf(stderr,"%s drop=%d thing=%04x tick=%u->%u party=%d:%d,%d entryOwner=%d targetOwner=%d totalFloor=%d inventory=%d pit=%02x CLEAR56=%d->%d\n",
            label,drop,katana,tick,(unsigned)s.world.gameTick,s.world.party.mapIndex,s.world.party.mapX,s.world.party.mapY,
            chain(&s,1,entryX,entryY,katana),chain(&s,1,original.targetMapX,original.targetMapY,katana),
            floor_owners(&s,katana),inventory_owners(&s,katana),square(&s,13,15),before,clear_events(&s,due));
        REQUIRE(drop&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&s)==THING_NONE&&s.world.gameTick==tick+1&&
            floor_owners(&s,katana)==1&&inventory_owners(&s,katana)==0,"real drop consumes cursor and preserves exactly one physical owner");
        REQUIRE(memcmp(portalPayload,portalRaw+2,4)==0&&memcmp(sensorPayload,sensorRaw+2,6)==0&&
            memcmp(weaponPayload,weaponRaw+2,2)==0&&word(weaponRaw)==s.world.things->weapons[THING_GET_INDEX(katana)].next,
            "raw/decoded next and original object/teleporter/sensor payloads remain consistent");
        if(creaturesOnly) {
            REQUIRE(chain(&s,1,entryX,entryY,katana)&&!chain(&s,1,original.targetMapX,original.targetMapY,katana)&&
                clear_events(&s,due)==before&&(square(&s,13,15)&8),"scope1 rejects the real object and cannot trigger the distant floor sensor");
        } else {
            REQUIRE(!chain(&s,1,entryX,entryY,katana)&&chain(&s,1,14,14,katana)&&clear_events(&s,due)==before+1,
                "source F0267 admits scope0 object to final floor14,14 and queues exactly one delayed CLEAR56");
            for(int i=0;i<3&&(square(&s,13,15)&8);i++)
                REQUIRE(M11_GameView_AdvanceIdleTick(&s)!=M11_GAME_INPUT_IGNORED,"ordinary source timeline dispatch for pit closure");
            REQUIRE(!(square(&s,13,15)&8)&&chain(&s,1,14,14,katana)&&floor_owners(&s,katana)==1,
                "actual destination C001/CLEAR56 closes original pit without moving or duplicating the object");
        }
    }
    fprintf(stderr,"PASS %s\n",label);result=0;
done:
    M11_GameView_Shutdown(&s);return result;
}
int main(void)
{
    const char *archive=getenv("FIRESTAFF_DM1_PC34_ARCHIVE");struct stat st;
    if(!archive||stat(archive,&st)){puts("SKIP authentic PC34 archive missing");return 77;}
    int failed=run(archive,0,0,0);failed+=run(archive,1,0,0);failed+=run(archive,0,1,0);
    failed+=run(archive,0,0,1);
    return failed?1:0;
}
