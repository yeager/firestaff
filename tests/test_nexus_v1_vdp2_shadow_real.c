#include "nexus_v1_vdp2_scene_compositor.h"
#include "nexus_v1_scene_pool_layout.h"
#include "nexus_v1_title_camera_seed.h"
#include "nexus_v1_prs3_decode.h"
#include "nexus_v1_memory_arenas.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read_exact(const char *path, uint8_t *out, size_t size)
{
    FILE *f = fopen(path, "rb");
    int ok;
    if (!f) return 0;
    ok = fread(out, 1, size, f) == size && fgetc(f) == EOF;
    fclose(f);
    return ok;
}

static int test_platform_advance(const uint8_t *input)
{
    static uint8_t ram[0x100000], expected[0x100000];
    static uint8_t vram[0x80000], expected_vram[0x80000];
    static uint8_t aperture[0x3000], expected_aperture[0x3000];
    Nexus_V1_PlatformPhase phase = NEXUS_PLATFORM_START;
    uint16_t control = 0, expected_control = 0;
    memcpy(ram, input, sizeof(ram));
    memcpy(expected, input, sizeof(expected));
    memset(vram, 0xa5, sizeof(vram));
    memset(expected_vram, 0xa5, sizeof(expected_vram));
    memset(aperture, 0x5a, sizeof(aperture));
    memset(expected_aperture, 0x5a, sizeof(expected_aperture));
    for (unsigned i = 0; i < 5; ++i) {
        if (nexus_v1_scene_platform_advance(&phase, ram, sizeof(ram), 1,
                vram, sizeof(vram), &control, aperture, sizeof(aperture)) != 2 ||
            phase != (i < 4 ? (Nexus_V1_PlatformPhase)(NEXUS_PLATFORM_WAIT_FIRST + i) : NEXUS_PLATFORM_WAIT_TAIL))
            return 0;
        /* A pending request must not advance until the interrupt clears it. */
        if (nexus_v1_scene_platform_advance(&phase, ram, sizeof(ram), 1,
                vram, sizeof(vram), &control, aperture, sizeof(aperture)) != 2)
            return 0;
        Nexus_V1_PlatformFramebufferResult result;
        if (!nexus_v1_scene_platform_framebuffer_interrupt(ram, sizeof(ram), 1, 0, &result))
            return 0;
    }
    if (nexus_v1_scene_platform_advance(&phase, ram, sizeof(ram), 1,
            vram, sizeof(vram), &control, aperture, sizeof(aperture)) != 1 ||
        phase != NEXUS_PLATFORM_TAIL_COLOR_READY) return 0;
    if (!nexus_v1_scene_init_platform(expected, sizeof(expected), 1,
            expected_vram, sizeof(expected_vram), &expected_control) ||
        !nexus_v1_vdp2_scene_init_platform_configs(expected, sizeof(expected), 1) ||
        !nexus_v1_scene_init_platform_first_background(expected, sizeof(expected), 1,
            expected_vram, sizeof(expected_vram))) return 0;
    memset(expected + 0x97434, 0, 8);
    if (!nexus_v1_scene_init_platform_second_background(expected, sizeof(expected), 1,
            expected_vram, sizeof(expected_vram))) return 0;
    memset(expected + 0x97434, 0, 8);
    if (!nexus_v1_scene_init_platform_third_background(expected, sizeof(expected), 1,
            expected_vram, sizeof(expected_vram)) ||
        !nexus_v1_scene_init_platform_fourth_background(expected, sizeof(expected), 1,
            expected_vram, sizeof(expected_vram)) ||
        !nexus_v1_vdp2_scene_init_platform_color_selections(expected, sizeof(expected), 1) ||
        !nexus_v1_scene_init_platform_interrupts(expected, sizeof(expected), 1,
            expected_vram, sizeof(expected_vram)) ||
        !nexus_v1_scene_begin_platform_palette(expected, sizeof(expected), 1)) return 0;
    memset(expected + 0x97434, 0, 8);
    if (!nexus_v1_scene_upload_platform_palette(expected, sizeof(expected), 1,
            expected_aperture, sizeof(expected_aperture)) ||
        !nexus_v1_scene_load_platform_command_texture(expected, sizeof(expected), 1,
            expected_vram, sizeof(expected_vram))) return 0;
    expected[0x95278] |= 0x80U;
    expected[0x97404] = 0; expected[0x97405] = 1;
    if (!nexus_v1_scene_init_platform_command_buffer(expected, sizeof(expected), 1,
            expected_vram, sizeof(expected_vram))) return 0;
    if (!nexus_v1_scene_prepare_platform_tail(expected, sizeof(expected), 1)) return 0;
    memset(expected + 0x97434, 0, 8);
    if (!nexus_v1_vdp2_scene_platform_tail_color(expected, sizeof(expected), 1)) return 0;
    return control == expected_control && !memcmp(ram, expected, sizeof(ram)) &&
        !memcmp(vram, expected_vram, sizeof(vram)) &&
        !memcmp(aperture, expected_aperture, sizeof(aperture));
}

