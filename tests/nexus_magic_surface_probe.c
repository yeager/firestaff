#include "nexus_v1_magic_surface.h"
#include "nexus_v1_magic_row.h"
#include "nexus_v1_magic_scene.h"
#include "nexus_v1_vdp2_scene_compositor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int probe_active_row(void)
{
    uint8_t *ram = malloc(0x100000u), *row;
    uint8_t saved[4];
    int ok = 0;
    if (!ram || fread(ram, 1, 0x100000u, stdin) != 0x100000u || fgetc(stdin) != EOF)
        goto done;
    row = nexus_v1_magic_active_row(ram, 0x100000u, 1);
    if (!row || nexus_v1_magic_active_row(ram, 0x100000u, 0) ||
        nexus_v1_magic_active_row(ram, 0xfffffu, 1)) goto done;
    memcpy(saved, ram + 0x8009cu, sizeof(saved));
    memset(ram + 0x8009cu, 0xff, sizeof(saved));
    if (nexus_v1_magic_active_row(ram, 0x100000u, 1)) goto done;
    memcpy(ram + 0x8009cu, saved, sizeof(saved));
    saved[0] = ram[0x80090u]; saved[1] = ram[0x80091u];
    ram[0x80090u] = 0; ram[0x80091u] = 0;
    if (nexus_v1_magic_active_row(ram, 0x100000u, 1)) goto done;
    ram[0x80090u] = saved[0]; ram[0x80091u] = saved[1];
    printf("%zu\n", (size_t)(row - ram));
    ok = 1;
done:
    free(ram);
    return ok ? 0 : 1;
}

static int probe_label(const char *path)
{
    uint8_t menu[89060], cram[4096], regs[0x120];
    uint8_t *vram = malloc(0x80000U), *before = malloc(0x80000U);
    FILE *file = fopen(path, "rb");
    int ok = 0;
    if (!vram || !before || !file) goto done;
    if (fread(menu, 1, sizeof(menu), file) != sizeof(menu) || fgetc(file) != EOF ||
        fread(vram, 1, 0x80000U, stdin) != 0x80000U ||
        fread(cram, 1, sizeof(cram), stdin) != sizeof(cram) ||
        fread(regs, 1, sizeof(regs), stdin) != sizeof(regs) || fgetc(stdin) != EOF) goto done;
    memcpy(before, vram, 0x80000U);
    if (nexus_v1_magic_label_upload(menu, sizeof(menu) - 1, vram, 0x80000U,
            cram, sizeof(cram), regs, sizeof(regs)) || memcmp(before, vram, 0x80000U)) goto done;
    regs[0x29] ^= 1U;
    if (nexus_v1_magic_label_upload(menu, sizeof(menu), vram, 0x80000U,
            cram, sizeof(cram), regs, sizeof(regs)) || memcmp(before, vram, 0x80000U)) goto done;
    regs[0x29] ^= 1U;
    /* A late destination conflict and a used palette mismatch must leave
     * the complete image untouched. Index 1 occurs in retail entry 64. */
    {
        size_t last = 148U * 512U + 311U;
        uint8_t old = vram[last];
        vram[last] = 0xffU;
        if (nexus_v1_magic_label_upload(menu, sizeof(menu), vram, 0x80000U,
                cram, sizeof(cram), regs, sizeof(regs)) || vram[last] != 0xffU) goto done;
        vram[last] = old;
        if (memcmp(before, vram, 0x80000U)) goto done;
        cram[2] ^= 1U;
        if (nexus_v1_magic_label_upload(menu, sizeof(menu), vram, 0x80000U,
                cram, sizeof(cram), regs, sizeof(regs)) || memcmp(before, vram, 0x80000U)) goto done;
        cram[2] ^= 1U;
    }
    if (!nexus_v1_magic_label_upload(menu, sizeof(menu), vram, 0x80000U,
            cram, sizeof(cram), regs, sizeof(regs)) ||
        fwrite(vram, 1, 0x80000U, stdout) != 0x80000U) goto done;
    ok = 1;
done:
    if (file) fclose(file);
    free(before);
    free(vram);
    return ok ? 0 : 1;
}

