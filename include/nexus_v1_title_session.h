#ifndef NEXUS_V1_TITLE_SESSION_H
#define NEXUS_V1_TITLE_SESSION_H

#include "nexus_v1_gameplay_workspace.h"
#include "nexus_v1_title_host_binding.h"
#include "nexus_v1_title_scene_initial.h"
#include "nexus_v1_vdp2_scene_compositor.h"
#include "nexus_v1_title_scene_graph.h"
#include "nexus_v1_saturn_position.h"
#include "nexus_v1_scene_vdp1_raster.h"

/* Own the render workspace, decoded binding, pose, menu and a copy of the
 * admitted work RAM. Hardware bank, raster, packet, display and grid flags
 * are copied. Source assets, level, DM.BIN and menu assets remain borrowed
 * and must outlive the session. The title owns the session.
 * The caller establishes the source boundary and verification of the RAM.
 * Installation renders the supplied active menu state before publishing.
 * Failure leaves the previous binding and title unchanged. */
int nexus_v1_title_session_install(Nexus_TitleScreen *title,
    const Nexus_V1_TitleSceneRenderInput *scene,
    const uint8_t *ram, size_t ram_size, int scene_verified,
    const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    const Nexus_V1_TitleSceneMenuInput *menu,
    const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_GameplayWorkspaceCapacity capacity);

/* Hardware facts that are not established by the title work RAM alone.
 * The caller must bind them to the same verified scene. Raster VRAM pointers
 * are replaced with the supplied VDP1 bus image during installation. */
typedef struct {
    const uint8_t *vdp1_vram;
    size_t vdp1_vram_size;
    Nexus_V1_SceneVdp1RasterState raster, menu_raster;
    Nexus_V1_SceneVdp1PacketState packet;
    Nexus_V1_Vdp2SceneInput display;
    uint32_t context_pmod, context_mode, node_override, depth_mode;
    int flat_enabled, backfaces_enabled, descending_buckets;
} Nexus_V1_TitleSceneHardware;

typedef struct {
    int32_t minimum, maximum;
} Nexus_V1_TitleDepthBounds;

/* Initialize the title scene, load its retail textures and publish its graph
 * before installing the owned session. The caller supplies the earlier
 * allocator state in the seed images and the owned allocation addresses.
 * The RAM seed also contains initialized VDP2 shadows for the title
 * boundary. The caller supplies depth bounds from the title scene traversal.
 * A NULL layout reads the fixed geometry addresses from authenticated DM.BIN.
 * A zero pool base reads the static traversal pool address from DM.BIN.
 * A zero directory base places the directory after the DGN work-RAM section.
 * Hardware display state must describe the same title boundary. The seed
 * images remain unchanged, and failure preserves the previous session. */
int nexus_v1_title_session_install_bootstrap_loaded(Nexus_TitleScreen *title,
    const uint8_t *dgn, size_t dgn_size, const uint8_t *dm, size_t dm_size,
    uint32_t entry_state, const uint8_t *ram_seed, size_t ram_size,
    const uint8_t *vram_seed, size_t vram_size, uint32_t level_address,
    uint32_t position_address, uint32_t pool_base, uint32_t directory_base,
    const Nexus_V1_TitleGridMeshLayout *layout,
    const Nexus_V1_TitleDepthBounds *depth,
    const Nexus_V1_TitleSceneHardware *hardware,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_GameplayWorkspaceCapacity capacity);

/* Install from a completed owned platform bootstrap. The platform supplies
 * RAM, VDP1 VRAM, VDP2 memory, shadow registers and the scene raster.
 * The caller supplies the remaining hardware facts and traversal depth bounds.
 * A NULL depth derives bounds from a staged retail scene walk. This path
 * requires the title callback to be idle. It does not establish pixel parity.
 * The installed session owns its copies and may outlive the bootstrap. */
int nexus_v1_title_session_install_from_bootstrap(
    const Nexus_V1_PlatformBootstrap *boot, Nexus_TitleScreen *title,
    const uint8_t *dgn, size_t dgn_size, const uint8_t *dm, size_t dm_size,
    uint32_t entry_state, uint32_t level_address, uint32_t position_address,
    const Nexus_V1_TitleDepthBounds *depth, const Nexus_V1_TitleSceneHardware *hardware,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    const Nexus_V1_RetailTitleMenuState *state, Nexus_V1_GameplayWorkspaceCapacity capacity);

/* Resolve the matching retail DM.BIN and LEV00.DGN from the active engine.
 * The completed bootstrap and engine may be destroyed after installation.
 * The title must already own its authenticated menu assets. */
