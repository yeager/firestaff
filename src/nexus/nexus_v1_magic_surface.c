#include "nexus_v1_magic_surface.h"
#include "nexus_v1_bpk_archive.h"
#include "nexus_v1_vdp1_ymir_stepper_internal.h"

#include <string.h>
#include <stdlib.h>

int nexus_v1_magic_ring_hit(int x, int y, unsigned *selection)
{
    /* Centers of the 16x14 ring sprites in the paired Ymir command traces.
     * The eight-pixel radius and rejection of ties are host input policy. */
    static const int centers[8][2] = {
        {285, 79}, {297, 85}, {303, 97}, {297, 109},
        {285, 115}, {273, 109}, {267, 97}, {273, 85}
    };
    unsigned best = 65U, index = 0, i;
    int tied = 0;
    if (!selection || x < 0 || x >= 320 || y < 0 || y >= 224) return 0;
    for (i = 0; i < 8U; ++i) {
        int dx = x - centers[i][0], dy = y - centers[i][1];
        unsigned distance = (unsigned)(dx * dx + dy * dy);
        if (distance < best) {
            best = distance;
            index = i;
            tied = 0;
        } else if (distance == best) {
            tied = 1;
        }
    }
    if (best > 64U || tied) return 0;
    *selection = index;
    return 1;
}

static int magic_menu_verified(const uint8_t *menu, size_t menu_size)
{
    /* Japanese MENU.BPK SHA-256 740ab2a864f04b89… . The runtime FNV
     * receipt follows nexus_v1_bpk_load_panel_base. See
     * docs/nexus/nexus_magic.md for the source and capture limits. */
    uint64_t hash = UINT64_C(14695981039346656037);
    size_t i;
    if (!menu || menu_size != 89060U) return 0;
    for (i = 0; i < menu_size; ++i) {
        hash ^= menu[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash == UINT64_C(0x1168fc3639471580);
}

static int magic_surface_decode_entry(const uint8_t *menu, size_t menu_size,
    unsigned entry, uint8_t *pixels, size_t capacity)
{
    uint8_t decoded[NEXUS_V1_MAGIC_SURFACE_BYTES];
    Nexus_V1_BpkSurfaceEntry surface;
    size_t written = 0;
    if (!pixels || capacity < sizeof(decoded) || !magic_menu_verified(menu, menu_size)) return 0;
    if (nexus_v1_bpk_archive_decode_surface(menu, menu_size, entry,
            decoded, sizeof(decoded), &surface, &written) != NEXUS_V1_BPK_DECODE_OK ||
        surface.width != NEXUS_V1_MAGIC_SURFACE_WIDTH ||
        surface.height != NEXUS_V1_MAGIC_SURFACE_HEIGHT ||
        surface.layout.surface_class != NEXUS_V1_BPK_SURFACE_INDEXED_8BPP ||
        written != sizeof(decoded)) return 0;
    memcpy(pixels, decoded, sizeof(decoded));
    return 1;
}

int nexus_v1_magic_surface_decode(const uint8_t *menu, size_t menu_size,
    unsigned selection, uint8_t *pixels, size_t capacity)
{
    if (selection >= 6U) return 0;
    return magic_surface_decode_entry(menu, menu_size, 107U + selection, pixels, capacity);
}

int nexus_v1_magic_ring_surface_decode(const uint8_t *menu, size_t menu_size,
    unsigned slot, uint8_t *pixels, size_t capacity)
{
    /* Paired Ymir commands 79..85 and 88 identify these exact PRS3
     * entries in the Japanese retail spell ring. */
    static const unsigned entries[8] = {107U, 108U, 109U, 110U, 111U, 112U, 125U, 99U};
    if (slot >= 8U) return 0;
    return magic_surface_decode_entry(menu, menu_size, entries[slot], pixels, capacity);
}

static uint16_t magic_bus_word(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8U) | p[1]);
}

