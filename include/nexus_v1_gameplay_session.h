#ifndef NEXUS_V1_GAMEPLAY_SESSION_H
#define NEXUS_V1_GAMEPLAY_SESSION_H

#include "nexus_v1_gameplay_workspace.h"
#include "nexus_v1_viewport.h"
#include "nexus_v1_magic_row.h"

typedef struct Nexus_V1_GameplaySession Nexus_V1_GameplaySession;

typedef struct {
    Nexus_V1_SceneCamera camera;
    Nexus_V1_SceneLight light;
    Nexus_V1_SceneShadeState shading;
    Nexus_V1_SceneClipBounds bounds;
    int32_t depth_min, depth_max, scale_x, scale_y, dividend_x, dividend_y, projection_mode;
    int32_t near_depth, depth_shift, depth_shift_base;
    uint32_t bucket_count, palette_base;
    uint16_t palette_index_base, material_base, descriptor_count;
    const uint8_t *remap;
    size_t remap_size;
} Nexus_V1_GameplaySceneState;

/* Derive the centered VDP1 coordinate origin and system clip from the
 * authenticated viewport constants and the active register shadows. User
 * clipping, palette selection and command order remain caller-owned. */
int nexus_v1_gameplay_raster_from_work_ram(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified, uint16_t tvmd,
    Nexus_V1_SceneVdp1RasterState *output);

/* Decode the retail renderer's state from bus-order high work RAM. The caller
 * establishes that the bytes belong to the same active scene. The remap view
 * borrows the supplied RAM. Failure leaves the output unchanged. */
int nexus_v1_gameplay_scene_state_decode(const uint8_t *work_ram_high,
    size_t size, int scene_verified, Nexus_V1_GameplaySceneState *output);

/* Bind the engine's authenticated STABG panels and MENU.BPK leader marker.
 * The caller supplies the remaining display and placement state. The asset
 * pointers remain owned by the engine. Failure leaves the input unchanged. */
int nexus_v1_engine_hud_bind_resources(Nexus_V1_Engine *engine,
    Nexus_V1_HudSceneInput *hud);

/* The caller binds the display, packet, HUD and allocator state to the same
 * live scene. The display surface, VRAM, CRAM, registers, allocator seed and
 * header are copied during installation. Optional line snapshots and HUD
 * resources must outlive the session. */
typedef struct {
    /* VRAM may be NULL with size zero when reallocation is enabled.
     * A supplied image is checked against the original texture bank. */
    const uint8_t *vram, *level_header;
    size_t vram_size, level_header_size;
    uint32_t allocator_head, palette_base;
    int scene_state_verified;
    Nexus_V1_GameplayWorkspaceCapacity capacity;
    /* Restore the retail initialized black back table for this profile. */
    int initialize_back_table;
} Nexus_V1_GameplaySessionSeed;

/* Hardware and projection settings for the same verified level snapshot.
 * Texture descriptors, remapping and projection globals are derived during
 * installation. The remaining fields describe independently verified state. */
typedef struct {
    const Nexus_V1_Vdp2SceneInput *display;
    const Nexus_V1_SceneVdp1RasterState *raster;
    const Nexus_V1_SceneVdp1PacketState *packet;
    const Nexus_V1_HudSceneInput *hud;
    const int32_t *camera_parent, *scene_parent;
    uint32_t radius, depth_mode;
    int32_t vertical_offset, height_offset;
    int16_t vertical_step;
    int backfaces_enabled, descending_buckets;
    /* Rebuild textures from the retail DGN using the verified pool layout.
     * Zero restores the captured descriptor bank. */
    int reallocate_texture_bank;
} Nexus_V1_GameplayCaptureProfile;

/* Install a source-bound scene on the engine viewport. The scene template
 * must reference the engine's authenticated current level. Failure preserves
 * the previous session and viewport binding. The first frame is rendered before
 * publication. Workspace and texture resources
 * are owned by the engine until clear, level replacement or shutdown. */
int nexus_v1_gameplay_session_install(Nexus_V1_Engine *engine,
    const Nexus_V1_ViewportSceneBinding *source,
    const Nexus_V1_GameplaySessionSeed *seed);
/* Derive the camera, light, clipping, depth and material remap from the
 * verified active work RAM. Other scene and display inputs remain caller-owned.
 * The supplied seed contains the already loaded VDP1 VRAM and free-list head
 * from the same capture. Descriptors and source uploads are verified before
 * publication. The seed must match the decoded palette and level header. */
