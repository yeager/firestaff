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

static int decode_load_icon_entry(const uint8_t *menu, size_t menu_size,
    unsigned entry, uint8_t *pixels, size_t capacity)
{
    uint8_t decoded[256];
    Nexus_V1_BpkSurfaceEntry image;
    uint64_t hash = UINT64_C(14695981039346656037);
    size_t i, written = 0;
    if (!menu || menu_size != 89060U ||
        (entry != 90U && entry != 96U && entry != 97U && entry != 133U && entry != 134U) ||
        !pixels || capacity < sizeof(decoded)) return 0;
    for (i = 0; i < menu_size; ++i) {
        hash ^= menu[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0x1168fc3639471580) ||
        nexus_v1_bpk_archive_decode_surface(menu, menu_size, entry,
            decoded, sizeof(decoded), &image, &written) != NEXUS_V1_BPK_DECODE_OK ||
        image.width != 16U || image.height != 16U ||
        image.layout.surface_class != NEXUS_V1_BPK_SURFACE_INDEXED_8BPP ||
        written != sizeof(decoded)) return 0;
    memcpy(pixels, decoded, sizeof(decoded));
    return 1;
}

int nexus_v1_bkr_load_icon_decode(const uint8_t *menu, size_t menu_size,
    unsigned icon, uint8_t *pixels, size_t capacity)
{
    static const unsigned entries[3] = {90U, 96U, 97U};
    return icon < 3U && decode_load_icon_entry(menu, menu_size, entries[icon], pixels, capacity);
}

static int rasterize_load_icon_entry(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const uint8_t *menu, size_t menu_size, unsigned icon,
    unsigned entry,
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
        !decode_load_icon_entry(menu, menu_size, entry, pixels, sizeof(pixels))) return 0;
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

