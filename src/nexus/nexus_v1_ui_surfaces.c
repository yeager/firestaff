/* Nexus V1 UI / Title Surface Renderer — implementation
 * =====================================================
 * Loads and blits DM Nexus Saturn UI surfaces and title screens.
 *
 * Source-lock references:
 *   ReDMCSB BLIT.C    — F0132 blit rect (screen blit pipeline)
 *   ReDMCSB PANEL.C   — F0120-F0125 panel element drawing
 *   ReDMCSB CEDTINCK.C — CEDT font/text rendering
 *   Saturn SDK        — VDP1 BITMAP command: pixel format Celdat format
 *   docs/nexus/NEXUS_FILE_CLASSIFICATION.md — TITLE.CG 164 KB, FACE.BIN 44 KB,
 *     STABG.BIN 52 KB, WARNING.BIN 99 KB, GAMEOVER.BIN 101 KB
 *
 * Saturn VDP1 BITMAP surface format:
 *   - Pixel format: 8-bit indexed (CLUT) = palette index per pixel
 *   - Stored as row-major byte array, left-to-right, top-to-bottom
 *   - Row stride = w (no padding, Saturn row stride is w * 1 byte)
 *
 * TITLE.CG on the verified Saturn disc is a 32-byte zero prefix followed by
 * 0x29000 bytes. That payload is exactly 328x1024 packed 4bpp pixels.
 *
 * Failed real-media decodes leave the surface unavailable. Decoded FACE.BIN
 * pixels remain source-owned here; the presentation entry points below still
 * refuse to copy them to a host framebuffer without Saturn placement proof. */

#include "nexus_v1_ui_surfaces.h"
#include "nexus_v1_prs3_decode.h"
#include <limits.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

static uint16_t nexus_ui_read_be16(const uint8_t *data)
{
    return (uint16_t)(((uint16_t)data[0] << 8) | data[1]);
}

static uint32_t nexus_ui_read_be32_u(const uint8_t *data)
{
    return ((uint32_t)data[0] << 24) | ((uint32_t)data[1] << 16) |
           ((uint32_t)data[2] << 8) | data[3];
}

static uint32_t nexus_ui_fnv1a32(const uint8_t *data, size_t size)
{
    uint32_t hash = 2166136261U;
    size_t i;
    for (i = 0U; i < size; ++i) {
        hash ^= data[i];
        hash *= 16777619U;
    }
    return hash;
}

