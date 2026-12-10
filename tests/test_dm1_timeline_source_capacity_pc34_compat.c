/* Queue boundary regression for LOADSAVE.C:2040-2064 / F0233:65-66.
 * Original-media campaign coverage establishes the actual PC34 allocation;
 * these inputs isolate its 467-slot admission, ordering and legacy boundary. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "memory_timeline_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL %d %s\n", __LINE__, #x); return 1; } } while (0)

int main(void)
{
    struct TimelineQueue_Compat q = {0}, before, restored;
    struct TimelineEvent_Compat event = {0}, popped;
    unsigned char legacy[TIMELINE_QUEUE_SERIALIZED_SIZE];
    const int sourceCapacity = 100 + 257 + 60 + 50;
    CHECK(sourceCapacity == 467 && sizeof(legacy) == 11272);
    CHECK(F0720c_TIMELINE_GetCapacity_Compat(&q) == 256);
    event.kind = TIMELINE_EVENT_SENSOR_DELAYED;
    event.fireAtTick = 7;
    CHECK(F0721_TIMELINE_Schedule_Compat(&q, &event));
    CHECK(F0720_TIMELINE_Init_Compat(&q, 42));
    CHECK(F0720b_TIMELINE_SetCapacity_Compat(&q, sourceCapacity));
    for (int i = 0; i < sourceCapacity; ++i) {
        event.fireAtTick = (uint32_t)(1000 + sourceCapacity - i);
        event.aux0 = i;
        CHECK(F0721_TIMELINE_Schedule_Compat(&q, &event));
    }
    CHECK(q.count == sourceCapacity);
    before = q;
    CHECK(!F0721_TIMELINE_Schedule_Compat(&q, &event));
    CHECK(!memcmp(&before, &q, sizeof(q)));
    CHECK(!F0720b_TIMELINE_SetCapacity_Compat(&q, 256));
    CHECK(!F0720b_TIMELINE_SetCapacity_Compat(&q, 0));
    CHECK(!F0720b_TIMELINE_SetCapacity_Compat(&q, TIMELINE_QUEUE_STORAGE_CAPACITY + 1));
    CHECK(!memcmp(&before, &q, sizeof(q)));
    memset(legacy, 0xa5, sizeof(legacy));
    CHECK(!F0727_TIMELINE_QueueSerialize_Compat(&q, legacy, sizeof(legacy)));
    for (size_t i = 0; i < sizeof(legacy); ++i) CHECK(legacy[i] == 0xa5);

    /* Live-world hashing must include every event and its source limit,
     * although deferred legacy save export cannot represent this queue. */
    struct GameWorld_Compat *world = F0880_WORLD_AllocDefault_Compat();
    CHECK(world != NULL);
    world->timeline = q;
    uint32_t first = 0, same = 0, changed = 0;
    CHECK(F0891_ORCH_WorldHash_Compat(world, &first));
    CHECK(F0891_ORCH_WorldHash_Compat(world, &same) && first == same);
    CHECK(!memcmp(&before, &world->timeline, sizeof(before)));
    world->timeline.events[sourceCapacity - 1].aux3 ^= 1;
    CHECK(F0891_ORCH_WorldHash_Compat(world, &changed) && changed != first);
    world->timeline = q;
    CHECK(F0720b_TIMELINE_SetCapacity_Compat(&world->timeline, sourceCapacity + 1));
    CHECK(F0891_ORCH_WorldHash_Compat(world, &changed) && changed != first);
    F0883_WORLD_Free_Compat(world);
    free(world);

    for (int i = 0; i < sourceCapacity; ++i) {
        CHECK(F0723_TIMELINE_Pop_Compat(&q, &popped));
        CHECK(popped.fireAtTick == (uint32_t)(1001 + i));
    }
    CHECK(!F0723_TIMELINE_Pop_Compat(&q, &popped));
    CHECK(F0720b_TIMELINE_SetCapacity_Compat(&q, 256));
    event.fireAtTick = 17;
    CHECK(F0721_TIMELINE_Schedule_Compat(&q, &event));
    CHECK(F0727_TIMELINE_QueueSerialize_Compat(&q, legacy, sizeof(legacy)));
    CHECK(legacy[0] == 42 && legacy[1] == 0 && legacy[4] == 1);
    CHECK(F0728_TIMELINE_QueueDeserialize_Compat(&restored, legacy, sizeof(legacy)));
    CHECK(F0720c_TIMELINE_GetCapacity_Compat(&restored) == 256);
    CHECK(restored.count == 1 && restored.events[0].fireAtTick == 17);
    legacy[4] = 1; legacy[5] = 1; /* 257 cannot fit the unchanged wire format. */
    CHECK(!F0728_TIMELINE_QueueDeserialize_Compat(&restored, legacy, sizeof(legacy)));
    puts("PASS source467 queue boundary, complete hashing and unchanged legacy256 format");
    return 0;
}
