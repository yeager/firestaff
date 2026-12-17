#ifndef THERON_V1_SCENE_GROUND_CHAIN_H
#define THERON_V1_SCENE_GROUND_CHAIN_H

#include "theron_v1_scene_ground_write.h"

typedef struct {
    TheronV1SceneGroundWriteSource write;
    uint32_t tag;
} TheronV1SceneGroundChainSource;

/* Return a live physical bank view. Views may alias and must remain valid
 * during the call. A bank is at most 8192 bytes. The caller owns memory. */
typedef bool (*TheronV1SceneGroundBankView)(void *context, uint8_t bank,
                                           TheronV1SceneGroundBank *out);

typedef struct {
    uint16_t handle;
    unsigned followed;
    bool end;
    TheronV1SceneGroundWrite write;
} TheronV1SceneGroundChainResult;

bool theron_v1_scene_ground_chain_read_jp(const uint8_t *, size_t,
    const char *, TheronV1SceneGroundChainSource *);

/* Execute $CDCF..$CDF2 starting with the $5034 result. Only types 0..3
 * and the $FFFE terminator are supported. Each $5179 maps the next record
 * and reads its word; type 3 instead maps and masks byte 2. The mapping
 * callback supplies live RAM, including the $00+$0C table bank. On success
 * mpr3 is the final mapping, or unchanged for an immediate $FFFE.
 * Cycles, missing banks and chains longer than 64 records are rejected.
 * Failure leaves output, mpr3 and bank bytes unchanged. The callback must
 * only expose views and must not mutate memory. Binary arithmetic and
 * the caller's source base ($00) are required. No $CDF4 work is executed. */
bool theron_v1_scene_ground_chain_jp(const TheronV1SceneGroundChainSource *,
    uint8_t base, uint16_t handle, TheronV1SceneGroundBankView, void *context,
    uint8_t *mpr3, TheronV1SceneGroundChainResult *out);
/* US source-bound variants use the US type-table offsets. */
bool theron_v1_scene_ground_chain_read_us(const uint8_t *, size_t,
    const char *, TheronV1SceneGroundChainSource *);
bool theron_v1_scene_ground_chain_us(const TheronV1SceneGroundChainSource *,
    uint8_t base, uint16_t handle, TheronV1SceneGroundBankView, void *context,
    uint8_t *mpr3, TheronV1SceneGroundChainResult *out);
#endif
