/* Original PC34 controlled approach, not a natural Yew Staff acquisition route.
 * Actual C127/C040 recruitment, F0003 map handoff, floor pickup, inventory
 * swap and action-row input. No item/stat/AI/RNG/ownership staging.
 * ReDMCSB MENU.C F0407:1272/1284-1287 selects DISPELL stamina/energy, then
 * CHAMPION.C F0327 -> PROJEXPL.C F0212/F0219 owns raw C14 and C48/C49. */
#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "dm1_v1_action_xp_graphic560_pc34_compat.h"
#include "dm1_v1_champion_needs_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
#include "memory_projectile_pc34_compat.h"
#include "dm1_v1_c25_owner_receipt_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
static unsigned char frame[320*200];
#define REQUIRE(c,m) do { if(!(c)){fprintf(stderr,"FAIL %s\n",m);goto done;} } while(0)
static unsigned short word(const unsigned char *p){return p[0]|((unsigned short)p[1]<<8);}
static int click_drawn(M11_GameViewState *s,int x,int y)
{
    int r=M11_GameView_HandlePointerButton(s,x,y,M11_DM1_MOUSE_MASK_LEFT);
    (void)M11_GameView_HandlePointerButtonRelease(s,x,y,M11_DM1_MOUSE_MASK_LEFT);
    /* The host loop polls the source command queue between clicks. */
    for(int poll=0;poll<8&&s->dm1V1MovementPipeline.commandQueue.count;poll++)
        (void)M11_GameView_PollDm1SourceCommands(s);
    return r!=M11_GAME_INPUT_IGNORED;
}
static int click(M11_GameViewState *s,int x,int y)
{
    M11_GameView_Draw(s,frame,320,200);
    return click_drawn(s,x,y);
}
static int slot_click(M11_GameViewState *s,int slot)
{
    int box=M11_GameView_GetV1InventorySourceSlotBoxForChampionSlot(slot),x,y,w,h;
    return box>=0&&M11_GameView_GetV1InventorySourceSlotBoxZone(box,&x,&y,&w,&h)&&
        click(s,x+w/2,33+y+h/2);
}
static int chain(M11_GameViewState *s,int map,int x,int y,unsigned short wanted)
{
    unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,map,x,y);
    for(int n=0;n<4096&&t!=THING_NONE&&t!=THING_ENDOFLIST;n++){
        if((t&0x3fff)==(wanted&0x3fff))return 1;
        t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t);
    }
    return 0;
}
static int clear_approach(M11_GameViewState *s)
{
    const struct DungeonMapDesc_Compat *map=&s->world.dungeon->maps[5];
    const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    for(int x=1;x<map->width-1;x++)for(int y=1;y<map->height-1;y++)for(int d=0;d<4;d++){
        int clear=1;
        for(int step=0;step<3;step++){
            int X=x+step*dx[d],Y=y+step*dy[d];
            if(X<0||Y<0||X>=map->width||Y>=map->height||
               (s->world.dungeon->tiles[5].squareData[X*map->height+Y]>>5)!=DUNGEON_ELEMENT_CORRIDOR){clear=0;break;}
            unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,5,X,Y);
            for(int n=0;n<4096&&t!=THING_NONE&&t!=THING_ENDOFLIST;n++){
                if(THING_GET_TYPE(t)==THING_TYPE_GROUP||THING_GET_TYPE(t)==THING_TYPE_SENSOR)clear=0;
                t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t);
            }
        }
        if(clear){s->world.party.mapX=x;s->world.party.mapY=y;s->world.party.direction=d;return 1;}
    }
    return 0;
}
static int source_c15_spell_sound(M11_GameViewState *s)
{
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    int mapIndex=-1,sx=-1,sy=-1,direction=-1,slot=-1;
    unsigned int gameTick;
    int explosionsBefore;
    if(!s||!s->world.dungeon||!s->world.things||
       !s->world.things->rawThingData[THING_TYPE_EXPLOSION])return 0;
    for(int m=0;m<s->world.dungeon->header.mapCount&&mapIndex<0;m++) {
        const struct DungeonMapDesc_Compat *map=&s->world.dungeon->maps[m];
        for(int x=1;x<map->width-1&&mapIndex<0;x++)for(int y=1;y<map->height-1&&mapIndex<0;y++) {
            unsigned char here=s->world.dungeon->tiles[m].squareData[x*map->height+y];
            if((here>>5)!=DUNGEON_ELEMENT_CORRIDOR)continue;
            for(int d=0;d<4;d++) {
                int X=x+dx[d],Y=y+dy[d];
                unsigned char next=s->world.dungeon->tiles[m].squareData[X*map->height+Y];
                if((next>>5)==DUNGEON_ELEMENT_WALL) {
                    mapIndex=m;sx=x;sy=y;direction=d;break;
                }
            }
        }
    }
    if(mapIndex<0)return 0;
    for(int i=0;i<PROJECTILE_LIST_CAPACITY;i++)
        if(!s->world.projectiles.entries[i].reserved3){slot=i;break;}
    if(slot<0)return 0;
    for(int i=0;i<PROJECTILE_LIST_CAPACITY;i++)
        if(i!=slot)s->world.projectiles.entries[i].reserved3=0;
    s->world.projectiles.count=0;
    gameTick=s->world.gameTick;explosionsBefore=s->world.explosions.count;
    struct ProjectileInstance_Compat *p=&s->world.projectiles.entries[slot];
    memset(p,0,sizeof(*p));p->slotIndex=slot;p->projectileCategory=PROJECTILE_CATEGORY_MAGICAL;
    p->projectileSubtype=PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
    p->ownerKind=PROJECTILE_OWNER_CHAMPION;p->ownerIndex=0;
    p->mapIndex=mapIndex;p->mapX=sx;p->mapY=sy;p->cell=0;p->direction=direction;
    p->kineticEnergy=96;p->attack=96;p->stepEnergy=1;p->launchedAtTick=(int)gameTick;
    p->scheduledAtTick=(int)gameTick;p->reserved1=THING_NONE;p->reserved3=1;
    s->world.projectiles.count++;
    s->audioState.lastSoundIndex=-1;
    int playedBefore=s->audioState.playedMarkerCount;
    for(int step=0;step<12&&s->world.projectiles.entries[slot].reserved3;step++) {
        struct ProjectileInstance_Compat *live=&s->world.projectiles.entries[slot];
        s->world.gameTick=(unsigned)live->scheduledAtTick;
        M11_GameView_AdvanceProjectilesOnce(s);
    }
    if(s->audioState.lastSoundIndex!=DM1_SND_SPELL||
       s->audioState.playedMarkerCount!=playedBefore+1||
       s->world.explosions.count!=explosionsBefore+1)return 0;
    for(int i=0;i<EXPLOSION_LIST_CAPACITY;i++) {
        const struct ExplosionInstance_Compat *e=&s->world.explosions.entries[i];
        unsigned short thing=THING_NONE;unsigned char priority=255;
        if(e->reserved0&&e->explosionType==C003_EXPLOSION_HARM_NON_MATERIAL&&
           e->sourceC15Fingerprint&&
           dm1_v1_c25_owner_receipt_unpack_pc34(e->sourceC25Priority,&thing,&priority)&&
           priority==0&&THING_GET_TYPE(thing)==THING_TYPE_EXPLOSION)return 1;
    }
    return 0;
}
static int source(M11_GameViewState *s, const char *name, struct ChampionState_Compat *out,
                  int *ordinal)
{
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    for (int x = 0; x < s->world.dungeon->maps[0].width; ++x)
        for (int y = 0; y < s->world.dungeon->maps[0].height; ++y) {
            unsigned short t = F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,
                                                                        s->world.things, 0, x, y);
            for (int g = 0; g < 4096 && t != THING_NONE && t != THING_ENDOFLIST; ++g) {
                if (THING_GET_TYPE(t) == 3 &&
                    s->world.things->sensors[THING_GET_INDEX(t)].sensorType == 127) {
                    int c = THING_GET_CELL(t), X = x + dx[c], Y = y + dy[c];
                    if (X >= 0 && Y >= 0 && X < s->world.dungeon->maps[0].width &&
                        Y < s->world.dungeon->maps[0].height) {
                        unsigned short q = F0511_DUNGEON_GetSquareFirstThing_Compat(
                            s->world.dungeon, s->world.things, 0, X, Y);
                        for (int h = 0; h < 4096 && q != THING_NONE && q != THING_ENDOFLIST; ++h) {
                            if (THING_GET_TYPE(q) == 2 &&
                                F0607_CHAMPION_ParseMirrorTextString_Compat(
                                    s->world.things, THING_GET_INDEX(q), out) &&
                                memcmp(out->name, name, strlen(name)) == 0 &&
                                out->name[strlen(name)] == ' ') {
                                s->world.party.mapIndex = 0;
                                s->world.party.mapX = X;
                                s->world.party.mapY = Y;
                                s->world.party.direction = (c + 2) & 3;
                                s->world.partyMapIndex = 0;
                                s->world.newPartyMapIndex = 0;
                                *ordinal = s->world.things->sensors[THING_GET_INDEX(t)].sensorData;
                                return 1;
                            }
                            q = F0512_DUNGEON_GetThingNext_Compat(s->world.things, q);
                        }
                    }
                }
                t = F0512_DUNGEON_GetThingNext_Compat(s->world.things, t);
            }
        }
    return 0;
}

