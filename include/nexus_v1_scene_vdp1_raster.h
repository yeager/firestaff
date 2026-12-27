#ifndef NEXUS_V1_SCENE_VDP1_RASTER_H
#define NEXUS_V1_SCENE_VDP1_RASTER_H
#include "nexus_v1_scene_vdp1_packet.h"
#include "nexus_v1_scene_depth_bucket.h"
#include "nexus_v1_vdp1_ymir_stepper_capture.h"

/* Expand the 32 source luminance levels into four-corner Gouraud tables.
 * table_base is a VDP1 address in units of eight bytes. The caller binds
 * the verified source LUT to the active scene and owns the VRAM buffer.
 * Invalid input leaves VRAM unchanged. */
int nexus_v1_scene_shade_tables_load(const uint8_t *levels, size_t level_count,
    int source_verified, uint16_t table_base, uint8_t *vram_bus, size_t vram_size);
/* Populate both reserved Gouraud buffers. The caller establishes ownership
 * of both non-overlapping VDP1 address ranges. */
int nexus_v1_scene_shade_tables_load_pair(const uint8_t *levels, size_t count,
    int source_verified, uint16_t first, uint16_t second,
    uint8_t *vram_bus, size_t vram_size);

/* Check the same source-generated tables in a captured VDP1 VRAM image. */
int nexus_v1_scene_shade_tables_match(const uint8_t *levels, size_t level_count,
    int source_verified, uint16_t table_base, const uint8_t *vram_bus, size_t vram_size);

/* Storage for the VDP1 draw buffer and its last-writer indices. */
typedef Nexus_V1_Vdp1YmirCaptureSurface Nexus_V1_SceneVdp1Surface;

typedef struct {
    uint8_t *decoded_pixels;
    size_t decoded_capacity;
    uint8_t *packed_image;
    size_t packed_capacity;
} Nexus_V1_SceneVdp1RasterWorkspace;

typedef struct {
    int state_verified;
    int source_palette_active;
    int local_x, local_y;
    int sys_clip_h, sys_clip_v;
    int user_clip_verified;
    int user_clip_x0, user_clip_y0, user_clip_x1, user_clip_y1;
    int even_odd_verified, even_odd_coord_select;
    int single_density;
    uint16_t command_index;
    /* Word-oriented VRAM normalized to little endian, for Gouraud tables. */
    const uint8_t *vram_le;
    int vram_size, vram_verified;
} Nexus_V1_SceneVdp1RasterState;

typedef struct {
    int valid;
    int pixels_written;
    int transparent_texels;
    int clipped_pixels;
} Nexus_V1_SceneVdp1RasterReceipt;

/* Rasterize one source-bound distorted sprite using Ymir's integer stepper.
 * The caller binds the face, packet and state to the same scene instance,
 * attests the DGN hash and supplies active palette/clip state. Workspace
 * buffers must be distinct and may be changed on failure. The surface is
 * unchanged on failure. This operation grants no frame submission or
 * presentation permission. */
int nexus_v1_scene_vdp1_rasterize(
    Nexus_V1_SceneVdp1Surface *surface,
    const uint8_t *dgn, int dgn_size, int source_hash_verified,
    const Nexus_V1_DgnStructure3Face *source_face,
    const Nexus_V1_SceneTextureFace *command,
    const Nexus_V1_SceneVdp1PacketState *packet_state,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_SceneVdp1RasterWorkspace *workspace,
    Nexus_V1_SceneVdp1RasterReceipt *receipt);
/* Native VDP1 framebuffer words retain the MSB and palette codes required
 * by VDP2. Initialize words to the hardware clear value and owners to
 * NEXUS_V1_VDP1_YMIR_CAPTURE_NO_OWNER before the first draw. */
typedef struct {
    uint16_t words[NEXUS_FB_W * NEXUS_FB_H];
    uint16_t command_owner[NEXUS_FB_W * NEXUS_FB_H];
} Nexus_V1_SceneVdp1WordSurface;

typedef struct {
    const uint8_t *descriptors;
    size_t count;
    uint16_t first;
    uint32_t palette_vram_base;
    const uint8_t *vram_bus;
    size_t vram_size;
} Nexus_V1_SceneVdp1Bank;

/* Rasterize a static face only after its command, loaded descriptor, image
 * and active CLUT agree with the authenticated source. VRAM uses Saturn bus
 * byte order. The caller binds the bank and raster state to the same frame.
 * A failed join leaves the surface unchanged. */
int nexus_v1_scene_vdp1_rasterize_bank_words(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const uint8_t *dgn, int dgn_size, int source_hash_verified,
    const Nexus_V1_DgnStructure3Face *source_face,
    const Nexus_V1_SceneTextureFace *command,
    const Nexus_V1_SceneVdp1Bank *bank,
    const Nexus_V1_SceneVdp1PacketState *packet_state,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_SceneVdp1RasterWorkspace *workspace,
    Nexus_V1_SceneVdp1RasterReceipt *receipt);

/* Rasterize an independently source-bound bus-order packet. The source
 * face must be the authenticated, unremapped Structure3 row for this packet.
 * The bank join checks the descriptor, image and palette before drawing. */
int nexus_v1_scene_vdp1_rasterize_bank_packet_words(
    Nexus_V1_SceneVdp1WordSurface *surface, const uint8_t *dgn, int dgn_size,
    int source_hash_verified, const Nexus_V1_DgnStructure3Face *source_face,
    const uint8_t *packet, size_t packet_size, const Nexus_V1_SceneVdp1Bank *bank,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_SceneVdp1RasterWorkspace *workspace, Nexus_V1_SceneVdp1RasterReceipt *receipt);

