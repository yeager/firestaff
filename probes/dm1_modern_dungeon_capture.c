/* Capture a DM1 Modern dungeon view through the game's own presenter.
 *
 * Usage: dm1_modern_dungeon_capture ARCHIVE OUTPUT_DIR WIDTH HEIGHT CASE...
 * CASE is NAME:MAP:X:Y:DIR:LIGHT with DIR 0 north, 1 east, 2 south, 3 west
 * and LIGHT 0..100 as magical light. WIDTHxHEIGHT is the display size.
 * NAME starting with "cpu" uses the CPU renderer, "base" the shared stone
 * maps without carving and "orig" the Original presentation. A name
 * starting with "half" shows the door ahead half open. "prints" anywhere in
 * the name shows footprints ahead.
 *
 * "glideL", "glideR" turn the party left or right, "glideF", "glideB",
 * "glideW" and "glideE" move it ahead, back, left or right, to the place of
 * the case. A number after the letter is the time in milliseconds, 0 to 180,
 * as in "glideR90". "tick" only runs the clock that the glide needs.
 *
 * "pack60" opens the first champion's page, filled with objects whose icons
 * are 60 and up.
 *
 * This places the party. It proves neither movement nor reachability.
 * Outputs contain derived game imagery. Keep them outside Git. */
#include "asset_find_by_hash.h"
#include "dm1_modern_backend_registry.h"
#include "dm1_modern_gl_adapter.h"
#include "dm1_v1_c15_layout_pc34_compat.h"
#include "m11_dm1_modern_progressive.h"
#include "m11_dm1_modern_glide.h"
#include "m11_game_view.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "main_loop_m11.h"
#include "render_sdl_m11.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Dm1ModernGlAdapter center,side;

static int render(void *user,const Dm1ModernScene *scene,const Dm1ModernCamera *camera,
                  uint64_t revision,Dm1ModernFrame *frame)
{
    Dm1ModernGlAdapter *adapter=user;
    int w,h;
    M11_Render_GetWindowAndDrawableSize(&w,&h,&adapter->drawableWidth,&adapter->drawableHeight);
    return dm1_modern_gl_adapter_render(adapter,scene,camera,revision,frame);
}

static int present(void *user,const Dm1ModernScene *scene,const Dm1ModernCamera *camera,
                   uint8_t *rgba,int stride,float exposure,const Dm1ModernPostFx *post,
                   float history,int cut)
{
    return dm1_modern_gl_adapter_present(user,scene,camera,rgba,stride,exposure,post,history,cut);
}

static void backends(int enabled)
{
    dm1_modern_backend_register(enabled?render:NULL,enabled?&center:NULL);
    dm1_modern_backend_register_materials(enabled?render:NULL,enabled?&center:NULL);
    dm1_modern_backend_register_present_only(enabled?render:NULL,enabled?&center:NULL);
    dm1_modern_backend_register_present(enabled?present:NULL,enabled?&center:NULL);
    dm1_modern_backend_register_lateral(enabled?dm1_modern_gl_adapter_lateral_hdr:NULL,
                                        enabled?&side:NULL);
}

static int start_edition(M11_GameViewState *view,const char *archive,const char *md5)
{
    static char graphics[ASSET_PATH_MAX];
    M11_GameLaunchSpec spec;
    if(!asset_find_by_md5(archive,md5,graphics,(int)sizeof(graphics),8))return 0;
    memset(&spec,0,sizeof(spec));
    spec.title="DUNGEON MASTER";
    spec.gameId=spec.sourceId="dm1";
    spec.dataDir=archive;
    spec.rendererBackend=M12_RENDERER_BACKEND_AUTO;
    spec.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;
    spec.presentationMode=M12_PRESENTATION_V22_MODERN;
    spec.verifiedAssetMd5=md5;
    spec.verifiedAssetPath=graphics;
    return M11_GameView_Start(view,&spec);
}

