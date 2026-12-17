#include "nexus_v1_scene_material_binding.h"
#include <string.h>

static unsigned material_word(const uint8_t *p)
{
    return ((unsigned)p[0] << 8) | p[1];
}

static int relocated_face(unsigned flags, unsigned material)
{
    return (flags & 0xc000u) == 0x4000u && !(material & 0x0800u);
}

uint16_t nexus_v1_scene_material_relocate(uint16_t flags, uint16_t material,
                                         uint16_t material_base)
{
    if (relocated_face(flags, material)) return (uint16_t)(material + material_base);
    return material;
}

int nexus_v1_scene_material_binding(const uint8_t *source, size_t source_size,
                                    const uint8_t *runtime, size_t runtime_size,
                                    size_t face_count, uint16_t *offset)
{
    uint16_t base = 0;
    int found = 0;
    size_t i;
    if (!source || !runtime || !offset || !face_count ||
        face_count > source_size / 12 || face_count > runtime_size / 12) return 0;
    for (i = 0; i < face_count; ++i) {
        const uint8_t *s = source + i * 12, *r = runtime + i * 12;
        uint16_t flags = (uint16_t)material_word(s+8);
        uint16_t a = (uint16_t)material_word(s+10), b = (uint16_t)material_word(r+10);
        if (memcmp(s, r, 10)) return 0;
        if (relocated_face(flags, a)) {
            uint16_t candidate = (uint16_t)(b - a);
            if (found && candidate != base) return 0;
            base = candidate;
            found = 1;
        } else if (a != b) return 0;
    }
    if (!found) return 0;
    *offset = base;
    return 1;
}
