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

/* Encode a 32-byte-aligned VDP1 VRAM target for a jump or call link.
 * The caller determines command order and jump mode. Output is unchanged
 * when the address is outside VDP1 VRAM or unaligned. */
int nexus_v1_scene_vdp1_link(uint32_t target_byte_offset, uint16_t *link);

#endif
