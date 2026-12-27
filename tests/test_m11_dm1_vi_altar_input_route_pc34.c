/* Authentic PC34 HoC recruitment -> Vi altar input roundtrip.
 *
 * ReDMCSB CLIKVIEW.C:F0374:179-186 schedules C13 after the live alcove hit
 * zone (131-135, 474-479); TIMELINE.C:F0255:1665-1699 owns phases 2/1/0.
 * DUNGEON.C:F0149:1330-1347 classifies alcove ornaments and F0174:2742-2762
 * binds current-map ornament arrays. REVIVE.C:F0283:915-937 owns rebirth health.
 * This test does not alter map bytes.
 * The one controlled fixture is setting a recruited champion's health to
 * zero before the production F0319 death probe. */
#include "m11_game_view.h"
#include "asset_status_m12.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "memory_movement_pc34_compat.h"
#include "memory_champion_state_pc34_compat.h"
#include "dm1_v1_resurrection_pc34_compat.h"
#include "dm1_v1_mouse_routes_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 320
#define H 200
#define CHECK(c, m) do { if (!(c)) { fprintf(stderr, "FAIL: %s\n", (m)); ++failures; } } while (0)

typedef struct Pose { int x,y,d,ordinal,sensor; } Pose;
static int failures;

static int dx(int d) { return (d & 3) == 1 ? 1 : (d & 3) == 3 ? -1 : 0; }
static int dy(int d) { return (d & 3) == 2 ? 1 : (d & 3) == 0 ? -1 : 0; }

static int element(const M11_GameViewState* s, int x, int y) {
    const struct DungeonMapDesc_Compat* m;
    if (!s || !s->world.dungeon || !s->world.dungeon->tiles) return -1;
    m = &s->world.dungeon->maps[0];
    if (x < 0 || y < 0 || x >= m->width || y >= m->height) return -1;
    return (s->world.dungeon->tiles[0].squareData[x * m->height + y] &
            DUNGEON_SQUARE_MASK_TYPE) >> 5;
}

/* A closed original door is a graph edge that F0702 correctly blocks until
 * its ordinary front-door button is clicked. Plan through such an edge, then
 * use M11 pointer input to open it before replaying the movement command. */
static int open_door_for_move(M11_GameViewState* s, int move,
                              unsigned char* fb) {
    static const M12_MenuInput turns[2]={M12_MENU_INPUT_TURN_RIGHT,
                                         M12_MENU_INPUT_TURN_LEFT};
    struct PartyState_Compat p=s->world.party;
    struct MovementResult_Compat r;
    int ddx,ddy,doorDir,originalDir,guard;
    if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&p,move,&r)||
       r.resultCode!=MOVE_BLOCKED_DOOR)return 1;
    F0701_MOVEMENT_GetStepDelta_Compat(p.direction,move,&ddx,&ddy);
    if(element(s,p.mapX+ddx,p.mapY+ddy)!=DUNGEON_ELEMENT_DOOR)return 0;
    doorDir=(p.direction+(move==MOVE_RIGHT?1:move==MOVE_BACKWARD?2:
                           move==MOVE_LEFT?3:0))&3;
    originalDir=p.direction;
    for(guard=0;s->world.party.direction!=doorDir&&guard<4;++guard){
        (void)M11_GameView_HandleInput(s,turns[0]);
        for(int tick=0;tick<5;++tick)(void)M11_GameView_AdvanceIdleTick(s);
    }
    if(s->world.party.direction!=doorDir)return 0;
    M11_GameView_Draw(s,fb,W,H);
    if(M11_GameView_HandlePointer(s,167,81,1)==M11_GAME_INPUT_IGNORED){
        fprintf(stderr,"closed door click ignored at (%d,%d), raw=%02x\n",
                p.mapX+ddx,p.mapY+ddy,
                s->world.dungeon->tiles[0].squareData[(p.mapX+ddx)*
                    s->world.dungeon->maps[0].height+p.mapY+ddy]);
        return 0;
    }
    for(int tick=0;tick<30;++tick)(void)M11_GameView_AdvanceIdleTick(s);
    for(guard=0;s->world.party.direction!=originalDir&&guard<4;++guard){
        (void)M11_GameView_HandleInput(s,turns[0]);
        for(int tick=0;tick<5;++tick)(void)M11_GameView_AdvanceIdleTick(s);
    }
    return s->world.party.direction==originalDir;
}

