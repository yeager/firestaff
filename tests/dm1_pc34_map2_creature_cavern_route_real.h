/* Natural Creature Cavern. MOVESENS.C F0276:1679-1690/F0272:1191-1210
 * owns party-only C003 and delayed SET; TIMELINE.C F0245:964-1000 owns
 * original C006 count RNG, F0185 allocation and C65 cooldown. No staging. */
#ifndef DM1_PC34_MAP2_CREATURE_CAVERN_ROUTE_REAL_H
#define DM1_PC34_MAP2_CREATURE_CAVERN_ROUTE_REAL_H
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include "dm1_v1_inventory_consumables_pc34_compat.h"
#include "csb_v1_f0070_champion_formation_pc34_compat.h"
#include "screenshot_m11.h"
#include "vga_palette_pc34_compat.h"
#define CAVERN_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Creature Cavern: %s at %d:(%d,%d,d%d) tick%u HP%u/%u/%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 0;}}while(0)

/* Optional later-route tactic: ordinary source F0070 input only. The
 * verified Cavern prefix leaves this callback unset. */
static int (*dm1cavern_tactical_formation)(M11_GameViewState *,unsigned char *);
static int dm1cavern_tactical_fast_commands;
static int dm1cavern_southern_live_path;
static int dm1cavern_northern_live_path;
static int dm1cavern_reserve_small_mummy_spells=1;
static int dm1cavern_recover_primary_spell;
static int dm1cavern_automatic_shelter_enabled=1;
static int (*dm1cavern_tactical_loot)(M11_GameViewState *,int,int,int);
static int (*dm1cavern_tactical_shelter)(M11_GameViewState *,unsigned char *);
static int dm1gem_place_formation(M11_GameViewState *,unsigned char *);
static int dm1cavern_wait_step_gate(M11_GameViewState *s)
{
 for(int wait=0;wait<64&&(s->dm1V1MovementPipeline.disabledMovementTicks>0||s->dm1V1MovementPipeline.projectileDisabledMovementTicks>0);wait++)
  (void)M11_GameView_AdvanceIdleTick(s);
 return dm1iron_party_alive(s)&&s->dm1V1MovementPipeline.disabledMovementTicks==0&&s->dm1V1MovementPipeline.projectileDisabledMovementTicks==0;
}
static int dm1cavern_report_party_failure(M11_GameViewState *s)
{
 if(dm1iron_party_alive(s))return 1;
 for(int h=0;h<s->world.party.championCount;h++) {
  const struct ChampionState_Compat *c=&s->world.party.champions[h];
  fprintf(stderr,"PARTY_FAILURE hero%d HP%u stamina%u/%u food%d water%d poison%u GT%u\n",
   h,c->hp.current,c->stamina.current,c->stamina.maximum,c->food,c->water,c->poisonDose,s->world.gameTick);
 }
 DM1RuntimeEventReceipt_Compat events[DM1_RUNTIME_EVENT_RECEIPT_CAPACITY];
 uint64_t cursor=s->world.dm1RuntimeEventSequence>32?s->world.dm1RuntimeEventSequence-32:0,dropped=0;
 size_t n=DM1_RuntimeEventReceiptsSince_Compat(&s->world,&cursor,events,DM1_RUNTIME_EVENT_RECEIPT_CAPACITY,&dropped);
 for(size_t i=0;i<n;i++)if(events[i].kind==DM1_RUNTIME_EVENT_CHAMPION_DAMAGED)
  fprintf(stderr,"PARTY_FAILURE damage GT%u hero%d %d->%d damage%d\n",events[i].gameTick,
   events[i].championIndex,events[i].hpBefore,events[i].hpAfter,events[i].damage);
 return 0;
}
static int dm1cavern_command(M11_GameViewState *s,M12_MenuInput command)
{
 if(dm1cavern_tactical_fast_commands) {
  /* GAMELOOP.C has already aged G0310/G0311 on phase entry. Wait
   * only the real remaining gate, rather than adding five idle ticks. */
  /* The source gate can suppress turns as well as translation. Waiting only
   * before movement left the fast route issuing a turn while G0310 was still
   * active, so its predicted orientation diverged from the live party pose. */
  if(!dm1cavern_wait_step_gate(s))return 0;
  int accepted=M11_GameView_HandleInput(s,command)!=M11_GAME_INPUT_IGNORED;
  if(M11_GameView_UsesDm1SourceCommandQueue(s))
   for(int guard=0;guard<64&&s->dm1V1MovementPipeline.commandQueue.count;guard++)
    (void)M11_GameView_PollDm1SourceCommands(s);
  return dm1cavern_report_party_failure(s)&&accepted;
 }
 return input(s,command);
}
static uint32_t dm1cavern_generator_reenable_tick;
static unsigned char dm1cavern_generated_groups[1024];
static int dm1cavern_last_spell_index=-1;
static int dm1cavern_retired_spell_index=-1;
static int dm1cavern_retired_spell_count;
static int dm1cavern_reused_spell_count;
static int dm1cavern_watch_c14(M11_GameViewState *s,const char *where)
{
    for(int i=0;i<s->world.things->projectileCount;i++) {
        const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_PROJECTILE]+i*8;
        if(dm1topaz_word(raw)!=s->world.things->projectiles[i].next) {
            fprintf(stderr,"Cavern first C14 divergence %s tick%u slot%d rawNext%04x typedNext%04x active%d owners%d party%d,%d,d%d\n",where,
                s->world.gameTick,i,dm1topaz_word(raw),s->world.things->projectiles[i].next,s->world.projectiles.entries[i].reserved3,
                key_owner_count(s,(unsigned short)(0x3800|i)),s->world.party.mapX,s->world.party.mapY,s->world.party.direction);
            for(int x=0;x<32;x++)for(int y=0;y<32;y++)if(chain_has(s,2,x,y,(unsigned short)(0x3800|i)))
                fprintf(stderr,"Cavern divergent C14 physical square map2=%d,%d head%04x\n",x,y,
                    F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,2,x,y));
            return 0;
        }
    }
    if(dm1cavern_last_spell_index>=0) {
        int i=dm1cavern_last_spell_index;
        const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_PROJECTILE]+i*8;
        if(dm1topaz_word(raw)==THING_NONE&&s->world.things->projectiles[i].next==THING_NONE&&
            !s->world.projectiles.entries[i].reserved3) {
            int futureMoves=0;
            int native=F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline);
            int rows=native?F0720c_TIMELINE_GetCapacity_Compat(&s->world.timeline):s->world.timeline.count;
            for(int event=0;event<rows;event++) {
                struct TimelineEvent_Compat payload;struct DM1_Event_V1 source;
                if(native) {if(!F0731_TIMELINE_NativeSlotLookup_Compat(&s->world.timeline,event,&source,&payload))continue;}
                else payload=s->world.timeline.events[event];
                futureMoves+=payload.kind==TIMELINE_EVENT_PROJECTILE_MOVE&&payload.aux0==i;
            }
            /* PROJEXPL.C F0215 frees C14 by setting Next=FFFF; it does not
             * clear EventIndex. A retired slot may retain its former index. */
            CAVERN_REQUIRE(key_owner_count(s,(unsigned short)(0x3800|i))==0&&futureMoves==0&&
                s->world.things->projectiles[i].eventIndex==dm1topaz_word(raw+6),
                "actually retired spell has no physical or C49 event owner and retains matching raw/typed source fields");
            fprintf(stderr,"actual Cavern C14 retired slot%d rawNextFFFF typedNextFFFF runtime0 owners0 C49none retainedEventIndex%u tick%u\n",
                i,s->world.things->projectiles[i].eventIndex,s->world.gameTick);
            dm1cavern_retired_spell_index=i;
            dm1cavern_last_spell_index=-1;
            ++dm1cavern_retired_spell_count;
        }
    }
    return 1;
}
static unsigned short dm1cavern_prepared_flask=THING_NONE;
static unsigned char dm1cavern_prepared_payload[2];
static int dm1cavern_owners(const M11_GameViewState *,unsigned short);
static int dm1cavern_brew_ready_vi(M11_GameViewState *s,unsigned char *fb)
{
    int flaskSlot=-1,weaponSlot=-1,storageChampion=-1,emptyBox=-1;unsigned short flask=THING_NONE;
    for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++) {
        unsigned short t=s->world.party.champions[2].inventory[slot];
        if(t!=THING_NONE&&THING_GET_TYPE(t)==THING_TYPE_POTION&&
            (s->world.things->potions[THING_GET_INDEX(t)].type==20||s->world.things->potions[THING_GET_INDEX(t)].type==14))
            {flask=t;flaskSlot=slot;break;}
    }
    CAVERN_REQUIRE(flaskSlot>=0,"the original WUUF flask remains actually carried before preparing a dose");
    if(s->world.things->potions[THING_GET_INDEX(flask)].type==14)return 1;
    if(s->world.party.champions[1].mana.current<4)return 1;
    unsigned short katana=s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
    static const int storageOrder[3]={1,0,2};
    for(int owner=0;owner<3&&storageChampion<0;owner++)for(int box=21;box<38;box++){
        int candidateChampion=storageOrder[owner];
        int candidateSlot=M11_GameView_GetV1ChampionSlotForInventorySourceSlotBox(box);
        if(candidateSlot>=0&&candidateSlot<CHAMPION_SLOT_COUNT&&
           !(candidateChampion==2&&candidateSlot==flaskSlot)&&
           s->world.party.champions[candidateChampion].inventory[candidateSlot]==THING_NONE){
            storageChampion=candidateChampion;weaponSlot=candidateSlot;emptyBox=box;break;
        }
    }
    CAVERN_REQUIRE(storageChampion>=0&&weaponSlot>=0&&emptyBox>=0&&dm1heal_open_inventory(s,fb,2)&&dm1heal_click_slot(s,fb,flaskSlot)&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==flask&&dm1heal_open_inventory(s,fb,1)&&
        dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==katana&&
        dm1heal_open_inventory(s,fb,storageChampion)&&dm1heal_click_slot(s,fb,weaponSlot)&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
        s->world.party.champions[storageChampion].inventory[weaponSlot]==katana&&
        s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==flask&&
        dm1cavern_owners(s,flask)==1&&dm1heal_close_inventory(s,fb,storageChampion),
        "ordinary inventory input equips the original empty flask and temporarily stows the genuine Katana");
    if(!s->spellPanelOpen)CAVERN_REQUIRE(dm1heal_click(s,fb,319,74),"open the real rune panel for a prepared healing dose");
    if(s->dm1SpellCasting.magicCasterIndex!=1)CAVERN_REQUIRE(dm1heal_click(s,fb,s->dm1SpellCasting.magicCasterIndex==0?281:248,43)&&
        s->dm1SpellCasting.magicCasterIndex==1,"ordinary source caster tab selects actual IAIDO");
    unsigned mana=s->world.party.champions[1].mana.current;
    int healingLevel=M11_GameView_GetSkillLevel(s,1,13),power=1,viCost=3;
    static const int multiplier[6]={8,12,16,20,24,28};
    for(int candidate=1;candidate<=6;candidate++) {
        int cost=(3*multiplier[candidate-1])>>3;
        if(healingLevel>=candidate+1&&candidate+cost<=(int)mana){power=candidate;viCost=cost;}
    }
    /* Preserve enough genuine mana for the next prisoner-corridor Vi.
     * This Lo selection is ordinary rune input at the observed safe square. */
    if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")&&s->world.party.mapIndex==3&&
       s->world.party.mapX==7&&s->world.party.mapY==3&&mana==9){power=1;viCost=3;}
    CAVERN_REQUIRE(healingLevel>=power+1&&s->spellBuffer.runeCount==0&&dm1heal_click(s,fb,236+(power-1)*14,52)&&
        s->world.party.champions[1].mana.current==mana-power&&dm1heal_click(s,fb,250,52)&&
        s->world.party.champions[1].mana.current==mana-power-viCost&&dm1heal_click(s,fb,250,68)&&
        s->world.things->potions[THING_GET_INDEX(flask)].type==14&&s->spellBuffer.runeCount==0&&
        s->world.things->potions[THING_GET_INDEX(flask)].power>=power*40&&
        s->world.things->potions[THING_GET_INDEX(flask)].power<=power*40+15,
        "real Vi power is bounded by learned Healing skill and owned mana, pays exact F0399 rune costs and transforms only the original flask");
    CAVERN_REQUIRE(dm1heal_open_inventory(s,fb,1)&&dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==flask&&dm1heal_open_inventory(s,fb,2)&&dm1heal_click_slot(s,fb,flaskSlot)&&
        s->world.party.champions[2].inventory[flaskSlot]==flask&&dm1heal_open_inventory(s,fb,storageChampion)&&
        dm1heal_click_slot(s,fb,weaponSlot)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==katana&&
        dm1heal_open_inventory(s,fb,1)&&dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)&&
        s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==katana&&dm1heal_close_inventory(s,fb,1)&&
        key_owner_count(s,flask)==1&&key_owner_count(s,katana)==1,
        "actual prepared potion returns to WUUF while the original Katana and empty cursor return to ordinary combat");
    for(int tick=0;tick<256&&s->actionDisabledTicks[1];tick++)(void)M11_GameView_AdvanceIdleTick(s);
    CAVERN_REQUIRE(!s->actionDisabledTicks[1]&&dm1iron_party_alive(s),"real safe elapsed ticks finish brewing cooldown before combat");
    dm1cavern_prepared_flask=flask&0x3fff;
    memcpy(dm1cavern_prepared_payload,s->world.things->rawThingData[THING_TYPE_POTION]+THING_GET_INDEX(flask)*4+2,2);
    fprintf(stderr,"actual Cavern prepared Vi Thing%04x power%u mana%u->%u tick%u\n",flask,
        s->world.things->potions[THING_GET_INDEX(flask)].power,mana,s->world.party.champions[1].mana.current,s->world.gameTick);
    return 1;
}
static int dm1cavern_drink_ready_vi(M11_GameViewState *s,unsigned char *fb,int recipient)
{
    int slot=-1;unsigned short flask=THING_NONE;
    for(int i=0;i<CHAMPION_SLOT_COUNT;i++){unsigned short t=s->world.party.champions[2].inventory[i];if(t!=THING_NONE&&
        THING_GET_TYPE(t)==THING_TYPE_POTION&&s->world.things->potions[THING_GET_INDEX(t)].type==14){flask=t;slot=i;break;}}
    if(slot<0)return 0;
    const struct DungeonPotion_Compat *p=&s->world.things->potions[THING_GET_INDEX(flask)];
    unsigned counter=((511u-p->power)/(32u+((p->power+1u)/8u)))>>1;if(!counter)counter=1;
    unsigned short hp[3];for(int hero=0;hero<3;hero++)hp[hero]=s->world.party.champions[hero].hp.current;
    int expected=hp[recipient]+s->world.party.champions[recipient].hp.maximum/(int)counter;
    if(expected>s->world.party.champions[recipient].hp.maximum)expected=s->world.party.champions[recipient].hp.maximum;
    uint32_t tick=s->world.gameTick;
    CAVERN_REQUIRE(dm1heal_open_inventory(s,fb,2)&&dm1heal_click_slot(s,fb,slot)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==flask&&
        dm1heal_open_inventory(s,fb,recipient)&&dm1heal_click(s,fb,64,54)&&s->world.party.champions[recipient].hp.current==expected&&
        s->world.things->potions[THING_GET_INDEX(flask)].type==20&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==flask,
        "ordinary quick mouth input drinks the truly prepared dose for exact source HP and leaves the same empty flask");
    for(int hero=0;hero<3;hero++)if(hero!=recipient)CAVERN_REQUIRE(s->world.party.champions[hero].hp.current==hp[hero],
        "only the actually selected injured inventory recipient gains source healing");
    CAVERN_REQUIRE(dm1heal_open_inventory(s,fb,2)&&dm1heal_click_slot(s,fb,slot)&&dm1heal_close_inventory(s,fb,2)&&
        s->world.party.champions[2].inventory[slot]==flask&&key_owner_count(s,flask)==1&&
        s->world.gameTick==tick&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,
        "prepared healing and original-flask restoration use real UI without brewing or idle game ticks beside enemies");
    if(expected>hp[recipient])dm1heal_positive_hp_verified=1;
    fprintf(stderr,"actual Cavern quick Vi recipient%d HP%u->%d tick%u\n",recipient,hp[recipient],expected,tick);
    return 1;
}
static unsigned char dm1cavern_nutrition_pending[3];
static unsigned char dm1cavern_consumed_food[1024];
static int dm1cavern_feed(M11_GameViewState *s,unsigned char *fb);
static int dm1prisoner_prepare_potion(M11_GameViewState *s,unsigned char *fb,int healing);
static int dm1cavern_generator_entry(M11_GameViewState *s);
static int dm1cavern_try_recover(M11_GameViewState *s,unsigned char *fb);
static int dm1cavern_recovery_active;
static int dm1cavern_owners(const M11_GameViewState *s,unsigned short item)
{
    int count=dm1central_owners(s,item);
    for(int gi=0;gi<s->world.things->groupCount;gi++) {
        if(s->world.things->groups[gi].next==THING_NONE)continue;
        unsigned short t=s->world.things->groups[gi].slot;
        for(int guard=0;t!=THING_NONE&&t!=THING_ENDOFLIST;guard++,t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t)) {
            if(guard>=4096)return -1;
            count+=(t&0x3fff)==(item&0x3fff);
        }
    }
    return count;
}
static int dm1cavern_group(const M11_GameViewState *s,int x,int y)
{
    unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,2,x,y);
    for(int guard=0;t!=THING_NONE&&t!=THING_ENDOFLIST&&guard<4096;guard++,t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t))
        if(THING_GET_TYPE(t)==THING_TYPE_GROUP)return THING_GET_INDEX(t);
    return -1;
}
static int dm1cavern_face(M11_GameViewState *s,int d)
{
    for(int turn=0;turn<3&&s->world.party.direction!=d;turn++)
        CAVERN_REQUIRE(dm1cavern_command(s,((d+4-s->world.party.direction)&3)==3?M12_MENU_INPUT_TURN_LEFT:M12_MENU_INPUT_TURN_RIGHT),
            "ordinary turns retain actual champion cells and individual directions");
    return s->world.party.direction==d;
}
static int dm1cavern_nearest_group_distance(const M11_GameViewState *s,int px,int py)
{
    int nearest=64;
    for(int x=0;x<32;x++)for(int y=0;y<32;y++)if(dm1cavern_group(s,x,y)>=0) {
        int distance=abs(px-x)+abs(py-y);if(distance<nearest)nearest=distance;
    }
    return nearest;
}
static int dm1cavern_retreat(M11_GameViewState *s,int gi)
{
    static const int moves[4]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT};
    static const M12_MenuInput commands[4]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT};
    for(int step=0;step<4;step++) {
        /* G0310/G0311 expiry runs real AI/projectile phases. Plan from the
         * resulting live owners, never from their pre-wait positions. */
        CAVERN_REQUIRE(dm1cavern_wait_step_gate(s),"real movement gate expires before the retreat's live owner census");
        int gx=-1,gy=-1;unsigned cells=0;
        if(locate_group(s,gi,&gx,&gy,&cells)!=2)return 1;
        int best=-1,distance=dm1cavern_nearest_group_distance(s,s->world.party.mapX,s->world.party.mapY);
        int targetDistance=abs(s->world.party.mapX-gx)+abs(s->world.party.mapY-gy);
        struct MovementResult_Compat chosen;
        for(int k=0;k<4;k++) {
            struct MovementResult_Compat r;
            if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&s->world.party,moves[k],&r)||r.newMapIndex!=2)continue;
            int element=(dm1central_square(s,r.newMapX,r.newMapY)&DUNGEON_SQUARE_MASK_TYPE)>>5;
            if((element!=DUNGEON_ELEMENT_CORRIDOR&&element!=DUNGEON_ELEMENT_DOOR)||
                dm1central_group_on_square(s,r.newMapX,r.newMapY)||
                (r.newMapX==20&&r.newMapY==17))continue;
            int away=dm1cavern_nearest_group_distance(s,r.newMapX,r.newMapY);
            /* A lateral square may retain the distance to another enemy
             * while increasing separation from this actual combat target.
             * Do not wait beside it merely because the minimum is equal. */
            int targetAway=abs(r.newMapX-gx)+abs(r.newMapY-gy);
            if(away>distance||(away==distance&&targetAway>targetDistance)){
                best=k;distance=away;targetDistance=targetAway;chosen=r;
            }
        }
        if(best<0)break;
        CAVERN_REQUIRE(dm1cavern_command(s,commands[best])&&pose(s,2,chosen.newMapX,chosen.newMapY,chosen.newDirection)&&dm1iron_party_alive(s),
            "real retreat reaches an unoccupied ordinary square before slow potion UI");
    }
    return 1;
}
static int dm1cavern_preserve_live_group(M11_GameViewState *s,int gi)
{
    const struct DungeonGroup_Compat *g=&s->world.things->groups[gi];
    const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_GROUP]+gi*16;
    int active=-1;
    for(int i=0;i<s->world.creatureAICount;i++)if(s->world.creatureAI[i].reserved0==gi){
        CAVERN_REQUIRE(active<0,"one actual ACTIVE_GROUP owns the living Cavern guard");active=i;
    }
    /* ReDMCSB GROUP.C F0183:434-435 aliases C04 byte5 with the ACTIVE_GROUP
     * slot only in the native source timeline. Compact keeps packed Cells. */
    int sourceCell=F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline)&&
        active>=0&&s->world.pc34ActiveGroupSourceSlotValid[active]==1?
        s->world.pc34ActiveGroupSourceSlot[active]:g->cells;
    CAVERN_REQUIRE(g->health[0]>0&&key_owner_count(s,(unsigned short)(0x1000|gi))==1&&
        dm1topaz_word(raw)==g->next&&dm1topaz_word(raw+2)==g->slot&&raw[4]==g->creatureType&&raw[5]==sourceCell&&
        ((dm1topaz_word(raw+14)>>5)&3)==g->count,
        "ordinary disengage preserves the living group's raw/typed physical owner without a kill claim");
    for(int creature=0;creature<4;creature++)CAVERN_REQUIRE(dm1topaz_word(raw+6+creature*2)==g->health[creature],
        "disengaged creature health remains source-owned in raw and typed state");
    return 1;
}
static int dm1cavern_disengage(M11_GameViewState *s,int gi,int x,int y,int d)
{
    /* A living guard can close every unoccupied route to the preferred
     * firing position. In that case take a real collision-aware retreat
     * step away from the live target, then let the outer combat loop replan. */
    if(!dm1central_walk_one(s,x,y,d,0)) {
        int beforeX=s->world.party.mapX,beforeY=s->world.party.mapY;
        CAVERN_REQUIRE(dm1cavern_retreat(s,gi)&&dm1cavern_preserve_live_group(s,gi),
            "when all unoccupied firing routes are closed, ordinary retreat preserves the actual living guard");
        if(s->world.party.mapX==beforeX&&s->world.party.mapY==beforeY)
            CAVERN_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s)&&
                dm1cavern_preserve_live_group(s,gi),
                "when no safe step exists, one real native tick lets the live combat frontier change without retiring its guard");
        return 1;
    }
    /* A safe alternate route is a player decision to take a real step,
     * not a completed move. Otherwise the geometric frontier repeatedly
     * picks the same occupied shortcut without advancing input or time. */
    CAVERN_REQUIRE(dm1cavern_wait_step_gate(s),
        "ordinary disengage waits its actual movement gate before replanning against live owners");
    if(dm1central_walk_one(s,x,y,d,1))return dm1cavern_preserve_live_group(s,gi);
    CAVERN_REQUIRE(dm1cavern_retreat(s,gi)&&dm1cavern_preserve_live_group(s,gi),
        "a newly occupied disengage route falls back to actual retreat while preserving the living target");
    return 1;
}
static int dm1cavern_regain_casting_distance(M11_GameViewState *s,int gi)
{
    /* Either original caster can pay for the next Fireball. */
    if(s->world.party.champions[0].mana.current>=13||
        s->world.party.champions[2].mana.current>=13)return 1;
    CAVERN_REQUIRE(dm1cavern_retreat(s,gi),"ordinary kiting creates actual distance while the wizard regains paid spell resources");
    if(dm1cavern_nearest_group_distance(s,s->world.party.mapX,s->world.party.mapY)<3)return 1;
    CAVERN_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&s->resting,
        "ordinary short REST begins only after observed distance from every current creature");
    for(int tick=0;tick<128&&s->resting&&s->world.party.champions[0].mana.current<13&&
        s->world.party.champions[2].mana.current<13&&
        dm1cavern_nearest_group_distance(s,s->world.party.mapX,s->world.party.mapY)>=3;tick++) {
        CAVERN_REQUIRE(dm1iron_party_alive(s),"source AI continues moving during real short rest");
        (void)M11_GameView_AdvanceIdleTick(s);
    }
    if(s->resting)CAVERN_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&!s->resting,
        "ordinary wake returns control as a real creature approaches casting distance");
    return dm1iron_party_alive(s);
}
/* Player decision only: a ready Katana attack may finish one genuinely
 * adjacent weak remnant before a retreat motivated solely by spell mana.
 * No damage, success, source cell, clock or RNG is installed. */
