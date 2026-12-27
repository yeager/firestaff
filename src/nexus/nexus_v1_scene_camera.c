#include "nexus_v1_scene_camera.h"
#include "nexus_v1_scene_node.h"
#include "nexus_v1_fixed_projection.h"
#include <limits.h>
#include <string.h>

static uint16_t read16(const uint8_t *p)
{
    return (uint16_t)(((unsigned)p[0] << 8) | p[1]);
}

static uint32_t read32(const uint8_t *p)
{
    return ((uint32_t)read16(p) << 16) | read16(p + 2);
}

static int32_t signed_word(uint32_t value)
{
    return value <= INT32_MAX ? (int32_t)value : -1 - (int32_t)(UINT32_MAX - value);
}

void nexus_v1_scene_initial_parent(int32_t output[12])
{
    /* SH-2 0608a0ac..0608a0b6 and 0608a26c..0608a280 use
     * 06088916..06088948 to copy the identity at 06097724.
     * The destination is selected through the matrix control record. */
    static const int32_t identity[12] = {
        65536, 0, 0, 0,
        0, 65536, 0, 0,
        0, 0, 65536, 0
    };
    size_t i;
    if (output) for (i = 0; i < 12; ++i) output[i] = identity[i];
}

int nexus_v1_scene_camera_decode(const uint8_t *bytes, size_t size,
                                 Nexus_V1_SceneCamera *camera)
{
    Nexus_V1_SceneCamera result;
    size_t i;
    if (!bytes || size < 36 || !camera) return 0;
    for (i = 0; i < 3; ++i) {
        result.first_translation[i] = signed_word(read32(bytes + 4 * i));
        result.origin_translation[i] = signed_word(read32(bytes + 12 + 4 * i));
        result.angles[i] = read16(bytes + 24 + 2 * i);
    }
    result.order = read32(bytes + 32);
    *camera = result;
    return 1;
}

int nexus_v1_scene_camera_transform(const Nexus_V1_SceneCamera *camera,
                                    const uint8_t *dm_bin, size_t dm_size,
                                    const int32_t parent[12], int32_t output[12])
{
    static const unsigned orders[6][3] = {
        {0, 1, 2}, {1, 0, 2}, {0, 2, 1},
        {2, 0, 1}, {2, 1, 0}, {1, 2, 0}
    };
    Nexus_V1_SceneNode node = {0};
    int32_t basis[12], matrix[12], translation[12], result[12], identity[12];
    size_t i;
    if (!camera || !parent || !output) return 0;
    nexus_v1_scene_initial_parent(identity);
    for (i = 0; i < 12; ++i) {
        if (i % 4 == 2 && parent[i] == INT32_MIN) return 0;
        basis[i] = i % 4 == 2 ? -parent[i] : parent[i];
        translation[i] = identity[i];
    }
    for (i = 0; i < 3; ++i) {
        if (camera->origin_translation[i] == INT32_MIN) return 0;
        node.translation[i] = camera->first_translation[i];
        translation[4 * i + 3] = -camera->origin_translation[i];
    }
    node.kind = camera->order < 6 ? (uint16_t)camera->order : 6;
    if (camera->order < 6) {
        node.rotation_count = 3;
        for (i = 0; i < 3; ++i) {
            unsigned axis = orders[camera->order][i];
            node.rotations[i].operation = (uint8_t)(axis + 4);
            node.rotations[i].angle = axis < 2 ?
                (uint16_t)(0u - camera->angles[axis]) : camera->angles[axis];
        }
    }
    if (!nexus_v1_scene_node_transform(&node, dm_bin, dm_size, basis, matrix) ||
        !nexus_v1_fixed_compose(matrix, translation, result)) return 0;
    for (i = 0; i < 12; ++i) output[i] = result[i];
    return 1;
}

int nexus_v1_scene_camera_publish_bounds(uint8_t *ram, size_t ram_size, int verified,
    const uint8_t *dm, size_t dm_size, const int32_t parent[12])
{
    Nexus_V1_SceneCamera camera;
    int32_t matrix[12];
    if (!verified || !ram || ram_size != 0x100000u || !dm || dm_size != 555144u ||
        !parent || memcmp(ram + 0x8a0ac, dm + 0x7a0ac, 0x0cu) ||
        read32(ram + 0x8a158) != UINT32_C(0x060969d4) ||
        read32(ram + 0x8a174) != UINT32_C(0x0609707c) ||
        !nexus_v1_scene_camera_decode(ram + 0x9707c, 36, &camera) ||
        !nexus_v1_scene_camera_transform(&camera, dm, dm_size, parent, matrix)) return 0;
    /* 0608A0AC..0608A0B6 selects 060969D4 as the camera matrix output. */
    for (size_t i = 0; i < 12; ++i) {
        uint32_t v = (uint32_t)matrix[i];
        uint8_t *p = ram + 0x969d4 + 4*i;
        p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16);
        p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v;
    }
    return 1;
}
