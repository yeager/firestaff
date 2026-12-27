#include "nexus_v1_title_camera_seed.h"
#include "nexus_v1_title_initial_angle.h"
#include "nexus_v1_title_scene_initial.h"
#include "nexus_v1_scene_pool_layout.h"
#include "nexus_v1_scene_depth_bucket.h"
#include "nexus_v1_scene_light.h"
#include "nexus_v1_scene_load.h"
#include "nexus_v1_saturn_position.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>

static uint16_t camera_word(const uint8_t *p)
{
    return (uint16_t)(((unsigned)p[0] << 8) | p[1]);
}

static uint32_t camera_long(const uint8_t *p)
{
    return ((uint32_t)camera_word(p) << 16) | camera_word(p + 2);
}

static int32_t camera_signed(uint32_t v)
{
    return v <= INT32_MAX ? (int32_t)v : -1 - (int32_t)(UINT32_MAX - v);
}

static const uint8_t *camera_pointer(const uint8_t *ram, uint32_t address, size_t n)
{
    if (address < UINT32_C(0x06000000) || (address & 3u)) return NULL;
    size_t off = address - UINT32_C(0x06000000);
    if (off > 0x100000u || n > 0x100000u - off) return NULL;
    return ram + off;
}

int nexus_v1_title_camera_seed(const uint8_t *ram, size_t size, int verified,
    const Nexus_V1_SceneCamera *previous, Nexus_V1_SceneCamera *output)
{
    Nexus_V1_SceneCamera result;
    const uint8_t *pose, *height, *source;
    uint32_t pose_address, angle_target, source_address;
    if (!verified || !ram || size != 0x100000u || !previous || !output)
        return 0;
    pose_address = camera_long(ram + 0x6455c);
    angle_target = camera_long(ram + 0x64560);
    source_address = camera_long(ram + 0x64568);
    pose = camera_pointer(ram, pose_address, 20);
    height = camera_pointer(ram, camera_long(ram + 0x64564), 20);
    source = camera_pointer(ram, source_address, 18);
    /* The two destination pointers alias in the verified title path.
     * Overlapping source and destination need instruction-by-instruction writes. */
    if (!pose || !height || !source || angle_target != pose_address ||
        (source_address < pose_address + 20u && pose_address < source_address + 18u)) return 0;
    result = *previous;
    for (size_t i = 0; i < 3; ++i) {
        uint32_t position = camera_long(pose + i*4);
        if (i == 1) position += camera_long(height + 16);
        result.origin_translation[i] = camera_signed(position);
    }
    /* 06010cf8..cfa and 06010d20..d22 write the first two source
     * angles into the aliased pose. The third word remains in the pose. */
    result.angles[0] = camera_word(source + 6);
    result.angles[1] = camera_word(source + 16);
    result.angles[2] = camera_word(pose + 16);
    result.order = 0; /* R7 at 06010d36, stored at 060893b2. */
    *output = result;
    return 1;
}

static int camera_ranges_overlap(uint32_t a, uint32_t an, uint32_t b, uint32_t bn)
{
    return a < b + bn && b < a + an;
}

static void camera_store_word(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)(value >> 8); p[1] = (uint8_t)value;
}

static void camera_store_long(uint8_t *p, uint32_t value)
{
    camera_store_word(p, (uint16_t)(value >> 16));
    camera_store_word(p + 2, (uint16_t)value);
}

int nexus_v1_title_pose_apply(uint8_t *ram, size_t size, int verified)
{
    Nexus_V1_SceneCamera previous = {0}, pose;
    uint32_t destination, source, height;
    uint8_t *p;
    if (!verified || !ram || size != 0x100000u ||
        !nexus_v1_title_camera_seed(ram, size, verified, &previous, &pose)) return 0;
    destination = camera_long(ram + 0x6455c);
    source = camera_long(ram + 0x64568);
    height = camera_long(ram + 0x64564);
    /* Reject aliasing of the intermediate position with any live input. */
    if (camera_ranges_overlap(0x0604be38u, 12, destination, 20) ||
        camera_ranges_overlap(0x0604be38u, 12, source, 18) ||
        camera_ranges_overlap(0x0604be38u, 12, height, 20) ||
        camera_ranges_overlap(destination + 12, 4, height + 16, 4)) return 0;
    p = ram + (destination - UINT32_C(0x06000000));
    camera_store_word(p + 14, pose.angles[1]);
    for (size_t i = 0; i < 3; ++i)
        camera_store_long(ram + 0x4be38 + i * 4, (uint32_t)pose.origin_translation[i]);
    camera_store_word(p + 12, pose.angles[0]);
    return 1;
}

