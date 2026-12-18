#include "m11_game_view.h"
#include "csb_v1_boot.h"
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    for (int edition = 0; edition < 2; ++edition) {
        M11_GameViewState *s = calloc(1, sizeof(*s));
        CSB_V1_BootProfile *p = calloc(1, sizeof(*p));
        if (!s || !p) return 2;
        csb_v1_runtime_init(&p->runtime, NULL);
        p->variant_id = edition ? CSB_V1_VARIANT_ST21_EN : CSB_V1_VARIANT_ST20_EN;
        p->runtime.variant_id = p->variant_id;
        p->runtime.party_state_valid = 1;
        p->runtime.party_state.ChampionCount = 1;
        p->runtime.champion_count = 1;
        p->runtime.leader_index = 0;
        p->runtime.party_state.Champions[0].CurrentHealth = 100;
        p->runtime.party_state.Champions[0].MaximumHealth = 100;
        s->active = 1;
        s->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
        s->csbBootProfile = p;
        s->inventoryPanelActive = 1;
        s->dm1InventoryChampionOrdinal = 1;
        /* G0449 owns the open inventory. C069 at (300,130) belongs
         * exclusively to G0448 and must not turn the party here. */
        M11_GameInputResult result = M11_GameView_HandlePointerButton(s, 300, 130, 2);
        if (result != M11_GAME_INPUT_IGNORED || s->world.gameTick != 0 ||
            !s->inventoryPanelActive) {
            fprintf(stderr, "ST edition %d accepted an inactive movement box\n", edition);
            return 1;
        }
        free(p);
        free(s);
    }
    return 0;
}
