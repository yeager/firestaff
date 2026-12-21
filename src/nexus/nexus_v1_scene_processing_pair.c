#include "nexus_v1_scene_processing_pair.h"

static uint16_t pair_word(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static uint32_t pair_long(const uint8_t *p)
{
    return ((uint32_t)pair_word(p) << 16) | pair_word(p + 2);
}

static int pair_span(uint32_t address, size_t count, size_t stride, unsigned alignment, size_t *offset)
{
    if (address < UINT32_C(0x06000000) || address >= UINT32_C(0x06100000) ||
        address % alignment || count > 0x100000u / stride) return 0;
    *offset = address - UINT32_C(0x06000000);
    return count * stride <= 0x100000u - *offset;
}

static int pair_overlap(size_t a, size_t an, size_t b, size_t bn)
{
    return an && bn && a < b + bn && b < a + an;
}

int nexus_v1_scene_processing_pair_bind(const uint8_t *ram, size_t size, int verified,
    uint32_t scene_node, uint32_t first_slot, uint32_t second_slot,
    Nexus_V1_SceneProcessingPair *output)
{
    Nexus_V1_SceneProcessingPair result;
    size_t scene, mesh, first, second, faces, visibility, vertices, normals;
    uint32_t face_address, visibility_address, vertex_address, normal_address;
    if (!verified || !ram || size != 0x100000u || !output ||
        !pair_span(scene_node, 1, 36, 4, &scene) ||
        !pair_span(first_slot, 1, 48, 4, &first) ||
        !pair_span(second_slot, 1, 48, 4, &second) ||
        pair_overlap(first, 48, second, 48) || pair_overlap(scene, 36, first, 48) ||
        pair_overlap(scene, 36, second, 48)) return 0;
    result.mesh_address = pair_long(ram + scene + 24);
    if (!pair_span(result.mesh_address, 1, 24, 4, &mesh)) return 0;
    result.vertex_count = pair_word(ram + mesh + 4);
    result.face_count = pair_word(ram + mesh + 6);
    result.first_face_count = result.face_count / 2u;
    vertex_address = pair_long(ram + mesh + 8);
    face_address = pair_long(ram + mesh + 16);
    normal_address = pair_long(ram + mesh + 20);
    visibility_address = pair_long(ram + first + 8);
    if (!result.vertex_count || !pair_span(vertex_address, result.vertex_count, 12, 4, &vertices) ||
        !pair_span(face_address, result.face_count, 12, 2, &faces) ||
        !pair_span(normal_address, result.face_count, 12, 4, &normals) ||
        !pair_span(visibility_address, result.face_count, 4, 4, &visibility) ||
        pair_long(ram + first) != result.first_face_count ||
        pair_long(ram + second) != result.face_count - result.first_face_count ||
        pair_long(ram + first + 4) != face_address ||
        pair_long(ram + second + 4) != face_address + result.first_face_count * 12u ||
        pair_long(ram + second + 8) != visibility_address + result.first_face_count * 4u ||
        pair_overlap(first, 48, faces, result.face_count * 12u) ||
        pair_overlap(second, 48, faces, result.face_count * 12u) ||
        pair_overlap(first, 48, visibility, result.face_count * 4u) ||
        pair_overlap(second, 48, visibility, result.face_count * 4u) ||
        pair_overlap(faces, result.face_count * 12u, visibility, result.face_count * 4u)) return 0;
    result.face_address = face_address;
    result.visibility_address = visibility_address;
    *output = result;
    return 1;
}
