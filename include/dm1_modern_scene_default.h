#ifndef DM1_MODERN_SCENE_DEFAULT_H
#define DM1_MODERN_SCENE_DEFAULT_H

#include <string.h>
#include "menu_startup_m12.h"

static inline int dm1_modern_scene_requested(int presentationMode,
                                              const char *setting)
{
    if (presentationMode != M12_PRESENTATION_V22_MODERN &&
        presentationMode != M12_PRESENTATION_V21_UPSCALED) return 0;
    return setting ? strcmp(setting, "1") == 0 :
        presentationMode == M12_PRESENTATION_V22_MODERN;
}

/* Explicit diagnostic flags retain their existing behavior in every mode;
 * absent flags admit only V2.2. Callers still apply source/receipt guards. */
static inline int dm1_modern_source_feature_requested(int presentationMode,
                                                       const char *setting)
{
    return setting ? strcmp(setting, "1") == 0 :
        presentationMode == M12_PRESENTATION_V22_MODERN;
}

#endif
