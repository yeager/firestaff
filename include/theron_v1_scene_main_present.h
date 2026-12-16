#ifndef THERON_V1_SCENE_MAIN_PRESENT_H
#define THERON_V1_SCENE_MAIN_PRESENT_H

#include "theron_v1_scene_surfaces_source.h"
#include "theron_v1_vdc_device.h"

typedef struct {
    uint32_t tag;
    uint8_t region, outline[5], interaction_prefix[4];
} TheronV1SceneMainPresentSource;

/* Authenticate the complete original Track 02 image and retain the inline
 * data at $4DD3/$4DD2 and $4DE8/$4DE7 (JP/US). */
bool theron_v1_scene_main_present_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneMainPresentSource *out);

typedef enum {
    THERON_PRESENT_INVALID = -1, THERON_PRESENT_UNSUPPORTED = -2,
    THERON_PRESENT_DONE = 0, THERON_PRESENT_CALL_4B7F, THERON_PRESENT_CALL_C1DF
} TheronV1SceneMainPresentRoute;

typedef struct {
    TheronV1SceneMainPresentRoute route;
} TheronV1SceneMainPresent;

/* At $4DBD (US $4DBC). flag is live $2E08 (US $2E09), bank_base
 * is live $00. The mapper and $07 are caller-owned shadows. A nonzero flag
 * clears it, maps MPR5, sets $07=$0A and draws the source outline on
 * surface 10. A zero flag maps MPR6 and yields the external $4B7F/$4B85
 * call. Decimal mode is unsupported. Unsupported drawing can leave the
 * earlier flag and mapper writes in place. */
TheronV1SceneMainPresentRoute theron_v1_scene_main_present_begin(
    TheronV1SceneMainPresent *state, const TheronV1SceneMainPresentSource *source,
    uint8_t *flag, uint8_t bank_base, uint8_t *mpr5, uint8_t *mpr6, uint8_t *zp07,
    bool decimal_mode, Theron_V1_VdcDevice *vdc, const TheronV1SceneSurfaces *surfaces);

/* After the caller executes $4B7F/$4B85 with a balanced stack, PLA
 * restores the saved zero and execution calls $C1DF. The source inline
 * prefix is in source->interaction_prefix. The caller owns the banked
 * routine, its variable-length inline stream and subsequent execution. */
TheronV1SceneMainPresentRoute theron_v1_scene_main_present_after_4b7f(
    TheronV1SceneMainPresent *state);

#endif
