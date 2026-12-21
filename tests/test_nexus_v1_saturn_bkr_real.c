#include "nexus_v1_saturn_bkr.h"
#include "nexus_v1_bpk_capture_compositor.h"
#include "nexus_v1_bkr_load_scene.h"
#include "firestaff_x68k_media_receipt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *filename;
    const char *sha256;
    const char *payload_sha256;
    uint32_t champion_count;
    uint32_t party_leader_index;
    int32_t champion_health_current;
    int32_t champion_max_health;
    int32_t champion_stamina_current;
    int32_t champion_stamina_max;
    int32_t champion_mana_current;
    int32_t champion_max_mana;
} CorpusFile;

static const CorpusFile corpus[] = {
    {"nexus-two-champion-retail-written-20260926.bkr",
     "3d60856119df55ffa4937d13b5dc7487157c7c6b131a999a2e61683316679634",
     "9c969745745acc7f843148abf78f114ab56e82b39b7f01251b6407a0d9fdf4eb",
     2U, 0U, 47, 47, 66, 67, 18, 20},
    {"nexus-three-champion-retail-written-20260926.bkr",
     "d9c86de3b0c668f9961a16529b1d5fd72f3e095823f8f0021cf8db8bfba48e9b",
     "1e7e20ee72cdc57c50557ec6bf6325be22c299558a9b8f2731a78877d89725a3",
     3U, 0U, 47, 47, 66, 67, 18, 20},
    {"nexus-four-champion-retail-written-20260926.bkr",
     "87d041baecca76a629b18b34e13b47adca1d5995a69bcac769aaca54c8f34035",
     "1c460c65cc6156843ec4e0c1c8ca4ae3667241cc46a04151624b578e478c47e5",
     4U, 0U, 47, 47, 66, 67, 18, 20},
    {"nexus-four-champion-leader-3-retail-written-20260926.bkr",
     "319ed84080a90eaeafb1bfa85ca4405a0153f4c85fda76ee7c557b34ac276867",
     "b77461232e7cf3485be0e179b5feab777c91efa187d0ad6bdcc7bb9867058e3e",
     4U, 3U, 47, 47, 67, 67, 18, 20}
};

static void refresh_payload_checksum(uint8_t *payload)
{
    unsigned length = ((unsigned)payload[10] << 8) | payload[11];
    unsigned checksum = 0, i;
    for (i = 4; i < length; ++i) checksum += payload[i];
    payload[2] = (uint8_t)(checksum >> 8);
    payload[3] = (uint8_t)checksum;
}

static int read_file(const char *path, uint8_t **out, size_t *out_size)
{
    FILE *file = fopen(path, "rb");
    long end;
    uint8_t *bytes;
    if (!file || fseek(file, 0, SEEK_END) != 0 ||
        (end = ftell(file)) <= 0 || fseek(file, 0, SEEK_SET) != 0) {
        if (file) fclose(file);
        return 0;
    }
    bytes = (uint8_t *)malloc((size_t)end);
    if (!bytes || fread(bytes, 1U, (size_t)end, file) != (size_t)end) {
        free(bytes);
        fclose(file);
        return 0;
    }
    fclose(file);
    *out = bytes;
    *out_size = (size_t)end;
    return 1;
}

static int verify_load_control_pulse(void)
{
    /* Consecutive writes at PC 06038e82 in the paired Ymir replay. */
    static const uint16_t observed[] = {0x801d, 0x801e, 0x801f, 0x801e, 0x801d, 0x801c};
    Nexus_V1_LoadControlPalettePulse pulse = {0x801d, 1};
    for (unsigned i = 1; i < sizeof(observed) / sizeof(observed[0]); ++i)
        if (!nexus_v1_bkr_load_control_palette_step(&pulse) || pulse.color != observed[i])
            return 0;
    pulse.color = 0x8000;
    pulse.ascending = 1;
    for (unsigned i = 0; i < 62U; ++i) {
        unsigned low = i < 31U ? i + 1U : 61U - i;
        if (!nexus_v1_bkr_load_control_palette_step(&pulse) ||
            pulse.color != (0x8000U | low)) return 0;
    }
    if (pulse.color != 0x8000 || pulse.ascending != 1) return 0;
    pulse.color = 0x8000;
    pulse.ascending = 0;
    if (nexus_v1_bkr_load_control_palette_step(&pulse) ||
        pulse.color != 0x8000 || pulse.ascending != 0) return 0;
    return 1;
}

static int verify_load_navigation(void)
{
    /* Direction transitions and retained row observed in the multi-card
     * Ymir session. The occupied cartridge slots are 2, 3 and 4. */
    static const struct {
        unsigned input, phase, device, row;
        int result;
    } steps[] = {
        {NEXUS_BKR_LOAD_BACK, NEXUS_BKR_LOAD_DEVICE, NEXUS_BKR_DEVICE_CARTRIDGE, 2, NEXUS_BKR_LOAD_REDRAW},
        {NEXUS_BKR_CURSOR_DOWN, NEXUS_BKR_LOAD_DEVICE, NEXUS_BKR_DEVICE_CANCEL, 2, NEXUS_BKR_LOAD_REDRAW},
        {NEXUS_BKR_CURSOR_UP, NEXUS_BKR_LOAD_DEVICE, NEXUS_BKR_DEVICE_NEUTRAL, 2, NEXUS_BKR_LOAD_REDRAW},
        {NEXUS_BKR_LOAD_ACCEPT, NEXUS_BKR_LOAD_DEVICE, NEXUS_BKR_DEVICE_NEUTRAL, 2, NEXUS_BKR_LOAD_UNCHANGED},
        {NEXUS_BKR_CURSOR_LEFT, NEXUS_BKR_LOAD_DEVICE, NEXUS_BKR_DEVICE_INTERNAL, 2, NEXUS_BKR_LOAD_REDRAW},
        {NEXUS_BKR_LOAD_ACCEPT, NEXUS_BKR_LOAD_SLOT, NEXUS_BKR_DEVICE_INTERNAL, 2, NEXUS_BKR_LOAD_REDRAW},
        {NEXUS_BKR_LOAD_ACCEPT, NEXUS_BKR_LOAD_SLOT, NEXUS_BKR_DEVICE_INTERNAL, 2, NEXUS_BKR_LOAD_REQUEST},
        {NEXUS_BKR_LOAD_BACK, NEXUS_BKR_LOAD_DEVICE, NEXUS_BKR_DEVICE_INTERNAL, 2, NEXUS_BKR_LOAD_REDRAW},
        {NEXUS_BKR_CURSOR_RIGHT, NEXUS_BKR_LOAD_DEVICE, NEXUS_BKR_DEVICE_CARTRIDGE, 2, NEXUS_BKR_LOAD_REDRAW},
        {NEXUS_BKR_LOAD_ACCEPT, NEXUS_BKR_LOAD_SLOT, NEXUS_BKR_DEVICE_CARTRIDGE, 2, NEXUS_BKR_LOAD_REDRAW},
        {NEXUS_BKR_CURSOR_DOWN, NEXUS_BKR_LOAD_SLOT, NEXUS_BKR_DEVICE_CARTRIDGE, 3, NEXUS_BKR_LOAD_REDRAW},
        {NEXUS_BKR_CURSOR_DOWN, NEXUS_BKR_LOAD_SLOT, NEXUS_BKR_DEVICE_CARTRIDGE, 0, NEXUS_BKR_LOAD_REDRAW},
        {NEXUS_BKR_LOAD_ACCEPT, NEXUS_BKR_LOAD_SLOT, NEXUS_BKR_DEVICE_CARTRIDGE, 0, NEXUS_BKR_LOAD_UNCHANGED},
        {NEXUS_BKR_CURSOR_UP, NEXUS_BKR_LOAD_SLOT, NEXUS_BKR_DEVICE_CARTRIDGE, 3, NEXUS_BKR_LOAD_REDRAW},
        {NEXUS_BKR_LOAD_ACCEPT, NEXUS_BKR_LOAD_SLOT, NEXUS_BKR_DEVICE_CARTRIDGE, 3, NEXUS_BKR_LOAD_REQUEST},
        {NEXUS_BKR_LOAD_BACK, NEXUS_BKR_LOAD_DEVICE, NEXUS_BKR_DEVICE_CARTRIDGE, 3, NEXUS_BKR_LOAD_REDRAW},
        {NEXUS_BKR_CURSOR_DOWN, NEXUS_BKR_LOAD_DEVICE, NEXUS_BKR_DEVICE_CANCEL, 3, NEXUS_BKR_LOAD_REDRAW},
        {NEXUS_BKR_LOAD_ACCEPT, NEXUS_BKR_LOAD_EXIT, NEXUS_BKR_DEVICE_CANCEL, 3, NEXUS_BKR_LOAD_EXIT_REQUEST}
    };
    Nexus_V1_BkrLoadNavigation n, before;
    if (!nexus_v1_bkr_load_navigation_init(&n, NEXUS_BKR_DEVICE_CARTRIDGE, 2, 1, 14))
        return 0;
    n.phase = NEXUS_BKR_LOAD_SLOT;
    for (size_t i = 0; i < sizeof(steps) / sizeof(steps[0]); ++i)
        if (nexus_v1_bkr_load_navigation_step(&n, steps[i].input) != steps[i].result ||
            n.phase != steps[i].phase || n.device != steps[i].device ||
            n.cartridge_row != steps[i].row) return 0;
    before = n;
    if (nexus_v1_bkr_load_navigation_step(&n, 99) != NEXUS_BKR_LOAD_INVALID ||
        memcmp(&n, &before, sizeof(n)) ||
        nexus_v1_bkr_load_navigation_init(&n, 4, 0, 0, 0) ||
        memcmp(&n, &before, sizeof(n))) return 0;
    return 1;
}

