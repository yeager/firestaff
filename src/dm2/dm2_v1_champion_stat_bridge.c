#include "dm2_v1_champion_stat_bridge.h"
#include "dm2_v1_champion_hud_helpers.h"

#include <string.h>

/* SKWINSPX/src/v5/skguidrw.cpp:198-225 scales the source rectangle
 * using 10000 units. Keep this precision through the HUD handoff. */
static uint16_t compute_bar_scale(int32_t cur, uint32_t max)
{
    if (max == 0u) return 0;
    if (cur <= 0) return 0;
    if ((uint32_t)cur >= max) return 10000;
    return (uint16_t)(((uint64_t)(uint32_t)cur * 10000u) / max);
}

int dm2_v1_champion_stat_bridge_compute(
    const DM2_V1_ChampionStatInput *inputs,
    const DM2_V1_ChampionStatPrev *prev,
    int champion_count,
    int16_t gdat_bar_color_override,
    DM2_V1_ChampionStatBridgeReceipt *out)
{
    if (!out) return 0;
    memset(out, 0, sizeof(*out));

    if (!inputs || champion_count <= 0 ||
        champion_count > DM2_V1_CHAMPION_STAT_BRIDGE_MAX_HEROES ||
        gdat_bar_color_override < 0) {
        return 0;
    }

    out->valid = 1;
    out->champion_count = champion_count;

    for (int i = 0; i < champion_count; i++) {
        const DM2_V1_ChampionStatInput *in = &inputs[i];
        DM2_V1_ChampionStatOutput *c = &out->champions[i];

        c->is_alive = in->cur_hp > 0;
        c->is_leader = in->is_leader;
        c->spell_ready = in->spell_ready;

        if (!c->is_alive) {
            continue;
        }

        c->hp_scale = compute_bar_scale(in->cur_hp, in->max_hp);
        c->stamina_scale = compute_bar_scale(in->cur_stamina, in->max_stamina);

        uint16_t effective_max_mp = in->max_mp;
        if (in->cur_mp > effective_max_mp)
            effective_max_mp = in->cur_mp;
        c->mana_scale = compute_bar_scale(in->cur_mp, effective_max_mp);
        c->hp_pct = (uint8_t)(c->hp_scale / 100u);
        c->stamina_pct = (uint8_t)(c->stamina_scale / 100u);
        c->mana_pct = (uint8_t)(c->mana_scale / 100u);

        /* SK project SkWinCore.cpp QUERY_3STAT_BAR_COLOR resolves its
         * fallback through the active source palette.  This bridge has no
         * palette owner, so an absent GDAT receipt must block instead of
         * inventing one of the old host colour constants. */
        int16_t bar_color = dm2_v1_QUERY_3STAT_BAR_COLOR(
            gdat_bar_color_override, 0, NULL);
        c->hp_bar_color = bar_color;
        c->stamina_bar_color = bar_color;
        c->mana_bar_color = bar_color;

        if (prev) {
            c->redraw_hp = (in->cur_hp != prev[i].prev_hp) ||
                           (in->max_hp != prev[i].prev_max_hp);
            c->redraw_stamina = (in->cur_stamina != prev[i].prev_stamina) ||
                                (in->max_stamina != prev[i].prev_max_stamina);
            c->redraw_mana = (in->cur_mp != prev[i].prev_mp) ||
                             (in->max_mp != prev[i].prev_max_mp);
        } else {
            c->redraw_hp = 1;
            c->redraw_stamina = 1;
            c->redraw_mana = 1;
        }
    }

    return 1;
}

const char *dm2_v1_champion_stat_bridge_source_evidence(void)
{
    return "skproject SKULLWIN/c_gui_draw.cpp DM2_DRAW_PLAYER_3STAT_HEALTH_BAR:167 "
           "DM2_DRAW_PLAYER_3STAT_TEXT:260; "
           "bridges V1 hero stats to V2 HUD runtime percentages.";
}
