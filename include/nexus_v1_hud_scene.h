#ifndef NEXUS_V1_HUD_SCENE_H
#define NEXUS_V1_HUD_SCENE_H

#include "nexus_v1_hud_leader_marker.h"
#include "nexus_v1_champions.h"
#include "nexus_v1_vdp2_scene_compositor.h"
#include "nexus_v1_ui_surfaces.h"
#include "nexus_v1_champion_panel.h"

/* Stage the active party's source portraits into VDP2 memory. All party
 * records and destination spans are checked before any writes occur. */
int nexus_v1_hud_scene_upload_party_faces(const Nexus_V1_ChampionPool *pool,
    const uint8_t *face_data, int face_size, uint8_t *vram, unsigned vram_size,
    uint8_t *cram, unsigned cram_size);

/* Draw only complete, full stat groups whose retail raster is verified.
 * The caller supplies the authenticated DM.BIN panel rectangles. Partial
 * groups remain unchanged until their fill calculation is source-bound. */
int nexus_v1_hud_composite_full_stat_bars(const Nexus_UI_Manager *ui,
    const Nexus_PanelRect rects[NEXUS_STAT_BAR_RECT_COUNT],
    const Nexus_V1_ChampionPool *pool, uint8_t *rgba, size_t capacity);
int nexus_v1_hud_composite_stat_bars(const Nexus_UI_Manager *ui,
    const Nexus_PanelRect rects[NEXUS_STAT_BAR_RECT_COUNT],
    const Nexus_V1_ChampionPool *pool, uint8_t *rgba, size_t capacity);
/* Build screen-positioned NBG0 indices for the verified full-bar profile.
 * Zero leaves the existing NBG0 pixel unchanged. The display palette must
 * match the source palette for every emitted index. */
int nexus_v1_hud_build_full_stat_indices(const Nexus_UI_Manager *ui,
    const Nexus_PanelRect rects[NEXUS_STAT_BAR_RECT_COUNT],
    const Nexus_V1_ChampionPool *pool, const Nexus_V1_Vdp2SceneInput *display,
    uint8_t *indices, size_t capacity);
/* Build the retail vertical stat raster from the live champion values.
 * The display profile and palette must match the verified NBG0 source. */
int nexus_v1_hud_build_stat_indices(const Nexus_UI_Manager *ui,
    const Nexus_PanelRect rects[NEXUS_STAT_BAR_RECT_COUNT],
    const Nexus_V1_ChampionPool *pool, const Nexus_V1_Vdp2SceneInput *display,
    uint8_t *indices, size_t capacity);

typedef struct Nexus_V1_HudSceneWorkspace Nexus_V1_HudSceneWorkspace;

/* Reusable storage for sequential HUD draws and composition. */
Nexus_V1_HudSceneWorkspace *nexus_v1_hud_scene_workspace_create(void);
void nexus_v1_hud_scene_workspace_destroy(Nexus_V1_HudSceneWorkspace *workspace);

typedef struct {
    const Nexus_V1_Vdp2SceneInput *scene;
    const Nexus_UI_Manager *ui;
    const Nexus_V1_HudLeaderMarker *marker;
    size_t party_count;
    int leader_slot;
    uint32_t character_base, name_page_base;
    /* The verified display already contains the current HUD panels and palette.
     * Preserve them when composing a captured frame. */
    int display_panels_present;
    /* The caller owns these VRAM spans and the live VDP1 state. */
    Nexus_V1_HudMarkerDisplayState marker_state;
    /* Draw ordinal in the same increasing sequence as surface owners.
     * NO_OWNER denotes the clear background. */
    uint16_t marker_command_index;
    /* Optional verified NBG0 scanline state. Other display state remains
     * fixed for the frame. Leave all three fields zero for static scroll. */
    const Nexus_V1_Vdp2YmirNbg0RowState *nbg0_rows;
    size_t nbg0_row_count;
    int nbg0_rows_verified;
    /* Optional NBG1 and NBG2 state. When present, all three layers must
     * describe the same frame and nbg0_rows_verified must cover all three. */
    const Nexus_V1_Vdp2YmirNbg0RowState *nbg1_rows;
    size_t nbg1_row_count;
    const Nexus_V1_Vdp2Nbg2LineState *nbg2_lines;
    size_t nbg2_line_count;
    /* Alternative to prebuilt lanes. These are bus-order line-start
     * snapshots from the same frame as scene->registers. */
    const uint8_t *line_registers;
    size_t line_register_stride, line_register_count;
    int line_registers_verified;
    /* Optional live party and authenticated stat-bar geometry, borrowed for
     * this render. The full-bar profile is composed as NBG0. */
    const Nexus_V1_ChampionPool *stat_pool;
    const Nexus_PanelRect *stat_rects;
    /* Optional caller-owned scratch. One render at a time per workspace. */
    Nexus_V1_HudSceneWorkspace *workspace;
    /* Captured slots to remove when a live party change requires rebuilding
     * the panels. Set by bind_party when it replaces captured panels. */
    size_t replaced_panel_count;
    /* The verified gameplay command sequence places the leader marker after
     * the scene draws. Resolve its ordinal from the current queue size. */
    int marker_after_scene;
    /* Optional decoded retail MENU.BPK dash icon, 16 by 14 indexed pixels. */
    const uint8_t *dash_icon;
    /* Optional verified DM.BIN for rebuilding the NBG2 name fill.
     * The source must remain alive through all renders using this input. */
    const uint8_t *name_source_dm;
    size_t name_source_dm_size;
    int name_source_verified;
    /* Installation may restore the caller-reserved retail STABG bank. */
    int initialize_stabg_tiles;
    /* Caller reserves the stat color entries in CRAM. */
    int initialize_stabg_stat_palette;
    /* Reserve the four FACE.BIN staging spans and palettes. */
    int initialize_face_slots;
    /* Optional immutable, authenticated FACE.BIN. Its four staging spans
     * and palettes are reserved by the caller. */
    const uint8_t *face_source;
    int face_source_size;
} Nexus_V1_HudSceneInput;

