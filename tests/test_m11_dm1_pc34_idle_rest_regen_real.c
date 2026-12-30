/* Authentic PC34 WUUF Lo Vi -> idle/REST F0331 boundary. Controlled
 * original mirror approach; no vitals, flags, RNG, XP or items fabricated.
 * GAMELOOP.C:124-141 / CHAMPION.C F0331:2331-2415, MEDIA240. */
#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "dm1_v1_champion_needs_pc34_compat.h"
#include "dm1_v1_mouse_routes_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
static unsigned char frame[320*200];
static int failures;
#define REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"FAIL %s\n",m);goto done;}}while(0)
#define CHECK(c,m) do {if(!(c)){fprintf(stderr,"FAIL %s\n",m);++failures;}}while(0)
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


static int inventory(M11_GameViewState *s,int actor,int open)
{
    if(s->inventoryPanelActive==open && (!open || s->dm1InventoryChampionOrdinal==actor+1))return 1;
    for(int y=0;y<29;y++)for(int x=0;x<320;x++) {
        int space=0,zone=0;
        int cmd=DM1_V1_MouseRoutes_CommandForScreenPointPc34Compat(
            DM1_V1_MOUSE_LIST_INTERFACE_PC34,x,y,M11_DM1_MOUSE_MASK_LEFT,&space,&zone);
        if(cmd==7+actor&&zone==187+actor)return click(s,x,y)&&s->inventoryPanelActive==open&&
            (!open||s->dm1InventoryChampionOrdinal==actor+1);
    }
    return 0;
}
static int slot_click(M11_GameViewState *s,int slot)
{
    int box=M11_GameView_GetV1InventorySourceSlotBoxForChampionSlot(slot),x,y,w,h;
    return box>=0&&M11_GameView_GetV1InventorySourceSlotBoxZone(box,&x,&y,&w,&h)&&
        click(s,x+w/2,33+y+h/2);
}

/* Independent source-shaped oracle for this healthy original champion.
 * Mana recovery precedes the stamina/food/water cycle. No oracle value is
 * written to runtime state. General starvation/damage belongs to pure tests. */
