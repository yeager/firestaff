#include "nexus_v1_hud_scene.h"
#include "nexus_v1_face_bin.h"
#include "nexus_v1_stabg_nbg2.h"
#include "nexus_v1_magic_surface.h"

#include <stdlib.h>
#include <string.h>

int nexus_v1_hud_scene_upload_party_faces(const Nexus_V1_ChampionPool *pool,
    const uint8_t *face_data, int face_size, uint8_t *vram, unsigned vram_size,
    uint8_t *cram, unsigned cram_size)
{
    Nexus_V1_FaceBinHeader header;
    int indices[NEXUS_MAX_PARTY];
    if (!nexus_v1_champion_party_renderable(pool) ||
        !nexus_v1_face_bin_parse_header(face_data, face_size, &header)) return 0;
    for (int slot = 0; slot < pool->party_count; ++slot)
        indices[slot] = pool->champions[pool->party[slot]].portrait_index;
    return nexus_v1_face_bin_upload_party(face_data, face_size, &header, indices,
        (unsigned)pool->party_count, vram, vram_size, cram, cram_size);
}

static int validate_stat_bars(const Nexus_UI_Manager *ui,
    const Nexus_PanelRect rects[NEXUS_STAT_BAR_RECT_COUNT],
    const Nexus_V1_ChampionPool *pool)
{
    const Nexus_UI_Surface *surface;
    int slot, bar;
    if (!ui || !rects || !pool ||
        pool->party_count < 1 || pool->party_count > 4 ||
        pool->champion_count < 1 || pool->champion_count > NEXUS_MAX_CHAMPIONS)
        return 0;
    surface = &ui->surfaces[NEXUS_SURFACE_STABG];
    if (!surface->source_palette_loaded || surface->source_bytes_size != 53744U ||
        surface->source_bytes_fnv1a64 != UINT64_C(0xe6db639420cb1033)) return 0;
    /* DM.BIN action 0x2d places the three-bar group in each slot.
     * Ymir's NBG0 bitmap binds the 4x24 columns and their stepped top
     * edges to STABG palette indices 0x11/13 through 0x41/43. */
    for (slot = 0; slot < pool->party_count; ++slot) {
        const Nexus_PanelRect *r = &rects[slot * 3 + 2];
        int index = pool->party[slot];
        if (r->action != NEXUS_PANEL_ACTION_STAT_BAR || r->param != -slot - 1 ||
            r->x1 != 17 + slot * 64 || r->x2 != 31 + slot * 64 ||
            r->y1 != 18 || r->y2 != 42 || index < 0 ||
            index >= pool->champion_count ||
            (!pool->champions[index].roster_row_available &&
             !pool->champions[index].alive))
            return 0;
        for (bar = 0; bar < slot; ++bar)
            if (pool->party[bar] == index) return 0;
    }
    return 1;
}

static int stat_empty_rows(int current, int maximum)
{
    int filled = current <= 0 ? 0 : current >= maximum ? 24 :
        (int)((int64_t)current * 24 / maximum);
    return 24 - filled;
}

static int stat_values_valid(const Nexus_V1_Champion *c)
{
    return (c->health <= 0 || c->max_health > 0) &&
        (c->stamina <= 0 || c->max_stamina > 0) &&
        (c->mana <= 0 || c->max_mana > 0);
}

static int party_stat_values_valid(const Nexus_V1_ChampionPool *pool)
{
    for (int slot = 0; slot < pool->party_count; ++slot)
        if (!stat_values_valid(&pool->champions[pool->party[slot]])) return 0;
    return 1;
}

