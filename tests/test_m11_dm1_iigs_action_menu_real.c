/* Original G20/G21 action icons, F0383 menu, F0387 source pixels and
 * F0391 pointer dispatch. Controlled genuine mirror approaches only;
 * no vitals, skill XP, objects, flags or RNG installed. COMMAND.C G0447,
 * G0452/G0453; ACTIDRAW.C:242-278/333-377, MENU.C:635-671/821-838. */
#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "dm1_v1_iigs_graphics_dat.h"
#include "dm1_v1_action_list_pc34_compat.h"
#include "dm1_v1_action_xp_graphic560_pc34_compat.h"
#include "firestaff/dm1/v1/G0489_pc34_compat.h"
#include "firestaff/dm1/v1/G0494_pc34_compat.h"
#include "firestaff/dm1/v1/G0496_pc34_compat.h"
#include "firestaff/dm1/v1/box_action_area_pc34_compat.h"
#include <stdio.h>
#include <string.h>
static unsigned char frame[320*200];
static int failures;
#define REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"FAIL %s\n",m);goto done;}}while(0)
#define CHECK(c,m) do {if(!(c)){fprintf(stderr,"FAIL %s\n",m);++failures;}}while(0)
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


/* TEXT2.C F0041: six visible pixels and baseline-4, padded source fields. */
static int glyphs(const M11_GameViewState *s,int x,int baseline,int count,
                  const char *text,int foreground,int background)
{
    int ink=0;
    for(int i=0;i<count;i++) {
        unsigned char ch=i<(int)strlen(text)?(unsigned char)text[i]:' ';
        for(int y=0;y<6;y++)for(int col=0;col<6;col++) {
            int on=M11_Font_GetPixel(&s->originalFont,ch*8+3+col,y)!=0;
            if(frame[(baseline-4+y)*320+x+i*6+col]!=(on?foreground:background))return 0;
            ink+=on;
        }
    }
    return ink>0;
}
static int icon201(M11_GameViewState *s)
{
    const DM1_V1_IigsMetadata *m=&s->dm1IigsInstallation.metadata;
    unsigned char pixels[256];int bank=0;
    while(bank<6&&m->icon_first[bank+1]<=201)bank++;
    int relative=201-m->icon_first[bank];
    const M11_AssetSlot *strip=M11_AssetLoader_Load(&s->assetLoader,42u+(unsigned)bank);
    if(!strip||strip->width!=256||strip->height!=32||relative<0||relative>=32||
       !dm1_v1_iigs_graphics_extract_icon(strip->pixels,8192,(unsigned)relative,pixels,sizeof(pixels)))return 0;
    /* ACTIDRAW.C F0386: G0498 MEDIA351 maps only source12 to cyan4;
     * source16x16 is placed at235,95 inside native20x35 icon0. */
    int ink=0;
    for(int y=0;y<16;y++)for(int x=0;x<16;x++) {
        int expected=pixels[y*16+x]==12?4:0;ink+=expected!=0;
        if(frame[(95+y)*320+235+x]!=expected)return 0;
    }
    return ink>0;
}
static int panel(M11_GameViewState *s,int rows,const char *hero,const char *const names[3])
{
    const M11_AssetSlot *asset=M11_AssetLoader_Load(&s->assetLoader,10);
    if(!asset||!asset->loaded||!asset->pixels||asset->width!=96||asset->height!=45||
       !s->originalFontAvailable||s->originalFont.graphicIndex!=557||
       !glyphs(s,235,83,7,hero,0,4))return 0;
    for(int row=0;row<rows;row++)if(!glyphs(s,241,93+row*12,12,names[row],4,0))return 0;
    int height=9+12*rows;
    for(int y=0;y<45;y++)for(int x=0;x<96;x++) {
        int X=224+x,Y=77+y, text=X>=235&&X<277&&Y>=79&&Y<85;
        for(int row=0;row<rows;row++)if(X>=241&&X<313&&Y>=89+12*row&&Y<95+12*row)text=1;
        if(!text&&frame[Y*320+X]!=(y<height?asset->pixels[y*96+x]:0))return 0;
    }
    return 1;
}
static int expected_actions(M11_GameViewState *s,int setIndex,unsigned char actions[3],int *count)
{
    DM1_V1_ActionSetPc34 set;
    DM1_V1_ActionListPc34 list={{255,255,255},{0,0,0}};
    DM1_V1_ActionListBuildReceiptPc34 receipt;
    unsigned short skills[44];
    for(int i=0;i<3;i++)set.actionIndices[i]=(unsigned char)dm1_v1_g0489_get_pc34(setIndex,i);
    for(int i=0;i<2;i++)set.actionProperties[i]=(unsigned short)dm1_v1_g0489_get_pc34(setIndex,i+3);
    for(int i=0;i<44;i++)skills[i]=(unsigned short)M11_GameView_GetSkillLevel(s,0,
        dm1_v1_graphic560_action_skill_index_get_pc34(i));
    DM1_V1_ActionListBuildInputPc34 input={&set,skills,44,1,1};
    if(!dm1_v1_action_list_set_f0383_pc34(&list,&input,&receipt))return 0;
    memcpy(actions,list.actionIndices,3);*count=receipt.actionCount;return 1;
}
static int run(const char *root,int version,int iaido)
{
    M11_GameViewState s;M11_GameView_Init(&s);int result=1,ordinal,count;
    int baseline=failures;
    struct ChampionState_Compat original;
    const char *hero=iaido?"IAIDO":"ELIJA";
    REQUIRE(M11_GameView_StartIigs(&s,root,version)&&s.dm1IigsActive&&
        s.dm1IigsInstallation.metadata.program_version==version,
        "selected original native program owns G20/G21 input and graphics");
    REQUIRE(source(&s,hero,&original,&ordinal)&&
        M11_GameView_HandleInput(&s,M12_MENU_INPUT_ACTION)!=M11_GAME_INPUT_IGNORED&&s.candidateMirrorPanelActive,
        "controlled source approach and ordinary ACTION open the genuine mirror");
    unsigned tick=s.world.gameTick;
    (void)click(&s,242,100);
    CHECK(s.candidateMirrorPanelActive&&s.actingChampionOrdinal==0&&s.world.gameTick==tick,
        "candidate modal does not dispatch the native action icon");
    REQUIRE(M11_GameView_HandleInput(&s,M12_MENU_INPUT_ACCEPT)!=M11_GAME_INPUT_IGNORED&&
        !s.candidateMirrorPanelActive&&s.world.party.championCount==1&&
        memcmp(s.world.party.champions[0].name,hero,5)==0,
        "ordinary ACCEPT recruits the actual original hero and equipment");
    struct ChampionState_Compat *c=&s.world.party.champions[0];
    if(iaido) {
        unsigned short t=c->inventory[CHAMPION_SLOT_ACTION_HAND];
        REQUIRE(t!=THING_NONE&&THING_GET_TYPE(t)==THING_TYPE_WEAPON&&
            s.world.things->weapons[THING_GET_INDEX(t)].type==13,
            "original IAIDO really owns the source Katana");
    } else REQUIRE(c->inventory[CHAMPION_SLOT_ACTION_HAND]==THING_NONE,"original ELIJA hand is genuinely empty");
    unsigned char expected[3],actual[3];
    REQUIRE(expected_actions(&s,iaido?15:2,expected,&count)&&count==(iaido?2:3),
        "actual source skills and MEDIA365 action set determine the native row count");
    if(iaido)REQUIRE(expected[0]==DM1_ACTION_SLASH&&expected[1]==DM1_ACTION_PARRY&&expected[2]==255,
        "real IAIDO lacks source MELEE minimum5 but legitimately has SLASH/PARRY");
    else REQUIRE(expected[0]==DM1_ACTION_PUNCH&&expected[1]==DM1_ACTION_KICK&&expected[2]==DM1_ACTION_WAR_CRY,
        "source bare hand action indices are PUNCH6/KICK7/WARCRY8");
    M11_GameView_Draw(&s,frame,320,200);
    if(!iaido)CHECK(icon201(&s),"native icon0 paints selected C201 with source G0498 remap");
    int clicked=click(&s,242,100);
    fprintf(stderr,"G%d hero%s nativeicon click=%d actor=%u gameTime=%u sourceRows=%d font=%d\n",
        version,hero,clicked,s.actingChampionOrdinal,s.world.gameTick,count,s.originalFont.graphicIndex);
    REQUIRE(clicked&&s.actingChampionOrdinal==1&&M11_GameView_GetActingActionIndices(&s,actual)&&
        memcmp(actual,expected,3)==0,"native C111/F0371 icon click opens the real filtered F0383 snapshot");
    const char *namesBare[3]={"PUNCH","KICK","WAR CRY"},*namesKatana[3]={"SLASH","PARRY",""};
    M11_GameView_Draw(&s,frame,320,200);
    CHECK(panel(&s,count,hero,iaido?namesKatana:namesBare),
        "actual C010 full96x45 owner/crop and native557 padded name/labels match source pixels");
    if(iaido) {
        tick=s.world.gameTick;unsigned short stamina=c->stamina.current;
        (void)click(&s,250,115);
        CHECK(s.actingChampionOrdinal==1&&s.world.gameTick==tick&&c->stamina.current==stamina,
            "native trailing NONE row cannot execute unearned MELEE or spend a tick/stamina");
    }
    tick=s.world.gameTick;
    REQUIRE(click(&s,300,80)&&s.actingChampionOrdinal==0&&s.world.gameTick==tick,
        "native source PASS clears the menu without advancing the simulation");
    if(iaido) {
        REQUIRE(M11_GameView_HandleInput(&s,M12_MENU_INPUT_CHAMPION_1_INVENTORY)!=M11_GAME_INPUT_IGNORED&&
            s.inventoryPanelActive&&click(&s,242,100)&&s.actingChampionOrdinal==1,
            "primary native C111 action dispatch remains available with inventory open");
        M11_GameView_Draw(&s,frame,320,200);
        CHECK(panel(&s,2,hero,namesKatana),"inventory does not replace the source action menu with an empty panel");
        REQUIRE(click(&s,300,80)&&s.inventoryPanelActive&&s.actingChampionOrdinal==0,
            "native PASS returns to icons while retaining inventory ownership");
    } else {
        REQUIRE(click(&s,242,100),"ordinary native icon reopens the genuine bare-hand menu");
        tick=s.world.gameTick;unsigned short stamina=c->stamina.current;
        int base=dm1_v1_graphic560_action_stamina_get_pc34(DM1_ACTION_PUNCH);
        int r=click(&s,250,91);
        fprintf(stderr,"G%d PUNCH click=%d tick=%u->%u stamina=%u->%u cooldown=%d actor=%u\n",
            version,r,tick,s.world.gameTick,stamina,c->stamina.current,s.actionDisabledTicks[0],s.actingChampionOrdinal);
        /* MENU.C F0402/F0407:1331-1344 returns FALSE for empty-front
         * melee while retaining stamina/half-delay costs. F0391:837-841
         * passes that FALSE to CLIKMENU.C:573 StopWaiting: no phase END. */
        REQUIRE(r==0&&s.world.gameTick==tick&&c->actionIndex==DM1_ACTION_PUNCH&&s.actingChampionOrdinal==0&&
            s.actionDisabledTicks[0]==0&&stamina-c->stamina.current>=base&&stamina-c->stamina.current<=base+1,
            "ordinary native PUNCH whiff keeps input time, spends stamina and has zero half-delay (G0491=1>>1)");
        /* MENU.C:164/165,1334-1344: a failed PUNCH has no disable;
         * source KICK instead halves5 to2, allowing a real hatch check. */
        REQUIRE(click(&s,242,100),"zero-delay source PUNCH permits immediately reopening the native menu");
        tick=s.world.gameTick;stamina=c->stamina.current;
        base=dm1_v1_graphic560_action_stamina_get_pc34(DM1_ACTION_KICK);
        r=click(&s,250,103);
        REQUIRE(r==0&&s.world.gameTick==tick&&c->actionIndex==DM1_ACTION_KICK&&s.actingChampionOrdinal==0&&
            s.actionDisabledTicks[0]==2&&stamina-c->stamina.current>=base&&stamina-c->stamina.current<=base+1,
            "ordinary native KICK whiff keeps input time with source half-delay and stamina cost");
        tick=s.world.gameTick;(void)click(&s,242,100);
        CHECK(s.actingChampionOrdinal==0&&s.world.gameTick==tick,"disabled native icon cannot reopen during the actual cooldown");
        REQUIRE(M11_GameView_HandleInput(&s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&s.resting,
            "ordinary native REST enters the source mode");
        tick=s.world.gameTick;(void)click(&s,242,100);
        CHECK(s.resting&&s.actingChampionOrdinal==0&&s.world.gameTick==tick,
            "native resting command list does not dispatch action-area left clicks");
        REQUIRE(M11_GameView_HandleInput(&s,M12_MENU_INPUT_ACCEPT)!=M11_GAME_INPUT_IGNORED&&!s.resting,
            "ordinary native Return wakes through its actual source command");
    }
    if(failures!=baseline)goto done;
    printf("PASS original G%d %s native action icon/list/pixels/PASS/pointer gates\n",version,hero);result=0;
done:M11_GameView_Shutdown(&s);return result;
}
int main(int argc,char **argv)
{
    if(argc<3){fprintf(stderr,"FAIL expected original G20/G21 source roots\n");return 1;}
    int result=0;
    for(int version=20;version<=21;version++)for(int hero=0;hero<2;hero++)result|=run(argv[version-19],version,hero);
    return result;
}
