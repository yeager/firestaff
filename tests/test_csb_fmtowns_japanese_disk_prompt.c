#include "csb_v1_fmtowns_utility_render.h"
#include "fmtowns_bios_host.h"
#include "fmtowns_tbios_shim.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *read_file(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    uint8_t *bytes;
    long n;
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) || (n = ftell(f)) <= 0 ||
        fseek(f, 0, SEEK_SET) || !(bytes = malloc((size_t)n))) {
        fclose(f); return NULL;
    }
    if (fread(bytes, 1, (size_t)n, f) != (size_t)n) {
        free(bytes); fclose(f); return NULL;
    }
    fclose(f); *size = (size_t)n; return bytes;
}

int main(int argc, char **argv)
{
    CSB_V1_FmtownsUtilityHandoffReceipt handoff = {0};
    CSB_V1_FmtownsUtilityJapaneseDiskPrompt prompt;
    uint8_t *exe, *rom, *pixels;
    size_t exe_size, rom_size;
    uint32_t hash = 2166136261u;
    int ok = 0;
    char source_path[1024];
    const char *source, *font;
    if (argc != 3) {
        const char *dir = getenv("FIRESTAFF_CSB_FMTOWNS_GAME_DATA_DIR");
        int length;
        font = getenv("FIRESTAFF_FMTOWNS_FONT_ROM");
        if (!dir || !font ||
            (length = snprintf(source_path, sizeof(source_path), "%s/UTILJ.EXP", dir)) < 0 ||
            (size_t)length >= sizeof(source_path)) {
            puts("SKIP: pass local UTILJ.EXP and FMT_FNT.ROM paths"); return 77;
        }
        source = source_path;
    } else {
        source = argv[1]; font = argv[2];
    }
    exe = read_file(source, &exe_size);
    rom = read_file(font, &rom_size);
    pixels = malloc(CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
    if (!exe || !rom || !pixels) goto done;
    handoff.valid = handoff.static_art_verified = 1;
    handoff.language = CSB_FMTOWNS_SWITCH_JAPANESE;
    handoff.executable_bytes = exe;
    handoff.executable_bytes_size = handoff.executable_size = exe_size;
    handoff.p3_load_image_offset = 0x200u;
    if (!fmtowns_tbios_shim_load_rom_pc34(rom, rom_size)) goto done;
    fmtowns_bios_host_bind_pc34(fmtowns_tbios_shim_host_pc34());
    if (!csb_v1_fmtowns_utility_japanese_disk_prompt_open(&handoff, &prompt) ||
        !csb_v1_fmtowns_utility_render_japanese_disk_prompt(&handoff, &prompt,
            pixels, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS)) goto done;
    /* Tsugaru C06 CSB selection, no FD0. The pointer is outside the dialog.
     * Hash covers the full 640x400 indexed raster before host cursor overlay. */
    for (size_t i = 0; i < CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS; ++i)
        hash = (hash ^ pixels[i]) * 16777619u;
    if (hash != 0x37bf3a4du) {
        fprintf(stderr, "unexpected prompt raster %08x\n", (unsigned)hash);
        goto done;
    }
    for (int cancel = 0; cancel <= 1; ++cancel) {
        static const uint32_t expected[] = {0xdf655b3du, 0x39f59c3du};
        hash = 2166136261u;
        if (!csb_v1_fmtowns_utility_invert_japanese_csb_choice(
                pixels, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS, cancel))
            goto done;
        for (size_t i = 0; i < CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS; ++i)
            hash = (hash ^ pixels[i]) * 16777619u;
        if (hash != expected[cancel] ||
            !csb_v1_fmtowns_utility_invert_japanese_csb_choice(
                pixels, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS, cancel))
            goto done;
    }
    if (csb_v1_fmtowns_utility_invert_japanese_csb_choice(
            pixels, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS, 2)) goto done;
    {
        CSB_V1_FmtownsUtilityMissingCsbReceipt missing;
        if (!csb_v1_fmtowns_utility_missing_csb_open(&handoff, &missing) ||
            !csb_v1_fmtowns_utility_render_japanese_missing_csb(
                &handoff, &missing, pixels,
                CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS, NULL)) goto done;
        hash = 2166136261u;
        for (size_t i = 0; i < CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS; ++i)
            hash = (hash ^ pixels[i]) * 16777619u;
        if (hash != 0x075fcb19u) {
            fprintf(stderr, "unexpected missing raster %08x\n", (unsigned)hash);
            goto done;
        }
        for (int cancel = 0; cancel <= 1; ++cancel) {
            static const uint32_t expected[] = {0xf8795189u, 0x03715b59u};
            hash = 2166136261u;
            if (!csb_v1_fmtowns_utility_invert_japanese_csb_choice(
                    pixels, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS, cancel))
                goto done;
            for (size_t i = 0; i < CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS; ++i)
                hash = (hash ^ pixels[i]) * 16777619u;
            if (hash != expected[cancel] ||
                !csb_v1_fmtowns_utility_invert_japanese_csb_choice(
                    pixels, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS, cancel))
                goto done;
        }
    }
    exe[handoff.p3_load_image_offset + 0x11c18u] ^= 1u;
    if (csb_v1_fmtowns_utility_japanese_disk_prompt_open(&handoff, &prompt) ||
        prompt.valid) goto done;
    puts("PASS: original F31J disk prompt raster and source rejection");
    ok = 1;
done:
    fmtowns_bios_host_unbind_pc34();
    fmtowns_tbios_shim_load_rom_pc34(NULL, 0);
    free(pixels); free(rom); free(exe);
    return ok ? 0 : 1;
}
