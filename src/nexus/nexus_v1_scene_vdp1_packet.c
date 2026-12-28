#include "nexus_v1_scene_vdp1_packet.h"
#include <string.h>

static uint16_t packet_word(const uint8_t *p)
{
    return (uint16_t)(((unsigned)p[0] << 8) | p[1]);
}

int nexus_v1_scene_vdp1_packet_decode(const uint8_t *packet, size_t size,
    uint16_t descriptor_index, Nexus_V1_SceneTextureFace *face,
    Nexus_V1_SceneVdp1PacketState *state)
{
    Nexus_V1_SceneTextureFace decoded;
    Nexus_V1_SceneVdp1PacketState fields;
    if (!packet || size < 32u || !face || !state || descriptor_index >= 0x800u ||
        (packet_word(packet) & 0x800fu) != 2u) return 0;
    decoded.words.control = packet_word(packet);
    decoded.words.pmod = packet_word(packet + 4);
    decoded.words.colour = packet_word(packet + 6);
    decoded.words.source = packet_word(packet + 8);
    decoded.words.size = packet_word(packet + 10);
    decoded.descriptor_index = descriptor_index;
    for (size_t i = 0; i < 4; ++i)
        decoded.corners[i] = ((uint32_t)packet_word(packet + 12 + i * 4u) << 16) |
            packet_word(packet + 14 + i * 4u);
    fields.link = packet_word(packet + 2);
    fields.gouraud = packet_word(packet + 28);
    fields.reserved = packet_word(packet + 30);
    *face = decoded;
    *state = fields;
    return 1;
}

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

static void control_word(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)(value >> 8);
    p[1] = (uint8_t)value;
}

int nexus_v1_scene_vdp1_control_fields(const uint8_t *dm, size_t size,
    int verified, Nexus_V1_Vdp1ControlCommand command,
    const uint16_t coordinates[4], uint8_t *packet, size_t packet_size)
{
    uint16_t control;
    if (!verified || !dm || size < 0x73900u || !coordinates || !packet ||
        packet_size < NEXUS_V1_VDP1_PACKET_BYTES) return 0;
    /* Retail writers at 060837be, 060837fc and 06083832.
     * The literal words are read from DM.BIN at 060838f8..060838fc. */
    if (dm[0x738f8] != 0x10 || dm[0x738f9] != 0x0a ||
        dm[0x738fa] != 0x10 || dm[0x738fb] != 0x09 ||
        dm[0x738fc] != 0x10 || dm[0x738fd] != 0x08) return 0;
    switch (command) {
    case NEXUS_V1_VDP1_USER_CLIP:
        control = 0x1008;
        if (dm[0x73862] != 0x81 || dm[0x73862 + 1] != 0x4a) return 0;
        break;
    case NEXUS_V1_VDP1_SYSTEM_CLIP:
        control = 0x1009;
        if (dm[0x73824] != 0x81 || dm[0x73824 + 1] != 0x4a) return 0;
        break;
    case NEXUS_V1_VDP1_LOCAL_COORDINATE:
        control = 0x100a;
        if (dm[0x737e6] != 0x81 || dm[0x737e6 + 1] != 0x46) return 0;
        break;
    default: return 0;
    }
    control_word(packet, control);
    if (command != NEXUS_V1_VDP1_SYSTEM_CLIP) {
        control_word(packet + 12, coordinates[0]);
        control_word(packet + 14, coordinates[1]);
    }
    if (command != NEXUS_V1_VDP1_LOCAL_COORDINATE) {
        control_word(packet + 20, coordinates[2]);
        control_word(packet + 22, coordinates[3]);
    }
    return 1;
}