static int verify_load_icons(const uint8_t *menu, size_t menu_size,
    const Nexus_V1_SaturnBkrEntry *entry, const uint8_t *rlowfix, size_t rlowfix_size,
    const uint8_t *rhifix, size_t rhifix_size)
{
    const char *root = getenv("FIRESTAFF_NEXUS_LOAD_DISPLAY_CAPTURE");
    static const char *names[] = {"vdp1-vram.bin", "vdp1-fbs.bin", "vdp2-vram.bin", "vdp2-cram.bin", "vdp2-registers.bin"};
    static const char *hashes[] = {
        "e6890e9025831487693850105058e2465499bdb207055d84ec7173d82b721529",
        "0cb959a01def58d21d86679208f044af333dd13b8eba47c5fa2408abdc630826",
        "1fee56a536e09babb178a12f3aa4709a668e7bbef09c06c2ed4ed934222720d2",
        "4063a752a179087b00d57e7e2fdba4b7296709c8824e5bf6a9dde5cfe71a4573",
        "a0d1c9644f59eddfaafb149bc46ce8a9b30860bdf3931163c360f8046475c7ec"
    };
    static const size_t addresses[] = {0x1a0U, 0x1c0U, 0x160U};
    static const size_t sizes[] = {0x80000U, 0x80000U, 0x80000U, 0x1000U, 512U};
    uint8_t *data[5] = {0};
    size_t lengths[5] = {0};
    Nexus_V1_SceneVdp1WordSurface *surface = NULL, *native = NULL, *controls = NULL;
    Nexus_V1_SceneVdp1RasterState state = {0};
    Nexus_V1_Vdp1YmirCaptureReceipt receipt;
    Nexus_V1_Vdp2SceneFrame *actual = NULL, *expected_frame = NULL;
    Nexus_V1_Vdp2SceneGameplayReceipt composition;
    Nexus_V1_Vdp2SceneInput display = {0};
    char path[2048], digest[65];
    unsigned count = 0;
    int ok = 0;
    if (!verify_load_control_pulse()) return 0;
    if (!root || !*root) return 1;
    for (unsigned i = 0; i < 5; ++i) {
        int n = snprintf(path, sizeof(path), "%s/%s", root, names[i]);
        if (n < 0 || (size_t)n >= sizeof(path) ||
            !read_file(path, &data[i], &lengths[i]) || lengths[i] != sizes[i] ||
            firestaff_x68k_media_receipt_sha256_hex(data[i], lengths[i], digest, sizeof(digest)) ||
            strcmp(digest, hashes[i])) goto done;
    }
    surface = calloc(1, sizeof(*surface));
    native = calloc(1, sizeof(*native));
    controls = calloc(1, sizeof(*controls));
    if (!surface || !native || !controls) goto done;
    state.state_verified = 1;
    state.single_density = 1;
    state.sys_clip_h = 319;
    state.sys_clip_v = 223;
    for (unsigned icon = 0; icon < 3; ++icon) {
        state.command_index = (uint16_t)(11U + icon);
        if (!nexus_v1_bkr_rasterize_load_icon(surface, menu, menu_size, icon,
                data[0] + addresses[icon], 32, data[0], lengths[0], &state, &receipt) ||
            !receipt.valid || receipt.pixels_written <= 0 ||
            !nexus_v1_bkr_rasterize_load_icon_source(native, menu, menu_size, icon,
                data[0] + addresses[icon], 32, &state, &receipt) ||
            memcmp(surface, native, sizeof(*surface))) goto done;
    }
    for (unsigned y = 0; y < NEXUS_FB_H; ++y) {
        for (unsigned x = 0; x < NEXUS_FB_W; ++x) {
            size_t pos = y * NEXUS_FB_W + x;
            size_t bus = (y * 512U + x) * 2U;
            uint16_t expected = (uint16_t)(((uint16_t)data[1][bus] << 8U) | data[1][bus + 1U]);
            /* The later command 14 draws a flat outline over the selected
             * icon. Its four edges are compared separately when bound. */
            if (((x == 287U || x == 313U) && y >= 171U && y <= 197U) ||
                ((y == 171U || y == 197U) && x >= 287U && x <= 313U)) continue;
            if (surface->command_owner[pos] < 11U || surface->command_owner[pos] > 13U) continue;
            if (surface->words[pos] != expected) {
                fprintf(stderr, "Load icon mismatch at %u,%u: %04x != %04x\n",
                    x, y, surface->words[pos], expected);
                goto done;
            }
            ++count;
        }
    }
    if (!count || !nexus_v1_bkr_draw_first_load_controls(controls, menu, menu_size)) goto done;
    for (unsigned y = 0; y < NEXUS_FB_H; ++y) {
        for (unsigned x = 0; x < NEXUS_FB_W; ++x) {
            size_t pos = y * NEXUS_FB_W + x;
            size_t bus = (y * 512U + x) * 2U;
            uint16_t captured = (uint16_t)(((uint16_t)data[1][bus] << 8U) | data[1][bus + 1U]);
            if (controls->words[pos] != captured) {
                fprintf(stderr, "Source controls mismatch at %u,%u: %04x != %04x\n",
                    x, y, controls->words[pos], captured);
                goto done;
            }
        }
    }
    *native = *controls;
    if (nexus_v1_bkr_draw_first_load_controls(controls, menu, menu_size - 1U) ||
        memcmp(controls, native, sizeof(*controls))) goto done;
    /* Retain the captured later commands and other sprites while replacing
     * only the independently verified icon pixels with source-rendered words. */
    for (unsigned y = 0; y < NEXUS_FB_H; ++y) {
        for (unsigned x = 0; x < NEXUS_FB_W; ++x) {
            size_t pos = y * NEXUS_FB_W + x;
            size_t bus = (y * 512U + x) * 2U;
            uint16_t captured = (uint16_t)(((uint16_t)data[1][bus] << 8U) | data[1][bus + 1U]);
            int border = ((x == 287U || x == 313U) && y >= 171U && y <= 197U) ||
                ((y == 171U || y == 197U) && x >= 287U && x <= 313U);
            native->words[pos] = captured;
            if (border || surface->command_owner[pos] < 11U || surface->command_owner[pos] > 13U)
                surface->words[pos] = captured;
        }
    }
    actual = malloc(sizeof(*actual));
    expected_frame = malloc(sizeof(*expected_frame));
    if (!actual || !expected_frame) goto done;
    display.display_state_verified = 1;
    display.vram = data[2]; display.vram_size = lengths[2];
    display.cram = data[3]; display.cram_size = lengths[3];
    display.registers = data[4]; display.registers_size = lengths[4];
    display.display = native;
    if (!nexus_v1_vdp2_scene_compose_gameplay(expected_frame, &display, &composition)) goto done;
    if (composition.nbg1_pixels || composition.nbg2_pixels) goto done;
    display.display = surface;
    if (!nexus_v1_vdp2_scene_compose_gameplay(actual, &display, &composition) ||
        memcmp(actual, expected_frame, sizeof(*actual))) goto done;
    {
        unsigned phase;
        unsigned selected_control = ((unsigned)data[3][0x18U] << 8U) | data[3][0x19U];
        uint16_t palette[256];
        unsigned selected = ((unsigned)data[3][0x106U] << 8U) | data[3][0x107U];
        for (phase = 0; phase < 32U; ++phase) {
            if (nexus_v1_saturn_bkr_load_nbg0_palette(menu, menu_size,
                    rhifix, rhifix_size, phase, palette, 256U) && palette[0x83] == selected) break;
        }
        if (phase == 32U || !nexus_v1_bkr_compose_first_load_scene(actual, &display, entry,
                menu, menu_size, rlowfix, rlowfix_size, rhifix, rhifix_size,
                phase, &composition) || memcmp(actual, expected_frame, sizeof(*actual))) goto done;
        if (!nexus_v1_bkr_compose_first_load_controls_scene(actual, &display, entry,
                menu, menu_size, rlowfix, rlowfix_size, rhifix, rhifix_size,
                phase, &composition) || memcmp(actual, expected_frame, sizeof(*actual))) goto done;
        if (!nexus_v1_bkr_render_first_load_scene(actual, entry, menu, menu_size,
                rlowfix, rlowfix_size, rhifix, rhifix_size, phase,
                (uint16_t)selected_control, &composition)) goto done;
        if (memcmp(actual, expected_frame, sizeof(*actual))) {
            for (unsigned i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) {
                if (actual->rgba[i] != expected_frame->rgba[i]) {
                    fprintf(stderr, "Native Load mismatch at %u,%u: %08x != %08x\n",
                        i % NEXUS_FB_W, i / NEXUS_FB_W, actual->rgba[i], expected_frame->rgba[i]);
                    break;
                }
            }
            goto done;
        }
        printf("PASS: source Load controls and NBG0 match frame 559 composition (palette phase %u)\n", phase);
    }
    {
        uint8_t pixels[256], saved[256];
        memset(pixels, 0x5a, sizeof(pixels));
        memcpy(saved, pixels, sizeof(saved));
        if (nexus_v1_bkr_load_icon_decode(menu, menu_size - 1U, 0, pixels, sizeof(pixels)) ||
            memcmp(pixels, saved, sizeof(pixels)) ||
            nexus_v1_bkr_load_icon_decode(menu, menu_size, 3, pixels, sizeof(pixels)) ||
            memcmp(pixels, saved, sizeof(pixels))) goto done;
    }
    state.command_index = 11;
    if (nexus_v1_bkr_rasterize_load_icon(surface, menu, menu_size, 1,
            data[0] + addresses[1], 32, data[0], lengths[0], &state, &receipt)) goto done;
    printf("PASS: %u source-bound Load icon pixels match retail VDP1 framebuffer\n", count);
    ok = 1;
done:
    for (unsigned i = 0; i < 5; ++i) free(data[i]);
    free(surface); free(native); free(controls); free(actual); free(expected_frame);
    return ok;
}

static int verify_load_scene(const Nexus_V1_SaturnBkrEntry *entry)
{
    const char *root = getenv("FIRESTAFF_NEXUS_LOAD_SCENE_CAPTURE");
    const char *paths[6] = {
        NULL, NULL, NULL, getenv("FIRESTAFF_NEXUS_MENU_BPK_FILE"),
        getenv("FIRESTAFF_NEXUS_RLOWFIX_FILE"), getenv("FIRESTAFF_NEXUS_RHIFIX_FILE")
    };
    const char *names[3] = {"vdp2-vram.bin", "vdp2-cram.bin", "vdp2-registers.bin"};
    const char *hashes[3] = {
        "1fee56a536e09babb178a12f3aa4709a668e7bbef09c06c2ed4ed934222720d2",
        "9df22fefcdfc4560ac2b537588e76c3f6a7ba1037a4879848773aeba76da3564",
        "a0d1c9644f59eddfaafb149bc46ce8a9b30860bdf3931163c360f8046475c7ec"
    };
    static const size_t sizes[3] = {0x80000U, 0x1000U, 512U};
    uint8_t *data[6] = {0};
    size_t lengths[6] = {0};
    Nexus_V1_SceneVdp1WordSurface *sprites = NULL;
    Nexus_V1_Vdp2SceneFrame *actual = NULL, *expected = NULL;
    Nexus_V1_Vdp2SceneGameplayReceipt receipt;
    Nexus_V1_Vdp2SceneInput display = {0};
    char path[2048], digest[65];
    int ok = 0;
    if (!root || !*root) return 1;
    for (unsigned i = 0; i < 6; ++i) {
        if (i < 3) {
            int n = snprintf(path, sizeof(path), "%s/%s", root, names[i]);
            if (n < 0 || (size_t)n >= sizeof(path)) goto done;
        } else {
            if (!paths[i] || strlen(paths[i]) >= sizeof(path)) goto done;
            strcpy(path, paths[i]);
        }
        if (!read_file(path, &data[i], &lengths[i])) goto done;
        if (i < 3 && (lengths[i] != sizes[i] ||
            firestaff_x68k_media_receipt_sha256_hex(data[i], lengths[i], digest, sizeof(digest)) ||
            strcmp(digest, hashes[i]))) goto done;
    }
    if (!verify_load_icons(data[3], lengths[3], entry, data[4], lengths[4],
            data[5], lengths[5])) goto done;
    sprites = calloc(1, sizeof(*sprites));
    actual = malloc(sizeof(*actual));
    expected = malloc(sizeof(*expected));
    if (!sprites || !actual || !expected) goto done;
    display.display = sprites;
    display.display_state_verified = 1;
    display.vram = data[0]; display.vram_size = lengths[0];
    display.cram = data[1]; display.cram_size = lengths[1];
    display.registers = data[2]; display.registers_size = lengths[2];
    if (!nexus_v1_vdp2_scene_compose_gameplay(expected, &display, &receipt) ||
        !nexus_v1_bkr_compose_first_load_scene(actual, &display, entry,
            data[3], lengths[3], data[4], lengths[4], data[5], lengths[5], 31, &receipt) ||
        memcmp(actual, expected, sizeof(*actual))) goto done;
    if (nexus_v1_bkr_compose_first_load_scene(actual, &display, entry,
            data[3], lengths[3], data[4], lengths[4], data[5], lengths[5], 32, &receipt) ||
        memcmp(actual, expected, sizeof(*actual))) goto done;
    {
        uint8_t registers[512];
        memcpy(registers, data[2], sizeof(registers));
        display.registers = registers;
        registers[0x71] ^= 1U;
        if (nexus_v1_bkr_compose_first_load_scene(actual, &display, entry,
                data[3], lengths[3], data[4], lengths[4], data[5], lengths[5], 31, &receipt) ||
            memcmp(actual, expected, sizeof(*actual))) goto done;
        registers[0x71] ^= 1U;
        registers[0x2d] ^= 1U;
        if (nexus_v1_bkr_compose_first_load_scene(actual, &display, entry,
                data[3], lengths[3], data[4], lengths[4], data[5], lengths[5], 31, &receipt) ||
            memcmp(actual, expected, sizeof(*actual))) goto done;
        display.registers = data[2];
    }
    display.display_state_verified = 0;
    if (nexus_v1_bkr_compose_first_load_scene(actual, &display, entry,
            data[3], lengths[3], data[4], lengths[4], data[5], lengths[5], 31, &receipt) ||
        memcmp(actual, expected, sizeof(*actual))) goto done;
    ok = 1;
done:
    for (unsigned i = 0; i < 6; ++i) free(data[i]);
    free(sprites); free(actual); free(expected);
    return ok;
}