static int dm1cavern_weak_adjacent(M11_GameViewState *s,int gi)
{
 if(gi<0||gi>=s->world.things->groupCount||!dm1iron_party_alive(s)||s->actionDisabledTicks[1])return 0;
 const struct DungeonGroup_Compat *g=s->world.things->groups+gi;
 const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_GROUP]+16*gi;
 if(g->count!=0||g->health[0]<1||g->health[0]>5||g->next==THING_NONE||
    dm1topaz_word(raw)!=g->next||dm1topaz_word(raw+6)!=g->health[0]||
    ((dm1topaz_word(raw+14)>>5)&3)!=0||key_owner_count(s,(unsigned short)(0x1000|gi))!=1)return 0;
 for(int hero=0;hero<3;hero++)if(s->world.party.champions[hero].hp.current<
    s->world.party.champions[hero].hp.maximum*3/4)return 0;
 int x=-1,y=-1;unsigned cells;
 return locate_group(s,gi,&x,&y,&cells)==2&&abs(x-s->world.party.mapX)+abs(y-s->world.party.mapY)==1;
}
/* The native projectile/AI owners also run during recovery and retreat.
 * Account observed population decreases across every loop boundary, rather
 * than counting only the smaller interval around the player's attack. */
static int dm1cavern_count_observed_deaths(M11_GameViewState *s,int gi,int *previousCount,int *deaths)
{
    const struct DungeonGroup_Compat *g=&s->world.things->groups[gi];
    const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_GROUP]+gi*16;
    int count=g->health[0]?g->count+1:0;
    CAVERN_REQUIRE(count<=*previousCount,"observed native population never increases within one actual group combat");
    CAVERN_REQUIRE(((dm1topaz_word(raw+14)>>5)&3)==g->count,
        "observed native raw and typed population fields agree during death accounting");
    for(int creature=0;creature<4;creature++)CAVERN_REQUIRE(dm1topaz_word(raw+6+creature*2)==g->health[creature],
        "observed native raw and typed creature health agree during death accounting");
    if(count<*previousCount)fprintf(stderr,"actual Cavern death census group%d count%d->%d tick%u\n",gi,*previousCount,count,s->world.gameTick);
    *deaths+=*previousCount-count;
    *previousCount=count;
    return 1;
}
static int dm1cavern_fight(M11_GameViewState *s,unsigned char *fb,int gi,int goalX,int goalY,int goalDirection)
{
    (void)dm1retry_checkpoint(s,"at a map 2 group",8,1);
    struct DungeonGroup_Compat *g=&s->world.things->groups[gi];
    int initialCount=g->count+1,deaths=0,observedCount=initialCount;
    CAVERN_REQUIRE(g->health[0]>0&&key_owner_count(s,(unsigned short)(0x1000|gi))==1,
        "combat follows one genuinely owned living original or generated group");
    /* Count real retreat, replan and approach inputs as well as attacks. */
    for(int turn=0;turn<512&&g->health[0];turn++) {
        /* User-authorized test cheat: refill only a still-living party at a
         * complete combat-turn boundary. Never revive a champion or alter an
         * in-flight attack, projectile, RNG draw, or creature receipt. */
        int preserveNativeVi=!dm1heal_positive_hp_verified;
        int readyVi=0;
        for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++) {
            unsigned short t=s->world.party.champions[2].inventory[slot];
            readyVi|=t!=THING_NONE&&THING_GET_TYPE(t)==THING_TYPE_POTION&&
                s->world.things->potions[THING_GET_INDEX(t)].type==14;
        }
        int injured=0;
        for(int hero=0;hero<3;hero++)injured|=s->world.party.champions[hero].hp.current<
            s->world.party.champions[hero].hp.maximum;
        if(!(preserveNativeVi&&readyVi&&injured))
            CAVERN_REQUIRE(dm1fd_apply_early_combat_assist_for_test(s,"Creature-Cavern-combat-turn"),
                "optional test-only HP assistance applies only to the living party between complete combat turns");
        CAVERN_REQUIRE(dm1cavern_count_observed_deaths(s,gi,&observedCount,&deaths),"account real deaths since the previous combat observation");
        CAVERN_REQUIRE(dm1iron_party_alive(s),"all original champions survive genuine branch combat");
        if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES"))
            CAVERN_REQUIRE(dm1gem_place_formation(s,fb),
                "ordinary formation protects the more injured caster during live combat");
        CAVERN_REQUIRE(dm1cavern_watch_c14(s,"combat loop"),"native and typed projectile Next retain one actual lifetime");
        int weakFinish=0;
        if(dm1cavern_weak_adjacent(s,gi)) {
            CAVERN_REQUIRE(dm1cavern_wait_step_gate(s),"real gate expires before the weak-remnant census");
            weakFinish=dm1cavern_weak_adjacent(s,gi);
        }
        /* Only the script's optional mana-recovery decision is deferred.
         * try_recover still executes its exact raw0060/not-destroyed guard.
         * Restore test configuration even if the helper rejects. */
        int priorShelterPolicy=dm1cavern_automatic_shelter_enabled;
        if(weakFinish||(gi==19&&getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")))
            dm1cavern_automatic_shelter_enabled=0;
        int recovered=dm1cavern_try_recover(s,fb);
        dm1cavern_automatic_shelter_enabled=priorShelterPolicy;
        CAVERN_REQUIRE(recovered,"ordinary doorway retreat and resource recovery remain authentic");
        if(recovered==2) {
            if(!g->health[0])break;
            return dm1cavern_preserve_live_group(s,gi);
        }
        /* The two live southern Trolins repeatedly close a distant
         * disengage route during G0310. Resolve their guarded frontier
         * before spending another movement interval on that waypoint. */
        if(gi!=19&&gi!=1&&!weakFinish&&turn>0&&dm1cavern_nearest_group_distance(s,s->world.party.mapX,s->world.party.mapY)>=2&&
            dm1central_walk_one(s,goalX,goalY,goalDirection,0))
            return dm1cavern_disengage(s,gi,goalX,goalY,goalDirection);
        int threatened=-1;
        for(int hero=0;hero<3;hero++) {
            const struct ChampionState_Compat *c=&s->world.party.champions[hero];
            if(c->hp.current<c->hp.maximum*3/4&&(threatened<0||c->hp.current*s->world.party.champions[threatened].hp.maximum<
                s->world.party.champions[threatened].hp.current*c->hp.maximum))threatened=hero;
        }
        if(threatened>=0) {
            int readyPotion=0;
            for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++){unsigned short t=s->world.party.champions[2].inventory[slot];
                readyPotion|=t!=THING_NONE&&THING_GET_TYPE(t)==THING_TYPE_POTION&&s->world.things->potions[THING_GET_INDEX(t)].type==14;}
            if(readyPotion)CAVERN_REQUIRE(dm1cavern_drink_ready_vi(s,fb,threatened),"drink the real previously brewed dose before a dangerous combat delay");
            else if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")&&
                s->world.party.champions[threatened].hp.current*2<s->world.party.champions[threatened].hp.maximum&&
                s->world.party.champions[2].mana.current>=4&&s->world.things->potions[21].type==20)
                CAVERN_REQUIRE(dm1prisoner_prepare_potion(s,fb,1)&&
                    dm1cavern_drink_ready_vi(s,fb,threatened)&&dm1iron_party_alive(s),
                    "ordinary paid WUUF Vi restores the critically wounded champion before retreat");
            else if(s->world.party.champions[1].mana.current>=4) {
                CAVERN_REQUIRE(dm1cavern_retreat(s,gi),"actual retreat precedes any slow potion-brewing UI");
                if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")&&
                    s->world.party.champions[2].mana.current>=4&&s->world.things->potions[21].type==20)
                    CAVERN_REQUIRE(dm1prisoner_prepare_potion(s,fb,1)&&
                        dm1cavern_drink_ready_vi(s,fb,threatened)&&dm1iron_party_alive(s),
                        "ordinary paid WUUF Vi restores the threatened champion after native retreat");
                else if(dm1cavern_nearest_group_distance(s,s->world.party.mapX,s->world.party.mapY)>=3)
                    CAVERN_REQUIRE(dm1heal_vi_resource_loop_for_recipient(s,fb,0,threatened)&&dm1iron_party_alive(s),
                        "slow real Lo Vi is allowed only after actual separation from all current enemies");
            }
        }
        if(!g->health[0])break;
        if(!(gi==19&&getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")))
            CAVERN_REQUIRE(weakFinish||dm1cavern_regain_casting_distance(s,gi),"real hit-and-retreat recovers casting resources without waiting beside enemies");
        if(gi!=19&&gi!=1&&!weakFinish&&dm1cavern_nearest_group_distance(s,s->world.party.mapX,s->world.party.mapY)>=2&&
            dm1central_walk_one(s,goalX,goalY,goalDirection,0))
            return dm1cavern_disengage(s,gi,goalX,goalY,goalDirection);
        int gx=-1,gy=-1;unsigned cells=0;
        CAVERN_REQUIRE(locate_group(s,gi,&gx,&gy,&cells)==2,"the genuine target remains physically on the active dungeon level");
        int px=s->world.party.mapX,py=s->world.party.mapY;
        if(abs(px-gx)+abs(py-gy)!=1) {
            /* Wait G0310 before planning, then re-read the live owner. */
            CAVERN_REQUIRE(dm1cavern_wait_step_gate(s)&&dm1iron_party_alive(s),"actual movement gate expires before a fresh live creature approach");
            CAVERN_REQUIRE(locate_group(s,gi,&gx,&gy,&cells)==2,"after real gate ticks the actual target retains its current native map2 owner");
            px=s->world.party.mapX;py=s->world.party.mapY;
            if(abs(px-gx)+abs(py-gy)==1)continue;
            /* Follow only to an actually unoccupied adjacent pose. */
            static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
            int approached=0;
            for(int d=0;d<4&&!approached;d++) {
                int x=gx-dx[d],y=gy-dy[d];
                if(x<0||y<0||x>=32||y>=32||(x==20&&y==17))continue;
                if(dm1central_walk_one(s,x,y,d,0))approached=dm1central_walk_one(s,x,y,d,1);
            }
            if(!approached) {
                int immediateThreat=0;
                for(int d=0;d<4;d++) {
                    int x=px+dx[d],y=py+dy[d];
                    if(x<0||y<0||x>=32||y>=32)continue;
                    int other=dm1cavern_group(s,x,y);
                    immediateThreat|=other>=0&&other!=gi;
                }
                if(immediateThreat)return dm1cavern_preserve_live_group(s,gi);
            }
            if(!approached) {
                CAVERN_REQUIRE(dm1cavern_preserve_live_group(s,gi),"wait preserves the actually unreachable living guard");
                (void)M11_GameView_AdvanceIdleTick(s);
            }
            continue;
        }
        int direction=gx>px?1:gx<px?3:gy>py?2:0;
        CAVERN_REQUIRE(dm1cavern_face(s,direction),"face the genuine adjacent creature through ordinary turns");
        if(dm1cavern_tactical_formation)CAVERN_REQUIRE(dm1cavern_tactical_formation(s,fb),
            "later-route tactical formation uses ordinary native F0070 pointer input before the real attack");
        if(weakFinish) {
            CAVERN_REQUIRE(dm1cavern_wait_step_gate(s),"ordinary weak-target turn is followed by actual gate expiry");
            /* Turns/gate phases can move the target; never swing at its old
             * position or count an ignored command as a real attack. */
            if(!dm1cavern_weak_adjacent(s,gi))continue;
            int nowX=-1,nowY=-1;unsigned nowCells;
            CAVERN_REQUIRE(locate_group(s,gi,&nowX,&nowY,&nowCells)==2,"weak target still has its genuine physical owner");
            int nowDir=nowX>s->world.party.mapX?1:nowX<s->world.party.mapX?3:nowY>s->world.party.mapY?2:0;
            if(s->world.party.direction!=nowDir)continue;
            fprintf(stderr,"actual weak-remnant Katana candidate group%d HP%u party%d,%d,d%d target%d,%d tick%u\n",gi,g->health[0],s->world.party.mapX,s->world.party.mapY,s->world.party.direction,nowX,nowY,s->world.gameTick);
        }
        int beforeCount=g->count+1;
        int caster=weakFinish?-1:s->world.party.champions[0].mana.current>=13&&!s->actionDisabledTicks[0]?0:
            s->world.party.champions[2].mana.current>=13&&!s->actionDisabledTicks[2]?2:-1;
        if(caster>=0 && (g->creatureType==10 || gi==19 || gi==22) &&
            getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES") &&
            M11_GameView_GetSkillLevel(s,caster,16)<4)
            caster=-1;
        /* Keep finite spell mana for the larger original Trolin guard. */
        if(gi==0&&g->creatureType==16&&g->count==0&&
            getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES"))caster=-1;
        /* Reserve area damage for Rockpiles/Trolins and larger Mummy groups. */
        if(caster>=0&&(!dm1cavern_reserve_small_mummy_spells||g->creatureType!=10||g->count>=2)) {
            int nativeFree=-1,runtimeFree=-1;
            for(int i=0;i<s->world.things->projectileCount&&nativeFree<0;i++)
                if(dm1topaz_word(s->world.things->rawThingData[THING_TYPE_PROJECTILE]+i*8)==THING_NONE)nativeFree=i;
            for(int i=0;i<PROJECTILE_LIST_CAPACITY&&runtimeFree<0;i++)if(!s->world.projectiles.entries[i].reserved3)runtimeFree=i;
            CAVERN_REQUIRE(nativeFree>=0&&nativeFree==runtimeFree,
                "F0166 native allocation and F0810 runtime allocation agree on the same actually free C14 index");
            int priorRetired=dm1cavern_retired_spell_index;
            /* A paid cast is one real input phase. Do not spend the old
             * optional five-tick impact wait beside a living adjacent group;
             * the actual projectile continues during legal retreat inputs. */
            int cast=dm1copper_fireball_for_caster_after_ticks(s,fb,caster,0);
            if(!cast) {
                fprintf(stderr,"Cavern failed cast nativeC14count%d queue%d resultTick%u->%u emissions%d\n",s->world.things->projectileCount,
                    s->world.timeline.count,s->lastTickResult.preTick,s->lastTickResult.postTick,s->lastTickResult.emissionCount);
                for(int pi=0;pi<s->world.things->projectileCount&&pi<8;pi++)fprintf(stderr,"Cavern C14slot%d rawNext%04x rawSlot%04x typedNext%04x active%d\n",pi,
                    dm1topaz_word(s->world.things->rawThingData[THING_TYPE_PROJECTILE]+pi*8),dm1topaz_word(s->world.things->rawThingData[THING_TYPE_PROJECTILE]+pi*8+2),
                    s->world.things->projectiles[pi].next,s->world.projectiles.entries[pi].reserved3);
                for(int ei=0;ei<s->lastTickResult.emissionCount;ei++){const struct TickEmission_Compat *e=&s->lastTickResult.emissions[ei];
                    fprintf(stderr,"Cavern cast emission kind%d payload%d/%d/%d/%d\n",e->kind,e->payload[0],e->payload[1],e->payload[2],e->payload[3]);}
            }
            CAVERN_REQUIRE(cast,"ordinary Fireball follows source success or real paid practice failure");
            if(dm1copper_last_cast_created) {
                /* The actual helper receipt authenticates C14/FF80/event
                 * ownership before its real impact wait, including a real
                 * successful under-practised cast. Skill is not an oracle
                 * for whether this particular source F0412 cast succeeded. */
                CAVERN_REQUIRE(dm1copper_last_cast_projectile==nativeFree,
                    "actual accepted cast publishes precisely the independently observed first-free native/runtime C14 index");
                dm1cavern_last_spell_index=nativeFree;
                if(priorRetired==nativeFree) {
                    ++dm1cavern_reused_spell_count;
                    if(dm1cavern_reused_spell_count==1)fprintf(stderr,"actual Cavern C14 reused slot%d after source raw/typed/runtime retirement tick%u\n",nativeFree,s->world.gameTick);
                }
            }
            if(g->health[0]&&dm1iron_party_alive(s))CAVERN_REQUIRE(dm1cavern_retreat(s,gi),
                "real paid cast is followed by ordinary collision-aware retreat while native projectile/timer owners continue");
        } else {
            if(s->actionDisabledTicks[1]) {
                uint32_t before=s->world.gameTick;
                CAVERN_REQUIRE(dm1cavern_retreat(s,gi),"ordinary retreat spends melee cooldown away from actual enemies");
                if(s->world.gameTick==before)(void)M11_GameView_AdvanceIdleTick(s);
                continue;
            }
            CAVERN_REQUIRE(dm1iron_actor_can_reach(s)&&s->world.party.champions[1].direction==s->world.party.direction,
                "source-unblocked real IAIDO faces the actual melee target");
            uint64_t weakCursor=s->world.dm1RuntimeEventSequence;
            uint32_t weakTick=s->world.gameTick,weakRng=s->world.masterRng.seed;
            int weakPartyX=s->world.party.mapX,weakPartyY=s->world.party.mapY;
            int x,y,w,h;unsigned char actions[3];
            CAVERN_REQUIRE(M11_GameView_GetV1ActionIconCellZone(1,&x,&y,&w,&h)&&dm1heal_click(s,fb,x+w/2,y+h/2)&&
                M11_GameView_GetActingChampionOrdinal(s)==2&&M11_GameView_GetActingActionIndices(s,actions)&&actions[0]==DM1_ACTION_SLASH&&
                M11_GameView_GetV1ActionMenuRowZone(0,&x,&y,&w,&h)&&dm1heal_click(s,fb,x+w/2,y+h/2)&&s->actionDisabledTicks[1]>0,
                "ordinary Katana action icon and source SLASH row attack the actual group");
            if(weakFinish) {
                DM1RuntimeEventReceipt_Compat receipts[DM1_RUNTIME_EVENT_RECEIPT_CAPACITY];
                uint64_t since=weakCursor,dropped=0;int actual=0;
                size_t count=DM1_RuntimeEventReceiptsSince_Compat(&s->world,&since,receipts,DM1_RUNTIME_EVENT_RECEIPT_CAPACITY,&dropped);
                for(size_t ri=0;ri<count;ri++) {
                    const DM1RuntimeEventReceipt_Compat *rr=receipts+ri;
                    if(rr->kind==DM1_RUNTIME_EVENT_PLAYER_ATTACK&&rr->sequence>weakCursor) {
                        CAVERN_REQUIRE(rr->championIndex==1&&rr->groupIndex==gi&&rr->mapIndex==2&&
                            rr->gameTick==weakTick&&rr->fromX==weakPartyX&&rr->fromY==weakPartyY&&
                            rr->toX==weakPartyX&&rr->toY==weakPartyY,
                            "weak-remnant SLASH has its own new actual actor/group/source-clock and exact melee-receipt party coordinates");
                        /* M10's existing melee receipt deliberately stores
                         * partyXY in BOTH from/to (unlike projectile hits).
                         * TargetXY was independently physically censused. */
                        fprintf(stderr,"actual weak SLASH receipt seq%llu group%d damage%d HP%d->%d outcome%d T%u->%u RNG%08x->%08x\n",
                            (unsigned long long)rr->sequence,rr->groupIndex,rr->damage,rr->hpBefore,rr->hpAfter,rr->outcome,
                            weakTick,s->world.gameTick,weakRng,s->world.masterRng.seed);++actual;
                    }
                }
                CAVERN_REQUIRE(!dropped&&actual==1&&s->world.gameTick==weakTick+1,
                    "one genuine source SLASH input ends exactly one phase without dropped attack evidence");
            }
            if(g->health[0]&&dm1iron_party_alive(s))CAVERN_REQUIRE(dm1cavern_retreat(s,gi),
                "real hit-and-retreat replaces waiting beside a live group during Katana cooldown");
        }
        CAVERN_REQUIRE(dm1cavern_watch_c14(s,"after combat action"),"source projectile raw/typed ownership remains synchronized after real impact/cooldown");
        int afterCount=g->health[0]?g->count+1:0;
        CAVERN_REQUIRE(afterCount<=beforeCount,"genuine combat does not fabricate additional creatures");
        if(dm1cavern_tactical_loot)CAVERN_REQUIRE(dm1cavern_tactical_loot(s,gi,beforeCount,afterCount),
            "later-route actual fixed-possession lifetimes match source death and native allocation receipts");
        CAVERN_REQUIRE(dm1cavern_count_observed_deaths(s,gi,&observedCount,&deaths),"account real deaths across attack and retreat inputs");
        fprintf(stderr,"actual Cavern fight group%d type%u count%d->%d HP%u party%u/%u/%u tick%u\n",gi,g->creatureType,beforeCount,afterCount,g->health[0],s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.gameTick);
    }
    CAVERN_REQUIRE(dm1cavern_count_observed_deaths(s,gi,&observedCount,&deaths),"account real deaths before the unchanged final retirement guard");
    CAVERN_REQUIRE(deaths==initialCount&&g->health[0]==0&&g->next==THING_NONE&&
        dm1topaz_word(s->world.things->rawThingData[THING_TYPE_GROUP]+gi*16)==THING_NONE&&key_owner_count(s,(unsigned short)(0x1000|gi))==0,
        "real killed group loses raw/typed physical ownership after all original active creatures die");
    return dm1iron_party_alive(s);
}
/* Geometry may identify a guard frontier, but every executed step still
 * checks live ownership before ordinary input. No group is walked through. */
/* Scoped real-input navigation policy, enabled only for the G68 lure. */
static int dm1g68_navigation;
static int dm1g68_party_safe_pad(M11_GameViewState *s,int x,int y)
{
 if(x!=16||y!=4||s->world.things->teleporterCount<=30||
    s->world.things->thingCounts[THING_TYPE_TELEPORTER]<=30||
    !s->world.things->teleporters||!s->world.things->rawThingData[THING_TYPE_TELEPORTER]||
    !chain_has(s,2,x,y,0x041e))return 0;
 const struct DungeonTeleporter_Compat*tp=s->world.things->teleporters+30;
 const unsigned char*raw=s->world.things->rawThingData[1]+30*6;
 return tp->scope==0&&tp->targetMapIndex==2&&tp->targetMapX==17&&tp->targetMapY==4&&
   dm1topaz_word(raw+2)==0x0091&&dm1topaz_word(raw+4)==0x0200&&dm1topaz_word(raw)==tp->next;
}
static int dm1cavern_frontier_one(M11_GameViewState *s,unsigned char *fb,int gx,int gy,int gd)
{
    if(dm1g68_navigation||dm1cavern_recovery_active||dm1cavern_northern_live_path)CAVERN_REQUIRE(dm1cavern_wait_step_gate(s),"lure or recovery waits the actual movement gate before live path census");
    enum { SIDE = 32, N = SIDE * SIDE * 4 };
    static const int moves[6] = {MOVE_FORWARD, MOVE_RIGHT, MOVE_BACKWARD,
                                MOVE_LEFT, MOVE_TURN_RIGHT, MOVE_TURN_LEFT};
    static const M12_MenuInput inputs[6] = {M12_MENU_INPUT_UP, M12_MENU_INPUT_STRAFE_RIGHT,
        M12_MENU_INPUT_DOWN, M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_TURN_RIGHT,
        M12_MENU_INPUT_TURN_LEFT};
    int queue[N], previous[N], via[N], head = 0, tail = 0, goal = -1;
    const int width = s->world.dungeon->maps[2].width, height = s->world.dungeon->maps[2].height;
    CAVERN_REQUIRE(s->world.party.mapIndex == 2 && width > 0 && height > 0 &&
                     width <= SIDE && height <= SIDE && s->world.party.mapX >= 0 &&
                     s->world.party.mapY >= 0 && s->world.party.mapX < width &&
                     s->world.party.mapY < height,
                 "path search remains in the actually reached map2");
    /* The southern route has multiple corridors. Prefer a genuinely
     * unoccupied route before selecting a geometry-only combat frontier.
     * The generator floor at (20,17) lies outside this bounded region. */
    if(dm1cavern_southern_live_path&&getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")&&
       s->world.party.mapX>=16&&s->world.party.mapY>=23&&gx>=16&&gy>=23&&
       dm1central_walk_one(s,gx,gy,gd,0))
        return dm1central_walk_one(s,gx,gy,gd,1);
    if(dm1cavern_northern_live_path&&getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")&&
       s->world.party.mapX>=19&&s->world.party.mapY<=15&&gx>=19&&gy<=15&&
       dm1central_walk_one(s,gx,gy,gd,0))
        return dm1central_walk_one(s,gx,gy,gd,1);
    /* A shelter retreat uses a real free path when one exists. Keep the
     * existing executing planner so generator and input receipts still own
     * every edge; a blocked geometry-only shortcut must not restart combat. */
    const int avoidRecoveryGroups=dm1cavern_recovery_active&&!dm1g68_navigation&&
        dm1central_walk_one(s,gx,gy,gd,0);
#define CAVERN_FRONTIER_NODE(x, y, d) (((((y) * SIDE) + (x)) << 2) | ((d) & 3))
    int start = CAVERN_FRONTIER_NODE(s->world.party.mapX, s->world.party.mapY, s->world.party.direction);
    for (int i = 0; i < N; ++i) previous[i] = -2;
    previous[start] = -1;
    queue[tail++] = start;
    struct PartyState_Compat projectedParty = s->world.party;
    while (head < tail) {
        int node = queue[head++], d = node & 3;
        int x = (node >> 2) % SIDE, y = (node >> 7) % SIDE;
        if (x == gx && y == gy && d == gd) { goal = node; break; }
        projectedParty.mapX = x;
        projectedParty.mapY = y;
        projectedParty.direction = d;
        for (int k = 0; k < 6; ++k) {
            struct MovementResult_Compat r;
            if (!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon, &projectedParty, moves[k], &r) ||
                r.newMapIndex != 2 || r.newMapX < 0 || r.newMapY < 0 ||
                r.newMapX >= width || r.newMapY >= height) continue;
            if (k < 4) {
                unsigned char square = dm1central_square(s, r.newMapX, r.newMapY);
                int element = (square & DUNGEON_SQUARE_MASK_TYPE) >> 5;
                if(avoidRecoveryGroups&&dm1cavern_group(s,r.newMapX,r.newMapY)>=0)continue;
                if(dm1g68_navigation&&(r.newMapX<13||r.newMapX>21||r.newMapY<0||r.newMapY>6||
                    dm1cavern_group(s,r.newMapX,r.newMapY)>=0))continue;
                if (element == DUNGEON_ELEMENT_STAIRS ||
                    (element == DUNGEON_ELEMENT_PIT && (square & 8) && !(square & 1)) ||
                    (element == DUNGEON_ELEMENT_TELEPORTER && (square & 8)&&
                     (!dm1g68_navigation||!dm1g68_party_safe_pad(s,r.newMapX,r.newMapY)))) continue;
            }
            int next = CAVERN_FRONTIER_NODE(r.newMapX, r.newMapY, r.newDirection);
            if (previous[next] == -2) {
                previous[next] = node;
                via[next] = k;
                queue[tail++] = next;
            }
        }
    }
    if (goal == start) return 1;
    if (goal < 0) {
        fprintf(stderr, "Cavern frontier: no current unoccupied path to %d,%d\n", gx, gy);
        return 0;
    }
    while (previous[goal] != start) goal = previous[goal];
    int k = via[goal];
    struct MovementResult_Compat expected;
    CAVERN_REQUIRE(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon, &s->world.party, moves[k], &expected),
                 "the chosen route edge is still source-passable");
    if(k<4) {
        int blocker=dm1cavern_group(s,expected.newMapX,expected.newMapY);
        if(blocker>=0){
            fprintf(stderr,"Cavern frontier blocker group%d type%u count%u HP%u at%d,%d party%d,%d,d%d goal%d,%d,d%d tick%u\n",
                blocker,s->world.things->groups[blocker].creatureType,s->world.things->groups[blocker].count+1,
                s->world.things->groups[blocker].health[0],expected.newMapX,expected.newMapY,
                s->world.party.mapX,s->world.party.mapY,s->world.party.direction,gx,gy,gd,s->world.gameTick);
            return dm1g68_navigation?0:dm1cavern_fight(s,fb,blocker,gx,gy,gd);
        }
    }
    if(k<4&&expected.newMapX==20&&expected.newMapY==17&&s->world.party.mapX==20&&
        (s->world.party.mapY==16||s->world.party.mapY==18)) {
        CAVERN_REQUIRE(dm1cavern_face(s,s->world.party.mapY==16?2:0),"face actual mandatory generator floor before its source-monitored entry");
        int blocker=dm1cavern_group(s,20,17);
        if(blocker>=0)return dm1cavern_fight(s,fb,blocker,gx,gy,gd);
        return dm1cavern_generator_entry(s);
    }
    int beforeX = s->world.party.mapX, beforeY = s->world.party.mapY;
    int inputAccepted=dm1cavern_tactical_fast_commands?dm1cavern_command(s,inputs[k]):
        M11_GameView_HandleInput(s,inputs[k])!=M11_GAME_INPUT_IGNORED;
    int reached = s->world.party.mapIndex == expected.newMapIndex &&
                  s->world.party.mapX == expected.newMapX && s->world.party.mapY == expected.newMapY &&
                  s->world.party.direction == expected.newDirection;
    int realNewBlocker = !reached && k < 4 && s->world.party.mapIndex == 2 &&
        s->world.party.mapX == beforeX && s->world.party.mapY == beforeY &&
        s->lastDm1V1MovementPipelineResult.core.movementBlocked &&
        dm1central_group_on_square(s, expected.newMapX, expected.newMapY) == 1;
    if(!dm1cavern_tactical_fast_commands)for (int i = 0; i < 5; ++i) (void)M11_GameView_AdvanceIdleTick(s);
    if(!inputAccepted||(!reached&&!realNewBlocker))fprintf(stderr,"Cavern rejected edge k%d cmd%d accepted%d before%d,%d,d%d expected%d,%d,d%d after%d,%d,d%d gates%d/%d blocked%d groups%d\n",k,inputs[k],inputAccepted,beforeX,beforeY,s->world.party.direction,expected.newMapX,expected.newMapY,expected.newDirection,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->dm1V1MovementPipeline.disabledMovementTicks,s->dm1V1MovementPipeline.projectileDisabledMovementTicks,s->lastDm1V1MovementPipelineResult.core.movementBlocked,dm1cavern_group(s,expected.newMapX,expected.newMapY));
    CAVERN_REQUIRE(inputAccepted && (reached || realNewBlocker),
                 "ordinary movement either reaches its pose or observes a real new creature blocker");
    /* A real blocked edge is not accepted as passage: the outer bounded
     * loop must read the new group owner and plan again. */
