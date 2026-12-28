#ifndef NEXUS_V1_TITLE_SCENE_INITIAL_H
#define NEXUS_V1_TITLE_SCENE_INITIAL_H

#include "nexus_v1_scene_depth_bucket.h"
#include "nexus_v1_scene_vdp1_raster.h"

/* Apply the viewport stores at 06010FB8..06010FF6. */
int nexus_v1_title_initial_viewport(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified);
/* Install the supplied entry state and the title dispatcher startup flags. */
int nexus_v1_title_initial_dispatch(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t entry_state);

typedef struct {
    Nexus_V1_SceneClipBounds bounds;
    int32_t light_vector[3];
    int32_t depth_bias;
} Nexus_V1_TitleSceneInitialConstants;

typedef struct {
    int32_t depth_min, depth_max, scale_x, scale_y, dividend_x, dividend_y;
    uint32_t mode;
} Nexus_V1_TitleInitialProjection;

typedef struct {
    uint32_t pose, angle_target, source, height;
} Nexus_V1_TitleInitialPosePointers;

/* Load the authenticated Saturn program and execute its entry-time BSS
 * clear. Memory outside the loaded image and clear range is preserved.
 * This does not initialize relocated level data or later game state. */
int nexus_v1_title_initial_boot_program(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size);

/* Stage the title level's terrain header and grid for the initial pose
 * calculation. The caller owns the allocation at level_address. Other
 * level sections are not initialized by this operation. */
int nexus_v1_title_initial_stage_terrain(const uint8_t *dm, size_t dm_size,
    const uint8_t *dgn, size_t dgn_size, uint8_t *ram, size_t ram_size,
    uint32_t level_address);

/* Apply the title-mode-zero control stores at 060110E2..0601111E.
 * The caller supplies the existing 20-byte control record. Unwritten bytes
 * retain their values. Failure leaves the record unchanged. */
int nexus_v1_title_initial_control(const uint8_t *dm, size_t dm_size,
    uint8_t *control, size_t control_size);

/* Construct the position argument passed through 06021076..06021098.
 * Bytes 5..7 of the caller's stack record are retained. The control record
 * and destination must be separate. */
int nexus_v1_title_initial_position(const uint8_t *dm, size_t dm_size,
    const uint8_t *control, size_t control_size, uint8_t *position, size_t position_size);

/* Resolve the zero-index title setup's initial global pointers from DM.BIN.
 * The caller establishes that the setup ran. This does not initialize the
 * source object's fields or establish its current ownership. */
int nexus_v1_title_initial_pose_pointers(const uint8_t *dm, size_t size,
    Nexus_V1_TitleInitialPosePointers *output);

/* Apply the four pointer stores after the title slot allocator returns.
 * The caller supplies its actual return address and owns the RAM image.
 * This operation leaves the allocator and slot contents untouched. */
int nexus_v1_title_initial_pose_pointers_apply(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t allocated_slot);

/* Finish 0601F5A0..0601F602 for the zero-flag position path.
 * The slot must contain the position fields used by the coordinate conversion
 * at slot + 40. The slot initializer may have changed other fields.
 * The caller owns the live RAM and the angle passed to 0601F584.
 * Failure leaves RAM unchanged. */
int nexus_v1_title_initial_pose_publish(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t allocated_slot,
    const uint8_t *position, size_t position_size, uint16_t angle);

/* Execute the slot initializer's stores before its first external call.
 * index and angle are the caller's R6 and R7 values. Untouched slot bytes
 * and external allocator effects remain owned by the caller. */
int nexus_v1_title_slot_initialize_prefix(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t slot,
    uint32_t index, uint32_t angle);

/* Resolve the zero-index allocator branch and apply its initializer prefix.
 * The active code and allocator literals must match DM.BIN. The caller owns
 * the RAM image and must perform the subsequent external calls before
 * publishing the pose pointers. Failure leaves RAM and slot unchanged. */
int nexus_v1_title_zero_slot_prepare(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t angle, uint32_t *slot);

/* Copy the five position words at 06018968..0601897A for index zero.
 * The caller supplies the live R5 source address and allocated slot.
 * The subsequent external call is outside this operation. */
int nexus_v1_title_slot_copy_position(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t slot, uint32_t source);

