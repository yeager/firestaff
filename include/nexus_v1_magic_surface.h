#ifndef NEXUS_V1_MAGIC_SURFACE_H
#define NEXUS_V1_MAGIC_SURFACE_H

#include <stddef.h>
#include <stdint.h>
#include "nexus_v1_scene_vdp1_raster.h"

#define NEXUS_V1_MAGIC_SURFACE_WIDTH 16U
#define NEXUS_V1_MAGIC_SURFACE_HEIGHT 14U
#define NEXUS_V1_MAGIC_SURFACE_BYTES 224U

/* Upload the retail MAGIC heading to the observed NBG0 bitmap location.
 * Validate the menu, display profile, palette and destination before writing.
 * The destination is caller-owned VRAM in Saturn byte order. */
int nexus_v1_magic_label_upload(const uint8_t *menu, size_t menu_size,
    uint8_t *vram, size_t vram_size, const uint8_t *cram, size_t cram_size,
    const uint8_t *registers, size_t registers_size);

/* Decode the selected indexed sprite identified by the six paired Japanese
 * retail Ymir captures. Selection is the composer value 0..5. This supplies
 * source indices only. VDP1 color calculation, CLUT, placement and ordering
 * remain owned by the caller. Failure leaves the output unchanged. */
int nexus_v1_magic_surface_decode(const uint8_t *menu, size_t menu_size,
    unsigned selection, uint8_t *pixels, size_t capacity);

/* Decode one of the eight sprites visible in the observed spell ring.
 * Slots 6 and 7 use the control artwork observed while a spell slot is
 * selected. Opening another menu may change these surfaces. */
int nexus_v1_magic_ring_surface_decode(const uint8_t *menu, size_t menu_size,
    unsigned slot, uint8_t *pixels, size_t capacity);

/* Resolve a host pointer in 320x224 Saturn display coordinates. Centers
 * follow the eight observed ring sprites. A point within eight pixels of a
 * unique nearest center selects its direction. Ties and outside points leave
 * selection unchanged. This is the host hit policy for the observed layout. */
int nexus_v1_magic_ring_hit(int x, int y, unsigned *selection);

/* Join the used nonzero indices of one decoded surface to MENU.BPK PALT
 * and the same-state VDP2 CRAM. Only the observed type-6, zero-offset
 * profile is supported. Unused entries and transparent index zero are
 * returned as zero. The caller retains VDP2 priority and color calculation.
 * Failure leaves the output unchanged. */
int nexus_v1_magic_surface_palette(
    const uint8_t *menu, size_t menu_size, unsigned selection,
    const uint8_t *cram, size_t cram_size,
    const uint8_t *registers, size_t registers_size,
    uint16_t *palette, size_t palette_count);

/* The same palette join for any of the eight observed ring slots. */
int nexus_v1_magic_ring_surface_palette(
    const uint8_t *menu, size_t menu_size, unsigned slot,
    const uint8_t *cram, size_t cram_size,
    const uint8_t *registers, size_t registers_size,
    uint16_t *palette, size_t palette_count);

/* Rasterize the observed top-left-scaled selection into native VDP1 words.
 * command_bus and vram_bus use Saturn bus byte order. The caller binds the
 * command and clipping state to the active scene. The source bytes must match
 * the decoded retail surface at CMDSRCA. VDP2 still owns palette composition.
 * Failure leaves the destination unchanged. */
int nexus_v1_magic_surface_rasterize(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const uint8_t *menu, size_t menu_size, unsigned selection,
    const uint8_t *command_bus, size_t command_size,
    const uint8_t *vram_bus, size_t vram_size,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_Vdp1YmirCaptureReceipt *receipt);

/* Rasterize one observed ring sprite, selected or unselected. The caller
 * supplies the actual command, source VRAM and submission order. */
int nexus_v1_magic_ring_surface_rasterize(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const uint8_t *menu, size_t menu_size, unsigned slot,
    const uint8_t *command_bus, size_t command_size,
    const uint8_t *vram_bus, size_t vram_size,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_Vdp1YmirCaptureReceipt *receipt);

/* Compose the eight sprites of the observed spell-selection ring in their
 * captured VDP1 order. Existing pixels with later command ordinals retain
 * ownership. The caller must bind scene ordinals to the same VDP1 list.
 * The selected slot must be 0..5. Output and scratch
 * must be distinct. Scratch may change on failure, while output is unchanged.
 * This only composes the ring, without publishing a menu or other layers. */
int nexus_v1_magic_ring_compose(
    Nexus_V1_SceneVdp1WordSurface *output, Nexus_V1_SceneVdp1WordSurface *scratch,
    const uint8_t *menu, size_t menu_size, unsigned selection);

/* As above, with the first ring command placed in the active command list.
 * The selected sprite is at first_command + 9. */
int nexus_v1_magic_ring_compose_at(
    Nexus_V1_SceneVdp1WordSurface *output, Nexus_V1_SceneVdp1WordSurface *scratch,
    const uint8_t *menu, size_t menu_size, unsigned selection, uint16_t first_command);

typedef struct {
    const uint8_t *menu;
    size_t menu_size;
    unsigned selection;
    int after_scene_verified;
} Nexus_V1_MagicRingOverlay;

/* Optional render cache. It retains verified copies of the menu and display
 * state, and rechecks them when their bytes change. */
typedef struct Nexus_V1_MagicRingRenderCache Nexus_V1_MagicRingRenderCache;
Nexus_V1_MagicRingRenderCache *nexus_v1_magic_ring_render_cache_create(void);
void nexus_v1_magic_ring_render_cache_destroy(Nexus_V1_MagicRingRenderCache *cache);
int nexus_v1_magic_ring_render_cached(Nexus_V1_MagicRingRenderCache *cache,
    Nexus_V1_SceneVdp1WordSurface *output, Nexus_V1_SceneVdp1WordSurface *scratch,
    const Nexus_V1_MagicRingOverlay *ring, const uint8_t *cram, size_t cram_size,
    const uint8_t *registers, size_t registers_size, uint16_t first_command);

#endif
