#ifdef NDEBUG
#undef NDEBUG
#endif
#include "audio_sdl_m11.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 const unsigned char pcm[]={0,128,255};float out[32];size_t n=99;
 assert(M11_Audio_RenderDm1Pc34EndPcm(pcm,3,0,238,3,out,32,&n)&&n==14);
 for(size_t i=0;i<14;i++)assert(out[i]==(i<5?-1.0f:i<9?0.0f:127.0f/128.0f));
 assert(M11_Audio_RenderDm1Pc34EndPcm(pcm,3,1,238,3,out,32,&n)&&n==14);
 for(size_t i=0;i<14;i++)assert(out[i]==(i<5?0.0f:i<9?-1.0f:-1.0f/128.0f));
 out[0]=42;assert(!M11_Audio_RenderDm1Pc34EndPcm(pcm,3,0,238,3,out,13,&n)&&!n&&out[0]==42);
 assert(!M11_Audio_RenderDm1Pc34EndPcm(pcm,3,0,239,3,out,32,&n)&&!n);
 assert(!M11_Audio_RenderDm1Pc34EndPcm(pcm,3,0,238,2,out,32,&n)&&!n);
 assert(!M11_Audio_RenderDm1Pc34EndPcm(pcm,3,2,238,3,out,32,&n)&&!n);
 M11_AudioState state;memset(&state,0,sizeof(state));state.initialized=1;int queued=9;
 assert(M11_Audio_PlayDm1Pc34EndPcm(&state,pcm,3,0,238,3,&queued)&&!queued);
 assert(!state.csbPc34RuntimeSoundAccepted&&!state.playedMarkerCount&&!state.lastMarker);
 assert(!M11_Audio_PlayDm1Pc34EndPcm(&state,NULL,3,0,238,3,&queued)&&!queued);
 assert(pcm[0]==0&&pcm[1]==128&&pcm[2]==255);
 puts("PASS DM1 END PCM: TD/SD signedness, exact divisor238 sample boundaries, capacity and source-only transport");return 0;
}
