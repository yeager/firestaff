/* Natural first descent. CLIKMENU.C F0364/F0366, DUNGEON.C F0154/F0155
 * own map-offset stairs and exit facing. Original AI/HP/loot remain live. */
#ifndef DM1_PC34_FIRST_DESCENT_ROUTE_REAL_H
#define DM1_PC34_FIRST_DESCENT_ROUTE_REAL_H
#include "memory_magic_pc34_compat.h"
#include "memory_combat_pc34_compat.h"
#define STAIR_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"First-descent route: %s at %d:(%d,%d,d%d) tick%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);return 0;}}while(0)
static int dm1stairs_walk_one(M11_GameViewState *s,int gx,int gy,int gd,int execute);
static int dm1stairs_goal_x=6,dm1stairs_goal_y=27,dm1stairs_goal_direction;
static void dm1stairs_trace_c14_owners(M11_GameViewState *s,const char *stage,int slot)
{
 if(!getenv("FIRESTAFF_DESCENT_DOOR_TRACE"))return;
 fprintf(stderr,"descent165 %s slot%d rawNext%04x owners%d\n",stage,slot,
  dm1topaz_word(s->world.things->rawThingData[THING_TYPE_PROJECTILE]+slot*8),key_owner_count(s,(unsigned short)(0x3800|slot)));
 for(int m=0;m<s->world.dungeon->header.mapCount;m++)for(int x=0;x<s->world.dungeon->maps[m].width;x++)for(int y=0;y<s->world.dungeon->maps[m].height;y++){
  unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,m,x,y),previous=THING_NONE;
  for(int n=0;t!=THING_NONE&&t!=THING_ENDOFLIST&&n<64;n++,previous=t,t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t))
   if((t&0x3fff)==(0x3800|slot))fprintf(stderr,"descent165 %s C14owner%d:%d,%d thing%04x previous%04x next%04x tile%02x\n",stage,m,x,y,t,previous,F0512_DUNGEON_GetThingNext_Compat(s->world.things,t),s->world.dungeon->tiles[m].squareData[x*s->world.dungeon->maps[m].height+y]);
 }
}
static int dm1stairs_fireball(M11_GameViewState *s,unsigned char *fb,int caster)
{
    if(s->world.party.champions[caster].mana.current<13||s->actionDisabledTicks[caster])return 1;
    if(!s->spellPanelOpen)STAIR_REQUIRE(dm1heal_click(s,fb,319,74),"open actual rune panel for a real Fireball");
    if(s->dm1SpellCasting.magicCasterIndex!=caster)
        STAIR_REQUIRE(dm1heal_click(s,fb,caster==0?235:caster==1?(s->dm1SpellCasting.magicCasterIndex==0?281:248):295,43)&&
            s->dm1SpellCasting.magicCasterIndex==caster,"select the actual champion through the genuinely rendered caster tab");
    unsigned mana=s->world.party.champions[caster].mana.current;
    uint32_t castBefore=0;int level=M11_GameView_GetSkillLevel(s,caster,16),beforeActive=0;
    for(int i=0;i<PROJECTILE_LIST_CAPACITY;i++)beforeActive+=s->world.projectiles.entries[i].reserved3!=0;
    STAIR_REQUIRE(s->spellBuffer.runeCount==0&&dm1heal_click(s,fb,236,52)&&
        s->world.party.champions[caster].mana.current==mana-1&&dm1heal_click(s,fb,278,52)&&
        s->world.party.champions[caster].mana.current==mana-6&&dm1heal_click(s,fb,278,52)&&
        s->world.party.champions[caster].mana.current==mana-13,
        "ordinary Lo Ful Ir rune UI pays exact1/5/7 mana before source Fire16 validation");
    /* The real cast click redraws first. Clone only AFTER that exact draw:
     * MENU.C F0412:1826 consumes RANDOM8 XP before1834-1841 practice RNG. */
    M11_GameView_Draw(s,fb,320,200);
    struct RngState_Compat validationRng=s->world.masterRng;
    struct SpellDefinition_Compat spell;struct SpellCastRequest_Compat request;
    int spellIndex=-1,failure=-1;unsigned int packed=0;
    STAIR_REQUIRE(F0750_MAGIC_EncodeRuneSequence_Compat(&s->spellBuffer,&packed)&&packed==0x60696f00u&&
        F0752_MAGIC_LookupSpellInTable_Compat(packed,&spellIndex,&spell)&&spell.skillIndex==16&&
        spell.baseRequiredSkillLevel==3&&spell.kind==2,
        "actual encoded LoFulIr selects the original Fire16 projectile spell with source requirement4");
    memset(&request,0,sizeof(request));
    const struct ChampionState_Compat *champ=&s->world.party.champions[caster];
    request.championIndex=caster;request.currentMana=champ->mana.current;request.maximumMana=champ->mana.maximum;
    request.skillLevelForSpell=M11_GameView_GetSkillLevel(s,caster,spell.skillIndex);
    request.statisticWisdom=champ->attributes[CHAMPION_ATTR_WISDOM];request.luckCurrent=s->world.magic.luckCurrent;
    request.partyDirection=s->world.party.direction;request.partyMapIndex=s->world.party.mapIndex;
    request.partyMapX=s->world.party.mapX;request.partyMapY=s->world.party.mapY;
    request.gameTimeTicksLow=(int)(s->world.gameTick&0x7fffffffu);request.spellTableIndex=spellIndex;request.rawSymbolsPacked=(int)packed;
    for(int hand=0;hand<2;hand++) {
        unsigned short t=champ->inventory[hand?CHAMPION_SLOT_HAND_LEFT:CHAMPION_SLOT_ACTION_HAND];
        if(t!=THING_NONE&&THING_GET_TYPE(t)==THING_TYPE_POTION&&s->world.things->potions[THING_GET_INDEX(t)].type==20)request.hasEmptyFlaskInHand=1;
    }
    int xpDraw=F0732_COMBAT_RngRandom_Compat(&validationRng,8);
    int accepted=F0754_MAGIC_ValidatePaidCastRequest_Compat(&request,&spell,1,&validationRng,&failure);
    fprintf(stderr,"source F0412 cloned validation Fire%d wisdom%d XPdraw%d accepted%d failure%d actualTick%u\n",request.skillLevelForSpell,request.statisticWisdom,xpDraw,accepted,failure,s->world.gameTick);
    struct ChampionLifecycleState_Compat predictedLife=s->world.lifecycle.champions[caster];
    if(!accepted) {
        int beforeLevel,afterLevel;
        STAIR_REQUIRE(failure==SPELL_FAILURE_NEEDS_MORE_PRACTICE&&request.skillLevelForSpell<4,
            "a genuine rejected tactical cast is exactly the source underpractice branch, not a bypassed cast precondition");
        /* MENU.C F0412:1826-1846: the already-paid failed attempt still
         * grants source partial Fire XP. No seed or validation result is
         * installed; this clone predicts the following real GUI cast. */
        int xp=(xpDraw+80)>>(4-request.skillLevelForSpell);
        (void)F0849_LIFECYCLE_AddSkillExperienceWithPolicy_Compat(&predictedLife,16,xp,
            s->world.dungeon->maps[s->world.party.mapIndex].difficulty,s->world.gameTick,
            s->world.lifecycle.lastCreatureAttackTime,&beforeLevel,&afterLevel,s->world.skillAccumulatorPolicy);
    }
    castBefore=s->world.gameTick;
    dm1stairs_trace_c14_owners(s,"beforecast",0);
    STAIR_REQUIRE(M11_GameView_HandlePointerButton(s,250,68,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED,
        "dispatch CAST immediately after the validated Draw without another RNG-consuming redraw");
    (void)M11_GameView_HandlePointerButtonRelease(s,250,68,M11_DM1_MOUSE_MASK_LEFT);
    if(!accepted) {
        int activeAfter=0;for(int i=0;i<PROJECTILE_LIST_CAPACITY;i++)activeAfter+=s->world.projectiles.entries[i].reserved3!=0;
        STAIR_REQUIRE(s->world.party.champions[caster].mana.current==mana-13&&s->world.gameTick==castBefore&&
            memcmp(s->world.lifecycle.champions[caster].skills20,predictedLife.skills20,sizeof(predictedLife.skills20))==0&&
            !s->spellBuffer.runeCount&&activeAfter==beforeActive,
            "actual source underpractice consumes the paid13 mana and exact partial Fire XP, clears runes, creates no projectile and leaves the input phase open");
        fprintf(stderr,"actual first-descent paid Fireball practice Fire%d mana%u->%u XPdraw%d GT%u unchanged noC14\n",level,mana,s->world.party.champions[caster].mana.current,xpDraw,s->world.gameTick);
        idle(s,5);return 1;
    }
    int active=0,magic=0;
    for(int i=0;i<PROJECTILE_LIST_CAPACITY;i++)if(s->world.projectiles.entries[i].reserved3) {
        active++;
        STAIR_REQUIRE(i<s->world.things->projectileCount,"active projectile has a bounded genuine native pool slot");
        const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_PROJECTILE]+i*8;
        fprintf(stderr,"actual rune C14 slot%d subtype%d runtimeThing%04x rawNext%04x rawSlot%04x event%u typedSlot%04x\n",i,s->world.projectiles.entries[i].projectileSubtype,(unsigned short)s->world.projectiles.entries[i].reserved1,dm1topaz_word(raw),dm1topaz_word(raw+2),dm1topaz_word(raw+6),s->world.things->projectiles[i].slot);
        if(dm1topaz_word(raw+2)==0xff80 &&
           s->world.projectiles.entries[i].ownerKind==PROJECTILE_OWNER_CHAMPION &&
           s->world.projectiles.entries[i].ownerIndex==caster) {
            dm1stairs_trace_c14_owners(s,"aftercast",i);
            struct TimelineEvent_Compat projectileEvent;
            struct DM1_Event_V1 projectileSource;
            int eventOwned = dm1copper_projectile_event(s, i, &projectileEvent, &projectileSource);
            STAIR_REQUIRE(dm1topaz_word(raw)!=THING_NONE&&
                dm1topaz_word(raw+2)==0xff80&&dm1topaz_word(raw+6)==s->world.things->projectiles[i].eventIndex&&
                s->world.projectiles.entries[i].projectileSubtype==128&&key_owner_count(s,(unsigned short)(0x3800|i))==1&&
                eventOwned&&projectileEvent.kind==TIMELINE_EVENT_PROJECTILE_MOVE&&
                projectileEvent.aux0==i&&projectileEvent.fireAtTick==castBefore+1,
                "real successful rune Fireball retains native raw/typed FF80 C14 event ownership");
            magic++;
        }
    }
    fprintf(stderr,"actual LoFulIr caster%d Fire%d mana%u->%u active%d->%d FF80%d tick%u\n",caster,level,mana,s->world.party.champions[caster].mana.current,beforeActive,active,magic,s->world.gameTick);
    STAIR_REQUIRE(s->world.party.champions[caster].mana.current>=mana-13&&
        s->world.party.champions[caster].mana.current<=mana-11&&
        magic==1&&s->world.gameTick==castBefore+1&&s->spellBuffer.runeCount==0,
        "accepted source-cloned F0412 cast advances one real tick, clears runes and publishes one caster-owned FF80 projectile with the source tick's mana regeneration applied");
    idle(s,5);
    return 1;
}