static void oracle(const M11_GameViewState *s,int *mana,int *stamina,int *food,int *water)
{
    const struct ChampionState_Compat *c=&s->world.party.champions[0];
    unsigned t=s->world.gameTick+1;
    int criterion=(((t&128)+((t&256)>>2))+((t&64)<<2))>>2;
    int skill=M11_GameView_GetSkillLevel(s,0,2)+M11_GameView_GetSkillLevel(s,0,3);
    *mana=c->mana.current;*stamina=c->stamina.current;*food=c->food;*water=c->water;
    if(*mana<c->mana.maximum&&criterion<c->attributes[CHAMPION_ATTR_WISDOM]+skill) {
        int gain=c->mana.maximum/40;if(s->resting)gain*=2;++gain;
        int cost=16-skill;if(cost<7)cost=7;
        *stamina-=gain*cost;*mana+=gain;if(*mana>c->mana.maximum)*mana=c->mana.maximum;
    }
    int cycles=4,magnitude=c->stamina.maximum;
    while(*stamina<(magnitude>>=1))cycles+=2;
    int amount=(c->stamina.maximum>>8)-1;if(amount<1)amount=1;if(amount>6)amount=6;
    if(s->resting)amount*=2;
    unsigned delay=t-s->lastPartyMovementTick;if(delay>80){++amount;if(delay>250)++amount;}
    int loss=0;
    do {
        int above=cycles<=4;
        loss-=amount;*food-=above?2:cycles>>1;
        loss-=amount;*water-=above?1:cycles>>2;
    } while(--cycles&&*stamina-loss<c->stamina.maximum);
    *stamina-=loss;if(*stamina>c->stamina.maximum)*stamina=c->stamina.maximum;
}
static int advance_to(M11_GameViewState *s,unsigned target,int resting)
{
    const struct ChampionState_Compat *c=&s->world.party.champions[0];
    unsigned lastMovement=s->lastPartyMovementTick;
    int x=s->world.party.mapX,y=s->world.party.mapY,d=s->world.party.direction;
    while(s->world.gameTick<target) {
        unsigned before=s->world.gameTick,next=before+1;
        int due=(next&(resting?15:63))==0;
        int mana=c->mana.current,stamina=c->stamina.current,food=c->food,water=c->water;
        unsigned short hp=c->hp.current;
        long temporary[20];for(int i=0;i<20;i++)temporary[i]=s->world.lifecycle.champions[0].skills20[i].temporaryExperience;
        if(due)oracle(s,&mana,&stamina,&food,&water);
        if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||s->world.gameTick!=next||
           s->resting!=resting||s->world.partyIsResting!=resting||s->world.lifecycle.rest.isResting!=resting||
           s->lastPartyMovementTick!=lastMovement||s->world.party.mapX!=x||s->world.party.mapY!=y||s->world.party.direction!=d)
            return 0;
        if(due)fprintf(stderr,"source boundary GameTime=%u REST=%d lastMove=%u priest/wizard=%d/%d HP=%u mana=%u(expected%d) stamina=%u(expected%d) food=%d(expected%d) water=%d(expected%d)\n",
            next,s->resting,lastMovement,M11_GameView_GetSkillLevel(s,0,2),M11_GameView_GetSkillLevel(s,0,3),c->hp.current,
            c->mana.current,mana,c->stamina.current,stamina,c->food,food,c->water,water);
        CHECK(c->mana.current==mana&&c->stamina.current==stamina&&c->food==food&&c->water==water&&c->hp.current==hp,
            "ordinary idle applies exactly the source cadence/gain/drain once and leaves intervening ticks untouched");
        for(int i=0;i<20;i++) {
            long expected=temporary[i]-(due&&temporary[i]>0?1:0);
            CHECK(s->world.lifecycle.champions[0].skills20[i].temporaryExperience==expected,
                "F0331 decays real positive temporary skill XP exactly once at the source boundary");
        }
    }
    return 1;
}
int main(void)
{
    const char *archive=getenv("FIRESTAFF_DM1_PC34_ARCHIVE");struct stat st;
    if(!archive||stat(archive,&st)){puts("SKIP authentic PC34 archive missing");return 77;}
    M11_GameViewState s;M11_GameView_Init(&s);int result=1,ordinal;
    struct ChampionState_Compat original;
    REQUIRE(M11_GameView_StartDm1(&s,archive)&&strcmp(s.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e")==0,
        "hash-pinned original PC34 startup");
    REQUIRE(source(&s,"WUUF",&original,&ordinal)&&click(&s,112,83)&&click(&s,130,115)&&
        s.world.party.championCount==1&&memcmp(s.world.party.champions[0].name,"WUUF",4)==0,
        "source approach text and ordinary mirror input recruit original qualified WUUF");
    struct ChampionState_Compat *c=&s.world.party.champions[0];
    unsigned short flask=THING_NONE;int flaskSlot=-1;
    for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++) {
        unsigned short t=c->inventory[slot];
        if(t!=THING_NONE&&THING_GET_TYPE(t)==THING_TYPE_POTION&&
           s.world.things->potions[THING_GET_INDEX(t)].type==20){flask=t;flaskSlot=slot;break;}
    }
    REQUIRE(flaskSlot>=0&&M11_GameView_GetSkillLevel(&s,0,2)>=3,
        "genuine original priest inventory owns its source empty flask");
    if(flaskSlot!=CHAMPION_SLOT_ACTION_HAND) {
        REQUIRE(inventory(&s,0,1)&&slot_click(&s,flaskSlot)&&
            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&s)==flask&&slot_click(&s,CHAMPION_SLOT_ACTION_HAND),
            "ordinary inventory equips the original empty flask in its owner's action hand");
        unsigned short displaced=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&s);
        if(displaced!=THING_NONE) {
            int stored=0;
            for(int slot=CHAMPION_SLOT_BACKPACK_1;slot<=CHAMPION_SLOT_BACKPACK_17&&!stored;slot++)
                if(c->inventory[slot]==THING_NONE&&slot_click(&s,slot)&&
                   DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&s)==THING_NONE&&c->inventory[slot]==displaced)stored=1;
            REQUIRE(stored,"ordinary inventory preserves the displaced original action-hand object");
        }
        REQUIRE(inventory(&s,0,0)&&c->inventory[CHAMPION_SLOT_ACTION_HAND]==flask,
            "ordinary pointer closes inventory with the original flask equipped");
    }
    unsigned short manaBefore=c->mana.current;
    if(!s.spellPanelOpen)REQUIRE(click(&s,319,74),"ordinary native spell panel pointer");
    REQUIRE(s.dm1SpellCasting.magicCasterIndex==0&&click(&s,236,52)&&c->mana.current==manaBefore-1&&
        click(&s,250,52)&&c->mana.current==manaBefore-4&&click(&s,250,68)&&
        s.world.things->potions[THING_GET_INDEX(flask)].type==14&&
        c->inventory[CHAMPION_SLOT_ACTION_HAND]==flask&&c->mana.current==manaBefore-4,
        "ordinary Lo Vi rune/cast UI spends exactly four real mana and changes the same original flask");
    REQUIRE(s.world.gameTick<16&&c->hp.current==c->hp.maximum&&c->food>100&&c->water>100,
        "healthy genuine source state reaches the first logical source boundary");
    fprintf(stderr,"original WUUF GameTime=%u mana=%u/%u stamina=%u/%u wisdom=%d priest/wizard=%d/%d food=%d water=%d lastMove=%u\n",
        s.world.gameTick,c->mana.current,c->mana.maximum,c->stamina.current,c->stamina.maximum,
        c->attributes[CHAMPION_ATTR_WISDOM],M11_GameView_GetSkillLevel(&s,0,2),M11_GameView_GetSkillLevel(&s,0,3),c->food,c->water,s.lastPartyMovementTick);
    REQUIRE(M11_GameView_HandleInput(&s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&s.resting&&
        s.world.partyIsResting&&s.world.lifecycle.rest.isResting,"ordinary REST UI sets all actual resting owners");
    REQUIRE(advance_to(&s,16,1),"real resting idle advances logical GameTime with captured REST=1 and no movement");
    REQUIRE(M11_GameView_HandleInput(&s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&!s.resting&&
        !s.world.partyIsResting&&!s.world.lifecycle.rest.isResting,"ordinary wake UI clears all actual resting owners");
    REQUIRE(advance_to(&s,128,0),"awake idle retains source 64-tick cadence and criterion-dependent mana gain");
    if(failures)goto done;
    puts("PASS original PC34 Lo Vi mana spend, REST16 and awake64 source F0331 gain/drain/temporary XP");result=0;
done:M11_GameView_Shutdown(&s);return result;
}
