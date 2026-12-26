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

/* Explicit diagnostic scenes retain their previous feature defaults.
 * The ordinary V2.2 selection enables guarded source features. */
static inline int dm1_modern_source_feature_requested(int presentationMode,
    const char *setting, const char *sceneSetting)
{
    return setting ? strcmp(setting, "1") == 0 :
        !sceneSetting && presentationMode == M12_PRESENTATION_V22_MODERN;
}

static inline int dm1_modern_gpu_requested(int presentationMode,
    const char *sceneSetting, const char *gpuSetting)
{
    return gpuSetting ? strcmp(gpuSetting, "1") == 0 :
        !sceneSetting && presentationMode == M12_PRESENTATION_V22_MODERN;
}

#endif