static int find_mirrors(const M11_GameViewState* s, Pose out[2]) {
    int x,y,n=0;
    const struct DungeonMapDesc_Compat* m = &s->world.dungeon->maps[0];
    for (y=0; y<m->height; ++y) for (x=0; x<m->width; ++x) {
        unsigned short t;
        int guard=0;
        if (element(s,x,y) != DUNGEON_ELEMENT_WALL) continue;
        t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,0,x,y);
        while (t != THING_NONE && t != THING_ENDOFLIST && guard++ < 64) {
            if (THING_GET_TYPE(t)==THING_TYPE_SENSOR) {
                int si=(int)THING_GET_INDEX(t);
                int d=((int)THING_GET_CELL(t)+2)&3;
                int px=x-dx(d), py=y-dy(d);
                if (si>=0 && si<s->world.things->sensorCount &&
                    s->world.things->sensors[si].sensorType==DM1_SENSOR_WALL_CHAMPION_PORTRAIT &&
                    element(s,px,py)==DUNGEON_ELEMENT_CORRIDOR) {
                    if (n && out[0].ordinal==(int)s->world.things->sensors[si].sensorData) goto next;
                    out[n].x=px; out[n].y=py; out[n].d=d;
                    out[n].ordinal=(int)s->world.things->sensors[si].sensorData;
                    out[n].sensor=si;
                    if (++n==2) return 1;
                }
            }
next:       t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t);
        }
    }
    return 0;
}

/* F0702 discovers the route from the current real map pose; replay goes
 * through M11 input and idle ticks, so the route cannot teleport the party. */
static int walk_to(M11_GameViewState* s, int tx, int ty, int td,
                   unsigned char* fb) {
    enum { N=32*32*4 };
    static const int moves[6]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT,MOVE_TURN_RIGHT,MOVE_TURN_LEFT};
    static const M12_MenuInput input[6]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT,M12_MENU_INPUT_TURN_RIGHT,M12_MENU_INPUT_TURN_LEFT};
    int q[N],prev[N],via[N],route[N],head=0,tail=0,goal=-1,count=0,node,i;
    const struct DungeonMapDesc_Compat* m=&s->world.dungeon->maps[0];
    int width=m->width,height=m->height;
