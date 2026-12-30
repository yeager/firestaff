/* Genuine F0212 -> F0267 native movement collision, synthetic fixture. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_f0267_group_physical_pc34_compat.h"
#include "dm1_v1_c25_owner_receipt_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
static ResidentTpFixture f;
static int run_case(int grace, int destination, int nonmaterial, int openDoor)
{
    struct ProjectileCreateInput_Compat input;
    struct TickResult_Compat result;
    DM1RuntimeContext_Compat context;
    DM1_F0267GroupPhysicalRequestPc34 move;
    struct TimelineEvent_Compat before;
    int slot=-1,native=-1;
    RT_CHECK(rt_init(&f,0));
    int type=nonmaterial?CREATURE_TYPE_GHOST:CREATURE_TYPE_TROLIN;
    f.groups[0].creatureType=type;rt_group_raw(&f,0);
    f.world.creatureAI[0].creatureType=type;
    f.maps[0].allowedCreatureTypes[0]=type;
    memset(&context,0,sizeof(context));
    context.projectileSourceProfileBound=1;
    context.projectileSourceProfile=DM1_F0216_SOURCE_PC34;
    memset(&input,0,sizeof(input));csb_v1_projectile_speed_normalization_set(0);
    input.category=PROJECTILE_CATEGORY_MAGICAL;
    input.subtype=nonmaterial?PROJECTILE_SUBTYPE_FIREBALL:(openDoor?PROJECTILE_SUBTYPE_OPEN_DOOR:PROJECTILE_SUBTYPE_HARM_NON_MATERIAL);
    input.associatedThing=nonmaterial?0xff80:(openDoor?0xff84:0xff83);
    input.ownerKind=grace?PROJECTILE_OWNER_CHAMPION:PROJECTILE_OWNER_LAUNCHER;
    input.ownerIndex=0;input.mapX=1;input.mapY=destination?0:1;
    /* MOVESENS.C F0266:275-279 maps northward leading source cells
     * 0/1 to intermediary destination cells 3/2. */
    input.direction=0;input.cell=destination?3:0;input.firstMoveGraceFlag=grace;
    input.kineticEnergy=80;input.attack=40;input.stepEnergy=10;
    input.currentTick=100;
    RT_CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&input,&slot)&&slot==0);
    RT_CHECK(rt_c49_index(&f)>=0);
    before=f.world.timeline.events[rt_c49_index(&f)];
    RT_CHECK(before.aux2==(grace?48:49));
    memset(&move,0,sizeof(move));memset(&result,0,sizeof(result));
    move.groupThing=THING_TYPE_GROUP<<10;
    move.sourceMapX=move.sourceMapY=1;move.destinationMapX=1;
    RT_CHECK(F0267_DM1_GROUP_MovePhysicalWithContext_Compat(
        &f.world,&move,&result,&context,&native));
    RT_CHECK(native==0&&rt_group_owners(&f,0,1,1)==0&&rt_group_owners(&f,0,1,0)==1);
    RT_CHECK(f.groups[0].health[0]==100&&rt_read(f.rawGroups+6)==100);
    if(grace||nonmaterial){
        int index=rt_c49_index(&f);
        RT_CHECK(index>=0&&f.c14.eventIndex==index&&rt_read(f.rawC14+6)==(unsigned)index);
        RT_CHECK(!memcmp(&before,&f.world.timeline.events[index],sizeof(before)));
        RT_CHECK(f.world.projectiles.entries[0].reserved3&&f.c14.kineticEnergy==80&&f.c14.attack==40);
        RT_CHECK(f.c15.next==THING_NONE&&f.world.timeline.count==1);
    }else{
        RT_CHECK(rt_c49_index(&f)==-1&&f.c14.next==THING_NONE&&rt_read(f.rawC14)==THING_NONE);
        RT_CHECK(f.c14.eventIndex==THING_NONE&&rt_read(f.rawC14+6)==THING_NONE);
        RT_CHECK(!f.world.projectiles.entries[0].reserved3);
        int found=0;
        for(int i=0;i<f.world.timeline.count;i++){
            const struct TimelineEvent_Compat *e=&f.world.timeline.events[i];
            if(e->kind!=TIMELINE_EVENT_EXPLOSION_ADVANCE)continue;
            unsigned short thing;unsigned char priority;
            RT_CHECK(dm1_v1_c25_owner_receipt_unpack_pc34(e->aux4,&thing,&priority));
            RT_CHECK(THING_GET_TYPE(thing)==15&&THING_GET_INDEX(thing)==0&&priority==0);
            RT_CHECK(e->mapIndex==0&&e->mapX==1&&e->mapY==(destination?0:1)&&e->aux1==(openDoor?4:3));
            RT_CHECK(e->fireAtTick==101&&f.c15.type==(openDoor?4:3)&&f.c15.attack==80);
            ++found;
        }
        RT_CHECK(found==1);
    }
    printf("PASS native movement grace%d destination%d nonmaterial%d openDoor%d HP100\n",grace,destination,nonmaterial,openDoor);
    return 1;
}
static struct DungeonExplosion_Compat explosions[4];
static unsigned char explosionRaw[16];
static struct DungeonWeapon_Compat weapon;
static unsigned char weaponRaw[4];
static int prepare_aftermath(int multi)
{
    RT_CHECK(rt_init(&f,0));
    f.groups[0].creatureType=CREATURE_TYPE_MUMMY;
    f.groups[0].count=multi;
    f.groups[0].cells=multi?4:255;
    f.groups[0].health[0]=1;f.groups[0].health[1]=200;
    f.groups[0].health[2]=333;f.groups[0].health[3]=444;
    rt_group_raw(&f,0);
    f.maps[0].allowedCreatureTypes[0]=CREATURE_TYPE_MUMMY;
    f.world.creatureAI[0].creatureType=CREATURE_TYPE_MUMMY;
    f.world.creatureAI[0].groupCells=f.groups[0].cells;
    f.world.creatureAI[0].groupDirection=0xe4;
    f.world.pc34ActiveGroupDirections[0]=0xe4;
    f.world.creatureAI[0].aspect[0]=0x12;
    f.world.creatureAI[0].aspect[1]=0x34;
    f.world.creatureAI[0].aspect[2]=0x56;
    f.world.creatureAI[0].aspect[3]=0x78;
    memset(explosions,0,sizeof(explosions));memset(explosionRaw,255,sizeof(explosionRaw));
    for(int i=0;i<4;i++){explosions[i].next=THING_NONE;explosions[i].type=127;explosions[i].centered=1;explosions[i].attack=255;}
    f.things.explosions=explosions;f.things.rawThingData[15]=explosionRaw;
    f.things.explosionCount=f.things.thingCounts[15]=f.dungeon.header.thingCounts[15]=4;
    return 1;
}
static int thuds;
static int thudX,thudY;
static int source_sound(void *owner,struct GameWorld_Compat *world,const DM1SourceSoundRequest_Compat *request)
{
    RT_CHECK(owner==&f&&world==&f.world&&request&&request->gameTick==100);
    if(request->soundIndex==DM1_SND_METALLIC_THUD){
        RT_CHECK(request->sourceMapIndex==0&&request->sourceX==thudX&&request->sourceY==thudY&&request->mode==1);
        RT_CHECK(f.groups[0].health[0]<1000&&rt_read(f.rawGroups+6)==f.groups[0].health[0]);
        RT_CHECK(f.c14.next!=THING_NONE&&rt_read(f.rawC14)==f.c14.next);
        RT_CHECK(f.c14.eventIndex<f.world.timeline.count&&f.world.timeline.events[f.c14.eventIndex].kind==TIMELINE_EVENT_PROJECTILE_MOVE);
        ++thuds;
    }
    return 1;
}
static int launch_and_move(int destination,int physical,int *native)
{
    struct ProjectileCreateInput_Compat input;
    struct TickResult_Compat result;
    DM1RuntimeContext_Compat context;
    DM1_F0267GroupPhysicalRequestPc34 move;
    int slot=-1;
    DM1SourceSoundRuntime_Compat audio;
    memset(&audio,0,sizeof(audio));audio.user=&f;audio.request=source_sound;
    thuds=0;thudX=1;thudY=destination?0:1;
    memset(&context,0,sizeof(context));context.projectileSourceProfileBound=1;
    context.projectileSourceProfile=DM1_F0216_SOURCE_PC34;
    context.sourceSoundRuntime=&audio;
    memset(&input,0,sizeof(input));csb_v1_projectile_speed_normalization_set(0);
    input.category=physical?PROJECTILE_CATEGORY_KINETIC:PROJECTILE_CATEGORY_MAGICAL;
    input.subtype=physical?PROJECTILE_SUBTYPE_KINETIC_ARROW:PROJECTILE_SUBTYPE_POISON_BOLT;
    input.associatedThing=physical?(THING_TYPE_WEAPON<<10):0xff86;
    input.ownerKind=PROJECTILE_OWNER_LAUNCHER;input.ownerIndex=0;
    input.mapX=1;input.mapY=destination?0:1;input.direction=0;
    input.cell=destination?3:0;input.currentTick=100;
    input.kineticEnergy=80;input.attack=40;input.stepEnergy=10;
    RT_CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&input,&slot)&&slot==0);
    memset(&move,0,sizeof(move));memset(&result,0,sizeof(result));
    move.groupThing=THING_TYPE_GROUP<<10;move.sourceMapX=move.sourceMapY=1;
    move.destinationMapX=1;
    RT_CHECK(F0267_DM1_GROUP_MovePhysicalWithContext_Compat(&f.world,&move,&result,&context,native));
    RT_CHECK(rt_c49_index(&f)==-1&&f.c14.next==THING_NONE&&rt_read(f.rawC14)==THING_NONE);
    RT_CHECK(f.c14.eventIndex==THING_NONE&&rt_read(f.rawC14+6)==THING_NONE);
    RT_CHECK(!f.world.projectiles.entries[0].reserved3);
    RT_CHECK(thuds==(physical?1:0));
    return 1;
}
static int death_case(int destination,int multi)
{
    int native=-1;
    RT_CHECK(prepare_aftermath(multi));
    RT_CHECK(launch_and_move(destination,0,&native));
    if(multi){
        RT_CHECK(native==0&&f.groups[0].count==0);
        /* GROUP.C F0190:892-904 copies HP1 to HP0, preserving HP1-3. */
        RT_CHECK(f.groups[0].health[0]==200&&f.groups[0].health[1]==200&&f.groups[0].health[2]==333&&f.groups[0].health[3]==444);
        RT_CHECK(f.groups[0].cells==5&&f.world.creatureAI[0].groupCells==5);
        RT_CHECK(f.world.pc34ActiveGroupDirections[0]==0xe5);
        RT_CHECK(f.world.creatureAI[0].aspect[0]==0x34&&f.world.creatureAI[0].aspect[1]==0x34);
        RT_CHECK(rt_group_owners(&f,0,1,1)==0&&rt_group_owners(&f,0,1,0)==1&&rt_ai_owners(&f)==1);
        /* MOVESENS.C F0267:873-885 leaves existing source-square events
         * alone for an ordinary same-map move (MoveGroupResult==0). */
        RT_CHECK(rt_reactions(&f,0,1,1)==1&&rt_reactions(&f,0,1,0)==0);
    }else{
        RT_CHECK(native==1&&f.groups[0].next==THING_NONE&&rt_read(f.rawGroups)==THING_NONE);
        RT_CHECK(rt_group_owners(&f,0,1,1)==0&&rt_group_owners(&f,0,1,0)==0&&rt_ai_owners(&f)==0);
        RT_CHECK(rt_reactions(&f,0,1,0)==0&&rt_reactions(&f,0,1,1)==0);
        for(int i=0;i<4;i++)RT_CHECK(f.groups[0].health[i]==0);
    }
    for(int i=0;i<4;i++)RT_CHECK(rt_read(f.rawGroups+6+2*i)==f.groups[0].health[i]);
    int smoke=0,bolt=0;
    for(int i=0;i<f.world.timeline.count;i++){
        const struct TimelineEvent_Compat *e=&f.world.timeline.events[i];
        if(e->kind!=TIMELINE_EVENT_EXPLOSION_ADVANCE)continue;
        unsigned short thing;unsigned char priority;
        RT_CHECK(dm1_v1_c25_owner_receipt_unpack_pc34(e->aux4,&thing,&priority));
        int index=THING_GET_INDEX(thing);
        RT_CHECK(THING_GET_TYPE(thing)==15&&index<4&&priority==0&&e->fireAtTick==101);
        RT_CHECK(rt_read(explosionRaw+4*index)==explosions[index].next);
        if(e->aux1==(PROJECTILE_SUBTYPE_SMOKE-0x80)){RT_CHECK(e->mapX==1&&e->mapY==1);++smoke;}
        else if(e->aux1==PROJECTILE_SUBTYPE_POISON_BOLT-0x80){RT_CHECK(e->mapX==1&&e->mapY==(destination?0:1));++bolt;}
        else RT_CHECK(0);
    }
    RT_CHECK(smoke==1&&bolt==1);
    printf("PASS native death destination%d multi%d source smoke/impact bolt\n",destination,multi);
    return 1;
}
static int weapon_owners_on_square(int x,int y)
{
    int owners=0,safety=0;
    unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,0,x,y);
    while(t!=THING_NONE&&t!=THING_ENDOFLIST&&safety++<64){
        if(THING_GET_TYPE(t)==5&&THING_GET_INDEX(t)==0)++owners;
        t=F0512_DUNGEON_GetThingNext_Compat(&f.things,t);
    }
    return safety<64?owners:-1;
}
static int weapon_case(int destination,int sharp)
{
    int native=-1;
    RT_CHECK(prepare_aftermath(0));
    f.groups[0].health[0]=1000;rt_group_raw(&f,0);
    memset(&weapon,0,sizeof(weapon));memset(weaponRaw,0,sizeof(weaponRaw));
    weapon.next=THING_ENDOFLIST;weapon.type=sharp?8:23;
    rt_word(weaponRaw,weapon.next);weaponRaw[2]=weapon.type;
    f.things.weapons=&weapon;f.things.weaponCount=f.things.thingCounts[5]=f.dungeon.header.thingCounts[5]=1;
    f.things.rawThingData[5]=weaponRaw;
    RT_CHECK(launch_and_move(destination,1,&native));
    RT_CHECK(native==0&&f.groups[0].health[0]>0&&f.groups[0].health[0]<1000);
    RT_CHECK(rt_read(f.rawGroups+6)==f.groups[0].health[0]);
    RT_CHECK(rt_group_owners(&f,0,1,0)==1&&rt_reactions(&f,0,1,1)==1&&rt_reactions(&f,0,1,0)==0);
    if(sharp){
        RT_CHECK(THING_GET_TYPE(f.groups[0].slot)==5&&THING_GET_INDEX(f.groups[0].slot)==0);
        RT_CHECK(rt_read(f.rawGroups+2)==f.groups[0].slot);
        RT_CHECK(weapon_owners_on_square(1,1)==0&&weapon_owners_on_square(1,0)==0);
    }else{
        RT_CHECK(f.groups[0].slot==THING_ENDOFLIST);
        RT_CHECK(weapon_owners_on_square(1,destination?0:1)==1);
        RT_CHECK(weapon_owners_on_square(1,destination?1:0)==0);
    }
    /* DUNGEON.C F0163 appends the arriving C04 after the already
     * dropped destination weapon. A retained/source weapon has no successor. */
    RT_CHECK(weapon.next==((!sharp&&destination)?(THING_TYPE_GROUP<<10):THING_ENDOFLIST));
    RT_CHECK(rt_read(weaponRaw)==weapon.next&&f.groups[0].next==THING_ENDOFLIST);
    printf("PASS native weapon destination%d sharp%d HP%d\n",destination,sharp,f.groups[0].health[0]);
    return 1;
}

