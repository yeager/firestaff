#include "theron_v1_scene_selection.h"

bool theron_v1_scene_commit_initial_selection(
    TheronV1SceneSelection *state, uint8_t slot, uint8_t party_count,
    bool source_selection_succeeded)
{
    if (!state || !source_selection_succeeded || state->selected_one_based ||
        !party_count || party_count > 4u || slot >= party_count)
        return false;

    /* INC $2922; LDA $BB; INC A; STA $2E1C. */
    state->redraw_counter = (uint8_t)(state->redraw_counter + 1u);
    state->selected_one_based = (uint8_t)(slot + 1u);
    return true;
}
