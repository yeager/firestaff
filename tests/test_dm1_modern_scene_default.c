#include "dm1_modern_scene_default.h"
#include "dm1_modern_dynamic_scale.h"
#include "dm1_modern_lateral_layout.h"
#include <stdint.h>
#include <string.h>

static int lateral_layout_check(void)
{
    Dm1LateralLayout l;
    if(dm1_modern_lateral_drawable(1600,1000) ||
       !dm1_modern_lateral_drawable(2560,1080))return 0;
    if(!dm1_modern_lateral_layout(2560,1080,416,0,1728,1080,
                                  712,200,196,516,&l))return 0;
    if(l.destination[0].x!=0 || l.destination[0].w!=416 ||
       l.destination[1].x!=2144 || l.destination[1].w!=416 ||
       l.source[0].x<118 || l.source[0].x>120 ||
       l.source[0].x+l.source[0].w!=196 || l.source[1].x!=516 ||
       l.source[1].w!=l.source[0].w)return 0;
    if(!dm1_modern_lateral_layout(3840,2160,192,0,3456,2160,
                                  712,200,196,516,&l) ||
       l.destination[0].w!=192 || l.source[0].w>=18)return 0;
    if(!dm1_modern_lateral_layout(7680,2160,2112,0,3456,2160,
                                  712,200,196,516,&l) ||
       l.source[0].x!=0 || l.source[0].w!=196 || l.source[1].w!=196)return 0;
    if(!dm1_modern_lateral_layout(8192,2160,2368,0,3456,2160,
                                  712,200,196,516,&l) ||
       l.destination[0].x!=256 || l.destination[1].x+l.destination[1].w!=7936)
        return 0;
    return !dm1_modern_lateral_layout(1600,1000,0,0,1600,1000,
                                       712,200,196,516,&l) &&
           !dm1_modern_lateral_layout(2560,1080,416,1,1728,1080,
                                       712,200,196,516,&l);
}

static int repeated_rows_check(void)
{
    for(int canvas=6;canvas<=12;canvas+=2)for(int scene=6;scene<=canvas;scene+=2){
        int reused=0;
        uint32_t previous[8*12],actual[8*12];
        for(int y=0;y<136*canvas;y++){
            int reuse=dm1_modern_dynamic_scale_reuses_row(y,canvas,scene);
            if(reuse && y==0)return 0;
            if(reuse){memcpy(actual,previous,(size_t)8*canvas*sizeof(*actual));reused++;}
            for(int x=0;x<8*canvas;x++){
                int sourceY=y/canvas,epxY=y/(canvas/2);
                int sceneY=((2*y+1)*scene)/(2*canvas);
                uint32_t expected=(x/canvas*7+sourceY*3)%5<2 ?
                    (uint32_t)(sceneY*100+x) : (uint32_t)(100000+epxY*100+x/(canvas/2));
                if(!reuse)actual[x]=expected;
                if(actual[x]!=expected)return 0;
            }
            memcpy(previous,actual,(size_t)8*canvas*sizeof(*actual));
        }
        if((scene==canvas && reused) || (scene<canvas && !reused))return 0;
    }
    return 1;
}

static int lateral_scale_check(void)
{
    Dm1ModernLateralScale state={0};
    if(dm1_modern_lateral_begin(&state,11,100,0)!=11)return 0;
    dm1_modern_lateral_record(&state,500); /* first allocation */
    dm1_modern_lateral_record(&state,139);
    if(state.moving!=11)return 0;
    dm1_modern_lateral_record(&state,12);
    dm1_modern_lateral_record(&state,139);
    if(state.moving!=11)return 0;
    dm1_modern_lateral_record(&state,139);
    /* Keep a full-size cache hit until the next real change. */
    if(state.moving!=4 || dm1_modern_lateral_begin(&state,11,100,50)!=11 ||
       dm1_modern_lateral_begin(&state,11,101,100)!=4)return 0;
    /* A redraw that would freeze the game at rest is not worth it. */
    dm1_modern_lateral_record(&state,50);
    for(int i=1;i<=20;i++)
        if(dm1_modern_lateral_begin(&state,11,101,100+i*80)!=4)return 0;
    if(dm1_modern_lateral_begin(&state,11,102,2000)!=4)return 0;
    dm1_modern_lateral_record(&state,20); /* 80 ms at 8x, 45 ms at 6x */
    for(int i=1;i<=20;i++)(void)dm1_modern_lateral_begin(&state,11,102,2000+i*80);
    if(state.displayed!=6 || dm1_modern_lateral_begin(&state,11,101,100)!=4)return 0;
    dm1_modern_lateral_record(&state,7);
    for(int i=1;i<=8;i++)
        if(dm1_modern_lateral_begin(&state,11,101,100+i*80)!=4)return 0;
    if(dm1_modern_lateral_begin(&state,11,101,750)!=11)return 0;
    dm1_modern_lateral_record(&state,150); /* stationary refinement */
    if(dm1_modern_lateral_begin(&state,11,102,800)!=4)return 0;
    for(int i=0;i<5;i++)
        if(dm1_modern_lateral_begin(&state,11,102,1600+i)!=4)return 0;
    /* Promotion requires enough time for the next pixel count. */
    for(int i=0;i<80;i++)dm1_modern_lateral_record(&state,8);
    if(state.moving!=4)return 0;
    for(int i=0;i<31;i++)dm1_modern_lateral_record(&state,4);
    if(state.moving!=4)return 0;
    dm1_modern_lateral_record(&state,4);
    if(dm1_modern_lateral_begin(&state,11,103,1700)!=6)return 0;
    if(dm1_modern_lateral_begin(&state,9,104,1800)!=9)return 0;
    for(int i=0;i<3;i++)dm1_modern_lateral_record(&state,19);
    if(state.moving!=8 || dm1_modern_lateral_lower(8)!=6 ||
       dm1_modern_lateral_lower(6)!=4)return 0;
    /* A reduced hardware ceiling is also the static limit. */
    if(dm1_modern_lateral_begin(&state,4,105,1900)!=4)return 0;
    for(int i=0;i<50;i++)dm1_modern_lateral_record(&state,1);
    return state.moving==4;
}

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
    /* FSR 1 may go down to 4x, and switching it starts over. */
    if(dm1_modern_dynamic_scale_begin_at(&state,12,4)!=12)return 0;
    for(int i=0;i<4*14+60;i++)dm1_modern_dynamic_scale_record(&state,50.0);
    if(state.scene!=4 || dm1_modern_dynamic_scale_begin_at(&state,12,4)!=4 ||
       dm1_modern_dynamic_scale_begin(&state,12)!=12)return 0;
    if(dm1_modern_dynamic_scale_begin_at(&state,6,4)!=6)return 0;
    for(int i=0;i<14;i++)dm1_modern_dynamic_scale_record(&state,50.0);
    if(state.scene!=4)return 0;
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
    if(!repeated_rows_check())return 24;
    if(!lateral_scale_check())return 25;
    if(!lateral_layout_check())return 26;
    return 0;
}