/* Resolve the slot's terrain height through the active LEV00 grid.
 * The live grid's relevant fields must match the authenticated level.
 * Writes only slot + 56 on success. */
int nexus_v1_title_slot_resolve_height(const uint8_t *dm, size_t dm_size,
    const uint8_t *dgn, size_t dgn_size, uint8_t *ram, size_t ram_size,
    int verified, uint32_t slot);

/* Finish the zero-index slot after the terrain-height call returns.
 * The caller owns the slot and establishes the completed call boundary. */
int nexus_v1_title_slot_finish_zero(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t slot);

/* Execute the supported zero-index slot initialization as one transaction.
 * The caller supplies the live position source and active level. This does
 * not publish the later pose pointers. */
int nexus_v1_title_slot_initialize_zero(const uint8_t *dm, size_t dm_size,
    const uint8_t *dgn, size_t dgn_size, uint8_t *ram, size_t ram_size,
    int verified, uint32_t source, uint32_t angle, uint32_t *slot);

/* Execute the title-mode-zero control, position, slot and pose setup.
 * The caller owns an initialized level and supplies the live stack address
 * of the 20-byte position argument. The stack bytes not written by the
 * original code are retained. Failure leaves RAM unchanged. */
int nexus_v1_title_initial_pose_setup(const uint8_t *dm, size_t dm_size,
    const uint8_t *dgn, size_t dgn_size, uint8_t *ram, size_t ram_size,
    int verified, uint32_t position_address);

/* Reproduce the title caller at 060116ba..060116cc. The root word is
 * the runtime word at 06049b04, which the caller passes to both axes.
 * The caller must establish its ownership. Failure leaves output unchanged. */
int nexus_v1_title_initial_projection(const uint8_t *dm, size_t size,
    uint16_t root_word, Nexus_V1_TitleInitialProjection *output);

/* Read the initial root word directly from DM.BIN at 06049b04 and
 * reproduce the title projection. Runtime writes may supersede this value. */
int nexus_v1_title_initial_projection_from_dm(const uint8_t *dm, size_t size,
    Nexus_V1_TitleInitialProjection *output);

/* Check the projection globals at the initial title caller boundary. The
 * caller establishes the timing and ownership of the supplied work RAM. */
int nexus_v1_title_initial_projection_matches_ram(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified);

/* Apply the title caller's projection globals to an owned high work RAM
 * image at the established initialization boundary. DM.BIN must be a
 * separate immutable source. Failure leaves RAM unchanged. */
int nexus_v1_title_initial_projection_apply(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified);

/* Project the initial title-mode-zero NBG0 zoom call at 06040388.
 * The caller establishes the mode-zero initialization boundary. Registers
 * use Saturn bus byte order. Other screen state and game bookkeeping remain
 * independently owned. Failure leaves the register image unchanged. */
int nexus_v1_title_initial_nbg0_zoom(const uint8_t *dm, size_t dm_size,
    uint8_t *registers, size_t registers_size);

/* Apply the state-three NBG0 unit zoom call at 06038B30.
 * The VDP2 shadow and dirty-bank fields are updated in owned work RAM. */
int nexus_v1_title_state3_nbg0_zoom(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified);

/* Apply 06038910(0, 0, 0) to the NBG0 scroll shadow. */
int nexus_v1_title_state3_nbg0_scroll_reset(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified);

#define NEXUS_V1_TITLE_NBG1_MAP_BYTES 0x4000u
#define NEXUS_V1_TITLE_NBG2_MAP_BYTES 0x4000u
/* Apply 060380BC to one normal background in a complete VDP2 VRAM image. */
int nexus_v1_title_normal_map_initialize(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified, unsigned layer,
    uint8_t *vram, size_t vram_size);
/* Apply the complete 06038108 map initialization, including the fourth map. */
int nexus_v1_title_maps_initialize(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified, uint8_t *vram, size_t vram_size);
/* The VDP2 initializer and state three both call 060380BC with layer one. */
int nexus_v1_title_nbg1_map_initialize(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified, uint8_t *map, size_t map_size);

/* Project 060380BC(1, 0, 0). The caller also clears 64 bytes at
 * VDP2 VRAM 0x20000 when applying the resulting map at 0x5C000. */
int nexus_v1_title_state3_nbg1_map(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified,
    uint8_t *map, size_t map_size);