/* MOVESENS.C F0266:268-270 stores source CELL ordinals, not a cached
 * creature slot. F0217:524 resolves the current occupant after F0190. */
static int multi_projectile_case(int destination)
{
    struct DungeonProjectile_Compat c14[2];
    unsigned char rawC14[16];
    struct ProjectileCreateInput_Compat input;
    struct TickResult_Compat result;
    DM1RuntimeContext_Compat context;
    DM1_F0267GroupPhysicalRequestPc34 move;
    int native=-1;
    RT_CHECK(prepare_aftermath(1));
    memset(c14,255,sizeof(c14));memset(rawC14,255,sizeof(rawC14));
    f.things.projectiles=c14;f.things.rawThingData[14]=rawC14;
    f.things.projectileCount=f.things.thingCounts[14]=f.dungeon.header.thingCounts[14]=2;
    memset(&context,0,sizeof(context));context.projectileSourceProfileBound=1;
    context.projectileSourceProfile=DM1_F0216_SOURCE_PC34;
    memset(&input,0,sizeof(input));csb_v1_projectile_speed_normalization_set(0);
    input.category=PROJECTILE_CATEGORY_MAGICAL;input.ownerKind=PROJECTILE_OWNER_LAUNCHER;
    input.mapX=1;input.mapY=destination?0:1;input.direction=0;
    input.currentTick=100;input.kineticEnergy=80;input.attack=40;input.stepEnergy=10;
    for(int i=0;i<2;i++){
        int slot=-1;
        input.cell=destination?(i?2:3):i;
        input.subtype=i?PROJECTILE_SUBTYPE_HARM_NON_MATERIAL:PROJECTILE_SUBTYPE_POISON_BOLT;
        input.associatedThing=i?0xff83:0xff86;
        RT_CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&input,&slot)&&slot==i);
    }
    memset(&move,0,sizeof(move));memset(&result,0,sizeof(result));
    move.groupThing=THING_TYPE_GROUP<<10;move.sourceMapX=move.sourceMapY=1;
    move.destinationMapX=1;
    RT_CHECK(F0267_DM1_GROUP_MovePhysicalWithContext_Compat(&f.world,&move,&result,&context,&native));
    RT_CHECK(native==0&&f.groups[0].count==0&&f.groups[0].cells==5);
    RT_CHECK(f.groups[0].health[0]==200&&f.groups[0].health[1]==200&&f.groups[0].health[2]==333&&f.groups[0].health[3]==444);
    RT_CHECK(rt_group_owners(&f,0,1,1)==0&&rt_group_owners(&f,0,1,0)==1);
    for(int i=0;i<2;i++){
        RT_CHECK(c14[i].next==THING_NONE&&rt_read(rawC14+8*i)==THING_NONE);
        RT_CHECK(c14[i].eventIndex==THING_NONE&&rt_read(rawC14+8*i+6)==THING_NONE);
        RT_CHECK(!f.world.projectiles.entries[i].reserved3);
    }
    int smoke=0,bolt=0,hnm=0;
    for(int i=0;i<f.world.timeline.count;i++){
        const struct TimelineEvent_Compat *e=&f.world.timeline.events[i];
        RT_CHECK(e->kind!=TIMELINE_EVENT_PROJECTILE_MOVE);
        if(e->kind!=TIMELINE_EVENT_EXPLOSION_ADVANCE)continue;
        if(e->aux1==40){RT_CHECK(e->mapX==1&&e->mapY==1);++smoke;}
        else if(e->aux1==6){RT_CHECK(e->mapX==1&&e->mapY==(destination?0:1));++bolt;}
        else if(e->aux1==3){RT_CHECK(e->mapX==1&&e->mapY==(destination?0:1));++hnm;}
        else RT_CHECK(0);
    }
    RT_CHECK(smoke==1&&bolt==1&&hnm==1);
    printf("PASS native multi-projectile compaction destination%d survivorHP200\n",destination);
    return 1;
}

