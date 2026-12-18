#include "nexus_v1_hud_scene.h"
#include "nexus_v1_stabg_nbg2.h"

#include <stdlib.h>
#include <string.h>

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

int nexus_v1_hud_scene_compose(Nexus_V1_Vdp2SceneFrame *output,
    const Nexus_V1_HudSceneInput *input, Nexus_V1_HudSceneReceipt *receipt)
{
    Nexus_V1_StabgNbg2Panels *panels = NULL;
    Nexus_V1_SceneVdp1WordSurface *display = NULL;
    Nexus_V1_Vdp2SceneFrame *frame = NULL;
    uint8_t *vram = NULL, *cram = NULL;
    Nexus_V1_Vdp2SceneInput scene;
    Nexus_V1_HudMarkerDisplayState marker_state;
    Nexus_V1_HudSceneReceipt result;
    const uint8_t *r;
    unsigned map, offset;
    int maps[4], ok = 0;
    if (!output || !input || !receipt || !input->scene || !input->ui ||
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
    panels = malloc(sizeof(*panels)); display = malloc(sizeof(*display));
    frame = malloc(sizeof(*frame)); vram = malloc(0x80000U); cram = malloc(4096U);
    if (!panels || !display || !frame || !vram || !cram) goto done;
    memcpy(vram, input->scene->vram, 0x80000U);
    memcpy(cram, input->scene->cram, 4096U);
    *display = *input->scene->display;
    if (!nexus_v1_stabg_nbg2_build(panels, input->ui, maps, input->party_count,
            input->character_base) ||
        !nexus_v1_stabg_nbg2_upload(panels, vram, 0x80000U, cram, 4096U,
            input->name_page_base, 1U, 0U)) goto done;
    marker_state = input->marker_state;
    marker_state.cram = cram; marker_state.cram_size = 4096U;
    memset(&result, 0, sizeof(result));
    if (!nexus_v1_hud_leader_marker_draw_words(display, input->marker,
            input->leader_slot, &marker_state, input->marker_command_index,
            &result.marker)) goto done;
    scene = *input->scene;
    scene.display = display; scene.vram = vram; scene.cram = cram;
    if (!nexus_v1_vdp2_scene_compose_gameplay(frame, &scene, &result.composition))
        goto done;
    *output = *frame; *receipt = result;
    ok = 1;
done:
    free(cram); free(vram); free(frame); free(display); free(panels);
    return ok;
}