static int composite_stat_bars(const Nexus_UI_Manager *ui,
    const Nexus_PanelRect rects[NEXUS_STAT_BAR_RECT_COUNT],
    const Nexus_V1_ChampionPool *pool, uint8_t *rgba, size_t capacity, int full_profile)
{
    const Nexus_UI_Surface *surface;
    int slot, bar, x, y, drawn = 0;
    if (!rgba || capacity < 320U * 224U * 4U || !validate_stat_bars(ui, rects, pool) ||
        (!full_profile && !party_stat_values_valid(pool)))
        return 0;
    surface = &ui->surfaces[NEXUS_SURFACE_STABG];
    for (slot = 0; slot < pool->party_count; ++slot) {
        const Nexus_V1_Champion *c = &pool->champions[pool->party[slot]];
        const Nexus_PanelRect *r = &rects[slot * 3 + 2];
        const int current[3] = {c->health, c->stamina, c->mana};
        const int maximum[3] = {c->max_health, c->max_stamina, c->max_mana};
        if (!stat_values_valid(c) || (full_profile && (c->max_health <= 0 || c->health != c->max_health ||
            c->max_stamina <= 0 || c->stamina != c->max_stamina ||
            c->max_mana <= 0 || c->mana != c->max_mana))) continue;
        for (bar = 0; bar < 3; ++bar) {
            int empty = full_profile ? bar : stat_empty_rows(current[bar], maximum[bar]);
            for (y = 0; y < 24; ++y) for (x = 0; x < 4; ++x) {
                unsigned palette_index = (unsigned)((slot + 1) * 16 +
                    (y < empty ? 1 : 3));
                uint16_t color = surface->source_palette_bgr555[palette_index];
                size_t dst = ((size_t)(r->y1 + y) * 320U +
                    (size_t)(r->x1 + bar * 5 + x)) * 4U;
                rgba[dst] = (uint8_t)((color & 31U) << 3U);
                rgba[dst + 1] = (uint8_t)(((color >> 5U) & 31U) << 3U);
                rgba[dst + 2] = (uint8_t)(((color >> 10U) & 31U) << 3U);
                rgba[dst + 3] = 255U;
            }
        }
        ++drawn;
    }
    return drawn;
}

int nexus_v1_hud_composite_full_stat_bars(const Nexus_UI_Manager *ui,
    const Nexus_PanelRect rects[NEXUS_STAT_BAR_RECT_COUNT],
    const Nexus_V1_ChampionPool *pool, uint8_t *rgba, size_t capacity)
{
    return composite_stat_bars(ui, rects, pool, rgba, capacity, 1);
}

int nexus_v1_hud_composite_stat_bars(const Nexus_UI_Manager *ui,
    const Nexus_PanelRect rects[NEXUS_STAT_BAR_RECT_COUNT],
    const Nexus_V1_ChampionPool *pool, uint8_t *rgba, size_t capacity)
{
    return composite_stat_bars(ui, rects, pool, rgba, capacity, 0);
}

static int build_stat_indices(const Nexus_UI_Manager *ui,
    const Nexus_PanelRect rects[NEXUS_STAT_BAR_RECT_COUNT],
    const Nexus_V1_ChampionPool *pool, const Nexus_V1_Vdp2SceneInput *display,
    uint8_t *indices, size_t capacity, int full_profile)
{
    const Nexus_UI_Surface *surface;
    int slot, bar, x, y, drawn = 0;
    if (!indices || capacity < 320U * 224U || !validate_stat_bars(ui, rects, pool) ||
        (!full_profile && !party_stat_values_valid(pool)) ||
        !display || !display->display_state_verified || !display->cram ||
        display->cram_size != 4096U || !display->registers ||
        display->registers_size < 0x120U ||
        !(display->registers[0x21] & 1U) ||
        (display->registers[0x29] & 0x3cU) != 0x10U ||
        (display->registers[0x2d] & 7U) || (display->registers[0x3d] & 7U) ||
        (display->registers[0xe5] & 7U))
        return 0;
    surface = &ui->surfaces[NEXUS_SURFACE_STABG];
    /* Check every palette entry before modifying the caller's indices. */
    for (slot = 0; slot < pool->party_count; ++slot) {
        unsigned base = (unsigned)(slot + 1) * 16U;
        for (unsigned j = 1; j <= 3; j += 2)
            if ((((unsigned)display->cram[(base + j) * 2U] << 8U) |
                 display->cram[(base + j) * 2U + 1U]) !=
                surface->source_palette_bgr555[base + j]) return 0;
    }
    for (slot = 0; slot < pool->party_count; ++slot) {
        const Nexus_V1_Champion *c = &pool->champions[pool->party[slot]];
        const Nexus_PanelRect *r = &rects[slot * 3 + 2];
        const int current[3] = {c->health, c->stamina, c->mana};
        const int maximum[3] = {c->max_health, c->max_stamina, c->max_mana};
        if (!stat_values_valid(c) || (full_profile &&
            (maximum[0] <= 0 || maximum[1] <= 0 || maximum[2] <= 0 ||
             current[0] != maximum[0] || current[1] != maximum[1] ||
             current[2] != maximum[2]))) continue;
        for (bar = 0; bar < 3; ++bar) {
            /* DM.BIN FUN_060236ba divides the scaled value and clamps it
             * to the extent. The vertical profile fills from the bottom. */
            int empty = full_profile ? bar : stat_empty_rows(current[bar], maximum[bar]);
            for (y = 0; y < 24; ++y) for (x = 0; x < 4; ++x)
                indices[(size_t)(r->y1 + y) * 320U + (size_t)(r->x1 + bar * 5 + x)] =
                    (uint8_t)((slot + 1) * 16 + (y < empty ? 1 : 3));
        }
        ++drawn;
    }
    return drawn;
}

