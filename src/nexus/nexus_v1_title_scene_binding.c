#include "nexus_v1_title_scene_binding.h"
#include "nexus_v1_scene_projection.h"

#include <limits.h>
#include <string.h>

static int title_projection_verified(const uint8_t *dm, size_t size,
    const Nexus_V1_TitleSceneState *state)
{
    Nexus_V1_SceneProjectionAxes axes;
    /* Modes below two retain the preceding scales in 060896a0. */
    if (state->projection_mode < 2) return 1;
    if (state->dividend_x > UINT16_MAX || state->dividend_y > UINT16_MAX ||
        !nexus_v1_scene_projection_axes(dm, size, state->projection_mode,
            (uint16_t)state->dividend_x, (uint16_t)state->dividend_y, NULL, &axes)) return 0;
    return axes.scale_x == state->scale_x && axes.scale_y == state->scale_y;
}

const Nexus_V1_TitleSceneRenderInput *nexus_v1_title_scene_binding_apply(
    Nexus_V1_TitleSceneBinding *binding)
{
    if (!binding) return NULL;
    binding->state.remap = binding->remap;
    binding->candidates.remap = binding->remap;
    binding->candidates.bank.descriptors = binding->descriptors;
    binding->scene.candidates = &binding->candidates;
    binding->scene.direction = binding->state.direction;
    binding->scene.shading = &binding->state.shading;
    return &binding->scene;
}

int nexus_v1_title_scene_binding_prepare(Nexus_V1_TitleSceneBinding *output,
    const Nexus_V1_TitleSceneRenderInput *scene_template,
    const uint8_t *ram, size_t ram_size, int verified,
    const uint8_t *dm, size_t dm_size, const int32_t camera_parent[12])
{
    Nexus_V1_TitleSceneBinding binding = {0};
    int32_t direction[3];
    size_t descriptor_offset, descriptor_bytes;
    if (!output || !scene_template || !scene_template->candidates ||
        !camera_parent ||
        !nexus_v1_title_scene_state_decode(ram, ram_size, verified, dm, dm_size,
            &binding.state) ||
        !title_projection_verified(dm, dm_size, &binding.state) ||
        !nexus_v1_scene_light_direction(&binding.state.light, &binding.state.camera,
            dm, dm_size, camera_parent, direction) ||
        memcmp(direction, binding.state.direction, sizeof(direction)) ||
        binding.state.remap_size != sizeof(binding.remap) ||
        !scene_template->candidates->bank.descriptors ||
        scene_template->candidates->bank.first != binding.state.material_base ||
        scene_template->candidates->bank.count != binding.state.descriptor_count)
        return 0;
    descriptor_offset = 0x4be44u + (size_t)binding.state.material_base * 10u;
    descriptor_bytes = (size_t)binding.state.descriptor_count * 10u;
    if (descriptor_bytes > sizeof(binding.descriptors) ||
        descriptor_offset > ram_size || descriptor_bytes > ram_size - descriptor_offset ||
        memcmp(scene_template->candidates->bank.descriptors, ram + descriptor_offset,
            descriptor_bytes)) return 0;
    binding.scene = *scene_template;
    binding.candidates = *scene_template->candidates;
    binding.candidates.bounds = binding.state.bounds;
    binding.candidates.material_base = binding.state.material_base;
    memcpy(binding.remap, binding.state.remap, sizeof(binding.remap));
    memcpy(binding.descriptors, ram + descriptor_offset, descriptor_bytes);
    binding.scene.ground_selector_base = binding.state.material_base;
    binding.scene.depth_min = binding.state.depth_min;
    binding.scene.depth_max = binding.state.depth_max;
    binding.scene.scale_x = binding.state.scale_x;
    binding.scene.scale_y = binding.state.scale_y;
    binding.scene.dividend_x = binding.state.dividend_x;
    binding.scene.dividend_y = binding.state.dividend_y;
    binding.scene.near_depth = binding.state.near_depth;
    binding.scene.depth_shift = binding.state.depth_shift;
    binding.scene.work_ram_high = ram;
    binding.scene.work_ram_size = ram_size;
    binding.scene.work_ram_scene_verified = verified;
    binding.scene.live_grid_required = 1;
    *output = binding;
    nexus_v1_title_scene_binding_apply(output);
    return 1;
}
