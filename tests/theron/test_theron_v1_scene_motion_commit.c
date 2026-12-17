#include "theron_v1_scene_motion_commit.h"
#include "theron_v1_startup_runtime_entry.h"
#include "theron_v1_mechanics.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void exercise(const char *file,const char *md5)
{
    FILE *f=fopen(file,"rb"); assert(f); assert(!fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0); rewind(f);
    uint8_t *t=malloc((size_t)len); assert(t);
    assert(fread(t,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1SceneMotionCommitSource source={0};
    assert(theron_v1_scene_motion_commit_read(t,(size_t)len,md5,&source));
    Theron_V1_World *base=calloc(1,sizeof *base),*w=malloc(sizeof *w);
    assert(base && w); theron_v1_world_init(base);
    assert(theron_v1_startup_runtime_load_source_dungeon(base,t,(size_t)len,md5,
        THERON_DUNGEON_1_AKUTUBA,NULL,0));
    const Theron_V1_Level *map=&base->levels[0][0];
    unsigned count=0;
    for (int facing=0;facing<4;facing++) for (int rel=0;rel<4;rel++) {
        int dir=(facing+rel)&3,found=0;
        for (int y=0;y<map->height && !found;y++) for (int x=0;x<map->width && !found;x++) {
            int nx=x+g_theron_dir_dx[dir],ny=y+g_theron_dir_dy[dir];
            if (nx<0 || ny<0 || nx>=map->width || ny>=map->height ||
                map->squares[y][x]!=THERON_SQUARE_FLOOR ||
                map->squares[ny][nx]!=THERON_SQUARE_FLOOR) continue;
            memcpy(w,base,sizeof *w); w->party.leader_x=x; w->party.leader_y=y;
            w->party.leader_dir=facing;
            TheronV1SceneRecordPoseAfterCalls live={(uint8_t)nx,(uint8_t)ny,255,255};
            TheronV1SceneRecordPoseState party={(uint8_t)nx,(uint8_t)ny,0,0};
            uint64_t tick=w->world_tick;
            if (!theron_v1_scene_motion_commit_floor(&source,w,&live,&party,0,(uint8_t)facing,
                    (uint8_t)(THERON_ORIGINAL_COMMAND_MOVE_FORWARD+rel))) continue;
            assert(w->party.leader_x==nx && w->party.leader_y==ny && w->party.leader_dir==facing);
            assert(w->world_tick==tick+1); found=1; count++;
            memcpy(w,base,sizeof *w); w->party.leader_x=x; w->party.leader_y=y;
            w->party.leader_dir=facing;
            live.gate_00ba=0;
            assert(!theron_v1_scene_motion_commit_floor(&source,w,&live,&party,0,(uint8_t)facing,
                (uint8_t)(THERON_ORIGINAL_COMMAND_MOVE_FORWARD+rel)));
            assert(w->party.leader_x==x && w->party.leader_y==y && w->world_tick==tick);
            live.gate_00ba=255;
            TheronV1SceneMotionCommitSource invalid=source;
            invalid.target.tag=0;
            assert(!theron_v1_scene_motion_commit_floor(&invalid,w,&live,&party,0,
                (uint8_t)facing,(uint8_t)(THERON_ORIGINAL_COMMAND_MOVE_FORWARD+rel)));
            assert(w->party.leader_x==x && w->party.leader_y==y && w->world_tick==tick);
            party.x_00b4^=1;
            assert(!theron_v1_scene_motion_commit_floor(&source,w,&live,&party,0,(uint8_t)facing,
                (uint8_t)(THERON_ORIGINAL_COMMAND_MOVE_FORWARD+rel)));
            assert(w->party.leader_x==x && w->party.leader_y==y && w->world_tick==tick);
            party.x_00b4^=1;
            assert(w->object_count<THERON_MAX_OBJECTS);
            Theron_V1_Object *object=&w->objects[w->object_count++];
            memset(object,0,sizeof *object);
            object->dungeon_id=w->current_dungeon; object->level=w->current_level;
            object->x=nx; object->y=ny;
            assert(!theron_v1_scene_motion_commit_floor(&source,w,&live,&party,0,(uint8_t)facing,
                (uint8_t)(THERON_ORIGINAL_COMMAND_MOVE_FORWARD+rel)));
            assert(w->party.leader_x==x && w->party.leader_y==y && w->world_tick==tick);
        }
        assert(found);
    }
    assert(count==16);
    free(w); free(base); free(t);
}
int main(int argc,char **argv)
{
    if (argc!=3) return 77;
    exercise(argv[1],argv[2]);
    puts("source floor commit: 16 facing/command cases passed");
    return 0;
}
