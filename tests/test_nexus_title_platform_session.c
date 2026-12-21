/* Retail platform-to-session integration probe. Input is supplied by the
 * verification script after the platform bootstrap has completed. */
#include "nexus_v1_title_session.h"
#include "nexus_v1_scene_pool_layout.h"
#include "nexus_v1_title_nbg0_source.h"
#include <stdio.h>
#include <string.h>

int main(void)
{
    static uint8_t ram[0x100000], saved[0x100000], vram[0x80000], saved_vram[0x80000];
    static uint8_t dm[555144], dgn[147456], title_bin[112216], title_cg[167968];
    static uint8_t bitmap[NEXUS_V1_TITLE_NBG0_BITMAP_BYTES];
    static uint8_t pixels[NEXUS_FB_W * NEXUS_FB_H * 4U], previous_pixels[sizeof(pixels)];
    const int32_t parent[12] = {65536,0,0,0, 0,65536,0,0, 0,0,65536,0};
    const Nexus_V1_TitleGridMeshLayout expected_layout = {0x0606a514, 0x0606a53c,
        0x0606ce38, 0x0606ee48, 0x060700b4, 0x06071320, 0x0607267c};
    Nexus_V1_TitleGridMeshLayout layout, saved_layout;
    /* Retained traversal bounds exercise composition. They do not establish
     * pixel parity for the newly bootstrapped pose. */
    const Nexus_V1_TitleDepthBounds depth = {-450677, -6553}, invalid = {0, -1};
    const Nexus_V1_GameplayWorkspaceCapacity capacity = {8192,8192,8192,512,128};
    Nexus_V1_TitleSceneHardware hw = {0};
    Nexus_V1_SceneVdp1RasterState saved_raster;
    Nexus_V1_RetailTitleMenuState state;
    Nexus_TitleScreen title = {0};
    struct Nexus_V1_TitleSession *previous;
    uint32_t head, pool_base, directory_base;
    int ok = 0;
    if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
        fread(dm, 1, sizeof(dm), stdin) != sizeof(dm) ||
        fread(dgn, 1, sizeof(dgn), stdin) != sizeof(dgn) ||
        fread(title_bin, 1, sizeof(title_bin), stdin) != sizeof(title_bin) ||
        fread(title_cg, 1, sizeof(title_cg), stdin) != sizeof(title_cg) ||
        fgetc(stdin) != EOF ||
        !nexus_v1_scene_pool_initialize_from_work_ram(ram, sizeof(ram), 1,
            vram, sizeof(vram), &head)) { fprintf(stderr, "Input or pool initialization failed\n"); return 1; }
    if (!nexus_v1_title_grid_mesh_layout(dm, sizeof(dm), &layout) ||
        memcmp(&layout, &expected_layout, sizeof(layout)) ||
        !nexus_v1_title_scene_pool_base(dm, sizeof(dm), &pool_base) ||
        pool_base != 0x06067634 ||
        !nexus_v1_title_scene_directory_base(dgn, sizeof(dgn), 0x060c8000, &directory_base) ||
        directory_base != 0x060d0564) return 1;
    saved_layout = layout;
    dm[0] ^= 1;
    if (nexus_v1_title_grid_mesh_layout(dm, sizeof(dm), &layout) ||
        memcmp(&layout, &saved_layout, sizeof(layout)) ||
        nexus_v1_title_scene_pool_base(dm, sizeof(dm), &pool_base) ||
        pool_base != 0x06067634) return 1;
    dm[0] ^= 1;
    dgn[0] ^= 1;
    if (nexus_v1_title_scene_directory_base(dgn, sizeof(dgn), 0x060c8000, &directory_base) ||
        directory_base != 0x060d0564) return 1;
    dgn[0] ^= 1;
    if (nexus_v1_title_scene_directory_base(dgn, sizeof(dgn), 0x060ff000, &directory_base) ||
        directory_base != 0x060d0564) return 1;
    /* The platform's initial VDP1 command is an end command. */
    vram[0] = 0x80;
    memcpy(saved, ram, sizeof(ram));
    memcpy(saved_vram, vram, sizeof(vram));
    title.retail_menu_source_bytes = title_bin;
    title.retail_menu_source_region = NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE;
    title.retail_menu_source_size = sizeof(title_bin);
    title.retail_menu_nbg0_bitmap = bitmap;
    title.retail_title_cg = title_cg;
    title.retail_title_cg_size = sizeof(title_cg);
    /* Derive the command prefix from the live viewport and clip record. */
    if (!nexus_v1_title_raster_from_work_ram(dm, sizeof(dm), ram, sizeof(ram), 1,
            (uint16_t)((ram[0x972bc] << 8) | ram[0x972bd]),
            (uint16_t)(((ram[0x972be] << 8) | ram[0x972bf]) | 3),
            (uint16_t)((ram[0x95278] << 8) | ram[0x95279]), 0, &hw.raster)) return 1;
    saved_raster = hw.raster;
    ram[0x4b960] ^= 0x80;
    if (nexus_v1_title_raster_from_work_ram(dm, sizeof(dm), ram, sizeof(ram), 1,
            0, 3, 0x8000, 0, &hw.raster) ||
        memcmp(&saved_raster, &hw.raster, sizeof(hw.raster))) return 1;
    ram[0x4b960] ^= 0x80;
    hw.menu_raster.state_verified = hw.menu_raster.single_density = 1;
    hw.menu_raster.sys_clip_h = 319; hw.menu_raster.sys_clip_v = 223;
    hw.menu_raster.command_index = 50000;
    hw.display.display_state_verified = 1;
    hw.flat_enabled = 1;
    nexus_v1_retail_title_menu_init(&state);