/* Stage the active party's portraits in caller-owned VDP2 memory. The
 * workspace caches decoded slots. Source bytes must remain immutable.
 * Failure leaves VRAM and CRAM unchanged. */
int nexus_v1_hud_scene_stage_faces(const Nexus_V1_HudSceneInput *input,
    Nexus_V1_HudSceneWorkspace *workspace, uint8_t *vram, size_t vram_size,
    uint8_t *cram, size_t cram_size);

typedef struct {
    Nexus_V1_Vdp1YmirCaptureReceipt marker;
    Nexus_V1_Vdp2SceneGameplayReceipt composition;
} Nexus_V1_HudSceneReceipt;

/* Bind the current native party and leader to a HUD input. The remaining
 * display resources stay as supplied. Invalid or duplicate party entries
 * leave the input unchanged. The pool may change between frames. */
int nexus_v1_hud_scene_bind_party(Nexus_V1_HudSceneInput *input,
    const Nexus_V1_ChampionPool *pool);
/* Identify the captured party panels from the display and STABG source.
 * The display must use the supported unscrolled NBG2 profile. This updates
 * panel metadata only and retains input->scene. Failure leaves input unchanged. */
int nexus_v1_hud_scene_bind_capture(Nexus_V1_HudSceneInput *input,
    const Nexus_V1_Vdp2SceneInput *display);

/* Draw the marker using the palette after the source panel upload.
 * The caller may submit further VDP1 commands to the surface afterwards. */
int nexus_v1_hud_scene_draw_marker(Nexus_V1_SceneVdp1WordSurface *display,
    const Nexus_V1_HudSceneInput *input, Nexus_V1_Vdp1YmirCaptureReceipt *receipt);

/* Compose after the marker was submitted to scene->display with the same
 * input state. The receipt must come from draw_marker for this frame. */
int nexus_v1_hud_scene_compose_after_marker(Nexus_V1_Vdp2SceneFrame *output,
    const Nexus_V1_HudSceneInput *input, const Nexus_V1_Vdp1YmirCaptureReceipt *marker,
    Nexus_V1_HudSceneReceipt *receipt);

/* Compose the HUD with the verified Magic heading. A null marker draws it
 * normally. A supplied marker must belong to this frame. */
int nexus_v1_hud_scene_compose_magic(Nexus_V1_Vdp2SceneFrame *output,
    const Nexus_V1_HudSceneInput *input, const Nexus_V1_Vdp1YmirCaptureReceipt *marker,
    const uint8_t *menu, size_t menu_size, Nexus_V1_HudSceneReceipt *receipt);

/* Upload source panels when absent and draw the source marker before composing
 * the supplied gameplay state. The bounded profile requires an unscrolled
 * 64x64 NBG2 page at the supplied address and CRAM bank zero. The caller
 * binds the live slot selection, display state and memory reservations.
 * The base display must exclude the leader marker and the reserved panel
 * slots must contain no stale panels. The marker state's CRAM pointer is
 * replaced by the composed CRAM. Input memories are never modified.
 * Output and receipt change on success. */
int nexus_v1_hud_scene_compose(Nexus_V1_Vdp2SceneFrame *output,
    const Nexus_V1_HudSceneInput *input, Nexus_V1_HudSceneReceipt *receipt);

#endif