/* PROJEXPL.C F0213:133-143/165-190 keeps burst targets independent of
 * C15/C25 placement for F0266 intermediary destination collisions. */
static int burst_move_case(int destination,int lightning,int partyAtDestination,int *hp,
                          struct RngState_Compat *rng)
{
    struct ProjectileCreateInput_Compat input;
    struct TickResult_Compat result;
    DM1RuntimeContext_Compat context;
    DM1_F0267GroupPhysicalRequestPc34 move;
    DM1_F0216ImpactReceiptPc34 direct;
    struct RngState_Compat directRng;
    int native=-1,slot=-1;
    RT_CHECK(prepare_aftermath(0));
    f.groups[0].health[0]=1000;rt_group_raw(&f,0);
    f.world.party.champions[0].hp.current=f.world.party.champions[0].hp.maximum=1000;
    if(partyAtDestination){f.world.party.mapX=1;f.world.party.mapY=0;}
    memset(&context,0,sizeof(context));context.projectileSourceProfileBound=1;
    context.projectileSourceProfile=DM1_F0216_SOURCE_PC34;
    memset(&input,0,sizeof(input));csb_v1_projectile_speed_normalization_set(0);
    input.category=PROJECTILE_CATEGORY_MAGICAL;input.ownerKind=PROJECTILE_OWNER_LAUNCHER;
    input.subtype=lightning?PROJECTILE_SUBTYPE_LIGHTNING_BOLT:PROJECTILE_SUBTYPE_FIREBALL;
    input.associatedThing=lightning?0xff82:0xff80;
    input.mapX=1;input.mapY=destination?0:1;input.direction=0;
    input.cell=destination?3:0;input.currentTick=100;
    input.kineticEnergy=80;input.attack=40;input.stepEnergy=10;
    RT_CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&input,&slot)&&slot==0);
    directRng=f.world.masterRng;
    (void)F0732_COMBAT_RngRandom_Compat(&directRng,65536); /* F0266:273 */
    RT_CHECK(dm1_v1_projectile_get_impact_attack_f0216_from_source_for_profile_pc34(
        &f.things,&f.c14,DM1_F0216_SOURCE_PC34,&directRng,&direct));
    const struct CreatureBehaviorProfile_Compat *profile=F0890e_ORCH_GetCreatureProfileForWorld_Compat(&f.world,CREATURE_TYPE_MUMMY);
    RT_CHECK(profile&&profile->baseDefense==25&&direct.poisonAttack==0);
    int directOnlyHp=1000-(direct.impactAttack<<6)/25;
    memset(&move,0,sizeof(move));memset(&result,0,sizeof(result));
    move.groupThing=THING_TYPE_GROUP<<10;move.sourceMapX=move.sourceMapY=1;
    move.destinationMapX=1;
    RT_CHECK(F0267_DM1_GROUP_MovePhysicalWithContext_Compat(&f.world,&move,&result,&context,&native));
    RT_CHECK(native==(partyAtDestination?1:0)&&rt_group_owners(&f,0,1,1)==0&&rt_group_owners(&f,0,1,0)==(partyAtDestination?0:1));
    RT_CHECK(f.groups[0].health[0]>0&&rt_read(f.rawGroups+6)==f.groups[0].health[0]);
    RT_CHECK(f.c14.next==THING_NONE&&f.c14.eventIndex==THING_NONE&&!f.world.projectiles.entries[0].reserved3);
    int count=0;
    for(int i=0;i<f.world.timeline.count;i++){
        const struct TimelineEvent_Compat *e=&f.world.timeline.events[i];
        RT_CHECK(e->kind!=TIMELINE_EVENT_PROJECTILE_MOVE);
        if(e->kind!=TIMELINE_EVENT_EXPLOSION_ADVANCE)continue;
        RT_CHECK(e->mapX==1&&e->mapY==(destination?0:1)&&e->aux1==(lightning?2:0));
        RT_CHECK(explosions[0].type==(lightning?2:0)&&explosions[0].attack==(lightning?40:80));
        ++count;
    }
    RT_CHECK(count==1);
    *hp=f.groups[0].health[0];*rng=f.world.masterRng;
    fprintf(stderr,"BURST_CASE lightning%d destination%d HP%d directOnlyHP%d\n",lightning,destination,*hp,directOnlyHp);
    if(partyAtDestination){
        fprintf(stderr,"PARTY_BURST lightning%d groupHP%d directOnlyHP%d partyHP%d\n",lightning,*hp,directOnlyHp,f.world.party.champions[0].hp.current);
        RT_CHECK(f.world.party.champions[0].hp.current==1000&&*hp<directOnlyHp);
    }
    if(!destination)RT_CHECK(*hp<directOnlyHp); /* A real initial burst must occur. */
    return 1;
}
static int burst_pair_case(int lightning)
{
    int sourceHp,destinationHp;
    struct RngState_Compat sourceRng,destinationRng;
    RT_CHECK(burst_move_case(0,lightning,0,&sourceHp,&sourceRng));
    RT_CHECK(burst_move_case(1,lightning,0,&destinationHp,&destinationRng));
    fprintf(stderr,"BURST_COMPARE lightning%d sourceHP%d destinationHP%d rngEqual%d\n",
        lightning,sourceHp,destinationHp,!memcmp(&sourceRng,&destinationRng,sizeof(sourceRng)));
    RT_CHECK(sourceHp==destinationHp&&!memcmp(&sourceRng,&destinationRng,sizeof(sourceRng)));
    printf("PASS native burst target lightning%d HP%d\n",lightning,sourceHp);
    return 1;
}