int nexus_v1_hud_build_full_stat_indices(const Nexus_UI_Manager *ui,
    const Nexus_PanelRect rects[NEXUS_STAT_BAR_RECT_COUNT],
    const Nexus_V1_ChampionPool *pool, const Nexus_V1_Vdp2SceneInput *display,
    uint8_t *indices, size_t capacity)
{
    return build_stat_indices(ui, rects, pool, display, indices, capacity, 1);
}

int nexus_v1_hud_build_stat_indices(const Nexus_UI_Manager *ui,
    const Nexus_PanelRect rects[NEXUS_STAT_BAR_RECT_COUNT],
    const Nexus_V1_ChampionPool *pool, const Nexus_V1_Vdp2SceneInput *display,
    uint8_t *indices, size_t capacity)
{
    return build_stat_indices(ui, rects, pool, display, indices, capacity, 0);
}

typedef struct {
    Nexus_V1_Vdp2YmirNbg0RowState nbg0[NEXUS_FB_H], nbg1[NEXUS_FB_H];
    Nexus_V1_Vdp2Nbg2LineState nbg2[NEXUS_FB_H];
} HudScanlines;

struct Nexus_V1_HudSceneWorkspace {
    Nexus_V1_StabgNbg2Panels panels;
    Nexus_V1_FaceBinSlot face_slots[4];
    const uint8_t *face_source;
    int face_source_size, face_indices[4], face_valid[4];
    Nexus_V1_SceneVdp1WordSurface display;
    Nexus_V1_Vdp2SceneFrame frame;
    HudScanlines lines;
    Nexus_V1_Vdp2GameplayWorkspace *vdp2;
    uint8_t vram[0x80000U], cram[4096U];
    uint8_t stat_indices[NEXUS_FB_W * NEXUS_FB_H];
    int stat_indices_valid;
};

Nexus_V1_HudSceneWorkspace *nexus_v1_hud_scene_workspace_create(void)
{
    Nexus_V1_HudSceneWorkspace *workspace = calloc(1, sizeof(*workspace));
    if (!workspace) return NULL;
    workspace->vdp2 = nexus_v1_vdp2_gameplay_workspace_create();
    if (!workspace->vdp2) { free(workspace); return NULL; }
    return workspace;
}

void nexus_v1_hud_scene_workspace_destroy(Nexus_V1_HudSceneWorkspace *workspace)
{
    if (!workspace) return;
    nexus_v1_vdp2_gameplay_workspace_destroy(workspace->vdp2);
    free(workspace);
}

static unsigned register_word(const uint8_t *p)
{
    return ((unsigned)p[0] << 8U) | p[1];
}

