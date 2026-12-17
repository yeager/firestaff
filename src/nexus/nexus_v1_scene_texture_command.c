#include "nexus_v1_scene_texture_command.h"

int nexus_v1_scene_texture_command(const Nexus_V1_SceneTextureCommandFields *in,
                                    Nexus_V1_SceneTextureCommandWords *out)
{
    Nexus_V1_SceneTextureCommandWords words;
    uint32_t colour;
    if (!in || !out) return 0;
    words.control = (uint16_t)(UINT32_C(0x1002) | ((in->rotation_control & 0xc000u) >> 10));
    words.pmod = (uint16_t)((in->state_pmod & ~UINT32_C(0x38)) | 4u |
                            in->descriptor[2] | in->context_pmod);
    colour = in->descriptor[3];
    if (in->palette_mode == 8u) colour = colour * 4u + in->colour_base;
    words.colour = (uint16_t)colour;
    words.source = in->descriptor[0];
    words.size = in->descriptor[1];
    *out = words;
    return 1;
}