/* Apply the state-three VDP2 color-control call 06085E94(0x104, 0). */
int nexus_v1_title_state3_color_control(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified);

/* Apply 0602DA98(-123) to the 64-entry active sound table. */
int nexus_v1_title_state3_sound_stop(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified);

/* Execute the bounded title zoom tick at 0604087A..060408D4.
 * The caller establishes the active title state and owns the scale and
 * register image. Register writes use the incoming scale. Failure leaves
 * both outputs unchanged. The supported scale range is 1.0 through 1.5078125.
 */
int nexus_v1_title_zoom_tick(const uint8_t *dm, size_t dm_size,
    uint32_t scale, uint32_t ticks, uint8_t *registers, size_t registers_size,
    uint32_t *next_scale);

/* Apply the same tick to owned high work RAM and its VDP2 shadows.
 * The caller establishes the active title state, the camera state
 * and initialized zoom display flag. A signed input sample above 36 skips
 * the zoom at 0604085A..06040860. A skipped or invalid tick returns zero and
 * leaves RAM unchanged. The resulting shadows can be consumed by
 * nexus_v1_vdp2_scene_registers_from_shadow. */
int nexus_v1_title_zoom_tick_apply(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t ticks, int16_t camera_word);

/* Execute the zoom tick and the following transition through 060408F8.
 * The caller establishes the active source path, initialized display flag
 * and zero R13. The transition occurs for a signed sample at most 32 when
 * the gate at 06082D18 equals one. Processing at 060408FA remains separate.
 * A skipped or invalid tick leaves RAM unchanged and returns zero. */
int nexus_v1_title_zoom_step_apply(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t ticks, int16_t camera_word);

/* Read the signed word at (*(uint32_t *)06064564) + 2, as used by
 * 06040856 and 060408D6. Invalid pointers leave the output unchanged. */
int nexus_v1_title_zoom_camera_word_from_work_ram(
    const uint8_t *ram, size_t ram_size, int16_t *word);

/* Calls made by the bounded state-two path. Execute their display effects
 * in source order. */
typedef enum {
    NEXUS_V1_TITLE_STATE2_FADE = 0x06038d60,
    NEXUS_V1_TITLE_STATE2_RESET_SPRITE_PRIORITIES = 0x060388cc,
    NEXUS_V1_TITLE_STATE2_ENABLE_NORMAL = 0x06038794,
    NEXUS_V1_TITLE_STATE2_DISABLE_NORMAL = 0x060387f4,
    NEXUS_V1_TITLE_STATE2_CLEAR_SPRITE_PRIORITIES = 0x06038908,
    NEXUS_V1_TITLE_STATE2_MAP_UPLOAD = 0x0603f5ee
} Nexus_V1_TitleState2Call;

typedef struct {
    Nexus_V1_TitleState2Call call;
    uint32_t r4, r5;
} Nexus_V1_TitleState2Event;

typedef struct {
    uint32_t call, r4, r5, r6;
    unsigned arguments;
} Nexus_V1_TitleState0Event;

typedef int (*Nexus_V1_TitleState0ApplyCall)(void *context,
    const Nexus_V1_TitleState0Event *event, uint8_t *staged, size_t ram_size);

/* Resolve the first call after the frame loop returns to 0601107E.
 * A zero call means the outer loop resumes without an intervening call.
 * For state four, the return from 060319A0 feeds the remaining tests
 * for states three, five and eight. */
int nexus_v1_title_outer_dispatch_call(const uint8_t *dm, size_t dm_size,
    uint32_t source_state, Nexus_V1_TitleState0Event *event);

/* Project the 06040150 frame prefix before dispatching a title state.
 * probe_result is the return value of 0601EC24 when called. The callback
 * executes the service, probe and stop calls in source order. It may modify
 * staged RAM. Failure leaves RAM and triggered unchanged. */
int nexus_v1_title_outer_prelude_apply(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t ticks,
    int probe_result, Nexus_V1_TitleState0ApplyCall call, void *context,
    int *triggered);

typedef struct {
    Nexus_V1_TitleState0Event events[9];
    size_t count;
    int processed;
} Nexus_V1_TitleState0Plan;

/* Apply the direct stores in 060402C6..0604032E. The caller establishes
 * the state-zero branch after the preceding frame services. Execute the
 * returned calls in order before publishing the staged RAM. arguments bits
 * 0, 1 and 2 identify known R4, R5 and R6 values. External effects remain
 * the caller's responsibility. Failure leaves RAM and plan unchanged. */