static int hud_display_profile(const Nexus_V1_Vdp2SceneInput *scene, uint32_t page)
{
    const uint8_t *r;
    unsigned map, offset;
    if (!scene || !scene->display_state_verified || !scene->vram || !scene->cram ||
        !scene->registers || scene->vram_size != 0x80000U ||
        scene->cram_size != 4096U || scene->registers_size < 0x120U) return 0;
    r = scene->registers;
    if (register_word(r) != 0x8000U || !(register_word(r + 0x20) & 4U) ||
        (register_word(r + 0x20) & ~7U) || (register_word(r + 0x22) & 4U) ||
        register_word(r + 0x2a) != 2U || register_word(r + 0x34) != 0U ||
        (register_word(r + 0x3a) & 0x30U) ||
        register_word(r + 0x90) || register_word(r + 0x92) ||
        (register_word(r + 0xfa) & 7U) != 4U ||
        (register_word(r + 0xe4) & 0x700U)) return 0;
    map = register_word(r + 0x48) & 0x3fU;
    offset = (register_word(r + 0x3c) >> 8U) & 7U;
    return ((((offset << 6U) | map) << 14U) & 0x7ffffU) == page;
}

int nexus_v1_hud_scene_bind_capture(Nexus_V1_HudSceneInput *input,
    const Nexus_V1_Vdp2SceneInput *display)
{
    size_t count;
    int leader;
    if (!input || !input->ui || !hud_display_profile(display, input->name_page_base) ||
        !nexus_v1_stabg_nbg2_detect_panels(input->ui, display->vram, display->vram_size,
            display->cram, display->cram_size, input->name_page_base, &count, &leader))
        return 0;
    input->party_count = count;
    input->leader_slot = leader;
    input->display_panels_present = 1;
    input->replaced_panel_count = 0;
    return 1;
}

int nexus_v1_hud_scene_bind_party(Nexus_V1_HudSceneInput *input,
    const Nexus_V1_ChampionPool *pool)
{
    if (!input || !pool) return 0;
    /* A newly initialized pool has no recruited champions or leader. */
    if (pool->party_count == 0) {
        if (pool->leader_index != -1 || pool->champion_count <= 0 ||
            pool->champion_count > NEXUS_MAX_CHAMPIONS) return 0;
    } else if (!nexus_v1_champion_party_renderable(pool)) return 0;
    if (input->display_panels_present &&
        (input->party_count != (size_t)pool->party_count ||
         input->leader_slot != pool->leader_index)) {
        input->replaced_panel_count = input->party_count;
        input->display_panels_present = 0;
    }
    input->party_count = (size_t)pool->party_count;
    input->leader_slot = pool->leader_index;
    input->stat_pool = pool;
    return 1;
}

/* The retail NBG2 page uses the first column as a transparent margin.
 * Reuse its verified blank pattern for slots removed from a captured party. */
static int clear_captured_slots(const Nexus_V1_HudSceneInput *input, uint8_t *vram)
{
    uint8_t blank[4];
    uint32_t character, end;
    size_t row, slot, col;
    if (input->replaced_panel_count <= input->party_count) return 1;
    if (input->replaced_panel_count > 4U || (input->name_page_base & 0x3fffU) ||
        input->name_page_base > 0x80000U - 0x4000U) return 0;
    memcpy(blank, vram + input->name_page_base, sizeof(blank));
    if (blank[0] || blank[1] || (blank[2] & 0x80U)) return 0;
    character = (((uint32_t)blank[2] << 8U) | blank[3]) * 32U;
    if (character > 0x80000U - 64U) return 0;
    end = input->character_base + (uint32_t)input->party_count * 48U * 64U;
    if (end < input->character_base ||
        (character < end && input->character_base < character + 64U)) return 0;
    for (col = 0; col < 64U; ++col)
        if (vram[character + col]) return 0;
    for (row = 0; row < 6U; ++row)
        if (memcmp(vram + input->name_page_base + row * 64U * 4U, blank, 4U)) return 0;
    for (slot = input->party_count; slot < input->replaced_panel_count; ++slot)
        for (row = 0; row < 6U; ++row) for (col = 0; col < 8U; ++col)
            memcpy(vram + input->name_page_base +
                (row * 64U + 1U + slot * 8U + col) * 4U, blank, 4U);
    return 1;
}