int nexus_v1_title_session_install_from_bootstrap_engine(
    const Nexus_V1_PlatformBootstrap *boot, Nexus_TitleScreen *title,
    Nexus_V1_Engine *engine, uint32_t entry_state, uint32_t level_address,
    uint32_t position_address, const Nexus_V1_TitleDepthBounds *depth,
    const Nexus_V1_TitleSceneHardware *hardware, const int32_t camera_parent[12],
    const int32_t scene_parent[12], const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_GameplayWorkspaceCapacity capacity);

/* Install from the completed platform bootstrap and its matching VDP1 image.
 * The caller supplies the scene traversal bounds and hardware state.
 * A NULL layout and zero pool or directory bases resolve the retail addresses.
 * Failure preserves the previous session and both seed images. */
int nexus_v1_title_session_install_from_platform(Nexus_V1_PlatformPhase phase,
    Nexus_TitleScreen *title,
    const uint8_t *dgn, size_t dgn_size, const uint8_t *dm, size_t dm_size,
    uint32_t entry_state, const uint8_t *ram_seed, size_t ram_size,
    const uint8_t *vram_seed, size_t vram_size, uint32_t level_address,
    uint32_t position_address, uint32_t pool_base, uint32_t directory_base,
    const Nexus_V1_TitleGridMeshLayout *layout,
    const Nexus_V1_TitleDepthBounds *depth,
    const Nexus_V1_TitleSceneHardware *hardware,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_GameplayWorkspaceCapacity capacity);

/* Load and own the canonical LEV00 and DM.BIN source data, construct the
 * source scene and native menu, and install it transactionally. The caller
 * supplies the verified active RAM, matching hardware state and parent
 * transforms. The title must already own its authenticated menu assets.
 * Failure leaves the previous session unchanged. */
int nexus_v1_title_session_install_from_source(Nexus_TitleScreen *title,
    const uint8_t *dgn, size_t dgn_size, const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int scene_verified,
    const Nexus_V1_TitleSceneHardware *hardware,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_GameplayWorkspaceCapacity capacity);

/* Initialize the admitted zero-mode title projection and camera before
 * installing the source scene. The caller supplies RAM at the established
 * loader boundary and matching hardware. With null VDP1 VRAM and size zero,
 * the title texture bank is rebuilt from the retail sources and pool layout.
 * The input RAM is never modified.
 * Failure preserves the previous title session. */
int nexus_v1_title_session_install_initial_from_source(Nexus_TitleScreen *title,
    const uint8_t *dgn, size_t dgn_size, const uint8_t *dm, size_t dm_size,
    uint32_t entry_state, const uint8_t *ram, size_t ram_size, int scene_verified,
    const Nexus_V1_TitleSceneHardware *hardware,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_GameplayWorkspaceCapacity capacity);

/* Install the zero-mode title from its initial pose setup. The caller owns
 * the initialized level, scene resources and live stack position address.
 * The supplied RAM and previous session remain unchanged on failure. */
int nexus_v1_title_session_install_start_from_source(Nexus_TitleScreen *title,
    const uint8_t *dgn, size_t dgn_size, const uint8_t *dm, size_t dm_size,
    uint32_t entry_state, const uint8_t *ram, size_t ram_size, int scene_verified,
    uint32_t position_address, const Nexus_V1_TitleSceneHardware *hardware,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_GameplayWorkspaceCapacity capacity);

/* Load the canonical title scene through the engine's active ISO or extracted
 * file source. The hardware and RAM requirements are the same as above.
 * The installed session owns its source copies. Failure preserves the title. */
int nexus_v1_title_session_install_from_engine(Nexus_TitleScreen *title,
    Nexus_V1_Engine *engine, const uint8_t *ram, size_t ram_size, int scene_verified,
    const Nexus_V1_TitleSceneHardware *hardware,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_GameplayWorkspaceCapacity capacity);

/* Load retail assets through the active engine source, initialize the title
 * at the supplied loader boundary and install the owned scene. Null VDP1 VRAM
 * requests source texture reconstruction. Failure preserves the session. */
int nexus_v1_title_session_install_initial_from_engine(Nexus_TitleScreen *title,
    Nexus_V1_Engine *engine, uint32_t entry_state, const uint8_t *ram, size_t ram_size,
    int scene_verified, const Nexus_V1_TitleSceneHardware *hardware,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_GameplayWorkspaceCapacity capacity);

/* Update an owned session at a verified active title RAM boundary. Hardware
 * and source assets must still describe the same scene. The new RAM is copied
 * and the supplied menu frame is validated before publication. Failure leaves
 * the previous session and pose intact. */
int nexus_v1_title_session_update_from_work_ram(Nexus_TitleScreen *title,
    const uint8_t *ram, size_t ram_size, int scene_verified,
    const Nexus_V1_RetailTitleMenuState *state);

/* Advance the source zoom and its following transition in the owned session.
 * The caller establishes the active zoom path and supplies the signed camera
 * word read by the source. Samples above 36 skip the zoom. A successful
 * call reports whether the zoom ran. Failed validation changes no session
 * state or output. The caller schedules the subsequent state handler. */
