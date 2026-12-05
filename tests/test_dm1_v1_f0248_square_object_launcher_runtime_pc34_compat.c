/* ReDMCSB TIMELINE.C F0247 C014/C015 live-object launcher regression. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_sensor_trigger_pc34_compat.h"

#include <stdio.h>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);return 1;} } while(0)
#include <string.h>

static int schedule_wall_event(struct GameWorld_Compat* world)
{
    struct TimelineEvent_Compat event;

    memset(&event, 0, sizeof(event));
    event.kind = TIMELINE_EVENT_SQUARE_STATE;
    event.fireAtTick = world->gameTick;
    event.mapIndex = 0;
    event.mapX = 0;
    event.mapY = 0;
    event.cell = 1;
    event.aux0 = DM1_EVENT_WALL;
    event.aux1 = DM1_EFFECT_SET;
    return F0721_TIMELINE_Schedule_Compat(&world->timeline, &event);
}

int main(int argc,char **argv)
{
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    unsigned char squares[2];
    struct DungeonThings_Compat things;
    struct DungeonSensor_Compat sensor;
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonProjectile_Compat projectiles[3];
    unsigned char projectileRaw[3 * 8];
    unsigned char rawSensor[8],rawWeapons[8];
    int single=argc>1&&!strcmp(argv[1],"single");
    unsigned short squareFirstThings[3];
    unsigned short columns[2] = { 0, 1 };
    struct GameWorld_Compat world;
    struct TickResult_Compat result;
    unsigned short sensorThing;
    unsigned short weapon0;
    unsigned short weapon1;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(&map, 0, sizeof(map));
    memset(&tiles, 0, sizeof(tiles));
    memset(squares, 0, sizeof(squares));
    map.width = 2;
    map.height = 1;
    dungeon.loaded=1;
    dungeon.header.mapCount = 1;
    dungeon.maps = &map;
    dungeon.tiles = &tiles;
    dungeon.tilesLoaded = 1;
    dungeon.dungeonColumnCount = 2;
    dungeon.columnsCumulativeSquareFirstThingCount = columns;
    tiles.squareData = squares;
    tiles.squareCount=2;
    squares[1]=DUNGEON_ELEMENT_CORRIDOR<<5;
    squares[0] = (unsigned char)((DUNGEON_ELEMENT_WALL << 5) |
                                 DUNGEON_SQUARE_MASK_THING_LIST);

    sensorThing = (unsigned short)((1u << 14) | (THING_TYPE_SENSOR << 10));
    weapon0 = (unsigned short)((1u << 14) | (THING_TYPE_WEAPON << 10) | 0);
    weapon1 = (unsigned short)((2u << 14) | (THING_TYPE_WEAPON << 10) | 1);
    memset(&things, 0, sizeof(things));
    memset(&sensor, 0, sizeof(sensor));
    memset(weapons, 0, sizeof(weapons));
    memset(projectiles, 0, sizeof(projectiles));
    memset(projectileRaw, 0xff, sizeof(projectileRaw));
    for (int i = 0; i < 3; ++i) squareFirstThings[i] = THING_NONE;
    sensor.next = weapon0;
    weapons[0].next = weapon1;
    weapons[1].next = THING_ENDOFLIST;
    things.loaded = 1;
    things.sensors = &sensor;
    things.sensorCount = things.thingCounts[3]=dungeon.header.thingCounts[3]=1;
    things.rawThingData[3]=rawSensor;
    things.weapons = weapons;
    things.weaponCount = things.thingCounts[5]=dungeon.header.thingCounts[5]=2;
    things.rawThingData[5]=rawWeapons;
    things.projectiles = projectiles;
    things.projectileCount = 3;
    things.thingCounts[THING_TYPE_PROJECTILE] = dungeon.header.thingCounts[14]=3;
    things.rawThingData[THING_TYPE_PROJECTILE] = projectileRaw;
    for (int i = 0; i < 3; ++i) {
        projectiles[i].next = THING_NONE;
        projectiles[i].slot = THING_NONE;
        projectiles[i].eventIndex = THING_NONE;
    }
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = dungeon.header.squareFirstThingCount=3;
    squareFirstThings[0] = sensorThing;

    memset(&world, 0, sizeof(world));
    world.dungeon = &dungeon;
    world.things = &things;
    CHECK(F0881_WORLD_InitDefault_Compat(&world, 0x4567u));
    world.dungeon = &dungeon;
    world.things = &things;

    /* C015 removes two real square Things before it creates two kinetic
     * projectiles. The sensor chain remains, with no duplicate floor art. */
    sensor.sensorType = single?DM1_SENSOR_WALL_SINGLE_PROJ_LAUNCHER_SQUARE_OBJ:DM1_SENSOR_WALL_DOUBLE_PROJ_LAUNCHER_SQUARE_OBJ;
    sensor.onceOnly = single?0:1;
    sensor.localMultiple = (unsigned short)((7u << 8) | 31u);
    if(single)weapons[0].next=THING_ENDOFLIST;
    memset(rawSensor,0,sizeof(rawSensor));memset(rawWeapons,0,sizeof(rawWeapons));
    rawSensor[0]=(unsigned char)sensor.next;rawSensor[1]=(unsigned char)(sensor.next>>8);rawSensor[2]=sensor.sensorType;rawSensor[4]=(unsigned char)(sensor.onceOnly<<2);
    rawSensor[6]=(unsigned char)(sensor.localMultiple<<4);rawSensor[7]=(unsigned char)(sensor.localMultiple>>4);
    for(int i=0;i<2;i++){rawWeapons[i*4]=(unsigned char)weapons[i].next;rawWeapons[i*4+1]=(unsigned char)(weapons[i].next>>8);}
    CHECK(schedule_wall_event(&world));
    memset(&result, 0, sizeof(result));
    (void)F0887_ORCH_DispatchTimelineEvents_Compat(&world, &result);
    CHECK(sensor.sensorType == (single?DM1_SENSOR_WALL_SINGLE_PROJ_LAUNCHER_SQUARE_OBJ:DM1_SENSOR_DISABLED));
    CHECK(sensor.next==THING_ENDOFLIST&&rawSensor[0]==0xfe&&rawSensor[1]==0xff);
    CHECK(world.projectiles.count==(single?1:2));
    CHECK(world.timeline.count==(single?1:2));
    for(int i=0;i<(single?1:2);i++){
        CHECK(world.projectiles.entries[i].reserved3);
        CHECK(world.projectiles.entries[i].projectileCategory==PROJECTILE_CATEGORY_KINETIC);
        CHECK(world.projectiles.entries[i].reserved1==(i?weapon1:weapon0));
        CHECK(world.projectiles.entries[i].mapIndex==0&&world.projectiles.entries[i].mapX==1&&world.projectiles.entries[i].mapY==0);
        CHECK(projectiles[i].next!=THING_NONE&&projectiles[i].slot==(i?weapon1:weapon0));
        CHECK(projectileRaw[i*8+6]==projectiles[i].eventIndex&&projectileRaw[i*8+7]==0);
        CHECK(projectiles[i].eventIndex<world.timeline.count&&world.timeline.events[projectiles[i].eventIndex].aux0==i);
    }
    if(single)CHECK(world.projectiles.entries[0].cell==3||world.projectiles.entries[0].cell==0);
    else CHECK(world.projectiles.entries[0].cell==3&&world.projectiles.entries[1].cell==0);
    puts("PASS coherent square-object launcher native owners");return 0;
}
