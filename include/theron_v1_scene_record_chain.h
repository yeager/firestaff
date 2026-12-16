#ifndef THERON_V1_SCENE_RECORD_CHAIN_H
#define THERON_V1_SCENE_RECORD_CHAIN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint16_t selected_handle;
    uint16_t descriptor_address;
    uint16_t packed;
    uint8_t descriptor_bank;
    uint8_t followed;
} TheronV1SceneRecordReceipt;

/* Resolve the JP $CBCB chain from a caller-owned $36/$37 handle to
 * the first type-2 descriptor, then execute the bounded $CBE4/$CBEE
 * record-bounds path. $5034's coordinate lookup and $BA selection remain
 * caller-owned. $00 must be $68. Only the authenticated JP layout is
 * supported. Failure leaves table and receipt unchanged. */
bool theron_v1_scene_record_bounds_from_handle_jp(const uint8_t *track,
    size_t size, const char *md5, uint16_t handle, uint8_t stage_offset,
    uint8_t *table, size_t table_size, TheronV1SceneRecordReceipt *receipt);

#endif
