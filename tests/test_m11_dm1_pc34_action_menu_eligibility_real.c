/* Original PC34 IAIDO/Katana F0383 optional action gate, F0387 pixels and
 * F0391 pointer dispatch. Controlled genuine mirror approach, no XP, stats
 * or item records installed. MENU.C:635-671; ACTIDRAW.C F0387:361-377. */
#include "m11_game_view.h"
#include "asset_loader_m11.h"
#include "dm1_v1_action_list_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "dm1_v1_mouse_routes_pc34_compat.h"
#include "firestaff/dm1/v1/box_action_area_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
static unsigned char frame[320*200];
static int failures;
#define CHECK(c,m) do { if (!(c)) { fprintf(stderr,"FAIL %s\n",m); ++failures; } } while(0)
#define REQUIRE(c,m) do { if (!(c)) { fprintf(stderr,"FAIL %s\n",m); goto done; } } while(0)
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
/* Compare actual native output against the selected M653 glyph owner,
 * including trailing spaces. This checks labels painted by the real menu,
 * rather than deriving a visibility assertion from its index getter. */
static int label(const M11_GameViewState *s,int row,const char *name)
{
    DM1_V1_ActionAreaTextOriginPc34 p=dm1_v1_action_menu_row_text_origin_pc34(row);
    DM1_V1_ActionAreaRectPc34 r=dm1_v1_action_menu_row_rect_pc34(row);
    int ink=0;
    for(int i=0;i<12;++i) {
        unsigned char ch=i<(int)strlen(name)?(unsigned char)name[i]:' ';
        for(int y=0;y<6;++y) for(int x=0;x<6;++x) {
            int X=p.x+i*6+x,Y=p.y-4+y;
            if(X<r.x||X>=r.x+r.w||Y<r.y||Y>=r.y+r.h)continue;
            int on=M11_Font_GetPixel(&s->originalFont,ch*8+3+x,y)!=0;
            if(frame[Y*320+X]!=(on?DM1_V1_ACTION_AREA_CYAN_PC34:0))return 0;
            ink+=on;
        }
    }
    return !name[0]||ink>0;
}
/* ACTIDRAW.C F0387:319-355 clears the whole action area before it can
 * admit C010. Test only resident cache metadata: the underlying loader is
 * mutable, although its public Load() result is const. Its non-evicting
 * cache keeps this slot stable until Shutdown; pixels are never changed.
 * Restore both fields before any assertion, early return or next input. */
