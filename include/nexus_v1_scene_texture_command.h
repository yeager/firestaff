#ifndef NEXUS_V1_SCENE_TEXTURE_COMMAND_H
#define NEXUS_V1_SCENE_TEXTURE_COMMAND_H
#include <stdint.h>

typedef struct {
    uint32_t rotation_control;
    uint32_t state_pmod;
    uint32_t context_pmod;
    uint32_t palette_mode;
    uint32_t colour_base;
    /* Words 0, 2, 4 and 6 of the resolved 10-byte texture descriptor. */
    uint16_t descriptor[4];
} Nexus_V1_SceneTextureCommandFields;

typedef struct {
    uint16_t control, pmod, colour, source, size;
} Nexus_V1_SceneTextureCommandWords;

/* Assemble the five VDP1 fields written by the SH-2 textured-face path
 * 0x0608f53e..0x0608f570. The caller supplies the resolved descriptor and
 * state from the same renderer context. Link and corner words are handled separately.
 * This function does not resolve a material or authorize a draw. */
int nexus_v1_scene_texture_command(const Nexus_V1_SceneTextureCommandFields *input,
                                    Nexus_V1_SceneTextureCommandWords *output);
#endif
