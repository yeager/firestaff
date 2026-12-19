#include "nexus_v1_world.h"
#include <assert.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    Nexus_V1_World *before = calloc(1, sizeof(*before));
    Nexus_V1_World *after = calloc(1, sizeof(*after));
    Nexus_V1_Object object = {0};
    size_t size;
    unsigned char *bytes;
    int first, second, third;

    assert(before && after);
    first = nexus_v1_object_place(before, &object);
    second = nexus_v1_object_place(before, &object);
    assert(first > 0 && second > first);
    before->objects[0].linked_id = second;
    before->objects[1].linked_id = first;
    size = nexus_v1_world_serialize_size(before);
    bytes = malloc(size);
    assert(bytes);
    assert(nexus_v1_world_serialize(before, bytes, size) == size);
    assert(nexus_v1_world_deserialize(after, bytes, size) == 0);
    assert(after->objects[0].id == first && after->objects[0].linked_id == second);
    assert(after->objects[1].id == second && after->objects[1].linked_id == first);
    assert(nexus_v1_world_hash(before) == nexus_v1_world_hash(after));
    third = nexus_v1_object_place(after, &object);
    assert(third > 0 && third != first && third != second);
    assert(nexus_v1_world_deserialize(after, bytes, size - 1) != 0);
    /* Two objects must never resolve to the same ID. */
    memcpy(bytes + 62, bytes + 32, 4);
    assert(nexus_v1_world_deserialize(after, bytes, size) != 0);
    /* Legacy worlds with objects lack the IDs needed to resolve links. */
    bytes[4] = 1;
    bytes[5] = 0;
    assert(nexus_v1_world_deserialize(after, bytes, size) != 0);
    free(bytes);
    before->object_count = 0;
    size = nexus_v1_world_serialize_size(before);
    bytes = malloc(size);
    assert(bytes);
    assert(nexus_v1_world_serialize(before, bytes, size) == size);
    bytes[4] = 1;
    bytes[5] = 0;
    assert(nexus_v1_world_deserialize(after, bytes, size) == 0);
    assert(after->object_count == 0);
    free(bytes);
    /* Restored IDs near the limit must not overflow the next allocation. */
    assert(nexus_v1_object_place(before, &object) > 0);
    before->objects[0].id = INT_MAX - 1;
    assert(nexus_v1_timer_add(before, NEXUS_TIMER_ONESHOT, 0, 10, 0, NULL) > 0);
    before->timers[0].id = INT_MAX;
    size = nexus_v1_world_serialize_size(before);
    bytes = malloc(size);
    assert(bytes && nexus_v1_world_serialize(before, bytes, size) == size);
    assert(nexus_v1_world_deserialize(after, bytes, size) == 0);
    assert(after->objects[0].id == INT_MAX - 1 && after->timers[0].id == INT_MAX);
    assert(nexus_v1_object_place(after, &object) > 0);
    assert(nexus_v1_timer_add(after, NEXUS_TIMER_ONESHOT, 0, 10, 0, NULL) > 0);
    free(bytes);
    free(after);
    free(before);
    return 0;
}