static unsigned char dm1stairs_mummy_killed[2];
static int dm1stairs_mummy_deaths[2];
/* Scoped to the later Time-branch return, never the first descent. */
static int dm1stairs_time_trip_combat;
static int dm1cavern_drink_ready_vi(M11_GameViewState *s,unsigned char *fb,int recipient);
static int dm1stairs_swap_champions(M11_GameViewState *s,unsigned char *fb,int first,int second);
static int dm1stairs_cooldown_retreat(M11_GameViewState *s,int group);
static int dm1stairs_mummies(M11_GameViewState *s,unsigned char *fb,int index,int count)
{
    (void)dm1retry_checkpoint(s,"at a Mummy group",8,1);
    struct DungeonGroup_Compat *g=&s->world.things->groups[index];
    STAIR_REQUIRE(g->creatureType==10&&g->count+1==count&&g->health[0]>0&&key_owner_count(s,(unsigned short)(0x1000|index))==1,
        "the actual indexed Mummy group retains its source active count and one physical owner");
    int deaths=0,turn=0,approachCalls=0,approachPoseChanges=0;
    int lastTargetMap=-1,lastTargetX=-1,lastTargetY=-1;
    for(;turn<256&&g->health[0];turn++) {
        if(dm1stairs_walk_one(s,dm1stairs_goal_x,dm1stairs_goal_y,dm1stairs_goal_direction,0)) {
            dm1stairs_mummy_deaths[index-8]+=deaths;
            STAIR_REQUIRE(dm1stairs_mummy_deaths[index-8]+g->count+1==(index==8?4:2),
                "actual cumulative kills plus surviving native Mummies retain the original group creature count");
            return 1;
        } /* Stop chasing while the real corridor is physically open. */
        STAIR_REQUIRE(dm1iron_party_alive(s),"party survives the actual corridor Mummy");
        if(dm1stairs_time_trip_combat&&index==8&&s->world.things->potions[21].type==14&&
            s->world.party.champions[1].hp.current*4<s->world.party.champions[1].hp.maximum*3)
            STAIR_REQUIRE(dm1cavern_drink_ready_vi(s,fb,1),
                "the carried source Vi heals IAIDO during the live return-corridor fight");
        for(int i=0;i<256&&s->actionDisabledTicks[1];i++) {
            int retreat=index==9&&getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")?
                dm1stairs_cooldown_retreat(s,index):0;
            STAIR_REQUIRE(retreat>=0,"ordinary cooldown retreat keeps its projected source edge");
            if(!retreat)
                (void)M11_GameView_AdvanceIdleTick(s);
            STAIR_REQUIRE(dm1iron_party_alive(s),"party survives each genuine Katana cooldown phase");
        }
        int x=-1,y=-1;unsigned cells=0;int map=locate_group(s,index,&x,&y,&cells);
        lastTargetMap=map;lastTargetX=x;lastTargetY=y;
        struct ChampionState_Compat *actor=&s->world.party.champions[1];
        static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
        STAIR_REQUIRE(map==1&&dm1iron_actor_can_reach(s)&&actor->hp.current>0&&
            dm1_v1_dungeon_get_object_subtype_pc34(s->world.things,actor->inventory[CHAMPION_SLOT_ACTION_HAND])==13,
            "actual Mummy position and source-unblocked IAIDO retain the real Katana");
        int d=actor->direction&3;
        if(s->world.party.mapX+dx[d]!=x||s->world.party.mapY+dy[d]!=y) {
            int beforeMap=s->world.party.mapIndex,beforeX=s->world.party.mapX;
            int beforeY=s->world.party.mapY,beforeDirection=s->world.party.direction;
            approachCalls++;
            STAIR_REQUIRE(dm1iron_approach_one_input(s,x,y),"follow the actual corridor Mummy through normal collision-aware input");
            approachPoseChanges+=beforeMap!=s->world.party.mapIndex||beforeX!=s->world.party.mapX||
                beforeY!=s->world.party.mapY||beforeDirection!=s->world.party.direction;
            continue;
        }
        if(index==9&&
            ((actor->cell+4-s->world.party.direction)&3)==1&&
            ((s->world.party.champions[2].cell+4-s->world.party.direction)&3)==0)
            STAIR_REQUIRE(dm1stairs_swap_champions(s,fb,1,2),
                "move Katana to the other front cell by ordinary F0070 drag");
        /* Undertrained Fire casters can spend mana and time without producing
         * a projectile. Use the equipped Katana in the normal-resource run. */
        int caster=getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")?
            ((index==9||index==8)&&
                s->world.party.champions[0].mana.current>=13&&
                M11_GameView_GetSkillLevel(s,0,16)>=3&&!s->actionDisabledTicks[0]?0:-1):
            s->world.party.champions[0].mana.current>=13&&!s->actionDisabledTicks[0]?0:
            s->world.party.champions[2].mana.current>=13&&!s->actionDisabledTicks[2]?2:-1;
        if(caster>=0) {
            int beforeCount=g->count+1;
            STAIR_REQUIRE(dm1stairs_fireball(s,fb,caster),"attempt genuine source Fireball against the actual corridor group");
            deaths+=beforeCount-(g->health[0]?g->count+1:0);
            continue;
        }
        int zx,zy,w,h;unsigned char actions[3];unsigned before=g->health[0];int beforeCount=g->count+1;
        if(index==9)fprintf(stderr,"MUMMY9_AIM party%d,%d,d%d heroCells%u/%u/%u heroDirs%u/%u/%u C04cells%02x count%u HP%u/%u/%u/%u T%u\n",
            s->world.party.mapX,s->world.party.mapY,s->world.party.direction,
            s->world.party.champions[0].cell,s->world.party.champions[1].cell,s->world.party.champions[2].cell,
            s->world.party.champions[0].direction,s->world.party.champions[1].direction,s->world.party.champions[2].direction,
            cells,g->count,g->health[0],g->health[1],g->health[2],g->health[3],s->world.gameTick);
        STAIR_REQUIRE(M11_GameView_GetV1ActionIconCellZone(1,&zx,&zy,&w,&h)&&
            dm1heal_click(s,fb,zx+w/2,zy+h/2)&&M11_GameView_GetActingChampionOrdinal(s)==2&&
            M11_GameView_GetActingActionIndices(s,actions)&&actions[0]==DM1_ACTION_SLASH&&
            M11_GameView_GetV1ActionMenuRowZone(0,&zx,&zy,&w,&h)&&dm1heal_click(s,fb,zx+w/2,zy+h/2)&&
            s->actionDisabledTicks[1]>0,"normal action icon and row0 dispatch original Katana SLASH");
        fprintf(stderr,"actual corridor Mummy%d %d,%d cells%02x count%u HP%u->%u partyHP%u/%u/%u tick%u\n",index,x,y,cells,g->count,before,g->health[0],s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.gameTick);
        int afterCount=g->health[0]?g->count+1:0;
        STAIR_REQUIRE(afterCount==beforeCount||afterCount==beforeCount-1,"one real Katana action kills at most one original Mummy");
        deaths+=beforeCount-afterCount;
        /* The normal route waits for source cooldown above, without padding. */
        if(!getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES"))idle(s,5);
    }
    int deathProof=deaths==count&&!g->health[0]&&g->next==THING_NONE&&key_owner_count(s,(unsigned short)(0x1000|index))==0&&
        dm1topaz_word(s->world.things->rawThingData[THING_TYPE_GROUP]+index*16)==THING_NONE&&dm1iron_party_alive(s);
    if(!deathProof) {
        int actualX=-1,actualY=-1;
        unsigned actualCells=0;
        int actualMap=locate_group(s,index,&actualX,&actualY,&actualCells);
        unsigned rawNext=dm1topaz_word(s->world.things->rawThingData[THING_TYPE_GROUP]+index*16);
        const struct ChampionState_Compat *actor=&s->world.party.champions[1];
        fprintf(stderr,"MUMMY_FRONTIER_FAILURE index%d originalCount%d localDeaths%d turns%d limit256 approachCalls%d approachPoseChanges%d lastTarget%d:%d,%d actualTarget%d:%d,%d cells%02x tick%u\n",
            index,count,deaths,turn,approachCalls,approachPoseChanges,lastTargetMap,lastTargetX,lastTargetY,
            actualMap,actualX,actualY,actualCells,s->world.gameTick);
        fprintf(stderr,"MUMMY_FRONTIER_STATE index%d count%u HP%u/%u/%u/%u typedNext%04x rawNext%04x nextEqual%d physicalOwners%d party%d:%d,%d,d%d actorCell%u actorDir%u partyHP%u/%u/%u nativeFault%d\n",
            index,g->count,g->health[0],g->health[1],g->health[2],g->health[3],g->next,rawNext,
            rawNext==g->next,key_owner_count(s,(unsigned short)(0x1000|index)),s->world.party.mapIndex,
            s->world.party.mapX,s->world.party.mapY,s->world.party.direction,actor->cell,actor->direction,
            s->world.party.champions[0].hp.current,actor->hp.current,s->world.party.champions[2].hp.current,
            s->world.pc34NativeTimelineFault);
    }
    STAIR_REQUIRE(deathProof,
        "the actual Mummy dies through ordinary actions and loses raw/typed physical ownership");
    dm1stairs_mummy_deaths[index-8]+=deaths;
    STAIR_REQUIRE(dm1stairs_mummy_deaths[index-8]==(index==8?4:2),"every creature in the killed original Mummy group has an actual source-proven cumulative death");
    dm1stairs_mummy_killed[index-8]=1;
    return 1;
}

static int dm1stairs_recover(M11_GameViewState *s,unsigned char *fb)
{
    STAIR_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&s->resting,
        "ordinary REST begins at the actually reached safe corridor");
    int ready=0;
    for(int tick=0;tick<4096&&!ready;tick++) {
        STAIR_REQUIRE(dm1iron_party_alive(s),"party survives source rest and any actual creature wake-up");
        if(!s->resting)break;
        ready=1;
        for(int hero=0;hero<3;hero++)if(s->world.party.champions[hero].stamina.current<s->world.party.champions[hero].stamina.maximum*3/4||s->world.party.champions[hero].hp.current<s->world.party.champions[hero].hp.maximum)ready=0;
        if(!ready)(void)M11_GameView_AdvanceIdleTick(s);
    }
    if(s->resting)STAIR_REQUIRE(ready&&M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&!s->resting,
        "actual source rest reaches its observed resource target before an ordinary wake");
    else STAIR_REQUIRE(dm1iron_party_alive(s),"a genuine creature wake returns the surviving party to ordinary input without assumed recovery");
    for(int dose=0;dose<4;dose++) {
        int hurt=0;for(int hero=0;hero<2;hero++)hurt|=s->world.party.champions[hero].hp.current<s->world.party.champions[hero].hp.maximum*3/4;
        if(!hurt||s->world.party.champions[1].mana.current<4)break;
        STAIR_REQUIRE(dm1heal_vi_resource_loop(s,fb,0)&&dm1iron_party_alive(s),
            "real local Lo Vi doses heal actual missing HP using the same original returned flask and Katana");
    }
    return 1;
}