/* Captured NBG0 bars occupy the same slots as the NBG2 panels. Remove
 * only complete, source-bound bar groups. The two observed top-edge
 * profiles share their interiors and transparent gaps. */
static int clear_captured_stat_slots(const Nexus_V1_HudSceneInput *input,
    uint8_t *vram, const uint8_t *cram)
{
    const Nexus_UI_Surface *surface;
    size_t slot;
    if (input->replaced_panel_count <= input->party_count) return 1;
    if (!input->ui || input->replaced_panel_count > 4U ||
        !input->scene->registers || input->scene->registers_size < 0x120U)
        return 0;
    {
        const uint8_t *r = input->scene->registers;
        if (!(r[0x21] & 1U) || (r[0x29] & 0x3cU) != 0x10U ||
            (r[0x2d] & 7U) || (r[0x3d] & 7U) || (r[0xe5] & 7U)) return 0;
    }
    surface = &input->ui->surfaces[NEXUS_SURFACE_STABG];
    if (!surface->source_palette_loaded || surface->source_bytes_size != 53744U ||
        surface->source_bytes_fnv1a64 != UINT64_C(0xe6db639420cb1033)) return 0;
    for (slot = input->party_count; slot < input->replaced_panel_count; ++slot) {
        unsigned base = (unsigned)(slot + 1U) * 16U;
        int valid = 1, empty = 1;
        for (unsigned j = 1; j <= 3; j += 2)
            if ((((unsigned)cram[(base + j) * 2U] << 8U) |
                 cram[(base + j) * 2U + 1U]) !=
                surface->source_palette_bgr555[base + j]) return 0;
        for (unsigned column = 0; column < 3U; ++column) {
            int filled = 0;
            for (unsigned y = 0; y < 24U; ++y) {
                size_t pos = (18U + y) * 512U + 17U + slot * 64U + column * 5U;
                uint8_t value = vram[pos];
                for (unsigned x = 0; x < 4U; ++x) {
                    if (vram[pos + x]) empty = 0;
                    if (vram[pos + x] != value) valid = 0;
                }
                if (column < 2U && vram[pos + 4U]) { valid = 0; empty = 0; }
                if (value == base + 3U) filled = 1;
                else if (value != base + 1U || filled) valid = 0;
            }
        }
        if (!valid && !empty) return 0;
    }
    for (slot = input->party_count; slot < input->replaced_panel_count; ++slot)
        for (unsigned y = 0; y < 24; ++y)
            memset(vram + (18U + y) * 512U + 17U + slot * 64U, 0, 14U);
    return 1;
}

/* Stage source portraits in the private display image. Cache decompression
 * while the immutable source and selected portrait for each slot are unchanged. */
