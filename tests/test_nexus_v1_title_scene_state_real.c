#include "nexus_v1_title_scene_state.h"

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

static void put32(uint8_t *p, uint32_t v)
{
    p[0]=(uint8_t)(v>>24); p[1]=(uint8_t)(v>>16);
    p[2]=(uint8_t)(v>>8); p[3]=(uint8_t)v;
}

int main(int argc, char **argv)
{
    uint8_t *ram, *dm;
    Nexus_V1_TitleSceneState state, sentinel, before;
    int32_t parent[12], direction[3];
    const char *ram_path = argc == 3 ? argv[1] : getenv("FIRESTAFF_NEXUS_TITLE_WORK_RAM");
    const char *dm_path = argc == 3 ? argv[2] : getenv("FIRESTAFF_NEXUS_JAPANESE_DM_BIN");
    if (!ram_path || !dm_path) return 77;
    ram = read_verified(ram_path, 0x100000, UINT64_C(0x351444e068527d47));
    dm = read_verified(dm_path, 555144, UINT64_C(0x8d82bb551f4c5b67));
    if (!ram || !dm) return 3;
    if (!nexus_v1_title_scene_state_decode(ram,0x100000,1,dm,555144,&state))
        return 4;
    if (state.root_child != 0x06067634 || state.camera.origin_translation[0] != 0x28a000 ||
        state.camera.origin_translation[1] != 0xe666 ||
        state.camera.origin_translation[2] != 0x276000 ||
        state.depth_min != -0x140000 || state.depth_max != -0x1999 ||
        state.scale_x != -0x3e800 || state.scale_y != -0x3e800 ||
        state.dividend_x != 256 || state.dividend_y != 256 ||
        state.near_depth != -0x6e075 || state.depth_shift != 10 ||
        state.bucket_count != 512 || state.palette_base != 0x18720 ||
        state.shading.depth_bias != 0x80000 || state.shading.table_base != 0x1814 ||
        state.bounds.left != -160 || state.bounds.right != 160 ||
        state.bounds.top != -112 || state.bounds.bottom != 112 ||
        state.palette_index_base != 0x2a || state.material_base != 0x14c ||
        state.descriptor_count != 0x52 || state.remap != ram+0x747a8 ||
        state.remap_size != 0x8000) return 5;
    nexus_v1_scene_initial_parent(parent);
    if (!nexus_v1_scene_light_direction(&state.light,&state.camera,dm,555144,
            parent,direction) || memcmp(direction,state.direction,sizeof(direction))) return 6;
    /* Mutated inputs exercise decoding and rejection only. They are not captures. */
    put32(ram+0x970ec,257);
    put32(ram+0x97074,0x1234);
    if (!nexus_v1_title_scene_state_decode(ram,0x100000,1,dm,555144,&state) ||
        state.dividend_x != 257 || state.direction[1] != 0x1234) return 7;
    put32(ram+0x970ec,256);
    put32(ram+0x97074,0xb502);
    memset(&sentinel,0xa5,sizeof(sentinel));
    memcpy(&before,&sentinel,sizeof(before));
    if (nexus_v1_title_scene_state_decode(ram,0x100000,0,dm,555144,&sentinel) ||
        nexus_v1_title_scene_state_decode(ram,0xfffff,1,dm,555144,&sentinel) ||
        nexus_v1_title_scene_state_decode(ram,0x100000,1,dm,555143,&sentinel) ||
        memcmp(&sentinel,&before,sizeof(before))) return 8;
    ram[0x49b10] ^= 1;
    if (nexus_v1_title_scene_state_decode(ram,0x100000,1,dm,555144,&sentinel)) return 9;
    ram[0x49b10] ^= 1;
    put32(ram+0x49b30,0x06100000);
    if (nexus_v1_title_scene_state_decode(ram,0x100000,1,dm,555144,&sentinel)) return 10;
    put32(ram+0x49b30,0x06067634);
    ram[0x95230] ^= 1;
    if (nexus_v1_title_scene_state_decode(ram,0x100000,1,dm,555144,&sentinel)) return 11;
    ram[0x95230] ^= 1;
    dm[0x7f450] ^= 1;
    if (nexus_v1_title_scene_state_decode(ram,0x100000,1,dm,555144,&sentinel) ||
        memcmp(&sentinel,&before,sizeof(before))) return 12;
    free(ram); free(dm);
    puts("PASS: authenticated title scene state, light transform and rejection");
    return 0;
}