int main(int argc, char **argv)
{
    uint8_t menu[89060], pixels[NEXUS_V1_MAGIC_SURFACE_BYTES], before[sizeof(pixels)];
    FILE *f;
    unsigned selection;
    if (argc == 2 && !strcmp(argv[1], "--active-row")) return probe_active_row();
    if (argc == 3 && !strcmp(argv[1], "--label")) return probe_label(argv[2]);
    if (argc == 4 && strcmp(argv[1], "--hit") == 0) {
        unsigned hit = 99;
        int result = nexus_v1_magic_ring_hit(atoi(argv[2]), atoi(argv[3]), &hit);
        printf("%d %u\n", result, hit);
        return 0;
    }
    int raster = argc == 5 && strcmp(argv[1], "--raster") == 0;
    int palette_mode = argc == 4 && strcmp(argv[1], "--palette") == 0;
    int ring = argc == 4 && strcmp(argv[1], "--ring") == 0;
    int compose = argc == 4 && strcmp(argv[1], "--compose") == 0;
    int scene = argc == 4 && strcmp(argv[1], "--scene") == 0;
    if ((!raster && !palette_mode && !ring && !compose && !scene && argc != 3) ||
        !(f = fopen(argv[raster || palette_mode || ring || compose || scene ? 2 : 1], "rb"))) return 2;
    if (fread(menu, 1, sizeof(menu), f) != sizeof(menu) || fgetc(f) != EOF) {
        fclose(f);
        return 2;
    }
    fclose(f);
    selection = (unsigned)strtoul(argv[raster || palette_mode || ring || compose || scene ? 3 : 2], NULL, 10);
    memset(pixels, 0x5a, sizeof(pixels));
    memcpy(before, pixels, sizeof(pixels));
    /* Invalid inputs and altered retail data must leave the output intact. */
    if (nexus_v1_magic_surface_decode(NULL, sizeof(menu), 0, pixels, sizeof(pixels)) ||
        nexus_v1_magic_surface_decode(menu, sizeof(menu) - 1, 0, pixels, sizeof(pixels)) ||
        nexus_v1_magic_surface_decode(menu, sizeof(menu), 0, pixels, sizeof(pixels) - 1) ||
        nexus_v1_magic_surface_decode(menu, sizeof(menu), 0, NULL, sizeof(pixels)))
        return 3;
    menu[0] ^= 1U;
    if (nexus_v1_magic_surface_decode(menu, sizeof(menu), 0, pixels, sizeof(pixels)) ||
        memcmp(before, pixels, sizeof(pixels))) return 3;
    menu[0] ^= 1U;
    if (nexus_v1_magic_surface_decode(menu, sizeof(menu), selection, pixels, sizeof(pixels))) {
        if (scene) {
            Nexus_V1_SceneVdp1WordSurface *surface = calloc(1, sizeof(*surface));
            Nexus_V1_SceneVdp1WordSurface *scratch = malloc(sizeof(*scratch));
            Nexus_V1_SceneVdp1WordSurface *reference = calloc(1, sizeof(*reference));
            Nexus_V1_Vdp2SceneFrame *actual = malloc(sizeof(*actual));
            Nexus_V1_Vdp2SceneFrame *expected = malloc(sizeof(*expected));
            Nexus_V1_Vdp2SceneInput input = {0};
            Nexus_V1_Vdp2SceneGameplayReceipt receipt;
            uint8_t *vram = malloc(0x80000U), *cram = malloc(0x1000U);
            uint8_t registers[0x120], *fb = malloc(0x80000U);
            size_t i;
            int ok = 0;
            if (!surface || !scratch || !reference || !actual || !expected ||
                !vram || !cram || !fb || fread(vram, 1, 0x80000U, stdin) != 0x80000U ||
                fread(cram, 1, 0x1000U, stdin) != 0x1000U ||
                fread(registers, 1, sizeof(registers), stdin) != sizeof(registers) ||
                fread(fb, 1, 0x80000U, stdin) != 0x80000U) goto scene_done;
            for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) {
                size_t offset = ((i / NEXUS_FB_W) * 512U + i % NEXUS_FB_W) * 2U;
                surface->words[i] = reference->words[i] =
                    (uint16_t)(((uint16_t)fb[offset] << 8U) | fb[offset + 1U]);
                surface->command_owner[i] = UINT16_MAX;
            }
            input.vram = vram; input.vram_size = 0x80000U;
            input.cram = cram; input.cram_size = 0x1000U;
            input.registers = registers; input.registers_size = sizeof(registers);
            input.display_state_verified = 1;
            input.display = reference;
            if (!nexus_v1_vdp2_scene_compose_gameplay(expected, &input, &receipt)) goto scene_done;
            if (nexus_v1_magic_ring_compose_scene(actual, &input, reference, scratch,
                    menu, sizeof(menu), selection, &receipt) ||
                !nexus_v1_magic_ring_compose_scene(actual, &input, surface, scratch,
                    menu, sizeof(menu), selection, &receipt) ||
                memcmp(actual, expected, sizeof(*actual))) goto scene_done;
            ok = 1;
scene_done:
            free(surface); free(scratch); free(reference); free(actual); free(expected);
            free(vram); free(cram); free(fb);
            if (!ok) return 3;
            puts("scene matches");
            return 0;
        }
        if (compose) {
            Nexus_V1_SceneVdp1WordSurface *surface = calloc(1, sizeof(*surface));
            Nexus_V1_SceneVdp1WordSurface *scratch = malloc(sizeof(*scratch));
            Nexus_V1_SceneVdp1WordSurface *ordered = calloc(1, sizeof(*ordered));
            size_t i;
            if (!surface || !scratch || !ordered) {
                free(surface); free(scratch); free(ordered); return 2;
            }
            for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i)
                surface->command_owner[i] = ordered->command_owner[i] = UINT16_MAX;
            if (nexus_v1_magic_ring_compose(surface, surface, menu, sizeof(menu), selection) ||
                nexus_v1_magic_ring_compose(surface, scratch, menu, sizeof(menu), 6U) ||
                !nexus_v1_magic_ring_compose(surface, scratch, menu, sizeof(menu), selection)) {
                free(surface); free(scratch); free(ordered); return 3;
            }
            /* Exercise both sides of the captured ring's command order. */
            for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) {
                if (surface->command_owner[i] == UINT16_MAX) continue;
                ordered->words[i] = 0x8123;
                ordered->command_owner[i] = 100;
            }
            if (!nexus_v1_magic_ring_compose(ordered, scratch, menu, sizeof(menu), selection)) {
                free(surface); free(scratch); free(ordered); return 3;
            }
            for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) {
                if (surface->command_owner[i] == UINT16_MAX) continue;
                if (ordered->words[i] != 0x8123 || ordered->command_owner[i] != 100) {
                    free(surface); free(scratch); free(ordered); return 3;
                }
                ordered->words[i] = 0x8123;
                ordered->command_owner[i] = 1;
            }
            if (!nexus_v1_magic_ring_compose(ordered, scratch, menu, sizeof(menu), selection) ||
                memcmp(ordered, surface, sizeof(*surface))) {
                free(surface); free(scratch); free(ordered); return 3;
            }
            i = fwrite(surface->words, sizeof(surface->words), 1, stdout) == 1 &&
                fwrite(surface->command_owner, sizeof(surface->command_owner), 1, stdout) == 1;
            free(surface); free(scratch); free(ordered);
            return i ? 0 : 2;
        }
        if (ring) {
            Nexus_V1_SceneVdp1WordSurface *surface = calloc(1, sizeof(*surface));
            Nexus_V1_SceneVdp1RasterState state = {0};
            Nexus_V1_Vdp1YmirCaptureReceipt receipt;
            uint8_t commands[8][32], cram[0x1000], registers[0x120], *vram = malloc(0x80000U);
            unsigned slot = 0, draw;
            size_t i;
            if (!surface || !vram || selection >= 6U ||
                fread(vram, 1, 0x80000U, stdin) != 0x80000U ||
                fread(commands, 1, sizeof(commands), stdin) != sizeof(commands) ||
                fread(cram, 1, sizeof(cram), stdin) != sizeof(cram) ||
                fread(registers, 1, sizeof(registers), stdin) != sizeof(registers)) {
                free(vram); free(surface); return 2;
            }
            for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i)
                surface->command_owner[i] = UINT16_MAX;
            for (slot = 0; slot < 8; ++slot) {
                uint16_t palette[256];
                uint8_t ring_pixels[224];
                unsigned index = 0;
                if (!nexus_v1_magic_ring_surface_decode(menu, sizeof(menu), slot,
                        ring_pixels, sizeof(ring_pixels))) {
                    free(vram); free(surface); return 3;
                }
                while (index < sizeof(ring_pixels) && !ring_pixels[index]) ++index;
                if (index == sizeof(ring_pixels)) { free(vram); free(surface); return 3; }
                memset(palette, 0x5a, sizeof(palette));
                cram[(size_t)ring_pixels[index] * 2U] ^= 1U;
                if (nexus_v1_magic_ring_surface_palette(menu, sizeof(menu), slot,
                        cram, sizeof(cram), registers, sizeof(registers), palette, 256)) {
                    free(vram); free(surface); return 3;
                }
                cram[(size_t)ring_pixels[index] * 2U] ^= 1U;
                if (palette[0] != 0x5a5aU ||
                    !nexus_v1_magic_ring_surface_palette(menu, sizeof(menu), slot,
                        cram, sizeof(cram), registers, sizeof(registers), palette, 256)) {
                    free(vram); free(surface); return 3;
                }
                for (i = 0; i < sizeof(ring_pixels); ++i) {
                    unsigned color = ring_pixels[i];
                    if (color && palette[color] !=
                        (uint16_t)(((uint16_t)cram[color * 2U] << 8U) | cram[color * 2U + 1U])) {
                        free(vram); free(surface); return 3;
                    }
                }
            }
            slot = 0;
            state.state_verified = 1;
            state.sys_clip_h = 319;
            state.sys_clip_v = 223;
            state.single_density = 1;
            for (draw = 0; draw < 8; ++draw) {
                if (draw == 7) slot = selection;
                else if (slot == selection) ++slot;
                state.command_index = (uint16_t)(draw == 7 ? 88U : 79U + draw);
                if (!nexus_v1_magic_ring_surface_rasterize(surface, menu, sizeof(menu),
                        slot, commands[draw], 32, vram, 0x80000U, &state, &receipt)) {
                    free(vram); free(surface); return 3;
                }
                ++slot;
            }
            free(vram);
            i = fwrite(surface->words, sizeof(surface->words), 1, stdout) == 1 &&
                fwrite(surface->command_owner, sizeof(surface->command_owner), 1, stdout) == 1;
            free(surface);
            return i ? 0 : 2;
        }
        if (palette_mode) {
            uint8_t cram[0x1000], registers[0x120];
            uint16_t palette[256];
            size_t i;
            unsigned index = 0;
            if (fread(cram, 1, sizeof(cram), stdin) != sizeof(cram) ||
                fread(registers, 1, sizeof(registers), stdin) != sizeof(registers)) return 2;
            while (index < sizeof(pixels) && !pixels[index]) ++index;
            if (index == sizeof(pixels)) return 3;
            memset(palette, 0x5a, sizeof(palette));
            cram[(size_t)pixels[index] * 2U] ^= 1U;
            if (nexus_v1_magic_surface_palette(menu, sizeof(menu), selection,
                    cram, sizeof(cram), registers, sizeof(registers), palette, 256)) return 3;
            for (i = 0; i < 256; ++i) if (palette[i] != 0x5a5aU) return 3;
            cram[(size_t)pixels[index] * 2U] ^= 1U;
            if (!nexus_v1_magic_surface_palette(menu, sizeof(menu), selection,
                    cram, sizeof(cram), registers, sizeof(registers), palette, 256)) return 3;
            for (i = 0; i < 256; ++i) {
                if (putchar(palette[i] >> 8U) == EOF ||
                    putchar(palette[i] & 255U) == EOF) return 2;
            }
            return 0;
        }
        if (raster) {
            Nexus_V1_SceneVdp1WordSurface *surface = calloc(1, sizeof(*surface));
            Nexus_V1_SceneVdp1RasterState state = {0};
            Nexus_V1_Vdp1YmirCaptureReceipt receipt;
            uint8_t command[32], *vram = malloc(0x80000U);
            size_t i;
            if (!surface || !vram || strlen(argv[4]) != 64 ||
                fread(vram, 1, 0x80000U, stdin) != 0x80000U) {
                free(vram);
                free(surface);
                return 2;
            }
            for (i = 0; i < sizeof(command); ++i) {
                unsigned value;
                if (sscanf(argv[4] + i * 2, "%2x", &value) != 1) {
                    free(vram);
                    free(surface);
                    return 2;
                }
                command[i] = (uint8_t)value;
            }
            for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i)
                surface->command_owner[i] = UINT16_MAX;
            state.state_verified = 1;
            state.command_index = 88;
            state.sys_clip_h = 319;
            state.sys_clip_v = 223;
            state.single_density = 1;
            {
                size_t source = ((size_t)command[8] << 8U | command[9]) * 8U;
                if (source >= 0x80000U) { free(vram); free(surface); return 2; }
                vram[source] ^= 1U;
                if (nexus_v1_magic_surface_rasterize(surface, menu, sizeof(menu),
                        selection, command, sizeof(command), vram, 0x80000U,
                        &state, &receipt)) {
                    free(vram); free(surface); return 3;
                }
                vram[source] ^= 1U;
                for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i)
                    if (surface->command_owner[i] != UINT16_MAX || surface->words[i]) {
                        free(vram); free(surface); return 3;
                    }
            }
            if (!nexus_v1_magic_surface_rasterize(surface, menu, sizeof(menu),
                    selection, command, sizeof(command), vram, 0x80000U,
                    &state, &receipt)) {
                free(vram);
                free(surface);
                return 3;
            }
            free(vram);
            i = fwrite(surface->words, sizeof(surface->words), 1, stdout) == 1 &&
                fwrite(surface->command_owner, sizeof(surface->command_owner), 1, stdout) == 1;
            free(surface);
            return i ? 0 : 2;
        }
        return fwrite(pixels, 1, sizeof(pixels), stdout) == sizeof(pixels) ? 0 : 2;
    }
    if (memcmp(before, pixels, sizeof(pixels))) return 3;
    return 1;
}