/* Relocate an indexed CLUT packet from the live renderer's colour base to
 * the host bank's palette allocation. Validate the original descriptor and
 * colour word before relocation. The original packet remains unchanged. */
int nexus_v1_scene_vdp1_rasterize_bank_relocated_packet_words(
    Nexus_V1_SceneVdp1WordSurface *surface, const uint8_t *dgn, int dgn_size,
    int source_hash_verified, const Nexus_V1_DgnStructure3Face *source_face,
    const uint8_t *packet, size_t packet_size, uint32_t source_colour_base,
    const Nexus_V1_SceneVdp1Bank *bank, const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_SceneVdp1RasterWorkspace *workspace, Nexus_V1_SceneVdp1RasterReceipt *receipt);


int nexus_v1_scene_vdp1_rasterize_words(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const uint8_t *dgn, int dgn_size, int source_hash_verified,
    const Nexus_V1_DgnStructure3Face *source_face,
    const Nexus_V1_SceneTextureFace *command,
    const Nexus_V1_SceneVdp1PacketState *packet_state,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_SceneVdp1RasterWorkspace *workspace,
    Nexus_V1_SceneVdp1RasterReceipt *receipt);

typedef struct {
    const Nexus_V1_DgnStructure3Face *face;
    const Nexus_V1_SceneTextureFace *command;
    Nexus_V1_SceneVdp1PacketState packet;
    Nexus_V1_SceneVdp1RasterState state;
} Nexus_V1_SceneVdp1Draw;

typedef struct {
    size_t commands;
    size_t pixels_written;
    size_t transparent_texels;
    size_t clipped_pixels;
} Nexus_V1_SceneVdp1BatchReceipt;

/* Draw source-bound commands in the supplied submission order. The caller
 * establishes that order and binds every item to the same frame and bank.
 * The scratch surface and raster workspace must be distinct from the output
 * and inputs. On failure scratch may change, but output and receipt do not. */
int nexus_v1_scene_vdp1_rasterize_bank_batch(
    Nexus_V1_SceneVdp1WordSurface *output, Nexus_V1_SceneVdp1WordSurface *scratch,
    const uint8_t *dgn, int dgn_size, int source_hash_verified,
    const Nexus_V1_SceneVdp1Bank *bank, const Nexus_V1_SceneVdp1Draw *draws,
    size_t count, Nexus_V1_SceneVdp1RasterWorkspace *workspace,
    Nexus_V1_SceneVdp1BatchReceipt *receipt);
/* Rasterize a completed queue in the explicitly selected bucket order.
 * Ground node identity selects the generated-grid texture mapping. The caller
 * binds the queue, bank, and raster state to the same scene. Scratch may
 * change on failure; output and receipt change only on success. */
int nexus_v1_scene_vdp1_rasterize_queue(
    Nexus_V1_SceneVdp1WordSurface *output, Nexus_V1_SceneVdp1WordSurface *scratch,
    const uint8_t *dgn, int dgn_size, int source_hash_verified,
    const Nexus_V1_SceneVdp1Bank *bank, const Nexus_V1_SceneDrawQueue *queue,
    uint32_t ground_node_index, uint16_t ground_selector_base, int descending,
    const Nexus_V1_SceneVdp1PacketState *packet,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_SceneVdp1RasterWorkspace *workspace, Nexus_V1_SceneVdp1BatchReceipt *receipt);
/* As above, with optional per-face source Gouraud table selection. */
int nexus_v1_scene_vdp1_rasterize_queue_shaded(
    Nexus_V1_SceneVdp1WordSurface *output, Nexus_V1_SceneVdp1WordSurface *scratch,
    const uint8_t *dgn, int dgn_size, int source_hash_verified,
    const Nexus_V1_SceneVdp1Bank *bank, const Nexus_V1_SceneDrawQueue *queue,
    uint32_t ground_node_index, uint16_t ground_selector_base, int descending,
    const Nexus_V1_SceneVdp1PacketState *packet, const Nexus_V1_SceneShadeState *shading,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_SceneVdp1RasterWorkspace *workspace, Nexus_V1_SceneVdp1BatchReceipt *receipt);
/* Insert one caller-owned draw at its ordinal in the queue. Subsequent
 * commands see its framebuffer writes, including for colour calculation.
 * The inserted command consumes one ordinal. Output and receipt are
 * unchanged on failure. */
typedef int (*Nexus_V1_SceneVdp1InsertDraw)(
    Nexus_V1_SceneVdp1WordSurface *surface, void *context);
int nexus_v1_scene_vdp1_rasterize_queue_insert(
    Nexus_V1_SceneVdp1WordSurface *output, Nexus_V1_SceneVdp1WordSurface *scratch,
    const uint8_t *dgn, int dgn_size, int source_hash_verified,
    const Nexus_V1_SceneVdp1Bank *bank, const Nexus_V1_SceneDrawQueue *queue,
    uint32_t ground_node_index, uint16_t ground_selector_base, int descending,
    const Nexus_V1_SceneVdp1PacketState *packet, const Nexus_V1_SceneShadeState *shading,
    const Nexus_V1_SceneVdp1RasterState *state, Nexus_V1_SceneVdp1RasterWorkspace *workspace,
    size_t before, Nexus_V1_SceneVdp1InsertDraw insert, void *context,
    Nexus_V1_SceneVdp1BatchReceipt *receipt);
#endif
