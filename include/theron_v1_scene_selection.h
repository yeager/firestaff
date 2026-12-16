#ifndef THERON_V1_SCENE_SELECTION_H
#define THERON_V1_SCENE_SELECTION_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t selected_one_based; /* $2E1C */
    uint8_t redraw_counter;     /* $2922 */
} TheronV1SceneSelection;

/* Commit the initial-selection branch at JP $6B:CE4B..CE53.
 * The caller must establish the $6D:D51A..D52B command gate and the
 * $6B:CE17..CE48 eligibility/lookup result. A false result leaves state
 * unchanged. This helper does not perform the lookup or draw the scene.
 * The bounded host representation admits at most four party slots. */
bool theron_v1_scene_commit_initial_selection(
    TheronV1SceneSelection *state, uint8_t slot, uint8_t party_count,
    bool source_selection_succeeded);

#endif