int nexus_v1_title_placement_xz_apply(const uint8_t *dm, size_t dm_size,
    uint8_t *ram, size_t size, int verified)
{
    Nexus_V1_TitleInitialPosePointers pointers;
    uint32_t pose, slot, placement;
    int32_t position[3];
    uintptr_t source = (uintptr_t)dm, destination = (uintptr_t)ram;
    if (!verified || !ram || size != 0x100000u ||
        (source <= destination && destination - source < dm_size) ||
        (destination < source && source - destination < size) ||
        !nexus_v1_title_initial_pose_pointers(dm, dm_size, &pointers) ||
        memcmp(ram + 0x1abc0, dm + 0xabc0, 0x64)) return 0;
    pose = camera_long(ram + 0x6455c);
    slot = camera_long(ram + 0x64568);
    placement = camera_long(ram + 0x64564);
    if (pose != pointers.pose || camera_long(ram + 0x64560) != pose ||
        slot > UINT32_MAX - 40u || placement != slot + 40u ||
        !camera_pointer(ram, pose, 20) ||
        !camera_pointer(ram, placement, 16) ||
        camera_ranges_overlap(pose, 20, placement, 16) ||
        !nexus_v1_saturn_placement_position(
            ram + (placement - 0x06000000u), 16, 0, position)) return 0;
    camera_store_long(ram + (pose - 0x06000000u), (uint32_t)position[0]);
    camera_store_long(ram + (pose - 0x06000000u) + 8, (uint32_t)position[2]);
    return 1;
}

int nexus_v1_title_camera_apply(uint8_t *ram, size_t size, int verified)
{
    uint32_t pose;
    const uint8_t *angles;
    uint16_t values[3];
    uint32_t position[3];
    if (!verified || !ram || size != 0x100000u) return 0;
    pose = camera_long(ram + 0x6455c);
    if (camera_long(ram + 0x64560) != pose ||
        !(angles = camera_pointer(ram, pose, 20)) ||
        camera_ranges_overlap(0x06097088u, 20, pose + 12, 6)) return 0;
    for (size_t i = 0; i < 3; ++i) {
        position[i] = camera_long(ram + 0x4be38 + i * 4);
        values[i] = camera_word(angles + 12 + i * 2);
    }
    camera_store_long(ram + 0x9709c, 0);
    for (size_t i = 0; i < 3; ++i)
        camera_store_long(ram + 0x97088 + i * 4, position[i]);
    for (size_t i = 0; i < 3; ++i)
        camera_store_word(ram + 0x97094 + i * 2, values[i]);
    return 1;
}

int nexus_v1_title_camera_initial_pose(const uint8_t *dm, size_t dm_size,
    uint32_t entry_state, const uint8_t *ram, size_t size, int verified,
    const Nexus_V1_SceneCamera *previous, Nexus_V1_SceneCamera *output)
{
    Nexus_V1_TitleInitialPosePointers pointers;
    const uint8_t *source;
    uint32_t mode;
    uint16_t angle;
    if (!verified || !ram || size != 0x100000u || !previous || !output ||
        !nexus_v1_title_initial_mode(dm, dm_size, entry_state, &mode) ||
        !nexus_v1_title_initial_angle(dm, dm_size, mode, &angle) ||
        !nexus_v1_title_initial_pose_pointers(dm, dm_size, &pointers) ||
        camera_long(ram + 0x64568) != pointers.source ||
        camera_long(ram + 0x6455c) != pointers.pose ||
        camera_long(ram + 0x64560) != pointers.angle_target ||
        camera_long(ram + 0x64564) != pointers.height ||
        camera_word(ram + 0x64546) != angle) return 0;
    source = camera_pointer(ram, pointers.source, 18);
    if (!source || camera_word(source + 16) != angle) return 0;
    return nexus_v1_title_camera_seed(ram, size, verified, previous, output);
}