int nexus_v1_magic_label_upload(const uint8_t *menu, size_t menu_size,
    uint8_t *vram, size_t vram_size, const uint8_t *cram, size_t cram_size,
    const uint8_t *registers, size_t registers_size)
{
    uint8_t pixels[56U * 24U];
    Nexus_V1_BpkSurfaceEntry surface;
    size_t written = 0, x, y;
    if (!vram || vram_size != 0x80000U || !cram || cram_size != 4096U ||
        !registers || registers_size < 0x120U || !magic_menu_verified(menu, menu_size) ||
        magic_bus_word(registers) != 0x8000U || !(magic_bus_word(registers + 0x20U) & 1U) ||
        magic_bus_word(registers + 0x28U) != 0x1013U ||
        magic_bus_word(registers + 0x3cU) != 0U ||
        nexus_v1_bpk_archive_decode_surface(menu, menu_size, 64U, pixels, sizeof(pixels),
            &surface, &written) != NEXUS_V1_BPK_DECODE_OK ||
        surface.width != 56U || surface.height != 24U ||
        surface.layout.surface_class != NEXUS_V1_BPK_SURFACE_INDEXED_8BPP ||
        written != sizeof(pixels)) return 0;
    for (y = 0; y < 24U; ++y) for (x = 0; x < 56U; ++x) {
        uint8_t pixel = pixels[y * 56U + x];
        uint8_t old = vram[(125U + y) * 512U + 256U + x];
        if ((old && old != pixel) || (pixel &&
            memcmp(cram + (size_t)pixel * 2U, menu + menu_size - 512U + (size_t)pixel * 2U, 2U)))
            return 0;
    }
    for (y = 0; y < 24U; ++y)
        memcpy(vram + (125U + y) * 512U + 256U, pixels + y * 56U, 56U);
    return 1;
}

static int magic_palette(
    const uint8_t *menu, size_t menu_size, unsigned selection,
    const uint8_t *cram, size_t cram_size,
    const uint8_t *registers, size_t registers_size,
    uint16_t *palette, size_t palette_count, int ring)
{
    uint8_t pixels[NEXUS_V1_MAGIC_SURFACE_BYTES];
    uint16_t source[NEXUS_V1_BPK_PALT_ENTRY_COUNT], joined[256] = {0};
    uint64_t hash;
    size_t i;
    if (!cram || cram_size != 0x1000U || !registers || registers_size < 0x120U ||
        !palette || palette_count < 256U ||
        magic_bus_word(registers) != 0x8000U ||
        magic_bus_word(registers + 0x0eU) != 0x0300U ||
        magic_bus_word(registers + 0xe0U) != 0x1536U ||
        magic_bus_word(registers + 0xe6U) != 0U ||
        !(ring ? nexus_v1_magic_ring_surface_decode(menu, menu_size, selection, pixels, sizeof(pixels))
               : nexus_v1_magic_surface_decode(menu, menu_size, selection, pixels, sizeof(pixels))) ||
        nexus_v1_bpk_archive_copy_palette_words_be16(menu, menu_size, source, &hash) != 0)
        return 0;
    for (i = 0; i < sizeof(pixels); ++i) {
        unsigned index = pixels[i];
        if (!index) continue;
        if (magic_bus_word(cram + index * 2U) != source[index]) return 0;
        joined[index] = source[index];
    }
    memcpy(palette, joined, sizeof(joined));
    return 1;
}

int nexus_v1_magic_surface_palette(
    const uint8_t *menu, size_t menu_size, unsigned selection,
    const uint8_t *cram, size_t cram_size,
    const uint8_t *registers, size_t registers_size,
    uint16_t *palette, size_t palette_count)
{
    return magic_palette(menu, menu_size, selection, cram, cram_size, registers,
        registers_size, palette, palette_count, 0);
}

int nexus_v1_magic_ring_surface_palette(
    const uint8_t *menu, size_t menu_size, unsigned slot,
    const uint8_t *cram, size_t cram_size,
    const uint8_t *registers, size_t registers_size,
    uint16_t *palette, size_t palette_count)
{
    return magic_palette(menu, menu_size, slot, cram, cram_size, registers,
        registers_size, palette, palette_count, 1);
}

