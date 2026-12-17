#include "nexus_v1_scene_vdp1_packet.h"
#include <string.h>

int nexus_v1_scene_vdp1_packet(const Nexus_V1_SceneTextureFace *face,
                                const Nexus_V1_SceneVdp1PacketState *state,
                                uint8_t *output, size_t output_size)
{
    uint16_t words[16];
    uint8_t bytes[NEXUS_V1_VDP1_PACKET_BYTES];
    size_t i;
    if (!face || !state || !output || output_size < sizeof(bytes) ||
        (face->words.control & 0x000fu) != 2u || (face->words.control & 0x8000u))
        return 0;
    words[0] = face->words.control;
    words[1] = state->link;
    words[2] = face->words.pmod;
    words[3] = face->words.colour;
    words[4] = face->words.source;
    words[5] = face->words.size;
    for (i = 0; i < 4; ++i) {
        words[6 + 2*i] = (uint16_t)(face->corners[i] >> 16);
        words[7 + 2*i] = (uint16_t)face->corners[i];
    }
    words[14] = state->gouraud;
    words[15] = state->reserved;
    for (i = 0; i < 16; ++i) {
        bytes[2*i] = (uint8_t)(words[i] >> 8);
        bytes[2*i + 1] = (uint8_t)words[i];
    }
    memcpy(output, bytes, sizeof(bytes));
    return 1;
}

int nexus_v1_scene_vdp1_link(uint32_t target_byte_offset, uint16_t *link)
{
    if (!link || target_byte_offset > UINT32_C(0x7ffe0) ||
        (target_byte_offset & UINT32_C(31))) return 0;
    *link = (uint16_t)(target_byte_offset >> 3);
    return 1;
}