int nexus_v1_title_state0_step(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, Nexus_V1_TitleState0Plan *plan);

/* Apply the direct reset stores of 06024248. The caller must then invoke
 * 06023CD8 with R4 zero and the stack argument 06046CA8. */
int nexus_v1_title_event_queue_reset(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified);

/* Resolve the resource table entry searched by 060285DC. The result is
 * the table base plus the entry offset and eight, with 32-bit wrapping.
 * The table must reside in the supplied high WRAM. A missing entry or
 * invalid table leaves the output unchanged. */
int nexus_v1_title_resource_lookup(const uint8_t *ram, size_t ram_size,
    int verified, uint32_t tag, uint32_t index, uint32_t category,
    uint32_t *address_out);

/* Apply the descriptor and pointer stores made by 0602273E. */
int nexus_v1_title_initial_vram_descriptor(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified);

/* Apply the 0601FB20 sound queue initialization. */
int nexus_v1_title_initial_sound_queue(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified);

/* Apply the title's 06085E94 color-ratio call with mask 0x104 and
 * value 31 to the VDP2 shadow. */
int nexus_v1_title_initial_color_ratio(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified);

/* Apply the direct stores preceding the title sound dispatch at 0603F690.
 * The caller then dispatches 21 with the record address 06082D3C. */
int nexus_v1_title_initial_sound_record(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t command, uint32_t argument);

/* Build the eight-byte transport packet for the admitted title record.
 * The caller owns delivery and its return status. */
int nexus_v1_title_initial_sound_packet(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified, uint8_t *packet, size_t packet_size);

/* Dispatch 21 through 06020C78 and 0601FB3A into the first free 8-byte
 * transport slot. A full queue returns slot -1 for the source error report.
 * Invalid records leave RAM and slot unchanged. */
int nexus_v1_title_initial_sound_enqueue(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, int *slot);

/* Pack the active transport entries in source order using 06021582.
 * Count is the number of eight-byte records. Insufficient capacity leaves
 * both outputs unchanged. The source queue is read without modification. */
int nexus_v1_title_transport_pack(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified,
    uint8_t *packets, size_t capacity, size_t *count);

/* Query and append to the 64-entry source sound request table at 06079B50.
 * The append supports the source path with a 16-bit final argument. A full
 * table reports slot -1 and leaves RAM unchanged. */
int nexus_v1_title_sound_queue_contains(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified, uint32_t command, int *found);
int nexus_v1_title_sound_queue_append(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t command,
    uint32_t argument, uint32_t mode, uint32_t value, int *slot);

/* Advance source state nine for the disabled sound-service profile.
 * The source's queued sound requests remain in work RAM. An enabled service
 * requires transport integration and is rejected without modifying RAM. */
int nexus_v1_title_state9_step(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, int *processed);
/* Advance state ten after the exit sound clears. The renderer operates on
 * staged RAM and failure leaves the original image unchanged. */
int nexus_v1_title_state10_step(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, int *processed,
    Nexus_V1_TitleState0ApplyCall call, void *context);
/* Advance state eleven. The callback executes the source renderer call on
 * staged RAM when the sound wait completes. Queue service must be disabled
 * for that transition. Failure leaves RAM unchanged. */
int nexus_v1_title_state11_step(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, int *processed,
    Nexus_V1_TitleState0ApplyCall call, void *context);

/* Clear the VDP2 rectangle described by the active 060795B0 record.
 * The caller supplies the separate bus-order VRAM image. */
int nexus_v1_title_initial_vram_clear(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified, uint8_t *vram, size_t vram_size);

/* Finish 0603F644 for the title's 512-byte NBG0 descriptor. The caller owns
 * the allocator side effects. The authenticated TITL record is copied into
 * separate bus-order VRAM. Failure leaves VRAM unchanged. */
int nexus_v1_title_initial_titl_load(const uint8_t *dm, size_t dm_size,
    const uint8_t *title_bin, size_t title_size, const uint8_t *ram, size_t ram_size,
    int verified, uint8_t *vram, size_t vram_size);