static int magic_rasterize(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const uint8_t *menu, size_t menu_size, unsigned selection,
    const uint8_t *command_bus, size_t command_size,
    const uint8_t *vram_bus, size_t vram_size,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_Vdp1YmirCaptureReceipt *receipt, int ring)
{
    uint8_t pixels[NEXUS_V1_MAGIC_SURFACE_BYTES], command[32];
    Nexus_V1_Vdp1YmirCaptureInput input = {0};
    size_t i, source;
    if (!receipt) return 0;
    memset(receipt, 0, sizeof(*receipt));
    if (!surface || !command_bus || command_size != sizeof(command) ||
        !vram_bus || vram_size != 0x80000U || !state || !state->state_verified ||
        !state->single_density || magic_bus_word(command_bus) != 0x1501U ||
        magic_bus_word(command_bus + 4U) != 0x00a0U ||
        magic_bus_word(command_bus + 6U) != 0x6000U ||
        magic_bus_word(command_bus + 10U) != 0x020eU) return 0;
    source = (size_t)magic_bus_word(command_bus + 8U) * 8U;
    if (source > vram_size || sizeof(pixels) > vram_size - source ||
        !(ring ? nexus_v1_magic_ring_surface_decode(menu, menu_size, selection, pixels, sizeof(pixels))
               : nexus_v1_magic_surface_decode(menu, menu_size, selection, pixels, sizeof(pixels))) ||
        memcmp(vram_bus + source, pixels, sizeof(pixels))) return 0;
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

int nexus_v1_magic_surface_rasterize(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const uint8_t *menu, size_t menu_size, unsigned selection,
    const uint8_t *command_bus, size_t command_size,
    const uint8_t *vram_bus, size_t vram_size,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_Vdp1YmirCaptureReceipt *receipt)
{
    return magic_rasterize(surface, menu, menu_size, selection, command_bus,
        command_size, vram_bus, vram_size, state, receipt, 0);
}

int nexus_v1_magic_ring_surface_rasterize(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const uint8_t *menu, size_t menu_size, unsigned slot,
    const uint8_t *command_bus, size_t command_size,
    const uint8_t *vram_bus, size_t vram_size,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_Vdp1YmirCaptureReceipt *receipt)
{
    return magic_rasterize(surface, menu, menu_size, slot, command_bus,
        command_size, vram_bus, vram_size, state, receipt, 1);
}

static void magic_command_word(uint8_t *command, unsigned word, uint16_t value)
{
    command[word * 2U] = (uint8_t)value;
    command[word * 2U + 1U] = (uint8_t)(value >> 8U);
}

static int magic_ring_compose_at(
    Nexus_V1_SceneVdp1WordSurface *output, Nexus_V1_SceneVdp1WordSurface *scratch,
    const uint8_t *menu, size_t menu_size, unsigned selection, uint16_t first_command,
    const uint8_t (*decoded)[NEXUS_V1_MAGIC_SURFACE_BYTES])
{
    /* Origins and source words from the paired Japanese retail command
     * traces. CMDSRCA remains a source receipt; the stepper reads the
     * authenticated decoded pixels directly. */
    static const uint16_t origins[8][3] = {
        {277, 71, 0xd1a8}, {289, 77, 0xd170}, {295, 89, 0xd138}, {289, 101, 0xd100},
        {277, 107, 0xd0c8}, {265, 101, 0xd090}, {259, 89, 0xcdb8}, {265, 77, 0xd368}
    };
    unsigned draw, slot = 0;
    if (!output || !scratch || output == scratch || !menu || selection >= 6U ||
        first_command > UINT16_MAX - 10u)
        return 0;
    *scratch = *output;
    for (draw = 0; draw < 8U; ++draw) {
        uint8_t pixels[NEXUS_V1_MAGIC_SURFACE_BYTES], command[32] = {0};
        const uint8_t *source_pixels;
        Nexus_V1_Vdp1YmirCaptureInput input = {0};
        Nexus_V1_Vdp1YmirCaptureReceipt receipt;
        unsigned x, y, extent;
        if (draw == 7U) slot = selection;
        else if (slot == selection) ++slot;
        if (decoded) source_pixels = decoded[slot];
        else {
            if (!nexus_v1_magic_ring_surface_decode(menu, menu_size, slot, pixels, sizeof(pixels)))
                return 0;
            source_pixels = pixels;
        }
        x = origins[slot][0];
        y = origins[slot][1];
        extent = 16U;
        if (draw == 7U) {
            x -= 4U;
            y -= 4U;
            extent = 24U;
        }
        /* The shared stepper takes host little-endian command words. */
        magic_command_word(command, 0, 0x1501U);
        magic_command_word(command, 2, 0x00a0U);
        magic_command_word(command, 3, 0x6000U);
        magic_command_word(command, 4, origins[slot][2]);
        magic_command_word(command, 5, 0x020eU);
        magic_command_word(command, 6, (uint16_t)x);
        magic_command_word(command, 7, (uint16_t)y);
        magic_command_word(command, 8, (uint16_t)extent);
        magic_command_word(command, 9, (uint16_t)extent);
        input.command = command;
        input.command_size = sizeof(command);
        input.texture_bytes = source_pixels;
        input.texture_size = sizeof(pixels);
        input.source_image_join_verified = 1;
        input.command_index = (uint16_t)(first_command + (draw == 7U ? 9U : draw));
        input.local_origin_verified = 1;
        input.system_clip_verified = 1;
        input.sys_clip_h = 319;
        input.sys_clip_v = 223;
        input.single_density_verified = 1;
        if (!nexus_v1_vdp1_ymir_rasterize_source_mode4_scaled_scratch(scratch, &input, &receipt))
            return 0;
        ++slot;
    }
    /* Preserve scene pixels owned by commands submitted after the ring.
     * The caller must bind both surfaces to the same command list. */
    for (size_t p = 0; p < NEXUS_FB_W * NEXUS_FB_H; ++p) {
        uint16_t previous = output->command_owner[p], current = scratch->command_owner[p];
        if (previous != NEXUS_V1_VDP1_YMIR_CAPTURE_NO_OWNER &&
            current != NEXUS_V1_VDP1_YMIR_CAPTURE_NO_OWNER && previous > current) {
            scratch->words[p] = output->words[p];
            scratch->command_owner[p] = previous;
        }
    }
    *output = *scratch;
    return 1;
}

int nexus_v1_magic_ring_compose_at(
    Nexus_V1_SceneVdp1WordSurface *output, Nexus_V1_SceneVdp1WordSurface *scratch,
    const uint8_t *menu, size_t menu_size, unsigned selection, uint16_t first_command)
{
    return magic_ring_compose_at(output, scratch, menu, menu_size, selection, first_command, NULL);
}

#define MAGIC_MENU_BYTES 89060U
struct Nexus_V1_MagicRingRenderCache {
    uint8_t menu[MAGIC_MENU_BYTES], cram[4096], registers[0x120];
    uint8_t decoded[8][NEXUS_V1_MAGIC_SURFACE_BYTES];
    int valid;
};

Nexus_V1_MagicRingRenderCache *nexus_v1_magic_ring_render_cache_create(void)
{
    return calloc(1, sizeof(Nexus_V1_MagicRingRenderCache));
}

void nexus_v1_magic_ring_render_cache_destroy(Nexus_V1_MagicRingRenderCache *cache)
{
    free(cache);
}

int nexus_v1_magic_ring_render_cached(Nexus_V1_MagicRingRenderCache *cache,
    Nexus_V1_SceneVdp1WordSurface *output, Nexus_V1_SceneVdp1WordSurface *scratch,
    const Nexus_V1_MagicRingOverlay *ring, const uint8_t *cram, size_t cram_size,
    const uint8_t *registers, size_t registers_size, uint16_t first_command)
{
    uint8_t decoded[8][NEXUS_V1_MAGIC_SURFACE_BYTES];
    uint16_t palette[256];
    int same_menu;
    if (!cache || !output || !scratch || output == scratch || !ring ||
        !ring->after_scene_verified || ring->selection >= 6U || !ring->menu ||
        ring->menu_size != MAGIC_MENU_BYTES || !cram || cram_size != sizeof(cache->cram) ||
        !registers || registers_size < sizeof(cache->registers)) return 0;
    same_menu = cache->valid && !memcmp(cache->menu, ring->menu, sizeof(cache->menu));
    if (!same_menu || memcmp(cache->cram, cram, sizeof(cache->cram)) ||
        memcmp(cache->registers, registers, sizeof(cache->registers))) {
        for (unsigned slot = 0; slot < 8U; ++slot) {
            if ((!same_menu && !nexus_v1_magic_ring_surface_decode(ring->menu, ring->menu_size,
                    slot, decoded[slot], sizeof(decoded[slot]))) ||
                !nexus_v1_magic_ring_surface_palette(ring->menu, ring->menu_size, slot,
                    cram, cram_size, registers, registers_size, palette, 256)) return 0;
        }
        if (!same_menu) {
            memcpy(cache->menu, ring->menu, sizeof(cache->menu));
            memcpy(cache->decoded, decoded, sizeof(decoded));
        }
        memcpy(cache->cram, cram, sizeof(cache->cram));
        memcpy(cache->registers, registers, sizeof(cache->registers));
        cache->valid = 1;
    }
    return magic_ring_compose_at(output, scratch, cache->menu, sizeof(cache->menu),
        ring->selection, first_command, cache->decoded);
}

int nexus_v1_magic_ring_compose(
    Nexus_V1_SceneVdp1WordSurface *output, Nexus_V1_SceneVdp1WordSurface *scratch,
    const uint8_t *menu, size_t menu_size, unsigned selection)
{
    return nexus_v1_magic_ring_compose_at(output, scratch, menu, menu_size, selection, 79);
}
