#ifndef NEXUS_V1_BKR_LOAD_SCENE_H
#define NEXUS_V1_BKR_LOAD_SCENE_H

#include "nexus_v1_saturn_bkr.h"
#include "nexus_v1_scene_vdp1_raster.h"
#include "nexus_v1_vdp2_scene_compositor.h"

/* Rebuild the observed first-slot NBG0 plane and its palette, then compose
 * it with the caller's verified remaining VDP state. The caller supplies
 * same-frame sprite, NBG1/NBG2 and back-screen state. The supported NBG0
 * bitmap has zero scroll and palette base. Failure leaves output unchanged. */
int nexus_v1_bkr_compose_first_load_scene(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *display,
    const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *menu, size_t menu_size, const uint8_t *rlowfix, size_t rlowfix_size,
    const uint8_t *rhifix, size_t rhifix_size, unsigned animation_index,
    Nexus_V1_Vdp2SceneGameplayReceipt *receipt);

/* Render the observed first-slot Japanese Load layout from retail assets.
 * This bounded profile uses the frame-559 display settings. The caller
 * supplies both independent palette states and establishes the layout is active.
 * Other selections and live timing remain caller-owned. */
int nexus_v1_bkr_render_first_load_scene(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *menu, size_t menu_size, const uint8_t *rlowfix, size_t rlowfix_size,
    const uint8_t *rhifix, size_t rhifix_size, unsigned animation_index, uint16_t control_color,
    Nexus_V1_Vdp2SceneGameplayReceipt *receipt);

/* Render bound Load cards using the observed display profile and controls.
 * The caller establishes the active layout, visible card order and palette
 * phases. Multi-card presentation still needs a paired retail capture. */
int nexus_v1_bkr_render_load_grid_scene(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_SaturnBkrLoadGrid *grid,
    const Nexus_V1_SaturnBkrEntry *entries, size_t entry_count,
    const uint8_t *menu, size_t menu_size, const uint8_t *rlowfix, size_t rlowfix_size,
    const uint8_t *rhifix, size_t rhifix_size, unsigned animation_index, uint16_t control_color,
    Nexus_V1_Vdp2SceneGameplayReceipt *receipt);

/* Render the observed cartridge-active layout. Null slot pointers denote
 * empty slots. The selected cartridge slot is zero-based. */
int nexus_v1_bkr_render_cartridge_load_scene(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_SaturnBkrEntry *internal,
    const Nexus_V1_SaturnBkrEntry *const cartridge[4], unsigned selected,
    const uint8_t *menu, size_t menu_size, const uint8_t *rlowfix, size_t rlowfix_size,
    const uint8_t *rhifix, size_t rhifix_size, unsigned animation_index, uint16_t control_color,
    Nexus_V1_Vdp2SceneGameplayReceipt *receipt);

int nexus_v1_bkr_render_internal_load_scene(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_SaturnBkrEntry *internal,
    const Nexus_V1_SaturnBkrEntry *const cartridge[4],
    const uint8_t *menu, size_t menu_size, const uint8_t *rlowfix, size_t rlowfix_size,
    const uint8_t *rhifix, size_t rhifix_size, unsigned animation_index, uint16_t control_color,
    Nexus_V1_Vdp2SceneGameplayReceipt *receipt);

int nexus_v1_bkr_render_device_selection_scene(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_SaturnBkrEntry *internal,
    const Nexus_V1_SaturnBkrEntry *const cartridge[4], unsigned device,
    const uint8_t *menu, size_t menu_size, const uint8_t *rlowfix, size_t rlowfix_size,
    const uint8_t *rhifix, size_t rhifix_size, unsigned animation_index, uint16_t control_color,
    Nexus_V1_Vdp2SceneGameplayReceipt *receipt);

typedef struct {
    uint16_t color;
    int ascending;
} Nexus_V1_LoadControlPalettePulse;

/* A Load presentation keeps the retail cursor and the two independent palette
 * clocks together. The control bytes and initial clocks must be bound to the
 * active layout by the caller. */
typedef struct {
    int valid;
    uint8_t control[0x40];
    Nexus_V1_SaturnBkrLoadCursor cursor;
    Nexus_V1_LoadPaletteClock palette;
    Nexus_V1_LoadControlPalettePulse control_pulse;
} Nexus_V1_BkrLoadPresenter;

int nexus_v1_bkr_load_presenter_init(Nexus_V1_BkrLoadPresenter *presenter,
    const uint8_t *control, size_t control_size, const Nexus_V1_LoadPaletteClock *palette,
    const Nexus_V1_LoadControlPalettePulse *control_pulse);
/* Advance one active invocation. direction is -1 for no input or a cursor
 * direction. Input repeat remains caller-owned. */
int nexus_v1_bkr_load_presenter_step(Nexus_V1_BkrLoadPresenter *presenter, int direction);
/* Entries are the complete logical grid in row-major order. */
int nexus_v1_bkr_load_presenter_render(const Nexus_V1_BkrLoadPresenter *presenter,
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_SaturnBkrEntry *entries, size_t entry_count,
    const uint8_t *menu, size_t menu_size, const uint8_t *rlowfix, size_t rlowfix_size,
    const uint8_t *rhifix, size_t rhifix_size, Nexus_V1_Vdp2SceneGameplayReceipt *receipt);

