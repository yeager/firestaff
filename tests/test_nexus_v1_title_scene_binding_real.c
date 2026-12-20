#include "nexus_v1_title_scene_binding.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *read_verified(const char *path, size_t size, uint64_t expected)
{
    FILE *f = fopen(path, "rb");
    uint8_t *p = malloc(size);
    uint64_t hash = UINT64_C(1469598103934665603);
    if (!f || !p) { if (f) fclose(f); free(p); return NULL; }
    if (fread(p, 1, size, f) != size || fgetc(f) != EOF) {
        fclose(f); free(p); return NULL;
    }
    fclose(f);
    for (size_t i = 0; i < size; ++i) {
        hash ^= p[i]; hash *= UINT64_C(1099511628211);
    }
    if (hash != expected) { free(p); return NULL; }
    return p;
}

int main(int argc, char **argv)
{
    uint8_t *ram, *dm;
    Nexus_V1_TitleSceneState state;
    Nexus_V1_TitleSceneBinding bound, moved, saved;
    Nexus_V1_TitleSceneRenderInput scene = {0};
    Nexus_V1_SceneBankCandidateState candidates = {0};
    const Nexus_V1_TitleSceneRenderInput *s;
    int32_t parent[12], wrong_parent[12];
    const char *ram_path = argc == 3 ? argv[1] : getenv("FIRESTAFF_NEXUS_TITLE_WORK_RAM");
    const char *dm_path = argc == 3 ? argv[2] : getenv("FIRESTAFF_NEXUS_JAPANESE_DM_BIN");
    if (!ram_path || !dm_path) return 77;
    ram = read_verified(ram_path, 0x100000, UINT64_C(0x351444e068527d47));
    dm = read_verified(dm_path, 555144, UINT64_C(0x8d82bb551f4c5b67));
    if (!ram || !dm) return 3;
    if (!nexus_v1_title_scene_state_decode(ram,0x100000,1,dm,555144,&state)) return 4;
    nexus_v1_scene_initial_parent(parent);
    candidates.bank.descriptors = ram + 0x4be44 + (size_t)state.material_base * 10u;
    candidates.bank.first = state.material_base;
    candidates.bank.count = state.descriptor_count;
    scene.candidates = &candidates;
    if (!nexus_v1_title_scene_binding_prepare(&bound,&scene,ram,0x100000,1,dm,555144,parent))
        return 5;
    s = nexus_v1_title_scene_binding_apply(&bound);
    if (!s || s->candidates != &bound.candidates || s->direction != bound.state.direction ||
        s->shading != &bound.state.shading || s->candidates->remap != bound.remap ||
        s->candidates->bank.descriptors != bound.descriptors ||
        bound.state.remap != bound.remap || s->work_ram_high != ram ||
        s->work_ram_size != 0x100000 || !s->work_ram_scene_verified ||
        s->depth_min != state.depth_min || s->depth_max != state.depth_max ||
        s->scale_x != state.scale_x || s->scale_y != state.scale_y ||
        s->dividend_x != state.dividend_x || s->dividend_y != state.dividend_y ||
        s->near_depth != state.near_depth || s->depth_shift != state.depth_shift ||
        s->ground_selector_base != state.material_base ||
        memcmp(&s->candidates->bounds,&state.bounds,sizeof(state.bounds)) ||
        memcmp(s->direction,state.direction,sizeof(state.direction)) ||
        memcmp(s->candidates->remap,state.remap,state.remap_size)) return 6;
    moved = bound;
    s = nexus_v1_title_scene_binding_apply(&moved);
    if (s != &moved.scene || s->candidates != &moved.candidates ||
        s->direction != moved.state.direction || s->shading != &moved.state.shading ||
        s->candidates->remap != moved.remap || moved.state.remap != moved.remap ||
        s->candidates->bank.descriptors != moved.descriptors)
        return 7;
    saved = bound;
    /* A changed projection must not be published even when the remaining
     * scene and descriptor data are intact. */
    if (state.projection_mode != 2) return 11;
    ram[0x970f7] ^= 1u;
    if (nexus_v1_title_scene_binding_prepare(&bound,&scene,ram,0x100000,1,dm,555144,parent) ||
        memcmp(&bound,&saved,sizeof(bound))) return 12;
    ram[0x970f7] ^= 1u;
    ram[0x970e0] = 0xffu;
    if (nexus_v1_title_scene_binding_prepare(&bound,&scene,ram,0x100000,1,dm,555144,parent) ||
        memcmp(&bound,&saved,sizeof(bound))) return 13;
    ram[0x970e0] = 0;
    memcpy(wrong_parent,parent,sizeof(parent));
    /* Reverse every basis row to invalidate the captured light direction. */
    for (size_t i = 0; i < 12; ++i) wrong_parent[i] = -wrong_parent[i];
    if (nexus_v1_title_scene_binding_prepare(&bound,&scene,ram,0x100000,1,dm,555144,wrong_parent) ||
        nexus_v1_title_scene_binding_prepare(&bound,&scene,ram,0x100000,0,dm,555144,parent) ||
        memcmp(&bound,&saved,sizeof(bound))) return 8;
    ++candidates.bank.first;
    if (nexus_v1_title_scene_binding_prepare(&bound,&scene,ram,0x100000,1,dm,555144,parent) ||
        memcmp(&bound,&saved,sizeof(bound))) return 9;
    --candidates.bank.first;
    ram[0x4be44 + (size_t)state.material_base * 10u] ^= 1u;
    /* Use an independent template descriptor to exercise a mismatched bank. */
    candidates.bank.descriptors = bound.descriptors;
    if (nexus_v1_title_scene_binding_prepare(&bound,&scene,ram,0x100000,1,dm,555144,parent) ||
        memcmp(&bound,&saved,sizeof(bound))) return 10;
    ram[0x4be44 + (size_t)state.material_base * 10u] ^= 1u;
    free(ram); free(dm);
    puts("PASS: authenticated title scene binding, pointer rebinding and rejection");
    return 0;
}