int main(void)
{
    const char *archive=getenv("FIRESTAFF_DM1_PC34_ARCHIVE");struct stat st;
    if(!archive||stat(archive,&st)){puts("SKIP authentic PC34 archive missing");return 77;}
    static M11_GameViewState s;int result=1,x,y,w,h,index=-1;
    M11_GameView_Init(&s);
    REQUIRE(M11_GameView_StartDm1(&s,archive)&&!strcmp(s.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e"),"hash-pinned original PC34 installation");
    REQUIRE(!strcmp(s.sourceId,"dm1")&&s.sourceKind==M11_GAME_SOURCE_BUILTIN_CATALOG&&
        s.world.things->loaded&&s.world.things->rawThingData[THING_TYPE_PROJECTILE],"genuinely admitted native source and raw C14 bank");
    struct ChampionState_Compat original;int ordinal;
    REQUIRE(source(&s,"TIGGY",&original,&ordinal)&&click(&s,112,83)&&s.candidateMirrorPanelActive,
        "actual original TIGGY candidate panel");
    struct RngState_Compat rejectedRng=s.world.masterRng;
    unsigned int rejectedTick=s.world.gameTick;
    REQUIRE(!M11_GameView_SetActingChampion(&s,0)&&
        !M11_GameView_TriggerActionRow(&s,0)&&
        s.world.gameTick==rejectedTick&&
        !memcmp(&rejectedRng,&s.world.masterRng,sizeof(rejectedRng)),
        "real candidate gate rejects action selection/execution without RNG or tick");
    REQUIRE(click(&s,130,115)&&
        s.world.party.championCount==1&&!memcmp(s.world.party.champions[0].name,"TIGGY",5),"actual original TIGGY recruitment");
    unsigned short wand=s.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND];
    REQUIRE(wand!=THING_NONE&&chain(&s,5,23,5,0x143b),"original Wand and Yew Staff alcove preconditions");
    s.world.party.mapIndex=5;s.world.party.mapX=23;s.world.party.mapY=4;s.world.party.direction=2;s.world.newPartyMapIndex=5;
    REQUIRE(M11_GameView_AdvanceIdleTick(&s)!=M11_GAME_INPUT_IGNORED&&s.world.partyMapIndex==5&&
        s.world.newPartyMapIndex==-1,"ordinary F0003 native map5 handoff");
    M11_GameView_Draw(&s,frame,320,200);M11_Dm1FloorItemHostPresentationReceipt r;
    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
    REQUIRE(r.valid&&click(&s,r.destinationX+r.destinationW/2,r.destinationY+r.destinationH/2)&&
        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&s)&0x3fff)==0x143b&&!chain(&s,5,23,5,0x143b),"actual floor Yew Staff pickup");
    REQUIRE(click(&s,54,14)&&s.inventoryPanelActive&&slot_click(&s,CHAMPION_SLOT_ACTION_HAND)&&
        (s.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]&0x3fff)==0x143b&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&s)==wand,"ordinary inventory swap equips original Yew Staff");
    int stored=0;
    for(int k=CHAMPION_SLOT_BACKPACK_1;k<=CHAMPION_SLOT_BACKPACK_17&&!stored;k++)
        if(s.world.party.champions[0].inventory[k]==THING_NONE&&slot_click(&s,k)&&
           s.world.party.champions[0].inventory[k]==wand&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&s)==THING_NONE)stored=1;
    REQUIRE(stored&&click(&s,54,14)&&!s.inventoryPanelActive&&clear_approach(&s),"retain original Wand and choose a genuinely empty source corridor");
    REQUIRE(M11_GameView_GetV1ActionIconCellZone(0,&x,&y,&w,&h)&&click(&s,x+w/2,y+h/2),"real Yew Staff action icon input");
    unsigned char actions[3]={255,255,255};
    REQUIRE(M11_GameView_GetActingActionIndices(&s,actions)&&actions[0]==17&&actions[1]==38&&actions[2]==21&&
        M11_GameView_GetV1ActionMenuRowZone(2,&x,&y,&w,&h),"original charged Yew Staff and TIGGY Air4 expose source DISPELL row2");
    REQUIRE(M11_GameView_GetSkillLevel(&s,0,17)>=3,"genuine source DISPELL Air skill minimum3");
    rejectedRng=s.world.masterRng;rejectedTick=s.world.gameTick;
    REQUIRE(!M11_GameView_TriggerActionRow(&s,-1)&&!M11_GameView_TriggerActionRow(&s,3)&&
        s.actingChampionOrdinal==1&&s.world.gameTick==rejectedTick&&
        !memcmp(&rejectedRng,&s.world.masterRng,sizeof(rejectedRng)),
        "invalid rows preserve live menu, RNG and tick");
    DM1_ActionProjectileSpellDescriptorPc34 descriptor;DM1_ActionProjectileSpellInputPc34 input={0};DM1_ActionProjectileSpellPlanPc34 expected;
    REQUIRE(dm1_v1_action_projectile_spell_descriptor_f0407_pc34(21,&descriptor)&&descriptor.valid,"source DISPELL descriptor");
    /* Native DUNVIEW rendering can consume RNG; F0407's untouched entry
     * snapshot belongs after rendering and immediately before row input. */
    M11_GameView_Draw(&s,frame,320,200);
    struct RngState_Compat rng=s.world.masterRng;
    int staminaBit=F0732_COMBAT_RngRandom_Compat(&rng,2);
    input.actionIndex=21;input.skillLevel=M11_GameView_GetSkillLevel(&s,0,descriptor.actionSkillIndex);
    input.currentMana=s.world.party.champions[0].mana.current;input.maximumMana=s.world.party.champions[0].mana.maximum;
    unsigned int chargesBefore=s.world.things->weapons[THING_GET_INDEX(0x143b)].chargeCount;
    unsigned int staminaBefore=s.world.party.champions[0].stamina.current;
    unsigned int hpCostBefore=s.world.party.champions[0].hp.current;
    DM1_ActionF0407TailPc34 tail;REQUIRE(dm1_v1_action_f0407_tail_pc34(21,&tail),"source DISPELL stamina table");
    REQUIRE(dm1_v1_action_projectile_spell_plan_f0407_pc34(&input,&expected)&&expected.valid,"source plan from untouched live mana and RNG snapshot");
    unsigned int tick=s.world.gameTick;
    REQUIRE(click_drawn(&s,x+w/2,y+h/2),"ordinary DISPELL action-row execution");
    int expectedThing=DM1_PROJECTILE_THING_HARM_NON_MATERIAL;
    for(int i=0;i<PROJECTILE_LIST_CAPACITY;i++)if(s.world.projectiles.entries[i].reserved3&&s.world.projectiles.entries[i].reserved1>=0xff80){index=i;break;}
    fprintf(stderr,"DISPELL tick=%u->%u mana=%d->%u sourceStaminaBit=%d sourceCost=%d observedCost=%d nativeThing=%04x runtime=%d\n",tick,
        (unsigned)s.world.gameTick,input.currentMana,s.world.party.champions[0].mana.current,staminaBit,tail.staminaBase+staminaBit,
        (int)staminaBefore-(int)s.world.party.champions[0].stamina.current,index>=0?s.world.projectiles.entries[index].reserved1:0,index);
    REQUIRE(index>=0&&index<s.world.things->projectileCount,"first-move grace retains an authentic named magical projectile");
    const struct DungeonProjectile_Compat *p=&s.world.things->projectiles[index];
    const unsigned char *raw=s.world.things->rawThingData[THING_TYPE_PROJECTILE]+index*8;
    REQUIRE(p->next!=THING_NONE&&p->slot==expectedThing&&word(raw)==p->next&&word(raw+2)==p->slot&&
        raw[4]==p->kineticEnergy&&raw[5]==p->attack&&word(raw+6)==p->eventIndex,"actual raw and decoded C14 ownership and payload agree");
    int events=0;
    for(int i=0;i<s.world.timeline.count;i++)if(s.world.timeline.events[i].kind==TIMELINE_EVENT_PROJECTILE_MOVE&&
        s.world.timeline.events[i].aux0==index){events++;REQUIRE(p->eventIndex==i,"raw C14 event index identifies its admitted owner");}
    REQUIRE(events==1&&s.world.gameTick==tick+1&&s.world.party.champions[0].mana.current==expected.remainingMana&&
        (s.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]&0x3fff)==0x143b,"one native movement owner, source mana cost and retained original Yew Staff");
    REQUIRE(chargesBefore>0&&s.world.things->weapons[THING_GET_INDEX(0x143b)].chargeCount==chargesBefore-1&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&s)==THING_NONE,"source F0405 spends one actual original staff charge and retains empty cursor");
    REQUIRE(!DM1_V1_Needs_TimeEffectsPassCountForSource(s.world.gameTick,0,DM1_NEEDS_EDITION_LATER)&&
        s.world.party.champions[0].hp.current==hpCostBefore,
        "first source-cost capture has no needs pass or creature damage");
    REQUIRE((int)staminaBefore-(int)s.world.party.champions[0].stamina.current==tail.staminaBase+staminaBit,
        "first actual DISPELL cost uses untouched source F0407 RNG prelude");
    REQUIRE(s.actionDisabledTicks[0]>0,"actual DISPELL owns a real cooldown");
    REQUIRE(M11_GameView_GetV1ActionIconCellZone(0,&x,&y,&w,&h),"real cooldown icon zone");
    M11_GameView_Draw(&s,frame,320,200);
    rejectedRng=s.world.masterRng;rejectedTick=s.world.gameTick;
    /* Pointer dispatch may request redraw even though F0389 rejects its
     * disabled actor. Observe the actual action/tick/RNG contract. */
    (void)click_drawn(&s,x+w/2,y+h/2);
    fprintf(stderr,"cooldown rejection actor=%u disabled=%u tick=%u->%u rng=%08x->%08x\n",
        s.actingChampionOrdinal,s.actionDisabledTicks[0],rejectedTick,s.world.gameTick,
        rejectedRng.seed,s.world.masterRng.seed);
    REQUIRE(!s.actingChampionOrdinal&&
        !M11_GameView_TriggerActionRow(&s,2)&&s.world.gameTick==rejectedTick&&
        !memcmp(&rejectedRng,&s.world.masterRng,sizeof(rejectedRng)),
        "real cooldown icon rejects reopening/execution without RNG or tick");
    for(int cast=0;cast<2;++cast) {
        int budget=0;
        while((s.actionDisabledTicks[0]>0||
               DM1_V1_Needs_TimeEffectsPassCountForSource(s.world.gameTick+1,0,DM1_NEEDS_EDITION_LATER)>0)&&budget++<200) {
            REQUIRE(M11_GameView_AdvanceIdleTick(&s)!=M11_GAME_INPUT_IGNORED,
                "ordinary cooldown and source-cadence wait");
        }
        REQUIRE(budget<200&&s.world.party.champions[0].hp.current>0,
            "bounded genuine living caster wait");
        REQUIRE(M11_GameView_GetV1ActionIconCellZone(0,&x,&y,&w,&h)&&click(&s,x+w/2,y+h/2)&&
            M11_GameView_GetActingActionIndices(&s,actions)&&actions[2]==21&&
            M11_GameView_GetV1ActionMenuRowZone(2,&x,&y,&w,&h),
            "ordinary repeated skill/charge-admitted DISPELL menu");
        M11_GameView_Draw(&s,frame,320,200);
        rng=s.world.masterRng;
        int sourceBit=F0732_COMBAT_RngRandom_Compat(&rng,2);
        int before=s.world.party.champions[0].stamina.current;
        int hpBefore=s.world.party.champions[0].hp.current;
        unsigned int seedBefore=s.world.masterRng.seed;
        input.currentMana=s.world.party.champions[0].mana.current;
        input.maximumMana=s.world.party.champions[0].mana.maximum;
        input.skillLevel=M11_GameView_GetSkillLevel(&s,0,descriptor.actionSkillIndex);
        REQUIRE(dm1_v1_action_projectile_spell_plan_f0407_pc34(&input,&expected)&&expected.valid,
            "repeated DISPELL plan uses live source mana and skill");
        chargesBefore=s.world.things->weapons[THING_GET_INDEX(0x143b)].chargeCount;
        tick=s.world.gameTick;
        REQUIRE(click_drawn(&s,x+w/2,y+h/2),"ordinary repeated DISPELL row");
        int observed=before-s.world.party.champions[0].stamina.current;
        fprintf(stderr,"DISPELL repeat%d tick=%u->%u seed=%08x bit=%d sourceCost=%d actualCost=%d HP=%d->%u\n",
            cast+1,tick,(unsigned)s.world.gameTick,seedBefore,sourceBit,
            tail.staminaBase+sourceBit,observed,hpBefore,s.world.party.champions[0].hp.current);
        REQUIRE(!DM1_V1_Needs_TimeEffectsPassCountForSource(s.world.gameTick,0,DM1_NEEDS_EDITION_LATER)&&
            s.world.party.champions[0].hp.current==hpBefore,
            "source-cost capture has no needs pass or creature damage");
        REQUIRE(observed==tail.staminaBase+sourceBit,
            "actual DISPELL cost uses untouched source F0407 RNG prelude");
        REQUIRE(s.world.gameTick==tick+1&&s.world.party.champions[0].mana.current==expected.remainingMana&&
            chargesBefore>0&&s.world.things->weapons[THING_GET_INDEX(0x143b)].chargeCount==chargesBefore-1,
            "repeated action retains exact source mana/charge costs and one tick");
        index=-1;
        for(int i=0;i<PROJECTILE_LIST_CAPACITY;++i)
            if(s.world.projectiles.entries[i].reserved3&&s.world.projectiles.entries[i].reserved1==expectedThing)index=i;
        REQUIRE(index>=0&&index<s.world.things->projectileCount,
            "repeated DISPELL retains a fresh native magical projectile");
        p=&s.world.things->projectiles[index];raw=s.world.things->rawThingData[THING_TYPE_PROJECTILE]+index*8;
        REQUIRE(p->next!=THING_NONE&&p->slot==expectedThing&&word(raw)==p->next&&word(raw+2)==p->slot&&
            raw[4]==p->kineticEnergy&&raw[5]==p->attack&&word(raw+6)==p->eventIndex,
            "repeated DISPELL preserves raw/decoded C14 payload");
        events=0;
        for(int i=0;i<s.world.timeline.count;++i)
            if(s.world.timeline.events[i].kind==TIMELINE_EVENT_PROJECTILE_MOVE&&s.world.timeline.events[i].aux0==index){
                ++events;REQUIRE(p->eventIndex==i,"repeated raw C14 selects its exact owner");
            }
        REQUIRE(events==1,"repeated magical projectile has one native movement owner");
    }
    REQUIRE(source_c15_spell_sound(&s),
        "actual native C15/C25 creation emits exactly one ReDMCSB F0213 spell sound after owner admission");
    puts("PASS original PC34 DISPELL -> named magical Thing/raw C14/native movement owner");result=0;
done:
    M11_Audio_Shutdown(&s.audioState);return result;
}