static int verify_load_palette(const uint8_t *menu, size_t menu_size,
                               const uint8_t *plane, size_t plane_size)
{
    const char *path = getenv("FIRESTAFF_NEXUS_RHIFIX_FILE");
    const char *cram_path = getenv("FIRESTAFF_NEXUS_LOAD_CRAM_FILE");
    uint8_t *rhifix = NULL, *cram = NULL;
    size_t rhifix_size = 0, cram_size = 0, i;
    uint16_t words[256];
    int ok = 0;
    if (!path || !*path) return 1;
    if (!read_file(path, &rhifix, &rhifix_size)) goto done;
    for (i = 0; i < 32U; ++i) {
        if (!nexus_v1_saturn_bkr_load_nbg0_palette(menu, menu_size,
                rhifix, rhifix_size, (unsigned)i, words, 256U) ||
            words[0x83] != (uint16_t)((rhifix[0x1140U + i * 2U] << 8) |
                                      rhifix[0x1141U + i * 2U])) goto done;
    }
    if (cram_path && *cram_path) {
        if (!read_file(cram_path, &cram, &cram_size) || cram_size < 512U)
            goto done;
        /* Frame 659 follows the frame-655 PALT v0 index 31 write.
         * Compare every visible nonzero NBG0 index with the captured CRAM. */
        for (i = 0; i < plane_size; ++i) {
            unsigned index = plane[i];
            uint16_t expected = (uint16_t)((cram[index * 2U] << 8) |
                                            cram[index * 2U + 1U]);
            if (index && words[index] != expected) goto done;
        }
    }
    memset(words, 0x7f, sizeof(words));
    if (nexus_v1_saturn_bkr_load_nbg0_palette(menu, menu_size,
            rhifix, rhifix_size, 32U, words, 256U)) goto done;
    rhifix[0] ^= 1U;
    if (nexus_v1_saturn_bkr_load_nbg0_palette(menu, menu_size,
            rhifix, rhifix_size, 0U, words, 256U)) goto done;
    for (i = 0; i < 256U; ++i) if (words[i] != 0x7f7fU) goto done;
    ok = 1;
done:
    free(cram);
    free(rhifix);
    return ok;
}

static int verify_grid_scene(const Nexus_V1_SaturnBkrLoadGrid *grid,
    const Nexus_V1_SaturnBkrEntry *entry, const uint8_t *menu, size_t menu_size,
    const uint8_t *font, size_t font_size, const uint8_t *control, size_t control_size)
{
    const char *path = getenv("FIRESTAFF_NEXUS_RHIFIX_FILE");
    uint8_t *rhifix = NULL;
    size_t rhifix_size = 0;
    Nexus_V1_Vdp2SceneFrame *a = malloc(sizeof(*a)), *b = malloc(sizeof(*b));
    Nexus_V1_Vdp2SceneGameplayReceipt receipt;
    Nexus_V1_BkrLoadPresenter presenter, saved;
    Nexus_V1_LoadPaletteClock clock;
    Nexus_V1_LoadControlPalettePulse pulse = {0x801dU, 1};
    int ok = 0;
    if (!a || !b || !path || !read_file(path, &rhifix, &rhifix_size)) goto done;
    for (unsigned phase = 0; phase < 32; phase += 31) {
        if (!nexus_v1_bkr_render_first_load_scene(a, entry, menu, menu_size, font, font_size,
                rhifix, rhifix_size, phase, 0x801d, &receipt) ||
            !nexus_v1_bkr_render_load_grid_scene(b, grid, entry, 1, menu, menu_size,
                font, font_size, rhifix, rhifix_size, phase, 0x801d, &receipt) ||
            memcmp(a, b, sizeof(*a))) goto done;
    }
    if (!nexus_v1_saturn_bkr_load_palette_clock_after_write(&clock, 31) ||
        !nexus_v1_bkr_load_presenter_init(&presenter, control, control_size, &clock, &pulse) ||
        !nexus_v1_bkr_load_presenter_render(&presenter, b, entry, 1, menu, menu_size,
            font, font_size, rhifix, rhifix_size, &receipt) || memcmp(a, b, sizeof(*a))) goto done;
    saved = presenter;
    if (nexus_v1_bkr_load_presenter_step(&presenter, 4) ||
        memcmp(&presenter, &saved, sizeof(saved))) goto done;
    for (unsigned i = 0; i < 4; ++i)
        if (!nexus_v1_bkr_load_presenter_step(&presenter, NEXUS_BKR_CURSOR_DOWN)) goto done;
    if (presenter.palette.displayed_index != 0 || presenter.control_pulse.color != 0x801dU ||
        !nexus_v1_bkr_render_first_load_scene(a, entry, menu, menu_size, font, font_size,
            rhifix, rhifix_size, 0, 0x801d, &receipt) ||
        !nexus_v1_bkr_load_presenter_render(&presenter, b, entry, 1, menu, menu_size,
            font, font_size, rhifix, rhifix_size, &receipt) || memcmp(a, b, sizeof(*a))) goto done;
    if (nexus_v1_bkr_render_load_grid_scene(b, grid, entry, 0, menu, menu_size,
            font, font_size, rhifix, rhifix_size, 0, 0x801d, &receipt) ||
        memcmp(a, b, sizeof(*a))) goto done;
    ok = 1;
done:
    free(rhifix); free(a); free(b);
    return ok;
}

static int verify_load_grid(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *menu, size_t menu_size, const uint8_t *font, size_t font_size,
    const uint8_t *reference)
{
    const char *path = getenv("FIRESTAFF_NEXUS_LOAD_CONTROL_WRAM");
    static uint8_t plane[320 * 224];
    uint8_t *ram = NULL;
    size_t size = 0, offset;
    uint32_t pointer;
    Nexus_V1_SaturnBkrLoadGrid grid, invalid;
    Nexus_V1_SaturnBkrLoadCursor cursor, before;
    int ok = 0;
    if (!path || !*path) return 1;
    if (!read_file(path, &ram, &size) || size != 0x100000U) goto done;
    /* PTR_DAT_06032208 points to the active menu control. */
    pointer = ((uint32_t)ram[0x79e54] << 24) | ((uint32_t)ram[0x79e55] << 16) |
        ((uint32_t)ram[0x79e56] << 8) | ram[0x79e57];
    if (pointer < 0x06000000U || pointer > 0x060fffd4U) goto done;
    offset = pointer - 0x06000000U;
    if (!nexus_v1_saturn_bkr_decode_load_cursor(ram + offset, size - offset, &cursor) ||
        cursor.columns != 1 || cursor.rows != 1 || cursor.flags != 5) goto done;
    before = cursor;
    for (unsigned direction = 0; direction < 4; ++direction)
        if (!nexus_v1_saturn_bkr_move_load_cursor(&cursor, direction) ||
            memcmp(&cursor, &before, sizeof(cursor))) goto done;
    if (!nexus_v1_saturn_bkr_load_grid_from_cursor(ram + offset, size - offset,
            &cursor, &grid) || grid.selected_index != 0) goto done;
    if (nexus_v1_saturn_bkr_move_load_cursor(&cursor, 4) ||
        memcmp(&cursor, &before, sizeof(cursor))) goto done;
    /* Exercise the decompiled wrap and viewport branches as logical state. */
    cursor.columns = 3; cursor.rows = 4;
    cursor.visible_columns = cursor.visible_rows = 2; cursor.flags |= 2;
    if (nexus_v1_saturn_bkr_load_grid_from_cursor(ram + offset, size - offset,
            &cursor, &grid)) goto done;
    if (!nexus_v1_saturn_bkr_move_load_cursor(&cursor, NEXUS_BKR_CURSOR_LEFT) ||
        cursor.column != 2 || cursor.first_column != 1 ||
        !nexus_v1_saturn_bkr_move_load_cursor(&cursor, NEXUS_BKR_CURSOR_RIGHT) ||
        cursor.column != 0 || cursor.first_column != 0 ||
        !nexus_v1_saturn_bkr_move_load_cursor(&cursor, NEXUS_BKR_CURSOR_UP) ||
        cursor.row != 3 || cursor.first_row != 1 ||
        !nexus_v1_saturn_bkr_move_load_cursor(&cursor, NEXUS_BKR_CURSOR_DOWN) ||
        cursor.row != 0 || cursor.first_row != 0) goto done;
    if (!nexus_v1_saturn_bkr_decode_load_grid(ram + offset, size - offset, &grid) ||
        grid.columns != 1 || grid.rows != 1 || grid.selected_index != 0 ||
        grid.origin_x != 26 || grid.origin_y != 56 ||
        !nexus_v1_saturn_bkr_compose_load_grid_nbg0(&grid, entry, 1, menu, menu_size,
            font, font_size, plane, sizeof(plane)) || memcmp(plane, reference, sizeof(plane)) ||
        !verify_grid_scene(&grid, entry, menu, menu_size, font, font_size,
            ram + offset, size - offset)) goto done;
    invalid = grid; invalid.selected_index = 1;
    memset(plane, 0x7f, sizeof(plane));
    if (nexus_v1_saturn_bkr_compose_load_grid_nbg0(&invalid, entry, 1, menu, menu_size,
            font, font_size, plane, sizeof(plane))) goto done;
    for (size_t i = 0; i < sizeof(plane); ++i) if (plane[i] != 0x7f) goto done;
    if (nexus_v1_saturn_bkr_decode_load_grid(ram + offset, 0x2bU, &grid)) goto done;
    ok = 1;
done:
    free(ram);
    return ok;
}