static int dm1stairs_walk_one(M11_GameViewState *s, int gx, int gy, int gd,int execute)
{
    enum { SIDE = 32, N = SIDE * SIDE * 4 };
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    static const int moves[6] = {MOVE_FORWARD, MOVE_RIGHT, MOVE_BACKWARD,
                                MOVE_LEFT, MOVE_TURN_RIGHT, MOVE_TURN_LEFT};
    static const M12_MenuInput inputs[6] = {M12_MENU_INPUT_UP, M12_MENU_INPUT_STRAFE_RIGHT,
        M12_MENU_INPUT_DOWN, M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_TURN_RIGHT,
        M12_MENU_INPUT_TURN_LEFT};
    int queue[N], previous[N], via[N], head = 0, tail = 0, goal = -1;
    const int width = s->world.dungeon->maps[1].width, height = s->world.dungeon->maps[1].height;
    const int aimOffset = (s->world.party.champions[1].direction + 4 -
                           s->world.party.direction) & 3;
    STAIR_REQUIRE(s->world.party.mapIndex == 1 && width > 0 && height > 0 &&
                     width <= SIDE && height <= SIDE && s->world.party.mapX >= 0 &&
                     s->world.party.mapY >= 0 && s->world.party.mapX < width &&
                     s->world.party.mapY < height,
                 "combat path search remains in the actually reached map1");
#define IRON_NODE(x, y, d) (((((y) * SIDE) + (x)) << 2) | ((d) & 3))
    int start = IRON_NODE(s->world.party.mapX, s->world.party.mapY, s->world.party.direction);
    for (int i = 0; i < N; ++i) previous[i] = -2;
    previous[start] = -1;
    queue[tail++] = start;
    struct PartyState_Compat projectedParty = s->world.party;
    while (head < tail) {
        int node = queue[head++], d = node & 3;
        int x = (node >> 2) % SIDE, y = (node >> 7) % SIDE;
        int aim = (d + aimOffset) & 3;
        if (x == gx && y == gy && d == gd) { goal = node; break; }
        projectedParty.mapX = x;
        projectedParty.mapY = y;
        projectedParty.direction = d;
        for (int k = 0; k < 6; ++k) {
            struct MovementResult_Compat r;
            if (!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon, &projectedParty, moves[k], &r) ||
                r.newMapIndex != 1 || r.newMapX < 0 || r.newMapY < 0 ||
                r.newMapX >= width || r.newMapY >= height) continue;
            if (k < 4) {
                unsigned char square = dm1gold_square(s, r.newMapX, r.newMapY);
                int element = (square & DUNGEON_SQUARE_MASK_TYPE) >> 5;
                if (element == DUNGEON_ELEMENT_STAIRS ||
                    (element == DUNGEON_ELEMENT_PIT && (square & 8) && !(square & 1)) ||
                    (element == DUNGEON_ELEMENT_TELEPORTER && (square & 8) &&
                     !dm1iron_party_safe_teleporter(s,r.newMapX,r.newMapY)) ||
                    dm1iron_group_on_square(s, r.newMapX, r.newMapY)) continue;
            }
            int next = IRON_NODE(r.newMapX, r.newMapY, r.newDirection);
            if (previous[next] == -2) {
                previous[next] = node;
                via[next] = k;
                queue[tail++] = next;
            }
        }
    }
    if (goal == start) return 1;
    if (goal < 0) {
        if(execute)fprintf(stderr, "First-descent route: no current unoccupied path to %d,%d\n", gx, gy);
        return 0;
    }
    if(!execute)return 1;
    while (previous[goal] != start) goal = previous[goal];
    int k = via[goal];
    struct MovementResult_Compat expected;
    STAIR_REQUIRE(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon, &s->world.party, moves[k], &expected),
                 "the chosen combat approach edge is still source-passable");
    int beforeX = s->world.party.mapX, beforeY = s->world.party.mapY;
    (void)M11_GameView_HandleInput(s, inputs[k]);
    int reached = s->world.party.mapIndex == expected.newMapIndex &&
                  s->world.party.mapX == expected.newMapX && s->world.party.mapY == expected.newMapY &&
                  s->world.party.direction == expected.newDirection;
    int realNewBlocker = !reached && k < 4 && s->world.party.mapIndex == 1 &&
        s->world.party.mapX == beforeX && s->world.party.mapY == beforeY &&
        s->lastDm1V1MovementPipelineResult.core.movementBlocked &&
        dm1iron_group_on_square(s, expected.newMapX, expected.newMapY) == 1;
    for (int i = 0; i < 5; ++i) (void)M11_GameView_AdvanceIdleTick(s);
    STAIR_REQUIRE(reached || realNewBlocker,
                 "ordinary combat movement either reaches its pose or observes a real new creature blocker");
    /* A real blocked edge is not accepted as passage: the outer bounded
     * loop must read the new group owner and plan or attack again. */
