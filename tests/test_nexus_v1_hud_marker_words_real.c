#include "nexus_v1_hud_leader_marker.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read_file(const char *path, uint8_t *data, size_t size)
{
    FILE *f = fopen(path, "rb");
    int ok;
    if (!f) return 0;
    ok = fread(data, 1, size, f) == size && fgetc(f) == EOF;
    fclose(f);
    return ok;
}

static uint64_t fingerprint(const uint8_t *bytes, size_t size)
{
    uint64_t hash = UINT64_C(14695981039346656037);
    size_t i;
    for (i = 0; i < size; ++i) {
        hash ^= bytes[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}

static int read_dump(const char *root, const char *name, uint8_t *data, size_t size)
{
    char path[4096];
    int n = snprintf(path, sizeof(path), "%s/capture-301/dumps/%s", root, name);
    return n > 0 && (size_t)n < sizeof(path) && read_file(path, data, size);
}

int main(void)
{
    const char *menu_path = getenv("FIRESTAFF_NEXUS_JAPANESE_MENU_BPK_FILE");
    const char *capture = getenv("FIRESTAFF_NEXUS_FRAME300_EVIDENCE_DIR");
    uint8_t *menu = NULL, *fb = NULL, cram[4096];
    Nexus_V1_HudLeaderMarker marker;
    Nexus_V1_HudMarkerDisplayState state = {0};
    Nexus_V1_Vdp1YmirCaptureReceipt receipt;
    Nexus_V1_SceneVdp1WordSurface *surface = NULL;
    int slot, result = 1;
    size_t i;
    if (!menu_path || !capture) { puts("SKIP: Japanese MENU.BPK and frame 300 required"); return 77; }
    menu = malloc(89060); fb = malloc(524288); surface = malloc(sizeof(*surface));
    if (!menu || !fb || !surface || !read_file(menu_path, menu, 89060) ||
        !read_dump(capture, "vdp1-fbs.bin", fb, 524288) ||
        !read_dump(capture, "vdp2-cram.bin", cram, sizeof(cram)) ||
        fingerprint(fb, 524288) != UINT64_C(0xb0e5e19559e652b5) ||
        fingerprint(cram, sizeof(cram)) != UINT64_C(0x54057c8d63f03f81) ||
        !nexus_v1_hud_leader_marker_load(menu, 89060, 1, &marker)) goto done;
    state.display_state_verified = 1;
    state.sys_clip_h = 319; state.sys_clip_v = 223;
    state.cram = cram; state.cram_size = sizeof(cram);
    for (slot = 0; slot < 4; ++slot) {
        size_t written = 0;
        memset(surface, 0, sizeof(*surface));
        memset(surface->command_owner, 0xff, sizeof(surface->command_owner));
        if (!nexus_v1_hud_leader_marker_draw_words(surface, &marker, slot, &state, 80, &receipt) ||
            !receipt.valid || receipt.capture_only || !receipt.source_image_join_verified) goto done;
        for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) {
            size_t x = i % NEXUS_FB_W, y = i / NEXUS_FB_W;
            size_t left = 64U + 64U * (size_t)slot;
            uint8_t index = 0;
            if (x >= left && x < left + 16U && y >= 4U && y < 45U)
                index = marker.pixels[(y - 4U) * 16U + x - left];
            if (surface->words[i] != (index ? (uint16_t)(0x6000U | index) : 0U)) {
                fprintf(stderr, "marker word mismatch slot=%d x=%zu y=%zu\n", slot, x, y);
                goto done;
            }
            if (index) {
                ++written;
                if (!slot) {
                    size_t offset = 262144U + (y * 512U + x) * 2U;
                    uint16_t expected = (uint16_t)(((uint16_t)fb[offset] << 8U) | fb[offset + 1U]);
                    if (surface->words[i] != expected) {
                        fprintf(stderr, "retail marker framebuffer mismatch x=%zu y=%zu\n", x, y);
                        goto done;
                    }
                }
            }
        }
        if (written != (size_t)receipt.pixels_written) goto done;
    }
    {
        uint64_t before = fingerprint((const uint8_t *)surface, sizeof(*surface));
        state.display_state_verified = 0;
        if (nexus_v1_hud_leader_marker_draw_words(surface, &marker, 0, &state, 80, &receipt)) goto done;
        state.display_state_verified = 1;
        if (nexus_v1_hud_leader_marker_draw_words(surface, &marker, 4, &state, 80, &receipt)) goto done;
        for (i = 0; i < sizeof(marker.pixels) && !marker.pixels[i]; ++i) {}
        if (i == sizeof(marker.pixels)) goto done;
        cram[2U * marker.pixels[i]] ^= 1U;
        if (nexus_v1_hud_leader_marker_draw_words(surface, &marker, 0, &state, 80, &receipt) ||
            fingerprint((const uint8_t *)surface, sizeof(*surface)) != before) goto done;
    }
    puts("PASS: source marker VDP1 words match retail frame and four slot positions");
    result = 0;
done:
    free(surface); free(fb); free(menu);
    return result;
}