int nexus_v1_hud_scene_stage_faces(const Nexus_V1_HudSceneInput *input,
    Nexus_V1_HudSceneWorkspace *ws, uint8_t *vram, size_t vram_size,
    uint8_t *cram, size_t cram_size)
{
    Nexus_V1_FaceBinHeader header;
    if (!input || !ws || !vram || vram_size != 0x80000U || !cram || cram_size != 4096U)
        return 0;
    if (!input->face_source && !input->face_source_size) return 1;
    if (!input->face_source || input->face_source_size <= 0 ||
        !input->stat_pool || !nexus_v1_champion_party_renderable(input->stat_pool) ||
        (size_t)input->stat_pool->party_count != input->party_count ||
        !nexus_v1_face_bin_parse_header(input->face_source, input->face_source_size, &header))
        return 0;
    if (ws->face_source != input->face_source || ws->face_source_size != input->face_source_size) {
        memset(ws->face_valid, 0, sizeof(ws->face_valid));
        ws->face_source = input->face_source;
        ws->face_source_size = input->face_source_size;
    }
    for (size_t slot = 0; slot < input->party_count; ++slot) {
        int index = input->stat_pool->champions[input->stat_pool->party[slot]].portrait_index;
        if (!ws->face_valid[slot] || ws->face_indices[slot] != index) {
            ws->face_valid[slot] = 0;
            if (!nexus_v1_face_bin_prepare_slot(input->face_source, input->face_source_size,
                    &header, index, (unsigned)slot, &ws->face_slots[slot])) return 0;
            ws->face_indices[slot] = index;
            ws->face_valid[slot] = 1;
        }
    }
    for (size_t slot = 0; slot < input->party_count; ++slot) {
        const Nexus_V1_FaceBinSlot *face = &ws->face_slots[slot];
        size_t tile = NEXUS_FACE_VDP2_TILE_BASE + slot * NEXUS_FACE_VDP2_TILE_STRIDE;
        size_t palette = NEXUS_FACE_VDP2_PALETTE_BASE + slot * NEXUS_FACE_VDP2_PALETTE_STRIDE;
        memcpy(vram + tile, face->tiles, sizeof(face->tiles));
        for (size_t i = 0; i < NEXUS_FACE_BIN_PALETTE_COLORS; ++i) {
            cram[palette + i * 2U] = (uint8_t)(face->palette[i] >> 8U);
            cram[palette + i * 2U + 1U] = (uint8_t)face->palette[i];
        }
    }
    return 1;
}

static int prepare_hud(const Nexus_V1_HudSceneInput *input,
    Nexus_V1_HudSceneWorkspace *ws, Nexus_V1_StabgNbg2Panels *panels, uint8_t *vram, uint8_t *cram)
{
    int maps[4];
    if (!input || !panels || !vram || !cram || !input->scene || !input->ui ||
        !input->marker || !input->scene->display_state_verified ||
        !input->scene->display || !input->scene->vram || !input->scene->cram ||
        !input->scene->registers || input->scene->vram_size != 0x80000U ||
        input->scene->cram_size != 4096U || input->scene->registers_size < 0x120U ||
        !hud_display_profile(input->scene, input->name_page_base) ||
        !input->marker_state.display_state_verified ||
        input->marker_state.cram_palette_base != 0U ||
        (input->party_count == 0 ? input->leader_slot != -1 :
         !nexus_ui_stabg_party_panel_maps(input->party_count, input->leader_slot, maps, 4)))
        return 0;
    memcpy(vram, input->scene->vram, 0x80000U);
    memcpy(cram, input->scene->cram, 4096U);
    if (!clear_captured_stat_slots(input, vram, cram)) return 0;
    if (input->party_count && !nexus_v1_hud_scene_stage_faces(input, ws,
            vram, 0x80000U, cram, 4096U)) return 0;
    if (input->display_panels_present) {
        /* Recreate the panel names from the original STABG maps even when
         * the rest of the display comes from a captured frame. */
        if (input->initialize_stabg_tiles && input->party_count)
            return nexus_v1_stabg_nbg2_upload_retail(input->ui, maps,
                input->party_count, vram, 0x80000U, cram, 4096U, input->name_page_base);
        return 1;
    }
    if (!clear_captured_slots(input, vram)) return 0;
    if (input->name_source_verified && input->name_page_base == 0x60000U) {
        /* An incompatible page retains its existing names. */
        (void)nexus_v1_stabg_nbg2_rebuild_names(input->name_source_dm,
            input->name_source_dm_size, 1, input->party_count, vram, 0x80000U);
    }
    if (input->party_count == 0) return 1;
    if (input->name_source_verified && nexus_v1_stabg_nbg2_upload_retail(input->ui,
            maps, input->party_count, vram, 0x80000U, cram, 4096U,
            input->name_page_base)) return 1;
    return nexus_v1_stabg_nbg2_build(panels, input->ui, maps, input->party_count,
               input->character_base) &&
        nexus_v1_stabg_nbg2_upload(panels, vram, 0x80000U, cram, 4096U,
            input->name_page_base, 1U, 0U);
}