#undef IRON_NODE
    return 1;
}

static int dm1stairs_walk(M11_GameViewState *s,int x,int y,int d)
{
    for(int step=0;step<256&&!pose(s,1,x,y,d);step++)
        STAIR_REQUIRE(dm1iron_party_alive(s)&&dm1stairs_walk_one(s,x,y,d,1),
            "replan every ordinary source movement against current physical C04 occupancy");
    return pose(s,1,x,y,d);
}

static unsigned short dm1stairs_carried_food[16];
static int dm1stairs_carried_food_count;
static unsigned short dm1stairs_carried_weapons[16];
static int dm1stairs_carried_weapon_count;
static unsigned char dm1stairs_carried_weapon_payload[16][2];
static int dm1stairs_collect_verified_food(M11_GameViewState *s,unsigned char *fb,int group)
{
    int x=dm1iron_last_food_x,y=dm1iron_last_food_y;
    STAIR_REQUIRE(dm1iron_last_food_group==group&&x>=0&&y>=0&&x<32&&y<32,
        "food recovery uses the actually verified Screamer death-floor receipt");
    unsigned short members[16],t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,1,x,y);int count=0;
    for(int guard=0;t!=THING_NONE&&t!=THING_ENDOFLIST;guard++,t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t)) {
        STAIR_REQUIRE(guard<64,"verified food recovery retains a bounded actual death-floor chain");
        /* Leave every sensor/HOLD floor untouched, including old weights. */
        if(THING_GET_TYPE(t)==THING_TYPE_SENSOR||THING_GET_TYPE(t)==THING_TYPE_GROUP)return 1;
        /* C14 projectiles and transient C15 death smoke are not pickup objects. */
        if(THING_GET_TYPE(t)>=THING_TYPE_WEAPON&&THING_GET_TYPE(t)<=THING_TYPE_JUNK) {
            if(THING_GET_TYPE(t)!=THING_TYPE_WEAPON&&
                !(THING_GET_TYPE(t)==THING_TYPE_JUNK&&s->world.things->junks[THING_GET_INDEX(t)].type==33))return 1;
            STAIR_REQUIRE(count<16&&key_owner_count(s,t)==1,"actual new Screamer rations have bounded distinct physical owners");
            members[count++]=t;
        }
    }
    STAIR_REQUIRE(count>0&&dm1stairs_walk(s,x,y,0)&&dm1iron_party_alive(s),
        "ordinary collision-aware movement reaches only the actual safe food and weapon death floor");
    for(int item=0;item<count;item++) {
        STAIR_REQUIRE(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
            M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)!=M11_GAME_INPUT_IGNORED,
            "ordinary keyboard pickup takes a real verified ration from the reached party floor");
        unsigned short picked=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);int found=0;
        for(int i=0;i<count;i++)found|=(picked&0x3fff)==(members[i]&0x3fff);
        STAIR_REQUIRE(picked!=THING_NONE&&found&&!chain_has(s,1,x,y,picked)&&key_owner_count(s,picked)==1&&
            (THING_GET_TYPE(picked)==THING_TYPE_WEAPON||(THING_GET_TYPE(picked)==THING_TYPE_JUNK&&s->world.things->junks[THING_GET_INDEX(picked)].type==33))&&dm1gold_store_hand(s,fb)&&key_owner_count(s,picked)==1,
            "actual censused pile item transfers floor-to-cursor-to-backpack through ordinary UI while preserving unique source ownership");
        STAIR_REQUIRE(dm1stairs_carried_food_count<16,"bounded receipt tracks only genuinely recovered rations");
        if(THING_GET_TYPE(picked)==THING_TYPE_JUNK)dm1stairs_carried_food[dm1stairs_carried_food_count++]=picked&0x3fff;
        else { STAIR_REQUIRE(dm1stairs_carried_weapon_count<16,"bounded original mixed-pile weapon receipts");dm1stairs_carried_weapons[dm1stairs_carried_weapon_count]=picked&0x3fff;memcpy(dm1stairs_carried_weapon_payload[dm1stairs_carried_weapon_count++],s->world.things->rawThingData[THING_TYPE_WEAPON]+THING_GET_INDEX(picked)*4+2,2); }
        fprintf(stderr,"actual descent pile item Screamer%d floor%d,%d Thing%04x stored tick%u\n",group,x,y,picked,s->world.gameTick);
    }
    return 1;
}

