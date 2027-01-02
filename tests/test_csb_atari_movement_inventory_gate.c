#include "m11_game_view.h"
#include "csb_v1_boot.h"
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    static const CSB_V1_VariantId variants[] = {
        CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_ST21_EN, CSB_V1_VARIANT_AMIGA31_EN,
        CSB_V1_VARIANT_FMTOWNS_EN, CSB_V1_VARIANT_FMTOWNS_JA };
    for (int edition = 0; edition < 5; ++edition) {
        M11_GameViewState *s = calloc(1, sizeof(*s));
        CSB_V1_BootProfile *p = calloc(1, sizeof(*p));
        if (!s || !p) return 2;
        csb_v1_runtime_init(&p->runtime, NULL);
        p->variant_id = variants[edition];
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
         * exclusively to G0448 and must not turn the party here (Atari ST). */
        M11_GameInputResult result = edition < 2
            ? M11_GameView_HandlePointerButton(s, 300, 130, 2) : M11_GAME_INPUT_IGNORED;
        if (result != M11_GAME_INPUT_IGNORED || s->world.gameTick != 0 ||
            !s->inventoryPanelActive) {
            fprintf(stderr, "edition %d accepted an inactive movement box\n", edition);
            return 1;
        }
        /* COMMAND.C F0380: a click waits behind a step that may not be
         * taken yet, and the queue keeps four commands in all. */
        s->inventoryPanelActive = 0;
        s->dm1InventoryChampionOrdinal = 0;
        s->world.disabledMovementTicks = 3;
        if (!csb_v1_runtime_enqueue_input_command(&p->runtime, 5, 0, 0)) return 3;
        for (int click = 0; click < 5; ++click) {
            if (M11_GameView_HandlePointerButton(s, 60, 8, 2) !=
                    M11_GAME_INPUT_IGNORED || s->inventoryPanelActive) {
                fprintf(stderr, "edition %d: a click passed a waiting step\n", edition);
                return 1;
            }
            (void)M11_GameView_HandlePointerButtonRelease(s, 60, 8, 2);
        }
        if (s->csbWaitingClickCount != 3 || !s->csbWaitingClicks[0].released ||
            s->csbWaitingClicks[2].x != 60 || p->runtime.input_command_queue.count != 1) {
            fprintf(stderr, "edition %d: waiting clicks %d\n", edition,
                    s->csbWaitingClickCount);
            return 1;
        }
        /* F0361 puts F1 to F4, rest and freeze in the same queue, and a step
         * pressed after them stays behind them. */
        s->csbWaitingClickCount = 0;
        (void)M11_GameView_HandleInput(s, M12_MENU_INPUT_CHAMPION_1_INVENTORY);
        (void)M11_GameView_HandleInput(s, M12_MENU_INPUT_UP);
        (void)M11_GameView_HandleInput(s, M12_MENU_INPUT_FREEZE_TOGGLE);
        if (s->inventoryPanelActive || s->csbGameFrozen ||
            s->csbWaitingClickCount != 3 ||
            s->csbWaitingClicks[0].x != M12_MENU_INPUT_CHAMPION_1_INVENTORY ||
            s->csbWaitingClicks[1].x != M12_MENU_INPUT_UP ||
            p->runtime.input_command_queue.count != 1) {
            fprintf(stderr, "edition %d: a key passed a waiting step\n", edition);
            return 1;
        }
        free(p);
        free(s);
    }
    return 0;
}
