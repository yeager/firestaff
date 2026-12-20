#include "nexus_v1_bkr_load_scene.h"
#include "nexus_v1_bpk_archive.h"
#include "nexus_v1_vdp1_ymir_stepper_internal.h"

#include <stdlib.h>
#include <string.h>

int nexus_v1_bkr_compose_first_load_scene(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *display,
    const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *menu, size_t menu_size, const uint8_t *rlowfix, size_t rlowfix_size,
    const uint8_t *rhifix, size_t rhifix_size, unsigned animation_index,
    Nexus_V1_Vdp2SceneGameplayReceipt *receipt)
{
    struct Buffers {
        uint8_t plane[NEXUS_FB_W * NEXUS_FB_H];
        uint8_t vram[0x80000], cram[0x1000];
    } *buffers;
    Nexus_V1_Vdp2SceneInput bound;
    uint16_t palette[256];
    unsigned x, y;
    int ok = 0;
    if (receipt) memset(receipt, 0, sizeof(*receipt));
    if (!output || !receipt || !display || !display->display_state_verified ||
        !display->display || !display->vram || display->vram_size != 0x80000U ||
        !display->cram || display->cram_size != 0x1000U || !display->registers ||
        display->registers_size < 0x120U) return 0;
    /* The observed bitmap is at VRAM zero with zero scroll and color offset. */
    if (!(display->registers[0x21] & 1U) || (display->registers[0x2d] & 7U) ||
        (display->registers[0x3d] & 7U) || (display->registers[0xe5] & 7U) ||
        (display->registers[0x29] & 0x0cU)) return 0;
    for (x = 0x70U; x < 0x78U; ++x)
        if (display->registers[x]) return 0;
    buffers = malloc(sizeof(*buffers));
    if (!buffers) return 0;
    if (!nexus_v1_saturn_bkr_compose_first_load_slot_nbg0(entry, menu, menu_size,
            rlowfix, rlowfix_size, buffers->plane, sizeof(buffers->plane)) ||
        !nexus_v1_saturn_bkr_load_nbg0_palette(menu, menu_size, rhifix, rhifix_size,
            animation_index, palette, 256U)) goto done;
    memcpy(buffers->vram, display->vram, sizeof(buffers->vram));
    memcpy(buffers->cram, display->cram, sizeof(buffers->cram));
    for (y = 0; y < NEXUS_FB_H; ++y) {
        const uint8_t *row = buffers->plane + y * NEXUS_FB_W;
        memcpy(buffers->vram + y * 512U, row, NEXUS_FB_W);
        for (x = 0; x < NEXUS_FB_W; ++x) {
            unsigned index = row[x];
            if (!index) continue;
            buffers->cram[index * 2U] = (uint8_t)(palette[index] >> 8);
            buffers->cram[index * 2U + 1U] = (uint8_t)palette[index];
        }
    }
    bound = *display;
    bound.vram = buffers->vram;
    bound.cram = buffers->cram;
    ok = nexus_v1_vdp2_scene_compose_gameplay(output, &bound, receipt);
done:
    free(buffers);
    return ok;
}

static uint16_t bkr_bus_word(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8U) | p[1]);
}

int nexus_v1_bkr_load_icon_decode(const uint8_t *menu, size_t menu_size,
    unsigned icon, uint8_t *pixels, size_t capacity)
{
    /* Frame 559 commands 11..13 join MENU.BPK entries 90, 96, 97. */
    static const unsigned entries[3] = {90U, 96U, 97U};
    uint8_t decoded[256];
    Nexus_V1_BpkSurfaceEntry image;
    uint64_t hash = UINT64_C(14695981039346656037);
    size_t i, written = 0;
    if (!menu || menu_size != 89060U || icon >= 3U ||
        !pixels || capacity < sizeof(decoded)) return 0;
    for (i = 0; i < menu_size; ++i) {
        hash ^= menu[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0x1168fc3639471580) ||
        nexus_v1_bpk_archive_decode_surface(menu, menu_size, entries[icon],
            decoded, sizeof(decoded), &image, &written) != NEXUS_V1_BPK_DECODE_OK ||
        image.width != 16U || image.height != 16U ||
        image.layout.surface_class != NEXUS_V1_BPK_SURFACE_INDEXED_8BPP ||
        written != sizeof(decoded)) return 0;
    memcpy(pixels, decoded, sizeof(decoded));
    return 1;
}