static int draw_marker(Nexus_V1_SceneVdp1WordSurface *display,
    const Nexus_V1_HudSceneInput *input, const uint8_t *cram,
    Nexus_V1_Vdp1YmirCaptureReceipt *receipt)
{
    Nexus_V1_HudMarkerDisplayState state = input->marker_state;
    state.cram = cram; state.cram_size = 4096U;
    return nexus_v1_hud_leader_marker_draw_words(display, input->marker,
        input->leader_slot, &state, input->marker_command_index, receipt);
}

int nexus_v1_hud_scene_draw_marker(Nexus_V1_SceneVdp1WordSurface *display,
    const Nexus_V1_HudSceneInput *input, Nexus_V1_Vdp1YmirCaptureReceipt *receipt)
{
    Nexus_V1_HudSceneWorkspace *ws;
    int owned, ok;
    if (!display || !input || !receipt) return 0;
    owned = input->workspace == NULL;
    ws = owned ? nexus_v1_hud_scene_workspace_create() : input->workspace;
    ok = ws && prepare_hud(input, ws, &ws->panels, ws->vram, ws->cram) &&
        draw_marker(display, input, ws->cram, receipt);
    if (owned) nexus_v1_hud_scene_workspace_destroy(ws);
    return ok;
}

static int compose_hud_layers(Nexus_V1_Vdp2SceneFrame *output,
    const Nexus_V1_Vdp2SceneInput *scene,
    const Nexus_V1_Vdp2YmirNbg0RowState *rows0, size_t count0,
    const Nexus_V1_Vdp2YmirNbg0RowState *rows1, size_t count1,
    const Nexus_V1_Vdp2Nbg2LineState *rows2, size_t count2, int verified,
    Nexus_V1_HudSceneWorkspace *ws, Nexus_V1_Vdp2SceneGameplayReceipt *receipt)
{
    if (ws->stat_indices_valid)
        return nexus_v1_vdp2_scene_compose_gameplay_nbg0_overlay(output, scene,
            rows0, count0, rows1, count1, rows2, count2, verified, ws->vdp2,
            ws->stat_indices, sizeof(ws->stat_indices), receipt);
    return nexus_v1_vdp2_scene_compose_gameplay_workspace(output, scene,
        rows0, count0, rows1, count1, rows2, count2, verified, ws->vdp2, receipt);
}