static int verify_multicard_grid(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *menu, size_t menu_size, const uint8_t *font, size_t font_size)
{
    const char *path = getenv("FIRESTAFF_NEXUS_MULTICARD_WRAM");
    static uint8_t plane[320 * 224];
    uint8_t *ram = NULL;
    size_t size = 0, offset;
    uint32_t pointer;
    Nexus_V1_SaturnBkrLoadGrid grid;
    int ok = 0;
    if (!path || !*path) return 1;
    if (!read_file(path, &ram, &size) || size != 0x100000U) goto done;
    pointer = ((uint32_t)ram[0x79e54] << 24) | ((uint32_t)ram[0x79e55] << 16) |
        ((uint32_t)ram[0x79e56] << 8) | ram[0x79e57];
    if (pointer < 0x06000000U || pointer > 0x060fffd4U) goto done;
    offset = pointer - 0x06000000U;
    if (!nexus_v1_saturn_bkr_decode_load_grid(ram + offset, size - offset, &grid) ||
        grid.columns != 1 || grid.rows != 4 || grid.selected_index != 2 ||
        grid.origin_x != 186 || grid.origin_y != 47 ||
        grid.step_x != 108 || grid.step_y != 13) goto done;
    /* Geometry exercise with a single real label repeated. The captured
     * control establishes the rectangle independently of the cell contents. */
    {
        Nexus_V1_SaturnBkrEntry entries[4] = {*entry, *entry, *entry, *entry};
        if (!nexus_v1_saturn_bkr_compose_load_grid_nbg0(&grid, entries, 4,
                menu, menu_size, font, font_size, plane, sizeof(plane))) goto done;
    }
    for (unsigned y = 73; y < 86; ++y)
        for (unsigned x = 186; x < 294; ++x)
            if ((x == 186 || x == 293 || y == 73 || y == 85) &&
                plane[y * 320U + x] != 0x83U) goto done;
    ok = 1;
done:
    free(ram);
    return ok;
}

static int verify_multicard_glyphs(const uint8_t *font, size_t font_size)
{
    const char *path = getenv("FIRESTAFF_NEXUS_MULTICARD_VRAM");
    static uint8_t plane[320 * 224];
    uint8_t *vram = NULL;
    size_t size = 0;
    int ok = 0;
    if (!path || !*path) return 1;
    if (!read_file(path, &vram, &size) || size != 0x80000U) goto done;
    memset(plane, 0, sizeof(plane));
    if (!nexus_v1_saturn_bkr_render_cartridge_heading_nbg0(
            font, font_size, plane, sizeof(plane)) ||
        !nexus_v1_saturn_bkr_render_empty_slot_nbg0(
            186, 47, font, font_size, plane, sizeof(plane))) goto done;
    /* Compare foreground and transparency to the captured NBG0 bitmap.
     * Other palette indices belong to the underlying BPK panel. */
    for (unsigned y = 30; y < 59; ++y)
        for (unsigned x = 111; x < 210; ++x) {
            uint8_t expected, actual;
            if (!((y < 42 && x < 189) ||
                  (y >= 47 && x >= 186))) continue;
            expected = vram[y * 512U + x];
            if (expected > 3U) expected = 0;
            actual = plane[y * 320U + x];
            if (actual != expected) goto done;
        }
    memset(plane, 0x7f, sizeof(plane));
    if (nexus_v1_saturn_bkr_render_empty_slot_nbg0(
            300, 47, font, font_size, plane, sizeof(plane)) ||
        nexus_v1_saturn_bkr_render_cartridge_heading_nbg0(
            font, font_size - 1U, plane, sizeof(plane))) goto done;
    for (size_t i = 0; i < sizeof(plane); ++i) if (plane[i] != 0x7fU) goto done;
    ok = 1;
done:
    free(vram);
    return ok;
}

static int verify_cartridge_panels(const Nexus_V1_SaturnBkrEntry *internal,
    const uint8_t *menu, size_t menu_size, const uint8_t *font, size_t font_size)
{
    const char *card_path = getenv("FIRESTAFF_NEXUS_MULTICARD_BKR");
    const char *vram_path = getenv("FIRESTAFF_NEXUS_MULTICARD_VRAM");
    static uint8_t plane[320 * 224];
    Nexus_V1_SaturnBkrNexusFileReceipt receipt;
    Nexus_V1_SaturnBkrEntry entries[4];
    const Nexus_V1_SaturnBkrEntry *slots[4] = {NULL, NULL, NULL, NULL};
    uint8_t payload[20480], *vram = NULL;
    size_t size = 0, mismatches = 0;
    int ok = 0;
    if (!card_path || !*card_path || !vram_path || !*vram_path) return 1;
    for (unsigned slot = 2; slot <= 4; ++slot) {
        if (!nexus_v1_saturn_bkr_read_nexus_slot(card_path, slot, payload,
                sizeof(payload), &receipt)) goto done;
        entries[slot - 1U] = receipt.entry;
        slots[slot - 1U] = &entries[slot - 1U];
    }
    if (!read_file(vram_path, &vram, &size) || size != 0x80000U ||
        !nexus_v1_saturn_bkr_compose_cartridge_load_nbg0(internal, slots, 2,
            menu, menu_size, font, font_size, plane, sizeof(plane))) goto done;
    for (unsigned y = 0; y < 224; ++y)
        for (unsigned x = 0; x < 320; ++x)
            if (plane[y * 320U + x] != vram[y * 512U + x]) {
                if (mismatches < 12)
                    fprintf(stderr, "NBG0 mismatch (%u,%u): %u/%u\n", x, y,
                        plane[y * 320U + x], vram[y * 512U + x]);
                ++mismatches;
            }
    if (mismatches) {
        fprintf(stderr, "NBG0 mismatches: %zu\n", mismatches);
        goto done;
    }
    memset(plane, 0x7f, sizeof(plane));
    if (nexus_v1_saturn_bkr_compose_cartridge_load_nbg0(internal, slots, 4,
            menu, menu_size, font, font_size, plane, sizeof(plane))) goto done;
    for (size_t i = 0; i < sizeof(plane); ++i) if (plane[i] != 0x7fU) goto done;
    ok = 1;
done:
    free(vram);
    return ok;
}

static int verify_cartridge_controls(const uint8_t *menu, size_t menu_size)
{
    const char *path = getenv("FIRESTAFF_NEXUS_MULTICARD_VDP1_FBS");
    Nexus_V1_SceneVdp1WordSurface *surface = NULL;
    uint8_t *fb = NULL;
    size_t size = 0, mismatches = 0;
    int ok = 0;
    if (!path || !*path) return 1;
    if (!read_file(path, &fb, &size) || size != 0x80000U) goto done;
    surface = calloc(1U, sizeof(*surface));
    if (!surface || !nexus_v1_bkr_draw_cartridge_load_controls(surface, menu, menu_size))
        goto done;
    for (unsigned y = 0; y < NEXUS_FB_H; ++y)
        for (unsigned x = 0; x < NEXUS_FB_W; ++x) {
            size_t bus = (y * 512U + x) * 2U;
            uint16_t expected = (uint16_t)(((uint16_t)fb[bus] << 8U) | fb[bus + 1U]);
            if (surface->words[y * NEXUS_FB_W + x] != expected) {
                if (mismatches < 12)
                    fprintf(stderr, "Cartridge VDP1 mismatch at %u,%u: %04x/%04x owner=%u\n",
                        x, y, surface->words[y * NEXUS_FB_W + x], expected,
                        surface->command_owner[y * NEXUS_FB_W + x]);
                ++mismatches;
            }
        }
    if (mismatches) {
        fprintf(stderr, "Cartridge VDP1 mismatches: %zu\n", mismatches);
        goto done;
    }
    ok = 1;
done:
    free(surface);
    free(fb);
    return ok;
}