#define ID(x,y,d) ((((y)*width+(x))<<2)|((d)&3))
    if(width>32||height>32||s->world.party.mapIndex!=0) return -1;
    for(i=0;i<N;++i) prev[i]=-2;
    node=ID(s->world.party.mapX,s->world.party.mapY,s->world.party.direction);
    prev[node]=-1; q[tail++]=node;
    while(head<tail) {
        struct PartyState_Compat p=s->world.party;
        int x,y,d,k;
        node=q[head++]; d=node&3; x=(node>>2)%width; y=(node>>2)/width;
        if(x==tx&&y==ty&&d==td){goal=node;break;}
        p.mapIndex=0;p.mapX=x;p.mapY=y;p.direction=d;
        for(k=0;k<6;++k){struct MovementResult_Compat r;int nn;
            if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&p,moves[k],&r)){
                int ddx,ddy;
                if(r.resultCode!=MOVE_BLOCKED_DOOR)continue;
                F0701_MOVEMENT_GetStepDelta_Compat(d,moves[k],&ddx,&ddy);
                r.newMapX=x+ddx;r.newMapY=y+ddy;r.newDirection=d;
            }
            if(r.newMapIndex!=0||r.newMapX<0||r.newMapY<0||r.newMapX>=width||r.newMapY>=height)continue;
            nn=ID(r.newMapX,r.newMapY,r.newDirection);if(prev[nn]!=-2)continue;
            prev[nn]=node;via[nn]=k;q[tail++]=nn;
        }
    }
    if(goal<0){
        int y;
        fprintf(stderr,"BFS no-route: start=(%d,%d,d%d) target=(%d,%d,d%d); map0 raw x4:",
                s->world.party.mapX,s->world.party.mapY,s->world.party.direction,tx,ty,td);
        for(y=15;y<=18&&y<height;++y)fprintf(stderr," y%d=%02x",y,
            s->world.dungeon->tiles[0].squareData[4*height+y]);
        fputc('\n',stderr);
        return -1;
    }
    while(prev[goal]>=0) { route[count++]=via[goal];goal=prev[goal]; }
    while(count){int k=route[--count],tries,tick;struct PartyState_Compat before=s->world.party;
        if(!open_door_for_move(s,moves[k],fb)){
            fprintf(stderr,"normal door interaction failed for route command %d at (%d,%d,d%d)\n",k,before.mapX,before.mapY,before.direction);
            return 0;
        }
        (void)M11_GameView_HandleInput(s,input[k]);
        /* ReDMCSB HoC campaign probes pace each accepted input with five
         * real idle ticks. Waiting only until the first pose change can
         * submit the next command while the movement owner is still cooling
         * down and silently lose that input. */
        for(tick=0;tick<5;++tick)(void)M11_GameView_AdvanceIdleTick(s);
        for(tries=0;tries<30&&before.mapX==s->world.party.mapX&&before.mapY==s->world.party.mapY&&before.direction==s->world.party.direction;++tries)(void)M11_GameView_AdvanceIdleTick(s);
        if(before.mapX==s->world.party.mapX&&before.mapY==s->world.party.mapY&&before.direction==s->world.party.direction){
            (void)M11_GameView_HandleInput(s,input[k]);
            for(tick=0;tick<5;++tick)(void)M11_GameView_AdvanceIdleTick(s);
        }
        if(before.mapX==s->world.party.mapX&&before.mapY==s->world.party.mapY&&before.direction==s->world.party.direction){
            int ddx,ddy;
            F0701_MOVEMENT_GetStepDelta_Compat(before.direction,moves[k],&ddx,&ddy);
            fprintf(stderr,"route replay blocked: at=(%d,%d,d%d), action=%d target=(%d,%d,d%d)\n",
                    before.mapX,before.mapY,before.direction,k,tx,ty,td);
            fprintf(stderr," blocked neighbor raw=%02x; map0 x4 bytes:",
                    s->world.dungeon->tiles[0].squareData[(before.mapX+ddx)*height+before.mapY+ddy]);
            for(int y=15;y<=18&&y<height;++y)fprintf(stderr," y%d=%02x",y,
                s->world.dungeon->tiles[0].squareData[4*height+y]);
            fputc('\n',stderr);
            return 0;
        }
        M11_GameView_Draw(s,fb,W,H);
    }
#undef ID
    return s->world.party.mapIndex==0&&s->world.party.mapX==tx&&s->world.party.mapY==ty&&s->world.party.direction==td;
}

static int recruit_at(M11_GameViewState* s, const Pose* p, unsigned char* fb) {
    M11_Dm1HoCMirrorHostPresentationReceipt r;
    if(walk_to(s,p->x,p->y,p->d,fb)!=1||M11_GameView_GetFrontMirrorOrdinal(s)!=p->ordinal)return 0;
    memset(&r,0,sizeof(r));M11_GameView_GetDm1HoCMirrorHostPresentationReceipt(&r);
    if(!r.valid||r.portraitWidth<=0||r.portraitHeight<=0||
       M11_GameView_HandlePointerButton(s,r.portraitDestinationX+r.portraitWidth/2,r.portraitDestinationY+r.portraitHeight/2,DM1_V1_MOUSE_MASK_LEFT_PC34)!=M11_GAME_INPUT_REDRAW)return 0;
    /* C040's source C160 pointer command accepts the highlighted mirror. */
    return M11_GameView_HandlePointerButton(s,130,114,DM1_V1_MOUSE_MASK_LEFT_PC34)==M11_GAME_INPUT_REDRAW && s->world.party.championCount>0;
}

/* F0319 drops all authentic possessions before its bones node. Clear any
 * already-held item and store each displayed overlay item through ordinary
 * inventory clicks until the source-generated bones are exposed. */
