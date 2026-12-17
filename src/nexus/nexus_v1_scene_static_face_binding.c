#include "nexus_v1_scene_static_face_binding.h"
#include "nexus_v1_scene_material_binding.h"
#include <string.h>

static uint16_t read_word(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

int nexus_v1_scene_static_face_binding(const uint8_t source[12],
    const uint8_t runtime[12], uint16_t material_base,
    Nexus_V1_SceneStaticFaceBinding *output)
{
    Nexus_V1_SceneStaticFaceBinding result;
    if (!source || !runtime || !output || memcmp(source, runtime, 10)) return 0;
    result.flags = read_word(source + 8);
    result.source_selector = read_word(source + 10);
    result.runtime_selector = read_word(runtime + 10);
    /* 0608f1e4..0608f27c selects projection mode 1. Restrict this
     * helper to the static selector range used by the source decoder.
     * Bit 11 selects the remapping table and requires another path. */
    if ((result.flags & 0xc000u) != 0x4000u ||
        (result.source_selector & 0xff00u) ||
        nexus_v1_scene_material_relocate(result.flags, result.source_selector,
                                         material_base) != result.runtime_selector)
        return 0;
    *output = result;
    return 1;
}