int nexus_v1_title_scene_initialize(const uint8_t *dm, size_t dm_size,
    uint32_t entry_state, uint8_t *ram, size_t size, int verified)
{
    Nexus_V1_SceneCamera previous, expected, actual;
    uintptr_t source = (uintptr_t)dm, destination = (uintptr_t)ram;
    uint8_t *staged;
    int ok = 0;
    if (!verified || !dm || !ram || size != 0x100000u ||
        (source <= destination && destination - source < dm_size) ||
        (destination < source && source - destination < size) ||
        !nexus_v1_scene_camera_decode(ram + 0x9707c, size - 0x9707c, &previous) ||
        !nexus_v1_title_camera_initial_pose(dm, dm_size, entry_state, ram, size, verified,
            &previous, &expected)) return 0;
    staged = malloc(size);
    if (!staged) return 0;
    memcpy(staged, ram, size);
    if (!nexus_v1_title_initial_projection_apply(dm, dm_size, staged, size, verified)) {
        free(staged);
        return 0;
    }
    /* 060116B2 passes 0604950C to 06089038. The stores at
     * 06089052..06089076 bind its five scene pointers. */
    if (memcmp(staged + 0x4950c, dm + 0x3950c, 24)) {
        free(staged);
        return 0;
    }
    static const unsigned source_offsets[5] = {4,12,16,8,20};
    for (size_t i = 0; i < 5; ++i)
        camera_store_long(staged + 0x970a0 + i*4,
            camera_long(staged + 0x4950c + source_offsets[i]));
    /* 060116CE..060116DE initializes the title angle and clears the
     * adjacent word and the scene gate. The word at 0604BE32 is retained. */
    camera_store_word(staged + 0x4be30, 0x2000);
    camera_store_word(staged + 0x4be34, 0);
    camera_store_long(staged + 0x6460c, 0);
    if (nexus_v1_title_pose_apply(staged, size, verified) &&
        nexus_v1_title_camera_apply(staged, size, verified) &&
        nexus_v1_scene_light_title_update(dm, dm_size, staged, size, verified) &&
        nexus_v1_scene_camera_decode(staged + 0x9707c, size - 0x9707c, &actual) &&
        !memcmp(actual.first_translation, expected.first_translation, sizeof(actual.first_translation)) &&
        !memcmp(actual.origin_translation, expected.origin_translation, sizeof(actual.origin_translation)) &&
        !memcmp(actual.angles, expected.angles, sizeof(actual.angles)) && actual.order == expected.order) {
        memcpy(ram, staged, size);
        ok = 1;
    }
    free(staged);
    return ok;
}

int nexus_v1_title_scene_initialize_from_start(const uint8_t *dm, size_t dm_size,
    const uint8_t *dgn, size_t dgn_size, uint32_t entry_state,
    uint8_t *ram, size_t size, int verified, uint32_t position_address)
{
    uintptr_t destination = (uintptr_t)ram, level = (uintptr_t)dgn, source = (uintptr_t)dm;
    uint8_t *staged;
    uint32_t mode;
    int ok;
    if (!verified || !ram || !dgn || !dm || size != 0x100000u ||
        (source <= destination && destination - source < dm_size) ||
        (destination < source && source - destination < size) ||
        (level <= destination && destination - level < dgn_size) ||
        (destination < level && level - destination < size) ||
        !nexus_v1_title_initial_mode(dm, dm_size, entry_state, &mode) || mode != 0)
        return 0;
    staged = malloc(size);
    if (!staged) return 0;
    memcpy(staged, ram, size);
    ok = nexus_v1_title_initial_pose_setup(dm, dm_size, dgn, dgn_size,
            staged, size, verified, position_address) &&
        nexus_v1_title_scene_initialize(dm, dm_size, entry_state, staged, size, verified);
    if (ok) memcpy(ram, staged, size);
    free(staged);
    return ok;
}

static int camera_source_separate(const uint8_t *source, size_t length,
    const uint8_t *destination, size_t capacity)
{
    uintptr_t a = (uintptr_t)source, b = (uintptr_t)destination;
    return source && destination &&
        !((a <= b && b - a < length) || (b < a && a - b < capacity));
}