static int store_leader_hand(M11_GameViewState* s)
{
    unsigned short hand = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
    int champion = s ? s->world.party.activeChampionIndex : -1;
    int x, y, w, h;
    int owner, stored = 0;
    if (hand == THING_NONE) return 1;
    if (champion < 0 || champion >= s->world.party.championCount) return 0;
    owner = s->dm1InventoryChampionOrdinal - 1;
    if (!s->inventoryPanelActive || owner != champion) {
        int opened = 0;
        /* ReDMCSB COMMAND.C G0447 C007..C010 opens or switches the selected
         * champion's inventory. Resolve C008 from the source route table. */
        for (int py = 0; py < 29 && !opened; ++py) {
            for (int px = 0; px < 320; ++px) {
                int space = DM1_V1_MOUSE_SPACE_NONE_PC34, zone = 0;
                int command = DM1_V1_MouseRoutes_CommandForScreenPointPc34Compat(
                    DM1_V1_MOUSE_LIST_INTERFACE_PC34, px, py,
                    M11_DM1_MOUSE_MASK_LEFT, &space, &zone);
                if (command != 7 + champion || zone != 187 + champion) continue;
                opened = M11_GameView_HandlePointerButton(
                    s, px, py, M11_DM1_MOUSE_MASK_LEFT) != M11_GAME_INPUT_IGNORED &&
                    s->inventoryPanelActive &&
                    s->dm1InventoryChampionOrdinal == champion + 1;
                (void)M11_GameView_HandlePointerButtonRelease(
                    s, px, py, M11_DM1_MOUSE_MASK_LEFT);
                break;
            }
        }
        if (!opened) return 0;
    }
    for (int sourceBox = 8; sourceBox < 38; ++sourceBox) {
        int slot = M11_GameView_GetV1ChampionSlotForInventorySourceSlotBox(sourceBox);
        if (slot < 0 || slot >= CHAMPION_SLOT_COUNT ||
            s->world.party.champions[champion].inventory[slot] != THING_NONE)
            continue;
        if (!M11_GameView_GetV1InventorySourceSlotBoxZone(sourceBox, &x, &y, &w, &h))
            continue;
        { M11_GameInputResult put = M11_GameView_HandlePointerButton(
              s,x+w/2,33+y+h/2,M11_DM1_MOUSE_MASK_LEFT);
          (void)M11_GameView_HandlePointerButtonRelease(
              s,x+w/2,33+y+h/2,M11_DM1_MOUSE_MASK_LEFT);
          if (put != M11_GAME_INPUT_IGNORED &&
            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE &&
            s->world.party.champions[champion].inventory[slot] == hand) {
            stored = 1;
            break;
          }
        }
    }
    if (s->inventoryPanelActive) {
        for (int py = 0; py < 29; ++py) {
            int closed = 0;
            for (int px = 0; px < 320; ++px) {
                int space = DM1_V1_MOUSE_SPACE_NONE_PC34, zone = 0;
                int command = DM1_V1_MouseRoutes_CommandForScreenPointPc34Compat(
                    DM1_V1_MOUSE_LIST_INTERFACE_PC34, px, py,
                    M11_DM1_MOUSE_MASK_LEFT, &space, &zone);
                if (command != 7 + champion || zone != 187 + champion) continue;
                (void)M11_GameView_HandlePointerButton(
                    s, px, py, M11_DM1_MOUSE_MASK_LEFT);
                (void)M11_GameView_HandlePointerButtonRelease(
                    s, px, py, M11_DM1_MOUSE_MASK_LEFT);
                closed = 1;
                break;
            }
            if (closed) break;
        }
    }
    /* The next pointer command targets the floor behind the pack. */
    return stored && !s->inventoryPanelActive;
}

static int pending_altar_events(const M11_GameViewState* s) {
    int i,count=0;
    for(i=0;i<s->world.timeline.count;++i)
        if(s->world.timeline.events[i].kind==TIMELINE_EVENT_VI_ALTAR_REBIRTH)++count;
    return count;
}