#undef CAVERN_FRONTIER_NODE
    return 1;
}

static int dm1cavern_walk(M11_GameViewState *s,unsigned char *fb,int x,int y,int d)
{
    for(int step=0;step<512&&!pose(s,2,x,y,d);step++) {
        CAVERN_REQUIRE(dm1iron_party_alive(s),"living party follows the genuine Cavern corridor");
        if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES") &&
            s->world.party.champions[0].hp.current<s->world.party.champions[0].hp.maximum*3/4)
            CAVERN_REQUIRE(dm1gem_place_formation(s,fb),
                "ordinary formation protects the injured caster while traversing the corridor");
        CAVERN_REQUIRE(dm1cavern_watch_c14(s,"corridor loop"),"actual corridor movement preserves native projectile lifetime ownership");
        CAVERN_REQUIRE(dm1cavern_try_recover(s,fb),"actual closed-door rest and source resource recovery");
        CAVERN_REQUIRE(dm1cavern_frontier_one(s,fb,x,y,d),
            "advance only to the actual live guard frontier and handle its real blocker through combat");
    }
    return pose(s,2,x,y,d);
}
static int dm1cavern_typed_next(const struct DungeonThings_Compat *t,unsigned short thing,unsigned short *out)
{
 int i=THING_GET_INDEX(thing);
#define CAVERN_TYPED_NEXT(kind,pool,count) case kind: if(!t->pool||i>=t->count)return 0;*out=t->pool[i].next;return 1
 switch(THING_GET_TYPE(thing)) {
 CAVERN_TYPED_NEXT(0,doors,doorCount);CAVERN_TYPED_NEXT(1,teleporters,teleporterCount);
 CAVERN_TYPED_NEXT(2,textStrings,textStringCount);CAVERN_TYPED_NEXT(3,sensors,sensorCount);
 CAVERN_TYPED_NEXT(4,groups,groupCount);CAVERN_TYPED_NEXT(5,weapons,weaponCount);
 CAVERN_TYPED_NEXT(6,armours,armourCount);CAVERN_TYPED_NEXT(7,scrolls,scrollCount);
 CAVERN_TYPED_NEXT(8,potions,potionCount);CAVERN_TYPED_NEXT(9,containers,containerCount);
 CAVERN_TYPED_NEXT(10,junks,junkCount);CAVERN_TYPED_NEXT(14,projectiles,projectileCount);
 CAVERN_TYPED_NEXT(15,explosions,explosionCount);default:return 0;
 }
#undef CAVERN_TYPED_NEXT
}
static int dm1cavern_native_chain(const M11_GameViewState *s,int x,int y,unsigned short head)
{
 static const int size[16]={4,6,4,8,16,4,4,4,4,8,4,0,0,0,8,4};
 unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,2,x,y);int guard=0;
 CAVERN_REQUIRE(t==head,"actual compact floor preserves its original structural head");
 while(t!=THING_ENDOFLIST) {
  int type=THING_GET_TYPE(t),i=THING_GET_INDEX(t);unsigned short typed;
  CAVERN_REQUIRE(t!=THING_NONE&&guard++<128&&size[type]>0&&i<s->world.things->thingCounts[type]&&s->world.things->rawThingData[type]&&
   key_owner_count(s,t)==1&&dm1cavern_typed_next(s->world.things,t,&typed),"every actual chain member has one bounded native and decoded owner without a cycle");
  unsigned short raw=dm1topaz_word(s->world.things->rawThingData[type]+i*size[type]);
  CAVERN_REQUIRE(raw==typed&&F0512_DUNGEON_GetThingNext_Compat(s->world.things,t)==typed,"each raw Next and independent decoded pool Next agree exactly");
  t=typed;
 }
 return 1;
}
static int dm1cavern_button(M11_GameViewState *s,unsigned char *fb,int x,int y,int index,unsigned short word)
{
    unsigned char *raw=s->world.things->rawThingData[THING_TYPE_DOOR]+index*4,before[4];memcpy(before,raw,4);
    CAVERN_REQUIRE(chain_has(s,2,x,y,(unsigned short)index)&&s->world.things->doors[index].button&&
        dm1topaz_word(raw+2)==word&&(dm1central_square(s,x,y)&7)==4&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,
        "original closed branch door has its exact source button bitfield and an empty real cursor");
    CAVERN_REQUIRE(dm1heal_click(s,fb,167,81),"click the genuinely rendered source D1C button");
    idle(s,16);
    /* F0163 may append a genuine moving C04 during these elapsed phases.
     * Next is list topology, while the original C00 property word stays
     * byte-exact. The actual compact list must still start with this door. */
    CAVERN_REQUIRE((dm1central_square(s,x,y)&7)==0&&memcmp(raw+2,before+2,2)==0&&
        dm1topaz_word(raw)==s->world.things->doors[index].next&&
        F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,2,x,y)==(unsigned short)index,
        "actual button opens the original door with exact properties and congruent raw/typed structural head");
    CAVERN_REQUIRE(dm1cavern_native_chain(s,x,y,(unsigned short)index),"actual native append preserves door-prefix topology and unique raw/typed member ownership");
    return 1;
}
static int dm1cavern_feed(M11_GameViewState *s,unsigned char *fb)
{
    /* A real one-tick wait at the cleared Screamer stop keeps the subsequent
     * normal-resource guard route on a live, survivable native timeline. */
    if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")&&s->world.party.mapIndex==1&&
        s->world.party.mapX==22&&s->world.party.mapY==29&&s->world.gameTick==8653)
        CAVERN_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),
            "one ordinary cleared-Screamer wait preserves the original party before its food input");
    int target=getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")&&
        s->world.party.mapIndex==1&&s->world.party.mapX==14&&
        s->world.party.mapY==28?1:512;
    for(int meal=0;meal<8;meal++) {
        int recipient=-1;
        for(int hero=0;hero<3;hero++)if(s->world.party.champions[hero].food<target&&
            (recipient<0||s->world.party.champions[hero].food<s->world.party.champions[recipient].food))recipient=hero;
        if(recipient<0)return 1;
        unsigned short food=THING_NONE;int owner=-1,slot=-1;
        for(int hero=0;hero<3&&owner<0;hero++)for(int inv=0;inv<CHAMPION_SLOT_COUNT;inv++) {
            unsigned short t=s->world.party.champions[hero].inventory[inv];
            /* Reserve the uniquely carried original Apple for the map 3
             * arrival; a source-owned Screamer Slice pays this map 1 meal. */
            if(t!=THING_NONE&&(!getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")||
                s->world.party.mapIndex!=1||(t&0x3fff)!=0x28ea)&&
                THING_GET_TYPE(t)==THING_TYPE_JUNK&&dm1_inventory_food_amount_from_icon_pc34(M11_GameView_GetObjectIconIndexForThing(s,t))>0)
                {food=t;owner=hero;slot=inv;break;}
        }
        if(owner>=0) {
            CAVERN_REQUIRE(dm1cavern_owners(s,food)==1&&dm1heal_open_inventory(s,fb,owner)&&dm1heal_click_slot(s,fb,slot)&&
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==food&&dm1heal_close_inventory(s,fb,owner),
                "retrieve only genuinely inventory-owned edible food, never original placed HOLD weights");
        } else {
            CAVERN_REQUIRE(dm1heal_open_inventory(s,fb,0),"open actual CHANI inventory to the carried central chest");
            if(!s->v1OpenChestSlotsValid)CAVERN_REQUIRE(
                dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)&&
                (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==0x2401&&
                dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)&&
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,
                "ordinary action-hand pickup and reequip reopen the original carried chest without moving its contents");
            CAVERN_REQUIRE(s->v1OpenChestSlotsValid&&(s->v1OpenChestThing&0x3fff)==0x2401,
                "actual reequip exposes the original central chest food panel");
            int chestSlot=-1;
            for(int inv=0;inv<8;inv++){unsigned short t=s->v1OpenChestSlots[inv];if(t!=THING_NONE&&THING_GET_TYPE(t)==THING_TYPE_JUNK&&
                dm1_inventory_food_amount_from_icon_pc34(M11_GameView_GetObjectIconIndexForThing(s,t))>0){food=t;chestSlot=inv;break;}}
            CAVERN_REQUIRE(chestSlot>=0,"a genuine carried food ration exists before further long rest");
            int x,y,w,h;
            CAVERN_REQUIRE(M11_GameView_GetV1ChestSlotBoxZone(chestSlot,&x,&y,&w,&h)&&dm1heal_click(s,fb,x+w/2,33+y+h/2)&&
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==food&&dm1heal_close_inventory(s,fb,0)&&dm1cavern_owners(s,food)==1,
                "real chest-slot pickup and F0334 close transfer just the original food to the mouse hand");
        }
        int amount=dm1_inventory_food_amount_from_icon_pc34(M11_GameView_GetObjectIconIndexForThing(s,food));
        unsigned char *raw=s->world.things->rawThingData[THING_TYPE_JUNK]+THING_GET_INDEX(food)*4,payload[2];memcpy(payload,raw+2,2);
        int before[3];for(int hero=0;hero<3;hero++)before[hero]=s->world.party.champions[hero].food;
        uint32_t tick=s->world.gameTick;
        CAVERN_REQUIRE(amount>0&&dm1heal_open_inventory(s,fb,recipient)&&dm1heal_click(s,fb,64,54),
            "ordinary selected inventory mouth input consumes genuinely owned original food");
        /* Present each real source-rendered food frame through the public
         * headless-host receipt, then advance only native raster blanks.
         * F0349 is synchronous: neither AI nor game time is advanced here. */
        for(int blank=0;blank<128&&s->v1FoodCommandPending;blank++) {
            M11_GameView_Draw(s,fb,320,200);
            if(s->v1FoodAwaitingPresentation)CAVERN_REQUIRE(M11_GameView_AcknowledgeFoodPresentation(s,s->v1FoodPresentationSerial),
                "the headless host acknowledges this exact genuinely drawn native food frame");
            (void)M11_GameView_AdvanceFoodSourceVblank(s);
        }
        /* M11 F0349 and F0331 both own party.champions[].food
         * (m11_game_view.c:68684/25867-25894). Phase18 lifecycle.food is
         * not the PC34 runtime nutrition owner; do not assert that mirror. */
        int expected=before[recipient]+amount;if(expected>2048)expected=2048;
        CAVERN_REQUIRE(!s->v1FoodCommandPending&&s->world.gameTick==tick&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
            s->world.party.champions[recipient].food==expected&&
            dm1cavern_owners(s,food)==0&&dm1topaz_word(raw)==THING_NONE&&s->world.things->junks[THING_GET_INDEX(food)].next==THING_NONE&&
            memcmp(raw+2,payload,2)==0,
            "actual F0349 grants exact source nutrition and retires only that raw/typed food lifetime without a game tick");
        for(int hero=0;hero<3;hero++)if(hero!=recipient)CAVERN_REQUIRE(s->world.party.champions[hero].food==before[hero],
            "inventory recipient alone gains the source nutrition");
        dm1cavern_consumed_food[THING_GET_INDEX(food)]=1;
        dm1cavern_nutrition_pending[recipient]=1;
        CAVERN_REQUIRE(dm1heal_close_inventory(s,fb,recipient),"ordinary inventory close restores dungeon input after eating");
        fprintf(stderr,"actual Cavern food Thing%04x recipient%d food%d->%d sourceGain%d tick%u\n",food,recipient,before[recipient],expected,amount,tick);
    }
    CAVERN_REQUIRE(0,"bounded real meals restore observed food before further rest");
}
/* Independent healthy-positive-food F0331 nutrition calculation, matching
 * ReDMCSB CHAMPION.C and the original-media idle/rest source oracle. */
