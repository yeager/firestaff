#include "audio_sdl_m11.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);return 1;}}while(0)
int main(void)
{
    M11_AudioState state;unsigned char bank[5714];
    memset(bank,0,sizeof(bank));bank[0]=1;bank[1]=128;bank[2]=201;bank[3]=2;
    bank[4+2*685]=6;bank[5709]=4;bank[5710]=0;bank[5711]=127;bank[5712]=128;bank[5713]=255;
    CHECK(M11_Audio_Init(&state));
    CHECK(state.backend==M11_AUDIO_BACKEND_SDL3&&state.sdlStream);
    int queued=state.queuedSampleCount;
    for(int volume=-1;volume<=3;volume++) {
        CHECK(M11_Audio_PlayDm1Pc34SoundBlaster(&state,bank,sizeof(bank),14,volume));
        CHECK(state.lastSoundIndex==14&&state.queuedSampleCount==queued+15);queued+=15;
    }
    CHECK(!M11_Audio_PlayDm1Pc34SoundBlaster(&state,bank,sizeof(bank)-1,14,3));
    CHECK(!M11_Audio_PlayDm1Pc34SoundBlaster(&state,bank,sizeof(bank),14,-2));
    CHECK(state.queuedSampleCount==queued);
    /* Explicit partial packs retain the mixed original/replacement cache. */
    state.originalSounds[14].samples=(float*)malloc(4*sizeof(float));
    CHECK(state.originalSounds[14].samples);
    state.originalSounds[14].sampleCount=state.originalSounds[14].capacity=4;
    state.originalSounds[14].samples[0]=-1.0f;
    state.originalSounds[14].samples[1]=-0.5f;
    state.originalSounds[14].samples[2]=0.5f;
    state.originalSounds[14].samples[3]=1.0f;
    state.soundPackAvailable=1;
    CHECK(M11_Audio_PlayDm1Pc34SoundBlaster(&state,NULL,0,14,-1));
    CHECK(state.queuedSampleCount==queued+4&&state.lastSoundIndex==14);
    M11_Audio_Shutdown(&state);
    puts("PASS actual SDL dummy PC34 Sound Blaster transport: five source volumes queued");return 0;
}
