#ifndef THERON_V1_SCENE_COLD_DETACH_JP_H
#define THERON_V1_SCENE_COLD_DETACH_JP_H

#include "theron_v1_scene_ground_chain.h"
#include "theron_v1_scene_object_detach.h"

typedef struct {
    TheronV1SceneObjectDetachSource detach;
    uint32_t tag;
} TheronV1SceneColdDetachSource;

typedef struct {
    uint16_t restored_handle, predecessor, predecessor_address, candidate_address;
    uint8_t predecessor_bank, candidate_bank;
} TheronV1SceneColdDetachResult;

bool theron_v1_scene_cold_detach_read_jp(const uint8_t *, size_t, const char *,
    TheronV1SceneColdDetachSource *);

/* Bounded $6E:CA9A..CC80 non-head type-6 path. ground is the live $504B
 * result for the candidate's square, and candidate is the original $36/$37
 * word including position bits. The caller establishes the square and
 * supplies live physical bank views. Only a type-3 ground head, type-6
 * links, and a candidate whose next word is $FFFE are supported.
 *
 * The source writes the predecessor's next word low then high at $CC56/
 * $CC5B, then writes $FFFE to the candidate at $CC79/$CC7E. On success
 * mpr3 is the candidate bank and the original handle is restored. The
 * head/tile-flag branch and other scratch effects are not modeled.
 * Failure leaves banks, mpr3 and output unchanged. Views may alias and
 * must remain valid; the callback must not mutate memory. Output and mpr3
 * must not alias bank storage. The host rejects cycles and >64 links. */
bool theron_v1_scene_cold_detach_jp(const TheronV1SceneColdDetachSource *,
    uint8_t base, uint16_t ground, uint16_t candidate,
    TheronV1SceneGroundBankView, void *context, uint8_t *mpr3,
    TheronV1SceneColdDetachResult *out);
#endif
