/* Original IIGS G20/G21 GAMELOOP MEDIA388 resting double-F0331 pass.
 * Controlled authentic ELIJA mirror approach. Healthy original food/water
 * establishes pass count; original zero temporary XP must stay unchanged.
 * No stats, XP, flags, RNG or original records installed. */
#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned char frame[320*200];
#define REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"FAIL %s\n",m);goto done;}}while(0)
static int click(M11_GameViewState *s,int x,int y)
{
    M11_GameView_Draw(s,frame,320,200);
    int r=M11_GameView_HandlePointerButton(s,x,y,M11_DM1_MOUSE_MASK_LEFT);
    (void)M11_GameView_HandlePointerButtonRelease(s,x,y,M11_DM1_MOUSE_MASK_LEFT);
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



static int run(const char *root,int version)
{
    M11_GameViewState s;M11_GameView_Init(&s);int result=1,ordinal;
    struct ChampionState_Compat original;
    REQUIRE(M11_GameView_StartIigs(&s,root,version)&&s.dm1IigsActive&&
        s.dm1IigsInstallation.metadata.program_version==version,
        "authentic selected native program owns its G20/G21 source policy");
    REQUIRE(source(&s,"ELIJA",&original,&ordinal)&&
        M11_GameView_HandleInput(&s,M12_MENU_INPUT_ACTION)!=M11_GAME_INPUT_IGNORED&&s.candidateMirrorPanelActive&&
        M11_GameView_HandleInput(&s,M12_MENU_INPUT_ACCEPT)!=M11_GAME_INPUT_IGNORED&&
        s.world.party.championCount==1&&memcmp(s.world.party.champions[0].name,"ELIJA",5)==0,
        "source approach text and ordinary native ACTION/ACCEPT recruit actual ELIJA");
    REQUIRE(s.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]==THING_NONE&&s.world.gameTick<16,
        "accepted original ELIJA retains genuine equipment and source GameTime before the first boundary");
    struct ChampionState_Compat *c=&s.world.party.champions[0];
    int food=c->food,water=c->water,stamina=c->stamina.current;
    long temp[20];
    for(int i=0;i<20;i++) {
        temp[i]=s.world.lifecycle.champions[0].skills20[i].temporaryExperience;
        REQUIRE(temp[i]==0,"fresh original native lifecycle starts without temporary XP injection");
    }
    REQUIRE(food>0&&water>0&&c->hp.current==c->hp.maximum&&c->stamina.current==c->stamina.maximum,
        "genuine healthy original vitals admit exact food/water pass-count arithmetic");
    REQUIRE(M11_GameView_HandleInput(&s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&s.resting&&
        s.world.partyIsResting&&s.world.lifecycle.rest.isResting,"ordinary native REST sets actual source resting owners");
    unsigned last=s.lastPartyMovementTick;
    while(s.world.gameTick<16) {
        unsigned before=s.world.gameTick,next=before+1;
        REQUIRE(M11_GameView_AdvanceIdleTick(&s)!=M11_GAME_INPUT_IGNORED&&s.world.gameTick==next&&
            s.resting&&s.world.partyIsResting&&s.world.lifecycle.rest.isResting&&s.lastPartyMovementTick==last,
            "native resting idle advances exactly one GameTime with captured REST=1 and no movement");
        if(next<16) {
            REQUIRE(c->food==food&&c->water==water&&c->stamina.current==stamina,
                "native F0331 does not run on intervening logical ticks");
            for(int i=0;i<20;i++)REQUIRE(s.world.lifecycle.champions[0].skills20[i].temporaryExperience==temp[i],
                "native temporary XP stays untouched between source boundaries");
        }
    }
    fprintf(stderr,"G%d REST=%d GameTime=%u food=%d(expected%d) water=%d(expected%d) stamina=%u/%u\n",
        version,s.resting,s.world.gameTick,c->food,food-4,c->water,water-2,c->stamina.current,c->stamina.maximum);
    REQUIRE(c->food==food-4&&c->water==water-2&&c->stamina.current==c->stamina.maximum,
        "G20/G21 source MEDIA388 executes exactly two resting F0331 passes at tick16");
    for(int i=0;i<20;i++) {
        long expected=temp[i]>2?temp[i]-2:0;
        REQUIRE(s.world.lifecycle.champions[0].skills20[i].temporaryExperience==expected,
            "original zero temporary XP stays untouched by both native source passes");
    }
    REQUIRE(M11_GameView_HandleInput(&s,M12_MENU_INPUT_ACCEPT)!=M11_GAME_INPUT_IGNORED&&!s.resting,
        "ordinary native wake leaves REST through UI");
    printf("PASS original G%d double resting F0331 food/water source pass count and original zero-XP invariant\n",version);result=0;
done:M11_GameView_Shutdown(&s);return result;
}
int main(int argc,char **argv)
{
    if(argc<3){fprintf(stderr,"FAIL expected authentic G20 and G21 source roots\n");return 1;}
    int a=run(argv[1],20),b=run(argv[2],21);return a||b;
}