int nexus_v1_title_session_step_zoom(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t ticks,
    int16_t camera_word, int *processed);

/* Render the source scene without menu sprites. Successful rendering advances
 * the owned camera and window. Failure leaves them and RGBA unchanged. */
int nexus_v1_title_session_render_scene(const Nexus_TitleScreen *title,
    uint8_t *rgba, size_t capacity);

/* Render the session's recorded retail title walk into VDP1 words. This
 * preview uses the current owned RAM and source resources without advancing
 * the session. The caller initializes the destination framebuffer. The walk
 * derives provisional depth bounds and currently requires an idle callback.
 * Output and receipt remain unchanged on failure. */
int nexus_v1_title_session_render_recorded_packets(const Nexus_TitleScreen *title,
    Nexus_V1_SceneVdp1WordSurface *output, Nexus_V1_SceneVdp1BatchReceipt *receipt);

/* Compose a diagnostic preview from recorded VDP1 packets and the owned
 * title display inputs. This does not advance the session or establish
 * hardware frame parity. RGBA remains unchanged on failure. */
int nexus_v1_title_session_render_recorded_preview(const Nexus_TitleScreen *title,
    uint8_t *rgba, size_t capacity);

/* Compose a recorded scene with the selected source menu sprites.
 * This preview leaves the session and destination unchanged on failure. */
int nexus_v1_title_session_render_recorded_menu_preview(const Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint8_t *rgba, size_t capacity);

/* Execute state zero and publish after render validation. The session handles
 * the admitted NBG0 clear and TITL transfer, fade, normal layers and zoom.
 * The session resets the queue and skips its disabled sound service. The
 * callback handles enabled queue service, allocator and sound bookkeeping on
 * staged RAM only. It also receives clear and resource boundaries for observation. */
int nexus_v1_title_session_step_state0(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state,
    Nexus_V1_TitleState0ApplyCall call, void *context, int *processed);

/* Advance the source state-two path in the owned session. The caller supplies
 * the current menu presentation. The session applies NBG1 map uploads and
 * advances an existing fade once before the state handler. The updated RAM
 * and map are published together after render validation. */
int nexus_v1_title_session_step_state2(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t ticks, uint32_t mask,
    Nexus_V1_TitleState2Result *result);

/* Copy the owned NBG1 map in Saturn bus byte order. */
int nexus_v1_title_session_copy_nbg1_map(const Nexus_TitleScreen *title,
    uint8_t *map, size_t map_size);

/* Resolve a title map index against the current owned work RAM.
 * The returned bytes remain valid until the next session update or clear.
 * The destination is VDP2 VRAM at 25E5C000. */
int nexus_v1_title_session_map_transfer(const Nexus_TitleScreen *title,
    int32_t command, Nexus_V1_TitleMapTransfer *transfer);

/* Advance the state-three wait and fade, or apply the TITL transfers and
 * publish RAM and bitmap after render validation. Remaining external effects
 * are returned in source order. Do not separately advance the fade during
 * the state-three wait. */
int nexus_v1_title_session_step_state3(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, Nexus_V1_TitleState3Plan *remaining);

/* Advance one active fade frame and its sprite animation in the owned
 * session. An inactive fade reports processed=0. Unsupported state leaves
 * the session unchanged. */
int nexus_v1_title_session_advance_fade(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, int *processed);

/* Advance the source title wait state in the owned session. A timeout
 * updates the outer state in work RAM. An active fade advances once before
 * the handler. Failed validation is atomic. */
int nexus_v1_title_session_step_state4(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t ticks, int *processed);

/* Advance the source title confirmation state in an owned session.
 * The caller supplies the input-service probe result and must deliver the
 * returned external effects in order. An active fade advances once before
 * the handler. Failed validation leaves the session
 * and output unchanged. */
int nexus_v1_title_session_step_state12(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t ticks, uint16_t buttons,
    int probe_result, Nexus_V1_TitleState12Plan *plan);

typedef struct {
    uint32_t source_state;
    int processed, zoom_processed;
    /* The source requested outer state 8. The host owns the next route. */
    int outer_handoff;
    Nexus_V1_TitleState0Event outer_call;
    Nexus_V1_TitleState2Result state2;
    Nexus_V1_TitleState3Plan state3;
    Nexus_V1_TitleState12Plan state12;
} Nexus_V1_TitleFrameResult;

/* With a callback, state twelve executes its ordered effects on staged RAM.
 * Bounded selection and disabled-sound queue operations are handled locally.
 * Other calls go to the callback. A failed callback leaves the session
 * unchanged. Without a callback, state twelve returns its effect plan. */