static int burst_party_case(int lightning)
{
    int hp;struct RngState_Compat rng;
    RT_CHECK(burst_move_case(1,lightning,1,&hp,&rng));
    printf("PASS native burst party protection lightning%d\n",lightning);
    return 1;
}
/* A pending first-flight event can be hit by a melee cell shuffle,
 * even though it is exempt from the separate whole-square move scan. */
static int pending_first_flight_case(void)
{
    struct ProjectileCreateInput_Compat input = {0};
    struct TickResult_Compat result;
    int slot = -1;

    RT_CHECK(prepare_aftermath(1));
    f.groups[0].creatureType = CREATURE_TYPE_TROLIN;
    f.groups[0].behavior = DM1_BEHAVIOR_ATTACK;
    f.groups[0].cells = 2 | (3 << 2);
    f.groups[0].health[0] = 100;
    rt_group_raw(&f, 0);
    f.maps[0].allowedCreatureTypes[0] = CREATURE_TYPE_TROLIN;
    f.world.party.mapX = 1;
    f.world.party.mapY = 0;
    f.world.creatureAI[0].creatureType = CREATURE_TYPE_TROLIN;
    f.world.creatureAI[0].stateKind = AI_STATE_ATTACK;
    f.world.creatureAI[0].groupCells = f.groups[0].cells;
    f.world.creatureAI[0].groupDirection = 0;
    f.world.pc34ActiveGroupDirections[0] = 0;

    input.category = PROJECTILE_CATEGORY_MAGICAL;
    input.subtype = PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
    input.associatedThing = 0xff83;
    input.ownerKind = PROJECTILE_OWNER_CHAMPION;
    input.mapX = input.mapY = 1;
    input.cell = 2;
    input.firstMoveGraceFlag = 1;
    input.kineticEnergy = 80;
    input.attack = 40;
    input.stepEnergy = 10;
    input.currentTick = 100;
    RT_CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world, &input, &slot));
    RT_CHECK(slot == 0 && rt_c49_index(&f) >= 0);
    RT_CHECK(f.world.timeline.events[rt_c49_index(&f)].aux2 == 48);
    RT_CHECK(f.world.timeline.events[rt_c49_index(&f)].fireAtTick > 100);
    RT_CHECK(rt_reaction(&f, 100, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0, 1, 1, 0x100));
    RT_CHECK(rt_dispatch(&f, 100, &result));
    RT_CHECK(f.groups[0].cells != (2 | (3 << 2)));
    RT_CHECK(f.groups[0].health[0] == 100 && rt_read(f.rawGroups + 6) == 100);
    RT_CHECK(f.c14.next == THING_NONE && rt_read(f.rawC14) == THING_NONE);
    RT_CHECK(f.c14.eventIndex == THING_NONE && rt_read(f.rawC14 + 6) == THING_NONE);
    RT_CHECK(!f.world.projectiles.entries[0].reserved3 && rt_c49_index(&f) == -1);
    puts("PASS pending C48 retires on a melee cell shuffle");
    return 1;
}
/* MOVESENS.C F0266 with C0xFFFF_THING_PARTY: the party steps north from 1,1
 * with one champion in cell 0. Missiles in the cells it leaves (0 on its own
 * square) and passes (3 on the next one) hit; others and a missile on its
 * first flight do not. A step always costs one random number. */