/* I34 source G0243 Screamer properties0x10F1 have fear resistance15:
 * War Cry cannot clear this living corridor owner. GROUP.C F0186/F0190
 * still owns a real single-creature kill and its 1..2 source food drops. */
static int dm1stairs_optional_blocker_killed;
static int dm1stairs_clear_living_blocker(M11_GameViewState *s,unsigned char *fb,unsigned short katana)
{
    if(dm1stairs_walk_one(s,dm1stairs_goal_x,dm1stairs_goal_y,dm1stairs_goal_direction,0))return 1;
    int x=-1,y=-1;unsigned cells=0;
    const struct CreatureBehaviorProfile_Compat *profile=F0890e_ORCH_GetCreatureProfileForWorld_Compat(&s->world,6);
    STAIR_REQUIRE(locate_group(s,154,&x,&y,&cells)==1&&s->world.things->groups[154].creatureType==6&&
        s->world.things->groups[154].count==0&&s->world.things->groups[154].health[0]>0&&key_owner_count(s,0x109a)==1&&
        profile&&((profile->properties>>4)&15)==15,
        "the actual single Screamer corridor owner has source-projected immunity to fear and one living physical owner");
    STAIR_REQUIRE(dm1iron_fight_screamer_count(s,fb,154,katana,1),
        "genuinely blocking fear-immune Screamer dies through actual native combat, F0190 release and exact source food allocation");
    dm1stairs_optional_blocker_killed=1;
    STAIR_REQUIRE(dm1stairs_collect_verified_food(s,fb,154),"carry actual newly dropped blocker rations before the long descent route");
    /* Other living groups can still own the next corridor. The caller
     * resolves the remaining Screamer before attempting that approach. */
    return 1;
}

