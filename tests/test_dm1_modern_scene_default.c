#include "dm1_modern_scene_default.h"
#include "dm1_modern_dynamic_scale.h"

static int dynamic_scale_check(void)
{
    Dm1ModernDynamicScale state={0};
    if(dm1_modern_dynamic_scale_begin(&state,12)!=12)return 0;
    /* Initial allocations and brief stalls must not reduce quality. */
    for(int i=0;i<2;i++)dm1_modern_dynamic_scale_record(&state,100.0);
    for(int i=0;i<120;i++)dm1_modern_dynamic_scale_record(&state,i%12<7?21.0:14.0);
    if(state.scene!=12)return 0;
    for(int scale=12;scale>6;scale-=2){
        for(int i=0;i<11;i++)dm1_modern_dynamic_scale_record(&state,32.0);
        if(state.scene!=scale)return 0;
        dm1_modern_dynamic_scale_record(&state,32.0);
        if(state.scene!=scale-2)return 0;
        for(int i=0;i<2;i++)dm1_modern_dynamic_scale_record(&state,100.0);
    }
    for(int i=0;i<120;i++)dm1_modern_dynamic_scale_record(&state,50.0);
    if(state.scene!=6)return 0;
    /* Fast now, but insufficient headroom to render the next pixel count. */
    for(int i=0;i<120;i++)dm1_modern_dynamic_scale_record(&state,10.0);
    if(state.scene!=6)return 0;
    for(int scale=6;scale<12;scale+=2){
        for(int i=0;i<95;i++)dm1_modern_dynamic_scale_record(&state,5.0);
        if(state.scene!=scale)return 0;
        dm1_modern_dynamic_scale_record(&state,5.0);
        if(state.scene!=scale+2)return 0;
        for(int i=0;i<2;i++)dm1_modern_dynamic_scale_record(&state,100.0);
    }
    /* A failed promotion must not repeatedly rebuild the GL context. */
    for(int i=0;i<12;i++)dm1_modern_dynamic_scale_record(&state,40.0);
    if(state.scene!=10)return 0;
    for(int i=0;i<2+600+95;i++)dm1_modern_dynamic_scale_record(&state,5.0);
    if(state.scene!=10)return 0;
    dm1_modern_dynamic_scale_record(&state,5.0);
    if(state.scene!=12)return 0;
    if(dm1_modern_dynamic_scale_begin(&state,8)!=8)return 0;
    for(int i=0;i<120;i++)dm1_modern_dynamic_scale_record(&state,5.0);
    if(state.scene!=8)return 0;
    if(dm1_modern_dynamic_scale_begin(&state,4)!=4)return 0;
    for(int i=0;i<120;i++)dm1_modern_dynamic_scale_record(&state,50.0);
    return state.scene==4;
}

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
    if(!dynamic_scale_check())return 19;
    if(dm1_modern_motion_blur_strength(0)!=0.20f)return 20;
    if(dm1_modern_motion_blur_strength("0")!=0.0f)return 21;
    if(dm1_modern_motion_blur_strength("0.5")!=0.5f)return 22;
    if(dm1_modern_motion_blur_strength("nan")!=0.20f ||
       dm1_modern_motion_blur_strength("1.1")!=0.20f ||
       dm1_modern_motion_blur_strength("0.5x")!=0.20f)return 23;
    return 0;
}
