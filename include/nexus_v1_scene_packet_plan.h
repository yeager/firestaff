#ifndef NEXUS_V1_SCENE_PACKET_PLAN_H
#define NEXUS_V1_SCENE_PACKET_PLAN_H

#include "nexus_v1_scene_bounds_walk.h"
#include "nexus_v1_relocated_scene_directory.h"
#include "nexus_v1_scene_vdp1_raster.h"

typedef struct {
    Nexus_V1_ScenePacketOrigin origin;
    Nexus_SceneDirectoryResult ownership;
    Nexus_V1_RelocatedFaceOwner owner;
    uint8_t packet[32];
} Nexus_V1_SceneBoundPacket;

/* Order recorded packets by the retail bucket sequence and bind each face to
 * the authenticated Structure3 payload. External or changed faces retain an
 * explicit non-bound status and cannot use owner. Packet link words are still
 * in their pre-link form. No rendering permission is implied. Output and count
 * remain unchanged on failure. All input and output buffers must be distinct. */
int nexus_v1_scene_packet_plan(const uint8_t *ram, size_t size, int verified,
    uint32_t directory, const uint8_t *payload, size_t payload_size,
    uint16_t material_base, const Nexus_V1_ScenePacketOrigin *origins, size_t origin_count,
    Nexus_V1_SceneBoundPacket *output, size_t capacity, size_t *count);

/* Render a recorded title walk in retail bucket order using checked
 * Structure3 or procedural-grid ownership and the active texture bank.
 * This currently accepts indexed textured packets with relocatable CLUTs.
 * The caller supplies verified scene resources and clip state. Scratch may
 * change on failure, while output and receipt remain unchanged. */
int nexus_v1_title_rasterize_recorded_packets(
    Nexus_V1_SceneVdp1WordSurface *output, Nexus_V1_SceneVdp1WordSurface *scratch,
    const uint8_t *ram, size_t ram_size, int verified, uint32_t directory,
    const uint8_t *dgn, size_t dgn_size, const uint8_t *dm, size_t dm_size,
    const Nexus_V1_ScenePacketOrigin *origins, size_t origin_count,
    const Nexus_V1_SceneVdp1Bank *bank, const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_SceneVdp1RasterWorkspace *workspace, Nexus_V1_SceneVdp1BatchReceipt *receipt);

#endif
