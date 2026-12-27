#include "dm1_modern_scene.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr,"FAIL %s:%d: %s\n",\
 __FILE__,__LINE__,#expr);return 1; } } while(0)

int main(void){
 enum { W=64,H=64,N=W*H };
 Dm1ModernFrame frame={0};
 Dm1ModernExposure state={0};
 Dm1ModernExposureSettings settings={0.18f,0.25f,4.0f,4.0f};
 unsigned char rgba[N*4];
 float initial,adapted;
 int i;
 frame.width=W;frame.height=H;
 frame.hdrRgb=(float *)malloc(N*3*sizeof(float));
 CHECK(frame.hdrRgb);
 for(i=0;i<N*3;i++)frame.hdrRgb[i]=0.06f;
 CHECK(dm1_modern_exposure_update(&frame,&state,&settings,1.0f/60.0f));
 CHECK(state.valid&&state.value>2.7f&&state.value<3.3f);
 initial=state.value;
 frame.hdrRgb[0]=frame.hdrRgb[1]=frame.hdrRgb[2]=1000.0f;
 CHECK(dm1_modern_exposure_update(&frame,&state,&settings,1.0f/60.0f));
 CHECK(fabsf(state.value-initial)<0.001f);
 for(i=0;i<N*3;i++)frame.hdrRgb[i]=0.6f;
 CHECK(dm1_modern_exposure_update(&frame,&state,&settings,1.0f/60.0f));
 adapted=state.value;
 CHECK(adapted<initial&&adapted>0.5f);
 dm1_modern_exposure_reset(&state);
 CHECK(!state.valid);
 CHECK(dm1_modern_exposure_update(&frame,&state,&settings,1.0f/60.0f));
 CHECK(state.value>0.25f&&state.value<0.4f);
 CHECK(dm1_modern_tonemap_rgba8(&frame,rgba,W*4,state.value));
 CHECK(rgba[0]>0&&rgba[0]<255);
 settings.minimum=5.0f;settings.maximum=4.0f;
 CHECK(!dm1_modern_exposure_update(&frame,&state,&settings,1.0f/60.0f));
 free(frame.hdrRgb);
 return 0;
}
