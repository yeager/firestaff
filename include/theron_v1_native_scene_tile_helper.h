#ifndef THERON_V1_NATIVE_SCENE_TILE_HELPER_H
#define THERON_V1_NATIVE_SCENE_TILE_HELPER_H
#include "theron_v1_scene_cold_host.h"
typedef struct {
    uint8_t actor_far_call[7], actor_far_wrapper[0x4d], actor_far_body[0x21], actor_prefix[0x1e], actor_slot[0x113], actor_decode[0x45], actor_extract[0x2e], actor_project[0x2b], actor_bits[0x90], entry[478], trampoline[101], type[7], open_scan[56], open_step[20], kernel[103], projection[95], product[138], divide[73], facing[8], direction[16], pointer[25], builder[55], map3[10], map4[10], reader[9], reader_inner[10], bit[7], split[41], position[23], sprite_clear[27], sprite_far[6];
    uint16_t entry_pc, trampoline_pc, next_pc, gate_pc, family_pc, type_pc, open_scan_pc, kernel_pc, projection_pc, product_pc, divide_pc, facing_pc, direction_pc, pointer_pc, builder_pc, map3_pc, map4_pc, reader_pc, reader_inner_pc, bit_pc, split_pc, position_pc, sprite_clear_pc, sprite_far_pc;
    uint32_t tag;
} TheronV1NativeSceneTileHelperSource;
bool theron_v1_native_scene_tile_helper_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneTileHelperSource *);
typedef enum {
    THERON_NATIVE_TILE_HELPER_INVALID=-1, THERON_NATIVE_TILE_HELPER_STEP,
    THERON_NATIVE_TILE_HELPER_CALL,
    THERON_NATIVE_TILE_HELPER_GATE, THERON_NATIVE_TILE_HELPER_FAMILY,
    THERON_NATIVE_TILE_HELPER_OPEN, THERON_NATIVE_TILE_HELPER_DISPATCH,
    THERON_NATIVE_TILE_HELPER_ROUTE, THERON_NATIVE_TILE_HELPER_FAMILY_CALL,
    THERON_NATIVE_TILE_HELPER_SCAN_RETURN, THERON_NATIVE_TILE_HELPER_TYPE_CALL,
    THERON_NATIVE_TILE_HELPER_TYPE_RETURN, THERON_NATIVE_TILE_HELPER_OPEN_CALL,
    THERON_NATIVE_TILE_HELPER_OPEN_MAPPER, THERON_NATIVE_TILE_HELPER_OPEN_NESTED,
    THERON_NATIVE_TILE_HELPER_OPEN_RETURN, THERON_NATIVE_TILE_HELPER_OPEN_MULTIPLY,
    THERON_NATIVE_TILE_HELPER_OPEN_TAIL, THERON_NATIVE_TILE_HELPER_KERNEL_CALL,
    THERON_NATIVE_TILE_HELPER_KERNEL_RETURN, THERON_NATIVE_TILE_HELPER_PROJECT_DIVIDE,
    THERON_NATIVE_TILE_HELPER_PROJECT_RETURN, THERON_NATIVE_TILE_HELPER_DIVIDE_RETURN, THERON_NATIVE_TILE_HELPER_FACING_CALL,
    THERON_NATIVE_TILE_HELPER_FACING_RETURN, THERON_NATIVE_TILE_HELPER_DIRECTION_CALL,
    THERON_NATIVE_TILE_HELPER_DIRECTION_RETURN, THERON_NATIVE_TILE_HELPER_POINTER_CALL,
    THERON_NATIVE_TILE_HELPER_POINTER_MAP, THERON_NATIVE_TILE_HELPER_POINTER_RETURN, THERON_NATIVE_TILE_HELPER_BUILDER_RETURN,
    THERON_NATIVE_TILE_HELPER_READER_CALL, THERON_NATIVE_TILE_HELPER_READER_BUILDER,
    THERON_NATIVE_TILE_HELPER_READER_RETURN, THERON_NATIVE_TILE_HELPER_BIT_CALL,
    THERON_NATIVE_TILE_HELPER_BIT_RETURN, THERON_NATIVE_TILE_HELPER_SPLIT_CALL,
    THERON_NATIVE_TILE_HELPER_SPLIT_RETURN, THERON_NATIVE_TILE_HELPER_POSITION_CALL,
    THERON_NATIVE_TILE_HELPER_POSITION_RETURN, THERON_NATIVE_TILE_HELPER_SPRITE_CALL,
    THERON_NATIVE_TILE_HELPER_SPRITE_NESTED, THERON_NATIVE_TILE_HELPER_SPRITE_RETURN,
    THERON_NATIVE_TILE_HELPER_SPRITE_FAR_ENTER
} TheronV1NativeSceneTileHelperResult;
/* Execute $5527/$5529, including its inline-byte trampoline and live TDD.
 * CALL has pushed the JSR frame for $5034/$5039. Resume at entry+15
 * after its RTS. GATE has pushed the $50F1/$50F6 frame. Resume at
 * entry+22 after its RTS. FAMILY stops before the family branch with
 * $48/$B9/$47 set. Resume there to OPEN at $55B1/$55AF or
 * DISPATCH at $562B/$5629. Resume DISPATCH to ROUTE at the next
 * ground/object/external/finish boundary or FAMILY_CALL with a live JSR
 * frame. Resume OPEN or ROUTE through the shared scan prefix until
 * FAMILY_CALL or SCAN_RETURN. The latter consumes the tile helper frame.
 * TYPE_CALL enters the source type decoder; TYPE_RETURN restores the
 * scan caller. OPEN_NESTED enters the directional step, OPEN_MULTIPLY
 * enters $5B0D/$5B0F, and OPEN_TAIL enters the source tile kernel.
 * Caller owns clocks/IRQ.
 * The trampoline also restores its saved bytes on the eventual square RTS.
 * Supported TDD lengths are three and six bytes (35 and 53 cycles). */
TheronV1NativeSceneTileHelperResult theron_v1_native_scene_tile_helper_step(
    const TheronV1NativeSceneTileHelperSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *);
#endif