/* Execute the state-zero branch in source order. The callback applies each
 * external call to staged RAM and returns nonzero on success. It must not
 * publish effects outside that RAM. Failure leaves the supplied RAM unchanged.
 * The caller owns hardware and resource effects represented by the calls. */
int nexus_v1_title_state0_apply(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified,
    Nexus_V1_TitleState0ApplyCall call, void *context, int *processed);

typedef struct {
    Nexus_V1_TitleState2Event events[5];
    size_t count;
    int processed;
} Nexus_V1_TitleState2Plan;

/* Apply the source's state-two RAM stores and return its ordered external
 * calls. The caller establishes the active path and the R9 mask. Arguments
 * are meaningful for FADE (R4/R5), ENABLE/DISABLE_NORMAL (R4) and SOUND (R4).
 * External effects remain the caller's responsibility. Failure leaves RAM
 * and the plan unchanged. */
int nexus_v1_title_state2_step(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t ticks, uint32_t mask,
    Nexus_V1_TitleState2Plan *plan);

/* Execute the sprite-priority shadow writes of a state-two reset or clear
 * event. The caller executes events in the returned order. Other shadow
 * bits remain unchanged. Failure leaves RAM unchanged. */
int nexus_v1_title_state2_sprite_priorities(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, Nexus_V1_TitleState2Call call);

/* Initialize the observed title fade profiles. This applies the descriptor and
 * VDP2 color-offset shadows. Subsequent fade ticks remain separate.
 * Unsupported mode or duration leaves RAM unchanged. */
int nexus_v1_title_state2_fade(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t mode, uint32_t duration);

/* Advance the four title sprite animation descriptors at 0603EBF0.
 * Active frame pointers must address aligned work-RAM words outside the
 * descriptor table. Invalid pointers leave RAM unchanged. */
int nexus_v1_title_sprite_tick(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified);

/* Advance the active title fade descriptor and its color-offset shadows.
 * The caller handles the following sprite update at 0603EBF0 separately.
 * Other animation and fade work must be inactive. Unsupported descriptors
 * leave RAM unchanged. A completed fade sets its mode to zero. */
int nexus_v1_title_fade_advance(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified);

/* Apply the normal-background enable or disable call for the two verified
 * retail title configurations. The source configuration and VRAM mode must
 * match the supported profile. Failure leaves RAM unchanged. */
int nexus_v1_title_state2_normal_display(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, Nexus_V1_TitleState2Call call,
    unsigned layer);

/* State three waits for the active fade, then requests three TITL
 * resource regions and the following source calls. Resource requests
 * represent the load, region lookup and copy as one operation. */
typedef struct {
    uint32_t call, r4, r5, r6;
} Nexus_V1_TitleState3Event;

typedef struct {
    Nexus_V1_TitleState3Event events[13];
    size_t count;
    int processed;
} Nexus_V1_TitleState3Plan;

/* Apply the state-three control stores and return ordered external effects.
 * A TITL event uses r4 for the resource ID and r5/r6 for the two
 * region values. The caller must complete all effects before publishing the
 * transition. A pending fade leaves the state unchanged. */
int nexus_v1_title_state3_step(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, Nexus_V1_TitleState3Plan *plan);

/* Queue the state-three sound command (32, 31) through the retail
 * 64-entry command queue. The descriptor is updated even if the queue
 * is full. A nonnegative slot identifies the queued command. A slot of
 * minus one requires the caller to deliver the source error log. */
int nexus_v1_title_state3_sound(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, int *slot);

/* State four waits for the title timer. On signed timeout it requests
 * outer state eight at 06064634. The source leaves state four intact. */
int nexus_v1_title_state4_step(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t ticks, int *processed);

/* State five waits for the fade to finish. The callback owns the sound
 * initialization and display changes on staged RAM.
 * The queue reset requires the disabled sound-service profile. */
int nexus_v1_title_state5_step(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, int *processed,
    Nexus_V1_TitleState0ApplyCall call, void *context);

/* State six waits for the sound transition and fade, then initializes
 * the next source fade on staged RAM. */
int nexus_v1_title_state6_step(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, int *processed);

/* State seven returns to title initialization after the fade completes.
 * The sound request is placed in the retail packet queue. */
int nexus_v1_title_state7_step(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, int *processed);