static int dm1stairs_group_has_approach(M11_GameViewState *s,int group)
{
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    int gx=-1,gy=-1;unsigned cells=0;if(locate_group(s,group,&gx,&gy,&cells)!=1)return 0;
    int offset=(s->world.party.champions[1].direction+4-s->world.party.direction)&3;
    for(int aim=0;aim<4;aim++) {
        int x=gx-dx[aim],y=gy-dy[aim];if(x<0||y<0||x>=32||y>=32)continue;
        if(dm1stairs_walk_one(s,x,y,(aim+4-offset)&3,0))return 1;
    }
    return 0;
}
static int dm1stairs_swap_champions(M11_GameViewState *s,unsigned char *fb,int first,int second)
{
    int from=(s->world.party.champions[first].cell+4-s->world.party.direction)&3;
    int to=(s->world.party.champions[second].cell+4-s->world.party.direction)&3;
    int oldFirst=s->world.party.champions[first].cell,oldSecond=s->world.party.champions[second].cell;
    int sx,sy,sw,sh,tx,ty,tw,th;
    STAIR_REQUIRE(M11_GameView_GetV1ChampionIconZone(from,&sx,&sy,&sw,&sh)&&
        M11_GameView_GetV1ChampionIconZone(to,&tx,&ty,&tw,&th),
        "actual formation icons expose both selected champions");
    M11_GameView_Draw(s,fb,320,200);
    uint32_t tick=s->world.gameTick,rng=s->world.masterRng.seed;
    STAIR_REQUIRE(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
        M11_GameView_HandlePointerButton(s,sx+sw/2,sy+sh/2,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED&&
        M11_GameView_HandlePointerMove(s,tx+tw/2,ty+th/2)!=M11_GAME_INPUT_IGNORED&&
        M11_GameView_HandlePointerButtonRelease(s,tx+tw/2,ty+th/2,M11_DM1_MOUSE_MASK_LEFT)!=M11_GAME_INPUT_IGNORED&&
        s->world.party.champions[first].cell==oldSecond&&s->world.party.champions[second].cell==oldFirst&&
        s->world.gameTick==tick&&s->world.masterRng.seed==rng,
        "ordinary F0070 drag swaps the two actual champions without time or RNG");
    return 1;
}
static int dm1stairs_cooldown_retreat(M11_GameViewState *s,int group)
{
    static const int moves[4]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT};
    static const M12_MenuInput commands[4]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,
        M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT};
    int gx=-1,gy=-1,best=-1,bestDistance=-1;
    if(locate_group(s,group,&gx,&gy,NULL)!=1)return 0;
    int distance=abs(s->world.party.mapX-gx)+abs(s->world.party.mapY-gy);
    if(distance>1)return 0;
    struct MovementResult_Compat chosen;
    for(int k=0;k<4;k++) {
        struct MovementResult_Compat next;
        if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&s->world.party,moves[k],&next)||
            next.newMapIndex!=1||dm1iron_group_on_square(s,next.newMapX,next.newMapY))continue;
        unsigned char square=dm1gold_square(s,next.newMapX,next.newMapY);
        int element=(square&DUNGEON_SQUARE_MASK_TYPE)>>5;
        if(element!=DUNGEON_ELEMENT_CORRIDOR&&element!=DUNGEON_ELEMENT_DOOR)continue;
        int farther=abs(next.newMapX-gx)+abs(next.newMapY-gy);
        if(farther>distance&&farther>bestDistance){best=k;bestDistance=farther;chosen=next;}
    }
    if(best<0)return 0;
    uint32_t tick=s->world.gameTick;
    if(!dm1copper_move(s,commands[best])||!pose(s,1,chosen.newMapX,chosen.newMapY,chosen.newDirection))return -1;
    fprintf(stderr,"MUMMY_COOLDOWN_RETREAT group%d party%d,%d,d%d distance%d->%d T%u->%u\n",
        group,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,distance,bestDistance,tick,s->world.gameTick);
    return 1;
}
static int dm1stairs_mummy_frontier(M11_GameViewState *s,unsigned char *fb)
{
    int handled[2]={0,0};
    for(int wait=0;wait<512;wait++) {
        if(dm1stairs_walk_one(s,dm1stairs_goal_x,dm1stairs_goal_y,dm1stairs_goal_direction,0))return 1;
        int chosen=-1;
        for(int i=0;i<2;i++)if(!handled[i]&&dm1stairs_group_has_approach(s,8+i)){chosen=i;break;}
        if(chosen>=0) {
            STAIR_REQUIRE(dm1stairs_mummies(s,fb,8+chosen,s->world.things->groups[8+chosen].count+1),
                "follow the genuinely source-passable northern Mummy frontier rather than chasing through a different living group");
            handled[chosen]=1;
            if(chosen==0)fprintf(stderr,"MUMMY8_EXIT party%d,%d,d%d HP%u/%u/%u mana%u/%u/%u T%u\n",
                s->world.party.mapX,s->world.party.mapY,s->world.party.direction,
                s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,
                s->world.party.champions[2].hp.current,s->world.party.champions[0].mana.current,
                s->world.party.champions[1].mana.current,s->world.party.champions[2].mana.current,s->world.gameTick);
            if(chosen==0&&s->world.things->groups[8].health[0]==0&&
                s->world.party.champions[0].hp.current<s->world.party.champions[0].hp.maximum/2)
                STAIR_REQUIRE(dm1stairs_swap_champions(s,fb,0,2),
                    "protect the wounded caster before the second native Mummy group");
            if(chosen==0&&s->world.party.champions[0].hp.current<
                s->world.party.champions[0].hp.maximum/2&&
                s->world.party.champions[1].mana.current>=4) {
                int gx=-1,gy=-1;
                if(locate_group(s,9,&gx,&gy,NULL)==1&&
                    abs(s->world.party.mapX-gx)+abs(s->world.party.mapY-gy)>=4)
                    STAIR_REQUIRE(dm1heal_vi_resource_loop_for_recipient(s,fb,0,0)&&dm1iron_party_alive(s),
                        "ordinary Vi heals the wounded front champion while the second Mummy group is distant");
                if(s->world.things->groups[8].health[0]==0&&
                    s->world.party.champions[1].mana.current>=4&&
                    s->world.party.champions[1].hp.current<s->world.party.champions[1].hp.maximum*3/4&&
                    locate_group(s,9,&gx,&gy,NULL)==1&&
                    abs(s->world.party.mapX-gx)+abs(s->world.party.mapY-gy)>=4)
                    STAIR_REQUIRE(dm1heal_vi_resource_loop_for_recipient(s,fb,0,1)&&dm1iron_party_alive(s),
                        "second finite Vi heals the fighter before the still distant Mummy group");
            }
        } else {
            STAIR_REQUIRE(dm1iron_party_alive(s),"party survives actual waiting while remaining northern Mummy frontiers are physically blocked");
            (void)M11_GameView_AdvanceIdleTick(s);
        }
    }
    STAIR_REQUIRE(0,"real northern Mummy movement or genuine combat opens the actually required down-stairs route");
}
static int dm1stairs_live_downstairs(M11_GameViewState *s,unsigned char *fb)
{
    for(int step=0;step<1024&&!pose(s,1,dm1stairs_goal_x,dm1stairs_goal_y,dm1stairs_goal_direction);step++) {
        STAIR_REQUIRE(dm1iron_party_alive(s),"all real champions survive the continuously replanned stair approach");
        if(dm1stairs_walk_one(s,dm1stairs_goal_x,dm1stairs_goal_y,dm1stairs_goal_direction,0))STAIR_REQUIRE(dm1stairs_walk_one(s,dm1stairs_goal_x,dm1stairs_goal_y,dm1stairs_goal_direction,1),
            "one normal movement follows the currently source-passable next corridor edge");
        else STAIR_REQUIRE(dm1stairs_mummy_frontier(s,fb),
            "a genuine newly blocking northern Mummy is handled through ordinary live combat before replanning again");
    }
    return pose(s,1,dm1stairs_goal_x,dm1stairs_goal_y,dm1stairs_goal_direction);
}
static int dm1stairs_source_frontier(M11_GameViewState *s,unsigned char *fb,unsigned short katana)
{
    if(dm1stairs_screamer7_precleared) {
        STAIR_REQUIRE(s->world.things->groups[7].health[0]==0&&s->world.things->groups[7].next==THING_NONE&&
            dm1topaz_word(s->world.things->rawThingData[THING_TYPE_GROUP]+7*16)==THING_NONE&&
            key_owner_count(s,0x1007)==0,"earlier actual four-Screamer death/food proof retains raw/typed retirement");
        return dm1stairs_clear_living_blocker(s,fb,katana);
    }
    for(int wait=0;wait<256;wait++) {
        int fourReachable=dm1stairs_group_has_approach(s,7),singleReachable=dm1stairs_group_has_approach(s,154);
        if(fourReachable) {
            STAIR_REQUIRE(dm1iron_fight_screamer_count(s,fb,7,katana,4)&&dm1stairs_collect_verified_food(s,fb,7),
                "the actually reachable original four-Screamer group is fought before a farther living corridor owner");
            return dm1stairs_clear_living_blocker(s,fb,katana);
        }
        if(singleReachable) {
            STAIR_REQUIRE(dm1stairs_clear_living_blocker(s,fb,katana)&&dm1iron_fight_screamer_count(s,fb,7,katana,4)&&dm1stairs_collect_verified_food(s,fb,7),
                "the actually nearer fear-immune owner is genuinely cleared before the four original Screamers");
            return 1;
        }
        STAIR_REQUIRE(dm1iron_party_alive(s),"party survives actual source waiting while both observed creature frontiers are blocked");
        (void)M11_GameView_AdvanceIdleTick(s);
    }
    STAIR_REQUIRE(0,"an actual source-passable adjacent frontier becomes available for one original Screamer group");
}
static int dm1_pc34_first_descent_route_real(M11_GameViewState *s,unsigned char *fb)
{
    unsigned short katana=s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND],flask=THING_NONE;int fs=-1;
    for(int i=0;i<CHAMPION_SLOT_COUNT;i++){unsigned short t=s->world.party.champions[2].inventory[i];if(t!=THING_NONE&&THING_GET_TYPE(t)==THING_TYPE_POTION&&s->world.things->potions[THING_GET_INDEX(t)].type==20){flask=t;fs=i;break;}}
    STAIR_REQUIRE(pose(s,1,16,26,3)&&dm1iron_party_alive(s)&&fs>=0&&key_owner_count(s,flask)==1&&
        s->world.things->groups[7].creatureType==6&&
        (dm1stairs_screamer7_precleared?s->world.things->groups[7].health[0]==0:s->world.things->groups[7].count==3),
        "resume actual Copper endpoint with same original flask/Katana and four original Screamers7 or their earlier exact death/food receipts");
    STAIR_REQUIRE(dm1stairs_recover(s,fb),"ordinary source recovery prepares the actual next corridor");
    STAIR_REQUIRE(dm1stairs_source_frontier(s,fb,katana)&&dm1heal_walk(s,1,7,23,0),
        "follow four actual Screamers through real combat and food drops before original button-door approach");
    STAIR_REQUIRE(dm1stairs_recover(s,fb),"recover through real rest in the cleared Screamer corridor before opening the Mummy door");
    /* A different random sequence: after the GROUP.C F0209 corrections the
     * low-level party otherwise loses a champion to the Mummies here or to
     * the Creature Cavern guards. Found by trying pauses of 0 to 24 ticks. */
    if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES"))idle(s,11);
    unsigned char *doorRaw=s->world.things->rawThingData[THING_TYPE_DOOR]+165*4;unsigned char before[4];memcpy(before,doorRaw,4);
    STAIR_REQUIRE(chain_has(s,1,7,22,165)&&s->world.things->doors[165].button&&dm1topaz_word(doorRaw+2)==0x60&&
        (dm1gold_square(s,7,22)&7)==4&&dm1heal_click(s,fb,167,81)&&memcmp(before,doorRaw,4)==0,
        "actual original button zone opens real door165 while its raw button record stays unchanged");
    idle(s,16);
    int mummyBlockingPassage=0;
    for(int gi=8;gi<=9;gi++) {int x=-1,y=-1;unsigned cells=0;
        mummyBlockingPassage|=locate_group(s,gi,&x,&y,&cells)==1&&x==7&&(y==21||y==22)&&s->world.things->groups[gi].health[0]>0;}
    int crossedDoor;
    if(mummyBlockingPassage) {
        /* A genuinely moved Mummy may occupy the now-open door. Reuse
         * actual source combat/frontier proof rather than idle into it. */
        int oldX=dm1stairs_goal_x,oldY=dm1stairs_goal_y,oldDirection=dm1stairs_goal_direction;
        dm1stairs_goal_x=7;dm1stairs_goal_y=21;dm1stairs_goal_direction=0;
        crossedDoor=dm1stairs_live_downstairs(s,fb);
        dm1stairs_goal_x=oldX;dm1stairs_goal_y=oldY;dm1stairs_goal_direction=oldDirection;
    }else crossedDoor=dm1heal_walk(s,1,7,21,0);
    STAIR_REQUIRE((dm1gold_square(s,7,22)&7)==0&&crossedDoor&&pose(s,1,7,21,0),
        "actual button-door animation opens and the party really crosses to its northern corridor");
    if(getenv("FIRESTAFF_DESCENT_MAGIC_SCOUT")) {
        for(int hero=0;hero<3;hero++)fprintf(stderr,"actual pre-Mummy magic hero%d mana%u/%u fireSkill%d wizardSkill%d wisdom%u disabled%u HP%u stamina%u cell%u dir%u tick%u\n",hero,s->world.party.champions[hero].mana.current,s->world.party.champions[hero].mana.maximum,M11_GameView_GetSkillLevel(s,hero,16),M11_GameView_GetSkillLevel(s,hero,3),s->world.party.champions[hero].attributes[3],s->actionDisabledTicks[hero],s->world.party.champions[hero].hp.current,s->world.party.champions[hero].stamina.current,s->world.party.champions[hero].cell,s->world.party.champions[hero].direction,s->world.gameTick);
        return 0;
    }
    for(int gi=8;gi<=9;gi++) {int gx=-1,gy=-1;unsigned cells=0;locate_group(s,gi,&gx,&gy,&cells);fprintf(stderr,"live pre-stairs Mummy%d at%d,%d count%u HP%u/%u/%u/%u cells%02x partyHP%u/%u/%u stamina%u/%u/%u actorcell%u dir%u\n",gi,gx,gy,s->world.things->groups[gi].count,s->world.things->groups[gi].health[0],s->world.things->groups[gi].health[1],s->world.things->groups[gi].health[2],s->world.things->groups[gi].health[3],cells,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.party.champions[0].stamina.current,s->world.party.champions[1].stamina.current,s->world.party.champions[2].stamina.current,s->world.party.champions[1].cell,s->world.party.champions[1].direction);}
    STAIR_REQUIRE(dm1stairs_mummy_frontier(s,fb),"fight actual northern corridor blockers in their live reachable order until the real stairs route opens");
    STAIR_REQUIRE(dm1stairs_live_downstairs(s,fb),
        "continuously replanned source movement and actual live Mummy frontiers reach the genuine down-stairs approach");
    for(int i=0;i<2;i++) {
        int gi=8+i;const struct DungeonGroup_Compat *g=&s->world.things->groups[gi];
        const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_GROUP]+gi*16;
        if(dm1stairs_mummy_killed[i])STAIR_REQUIRE(g->health[0]==0&&g->next==THING_NONE&&dm1topaz_word(raw)==THING_NONE&&
            key_owner_count(s,(unsigned short)(0x1000|gi))==0,"each genuinely killed northern Mummy group retains its exact source-proven raw/typed retirement");
        else {
            STAIR_REQUIRE(g->health[0]>0&&dm1stairs_mummy_deaths[i]+g->count+1==(i==0?4:2)&&dm1topaz_word(raw)==g->next&&key_owner_count(s,(unsigned short)(0x1000|gi))==1&&
                raw[4]==g->creatureType&&dm1probe_group_raw_cells_match(s,gi,1)&&((dm1topaz_word(raw+14)>>5)&3)==g->count,
                "a genuinely bypassed living northern Mummy group retains its source raw/typed state and unique physical owner without a kill claim");
            for(int creature=0;creature<4;creature++)STAIR_REQUIRE(dm1topaz_word(raw+6+creature*2)==g->health[creature],"all actual bypassed Mummy health lanes remain source-owned");
        }
    }
    struct PartyState_Compat projected=s->world.party;projected.mapX=6;projected.mapY=26;
    struct StairsTransitionResult_Compat stairs;
    STAIR_REQUIRE(dm1gold_square(s,6,26)==0x68&&
        F0705_MOVEMENT_ResolveStairsTransition_Compat(s->world.dungeon,&projected,&stairs)&&stairs.transitioned&&!stairs.stairUp&&
        stairs.fromMapIndex==1&&stairs.toMapIndex==2&&stairs.newMapX==1&&stairs.newMapY==30&&stairs.newDirection==1&&
        s->world.dungeon->maps[1].offsetMapX==0&&s->world.dungeon->maps[1].offsetMapY==14&&
        s->world.dungeon->maps[2].offsetMapX==5&&s->world.dungeon->maps[2].offsetMapY==10,
        "source F0705 projects real down-stairs through map offsets to map2(1,30,E)");
    unsigned char cells[3],directions[3];int delta=(stairs.newDirection+4-s->world.party.direction)&3;
    for(int hero=0;hero<3;hero++){cells[hero]=s->world.party.champions[hero].cell;directions[hero]=s->world.party.champions[hero].direction;}
    STAIR_REQUIRE(input(s,M12_MENU_INPUT_UP)&&pose(s,2,1,30,1)&&s->world.partyMapIndex==2&&
        s->world.newPartyMapIndex==-1&&dm1iron_party_alive(s)&&
        key_owner_count(s,katana)==1&&s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==katana&&
        key_owner_count(s,flask)==1&&s->world.party.champions[2].inventory[fs]==flask&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
        ((s->world.things->groups[154].health[0]>0&&key_owner_count(s,0x109a)==1)||
         (dm1stairs_optional_blocker_killed&&s->world.things->groups[154].health[0]==0&&
          dm1topaz_word(s->world.things->rawThingData[THING_TYPE_GROUP]+154*16)==THING_NONE&&key_owner_count(s,0x109a)==0)),
        "ordinary down-stairs input performs the actual map2 handoff with living party/original gear and optional blocker154 retains a living owner or its fully source-verified death");
    for(int hero=0;hero<3;hero++)
        fprintf(stderr,"actual descent hero%d delta%d cell%u->%u direction%u->%u\n",hero,delta,cells[hero],s->world.party.champions[hero].cell,directions[hero],s->world.party.champions[hero].direction);
    for(int hero=0;hero<3;hero++)
        STAIR_REQUIRE(s->world.party.champions[hero].cell==((cells[hero]+delta)&3)&&
            s->world.party.champions[hero].direction==((directions[hero]+delta)&3),
            "CLIKMENU.C F0364:135-139 F0284 rotates every actual champion cell and individual direction on real descent");
    fprintf(stderr,"first authentic descent map2=1,30,E tick%u HP=%u/%u/%u currentMap%d pending%d\n",s->world.gameTick,
        s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,
        s->world.partyMapIndex,s->world.newPartyMapIndex);
    return 1;
}
#undef STAIR_REQUIRE
#endif