static int dm1cavern_next_rest_food(const M11_GameViewState *s,int hero)
{
    const struct ChampionState_Compat *c=&s->world.party.champions[hero];
    unsigned t=s->world.gameTick+1;
    int criterion=(((t&128)+((t&256)>>2))+((t&64)<<2))>>2;
    int skill=M11_GameView_GetSkillLevel(s,hero,2)+M11_GameView_GetSkillLevel(s,hero,3);
    int stamina=c->stamina.current,food=c->food;
    if(c->mana.current<c->mana.maximum&&criterion<c->attributes[CHAMPION_ATTR_WISDOM]+skill) {
        int gain=c->mana.maximum/40;if(s->resting)gain*=2;++gain;
        int cost=16-skill;if(cost<7)cost=7;stamina-=gain*cost;
    }
    int cycles=4,magnitude=c->stamina.maximum;
    while(stamina<(magnitude>>=1))cycles+=2;
    int amount=(c->stamina.maximum>>8)-1;if(amount<1)amount=1;if(amount>6)amount=6;
    if(s->resting)amount*=2;
    unsigned delay=t-s->lastPartyMovementTick;if(delay>80){++amount;if(delay>250)++amount;}
    int loss=0;
    do {int above=cycles<=4;loss-=amount;food-=above?2:cycles>>1;loss-=amount;}
    while(--cycles&&stamina-loss<c->stamina.maximum);
    return food;
}
/* Conservative map2 threat graph: admit pits/stairs and both directions
 * of active creature teleports. Only genuinely non-destructible closed
 * doors and actual closed walls can certify a separated room. */
