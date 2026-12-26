#include "dm1_modern_scene_default.h"

int main(void)
{
    if (!dm1_modern_scene_requested(M12_PRESENTATION_V22_MODERN, 0)) return 1;
    if (dm1_modern_scene_requested(M12_PRESENTATION_V22_MODERN, "0")) return 2;
    if (!dm1_modern_scene_requested(M12_PRESENTATION_V22_MODERN, "1")) return 3;
    if (dm1_modern_scene_requested(M12_PRESENTATION_V21_UPSCALED, 0)) return 4;
    if (!dm1_modern_scene_requested(M12_PRESENTATION_V21_UPSCALED, "1")) return 5;
    if (dm1_modern_scene_requested(M12_PRESENTATION_V1_ORIGINAL, "1")) return 6;
    if (dm1_modern_scene_requested(M12_PRESENTATION_V20_FILTERED, "1")) return 7;
    if (!dm1_modern_source_feature_requested(M12_PRESENTATION_V22_MODERN, 0, 0)) return 8;
    if (dm1_modern_source_feature_requested(M12_PRESENTATION_V22_MODERN, "0", 0)) return 9;
    if (dm1_modern_source_feature_requested(M12_PRESENTATION_V21_UPSCALED, 0, 0)) return 10;
    if (!dm1_modern_source_feature_requested(M12_PRESENTATION_V1_ORIGINAL, "1", "1")) return 11;
    if (dm1_modern_source_feature_requested(M12_PRESENTATION_V22_MODERN, 0, "1")) return 12;
    if (!dm1_modern_source_feature_requested(M12_PRESENTATION_V22_MODERN, "1", "1")) return 13;
    if (!dm1_modern_gpu_requested(M12_PRESENTATION_V22_MODERN, 0, 0)) return 14;
    if (dm1_modern_gpu_requested(M12_PRESENTATION_V22_MODERN, "1", 0)) return 15;
    if (dm1_modern_gpu_requested(M12_PRESENTATION_V22_MODERN, 0, "0")) return 16;
    if (!dm1_modern_gpu_requested(M12_PRESENTATION_V22_MODERN, "1", "1")) return 17;
    if (dm1_modern_gpu_requested(M12_PRESENTATION_V21_UPSCALED, 0, 0)) return 18;
    return 0;
}