static int action_area_black(void)
{
    for(int y=77;y<122;y++)for(int x=224;x<320;x++)
        if(frame[y*320+x]!=0)return 0;
    return 1;
}
static int action_menu_material_fixtures(M11_GameViewState *s)
{
    const M11_AssetSlot *cached=M11_AssetLoader_Load(
        &s->assetLoader,DM1_V1_ACTION_AREA_GRAPHIC_ID_PC34);
    unsigned char actions[3]={255,255,255};
    if(!s->assetsAvailable||s->actingChampionOrdinal!=1||
       !M11_GameView_GetActingActionIndices(s,actions)||
       actions[0]!=28||actions[1]!=17||actions[2]!=255||
       !label(s,0,"SLASH")||!label(s,1,"PARRY")||
       !cached||!cached->loaded||!cached->pixels||
       cached->graphicIndex!=DM1_V1_ACTION_AREA_GRAPHIC_ID_PC34||
       cached->width!=87||cached->height!=45||
       M11_AssetLoader_Load(&s->assetLoader,
           DM1_V1_ACTION_AREA_GRAPHIC_ID_PC34)!=cached)return 0;
    M11_AssetSlot *slot=(M11_AssetSlot*)cached;
    const unsigned short width=slot->width,height=slot->height;
    unsigned char *const pixels=slot->pixels;
    int ok=1;
    for(int variant=0;variant<2;variant++) {
        unsigned int tick=s->world.gameTick;
        if(variant==0)slot->height=33; /* Selected crop is not full C010. */
        else slot->width=96; /* Physical clear width is not PC C010. */
        memset(frame,0x7f,sizeof(frame));
        M11_GameView_Draw(s,frame,320,200);
        int black=action_area_black();
        const M11_AssetSlot *after=M11_AssetLoader_Load(
            &s->assetLoader,DM1_V1_ACTION_AREA_GRAPHIC_ID_PC34);
        int resident=after==cached&&slot->loaded&&slot->pixels==pixels&&
            slot->width==(variant==0?width:96)&&
            slot->height==(variant==0?33:height);
        /* Unconditional restoration precedes all checks and redrawing. */
        slot->width=width;slot->height=height;
        M11_GameView_Draw(s,frame,320,200);
        int restored=M11_AssetLoader_Load(&s->assetLoader,
            DM1_V1_ACTION_AREA_GRAPHIC_ID_PC34)==cached&&
            slot->width==width&&slot->height==height&&slot->pixels==pixels;
        int labels=label(s,0,"SLASH")&&label(s,1,"PARRY")&&!label(s,2,"MELEE");
        int no_tick=s->world.gameTick==tick;
        fprintf(stderr,"C010 RAM fixture %s black96x45=%d resident=%d restored=%d labels=%d tick=%u->%u\n",
            variant==0?"crop-height33":"clear-width96",black,resident,restored,labels,tick,s->world.gameTick);
        CHECK(resident,"normal Load/Draw sees the intentionally malformed resident C010 metadata");
        CHECK(black,variant==0?"crop-height C010 leaves the whole action area black without text":
            "clear-width C010 leaves the whole action area black without text");
        CHECK(restored,"C010 dimensions are restored in the same live cache slot");
        CHECK(labels,"restored full C010 paints SLASH/PARRY and still excludes MELEE");
        CHECK(no_tick,"draw-only C010 metadata fixtures spend no game tick");
        if(!resident||!black||!restored||!labels||!no_tick)ok=0;
    }
    return ok;
}
/* ACTIDRAW.C F0385: the result is centred on 277,100 in the action area,
 * M653 in cyan on black. C014 covers the area; F0661 shrinks it to 64x37 or
 * 42x37. The dungeon view shows nothing. */
