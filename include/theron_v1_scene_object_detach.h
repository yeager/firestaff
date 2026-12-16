#ifndef THERON_V1_SCENE_OBJECT_DETACH_H
#define THERON_V1_SCENE_OBJECT_DETACH_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct { uint32_t tag; } TheronV1SceneObjectDetachSource;
/* Handle retains its two position bits. next is the unmodified linked-list word. */
typedef struct { uint16_t handle, next; } TheronV1SceneObjectLink;
typedef struct { size_t predecessor, candidate; uint16_t successor; } TheronV1SceneObjectDetachReceipt;

bool theron_v1_scene_object_detach_read_jp(const uint8_t *, size_t, const char *,
    TheronV1SceneObjectDetachSource *);
/* Bounded $CBAA non-head removal. Caller supplies a validated target square's
 * ground reference and a mutable snapshot of its linked records. No map flags,
 * bank registers, scratch RAM or placement side effects are modeled. Only
 * type 6, non-head, reachable candidates are supported. Failure changes nothing.
 * On success the predecessor receives the candidate's raw next word, then
 * the candidate receives $FFFE, matching $CC2B/$CC70 store order. */
bool theron_v1_scene_object_detach_jp(const TheronV1SceneObjectDetachSource *,
    uint16_t ground, uint16_t candidate, TheronV1SceneObjectLink *, size_t,
    TheronV1SceneObjectDetachReceipt *);
#endif