static int party_step_case(int mapY, int cell, int grace, int hit)
{
    struct ProjectileCreateInput_Compat input = {0};
    struct TickResult_Compat result = {0};
    DM1RuntimeContext_Compat context = {0};
    DM1PitHopSourceContext_Compat step = {0};
    struct RngState_Compat oneDraw;
    int slot = -1, hp;

    RT_CHECK(prepare_aftermath(0));
    f.world.party.mapX = 1;
    f.world.party.mapY = 1;
    f.world.party.champions[0].cell = 0;
    f.world.party.champions[0].hp.current =
        f.world.party.champions[0].hp.maximum = 900;
    context.projectileSourceProfileBound = 1;
    context.projectileSourceProfile = DM1_F0216_SOURCE_PC34;
    csb_v1_projectile_speed_normalization_set(0);
    input.category = PROJECTILE_CATEGORY_MAGICAL;
    input.subtype = PROJECTILE_SUBTYPE_POISON_BOLT;
    input.associatedThing = 0xff86;
    input.ownerKind = grace ? PROJECTILE_OWNER_CHAMPION : PROJECTILE_OWNER_LAUNCHER;
    input.firstMoveGraceFlag = grace;
    input.mapX = 1;
    input.mapY = mapY;
    input.cell = cell;
    input.kineticEnergy = 80;
    input.attack = 40;
    input.stepEnergy = 10;
    input.currentTick = 100;
    RT_CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world, &input, &slot));
    oneDraw = f.world.masterRng;
    (void)F0732_COMBAT_RngRandom_Compat(&oneDraw, 65536);
    hp = f.world.party.champions[0].hp.current;
    step.world = &f.world;
    step.result = &result;
    step.runtimeContext = &context;
    RT_CHECK(F0266_ORCH_PartyStepProjectileImpacts_Compat(&step, 0, 1, 1, 1, 0));
    RT_CHECK(f.world.party.mapX == 1 && f.world.party.mapY == 1);
    if (hit) {
        RT_CHECK(rt_c49_index(&f) == -1 && f.c14.next == THING_NONE);
        RT_CHECK(f.world.pendingChampionCombat[0].damageApplied > 0 ||
                 f.world.party.champions[0].hp.current < hp);
    } else {
        RT_CHECK(rt_c49_index(&f) >= 0 && f.c14.next != THING_NONE);
        RT_CHECK(f.world.party.champions[0].hp.current == hp &&
                 f.world.pendingChampionCombat[0].damageApplied == 0);
        RT_CHECK(f.world.masterRng.seed == oneDraw.seed);
    }
    printf("PASS party step past missile at 1,%d cell %d%s: %s\n", mapY, cell,
           grace ? " on its first flight" : "", hit ? "hit" : "missed");
    return 1;
}
int main(int argc,char **argv)
{
    if(!party_step_case(1,0,0,1)||!party_step_case(0,3,0,1)||!party_step_case(1,1,0,0)||
       !party_step_case(0,0,0,0)||!party_step_case(1,0,1,0)||!party_step_case(0,3,1,0))return 1;
    if(argc==2&&!strcmp(argv[1],"pending-first-flight"))return pending_first_flight_case()?0:1;
    if(argc==2&&!strcmp(argv[1],"burst-party-fire"))return burst_party_case(0)?0:1;
    if(argc==2&&!strcmp(argv[1],"burst-party-lightning"))return burst_party_case(1)?0:1;
    if(argc==2&&!strcmp(argv[1],"burst-fire"))return burst_pair_case(0)?0:1;
    if(argc==2&&!strcmp(argv[1],"burst-lightning"))return burst_pair_case(1)?0:1;
    if(argc==2&&!strcmp(argv[1],"multi"))return multi_projectile_case(0)&&multi_projectile_case(1)?0:1;
    for(int destination=0;destination<2;destination++){
        if(!run_case(0,destination,0,0)||!run_case(1,destination,0,0)||!run_case(0,destination,1,0)||
           !run_case(0,destination,0,1)||!death_case(destination,0)||!death_case(destination,1)||
           !weapon_case(destination,0)||!weapon_case(destination,1))return 1;
    }
    return multi_projectile_case(0)&&multi_projectile_case(1)&&burst_pair_case(0)&&burst_pair_case(1)&&
        burst_party_case(0)&&burst_party_case(1)&&pending_first_flight_case()?0:1;
}