static int result_text(const M11_GameViewState *s,const char *text)
{
    const int n=(int)strlen(text),left=277-3*n;
    for(int i=0;i<n;++i)for(int y=0;y<5;++y)for(int x=0;x<5;++x) {
        int on=M11_Font_GetPixel(&s->originalFont,(unsigned char)text[i]*8+3+x,y)!=0;
        if(frame[(97+y)*320+left+i*6+x]!=(on?DM1_V1_ACTION_AREA_CYAN_PC34:0))return 0;
    }
    return 1;
}
static int action_result_pictures(M11_GameViewState *s)
{
    static const struct {int result;const char *text;int x,y,w,h;} cases[]={
        {55,"55",233,77,87,45},{30,"30",245,81,64,37},{7,"7",256,81,42,37},
        {-1,"CAN'T REACH",0,0,0,0},{-2,"NEED AMMO",0,0,0,0}};
    static unsigned char idle[320*200];
    const char *dump=getenv("FIRESTAFF_TEST_DUMP_DIR");
    int ok=1;
    M11_GameView_Draw(s,frame,320,200);memcpy(idle,frame,sizeof(idle));
    for(unsigned c=0;c<sizeof(cases)/sizeof(cases[0]);++c) {
        int outside=0,view=0,ink=0;
        s->dm1ActionResultG0513=cases[c].result;
        s->dm1ActionIconsTick=s->world.gameTick+1u;
        M11_GameView_Draw(s,frame,320,200);
        for(int y=0;y<200;++y)for(int x=0;x<320;++x) {
            unsigned char p=frame[y*320+x];
            int area=x>=224&&y>=77&&y<122;
            int inside=x>=cases[c].x&&x<cases[c].x+cases[c].w&&
                y>=cases[c].y&&y<cases[c].y+cases[c].h;
            if(!area)view+=p!=idle[y*320+x];
            else if(inside)ink+=p!=0;
            else if(cases[c].w)outside+=x>=233&&p!=0;
        }
        if(dump) {
            char path[512];FILE *f;
            snprintf(path,sizeof(path),"%s/f0385_%u.pgm",dump,c);
            if((f=fopen(path,"wb"))!=NULL) {
                fprintf(f,"P5\n320 200\n15\n");
                (void)!fwrite(frame,1,sizeof(frame),f);fclose(f);
            }
        }
        fprintf(stderr,"F0385 %d text=%d ink=%d outside=%d elsewhere=%d\n",cases[c].result,
            result_text(s,cases[c].text),ink,outside,view);
        if(!result_text(s,cases[c].text)||outside||view||(cases[c].w&&ink<200))ok=0;
    }
    s->dm1ActionResultG0513=0;s->dm1ActionIconsTick=0;
    M11_GameView_Draw(s,frame,320,200);
    return ok&&memcmp(frame,idle,sizeof(idle))==0;
}
static int run_iaido(const char *archive)
{
    M11_GameViewState s;M11_GameView_Init(&s);int result=1,x,y,w,h;
    REQUIRE(M11_GameView_StartDm1(&s,archive)&&
        strcmp(s.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e")==0,
        "hash-pinned original PC34 startup");
    s.world.party.mapIndex=s.world.partyMapIndex=s.world.newPartyMapIndex=0;
    s.world.party.mapX=10;s.world.party.mapY=4;s.world.party.direction=0;
    REQUIRE(M11_GameView_GetFrontMirrorOrdinal(&s)==14&&click(&s,112,83)&&
        s.candidateMirrorPanelActive&&click(&s,130,115)&&s.world.party.championCount==1&&
        memcmp(s.world.party.champions[0].name,"IAIDO",5)==0,
        "ordinary C127/C040 accepts the original IAIDO and equipment");
    unsigned short katana=s.world.party.champions[0].inventory[CHAMPION_SLOT_HAND_RIGHT];
    REQUIRE(katana!=THING_NONE&&THING_GET_TYPE(katana)==THING_TYPE_WEAPON&&
        s.world.things->weapons[THING_GET_INDEX(katana)].type==13,
        "original IAIDO action hand owns source subtype13 Katana");
    unsigned short levels[44]={0};
    levels[17]=(unsigned short)M11_GameView_GetSkillLevel(&s,0,7);
    levels[25]=(unsigned short)M11_GameView_GetSkillLevel(&s,0,6);
    DM1_V1_ActionSetPc34 set={{28,17,25},{1,5}};
    DM1_V1_ActionListPc34 expected={{255,255,255},{0,0,0}};
    DM1_V1_ActionListBuildInputPc34 input={&set,levels,44,1,1};
    DM1_V1_ActionListBuildReceiptPc34 receipt;
    REQUIRE(levels[17]>=1&&levels[25]<5&&
        dm1_v1_action_list_set_f0383_pc34(&expected,&input,&receipt)&&receipt.actionCount==2&&
        expected.actionIndices[0]==28&&expected.actionIndices[1]==17&&expected.actionIndices[2]==255,
        "actual original IAIDO skills retain SLASH/PARRY and reject MELEE minimum5");
    REQUIRE(M11_GameView_GetV1ActionIconCellZone(0,&x,&y,&w,&h)&&
        click(&s,x+w/2,y+h/2)&&s.actingChampionOrdinal==1,
        "ordinary action-icon pointer opens genuine Katana menu");
    unsigned char actual[3]={255,255,255};
    REQUIRE(M11_GameView_GetActingActionIndices(&s,actual),"actual open action list");
    M11_GameView_Draw(&s,frame,320,200);
    REQUIRE(s.originalFontAvailable&&M11_Font_IsLoaded(&s.originalFont),"selected original M653 font loaded");
    int slash=label(&s,0,"SLASH"),parry=label(&s,1,"PARRY"),rogue=label(&s,2,"MELEE");
    fprintf(stderr,"IAIDO Katana=%04x skill7=%u skill6=%u source=28/17/255 actual=%u/%u/%u pixels SLASH=%d PARRY=%d forbiddenMELEE=%d\n",
        katana,levels[17],levels[25],actual[0],actual[1],actual[2],slash,parry,rogue);
    CHECK(memcmp(actual,expected.actionIndices,3)==0,"F0383 publishes only skill-eligible original Katana actions");
    CHECK(slash&&parry&&!rogue,"real F0387 paints source SLASH/PARRY without unearned MELEE");
    REQUIRE(action_menu_material_fixtures(&s),
        "resident C010 dimension fixtures retain source-owned material admission and recovery");
    REQUIRE(M11_GameView_HandleInput(&s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&s.resting,
        "ordinary REST input enters source resting mode");
    CHECK(s.actingChampionOrdinal==0&&!M11_GameView_GetActingActionIndices(&s,actual),
        "F0390 REST cancels the real menu and its action list");
    REQUIRE(M11_GameView_GetV1ActionIconCellZone(0,&x,&y,&w,&h),"real action icon zone during rest");
    (void)click(&s,x+w/2,y+h/2);
    CHECK(s.actingChampionOrdinal==0&&!M11_GameView_GetActingActionIndices(&s,actual),
        "ordinary action-icon pointer cannot reopen a menu during REST");
    REQUIRE(M11_GameView_HandleInput(&s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&!s.resting&&
        click(&s,x+w/2,y+h/2)&&M11_GameView_GetActingActionIndices(&s,actual),
        "ordinary wake and action-icon pointer build a fresh F0383 menu");
    CHECK(memcmp(actual,expected.actionIndices,3)==0,"fresh post-REST snapshot retains source eligibility");
    unsigned short stamina=s.world.party.champions[0].stamina.current;
    unsigned int tick=s.world.gameTick;
    REQUIRE(M11_GameView_GetV1ActionMenuRowZone(2,&x,&y,&w,&h),"source third-row pointer zone");
    (void)click(&s,x+w/2,y+h/2);
    fprintf(stderr,"forbidden row pointer actor=%u cooldown=%d stamina=%u->%u tick=%u->%u\n",
        s.actingChampionOrdinal,s.actionDisabledTicks[0],stamina,s.world.party.champions[0].stamina.current,tick,s.world.gameTick);
    CHECK(s.actingChampionOrdinal==1&&s.actionDisabledTicks[0]==0&&
        s.world.party.champions[0].stamina.current==stamina&&s.world.gameTick==tick,
        "pointer below two-row source menu cannot execute unearned MELEE or spend time/stamina");
    if(failures)goto done;
    REQUIRE(M11_GameView_GetV1ActionMenuRowZone(1,&x,&y,&w,&h)&&click(&s,x+w/2,y+h/2)&&
        s.actingChampionOrdinal==0&&s.actionDisabledTicks[0]>0,
        "eligible compact menu row1 still dispatches genuine PARRY through normal pointer");
    REQUIRE(action_result_pictures(&s),
        "damage, CAN'T REACH and NEED AMMO are drawn in the action area only");
    puts("PASS original IAIDO Katana action skill gate, real menu pixels and pointer dispatch");result=0;
done:M11_GameView_Shutdown(&s);return result;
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
static int party_owners(const M11_GameViewState *s,unsigned short thing)
{
    int count=0;
    unsigned short hand=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
    if(hand!=THING_NONE&&(hand&0x3fff)==(thing&0x3fff))++count;
    for(int actor=0;actor<s->world.party.championCount;actor++)
        for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++) {
            unsigned short held=s->world.party.champions[actor].inventory[slot];
            if(held!=THING_NONE&&(held&0x3fff)==(thing&0x3fff))++count;
        }
    return count;
}
static int transfer_wand(M11_GameViewState *s,int from,int to,unsigned short wand)
{
    if(!inventory(s,from,1)||!slot_click(s,CHAMPION_SLOT_ACTION_HAND)||
       DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=wand||!inventory(s,to,1)||
       !slot_click(s,CHAMPION_SLOT_ACTION_HAND))return 0;
    unsigned short displaced=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
    if(displaced!=THING_NONE) {
        int stored=0;
        for(int slot=CHAMPION_SLOT_BACKPACK_1;slot<=CHAMPION_SLOT_BACKPACK_17&&!stored;slot++)
            if(s->world.party.champions[to].inventory[slot]==THING_NONE&&slot_click(s,slot)&&
               DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
               s->world.party.champions[to].inventory[slot]==displaced&&party_owners(s,displaced)==1)stored=1;
        if(!stored)return 0;
    }
    return inventory(s,to,0)&&party_owners(s,wand)==1&&s->world.party.champions[to].inventory[CHAMPION_SLOT_ACTION_HAND]==wand&&
        s->world.party.champions[from].inventory[CHAMPION_SLOT_ACTION_HAND]==THING_NONE;
}
static int run_wand(const char *archive)
{
    M11_GameViewState s;M11_GameView_Init(&s);int result=1,ordinal,x,y,w,h,budget=0;
    int baseline=failures;
    struct ChampionState_Compat original;
    REQUIRE(M11_GameView_StartDm1(&s,archive)&&
        strcmp(s.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e")==0,
        "separate unchanged PC34 replay for original Wand");
    REQUIRE(source(&s,"TIGGY",&original,&ordinal)&&click(&s,112,83)&&click(&s,130,115)&&
        s.world.party.championCount==1,"source approach text and ordinary input recruit TIGGY");
    unsigned short wand=s.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND];
    REQUIRE((wand&0x3fff)==0x1407&&THING_GET_TYPE(wand)==THING_TYPE_WEAPON&&
        s.world.things->weapons[THING_GET_INDEX(wand)].type==35&&
        s.world.things->weapons[THING_GET_INDEX(wand)].chargeCount==15,
        "TIGGY owns her genuine source Wand with all fifteen original charges");
    REQUIRE(source(&s,"MOPHUS",&original,&ordinal)&&click(&s,112,83)&&click(&s,130,115)&&
        s.world.party.championCount==2&&memcmp(s.world.party.champions[1].name,"MOPHUS",6)==0&&
        M11_GameView_GetSkillLevel(&s,1,15)>=2&&M11_GameView_GetSkillLevel(&s,1,13)>=3&&
        s.world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==THING_NONE,
        "actual source MOPHUS has sufficient shield/heal skills and a genuinely empty action hand");
    const char *names[2]={"WUUF","ELIJA"};
    for(int actor=2;actor<4;actor++)
        REQUIRE(source(&s,names[actor-2],&original,&ordinal)&&click(&s,112,83)&&click(&s,130,115)&&
            s.world.party.championCount==actor+1&&M11_GameView_GetSkillLevel(&s,actor,15)>=2,
            "source text and real recruitment provide another genuinely qualified priest");
    int available=0;
    for(int actor=1;actor<4;actor++) {
        fprintf(stderr,"source priest %.8s ShieldSkill=%d HealSkill=%d originalMana=%u\n",
            s.world.party.champions[actor].name,M11_GameView_GetSkillLevel(&s,actor,15),
            M11_GameView_GetSkillLevel(&s,actor,13),s.world.party.champions[actor].mana.current);
        available+=s.world.party.champions[actor].mana.current/4;
    }
    REQUIRE(available>=15&&transfer_wand(&s,0,1,wand),
        "original priest mana can fund fifteen legitimate shields with ordinary Wand transfers");
    int caster=1;
    unsigned char *raw=s.world.things->rawThingData[THING_TYPE_WEAPON]+THING_GET_INDEX(wand)*4;
    unsigned char low=raw[3]&0xc3,payload=raw[2];
    for(int remaining=14;remaining>=0;--remaining) {
        while(s.actionDisabledTicks[caster]>0&&budget++<20000)(void)M11_GameView_AdvanceIdleTick(&s);
        if(s.world.party.champions[caster].mana.current<4) {
            REQUIRE(caster<3&&transfer_wand(&s,caster,caster+1,wand),
                "ordinary inventory transfers the same Wand to the next source priest with real mana");
            ++caster;
        }
        REQUIRE(budget<20000&&!s.partyDead&&s.world.party.champions[caster].mana.current>=4&&
            M11_GameView_GetV1ActionIconCellZone(caster,&x,&y,&w,&h)&&click(&s,x+w/2,y+h/2),
            "living source priest opens charged Wand after real cooldown with original mana");
        unsigned char a[3];
        REQUIRE(M11_GameView_GetSkillLevel(&s,caster,15)>=2&&
            s.world.things->weapons[THING_GET_INDEX(wand)].chargeCount==remaining+1&&
            M11_GameView_GetActingActionIndices(&s,a)&&a[0]==37&&a[1]==33&&
            M11_GameView_GetV1ActionMenuRowZone(1,&x,&y,&w,&h),"charged original Wand legitimately exposes SPELLSHIELD");
        unsigned short mana=s.world.party.champions[caster].mana.current;
        REQUIRE(click(&s,x+w/2,y+h/2)&&s.world.party.champions[caster].actionIndex==33&&party_owners(&s,wand)==1&&
            s.world.things->weapons[THING_GET_INDEX(wand)].chargeCount==remaining&&
            ((raw[3]>>2)&15)==remaining&&(raw[3]&0xc3)==low&&raw[2]==payload&&
            s.world.party.champions[caster].mana.current==mana-4,
            "one ordinary successful SPELLSHIELD consumes exactly one original charge and real mana");
    }
    while(s.actionDisabledTicks[caster]>0&&budget++<20000)(void)M11_GameView_AdvanceIdleTick(&s);
    REQUIRE((caster==1||transfer_wand(&s,caster,1,wand))&&budget<20000&&M11_GameView_GetV1ActionIconCellZone(1,&x,&y,&w,&h)&&click(&s,x+w/2,y+h/2),
        "depleted same Wand opens after actual cooldown");
    unsigned char a[3];REQUIRE(M11_GameView_GetActingActionIndices(&s,a),"actual depleted Wand menu");
    M11_GameView_Draw(&s,frame,320,200);
    int heal=label(&s,1,"HEAL"),shield=label(&s,1,"SPELLSHIELD");
    fprintf(stderr,"depleted Wand=%04x raw/decoded=%u/%u MOPHUS skills15/13=%d/%d actual=%u/%u/%u pixels HEALrow1=%d SHIELDrow1=%d ticks=%u idle=%d\n",
        wand,(raw[3]>>2)&15,s.world.things->weapons[THING_GET_INDEX(wand)].chargeCount,
        M11_GameView_GetSkillLevel(&s,1,15),M11_GameView_GetSkillLevel(&s,1,13),a[0],a[1],a[2],heal,shield,s.world.gameTick,budget);
    CHECK(a[0]==37&&a[1]==36&&a[2]==255,"F0383 removes depleted SPELLSHIELD and compacts eligible HEAL into row1");
    CHECK(heal&&!shield,"real F0387 paints compacted HEAL in row1 instead of depleted SPELLSHIELD");
    unsigned short mana=s.world.party.champions[1].mana.current;
    REQUIRE(M11_GameView_GetV1ActionMenuRowZone(1,&x,&y,&w,&h),"actual compacted source row1 pointer zone");
    (void)click(&s,x+w/2,y+h/2);
    CHECK(s.world.party.champions[1].actionIndex==36&&party_owners(&s,wand)==1&&s.world.party.champions[1].mana.current==mana&&
        s.world.things->weapons[THING_GET_INDEX(wand)].chargeCount==0&&((raw[3]>>2)&15)==0&&
        s.world.party.champions[1].hp.current==s.world.party.champions[1].hp.maximum,
        "normal compacted row1 executes actual full-health HEAL without shield mana or charge consumption");
    if(failures>baseline)goto done;
    puts("PASS original TIGGY Wand transfer, fifteen legitimate shields, depleted-menu HEAL compaction and pointer");result=0;
done:M11_GameView_Shutdown(&s);return result;
}
int main(void)
{
    const char *archive=getenv("FIRESTAFF_DM1_PC34_ARCHIVE");struct stat st;
    if(!archive||stat(archive,&st)){puts("SKIP authentic PC34 archive missing");return 77;}
    int a=run_iaido(archive),b=run_wand(archive);return a||b;
}