static int verify_cartridge_scene_at(const char *root, unsigned selected,
    const Nexus_V1_SaturnBkrEntry *internal, const uint8_t *menu, size_t menu_size,
    const uint8_t *font, size_t font_size)
{
    const char *card = getenv("FIRESTAFF_NEXUS_MULTICARD_BKR");
    const char *rhifix_path = getenv("FIRESTAFF_NEXUS_RHIFIX_FILE");
    const char *files[] = {"vdp1-fbs.bin", "vdp2-vram.bin", "vdp2-cram.bin", "vdp2-registers.bin"};
    const size_t sizes[] = {0x80000U, 0x80000U, 0x1000U, 512U};
    uint8_t *data[4] = {NULL}, *rhifix = NULL, payload[20480];
    size_t lengths[4] = {0}, rhifix_size = 0;
    Nexus_V1_SaturnBkrNexusFileReceipt file_receipt;
    Nexus_V1_BkrDevicePresenter presenter;
    Nexus_V1_LoadPaletteClock clock;
    Nexus_V1_LoadControlPalettePulse pulse;
    Nexus_V1_SaturnBkrEntry entries[4];
    const Nexus_V1_SaturnBkrEntry *slots[4] = {NULL, NULL, NULL, NULL};
    Nexus_V1_SceneVdp1WordSurface *surface = NULL;
    Nexus_V1_Vdp2SceneFrame *actual = NULL, *expected = NULL;
    Nexus_V1_Vdp2SceneInput display = {0};
    Nexus_V1_Vdp2SceneGameplayReceipt receipt;
    uint16_t palette[256], color, animated;
    unsigned phase;
    char path[2048];
    int ok = 0;
    if (!root || !*root) return 1;
    if (!card || !rhifix_path || !read_file(rhifix_path, &rhifix, &rhifix_size)) goto done;
    for (unsigned i = 0; i < 4U; ++i) {
        int n = snprintf(path, sizeof(path), "%s/%s", root, files[i]);
        if (n < 0 || (size_t)n >= sizeof(path) ||
            !read_file(path, &data[i], &lengths[i]) || lengths[i] != sizes[i]) goto done;
    }
    for (unsigned slot = 2; slot <= 4; ++slot) {
        if (!nexus_v1_saturn_bkr_read_nexus_slot(card, slot, payload,
                sizeof(payload), &file_receipt)) goto done;
        entries[slot - 1U] = file_receipt.entry;
        slots[slot - 1U] = &entries[slot - 1U];
    }
    color = (uint16_t)(((uint16_t)data[2][0x18] << 8U) | data[2][0x19]);
    animated = (uint16_t)(((uint16_t)data[2][0x106] << 8U) | data[2][0x107]);
    for (phase = 0; phase < 32U; ++phase)
        if (nexus_v1_saturn_bkr_load_nbg0_palette(menu, menu_size, rhifix,
                rhifix_size, phase, palette, 256U) && palette[0x83] == animated) break;
    if (phase == 32U) goto done;
    surface = calloc(1U, sizeof(*surface));
    actual = malloc(sizeof(*actual));
    expected = malloc(sizeof(*expected));
    if (!surface || !actual || !expected) goto done;
    for (unsigned y = 0; y < NEXUS_FB_H; ++y)
        for (unsigned x = 0; x < NEXUS_FB_W; ++x) {
            size_t bus = (y * 512U + x) * 2U;
            surface->words[y * NEXUS_FB_W + x] =
                (uint16_t)(((uint16_t)data[0][bus] << 8U) | data[0][bus + 1U]);
        }
    display.display = surface;
    display.display_state_verified = 1;
    display.vram = data[1]; display.vram_size = lengths[1];
    display.cram = data[2]; display.cram_size = lengths[2];
    display.registers = data[3]; display.registers_size = lengths[3];
    if (!nexus_v1_vdp2_scene_compose_gameplay(expected, &display, &receipt)) goto done;
    pulse.color = color;
    pulse.ascending = (color & 31U) != 31U;
    if (!nexus_v1_saturn_bkr_load_palette_clock_after_write(&clock, phase) ||
        !nexus_v1_bkr_device_presenter_init(&presenter, internal, slots,
            selected >= 5U ? selected - 5U :
            selected == 4U ? NEXUS_BKR_DEVICE_INTERNAL : NEXUS_BKR_DEVICE_CARTRIDGE,
            selected < 4U ? selected : 2U, &clock, &pulse)) goto done;
    {
        Nexus_V1_BkrDevicePresenter stepped = presenter, before = presenter;
        if (nexus_v1_bkr_device_presenter_step(&stepped, 99) != NEXUS_BKR_LOAD_INVALID ||
            memcmp(&stepped, &before, sizeof(stepped)) ||
            nexus_v1_bkr_device_presenter_step(&stepped, -1) != NEXUS_BKR_LOAD_UNCHANGED ||
            stepped.control_pulse.color == before.control_pulse.color ||
            stepped.navigation.device != before.navigation.device) goto done;
        if (nexus_v1_bkr_device_presenter_pointer(&stepped, 300, 184, 1) != NEXUS_BKR_LOAD_REDRAW ||
            stepped.navigation.phase != NEXUS_BKR_LOAD_SLOT ||
            stepped.navigation.device != NEXUS_BKR_DEVICE_CARTRIDGE ||
            nexus_v1_bkr_device_presenter_pointer(&stepped, 200, 80, 1) != NEXUS_BKR_LOAD_REQUEST ||
            stepped.navigation.cartridge_row != 2U ||
            nexus_v1_bkr_device_presenter_pointer(&stepped, 200, 48, 1) != NEXUS_BKR_LOAD_REDRAW ||
            nexus_v1_bkr_device_presenter_pointer(&stepped, 200, 48, 1) != NEXUS_BKR_LOAD_UNCHANGED ||
            nexus_v1_bkr_device_presenter_pointer(&stepped, 20, 20, 1) != NEXUS_BKR_LOAD_UNCHANGED ||
            nexus_v1_bkr_device_presenter_pointer(&stepped, 80, 60, 1) != NEXUS_BKR_LOAD_REQUEST ||
            stepped.navigation.device != NEXUS_BKR_DEVICE_INTERNAL ||
            nexus_v1_bkr_device_presenter_pointer(&stepped, 80, 60, 2) != NEXUS_BKR_LOAD_INVALID)
            goto done;
    }
    if (selected < 5U) presenter.navigation.phase = NEXUS_BKR_LOAD_SLOT;
    {
        const Nexus_V1_SaturnBkrEntry *missing[4] = {NULL, NULL, NULL, NULL};
        if (nexus_v1_bkr_device_presenter_render(&presenter, actual, internal, missing,
                menu, menu_size, font, font_size, rhifix, rhifix_size, &receipt)) goto done;
    }
    if (!nexus_v1_bkr_device_presenter_render(&presenter, actual, internal, slots,
            menu, menu_size, font, font_size, rhifix, rhifix_size, &receipt)) goto done;
    if (memcmp(actual, expected, sizeof(*actual))) {
        size_t differences = 0;
        for (unsigned y = 0; y < NEXUS_FB_H; ++y)
            for (unsigned x = 0; x < NEXUS_FB_W; ++x) {
                size_t pos = y * NEXUS_FB_W + x;
                if (actual->rgba[pos] != expected->rgba[pos]) {
                    if (differences < 8)
                        fprintf(stderr, "Load scene %u mismatch (%u,%u): %08x/%08x\n",
                            selected, x, y, actual->rgba[pos], expected->rgba[pos]);
                    ++differences;
                }
            }
        fprintf(stderr, "Load scene %u differences: %zu\n", selected, differences);
        goto done;
    }
    {
        uint8_t rgb[256][3], *indices = malloc(NEXUS_FB_W * NEXUS_FB_H);
        unsigned count = 0;
        if (!indices || !nexus_v1_vdp2_scene_indexed(actual, indices,
                NEXUS_FB_W * NEXUS_FB_H, rgb, &count)) {
            free(indices);
            goto done;
        }
        for (size_t i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) {
            const uint8_t *c = rgb[indices[i]];
            uint32_t value = UINT32_C(0xff000000) | ((uint32_t)c[0] << 16U) |
                ((uint32_t)c[1] << 8U) | c[2];
            if (indices[i] >= count || value != actual->rgba[i]) {
                free(indices);
                goto done;
            }
        }
        {
            uint32_t saved = actual->rgba[0];
            unsigned saved_count = count;
            uint8_t first = indices[0];
            actual->rgba[0] &= UINT32_C(0x00ffffff);
            if (nexus_v1_vdp2_scene_indexed(actual, indices, NEXUS_FB_W * NEXUS_FB_H,
                    rgb, &count) || indices[0] != first || count != saved_count) {
                free(indices);
                goto done;
            }
            actual->rgba[0] = saved;
        }
        free(indices);
    }
    ok = 1;
done:
    for (unsigned i = 0; i < 4U; ++i) free(data[i]);
    free(rhifix); free(surface); free(actual); free(expected);
    return ok;
}

static int verify_cartridge_scene(const Nexus_V1_SaturnBkrEntry *internal,
    const uint8_t *menu, size_t menu_size, const uint8_t *font, size_t font_size)
{
    const char *roots[9] = {getenv("FIRESTAFF_NEXUS_MULTICARD_DISPLAY"),
                            getenv("FIRESTAFF_NEXUS_MULTICARD_ROW0_DISPLAY"),
                            getenv("FIRESTAFF_NEXUS_MULTICARD_ROW1_DISPLAY"),
                            getenv("FIRESTAFF_NEXUS_MULTICARD_ROW3_DISPLAY"),
                            getenv("FIRESTAFF_NEXUS_INTERNAL_DISPLAY"),
                            getenv("FIRESTAFF_NEXUS_DEVICE_INTERNAL_DISPLAY"),
                            getenv("FIRESTAFF_NEXUS_DEVICE_CARTRIDGE_DISPLAY"),
                            getenv("FIRESTAFF_NEXUS_DEVICE_CANCEL_DISPLAY"),
                            getenv("FIRESTAFF_NEXUS_DEVICE_NEUTRAL_DISPLAY")};
    const unsigned selected[9] = {2U, 0U, 1U, 3U, 4U, 5U, 6U, 7U, 8U};
    for (unsigned i = 0; i < 9U; ++i)
        if (roots[i] && *roots[i] &&
            !verify_cartridge_scene_at(roots[i], selected[i], internal,
                menu, menu_size, font, font_size)) return 0;
    return 1;
}

static int verify_label_raster(const Nexus_V1_SaturnBkrEntry *entry)
{
    const char *path = getenv("FIRESTAFF_NEXUS_RLOWFIX_FILE");
    uint8_t *font = NULL, plane[320 * 224];
    size_t size = 0, i, written = 0;
    uint64_t hash = UINT64_C(14695981039346656037);
    int ok;
    if (!path || !*path) return 1;
    if (!read_file(path, &font, &size)) return 0;
    memset(plane, 0, sizeof(plane));
    ok = nexus_v1_saturn_bkr_render_slot_label_nbg0(
        entry, font, size, plane, sizeof(plane));
    {
        static uint8_t moved[320 * 224];
        /* The first-slot trace is the reference for the glyph raster.
         * Translation checks the placement API without assuming other
         * retail slot origins. */
        memset(moved, 0, sizeof(moved));
        if (!nexus_v1_saturn_bkr_render_slot_label_at_nbg0(
                entry, 40U, 80U, font, size, moved, sizeof(moved))) ok = 0;
        for (size_t y = 0; y < 224U; ++y)
            for (size_t x = 0; x < 320U; ++x) {
                uint8_t expected = 0;
                if (y >= 80U && y < 92U && x >= 40U && x < 232U)
                    expected = plane[(y - 80U + 56U) * 320U + x - 40U + 26U];
                if (moved[y * 320U + x] != expected) ok = 0;
            }
        memset(moved, 0x7f, sizeof(moved));
        if (nexus_v1_saturn_bkr_render_slot_label_at_nbg0(
                entry, 0xffffffffU, 0U, font, size, moved, sizeof(moved)) ||
            nexus_v1_saturn_bkr_render_slot_label_at_nbg0(
                entry, 0U, 213U, font, size, moved, sizeof(moved)) ||
            nexus_v1_saturn_bkr_render_slot_border_at_nbg0(
                213U, 0U, 0x83U, moved, sizeof(moved)) ||
            nexus_v1_saturn_bkr_render_slot_border_at_nbg0(
                0U, 211U, 0x83U, moved, sizeof(moved))) ok = 0;
        for (size_t j = 0; j < sizeof(moved); ++j) if (moved[j] != 0x7fU) ok = 0;
        memset(moved, 0, sizeof(moved));
        if (!nexus_v1_saturn_bkr_render_slot_border_at_nbg0(
                40U, 80U, 0x83U, moved, sizeof(moved))) ok = 0;
        for (size_t y = 0; y < 224U; ++y)
            for (size_t x = 0; x < 320U; ++x) {
                int edge = x >= 40U && x < 148U && y >= 80U && y < 94U &&
                    (x == 40U || x == 147U || y == 80U || y == 93U);
                if (moved[y * 320U + x] != (edge ? 0x83U : 0U)) ok = 0;
            }
    }
    for (i = 0; i < sizeof(plane); ++i) {
        hash ^= plane[i];
        hash *= UINT64_C(1099511628211);
        if (plane[i]) ++written;
    }
    /* Full frame-6 SH-2 writer trace, with unwritten pixels zeroed. */
    ok = ok && hash == UINT64_C(0xd252a38578cbc094) && written == 397U;
    {
        const char *menu_path = getenv("FIRESTAFF_NEXUS_MENU_BPK_FILE");
        if (menu_path && *menu_path) {
            uint8_t *menu = NULL;
            size_t menu_size = 0;
            memset(plane, 0, sizeof(plane));
            if (!read_file(menu_path, &menu, &menu_size) ||
                !nexus_v1_saturn_bkr_compose_first_load_slot_nbg0(
                    entry, menu, menu_size, font, size,
                    plane, sizeof(plane))) ok = 0;
            if (menu && menu_size) {
                menu[0] ^= 1U;
                memset(plane, 0x7f, sizeof(plane));
                if (nexus_v1_saturn_bkr_compose_first_load_slot_nbg0(
                        entry, menu, menu_size, font, size,
                        plane, sizeof(plane))) ok = 0;
                for (i = 0; i < sizeof(plane); ++i) if (plane[i] != 0x7f) ok = 0;
                menu[0] ^= 1U;
                if (!nexus_v1_saturn_bkr_compose_first_load_slot_nbg0(
                        entry, menu, menu_size, font, size,
                        plane, sizeof(plane))) ok = 0;
                if (menu && !verify_load_grid(entry, menu, menu_size, font, size, plane)) ok = 0;
                if (menu && !verify_multicard_grid(entry, menu, menu_size, font, size)) ok = 0;
                if (!verify_multicard_glyphs(font, size)) ok = 0;
                if (!verify_cartridge_panels(entry, menu, menu_size, font, size)) ok = 0;
                if (!verify_cartridge_controls(menu, menu_size)) ok = 0;
                if (!verify_cartridge_scene(entry, menu, menu_size, font, size)) ok = 0;
            }
            if (menu && !verify_load_palette(menu, menu_size, plane, sizeof(plane)))
                ok = 0;
            free(menu);
            written = 0;
            for (i = 0; i < sizeof(plane); ++i) if (plane[i]) ++written;
            if (written != 43889U) ok = 0;
            hash = UINT64_C(14695981039346656037);
            for (i = 0; i < sizeof(plane); ++i) {
                hash ^= plane[i];
                hash *= UINT64_C(1099511628211);
            }
            if (hash != UINT64_C(0xd61d8951306cde9b)) ok = 0;
        }
    }
    {
        const char *capture_path = getenv("FIRESTAFF_NEXUS_LOAD_VRAM_FILE");
        if (capture_path && *capture_path) {
            uint8_t row[512];
            FILE *capture = fopen(capture_path, "rb");
            size_t y, x;
            if (!capture) ok = 0;
            else {
                for (y = 0; y < 224U; ++y) {
                    if (fread(row, 1, sizeof(row), capture) != sizeof(row)) {
                        ok = 0;
                        break;
                    }
                    for (x = 0; x < 320U; ++x)
                        if ((getenv("FIRESTAFF_NEXUS_MENU_BPK_FILE") ||
                             plane[y * 320U + x]) &&
                            plane[y * 320U + x] != row[x]) ok = 0;
                }
                fclose(capture);
            }
        }
    }
    memset(plane, 0x7f, sizeof(plane));
    if (size) font[0] ^= 1U;
    if (nexus_v1_saturn_bkr_render_slot_label_nbg0(
            entry, font, size, plane, sizeof(plane))) ok = 0;
    for (i = 0; i < sizeof(plane); ++i) if (plane[i] != 0x7f) ok = 0;
    free(font);
    return ok;
}

