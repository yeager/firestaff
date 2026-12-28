#include "nexus_v1_title_capture_source.h"
#include "nexus_v1_title_session.h"
#include "nexus_v1_launcher.h"
#include "nexus_v1_scene_resources.h"
#include "asset_find_by_hash.h"

#include <stdio.h>
#include <stdlib.h>

static int read_title_capture(const char *directory, const char *name,
    uint8_t *bytes, size_t size, const char *hash)
{
    char path[4096];
    FILE *file;
    int n = snprintf(path, sizeof(path), "%s/%s", directory, name);
    int ok;
    if (n < 0 || (size_t)n >= sizeof(path) || !(file = fopen(path, "rb"))) return 0;
    ok = fread(bytes, 1, size, file) == size && fgetc(file) == EOF && !ferror(file);
    fclose(file);
    return ok && asset_memory_matches_md5(bytes, size, hash);
}

int nexus_v1_title_capture_install(Nexus_TitleScreen *title,
    Nexus_V1_Engine *engine, const char *directory)
{
    static const int32_t parent[12] = {65536,0,0,0, 0,65536,0,0, 0,0,65536,0};
    const Nexus_V1_GameplayWorkspaceCapacity capacity = {8192,8192,8192,512,128};
    Nexus_V1_TitleSceneHardware hw = {0};
    Nexus_V1_RetailTitleMenuState state;
    const uint8_t *dm;
    size_t dm_size;
    uint8_t *ram = NULL, *vram = NULL;
    int ok = 0;
    if (!title || !engine || !directory || !*directory) return 0;
    ram = malloc(0x100000u);
    vram = malloc(0x80000u);
    if (!ram || !vram ||
        !read_title_capture(directory, "wram-hi.bin", ram, 0x100000u,
            "687c143e4ed87db501af74ec0d2b9737") ||
        !read_title_capture(directory, "vdp1-vram.bin", vram, 0x80000u,
            "c7da0e6e6171da17c1c1205561020cfb")) goto done;
    hw.vdp1_vram = vram;
    hw.vdp1_vram_size = 0x80000u;
    dm = nexus_v1_engine_scene_dm(engine, &dm_size);
    if (!dm || !nexus_v1_title_raster_from_work_ram(dm, dm_size, ram, 0x100000u, 1,
            (uint16_t)(((unsigned)ram[0x972bc] << 8) | ram[0x972bd]),
            (uint16_t)((((unsigned)ram[0x972be] << 8) | ram[0x972bf]) | 3u),
            (uint16_t)(((unsigned)ram[0x95278] << 8) | ram[0x95279]), 0,
            &hw.raster)) goto done;
    hw.menu_raster.state_verified = hw.menu_raster.single_density = 1;
    hw.menu_raster.sys_clip_h = 319; hw.menu_raster.sys_clip_v = 223;
    hw.menu_raster.command_index = 50000;
    hw.display.display_state_verified = 1;
    hw.flat_enabled = 1;
    nexus_v1_retail_title_menu_init(&state);
    state.menu_active = 1;
    ok = nexus_v1_title_session_install_from_engine(title, engine, ram, 0x100000u,
        1, &hw, parent, parent, &state, capacity);
done:
    free(vram);
    free(ram);
    return ok;
}

int nexus_v1_title_bootstrap_install(Nexus_TitleScreen *title,
    Nexus_V1_Engine *engine)
{
    static const int32_t parent[12] = {65536,0,0,0, 0,65536,0,0, 0,0,65536,0};
    const Nexus_V1_GameplayWorkspaceCapacity capacity = {8192,8192,8192,512,128};
    Nexus_V1_TitleSceneHardware hw = {0};
    Nexus_V1_RetailTitleMenuState state;
    Nexus_V1_PlatformBootstrap *boot;
    int ok;
    if (!title || !engine ||
        title->retail_menu_source_region != NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE ||
        !title->retail_menu_layout_valid) return 0;
    boot = nexus_v1_launcher_platform_bootstrap_ready(engine, 0x0020c000U);
    if (!boot) return 0;
    /* The menu raster parameters match the bounded retail title compositor.
     * Scene and display memory are supplied by the completed bootstrap. */
    hw.menu_raster.state_verified = hw.menu_raster.single_density = 1;
    hw.menu_raster.sys_clip_h = 319; hw.menu_raster.sys_clip_v = 223;
    hw.menu_raster.command_index = 50000;
    hw.flat_enabled = 1;
    nexus_v1_retail_title_menu_init(&state);
    ok = nexus_v1_title_session_install_from_bootstrap_engine(boot, title, engine,
        0, 0x060c8000U, 0x060ff200U, NULL, &hw, parent, parent, &state, capacity);
    nexus_v1_platform_bootstrap_destroy(boot);
    return ok && nexus_v1_title_session_use_source_menu(title);
}