/* State twelve advances the signed timer and handles the title confirmation
 * input. The probe result is the result of source call 0601EC24 when the
 * pending word is zero. Only event 06024B44 has a specified R4 argument.
 * Complete the ordered effects before publishing the updated RAM. */
typedef struct {
    uint32_t call, r4;
} Nexus_V1_TitleState12Event;

typedef struct {
    Nexus_V1_TitleState12Event events[4];
    size_t count;
    int processed;
} Nexus_V1_TitleState12Plan;

/* Apply the bounded menu selection and disabled-sound queue operations
 * returned by state twelve. Unsupported calls leave RAM unchanged. */
int nexus_v1_title_state12_local_effect(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t call, uint32_t argument);

int nexus_v1_title_state12_step(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t ticks,
    uint16_t buttons, int probe_result, Nexus_V1_TitleState12Plan *plan);

/* Copy an authenticated MAPD record to a caller-owned high-RAM allocation.
 * Relocate its five relative map pointers and publish the table at 06082D08.
 * The address includes the eight-byte record header. The caller owns allocation
 * and lifetime. Failure leaves RAM unchanged. */
int nexus_v1_title_mapd_load_transfer_table(const uint8_t *mapd, size_t mapd_size,
    uint8_t *ram, size_t ram_size, uint32_t record_address);

typedef struct {
    const uint8_t *bytes;
    size_t size;
    uint32_t destination;
} Nexus_V1_TitleMapTransfer;

/* Resolve a state-two MAPD index to its 64x28 NBG1 tilemap. The bytes
 * borrow work RAM and remain valid while that image is unchanged.
 * Unsupported indices or invalid pointers leave the output unchanged. */
int nexus_v1_title_map_transfer(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified, int32_t command,
    Nexus_V1_TitleMapTransfer *transfer);

typedef struct {
    int processed, map_pending;
    int32_t map_index;
} Nexus_V1_TitleState2Result;

/* Apply the state-two stores and supported display effects transactionally.
 * A pending map index must be uploaded to VDP2 by the
 * caller. Failure leaves RAM and the result unchanged. */
int nexus_v1_title_state2_apply(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t ticks, uint32_t mask,
    Nexus_V1_TitleState2Result *result);

/* Derive the title's centered raster geometry for the verified full-screen
 * viewport. Register words establish the supported display mode. User clip,
 * texture ownership and command ordering remain independently owned. */
int nexus_v1_title_raster_from_viewport(const uint8_t *dm, size_t dm_size,
    const Nexus_V1_SceneClipBounds *bounds, uint16_t tvmr, uint16_t fbcr,
    uint16_t tvmd, uint16_t command_index, Nexus_V1_SceneVdp1RasterState *output);

/* Include the live user clip written by the title scene command prefix.
 * Register words describe the same frame. Failure leaves output unchanged. */
int nexus_v1_title_raster_from_work_ram(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified, uint16_t tvmr,
    uint16_t fbcr, uint16_t tvmd, uint16_t command_index,
    Nexus_V1_SceneVdp1RasterState *output);

/* Execute the VDP1 register setup stores at 0608D3A6..0608D3D6 and
 * 0608D41C..0608D42C. mode is the caller's R4. Registers are bus-order
 * bytes and the two mode shadows are written to owned high RAM.
 * Subsequent frame-buffer control writes remain the caller's responsibility. */
int nexus_v1_title_vdp1_registers_initialize(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint32_t mode,
    uint8_t *registers, size_t registers_size);

typedef struct {
    uint16_t framebuffer_control;
    int status_read, framebuffer_written;
} Nexus_V1_TitleFramebufferTransition;

/* Execute the mode-two path of 06086FFC with the alternate display path
 * disabled. EDSR is the verified hardware word at 25D00010. RAM receives
 * the source's pending and completion stores. Failure leaves both outputs
 * unchanged. The caller applies the returned FBCR write when indicated. */
int nexus_v1_title_framebuffer_transition(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified, uint16_t edsr,
    Nexus_V1_TitleFramebufferTransition *output);

/* Read the initial clip and light-vector data and the shading literal from
 * authenticated Japanese DM.BIN. These are source initial values. Callers must
 * establish that they remain active before using them for a live scene.
 * Failure leaves output unchanged. */
int nexus_v1_title_scene_initial_constants(const uint8_t *dm, size_t size,
    Nexus_V1_TitleSceneInitialConstants *output);

#endif
