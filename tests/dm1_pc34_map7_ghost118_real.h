#ifndef DM1_PC34_MAP7_GHOST118_REAL_H
#define DM1_PC34_MAP7_GHOST118_REAL_H

/* Bounded normal-resource Ghost obstruction on the original Solid-key path. */
static int dm1m7_clear_ghost118_real(M11_GameViewState *s,unsigned char *fb)
{
 if(!getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES"))return 1;
 if(s->world.party.mapIndex!=7||!dm1wt_poison(s))return 0;
 if(dm1fd_walk_to_square(s,7,20,2))return 1;
 struct DungeonGroup_Compat *ghost=&s->world.things->groups[118];
 int gx=-1,gy=-1,face=-1;
 unsigned short thing=(unsigned short)((THING_TYPE_GROUP<<10)|118);
 int ghostMap=locate_group(s,118,&gx,&gy,NULL);
 static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
 if(ghostMap==7){
  for(int d=0;d<4;d++){
   int x=gx-dx[d],y=gy-dy[d];
   if(x<0||y<0||x>=s->world.dungeon->maps[7].width||y>=s->world.dungeon->maps[7].height)continue;
   if(dm1fd_plan_square(s,7,x,y,NULL,0)&&dm1fd_walk_to_square(s,7,x,y)){face=d;break;}
  }
 }
 fprintf(stderr,"Map7 ghost adjacent pose%d:%d,%d,d%d ghost%d:%d,%d face%d mana%u tick%u\n",
  s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,
  ghostMap,gx,gy,face,s->world.party.champions[0].mana.current,s->world.gameTick);
 if(face<0||ghost->creatureType!=8||ghost->health[0]!=1||
    dm1cavern_owners(s,thing)!=1||s->world.party.champions[0].mana.current<12)return 0;
 uint32_t before=s->world.gameTick;
 unsigned mana=s->world.party.champions[0].mana.current;
 unsigned hp[3]={s->world.party.champions[0].hp.current,
                 s->world.party.champions[1].hp.current,
                 s->world.party.champions[2].hp.current};
 if(!dm1cavern_face(s,face)||!dm1wt_front_formation(s,fb)||
    !dm1des_ew_cast_for_caster(s,fb,0)||
    s->world.party.champions[0].mana.current+12!=mana||
    !dm1des_ew_last_cast_created)return 0;
 fprintf(stderr,
  "Map7 normal paid Ghost118 Des Ew cast T%u->%u mana%u->%u projectile%d GhostHP%u partyHP%u/%u/%u\n",
  before,s->world.gameTick,mana,s->world.party.champions[0].mana.current,
  dm1des_ew_last_cast_projectile,ghost->health[0],
  s->world.party.champions[0].hp.current,
  s->world.party.champions[1].hp.current,
  s->world.party.champions[2].hp.current);
 for(int wait=0;wait<12&&ghost->health[0];wait++)
  if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||
     !dm1wt_poison(s))return 0;
 const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_GROUP]+118*16;
 int routeAction=-1;
 int route=dm1fd_plan_square(s,7,20,2,&routeAction,0);
 int alive=dm1iron_party_alive(s);
 fprintf(stderr,
  "Map7 normal Ghost118 postimpact T%u HP%u rawNext%04x typedNext%04x owner%d route%d action%d partyHP%u/%u/%u\n",
  s->world.gameTick,ghost->health[0],dm1topaz_word(raw),ghost->next,
  dm1cavern_owners(s,thing),route,routeAction,
  s->world.party.champions[0].hp.current,
  s->world.party.champions[1].hp.current,
  s->world.party.champions[2].hp.current);
 return alive&&ghost->health[0]==0&&ghost->next==THING_NONE&&
        dm1topaz_word(raw)==THING_NONE&&dm1cavern_owners(s,thing)==0&&
        route&&routeAction>=0&&
        s->world.party.champions[0].hp.current==hp[0]&&
        s->world.party.champions[1].hp.current==hp[1]&&
        s->world.party.champions[2].hp.current==hp[2];
}

#endif