static int compose_hud(Nexus_V1_Vdp2SceneFrame *output,
    const Nexus_V1_HudSceneInput *input, Nexus_V1_HudSceneReceipt *receipt,
    const Nexus_V1_Vdp1YmirCaptureReceipt *drawn_marker, const uint8_t *magic_menu,
    size_t magic_menu_size)
{
    Nexus_V1_HudSceneWorkspace *ws;
    Nexus_V1_Vdp2SceneInput scene;
    Nexus_V1_HudSceneReceipt result;
    int owned, ok = 0;
    if (!output || !input || !input->scene || !input->scene->display || !receipt ||
        (drawn_marker && !drawn_marker->valid)) return 0;
    owned = input->workspace == NULL;
    ws = owned ? nexus_v1_hud_scene_workspace_create() : input->workspace;
    if (!ws || !prepare_hud(input, ws, &ws->panels, ws->vram, ws->cram)) goto done;
    ws->display = *input->scene->display;
    memset(&result, 0, sizeof(result));
    if (input->party_count) {
        if (drawn_marker) result.marker = *drawn_marker;
        else if (!draw_marker(&ws->display, input, ws->cram, &result.marker)) goto done;
    }
    /* SH-2 uploads nontransparent dash pixels to the NBG0 bitmap. */
    if (input->dash_icon) {
        for (size_t y = 0; y < 14U; ++y) {
            for (size_t x = 0; x < 16U; ++x) {
                uint8_t pixel = input->dash_icon[y * 16U + x];
                if (pixel) ws->vram[(50U + y) * 512U + 271U + x] = pixel;
            }
        }
    }
    if (magic_menu || magic_menu_size) {
        if (!nexus_v1_magic_label_upload(magic_menu, magic_menu_size,
                ws->vram, sizeof(ws->vram), ws->cram, sizeof(ws->cram),
                input->scene->registers, input->scene->registers_size)) goto done;
    }
    scene = *input->scene;
    scene.display = &ws->display; scene.vram = ws->vram; scene.cram = ws->cram;
    memset(ws->stat_indices, 0, sizeof(ws->stat_indices));
    ws->stat_indices_valid = 0;
    if (input->stat_pool && input->stat_rects && input->stat_pool->party_count > 0) {
        int drawn = nexus_v1_hud_build_stat_indices(input->ui, input->stat_rects,
            input->stat_pool, &scene, ws->stat_indices, sizeof(ws->stat_indices));
        /* A partially built overlay would leave stale captured bars visible. */
        if (drawn != input->stat_pool->party_count) goto done;
        ws->stat_indices_valid = 1;
    }
    if (input->line_registers || input->line_register_stride ||
        input->line_register_count || input->line_registers_verified) {
        if (!input->line_registers_verified || input->nbg0_rows || input->nbg0_row_count ||
            input->nbg0_rows_verified || input->nbg1_rows || input->nbg1_row_count ||
            input->nbg2_lines || input->nbg2_line_count) goto done;
        if (!nexus_v1_vdp2_scene_build_gameplay_scanlines(
                ws->lines.nbg0, ws->lines.nbg1, ws->lines.nbg2, NEXUS_FB_H,
                scene.registers, scene.registers_size, input->line_registers,
                input->line_register_stride, input->line_register_count) ||
            !compose_hud_layers(&ws->frame, &scene,
                ws->lines.nbg0, NEXUS_FB_H, ws->lines.nbg1, NEXUS_FB_H,
                ws->lines.nbg2, NEXUS_FB_H, 1, ws, &result.composition)) goto done;
    } else if (input->nbg1_rows || input->nbg1_row_count || input->nbg2_lines || input->nbg2_line_count) {
        if (!compose_hud_layers(&ws->frame, &scene,
                input->nbg0_rows, input->nbg0_row_count, input->nbg1_rows,
                input->nbg1_row_count, input->nbg2_lines, input->nbg2_line_count,
                input->nbg0_rows_verified, ws, &result.composition)) goto done;
    } else if (input->nbg0_rows || input->nbg0_row_count || input->nbg0_rows_verified) {
        if (!compose_hud_layers(&ws->frame, &scene, input->nbg0_rows,
                input->nbg0_row_count, NULL, 0, NULL, 0, input->nbg0_rows_verified,
                ws, &result.composition))
            goto done;
    } else if (!compose_hud_layers(&ws->frame, &scene,
            NULL, 0, NULL, 0, NULL, 0, 0, ws, &result.composition))
        goto done;
    *output = ws->frame; *receipt = result;
    ok = 1;
done:
    if (owned) nexus_v1_hud_scene_workspace_destroy(ws);
    return ok;
}

int nexus_v1_hud_scene_compose(Nexus_V1_Vdp2SceneFrame *output,
    const Nexus_V1_HudSceneInput *input, Nexus_V1_HudSceneReceipt *receipt)
{
    return compose_hud(output, input, receipt, NULL, NULL, 0);
}

int nexus_v1_hud_scene_compose_after_marker(Nexus_V1_Vdp2SceneFrame *output,
    const Nexus_V1_HudSceneInput *input, const Nexus_V1_Vdp1YmirCaptureReceipt *marker,
    Nexus_V1_HudSceneReceipt *receipt)
{
    if (!marker) return 0;
    return compose_hud(output, input, receipt, marker, NULL, 0);
}

int nexus_v1_hud_scene_compose_magic(Nexus_V1_Vdp2SceneFrame *output,
    const Nexus_V1_HudSceneInput *input, const Nexus_V1_Vdp1YmirCaptureReceipt *marker,
    const uint8_t *menu, size_t menu_size, Nexus_V1_HudSceneReceipt *receipt)
{
    if (!menu || !menu_size) return 0;
    return compose_hud(output, input, receipt, marker, menu, menu_size);
}