int main(int argc, char **argv)
{
    static uint8_t ram[0x100000], expected[0x200], actual[0x200], saved[0x200];
    uint8_t config[12];
    static const unsigned priorities[4] = {4, 4, 4, 7};
    if (argc == 2 && !strcmp(argv[1], "--title-platform-loaded-probe")) {
        static uint8_t dm[555144], dgn[147456], saved[0x100000], vdp1[0x80000], saved_vdp1[0x80000];
        const Nexus_V1_TitleGridMeshLayout layout = {0x0606a514, 0x0606a53c,
            0x0606ce38, 0x0606ee48, 0x060700b4, 0x06071320, 0x0607267c};
        uint32_t head;
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
            fread(dm, 1, sizeof(dm), stdin) != sizeof(dm) ||
            fread(dgn, 1, sizeof(dgn), stdin) != sizeof(dgn) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_pool_initialize_from_work_ram(ram, sizeof(ram), 1,
                vdp1, sizeof(vdp1), &head)) return 1;
        vdp1[0] = 0x80;
        memcpy(saved, ram, sizeof(ram));
        memcpy(saved_vdp1, vdp1, sizeof(vdp1));
        dgn[sizeof(dgn) - 1] ^= 1;
        if (nexus_v1_title_scene_bootstrap_loaded_from_platform(NEXUS_PLATFORM_BOOTSTRAP_READY,
                dm, sizeof(dm), dgn, sizeof(dgn), 0, ram, sizeof(ram), vdp1, sizeof(vdp1),
                0x060c8000, 0x060ff200, 0x06067634, 0x060d0564, &layout) ||
            memcmp(saved, ram, sizeof(ram)) || memcmp(saved_vdp1, vdp1, sizeof(vdp1))) return 1;
        dgn[sizeof(dgn) - 1] ^= 1;
        if (nexus_v1_title_scene_bootstrap_loaded_from_platform(NEXUS_PLATFORM_WAIT_TITLE_VIDEO,
                dm, sizeof(dm), dgn, sizeof(dgn), 0, ram, sizeof(ram), vdp1, sizeof(vdp1),
                0x060c8000, 0x060ff200, 0x06067634, 0x060d0564, &layout) ||
            memcmp(saved, ram, sizeof(ram)) || memcmp(saved_vdp1, vdp1, sizeof(vdp1)) ||
            !nexus_v1_title_scene_bootstrap_loaded_from_platform(NEXUS_PLATFORM_BOOTSTRAP_READY,
                dm, sizeof(dm), dgn, sizeof(dgn), 0, ram, sizeof(ram), vdp1, sizeof(vdp1),
                0x060c8000, 0x060ff200, 0x06067634, 0x060d0564, &layout)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) &&
            fwrite(vdp1, 1, sizeof(vdp1), stdout) == sizeof(vdp1) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--title-platform-probe")) {
        static uint8_t dm[555144], dgn[147456], saved[0x100000];
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
            fread(dm, 1, sizeof(dm), stdin) != sizeof(dm) ||
            fread(dgn, 1, sizeof(dgn), stdin) != sizeof(dgn) || fgetc(stdin) != EOF) return 1;
        memcpy(saved, ram, sizeof(ram));
        if (nexus_v1_title_scene_bootstrap_from_platform(NEXUS_PLATFORM_WAIT_TITLE_VIDEO,
                dm, sizeof(dm), dgn, sizeof(dgn), 0, ram, sizeof(ram), 0x060c8000, 0x060ff200) ||
            memcmp(saved, ram, sizeof(ram)) ||
            !nexus_v1_title_scene_bootstrap_from_platform(NEXUS_PLATFORM_BOOTSTRAP_READY,
                dm, sizeof(dm), dgn, sizeof(dgn), 0, ram, sizeof(ram), 0x060c8000, 0x060ff200)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--pool-video-probe")) {
        static uint8_t vdp1[0x80000], registers[12];
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
            fread(vdp1, 1, sizeof(vdp1), stdin) != sizeof(vdp1) ||
            fread(registers, 1, sizeof(registers), stdin) != sizeof(registers) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_title_pool_video_initialize(ram, sizeof(ram),
                vdp1, sizeof(vdp1), registers, sizeof(registers))) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) &&
            fwrite(vdp1, 1, sizeof(vdp1), stdout) == sizeof(vdp1) &&
            fwrite(registers, 1, sizeof(registers), stdout) == sizeof(registers) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--pool-layout-probe")) {
        static uint8_t dm[555144];
        if (fread(dm, 1, sizeof(dm), stdin) != sizeof(dm) || fgetc(stdin) != EOF) return 1;
        memcpy(ram + 0x10000, dm, sizeof(dm));
        ram[0x95200] = 0x25; ram[0x95201] = 0xc0;
        if (!nexus_v1_scene_title_pool_layout_initialize(dm, sizeof(dm), ram, sizeof(ram), 1)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--pool-tables-probe")) {
        static uint8_t vdp1[0x80000];
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
            fread(vdp1, 1, sizeof(vdp1), stdin) != sizeof(vdp1) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_title_pool_prepare_tables(ram, sizeof(ram), vdp1, sizeof(vdp1), 1)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) &&
            fwrite(vdp1, 1, sizeof(vdp1), stdout) == sizeof(vdp1) ? 0 : 1;
    }
    if (argc == 3 && !strcmp(argv[1], "--platform-framebuffer-probe")) {
        Nexus_V1_PlatformFramebufferResult result;
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_platform_framebuffer_interrupt(ram, sizeof(ram), 1,
                (uint16_t)strtoul(argv[2], NULL, 10), &result)) return 1;
        uint16_t word = result.control_written ? result.control_word : 0x55aa;
        uint8_t bytes[2] = {(uint8_t)(word >> 8), (uint8_t)word};
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) &&
            fwrite(bytes, 1, sizeof(bytes), stdout) == sizeof(bytes) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-title-video-probe")) {
        uint8_t registers[12] = {0};
        Nexus_V1_PlatformPhase phase = NEXUS_PLATFORM_TITLE_VBLANK_READY;
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_bootstrap_title_video(&phase, ram, sizeof(ram), registers, sizeof(registers))) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) &&
            fwrite(registers, 1, sizeof(registers), stdout) == sizeof(registers) ? 0 : 1;
    }
    if (argc == 5 && !strcmp(argv[1], "--platform-tvmr-probe")) {
        uint16_t write;
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_platform_tvmr(ram, sizeof(ram), 1,
                (uint16_t)strtoul(argv[2], NULL, 10), (uint16_t)strtoul(argv[3], NULL, 10),
                (uint16_t)strtoul(argv[4], NULL, 10), &write) ||
            write != (strtoul(argv[2], NULL, 10) & 7U)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-sprite-window-probe")) {
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_reset_platform_sprite_window(ram, sizeof(ram), 1)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) ? 0 : 1;
    }
    if (argc == 4 && !strcmp(argv[1], "--platform-cd-status-probe")) {
        Nexus_V1_PlatformCdStatus result;
        int32_t first = (int32_t)strtol(argv[2], NULL, 10);
        int32_t second = (int32_t)strtol(argv[3], NULL, 10);
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_platform_cd_status(ram, sizeof(ram), 1, first, second, &result) ||
            result.first_status_error != (first != 0) ||
            result.retry_required != (second != 6 && second != 7 && second != 10)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-text-probe")) {
        static uint8_t low[0x100000];
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_bind_platform_text_tables(ram, sizeof(ram), low, sizeof(low), 1)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) ? 0 : 1;
    }
    if (argc == 3 && !strcmp(argv[1], "--platform-disable-probe")) {
        unsigned layer = (unsigned)strtoul(argv[2], NULL, 10);
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_disable_platform_background(ram, sizeof(ram), 1, layer)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-nbg3-enable-probe")) {
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_enable_platform_nbg3(ram, sizeof(ram), 1)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-nbg3-probe")) {
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_disable_platform_nbg3(ram, sizeof(ram), 1)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--bootstrap-probe")) {
        static uint8_t low[0x100000], dm[555144], rhi[5448], rlow[72332];
        static uint8_t vram[0x80000], vdp1[0x80000], aperture[0x3000], registers[12];
        uint16_t control = 0;
        Nexus_V1_PlatformPhase phase = NEXUS_PLATFORM_START;
        if (fread(dm, 1, sizeof(dm), stdin) != sizeof(dm) ||
            fread(rhi, 1, sizeof(rhi), stdin) != sizeof(rhi) ||
            fread(rlow, 1, sizeof(rlow), stdin) != sizeof(rlow) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_bootstrap_begin(ram, sizeof(ram), low, sizeof(low),
                0x0020c000U, dm, sizeof(dm), rhi, sizeof(rhi), rlow, sizeof(rlow))) return 1;
        unsigned waits = 0;
        for (;;) {
            int result = nexus_v1_scene_bootstrap_advance(&phase, ram, sizeof(ram), low, sizeof(low),
                vram, sizeof(vram), &control, aperture, sizeof(aperture));
            if (result == 1) break;
            if (result == 6) {
                result = nexus_v1_scene_bootstrap_title_video(&phase, ram, sizeof(ram),
                    registers, sizeof(registers));
            }
            if (result == 5) {
                if (nexus_v1_scene_bootstrap_title_vblank(&phase, ram, sizeof(ram), 0) != 5 ||
                    nexus_v1_scene_bootstrap_title_vblank(&phase, ram, sizeof(ram), 1) != 1) return 1;
                continue;
            }
            if (result == 4) {
                dm[sizeof(dm) - 1] ^= 1;
                if (nexus_v1_scene_bootstrap_title_pool(&phase, ram, sizeof(ram), dm, sizeof(dm), vdp1, sizeof(vdp1), registers, sizeof(registers)) ||
                    phase != NEXUS_PLATFORM_WAIT_TITLE_POOL) return 1;
                dm[sizeof(dm) - 1] ^= 1;
                if (!nexus_v1_scene_bootstrap_title_pool(&phase, ram, sizeof(ram), dm, sizeof(dm), vdp1, sizeof(vdp1), registers, sizeof(registers))) return 1;
                continue;
            }
            if (result == 3) {
                Nexus_V1_PlatformCdStatus cd;
                /* Exercise the caller with the accepted status from the SH regression. */
                if (nexus_v1_scene_bootstrap_cd_complete(&phase, ram, sizeof(ram),
                        0, 7, &cd) != 2 || cd.retry_required) return 1;
                result = 2;
            }
            Nexus_V1_PlatformFramebufferResult interrupt;
            int deferred = phase == NEXUS_PLATFORM_WAIT_TITLE_VIDEO && ram[0x9743b] != 0;
            if (result != 2 || (!deferred && ++waits > 10) ||
                !nexus_v1_scene_platform_framebuffer_interrupt(ram, sizeof(ram), 1,
                    deferred ? 2 : 0, &interrupt)) return 1;
            if (phase == NEXUS_PLATFORM_WAIT_TITLE_VIDEO &&
                (deferred ? !interrupt.control_written : interrupt.control_written)) return 1;
        }
        if (waits != 10 || phase != NEXUS_PLATFORM_BOOTSTRAP_READY) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) &&
            fwrite(low, 1, sizeof(low), stdout) == sizeof(low) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--fixed-allocated-probe")) {
        static uint8_t low[0x100000], rhi[5448], rlow[72332];
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
            fread(low, 1, sizeof(low), stdin) != sizeof(low) ||
            fread(rhi, 1, sizeof(rhi), stdin) != sizeof(rhi) ||
            fread(rlow, 1, sizeof(rlow), stdin) != sizeof(rlow) || fgetc(stdin) != EOF ||
            !nexus_v1_memory_arenas_initialize(low, sizeof(low), ram, sizeof(ram),
                0x0020c000U, 0x48000U, 0x060a0000U, 0x28000U) ||
            !nexus_v1_scene_allocate_fixed_resources(ram, sizeof(ram), low, sizeof(low),
                rhi, sizeof(rhi), rlow, sizeof(rlow), 1) ||
            !nexus_v1_scene_bind_platform_palettes(ram, sizeof(ram), low, sizeof(low), 1)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) &&
            fwrite(low, 1, sizeof(low), stdout) == sizeof(low) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--fixed-resources-probe")) {
        static uint8_t low[0x100000], rhi[5448], rlow[72332];
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
            fread(low, 1, sizeof(low), stdin) != sizeof(low) ||
            fread(rhi, 1, sizeof(rhi), stdin) != sizeof(rhi) ||
            fread(rlow, 1, sizeof(rlow), stdin) != sizeof(rlow) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_load_fixed_resources(ram, sizeof(ram), low, sizeof(low),
                0x060c6ab8U, 0x00242570U, rhi, sizeof(rhi), rlow, sizeof(rlow), 1)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) &&
            fwrite(low, 1, sizeof(low), stdout) == sizeof(low) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-palette-bind-probe")) {
        static uint8_t low[0x100000];
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
            fread(low, 1, sizeof(low), stdin) != sizeof(low) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_bind_platform_palettes(ram, sizeof(ram), low, sizeof(low), 1)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) ? 0 : 1;
    }
    if (argc == 4 && !strcmp(argv[1], "--resource-lookup-probe")) {
        static uint8_t low[0x100000];
        uint32_t address = 0;
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
            fread(low, 1, sizeof(low), stdin) != sizeof(low) || fgetc(stdin) != EOF) return 1;
        unsigned table = (unsigned)strtoul(argv[2], NULL, 0);
        uint32_t index = (uint32_t)strtoul(argv[3], NULL, 0);
        if (!nexus_v1_scene_resource_lookup(ram, sizeof(ram), low, sizeof(low), table,
                UINT32_C(0x50414c54), index, &address)) address = 0;
        uint8_t result[] = {(uint8_t)(address >> 24), (uint8_t)(address >> 16),
            (uint8_t)(address >> 8), (uint8_t)address};
        return fwrite(result, 1, sizeof(result), stdout) == sizeof(result) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-tail-prepare-probe")) {
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_prepare_platform_tail(ram, sizeof(ram), 1)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-tail-color-probe")) {
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_vdp2_scene_platform_tail_color(ram, sizeof(ram), 1)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-texture-probe")) {
        static uint8_t vram[0x80000];
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
            fread(vram, 1, sizeof(vram), stdin) != sizeof(vram) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_load_platform_command_texture(ram, sizeof(ram), 1,
                vram, sizeof(vram))) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) &&
            fwrite(vram, 1, sizeof(vram), stdout) == sizeof(vram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-prs3-probe")) {
        static uint8_t decoded[0x1000];
        Nexus_V1_Prs3Header header;
        Nexus_V1_Prs3DecodeResult result;
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_prs3_parse_header(ram + 0x488f4, 0x3f5, &header) ||
            header.uncompressed_size != sizeof(decoded)) return 1;
        result = nexus_v1_prs3_decompress(header.stream, (int)header.compressed_size,
            decoded, sizeof(decoded), (int)header.uncompressed_size);
        if (!result.success) return 1;
        return fwrite(decoded, 1, sizeof(decoded), stdout) == sizeof(decoded) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-framebuffer-interrupt-probe")) {
        Nexus_V1_PlatformFramebufferResult result;
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_platform_framebuffer_interrupt(ram, sizeof(ram), 1,
                (uint16_t)(((unsigned)ram[0xfe000] << 8) | ram[0xfe001]), &result) ||
            fwrite(ram, 1, sizeof(ram), stdout) != sizeof(ram)) return 1;
        return fputc(result.control_written, stdout) == EOF ||
            fputc(result.control_word >> 8, stdout) == EOF ||
            fputc(result.control_word & 255, stdout) == EOF;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-advance-test")) {
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF)
            return 1;
        return test_platform_advance(ram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-command-buffer-probe")) {
        static uint8_t vram[0x80000];
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
            fread(vram, 1, sizeof(vram), stdin) != sizeof(vram) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_init_platform_command_buffer(ram, sizeof(ram), 1, vram, sizeof(vram)))
            return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) &&
            fwrite(vram, 1, sizeof(vram), stdout) == sizeof(vram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-palette-upload-probe")) {
        static uint8_t aperture[0x3000];
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
            fread(aperture, 1, sizeof(aperture), stdin) != sizeof(aperture) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_upload_platform_palette(ram, sizeof(ram), 1, aperture, sizeof(aperture)))
            return 1;
        return fwrite(aperture, 1, sizeof(aperture), stdout) == sizeof(aperture) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-palette-probe")) {
        Nexus_V1_PlatformPaletteRequest requests[16];
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_begin_platform_palette(ram, sizeof(ram), 1)) return 1;
        int count = nexus_v1_scene_platform_palette_requests(ram, sizeof(ram), 1, requests, 16);
        if (count < 0 || fwrite(ram, 1, sizeof(ram), stdout) != sizeof(ram)) return 1;
        for (int i = 0; i < count; ++i) {
            uint32_t a = requests[i].source_address;
            uint16_t c = requests[i].color_index;
            uint8_t record[] = {(uint8_t)(a >> 24), (uint8_t)(a >> 16),
                (uint8_t)(a >> 8), (uint8_t)a, (uint8_t)(c >> 8), (uint8_t)c};
            if (fwrite(record, 1, sizeof(record), stdout) != sizeof(record)) return 1;
        }
        return 0;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-interrupts-probe")) {
        static uint8_t vram[0x80000];
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
            fread(vram, 1, sizeof(vram), stdin) != sizeof(vram) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_init_platform_interrupts(ram, sizeof(ram), 1, vram, sizeof(vram)))
            return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) &&
            fwrite(vram, 1, sizeof(vram), stdout) == sizeof(vram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-color-selections-probe")) {
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_vdp2_scene_init_platform_color_selections(ram, sizeof(ram), 1)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-fourth-background-probe")) {
        static uint8_t vram[0x80000];
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
            fread(vram, 1, sizeof(vram), stdin) != sizeof(vram) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_init_platform_second_background(ram, sizeof(ram), 1, vram, sizeof(vram)) ||
            !nexus_v1_scene_init_platform_third_background(ram, sizeof(ram), 1, vram, sizeof(vram)) ||
            !nexus_v1_scene_init_platform_fourth_background(ram, sizeof(ram), 1, vram, sizeof(vram)))
            return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) &&
            fwrite(vram, 1, sizeof(vram), stdout) == sizeof(vram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-third-background-probe")) {
        static uint8_t vram[0x80000];
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
            fread(vram, 1, sizeof(vram), stdin) != sizeof(vram) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_init_platform_second_background(ram, sizeof(ram), 1,
                vram, sizeof(vram)) ||
            !nexus_v1_scene_init_platform_third_background(ram, sizeof(ram), 1,
                vram, sizeof(vram))) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) &&
            fwrite(vram, 1, sizeof(vram), stdout) == sizeof(vram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-second-background-probe")) {
        static uint8_t vram[0x80000];
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
            fread(vram, 1, sizeof(vram), stdin) != sizeof(vram) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_init_platform_second_background(ram, sizeof(ram), 1,
                vram, sizeof(vram))) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) &&
            fwrite(vram, 1, sizeof(vram), stdout) == sizeof(vram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-framebuffer-request-probe")) {
        int result;
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !(result = nexus_v1_scene_request_framebuffer(ram, sizeof(ram), 1))) return 1;
        if (fwrite(ram, 1, sizeof(ram), stdout) != sizeof(ram)) return 1;
        return fputc(result, stdout) == EOF;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-first-background-probe")) {
        static uint8_t vram[0x80000];
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
            fread(vram, 1, sizeof(vram), stdin) != sizeof(vram) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_init_platform_first_background(ram, sizeof(ram), 1,
                vram, sizeof(vram))) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) &&
            fwrite(vram, 1, sizeof(vram), stdout) == sizeof(vram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-format0-probe")) {
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_vdp2_scene_init_platform_format0(ram, sizeof(ram), 1)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-configs-probe")) {
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_vdp2_scene_init_platform_configs(ram, sizeof(ram), 1)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-scene-probe")) {
        static uint8_t vram[0x80000];
        uint16_t control;
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
            fread(vram, 1, sizeof(vram), stdin) != sizeof(vram) || fgetc(stdin) != EOF ||
            !nexus_v1_scene_init_platform(ram, sizeof(ram), 1, vram, sizeof(vram), &control))
            return 1;
        if (fwrite(ram, 1, sizeof(ram), stdout) != sizeof(ram) ||
            fwrite(vram, 1, sizeof(vram), stdout) != sizeof(vram)) return 1;
        return fputc(control >> 8, stdout) == EOF || fputc(control & 255, stdout) == EOF;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-vdp2-vram-probe")) {
        static uint8_t vram[0x80000];
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
            fread(vram, 1, sizeof(vram), stdin) != sizeof(vram) || fgetc(stdin) != EOF ||
            !nexus_v1_vdp2_init_platform_vram(ram, sizeof(ram), 1, vram, sizeof(vram)))
            return 1;
        return fwrite(vram, 1, sizeof(vram), stdout) == sizeof(vram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-system-probe")) {
        uint16_t control;
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_vdp2_scene_init_platform_system(ram, sizeof(ram), 1, &control)) return 1;
        if (fwrite(ram, 1, sizeof(ram), stdout) != sizeof(ram)) return 1;
        return fputc(control >> 8, stdout) == EOF || fputc(control & 255, stdout) == EOF;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-tv-mode-probe")) {
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_vdp2_scene_init_platform_tv_mode(ram, sizeof(ram), 1)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-startup-probe")) {
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_vdp2_scene_init_platform_startup(ram, sizeof(ram), 1)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-layout-probe")) {
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_vdp2_scene_init_platform_layout(ram, sizeof(ram), 1)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-video-probe")) {
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_vdp2_scene_init_platform_video(ram, sizeof(ram), 1)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--platform-display-probe")) {
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_vdp2_scene_init_platform_display(ram, sizeof(ram), 1)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--sprite-priorities-probe")) {
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_vdp2_scene_init_sprite_priorities(ram, sizeof(ram), 1)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) ? 0 : 1;
    }
    if (argc == 4 && !strcmp(argv[1], "--priority-probe")) {
        unsigned long mask = strtoul(argv[2], NULL, 0), value = strtoul(argv[3], NULL, 0);
        if (mask > UINT32_MAX || value > 255 ||
            fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_vdp2_scene_priority(ram, sizeof(ram), 1, (uint32_t)mask, (uint8_t)value))
            return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) ? 0 : 1;
    }
    if (argc == 3 && !strcmp(argv[1], "--vram-allocate-probe")) {
        unsigned long mask = strtoul(argv[2], NULL, 0);
        uint32_t address;
        uint8_t bytes[4];
        if (mask > UINT32_MAX || fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
            fgetc(stdin) != EOF) return 1;
        address = nexus_v1_vdp2_scene_allocate_vram_bank(ram, sizeof(ram), 1, (uint32_t)mask);
        bytes[0] = (uint8_t)(address >> 24); bytes[1] = (uint8_t)(address >> 16);
        bytes[2] = (uint8_t)(address >> 8); bytes[3] = (uint8_t)address;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) &&
            fwrite(bytes, 1, 4, stdout) == 4 ? 0 : 1;
    }
    if (argc == 3 && !strcmp(argv[1], "--vram-mask-probe")) {
        unsigned long mask = strtoul(argv[2], NULL, 0);
        if (mask > UINT32_MAX || fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
            fgetc(stdin) != EOF || !nexus_v1_vdp2_scene_clear_vram_mask(
                ram, sizeof(ram), 1, (uint32_t)mask)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) ? 0 : 1;
    }
    if (argc == 5 && !strcmp(argv[1], "--color-ram-control-probe")) {
        unsigned long mode = strtoul(argv[2], NULL, 0);
        unsigned long offset = strtoul(argv[3], NULL, 0);
        unsigned long entry = strtoul(argv[4], NULL, 0);
        if (mode > 255 || offset > 255 || entry > 255 ||
            fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) || fgetc(stdin) != EOF ||
            !nexus_v1_vdp2_scene_color_ram_control(ram, sizeof(ram), 1,
                (uint8_t)mode, (uint8_t)offset, (uint8_t)entry)) return 1;
        return fwrite(ram, 1, sizeof(ram), stdout) == sizeof(ram) ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--shadow-init-probe")) {
        if (fread(ram + 0x95274, 1, 0x100, stdin) != 0x100 ||
            fread(ram + 0x97404, 1, 2, stdin) != 2 || fgetc(stdin) != EOF ||
            !nexus_v1_vdp2_scene_init_shadow(ram, sizeof(ram), 1)) return 1;
        if (fwrite(ram + 0x95274, 1, 0x100, stdout) != 0x100 ||
            fwrite(ram + 0x97404, 1, 2, stdout) != 2) return 1;
        return 0;
    }
    if (argc == 2 && !strcmp(argv[1], "--nbg0-format-probe")) {
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
            fread(actual, 1, 0x120, stdin) != 0x120 || fgetc(stdin) != EOF ||
            !nexus_v1_vdp2_scene_project_nbg0_format(ram, sizeof(ram), 1, actual, 0x120)) return 1;
        return fwrite(actual, 1, 0x120, stdout) == 0x120 ? 0 : 1;
    }
    if (argc == 3 && !strcmp(argv[1], "--nbg01-maps-probe")) {
        unsigned layer = !strcmp(argv[2], "0") ? 0U : !strcmp(argv[2], "1") ? 1U : 2U;
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
            fread(actual, 1, 0x120, stdin) != 0x120 || fgetc(stdin) != EOF ||
            !nexus_v1_vdp2_scene_project_nbg01_maps(ram, sizeof(ram), 1, layer, actual, 0x120)) return 1;
        return fwrite(actual, 1, 0x120, stdout) == 0x120 ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--nbg3-format-probe")) {
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
            fread(actual, 1, 0x120, stdin) != 0x120 || fgetc(stdin) != EOF ||
            !nexus_v1_vdp2_scene_project_nbg3_format(ram, sizeof(ram), 1, actual, 0x120)) return 1;
        return fwrite(actual, 1, 0x120, stdout) == 0x120 ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--nbg2-format-probe")) {
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
            fread(actual, 1, 0x120, stdin) != 0x120 || fgetc(stdin) != EOF ||
            !nexus_v1_vdp2_scene_project_nbg2_format(ram, sizeof(ram), 1, actual, 0x120)) return 1;
        return fwrite(actual, 1, 0x120, stdout) == 0x120 ? 0 : 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--nbg1-format-probe")) {
        if (fread(ram, 1, sizeof(ram), stdin) != sizeof(ram) ||
            fread(actual, 1, 0x120, stdin) != 0x120 || fgetc(stdin) != EOF ||
            !nexus_v1_vdp2_scene_project_nbg1_format(ram, sizeof(ram), 1, actual, 0x120)) return 1;
        return fwrite(actual, 1, 0x120, stdout) == 0x120 ? 0 : 1;
    }
    if (argc != 3 || !read_exact(argv[1], ram, sizeof(ram)) ||
        !read_exact(argv[2], expected, sizeof(expected))) return 1;
    /* Preserve only hardware status, counters, reserved and unused words. */
    memset(actual, 0x5a, sizeof(actual));
    memcpy(actual + 4, expected + 4, 10);
    memcpy(actual + 0xfe, expected + 0xfe, 2);
    memcpy(actual + 0x120, expected + 0x120, sizeof(actual) - 0x120);
    if (!nexus_v1_vdp2_scene_registers_from_shadow(ram, sizeof(ram), 1,
            actual, sizeof(actual)) || memcmp(actual, expected, sizeof(actual))) return 2;
    /* Retail initialization followed by 060388a0/06038848 was executed
     * independently on SH-4. Check each projected BGON and priority change. */
    for (unsigned layer = 0; layer < 4; ++layer) {
        unsigned offset = 0xf8U + (layer ^ 1U);
        for (int enabled = 0; enabled <= 1; ++enabled) {
            memcpy(actual, expected, sizeof(actual));
            memcpy(saved, expected, sizeof(saved));
            if (enabled) saved[0x21] |= (uint8_t)(1U << layer);
            else saved[0x21] &= (uint8_t)~(1U << layer);
            saved[offset] = (uint8_t)(enabled ? priorities[layer] : 0U);
            if (!nexus_v1_vdp2_scene_project_normal_display(ram, sizeof(ram), 1,
                    layer, enabled, actual, sizeof(actual)) ||
                memcmp(actual, saved, sizeof(actual))) return 5;
        }
    }
    /* The original 06038848 restores these words after the SH harness
     * seeds each with 5AA5. The captured NBG0 configuration is active. */
    memcpy(actual, expected, sizeof(actual));
    memcpy(saved, expected, sizeof(saved));
    actual[0x28] = actual[0x30] = actual[0x3a] = 0x5a;
    actual[0x29] = actual[0x31] = actual[0x3b] = 0xa5;
    saved[0x28] = 0x5a; saved[0x29] = 0x93;
    saved[0x30] = 0; saved[0x31] = 0;
    saved[0x3a] = 0x5a; saved[0x3b] = 0xa4;
    if (!nexus_v1_vdp2_scene_project_nbg0_format(ram, sizeof(ram), 1,
            actual, sizeof(actual)) || memcmp(actual, saved, sizeof(actual))) return 7;
    /* Repeat the original SH diagnostic's deliberately varied input. */
    memcpy(config, ram + 0x80af8, sizeof(config));
    ram[0x80af9] = 0; ram[0x80afa] = 1; ram[0x80afb] = 3;
    ram[0x80afc] = 3; ram[0x80afd] = 7; ram[0x80afe] = 0;
    ram[0x80b00] = 1; ram[0x80b02] = 0x2a; ram[0x80b03] = 0xfe;
    actual[0x28] = actual[0x30] = actual[0x3a] = 0x5a;
    actual[0x29] = actual[0x31] = actual[0x3b] = 0xa5;
    memcpy(saved, actual, sizeof(saved));
    if (nexus_v1_vdp2_scene_project_nbg01_maps(ram, sizeof(ram), 0, 0,
            actual, sizeof(actual)) ||
        nexus_v1_vdp2_scene_project_nbg01_maps(ram, sizeof(ram), 1, 2,
            actual, sizeof(actual)) ||
        nexus_v1_vdp2_scene_project_nbg01_maps(ram, sizeof(ram) - 1, 1, 0,
            actual, sizeof(actual)) ||
        nexus_v1_vdp2_scene_project_nbg01_maps(ram, sizeof(ram), 1, 1,
            actual, 0x11f) || memcmp(actual, saved, sizeof(actual))) return 12;
    if (nexus_v1_vdp2_scene_project_nbg3_format(ram, sizeof(ram), 0,
            actual, sizeof(actual)) ||
        nexus_v1_vdp2_scene_project_nbg3_format(ram, sizeof(ram) - 1, 1,
            actual, sizeof(actual)) ||
        nexus_v1_vdp2_scene_project_nbg3_format(ram, sizeof(ram), 1,
            actual, 0x11f) || memcmp(actual, saved, sizeof(actual))) return 11;
    saved[0x28] = 0x5a; saved[0x29] = 0xfc;
    saved[0x30] = 0xea; saved[0x31] = 0xfe;
    saved[0x3a] = 0x5a; saved[0x3b] = 0xa7;
    if (!nexus_v1_vdp2_scene_project_nbg0_format(ram, sizeof(ram), 1,
            actual, sizeof(actual)) || memcmp(actual, saved, sizeof(actual))) return 9;
    memcpy(ram + 0x80af8, config, sizeof(config));
    memcpy(saved, actual, sizeof(saved));
    if (nexus_v1_vdp2_scene_project_nbg2_format(ram, sizeof(ram), 0,
            actual, sizeof(actual)) ||
        nexus_v1_vdp2_scene_project_nbg2_format(ram, sizeof(ram) - 1, 1,
            actual, sizeof(actual)) ||
        nexus_v1_vdp2_scene_project_nbg2_format(ram, sizeof(ram), 1,
            actual, 0x11f) || memcmp(actual, saved, sizeof(actual))) return 10;
    if (nexus_v1_vdp2_scene_project_nbg0_format(ram, sizeof(ram), 0,
            actual, sizeof(actual)) ||
        nexus_v1_vdp2_scene_project_nbg0_format(ram, sizeof(ram), 1,
            actual, 0x11f) ||
        nexus_v1_vdp2_scene_project_nbg1_format(ram, sizeof(ram), 0,
            actual, sizeof(actual)) ||
        nexus_v1_vdp2_scene_project_nbg1_format(ram, sizeof(ram) - 1, 1,
            actual, sizeof(actual)) ||
        nexus_v1_vdp2_scene_project_nbg1_format(ram, sizeof(ram), 1,
            actual, 0x11f) || memcmp(actual, saved, sizeof(actual))) return 8;
    if (nexus_v1_vdp2_scene_project_normal_display(ram, sizeof(ram), 0,
            0, 1, actual, sizeof(actual)) ||
        nexus_v1_vdp2_scene_project_normal_display(ram, sizeof(ram), 1,
            4, 1, actual, sizeof(actual)) ||
        nexus_v1_vdp2_scene_project_normal_display(ram, sizeof(ram), 1,
            0, 2, actual, sizeof(actual)) ||
        memcmp(actual, saved, sizeof(actual))) return 6;
    if (nexus_v1_vdp2_scene_registers_from_shadow(ram, sizeof(ram), 0,
            actual, sizeof(actual)) ||
        nexus_v1_vdp2_scene_registers_from_shadow(ram, sizeof(ram) - 1, 1,
            actual, sizeof(actual))) return 3;
    ram[0x97418] ^= 1U;
    if (nexus_v1_vdp2_scene_registers_from_shadow(ram, sizeof(ram), 1,
            actual, sizeof(actual)) || memcmp(actual, saved, sizeof(actual))) return 4;
    puts("PASS: 138 VDP2 shadow words match the captured registers");
    return 0;
}