/* Execute the admitted zoom branch and the following state-two check in one
 * frame. The caller establishes the source branch and supplies the camera
 * word and mask. A transition to state two can run its handler immediately.
 * Sound delivery remains with the caller. Failure publishes no changes. */
int nexus_v1_title_session_step_zoom_frame(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t ticks, uint32_t mask,
    int16_t camera_word, Nexus_V1_TitleFrameResult *result);

/* Dispatch one frame of the admitted source states 0 through 7 and 9 through
 * 12. State one resolves its camera word from owned work RAM. Effects in the
 * result must be delivered before the next frame. The source checks states
 * in reverse order, so a transition to a higher state runs on the next frame.
 * Menu input is scheduled separately.
 * Unsupported states and failed validation leave the result unchanged. */
int nexus_v1_title_session_step_frame(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t ticks, uint32_t mask,
    uint16_t buttons, int probe_result, Nexus_V1_TitleFrameResult *result);

/* Dispatch a frame with resource and hardware callbacks, including sound
 * reached immediately after the state-one zoom transition. The callback
 * follows the staged-RAM contract of step_state0. */
int nexus_v1_title_session_step_frame_with_calls(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t ticks, uint32_t mask,
    uint16_t buttons, int probe_result, Nexus_V1_TitleState0ApplyCall call,
    void *context, Nexus_V1_TitleFrameResult *result);

/* Dispatch the admitted title states with an explicit signed camera word.
 * State one runs the zoom gate and the following state-two check in source
 * order. The caller supplies the button and probe results and delivers effects.
 * Failure leaves the session and result unchanged. */
int nexus_v1_title_session_step_frame_with_input(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t ticks, uint32_t mask,
    int16_t camera_word, uint16_t buttons, int probe_result,
    Nexus_V1_TitleState0ApplyCall call, void *context, Nexus_V1_TitleFrameResult *result);

/* Resolve the zoom gate's camera word from the session's owned work RAM.
 * Buttons, probe results and external effects remain caller-owned. */
int nexus_v1_title_session_step_frame_from_work_ram(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t ticks, uint32_t mask,
    uint16_t buttons, int probe_result, Nexus_V1_TitleState0ApplyCall call,
    void *context, Nexus_V1_TitleFrameResult *result);

/* Run the retail outer-frame prefix before the source state dispatcher.
 * The callback handles external effects in source order. The session and
 * outputs remain unchanged on failure. The caller supplies the probe result
 * for 0601EC24 and the source tick count. */
int nexus_v1_title_session_step_outer_frame(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t ticks, uint32_t mask,
    uint16_t buttons, int probe_result, Nexus_V1_TitleState0ApplyCall call,
    void *context, int *triggered, Nexus_V1_TitleFrameResult *result);

/* Step the retail frame when the source sound service is disabled.
 * Reject service calls that require hardware or other unmodeled effects. */
int nexus_v1_title_session_step_outer_idle_frame(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t ticks, uint32_t mask,
    uint16_t buttons, int *triggered, Nexus_V1_TitleFrameResult *result);

/* Render the owned menu, reusing an unchanged frame when possible. The
 * source assets borrowed by the session must remain immutable. */
int nexus_v1_title_session_render_menu(const Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint8_t *rgba, size_t capacity);

/* Detach and destroy only the session owned by this title. */
void nexus_v1_title_session_clear(Nexus_TitleScreen *title);

/* Apply source-scaled movement after collision probes. The caller supplies
 * the travel and probe scales and retained probe words. Return 1 after
 * publishing, 0 for a collision, and -1 on invalid input or failed publication.
 * A collision leaves the session unchanged. The response is written only on
 * success or collision. */
int nexus_v1_title_session_move(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint16_t angle, int32_t scale,
    int32_t probe_scale, const uint16_t retained_secondary[5], uint16_t scratch,
    uint32_t *response);

/* Execute the source's single conditional collision retry for the owned
 * actor. Return 0 when no retry is required, leaving response unchanged.
 * Otherwise use the same return and publication rules as session_move. */
int nexus_v1_title_session_retry_move(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint32_t collision_response,
    int32_t scale, const uint16_t retained_secondary[5], uint16_t scratch,
    uint32_t *response);

/* Consume the source travel accumulator before attempting movement.
 * The travel result and collision response are published on a valid attempt,
 * including a blocked attempt. Failure leaves both outputs unchanged. */
int nexus_v1_title_session_travel(Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *state, uint16_t angle,
    int32_t remaining, int32_t rate, int32_t ticks, int32_t probe_scale,
    const uint16_t retained_secondary[5], uint16_t scratch,
    Nexus_V1_SaturnTravelStep *travel, uint32_t *response);

/* Select source sprite overlays when the bootstrap has no menu descriptors. */
int nexus_v1_title_session_use_source_menu(Nexus_TitleScreen *title);

#endif