static int verify_load_palette_clock(void)
{
    Nexus_V1_LoadPaletteClock clock;
    unsigned index, tick;
    if (!nexus_v1_saturn_bkr_load_palette_clock_after_write(&clock, 23U)) return 0;
    /* The captured writes at frames 623..655 advance 23..31 in steps of four. */
    for (index = 24U; index <= 32U; ++index) {
        for (tick = 0; tick < 3U; ++tick)
            if (nexus_v1_saturn_bkr_load_palette_clock_step(&clock) != 0 ||
                clock.displayed_index != ((index - 1U) & 31U)) return 0;
        if (nexus_v1_saturn_bkr_load_palette_clock_step(&clock) != 1 ||
            clock.displayed_index != (index & 31U)) return 0;
    }
    clock.calls_until_write = 4U;
    return nexus_v1_saturn_bkr_load_palette_clock_step(&clock) == -1 &&
        !nexus_v1_saturn_bkr_load_palette_clock_after_write(&clock, 32U);
}

static int verify_extra_save(const char *variable, const char *image_hash,
    const char *payload_hash, unsigned leader, unsigned x)
{
    const char *path = getenv(variable);
    uint8_t *image = NULL, payload[20480];
    size_t size = 0;
    char digest[65];
    Nexus_V1_SaturnBkrNexusFileReceipt receipt;
    int ok = 0;
    if (!path || !*path) return 1;
    if (!read_file(path, &image, &size) || size != 32768U ||
        firestaff_x68k_media_receipt_sha256_hex(image, size, digest, sizeof(digest)) ||
        strcmp(digest, image_hash)) goto done;
    if (!nexus_v1_saturn_bkr_read_nexus_slot(path, 1, payload, sizeof(payload), &receipt)) goto done;
    if (firestaff_x68k_media_receipt_sha256_hex(payload, sizeof(payload), digest, sizeof(digest))) goto done;
    if (!receipt.valid || receipt.nexus_payload.champion_count != 2U ||
        receipt.nexus_payload.party_leader_index != leader ||
        !receipt.nexus_payload.loader_tuple.valid ||
        receipt.nexus_payload.loader_tuple.level != 1U ||
        receipt.nexus_payload.loader_tuple.heading != 0x4000U ||
        receipt.nexus_payload.loader_tuple.x != x ||
        receipt.nexus_payload.loader_tuple.y != 26U ||
        strcmp(digest, payload_hash)) goto done;
    ok = 1;
    printf("PASS: Ymir-written two-champion save (%s)\n", variable);
done:
    free(image);
    return ok;
}

static int verify_selected_internal(const char *path)
{
    Nexus_V1_SaturnBkrEntry entries[4];
    const Nexus_V1_SaturnBkrEntry *cards[4] = {NULL, NULL, NULL, NULL};
    Nexus_V1_SaturnBkrNexusFileReceipt direct, selected, before;
    Nexus_V1_BkrDevicePresenter presenter;
    Nexus_V1_LoadPaletteClock clock;
    Nexus_V1_LoadControlPalettePulse pulse = {0x8001U, 1};
    uint8_t expected[NEXUS_V1_SATURN_BKR_NEXUS_PAYLOAD_BYTES], actual[sizeof(expected)];
    unsigned mask;
    if (!nexus_v1_saturn_bkr_read_nexus_directory(path, entries, &mask) || mask != 1U ||
        !nexus_v1_saturn_bkr_read_nexus_slot(path, 1U, expected, sizeof(expected), &direct) ||
        !nexus_v1_saturn_bkr_load_palette_clock_after_write(&clock, 0U) ||
        !nexus_v1_bkr_device_presenter_init(&presenter, &entries[0], cards,
            NEXUS_BKR_DEVICE_INTERNAL, 0U, &clock, &pulse) ||
        nexus_v1_bkr_device_presenter_step(&presenter, NEXUS_BKR_LOAD_ACCEPT) !=
            NEXUS_BKR_LOAD_REDRAW ||
        !nexus_v1_bkr_device_presenter_read_selected(&presenter, &entries[0], cards,
            path, NULL, actual, sizeof(actual), &selected) ||
        memcmp(actual, expected, sizeof(actual)) ||
        selected.nexus_payload.champion_count != direct.nexus_payload.champion_count)
        return 0;
    before = selected;
    memset(actual, 0xa5, sizeof(actual));
    ++entries[0].timestamp_minutes;
    if (nexus_v1_bkr_device_presenter_read_selected(&presenter, &entries[0], cards,
            path, NULL, actual, sizeof(actual), &selected) ||
        memcmp(&selected, &before, sizeof(selected)) || actual[0] != 0xa5U)
        return 0;
    return 1;
}

static int verify_multicard_slots(void)
{
    const char *path = getenv("FIRESTAFF_NEXUS_MULTICARD_BKR");
    static const unsigned expected_corpus[3] = {1U, 2U, 3U};
    uint8_t payload[20480];
    Nexus_V1_SaturnBkrNexusFileReceipt receipt;
    char digest[65];
    Nexus_V1_SaturnBkrEntry slots[4];
    unsigned mask = 0U;
    if (!path || !*path) return 1;
    if (!nexus_v1_saturn_bkr_read_nexus_directory(path, slots, &mask) ||
        mask != 14U || slots[0].name[0] != '\0') return 0;
    for (unsigned i = 1U; i < 4U; ++i)
        if (slots[i].name[10] != (char)('1' + i)) return 0;
    if (nexus_v1_saturn_bkr_read_nexus_directory(NULL, slots, &mask) ||
        mask || slots[1].name[0]) return 0;
    /* The isolated Ymir cart contains unmodified retail payloads under
     * the directory names enumerated by FUN_06021cfc. */
    for (unsigned slot = 2; slot <= 4; ++slot) {
        const CorpusFile *item = &corpus[expected_corpus[slot - 2U]];
        if (!nexus_v1_saturn_bkr_read_nexus_slot(path, slot, payload,
                sizeof(payload), &receipt) || !receipt.valid ||
            receipt.nexus_payload.champion_count != item->champion_count ||
            receipt.nexus_payload.party_leader_index != item->party_leader_index ||
            firestaff_x68k_media_receipt_sha256_hex(payload, sizeof(payload),
                digest, sizeof(digest)) || strcmp(digest, item->payload_sha256))
            return 0;
    }
    if (nexus_v1_saturn_bkr_read_nexus_slot(path, 1, payload, sizeof(payload), &receipt) ||
        nexus_v1_saturn_bkr_read_nexus_slot(path, 0, payload, sizeof(payload), &receipt) ||
        nexus_v1_saturn_bkr_read_nexus_slot(path, 5, payload, sizeof(payload), &receipt) ||
        receipt.valid) return 0;
    {
        Nexus_V1_BkrDevicePresenter presenter;
        Nexus_V1_LoadPaletteClock clock;
        Nexus_V1_LoadControlPalettePulse pulse = {0x8001U, 1};
        Nexus_V1_SaturnBkrNexusFileReceipt selected, direct, untouched;
        const Nexus_V1_SaturnBkrEntry *cards[4] = {NULL, NULL, NULL, NULL};
        uint8_t expected[NEXUS_V1_SATURN_BKR_NEXUS_PAYLOAD_BYTES];
        unsigned slot;
        if (!nexus_v1_saturn_bkr_read_nexus_directory(path, slots, &mask)) return 0;
        for (slot = 1; slot < 4; ++slot) cards[slot] = &slots[slot];
        if (!nexus_v1_saturn_bkr_load_palette_clock_after_write(&clock, 0U) ||
            !nexus_v1_bkr_device_presenter_init(&presenter, NULL, cards,
                NEXUS_BKR_DEVICE_CARTRIDGE, 1U, &clock, &pulse)) return 0;
        memset(&selected, 0xa5, sizeof(selected));
        untouched = selected;
        memset(payload, 0xa5, sizeof(payload));
        if (nexus_v1_bkr_device_presenter_read_selected(&presenter, NULL, cards, NULL,
                path, payload, sizeof(payload), &selected) ||
            memcmp(&selected, &untouched, sizeof(selected)) || payload[0] != 0xa5U ||
            nexus_v1_bkr_device_presenter_step(&presenter, NEXUS_BKR_LOAD_ACCEPT) !=
                NEXUS_BKR_LOAD_REDRAW) return 0;
        for (slot = 2; slot <= 4; ++slot) {
            if (!nexus_v1_saturn_bkr_read_nexus_slot(path, slot, expected, sizeof(expected), &direct) ||
                !nexus_v1_bkr_device_presenter_read_selected(&presenter, NULL, cards, NULL,
                    path, payload, sizeof(payload), &selected) ||
                memcmp(payload, expected, sizeof(expected)) ||
                memcmp(selected.entry.name, direct.entry.name, sizeof(direct.entry.name)) ||
                selected.nexus_payload.champion_count != direct.nexus_payload.champion_count)
                return 0;
            if (slot < 4 && nexus_v1_bkr_device_presenter_step(&presenter, NEXUS_BKR_CURSOR_DOWN) !=
                    NEXUS_BKR_LOAD_REDRAW) return 0;
        }
        selected = untouched;
        memset(payload, 0xa5, sizeof(payload));
        ++slots[3].timestamp_minutes;
        if (nexus_v1_bkr_device_presenter_read_selected(&presenter, NULL, cards, NULL,
                path, payload, sizeof(payload), &selected) ||
            memcmp(&selected, &untouched, sizeof(selected)) || payload[0] != 0xa5U ||
            nexus_v1_bkr_device_presenter_read_selected(&presenter, NULL, cards, NULL,
                path, payload, sizeof(payload) - 1U, &selected)) return 0;
    }
    return 1;
}

