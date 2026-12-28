#ifndef NEXUS_V1_SCENE_DEPTH_BUCKET_H
#define NEXUS_V1_SCENE_DEPTH_BUCKET_H

#include <stdint.h>
#include <stddef.h>
#include "nexus_v1_dungeon.h"
#include "nexus_v1_scene_projected_candidates.h"
/* Apply the bounds context stores at SH-2 06089190..060891C8.
 * The scene pointers at 060970A0..060970B0 must already be published. */
int nexus_v1_scene_bounds_context_initialize(uint8_t *ram, size_t size, int verified);
/* Publish the two face-work modes and callbacks at 06089DA8..06089DE6. */
int nexus_v1_scene_bounds_face_modes_initialize(uint8_t *ram, size_t size,
    int verified, uint32_t node_address);
/* Select the signed camera depth before conversion to a bucket. */
int nexus_v1_scene_depth_select(const int32_t depths[4], uint16_t face_flags,
    uint32_t mode, int32_t *selected);
int nexus_v1_scene_depth_shift(int32_t minimum, int32_t maximum,
    int32_t base, int32_t *shift);
/* Initialize the scene depth accumulator and bucket shift from the pool
 * count at 060951bc, as SH-2 06089078..060890da does. */
/* Execute the shade-buffer setup prefix of 060894D0. A pending pool
 * allocation selects the active Gouraud base and initializes both face work
 * records. With no pending allocation the prefix leaves RAM unchanged. */
int nexus_v1_scene_render_prepare_shade(uint8_t *work_ram_high, size_t size, int verified);

int nexus_v1_scene_depth_begin(uint8_t *ram, size_t size, int verified);
/* Build the two local bounds nodes and their auxiliary records at the
 * beginning of 06089EAC. Addresses refer to the 1 MiB high work RAM.
 * The context contains the source pointers at offsets 20 through 36.
 * Unwritten record fields are preserved. Output spans must be disjoint
 * from each other and from the source and context. Failure leaves RAM unchanged. */
int nexus_v1_scene_bounds_prepare(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, uint32_t context_address, uint32_t argument5,
    uint32_t argument6);
/* Register the second bounds node as the interrupt callback and identify
 * the first direct call at 06089D7C..06089DA0. The caller delivers the
 * notification to 21000000 and services the hardware wait before advancing
 * to the face-flag pass. The callback may run during the direct call. */
typedef struct Nexus_V1_SceneBoundsBatch {
    uint32_t target, direct_node, callback_node;
    uint16_t notification;
} Nexus_V1_SceneBoundsBatch;
/* Register the direct and interrupt face-work records at 06089DE8..06089DEC. */
int nexus_v1_scene_bounds_register_face_work(uint8_t *ram, size_t size,
    int verified, Nexus_V1_SceneBoundsBatch *batch);
int nexus_v1_scene_bounds_register_batch(uint8_t *ram, size_t size, int verified,
    uint32_t preparation_context, int face_flags, Nexus_V1_SceneBoundsBatch *batch);
/* Resolve the node and two matrix-stack arguments passed to 06089D4C by
 * the call sites at 06089554 and 06089C62. The byte at 060971D7 selects
 * the stack slot using the SH-2 signed-byte offset. */
typedef struct {
    uint32_t node, argument5, argument6;
} Nexus_V1_SceneBoundsCall;
int nexus_v1_scene_bounds_call_from_work_ram(const uint8_t *ram, size_t size,
    int verified, Nexus_V1_SceneBoundsCall *call);
/* Resolve the optional bounds callback at 06089DFE..06089E2C.
 * The frame supplies the R9 record and the word at the caller's stack
 * pointer. A skipped callback is a successful result with invoke == 0. */
typedef struct {
    uint32_t target, argument4, argument5, argument6, argument7;
    int invoke;
} Nexus_V1_SceneBoundsDispatch;
int nexus_v1_scene_bounds_dispatch(const uint8_t *ram, size_t size, int verified,
    uint32_t context_address, uint32_t frame_address, uint32_t stack_word,
    Nexus_V1_SceneBoundsDispatch *dispatch);
/* Store the signed lower and upper endpoint selections at 060970C0/C4,
 * matching 060899E32..060899E8C. The caller supplies the two lower
 * candidates and the two upper candidates from the live traversal. */
int nexus_v1_scene_depth_store_endpoints(uint8_t *ram, size_t size, int verified,
    int32_t lower_a, int32_t lower_b, int32_t upper_a, int32_t upper_b);
/* Read the two live transformed bounds records at 06096924 and 06096954
 * and execute the endpoint selection. The caller establishes the traversal
 * boundary at which these records have been populated. */
int nexus_v1_scene_depth_store_node_endpoints(uint8_t *ram, size_t size, int verified);
/* Reproduce the renderer context and face-work stores at 060899BC..06089A78.
 * The caller supplies live SH-2 working values in the RAM image.
 * Unwritten context fields are preserved. Failure leaves RAM unchanged. */