int nexus_v1_bkr_rasterize_load_icon_source(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const uint8_t *menu, size_t menu_size, unsigned icon,
    const uint8_t *command_bus, size_t command_size,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_Vdp1YmirCaptureReceipt *receipt)
{
    static const unsigned entries[3] = {90U, 96U, 97U};
    if (icon >= 3U) {
        if (receipt) memset(receipt, 0, sizeof(*receipt));
        return 0;
    }
    return rasterize_load_icon_entry(surface, menu, menu_size, icon, entries[icon],
        command_bus, command_size, state, receipt);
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

static int draw_load_controls(Nexus_V1_SceneVdp1WordSurface *surface,
    const uint8_t *menu, size_t menu_size, unsigned layout)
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
    static const uint16_t internal_commands[4][16] = {
        {0x1501,0x0030,0x00a0,0x6000,0xcb78,0x0210,0x0124,0x00b0,
         0x0010,0x0010,0xff5d,0x0021,0xff8b,0x0021,0,0},
        {0x1501,0x0034,0x00a0,0x6000,0xd5a0,0x0210,0x0114,0x00c0,
         0x0010,0x0010,0x0139,0x00c5,0x011f,0x00c5,0,0},
        {0x1501,0x0038,0x00a0,0x6000,0xcbb8,0x0210,0x0100,0x00ac,
         0x0018,0x0018,0xffe3,0x0028,0xffaa,0x0028,0,0},
        {0x1005,0x003c,0x00e0,0x700c,0xcbb8,0x0210,0x00ff,0x00ab,
         0x0119,0x00ab,0x0119,0x00c5,0x00ff,0x00c5,0,0}
    };
    static const uint16_t cancel_commands[4][16] = {
        {0x1501,0x0038,0x00a0,0x6000,0xcb78,0x0210,0x0124,0x00b0,
         0x0010,0x0010,0xff5d,0x0021,0xff8b,0x0021,0,0},
        {0x1501,0x0034,0x00a0,0x6000,0xd5a0,0x0210,0x0110,0x00bc,
         0x0018,0x0018,0x0139,0x00c5,0x011f,0x00c5,0,0},
        {0x1501,0x0030,0x00a0,0x6000,0xcbb8,0x0210,0x0104,0x00b0,
         0x0010,0x0010,0x001c,0x0028,0xffe3,0x0028,0,0},
        {0x1005,0x003c,0x00e0,0x700c,0xd5a0,0x0210,0x010f,0x00bb,
         0x0129,0x00bb,0x0129,0x00d5,0x010f,0x00d5,0,0}
    };
    static const uint16_t neutral_commands[3][16] = {
        {0x1501,0x0030,0x00a0,0x6000,0xcb78,0x0210,0x0124,0x00b0,
         0x0010,0x0010,0xff5d,0x0021,0xff8b,0x0021,0,0},
        {0x1501,0x0034,0x00a0,0x6000,0xd5a0,0x0210,0x0114,0x00c0,
         0x0010,0x0010,0x0139,0x00c5,0x011f,0x00c5,0,0},
        {0x1501,0x0038,0x00a0,0x6000,0xcbb8,0x0210,0x0104,0x00b0,
         0x0010,0x0010,0x0129,0x00d5,0x010f,0x00d5,0,0}
    };
    static const unsigned entries[5][3] = {
        {90U, 96U, 97U}, {90U, 133U, 134U}, {134U, 90U, 133U},
        {134U, 90U, 133U}, {134U, 90U, 133U}
    };
    const uint16_t (*active_commands)[16] = layout == 4U ? neutral_commands :
        layout == 2U ? internal_commands :
        layout == 3U ? cancel_commands : commands;
    Nexus_V1_SceneVdp1WordSurface *scratch;
    Nexus_V1_SceneVdp1RasterState state = {0};
    Nexus_V1_Vdp1YmirCaptureReceipt receipt;
    uint8_t bus[32], command[32];
    int ok = 0;
    if (!surface || layout > 4U) return 0;
    scratch = malloc(sizeof(*scratch));
    if (!scratch) return 0;
    *scratch = *surface;
    state.state_verified = 1;
    state.single_density = 1;
    state.sys_clip_h = 319;
    state.sys_clip_v = 223;
    for (unsigned i = 0; i < 3U; ++i) {
        /* Cancel's command links visit the small left icon before the
         * enlarged Cancel icon, which overlaps it. */
        unsigned icon = layout == 3U && i != 0U ? 3U - i : i;
        state.command_index = (uint16_t)(11U + icon);
        bkr_command_bus(active_commands[icon], bus);
        if (!rasterize_load_icon_entry(scratch, menu, menu_size, icon,
                entries[layout][icon], bus, sizeof(bus), &state, &receipt)) goto done;
    }
    if (layout != 4U) {
        Nexus_V1_Vdp1YmirCaptureInput input = {0};
        bkr_command_bus(active_commands[3], bus);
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

int nexus_v1_bkr_draw_first_load_controls(
    Nexus_V1_SceneVdp1WordSurface *surface, const uint8_t *menu, size_t menu_size)
{
    return draw_load_controls(surface, menu, menu_size, 0);
}

int nexus_v1_bkr_draw_cartridge_load_controls(
    Nexus_V1_SceneVdp1WordSurface *surface, const uint8_t *menu, size_t menu_size)
{
    return draw_load_controls(surface, menu, menu_size, 1);
}

int nexus_v1_bkr_draw_internal_load_controls(
    Nexus_V1_SceneVdp1WordSurface *surface, const uint8_t *menu, size_t menu_size)
{
    return draw_load_controls(surface, menu, menu_size, 2U);
}

static int draw_cancel_load_controls(
    Nexus_V1_SceneVdp1WordSurface *surface, const uint8_t *menu, size_t menu_size)
{
    return draw_load_controls(surface, menu, menu_size, 3U);
}

static int draw_neutral_load_controls(
    Nexus_V1_SceneVdp1WordSurface *surface, const uint8_t *menu, size_t menu_size)
{
    return draw_load_controls(surface, menu, menu_size, 4U);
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

static void bkr_write_bus_word(uint8_t *p, uint16_t word)
{
    p[0] = (uint8_t)(word >> 8U);
    p[1] = (uint8_t)word;
}

enum {
    BKR_SCENE_INTERNAL_SLOT = 4,
    BKR_SCENE_INTERNAL_DEVICE = 5,
    BKR_SCENE_CARTRIDGE_DEVICE = 6,
    BKR_SCENE_CANCEL_DEVICE = 7,
    BKR_SCENE_NEUTRAL_DEVICE = 8
};

int nexus_v1_bkr_load_control_palette_step(Nexus_V1_LoadControlPalettePulse *pulse)
{
    unsigned value;
    if (!pulse || (pulse->color & 0xffe0U) != 0x8000U ||
        (pulse->ascending != 0 && pulse->ascending != 1)) return 0;
    value = pulse->color & 31U;
    if ((pulse->ascending && value == 31U) || (!pulse->ascending && value == 0U))
        return 0;
    if (pulse->ascending) {
        ++value;
        if (value == 31U) pulse->ascending = 0;
    } else {
        --value;
        if (!value) pulse->ascending = 1;
    }
    pulse->color = (uint16_t)(0x8000U | value);
    return 1;
}

static int render_load_scene(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_SaturnBkrLoadGrid *grid,
    const Nexus_V1_SaturnBkrEntry *entry, size_t entry_count,
    const Nexus_V1_SaturnBkrEntry *const *cartridge, unsigned selected,
    const uint8_t *menu, size_t menu_size, const uint8_t *rlowfix, size_t rlowfix_size,
    const uint8_t *rhifix, size_t rhifix_size, unsigned animation_index, uint16_t control_color,
    Nexus_V1_Vdp2SceneGameplayReceipt *receipt)
{
    /* Frame 559's visible result uses NBG0, VDP1 and the black back screen.
     * NBG1 and NBG2 contribute no visible pixels or color calculation
     * operands in this profile. The fixed priority words are the values
     * observed in the paired display state. */
    static const struct { unsigned offset; uint16_t word; } registers[] = {
        {0x000,0x8000}, {0x020,0x0001}, {0x028,0x0013}, {0x02a,0x0002},
        {0x078,0x0001}, {0x07c,0x0001}, {0x088,0x0001}, {0x08c,0x0001},
        {0x0ac,0x8003}, {0x0ae,0xf800}, {0x0e0,0x1536}, {0x0ea,0x0015},
        {0x0ec,0x0043}, {0x0ee,0x0004}, {0x0f0,0x0102}, {0x0f2,0x0300},
        {0x0f4,0x0504}, {0x0f6,0x0706}, {0x0f8,0x0404}, {0x0fa,0x0004},
        {0x100,0x1000}, {0x102,0x1010}, {0x108,0x1000}
    };
    struct Buffers {
        uint8_t vram[0x80000], cram[0x1000], regs[0x120];
        Nexus_V1_SceneVdp1WordSurface controls;
    } *b;
    Nexus_V1_Vdp2SceneInput display = {0};
    uint16_t palette[256];
    int ok = 0;
    if (receipt) memset(receipt, 0, sizeof(*receipt));
    if (!output || !receipt || (control_color & 0xffe0U) != 0x8000U) return 0;
    b = calloc(1U, sizeof(*b));
    if (!b) return 0;
    if (!nexus_v1_saturn_bkr_load_nbg0_palette(menu, menu_size, rhifix, rhifix_size,
            animation_index, palette, 256U) ||
        !(cartridge ? (selected == BKR_SCENE_NEUTRAL_DEVICE
                          ? draw_neutral_load_controls(&b->controls, menu, menu_size)
                          : selected == BKR_SCENE_CANCEL_DEVICE
                          ? draw_cancel_load_controls(&b->controls, menu, menu_size)
                          : (selected == BKR_SCENE_INTERNAL_SLOT || selected == BKR_SCENE_INTERNAL_DEVICE)
                          ? nexus_v1_bkr_draw_internal_load_controls(&b->controls, menu, menu_size)
                          : nexus_v1_bkr_draw_cartridge_load_controls(&b->controls, menu, menu_size)) :
                      nexus_v1_bkr_draw_first_load_controls(&b->controls, menu, menu_size))) goto done;
    /* The NBG0 producer needs tightly packed rows before the bitmap upload. */
    {
        uint8_t *plane = malloc(NEXUS_FB_W * NEXUS_FB_H);
        if (!plane) goto done;
        int composed;
        if (cartridge && selected >= BKR_SCENE_INTERNAL_DEVICE)
            composed = nexus_v1_saturn_bkr_compose_device_selection_nbg0(entry, cartridge,
                selected - BKR_SCENE_INTERNAL_DEVICE, menu, menu_size, rlowfix, rlowfix_size,
                plane, NEXUS_FB_W * NEXUS_FB_H);
        else if (cartridge && selected == BKR_SCENE_INTERNAL_SLOT)
            composed = nexus_v1_saturn_bkr_compose_internal_load_nbg0(entry, cartridge,
                menu, menu_size, rlowfix, rlowfix_size, plane, NEXUS_FB_W * NEXUS_FB_H);
        else if (cartridge)
            composed = nexus_v1_saturn_bkr_compose_cartridge_load_nbg0(entry, cartridge, selected,
                menu, menu_size, rlowfix, rlowfix_size, plane, NEXUS_FB_W * NEXUS_FB_H);
        else if (grid)
            composed = nexus_v1_saturn_bkr_compose_load_grid_nbg0(grid, entry,
                entry_count, menu, menu_size, rlowfix, rlowfix_size, plane, NEXUS_FB_W * NEXUS_FB_H);
        else
            composed = nexus_v1_saturn_bkr_compose_first_load_slot_nbg0(entry, menu, menu_size,
                rlowfix, rlowfix_size, plane, NEXUS_FB_W * NEXUS_FB_H);
        if (!composed) {
            free(plane);
            goto done;
        }
        for (unsigned y = 0; y < NEXUS_FB_H; ++y)
            memcpy(b->vram + y * 512U, plane + y * NEXUS_FB_W, NEXUS_FB_W);
        free(plane);
    }
    /* The retail palette loader clears word 0x0d before uploading. */
    palette[0x0c] = control_color;
    palette[0x0d] = 0;
    for (unsigned bank = 0; bank < 4U; ++bank)
        for (unsigned i = 0; i < 256U; ++i)
            bkr_write_bus_word(b->cram + (bank * 256U + i) * 2U, palette[i]);
    for (unsigned i = 0; i < sizeof(registers) / sizeof(registers[0]); ++i)
        bkr_write_bus_word(b->regs + registers[i].offset, registers[i].word);
    display.display = &b->controls;
    display.vram = b->vram; display.vram_size = sizeof(b->vram);
    display.cram = b->cram; display.cram_size = sizeof(b->cram);
    display.registers = b->regs; display.registers_size = sizeof(b->regs);
    display.display_state_verified = 1;
    ok = nexus_v1_vdp2_scene_compose_gameplay(output, &display, receipt);
done:
    free(b);
    return ok;
}

int nexus_v1_bkr_render_first_load_scene(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *menu, size_t menu_size, const uint8_t *rlowfix, size_t rlowfix_size,
    const uint8_t *rhifix, size_t rhifix_size, unsigned animation_index, uint16_t control_color,
    Nexus_V1_Vdp2SceneGameplayReceipt *receipt)
{
    return render_load_scene(output, NULL, entry, 1, NULL, 0, menu, menu_size, rlowfix, rlowfix_size,
        rhifix, rhifix_size, animation_index, control_color, receipt);
}

int nexus_v1_bkr_render_load_grid_scene(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_SaturnBkrLoadGrid *grid,
    const Nexus_V1_SaturnBkrEntry *entries, size_t entry_count,
    const uint8_t *menu, size_t menu_size, const uint8_t *rlowfix, size_t rlowfix_size,
    const uint8_t *rhifix, size_t rhifix_size, unsigned animation_index, uint16_t control_color,
    Nexus_V1_Vdp2SceneGameplayReceipt *receipt)
{
    if (!grid) {
        if (receipt) memset(receipt, 0, sizeof(*receipt));
        return 0;
    }
    return render_load_scene(output, grid, entries, entry_count, NULL, 0, menu, menu_size,
        rlowfix, rlowfix_size, rhifix, rhifix_size, animation_index, control_color, receipt);
}

int nexus_v1_bkr_render_cartridge_load_scene(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_SaturnBkrEntry *internal,
    const Nexus_V1_SaturnBkrEntry *const cartridge[4], unsigned selected,
    const uint8_t *menu, size_t menu_size, const uint8_t *rlowfix, size_t rlowfix_size,
    const uint8_t *rhifix, size_t rhifix_size, unsigned animation_index, uint16_t control_color,
    Nexus_V1_Vdp2SceneGameplayReceipt *receipt)
{
    if (!cartridge || selected >= 4U) {
        if (receipt) memset(receipt, 0, sizeof(*receipt));
        return 0;
    }
    return render_load_scene(output, NULL, internal, 0, cartridge, selected,
        menu, menu_size, rlowfix, rlowfix_size, rhifix, rhifix_size,
        animation_index, control_color, receipt);
}

int nexus_v1_bkr_render_internal_load_scene(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_SaturnBkrEntry *internal,
    const Nexus_V1_SaturnBkrEntry *const cartridge[4],
    const uint8_t *menu, size_t menu_size, const uint8_t *rlowfix, size_t rlowfix_size,
    const uint8_t *rhifix, size_t rhifix_size, unsigned animation_index, uint16_t control_color,
    Nexus_V1_Vdp2SceneGameplayReceipt *receipt)
{
    if (!cartridge) {
        if (receipt) memset(receipt, 0, sizeof(*receipt));
        return 0;
    }
    return render_load_scene(output, NULL, internal, 0, cartridge, BKR_SCENE_INTERNAL_SLOT,
        menu, menu_size, rlowfix, rlowfix_size, rhifix, rhifix_size,
        animation_index, control_color, receipt);
}

int nexus_v1_bkr_render_device_selection_scene(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_SaturnBkrEntry *internal,
    const Nexus_V1_SaturnBkrEntry *const cartridge[4], unsigned device,
    const uint8_t *menu, size_t menu_size, const uint8_t *rlowfix, size_t rlowfix_size,
    const uint8_t *rhifix, size_t rhifix_size, unsigned animation_index, uint16_t control_color,
    Nexus_V1_Vdp2SceneGameplayReceipt *receipt)
{
    if (!cartridge || device > 3U) {
        if (receipt) memset(receipt, 0, sizeof(*receipt));
        return 0;
    }
    return render_load_scene(output, NULL, internal, 0, cartridge,
        BKR_SCENE_INTERNAL_DEVICE + device, menu, menu_size, rlowfix, rlowfix_size,
        rhifix, rhifix_size, animation_index, control_color, receipt);
}

static int device_entry_masks(const Nexus_V1_SaturnBkrEntry *internal,
    const Nexus_V1_SaturnBkrEntry *const cartridge[4], unsigned *im, unsigned *cm)
{
    if (!cartridge || !im || !cm) return 0;
    *im = *cm = 0;
    if (internal) {
        if (memcmp(internal->name, "DMNEXUS__01", 12U)) return 0;
        *im = 1U;
    }
    for (unsigned i = 0; i < 4U; ++i) {
        if (cartridge[i]) {
            char name[12] = "DMNEXUS__01";
            name[10] = (char)('1' + i);
            if (memcmp(cartridge[i]->name, name, sizeof(name))) return 0;
            *cm |= 1U << i;
        }
    }
    return 1;
}

static int device_presenter_valid(const Nexus_V1_BkrDevicePresenter *p)
{
    Nexus_V1_BkrLoadNavigation nav;
    Nexus_V1_LoadPaletteClock palette;
    Nexus_V1_LoadControlPalettePulse pulse;
    if (!p || !p->valid) return 0;
    nav = p->navigation; palette = p->palette; pulse = p->control_pulse;
    return nexus_v1_bkr_load_navigation_step(&nav, NEXUS_BKR_CURSOR_UP) != NEXUS_BKR_LOAD_INVALID &&
        nexus_v1_saturn_bkr_load_palette_clock_step(&palette) >= 0 &&
        nexus_v1_bkr_load_control_palette_step(&pulse);
}

int nexus_v1_bkr_device_presenter_init(Nexus_V1_BkrDevicePresenter *presenter,
    const Nexus_V1_SaturnBkrEntry *internal, const Nexus_V1_SaturnBkrEntry *const cartridge[4],
    unsigned device, unsigned cartridge_row, const Nexus_V1_LoadPaletteClock *palette,
    const Nexus_V1_LoadControlPalettePulse *control_pulse)
{
    Nexus_V1_BkrDevicePresenter p = {0};
    unsigned im, cm;
    if (!presenter || !palette || !control_pulse ||
        !device_entry_masks(internal, cartridge, &im, &cm) ||
        !nexus_v1_bkr_load_navigation_init(&p.navigation, device, cartridge_row, im, cm))
        return 0;
    p.valid = 1; p.palette = *palette; p.control_pulse = *control_pulse;
    if (!device_presenter_valid(&p)) return 0;
    *presenter = p;
    return 1;
}

int nexus_v1_bkr_device_presenter_step(Nexus_V1_BkrDevicePresenter *presenter, int input)
{
    Nexus_V1_BkrDevicePresenter p;
    int result = NEXUS_BKR_LOAD_UNCHANGED;
    if (!device_presenter_valid(presenter) || input < -1 || input > NEXUS_BKR_LOAD_BACK)
        return NEXUS_BKR_LOAD_INVALID;
    p = *presenter;
    if (input >= 0) result = nexus_v1_bkr_load_navigation_step(&p.navigation, (unsigned)input);
    if (result == NEXUS_BKR_LOAD_INVALID ||
        nexus_v1_saturn_bkr_load_palette_clock_step(&p.palette) < 0 ||
        !nexus_v1_bkr_load_control_palette_step(&p.control_pulse) || !device_presenter_valid(&p))
        return NEXUS_BKR_LOAD_INVALID;
    *presenter = p;
    return result;
}

int nexus_v1_bkr_device_presenter_read_selected(
    const Nexus_V1_BkrDevicePresenter *presenter,
    const Nexus_V1_SaturnBkrEntry *internal,
    const Nexus_V1_SaturnBkrEntry *const cartridge[4],
    const char *internal_path, const char *cartridge_path,
    uint8_t *payload, size_t capacity, Nexus_V1_SaturnBkrNexusFileReceipt *receipt)
{
    uint8_t staged[NEXUS_V1_SATURN_BKR_NEXUS_PAYLOAD_BYTES];
    Nexus_V1_SaturnBkrNexusFileReceipt result;
    const Nexus_V1_SaturnBkrEntry *expected;
    const char *path;
    unsigned im, cm, slot;
    if (!device_presenter_valid(presenter) || !payload || !receipt ||
        capacity < sizeof(staged) ||
        !device_entry_masks(internal, cartridge, &im, &cm) ||
        im != presenter->navigation.internal_mask || cm != presenter->navigation.cartridge_mask ||
        presenter->navigation.phase != NEXUS_BKR_LOAD_SLOT) return 0;
    if (presenter->navigation.device == NEXUS_BKR_DEVICE_INTERNAL) {
        expected = internal;
        path = internal_path;
        slot = 1U;
    } else if (presenter->navigation.device == NEXUS_BKR_DEVICE_CARTRIDGE &&
               presenter->navigation.cartridge_row < 4U) {
        slot = presenter->navigation.cartridge_row + 1U;
        expected = cartridge[slot - 1U];
        path = cartridge_path;
    } else return 0;
    if (!expected || !path ||
        !nexus_v1_saturn_bkr_read_nexus_slot(path, slot, staged, sizeof(staged), &result) ||
        memcmp(expected->name, result.entry.name, sizeof(expected->name)) ||
        expected->language != result.entry.language ||
        memcmp(expected->comment, result.entry.comment, sizeof(expected->comment)) ||
        expected->timestamp_minutes != result.entry.timestamp_minutes ||
        expected->payload_bytes != result.entry.payload_bytes ||
        expected->first_block != result.entry.first_block ||
        expected->allocated_block_count != result.entry.allocated_block_count) return 0;
    memcpy(payload, staged, sizeof(staged));
    *receipt = result;
    return 1;
}

int nexus_v1_bkr_device_presenter_pointer(Nexus_V1_BkrDevicePresenter *presenter,
    int x, int y, int activate)
{
    Nexus_V1_BkrLoadNavigation n;
    int changed = 0, result;
    if (!device_presenter_valid(presenter) || (activate != 0 && activate != 1))
        return NEXUS_BKR_LOAD_INVALID;
    n = presenter->navigation;
    if (n.phase == NEXUS_BKR_LOAD_EXIT || x < 0 || x >= 320 || y < 0 || y >= 224)
        return NEXUS_BKR_LOAD_UNCHANGED;
    if (n.phase == NEXUS_BKR_LOAD_DEVICE) {
        /* Centers of the three source-owned VDP1 controls. The enlarged
         * selection can overlap a neighbour, so choose the nearest center. */
        static const int centers[3][2] = {{268,184},{300,184},{284,200}};
        int best = -1, distance = 0;
        for (int i = 0; i < 3; ++i) {
            int dx = x - centers[i][0], dy = y - centers[i][1];
            int radius = n.device == (unsigned)i ? 13 : 8;
            int d = dx * dx + dy * dy;
            if (dx >= -radius && dx < radius && dy >= -radius && dy < radius &&
                (best < 0 || d < distance)) {
                best = i; distance = d;
            }
        }
        if (best < 0) return NEXUS_BKR_LOAD_UNCHANGED;
        changed = n.device != (unsigned)best;
        n.device = (unsigned)best;
        if (activate) {
            result = nexus_v1_bkr_load_navigation_step(&n, NEXUS_BKR_LOAD_ACCEPT);
            if (result != NEXUS_BKR_LOAD_UNCHANGED) {
                presenter->navigation = n;
                return result;
            }
        }
    } else {
        unsigned device, row;
        if (x >= 26 && x < 134 && y >= 56 && y < 70) {
            device = NEXUS_BKR_DEVICE_INTERNAL; row = 0;
        } else if (x >= 186 && x < 294 && y >= 47 && y < 99) {
            device = NEXUS_BKR_DEVICE_CARTRIDGE; row = (unsigned)(y - 47) / 13U;
        } else return NEXUS_BKR_LOAD_UNCHANGED;
        if (device != n.device && !activate) return NEXUS_BKR_LOAD_UNCHANGED;
        changed = device != n.device ||
            (device == NEXUS_BKR_DEVICE_CARTRIDGE && row != n.cartridge_row);
        n.device = device;
        if (device == NEXUS_BKR_DEVICE_CARTRIDGE) n.cartridge_row = row;
        if (activate) {
            result = nexus_v1_bkr_load_navigation_step(&n, NEXUS_BKR_LOAD_ACCEPT);
            if (result != NEXUS_BKR_LOAD_UNCHANGED) {
                presenter->navigation = n;
                return result;
            }
        }
    }
    presenter->navigation = n;
    return changed ? NEXUS_BKR_LOAD_REDRAW : NEXUS_BKR_LOAD_UNCHANGED;
}

int nexus_v1_bkr_device_presenter_render(const Nexus_V1_BkrDevicePresenter *p,
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_SaturnBkrEntry *internal,
    const Nexus_V1_SaturnBkrEntry *const cartridge[4],
    const uint8_t *menu, size_t menu_size, const uint8_t *rlowfix, size_t rlowfix_size,
    const uint8_t *rhifix, size_t rhifix_size, Nexus_V1_Vdp2SceneGameplayReceipt *receipt)
{
    unsigned im, cm;
    if (receipt) memset(receipt, 0, sizeof(*receipt));
    if (!device_presenter_valid(p) || !device_entry_masks(internal, cartridge, &im, &cm) ||
        im != p->navigation.internal_mask || cm != p->navigation.cartridge_mask ||
        p->navigation.phase == NEXUS_BKR_LOAD_EXIT) return 0;
    if (p->navigation.phase == NEXUS_BKR_LOAD_DEVICE)
        return nexus_v1_bkr_render_device_selection_scene(output, internal, cartridge,
            p->navigation.device, menu, menu_size, rlowfix, rlowfix_size, rhifix, rhifix_size,
            p->palette.displayed_index, p->control_pulse.color, receipt);
    if (p->navigation.device == NEXUS_BKR_DEVICE_INTERNAL) {
        /* An empty internal slot still has a visible label and outline. */
        return nexus_v1_bkr_render_internal_load_scene(output, internal, cartridge,
            menu, menu_size, rlowfix, rlowfix_size, rhifix, rhifix_size,
            p->palette.displayed_index, p->control_pulse.color, receipt);
    }
    return nexus_v1_bkr_render_cartridge_load_scene(output, internal, cartridge,
        p->navigation.cartridge_row, menu, menu_size, rlowfix, rlowfix_size, rhifix, rhifix_size,
        p->palette.displayed_index, p->control_pulse.color, receipt);
}

static int load_presenter_valid(const Nexus_V1_BkrLoadPresenter *p)
{
    Nexus_V1_SaturnBkrLoadCursor source, cursor;
    Nexus_V1_LoadPaletteClock palette;
    Nexus_V1_LoadControlPalettePulse pulse;
    if (!p || !p->valid || !nexus_v1_saturn_bkr_decode_load_cursor(p->control,
            sizeof(p->control), &source)) return 0;
    cursor = p->cursor;
    if (cursor.columns != source.columns || cursor.rows != source.rows ||
        cursor.visible_columns != source.visible_columns || cursor.visible_rows != source.visible_rows ||
        cursor.flags != source.flags || !nexus_v1_saturn_bkr_move_load_cursor(&cursor, NEXUS_BKR_CURSOR_UP))
        return 0;
    palette = p->palette;
    pulse = p->control_pulse;
    return nexus_v1_saturn_bkr_load_palette_clock_step(&palette) >= 0 &&
        nexus_v1_bkr_load_control_palette_step(&pulse);
}

int nexus_v1_bkr_load_presenter_init(Nexus_V1_BkrLoadPresenter *presenter,
    const uint8_t *control, size_t control_size, const Nexus_V1_LoadPaletteClock *palette,
    const Nexus_V1_LoadControlPalettePulse *control_pulse)
{
    Nexus_V1_BkrLoadPresenter p = {0};
    Nexus_V1_SaturnBkrLoadGrid grid;
    if (!presenter || !control || control_size < sizeof(p.control) || !palette ||
        !control_pulse || !nexus_v1_saturn_bkr_decode_load_cursor(control, control_size, &p.cursor))
        return 0;
    memcpy(p.control, control, sizeof(p.control));
    p.palette = *palette;
    p.control_pulse = *control_pulse;
    p.valid = 1;
    if (!load_presenter_valid(&p) || !nexus_v1_saturn_bkr_load_grid_from_cursor(
            p.control, sizeof(p.control), &p.cursor, &grid)) return 0;
    *presenter = p;
    return 1;
}

int nexus_v1_bkr_load_presenter_step(Nexus_V1_BkrLoadPresenter *presenter, int direction)
{
    Nexus_V1_BkrLoadPresenter p;
    if (!load_presenter_valid(presenter) || direction < -1 || direction > NEXUS_BKR_CURSOR_LEFT)
        return 0;
    p = *presenter;
    if ((direction >= 0 && !nexus_v1_saturn_bkr_move_load_cursor(&p.cursor, (unsigned)direction)) ||
        nexus_v1_saturn_bkr_load_palette_clock_step(&p.palette) < 0 ||
        !nexus_v1_bkr_load_control_palette_step(&p.control_pulse) || !load_presenter_valid(&p))
        return 0;
    *presenter = p;
    return 1;
}

int nexus_v1_bkr_load_presenter_render(const Nexus_V1_BkrLoadPresenter *presenter,
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_SaturnBkrEntry *entries, size_t entry_count,
    const uint8_t *menu, size_t menu_size, const uint8_t *rlowfix, size_t rlowfix_size,
    const uint8_t *rhifix, size_t rhifix_size, Nexus_V1_Vdp2SceneGameplayReceipt *receipt)
{
    Nexus_V1_SaturnBkrLoadGrid grid;
    Nexus_V1_SaturnBkrEntry visible[NEXUS_V1_SATURN_BKR_MAX_ENTRIES];
    const Nexus_V1_SaturnBkrLoadCursor *cursor;
    if (receipt) memset(receipt, 0, sizeof(*receipt));
    if (!load_presenter_valid(presenter) || !entries) return 0;
    cursor = &presenter->cursor;
    if (entry_count != cursor->columns * cursor->rows ||
        !nexus_v1_saturn_bkr_load_grid_from_cursor(presenter->control, sizeof(presenter->control),
                                                   cursor, &grid)) return 0;
    for (unsigned row = 0; row < grid.rows; ++row)
        for (unsigned col = 0; col < grid.columns; ++col)
            visible[row * grid.columns + col] = entries[
                (cursor->first_row + row) * cursor->columns + cursor->first_column + col];
    return nexus_v1_bkr_render_load_grid_scene(output, &grid, visible, grid.columns * grid.rows,
        menu, menu_size, rlowfix, rlowfix_size, rhifix, rhifix_size,
        presenter->palette.displayed_index, presenter->control_pulse.color, receipt);
}