static uint64_t nexus_ui_fnv1a64_append(uint64_t hash,
                                        const uint8_t *data,
                                        size_t size)
{
    size_t i;
    for (i = 0U; i < size; ++i) {
        hash ^= (uint64_t)data[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}

static uint64_t nexus_ui_fnv1a64(const uint8_t *data, size_t size)
{
    return nexus_ui_fnv1a64_append(UINT64_C(14695981039346656037), data, size);
}

static uint64_t nexus_ui_fnv1a64_append_u32(uint64_t hash, uint32_t value)
{
    uint8_t bytes[4];
    int index;

    for (index = 0; index < 4; ++index)
        bytes[index] = (uint8_t)(value >> (index * 8));
    return nexus_ui_fnv1a64_append(hash, bytes, sizeof(bytes));
}

static uint64_t nexus_ui_fnv1a64_append_u64(uint64_t hash, uint64_t value)
{
    uint8_t bytes[8];
    int index;

    for (index = 0; index < 8; ++index)
        bytes[index] = (uint8_t)(value >> (index * 8));
    return nexus_ui_fnv1a64_append(hash, bytes, sizeof(bytes));
}

static uint8_t nexus_ui_expand_5bit(uint16_t value)
{
    /* Saturn video output leaves the low three channel bits clear. */
    return (uint8_t)((value & 31U) << 3U);
}

/* ── Manager lifecycle ──────────────────────────────────────────── */
void nexus_ui_manager_init(Nexus_UI_Manager *mgr) {
    nexus_ui_manager_init_with_debug(mgr, 0);
}

void nexus_ui_manager_init_with_debug(Nexus_UI_Manager *mgr,
                                      int debug_enabled) {
    if (!mgr) return;
    memset(mgr, 0, sizeof(*mgr));
    mgr->debug_enabled = debug_enabled != 0;
}

void nexus_ui_manager_free(Nexus_UI_Manager *mgr) {
    int i;
    if (!mgr) return;
    free(mgr->stabg_panel_maps);
    mgr->stabg_panel_maps = NULL;
    free(mgr->stabg_tiles);
    mgr->stabg_tiles = NULL;
    for (i = 0; i < NEXUS_SURFACE_COUNT; i++) {
        if (mgr->surfaces[i].owns_data && mgr->surfaces[i].data) {
            free(mgr->surfaces[i].data);
            mgr->surfaces[i].data = NULL;
            mgr->surfaces[i].owns_data = 0;
        }
    }
}

/* ── Surface load helper ────────────────────────────────────────── */
int nexus_ui_surface_load(Nexus_UI_Manager *mgr,
    Nexus_UISurfaceType which,
    const uint8_t *data, int data_size,
    int w, int h,
    uint16_t pal_start, uint16_t pal_count,
    const char *source)
{
    Nexus_UI_Surface *surf;
    size_t required_bytes;

    if (!mgr || which >= NEXUS_SURFACE_COUNT) return -1;
    surf = &mgr->surfaces[which];
    if (which == NEXUS_SURFACE_STABG) {
        free(mgr->stabg_panel_maps);
        mgr->stabg_panel_maps = NULL;
        free(mgr->stabg_tiles);
        mgr->stabg_tiles = NULL;
    }

    /* Free previous if owned */
    if (surf->owns_data && surf->data) {
        free(surf->data);
    }
    memset(surf, 0, sizeof(*surf));

    if (!data || data_size < 0 || w <= 0 || h <= 0 ||
        (size_t)w > SIZE_MAX / (size_t)h) {
        if (mgr->debug_enabled) printf("Nexus UI: rejecting invalid surface dimensions %d [%s] (%dx%d)\n",
               which, source ? source : "?", w, h);
        return -1;
    }
    required_bytes = (size_t)w * (size_t)h;
    if ((size_t)data_size < required_bytes) {
        /* Saturn startup media is all-or-nothing. A missing or short source
         * must reach the launch gate instead of becoming a plausible UI. */
        if (mgr->debug_enabled) printf("Nexus UI: rejecting incomplete surface %d [%s] (%d < %zu)\n",
               which, source ? source : "?", data_size, required_bytes);
        return -1;
    }

    surf->w = w; surf->h = h;
    surf->pal_start = pal_start;
    surf->pal_count = pal_count;
    surf->source = source;

    surf->data = (uint8_t *)malloc(w * h);
    if (surf->data) {
        surf->owns_data = 1;
        memcpy(surf->data, data, w * h);
    }

    if (mgr->debug_enabled) printf("Nexus UI: surface %d [%s] loaded %dx%d "
           "(palette %d-%d) own=%d size=%d\n",
           which, source ? source : "?",
           surf->w, surf->h, surf->pal_start, surf->pal_start + surf->pal_count - 1,
           surf->owns_data, data_size);
    return (int)surf->owns_data;
}

int nexus_ui_load_bpk_runtime_surface(Nexus_UI_Manager *mgr,
    Nexus_UISurfaceType which,
    const uint8_t *archive_data, size_t archive_size,
    const Nexus_V1_BpkRuntimeSurfaceHandoff *handoff,
    uint16_t pal_start, uint16_t pal_count,
    const char *source,
    Nexus_UI_BpkImportReceipt *out_receipt)
{
    Nexus_UI_BpkImportReceipt receipt;
    Nexus_V1_BpkSurfaceEntry extracted_surface;
    uint8_t *pixels = NULL;
    size_t written = 0U;
    int extract_status;
    int load_status;

    memset(&receipt, 0, sizeof(receipt));
    if (!mgr || !archive_data || !handoff) {
        if (out_receipt) *out_receipt = receipt;
        return NEXUS_UI_BPK_IMPORT_ERR_NULL;
    }

    receipt.entry_index = handoff->entry_index;
    receipt.payload_offset = handoff->payload_offset;
    receipt.width = (int)handoff->surface.width;
    receipt.height = (int)handoff->surface.height;
    receipt.surface_class = handoff->surface.layout.surface_class;

    if (handoff->status == NEXUS_V1_BPK_SURFACE_HANDOFF_BLOCKED_PRS3) {
        receipt.blocked_prs3 = 1;
        if (out_receipt) *out_receipt = receipt;
        return NEXUS_UI_BPK_IMPORT_ERR_NOT_READY;
    }
    if (handoff->status == NEXUS_V1_BPK_SURFACE_HANDOFF_BLOCKED_TRUNCATED) {
        receipt.blocked_truncated = 1;
        if (out_receipt) *out_receipt = receipt;
        return NEXUS_UI_BPK_IMPORT_ERR_NOT_READY;
    }
    if ((handoff->status != NEXUS_V1_BPK_SURFACE_HANDOFF_READY_STORED &&
         handoff->status != NEXUS_V1_BPK_SURFACE_HANDOFF_READY_DECODED) ||
        !handoff->extractable ||
        handoff->surface.layout.surface_bytes == 0U) {
        receipt.blocked_not_ready = 1;
        if (out_receipt) *out_receipt = receipt;
        return NEXUS_UI_BPK_IMPORT_ERR_NOT_READY;
    }

    pixels = (uint8_t *)malloc(handoff->surface.layout.surface_bytes);
    if (!pixels) {
        if (out_receipt) *out_receipt = receipt;
        return NEXUS_UI_BPK_IMPORT_ERR_LOAD;
    }
    memset(&extracted_surface, 0, sizeof(extracted_surface));
    if (handoff->status == NEXUS_V1_BPK_SURFACE_HANDOFF_READY_DECODED) {
        /* DMWeb, Dungeon Master Nexus > File formats > PRS3 compression. */
        extract_status = nexus_v1_bpk_archive_decode_surface(
            archive_data, archive_size, handoff->entry_index, pixels,
            handoff->surface.layout.surface_bytes, &extracted_surface,
            &written);
        if (extract_status != NEXUS_V1_BPK_DECODE_OK) {
            free(pixels);
            if (out_receipt) *out_receipt = receipt;
            return NEXUS_UI_BPK_IMPORT_ERR_EXTRACT;
        }
    } else {
        extract_status = nexus_v1_bpk_archive_extract_stored_surface(
            archive_data, archive_size, handoff->entry_index, pixels,
            handoff->surface.layout.surface_bytes, &extracted_surface,
            &written);
    }
    if ((handoff->status == NEXUS_V1_BPK_SURFACE_HANDOFF_READY_STORED &&
         extract_status != NEXUS_V1_BPK_EXTRACT_OK) ||
        (handoff->status == NEXUS_V1_BPK_SURFACE_HANDOFF_READY_DECODED &&
         extract_status != NEXUS_V1_BPK_DECODE_OK) ||
        written != handoff->surface.layout.surface_bytes) {
        free(pixels);
        if (out_receipt) *out_receipt = receipt;
        return NEXUS_UI_BPK_IMPORT_ERR_EXTRACT;
    }

    load_status = nexus_ui_surface_load(mgr,
                                        which,
                                        pixels,
                                        (int)written,
                                        (int)extracted_surface.width,
                                        (int)extracted_surface.height,
                                        pal_start,
                                        pal_count,
                                        source ? source : "MENU.BPK");
    free(pixels);
    if (load_status <= 0) {
        if (out_receipt) *out_receipt = receipt;
        return NEXUS_UI_BPK_IMPORT_ERR_LOAD;
    }

    receipt.loaded = 1;
    receipt.bytes_loaded = (uint32_t)written;
    receipt.width = (int)extracted_surface.width;
    receipt.height = (int)extracted_surface.height;
    receipt.surface_class = extracted_surface.layout.surface_class;
    if (out_receipt) *out_receipt = receipt;
    return NEXUS_UI_BPK_IMPORT_OK;
}

const char *nexus_ui_bpk_import_status_name(int status) {
    switch (status) {
    case NEXUS_UI_BPK_IMPORT_OK: return "ok";
    case NEXUS_UI_BPK_IMPORT_ERR_NULL: return "null";
    case NEXUS_UI_BPK_IMPORT_ERR_NOT_READY: return "not-ready";
    case NEXUS_UI_BPK_IMPORT_ERR_EXTRACT: return "extract";
    case NEXUS_UI_BPK_IMPORT_ERR_LOAD: return "load";
    default: return "unknown";
    }
}

int nexus_ui_dgt2_pp_view(const uint8_t *data,
                          size_t data_size,
                          Nexus_UI_Dgt2PpView *out_view)
{
    size_t pixels;
    int width;
    int height;

    if (!data || !out_view || data_size < 6U + 512U ||
        memcmp(data, "PP", 2) != 0) {
        return -1;
    }
    width = (int)nexus_ui_read_be16(data + 2);
    height = (int)nexus_ui_read_be16(data + 4);
    if (width <= 0 || height <= 0 ||
        (size_t)width > SIZE_MAX / (size_t)height) {
        return -1;
    }
    pixels = (size_t)width * (size_t)height;
    if (pixels > data_size - (6U + 512U)) {
        return -1;
    }
    memset(out_view, 0, sizeof(*out_view));
    out_view->clut_bgr555_be = data + 6;
    out_view->pixels = data + 6 + 512;
    out_view->pixel_bytes = pixels;
    out_view->width = width;
    out_view->height = height;
    return 0;
}

int nexus_ui_res_dgt2_pp_view(const uint8_t *data,
                              size_t data_size,
                              uint32_t resource_id,
                              Nexus_UI_Dgt2PpView *out_view)
{
    uint32_t declared_size;
    uint32_t entry_count;
    uint32_t offset = 0U;
    uint32_t next_offset = 0U;
    size_t table_size;
    uint32_t i;
    uint32_t previous_offset = 0U;
    uint32_t selected_index = 0U;
    int selected = 0;

    if (!data || !out_view || data_size < 12U ||
        memcmp(data, "RES*", 4) != 0) {
        return -1;
    }
    declared_size = nexus_ui_read_be32_u(data + 4);
    entry_count = nexus_ui_read_be16(data + 8);
    if (declared_size != data_size || entry_count == 0U ||
        entry_count > (data_size - 12U) / 12U) {
        return -1;
    }
    table_size = 12U + (size_t)entry_count * 12U;
    if (table_size > data_size) {
        return -1;
    }
    /* Retail WARNING/GAMEOVER RES* directories are ordered resource spans.
     * Admit the complete directory before selecting one resource; otherwise
     * a malformed later record could remain invisible to resource zero. */
    for (i = 0U; i < entry_count; ++i) {
        const uint8_t *entry = data + 12U + (size_t)i * 12U;
        uint32_t entry_id;
        uint32_t entry_offset;

        if (memcmp(entry, "DGT2", 4) != 0) {
            return -1;
        }
        entry_id = nexus_ui_read_be32_u(entry + 4);
        entry_offset = nexus_ui_read_be32_u(entry + 8);
        if (entry_offset < table_size ||
            entry_offset > (uint32_t)data_size - 8U ||
            (i > 0U && entry_offset <= previous_offset) ||
            memcmp(data + entry_offset, "DGT2", 4) != 0 ||
            nexus_ui_read_be32_u(data + entry_offset + 4U) != entry_id) {
            return -1;
        }
        if (entry_id == resource_id) {
            offset = entry_offset;
            selected_index = i;
            selected = 1;
        }
        previous_offset = entry_offset;
    }
    if (!selected) {
        return -1;
    }
    if (selected_index + 1U < entry_count) {
        next_offset = nexus_ui_read_be32_u(
            data + 12U + (size_t)(selected_index + 1U) * 12U + 8U);
    } else {
        next_offset = (uint32_t)data_size;
    }
    if (next_offset <= offset || next_offset > data_size ||
        next_offset - offset < 8U) {
        return -1;
    }
    return nexus_ui_dgt2_pp_view(data + offset + 8U,
                                 (size_t)(next_offset - offset - 8U),
                                 out_view);
}

int nexus_ui_dgt2_pp_palette_rgba(const Nexus_UI_Dgt2PpView *view,
                                  uint32_t out_palette[256])
{
    size_t i;
    if (!view || !view->clut_bgr555_be || !out_palette) {
        return -1;
    }
    for (i = 0U; i < 256U; ++i) {
        uint16_t bgr555 = nexus_ui_read_be16(view->clut_bgr555_be + i * 2U);
        /* ST-124 section 6: B4..B0, G4..G0, R4..R0, high to low. */
        uint8_t red = nexus_ui_expand_5bit((uint16_t)(bgr555 & 0x1fU));
        uint8_t green = nexus_ui_expand_5bit((uint16_t)((bgr555 >> 5) & 0x1fU));
        uint8_t blue = nexus_ui_expand_5bit((uint16_t)((bgr555 >> 10) & 0x1fU));
        out_palette[i] = 0xff000000U | ((uint32_t)red << 16) |
                         ((uint32_t)green << 8) | (uint32_t)blue;
    }
    return 0;
}

static int nexus_ui_load_dgt2_pp_surface(Nexus_UI_Manager *mgr,
                                          Nexus_UISurfaceType which,
                                          const Nexus_UI_Dgt2PpView *view,
                                          const char *source)
{
    Nexus_UI_Surface *surface;
    int result;

    if (!mgr || !view || !view->pixels || !view->clut_bgr555_be ||
        view->pixel_bytes > (size_t)INT_MAX) {
        return -1;
    }
    result = nexus_ui_surface_load(mgr, which, view->pixels,
                                   (int)view->pixel_bytes,
                                   view->width, view->height, 0, 0, source);
    if (result <= 0) {
        return result;
    }
    surface = &mgr->surfaces[which];
    if (nexus_ui_dgt2_pp_palette_rgba(view, surface->dgt2_palette_rgba) != 0) {
        nexus_ui_surface_free(mgr, which);
        return -1;
    }
    surface->dgt2_palette_fnv1a32 =
        nexus_ui_fnv1a32(view->clut_bgr555_be, 512U);
    surface->dgt2_palette_loaded = 1;
    return result;
}

/* ── Surface-specific loaders ──────────────────────────────────── */

int nexus_ui_load_title(Nexus_UI_Manager *mgr,
    const uint8_t *data, int data_size,
    const uint32_t *palette)
{
    uint8_t *pixels;
    size_t i;
    (void)palette;
    if (!mgr || !data || data_size != (int)NEXUS_UI_TITLE_CG_BYTES) {
        if (mgr && mgr->debug_enabled) printf("Nexus UI: TITLE.CG requires the verified 328x1024 4bpp layout\n");
        return -1;
    }
    for (i = 0U; i < NEXUS_UI_TITLE_CG_HEADER_BYTES; ++i) {
        if (data[i] != 0U) {
            if (mgr->debug_enabled) printf("Nexus UI: TITLE.CG requires the verified 328x1024 4bpp layout\n");
            return -1;
        }
    }
    pixels = (uint8_t *)malloc((size_t)NEXUS_UI_TITLE_CG_WIDTH *
                               (size_t)NEXUS_UI_TITLE_CG_HEIGHT);
    if (!pixels) return -1;
    for (i = 0U; i < NEXUS_UI_TITLE_CG_PACKED_BYTES; ++i) {
        uint8_t packed = data[NEXUS_UI_TITLE_CG_HEADER_BYTES + i];
        pixels[i * 2U] = (uint8_t)(packed >> 4);
        pixels[i * 2U + 1U] = (uint8_t)(packed & 0x0fU);
    }
    i = (size_t)nexus_ui_surface_load(mgr, NEXUS_SURFACE_TITLE,
                                      pixels,
                                      NEXUS_UI_TITLE_CG_WIDTH *
                                          NEXUS_UI_TITLE_CG_HEIGHT,
                                      NEXUS_UI_TITLE_CG_WIDTH,
                                      NEXUS_UI_TITLE_CG_HEIGHT,
                                      0, 16, "TITLE.CG/4bpp-atlas");
    if ((int)i > 0) {
        mgr->surfaces[NEXUS_SURFACE_TITLE].source_bytes_fnv1a64 =
            nexus_ui_fnv1a64(data, (size_t)data_size);
        mgr->surfaces[NEXUS_SURFACE_TITLE].source_bytes_size =
            (uint32_t)data_size;
    }
    free(pixels);
    return (int)i;
}

/* WARNING.BIN is a RES* directory of DGT2 PP images. Sega's Saturn/32X
 * Graphic References, section 6, defines PP as a 256-entry BGR555 CLUT
 * followed by one byte per pixel. Resource 0 is the initial warning plane. */
int nexus_ui_load_warning(Nexus_UI_Manager *mgr,
    const uint8_t *data, int data_size,
    const uint32_t *palette)
{
    Nexus_UI_Dgt2PpView view;
    (void)palette;
    if (!mgr) return -1;
    if (!data || data_size <= 0 ||
        nexus_ui_res_dgt2_pp_view(data, (size_t)data_size, 0U, &view) != 0) {
        if (mgr->debug_enabled) printf("Nexus UI: WARNING.BIN requires a valid RES* container DGT2 PP image\n");
        return -1;
    }
    if (nexus_ui_load_dgt2_pp_surface(mgr, NEXUS_SURFACE_WARNING,
                                      &view, "WARNING.BIN/DGT2#0") <= 0)
        return -1;
    mgr->surfaces[NEXUS_SURFACE_WARNING].source_bytes_fnv1a64 =
        nexus_ui_fnv1a64(data, (size_t)data_size);
    mgr->surfaces[NEXUS_SURFACE_WARNING].source_bytes_size =
        (uint32_t)data_size;
    return 1;
}

/* GAMEOVER.BIN is a verified RES* DGT2 PP container, not a raw 320x200
 * bitmap. Consume only its documented pixel plane. */
int nexus_ui_load_gameover(Nexus_UI_Manager *mgr,
    const uint8_t *data, int data_size,
    const uint32_t *palette)
{
    Nexus_UI_Dgt2PpView view;
    (void)palette;
    if (!mgr) return -1;
    if (!data || data_size <= 0 ||
        nexus_ui_res_dgt2_pp_view(data, (size_t)data_size, 0U, &view) != 0) {
        if (mgr->debug_enabled) printf("Nexus UI: GAMEOVER.BIN requires a valid RES* container DGT2 PP image\n");
        return -1;
    }
    if (nexus_ui_load_dgt2_pp_surface(mgr, NEXUS_SURFACE_GAMEOVER,
                                      &view, "GAMEOVER.BIN/DGT2#0") <= 0)
        return -1;
    mgr->surfaces[NEXUS_SURFACE_GAMEOVER].source_bytes_fnv1a64 =
        nexus_ui_fnv1a64(data, (size_t)data_size);
    mgr->surfaces[NEXUS_SURFACE_GAMEOVER].source_bytes_size =
        (uint32_t)data_size;
    return 1;
}

static int nexus_ui_read_be32(const uint8_t *p);

int nexus_ui_stabg_stmp_framing_receipt(const uint8_t *data,
                                        int data_size,
                                        Nexus_UI_StabgStmpFraming *out_framing)
{
    uint32_t declared;
    uint32_t dir_off, dir_len, pal_off, pal_len, pix_off, pix_len;
    uint32_t rel[NEXUS_UI_STABG_STMP_MAX_MAPS];
    int map_count = 0;
    uint32_t table_bytes;
    uint32_t max_cell = 0;
    uint32_t expected_next = 0;
    int bounded = 1;
    int i;

    if (!out_framing) return -1;
    memset(out_framing, 0, sizeof(*out_framing));
    if (!data || data_size < 0x20 || memcmp(data, "STMP", 4) != 0) return -1;
    declared = nexus_ui_read_be32(data + 4);
    if (declared != (uint32_t)data_size) return -1;

    dir_off = nexus_ui_read_be32(data + 0x08);
    dir_len = nexus_ui_read_be32(data + 0x0c);
    pal_off = nexus_ui_read_be32(data + 0x10);
    pal_len = nexus_ui_read_be32(data + 0x14);
    pix_off = nexus_ui_read_be32(data + 0x18);
    pix_len = nexus_ui_read_be32(data + 0x1c);
    /* The three region pairs must tile [0x20, EOF) exactly, with a
     * 512-byte (256 x u16) CLUT region. */
    if (dir_off != 0x20U || dir_len < 8U ||
        pal_off != dir_off + dir_len || pal_len != 512U ||
        pix_off != pal_off + pal_len ||
        pix_off + pix_len != (uint32_t)data_size) return -1;

    /* Zero-terminated u32 table of map offsets relative to dir_off. */
    for (;;) {
        uint32_t entry;
        if ((uint64_t)map_count * 4U + 4U > (uint64_t)dir_len) return -1;
        entry = nexus_ui_read_be32(data + dir_off + (uint32_t)map_count * 4U);
        if (entry == 0U) break;
        if (map_count >= NEXUS_UI_STABG_STMP_MAX_MAPS) return -1;
        rel[map_count] = entry;
        ++map_count;
    }
    if (map_count <= 0) return -1;
    table_bytes = (uint32_t)(map_count + 1) * 4U;

    /* The maps form a contiguous run right after the table and fill the
     * directory region exactly. */
    if (rel[0] != table_bytes) return -1;
    for (i = 0; i < map_count; ++i) {
        uint32_t abs_off = dir_off + rel[i];
        int w, h;
        uint32_t cells, j;
        uint32_t struct_bytes;
        if (i > 0 && rel[i] != expected_next) return -1;
        if ((uint64_t)rel[i] + 4U > (uint64_t)dir_len) return -1;
        w = (data[abs_off] << 8) | data[abs_off + 1];
        h = (data[abs_off + 2] << 8) | data[abs_off + 3];
        if (w <= 0 || h <= 0 || w > 1024 || h > 1024) return -1;
        cells = (uint32_t)(w * h);
        struct_bytes = 4U + 2U * cells;
        if ((uint64_t)rel[i] + struct_bytes > (uint64_t)dir_len) return -1;
        for (j = 0; j < cells; ++j) {
            uint32_t cell = (uint32_t)((data[abs_off + 4 + 2 * j] << 8) |
                                       data[abs_off + 5 + 2 * j]);
            if (cell > max_cell) max_cell = cell;
            if ((uint64_t)cell * 2U + 4U > (uint64_t)pix_len) bounded = 0;
        }
        if (i == 0) {
            out_framing->background_cell_w = w;
            out_framing->background_cell_h = h;
        }
        expected_next = rel[i] + struct_bytes;
    }
    if (expected_next != dir_len) return -1;
    if (!bounded) return -1;

    out_framing->valid = 1;
    out_framing->declared_size = declared;
    out_framing->directory_offset = dir_off;
    out_framing->directory_size = dir_len;
    out_framing->palette_offset = pal_off;
    out_framing->palette_size = pal_len;
    out_framing->pixels_offset = pix_off;
    out_framing->pixels_size = pix_len;
    out_framing->map_count = map_count;
    out_framing->max_cell_word_offset = max_cell;
    out_framing->cell_offsets_bounded = 1;
    return 0;
}

int nexus_ui_stabg_dmweb_decode_receipt(const uint8_t *data,
                                        int data_size,
                                        Nexus_UI_StabgDmwebReceipt *out)
{
    uint32_t part1_off, part1_size, part2_off, part2_size;
    uint32_t part3_off, part3_size, cursor;
    uint32_t map_offsets[NEXUS_UI_STABG_DMWEB_MAX_MAPS];
    int map_count = 0;
    int table_terminated = 0;
    int i;

    if (!out) return -1;
    memset(out, 0, sizeof(*out));
    if (!data || data_size < 0x20 || memcmp(data, "STMP", 4) != 0)
        return -1;

    /* DMWeb: DecodeSTABGBIN reads these seven values with its file
     * reader.  The retail STMP header is big-endian, as established by
     * the existing framing receipt. */
    if (nexus_ui_read_be32_u(data + 4) != (uint32_t)data_size)
        return -1;
    part1_off = nexus_ui_read_be32_u(data + 8);
    part1_size = nexus_ui_read_be32_u(data + 12);
    part2_off = nexus_ui_read_be32_u(data + 16);
    part2_size = nexus_ui_read_be32_u(data + 20);
    part3_off = nexus_ui_read_be32_u(data + 24);
    part3_size = nexus_ui_read_be32_u(data + 28);
    if (part1_off < 0x20U || part1_off > (uint32_t)data_size ||
        part1_size > (uint32_t)data_size - part1_off ||
        part2_off > (uint32_t)data_size ||
        part2_size > (uint32_t)data_size - part2_off ||
        part3_off > (uint32_t)data_size ||
        part3_size > (uint32_t)data_size - part3_off ||
        part2_off != part1_off + part1_size ||
        part3_off != part2_off + part2_size || part2_size != 0x200U ||
        part3_off + part3_size != (uint32_t)data_size ||
        part1_size < 8U || (part1_size & 1U) != 0U ||
        part3_size != 791U * 64U)
        return -1;

    /* DMWeb reads a zero-terminated dword offset table before Part 1.
     * Offsets are consumed as file-relative values; its tile dimensions
     * use (TilemapOffset - 48) / 2 as a Part-1 word index. */
    cursor = part1_off;
    while (cursor + 4U <= part2_off &&
           map_count < NEXUS_UI_STABG_DMWEB_MAX_MAPS) {
        uint32_t offset = nexus_ui_read_be32_u(data + cursor);
        cursor += 4U;
        if (offset == 0U) {
            table_terminated = 1;
            break;
        }
        map_offsets[map_count++] = offset;
    }
    if (!table_terminated || map_count == 0 || cursor > part2_off ||
        cursor + 2U > part2_off)
        return -1;

    for (i = 0; i < map_count; ++i) {
        uint32_t word_index;
        uint32_t word_addr;
        uint16_t width, height;
        uint32_t cells, j;
        if (map_offsets[i] < 48U ||
            (map_offsets[i] - 48U) & 1U)
            return -1;
        if (map_offsets[i] - 48U > part2_off - cursor) return -1;
        word_index = (map_offsets[i] - 48U) / 2U;
        word_addr = cursor + word_index * 2U;
        if (part2_off - word_addr < 4U)
            return -1;
        width = nexus_ui_read_be16(data + word_addr);
        height = nexus_ui_read_be16(data + word_addr + 2U);
        cells = (uint32_t)width * (uint32_t)height;
        if (width == 0U || height == 0U ||
            cells > (part2_off - word_addr - 4U) / 2U)
            return -1;
        out->map_offsets[i] = map_offsets[i];
        out->map_widths[i] = width;
        out->map_heights[i] = height;
        out->map_cell_counts[i] = cells;
        if (i == 0) {
            out->first_map_width = width;
            out->first_map_height = height;
        }
        for (j = 0; j < cells; ++j) {
            uint16_t cell = nexus_ui_read_be16(data + word_addr + 4U + j * 2U);
            uint16_t tile = (uint16_t)((cell / 2U) & 0x07ffU);
            if (tile >= 791U) return -1;
            if (tile > out->map_max_tile_indices[i])
                out->map_max_tile_indices[i] = tile;
            if (tile > out->max_tile_index) out->max_tile_index = tile;
            if (((cell / (1U << 14)) & 1U) != 0U)
                ++out->horizontal_flip_count;
            if ((cell & 0x8000U) != 0U) ++out->vertical_flip_bits_seen;
        }
    }
    out->valid = 1;
    out->file_size = (uint32_t)data_size;
    out->part1_offset = part1_off;
    out->part1_size = part1_size;
    out->part2_offset = part2_off;
    out->part2_size = part2_size;
    out->part3_offset = part3_off;
    out->part3_size = part3_size;
    out->map_count = map_count;
    out->tile_count = 791;
    /* DMWeb passes LITTLE_ENDIAN only for LoadSaturnPalette. */
    out->palette_is_little_endian = 1;
    return 0;
}

int nexus_ui_stabg_decode_map(const uint8_t *data,
                                    int data_size, int map_index,
                                    uint8_t *out_pixels,
                                    size_t out_pixel_capacity,
                                    uint16_t *out_palette_le,
                                    Nexus_UI_StabgPixelDecodeReceipt *out)
{
    Nexus_UI_StabgDmwebReceipt receipt;
    uint32_t cursor, map_offset, word_addr, cells;
    uint16_t width, height;
    uint32_t y, x, tile, tile_x, tile_y;

    if (!out) return -1;
    memset(out, 0, sizeof(*out));
    if (!out_pixels || !out_palette_le ||
        nexus_ui_stabg_dmweb_decode_receipt(data, data_size, &receipt) != 0)
        return -1;
    if (map_index < 0 || map_index >= receipt.map_count ||
        receipt.vertical_flip_bits_seen != 0)
        return -1;
    width = receipt.map_widths[map_index];
    height = receipt.map_heights[map_index];
    cells = (uint32_t)width * (uint32_t)height;
    if ((size_t)width * 8U * (size_t)height * 8U > out_pixel_capacity)
        return -1;

    memcpy(out_palette_le, data + receipt.part2_offset, 256U * sizeof(uint16_t));
    cursor = receipt.part1_offset;
    while (cursor + 4U <= receipt.part2_offset &&
           nexus_ui_read_be32_u(data + cursor) != 0U)
        cursor += 4U;
    /* The directory terminator precedes the map dimensions. The receipt
     * parser consumes this dword before resolving DMWeb's map offsets. */
    if (cursor + 4U > receipt.part2_offset) return -1;
    cursor += 4U;
    map_offset = receipt.map_offsets[map_index];
    if (map_offset < 48U || ((map_offset - 48U) & 1U) != 0U) return -1;
    word_addr = cursor + ((map_offset - 48U) / 2U) * 2U;
    if (word_addr + 4U + cells * 2U > receipt.part2_offset) return -1;

    for (y = 0; y < height; ++y) {
        for (x = 0; x < width; ++x) {
            uint16_t cell = nexus_ui_read_be16(data + word_addr + 4U +
                                                (y * width + x) * 2U);
            int hflip = (cell & 0x4000U) != 0;
            tile = (cell / 2U) & 0x07ffU;
            for (tile_y = 0; tile_y < 8U; ++tile_y) {
                for (tile_x = 0; tile_x < 8U; ++tile_x) {
                    uint32_t source_x = hflip ? 7U - tile_x : tile_x;
                    size_t dst = ((size_t)y * 8U + tile_y) * width * 8U +
                                 (size_t)x * 8U + tile_x;
                    out_pixels[dst] = data[receipt.part3_offset + tile * 64U +
                                           tile_y * 8U + source_x];
                }
            }
            if (hflip) ++out->horizontal_flip_count;
        }
    }
    out->valid = 1;
    out->width = width * 8;
    out->height = height * 8;
    out->vertical_flip_bits_seen = receipt.vertical_flip_bits_seen;
    return 0;
}

int nexus_ui_stabg_decode_first_map(const uint8_t *data, int data_size,
                                    uint8_t *out_pixels, size_t out_pixel_capacity,
                                    uint16_t *out_palette_le,
                                    Nexus_UI_StabgPixelDecodeReceipt *out)
{
    return nexus_ui_stabg_decode_map(data, data_size, 0, out_pixels,
                                     out_pixel_capacity, out_palette_le, out);
}

const uint8_t *nexus_ui_stabg_panel_pixels(const Nexus_UI_Manager *mgr,
                                           int map_index)
{
    if (!mgr || !mgr->stabg_panel_maps || map_index < 1 || map_index > 8 ||
        !mgr->surfaces[NEXUS_SURFACE_STABG].data) return NULL;
    return mgr->stabg_panel_maps + (size_t)(map_index - 1) * 64U * 48U;
}

int nexus_ui_stabg_composite_panel_rgba(const Nexus_UI_Manager *mgr,
    int map_index, uint8_t *rgba, size_t capacity, size_t width, size_t height,
    size_t x, size_t y)
{
    const uint8_t *pixels = nexus_ui_stabg_panel_pixels(mgr, map_index);
    const Nexus_UI_Surface *surface;
    size_t row, col;
    if (!pixels || !rgba || width < 64U || height < 48U ||
        width > SIZE_MAX / height || width * height > capacity / 4U ||
        x > width - 64U || y > height - 48U) return 0;
    surface = &mgr->surfaces[NEXUS_SURFACE_STABG];
    if (!surface->source_palette_loaded) return 0;
    for (row = 0; row < 48U; ++row) {
        for (col = 0; col < 64U; ++col) {
            uint8_t index = pixels[row * 64U + col];
            uint16_t color;
            uint8_t *dst;
            if (!index) continue;
            color = surface->source_palette_bgr555[index];
            dst = rgba + ((y + row) * width + x + col) * 4U;
            /* Match VDP2 RGB555 expansion in the Ymir capture compositor. */
            dst[0] = (uint8_t)((color & 31U) << 3U);
            dst[1] = (uint8_t)(((color >> 5U) & 31U) << 3U);
            dst[2] = (uint8_t)(((color >> 10U) & 31U) << 3U);
            dst[3] = 255U;
        }
    }
    return 1;
}

int nexus_ui_stabg_composite_slots_rgba(const Nexus_UI_Manager *mgr,
    const int *map_indices, size_t slot_count, uint8_t *rgba, size_t capacity,
    size_t width, size_t height)
{
    size_t slot;
    if (!mgr || !map_indices || !rgba || slot_count == 0 || slot_count > 4U ||
        width < 8U + slot_count * 64U || height < 48U ||
        width > SIZE_MAX / height || width * height > capacity / 4U ||
        !mgr->surfaces[NEXUS_SURFACE_STABG].source_palette_loaded) return 0;
    /* Validate the entire selection before modifying the destination. */
    for (slot = 0; slot < slot_count; ++slot)
        if (!nexus_ui_stabg_panel_pixels(mgr, map_indices[slot])) return 0;
    for (slot = 0; slot < slot_count; ++slot)
        if (!nexus_ui_stabg_composite_panel_rgba(mgr, map_indices[slot], rgba,
                capacity, width, height, 8U + slot * 64U, 0)) return 0;
    return 1;
}

int nexus_ui_stabg_party_panel_maps(size_t slot_count, int leader_slot,
    int *out_maps, size_t map_capacity)
{
    size_t slot;
    if (!out_maps || slot_count == 0 || slot_count > 4U ||
        map_capacity < slot_count || leader_slot < 0 ||
        (size_t)leader_slot >= slot_count) return 0;
    for (slot = 0; slot < slot_count; ++slot)
        out_maps[slot] = (int)slot + ((int)slot == leader_slot ? 1 : 5);
    return 1;
}

int nexus_ui_stabg_composite_slots_indexed(const Nexus_UI_Manager *mgr,
    const int *map_indices, size_t slot_count, uint8_t *pixels, size_t capacity,
    size_t width, size_t height, uint8_t palette_rgb8[256][3])
{
    uint8_t palette[256][3], occupied[256] = {0};
    int mapping[256];
    const uint8_t *panels[4];
    const Nexus_UI_Surface *surface;
    size_t slot, i, row, col;
    if (!mgr || !map_indices || !pixels || !palette_rgb8 || slot_count == 0 ||
        slot_count > 4U || width < 8U + slot_count * 64U || height < 48U ||
        width > SIZE_MAX / height || width * height > capacity) return 0;
    surface = &mgr->surfaces[NEXUS_SURFACE_STABG];
    if (!surface->source_palette_loaded) return 0;
    for (slot = 0; slot < slot_count; ++slot) {
        panels[slot] = nexus_ui_stabg_panel_pixels(mgr, map_indices[slot]);
        if (!panels[slot]) return 0;
    }
    memcpy(palette, palette_rgb8, sizeof(palette));
    for (i = 0; i < width * height; ++i) occupied[pixels[i]] = 1;
    for (i = 0; i < 256U; ++i) mapping[i] = -1;
    /* Reserve matching colours before reusing unused host palette entries.
     * The destination remains untouched until every source colour fits. */
    for (slot = 0; slot < slot_count; ++slot) {
        for (i = 0; i < 64U * 48U; ++i) {
            unsigned index = panels[slot][i];
            uint16_t color;
            uint8_t rgb[3];
            size_t target;
            if (!index || mapping[index] >= 0) continue;
            color = surface->source_palette_bgr555[index];
            rgb[0] = (uint8_t)((color & 31U) << 3U);
            rgb[1] = (uint8_t)(((color >> 5U) & 31U) << 3U);
            rgb[2] = (uint8_t)(((color >> 10U) & 31U) << 3U);
            for (target = 0; target < 256U; ++target)
                if (memcmp(palette[target], rgb, sizeof(rgb)) == 0) break;
            if (target == 256U) {
                for (target = 0; target < 256U && occupied[target]; ++target) {}
                if (target == 256U) return 0;
                memcpy(palette[target], rgb, sizeof(rgb));
            }
            occupied[target] = 1;
            mapping[index] = (int)target;
        }
    }
    for (slot = 0; slot < slot_count; ++slot)
        for (row = 0; row < 48U; ++row)
            for (col = 0; col < 64U; ++col) {
                unsigned index = panels[slot][row * 64U + col];
                if (index)
                    pixels[row * width + 8U + slot * 64U + col] =
                        (uint8_t)mapping[index];
            }
    memcpy(palette_rgb8, palette, sizeof(palette));
    return 1;
}

/* STABG.BIN has verified source identity, STMP framing, and a DMWeb-derived
 * first-map pixel decode. Materialize only that bounded source surface; the
 * separate Saturn VDP placement/runtime binding remains unavailable. */
int nexus_ui_load_stabg(Nexus_UI_Manager *mgr,
    const uint8_t *data, int data_size,
    const uint32_t *palette)
{
    Nexus_UI_StabgPixelDecodeReceipt receipt;
    Nexus_UI_StabgDmwebReceipt dmweb_receipt;
    Nexus_UI_Surface *surface;
    uint8_t pixels[320U * 168U];
    uint16_t palette_le[256];
    size_t i;

    (void)palette; /* Never substitute the host palette for retail STABG. */
    if (!mgr || !data || data_size <= 0 ||
        nexus_ui_stabg_decode_first_map(data, data_size, pixels,
                                        sizeof(pixels), palette_le,
                                        &receipt) != 0 ||
        !receipt.valid || receipt.width != 320 || receipt.height != 168 ||
        nexus_ui_stabg_dmweb_decode_receipt(data, data_size,
                                            &dmweb_receipt) != 0 ||
        !dmweb_receipt.valid || dmweb_receipt.part2_size != 512U)
        return -1;
    if (nexus_ui_surface_load(mgr, NEXUS_SURFACE_STABG, pixels,
                               (int)sizeof(pixels), receipt.width,
                               receipt.height, 0, 256,
                               "STABG.BIN/STMP#0") <= 0)
        return -1;
    surface = &mgr->surfaces[NEXUS_SURFACE_STABG];
    surface->source_bytes_fnv1a64 =
        nexus_ui_fnv1a64(data, (size_t)data_size);
    surface->source_bytes_size = (uint32_t)data_size;
    for (i = 0U; i < 256U; ++i) {
        uint16_t bgr555 = palette_le[i];
        /* ST-124 section 6: B4..B0, G4..G0, R4..R0, high to low. */
        uint8_t red = nexus_ui_expand_5bit((uint16_t)(bgr555 & 0x1fU));
        uint8_t green = nexus_ui_expand_5bit((uint16_t)((bgr555 >> 5) & 0x1fU));
        uint8_t blue = nexus_ui_expand_5bit((uint16_t)((bgr555 >> 10) & 0x1fU));
        surface->source_palette_bgr555[i] = bgr555;
        surface->source_palette_rgba[i] = 0xff000000U |
            ((uint32_t)red << 16) | ((uint32_t)green << 8) | blue;
    }
    /* Hash source bytes, not the host representation of the decoded words. */
    surface->source_palette_fnv1a32 = nexus_ui_fnv1a32(
        data + dmweb_receipt.part2_offset, dmweb_receipt.part2_size);
    surface->source_palette_loaded = 1;
    free(mgr->stabg_panel_maps);
    mgr->stabg_panel_maps = NULL;
    /* Panel indices are retail-specific. Keep generic STMP decoding available
     * while admitting cached HUD maps only from the catalogued STABG bytes. */
    if (dmweb_receipt.map_count >= 9 && data_size == 53744 &&
        surface->source_bytes_fnv1a64 == UINT64_C(0xe6db639420cb1033)) {
        uint8_t *panels = (uint8_t *)malloc(8U * 64U * 48U);
        int map;
        if (panels) {
            for (map = 1; map <= 8; ++map) {
                Nexus_UI_StabgPixelDecodeReceipt panel;
                if (nexus_ui_stabg_decode_map(data, data_size, map,
                        panels + (size_t)(map - 1) * 64U * 48U, 64U * 48U,
                        palette_le, &panel) != 0 || !panel.valid ||
                    panel.width != 64 || panel.height != 48) break;
            }
            if (map == 9) {
                Nexus_UI_StabgTiles *tiles = malloc(sizeof(*tiles));
                mgr->stabg_panel_maps = panels;
                if (tiles) {
                    memcpy(tiles->tiles, data + dmweb_receipt.part3_offset,
                        sizeof(tiles->tiles));
                    for (map = 1; map <= 8; ++map) {
                        size_t directory_end = dmweb_receipt.part1_offset +
                            ((size_t)dmweb_receipt.map_count + 1U) * 4U;
                        size_t start = directory_end + dmweb_receipt.map_offsets[map] - 48U + 4U;
                        for (size_t cell = 0; cell < 48U; ++cell)
                            tiles->cells[map - 1][cell] = nexus_ui_read_be16(data + start + cell * 2U);
                    }
                    mgr->stabg_tiles = tiles;
                }
            }
            else free(panels);
        }
    }
    return 1;
}

int nexus_ui_load_logobg(Nexus_UI_Manager *mgr,
    const uint8_t *data, int data_size,
    const uint32_t *palette)
{
    Nexus_UI_Surface *surface;
    uint16_t width;
    uint16_t height;
    size_t pixel_bytes;
    size_t expected;
    size_t i;

    (void)palette; /* Never substitute the host palette for retail DG2. */
    if (!mgr || !data || data_size < 6) return -1;
    if (nexus_ui_read_be16(data) != 0x5050U) return -1;
    width = nexus_ui_read_be16(data + 2U);
    height = nexus_ui_read_be16(data + 4U);
    if (width == 0U || height == 0U ||
        (size_t)width > SIZE_MAX / (size_t)height) return -1;
    pixel_bytes = (size_t)width * (size_t)height;
    expected = 6U + 256U * 2U + pixel_bytes;
    if ((size_t)data_size != expected) return -1;
    if (nexus_ui_surface_load(mgr, NEXUS_SURFACE_LOGOBG,
                               data + 6U + 256U * 2U,
                               (int)pixel_bytes, width, height, 0, 256,
                               "LOGOBG.DG2/PP") <= 0)
        return -1;
    surface = &mgr->surfaces[NEXUS_SURFACE_LOGOBG];
    for (i = 0U; i < 256U; ++i) {
        uint16_t bgr555 = nexus_ui_read_be16(data + 6U + i * 2U);
        /* ST-124 section 6: B4..B0, G4..G0, R4..R0, high to low. */
        uint8_t red = nexus_ui_expand_5bit((uint16_t)(bgr555 & 0x1fU));
        uint8_t green = nexus_ui_expand_5bit((uint16_t)((bgr555 >> 5) & 0x1fU));
        uint8_t blue = nexus_ui_expand_5bit((uint16_t)((bgr555 >> 10) & 0x1fU));
        surface->source_palette_bgr555[i] = bgr555;
        surface->source_palette_rgba[i] = 0xff000000U |
            ((uint32_t)red << 16) | ((uint32_t)green << 8) | blue;
    }
    surface->source_palette_fnv1a32 =
        nexus_ui_fnv1a32(data + 6U, 256U * 2U);
    surface->source_palette_loaded = 1;
    surface->source_bytes_fnv1a64 =
        nexus_ui_fnv1a64(data, (size_t)data_size);
    surface->source_bytes_size = (uint32_t)data_size;
    return 1;
}

int nexus_ui_face_full_entry_count(int data_size, int portrait_w, int portrait_h) {
    /* FACE.BIN is a variable-length PRS3 container, not a raw portrait
     * table. Keep this legacy query inert so arbitrary bytes cannot admit a
     * 48x48 surface through an old caller. */
    (void)data_size;
    (void)portrait_w;
    (void)portrait_h;
    return 0;
}

static int nexus_ui_read_be32(const uint8_t *p) {
    if (!p) return 0;
    return ((int)p[0] << 24) |
           ((int)p[1] << 16) |
           ((int)p[2] << 8) |
           (int)p[3];
}

enum {
    NEXUS_UI_FACE_HEADER_BYTES = 56,
    NEXUS_UI_FACE_COMPACT_PREFIX_BYTES = 128,
    NEXUS_UI_FACE_PRS3_HEADER_BYTES = 16,
    NEXUS_UI_FACE_CANONICAL_FRAME_COUNT = 20,
    NEXUS_UI_FACE_CANONICAL_PIXEL_COUNT = 56 * 56
};

static int nexus_ui_face_compact_walk(const uint8_t *data, int data_size,
                                      int wanted_index,
                                      Nexus_UI_FaceCompactRecordDescriptor *out)
{
    size_t cursor = NEXUS_UI_FACE_HEADER_BYTES;
    int index;

    if (out) memset(out, 0, sizeof(*out));
    if (!data || data_size < NEXUS_UI_FACE_HEADER_BYTES ||
        memcmp(data, "FACE", 4) != 0 ||
        nexus_ui_read_be32(data + 4) != data_size ||
        data[8] != 0 || data[9] != NEXUS_UI_FACE_CANONICAL_FRAME_COUNT) {
        return 0;
    }
    for (index = 0; index < NEXUS_UI_FACE_CANONICAL_FRAME_COUNT; ++index) {
        size_t prs3_offset;
        size_t stream_size;
        size_t frame_end;
        if (cursor > (size_t)data_size ||
            (size_t)data_size - cursor < NEXUS_UI_FACE_COMPACT_PREFIX_BYTES +
                                      NEXUS_UI_FACE_PRS3_HEADER_BYTES) {
            return 0;
        }
        prs3_offset = cursor + NEXUS_UI_FACE_COMPACT_PREFIX_BYTES;
        prs3_offset = (prs3_offset + 3U) & ~(size_t)3U;
        if (prs3_offset > (size_t)data_size ||
            (size_t)data_size - prs3_offset < NEXUS_UI_FACE_PRS3_HEADER_BYTES) {
            return 0;
        }
        if (memcmp(data + prs3_offset, "PRS3", 4) != 0 ||
            nexus_ui_read_be32(data + prs3_offset + 4) != 1 ||
            nexus_ui_read_be32(data + prs3_offset + 8) !=
                NEXUS_UI_FACE_CANONICAL_PIXEL_COUNT) {
            return 0;
        }
        stream_size = (size_t)nexus_ui_read_be32(data + prs3_offset + 12);
        if (stream_size == 0 || stream_size > (size_t)data_size - prs3_offset -
                                               NEXUS_UI_FACE_PRS3_HEADER_BYTES) {
            return 0;
        }
        frame_end = prs3_offset + NEXUS_UI_FACE_PRS3_HEADER_BYTES + stream_size;
        if (index == wanted_index && out) {
            out->valid = 1;
            out->face_index = index;
            out->prefix_offset = cursor;
            out->prefix_size = prs3_offset - cursor;
            out->prs3_offset = prs3_offset;
            out->prs3_size = NEXUS_UI_FACE_PRS3_HEADER_BYTES + stream_size;
            out->stream_offset = prs3_offset + NEXUS_UI_FACE_PRS3_HEADER_BYTES;
            out->stream_size = stream_size;
            out->prs3_version = (uint32_t)nexus_ui_read_be32(data + prs3_offset + 4);
            out->declared_pixel_count = NEXUS_UI_FACE_CANONICAL_PIXEL_COUNT;
        }
        cursor = frame_end;
    }
    /* The canonical file has a two-byte zero tail after the final stream.
     * It is container alignment, never PRS3 input or portrait output. */
    return cursor + 2U == (size_t)data_size &&
           data[cursor] == 0U && data[cursor + 1U] == 0U;
}

int nexus_ui_face_layout_detect(const uint8_t *data,
    int data_size,
    Nexus_UI_FaceLayout *out_layout)
{
    Nexus_UI_FaceLayout layout;
    memset(&layout, 0, sizeof(layout));
    if (!data || data_size <= 0) {
        if (out_layout) *out_layout = layout;
        return 0;
    }
    if (nexus_ui_face_compact_walk(data, data_size, -1, NULL)) {
        layout.valid = 1;
        layout.header_size = NEXUS_UI_FACE_HEADER_BYTES;
        layout.entry_count = NEXUS_UI_FACE_CANONICAL_FRAME_COUNT;
        layout.entry_size = 0; /* Frames are variable-length PRS3 spans. */
        layout.portrait_w = 56;
        layout.portrait_h = 56;
        if (out_layout) *out_layout = layout;
        return 1;
    }
    /* No alternate raw-table form is evidenced for retail FACE.BIN. */
    if (out_layout) *out_layout = layout;
    return 0;
}

int nexus_ui_face_compact_record_descriptor(const uint8_t *data,
    int data_size,
    int face_index,
    Nexus_UI_FaceCompactRecordDescriptor *out_descriptor)
{
    if (face_index < 0 || face_index >= NEXUS_UI_FACE_CANONICAL_FRAME_COUNT) {
        if (out_descriptor) memset(out_descriptor, 0, sizeof(*out_descriptor));
        return 0;
    }
    return nexus_ui_face_compact_walk(data, data_size, face_index, out_descriptor);
}

int nexus_ui_face_prs3_corpus_receipt(const uint8_t *data,
                                      int data_size,
                                      Nexus_UI_FacePrs3CorpusReceipt *out_receipt)
{
    Nexus_UI_FacePrs3CorpusReceipt receipt;
    int index;

    if (!out_receipt) return -1;
    memset(&receipt, 0, sizeof(receipt));
    receipt.no_draw_only = 0;
    if (!data || data_size <= 0 ||
        !nexus_ui_face_compact_walk(data, data_size, -1, NULL)) {
        *out_receipt = receipt;
        return 0;
    }
    receipt.source_byte_count = (size_t)data_size;
    receipt.source_bytes_fnv1a64 = nexus_ui_fnv1a64_append(
        UINT64_C(14695981039346656037), data, receipt.source_byte_count);
    receipt.prs3_headers_fnv1a64 = UINT64_C(14695981039346656037);
    receipt.stream_bytes_fnv1a64 = UINT64_C(14695981039346656037);
    for (index = 0; index < NEXUS_UI_FACE_CANONICAL_FRAME_COUNT; ++index) {
        Nexus_UI_FaceCompactRecordDescriptor descriptor;
        if (!nexus_ui_face_compact_record_descriptor(data, data_size, index,
                                                     &descriptor) ||
            !descriptor.valid || descriptor.prs3_offset > (size_t)data_size ||
            descriptor.prs3_size > (size_t)data_size - descriptor.prs3_offset ||
            descriptor.stream_offset > (size_t)data_size ||
            descriptor.stream_size > (size_t)data_size - descriptor.stream_offset) {
            memset(&receipt, 0, sizeof(receipt));
            receipt.no_draw_only = 0;
            *out_receipt = receipt;
            return 0;
        }
        receipt.prs3_headers_fnv1a64 = nexus_ui_fnv1a64_append(
            receipt.prs3_headers_fnv1a64, data + descriptor.prs3_offset,
            NEXUS_UI_FACE_PRS3_HEADER_BYTES);
        receipt.stream_bytes_fnv1a64 = nexus_ui_fnv1a64_append(
            receipt.stream_bytes_fnv1a64, data + descriptor.stream_offset,
            descriptor.stream_size);
        receipt.total_stream_byte_count += descriptor.stream_size;
        receipt.declared_total_pixel_count += descriptor.declared_pixel_count;
        ++receipt.frame_count;
    }
    receipt.valid = receipt.frame_count == NEXUS_UI_FACE_CANONICAL_FRAME_COUNT;
    *out_receipt = receipt;
    return receipt.valid ? 1 : 0;
}

int nexus_ui_face_prs3_capture_target(const uint8_t *data,
                                      int data_size,
                                      int face_index,
                                      int source_hash_verified,
                                      Nexus_UI_FacePrs3CaptureTarget *out_target)
{
    Nexus_UI_FacePrs3CaptureTarget target;

    if (!out_target) return -1;
    memset(&target, 0, sizeof(target));
    target.face_index = -1;
    target.no_draw_only = 0;
    if (!data || data_size <= 0 || !source_hash_verified ||
        !nexus_ui_face_compact_record_descriptor(data, data_size, face_index,
                                                 &target.descriptor) ||
        !target.descriptor.valid ||
        target.descriptor.prefix_offset > (size_t)data_size ||
        (size_t)target.descriptor.prefix_size >
            (size_t)data_size - target.descriptor.prefix_offset ||
        target.descriptor.prs3_offset > (size_t)data_size ||
        target.descriptor.prs3_size >
            (size_t)data_size - target.descriptor.prs3_offset ||
        target.descriptor.stream_offset > (size_t)data_size ||
        target.descriptor.stream_size >
            (size_t)data_size - target.descriptor.stream_offset) {
        *out_target = target;
        return 0;
    }
    target.face_index = face_index;
    target.source_byte_count = (size_t)data_size;
    target.source_bytes_fnv1a64 = nexus_ui_fnv1a64_append(
        UINT64_C(14695981039346656037), data, target.source_byte_count);
    target.prefix_bytes_fnv1a64 = nexus_ui_fnv1a64_append(
        UINT64_C(14695981039346656037),
        data + target.descriptor.prefix_offset, target.descriptor.prefix_size);
    target.prs3_header_fnv1a64 = nexus_ui_fnv1a64_append(
        UINT64_C(14695981039346656037),
        data + target.descriptor.prs3_offset, NEXUS_UI_FACE_PRS3_HEADER_BYTES);
    target.stream_bytes_fnv1a64 = nexus_ui_fnv1a64_append(
        UINT64_C(14695981039346656037),
        data + target.descriptor.stream_offset, target.descriptor.stream_size);
    target.capture_producer_required = 1;
    target.original_saturn_capture_required = 1;
    target.valid = target.source_bytes_fnv1a64 != 0U &&
        target.prefix_bytes_fnv1a64 != 0U &&
        target.prs3_header_fnv1a64 != 0U &&
        target.stream_bytes_fnv1a64 != 0U;
    *out_target = target;
    return target.valid ? 1 : 0;
}

int nexus_ui_face_prs3_capture_campaign(
    const uint8_t *data,
    int data_size,
    int source_hash_verified,
    Nexus_UI_FacePrs3CaptureCampaignReceipt *out_receipt)
{
    Nexus_UI_FacePrs3CaptureCampaignReceipt receipt;
    int index;

    if (!out_receipt) return -1;
    memset(&receipt, 0, sizeof(receipt));
    receipt.no_draw_only = 0;
    if (!data || data_size <= 0 || !source_hash_verified) {
        *out_receipt = receipt;
        return 0;
    }
    receipt.source_byte_count = (size_t)data_size;
    receipt.source_bytes_fnv1a64 = nexus_ui_fnv1a64_append(
        UINT64_C(14695981039346656037), data, receipt.source_byte_count);
    receipt.ordered_target_fnv1a64 = UINT64_C(14695981039346656037);
    receipt.source_lanes_fnv1a64 = UINT64_C(14695981039346656037);
    for (index = 0; index < NEXUS_UI_FACE_CANONICAL_FRAME_COUNT; ++index) {
        Nexus_UI_FacePrs3CaptureTarget target;

        if (nexus_ui_face_prs3_capture_target(data, data_size, index, 1,
                                               &target) != 1 ||
            !target.valid || !target.capture_producer_required ||
            !target.original_saturn_capture_required ||
            target.decoder_permitted || !target.no_draw_only ||
            target.fallback_visuals_permitted) {
            memset(&receipt, 0, sizeof(receipt));
            receipt.no_draw_only = 0;
            *out_receipt = receipt;
            return 0;
        }
        receipt.ordered_target_fnv1a64 = nexus_ui_fnv1a64_append_u32(
            receipt.ordered_target_fnv1a64, (uint32_t)target.face_index);
        receipt.ordered_target_fnv1a64 = nexus_ui_fnv1a64_append_u64(
            receipt.ordered_target_fnv1a64, target.descriptor.prs3_offset);
        receipt.ordered_target_fnv1a64 = nexus_ui_fnv1a64_append_u64(
            receipt.ordered_target_fnv1a64, target.descriptor.stream_size);
        receipt.ordered_target_fnv1a64 = nexus_ui_fnv1a64_append_u64(
            receipt.ordered_target_fnv1a64, target.prs3_header_fnv1a64);
        receipt.source_lanes_fnv1a64 = nexus_ui_fnv1a64_append_u64(
            receipt.source_lanes_fnv1a64, target.prefix_bytes_fnv1a64);
        receipt.source_lanes_fnv1a64 = nexus_ui_fnv1a64_append_u64(
            receipt.source_lanes_fnv1a64, target.stream_bytes_fnv1a64);
        if (receipt.total_stream_byte_count > SIZE_MAX -
            target.descriptor.stream_size) {
            memset(&receipt, 0, sizeof(receipt));
            receipt.no_draw_only = 0;
            *out_receipt = receipt;
            return 0;
        }
        receipt.total_stream_byte_count += target.descriptor.stream_size;
        ++receipt.frame_count;
    }
    receipt.capture_producer_required = 1;
    receipt.original_saturn_capture_required = 1;
    receipt.valid = receipt.frame_count == NEXUS_UI_FACE_CANONICAL_FRAME_COUNT &&
        receipt.source_bytes_fnv1a64 != 0U &&
        receipt.ordered_target_fnv1a64 != UINT64_C(14695981039346656037) &&
        receipt.source_lanes_fnv1a64 != UINT64_C(14695981039346656037) &&
        receipt.total_stream_byte_count != 0U;
    *out_receipt = receipt;
    return receipt.valid ? 1 : 0;
}

int nexus_ui_expand_face_record_48x48(const uint8_t *record_data,
    int record_size,
    uint8_t *out_pixels,
    int out_size,
    Nexus_UI_FaceRecordDecodeInfo *out_info)
{
    Nexus_UI_FaceRecordDecodeInfo info;
    memset(&info, 0, sizeof(info));
    info.kind = NEXUS_UI_FACE_RECORD_NONE;
    info.source_size = record_size;
    if (!out_pixels || out_size <= 0) {
        if (out_info) *out_info = info;
        return -1;
    }
    if (!record_data || record_size <= 0) {
        if (out_info) *out_info = info;
        return 0;
    }
    if (record_size >= NEXUS_UI_FACE_PRS3_HEADER_BYTES &&
        memcmp(record_data, "PRS3", 4) == 0) {
        Nexus_V1_Prs3Header hdr;
        if (nexus_v1_prs3_parse_header(record_data, record_size, &hdr) &&
            (int)hdr.uncompressed_size <= out_size) {
            Nexus_V1_Prs3DecodeResult dr = nexus_v1_prs3_decompress(
                hdr.stream, (int)hdr.compressed_size,
                out_pixels, out_size, (int)hdr.uncompressed_size);
            if (dr.success) {
                info.kind = NEXUS_UI_FACE_RECORD_PRS3_DECODED;
                if (out_info) *out_info = info;
                return 1;
            }
        }
        info.kind = NEXUS_UI_FACE_RECORD_PRS3_UNPROVEN;
        if (out_info) *out_info = info;
        return 0;
    }
    if (out_info) *out_info = info;
    return 0;
}

int nexus_ui_load_face_record(Nexus_UI_Manager *mgr,
    const uint8_t *record_data,
    int record_size,
    int face_index,
    int portrait_w,
    int portrait_h,
    const uint32_t *palette)
{
    enum {
        face_palette_bytes = 128,
        face_prs3_header_bytes = 16,
        face_width = 56,
        face_height = 56,
        face_palette_count = 64,
        face_pixel_count = face_width * face_height
    };
    Nexus_V1_Prs3Header header;
    uint8_t pixels[face_pixel_count];
    size_t prs3_offset = 0U;
    Nexus_UI_Surface *surface;
    int found = 0;
    int i;

    (void)palette;
    if (!mgr || !record_data || record_size <= face_palette_bytes ||
        face_index < 0 || face_index >= 20 ||
        portrait_w != face_width || portrait_h != face_height) {
        return -1;
    }

    /* The compact retail record has 128 palette bytes followed by up to
     * three alignment bytes before the PRS3 header.  Accept only the exact
     * bounded header position; arbitrary raw 48x48 tables remain rejected. */
    for (i = 0; i < 4; ++i) {
        size_t candidate = (size_t)face_palette_bytes + (size_t)i;
        if (candidate + face_prs3_header_bytes <= (size_t)record_size &&
            memcmp(record_data + candidate, "PRS3", 4) == 0) {
            prs3_offset = candidate;
            found = 1;
            break;
        }
    }
    if (!found || !nexus_v1_prs3_parse_header(
                       record_data + prs3_offset,
                       record_size - (int)prs3_offset, &header) ||
        header.uncompressed_size != (uint32_t)face_pixel_count) {
        return -1;
    }
    {
        Nexus_V1_Prs3DecodeResult decoded = nexus_v1_prs3_decompress(
            header.stream, (int)header.compressed_size, pixels,
            (int)sizeof(pixels), (int)header.uncompressed_size);
        if (!decoded.success || decoded.bytes_produced != face_pixel_count)
            return -1;
    }
    for (i = 0; i < face_pixel_count; ++i) {
        if (pixels[i] >= face_palette_count) return -1;
    }
    if (nexus_ui_surface_load(
            mgr, (Nexus_UISurfaceType)(NEXUS_SURFACE_FACE0 + face_index),
            pixels, (int)sizeof(pixels), face_width, face_height, 0,
            face_palette_count, "FACE.BIN") < 0) {
        return -1;
    }
    surface = &mgr->surfaces[NEXUS_SURFACE_FACE0 + face_index];
    for (i = 0; i < face_palette_count; ++i) {
        uint16_t bgr555 = nexus_ui_read_be16(record_data + i * 2);
        uint8_t red = nexus_ui_expand_5bit((uint16_t)(bgr555 & 0x1fU));
        uint8_t green = nexus_ui_expand_5bit(
            (uint16_t)((bgr555 >> 5) & 0x1fU));
        uint8_t blue = nexus_ui_expand_5bit(
            (uint16_t)((bgr555 >> 10) & 0x1fU));
        surface->source_palette_bgr555[i] = bgr555;
        surface->source_palette_rgba[i] = 0xff000000U |
            ((uint32_t)red << 16) | ((uint32_t)green << 8) | blue;
    }
    surface->source_palette_fnv1a32 = nexus_ui_fnv1a32(
        record_data, face_palette_bytes);
    surface->source_palette_loaded = 1;
    return 1;
}

/* Legacy raw-face helper. DMWeb's retail FACE.BIN is a compact PRS3
 * container; no raw portrait geometry or palette lane is authenticated.
 * Keep this API fail-closed rather than copying arbitrary bytes into a UI
 * surface. */
int nexus_ui_load_faces(Nexus_UI_Manager *mgr,
    const uint8_t *data, int data_of_face,
    int data_size, int face_index,
    int portrait_w, int portrait_h,
    const uint32_t *palette)
{
    (void)mgr;
    (void)data;
    (void)data_of_face;
    (void)data_size;
    (void)face_index;
    (void)portrait_w;
    (void)portrait_h;
    (void)palette;
    return -1;
}

void nexus_ui_surface_free(Nexus_UI_Manager *mgr,
    Nexus_UISurfaceType which)
{
    if (!mgr || which >= NEXUS_SURFACE_COUNT) return;
    if (which == NEXUS_SURFACE_STABG) {
        free(mgr->stabg_panel_maps);
        mgr->stabg_panel_maps = NULL;
        free(mgr->stabg_tiles);
        mgr->stabg_tiles = NULL;
    }
    if (mgr->surfaces[which].owns_data
        && mgr->surfaces[which].data) {
        free(mgr->surfaces[which].data);
    }
    memset(&mgr->surfaces[which], 0, sizeof(Nexus_UI_Surface));
}

/* ── Blit primitives ─────────────────────────────────────────────── */

/* Source-lock boundary only. ReDMCSB BLIT.C F0132 describes a copy
 * primitive, but it does not prove Nexus Saturn VDP1/VDP2 command order,
 * CLUT bank or destination. Never expose that host copy as production art. */
void nexus_ui_blit_surface(const Nexus_UI_Surface *surf,
    uint8_t *fb, int fb_w, int fb_h, int dx, int dy)
{
    (void)surf;
    (void)fb;
    (void)fb_w;
    (void)fb_h;
    (void)dx;
    (void)dy;
}

/* Same source-study boundary with optional horizontal flip. */
void nexus_ui_blit_surface_flip(const Nexus_UI_Surface *surf,
    uint8_t *fb, int fb_w, int fb_h,
    int dx, int dy, int flip_h)
{
    (void)surf;
    (void)fb;
    (void)fb_w;
    (void)fb_h;
    (void)dx;
    (void)dy;
    (void)flip_h;
}

/* ── Convenience render wrappers ─────────────────────────────── */
/* These helpers intentionally remain no-draw.  The loaders retain real
 * source pixels for inspection, but a host framebuffer copy would invent the
 * Saturn VDP1/VDP2 command, palette-bank, and destination ownership that is
 * still absent from the capture.  Keep the low-level blit utility available
 * to isolated format tests; production presentation must use a future
 * source-bound Saturn handoff. */
void nexus_ui_render_title(const Nexus_UI_Manager *mgr,
    uint8_t *fb, int fb_w, int fb_h)
{
    (void)mgr;
    (void)fb;
    (void)fb_w;
    (void)fb_h;
}

void nexus_ui_render_warning(const Nexus_UI_Manager *mgr,
    uint8_t *fb, int fb_w, int fb_h)
{
    (void)mgr;
    (void)fb;
    (void)fb_w;
    (void)fb_h;
}

void nexus_ui_render_gameover(const Nexus_UI_Manager *mgr,
    uint8_t *fb, int fb_w, int fb_h)
{
    (void)mgr;
    (void)fb;
    (void)fb_w;
    (void)fb_h;
}

void nexus_ui_render_stabg(const Nexus_UI_Manager *mgr,
    uint8_t *fb, int fb_w, int fb_h, int dest_x, int dest_y)
{
    (void)mgr;
    (void)fb;
    (void)fb_w;
    (void)fb_h;
    (void)dest_x;
    (void)dest_y;
}

void nexus_ui_render_portrait(const Nexus_UI_Manager *mgr,
    int portrait_index, uint8_t *fb, int fb_w, int fb_h,
    int dest_x, int dest_y, int flip_h)
{
    (void)mgr;
    (void)portrait_index;
    (void)fb;
    (void)fb_w;
    (void)fb_h;
    (void)dest_x;
    (void)dest_y;
    (void)flip_h;
}

/* ── Palette remap ─────────────────────────────────────────────── */
void nexus_ui_surface_remap_pal(Nexus_UI_Surface *surf,
    uint8_t new_pal_start)
{
    /* A palette-bank remap is a Saturn upload/composition decision, not a
     * safe host-side pixel edit. Preserve the source receipt unchanged. */
    (void)surf;
    (void)new_pal_start;
}

/* Retained source-study API; no host-side brightness mutation. */
void nexus_ui_surface_darken(Nexus_UI_Surface *surf, float factor) {
    (void)surf;
    (void)factor;
}

#if defined(__GNUC__) && !defined(__clang__)
/* suppress unused parameter warnings */
#pragma GCC diagnostic ignored "-Wunused-parameter"
#endif