int nexus_v1_scene_context_initialize(uint8_t *ram, size_t size, int verified);
/* Execute 06089968..06089A40. Copy the completed endpoints or the
 * override bounds at 060970B8/BC into the renderer bounds, reset the
 * accumulator and publish the context. */
int nexus_v1_scene_context_finalize(uint8_t *ram, size_t size, int verified);
/* SH-2 0608f16c..0608f35e. The four signed camera depths are
 * 16.16 words. visibility is the 0608ef92 packed flag. mode is the
 * explicit batch override at state+40, face_flags is source face+8.
 * near_depth, shift and bucket_count are render state +0/+4/+8.
 * Returns 1 for a bucket, 0 for a culled face or invalid arguments.
 * Screen clipping and command admission are separate operations. */
int nexus_v1_scene_depth_bucket(const int32_t depths[4], uint32_t visibility,
    int backfaces_enabled, uint16_t face_flags, uint32_t mode,
    int32_t near_depth, int32_t shift, uint32_t bucket_count, uint32_t *bucket);
/* Gather the four entry-local camera Z words in source face order.
 * The camera workspace must retain the original SH-2 partial writes.
 * Returns zero for invalid indices or a culled face, leaving bucket unchanged. */
int nexus_v1_scene_face_depth_bucket(const Nexus_V1_DgnStructure3Face *face,
    const Nexus_V1_DgnStructure3Vector *camera, size_t vertex_count,
    uint32_t visibility, int backfaces_enabled, uint32_t mode,
    int32_t near_depth, int32_t shift, uint32_t bucket_count, uint32_t *bucket);
/* Append a command index to a bucket, matching 0608f328..0608f35e.
 * heads/tails use signed 16-bit indices and -1 for an empty head.
 * links is the command link-word array. Existing links remain untouched
 * except for the previous tail. All arrays are caller initialized. */
int nexus_v1_scene_bucket_append(int16_t *heads, int16_t *tails,
    size_t bucket_count, int16_t *links, size_t command_count,
    uint32_t bucket, uint32_t command);
/* SH-2 0608f226..0608f2xx depth lighting configuration.
 * The table base is a VDP1 VRAM word address in units of eight bytes. */
typedef struct {
    int32_t depth_bias;
    uint16_t table_base;
} Nexus_V1_SceneShadeState;

/* Return the raw R11 lighting index at 0608F2F4. The source reverses the
 * visibility byte for accepted backfaces before calculating the index. */
int nexus_v1_scene_shade_index(uint32_t visibility, const int32_t depths[4],
    int32_t depth_bias, uint32_t *index);

/* Compute the per-face Gouraud table address using the retained visibility
 * and camera depths. The caller binds the lighting state to this scene. */
int nexus_v1_scene_shade_table(uint32_t visibility, const int32_t depths[4],
    const Nexus_V1_SceneShadeState *state, uint16_t *table);

typedef struct {
    uint32_t node_index, face_index, visibility;
    int generated_grid, floor_texture, flat, clipped_submission;
    unsigned submission_pass;
    int32_t camera_depths[4];
    Nexus_V1_DgnStructure3Face face;
    Nexus_V1_SceneTextureFace texture;
} Nexus_V1_SceneQueuedFace;

typedef struct {
    int16_t *heads, *tails, *links;
    Nexus_V1_SceneQueuedFace *faces;
    size_t bucket_count, capacity, count;
} Nexus_V1_SceneDrawQueue;

/* Initialize caller-owned arrays, then append projected textured faces in
 * source order. Within each bucket the two SH-2 face passes retain source
 * order. The caller supplies the SH-2 depth state and node identity.
 * The queue retains face and command values across projection workspace reuse.
 * Append failure leaves the queue unchanged. Bucket traversal and submission
 * remain the caller's responsibility. */
int nexus_v1_scene_draw_queue_init(Nexus_V1_SceneDrawQueue *queue,
    int16_t *heads, int16_t *tails, size_t buckets, int16_t *links,
    Nexus_V1_SceneQueuedFace *faces, size_t capacity);
int nexus_v1_scene_draw_queue_append(Nexus_V1_SceneDrawQueue *queue,
    uint32_t node_index, size_t vertex_count, size_t face_count,
    const Nexus_V1_SceneNodeProjectionBuffers *projection,
    const Nexus_V1_SceneFaceCandidate *candidates, int backfaces_enabled,
    uint32_t mode, int32_t near_depth, int32_t shift);
/* Apply the bounded VDP1 pool switch at 06083572. The selected pool
 * record and its VDP1 bus address must belong to this verified scene.
 * Invalid input leaves both memory images unchanged. */
int nexus_v1_scene_select_render_pool(uint8_t *ram, size_t ram_size,
    uint8_t *vram, size_t vram_size, uint16_t argument, int verified);

#endif