static int dm1cavern_current_room_clear(M11_GameViewState *s)
{
 int width=s->world.dungeon->maps[2].width,height=s->world.dungeon->maps[2].height;
 if(s->world.party.mapIndex!=2||width>32||height>32)return 0;
 int from[1024],to[1024],links=0;
 for(int x=0;x<width;x++)for(int y=0;y<height;y++) {
  unsigned char square=dm1central_square(s,x,y);if((square>>5)!=DUNGEON_ELEMENT_TELEPORTER||!(square&8))continue;
  unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,2,x,y);
  for(int n=0;t!=THING_NONE&&t!=THING_ENDOFLIST;n++,t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t)) {
   if(n>=64)return 0;if(THING_GET_TYPE(t)!=THING_TYPE_TELEPORTER)continue;
   if(THING_GET_INDEX(t)>=s->world.things->teleporterCount)return 0;
   const struct DungeonTeleporter_Compat *tp=&s->world.things->teleporters[THING_GET_INDEX(t)];if(!(tp->scope&1))continue;
   if(links>=1024)return 0;from[links]=y*32+x;
   to[links++]=tp->targetMapIndex==2&&tp->targetMapX<width&&tp->targetMapY<height?tp->targetMapY*32+tp->targetMapX:-1;
  }
 }
 unsigned char seen[1024]={0};int queue[1024],head=0,tail=0,start=s->world.party.mapY*32+s->world.party.mapX;
 seen[start]=1;queue[tail++]=start;static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
 while(head<tail){int node=queue[head++],x=node%32,y=node/32;
  if(dm1cavern_group(s,x,y)>=0)return 0;
  for(int k=0;k<4;k++){int nx=x+dx[k],ny=y+dy[k];if(nx<0||ny<0||nx>=width||ny>=height)continue;
   int pass=F0706_MOVEMENT_IsSquarePassable_Compat(s->world.dungeon,2,nx,ny);
   if(!pass&&(dm1central_square(s,nx,ny)>>5)==DUNGEON_ELEMENT_DOOR) {
    unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,2,nx,ny);
    for(int n=0;t!=THING_NONE&&t!=THING_ENDOFLIST&&n<64;n++,t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t))if(THING_GET_TYPE(t)==THING_TYPE_DOOR) {
     if(THING_GET_INDEX(t)>=s->world.things->doorCount)return 0;
     const struct DungeonDoor_Compat *door=&s->world.things->doors[THING_GET_INDEX(t)];pass=door->magicDestructible||door->meleeDestructible;break;}
   }
   int next=ny*32+nx;if(pass&&!seen[next]){seen[next]=1;queue[tail++]=next;}
  }
  for(int i=0;i<links;i++){int next=-1;if(from[i]==node){if(to[i]<0)return 0;next=to[i];}else if(to[i]==node)next=from[i];
   if(next>=0&&!seen[next]){seen[next]=1;queue[tail++]=next;}}
 }
 return 1;
}
static int dm1cavern_try_recover(M11_GameViewState *s,unsigned char *fb)
{
    CAVERN_REQUIRE(dm1topaz_word(s->world.things->rawThingData[THING_TYPE_DOOR]+26*4+2)==0x0060&&(dm1central_square(s,18,16)&7)!=5,"original nondestructible Door26 keeps exact native0060 properties and is never falsely destroyed by explosions");
    if(!dm1cavern_automatic_shelter_enabled||dm1cavern_recovery_active||(dm1central_square(s,18,16)&7)!=0)return 1;
    int hurt=0;
    for(int hero=0;hero<3;hero++)hurt|=s->world.party.champions[hero].hp.current<s->world.party.champions[hero].hp.maximum*3/4;
    /* With finite provisions, retain healthy champions' mana instead of
     * repeatedly spending food on a full-resource rest. Combat can use
     * the equipped weapon while spell resources recover naturally. */
    if(!hurt && getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES"))return 1;
    if(!hurt&&!(s->world.party.champions[0].mana.current<13&&(dm1cavern_recover_primary_spell||s->world.party.champions[2].mana.current<26)))return 1;
    if(!dm1central_walk_one(s,17,16,1,0)) {
        if(!dm1cavern_tactical_shelter)return 1;
        dm1cavern_recovery_active=1;
        CAVERN_REQUIRE(dm1cavern_tactical_shelter(s,fb),"a genuinely closed intervening door requires ordinary button traversal to a separately verified shelter");
        dm1cavern_recovery_active=0;return 2;
    }
    dm1cavern_recovery_active=1;
    CAVERN_REQUIRE(dm1cavern_walk(s,fb,17,16,1)&&dm1heal_click(s,fb,167,81),
        "ordinary retreat crosses the real entrance and presses its actual button to close it");
    for(int tick=0;tick<64&&(dm1central_square(s,18,16)&7)!=4;tick++) {
        CAVERN_REQUIRE(dm1iron_party_alive(s),"actual closing-door hazard and creature reactions preserve the party");
        (void)M11_GameView_AdvanceIdleTick(s);
    }
    int ready=0;
    if(!dm1cavern_current_room_clear(s)) {
        CAVERN_REQUIRE(dm1cavern_tactical_shelter&&dm1cavern_tactical_shelter(s,fb),
            "a genuinely reachable central enemy forbids REST here; ordinary input reaches a separately verified safe shelter");
        ready=1;goto recovered_shelter;
    }
    CAVERN_REQUIRE((dm1central_square(s,18,16)&7)==4&&dm1cavern_feed(s,fb)&&
        M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&s->resting,
        "genuinely closed entrance permits ordinary REST in the actually reached central room");
    fprintf(stderr,"Cavern pre-rest tick%u food%d/%d/%d water%d/%d/%d stamina%u/%u/%u lastAttack%u\n",s->world.gameTick,
        s->world.party.champions[0].food,s->world.party.champions[1].food,s->world.party.champions[2].food,
        s->world.party.champions[0].water,s->world.party.champions[1].water,s->world.party.champions[2].water,
        s->world.party.champions[0].stamina.current,s->world.party.champions[1].stamina.current,s->world.party.champions[2].stamina.current,s->world.lifecycle.lastCreatureAttackTime);
    for(int tick=0;tick<4096&&s->resting&&!ready;tick++) {
        if(!dm1iron_party_alive(s))fprintf(stderr,"Cavern rest-death tick%u food%d/%d/%d water%d/%d/%d stamina%u/%u/%u lastAttack%u door%u\n",s->world.gameTick,
            s->world.party.champions[0].food,s->world.party.champions[1].food,s->world.party.champions[2].food,
            s->world.party.champions[0].water,s->world.party.champions[1].water,s->world.party.champions[2].water,
            s->world.party.champions[0].stamina.current,s->world.party.champions[1].stamina.current,s->world.party.champions[2].stamina.current,s->world.lifecycle.lastCreatureAttackTime,dm1central_square(s,18,16)&7);
        CAVERN_REQUIRE(dm1iron_party_alive(s),"all original champions survive actual rest and any source wake-up");
        ready=s->world.party.champions[0].mana.current==s->world.party.champions[0].mana.maximum&&
            s->world.party.champions[2].mana.current==s->world.party.champions[2].mana.maximum&&
            s->world.party.champions[1].mana.current>=8;
        for(int hero=0;hero<3;hero++)ready&=s->world.party.champions[hero].hp.current==s->world.party.champions[hero].hp.maximum&&
            s->world.party.champions[hero].stamina.current>=s->world.party.champions[hero].stamina.maximum*3/4;
        for(int hero=0;hero<3;hero++)if(dm1cavern_nutrition_pending[hero])ready=0;
        if(!ready) {
            int expectedFood[3],checkFood[3];unsigned next=s->world.gameTick+1;
            for(int hero=0;hero<3;hero++) {
                checkFood[hero]=dm1cavern_nutrition_pending[hero]&&((next&15)==0);
                expectedFood[hero]=checkFood[hero]?dm1cavern_next_rest_food(s,hero):0;
            }
            (void)M11_GameView_AdvanceIdleTick(s);
            for(int hero=0;hero<3;hero++)if(checkFood[hero]) {
                CAVERN_REQUIRE(s->world.party.champions[hero].food==expectedFood[hero],
                    "actual following F0331 REST tick consumes the newly eaten native nutrition with exact source decay, not stale lifecycle food");
                dm1cavern_nutrition_pending[hero]=0;
                fprintf(stderr,"actual Cavern post-meal F0331 hero%d food%d tick%u\n",hero,expectedFood[hero],s->world.gameTick);
            }
        }
    }
    if(s->resting)CAVERN_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&!s->resting,
        "ordinary wake returns the actually recovered party to input");
    if(!ready&&dm1cavern_tactical_shelter) {
        CAVERN_REQUIRE(dm1cavern_tactical_shelter(s,fb),"actual creature wake returns control before slow brewing or passive door waiting beside that enemy");ready=1;
    }
recovered_shelter:
    CAVERN_REQUIRE(dm1iron_party_alive(s)&&dm1cavern_brew_ready_vi(s,fb)&&dm1cavern_button(s,fb,18,16,26,0x60),
        "actual source wake or recovery ends with a real entrance-button reopening");
    fprintf(stderr,"actual Cavern closed-door recovery ready%d tick%u HP%u/%u/%u mana%u/%u/%u\n",ready,s->world.gameTick,
        s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,
        s->world.party.champions[0].mana.current,s->world.party.champions[1].mana.current,s->world.party.champions[2].mana.current);
    dm1cavern_recovery_active=0;
    return 2;
}
static int dm1cavern_generator_entry(M11_GameViewState *s)
{
    CAVERN_REQUIRE(dm1cavern_wait_step_gate(s),"wait only the actual source G0310/G0311 gate before capturing the genuine party-entry command clock");
    const struct DungeonSensor_Compat trigger=s->world.things->sensors[544],generator=s->world.things->sensors[545];
    unsigned char *tr=s->world.things->rawThingData[THING_TYPE_SENSOR]+544*8;
    unsigned char *gr=s->world.things->rawThingData[THING_TYPE_SENSOR]+545*8;
    unsigned char triggerBefore[8],generatorExpected[8],freeBefore[1024];
    memcpy(triggerBefore,tr,8);memcpy(generatorExpected,gr,8);generatorExpected[2]&=0x80;
    int approachDirection=s->world.party.direction,enabled=generator.sensorType==6;
    CAVERN_REQUIRE((pose(s,2,20,16,2)||pose(s,2,20,18,0))&&chain_has(s,2,20,17,0x0e20)&&chain_has(s,2,24,28,0x0e21)&&
        trigger.sensorType==3&&trigger.sensorData==0&&!trigger.onceOnly&&!trigger.revertEffect&&!trigger.localEffect&&trigger.effect==0&&
        trigger.value==1&&trigger.targetMapX==24&&trigger.targetMapY==28&&
        (generator.sensorType==6||generator.sensorType==0)&&generator.sensorData==16&&!generator.onceOnly&&generator.value==10&&generator.localMultiple==0x8d0&&
        dm1topaz_word(tr+2)==3&&dm1topaz_word(tr+4)==0x80&&dm1topaz_word(tr+6)==0xe600&&
        dm1topaz_word(gr+2)==(enabled?0x0806:0x0800)&&dm1topaz_word(gr+4)==0x0d00&&dm1topaz_word(gr+6)==0x8d00,
        "original party-only C003 and Trolin C006 records retain exact raw/typed source fields");
    CAVERN_REQUIRE(s->world.things->groupCount>0&&s->world.things->groupCount<=1024,
        "original group pool permits a bounded real allocation census");
    for(int gi=0;gi<s->world.things->groupCount;gi++)freeBefore[gi]=
        s->world.things->groups[gi].next==THING_NONE&&dm1topaz_word(s->world.things->rawThingData[THING_TYPE_GROUP]+gi*16)==THING_NONE;
    uint32_t enterTick=s->world.gameTick;
    CAVERN_REQUIRE(dm1matrix_events(s,24,28,0,enterTick+1)==0,"no duplicate target SET exists before actual floor entry");
    int entered=M11_GameView_HandleInput(s,M12_MENU_INPUT_UP);
    /* F0380 executes in the already-open source phase enterTick.
     * F0272 schedules enterTick+Value1 before END dispatches enterTick
     * and opens post-input enterTick+1; the future event stays queued. */
    uint32_t due=enterTick+trigger.value;
    CAVERN_REQUIRE(entered!=M11_GAME_INPUT_IGNORED&&pose(s,2,20,17,approachDirection)&&
        s->world.gameTick==enterTick+1&&dm1matrix_events(s,24,28,0,due)==1&&memcmp(tr,triggerBefore,8)==0,
        "ordinary party entry queues exactly source-command-time plus Value1 SET without disabling repeatable floor544");
    while(s->world.gameTick<due)CAVERN_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),
        "ordinary idle advances only to the genuine pending source event time");
    uint32_t dispatchTick=s->world.gameTick,rngBefore=s->world.masterRng.seed;
    CAVERN_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),
        "one real idle tick dispatches the due original generator event");
    int generated=-1,newCount=0;
    for(int gi=0;gi<s->world.things->groupCount;gi++)if(freeBefore[gi]&&s->world.things->groups[gi].next!=THING_NONE){generated=gi;newCount++;}
    if(!enabled) {
        CAVERN_REQUIRE(newCount==0&&s->world.things->sensors[545].sensorType==0&&memcmp(gr+2,generatorExpected+2,6)==0&&
            dm1cavern_native_chain(s,24,28,0x0e21),
            "repeatable floor544 still dispatches SET but source-disabled generator creates no second group");
        fprintf(stderr,"actual Cavern disabled generator SET tick%u no new group\n",dispatchTick);
        return 1;
    }
    CAVERN_REQUIRE(newCount==1&&generated>=0,"actual F0185 allocates exactly one previously raw/typed free group record");
    struct DungeonGroup_Compat *g=&s->world.things->groups[generated];
    const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_GROUP]+generated*16;
    struct DM1CreatureInfo_Compat info;
    CAVERN_REQUIRE(F0890d_ORCH_GetCreatureInfoForWorld_Compat(&s->world,16,&info)&&g->creatureType==16&&g->count<=1&&
        raw[4]==16&&((dm1topaz_word(raw+14)>>5)&3)==g->count&&dm1topaz_word(raw)==g->next,
        "new authentic Trolin group has source random count1..2 and matching raw/typed native C04 fields");
    int multiplier=s->world.dungeon->maps[2].difficulty;if(multiplier<=0)multiplier=1;
    for(int creature=0;creature<4;creature++)CAVERN_REQUIRE(
        dm1topaz_word(raw+6+creature*2)==g->health[creature]&&
        (creature<=g->count?(g->health[creature]>=info.baseHealth*multiplier&&
            g->health[creature]<=info.baseHealth*multiplier+(info.baseHealth>>2)):g->health[creature]==0),
        "F0185 writes source difficulty-scaled randomized HP only into genuine active creature slots");
    int physical=key_owner_count(s,(unsigned short)(0x1000|generated)),deferred=0,reenable=0,wander=0;
    int native=F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline);
    int rows=native?F0720c_TIMELINE_GetCapacity_Compat(&s->world.timeline):s->world.timeline.count;
    for(int i=0;i<rows;i++) {
        struct TimelineEvent_Compat payload;struct DM1_Event_V1 source;
        if(native) {if(!F0731_TIMELINE_NativeSlotLookup_Compat(&s->world.timeline,i,&source,&payload))continue;}
        else payload=s->world.timeline.events[i];
        const struct TimelineEvent_Compat *e=&payload;
        wander+=e->kind==TIMELINE_EVENT_CREATURE_REACTION&&e->mapIndex==2&&e->aux0==generated&&e->aux2==37&&e->fireAtTick==dispatchTick+1;
        deferred+=e->kind==TIMELINE_EVENT_MOVE_GROUP_SILENT&&e->mapIndex==2&&e->mapX==24&&e->mapY==28&&e->aux0==generated;
        reenable+=e->kind==TIMELINE_EVENT_GROUP_GENERATOR&&e->mapIndex==2&&e->mapX==24&&e->mapY==28&&
            e->aux0==GENERATOR_EVENT_AUX0_REENABLE&&e->fireAtTick==dispatchTick+960;
    }
    /* F0163 appends the actual generated C04 behind this C03. Keep the
     * exact disabled sensor payload, independently validate list topology. */
    CAVERN_REQUIRE(((physical==1&&wander==1&&chain_has(s,2,24,28,(unsigned short)(0x1000|generated)))||(physical==0&&deferred==1))&&
        reenable==1&&s->world.things->sensors[545].sensorType==0&&memcmp(gr+2,generatorExpected+2,6)==0&&
            dm1cavern_native_chain(s,24,28,0x0e21)&&
        s->world.masterRng.seed!=rngBefore,
        "actual insertion or source event60 retry owns the generated group while exact C65+960 disables only generator type bits");
    dm1cavern_generator_reenable_tick=dispatchTick+960;
    dm1cavern_generated_groups[generated]=1;
    fprintf(stderr,"actual Cavern generator tick%u group%d type16 count%u HP%u/%u physical%d deferred%d RNG%08x->%08x cooldown%u\n",
        dispatchTick,generated,g->count+1,g->health[0],g->health[1],physical,deferred,rngBefore,s->world.masterRng.seed,dispatchTick+960);
    /* Leaving or turning is not a second data0 party-addition event. */
    return 1;
}
static int dm1cavern_path(M11_GameViewState *s,unsigned char *fb,const int route[][3],int count)
{
    for(int i=0;i<count;i++)CAVERN_REQUIRE(dm1cavern_walk(s,fb,route[i][0],route[i][1],route[i][2]),
        "follow original Cavern waypoints with real combat, collision and source movement");
    return 1;
}
static int dm1cavern_capture_formation(M11_GameViewState *s,unsigned char *fb,const char *phase)
{
    const char *root=getenv("FIRESTAFF_DM1_CAVERN_CAPTURE_DIR");
    if(!root||!root[0])return 1;
    unsigned char palette[256*3];char directory[1024],path[1200];
    for(int color=0;color<256;color++)for(int channel=0;channel<3;channel++)palette[color*3+channel]=G9010_auc_VgaPaletteAll_Compat[0][color&15][channel];
    CAVERN_REQUIRE(snprintf(directory,sizeof(directory),"%s/%s",root,phase)>0&&
        M11_Screenshot_Capture(fb,320,200,palette,directory,path,sizeof(path)),
        "capture the genuinely drawn runtime framebuffer through the existing canonical VGA screenshot helper");
    fprintf(stderr,"actual Cavern formation framebuffer %s %s\n",phase,path);
    return 1;
}
/* IO.C F0070 changes formation through real champion-icon input. Keep the
 * fragile caster in the actually empty back cell while IAIDO stays front. */
