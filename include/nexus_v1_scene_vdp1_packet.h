#ifndef NEXUS_V1_SCENE_VDP1_PACKET_H
#define NEXUS_V1_SCENE_VDP1_PACKET_H

#include <stddef.h>
#include "nexus_v1_scene_texture_face.h"

#define NEXUS_V1_VDP1_PACKET_BYTES 32

typedef struct {
    uint16_t link;
    uint16_t gouraud;
    uint16_t reserved;
} Nexus_V1_SceneVdp1PacketState;

/* Encode a textured candidate as 16 big-endian VDP1 command words.
 * The caller supplies the link and final two words from the same command
 * state. This does not establish command order or authorize submission.
 * Output is unchanged on invalid input. */
int nexus_v1_scene_vdp1_packet(const Nexus_V1_SceneTextureFace *face,
                                const Nexus_V1_SceneVdp1PacketState *state,
                                uint8_t *output, size_t output_size);

/* Decode a bus-order distorted-sprite packet. The caller supplies the
 * independently bound descriptor index, which is not stored in the packet.
 * Output is unchanged on failure. */
int nexus_v1_scene_vdp1_packet_decode(const uint8_t *packet, size_t size,
    uint16_t descriptor_index, Nexus_V1_SceneTextureFace *face,
    Nexus_V1_SceneVdp1PacketState *state);

/* Encode a 32-byte-aligned VDP1 VRAM target for a jump or call link.
 * The caller determines command order and jump mode. Output is unchanged
 * when the address is outside VDP1 VRAM or unaligned. */
int nexus_v1_scene_vdp1_link(uint32_t target_byte_offset, uint16_t *link);

typedef enum {
    NEXUS_V1_VDP1_USER_CLIP = 8,
    NEXUS_V1_VDP1_SYSTEM_CLIP = 9,
    NEXUS_V1_VDP1_LOCAL_COORDINATE = 10
} Nexus_V1_Vdp1ControlCommand;

/* Apply the fields written by the retail SH-2 control-command writers.
 * Coordinates are raw words in AX, AY, CX, CY order. System clipping uses
 * CX and CY, and local coordinates use AX and AY. Other packet words remain
 * untouched for the command allocator and linker. The caller verifies DM.BIN
 * and owns the destination packet. Failure leaves the packet unchanged. */
int nexus_v1_scene_vdp1_control_fields(const uint8_t *dm, size_t dm_size,
    int dm_verified, Nexus_V1_Vdp1ControlCommand command,
    const uint16_t coordinates[4], uint8_t *packet, size_t packet_size);

#endif
