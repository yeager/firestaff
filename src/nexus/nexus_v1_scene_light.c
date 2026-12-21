#include "nexus_v1_scene_light.h"
#include "nexus_v1_scene_node.h"
#include "nexus_v1_face_visibility.h"

#include <limits.h>
#include <string.h>

static uint16_t light_word(const uint8_t *p)
{
    return (uint16_t)(((unsigned)p[0] << 8) | p[1]);
}

static int32_t light_long(const uint8_t *p)
{
    uint32_t v = ((uint32_t)light_word(p) << 16) | light_word(p + 2);
    return v <= INT32_MAX ? (int32_t)v : -1 - (int32_t)(UINT32_MAX - v);
}

static void light_store(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v;
}

int nexus_v1_scene_light_title_apply(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uintptr_t source = (uintptr_t)dm, dest = (uintptr_t)ram;
    Nexus_V1_SceneNode node = {0};
    int32_t identity[12], matrix[12], vector[3], direction[3];
    if (!verified || !dm || dm_size != 555144U || !ram || ram_size != 0x100000U ||
        (source <= dest ? dest - source < dm_size : source - dest < ram_size))
        return 0;
    for (size_t i = 0; i < dm_size; ++i) {
        hash ^= dm[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0x8d82bb551f4c5b67) ||
        memcmp(ram + 0x89240, dm + 0x79240, 0x7e) ||
        memcmp(ram + 0x8a284, dm + 0x7a284, 0x3a) ||
        memcmp(ram + 0x97724, dm + 0x87724, 48)) return 0;
    for (size_t i = 0; i < 12; ++i) identity[i] = light_long(ram + 0x97724 + i*4);
    for (size_t i = 0; i < 3; ++i) vector[i] = light_long(ram + 0x97440 + i*4);
    /* 060111BE and 060114DC call 06089240 with R4=1.
     * The direct path copies four words from 0604BE30 to 0609705C.
     * 0608A284 rotates the identity in Z, Y, X order, then transforms
     * the source vector into 06097064. */
    node.rotation_count = 3;
    for (size_t i = 0; i < 3; ++i) {
        size_t axis = 2 - i;
        node.rotations[i].angle = light_word(ram + 0x4be30 + axis*2);
        node.rotations[i].operation = (uint8_t)(axis + 4);
    }
    if (!nexus_v1_scene_node_transform_sh2(&node, dm, dm_size, identity, matrix) ||
        !nexus_v1_face_transform_normal(matrix, vector, direction)) return 0;
    ram[0x97040] = 0;
    ram[0x97041] = 1;
    light_store(ram + 0x97044, UINT32_C(0x06096a04));
    light_store(ram + 0x97048, UINT32_C(0x06096a04));
    memcpy(ram + 0x9705c, ram + 0x4be30, 8);
    for (size_t i = 0; i < 12; ++i)
        light_store(ram + 0x96a04 + i*4, (uint32_t)matrix[i]);
    for (size_t i = 0; i < 3; ++i)
        light_store(ram + 0x97064 + i*4, (uint32_t)direction[i]);
    return 1;
}

int nexus_v1_scene_light_title_update(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t ram_size, int verified)
{
    uint32_t slot;
    uint16_t angle, previous;
    if (!verified || !dm || dm_size != 555144U || !ram || ram_size != 0x100000U ||
        memcmp(ram + 0x114d0, dm + 0x14d0, 0x16) ||
        memcmp(ram + 0x112b0, dm + 0x12b0, 2)) return 0;
    slot = (uint32_t)light_long(ram + 0x64568);
    if (slot < UINT32_C(0x06000000) || slot > UINT32_C(0x060fffee) ||
        (slot & 1u)) return 0;
    /* 060114D0..060114DE loads the slot through 06064568 and adds
     * the word at 060494E4 to its word at offset 16. The store wraps
     * to 16 bits before 06089240 copies the angle record. */
    angle = (uint16_t)(light_word(ram + (slot - UINT32_C(0x06000000)) + 16) +
                       light_word(ram + 0x494e4));
    previous = light_word(ram + 0x4be32);
    ram[0x4be32] = (uint8_t)(angle >> 8);
    ram[0x4be33] = (uint8_t)angle;
    if (nexus_v1_scene_light_title_apply(dm, dm_size, ram, ram_size, verified)) return 1;
    ram[0x4be32] = (uint8_t)(previous >> 8);
    ram[0x4be33] = (uint8_t)previous;
    return 0;
}

void nexus_v1_scene_light_gameplay(uint16_t heading, Nexus_V1_SceneLight *light)
{
    if (!light) return;
    light->angles[0] = 0x2000;
    light->angles[1] = heading;
    light->angles[2] = 0;
    light->vector[0] = 0;
    light->vector[1] = 0;
    light->vector[2] = -65536;
}

int nexus_v1_scene_light_direction(const Nexus_V1_SceneLight *light,
    const Nexus_V1_SceneCamera *camera, const uint8_t *dm, size_t size,
    const int32_t parent[12], int32_t direction[3])
{
    static const int32_t identity[12] = {65536,0,0,0, 0,65536,0,0, 0,0,65536,0};
    Nexus_V1_SceneNode node = {0};
    int32_t light_matrix[12], view[12], world[3], result[3];
    if (!light || !camera || !parent || !direction) return 0;
    node.rotation_count = 3;
    /* The CPU applies the third, second and first angle in that order. */
    node.rotations[0] = (Nexus_V1_SceneRotation){light->angles[2], 6};
    node.rotations[1] = (Nexus_V1_SceneRotation){light->angles[1], 5};
    node.rotations[2] = (Nexus_V1_SceneRotation){light->angles[0], 4};
    if (!nexus_v1_scene_node_transform_sh2(&node, dm, size, identity, light_matrix) ||
        !nexus_v1_scene_camera_transform(camera, dm, size, parent, view) ||
        !nexus_v1_face_transform_normal(light_matrix, light->vector, world) ||
        !nexus_v1_face_transform_normal(view, world, result)) return 0;
    direction[0] = result[0];
    direction[1] = result[1];
    direction[2] = result[2];
    return 1;
}

int nexus_v1_scene_light_title_direction(const Nexus_V1_SceneLight *light,
    uint16_t slot_angle, const uint8_t *ram, size_t ram_size,
    const Nexus_V1_SceneCamera *camera, const uint8_t *dm, size_t dm_size,
    const int32_t parent[12], int32_t direction[3])
{
    Nexus_V1_SceneLight current;
    if (!light || !ram || ram_size != 0x100000u) return 0;
    current = *light;
    /* The render pose carries the same slot angle read at 060114D4.
     * SH-2 stores the low word of the sum at 060114DE. */
    current.angles[1] = (uint16_t)(slot_angle + light_word(ram + 0x494e4));
    return nexus_v1_scene_light_direction(&current, camera, dm, dm_size, parent, direction);
}