int nexus_v1_bkr_rasterize_load_icon_source(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const uint8_t *menu, size_t menu_size, unsigned icon,
    const uint8_t *command_bus, size_t command_size,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_Vdp1YmirCaptureReceipt *receipt)
{
    uint8_t pixels[256], command[32];
    Nexus_V1_Vdp1YmirCaptureInput input = {0};
    size_t i;
    if (!receipt) return 0;
    memset(receipt, 0, sizeof(*receipt));
    if (!surface || icon >= 3U || !command_bus || command_size != sizeof(command) ||
        !state || !state->state_verified || !state->single_density ||
        state->command_index != 11U + icon ||
        bkr_bus_word(command_bus) != 0x1501U ||
        bkr_bus_word(command_bus + 4U) != 0x00a0U ||
        bkr_bus_word(command_bus + 6U) != 0x6000U ||
        bkr_bus_word(command_bus + 10U) != 0x0210U ||
        !nexus_v1_bkr_load_icon_decode(menu, menu_size, icon, pixels, sizeof(pixels))) return 0;
    for (i = 0; i < sizeof(command); i += 2U) {
        command[i] = command_bus[i + 1U];
        command[i + 1U] = command_bus[i];
    }
    input.command = command;
    input.command_size = sizeof(command);
    input.texture_bytes = pixels;
    input.texture_size = sizeof(pixels);
    input.source_image_join_verified = 1;
    input.command_index = state->command_index;
    input.local_origin_verified = 1;
    input.local_origin_x = state->local_x;
    input.local_origin_y = state->local_y;
    input.system_clip_verified = 1;
    input.sys_clip_h = state->sys_clip_h;
    input.sys_clip_v = state->sys_clip_v;
    input.single_density_verified = 1;
    return nexus_v1_vdp1_ymir_rasterize_source_mode4_scaled_words(surface, &input, receipt);
}

int nexus_v1_bkr_rasterize_load_icon(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const uint8_t *menu, size_t menu_size, unsigned icon,
    const uint8_t *command_bus, size_t command_size,
    const uint8_t *vram_bus, size_t vram_size,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_Vdp1YmirCaptureReceipt *receipt)
{
    uint8_t pixels[256];
    size_t offset;
    if (!receipt) return 0;
    memset(receipt, 0, sizeof(*receipt));
    if (!command_bus || command_size != 32U || !vram_bus || vram_size != 0x80000U ||
        !nexus_v1_bkr_load_icon_decode(menu, menu_size, icon, pixels, sizeof(pixels))) return 0;
    offset = (size_t)bkr_bus_word(command_bus + 8U) * 8U;
    if (offset > vram_size || sizeof(pixels) > vram_size - offset ||
        memcmp(vram_bus + offset, pixels, sizeof(pixels))) return 0;
    return nexus_v1_bkr_rasterize_load_icon_source(surface, menu, menu_size, icon,
        command_bus, command_size, state, receipt);
}

static void bkr_command_bus(const uint16_t words[16], uint8_t bus[32])
{
    for (unsigned i = 0; i < 16U; ++i) {
        bus[2U * i] = (uint8_t)(words[i] >> 8U);
        bus[2U * i + 1U] = (uint8_t)words[i];
    }
}