int nexus_v1_gameplay_session_install_from_work_ram(Nexus_V1_Engine *engine,
    const Nexus_V1_ViewportSceneBinding *source,
    const Nexus_V1_GameplaySessionSeed *seed,
    const uint8_t *work_ram_high, size_t size);

/* Construct the scene binding from the active authenticated level and a
 * verified capture profile. The profile's borrowed spans need only remain
 * valid during this call, except optional HUD scanline arrays and UI assets
 * as described by the ordinary installation API. */
int nexus_v1_gameplay_session_install_capture(Nexus_V1_Engine *engine,
    const Nexus_V1_GameplayCaptureProfile *profile,
    const Nexus_V1_GameplaySessionSeed *seed, const uint8_t *work_ram_high, size_t size);
/* Rebuild the texture bank in a reset pool derived from verified work RAM.
 * Allocation addresses can differ from the capture. The supplied VRAM
 * is checked against the original texture bank when supplied. Reallocated
 * resources use fresh VRAM and rebuild the Gouraud table from DM.BIN.
 * Failure preserves the session. */
int nexus_v1_gameplay_session_install_reallocated_capture(Nexus_V1_Engine *engine,
    const Nexus_V1_GameplayCaptureProfile *profile,
    const Nexus_V1_GameplaySessionSeed *seed, const uint8_t *work_ram_high, size_t size);

/* Refresh renderer globals and material remapping from a verified snapshot of
 * the same active level. The level bank and display resources must remain
 * unchanged. Shadow-controlled VDP2 registers are updated from work RAM.
 * The live player pose continues to come from the game state.
 * Failure preserves the installed session. A successful update invalidates
 * the previous frame until the viewport renders again. */
int nexus_v1_gameplay_session_update_from_work_ram(Nexus_V1_Engine *engine,
    const uint8_t *work_ram_high, size_t size, int scene_verified);
/* Refresh the VDP2 memory and registers along with the renderer globals.
 * The caller verifies that the display and RAM describe the same frame and
 * that its VDP2 memory contains the current HUD panels and palette.
 * The session retains its VDP1 base surface and copies the VDP2 data. */
int nexus_v1_gameplay_session_update_from_capture(Nexus_V1_Engine *engine,
    const uint8_t *work_ram_high, size_t size, int scene_verified,
    const Nexus_V1_Vdp2SceneInput *display);
/* Update a captured frame with same-frame line-start VDP2 registers. The
 * snapshots are validated and copied into the session. A NULL line pointer
 * with zero stride, count and verification explicitly selects static display
 * state. Ordinary updates reject sessions with active line snapshots. */
int nexus_v1_gameplay_session_update_from_capture_scanlines(Nexus_V1_Engine *engine,
    const uint8_t *work_ram_high, size_t size, int scene_verified,
    const Nexus_V1_Vdp2SceneInput *display, const uint8_t *line_registers,
    size_t stride, size_t count, int lines_verified);
/* Open or change the retail Magic ring. A selection of -1 closes it.
 * Opening requires verified scene/marker/ring ordering and matching display
 * palette state. The session owns the retail MENU.BPK bytes. */
int nexus_v1_gameplay_session_set_magic_ring(Nexus_V1_Engine *engine,
    int selection, int after_scene_verified);
/* Apply input to a caller-owned, verified active champion row. The session
 * must have an open ring. The six verified spell surfaces are supported.
 * Control-page selections remain unavailable until their artwork is bound.
 * Invalid input leaves the row, selection and cost unchanged. */
Nexus_V1_MagicComposerResult nexus_v1_gameplay_session_magic_input(
    Nexus_V1_Engine *engine, uint8_t *row, size_t row_size, int row_verified,
    const Nexus_V1_MagicRingInput *input, uint16_t mode_flags,
    int resource_bypass, int32_t *cost);
/* Resolve the leader from the session's owned verified WRAM and apply input
 * there. The mode word comes from WRAM; bypass remains caller supplied.
 * A later capture refresh replaces the owned WRAM image. */
Nexus_V1_MagicComposerResult nexus_v1_gameplay_session_magic_owned_input(
    Nexus_V1_Engine *engine, const Nexus_V1_MagicRingInput *input,
    int resource_bypass, int32_t *cost);
/* Submit the owned leader's composer on a C press edge. The caller owns
 * the event queue and its subsequent dispatch. Return values follow
 * nexus_v1_magic_composer_row_submit. */
int nexus_v1_gameplay_session_magic_owned_submit(Nexus_V1_Engine *engine,
    Nexus_V1_SaturnEventQueue *queue, uint16_t previous_pad, uint16_t current_pad);
void nexus_v1_gameplay_session_clear(Nexus_V1_Engine *engine);

#endif
