#include "nexus_v1_gameplay_capture_source.h"
#include "nexus_v1_scene_camera.h"
#include "asset_find_by_hash.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Nexus_V1_GameplayCaptureSource {
    uint8_t ram[0x100000], vdp1[0x80000], vdp2[0x80000], cram[4096], registers[512];
    uint8_t header[10];
    int32_t parent[12];
    Nexus_V1_SceneVdp1WordSurface surface;
    Nexus_V1_Vdp2SceneInput display;
    Nexus_V1_SceneVdp1RasterState raster;
    Nexus_V1_SceneVdp1PacketState packet;
    Nexus_V1_HudSceneInput hud;
    Nexus_V1_GameplayCaptureProfile profile;
    Nexus_V1_GameplaySessionSeed seed;
};

static int read_capture(const char *directory, const char *name, uint8_t *out,
    size_t size, const char *md5)
{
    char path[4096];
    FILE *file;
    int length, ok;
    length = snprintf(path, sizeof(path), "%s/%s", directory, name);
    if (length < 0 || (size_t)length >= sizeof(path)) return 0;
    file = fopen(path, "rb");
    if (!file) return 0;
    ok = fread(out, 1, size, file) == size && fgetc(file) == EOF && !ferror(file);
    fclose(file);
    return ok && asset_memory_matches_md5(out, size, md5);
}

static uint32_t capture_long(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
        ((uint32_t)p[2] << 8) | p[3];
}

Nexus_V1_GameplayCaptureSource *nexus_v1_gameplay_capture_source_open(const char *directory)
{
    Nexus_V1_GameplayCaptureSource *s;
    uint32_t palette;
    Nexus_V1_GameplaySceneState state;
    int cold = 0;
    if (!directory || !*directory || !(s = calloc(1, sizeof(*s)))) return NULL;
    if (!read_capture(directory, "wram-hi.bin", s->ram, sizeof(s->ram),
            "98e7ab5d34439e0a260f6e68cda8e3ae")) {
        if (!read_capture(directory, "wram-hi.bin", s->ram, sizeof(s->ram),
                "95852f5208e0ca21ca403a0ff5ccaac7")) goto fail;
        cold = 1;
    }
    if (!read_capture(directory, "vdp1-vram.bin", s->vdp1, sizeof(s->vdp1),
            cold ? "b52e9c2fd0f8e5501cfad55d0ac610a5" : "b42cf0a224ca5046c023a84fe42c6aaa") ||
        !read_capture(directory, "vdp2-vram.bin", s->vdp2, sizeof(s->vdp2),
            "2d0088d0860436ada968799ed15479a8") ||
        !read_capture(directory, "vdp2-cram.bin", s->cram, sizeof(s->cram),
            cold ? "a8c177cf828916e4ee888417ad27a544" : "2ba0b9ffa46c45b92241f0bf1c92fa81") ||
        !read_capture(directory, "vdp2-registers.bin", s->registers, sizeof(s->registers),
            "14baeb748fd1ba9f26abd32703d097f5") ||
        !nexus_v1_gameplay_scene_state_decode(s->ram, sizeof(s->ram), 1, &state) ||
        !nexus_v1_vdp2_scene_registers_match_shadow(s->ram, sizeof(s->ram), 1,
            s->registers, sizeof(s->registers))) goto fail;
    palette = capture_long(s->ram + 0x95218);
    if (palette < 0x25c00000u || palette - 0x25c00000u != state.palette_base) goto fail;
    memcpy(s->header, s->ram + 0x49b02, sizeof(s->header));
    nexus_v1_scene_initial_parent(s->parent);
    memset(s->surface.command_owner, 0xff, sizeof(s->surface.command_owner));
    s->display = (Nexus_V1_Vdp2SceneInput){&s->surface, s->vdp2, s->cram, s->registers,
        sizeof(s->vdp2), sizeof(s->cram), sizeof(s->registers), 1};
    s->raster.state_verified = s->raster.source_palette_active = s->raster.single_density = 1;
    s->raster.local_x = 160; s->raster.local_y = 112;
    s->raster.sys_clip_h = s->raster.user_clip_x1 = 319;
    s->raster.sys_clip_v = s->raster.user_clip_y1 = 223;
    s->raster.user_clip_verified = s->raster.even_odd_verified = s->raster.vram_verified = 1;
    s->hud.scene = &s->display;
    s->hud.name_page_base = 0x60000u;
    /* Both pinned gameplay profiles reserve the resident STABG bank. */
    s->hud.initialize_stabg_tiles = 1;
    s->hud.initialize_stabg_stat_palette = 1;
    s->hud.initialize_face_slots = 1;
    /* The populated capture places its character bank at 0x6e640.
     * The cold view has no party panels. */
    s->hud.character_base = 0x6e640u;
    s->hud.display_panels_present = !cold;
    s->hud.marker_after_scene = 1;
    s->hud.marker_state.display_state_verified = 1;
    s->hud.marker_state.sys_clip_h = 319; s->hud.marker_state.sys_clip_v = 223;
    s->profile.display = &s->display; s->profile.raster = &s->raster;
    s->profile.packet = &s->packet; s->profile.hud = &s->hud;
    s->profile.camera_parent = s->profile.scene_parent = s->parent;
    s->profile.radius = 5; s->profile.vertical_offset = 0xe666;
    s->profile.reallocate_texture_bank = 1;
    s->seed.vram = s->vdp1; s->seed.vram_size = sizeof(s->vdp1);
    s->seed.level_header = s->header; s->seed.level_header_size = sizeof(s->header);
    s->seed.allocator_head = capture_long(s->ram + 0x95248);
    s->seed.initialize_back_table = 1;
    s->seed.palette_base = state.palette_base; s->seed.scene_state_verified = 1;
    s->seed.capacity = (Nexus_V1_GameplayWorkspaceCapacity){8192, 8192, 8192, 512, 128};
    return s;
fail:
    free(s);
    return NULL;
}

void nexus_v1_gameplay_capture_source_close(Nexus_V1_GameplayCaptureSource *source)
{
    free(source);
}

int nexus_v1_gameplay_capture_source_provide(Nexus_V1_Engine *engine, void *context,
    Nexus_V1_GameplayCaptureProfile *profile, Nexus_V1_GameplaySessionSeed *seed,
    const uint8_t **ram, size_t *size)
{
    Nexus_V1_GameplayCaptureSource *s = context;
    if (!s || !engine || !engine->level_loaded ||
        engine->game.current_level != NEXUS_V1_FIRST_PLAYABLE_LEVEL ||
        !engine->game.saturn_live_pose_bound || !profile || !seed || !ram || !size)
        return 0;
    *profile = s->profile; *seed = s->seed;
    *ram = s->ram; *size = sizeof(s->ram);
    return 1;
}
