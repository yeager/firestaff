#ifndef THERON_V1_SCENE_LOOKUP_FINISH_H
#define THERON_V1_SCENE_LOOKUP_FINISH_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef struct { uint32_t tag; bool jp; } TheronV1SceneLookupFinishSource;
bool theron_v1_scene_lookup_finish_read(const uint8_t *,size_t,const char *,
    TheronV1SceneLookupFinishSource *);
/* Enter $A686 with live RAM. Only zero $57/$58, zero $27B1..$27B3
 * and $27AF/$27B0=$FFFF are supported. saved_pointer is the $01/$02
 * value stacked by $5981 at $A61D entry. Apply $27C3 and the $59A3
 * return stores. CPU stack and flags remain caller-owned. Failure
 * leaves RAM and next_pc unchanged. Binary arithmetic is required. */
bool theron_v1_scene_lookup_finish(const TheronV1SceneLookupFinishSource *,
    uint8_t *ram,size_t size,uint16_t saved_pointer,bool decimal_mode,
    uint16_t *next_pc);
#endif