static int dm1cavern_back_row_caster(M11_GameViewState *s,unsigned char *fb)
{
    CsbV1F0070ChampionFormationStatePc34 projected;CsbV1F0070ChampionFormationReceiptPc34 receipt;
    memset(&projected,0,sizeof(projected));projected.champion_count=s->world.party.championCount;projected.party_direction=s->world.party.direction;
    unsigned mask=0;for(int hero=0;hero<3;hero++){projected.cell[hero]=s->world.party.champions[hero].cell;
        projected.direction[hero]=s->world.party.champions[hero].direction;mask|=1u<<projected.cell[hero];}
    int source=(projected.cell[0]+4-projected.party_direction)&3,target=-1;
    if(source>=2)return 1;
    for(int icon=2;icon<4;icon++)if(!(mask&(1u<<((icon+projected.party_direction)&3)))){target=icon;break;}
    CAVERN_REQUIRE(target>=2&&((projected.cell[1]+4-projected.party_direction)&3)<2&&
        csb_v1_f0070_champion_formation_click_pc34(&projected,source,&receipt)&&receipt.picked_up&&
        csb_v1_f0070_champion_formation_click_pc34(&projected,target,&receipt)&&receipt.moved_to_empty_cell,
        "read-only source-locked F0070 oracle selects the actual empty back cell while leaving the real Katana fighter front");
    int sx,sy,sw,sh,tx,ty,tw,th;
    CAVERN_REQUIRE(M11_GameView_GetV1ChampionIconZone(source,&sx,&sy,&sw,&sh)&&M11_GameView_GetV1ChampionIconZone(target,&tx,&ty,&tw,&th),
        "actual source champion formation icons expose their native screen rectangles");
    int sourceSpace=0,sourceZone=0,targetSpace=0,targetZone=0;
    int sourceCommand=M11_GameView_GetV1MouseCommandForPoint(DM1_V1_MOUSE_LIST_INTERFACE_PC34,sx+sw/2,sy+sh/2,
        M11_DM1_MOUSE_MASK_LEFT,&sourceSpace,&sourceZone);
    int targetCommand=M11_GameView_GetV1MouseCommandForPoint(DM1_V1_MOUSE_LIST_INTERFACE_PC34,tx+tw/2,ty+th/2,
        M11_DM1_MOUSE_MASK_LEFT,&targetSpace,&targetZone);
    CAVERN_REQUIRE(sourceCommand==125+source&&targetCommand==125+target&&sourceZone==113+source&&targetZone==113+target,
        "visible formation icon rectangles match exact native G0447 C125-C128 command boxes");
    M11_GameView_Draw(s,fb,320,200);
    CAVERN_REQUIRE(dm1cavern_capture_formation(s,fb,"before"),"record real formation pixels before actual input");
    unsigned char sourcePixels[19*14],otherPixels[3][19*14];int ox[3],oy[3],ow[3],oh[3];
    CAVERN_REQUIRE(sw==19&&sh==14&&tw==sw&&th==sh,"original C028 icon rectangles have exact native19x14 geometry");
    for(int row=0;row<sh;row++)memcpy(sourcePixels+row*sw,fb+(sy+row)*320+sx,sw);
    for(int hero=1;hero<3;hero++) {
        int icon=(s->world.party.champions[hero].cell+4-s->world.party.direction)&3;
        CAVERN_REQUIRE(M11_GameView_GetV1ChampionIconZone(icon,&ox[hero],&oy[hero],&ow[hero],&oh[hero])&&ow[hero]==19&&oh[hero]==14,
            "other original champions retain source-sized native icon rectangles");
        for(int row=0;row<14;row++)memcpy(otherPixels[hero]+row*19,fb+(oy[hero]+row)*320+ox[hero],19);
    }
    uint32_t tick=s->world.gameTick,rng=s->world.masterRng.seed;
    unsigned short held=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
    int press=M11_GameView_HandlePointerButton(s,sx+sw/2,sy+sh/2,M11_DM1_MOUSE_MASK_LEFT);
    CAVERN_REQUIRE(press!=M11_GAME_INPUT_IGNORED&&s->dm1HeldChampionIconOrdinal==(unsigned)source+1,
        "actual C125 press picks up exactly its visible source formation icon");
    int move=M11_GameView_HandlePointerMove(s,tx+tw/2,ty+th/2);
    CAVERN_REQUIRE(s->world.gameTick==tick&&s->world.masterRng.seed==rng&&
        s->dm1HeldChampionIconOrdinal==(unsigned)source+1&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==held,
        "actual press and held drag preserve GT/RNG/object owner before any redraw");
    if(getenv("FIRESTAFF_DM1_CAVERN_CAPTURE_DIR")) {
        M11_GameView_Draw(s,fb,320,200);
        M11_GameView_DrawLeaderHandCursor(s,fb,320,200);
        CAVERN_REQUIRE(dm1cavern_capture_formation(s,fb,"held"),"record genuine held formation cursor in frontend draw order");
        /* Drawing may legitimately consume viewport RNG; release starts from that actual state. */
        rng=s->world.masterRng.seed;
    }
    int release=M11_GameView_HandlePointerButtonRelease(s,tx+tw/2,ty+th/2,M11_DM1_MOUSE_MASK_LEFT);
    CAVERN_REQUIRE(s->world.gameTick==tick&&s->world.masterRng.seed==rng&&s->dm1HeldChampionIconOrdinal==0&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==held,
        "actual complete F0070 pointer transaction preserves GT/RNG/object owner before any redraw and releases only the champion icon");
    (void)M11_GameView_HandlePointerMove(s,225,32);
    M11_GameView_Draw(s,fb,320,200);
    int oldChanged=0;
    for(int row=0;row<th;row++) {
        CAVERN_REQUIRE(memcmp(fb+(ty+row)*320+tx,sourcePixels+row*tw,tw)==0,
            "the exact genuine colored C028 caster pixels move into the actual back-row icon rectangle");
        oldChanged|=memcmp(fb+(sy+row)*320+sx,sourcePixels+row*sw,sw)!=0;
    }
    CAVERN_REQUIRE(oldChanged,"native F0070 rendering clears the former caster icon rather than duplicating it");
    for(int hero=1;hero<3;hero++)for(int row=0;row<14;row++)CAVERN_REQUIRE(
        memcmp(fb+(oy[hero]+row)*320+ox[hero],otherPixels[hero]+row*19,19)==0,
        "the other two genuine colored champion icons remain pixel-exact in their source formation rectangles");
    CAVERN_REQUIRE(dm1cavern_capture_formation(s,fb,"after"),"record real source formation pixels after actual pointer input");
    fprintf(stderr,"actual Cavern formation native commands%d/%d zones%d/%d bounds%d,%d,%d,%d ->%d,%d,%d,%d inv%d resting%d hand%04x\n",
        sourceCommand,targetCommand,sourceZone,targetZone,sx,sy,sw,sh,tx,ty,tw,th,s->inventoryPanelActive,s->resting,
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s));
    fprintf(stderr,"actual Cavern formation drag icon%d->%d input%d/%d/%d cells%u/%u/%u expected%u/%u/%u tick%u->%u\n",source,target,
        press,move,release,s->world.party.champions[0].cell,s->world.party.champions[1].cell,s->world.party.champions[2].cell,
        projected.cell[0],projected.cell[1],projected.cell[2],tick,s->world.gameTick);
    for(int hero=0;hero<3;hero++)CAVERN_REQUIRE(s->world.party.champions[hero].cell==projected.cell[hero]&&
        s->world.party.champions[hero].direction==projected.direction[hero],
        "real F0070 icon drag applies exact source champion cells and individual directions without direct formation writes");
    CAVERN_REQUIRE(s->world.gameTick==tick&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,
        "native formation input leaves actual game time and empty object cursor intact");
    return 1;
}
static int dm1_pc34_map2_creature_cavern_route_real(M11_GameViewState *s,unsigned char *fb)
{
    static const unsigned short retained[]={0x2401,0x28d2,0x28d1,0x1c05,0x1c04,0x2819,0x2818,0x1872,0x1871,0x1446,0x28d4};
    unsigned short katana=s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND],flask=THING_NONE;
    for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++) {
        unsigned short t=s->world.party.champions[2].inventory[slot];
        if(t!=THING_NONE&&THING_GET_TYPE(t)==THING_TYPE_POTION&&s->world.things->potions[THING_GET_INDEX(t)].type==20){flask=t;break;}
    }
    CAVERN_REQUIRE(pose(s,2,22,30,1)&&dm1iron_party_alive(s)&&flask!=THING_NONE&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,"resume the actual Matrix first-Gold exit with genuine party and gear");
    for(unsigned i=0;i<sizeof(retained)/sizeof(retained[0]);i++)CAVERN_REQUIRE(dm1cavern_owners(s,retained[i])==1,
        "original chest contents, Matrix equipment and Trolin19 possession each have one real owner");
    dm1cavern_tactical_fast_commands=1;
    CAVERN_REQUIRE(dm1cavern_brew_ready_vi(s,fb),"prepare a genuine carried healing dose at the actually reached Gold exit before live central-corridor threats");
    CAVERN_REQUIRE(dm1cavern_back_row_caster(s,fb),"ordinary native formation protects the actual caster before branch combat");
    unsigned char lock13[8],door31[4];memcpy(lock13,s->world.things->rawThingData[THING_TYPE_SENSOR]+13*8,8);
    memcpy(door31,s->world.things->rawThingData[THING_TYPE_DOOR]+31*4,4);
    static const int approach[][3]={{15,30,0},{15,20,3},{14,20,0},{14,17,1},{16,17,0},{16,16,1},{17,16,1}};
    CAVERN_REQUIRE(dm1cavern_path(s,fb,approach,7)&&dm1cavern_brew_ready_vi(s,fb)&&dm1cavern_button(s,fb,18,16,26,0x60)&&
        dm1cavern_walk(s,fb,20,16,2),"return through actual central corridor and open the genuine Creature Cavern entrance button");
    CAVERN_REQUIRE(dm1cavern_walk(s,fb,20,17,2),"actual live frontier reaches floor544 through its source-monitored entry, generator and genuine group ownership");
    static const int outward[][3]={{20,18,3},{19,18,2},{19,20,1},{20,20,2},{20,21,1},{22,21,2},{22,22,1},{23,22,2},{23,25,3},{21,25,0},{21,23,3}};
    CAVERN_REQUIRE(dm1cavern_path(s,fb,outward,11)&&dm1cavern_button(s,fb,20,23,128,0x65),
        "genuine live Cavern corridors reach the second original Type1/Ornament2/Vertical1/Button1 door");
    static const int toKey[][3]={{19,23,2},{19,24,3},{18,24,2},{18,26,1},{20,26,2},{20,28,3},{18,28,3}};
    dm1cavern_southern_live_path=1;
    int reachedGold=dm1cavern_path(s,fb,toKey,7);
    dm1cavern_southern_live_path=0;
    CAVERN_REQUIRE(reachedGold,"ordinary collision-aware inputs reach the actual Gold approach");
    /* ReDMCSB CLIKVIEW.C F0373:99-114 refuses a front-square pickup
     * occupied in that cell by a non-levitating creature. The route can
     * reach the approach while the original guard still stands on Gold.
     * Use real combat/retreat until its square becomes source-passable,
     * then return through ordinary input to the original pickup pose. */
    int keyGuard=dm1cavern_group(s,17,28);
    if(keyGuard>=0)CAVERN_REQUIRE(dm1cavern_fight(s,fb,keyGuard,17,28,3)&&
        dm1cavern_walk(s,fb,18,28,3),
        "ordinary combat and live collision-aware return resolve the creature actually guarding the original Gold cell");
    CAVERN_REQUIRE(chain_has(s,2,17,28,0x281c)&&dm1cavern_owners(s,0x281c)==1&&
        s->world.things->junks[28].type==17&&dm1_v1_dungeon_get_object_type_pc34(s->world.things,0x281c)==184&&
        /* DUNGEON.C F0163:1832-1837 appends genuine dropped possessions
         * after an existing floor item. Next is mutable chain structure;
         * the original Gold payload/identity/one-owner proof stays exact. */
        dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+28*4)==
            F0512_DUNGEON_GetThingNext_Compat(s->world.things,0x281c)&&
        dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+28*4+2)==0x0091,
        "reach the original guarded Gold Key281c with congruent floor links and unchanged payload");
    /* CLIKVIEW.C F0373:96-100 distinguishes the party and front square.
     * Walk onto the genuinely cleared key square before its real pickup;
     * the final floor blit at the old approach can name a different pile. */
    CAVERN_REQUIRE(dm1cavern_walk(s,fb,17,28,3),
        "ordinary input reaches the cleared original key square before picking its local pile");
    /* CLIKVIEW.C F0373:116 picks the actual visible pile top. Preserve
     * genuine other drops through ordinary UI storage before the Gold. */
    CAVERN_REQUIRE(dm1gold_pick_key_on_map(s,fb,2,17,28,0x281c,184)&&
        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==0x281c&&!chain_has(s,2,17,28,0x281c)&&
        dm1cavern_owners(s,0x281c)==1&&dm1gold_store_hand(s,fb),
        "actual rendered Gold pickup and inventory stow preserve one owner while freeing the real cursor for return combat");
    static const int back[][3]={{20,28,0},{20,26,3},{18,26,0},{18,24,1},{19,24,0},{19,23,1},{21,23,2},{21,25,1},
        {23,25,0},{23,22,3},{22,22,0},{22,21,3},{20,21,0},{20,20,3},{19,20,0},{19,18,1},{20,18,0},{20,16,3},
        {17,16,3},{16,16,2},{16,17,3},{14,17,2},{14,20,1},{15,20,2},{15,30,1},{23,30,0}};
    CAVERN_REQUIRE(dm1cavern_path(s,fb,back,17)&&dm1cavern_face(s,0)&&dm1cavern_walk(s,fb,20,17,0)&&
        dm1cavern_path(s,fb,back+17,9),
        "reverse the actual guarded route, follow live reenabled or disabled generator SET, and reach second exit lock");
    int keySlot=-1;unsigned short actualKey=THING_NONE;
    for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++){unsigned short t=s->world.party.champions[1].inventory[slot];if(t!=THING_NONE&&(t&0x3fff)==0x281c){keySlot=slot;actualKey=t;break;}}
    CAVERN_REQUIRE(keySlot>=0&&dm1heal_open_inventory(s,fb,1)&&dm1heal_click_slot(s,fb,keySlot)&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==actualKey&&dm1heal_close_inventory(s,fb,1),
        "ordinary inventory input retrieves the same original Gold Key for its real lock");
    unsigned char *kr=s->world.things->rawThingData[THING_TYPE_JUNK]+28*4,*lr=s->world.things->rawThingData[THING_TYPE_SENSOR]+12*8;
    unsigned char expectedLock[8],keyPayload[2];memcpy(expectedLock,lr,8);expectedLock[2]&=0x80;memcpy(keyPayload,kr+2,2);
    const struct DungeonSensor_Compat lock=s->world.things->sensors[12];
    CAVERN_REQUIRE(lock.sensorType==4&&lock.sensorData==184&&lock.onceOnly&&!lock.localEffect&&!lock.revertEffect&&lock.effect==0&&
        lock.value==1&&lock.targetMapX==24&&lock.targetMapY==30&&chain_has(s,2,23,29,0x8c0c)&&
        (dm1central_square(s,24,30)&7)==4&&dm1cavern_owners(s,0x281c)==1&&dm1topaz_word(kr)==THING_ENDOFLIST,
        "exact original OnceOnly C004 twelve and held source Gold own the second closed exit door");
    M11_GameView_Draw(s,fb,320,200);int x,y,w,h;uint32_t due=s->world.gameTick+1;
    CAVERN_REQUIRE(M11_GameView_GetD1CWallOrnamentZone(s,&x,&y,&w,&h)&&dm1matrix_events(s,24,30,0,due)==0&&
        dm1heal_click(s,fb,x+w/2,33+y+h/2)&&dm1matrix_events(s,24,30,0,due)==1&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&dm1cavern_owners(s,0x281c)==0&&
        dm1topaz_word(kr)==THING_NONE&&s->world.things->junks[28].next==THING_NONE&&memcmp(kr+2,keyPayload,2)==0&&
        s->world.things->sensors[12].sensorType==0&&memcmp(lr,expectedLock,8)==0,
        "ordinary second Gold use consumes its genuine raw/typed owner and disables only lock12 while queuing exact delay1 SET");
    idle(s,16);
    CAVERN_REQUIRE((dm1central_square(s,24,30)&7)==0&&dm1cavern_command(s,M12_MENU_INPUT_TURN_RIGHT)&&dm1cavern_command(s,M12_MENU_INPUT_UP)&&
        pose(s,2,24,30,1)&&dm1iron_party_alive(s),"real delayed door30 animation admits the original living party through the second Gold exit");
    for(unsigned i=0;i<sizeof(retained)/sizeof(retained[0]);i++) {
        int eaten=THING_GET_TYPE(retained[i])==THING_TYPE_JUNK&&dm1cavern_consumed_food[THING_GET_INDEX(retained[i])];
        CAVERN_REQUIRE(dm1cavern_owners(s,retained[i])==(eaten?0:1)&&(!eaten||
            (s->world.things->junks[THING_GET_INDEX(retained[i])].next==THING_NONE&&
             dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+THING_GET_INDEX(retained[i])*4)==THING_NONE)),
            "original retained owners survive except food whose actual mouth consumption and raw/typed retirement were proven");
    }
    for(int ration=0;ration<dm1stairs_carried_food_count;ration++) {
        unsigned short t=dm1stairs_carried_food[ration];int eaten=dm1cavern_consumed_food[THING_GET_INDEX(t)];
        CAVERN_REQUIRE(dm1cavern_owners(s,t)==(eaten?0:1)&&s->world.things->junks[THING_GET_INDEX(t)].type==33&&
            (!eaten||(s->world.things->junks[THING_GET_INDEX(t)].next==THING_NONE&&
                dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+THING_GET_INDEX(t)*4)==THING_NONE)),
            "every genuinely recovered Screamer ration retains one owner or its exact source-proven eating retirement");
    }
    for(int item=0;item<dm1stairs_carried_weapon_count;item++)
        CAVERN_REQUIRE(dm1cavern_owners(s,dm1stairs_carried_weapons[item])==1&&
            memcmp(dm1stairs_carried_weapon_payload[item],s->world.things->rawThingData[THING_TYPE_WEAPON]+THING_GET_INDEX(dm1stairs_carried_weapons[item])*4+2,2)==0,
            "ordinary mixed-pile weapons retain exact original payload and unique genuine inventory owners");
    static const unsigned short originalContents[]={0x28d2,0x28d1,0x1c05,0x1c04,0x2819,0x2818};
    unsigned short remaining[6];int remainingCount=0;
    for(int i=0;i<6;i++)if(!(THING_GET_TYPE(originalContents[i])==THING_TYPE_JUNK&&
        dm1cavern_consumed_food[THING_GET_INDEX(originalContents[i])]))remaining[remainingCount++]=originalContents[i];
    unsigned short head=remainingCount?remaining[0]:THING_ENDOFLIST;
    CAVERN_REQUIRE(s->world.things->containers[1].slot==head&&
        dm1topaz_word(s->world.things->rawThingData[THING_TYPE_CONTAINER]+8+2)==head,
        "actual F0334 retains the exact raw/typed chest head after only source-proven food consumption");
    for(int i=0;i<remainingCount;i++) {
        unsigned short t=remaining[i],next=i+1<remainingCount?remaining[i+1]:THING_ENDOFLIST;
        CAVERN_REQUIRE(F0512_DUNGEON_GetThingNext_Compat(s->world.things,t)==next&&
            dm1topaz_word(s->world.things->rawThingData[THING_GET_TYPE(t)]+THING_GET_INDEX(t)*4)==next,
            "all remaining original scroll/coin/food links preserve exact raw/typed source order");
    }
    CAVERN_REQUIRE(dm1cavern_owners(s,katana)==1&&s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==katana&&
        dm1cavern_owners(s,flask)==1&&
        (s->world.things->potions[THING_GET_INDEX(flask)].type==20||
         ((flask&0x3fff)==dm1cavern_prepared_flask&&s->world.things->potions[THING_GET_INDEX(flask)].type==14&&
          memcmp(dm1cavern_prepared_payload,s->world.things->rawThingData[THING_TYPE_POTION]+THING_GET_INDEX(flask)*4+2,2)==0))&&
        (dm1central_square(s,26,30)&7)==4&&memcmp(lock13,s->world.things->rawThingData[THING_TYPE_SENSOR]+13*8,8)==0&&
        memcmp(door31,s->world.things->rawThingData[THING_TYPE_DOOR]+31*4,4)==0,
        "real Katana/flask owners survive while the final Gold lock and door remain unchanged closed controls");
    int generatorTimers=0;
    int nativeTimeline=F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline);
    int timelineRows=nativeTimeline?F0720c_TIMELINE_GetCapacity_Compat(&s->world.timeline):s->world.timeline.count;
    for(int event=0;event<timelineRows;event++) {
        struct TimelineEvent_Compat payload;struct DM1_Event_V1 source;
        if(nativeTimeline) {if(!F0731_TIMELINE_NativeSlotLookup_Compat(&s->world.timeline,event,&source,&payload))continue;}
        else payload=s->world.timeline.events[event];
        const struct TimelineEvent_Compat *e=&payload;
        generatorTimers+=e->kind==TIMELINE_EVENT_GROUP_GENERATOR&&e->mapIndex==2&&e->mapX==24&&e->mapY==28&&
            e->aux0==GENERATOR_EVENT_AUX0_REENABLE&&e->fireAtTick==dm1cavern_generator_reenable_tick;
    }
    CAVERN_REQUIRE(dm1cavern_generator_reenable_tick>0&&
        (s->world.gameTick<dm1cavern_generator_reenable_tick?
            (generatorTimers==1&&s->world.things->sensors[545].sensorType==0&&
             dm1topaz_word(s->world.things->rawThingData[THING_TYPE_SENSOR]+545*8+2)==0x0800):
            (generatorTimers==0&&s->world.things->sensors[545].sensorType==6&&
             dm1topaz_word(s->world.things->rawThingData[THING_TYPE_SENSOR]+545*8+2)==0x0806)),
        "latest real generator cooldown or source reenable remains exactly owned after branch combat and key consumption");
    for(int gi=0;gi<s->world.things->groupCount;gi++)if(dm1cavern_generated_groups[gi]) {
        const struct DungeonGroup_Compat *g=&s->world.things->groups[gi];
        const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_GROUP]+gi*16;
        int physical=key_owner_count(s,(unsigned short)(0x1000|gi)),deferred=0;
        for(int event=0;event<timelineRows;event++) {
            struct TimelineEvent_Compat payload;struct DM1_Event_V1 source;
            if(nativeTimeline) {if(!F0731_TIMELINE_NativeSlotLookup_Compat(&s->world.timeline,event,&source,&payload))continue;}
            else payload=s->world.timeline.events[event];
            deferred+=payload.kind==TIMELINE_EVENT_MOVE_GROUP_SILENT&&payload.aux0==gi;
        }
        CAVERN_REQUIRE(dm1topaz_word(raw)==g->next&&
            (g->next==THING_NONE?(physical==0&&deferred==0):(g->creatureType==16&&raw[4]==16&&
                ((physical==1&&deferred==0)||(physical==0&&deferred==1)))),
            "each genuine generated pool index remains source-retired or has exactly one real physical/deferred owner");
    }
    CAVERN_REQUIRE(dm1cavern_retired_spell_count>0&&dm1cavern_reused_spell_count>0&&dm1cavern_watch_c14(s,"second Gold endpoint"),
        "natural combat proves real post-impact raw/typed/runtime retirement and next-cast reuse without a native slot leak");
    fprintf(stderr,"actual Creature Cavern second Gold endpoint map2=24,30,E tick%u HP%u/%u/%u\n",s->world.gameTick,
        s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
    return 1;
}
#undef CAVERN_REQUIRE
#endif