/* FUN_06038e30 updates CRAM entry 0x0c independently of the RHIFIX
 * animation. The direction is the retail scalar state after the last call.
 * Step once per active invocation. Invalid state is rejected unchanged. */
int nexus_v1_bkr_load_control_palette_step(Nexus_V1_LoadControlPalettePulse *pulse);

/* Device and slot presentation for the observed Japanese Load screen.
 * The caller owns the card entries and supplies the same bindings to render.
 * A step advances both palette clocks once, with input -1 meaning no action. */
typedef struct {
    int valid;
    Nexus_V1_BkrLoadNavigation navigation;
    Nexus_V1_LoadPaletteClock palette;
    Nexus_V1_LoadControlPalettePulse control_pulse;
} Nexus_V1_BkrDevicePresenter;

int nexus_v1_bkr_device_presenter_init(Nexus_V1_BkrDevicePresenter *presenter,
    const Nexus_V1_SaturnBkrEntry *internal, const Nexus_V1_SaturnBkrEntry *const cartridge[4],
    unsigned device, unsigned cartridge_row, const Nexus_V1_LoadPaletteClock *palette,
    const Nexus_V1_LoadControlPalettePulse *control_pulse);
int nexus_v1_bkr_device_presenter_step(Nexus_V1_BkrDevicePresenter *presenter, int input);
/* Read the currently selected slot from the explicitly bound card. The card
 * entry is checked against the one used to display the menu. Outputs remain
 * unchanged on failure. This operation does not restore gameplay state. */
int nexus_v1_bkr_device_presenter_read_selected(
    const Nexus_V1_BkrDevicePresenter *presenter,
    const Nexus_V1_SaturnBkrEntry *internal,
    const Nexus_V1_SaturnBkrEntry *const cartridge[4],
    const char *internal_path, const char *cartridge_path,
    uint8_t *payload, size_t capacity, Nexus_V1_SaturnBkrNexusFileReceipt *receipt);
/* Host pointer coordinates use the 320x224 display. Hover selects a visible
 * control and activate requests the same action as Accept. Pointer events do
 * not advance the palette clocks. Outside clicks leave the state unchanged. */
int nexus_v1_bkr_device_presenter_pointer(Nexus_V1_BkrDevicePresenter *presenter,
    int x, int y, int activate);
int nexus_v1_bkr_device_presenter_render(const Nexus_V1_BkrDevicePresenter *presenter,
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_SaturnBkrEntry *internal,
    const Nexus_V1_SaturnBkrEntry *const cartridge[4],
    const uint8_t *menu, size_t menu_size, const uint8_t *rlowfix, size_t rlowfix_size,
    const uint8_t *rhifix, size_t rhifix_size, Nexus_V1_Vdp2SceneGameplayReceipt *receipt);

/* Rebuild the VDP1 controls for the observed first-slot Load layout.
 * The layout and flat border follow the paired Japanese retail frame 559.
 * The caller must establish that this layout is active. Failure leaves the
 * supplied surface unchanged. Other VDP1 state remains the caller's concern. */
int nexus_v1_bkr_draw_first_load_controls(
    Nexus_V1_SceneVdp1WordSurface *surface, const uint8_t *menu, size_t menu_size);

/* Draw the controls observed while the cartridge device is active. */
int nexus_v1_bkr_draw_cartridge_load_controls(
    Nexus_V1_SceneVdp1WordSurface *surface, const uint8_t *menu, size_t menu_size);
int nexus_v1_bkr_draw_internal_load_controls(
    Nexus_V1_SceneVdp1WordSurface *surface, const uint8_t *menu, size_t menu_size);

/* Compose the observed first-slot layout with source-owned VDP1 controls.
 * The caller supplies verified VDP2 state and binds the active layout. */
int nexus_v1_bkr_compose_first_load_controls_scene(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *display,
    const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *menu, size_t menu_size, const uint8_t *rlowfix, size_t rlowfix_size,
    const uint8_t *rhifix, size_t rhifix_size, unsigned animation_index,
    Nexus_V1_Vdp2SceneGameplayReceipt *receipt);

/* Decode one observed Load icon directly from the authenticated retail
 * archive. No emulator memory is needed. Failure leaves pixels unchanged. */
int nexus_v1_bkr_load_icon_decode(const uint8_t *menu, size_t menu_size,
    unsigned icon, uint8_t *pixels, size_t capacity);

/* Draw from retail source pixels using a caller-owned command and verified
 * same-frame state. The caller constructs and binds the command to the
 * observed icon slot. Failure leaves the surface unchanged. */
int nexus_v1_bkr_rasterize_load_icon_source(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const uint8_t *menu, size_t menu_size, unsigned icon,
    const uint8_t *command_bus, size_t command_size,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_Vdp1YmirCaptureReceipt *receipt);

/* Draw an observed Load screen icon from its authenticated MENU.BPK image.
 * command_bus and vram_bus are Saturn bus order. The caller binds the
 * command index, local origin and clipping state to the same frame.
 * A failed source join leaves the surface unchanged. */
int nexus_v1_bkr_rasterize_load_icon(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const uint8_t *menu, size_t menu_size, unsigned icon,
    const uint8_t *command_bus, size_t command_size,
    const uint8_t *vram_bus, size_t vram_size,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_Vdp1YmirCaptureReceipt *receipt);

#endif