int nexus_v1_bkr_draw_first_load_controls(
    Nexus_V1_SceneVdp1WordSurface *surface, const uint8_t *menu, size_t menu_size)
{
    /* Frame 559, command rows 11..14 in the paired Japanese Ymir trace.
     * Source addresses describe the observed commands. The source adapter
     * resolves their pixels directly from MENU.BPK. The border is the
     * observed flat polyline around the first selected control. */
    static const uint16_t commands[4][16] = {
        {0x1501,0x0038,0x00a0,0x6000,0xd5a0,0x0210,0x0114,0x00c0,
         0x0010,0x0010,0xffe3,0x0028,0xffaa,0x0028,0,0},
        {0x1501,0x002c,0x00a0,0x6000,0xd420,0x0210,0x0104,0x00b0,
         0x0010,0x0010,0x001c,0x0028,0xffe3,0x0028,0,0},
        {0x1501,0x0030,0x00a0,0x6000,0xd3e0,0x0210,0x0120,0x00ac,
         0x0018,0x0018,0xff5d,0x0021,0xff8b,0x0021,0,0},
        {0x1005,0x003c,0x00e0,0x700c,0x8a4c,0x0318,0x011f,0x00ab,
         0x0139,0x00ab,0x0139,0x00c5,0x011f,0x00c5,0,0}
    };
    Nexus_V1_SceneVdp1WordSurface *scratch;
    Nexus_V1_SceneVdp1RasterState state = {0};
    Nexus_V1_Vdp1YmirCaptureReceipt receipt;
    uint8_t bus[32], command[32];
    int ok = 0;
    if (!surface) return 0;
    scratch = malloc(sizeof(*scratch));
    if (!scratch) return 0;
    *scratch = *surface;
    state.state_verified = 1;
    state.single_density = 1;
    state.sys_clip_h = 319;
    state.sys_clip_v = 223;
    for (unsigned icon = 0; icon < 3U; ++icon) {
        state.command_index = (uint16_t)(11U + icon);
        bkr_command_bus(commands[icon], bus);
        if (!nexus_v1_bkr_rasterize_load_icon_source(scratch, menu, menu_size,
                icon, bus, sizeof(bus), &state, &receipt)) goto done;
    }
    {
        Nexus_V1_Vdp1YmirCaptureInput input = {0};
        bkr_command_bus(commands[3], bus);
        for (unsigned i = 0; i < sizeof(command); i += 2U) {
            command[i] = bus[i + 1U];
            command[i + 1U] = bus[i];
        }
        input.command = command;
        input.command_size = sizeof(command);
        input.command_index = 14U;
        input.local_origin_verified = 1;
        input.system_clip_verified = 1;
        input.sys_clip_h = 319;
        input.sys_clip_v = 223;
        input.single_density_verified = 1;
        if (!nexus_v1_vdp1_ymir_rasterize_source_polyline_words(
                scratch, &input, 1, &receipt)) goto done;
    }
    *surface = *scratch;
    ok = 1;
done:
    free(scratch);
    return ok;
}

int nexus_v1_bkr_compose_first_load_controls_scene(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *display,
    const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *menu, size_t menu_size, const uint8_t *rlowfix, size_t rlowfix_size,
    const uint8_t *rhifix, size_t rhifix_size, unsigned animation_index,
    Nexus_V1_Vdp2SceneGameplayReceipt *receipt)
{
    Nexus_V1_SceneVdp1WordSurface *controls;
    Nexus_V1_Vdp2SceneInput bound;
    int ok;
    if (receipt) memset(receipt, 0, sizeof(*receipt));
    if (!output || !display || !receipt) return 0;
    controls = calloc(1, sizeof(*controls));
    if (!controls) return 0;
    ok = nexus_v1_bkr_draw_first_load_controls(controls, menu, menu_size);
    if (ok) {
        bound = *display;
        bound.display = controls;
        ok = nexus_v1_bkr_compose_first_load_scene(output, &bound, entry,
            menu, menu_size, rlowfix, rlowfix_size, rhifix, rhifix_size,
            animation_index, receipt);
    }
    free(controls);
    return ok;
}
