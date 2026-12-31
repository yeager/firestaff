/* Original Atari ST1.2 EN selected C560 -> F0383 menu snapshot -> native
 * M653 labels -> ordinary pointer. Controlled authentic IAIDO mirror pose,
 * without item/stat/XP installation. MENU.C F0383:635-671/F0389:716-732. */
#include "m11_game_view.h"
#include "menu_startup_m12.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "dm1_v1_atari_st_graphics_dat.h"
#include "dm1_v1_action_list_pc34_compat.h"
#include "firestaff/dm1/v1/box_action_area_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
static unsigned char frame[320*200];
#define REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"FAIL %s\n",m);goto done;}}while(0)
static int click(M11_GameViewState *s,int x,int y)
{
    M11_GameView_Draw(s,frame,320,200);
    int r=M11_GameView_HandlePointerButton(s,x,y,M11_DM1_MOUSE_MASK_LEFT);
    (void)M11_GameView_HandlePointerButtonRelease(s,x,y,M11_DM1_MOUSE_MASK_LEFT);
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
            /* The high bits hold the palette of the scanline (MAIN.C E015). */
            if((frame[Y*320+X]&15)!=(on?DM1_V1_ACTION_AREA_CYAN_PC34:0))return 0;
            ink+=on;
        }
    }
    return !name[0]||ink>0;
}
static int start(M11_GameViewState *s, const char *archive, const char *version)
{
    M12_StartupMenuState menu;
    M12_StartupMenuInitOptions options = {0};
    options.skipScreenshotGalleryScan = 1;
    M12_StartupMenu_InitWithOptions(&menu, archive, "dm1", &options);
    int v = M12_AssetStatus_FindVersionIndex("dm1", version), ok = 0;
    if (v >= 0 && M12_AssetStatus_GetVersion(&menu.assetStatus, "dm1", v)->matched) {
        menu.selectedIndex = menu.activatedIndex = 0;
        menu.launchRequested = 1;
        menu.gameOptions[0].architectureIndex = M12_ARCH_ATARI_ST;
        menu.gameOptions[0].versionIndex = v;
        menu.gameOptions[0].presentationModeIndex = M12_PRESENTATION_V1_ORIGINAL;
        ok = M11_GameView_OpenSelectedMenuEntry(s, &menu) &&
             strcmp(s->bootAssetMd5, M12_AssetStatus_GetVersionSourceMd5("dm1", v)) == 0;
    }
    M12_StartupMenu_Destroy(&menu);
    return ok;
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
    const char *archive=getenv("FIRESTAFF_DM1_ATARI_ST_ARCHIVE");struct stat st;
    if(!archive||stat(archive,&st)){puts("SKIP authentic ST1.2 EN archive missing");return 77;}
    M11_GameViewState s;M11_GameView_Init(&s);int result=1,ordinal,x,y,w,h;
    struct ChampionState_Compat original;
    REQUIRE(start(&s,archive,"st12-en")&&s.assetLoader.atariStDm1&&
        strcmp(s.bootAssetMd5,"9ce2eaf7a9e78620e3f17594437caffa")==0,
        "M12 admits only the selected original ST1.2 EN graphics owner");
    DM1_V1_AtariStGraphicsDat dat;unsigned char raw[1356],skillMap[44];
    REQUIRE(dm1_v1_atari_st_graphics_open(s.assetLoader.atariStData,s.assetLoader.atariStDataSize,&dat),
        "actual selected Atari graphics buffer owns C560");
    int length=dm1_v1_atari_st_graphics_read(&dat,560,raw,sizeof(raw));
    DM1_V1_ActionSetPc34 set;
    REQUIRE(length==1256&&raw[792]==28&&raw[793]==17&&raw[794]==25&&
        raw[796]==1&&raw[797]==5&&raw[108+17]==7&&raw[108+25]==6&&
        dm1_v1_action_list_read_atari_c560_pc34(raw,length,15,&set,skillMap),
        "native C560 G0489 at672 and G0496 at108 decode genuine Katana set15");
    for(int rows=1;rows<=3;rows++) {
        int offset=16+rows*8;
        int box[4];for(int i=0;i<4;i++)box[i]=(raw[offset+i*2]<<8)|raw[offset+i*2+1];
        fprintf(stderr,"selected native C560 G%04d box offset%d BE=%d,%d,%d,%d\n",502-rows,offset,box[0],box[1],box[2],box[3]);
        REQUIRE(box[0]==224&&box[1]==319&&box[2]==77&&box[3]==85+rows*12,
            "selected native C560 owns its full-width G0499/G0500/G0501 menu boxes");
    }
    REQUIRE(source(&s,"IAIDO",&original,&ordinal)&&click(&s,112,83)&&click(&s,130,115)&&
        s.world.party.championCount==1&&memcmp(s.world.party.champions[0].name,"IAIDO",5)==0,
        "source approach text and ordinary mirror input recruit actual Atari IAIDO");
    unsigned short katana=s.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND];
    REQUIRE(katana!=THING_NONE&&THING_GET_TYPE(katana)==THING_TYPE_WEAPON&&
        s.world.things->weapons[THING_GET_INDEX(katana)].type==13,
        "genuine native IAIDO action hand retains its original Katana");
    unsigned short levels[44];for(int i=0;i<44;i++)levels[i]=M11_GameView_GetSkillLevel(&s,0,skillMap[i]);
    DM1_V1_ActionListPc34 expected={{255,255,255},{0,0,0}};
    DM1_V1_ActionListBuildInputPc34 input={&set,levels,44,
        s.world.things->weapons[THING_GET_INDEX(katana)].chargeCount,1};
    DM1_V1_ActionListBuildReceiptPc34 receipt;
    REQUIRE(levels[17]>=1&&levels[25]<5&&
        dm1_v1_action_list_set_f0383_pc34(&expected,&input,&receipt)&&receipt.actionCount==2&&
        expected.actionIndices[0]==28&&expected.actionIndices[1]==17&&expected.actionIndices[2]==255,
        "actual native skill map and actor levels require two source Katana actions");
    REQUIRE(M11_GameView_GetV1ActionIconCellZone(0,&x,&y,&w,&h)&&click(&s,x+w/2,y+h/2),
        "normal native action-icon pointer builds the actual F0383 snapshot");
    unsigned char actual[3];
    REQUIRE(M11_GameView_GetActingActionIndices(&s,actual)&&memcmp(actual,expected.actionIndices,3)==0,
        "M11 native Set/Get snapshot matches its own C560 owner and source action count");
    M11_GameView_Draw(&s,frame,320,200);
    const M11_AssetSlot *menu=M11_AssetLoader_Load(&s.assetLoader,10);
    fprintf(stderr,"native menu source slot=%u dims=%ux%u font=%d available=%d SLASH=%d PARRY=%d forbiddenMELEE=%d\n",
        menu?menu->loaded:0,menu?menu->width:0,menu?menu->height:0,s.originalFont.graphicIndex,
        s.originalFontAvailable,label(&s,0,"SLASH"),label(&s,1,"PARRY"),label(&s,2,"MELEE"));
    REQUIRE(s.originalFontAvailable&&s.originalFont.graphicIndex==557&&
        label(&s,0,"SLASH")&&label(&s,1,"PARRY")&&!label(&s,2,"MELEE"),
        "actual native M653 paints only source-eligible SLASH and PARRY");
    REQUIRE(M11_GameView_GetV1ActionMenuRowZone(1,&x,&y,&w,&h)&&click(&s,x+w/2,y+h/2)&&
        s.world.party.champions[0].actionIndex==17&&s.actingChampionOrdinal==0,
        "normal native row1 pointer dispatches the same source PARRY snapshot");
    printf("PASS original ST1.2 EN C560 action menu, skills17/25=%u/%u and native labels\n",levels[17],levels[25]);
    result=0;
done:M11_GameView_Shutdown(&s);return result;
}