int nexus_v1_title_scene_bootstrap(const uint8_t *dm, size_t dm_size,
    const uint8_t *dgn, size_t dgn_size, uint32_t entry_state,
    uint8_t *ram, size_t ram_size, uint32_t level_address,
    uint32_t position_address)
{
    uint8_t *staged;
    int ok;
    if (ram_size != 0x100000u ||
        !camera_source_separate(dm, dm_size, ram, ram_size) ||
        !camera_source_separate(dgn, dgn_size, ram, ram_size)) return 0;
    staged = malloc(ram_size);
    if (!staged) return 0;
    memcpy(staged, ram, ram_size);
    ok = nexus_v1_title_initial_boot_program(dm, dm_size, staged, ram_size);
    if (ok) {
        /* Saturn's VDP1 VRAM bus address, stored by the platform setup. */
        camera_store_long(staged + 0x95200, UINT32_C(0x25c00000));
    }
    ok = ok && nexus_v1_title_initial_viewport(dm, dm_size, staged, ram_size, 1) &&
        nexus_v1_title_initial_dispatch(dm, dm_size, staged, ram_size, 1, entry_state) &&
        nexus_v1_scene_title_pool_layout_initialize(dm, dm_size,
            staged, ram_size, 1) &&
        nexus_v1_title_initial_stage_terrain(dm, dm_size, dgn, dgn_size,
            staged, ram_size, level_address) &&
        nexus_v1_title_scene_initialize_from_start(dm, dm_size, dgn, dgn_size,
            entry_state, staged, ram_size, 1, position_address) &&
        nexus_v1_scene_depth_begin(staged, ram_size, 1) &&
        nexus_v1_scene_bounds_context_initialize(staged, ram_size, 1);
    if (ok) memcpy(ram, staged, ram_size);
    free(staged);
    return ok;
}

int nexus_v1_title_scene_bootstrap_from_platform(Nexus_V1_PlatformPhase phase,
    const uint8_t *dm, size_t dm_size, const uint8_t *dgn, size_t dgn_size,
    uint32_t entry_state, uint8_t *ram, size_t ram_size,
    uint32_t level_address, uint32_t position_address)
{
    Nexus_V1_ScenePoolLayout pool;
    uint8_t *staged;
    int ok;
    if (phase != NEXUS_PLATFORM_BOOTSTRAP_READY || ram_size != 0x100000u ||
        !camera_source_separate(dm, dm_size, ram, ram_size) ||
        !camera_source_separate(dgn, dgn_size, ram, ram_size) ||
        !nexus_v1_scene_pool_layout_from_work_ram(ram, ram_size, 1, &pool) ||
        nexus_v1_scene_poll_framebuffer(ram, ram_size, 1) != 1) return 0;
    staged = malloc(ram_size);
    if (!staged) return 0;
    memcpy(staged, ram, ram_size);
    ok = nexus_v1_title_initial_viewport(dm, dm_size, staged, ram_size, 1) &&
        nexus_v1_title_initial_dispatch(dm, dm_size, staged, ram_size, 1, entry_state) &&
        nexus_v1_title_initial_stage_terrain(dm, dm_size, dgn, dgn_size,
            staged, ram_size, level_address) &&
        nexus_v1_title_scene_initialize_from_start(dm, dm_size, dgn, dgn_size,
            entry_state, staged, ram_size, 1, position_address) &&
        nexus_v1_scene_depth_begin(staged, ram_size, 1) &&
        nexus_v1_scene_bounds_context_initialize(staged, ram_size, 1);
    if (ok) memcpy(ram, staged, ram_size);
    free(staged);
    return ok;
}