int main(void) {
    const char* data=getenv("FIRESTAFF_DM1_CANONICAL_DIR");
    char fallback[1024];
    M11_GameLaunchSpec spec; M11_GameViewState s; Pose mirrors[2]={{0}};
    unsigned char fb[W*H]; struct ChampionState_Compat* dead; unsigned short bones=THING_NONE;
    int i,wx=0,wy=0,ww=0,wh=0;
    unsigned short oldMax,newMax;
    M12_AssetStatus* scan=NULL; const M12_AssetVersionStatus* version=NULL;
    char runtime[M12_ASSET_DATA_DIR_CAPACITY]; int pc34Index;
    if(!data||!data[0]) data=getenv("FIRESTAFF_DM1_DATA_DIR");
    if(!data||!data[0]) {
        const char* home=getenv("HOME");
        if(!home||!home[0]){puts("skip: canonical PC34 DM1 data not selected");return 77;}
        if(snprintf(fallback,sizeof(fallback),"%s/.firestaff/data/dm1",home)>=(int)sizeof(fallback))return 77;
        data=fallback;
    }
    scan=(M12_AssetStatus*)calloc(1,sizeof(*scan));if(!scan)return 1;
    M12_AssetStatus_ScanGame(scan,data,"dm1");
    pc34Index=M12_AssetStatus_FindVersionIndex("dm1","pc34-en");
    version=pc34Index<0?NULL:M12_AssetStatus_GetVersion(scan,"dm1",(size_t)pc34Index);
    if(!version||!version->matched||!M12_AssetStatus_PrepareDM1RuntimeVersion(scan,"pc34-en",runtime,sizeof(runtime))){free(scan);puts("skip: selected data has no verified PC34 English package");return 77;}
    memset(&spec,0,sizeof(spec));spec.title="DUNGEON MASTER";spec.gameId="dm1";spec.dataDir=runtime;spec.verifiedAssetPath=version->matchedPath;spec.verifiedAssetMd5=version->matchedMd5;spec.sourceId="dm1";spec.rendererBackend=M12_RENDERER_BACKEND_SOFTWARE;spec.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;
    M11_GameView_Init(&s);CHECK(M11_GameView_Start(&s,&spec),"original PC34 data should start");if(failures)goto done;
    s.presentationMode=M12_PRESENTATION_V1_ORIGINAL;
    CHECK(s.world.dm1RebirthBonesPolicy==DM1_REBIRTH_BONES_RECLAIM,
          "selected PC34 media should bind the verified bones-reclaim profile");
    M11_GameView_Draw(&s,fb,W,H);
    CHECK(s.wallOrnamentIndices[0][4]==2,"map 0 ordinal 5 must be the source Vi altar (G0192=2)");
    if(!find_mirrors(&s,mirrors)){puts("FAIL: authenticated PC34 data lacks two expected HoC source mirrors");M11_GameView_Shutdown(&s);free(scan);return 1;}
    fprintf(stderr,"mirror route targets: ordinal %d=(%d,%d,d%d), ordinal %d=(%d,%d,d%d)\n",
            mirrors[0].ordinal,mirrors[0].x,mirrors[0].y,mirrors[0].d,
            mirrors[1].ordinal,mirrors[1].x,mirrors[1].y,mirrors[1].d);
    if(!recruit_at(&s,&mirrors[0],fb)){CHECK(0,"first original mirror should recruit through M11 pointer input");goto done;}
    if(!recruit_at(&s,&mirrors[1],fb)){CHECK(0,"second original mirror should recruit through M11 pointer input");goto done;}
    CHECK(s.world.party.championCount==2,"two original heroes should be in party");
    if(s.world.party.championCount!=2||walk_to(&s,4,17,2,fb)!=1){CHECK(0,"ordinary F0702/M11 input route should reach map 0 altar approach (4,17,south)");goto done;}
    dead=&s.world.party.champions[0];oldMax=dead->hp.maximum;dead->hp.current=0;
    M11_GameView_ProbeCheckPartyDeath(&s); /* controlled death fixture; production F0319 owns the bones */
    for(i=0;i<s.world.things->junkCount;++i){struct DungeonJunk_Compat* j=&s.world.things->junks[i];
        if(j->type==DM1_JUNK_TYPE_BONES&&j->doNotDiscard&&j->chargeCount==0){bones=(unsigned short)((THING_TYPE_JUNK<<10)|i);break;}}
    CHECK(bones!=THING_NONE,"production F0319 should create source-owned champion bones");
    M11_GameView_Draw(&s,fb,W,H);
    if(bones==THING_NONE){CHECK(0,"production F0319 should create source-owned champion bones");goto done;}
    if(!store_leader_hand(&s)){CHECK(0,"ordinary inventory clicks should stow any pre-held item");goto done;}
    {
      int pickedBones=0;
      for(int attempt=0;attempt<8&&!pickedBones;++attempt){
        M11_Dm1FloorItemHostPresentationReceipt pr; unsigned short hand;
        M11_GameView_Draw(&s,fb,W,H);memset(&pr,0,sizeof(pr));
        M11_GameView_GetDm1FloorItemHostPresentationReceipt(&pr);
        if(!pr.valid||!pr.floorItemLane||pr.destinationW<=0||pr.destinationH<=0){
          CHECK(0,"F0115 should present the next authentic death-drop item");goto done;
        }
        if(M11_GameView_HandlePointer(&s,pr.destinationX+pr.destinationW/2,
              pr.destinationY+pr.destinationH/2,1)!=M11_GAME_INPUT_REDRAW){
          CHECK(0,"normal pointer input should pick the next death-drop item");goto done;
        }
        /* Finish the floor click before opening the pack or using the altar. */
        (void)M11_GameView_HandlePointerButtonRelease(&s,pr.destinationX+pr.destinationW/2,
              pr.destinationY+pr.destinationH/2,M11_DM1_MOUSE_MASK_LEFT);
        (void)M11_GameView_AdvanceIdleTick(&s);
        hand=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&s);
        if((hand&0x3fffu)==(bones&0x3fffu)){pickedBones=1;break;}
        if(hand==THING_NONE||!store_leader_hand(&s)){
          CHECK(0,"ordinary inventory clicks should store overlay gear before bones");goto done;
        }
      }
      CHECK(pickedBones,"normal pickup should reach the authentic F0319 bones after overlay gear");
      if(!pickedBones)goto done;
    }
    if(!M11_GameView_GetD1CWallOrnamentZone(&s,&wx,&wy,&ww,&wh)||ww<=0||wh<=0){CHECK(0,"source wall ornament hitbox should be available");goto done;}
    if(M11_GameView_HandlePointer(&s,wx+ww/2,33+wy+wh/2,1)!=M11_GAME_INPUT_REDRAW){CHECK(0,"normal pointer click should place bones on the real Vi altar");goto done;}
    CHECK(pending_altar_events(&s)>0,"altar click should enqueue a source C13 rebirth event");
    /* F0255 phases are 2 -> 1 -> 0; phase 1 is due five ticks after phase 2. */
    for(i=0;i<24&&s.world.party.champions[0].hp.current==0;++i)(void)M11_GameView_AdvanceIdleTick(&s);
    CHECK(s.world.party.champions[0].hp.current>0,"ordinary idle ticks should dispatch C13 phases 2/1/0");
    CHECK(pending_altar_events(&s)==0,"C13 rebirth phases should be fully consumed after the living transition");
    if(bones!=THING_NONE){unsigned short raw=F0512_DUNGEON_GetThingNext_Compat(s.world.things,bones);
        CHECK(raw==THING_NONE,"reclaimed PC34 bones should have rawNext=THING_NONE after rebirth");}
    newMax=(unsigned short)(oldMax-((oldMax>>6)+1));if(newMax<25)newMax=25;
    CHECK(s.world.party.champions[0].present&&s.world.party.champions[0].hp.maximum==newMax&&s.world.party.champions[0].hp.current==(unsigned short)(newMax>>1),"altar should apply exact F0863 rebirth health");
    CHECK(s.world.party.champions[1].present&&s.world.party.champions[1].hp.current>0,"the second hero should survive the first hero's controlled death");
done:
    M11_GameView_Shutdown(&s);
    free(scan);
    if(failures)return 1;
    puts("ok: PC34 real HoC recruitment, F0319 bones pickup and Vi altar input rebirth");
    return 0;
}