#define INSTALL_AT(phase, bounds, directory) nexus_v1_title_session_install_from_platform(phase, &title, \
    dgn, sizeof(dgn), dm, sizeof(dm), 0, ram, sizeof(ram), vram, sizeof(vram), \
    0x060c8000, 0x060ff200, 0, directory, NULL, bounds, &hw, \
    parent, parent, &state, capacity)
#define INSTALL(phase, bounds) INSTALL_AT(phase, bounds, 0)
    if (INSTALL(NEXUS_PLATFORM_WAIT_TITLE_VIDEO, &depth)) { fprintf(stderr, "Unexpected early admission\n"); goto done; }
    if (!INSTALL(NEXUS_PLATFORM_BOOTSTRAP_READY, &depth)) { fprintf(stderr, "Platform session installation failed\n"); goto done; }
    previous = title.owned_scene_session;
    if (!previous || !nexus_v1_title_session_render_scene(&title, pixels, sizeof(pixels))) goto done;
    {
        size_t visible = 0;
        for (size_t i = 0; i < sizeof(pixels); i += 4)
            visible += (pixels[i] | pixels[i + 1] | pixels[i + 2]) != 0;
        if (!visible) { fprintf(stderr, "Title composition is entirely black\n"); goto done; }
        printf("Title composition: %zu nonblack pixels\n", visible);
    }
    memcpy(previous_pixels, pixels, sizeof(pixels));
    if (INSTALL_AT(NEXUS_PLATFORM_BOOTSTRAP_READY, &depth, 0x060c8308) ||
        INSTALL(NEXUS_PLATFORM_BOOTSTRAP_READY, &invalid) ||
        title.owned_scene_session != previous ||
        !nexus_v1_title_session_render_scene(&title, pixels, sizeof(pixels)) ||
        memcmp(pixels, previous_pixels, sizeof(pixels)) ||
        memcmp(ram, saved, sizeof(ram)) || memcmp(vram, saved_vram, sizeof(vram))) goto done;
    ok = 1;
done:
    nexus_v1_title_session_clear(&title);
    if (!ok) return 1;
    puts("PASS: platform title session renders and preserves seeds and prior session");
    return 0;
}