static int title_scene_bootstrap_loaded(const uint8_t *dm, size_t dm_size,
    const uint8_t *dgn, size_t dgn_size, uint32_t entry_state,
    uint8_t *ram, size_t ram_size, uint8_t *vram, size_t vram_size,
    uint32_t level_address, uint32_t position_address, uint32_t pool_base,
    uint32_t directory_base, const Nexus_V1_TitleGridMeshLayout *layout,
    int use_platform, Nexus_V1_PlatformPhase phase)
{
    uint8_t *staged_ram, *staged_vram;
    Nexus_V1_TitleGridMeshLayout source_layout;
    size_t descriptor_prefix;
    int ok;
    if (ram_size != 0x100000u || vram_size != 0x80000u ||
        !camera_source_separate(ram, ram_size, vram, vram_size) ||
        !camera_source_separate(dm, dm_size, ram, ram_size) ||
        !camera_source_separate(dgn, dgn_size, ram, ram_size) ||
        !camera_source_separate(dm, dm_size, vram, vram_size) ||
        !camera_source_separate(dgn, dgn_size, vram, vram_size)) return 0;
    if (!layout) {
        if (!nexus_v1_title_grid_mesh_layout(dm, dm_size, &source_layout)) return 0;
        layout = &source_layout;
    }
    if (!pool_base && !nexus_v1_title_scene_pool_base(dm, dm_size, &pool_base)) return 0;
    if (!directory_base && !nexus_v1_title_scene_directory_base(
            dgn, dgn_size, level_address, &directory_base)) return 0;
    descriptor_prefix = (size_t)camera_word(ram + 0x49b0a) * 10u;
    if (descriptor_prefix > 0x100000u - 0x4be44u) return 0;
    staged_ram = malloc(ram_size);
    staged_vram = malloc(vram_size);
    if (!staged_ram || !staged_vram) {
        free(staged_ram);
        free(staged_vram);
        return 0;
    }
    memcpy(staged_ram, ram, ram_size);
    memcpy(staged_vram, vram, vram_size);
    if (use_platform)
        ok = nexus_v1_title_scene_bootstrap_from_platform(phase, dm, dm_size, dgn, dgn_size,
            entry_state, staged_ram, ram_size, level_address, position_address);
    else
        ok = nexus_v1_title_scene_bootstrap(dm, dm_size, dgn, dgn_size,
            entry_state, staged_ram, ram_size, level_address, position_address);
    if (ok && !use_platform) {
        /* The program copy covers the resource counters. Restore the live
         * loader state after that copy and before loading the level bank. */
        memcpy(staged_ram + 0x49b06, ram + 0x49b06, 2);
        memcpy(staged_ram + 0x49b0a, ram + 0x49b0a, 2);
        memcpy(staged_ram + 0x95248, ram + 0x95248, 4);
        memcpy(staged_ram + 0x4be44, ram + 0x4be44, descriptor_prefix);
        memcpy(staged_ram + 0x64588, ram + 0x64588, 64);
    }
    ok = ok && nexus_v1_scene_load_work_ram(dgn, dgn_size, 1, staged_ram, ram_size,
            staged_vram, vram_size) &&
        nexus_v1_title_scene_publish_live_graph(dgn, dgn_size, dm, dm_size, 1,
            pool_base, directory_base, layout, staged_ram, ram_size);
    if (ok) {
        memcpy(ram, staged_ram, ram_size);
        memcpy(vram, staged_vram, vram_size);
    }
    free(staged_ram);
    free(staged_vram);
    return ok;
}

int nexus_v1_title_scene_bootstrap_loaded(const uint8_t *dm, size_t dm_size,
    const uint8_t *dgn, size_t dgn_size, uint32_t entry_state,
    uint8_t *ram, size_t ram_size, uint8_t *vram, size_t vram_size,
    uint32_t level_address, uint32_t position_address, uint32_t pool_base,
    uint32_t directory_base, const Nexus_V1_TitleGridMeshLayout *layout)
{
    return title_scene_bootstrap_loaded(dm, dm_size, dgn, dgn_size, entry_state,
        ram, ram_size, vram, vram_size, level_address, position_address, pool_base,
        directory_base, layout, 0, NEXUS_PLATFORM_START);
}

int nexus_v1_title_scene_bootstrap_loaded_from_platform(Nexus_V1_PlatformPhase phase,
    const uint8_t *dm, size_t dm_size, const uint8_t *dgn, size_t dgn_size,
    uint32_t entry_state, uint8_t *ram, size_t ram_size, uint8_t *vram, size_t vram_size,
    uint32_t level_address, uint32_t position_address, uint32_t pool_base,
    uint32_t directory_base, const Nexus_V1_TitleGridMeshLayout *layout)
{
    return title_scene_bootstrap_loaded(dm, dm_size, dgn, dgn_size, entry_state,
        ram, ram_size, vram, vram_size, level_address, position_address, pool_base,
        directory_base, layout, 1, phase);
}