int main(int argc,char **argv)
{
    static M11_GameViewState view;
    uint8_t palette[256][3];
    int width,height,failed=0;
    if(argc<6){
        fprintf(stderr,"Usage: %s ARCHIVE OUTPUT_DIR WIDTH HEIGHT NAME:MAP:X:Y:DIR:LIGHT...\n",argv[0]);
        return 2;
    }
    width=atoi(argv[3]);height=atoi(argv[4]);
    M11_GameView_Init(&view);
    /* A clock in milliseconds shows moving things at that time. */
    const char *clock=getenv("FIRESTAFF_CAPTURE_CLOCK_MS");
    if(clock)M11_Dm1ModernSetMotionClock(strtoull(clock,NULL,10));
    /* FIRESTAFF_TEST_DM1_GRAPHICS_MD5 picks an edition other than PC 3.4. */
    const char *md5=getenv("FIRESTAFF_TEST_DM1_GRAPHICS_MD5");
    if(!(md5?start_edition(&view,argv[1],md5):M11_GameView_StartDm1(&view,argv[1]))){
        fprintf(stderr,"Original media rejected\n");return 1;
    }
    if(M11_Render_Init(width,height,M11_SCALE_FIT)!=M11_RENDER_OK)return 1;
    if(width*9>=height*21)(void)M11_Render_SetDisplayAspectMode(M11_DISPLAY_ASPECT_32_9);
    view.presentationMode=M12_PRESENTATION_V22_MODERN;
    view.presentationWidth=1280;view.presentationHeight=800;
    for(int i=5;i<argc;i++){
        char name[64],path[1024];
        int map,x,y,dir,light;
        /* "groups" lists the placed creatures and how many squares are free
         * ahead of them to the north, east, south and west. */
        if(!strcmp(argv[i],"groups")){
            static const int gx[4]={0,1,0,-1},gy[4]={-1,0,1,0};
            for(int m=0;m<view.world.dungeon->header.mapCount;m++){
                const struct DungeonMapDesc_Compat *desc=&view.world.dungeon->maps[m];
                const unsigned char *squares=view.world.dungeon->tiles[m].squareData;
                for(int gxy=0;gxy<desc->width*desc->height;gxy++){
                    const int cx=gxy/desc->height,cy=gxy%desc->height;
                    unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(
                        view.world.dungeon,view.world.things,m,cx,cy);
                    for(;thing!=THING_ENDOFLIST && thing!=THING_NONE;
                        thing=F0512_DUNGEON_GetThingNext_Compat(view.world.things,thing)){
                        if(THING_GET_TYPE(thing)!=THING_TYPE_GROUP)continue;
                        const struct DungeonGroup_Compat *g=&view.world.things->groups[THING_GET_INDEX(thing)];
                        printf("group type %d count %d at %d:%d:%d free",g->creatureType,g->count+1,m,cx,cy);
                        for(int d=0;d<4;d++){
                            int n=0;
                            for(int px=cx+gx[d],py=cy+gy[d];n<4 && px>=0 && py>=0 && px<desc->width &&
                                py<desc->height && squares[px*desc->height+py]>>5==1;px+=gx[d],py+=gy[d])n++;
                            printf(" %d",n);
                        }
                        printf("\n");
                    }
                }
            }
            continue;
        }
        if(sscanf(argv[i],"%63[^:]:%d:%d:%d:%d:%d",name,&map,&x,&y,&dir,&light)!=6 ||
           map<0 || map>=view.world.dungeon->header.mapCount){
            fprintf(stderr,"Bad case %s\n",argv[i]);failed=1;continue;
        }
        /* "face0" to "face3" turns every creature north, east, south or west. */
        const char *face=strstr(name,"face");
        if(face && face[4]>='0' && face[4]<='3')
            for(int g=0;g<view.world.things->groupCount;g++){
                unsigned char *raw=view.world.things->rawThingData[THING_TYPE_GROUP];
                view.world.things->groups[g].direction=(unsigned char)(face[4]-'0');
                if(raw)raw[g*16+15]=(unsigned char)((raw[g*16+15]&~3u)|(unsigned)(face[4]-'0'));
            }
        /* "kind25" turns every Lord Chaos into Lord Order, "kind26" into the
         * Grey Lord, as the final fusion does. */
        const char *kind=strstr(name,"kind");
        if(kind && kind[4]=='2' && kind[5]>='3' && kind[5]<='6')
            for(int g=0;g<view.world.things->groupCount;g++){
                unsigned char *raw=view.world.things->rawThingData[THING_TYPE_GROUP],type=(unsigned char)(kind[5]-'0'+20);
                if(view.world.things->groups[g].creatureType<23 || view.world.things->groups[g].creatureType==24)continue;
                view.world.things->groups[g].creatureType=type;
                if(raw)raw[g*16+4]=type;
            }
        /* "live" activates the groups of the map, as F0003 does on arrival. */
        if(strstr(name,"live")){
            (void)F0196_DM1_GROUP_InitializeActiveGroups_Compat(&view.world);
            view.world.partyMapIndex=map;
        }
        view.world.party.mapIndex=view.world.newPartyMapIndex=map;
        view.world.party.mapX=x;view.world.party.mapY=y;view.world.party.direction=dir&3;
        view.world.magic.magicalLightAmount=light;
        if(strstr(name,"live") && F0195_DM1_GROUP_AddAllActiveGroups_Compat(&view.world)<0)
            fprintf(stderr,"%s: groups not active\n",name);
        if(!strncmp(name,"half",4)){
            /* A door in motion straight ahead, one or two squares away. */
            static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
            for(int step=1;step<=2;step++){
                int px=x+dx[dir&3]*step,py=y+dy[dir&3]*step;
                const struct DungeonMapDesc_Compat *m=&view.world.dungeon->maps[map];
                if(px<0||py<0||px>=m->width||py>=m->height)break;
                unsigned char *square=&view.world.dungeon->tiles[map].squareData[px*m->height+py];
                if(*square>>5==4){*square=(unsigned char)((*square&~7u)|2u);break;}
            }
        }
        if(!strncmp(name,"door",4) && name[4]>='0' && name[4]<='5'){
            /* "door2" puts every door of the map in state 2. */
            const struct DungeonMapDesc_Compat *m=&view.world.dungeon->maps[map];
            unsigned char *squares=view.world.dungeon->tiles[map].squareData;
            for(int n=0;n<m->width*m->height;n++)
                if(squares[n]>>5==4)squares[n]=(unsigned char)((squares[n]&~7u)|(unsigned)(name[4]-'0'));
        }
        /* "bare" turns the square ahead into plain floor. */
        if(strstr(name,"bare")){
            const struct DungeonMapDesc_Compat *m=&view.world.dungeon->maps[map];
            const int px=x+(dir==1)-(dir==3),py=y+(dir==2)-(dir==0);
            if(px>=0 && py>=0 && px<m->width && py<m->height){
                uint8_t *square=&view.world.dungeon->tiles[map].squareData[px*m->height+py];
                *square=(uint8_t)((*square&0x10)|0x20);
            }
        }
        /* "eye" looks through the wall ahead with the Thieves Eye. */
        view.world.lifecycle.status.thievesEyeCount=
            view.world.magic.event73CountThievesEye=strstr(name,"eye")?1:0;
        /* "prints" lets the party have walked over the open squares ahead,
         * as the magic footprints show them (DUNGEON.C F0172:2716). */
        view.championScents.count=0;
        view.world.magic.firstScentIndex=view.world.magic.lastScentIndex=0;
        if(strstr(name,"prints")){
            static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
            const struct DungeonMapDesc_Compat *m=&view.world.dungeon->maps[map];
            DM1_V1_NeedsScentListPc34Compat *scents=&view.championScents;
            for(int n=0;n<5*13;n++){
                const int f=n/13,lane=n%13-6;
                const int px=x+dx[dir&3]*f-dy[dir&3]*lane,py=y+dy[dir&3]*f+dx[dir&3]*lane;
                if(px<0 || py<0 || px>=m->width || py>=m->height || (f==0 && lane>-2 && lane<2) ||
                   view.world.dungeon->tiles[map].squareData[px*m->height+py]>>5==0 ||
                   scents->count>=DM1_V1_NEEDS_SCENT_CAPACITY)continue;
                scents->entries[scents->count++]=(DM1_V1_NeedsScentPc34Compat){
                    (uint16_t)px,(uint16_t)py,(uint16_t)map,40};
            }
            view.world.magic.scentCount=scents->count;
            view.world.magic.lastScentIndex=scents->count;
        }
        /* "item5_27+10_2" puts the first things of those types and subtypes on
         * the floor one square ahead: front left, front right, then the back.
         * A digit before "item" is another distance, and w or e the squares
         * to the left or right, as in "w2item5_27". */
        static struct { unsigned short thing; int map,x,y; } laid[4];
        static int laidCount;
        /* The things of the last case go away again. */
        while(laidCount>0){
            laidCount--;
            (void)F0515_DUNGEON_UnlinkThingFromList_Compat(view.world.dungeon,view.world.things,
                laid[laidCount].thing,0,laid[laidCount].map,laid[laidCount].x,laid[laidCount].y);
        }
        for(const char *at=strstr(name,"item");at;){
            static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0},cells[4]={0,1,3,2};
            const struct DungeonThings_Compat *t=view.world.things;
            int type,subtype,length,place=0,ahead=1,lane=0;
            for(const char *c=name;c<at;c++){
                if(*c>='0' && *c<='3')ahead=*c-'0';
                lane+=(*c=='e')-(*c=='w');
            }
            at+=4;
            while(place<4 && sscanf(at,"%d_%d%n",&type,&subtype,&length)==2){
                const int many=type==THING_TYPE_WEAPON?t->weaponCount:type==THING_TYPE_ARMOUR?t->armourCount:
                    type==THING_TYPE_SCROLL?t->scrollCount:type==THING_TYPE_POTION?t->potionCount:
                    type==THING_TYPE_CONTAINER?t->containerCount:type==THING_TYPE_JUNK?t->junkCount:0;
                int n=0;
                for(;n<many;n++)
                    if(dm1_v1_dungeon_get_object_subtype_pc34(t,(unsigned short)(type<<10|n))==subtype)break;
                const unsigned short thing=(unsigned short)(((cells[place]+dir)&3)<<14|type<<10|n);
                const int ix=x+dx[dir&3]*ahead-dy[dir&3]*lane,iy=y+dy[dir&3]*ahead+dx[dir&3]*lane;
                if(n==many || !F0514_DUNGEON_LinkThingToList_Compat(view.world.dungeon,view.world.things,
                       thing,THING_ENDOFLIST,map,ix,iy))
                    fprintf(stderr,"%s: no item %d_%d\n",name,type,subtype);
                else{
                    laid[laidCount].thing=thing;laid[laidCount].map=map;
                    laid[laidCount].x=ix;laid[laidCount++].y=iy;
                }
                place++;at+=length;
                if(*at!='+')break;
                at++;
            }
            break;
        }
        /* "spell80" flies a projectile and "burst00" shows an explosion of
         * that hexadecimal type, one square ahead. A final digit after "_"
         * gives another distance, as in "spell80_2". */
        {
            static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
            const char *spell=strstr(name,"spell"),*burst=strstr(name,"burst");
            const char *far=(spell||burst)?strrchr(name,'_'):NULL;
            int ahead=far && far[1]>='0' && far[1]<='3' && !far[2]?far[1]-'0':1,slot;
            struct TimelineEvent_Compat event;
            memset(&view.world.projectiles,0,sizeof(view.world.projectiles));
            memset(&view.world.explosions,0,sizeof(view.world.explosions));
            if(spell && spell[5] && spell[6]){
                /* Letters after the type: r right half of the square, w and e
                 * the lanes beside the party (ww two lanes away), o opens the squares for it. */
                const char hex[3]={spell[5],spell[6],0},*how=spell+7;
                int lane=0,right=strchr(how,'r')!=NULL;
                for(const char *c=how;*c;c++)lane+=(*c=='e')-(*c=='w');
                const struct DungeonMapDesc_Compat *m=&view.world.dungeon->maps[map];
                struct ProjectileCreateInput_Compat in={0};
                for(int f=1;strchr(how,'o') && f<=ahead;f++)for(int side=lane<0?lane:0;side<=(lane>0?lane:0);side++){
                    int px=x+dx[dir&3]*f-dy[dir&3]*side,py=y+dy[dir&3]*f+dx[dir&3]*side;
                    if(px>=0 && py>=0 && px<m->width && py<m->height)
                        view.world.dungeon->tiles[map].squareData[px*m->height+py]=0x20;
                }
                in.category=PROJECTILE_CATEGORY_MAGICAL;
                in.subtype=(int)strtol(hex,NULL,16)&255;
                in.ownerKind=PROJECTILE_OWNER_CHAMPION;
                in.mapIndex=map;in.mapX=x+dx[dir&3]*ahead-dy[dir&3]*lane;
                in.mapY=y+dy[dir&3]*ahead+dx[dir&3]*lane;
                /* The third square shows only its front cells. */
                in.cell=(dir+(ahead==3?(right?2:3):right))&3;in.direction=dir&3;
                in.kineticEnergy=200;in.attack=100;in.stepEnergy=5;
                in.associatedThing=0xFF00|in.subtype;
                if(!F0212_ORCH_CreateSourceProjectile_Compat(&view.world,&in,&slot))
                    fprintf(stderr,"%s: no projectile\n",name);
            }
            /* "throw0006_1" throws the thing with that hexadecimal value; an l
             * or r at the end puts it one square to the left or right. */
            const char *thrown=strstr(name,"throw");
            if(thrown){
                int thing=(int)strtol(thrown+5,NULL,16)&0xFFFF;
                /* "throww27" takes the first weapon of that kind instead. */
                if(thrown[5]=='w')for(int n=0;n<view.world.things->weaponCount;n++)
                    if(view.world.things->weapons[n].type==atoi(thrown+6)){
                        thing=THING_TYPE_WEAPON<<10|n;break;
                    }
                const char *mark=strrchr(thrown,'_');
                struct ProjectileCreateInput_Compat in={0};
                ahead=mark && mark[1]>='0' && mark[1]<='3'?mark[1]-'0':1;
                in.category=PROJECTILE_CATEGORY_KINETIC;
                in.subtype=PROJECTILE_SUBTYPE_KINETIC_ARROW;
                in.ownerKind=PROJECTILE_OWNER_CHAMPION;
                const int lane=mark && mark[1]?(mark[2]=='r')-(mark[2]=='l'):0;
                in.mapIndex=map;
                in.mapX=x+dx[dir&3]*ahead+dx[(dir+1)&3]*lane;
                in.mapY=y+dy[dir&3]*ahead+dy[(dir+1)&3]*lane;
                in.cell=(dir+(ahead==3?3:0))&3;in.direction=dir&3;
                /* "right", "towards" and "left" turn its course, "aside" its cell. */
                if(strstr(name,"right"))in.direction=(dir+1)&3;
                if(strstr(name,"towards"))in.direction=(dir+2)&3;
                if(strstr(name,"left"))in.direction=(dir+3)&3;
                if(strstr(name,"aside"))in.cell=(in.cell+1)&3;
                in.kineticEnergy=100;in.attack=50;in.stepEnergy=5;
                in.associatedThing=thing;
                if(!F0212_ORCH_CreateSourceProjectile_Compat(&view.world,&in,&slot))
                    fprintf(stderr,"%s: no projectile\n",name);
            }
            if(burst){
                struct ExplosionCreateInput_Compat in={0};
                const char hex[3]={burst[5],burst[5]?burst[6]:0,0};
                in.explosionType=(int)strtol(hex,NULL,16)&127;
                in.attack=200;in.centered=1;in.cell=255;
                /* A rebirth (64 and 65) lies in the alcove that faces the party. */
                if(in.explosionType>=100){in.centered=0;in.cell=(dir+2)&3;}
                int lane=0;
                for(const char *c=burst+7;*c;c++)lane+=(*c=='e')-(*c=='w');
                /* An o after the type opens the squares on the way to it. */
                const struct DungeonMapDesc_Compat *m=&view.world.dungeon->maps[map];
                for(int f=0;strchr(burst+7,'o') && f<=ahead;f++)
                    for(int side=lane<0?lane:0;side<=(lane>0?lane:0);side++){
                        int px=x+dx[dir&3]*f-dy[dir&3]*side,py=y+dy[dir&3]*f+dx[dir&3]*side;
                        if(px>=0 && py>=0 && px<m->width && py<m->height)
                            view.world.dungeon->tiles[map].squareData[px*m->height+py]=0x20;
                    }
                /* An l or r after the type puts it in that half of the square. */
                if(strchr(burst+7,'l') || strchr(burst+7,'r')){
                    in.centered=0;in.cell=(dir+(strchr(burst+7,'r')!=NULL))&3;
                }
                in.mapIndex=map;in.mapX=x+dx[dir&3]*ahead-dy[dir&3]*lane;
                in.mapY=y+dy[dir&3]*ahead+dx[dir&3]*lane;
                /* A fluxcage (32) is drawn from its record on the square. */
                if(in.explosionType==C050_EXPLOSION_FLUXCAGE){
                    DM1_C15PoolReservationPc34 cage;
                    in.attack=0;in.centered=0;in.cell=0;
                    if(!dm1_v1_c15_pool_reserve_pc34(view.world.things,&cage) ||
                       !dm1_v1_c15_pool_initialize_and_link_pc34(&cage,view.world.dungeon,
                           C050_EXPLOSION_FLUXCAGE,0,0,0,map,in.mapX,in.mapY))
                        fprintf(stderr,"%s: no fluxcage\n",name);
                }
                (void)F0821_EXPLOSION_Create_Compat(&in,&view.world.explosions,&slot,&event);
            }
        }
        /* "pack60" fills the first champion's thirty places with objects whose
         * icons are 60 and up, and opens the champion's page. */
        const char *pack=strstr(name,"pack");
        view.inventoryPanelActive=0;
        if(pack && view.world.party.championCount<1)
            (void)M11_GameView_RecruitChampionByMirrorOrdinal(&view,1);
        if(pack && view.world.party.championCount>0){
            const struct DungeonThings_Compat *t=view.world.things;
            const int kinds[6][2]={{THING_TYPE_WEAPON,t->weaponCount},{THING_TYPE_ARMOUR,t->armourCount},
                {THING_TYPE_SCROLL,t->scrollCount},{THING_TYPE_POTION,t->potionCount},
                {THING_TYPE_CONTAINER,t->containerCount},{THING_TYPE_JUNK,t->junkCount}};
            int icon=atoi(pack+4),slot=0;
            for(;slot<CHAMPION_SLOT_COUNT;slot++)view.world.party.champions[0].inventory[slot]=THING_NONE;
            for(slot=0;slot<CHAMPION_SLOT_COUNT && icon<200;icon++)
                for(int k=0,found=0;k<6&&!found;k++)for(int n=0;n<kinds[k][1]&&!found;n++){
                    unsigned short thing=(unsigned short)(kinds[k][0]<<10|n);
                    if(dm1_v1_dungeon_get_object_icon_index_pc34(t,thing,dir&3)!=icon)continue;
                    view.world.party.champions[0].inventory[slot++]=thing;
                    found=1;
                }
            view.inventoryPanelActive=1;
        }
        view.presentationMode=strncmp(name,"orig",4)?M12_PRESENTATION_V22_MODERN:
                                                    M12_PRESENTATION_V1_ORIGINAL;
        SDL_setenv_unsafe("FIRESTAFF_DM1_MODERN_STONE",strncmp(name,"base",4)?"1":"0",1);
        backends(strncmp(name,"cpu",3)!=0 && strncmp(name,"orig",4)!=0);
        if(!dm1_viewport_3d_build_pc34_indexed_palette_for_map(
               M11_GameView_GetDungeonPaletteIndex(&view),
               &view.world.dungeon->maps[map],palette) ||
           M11_Render_SetIndexedPaletteRgb6(palette)!=M11_RENDER_OK)return 1;
        Uint64 start=0;
        int shown=0;
        /* Draw the square before, step, and stop the clock on the way. */
        const char *glide=strstr(name,"glide");
        const int frames=strncmp(name,"cpu",3)?10:1;
        int late=0;
        M11_Dm1ModernGlide_SetClock(0);
        M11_Dm1ModernGlide_Stop();
        if(glide && glide[5]){
            static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
            const int right=(dir+1)&3,f=(glide[5]=='F')-(glide[5]=='B'),s=(glide[5]=='E')-(glide[5]=='W');
            late=atoi(glide+6);
            view.world.party.direction=(dir+(glide[5]=='L')-(glide[5]=='R'))&3;
            view.world.party.mapX=x-dx[dir&3]*f-dx[right]*s;
            view.world.party.mapY=y-dy[dir&3]*f-dy[right]*s;
            for(int frame=0;frame<frames;frame++){
                M11_Dm1ModernGlide_SetClock(1000);
                M11_GameView_Draw(&view,M11_Render_GetFramebuffer(),320,200);
                (void)M11_MainLoop_TestPresentDm1ModernGameFrame(&view,160,100);
            }
            view.world.party.mapX=x;view.world.party.mapY=y;view.world.party.direction=dir&3;
        }
        /* Several frames settle temporal history and focus. */
        for(int frame=0;frame<(glide?1:frames);frame++){
            if(frame==1)start=SDL_GetTicksNS();
            /* "tick" runs the clock, as in the game. */
            if(strstr(name,"tick"))M11_Dm1ModernGlide_SetClock(1000);
            M11_GameView_Draw(&view,M11_Render_GetFramebuffer(),320,200);
            if(!strncmp(name,"orig",4))shown=M11_Render_Present()==M11_RENDER_OK;
            else shown=M11_MainLoop_TestPresentDm1ModernGameFrame(&view,160,100);
        }
        if(glide){
            const Uint64 began=SDL_GetTicksNS();
            if(!M11_Dm1ModernGlide_TestAt(late)){
                fprintf(stderr,"%s: no glide\n",name);failed=1;
            }
            printf("%s: %.1f ms\n",name,(SDL_GetTicksNS()-began)*1e-6);
            start=0;
        }
        SDL_Surface *shot=SDL_RenderReadPixels(M11_Render_GetRenderer(),NULL);
        snprintf(path,sizeof(path),"%s/%s.png",argv[2],name);
        if(!shown || !shot || !SDL_SavePNG(shot,path)){
            fprintf(stderr,"%s: presented=%d %s\n",name,shown,SDL_GetError());failed=1;
        }else printf("%s: light=%d %dx%d %.1f ms/frame\n",name,M11_GameView_GetLightLevel(&view),
                     shot->w,shot->h,start?(SDL_GetTicksNS()-start)/9e6:0.0);
        SDL_DestroySurface(shot);
    }
    backends(0);
    dm1_modern_gl_adapter_destroy(&center);
    dm1_modern_gl_adapter_destroy(&side);
    M11_Render_Shutdown();
    M11_GameView_Shutdown(&view);
    return failed;
}
