#include "nexus_v1_vdp1_raster_state.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void read_exact(const char *path, void *out, size_t size)
{
    FILE *f = fopen(path, "rb");
    assert(f && fread(out, 1, size, f) == size && fgetc(f) == EOF);
    fclose(f);
}

int main(int argc, char **argv)
{
    uint8_t commands[168 * 32], raw_offsets[168 * 4], clip_command[32];
    uint8_t vdp1[32], vdp2[512];
    uint32_t offsets[168];
    Nexus_V1_Vdp1CommandClipState clip = {0};
    Nexus_V1_SceneVdp1RasterState state, saved;
    assert(argc == 6);
    read_exact(argv[1], commands, sizeof(commands));
    read_exact(argv[2], raw_offsets, sizeof(raw_offsets));
    read_exact(argv[3], clip_command, sizeof(clip_command));
    read_exact(argv[4], vdp1, sizeof(vdp1));
    read_exact(argv[5], vdp2, sizeof(vdp2));
    for (size_t i = 0; i < 168; ++i)
        offsets[i] = (uint32_t)raw_offsets[4*i] | ((uint32_t)raw_offsets[4*i+1] << 8) |
            ((uint32_t)raw_offsets[4*i+2] << 16) | ((uint32_t)raw_offsets[4*i+3] << 24);
    assert((clip_command[0] & 15u) == 9u && !(clip_command[1] & 0xc0u));
    clip.system_verified = 1;
    clip.system_x = (uint16_t)(clip_command[20] | ((uint16_t)clip_command[21] << 8));
    clip.system_y = (uint16_t)(clip_command[22] | ((uint16_t)clip_command[23] << 8));
    assert(nexus_v1_vdp1_raster_state_from_commands(commands, offsets, 168, 1, &clip,
        vdp1, sizeof(vdp1), vdp2, sizeof(vdp2), 8, 160, &state));
    assert(state.state_verified && state.single_density && state.even_odd_verified);
    assert(state.local_x == 160 && state.local_y == 112 && state.command_index == 8);
    assert(state.sys_clip_h == 319 && state.sys_clip_v == 223);
    assert(state.user_clip_verified && state.user_clip_x0 == 0 && state.user_clip_y0 == 0 &&
        state.user_clip_x1 == 320 && state.user_clip_y1 == 224);
    assert(!state.source_palette_active && !state.vram_verified && !state.vram_le);
    saved = state;
    assert(!nexus_v1_vdp1_raster_state_from_commands(commands, offsets, 168, 0, &clip,
        vdp1, sizeof(vdp1), vdp2, sizeof(vdp2), 8, 160, &state));
    vdp1[3] ^= 8u;
    assert(!nexus_v1_vdp1_raster_state_from_commands(commands, offsets, 168, 1, &clip,
        vdp1, sizeof(vdp1), vdp2, sizeof(vdp2), 8, 160, &state));
    vdp1[3] ^= 8u;
    vdp2[1] ^= 2u;
    assert(!nexus_v1_vdp1_raster_state_from_commands(commands, offsets, 168, 1, &clip,
        vdp1, sizeof(vdp1), vdp2, sizeof(vdp2), 8, 160, &state));
    vdp2[1] ^= 2u;
    offsets[4] ^= 32u;
    assert(!nexus_v1_vdp1_raster_state_from_commands(commands, offsets, 168, 1, &clip,
        vdp1, sizeof(vdp1), vdp2, sizeof(vdp2), 8, 160, &state));
    offsets[4] ^= 32u;
    commands[12 * 32] = 10u;
    assert(!nexus_v1_vdp1_raster_state_from_commands(commands, offsets, 168, 1, &clip,
        vdp1, sizeof(vdp1), vdp2, sizeof(vdp2), 8, 160, &state));
    assert(!memcmp(&state, &saved, sizeof(state)));
    puts("Retail title command prefix supplies uniform raster geometry");
    return 0;
}
