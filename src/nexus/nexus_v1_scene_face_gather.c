#include "nexus_v1_scene_face_gather.h"

int nexus_v1_scene_face_gather(const Nexus_V1_DgnStructure3Face *face,
                               const uint16_t (*screen)[2], size_t vertex_count,
                               uint32_t output[4])
{
    uint32_t words[4];
    unsigned i;
    if (!face || !screen || !output) return 0;
    for (i = 0; i < 4; ++i) {
        size_t index = face->vertex_indexes[i];
        if (index >= vertex_count) return 0;
        words[i] = ((uint32_t)screen[index][0] << 16) | screen[index][1];
    }
    for (i = 0; i < 4; ++i) output[i] = words[i];
    return 1;
}

int nexus_v1_scene_face_screen_visible(const Nexus_V1_DgnStructure3Face *face,
    const uint16_t (*screen)[2], size_t vertices, Nexus_V1_SceneClipBounds bounds)
{
    uint32_t words[4];
    unsigned i;
    int left = 1, right = 1, top = 1, bottom = 1;
    if (bounds.left >= bounds.right || bounds.top >= bounds.bottom ||
        !nexus_v1_scene_face_gather(face, screen, vertices, words)) return -1;
    for (i = 0; i < 4; ++i) {
        unsigned ux = words[i] >> 16, uy = words[i] & 0xffffu;
        int x = ux >= 32768u ? (int)ux - 65536 : (int)ux;
        int y = uy >= 32768u ? (int)uy - 65536 : (int)uy;
        /* SH-2 0608f0e4..0608f16c accepts coordinates on each edge. */
        if (x >= bounds.left) left = 0;
        if (x <= bounds.right) right = 0;
        if (y >= bounds.top) top = 0;
        if (y <= bounds.bottom) bottom = 0;
    }
    return !(left || right || top || bottom);
}
