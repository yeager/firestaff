/* Original PC34 C008 possession sensors through actual pickup and M11 input.
 * Controlled approach poses only; no source records, items, stats or RNG edits.
 * MOVESENS.C F0274:1250-1274, F0276:1706-1710/1775-1789 and
 * F0272:1191-1208 own possession, remove/add passes and OnceOnly mutation. */
#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "menu_input_m12.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
static unsigned char frame[320 * 200];
static void pose(M11_GameViewState *s, int m, int x, int y, int d)
{
    s->world.party.mapIndex = s->world.partyMapIndex = s->world.newPartyMapIndex = m;
    s->world.party.mapX = x; s->world.party.mapY = y; s->world.party.direction = d;
}
static int click(M11_GameViewState *s, int x, int y)
{
    M11_GameView_Draw(s, frame, 320, 200);
    int r = M11_GameView_HandlePointerButton(s, x, y, M11_DM1_MOUSE_MASK_LEFT);
    (void)M11_GameView_HandlePointerButtonRelease(s, x, y, M11_DM1_MOUSE_MASK_LEFT);
    return r != M11_GAME_INPUT_IGNORED;
}
static int square_has(const M11_GameViewState *s, int m, int x, int y,
                      unsigned short identity)
{
    unsigned short t = F0511_DUNGEON_GetSquareFirstThing_Compat(
        s->world.dungeon, s->world.things, m, x, y);
    for (int guard = 0; guard < 4096 && t != THING_NONE && t != THING_ENDOFLIST; ++guard) {
        if ((t & 0x3fff) == identity) return 1;
        t = F0512_DUNGEON_GetThingNext_Compat(s->world.things, t);
    }
    return 0;
}
static int setup(M11_GameViewState *s, const char *archive, int inventory)
{
    M11_GameView_Init(s);
    if (!M11_GameView_StartDm1(s, archive)) return 0;
    pose(s, 0, 10, 4, 0);
    if (!click(s, 112, 83) || !click(s, 130, 115) || s->world.party.championCount != 1)
        return 0;
    /* G4055 is independent of slot20, where IAIDO already holds his
     * original weapon. A real mouse-hand staff must still be detected. */
    if (!inventory && s->world.party.champions[0].inventory[20] == THING_NONE)
        return 0;
    if (!square_has(s, 6, 14, 16, 0x1467)) return 0;
    pose(s, 6, 14, 15, 2);
    M11_GameView_Draw(s, frame, 320, 200);
    M11_Dm1FloorItemHostPresentationReceipt r;
    M11_GameView_GetDm1AlcoveItemHostPresentationReceipt(&r);
    if (!r.valid || !click(s, r.destinationX + r.destinationW / 2,
                          r.destinationY + r.destinationH / 2) ||
        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fff) != 0x1467) {
        fprintf(stderr, "pickup receipt=%d hand=%04x\n", r.valid,
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s));
        return 0;
    }
    if (square_has(s, 6, 14, 16, 0x1467)) return 0;
    if (inventory) {
        int x,y,w,h;
        if (!click(s,54,14)) return 0;
        int stored=0;
        for (int box=8;box<38 && !stored;++box) {
            int slot=M11_GameView_GetV1ChampionSlotForInventorySourceSlotBox(box);
            if (slot<0 || s->world.party.champions[0].inventory[slot]!=THING_NONE) continue;
            if (M11_GameView_GetV1InventorySourceSlotBoxZone(box,&x,&y,&w,&h) &&
                click(s,x+w/2,33+y+h/2) &&
                s->world.party.champions[0].inventory[slot]==0x1467) stored=1;
        }
        if (!stored || !click(s,54,14)) return 0;
    }
    for (int i=0;i<5;++i) (void)M11_GameView_AdvanceIdleTick(s);
    return 1;
}
static int failures;
static void check(int ok, const char *scenario, const char *claim)
{
    if (!ok) { fprintf(stderr, "FAIL %s: %s\n", scenario, claim); ++failures; }
}
static int raw_type(const M11_GameViewState *s, int sensor)
{
    const unsigned char *p=s->world.things->rawThingData[THING_TYPE_SENSOR]+sensor*8+2;
    return (p[0] | (p[1]<<8)) & 127;
}
static int run(const char *archive, int inventory, int mode, int twoSensors)
{
    M11_GameViewState s;
    const char *scenario = twoSensors ? "inventory leave plus two arrival sensors" :
        mode==1 ? "hand walk-off" : mode==2 ? "inventory turn" :
        inventory ? "inventory walk-on" : "hand walk-on";
    if (!setup(&s,archive,inventory)) {
        check(0,scenario,"original recruitment, alcove pickup and ordinary inventory transfer");
        M11_GameView_Shutdown(&s); return 0;
    }
    check(strcmp(s.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e")==0,
          scenario,"authenticated PC34 graphics owner");
    const int indices[3]={twoSensors ? 532 : 64,530,64};
    const int expected=twoSensors ? 3 : 1;
    unsigned char originalRaw[3][8];
    struct DungeonSensor_Compat original[3];
    for(int k=0;k<expected;++k) {
        int i=indices[k]; original[k]=s.world.things->sensors[i];
        memcpy(originalRaw[k],s.world.things->rawThingData[THING_TYPE_SENSOR]+i*8,8);
        check(original[k].sensorType==8 && original[k].sensorData==27 &&
              original[k].onceOnly==1 && raw_type(&s,i)==8 &&
              square_has(&s, 0, 1, twoSensors && k < 2 ? 3 : 4,
                         (unsigned short)(0x0c00 | i)),
              scenario,"unaltered original C008 Firestaff OnceOnly record");
    }
    const int sy=twoSensors ? 3 : 4;
    pose(&s,0,1,mode==0 ? sy+1 : sy,mode==1 ? 2 : 0);
    M12_MenuInput command=mode==2 ? M12_MENU_INPUT_TURN_RIGHT : M12_MENU_INPUT_UP;
    uint32_t commandTick=s.world.gameTick;
    (void)M11_GameView_HandleInput(&s,command);
    check(s.world.gameTick==commandTick+1,scenario,"source command ends input T exactly once");
    check(s.world.party.mapX==1 && s.world.party.mapY==(mode==1 ? sy+1 : sy) &&
          s.world.party.direction==(mode==2 ? 1 : mode==1 ? 2 : 0),
          scenario,"ordinary input applied the expected move or turn");
    const struct SensorEffectList_Compat *leave=&s.lastDm1V1MovementPipelineResult.core.leaveEffects;
    const struct SensorEffectList_Compat *enter=&s.lastDm1V1MovementPipelineResult.core.enterEffects;
    int owned=0;
    for(int pass=0;pass<2;++pass) {
        const struct SensorEffectList_Compat *list=pass ? enter : leave;
        for(int e=0;e<list->count;++e) {
            if(list->effects[e].sensorType!=8) continue;
            ++owned;
            int found=0, expectedPass=-1;
            for(int k=0;k<expected;++k) {
                if (list->effects[e].sourceSensorIndex==indices[k] &&
                    list->effects[e].sourceOnceOnly==1) {
                    found=1;
                    expectedPass=(mode==0 && !(twoSensors && k==2)) ? 1 : 0;
                }
            }
            check(found,scenario,"canonical sensor receipt retains exact OnceOnly owner");
            check(pass==expectedPass,scenario,
                  "source removal/addition ordering selects the proper pass");
        }
    }
    if(owned!=expected)
        fprintf(stderr,"observed %s C008 receipts=%d expected=%d\n",scenario,owned,expected);
    check(owned==expected,scenario,"one canonical receipt per actual source sensor");
    for(int k=0;k<expected;++k) {
        int i=indices[k], queued=0;
        for(int e=0;e<s.world.timeline.count;++e) {
            const struct TimelineEvent_Compat *v=&s.world.timeline.events[e];
            if(v->kind==TIMELINE_EVENT_SQUARE_STATE && v->mapIndex==0 &&
               v->mapX==original[k].targetMapX && v->mapY==original[k].targetMapY &&
               v->aux1==original[k].effect &&
               v->fireAtTick==commandTick+original[k].value) ++queued;
        }
        if(queued!=1) fprintf(stderr,"observed %s sensor%d queued=%d\n",scenario,i,queued);
        check(queued==1,scenario,"exactly one delayed event, with original target, effect and delay");
        check(s.world.things->sensors[i].sensorType==0 && raw_type(&s,i)==0,
              scenario,"OnceOnly disables both decoded and canonical source type");
        unsigned char expectedRaw[8]; memcpy(expectedRaw,originalRaw[k],8);
        expectedRaw[2]&=0x80;
        check(memcmp(expectedRaw,s.world.things->rawThingData[THING_TYPE_SENSOR]+i*8,8)==0,
              scenario,"OnceOnly preserves every other original record bit");
    }
    unsigned short hand=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&s);
    int itemOwners=(hand!=THING_NONE && (hand&0x3fff)==0x1467);
    for(int c=0;c<s.world.party.championCount;++c)
        for(int slot=0;slot<CHAMPION_SLOT_COUNT;++slot)
            itemOwners+=s.world.party.champions[c].inventory[slot]==0x1467;
    check(itemOwners==1 && (inventory ? hand==THING_NONE : (hand&0x3fff)==0x1467),
          scenario,"sensor detection preserves the original possession and unique party owner");
    M11_GameView_Shutdown(&s); return 1;
}
static void absent_staff(const char *archive)
{
    const char *scenario = "no Firestaff possession";
    M11_GameViewState s;
    M11_GameView_Init(&s);
    if (!M11_GameView_StartDm1(&s, archive)) {
        check(0, scenario, "original startup");
        M11_GameView_Shutdown(&s);
        return;
    }
    pose(&s, 0, 10, 4, 0);
    if (!click(&s, 112, 83) || !click(&s, 130, 115) || s.world.party.championCount != 1) {
        check(0, scenario, "ordinary original recruitment");
        M11_GameView_Shutdown(&s);
        return;
    }
    for (int i = 0; i < 5; ++i) (void)M11_GameView_AdvanceIdleTick(&s);
    pose(&s, 0, 1, 5, 0);
    (void)M11_GameView_HandleInput(&s, M12_MENU_INPUT_UP);
    check(s.world.party.mapX == 1 && s.world.party.mapY == 4,
          scenario, "ordinary walk-on applied");
    check(s.world.things->sensors[64].sensorType == 8 && raw_type(&s, 64) == 8,
          scenario, "missing required original item leaves OnceOnly sensor enabled");
    int effects = 0;
    for (int i = 0; i < s.lastDm1V1MovementPipelineResult.core.enterEffects.count; ++i)
        effects += s.lastDm1V1MovementPipelineResult.core.enterEffects.effects[i].sensorType == 8;
    check(effects == 0, scenario, "no C008 effect without the required possession");
    check(square_has(&s, 6, 14, 16, 0x1467), scenario,
          "original Firestaff remains untouched in its alcove");
    M11_GameView_Shutdown(&s);
}
int main(void)
{
    const char *archive=getenv("FIRESTAFF_DM1_PC34_ARCHIVE"); struct stat st;
    if(!archive || stat(archive,&st)) {puts("SKIP authentic PC34 archive missing");return 77;}
    absent_staff(archive);
    run(archive,1,0,0);
    run(archive,0,0,0);
    run(archive,1,0,1);
    run(archive,0,1,0);
    run(archive,1,2,0);
    if(failures) return 1;
    puts("PASS original PC34 C008 hand/inventory, ordered walk/turn and OnceOnly events");
    return 0;
}
