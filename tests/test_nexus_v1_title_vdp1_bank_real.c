#include "nexus_v1_title_vdp1_bank.h"
#include "nexus_v1_vdp1_ymir_stepper_internal.h"
#include "firestaff_x68k_media_receipt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Nexus_V1_SceneVdp1WordSurface actual, reference, saved;
static uint8_t vram[0x80000], title[112216];

static int load(const char *path, uint8_t *dst, size_t size, const char *sha)
{
    FILE *f = fopen(path, "rb");
    char hash[65];
    int ok;
    if (!f) return 0;
    ok = fread(dst, 1, size, f) == size && fgetc(f) == EOF;
    fclose(f);
    return ok && firestaff_x68k_media_receipt_sha256_hex(dst, size, hash,
        sizeof(hash)) == 0 && strcmp(hash, sha) == 0;
}

static void leword(uint8_t *p, unsigned value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
}

static unsigned beword(const uint8_t *p)
{
    return ((unsigned)p[0] << 8) | p[1];
}

int main(void)
{
    const char *title_path = getenv("FIRESTAFF_NEXUS_JAPANESE_TITLE_BIN");
    const char *root = getenv("FIRESTAFF_NEXUS_YMIR_TITLE_VDP1_DIR");
    static const size_t offsets[] = {0x15f6, 0x15f6, 0x446, 0x576, 0x7d6};
    Nexus_V1_SceneVdp1RasterState state;
    Nexus_V1_SceneVdp1RasterReceipt receipt;
    Nexus_V1_Vdp1YmirCaptureInput input;
    Nexus_V1_Vdp1YmirCaptureReceipt ref_receipt;
    uint8_t command[32], palette[32];
    char path[4096];
    size_t i, j;
    int n;
    if (!title_path || !root) return 77;
    n = snprintf(path, sizeof(path), "%s/vdp1-vram.bin", root);
    if (n < 0 || (size_t)n >= sizeof(path) ||
        !load(title_path, title, sizeof(title),
              "51f1f18b68acf5993b00ffcb458ef2a7372b21595656f3ed5b95520c9a305fc3") ||
        !load(path, vram, sizeof(vram),
              "807d5f5eb7314e58c4c1207695e0bb5752aedeac6f58999aeb21848600cda84a"))
        return 1;
    memset(&state, 0, sizeof(state));
    state.state_verified = 1;
    state.single_density = 1;
    state.sys_clip_h = 319;
    state.sys_clip_v = 223;
    memset(&actual, 0, sizeof(actual));
    memset(&reference, 0, sizeof(reference));
    for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i)
        actual.command_owner[i] = reference.command_owner[i] = UINT16_MAX;
    for (i = 0; i < 5; ++i) {
        const uint8_t *packet = vram + 0x1560 + i * 32;
        size_t texture = (size_t)beword(packet + 8) * 8;
        unsigned size = beword(packet + 10);
        size_t width = ((size >> 8) & 63U) * 8U, height = size & 255U;
        size_t bytes = width * height / 2;
        unsigned bank = beword(packet + 6) & 0xfff0U;
        unsigned x = beword(packet + 12), y = beword(packet + 14);
        if (!bytes || texture + bytes > sizeof(vram) ||
            offsets[i] + bytes > sizeof(title) ||
            memcmp(title + offsets[i], vram + texture, bytes) != 0)
            return 1;
        state.command_index = (uint16_t)(171 + i);
        if (!nexus_v1_title_vdp1_bank_words(&actual, packet, 32, title,
                sizeof(title), offsets[i], 1, &state, &receipt) || !receipt.valid)
            return 1;
        /* Independent mode-1 representation of the same captured normal
         * sprite. The table contains the exact mode-0 bank words. */
        for (j = 0; j < 32; j += 2) {
            command[j] = packet[j + 1];
            command[j + 1] = packet[j];
        }
        leword(command, (beword(packet) & ~15U) | 2U);
        leword(command + 4, (beword(packet + 4) & ~0x38U) | 8U);
        leword(command + 12, x); leword(command + 14, y);
        leword(command + 16, x + width - 1); leword(command + 18, y);
        leword(command + 20, x + width - 1); leword(command + 22, y + height - 1);
        leword(command + 24, x); leword(command + 26, y + height - 1);
        for (j = 0; j < 16; ++j) leword(palette + 2*j, bank | (unsigned)j);
        memset(&input, 0, sizeof(input));
        input.command = command; input.command_size = 32;
        input.texture_bytes = vram + texture; input.texture_size = (int)bytes;
        input.palette_bytes = palette; input.palette_size = 32;
        input.source_image_join_verified = input.palette_join_verified = 1;
        input.local_origin_verified = input.system_clip_verified = 1;
        input.sys_clip_h = 319; input.sys_clip_v = 223;
        input.single_density_verified = 1; input.command_index = state.command_index;
        if (!nexus_v1_vdp1_ymir_rasterize_source_words_distorted(
                &reference, &input, &ref_receipt, 1) ||
            memcmp(&actual, &reference, sizeof(actual)) != 0) {
            fprintf(stderr, "bank sprite %lu differs from reference\n", (unsigned long)i);
            return 1;
        }
    }
    saved = actual;
    if (nexus_v1_title_vdp1_bank_words(&actual, vram + 0x1560, 32, title,
            sizeof(title), offsets[0], 0, &state, &receipt) ||
        memcmp(&actual, &saved, sizeof(actual)) != 0)
        return 1;
    title[0] ^= 1;
    if (nexus_v1_title_vdp1_bank_words(&actual, vram + 0x1560, 32, title,
            sizeof(title), offsets[0], 1, &state, &receipt) ||
        memcmp(&actual, &saved, sizeof(actual)) != 0)
        return 1;
    puts("PASS: five authentic title colour-bank sprites match native word reference");
    return 0;
}
