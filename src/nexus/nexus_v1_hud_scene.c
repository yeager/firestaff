#include "nexus_v1_hud_scene.h"
#include "nexus_v1_stabg_nbg2.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    Nexus_V1_Vdp2YmirNbg0RowState nbg0[NEXUS_FB_H], nbg1[NEXUS_FB_H];
    Nexus_V1_Vdp2Nbg2LineState nbg2[NEXUS_FB_H];
} HudScanlines;

struct Nexus_V1_HudSceneWorkspace {
    Nexus_V1_StabgNbg2Panels panels;
    Nexus_V1_SceneVdp1WordSurface display;
    Nexus_V1_Vdp2SceneFrame frame;
    HudScanlines lines;
    Nexus_V1_Vdp2GameplayWorkspace *vdp2;
    uint8_t vram[0x80000U], cram[4096U];
};

Nexus_V1_HudSceneWorkspace *nexus_v1_hud_scene_workspace_create(void)
{
    Nexus_V1_HudSceneWorkspace *workspace = malloc(sizeof(*workspace));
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

int nexus_v1_hud_scene_bind_party(Nexus_V1_HudSceneInput *input,
    const Nexus_V1_ChampionPool *pool)
{
    if (!input || !nexus_v1_champion_party_renderable(pool)) return 0;
    input->party_count = (size_t)pool->party_count;
    input->leader_slot = pool->leader_index;
    return 1;
}

static int prepare_hud(const Nexus_V1_HudSceneInput *input,
    Nexus_V1_StabgNbg2Panels *panels, uint8_t *vram, uint8_t *cram)
{
    const uint8_t *r;
    unsigned map, offset;
    int maps[4];
    if (!input || !panels || !vram || !cram || !input->scene || !input->ui ||
        !input->marker || !input->scene->display_state_verified ||
        !input->scene->display || !input->scene->vram || !input->scene->cram ||
        !input->scene->registers || input->scene->vram_size != 0x80000U ||
        input->scene->cram_size != 4096U || input->scene->registers_size < 0x120U ||
        !input->marker_state.display_state_verified ||
        input->marker_state.cram_palette_base != 0U ||
        !nexus_ui_stabg_party_panel_maps(input->party_count, input->leader_slot, maps, 4))
        return 0;
    r = input->scene->registers;
    if (register_word(r + 0x2a) != 2U || register_word(r + 0x34) != 0U ||
        (register_word(r + 0x3a) & 0x30U) ||
        register_word(r + 0x90) || register_word(r + 0x92) ||
        (register_word(r + 0xe4) & 0x700U)) return 0;
    map = register_word(r + 0x48) & 0x3fU;
    offset = (register_word(r + 0x3c) >> 8U) & 7U;
    if (((((offset << 6U) | map) << 14U) & 0x7ffffU) != input->name_page_base)
        return 0;
    memcpy(vram, input->scene->vram, 0x80000U);
    memcpy(cram, input->scene->cram, 4096U);
    if (input->display_panels_present) return 1;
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
    ok = ws && prepare_hud(input, &ws->panels, ws->vram, ws->cram) &&
        draw_marker(display, input, ws->cram, receipt);
    if (owned) nexus_v1_hud_scene_workspace_destroy(ws);
    return ok;
}

static int compose_hud(Nexus_V1_Vdp2SceneFrame *output,
    const Nexus_V1_HudSceneInput *input, Nexus_V1_HudSceneReceipt *receipt,
    const Nexus_V1_Vdp1YmirCaptureReceipt *drawn_marker)
{
    Nexus_V1_HudSceneWorkspace *ws;
    Nexus_V1_Vdp2SceneInput scene;
    Nexus_V1_HudSceneReceipt result;
    int owned, ok = 0;
    if (!output || !input || !input->scene || !input->scene->display || !receipt ||
        (drawn_marker && !drawn_marker->valid)) return 0;
    owned = input->workspace == NULL;
    ws = owned ? nexus_v1_hud_scene_workspace_create() : input->workspace;
    if (!ws || !prepare_hud(input, &ws->panels, ws->vram, ws->cram)) goto done;
    ws->display = *input->scene->display;
    memset(&result, 0, sizeof(result));
    if (drawn_marker) result.marker = *drawn_marker;
    else if (!draw_marker(&ws->display, input, ws->cram, &result.marker)) goto done;
    scene = *input->scene;
    scene.display = &ws->display; scene.vram = ws->vram; scene.cram = ws->cram;
    if (input->line_registers || input->line_register_stride ||
        input->line_register_count || input->line_registers_verified) {
        if (!input->line_registers_verified || input->nbg0_rows || input->nbg0_row_count ||
            input->nbg0_rows_verified || input->nbg1_rows || input->nbg1_row_count ||
            input->nbg2_lines || input->nbg2_line_count) goto done;
        if (!nexus_v1_vdp2_scene_build_gameplay_scanlines(
                ws->lines.nbg0, ws->lines.nbg1, ws->lines.nbg2, NEXUS_FB_H,
                scene.registers, scene.registers_size, input->line_registers,
                input->line_register_stride, input->line_register_count) ||
            !nexus_v1_vdp2_scene_compose_gameplay_workspace(&ws->frame, &scene,
                ws->lines.nbg0, NEXUS_FB_H, ws->lines.nbg1, NEXUS_FB_H,
                ws->lines.nbg2, NEXUS_FB_H, 1, ws->vdp2, &result.composition)) goto done;
    } else if (input->nbg1_rows || input->nbg1_row_count || input->nbg2_lines || input->nbg2_line_count) {
        if (!nexus_v1_vdp2_scene_compose_gameplay_workspace(&ws->frame, &scene,
                input->nbg0_rows, input->nbg0_row_count, input->nbg1_rows,
                input->nbg1_row_count, input->nbg2_lines, input->nbg2_line_count,
                input->nbg0_rows_verified, ws->vdp2, &result.composition)) goto done;
    } else if (input->nbg0_rows || input->nbg0_row_count || input->nbg0_rows_verified) {
        if (!nexus_v1_vdp2_scene_compose_gameplay_workspace(&ws->frame, &scene, input->nbg0_rows,
                input->nbg0_row_count, NULL, 0, NULL, 0, input->nbg0_rows_verified,
                ws->vdp2, &result.composition))
            goto done;
    } else if (!nexus_v1_vdp2_scene_compose_gameplay_workspace(&ws->frame, &scene,
            NULL, 0, NULL, 0, NULL, 0, 0, ws->vdp2, &result.composition))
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
    return compose_hud(output, input, receipt, NULL);
}

int nexus_v1_hud_scene_compose_after_marker(Nexus_V1_Vdp2SceneFrame *output,
    const Nexus_V1_HudSceneInput *input, const Nexus_V1_Vdp1YmirCaptureReceipt *marker,
    Nexus_V1_HudSceneReceipt *receipt)
{
    if (!marker) return 0;
    return compose_hud(output, input, receipt, marker);
}