int main(void)
{
    if (!verify_load_navigation()) {
        fprintf(stderr, "FAIL: Nexus Load navigation\n");
        return 1;
    }
    if (!verify_load_palette_clock()) return 1;
    const char *root = getenv("FIRESTAFF_NEXUS_DATA_DIR");
    uint8_t *payloads[sizeof(corpus) / sizeof(corpus[0])] = {0};
    size_t payload_sizes[sizeof(corpus) / sizeof(corpus[0])] = {0};
    size_t file_index;
    int failed = 0;
    if (!root || !root[0]) {
        puts("SKIP: FIRESTAFF_NEXUS_DATA_DIR is not mounted");
        return 77;
    }

    for (file_index = 0U;
         file_index < sizeof(corpus) / sizeof(corpus[0]); ++file_index) {
        char path[1024];
        FILE *file;
        int path_length = snprintf(path, sizeof(path), "%s/%s", root,
                                   corpus[file_index].filename);
        if (path_length < 0 || (size_t)path_length >= sizeof(path) ||
            !(file = fopen(path, "rb"))) {
            printf("SKIP: authentic BKR corpus is incomplete: %s\n",
                   corpus[file_index].filename);
            return 77;
        }
        fclose(file);
        if (!verify_selected_internal(path)) {
            fprintf(stderr, "FAIL: selected internal Nexus slot: %s\n", path);
            return 1;
        }
    }

    for (file_index = 0U;
         file_index < sizeof(corpus) / sizeof(corpus[0]); ++file_index) {
        char path[1024];
        FILE *file;
        int path_length = snprintf(path, sizeof(path), "%s/%s", root,
                                   corpus[file_index].filename);
        if (path_length < 0 || (size_t)path_length >= sizeof(path) ||
            !(file = fopen(path, "rb"))) {
            printf("SKIP: authentic BKR corpus is incomplete: %s\n",
                   corpus[file_index].filename);
            return 77;
        }
        fclose(file);
    }

    for (file_index = 0U;
         file_index < sizeof(corpus) / sizeof(corpus[0]); ++file_index) {
        char path[1024];
        char digest[65];
        char payload_digest[65];
        uint8_t *image = NULL;
        uint8_t *payload = NULL;
        size_t image_size = 0U;
        Nexus_V1_SaturnBkrEntry entries[NEXUS_V1_SATURN_BKR_MAX_ENTRIES];
        Nexus_V1_SaturnBkrReceipt receipt;
        Nexus_V1_SaturnBkrNexusPayloadReceipt payload_receipt;
        Nexus_V1_SaturnBkrNexusFileReceipt file_receipt;
        int image_hash_valid;
        int parse_valid;
        int file_probe_valid;
        int payload_hash_valid = 0;
        int malformed_payloads_rejected = 0;
        int path_length = snprintf(path, sizeof(path), "%s/%s", root,
                                   corpus[file_index].filename);
        if (path_length < 0 || (size_t)path_length >= sizeof(path) ||
            !read_file(path, &image, &image_size)) {
            fprintf(stderr, "FAIL: authentic BKR is unavailable: %s\n",
                    corpus[file_index].filename);
            failed = 1;
            continue;
        }
        payload = (uint8_t *)calloc(image_size, 1U);
        memset(entries, 0, sizeof(entries));
        memset(&receipt, 0, sizeof(receipt));
        memset(&payload_receipt, 0, sizeof(payload_receipt));
        memset(&file_receipt, 0, sizeof(file_receipt));
        file_probe_valid = nexus_v1_saturn_bkr_probe_nexus_file(
            path, &file_receipt);
        image_hash_valid = payload &&
            firestaff_x68k_media_receipt_sha256_hex(
                image, image_size, digest, sizeof(digest)) == 0 &&
            strcmp(digest, corpus[file_index].sha256) == 0;
        parse_valid = payload && nexus_v1_saturn_bkr_parse(
            image, image_size, entries, NEXUS_V1_SATURN_BKR_MAX_ENTRIES,
            payload, image_size, &receipt);
        if (parse_valid && receipt.entry_count == 1U) {
            if (file_index == 0 && !verify_load_scene(&entries[0])) {
                fprintf(stderr, "FAIL: retail Load scene composition\n");
                failed = 1;
            }
            /* Frame 6 retail writes from FUN_06039ab8, including terminator. */
            static const uint8_t captured_glyphs[] = {
                0xe0, 0x01, 0x06, 0x07, 0xe0, 0x34, 0xe0, 0x34,
                0x06, 0xe0, 0xf3, 0x06, 0x0c, 0xe0, 0x34,
                0xe0, 0x0d, 0xe0, 0x0e, 0xe0, 0x11, 0xe0, 0x0c,
                0xe0, 0x00, 0xe0, 0x0b, 0x00
            };
            uint8_t glyphs[64];
            size_t glyph_count;
            char label[32], rejected[32];
            Nexus_V1_SaturnBkrEntry invalid = entries[0];
            memset(label, 0, sizeof(label));
            memset(rejected, 0x5a, sizeof(rejected));
            memset(glyphs, 0x5a, sizeof(glyphs));
            glyph_count = nexus_v1_saturn_bkr_encode_slot_label(
                &entries[0], glyphs, sizeof(glyphs));
            if (glyph_count != sizeof(captured_glyphs) ||
                memcmp(glyphs, captured_glyphs, sizeof(captured_glyphs)) != 0 ||
                nexus_v1_saturn_bkr_encode_slot_label(&entries[0], glyphs, 1U) ||
                memcmp(glyphs, captured_glyphs, sizeof(captured_glyphs)) != 0) {
                fprintf(stderr, "FAIL: retail Load-panel glyph encoding\n");
                failed = 1;
            }
            if (!verify_label_raster(&entries[0])) {
                fprintf(stderr, "FAIL: retail Load-panel font raster\n");
                failed = 1;
            }
            invalid.comment[9] = '?';
            if (!nexus_v1_saturn_bkr_format_slot_label(&entries[0], label,
                                                        sizeof(label)) ||
                strcmp(label, "B01  0:06 NORMAL") != 0 ||
                nexus_v1_saturn_bkr_format_slot_label(&entries[0], rejected, 4U) ||
                nexus_v1_saturn_bkr_format_slot_label(&invalid, rejected,
                                                       sizeof(rejected)) ||
                rejected[0] != 0x5a) {
                fprintf(stderr, "FAIL: retail Load-panel label\n");
                failed = 1;
            }
        }
        if (parse_valid && receipt.entry_count == 1U &&
            entries[0].payload_offset + entries[0].payload_bytes <= image_size) {
            payload_hash_valid =
                firestaff_x68k_media_receipt_sha256_hex(
                    payload + entries[0].payload_offset,
                    entries[0].payload_bytes, payload_digest,
                    sizeof(payload_digest)) == 0 &&
                strcmp(payload_digest, corpus[file_index].payload_sha256) == 0;
        }
        if (parse_valid && receipt.entry_count == 1U &&
            entries[0].payload_offset + entries[0].payload_bytes <= image_size) {
            (void)nexus_v1_saturn_bkr_nexus_payload_probe(
                &entries[0], payload + entries[0].payload_offset,
                entries[0].payload_bytes, &payload_receipt);
        }
        if (payload_receipt.valid) {
            uint8_t changed_payload[20480];
            Nexus_V1_SaturnBkrNexusPayloadReceipt rejected_receipt;
            const uint8_t *authentic_payload =
                payload + entries[0].payload_offset;
            uint32_t champion;

            for (champion = 0U; champion < payload_receipt.champion_count;
                 ++champion) {
                if (payload_receipt.champion_health_current[champion] !=
                        corpus[file_index].champion_health_current ||
                    payload_receipt.champion_max_health[champion] !=
                        corpus[file_index].champion_max_health ||
                    file_receipt.nexus_payload.
                            champion_health_current[champion] !=
                        corpus[file_index].champion_health_current ||
                    file_receipt.nexus_payload.
                            champion_max_health[champion] !=
                        corpus[file_index].champion_max_health ||
                    payload_receipt.champion_stamina_current[champion] !=
                        corpus[file_index].champion_stamina_current ||
                    payload_receipt.champion_stamina_max[champion] !=
                        corpus[file_index].champion_stamina_max ||
                    payload_receipt.champion_mana_current[champion] !=
                        corpus[file_index].champion_mana_current ||
                    payload_receipt.champion_max_mana[champion] !=
                        corpus[file_index].champion_max_mana) {
                    fprintf(stderr,
                            "FAIL: authentic champion field mismatch: %s champion=%u health=%d/%d stamina=%d/%d mana=%d/%d\n",
                            corpus[file_index].filename, champion,
                            payload_receipt.champion_health_current[champion],
                            payload_receipt.champion_max_health[champion],
                            payload_receipt.champion_stamina_current[champion],
                            payload_receipt.champion_stamina_max[champion],
                            payload_receipt.champion_mana_current[champion],
                            payload_receipt.champion_max_mana[champion]);
                    failed = 1;
                }
            }

            /* The retail directory binds the world, global state and
             * level blocks to disjoint source-relative spans. */
            if (payload_receipt.world_section.offset != 0x50U ||
                payload_receipt.global_section.bytes != 12U ||
                payload_receipt.global_section.offset !=
                    payload_receipt.world_section.offset + payload_receipt.world_section.bytes ||
                payload_receipt.level_sections[0].offset !=
                    payload_receipt.global_section.offset + 12U ||
                payload_receipt.level_sections[0].bytes != 0x148U ||
                payload_receipt.level_sections[0].offset + 0x148U !=
                    payload_receipt.declared_payload_span) {
                fprintf(stderr, "FAIL: retail level section directory\n");
                failed = 1;
            }
            for (unsigned j = 1U; j < 8U; ++j)
                if (payload_receipt.level_sections[j].offset ||
                    payload_receipt.level_sections[j].bytes) failed = 1;
            memcpy(changed_payload, authentic_payload, sizeof(changed_payload));
            changed_payload[0x30] ^= 0x80U;
            refresh_payload_checksum(changed_payload);
            if (nexus_v1_saturn_bkr_nexus_payload_probe(&entries[0], changed_payload,
                    sizeof(changed_payload), &rejected_receipt) || rejected_receipt.valid)
                failed = 1;
            memcpy(changed_payload, authentic_payload, sizeof(changed_payload));
            changed_payload[4] = 1U;
            refresh_payload_checksum(changed_payload);
            if (nexus_v1_saturn_bkr_nexus_payload_probe(&entries[0], changed_payload,
                    sizeof(changed_payload), &rejected_receipt) || rejected_receipt.valid)
                failed = 1;
            /* Derive negative cases from the real payload so the regression
             * tests rejection without adding a synthetic Nexus save fixture. */
            memcpy(changed_payload, authentic_payload, sizeof(changed_payload));
            changed_payload[0x11cU + 0x39U] ^= 1U;
            if (nexus_v1_saturn_bkr_nexus_payload_probe(&entries[0], changed_payload,
                    sizeof(changed_payload), &rejected_receipt) ||
                rejected_receipt.valid) {
                fprintf(stderr, "FAIL: corrupt retail checksum accepted\n");
                failed = 1;
            }
            refresh_payload_checksum(changed_payload);
            if (!nexus_v1_saturn_bkr_nexus_payload_probe(&entries[0], changed_payload,
                    sizeof(changed_payload), &rejected_receipt) ||
                rejected_receipt.champion_health_current[0] ==
                    payload_receipt.champion_health_current[0]) {
                fprintf(stderr, "FAIL: checksummed stat probe rejected\n");
                failed = 1;
            }
            memcpy(changed_payload, authentic_payload,
                   sizeof(changed_payload));
            changed_payload[0x5BU] ^= 1U;
            refresh_payload_checksum(changed_payload);
            memset(&rejected_receipt, 0, sizeof(rejected_receipt));
            if (!nexus_v1_saturn_bkr_nexus_payload_probe(
                    &entries[0], changed_payload,
                    sizeof(changed_payload), &rejected_receipt) &&
                !rejected_receipt.valid) {
                memcpy(changed_payload, authentic_payload,
                       sizeof(changed_payload));
                changed_payload[0x62U] = 5U;
                refresh_payload_checksum(changed_payload);
                memset(&rejected_receipt, 0, sizeof(rejected_receipt));
                if (!nexus_v1_saturn_bkr_nexus_payload_probe(
                        &entries[0], changed_payload,
                        sizeof(changed_payload), &rejected_receipt) &&
                    !rejected_receipt.valid) {
                    memcpy(changed_payload, authentic_payload,
                           sizeof(changed_payload));
                    changed_payload[0x61U] = (uint8_t)corpus[file_index].champion_count;
                    refresh_payload_checksum(changed_payload);
                    memset(&rejected_receipt, 0, sizeof(rejected_receipt));
                    if (!nexus_v1_saturn_bkr_nexus_payload_probe(
                            &entries[0], changed_payload,
                            sizeof(changed_payload), &rejected_receipt) &&
                        !rejected_receipt.valid) {
                        memcpy(changed_payload, authentic_payload,
                               sizeof(changed_payload));
                        changed_payload[0x61U] = 0xFFU;
                        refresh_payload_checksum(changed_payload);
                        memset(&rejected_receipt, 0, sizeof(rejected_receipt));
                        if (!nexus_v1_saturn_bkr_nexus_payload_probe(
                                &entries[0], changed_payload,
                                sizeof(changed_payload), &rejected_receipt) &&
                            !rejected_receipt.valid) {
                            malformed_payloads_rejected = 1;
                        }
                    }
                }
            }
        }
        if (!image_hash_valid || !parse_valid || !file_probe_valid ||
            !file_receipt.valid || file_receipt.card.entry_count != 1U ||
            strcmp(file_receipt.entry.name, "DMNEXUS__01") != 0 ||
            file_receipt.entry.payload_bytes != 20480U ||
            !file_receipt.nexus_payload.valid ||
            file_receipt.nexus_payload.champion_count !=
                corpus[file_index].champion_count ||
            file_receipt.nexus_payload.party_leader_index !=
                corpus[file_index].party_leader_index ||
            !receipt.valid || receipt.image_bytes != 32768U ||
            receipt.block_bytes != 64U || receipt.block_count != 512U ||
            receipt.entry_count != 1U || receipt.payload_bytes != 20480U ||
            strcmp(entries[0].name, "DMNEXUS__01") != 0 ||
            entries[0].payload_bytes != 20480U ||
            entries[0].allocated_block_count != 354U ||
            entries[0].payload_offset != 0U ||
            !payload_hash_valid || !payload_receipt.valid ||
            payload_receipt.champion_count != corpus[file_index].champion_count ||
            payload_receipt.party_leader_index != corpus[file_index].party_leader_index ||
            payload_receipt.champion_records_offset != 0x11CU ||
            payload_receipt.champion_record_stride != 0xE0U ||
            payload_receipt.champion_records_bytes !=
                corpus[file_index].champion_count * 0xE0U ||
            payload_receipt.declared_payload_span !=
                0x274U + corpus[file_index].champion_count * 0xE0U ||
            !payload_receipt.loader_tuple.valid ||
            payload_receipt.loader_tuple.level != 1U ||
            payload_receipt.loader_tuple.heading != 0x4000U ||
            payload_receipt.loader_tuple.x != 20U ||
            payload_receipt.loader_tuple.y != 26U ||
            !file_receipt.nexus_payload.loader_tuple.valid ||
            file_receipt.nexus_payload.loader_tuple.level != 1U ||
            file_receipt.nexus_payload.loader_tuple.heading != 0x4000U ||
            file_receipt.nexus_payload.loader_tuple.x != 20U ||
            file_receipt.nexus_payload.loader_tuple.y != 26U ||
            !malformed_payloads_rejected || failed) {
            fprintf(stderr,
                    "FAIL: authentic BKR parse/hash mismatch: %s "
                    "image_hash=%d parse=%d file_probe=%d valid=%d geometry=%u/%u "
                    "entries=%u payload=%u name=%s allocated=%u "
                    "payload_hash=%d roster=%u/%u leader=%u/%u records=%u+%u span=%u tuple=%d/%u/%04x/%u/%u bad_payloads=%d\n",
                    corpus[file_index].filename, image_hash_valid, parse_valid,
                    file_probe_valid, receipt.valid, receipt.block_bytes,
                    receipt.block_count,
                    receipt.entry_count, receipt.payload_bytes, entries[0].name,
                    entries[0].allocated_block_count, payload_hash_valid,
                    payload_receipt.champion_count,
                    corpus[file_index].champion_count,
                    payload_receipt.party_leader_index,
                    corpus[file_index].party_leader_index,
                    payload_receipt.champion_records_offset,
                    payload_receipt.champion_record_stride,
                    payload_receipt.declared_payload_span,
                    payload_receipt.loader_tuple.valid,
                    (unsigned)payload_receipt.loader_tuple.level,
                    (unsigned)payload_receipt.loader_tuple.heading,
                    (unsigned)payload_receipt.loader_tuple.x,
                    (unsigned)payload_receipt.loader_tuple.y,
                    malformed_payloads_rejected);
            failed = 1;
        } else {
            payloads[file_index] = payload;
            payload_sizes[file_index] = entries[0].payload_bytes;
            printf("PASS: %s (%u-byte image, %u-byte payload, %u champions, loader tuple %u/%04x/%u/%u, health %d/%d, stamina %d/%d, mana %d/%d)\n",
                   corpus[file_index].filename, receipt.image_bytes,
                   entries[0].payload_bytes, payload_receipt.champion_count,
                   (unsigned)payload_receipt.loader_tuple.level,
                   (unsigned)payload_receipt.loader_tuple.heading,
                   (unsigned)payload_receipt.loader_tuple.x,
                   (unsigned)payload_receipt.loader_tuple.y,
                   payload_receipt.champion_health_current[0],
                   payload_receipt.champion_max_health[0],
                   payload_receipt.champion_stamina_current[0],
                   payload_receipt.champion_stamina_max[0],
                   payload_receipt.champion_mana_current[0],
                   payload_receipt.champion_max_mana[0]);
            payload = NULL;
        }
        free(payload);
        free(image);
    }

    for (file_index = 0U;
         file_index < sizeof(corpus) / sizeof(corpus[0]); ++file_index) {
        size_t other;
        if (!payloads[file_index]) continue;
        for (other = file_index + 1U;
             other < sizeof(corpus) / sizeof(corpus[0]); ++other) {
            if (payloads[other] &&
                (payload_sizes[file_index] != payload_sizes[other] ||
                 memcmp(payloads[file_index], payloads[other],
                        payload_sizes[file_index]) == 0)) {
                fprintf(stderr, "FAIL: authentic BKR payloads were not distinct\n");
                failed = 1;
            }
        }
    }
    for (file_index = 0U;
         file_index < sizeof(corpus) / sizeof(corpus[0]); ++file_index) {
        free(payloads[file_index]);
    }
    if (!verify_extra_save("FIRESTAFF_NEXUS_EXTRA_BKR",
            "fb86b8b24579d395685d90c0f936b66327e332a383a538f3ce0ebf194354eadd",
            "251bab8f934b862f45b6c107d15dc2b5dcde18b99a0dcbe4a0198a18389036b7", 1U, 20U) ||
        !verify_extra_save("FIRESTAFF_NEXUS_MOVED_BKR",
            "6ec96e4b6e7f3f8cca3bfb92be07d6c595f31076af908282f7aa13f0841fde3a",
            "362573934cb7468811323a4311fdf649184b71c7c5d0a49963f6a878c1df6ca4", 0U, 21U) ||
        !verify_extra_save("FIRESTAFF_NEXUS_RELOADED_BKR",
            "72c56e0f6ceb9de714c62f5e74a2b0a9dfcdd0062dd6fa6d426fce136c8eceaf",
            "2547ab822f37308381024fad425fa8e447825cd19fa5e3a3409c597de7d65dd7", 0U, 21U)) {
        fprintf(stderr, "FAIL: Ymir-written additional save\n");
        failed = 1;
    }
    if (!verify_multicard_slots()) {
        fprintf(stderr, "FAIL: retail Nexus cartridge slot selection\n");
        failed = 1;
    }
    if (failed) return 1;
    puts("Nexus Saturn BKR real-data parser: PASS (4 authenticated images)");
    return 0;
}
